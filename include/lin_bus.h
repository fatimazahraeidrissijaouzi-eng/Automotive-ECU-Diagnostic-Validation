#ifndef LIN_BUS_H
#define LIN_BUS_H

#include <stdint.h>

#define LIN_ID_SPEED       0x10
#define LIN_ID_TEMPERATURE 0x11
#define LIN_ID_IGNITION    0x12

typedef struct {
    uint8_t pid;
    uint8_t length;
    uint8_t data[8];
    uint8_t checksum;
} LIN_Frame;

uint8_t lin_make_pid(uint8_t id);

uint8_t lin_checksum(
    uint8_t pid,
    const uint8_t *data,
    uint8_t length
);

int lin_process_frame(const LIN_Frame *frame);

#endif
