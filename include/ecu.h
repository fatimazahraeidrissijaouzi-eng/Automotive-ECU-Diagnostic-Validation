#ifndef ECU_H
#define ECU_H

#include <stdint.h>

typedef struct {
    uint16_t vehicle_speed;
    int16_t engine_temperature;
    uint8_t ignition;
    uint8_t fault_active;
    uint32_t dtc;
} ECU_State;

void ecu_init(void);
void ecu_set_speed(uint16_t speed);
void ecu_set_temperature(int16_t temperature);
void ecu_set_ignition(uint8_t ignition);
void ecu_clear_dtc(void);
ECU_State ecu_get_state(void);

#endif
