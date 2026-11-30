#include <stdio.h>
#include <assert.h>
#include "ecu.h"
#include "can_fd.h"

int main(void)
{
    CAN_FD_Frame frame = {0};
    int i;

    const int expected[16] = {
        0, 1, 2, 3, 4, 5, 6, 7,
        8, 12, 16, 20, 24, 32, 48, 64
    };

    ecu_init();

    for (i = 0; i < 16; i++)
        assert(can_fd_payload_length(i) == expected[i]);

    printf("TC_FD_01 - DLC Mapping: PASS\n");

    frame.id = CAN_FD_ID_TELEMETRY;
    frame.dlc = 9;
    frame.brs = 1;
    frame.data[1] = 100;
    frame.data[3] = 90;
    frame.data[4] = 1;

    assert(can_fd_process_frame(&frame) == 0);
    assert(ecu_get_state().vehicle_speed == 100);
    assert(ecu_get_state().engine_temperature == 90);
    assert(ecu_get_state().ignition == 1);

    printf("TC_FD_02 - 12 Byte Frame: PASS\n");

    frame.dlc = 10;
    assert(can_fd_process_frame(&frame) == 0);
    printf("TC_FD_03 - 16 Byte Frame: PASS\n");

    frame.dlc = 13;
    assert(can_fd_process_frame(&frame) == 0);
    printf("TC_FD_04 - 32 Byte Frame: PASS\n");

    frame.dlc = 15;
    assert(can_fd_process_frame(&frame) == 0);
    printf("TC_FD_05 - 64 Byte Frame: PASS\n");

    frame.data[3] = 120;
    assert(can_fd_process_frame(&frame) == 0);
    assert(ecu_get_state().fault_active == 1);
    assert(ecu_get_state().dtc == 0x0217);

    printf("TC_FD_06 - Overheating Detection: PASS\n");

    frame.dlc = 16;
    assert(can_fd_process_frame(&frame) == -1);
    printf("TC_FD_07 - Invalid DLC: PASS\n");

    frame.dlc = 8;
    assert(can_fd_process_frame(&frame) == -1);
    printf("TC_FD_08 - Short Payload: PASS\n");

    frame.dlc = 9;
    frame.id = 0x555;
    assert(can_fd_process_frame(&frame) == -2);
    printf("TC_FD_09 - Unknown ID: PASS\n");

    frame.id = CAN_FD_ID_TELEMETRY;
    frame.brs = 2;
    assert(can_fd_process_frame(&frame) == -1);
    printf("TC_FD_10 - Invalid BRS: PASS\n");

    frame.brs = 1;
    frame.data[0] = 0xFF;
    frame.data[1] = 0xFF;

    assert(can_fd_process_frame(&frame) == -1);
    assert(ecu_get_state().vehicle_speed == 100);

    printf("TC_FD_11 - Invalid Speed: PASS\n");

    assert(can_fd_process_frame(NULL) == -1);
    printf("TC_FD_12 - Null Frame: PASS\n");

    frame.data[0] = 0;
    frame.data[1] = 150;
    frame.data[4] = 5;

    assert(can_fd_process_frame(&frame) == -1);
    assert(ecu_get_state().vehicle_speed == 100);
    assert(ecu_get_state().ignition == 1);

    printf("TC_FD_13 - Invalid Ignition: PASS\n");

    frame.data[4] = 1;
    frame.data[2] = 0xFF;
    frame.data[3] = 0xEC;

    assert(can_fd_process_frame(&frame) == 0);
    assert(ecu_get_state().engine_temperature == -20);
    assert(ecu_get_state().fault_active == 0);

    printf("TC_FD_14 - Negative Temperature: PASS\n");

    printf("\nTOTAL: 14/14 CAN FD TESTS PASSED\n");

    return 0;
}
