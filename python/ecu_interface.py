import ctypes as ct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
lib = ct.CDLL(str(ROOT / "build" / "automotive_ecu.dll"))


class ECUState(ct.Structure):
    _fields_ = [
        ("vehicle_speed", ct.c_uint16),
        ("engine_temperature", ct.c_int16),
        ("ignition", ct.c_uint8),
        ("fault_active", ct.c_uint8),
        ("dtc", ct.c_uint32),
    ]


class CANFrame(ct.Structure):
    _fields_ = [
        ("id", ct.c_uint32),
        ("dlc", ct.c_uint8),
        ("data", ct.c_uint8 * 8),
    ]


class CANFDFrame(ct.Structure):
    _fields_ = [
        ("id", ct.c_uint32),
        ("dlc", ct.c_uint8),
        ("brs", ct.c_uint8),
        ("data", ct.c_uint8 * 64),
    ]


class LINFrame(ct.Structure):
    _fields_ = [
        ("pid", ct.c_uint8),
        ("length", ct.c_uint8),
        ("data", ct.c_uint8 * 8),
        ("checksum", ct.c_uint8),
    ]


class UDSMessage(ct.Structure):
    _fields_ = [
        ("length", ct.c_uint8),
        ("data", ct.c_uint8 * 64),
    ]


lib.ecu_init.argtypes = []
lib.ecu_init.restype = None

lib.ecu_get_state.argtypes = []
lib.ecu_get_state.restype = ECUState

lib.ecu_set_speed.argtypes = [ct.c_uint16]
lib.ecu_set_speed.restype = None

lib.ecu_set_temperature.argtypes = [ct.c_int16]
lib.ecu_set_temperature.restype = None

lib.ecu_set_ignition.argtypes = [ct.c_uint8]
lib.ecu_set_ignition.restype = None

lib.ecu_clear_dtc.argtypes = []
lib.ecu_clear_dtc.restype = None

lib.can_process_frame.argtypes = [ct.POINTER(CANFrame)]
lib.can_process_frame.restype = ct.c_int

lib.can_fd_process_frame.argtypes = [ct.POINTER(CANFDFrame)]
lib.can_fd_process_frame.restype = ct.c_int

lib.can_fd_payload_length.argtypes = [ct.c_uint8]
lib.can_fd_payload_length.restype = ct.c_int

lib.lin_process_frame.argtypes = [ct.POINTER(LINFrame)]
lib.lin_process_frame.restype = ct.c_int

lib.lin_make_pid.argtypes = [ct.c_uint8]
lib.lin_make_pid.restype = ct.c_uint8

lib.lin_checksum.argtypes = [
    ct.c_uint8,
    ct.POINTER(ct.c_uint8),
    ct.c_uint8,
]
lib.lin_checksum.restype = ct.c_uint8

lib.uds_init.argtypes = []
lib.uds_init.restype = None

lib.uds_get_session.argtypes = []
lib.uds_get_session.restype = ct.c_uint8

lib.uds_process_request.argtypes = [
    ct.POINTER(UDSMessage),
    ct.POINTER(UDSMessage),
]
lib.uds_process_request.restype = ct.c_int


def reset():
    lib.ecu_init()
    lib.uds_init()


def get_state():
    return lib.ecu_get_state()


def uds_request(payload):
    payload = bytes(payload)

    if not 1 <= len(payload) <= 64:
        raise ValueError("Invalid UDS payload length")

    request = UDSMessage()
    response = UDSMessage()

    request.length = len(payload)

    for i, value in enumerate(payload):
        request.data[i] = value

    result = lib.uds_process_request(
        ct.byref(request),
        ct.byref(response)
    )

    if result != 0:
        raise RuntimeError("UDS request failed")

    return bytes(response.data[:response.length])
