import ctypes as ct

from ecu_interface import (
    lib, reset, get_state,
    uds_request, CANFrame,
    CANFDFrame, LINFrame
)

reset()

assert get_state().vehicle_speed == 0
assert get_state().engine_temperature == 25
print("TC_PY_01 - DLL Initialization: PASS")

lib.ecu_set_speed(100)
assert get_state().vehicle_speed == 100
print("TC_PY_02 - C/Python Speed: PASS")

lib.ecu_set_temperature(130)
assert get_state().fault_active == 1
assert get_state().dtc == 0x0217
print("TC_PY_03 - Fault Detection: PASS")

response = uds_request([0x19, 0x02, 0xFF])
assert response == bytes([
    0x59, 0x02, 0x09,
    0x00, 0x02, 0x17, 0x09
])
print("TC_PY_04 - UDS Read DTC: PASS")

frame = CANFrame()
frame.id = 0x100
frame.dlc = 2
frame.data[1] = 80

assert lib.can_process_frame(ct.byref(frame)) == 0
assert get_state().vehicle_speed == 80
print("TC_PY_05 - CAN Interface: PASS")

fd = CANFDFrame()
fd.id = 0x200
fd.dlc = 15
fd.brs = 1
fd.data[1] = 120
fd.data[3] = 90
fd.data[4] = 1

assert lib.can_fd_process_frame(ct.byref(fd)) == 0
assert get_state().vehicle_speed == 120
assert get_state().fault_active == 0
print("TC_PY_06 - CAN FD Interface: PASS")

lin = LINFrame()
lin.pid = lib.lin_make_pid(0x10)
lin.length = 2
lin.data[1] = 60

lin.checksum = lib.lin_checksum(
    lin.pid, lin.data, lin.length
)

assert lib.lin_process_frame(ct.byref(lin)) == 0
assert get_state().vehicle_speed == 60
print("TC_PY_07 - LIN Interface: PASS")

response = uds_request([0x10, 0x03])
assert response[0] == 0x50
assert lib.uds_get_session() == 3
print("TC_PY_08 - Diagnostic Session: PASS")

response = uds_request([0x14, 0xFF, 0xFF, 0xFF])
assert response == bytes([0x54])
assert get_state().dtc == 0
print("TC_PY_09 - DTC Clearing: PASS")

response = uds_request([0x99])
assert response == bytes([0x7F, 0x99, 0x11])
print("TC_PY_10 - Negative Response: PASS")

print("\nTOTAL: 10/10 C/PYTHON TESTS PASSED")
