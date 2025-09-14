
#include "all_depend.h"
#include "mqtt_client.h"

#include "cJSON.h"


#include "wifi_handler.h"

#include "sht40_handler.h"

#define WIFI_MAXIMUM_RETRY  5

// MQTT Configuration
#define MQTT_BROKER_URI         "mqtt://192.168.0.225:1883"
#define MQTT_USERNAME           "ESP32_Temp_Sens"     // for yaml file
#define MQTT_PASSWORD           "MQTT_101_27"         // for yaml file

// Device Configuration
#define DEVICE_NAME        "esp32_sht40"
#define DEVICE_ID          "esp32_sht40_001"
#define MANUFACTURER       "DIY"
#define MODEL              "ESP32 with SHT40"

// MQTT Topics
#define TEMP_STATE_TOPIC      "homeassistant/sensor/esp32_sht40/temperature/state"
#define HUMI_STATE_TOPIC      "homeassistant/sensor/esp32_sht40/humidity/state"
#define TEMP_CONFIG_TOPIC     "homeassistant/sensor/esp32_sht40/temperature/config"
#define HUMI_CONFIG_TOPIC     "homeassistant/sensor/esp32_sht40/humidity/config"
#define AVAILABILITY_TOPIC    "homeassistant/sensor/esp32_sht40/availability"

// // Pin definitions
// #define SENSOR_POWER_PIN      GPIO_NUM_10
// #define I2C_SDA_PIN           GPIO_NUM_6
// #define I2C_SCL_PIN           GPIO_NUM_7


// // I2C configuration
// #define I2C_MASTER_NUM             I2C_NUM_0
// #define I2C_MASTER_FREQ_HZ         100000
// #define I2C_MASTER_TX_BUF_DISABLE  0
// #define I2C_MASTER_RX_BUF_DISABLE  0
//#define I2C_MASTER_TIMEOUT_MS      1000

// // SHT40 address
// #define SHT40_ADDR 0x44

static const char *TAG = "main";

// Global variables
static EventGroupHandle_t s_wifi_event_group;
static esp_mqtt_client_handle_t mqtt_client;
static int s_retry_num = 0;

#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

// Sensor data

sht40_handler_t sensor_data;



// // I2C master initialization
// esp_err_t i2c_master_init(void)
// {
//     i2c_config_t conf = 
//     {
//         .mode = I2C_MODE_MASTER,
//         .sda_io_num = I2C_SDA_PIN,
//         .sda_pullup_en = GPIO_PULLUP_ENABLE,
//         .scl_io_num = I2C_SCL_PIN,
//         .scl_pullup_en = GPIO_PULLUP_ENABLE,
//         .master.clk_speed = I2C_MASTER_FREQ_HZ,
//     };
    
//     esp_err_t err = i2c_param_config(I2C_MASTER_NUM, &conf);
//     if (err != ESP_OK) 
//     {
//         return err;
//     }
    
//     return i2c_driver_install(I2C_MASTER_NUM, conf.mode, I2C_MASTER_RX_BUF_DISABLE, I2C_MASTER_TX_BUF_DISABLE, 0);
// }

// // SHT40 reading function
// static bool read_sht40(void)
// {
//     esp_err_t ret;
//     uint8_t cmd_data = 0xFD;  // High resolution mode
//     uint8_t data[6];
    
//     // Send measurement command
//     i2c_cmd_handle_t cmd = i2c_cmd_link_create();
//     i2c_master_start(cmd);
//     i2c_master_write_byte(cmd, (SHT40_ADDR << 1) | I2C_MASTER_WRITE, true);
//     i2c_master_write_byte(cmd, cmd_data, true);
//     i2c_master_stop(cmd);
//     ret = i2c_master_cmd_begin(I2C_MASTER_NUM, cmd, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
//     i2c_cmd_link_delete(cmd);
    
//     if (ret != ESP_OK) {
//         ESP_LOGE(TAG, "Error writing to SHT40: %s", esp_err_to_name(ret));
//         return false;
//     }
    
//     vTaskDelay(10 / portTICK_PERIOD_MS);  // Wait for measurement
    
//     // Read measurement data
//     cmd = i2c_cmd_link_create();
//     i2c_master_start(cmd);
//     i2c_master_write_byte(cmd, (SHT40_ADDR << 1) | I2C_MASTER_READ, true);
//     i2c_master_read(cmd, data, 6, I2C_MASTER_LAST_NACK);
//     i2c_master_stop(cmd);
//     ret = i2c_master_cmd_begin(I2C_MASTER_NUM, cmd, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
//     i2c_cmd_link_delete(cmd);
    
//     if (ret == ESP_OK) {
//         ESP_LOGI(TAG, "SHT40 raw data: %02X %02X %02X %02X %02X %02X", 
//                  data[0], data[1], data[2], data[3], data[4], data[5]);
        
//         uint16_t temp_raw = (data[0] << 8) | data[1];
//         uint16_t humi_raw = (data[3] << 8) | data[4];
        
