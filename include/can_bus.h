#ifndef CAN_BUS_H
#define CAN_BUS_H

#include <stdint.h>

#define CAN_ID_SPEED       0x100
#define CAN_ID_TEMPERATURE 0x101
#define CAN_ID_IGNITION    0x102

typedef struct {
    uint32_t id;
    uint8_t dlc;
    uint8_t data[8];
} CAN_Frame;

int can_process_frame(const CAN_Frame *frame);

#endif
