import can

from ecu_interface import (
    reset, get_state, uds_request
)

from virtual_can import VirtualECU


reset()

ecu = VirtualECU()

tester = can.Bus(
    interface="virtual",
    channel="automotive_bus",
    receive_own_messages=False
)


def send(identifier, data, fd=False, brs=False):

    message = can.Message(
        arbitration_id=identifier,
        data=data,
        is_extended_id=False,
        is_fd=fd,
        bitrate_switch=brs,
        check=True
    )

    tester.send(message)

    return ecu.process_next()


try:

    assert send(0x100, [0, 100]) == 0
    assert get_state().vehicle_speed == 100
    print("TC_BUS_01 - CAN Speed: PASS")

    assert send(0x101, [0, 90]) == 0
    assert get_state().engine_temperature == 90
    print("TC_BUS_02 - CAN Temperature: PASS")

    assert send(0x102, [1]) == 0
    assert get_state().ignition == 1
    print("TC_BUS_03 - CAN Ignition: PASS")

    assert send(0x101, [0, 130]) == 0
    assert get_state().fault_active == 1
    assert get_state().dtc == 0x0217
    print("TC_BUS_04 - Overheating Injection: PASS")

    response = uds_request([0x19, 0x02, 0xFF])

    assert response == bytes([
        0x59, 0x02, 0x09,
        0x00, 0x02, 0x17, 0x09
    ])

    print("TC_BUS_05 - Fault Diagnostic: PASS")

    assert send(0x555, [0]) == -2
    print("TC_BUS_06 - Unknown CAN ID: PASS")

    assert send(0x100, [100]) == -1
    print("TC_BUS_07 - Invalid Payload: PASS")

    assert send(0x100, [255, 255]) == -1
    assert get_state().vehicle_speed == 100
    print("TC_BUS_08 - Invalid Speed: PASS")

    payload = [0, 120, 0, 90, 1] + [0] * 7

    assert send(
        0x200, payload, fd=True, brs=True
    ) == 0

    assert get_state().vehicle_speed == 120
    assert get_state().fault_active == 0

    print("TC_BUS_09 - CAN FD 12 Bytes: PASS")

    payload = [0, 150, 0, 95, 1] + [0] * 59

    assert send(
        0x200, payload, fd=True, brs=True
    ) == 0

    assert get_state().vehicle_speed == 150

    print("TC_BUS_10 - CAN FD 64 Bytes: PASS")

    assert ecu.process_next(timeout=0.1) == -3
    assert get_state().vehicle_speed == 150

    print("TC_BUS_11 - Receive Timeout: PASS")

    assert send(0x101, [0, 90]) == 0
    assert get_state().fault_active == 0
    assert get_state().dtc == 0x0217

    print("TC_BUS_12 - Recovery and DTC: PASS")

    assert uds_request([0x10, 0x03])[0] == 0x50

    assert uds_request([
        0x14, 0xFF, 0xFF, 0xFF
    ]) == bytes([0x54])

    assert get_state().dtc == 0

    print("TC_BUS_13 - Diagnostic Clearing: PASS")

    assert send(0x100, [0, 75]) == 0
    assert get_state().vehicle_speed == 75
    assert get_state().fault_active == 0

    print("TC_BUS_14 - Post-Recovery Communication: PASS")

    print("\nTOTAL: 14/14 VIRTUAL BUS TESTS PASSED")

finally:
    tester.shutdown()
    ecu.close()
