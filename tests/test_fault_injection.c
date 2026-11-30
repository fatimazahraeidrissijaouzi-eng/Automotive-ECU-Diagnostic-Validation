#include <stdio.h>
#include <assert.h>
#include <string.h>

#include "ecu.h"
#include "can_bus.h"
#include "can_fd.h"
#include "lin_bus.h"
#include "uds.h"

static UDS_Message request;
static UDS_Message response;

static void reset_system(void)
{
    ecu_init();
    uds_init();
}

static void read_dtc(void)
{
    memset(&request, 0, sizeof(request));

    request.length = 3;
    request.data[0] = 0x19;
    request.data[1] = 0x02;
    request.data[2] = 0xFF;

    assert(uds_process_request(
        &request, &response) == 0);
}

int main(void)
{
    CAN_Frame can = {0};
    CAN_FD_Frame fd = {0};
    LIN_Frame lin = {0};

    reset_system();

    /* TC01: CAN overheating injection */

    can.id = CAN_ID_TEMPERATURE;
    can.dlc = 2;
    can.data[1] = 130;

    assert(can_process_frame(&can) == 0);
    assert(ecu_get_state().fault_active == 1);

    read_dtc();

    assert(response.length == 7);
    assert(response.data[4] == 0x02);
    assert(response.data[5] == 0x17);
    assert(response.data[6] == 0x09);

    printf("TC_FI_01 - CAN Fault to UDS: PASS\n");

    /* TC02: CAN FD overheating injection */

    reset_system();

    fd.id = CAN_FD_ID_TELEMETRY;
    fd.dlc = 15;
    fd.brs = 1;
    fd.data[1] = 100;
    fd.data[3] = 140;
    fd.data[4] = 1;

    assert(can_fd_process_frame(&fd) == 0);

    read_dtc();

    assert(response.length == 7);
    assert(response.data[6] == 0x09);

    printf("TC_FI_02 - CAN FD Fault to UDS: PASS\n");

    /* TC03: LIN overheating injection */

    reset_system();

    lin.pid = lin_make_pid(LIN_ID_TEMPERATURE);
    lin.length = 2;
    lin.data[1] = 125;

    lin.checksum = lin_checksum(
        lin.pid, lin.data, lin.length);

    assert(lin_process_frame(&lin) == 0);

    read_dtc();

    assert(response.length == 7);
    assert(response.data[6] == 0x09);

    printf("TC_FI_03 - LIN Fault to UDS: PASS\n");

    /* TC04: Corrupted LIN checksum */

    reset_system();

    lin.checksum ^= 0x01;

    assert(lin_process_frame(&lin) == -1);
    assert(ecu_get_state().engine_temperature == 25);
    assert(ecu_get_state().dtc == 0);

    printf("TC_FI_04 - Corrupted LIN Checksum: PASS\n");

    /* TC05: Corrupted LIN parity */

    lin.pid ^= 0x40;

    lin.checksum = lin_checksum(
        lin.pid, lin.data, lin.length);

    assert(lin_process_frame(&lin) == -1);
    assert(ecu_get_state().engine_temperature == 25);

    printf("TC_FI_05 - Corrupted LIN PID: PASS\n");

    /* TC06: Invalid CAN DLC */

    can.dlc = 15;

    assert(can_process_frame(&can) == -1);
    assert(ecu_get_state().engine_temperature == 25);

    printf("TC_FI_06 - Invalid CAN DLC: PASS\n");

    /* TC07: Invalid CAN FD DLC */

    fd.dlc = 20;

    assert(can_fd_process_frame(&fd) == -1);
    assert(ecu_get_state().vehicle_speed == 0);

    printf("TC_FI_07 - Invalid CAN FD DLC: PASS\n");

    /* TC08: Invalid CAN speed */

    can.id = CAN_ID_SPEED;
    can.dlc = 2;
    can.data[0] = 0xFF;
    can.data[1] = 0xFF;

    assert(can_process_frame(&can) == -1);
    assert(ecu_get_state().vehicle_speed == 0);

    printf("TC_FI_08 - Invalid Speed Injection: PASS\n");

    /* TC09: Invalid CAN temperature */

    can.id = CAN_ID_TEMPERATURE;
    can.data[0] = 0x01;
    can.data[1] = 0x00;

    assert(can_process_frame(&can) == -1);
    assert(ecu_get_state().engine_temperature == 25);

    printf("TC_FI_09 - Invalid Temperature: PASS\n");

    /* TC10: Overheating threshold */

    ecu_set_temperature(110);

    assert(ecu_get_state().fault_active == 0);

    ecu_set_temperature(111);

    assert(ecu_get_state().fault_active == 1);

    printf("TC_FI_10 - Boundary Value Testing: PASS\n");

    /* TC11: Recovery through CAN */

    can.id = CAN_ID_TEMPERATURE;
    can.dlc = 2;
    can.data[0] = 0;
    can.data[1] = 90;

    assert(can_process_frame(&can) == 0);
    assert(ecu_get_state().fault_active == 0);

    read_dtc();

    assert(response.length == 7);
    assert(response.data[6] == 0x08);

    printf("TC_FI_11 - Recovery and DTC Retention: PASS\n");

    /* TC12: Diagnostic session */

    request.length = 2;
    request.data[0] = 0x10;
    request.data[1] = 0x03;

    assert(uds_process_request(
        &request, &response) == 0);

    assert(response.data[0] == 0x50);
    assert(uds_get_session() == 0x03);

    printf("TC_FI_12 - Diagnostic Session: PASS\n");

    /* TC13: Clear stored DTC */

    request.length = 4;
    request.data[0] = 0x14;
    request.data[1] = 0xFF;
    request.data[2] = 0xFF;
    request.data[3] = 0xFF;

    assert(uds_process_request(
        &request, &response) == 0);

    assert(response.length == 1);
    assert(response.data[0] == 0x54);
    assert(ecu_get_state().dtc == 0);

    printf("TC_FI_13 - DTC Clearing: PASS\n");

    /* TC14: Confirm no remaining DTC */

    read_dtc();

    assert(response.length == 3);
    assert(response.data[0] == 0x59);

    printf("TC_FI_14 - Post-Recovery Verification: PASS\n");

    printf("\nTOTAL: 14/14 FAULT INJECTION TESTS PASSED\n");

    return 0;
}