//         temperature = -45.0 + 175.0 * temp_raw / 65535.0;
//         humidity = -6.0 + 125.0 * humi_raw / 65535.0;
        
//         ESP_LOGI(TAG, "Temperature: %.2f°C, Humidity: %.2f%%", temperature, humidity);
//         return true;
//     } else {
//         ESP_LOGE(TAG, "Error reading SHT40: %s", esp_err_to_name(ret));
//         return false;
//     }
// }

// WiFi event handler
static void event_handler(void* arg, esp_event_base_t event_base,
                         int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        if (s_retry_num < WIFI_MAXIMUM_RETRY) {
            esp_wifi_connect();
            s_retry_num++;
            ESP_LOGI(TAG, "retry to connect to the AP");
        } else {
            xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
        }
        ESP_LOGI(TAG,"connect to the AP fail");
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "got ip:" IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}



// MQTT Home Assistant Discovery
void send_discovery_config(void)
{
    // Temperature sensor discovery
    cJSON *temp_config = cJSON_CreateObject();
    cJSON *temp_name = cJSON_CreateString("ESP32 SHT40 Temperature");
    cJSON *temp_device_class = cJSON_CreateString("temperature");
    cJSON *temp_state_topic = cJSON_CreateString(TEMP_STATE_TOPIC);
    cJSON *temp_unit = cJSON_CreateString("°C");
    cJSON *temp_unique_id = cJSON_CreateString("esp32_sht40_temp");
    cJSON *temp_availability_topic = cJSON_CreateString(AVAILABILITY_TOPIC);
    
    cJSON_AddItemToObject(temp_config, "name", temp_name);
    cJSON_AddItemToObject(temp_config, "device_class", temp_device_class);
    cJSON_AddItemToObject(temp_config, "state_topic", temp_state_topic);
    cJSON_AddItemToObject(temp_config, "unit_of_measurement", temp_unit);
    cJSON_AddItemToObject(temp_config, "unique_id", temp_unique_id);
    cJSON_AddItemToObject(temp_config, "availability_topic", temp_availability_topic);
    
    // Device info
    cJSON *temp_device = cJSON_CreateObject();
    cJSON *identifiers = cJSON_CreateArray();
    cJSON *identifier = cJSON_CreateString(DEVICE_ID);
    cJSON_AddItemToArray(identifiers, identifier);
    cJSON *device_name = cJSON_CreateString("ESP32 SHT40 Sensor");
    cJSON *model = cJSON_CreateString(MODEL);
    cJSON *manufacturer = cJSON_CreateString(MANUFACTURER);
    
    cJSON_AddItemToObject(temp_device, "identifiers", identifiers);
    cJSON_AddItemToObject(temp_device, "name", device_name);
    cJSON_AddItemToObject(temp_device, "model", model);
    cJSON_AddItemToObject(temp_device, "manufacturer", manufacturer);
    cJSON_AddItemToObject(temp_config, "device", temp_device);
    
    char *temp_config_string = cJSON_Print(temp_config);
    esp_mqtt_client_publish(mqtt_client, TEMP_CONFIG_TOPIC, temp_config_string, 0, 0, 1);
    free(temp_config_string);
    cJSON_Delete(temp_config);
    
    // Humidity sensor discovery
    cJSON *humi_config = cJSON_CreateObject();
    cJSON *humi_name = cJSON_CreateString("ESP32 SHT40 Humidity");
    cJSON *humi_device_class = cJSON_CreateString("humidity");
    cJSON *humi_state_topic = cJSON_CreateString(HUMI_STATE_TOPIC);
    cJSON *humi_unit = cJSON_CreateString("%");
    cJSON *humi_unique_id = cJSON_CreateString("esp32_sht40_humi");
    cJSON *humi_availability_topic = cJSON_CreateString(AVAILABILITY_TOPIC);
    
    cJSON_AddItemToObject(humi_config, "name", humi_name);
    cJSON_AddItemToObject(humi_config, "device_class", humi_device_class);
    cJSON_AddItemToObject(humi_config, "state_topic", humi_state_topic);
    cJSON_AddItemToObject(humi_config, "unit_of_measurement", humi_unit);
    cJSON_AddItemToObject(humi_config, "unique_id", humi_unique_id);
    cJSON_AddItemToObject(humi_config, "availability_topic", humi_availability_topic);
    
    // Reuse device info
    cJSON *humi_device = cJSON_CreateObject();
    cJSON *humi_identifiers = cJSON_CreateArray();
    cJSON *humi_identifier = cJSON_CreateString(DEVICE_ID);
    cJSON_AddItemToArray(humi_identifiers, humi_identifier);
    cJSON *humi_device_name = cJSON_CreateString("ESP32 SHT40 Sensor");
    cJSON *humi_model = cJSON_CreateString(MODEL);
    cJSON *humi_manufacturer = cJSON_CreateString(MANUFACTURER);
    
    cJSON_AddItemToObject(humi_device, "identifiers", humi_identifiers);
    cJSON_AddItemToObject(humi_device, "name", humi_device_name);
    cJSON_AddItemToObject(humi_device, "model", humi_model);
    cJSON_AddItemToObject(humi_device, "manufacturer", humi_manufacturer);
    cJSON_AddItemToObject(humi_config, "device", humi_device);
    
    char *humi_config_string = cJSON_Print(humi_config);
    esp_mqtt_client_publish(mqtt_client, HUMI_CONFIG_TOPIC, humi_config_string, 0, 0, 1);
    free(humi_config_string);
    cJSON_Delete(humi_config);
    
    // Publish availability
    esp_mqtt_client_publish(mqtt_client, AVAILABILITY_TOPIC, "online", 0, 0, 1);
    
    ESP_LOGI(TAG, "Discovery configuration sent");
}

