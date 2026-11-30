#include "ecu.h"

static ECU_State ecu;

void ecu_init(void)
{
    ecu.vehicle_speed = 0;
    ecu.engine_temperature = 25;
    ecu.ignition = 0;
    ecu.fault_active = 0;
    ecu.dtc = 0;
}

void ecu_set_speed(uint16_t speed)
{
    ecu.vehicle_speed = speed;
}

void ecu_set_temperature(int16_t temperature)
{
    ecu.engine_temperature = temperature;

    if (temperature > 110) {
        ecu.fault_active = 1;
        ecu.dtc = 0x0217;
    } else {
        ecu.fault_active = 0;
    }
}

void ecu_set_ignition(uint8_t ignition)
{
    ecu.ignition = ignition ? 1 : 0;
}

void ecu_clear_dtc(void)
{
    if (!ecu.fault_active) {
        ecu.dtc = 0;
    }
}

ECU_State ecu_get_state(void)
{
    return ecu;
}
