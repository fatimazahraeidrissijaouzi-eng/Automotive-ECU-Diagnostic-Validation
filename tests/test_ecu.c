#include <stdio.h>
#include <assert.h>
#include "ecu.h"

int main(void)
{
    ECU_State state;

    ecu_init();
    state = ecu_get_state();

    assert(state.vehicle_speed == 0);
    assert(state.engine_temperature == 25);
    assert(state.ignition == 0);
    assert(state.dtc == 0);
    printf("TC01 - ECU Initialization: PASS\n");

    ecu_set_speed(80);
    assert(ecu_get_state().vehicle_speed == 80);
    printf("TC02 - Vehicle Speed: PASS\n");

    ecu_set_ignition(1);
    assert(ecu_get_state().ignition == 1);
    printf("TC03 - Ignition: PASS\n");

    ecu_set_temperature(90);
    assert(ecu_get_state().fault_active == 0);
    printf("TC04 - Normal Temperature: PASS\n");

    ecu_set_temperature(120);
    assert(ecu_get_state().fault_active == 1);
    assert(ecu_get_state().dtc == 0x0217);
    printf("TC05 - Overheating Detection: PASS\n");

    ecu_clear_dtc();
    assert(ecu_get_state().dtc == 0x0217);
    printf("TC06 - Active Fault Protection: PASS\n");

    ecu_set_temperature(90);
    assert(ecu_get_state().fault_active == 0);
    assert(ecu_get_state().dtc == 0x0217);
    printf("TC07 - DTC Memory: PASS\n");

    ecu_clear_dtc();
    assert(ecu_get_state().dtc == 0);
    printf("TC08 - DTC Clearing: PASS\n");

    printf("\nTOTAL: 8/8 TESTS PASSED\n");

    return 0;
}
