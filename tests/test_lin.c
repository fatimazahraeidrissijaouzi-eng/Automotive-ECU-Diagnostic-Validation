#include <stdio.h>
#include <assert.h>
#include "ecu.h"
#include "lin_bus.h"

static void update_checksum(LIN_Frame *frame)
{
    frame->checksum = lin_checksum(
        frame->pid,
        frame->data,
        frame->length
    );
}

int main(void)
{
    LIN_Frame frame = {0};

    ecu_init();

    assert(lin_make_pid(0x00) == 0x80);
    assert(lin_make_pid(0x10) == 0x50);
    assert(lin_make_pid(0x3C) == 0x3C);

    printf("TC_LIN_01 - PID Parity: PASS\n");

    frame.pid = lin_make_pid(LIN_ID_SPEED);
    frame.length = 2;
    frame.data[0] = 0;
    frame.data[1] = 80;

    update_checksum(&frame);

    assert(frame.checksum == 0x5F);

    printf("TC_LIN_02 - Enhanced Checksum: PASS\n");

    assert(lin_process_frame(&frame) == 0);
    assert(ecu_get_state().vehicle_speed == 80);
    printf("TC_LIN_03 - Speed Message: PASS\n");

    frame.pid = lin_make_pid(LIN_ID_TEMPERATURE);
    frame.data[1] = 90;
    update_checksum(&frame);

    assert(lin_process_frame(&frame) == 0);
    assert(ecu_get_state().engine_temperature == 90);
    printf("TC_LIN_04 - Temperature Message: PASS\n");

    frame.data[1] = 120;
    update_checksum(&frame);

    assert(lin_process_frame(&frame) == 0);
    assert(ecu_get_state().fault_active == 1);
    assert(ecu_get_state().dtc == 0x0217);
    printf("TC_LIN_05 - Overheating: PASS\n");

    frame.pid = lin_make_pid(LIN_ID_IGNITION);
    frame.length = 1;
    frame.data[0] = 1;
    update_checksum(&frame);

    assert(lin_process_frame(&frame) == 0);
    assert(ecu_get_state().ignition == 1);
    printf("TC_LIN_06 - Ignition: PASS\n");

    frame.checksum ^= 0x01;

    assert(lin_process_frame(&frame) == -1);
    assert(ecu_get_state().ignition == 1);
    printf("TC_LIN_07 - Checksum Error: PASS\n");

    frame.pid ^= 0x40;
    update_checksum(&frame);

    assert(lin_process_frame(&frame) == -1);
    printf("TC_LIN_08 - PID Parity Error: PASS\n");

    frame.pid = lin_make_pid(0x20);
    update_checksum(&frame);

    assert(lin_process_frame(&frame) == -2);
    printf("TC_LIN_09 - Unknown ID: PASS\n");

    frame.length = 9;

    assert(lin_process_frame(&frame) == -1);
    printf("TC_LIN_10 - Invalid Length: PASS\n");

    assert(lin_process_frame(NULL) == -1);
    printf("TC_LIN_11 - Null Frame: PASS\n");

    frame.pid = lin_make_pid(LIN_ID_SPEED);
    frame.length = 2;
    frame.data[0] = 0xFF;
    frame.data[1] = 0xFF;
    update_checksum(&frame);

    assert(lin_process_frame(&frame) == -1);
    assert(ecu_get_state().vehicle_speed == 80);
    printf("TC_LIN_12 - Invalid Speed: PASS\n");

    frame.pid = lin_make_pid(LIN_ID_TEMPERATURE);
    frame.data[0] = 0xFF;
    frame.data[1] = 0xEC;
    update_checksum(&frame);

    assert(lin_process_frame(&frame) == 0);
    assert(ecu_get_state().engine_temperature == -20);
    assert(ecu_get_state().fault_active == 0);
    printf("TC_LIN_13 - Negative Temperature: PASS\n");

    frame.data[0] = 0xFF;
    frame.data[1] = 0x01;

    assert(lin_checksum(0x3C, frame.data, 2) == 0xFE);
    printf("TC_LIN_14 - Classic Checksum: PASS\n");

    printf("\nTOTAL: 14/14 LIN TESTS PASSED\n");

    return 0;
}
