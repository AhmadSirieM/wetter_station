#ifndef SHT40_HANDLER_H
#define SHT40_HANDLER_H

#include "all_depend.h"

// Sensor data structure
typedef struct sht40_handler
{
    // Sensor data
    float temperature ;
    float humidity;
    float luminosity;
    float pressure;
    float bat_voltage;
    float bat_precentage;
} sht40_handler_t;




#define I2C_SDA_PIN           GPIO_NUM_6
#define I2C_SCL_PIN           GPIO_NUM_7

// I2C configuration
#define I2C_MASTER_NUM             I2C_NUM_0
#define I2C_MASTER_FREQ_HZ         100000
#define I2C_MASTER_TX_BUF_DISABLE  0
#define I2C_MASTER_RX_BUF_DISABLE  0
#define I2C_MASTER_TIMEOUT_MS      1000

// SHT40 address
#define SHT40_ADDR  0x44
#define BH1750_ADDR 0x23

esp_err_t sht40_i2c_master_init(void);
bool sht40_read_sht40(sht40_handler_t *sensors);
void sht40_init_power_pin(void);
bool sht40_read_BH1750_sensor_Luminosity(sht40_handler_t *sensors);

#endif