// MQTT event handler
static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t event = event_data;
    
    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT_EVENT_CONNECTED");
        send_discovery_config();
        break;
    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGI(TAG, "MQTT_EVENT_DISCONNECTED");
        esp_mqtt_client_publish(mqtt_client, AVAILABILITY_TOPIC, "offline", 0, 0, 1);
        break;
    case MQTT_EVENT_SUBSCRIBED:
        ESP_LOGI(TAG, "MQTT_EVENT_SUBSCRIBED, msg_id=%d", event->msg_id);
        break;
    case MQTT_EVENT_UNSUBSCRIBED:
        ESP_LOGI(TAG, "MQTT_EVENT_UNSUBSCRIBED, msg_id=%d", event->msg_id);
        break;
    case MQTT_EVENT_PUBLISHED:
        ESP_LOGI(TAG, "MQTT_EVENT_PUBLISHED, msg_id=%d", event->msg_id);
        break;
    case MQTT_EVENT_DATA:
        ESP_LOGI(TAG, "MQTT_EVENT_DATA");
        break;
    case MQTT_EVENT_ERROR:
        ESP_LOGI(TAG, "MQTT_EVENT_ERROR");
        break;
    default:
        ESP_LOGI(TAG, "Other event id:%d", event->event_id);
        break;
    }
}

// MQTT initialization
static void mqtt_app_start(void)
{
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = MQTT_BROKER_URI,
        .credentials.username = MQTT_USERNAME,
        .credentials.authentication.password = MQTT_PASSWORD,
        .session.last_will.topic = AVAILABILITY_TOPIC,
        .session.last_will.msg = "offline",
        .session.last_will.msg_len = 7,
        .session.last_will.qos = 0,
        .session.last_will.retain = true,
    };

    mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(mqtt_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(mqtt_client);
}

// Sensor reading task
void sensor_task(void *pvParameters)
{
    while (1) {
        // Power on sensor
        gpio_set_level(SENSOR_POWER_PIN, 1);
        vTaskDelay(100 / portTICK_PERIOD_MS);
        
        // Read sensor
        if (sht40_read_sht40(&sensor_data)) {
            // Publish temperature
            char temp_str[10];
            snprintf(temp_str, sizeof(temp_str), "%.2f", sensor_data.temperature);
            esp_mqtt_client_publish(mqtt_client, TEMP_STATE_TOPIC, temp_str, 0, 0, 0);
            
            // Publish humidity
            char humi_str[10];
            snprintf(humi_str, sizeof(humi_str), "%.2f", sensor_data.humidity);
            esp_mqtt_client_publish(mqtt_client, HUMI_STATE_TOPIC, humi_str, 0, 0, 0);
            
            ESP_LOGI(TAG, "Published - Temperature: %.2f°C, Humidity: %.2f%%", sensor_data.temperature, sensor_data.humidity);
        } else {
            ESP_LOGE(TAG, "Failed to read SHT40 sensor");
        }
        
        // Power off sensor
        gpio_set_level(SENSOR_POWER_PIN, 0);
        
        // Wait 30 seconds before next reading
        vTaskDelay(30000 / portTICK_PERIOD_MS);
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "Starting ESP32 SHT40 MQTT sensor");

    // Initialize NVS
    wifi_handler_init_NVM();



    // // Configure sensor power pin
    // gpio_config_t io_conf = {
    //     .intr_type = GPIO_INTR_DISABLE,
    //     .mode = GPIO_MODE_OUTPUT,
    //     .pin_bit_mask = (1ULL << SENSOR_POWER_PIN),
    //     .pull_down_en = 0,
    //     .pull_up_en = 0,
    // };
    // gpio_config(&io_conf);
    
    // initialize power pin
    sht40_init_power_pin();

    // Initialize I2C
    ESP_ERROR_CHECK(sht40_i2c_master_init());
    
    // Initialize WiFi
    wifi_handler_init_sta();
   
    
    // Initialize MQTT
    mqtt_app_start();
    
    // Start sensor reading task
    xTaskCreate(sensor_task, "sensor_task", 4096, NULL, 5, NULL);
}