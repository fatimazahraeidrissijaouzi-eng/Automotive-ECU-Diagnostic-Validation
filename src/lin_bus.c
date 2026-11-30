#include "lin_bus.h"
#include "ecu.h"
#include <stddef.h>

uint8_t lin_make_pid(uint8_t id)
{
    uint8_t p0, p1;

    id &= 0x3F;

    p0 = ((id >> 0) ^
          (id >> 1) ^
          (id >> 2) ^
          (id >> 4)) & 1;

    p1 = (~((id >> 1) ^
            (id >> 3) ^
            (id >> 4) ^
            (id >> 5))) & 1;

    return id | (p0 << 6) | (p1 << 7);
}

uint8_t lin_checksum(
    uint8_t pid,
    const uint8_t *data,
    uint8_t length)
{
    uint16_t sum;
    uint8_t i;
    uint8_t id = pid & 0x3F;

    if (data == NULL || length > 8)
        return 0;

    sum = (id == 0x3C || id == 0x3D) ? 0 : pid;

    for (i = 0; i < length; i++) {
        sum += data[i];

        if (sum > 255)
            sum -= 255;
    }

    return (uint8_t)(~sum);
}

int lin_process_frame(const LIN_Frame *frame)
{
    uint8_t id;
    uint16_t value;
    int32_t temperature;

    if (frame == NULL)
        return -1;

    if (frame->length == 0 || frame->length > 8)
        return -1;

    id = frame->pid & 0x3F;

    if (lin_make_pid(id) != frame->pid)
        return -1;

    if (lin_checksum(frame->pid,
                     frame->data,
                     frame->length) != frame->checksum)
        return -1;

    switch (id) {

    case LIN_ID_SPEED:

        if (frame->length != 2)
            return -1;

        value = ((uint16_t)frame->data[0] << 8)
                | frame->data[1];

        if (value > 300)
            return -1;

        ecu_set_speed(value);
        return 0;

    case LIN_ID_TEMPERATURE:

        if (frame->length != 2)
            return -1;

        temperature =
            ((uint16_t)frame->data[0] << 8)
            | frame->data[1];

        if (temperature >= 32768)
            temperature -= 65536;

        if (temperature < -40 || temperature > 200)
            return -1;

        ecu_set_temperature((int16_t)temperature);
        return 0;

    case LIN_ID_IGNITION:

        if (frame->length != 1 || frame->data[0] > 1)
            return -1;

        ecu_set_ignition(frame->data[0]);
        return 0;

    default:
        return -2;
    }
}
