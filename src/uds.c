#include "uds.h"
#include "ecu.h"
#include <stddef.h>
#include <string.h>

static uint8_t session;

void uds_init(void)
{
    session = UDS_DEFAULT_SESSION;
}

uint8_t uds_get_session(void)
{
    return session;
}

static int negative_response(
    UDS_Message *response,
    uint8_t sid,
    uint8_t nrc)
{
    response->length = 3;
    response->data[0] = 0x7F;
    response->data[1] = sid;
    response->data[2] = nrc;

    return 0;
}

int uds_process_request(
    const UDS_Message *request,
    UDS_Message *response)
{
    uint8_t sid;
    uint16_t did;
    uint16_t value;
    ECU_State state;

    if (request == NULL || response == NULL ||
        request == response)
        return -1;

    memset(response, 0, sizeof(*response));

    if (request->length == 0 ||
        request->length > UDS_MAX_DATA)
        return -1;

    sid = request->data[0];
    state = ecu_get_state();

    switch (sid) {

    case 0x10:

        if (request->length != 2)
            return negative_response(response, sid, 0x13);

        if (request->data[1] != 0x01 &&
            request->data[1] != 0x03)
            return negative_response(response, sid, 0x12);

        session = request->data[1];

        response->length = 6;
        response->data[0] = 0x50;
        response->data[1] = session;
        response->data[2] = 0x00;
        response->data[3] = 0x32;
        response->data[4] = 0x01;
        response->data[5] = 0xF4;

        return 0;

    case 0x22:

        if (request->length != 3)
            return negative_response(response, sid, 0x13);

        did = ((uint16_t)request->data[1] << 8)
              | request->data[2];

        response->data[0] = 0x62;
        response->data[1] = request->data[1];
        response->data[2] = request->data[2];

        switch (did) {

        case 0xF190:

            memcpy(&response->data[3],
                   "VIRTUAL0000000001", 17);

            response->length = 20;
            return 0;

        case 0xF200:
            value = state.vehicle_speed;
            break;

        case 0xF201:
            value = (uint16_t)state.engine_temperature;
            break;

        default:
            return negative_response(response, sid, 0x31);
        }

        response->length = 5;
        response->data[3] = (uint8_t)(value >> 8);
        response->data[4] = (uint8_t)value;

        return 0;

    case 0x19:

        if (request->length != 3)
            return negative_response(response, sid, 0x13);

        if (request->data[1] != 0x02)
            return negative_response(response, sid, 0x12);

        response->data[0] = 0x59;
        response->data[1] = 0x02;
        response->data[2] = 0x09;
        response->length = 3;

        if (state.dtc != 0) {

            uint8_t status = state.fault_active
                             ? 0x09 : 0x08;

            if (status & request->data[2]) {

                response->length = 7;
                response->data[3] =
                    (uint8_t)(state.dtc >> 16);
                response->data[4] =
                    (uint8_t)(state.dtc >> 8);
                response->data[5] =
                    (uint8_t)state.dtc;
                response->data[6] = status;
            }
        }

        return 0;

    case 0x14:

        if (request->length != 4)
            return negative_response(response, sid, 0x13);

        if (session != UDS_EXTENDED_SESSION)
            return negative_response(response, sid, 0x7F);

        if (request->data[1] != 0xFF ||
            request->data[2] != 0xFF ||
            request->data[3] != 0xFF)
            return negative_response(response, sid, 0x31);

        if (state.fault_active)
            return negative_response(response, sid, 0x22);

        ecu_clear_dtc();

        response->length = 1;
        response->data[0] = 0x54;

        return 0;

    case 0x3E:

        if (request->length != 2)
            return negative_response(response, sid, 0x13);

        if (request->data[1] != 0x00 &&
            request->data[1] != 0x80)
            return negative_response(response, sid, 0x12);

        if (request->data[1] == 0x80) {
            response->length = 0;
            return 0;
        }

        response->length = 2;
        response->data[0] = 0x7E;
        response->data[1] = 0x00;

        return 0;

    default:

        return negative_response(response, sid, 0x11);
    }
}
