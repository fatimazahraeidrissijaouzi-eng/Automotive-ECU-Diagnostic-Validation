#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "ecu.h"
#include "uds.h"

static UDS_Message request;
static UDS_Message response;

static void send_request(
    uint8_t length,
    uint8_t a,
    uint8_t b,
    uint8_t c,
    uint8_t d)
{
    memset(&request, 0, sizeof(request));

    request.length = length;
    request.data[0] = a;
    request.data[1] = b;
    request.data[2] = c;
    request.data[3] = d;

    assert(uds_process_request(
        &request, &response) == 0);
}

static void check_nrc(uint8_t sid, uint8_t nrc)
{
    assert(response.length == 3);
    assert(response.data[0] == 0x7F);
    assert(response.data[1] == sid);
    assert(response.data[2] == nrc);
}

int main(void)
{
    ecu_init();
    uds_init();

    assert(uds_get_session() == 0x01);
    printf("TC_UDS_01 - Default Session: PASS\n");

    send_request(2, 0x10, 0x03, 0, 0);
    assert(response.length == 6);
    assert(response.data[0] == 0x50);
    assert(uds_get_session() == 0x03);
    printf("TC_UDS_02 - Extended Session: PASS\n");

    send_request(2, 0x10, 0x99, 0, 0);
    check_nrc(0x10, 0x12);
    printf("TC_UDS_03 - Invalid Session: PASS\n");

    send_request(3, 0x22, 0xF1, 0x90, 0);
    assert(response.length == 20);
    assert(response.data[0] == 0x62);
    assert(memcmp(&response.data[3],
           "VIRTUAL0000000001", 17) == 0);
    printf("TC_UDS_04 - ECU Identification: PASS\n");

    ecu_set_speed(120);

    send_request(3, 0x22, 0xF2, 0x00, 0);
    assert(response.data[0] == 0x62);
    assert(response.data[3] == 0);
    assert(response.data[4] == 120);
    printf("TC_UDS_05 - Read Speed: PASS\n");

    ecu_set_temperature(90);

    send_request(3, 0x22, 0xF2, 0x01, 0);
    assert(response.data[0] == 0x62);
    assert(response.data[4] == 90);
    printf("TC_UDS_06 - Read Temperature: PASS\n");

    send_request(3, 0x22, 0xFF, 0xFF, 0);
    check_nrc(0x22, 0x31);
    printf("TC_UDS_07 - Unknown DID: PASS\n");

    send_request(2, 0x22, 0xF2, 0, 0);
    check_nrc(0x22, 0x13);
    printf("TC_UDS_08 - Invalid Length: PASS\n");

    send_request(3, 0x19, 0x02, 0xFF, 0);
    assert(response.length == 3);
    assert(response.data[0] == 0x59);
    printf("TC_UDS_09 - No DTC: PASS\n");

    ecu_set_temperature(120);

    send_request(3, 0x19, 0x02, 0xFF, 0);
    assert(response.length == 7);
    assert(response.data[4] == 0x02);
    assert(response.data[5] == 0x17);
    assert(response.data[6] == 0x09);
    printf("TC_UDS_10 - Read Active DTC: PASS\n");

    send_request(4, 0x14, 0xFF, 0xFF, 0xFF);
    check_nrc(0x14, 0x22);
    printf("TC_UDS_11 - Active Fault Protection: PASS\n");

    ecu_set_temperature(90);

    send_request(3, 0x19, 0x02, 0xFF, 0);
    assert(response.length == 7);
    assert(response.data[6] == 0x08);
    printf("TC_UDS_12 - Stored DTC: PASS\n");

    send_request(4, 0x14, 0xFF, 0xFF, 0xFF);
    assert(response.length == 1);
    assert(response.data[0] == 0x54);
    assert(ecu_get_state().dtc == 0);
    printf("TC_UDS_13 - Clear DTC: PASS\n");

    send_request(2, 0x3E, 0x00, 0, 0);
    assert(response.data[0] == 0x7E);
    printf("TC_UDS_14 - Tester Present: PASS\n");

    send_request(1, 0x99, 0, 0, 0);
    check_nrc(0x99, 0x11);
    printf("TC_UDS_15 - Unsupported Service: PASS\n");

    send_request(2, 0x10, 0x01, 0, 0);
    assert(uds_get_session() == 0x01);
    printf("TC_UDS_16 - Return Default Session: PASS\n");

    send_request(4, 0x14, 0xFF, 0xFF, 0xFF);
    check_nrc(0x14, 0x7F);
    printf("TC_UDS_17 - Session Restriction: PASS\n");

    send_request(2, 0x3E, 0x80, 0, 0);
    assert(response.length == 0);
    printf("TC_UDS_18 - Suppress Response: PASS\n");

    assert(uds_process_request(
        NULL, &response) == -1);
    printf("TC_UDS_19 - Null Request: PASS\n");

    printf("\nTOTAL: 19/19 UDS TESTS PASSED\n");

    return 0;
}
