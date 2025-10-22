#include "PMP280_handler.h"



static const char *TAG = "BMP280_HANDLER";

// BMP280 I2C Address (0x76 or 0x77)
#define BMP280_ADDR                 0x76

// BMP280 Registers
#define BMP280_REG_CHIP_ID          0xD0
#define BMP280_REG_RESET            0xE0
#define BMP280_REG_STATUS           0xF3
#define BMP280_REG_CTRL_MEAS        0xF4
#define BMP280_REG_CONFIG           0xF5
#define BMP280_REG_PRESS_MSB        0xF7
#define BMP280_REG_TEMP_MSB         0xFA
#define BMP280_REG_CALIB_START      0x88



// Calibration offset in Pa (adjust this value based on local reference)
// Positive value increases the reading, negative decreases it
#define PRESSURE_OFFSET_PA 2080  // calibrated using nearby weather station data


// Calibration data structure
typedef struct {
    uint16_t dig_T1;
    int16_t  dig_T2;
    int16_t  dig_T3;
    uint16_t dig_P1;
    int16_t  dig_P2;
    int16_t  dig_P3;
    int16_t  dig_P4;
    int16_t  dig_P5;
    int16_t  dig_P6;
    int16_t  dig_P7;
    int16_t  dig_P8;
    int16_t  dig_P9;
} bmp280_calib_data_t;

static bmp280_calib_data_t calib_data;
static int32_t t_fine;



// Write to BMP280 register
esp_err_t bmp280_write_reg(uint8_t reg, uint8_t data)
{
    uint8_t write_buf[2] = {reg, data};
    return i2c_master_write_to_device(I2C_MASTER_NUM, BMP280_ADDR, 
                                      write_buf, sizeof(write_buf), 
                                      I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
}

// Read from BMP280 register
esp_err_t bmp280_read_reg(uint8_t reg, uint8_t *data, size_t len)
{
    return i2c_master_write_read_device(I2C_MASTER_NUM, BMP280_ADDR, 
                                       &reg, 1, data, len, 
                                       I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
}

// Read calibration data
esp_err_t bmp280_read_calibration(void)
{
    uint8_t calib[24];
    esp_err_t ret = bmp280_read_reg(BMP280_REG_CALIB_START, calib, 24);
    
    if (ret == ESP_OK) {
        calib_data.dig_T1 = (calib[1] << 8) | calib[0];
        calib_data.dig_T2 = (calib[3] << 8) | calib[2];
        calib_data.dig_T3 = (calib[5] << 8) | calib[4];
        calib_data.dig_P1 = (calib[7] << 8) | calib[6];
        calib_data.dig_P2 = (calib[9] << 8) | calib[8];
        calib_data.dig_P3 = (calib[11] << 8) | calib[10];
        calib_data.dig_P4 = (calib[13] << 8) | calib[12];
        calib_data.dig_P5 = (calib[15] << 8) | calib[14];
        calib_data.dig_P6 = (calib[17] << 8) | calib[16];
        calib_data.dig_P7 = (calib[19] << 8) | calib[18];
        calib_data.dig_P8 = (calib[21] << 8) | calib[20];
        calib_data.dig_P9 = (calib[23] << 8) | calib[22];
    }
    
    return ret;
}


// Initialize BMP280
esp_err_t bmp280_init(void)
{
    esp_err_t ret;
    uint8_t chip_id;
    
    // Read chip ID
    ret = bmp280_read_reg(BMP280_REG_CHIP_ID, &chip_id, 1);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read chip ID");
        return ret;
    }
    
    if (chip_id != 0x58) {
        ESP_LOGE(TAG, "Wrong chip ID: 0x%02X (expected 0x58)", chip_id);
        return ESP_ERR_INVALID_RESPONSE;
    }
    
    ESP_LOGI(TAG, "BMP280 chip ID: 0x%02X", chip_id);
    
    // Read calibration data
    ret = bmp280_read_calibration();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read calibration data");
        return ret;
    }
    
    // Configure: Normal mode, oversampling x16 for temp and pressure
    ret = bmp280_write_reg(BMP280_REG_CTRL_MEAS, 0xB7);
    if (ret != ESP_OK) return ret;
    
    // Configure: standby time 500ms, filter coefficient 16
    ret = bmp280_write_reg(BMP280_REG_CONFIG, 0x10);
    
    ESP_LOGI(TAG, "BMP280 initialized successfully");
    return ret;
}

// Compensate temperature (returns in 0.01 degrees C)
int32_t bmp280_compensate_temp(int32_t adc_T)
{
    int32_t var1, var2, T;
    
    var1 = ((((adc_T >> 3) - ((int32_t)calib_data.dig_T1 << 1))) * 
            ((int32_t)calib_data.dig_T2)) >> 11;
    var2 = (((((adc_T >> 4) - ((int32_t)calib_data.dig_T1)) * 
              ((adc_T >> 4) - ((int32_t)calib_data.dig_T1))) >> 12) * 
            ((int32_t)calib_data.dig_T3)) >> 14;
    
    t_fine = var1 + var2;
    T = (t_fine * 5 + 128) >> 8;
    
    return T;
}

// Compensate pressure (returns in Pa)
uint32_t bmp280_compensate_press(int32_t adc_P)
{
    int64_t var1, var2, p;
    
    var1 = ((int64_t)t_fine) - 128000;
    var2 = var1 * var1 * (int64_t)calib_data.dig_P6;
    var2 = var2 + ((var1 * (int64_t)calib_data.dig_P5) << 17);
    var2 = var2 + (((int64_t)calib_data.dig_P4) << 35);
    var1 = ((var1 * var1 * (int64_t)calib_data.dig_P3) >> 8) + 
           ((var1 * (int64_t)calib_data.dig_P2) << 12);
    var1 = (((((int64_t)1) << 47) + var1)) * ((int64_t)calib_data.dig_P1) >> 33;
    
    if (var1 == 0) return 0;
    
    p = 1048576 - adc_P;
    p = (((p << 31) - var2) * 3125) / var1;
    var1 = (((int64_t)calib_data.dig_P9) * (p >> 13) * (p >> 13)) >> 25;
    var2 = (((int64_t)calib_data.dig_P8) * p) >> 19;
    p = ((p + var1 + var2) >> 8) + (((int64_t)calib_data.dig_P7) << 4);
    
    return (uint32_t)(p >> 8);
}

// Read temperature and pressure
esp_err_t bmp280_read_data(float *temperature, float *pressure)
{
    uint8_t data[6];
    esp_err_t ret = bmp280_read_reg(BMP280_REG_PRESS_MSB, data, 6);
    
    if (ret != ESP_OK) return ret;
    
    int32_t adc_P = (data[0] << 12) | (data[1] << 4) | (data[2] >> 4);
    int32_t adc_T = (data[3] << 12) | (data[4] << 4) | (data[5] >> 4);
    
    int32_t temp = bmp280_compensate_temp(adc_T);
    uint32_t press = bmp280_compensate_press(adc_P);
    
    *temperature = temp / 100.0f;
    *pressure = (press + PRESSURE_OFFSET_PA) / 100.0f; // Apply calibration and convert to hPa
    
    return ESP_OK;
}