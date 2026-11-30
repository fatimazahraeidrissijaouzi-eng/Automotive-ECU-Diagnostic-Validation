#include "can_bus.h"
#include "ecu.h"
#include <stddef.h>

int can_process_frame(const CAN_Frame *frame)
{
    uint16_t value;
    int32_t temperature;

    if (frame == NULL)
        return -1;

    if (frame->id > 0x7FF || frame->dlc > 8)
        return -1;

    switch (frame->id) {

    case CAN_ID_SPEED:
        if (frame->dlc != 2)
            return -1;

        value = ((uint16_t)frame->data[0] << 8)
                | frame->data[1];

        if (value > 300)
            return -1;

        ecu_set_speed(value);
        return 0;

    case CAN_ID_TEMPERATURE:
        if (frame->dlc != 2)
            return -1;

        value = ((uint16_t)frame->data[0] << 8)
                | frame->data[1];

        temperature = value;

        if (temperature >= 32768)
            temperature -= 65536;

        if (temperature < -40 || temperature > 200)
            return -1;

        ecu_set_temperature((int16_t)temperature);
        return 0;

    case CAN_ID_IGNITION:
        if (frame->dlc != 1 || frame->data[0] > 1)
            return -1;

        ecu_set_ignition(frame->data[0]);
        return 0;

    default:
        return -2;
    }
}
