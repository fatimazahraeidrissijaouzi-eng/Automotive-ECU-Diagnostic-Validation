#ifndef CAN_FD_H
#define CAN_FD_H

#include <stdint.h>

#define CAN_FD_ID_TELEMETRY 0x200

typedef struct {
    uint32_t id;
    uint8_t dlc;
    uint8_t brs;
    uint8_t data[64];
} CAN_FD_Frame;

int can_fd_payload_length(uint8_t dlc);
int can_fd_process_frame(const CAN_FD_Frame *frame);

#endif
