import ctypes as ct
import can

from ecu_interface import (
    lib, CANFrame, CANFDFrame
)


class VirtualECU:

    def __init__(self, channel="automotive_bus"):
        self.bus = can.Bus(
            interface="virtual",
            channel=channel,
            receive_own_messages=False
        )

    def process_next(self, timeout=0.2):

        msg = self.bus.recv(timeout=timeout)

        if msg is None:
            return -3

        if msg.is_extended_id:
            return -1

        if msg.is_error_frame or msg.is_remote_frame:
            return -1

        if msg.dlc != len(msg.data):
            return -1

        if msg.is_fd:

            lengths = [
                0, 1, 2, 3, 4, 5, 6, 7,
                8, 12, 16, 20, 24, 32, 48, 64
            ]

            if len(msg.data) not in lengths:
                return -1

            frame = CANFDFrame()
            frame.id = msg.arbitration_id
            frame.dlc = lengths.index(len(msg.data))
            frame.brs = int(msg.bitrate_switch)

            for i, value in enumerate(msg.data):
                frame.data[i] = value

            return lib.can_fd_process_frame(
                ct.byref(frame)
            )

        if len(msg.data) > 8:
            return -1

        frame = CANFrame()
        frame.id = msg.arbitration_id
        frame.dlc = len(msg.data)

        for i, value in enumerate(msg.data):
            frame.data[i] = value

        return lib.can_process_frame(
            ct.byref(frame)
        )

    def close(self):
        self.bus.shutdown()
