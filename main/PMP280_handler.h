#ifndef PMP280_HANDLER_H
#define PMP280_HANDLER_H

#include "all_depend.h"
#include "sht40_handler.h"


esp_err_t bmp280_init(void);
esp_err_t bmp280_read_data(float *temperature, float *pressure);




#endif