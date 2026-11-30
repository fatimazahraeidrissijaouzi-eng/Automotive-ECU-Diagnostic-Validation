#include <stdio.h>
#include <assert.h>
#include "ecu.h"
#include "can_bus.h"

int main(void)
{
    CAN_Frame frame = {0};

    ecu_init();

    frame.id = CAN_ID_SPEED;
    frame.dlc = 2;
    frame.data[0] = 0;
    frame.data[1] = 100;

    assert(can_process_frame(&frame) == 0);
    assert(ecu_get_state().vehicle_speed == 100);
    printf("TC_CAN_01 - Speed Message: PASS\n");

    frame.id = CAN_ID_TEMPERATURE;
    frame.data[1] = 90;

    assert(can_process_frame(&frame) == 0);
    assert(ecu_get_state().engine_temperature == 90);
    printf("TC_CAN_02 - Temperature Message: PASS\n");

    frame.data[1] = 120;

    assert(can_process_frame(&frame) == 0);
    assert(ecu_get_state().fault_active == 1);
    assert(ecu_get_state().dtc == 0x0217);
    printf("TC_CAN_03 - Overheating Message: PASS\n");

    frame.id = CAN_ID_IGNITION;
    frame.dlc = 1;
    frame.data[0] = 1;

    assert(can_process_frame(&frame) == 0);
    assert(ecu_get_state().ignition == 1);
    printf("TC_CAN_04 - Ignition Message: PASS\n");

    frame.id = 0x555;

    assert(can_process_frame(&frame) == -2);
    printf("TC_CAN_05 - Unknown CAN ID: PASS\n");

    frame.id = CAN_ID_SPEED;
    frame.dlc = 9;

    assert(can_process_frame(&frame) == -1);
    printf("TC_CAN_06 - Invalid DLC: PASS\n");

    frame.dlc = 2;
    frame.data[0] = 0xFF;
    frame.data[1] = 0xFF;

    assert(can_process_frame(&frame) == -1);
    assert(ecu_get_state().vehicle_speed == 100);
    printf("TC_CAN_07 - Invalid Speed: PASS\n");

    assert(can_process_frame(NULL) == -1);
    printf("TC_CAN_08 - Null Frame: PASS\n");

    frame.id = CAN_ID_IGNITION;
    frame.dlc = 1;
    frame.data[0] = 5;

    assert(can_process_frame(&frame) == -1);
    assert(ecu_get_state().ignition == 1);
    printf("TC_CAN_09 - Invalid Ignition: PASS\n");

    frame.id = CAN_ID_TEMPERATURE;
    frame.dlc = 2;
    frame.data[0] = 0xFF;
    frame.data[1] = 0xEC;

    assert(can_process_frame(&frame) == 0);
    assert(ecu_get_state().engine_temperature == -20);
    printf("TC_CAN_10 - Negative Temperature: PASS\n");

    printf("\nTOTAL: 10/10 CAN TESTS PASSED\n");

    return 0;
}
