#ifndef MAX17043_HANDLER_H
#define MAX17043_HANDLER_H

#include "all_depend.h"
#include "sht40_handler.h"

// Pin definitions
#define SENSOR_POWER_PIN      GPIO_NUM_10


void max17043_init(void);
float max17043_get_soc(void) ;
float max17043_get_voltage(void) ;
esp_err_t max17043_quickstart(void) ;

void max17043_init_power_pin(void);

#endif