import ctypes as ct
import random
import uuid
import pytest
import can

from ecu_interface import (
    lib, reset, get_state,
    uds_request, CANFrame,
    CANFDFrame, LINFrame
)

from virtual_can import VirtualECU


@pytest.fixture(autouse=True)
def setup_ecu():
    reset()


@pytest.mark.parametrize("speed", [0, 1, 199, 200])
def test_speed_boundaries(speed):
    frame = CANFrame()
    frame.id = 0x100
    frame.dlc = 2
    frame.data[0] = speed >> 8
    frame.data[1] = speed & 0xFF

    assert lib.can_process_frame(ct.byref(frame)) == 0
    assert get_state().vehicle_speed == speed


@pytest.mark.parametrize("speed", [1000, 32768, 65535])
def test_invalid_speed_integrity(speed):
    lib.ecu_set_speed(80)

    frame = CANFrame()
    frame.id = 0x100
    frame.dlc = 2
    frame.data[0] = speed >> 8
    frame.data[1] = speed & 0xFF

    assert lib.can_process_frame(ct.byref(frame)) != 0
    assert get_state().vehicle_speed == 80


def test_randomized_can_speed():
    rng = random.Random(42)

    for _ in range(100):
        speed = rng.randint(0, 200)

        frame = CANFrame()
        frame.id = 0x100
        frame.dlc = 2
        frame.data[0] = speed >> 8
        frame.data[1] = speed & 0xFF

        assert lib.can_process_frame(ct.byref(frame)) == 0
        assert get_state().vehicle_speed == speed


def test_repeated_fault_recovery():
    for _ in range(100):

        lib.ecu_set_temperature(130)

        assert get_state().fault_active == 1
        assert get_state().dtc == 0x0217

        lib.ecu_set_temperature(90)

        assert get_state().fault_active == 0
        assert get_state().dtc == 0x0217

        lib.ecu_clear_dtc()

        assert get_state().dtc == 0


@pytest.mark.parametrize("dlc", [0, 1, 3, 4, 5, 6, 7, 8])
def test_invalid_can_speed_length(dlc):
    lib.ecu_set_speed(75)

    frame = CANFrame()
    frame.id = 0x100
    frame.dlc = dlc

    assert lib.can_process_frame(ct.byref(frame)) != 0
    assert get_state().vehicle_speed == 75


@pytest.mark.parametrize("dlc", [16, 17, 31, 255])
def test_invalid_can_fd_dlc(dlc):
    lib.ecu_set_speed(90)

    frame = CANFDFrame()
    frame.id = 0x200
    frame.dlc = dlc
    frame.brs = 1

    assert lib.can_fd_process_frame(ct.byref(frame)) != 0
    assert get_state().vehicle_speed == 90


@pytest.mark.parametrize("mask", [1, 2, 4, 8, 16, 32, 64, 128])
def test_lin_checksum_bit_flip(mask):
    lib.ecu_set_speed(60)

    frame = LINFrame()
    frame.pid = lib.lin_make_pid(0x10)
    frame.length = 2
    frame.data[1] = 100

    frame.checksum = lib.lin_checksum(
        frame.pid, frame.data, frame.length
    ) ^ mask

    assert lib.lin_process_frame(ct.byref(frame)) != 0
    assert get_state().vehicle_speed == 60


def test_virtual_bus_repeated_messages():
    channel = str(uuid.uuid4())

    ecu = VirtualECU(channel)

    tester = can.Bus(
        interface="virtual",
        channel=channel,
        receive_own_messages=False
    )

    try:
        for speed in range(100):

            message = can.Message(
                arbitration_id=0x100,
                data=[0, speed],
                is_extended_id=False,
                check=True
            )

            tester.send(message)

            assert ecu.process_next() == 0
            assert get_state().vehicle_speed == speed

    finally:
        tester.shutdown()
        ecu.close()


def test_virtual_bus_timeout():
    ecu = VirtualECU(str(uuid.uuid4()))

    try:
        lib.ecu_set_speed(80)

        assert ecu.process_next(timeout=0.05) == -3
        assert get_state().vehicle_speed == 80

    finally:
        ecu.close()


def test_uds_repeated_sessions():
    for _ in range(50):

        assert uds_request([0x10, 0x03])[0] == 0x50
        assert lib.uds_get_session() == 3

        assert uds_request([0x10, 0x01])[0] == 0x50
        assert lib.uds_get_session() == 1


def test_uds_negative_response_integrity():
    lib.ecu_set_speed(100)

    response = uds_request([0x99])

    assert response == bytes([0x7F, 0x99, 0x11])
    assert get_state().vehicle_speed == 100
