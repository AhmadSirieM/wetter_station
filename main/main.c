
#include "all_depend.h"
//#include "mqtt_client.h"

//#include "cJSON.h"


#include "wifi_handler.h"
#include "sht40_handler.h"
#include "mqtt_handler.h"

#define WIFI_MAXIMUM_RETRY  5

// // MQTT Configuration
// #define MQTT_BROKER_URI         "mqtt://192.168.0.225:1883"
// #define MQTT_USERNAME           "ESP32_Temp_Sens"     // for yaml file
// #define MQTT_PASSWORD           "MQTT_101_27"         // for yaml file

// // Device Configuration
// #define DEVICE_NAME        "esp32_sht40"
// #define DEVICE_ID          "esp32_sht40_001"
// #define MANUFACTURER       "DIY"
// #define MODEL              "ESP32 with SHT40"

// // MQTT Topics
// #define TEMP_STATE_TOPIC      "homeassistant/sensor/esp32_sht40/temperature/state"
// #define HUMI_STATE_TOPIC      "homeassistant/sensor/esp32_sht40/humidity/state"
// #define TEMP_CONFIG_TOPIC     "homeassistant/sensor/esp32_sht40/temperature/config"
// #define HUMI_CONFIG_TOPIC     "homeassistant/sensor/esp32_sht40/humidity/config"
// #define AVAILABILITY_TOPIC    "homeassistant/sensor/esp32_sht40/availability"


static const char *TAG = "main";

// Global variables
// static EventGroupHandle_t s_wifi_event_group;
//static esp_mqtt_client_handle_t mqtt_client;
// static int s_retry_num = 0;



// Sensor data
sht40_handler_t sensor_data;





// // MQTT Home Assistant Discovery
// void send_discovery_config(void)
// {
//     // Temperature sensor discovery
//     cJSON *temp_config = cJSON_CreateObject();
//     cJSON *temp_name = cJSON_CreateString("ESP32 SHT40 Temperature");
//     cJSON *temp_device_class = cJSON_CreateString("temperature");
//     cJSON *temp_state_topic = cJSON_CreateString(TEMP_STATE_TOPIC);
//     cJSON *temp_unit = cJSON_CreateString("°C");
//     cJSON *temp_unique_id = cJSON_CreateString("esp32_sht40_temp");
//     cJSON *temp_availability_topic = cJSON_CreateString(AVAILABILITY_TOPIC);
    
//     cJSON_AddItemToObject(temp_config, "name", temp_name);
//     cJSON_AddItemToObject(temp_config, "device_class", temp_device_class);
//     cJSON_AddItemToObject(temp_config, "state_topic", temp_state_topic);
//     cJSON_AddItemToObject(temp_config, "unit_of_measurement", temp_unit);
//     cJSON_AddItemToObject(temp_config, "unique_id", temp_unique_id);
//     cJSON_AddItemToObject(temp_config, "availability_topic", temp_availability_topic);
    
//     // Device info
//     cJSON *temp_device = cJSON_CreateObject();
//     cJSON *identifiers = cJSON_CreateArray();
//     cJSON *identifier = cJSON_CreateString(DEVICE_ID);
//     cJSON_AddItemToArray(identifiers, identifier);
//     cJSON *device_name = cJSON_CreateString("ESP32 SHT40 Sensor");
//     cJSON *model = cJSON_CreateString(MODEL);
//     cJSON *manufacturer = cJSON_CreateString(MANUFACTURER);
    
//     cJSON_AddItemToObject(temp_device, "identifiers", identifiers);
//     cJSON_AddItemToObject(temp_device, "name", device_name);
//     cJSON_AddItemToObject(temp_device, "model", model);
//     cJSON_AddItemToObject(temp_device, "manufacturer", manufacturer);
//     cJSON_AddItemToObject(temp_config, "device", temp_device);
    
//     char *temp_config_string = cJSON_Print(temp_config);
//     esp_mqtt_client_publish(mqtt_client, TEMP_CONFIG_TOPIC, temp_config_string, 0, 0, 1);
//     free(temp_config_string);
//     cJSON_Delete(temp_config);
    
//     // Humidity sensor discovery
//     cJSON *humi_config = cJSON_CreateObject();
//     cJSON *humi_name = cJSON_CreateString("ESP32 SHT40 Humidity");
//     cJSON *humi_device_class = cJSON_CreateString("humidity");
//     cJSON *humi_state_topic = cJSON_CreateString(HUMI_STATE_TOPIC);
//     cJSON *humi_unit = cJSON_CreateString("%");
//     cJSON *humi_unique_id = cJSON_CreateString("esp32_sht40_humi");
//     cJSON *humi_availability_topic = cJSON_CreateString(AVAILABILITY_TOPIC);
    
//     cJSON_AddItemToObject(humi_config, "name", humi_name);
//     cJSON_AddItemToObject(humi_config, "device_class", humi_device_class);
//     cJSON_AddItemToObject(humi_config, "state_topic", humi_state_topic);
//     cJSON_AddItemToObject(humi_config, "unit_of_measurement", humi_unit);
//     cJSON_AddItemToObject(humi_config, "unique_id", humi_unique_id);
//     cJSON_AddItemToObject(humi_config, "availability_topic", humi_availability_topic);
    
