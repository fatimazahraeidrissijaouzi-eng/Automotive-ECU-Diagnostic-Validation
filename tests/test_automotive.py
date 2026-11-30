import ctypes as ct
import pytest

from ecu_interface import (
    lib, reset, get_state,
    uds_request, CANFrame,
    CANFDFrame, LINFrame
)


@pytest.fixture(autouse=True)
def setup_ecu():
    reset()


def test_ecu_initialization():
    state = get_state()
    assert state.vehicle_speed == 0
    assert state.engine_temperature == 25
    assert state.fault_active == 0
    assert state.dtc == 0


@pytest.mark.parametrize("speed", [0, 50, 100, 150, 200])
def test_vehicle_speed(speed):
    lib.ecu_set_speed(speed)
    assert get_state().vehicle_speed == speed


@pytest.mark.parametrize("temperature", [-20, 25, 90])
def test_normal_temperature(temperature):
    lib.ecu_set_temperature(temperature)
    assert get_state().engine_temperature == temperature
    assert get_state().fault_active == 0


def test_overheating():
    lib.ecu_set_temperature(130)
    assert get_state().fault_active == 1
    assert get_state().dtc == 0x0217


def test_fault_recovery():
    lib.ecu_set_temperature(130)
    lib.ecu_set_temperature(90)
    assert get_state().fault_active == 0
    assert get_state().dtc == 0x0217


def test_dtc_memory():
    lib.ecu_set_temperature(130)
    lib.ecu_set_temperature(90)
    assert get_state().dtc == 0x0217


def test_dtc_clearing():
    lib.ecu_set_temperature(130)
    lib.ecu_set_temperature(90)
    lib.ecu_clear_dtc()
    assert get_state().dtc == 0


@pytest.mark.parametrize("speed", [0, 60, 100, 200])
def test_can_speed(speed):
    frame = CANFrame()
    frame.id = 0x100
    frame.dlc = 2
    frame.data[0] = speed >> 8
    frame.data[1] = speed & 0xFF

    assert lib.can_process_frame(ct.byref(frame)) == 0
    assert get_state().vehicle_speed == speed


def test_can_invalid_dlc():
    frame = CANFrame()
    frame.id = 0x100
    frame.dlc = 1

    assert lib.can_process_frame(ct.byref(frame)) == -1


def test_can_unknown_id():
    frame = CANFrame()
    frame.id = 0x555
    frame.dlc = 1

    assert lib.can_process_frame(ct.byref(frame)) == -2


@pytest.mark.parametrize("dlc", [9, 10, 11, 12, 13, 14, 15])
def test_can_fd(dlc):
    frame = CANFDFrame()
    frame.id = 0x200
    frame.dlc = dlc
    frame.brs = 1
    frame.data[1] = 120
    frame.data[3] = 90
    frame.data[4] = 1

    assert lib.can_fd_process_frame(ct.byref(frame)) == 0
    assert get_state().vehicle_speed == 120
    assert get_state().engine_temperature == 90


def test_lin_speed():
    frame = LINFrame()
    frame.pid = lib.lin_make_pid(0x10)
    frame.length = 2
    frame.data[1] = 80

    frame.checksum = lib.lin_checksum(
        frame.pid, frame.data, frame.length
    )

    assert lib.lin_process_frame(ct.byref(frame)) == 0
    assert get_state().vehicle_speed == 80


def test_lin_corrupted_checksum():
    frame = LINFrame()
    frame.pid = lib.lin_make_pid(0x10)
    frame.length = 2
    frame.data[1] = 80

    frame.checksum = lib.lin_checksum(
        frame.pid, frame.data, frame.length
    ) ^ 0xFF

    assert lib.lin_process_frame(ct.byref(frame)) != 0
    assert get_state().vehicle_speed == 0


def test_uds_default_session():
    response = uds_request([0x10, 0x01])
    assert response[0] == 0x50
    assert lib.uds_get_session() == 1


def test_uds_extended_session():
    response = uds_request([0x10, 0x03])
    assert response[0] == 0x50
    assert lib.uds_get_session() == 3


def test_uds_read_dtc():
    lib.ecu_set_temperature(130)

    response = uds_request([0x19, 0x02, 0xFF])

    assert response == bytes([
        0x59, 0x02, 0x09,
        0x00, 0x02, 0x17, 0x09
    ])


def test_uds_clear_dtc():
    lib.ecu_set_temperature(130)
    lib.ecu_set_temperature(90)

    uds_request([0x10, 0x03])

    response = uds_request([
        0x14, 0xFF, 0xFF, 0xFF
    ])

    assert response == bytes([0x54])
    assert get_state().dtc == 0


def test_uds_unsupported_service():
    response = uds_request([0x99])
    assert response == bytes([0x7F, 0x99, 0x11])
