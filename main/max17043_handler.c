#include "max17043_handler.h"




#define MAX17043_ADDR 0x36

static const char *TAG = "MAX17043_HANDLER";


esp_err_t max17043_read_register(uint8_t reg, uint8_t *data, size_t len) 
{
    return i2c_master_write_read_device(
        I2C_NUM_0,              // your I2C port
        MAX17043_ADDR,
        &reg, 1,                // register address
        data, len,              // read data into buffer
        pdMS_TO_TICKS(100)      // timeout
    );
}
esp_err_t max17043_quickstart(void) 
{
    uint8_t cmd[3] = {0x06, 0x40, 0x00}; // MODE register = 0x06
    return i2c_master_write_to_device(I2C_NUM_0, MAX17043_ADDR, cmd, 3, pdMS_TO_TICKS(100));
}


// get battery Volatge 
float max17043_get_voltage(void) 
{
    uint8_t data[2];
   
    if (max17043_read_register(0x02, data, 2) != ESP_OK) {
        ESP_LOGE(TAG, "Voltage read failed");
        return -1;
    }
    uint16_t raw = (data[0] << 8) | data[1];
    float voltage = (raw >> 4) * 1.25f / 1000.0f;
    
    // Sanity check for valid LiPo range
    if (voltage < 2.5f || voltage > 4.5f) {
        ESP_LOGW(TAG, "Voltage out of valid range: %.3f V", voltage);
        return -1;
    }
    
    return voltage;
}


// get bat state of Charge - bat percentage
float max17043_get_soc(void) 
{
    uint8_t data[2];
    if (max17043_read_register(0x04, data, 2) != ESP_OK) 
    {
        ESP_LOGE(TAG, "SOC read failed");
        return -1;
    }
    
    // Check if voltage is valid first
    float voltage = max17043_get_voltage();
    if (voltage < 3.0f) 
    {
        ESP_LOGW(TAG, "Invalid voltage, SOC unreliable");
        return -1;
    }
    
    float soc = data[0] + (data[1] / 256.0f);
    return soc;
}


esp_err_t max17043_reset(void) 
{
    uint8_t cmd[3] = {0x06, 0x54, 0x00};  // MODE register + reset command
    return i2c_master_write_to_device(I2C_NUM_0, MAX17043_ADDR, cmd, 3, pdMS_TO_TICKS(100));
}



void max17043_init(void)
{
    ESP_LOGI(TAG, "Initializing MAX17043...");
    
    // Read version to verify communication
    uint8_t ver[2];
    if (max17043_read_register(0x08, ver, 2) == ESP_OK) 
    {
        uint16_t version = (ver[0] << 8) | ver[1];
        ESP_LOGI(TAG, "MAX17043 version: 0x%04X", version);
    }
    
    // Soft reset
    max17043_reset();
    vTaskDelay(pdMS_TO_TICKS(200));
    
    // Configure: ATHD = 23 (4% alert), sleep disabled
    uint8_t cfg[3] = {0x0C, 0x97, 0x1C};
    i2c_master_write_to_device(I2C_NUM_0, MAX17043_ADDR, cfg, 3, pdMS_TO_TICKS(100));
    vTaskDelay(pdMS_TO_TICKS(100));
    
    max17043_quickstart();
    vTaskDelay(pdMS_TO_TICKS(200));

    // // Quick-start only if battery voltage is valid
    // float voltage = max17043_get_voltage();

    // if (voltage > 3.0f && voltage < 4.3f) 
    // {
    //     ESP_LOGI(TAG, "Battery detected (%.3fV), performing quick-start", voltage);
    //     max17043_quickstart();
    //     vTaskDelay(pdMS_TO_TICKS(200));
    // } 
    // else 
    // {
    //     ESP_LOGW(TAG, "No valid battery detected, skipping quick-start");
    // }
}


void max17043_init_power_pin(void)
{
    // Configure sensor power pin
    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = (1ULL << SENSOR_POWER_PIN),
        .pull_down_en = 0,
        .pull_up_en = 0,
    };
    gpio_config(&io_conf);
}