//     // Reuse device info
//     cJSON *humi_device = cJSON_CreateObject();
//     cJSON *humi_identifiers = cJSON_CreateArray();
//     cJSON *humi_identifier = cJSON_CreateString(DEVICE_ID);
//     cJSON_AddItemToArray(humi_identifiers, humi_identifier);
//     cJSON *humi_device_name = cJSON_CreateString("ESP32 SHT40 Sensor");
//     cJSON *humi_model = cJSON_CreateString(MODEL);
//     cJSON *humi_manufacturer = cJSON_CreateString(MANUFACTURER);
    
//     cJSON_AddItemToObject(humi_device, "identifiers", humi_identifiers);
//     cJSON_AddItemToObject(humi_device, "name", humi_device_name);
//     cJSON_AddItemToObject(humi_device, "model", humi_model);
//     cJSON_AddItemToObject(humi_device, "manufacturer", humi_manufacturer);
//     cJSON_AddItemToObject(humi_config, "device", humi_device);
    
//     char *humi_config_string = cJSON_Print(humi_config);
//     esp_mqtt_client_publish(mqtt_client, HUMI_CONFIG_TOPIC, humi_config_string, 0, 0, 1);
//     free(humi_config_string);
//     cJSON_Delete(humi_config);
    
//     // Publish availability
//     esp_mqtt_client_publish(mqtt_client, AVAILABILITY_TOPIC, "online", 0, 0, 1);
    
//     ESP_LOGI(TAG, "Discovery configuration sent");
// }

// // MQTT event handler
// static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
// {
//     esp_mqtt_event_handle_t event = event_data;
    
//     switch ((esp_mqtt_event_id_t)event_id) {
//     case MQTT_EVENT_CONNECTED:
//         ESP_LOGI(TAG, "MQTT_EVENT_CONNECTED");
//         send_discovery_config();
//         break;
//     case MQTT_EVENT_DISCONNECTED:
//         ESP_LOGI(TAG, "MQTT_EVENT_DISCONNECTED");
//         esp_mqtt_client_publish(mqtt_client, AVAILABILITY_TOPIC, "offline", 0, 0, 1);
//         break;
//     case MQTT_EVENT_SUBSCRIBED:
//         ESP_LOGI(TAG, "MQTT_EVENT_SUBSCRIBED, msg_id=%d", event->msg_id);
//         break;
//     case MQTT_EVENT_UNSUBSCRIBED:
//         ESP_LOGI(TAG, "MQTT_EVENT_UNSUBSCRIBED, msg_id=%d", event->msg_id);
//         break;
//     case MQTT_EVENT_PUBLISHED:
//         ESP_LOGI(TAG, "MQTT_EVENT_PUBLISHED, msg_id=%d", event->msg_id);
//         break;
//     case MQTT_EVENT_DATA:
//         ESP_LOGI(TAG, "MQTT_EVENT_DATA");
//         break;
//     case MQTT_EVENT_ERROR:
//         ESP_LOGI(TAG, "MQTT_EVENT_ERROR");
//         break;
//     default:
//         ESP_LOGI(TAG, "Other event id:%d", event->event_id);
//         break;
//     }
// }

// // MQTT initialization
// static void mqtt_app_start(void)
// {
//     esp_mqtt_client_config_t mqtt_cfg = {
//         .broker.address.uri = MQTT_BROKER_URI,
//         .credentials.username = MQTT_USERNAME,
//         .credentials.authentication.password = MQTT_PASSWORD,
//         .session.last_will.topic = AVAILABILITY_TOPIC,
//         .session.last_will.msg = "offline",
//         .session.last_will.msg_len = 7,
//         .session.last_will.qos = 0,
//         .session.last_will.retain = true,
//     };

//     mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
//     esp_mqtt_client_register_event(mqtt_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
//     esp_mqtt_client_start(mqtt_client);
// }

// Sensor reading task
void sensor_task(void *pvParameters)
{
    while (1) 
    {
        // Power on sensor
        gpio_set_level(SENSOR_POWER_PIN, 1);
        vTaskDelay(100 / portTICK_PERIOD_MS);
        
        // Read sensor
        if (sht40_read_sht40(&sensor_data)) {
            // // Publish temperature
            // char temp_str[10];
            // snprintf(temp_str, sizeof(temp_str), "%.2f", sensor_data.temperature);
            // esp_mqtt_client_publish(mqtt_client, TEMP_STATE_TOPIC, temp_str, 0, 0, 0);
            
            // // Publish humidity
            // char humi_str[10];
            // snprintf(humi_str, sizeof(humi_str), "%.2f", sensor_data.humidity);
            // esp_mqtt_client_publish(mqtt_client, HUMI_STATE_TOPIC, humi_str, 0, 0, 0);
            mqtt_handler_publish_sensor_data(&sensor_data);
            
            ESP_LOGI(TAG, "Published - Temperature: %.2f°C, Humidity: %.2f%%", sensor_data.temperature, sensor_data.humidity);
        } 
        else 
        {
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

    // initialize power pin
    sht40_init_power_pin();

    // Initialize I2C
    ESP_ERROR_CHECK(sht40_i2c_master_init());
    
    // Initialize WiFi
    wifi_handler_init_sta();
   
    
    // Initialize MQTT
    mqtt_handler_mqtt_app_init();
    
    // Start sensor reading task
    xTaskCreate(sensor_task, "sensor_task", 4096, NULL, 5, NULL);
}