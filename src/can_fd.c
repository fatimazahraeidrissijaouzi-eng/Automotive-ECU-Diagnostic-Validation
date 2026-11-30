#include "can_fd.h"
#include "ecu.h"
#include <stddef.h>

int can_fd_payload_length(uint8_t dlc)
{
    static const uint8_t lengths[16] = {
        0, 1, 2, 3, 4, 5, 6, 7,
        8, 12, 16, 20, 24, 32, 48, 64
    };

    if (dlc > 15)
        return -1;

    return lengths[dlc];
}

int can_fd_process_frame(const CAN_FD_Frame *frame)
{
    int length;
    uint16_t speed;
    int32_t temperature;
    uint8_t ignition;

    if (frame == NULL)
        return -1;

    if (frame->id > 0x7FF || frame->brs > 1)
        return -1;

    length = can_fd_payload_length(frame->dlc);

    if (length < 0)
        return -1;

    if (frame->id != CAN_FD_ID_TELEMETRY)
        return -2;

    if (length < 12)
        return -1;

    speed = ((uint16_t)frame->data[0] << 8)
            | frame->data[1];

    temperature = ((uint16_t)frame->data[2] << 8)
                  | frame->data[3];

    if (temperature >= 32768)
        temperature -= 65536;

    ignition = frame->data[4];

    if (speed > 300 ||
        temperature < -40 ||
        temperature > 200 ||
        ignition > 1)
        return -1;

    ecu_set_speed(speed);
    ecu_set_temperature((int16_t)temperature);
    ecu_set_ignition(ignition);

    return 0;
}
