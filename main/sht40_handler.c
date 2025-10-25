#include "sht40_handler.h"



static const char *TAG = "MQTT_SHT40";

// I2C master initialization
esp_err_t sht40_i2c_master_init(void)
{
    i2c_config_t conf = 
    {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_SDA_PIN,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_io_num = I2C_SCL_PIN,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };
    
    esp_err_t err = i2c_param_config(I2C_MASTER_NUM, &conf);
    if (err != ESP_OK) 
    {
        return err;
    }
    
    return i2c_driver_install(I2C_MASTER_NUM, conf.mode, I2C_MASTER_RX_BUF_DISABLE, I2C_MASTER_TX_BUF_DISABLE, 0);
}


// SHT40 reading function
bool sht40_read_sht40(sht40_handler_t *sensors)
{
    esp_err_t ret;
    uint8_t cmd_data = 0xFD;  // High resolution mode
    uint8_t data[6];
    
    // Send measurement command
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (SHT40_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, cmd_data, true);
    i2c_master_stop(cmd);
    ret = i2c_master_cmd_begin(I2C_MASTER_NUM, cmd, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);
    
    if (ret != ESP_OK) 
    {
        ESP_LOGE(TAG, "Error writing to SHT40: %s", esp_err_to_name(ret));
        return false;
    }
    
    vTaskDelay(10 / portTICK_PERIOD_MS);  // Wait for measurement
    
    // Read measurement data
    cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (SHT40_ADDR << 1) | I2C_MASTER_READ, true);
    i2c_master_read(cmd, data, 6, I2C_MASTER_LAST_NACK);
    i2c_master_stop(cmd);
    ret = i2c_master_cmd_begin(I2C_MASTER_NUM, cmd, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);
    
    if (ret == ESP_OK) {
        //ESP_LOGI(TAG, "SHT40 raw data: %02X %02X %02X %02X %02X %02X", 
          //       data[0], data[1], data[2], data[3], data[4], data[5]);
        
        uint16_t temp_raw = (data[0] << 8) | data[1];
        uint16_t humi_raw = (data[3] << 8) | data[4];
        
        sensors->temperature = -45.0 + 175.0 * temp_raw / 65535.0;
        sensors->humidity = -6.0 + 125.0 * humi_raw / 65535.0;
        
       // ESP_LOGI(TAG, "Temperature: %.2f°C, Humidity: %.2f%%", sensors->temperature, sensors->humidity);
        return true;
    } else {
        ESP_LOGE(TAG, "Error reading SHT40: %s", esp_err_to_name(ret));
        return false;
    }
}


bool sht40_read_BH1750_sensor_Luminosity(sht40_handler_t *sensors)
{
    esp_err_t ret;
    uint8_t data[2];
    i2c_cmd_handle_t cmd;
    
    vTaskDelay(1 / portTICK_PERIOD_MS);
    
    // Power on
    cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (BH1750_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, 0x01, true);
    i2c_master_stop(cmd);
    ret = i2c_master_cmd_begin(I2C_MASTER_NUM, cmd, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Error writing power on to BH1750: %s", esp_err_to_name(ret));
        return false;
    }
    
    // Reset
    cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (BH1750_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, 0x07, true);
    i2c_master_stop(cmd);
    ret = i2c_master_cmd_begin(I2C_MASTER_NUM, cmd, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Error writing reset to BH1750: %s", esp_err_to_name(ret));
        return false;
    }
    
    // Set high resolution mode
    cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (BH1750_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, 0x20, true);
    i2c_master_stop(cmd);
    ret = i2c_master_cmd_begin(I2C_MASTER_NUM, cmd, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Error writing mode to BH1750: %s", esp_err_to_name(ret));
        return false;
    }
    
    vTaskDelay(180 / portTICK_PERIOD_MS);
    
    // Read measurement data
    cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (BH1750_ADDR << 1) | I2C_MASTER_READ, true);
    i2c_master_read(cmd, data, 2, I2C_MASTER_LAST_NACK);
    i2c_master_stop(cmd);
    ret = i2c_master_cmd_begin(I2C_MASTER_NUM, cmd, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);
    
    if (ret == ESP_OK) {
        uint16_t lumin = (data[0] << 8) | data[1];
        sensors->luminosity = (float)lumin / 1.2f;  // Correct calculation
        return true;
    } else {
        ESP_LOGE(TAG, "Error reading BH1750: %s", esp_err_to_name(ret));
        return false;
    }
}


// void sht40_init_power_pin(void)
// {
//     // Configure sensor power pin
//     gpio_config_t io_conf = {
//         .intr_type = GPIO_INTR_DISABLE,
//         .mode = GPIO_MODE_OUTPUT,
//         .pin_bit_mask = (1ULL << SENSOR_POWER_PIN),
//         .pull_down_en = 0,
//         .pull_up_en = 0,
//     };
//     gpio_config(&io_conf);
// }