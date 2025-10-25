#include "mqtt_handler.h"


static bool mqtt_connected = false;
static esp_mqtt_client_handle_t mqtt_client;

static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data);
static void send_discovery_config(void);


static const char *TAG = "MQTT_Hnadler";


// MQTT initialization

void mqtt_handler_mqtt_app_init(void)
{
    esp_mqtt_client_config_t mqtt_cfg = 
    {
        .broker.address.uri = MQTT_BROKER_URI,
        .credentials.username = MQTT_USERNAME,
        .credentials.authentication.password = MQTT_PASSWORD,

    };

    mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(mqtt_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(mqtt_client);
}



// MQTT event handler
static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t event = event_data;
    
    switch ((esp_mqtt_event_id_t)event_id) 
    {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT_EVENT_CONNECTED");
        mqtt_connected = true;

        #if ENABLE_OTA_UPDATE
        // Subscribe to OTA trigger topic
        esp_mqtt_client_subscribe(mqtt_client, OTA_TRIGGER_TOPIC, 1);
        ESP_LOGI(TAG, "Subscribed to OTA trigger topic: %s", OTA_TRIGGER_TOPIC);
        #endif

        send_discovery_config();
        esp_mqtt_client_publish(mqtt_client, AVAILABILITY_TOPIC, "online", 0, 1, 1);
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
        #if ENABLE_OTA_UPDATE
            if (strncmp(event->topic, OTA_TRIGGER_TOPIC, event->topic_len) == 0) 
            {
                    if (strncmp(event->data, "true", event->data_len) == 0)
                    {
                        #if ENABLE_DEBUG_LOGS
                        ESP_LOGI(TAG, "OTA trigger received — entering OTA mode");
                        #endif
                        esp_mqtt_client_publish(mqtt_client, OTA_TRIGGER_TOPIC, "false", 0, 1, 1);
                        start_ota_update();
                    }
                }
        #endif        
        break;
    case MQTT_EVENT_ERROR:
        ESP_LOGI(TAG, "MQTT_EVENT_ERROR");
        break;
    default:
        ESP_LOGI(TAG, "Other event id:%d", event->event_id);
        break;
    }
}

bool mqtt_handler_is_connected(void)
{
    return mqtt_connected;
}



// MQTT Home Assistant Discovery
/* This function enables Home Assistant to automatically discover and 
add your ESP32 SHT40 temperature and humidity sensors as entities, 
with all necessary metadata, via MQTT discovery. 
For Home Assistant MQTT Discovery of a sensor, the necessary 
JSON object (discovery payload) should include at least:

Required fields for a sensor:
name: Friendly name of the sensor
state_topic: MQTT topic where sensor publishes its value
unique_id: Unique ID for the entity
device_class: (optional but recommended) e.g., "temperature" or "humidity"
unit_of_measurement: e.g., "°C" or "%"
Recommended device object:
device:
identifiers: Unique identifier(s) for the device (array)
name: Device name
model: Device model
manufacturer: Device manufacturer
Availability (optional but recommended):
availability_topic: MQTT topic for device availability (online/offline)

*/
static void send_discovery_config(void)
{
    // Temperature sensor discovery
    cJSON *temp_config             = cJSON_CreateObject();
    cJSON *temp_name               = cJSON_CreateString("ESP32 SHT40 Temperature");
    cJSON *temp_device_class       = cJSON_CreateString("temperature");
    cJSON *temp_state_topic        = cJSON_CreateString(TEMP_STATE_TOPIC);
    cJSON *temp_unit               = cJSON_CreateString("°C");
    cJSON *temp_unique_id          = cJSON_CreateString("esp32_sht40_temp");


    cJSON_AddItemToObject(temp_config, "name", temp_name);
    cJSON_AddItemToObject(temp_config, "device_class", temp_device_class);
    cJSON_AddItemToObject(temp_config, "state_topic", temp_state_topic);
    cJSON_AddItemToObject(temp_config, "unit_of_measurement", temp_unit);
    cJSON_AddItemToObject(temp_config, "unique_id", temp_unique_id);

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


    cJSON_AddItemToObject(humi_config, "name", humi_name);
    cJSON_AddItemToObject(humi_config, "device_class", humi_device_class);
    cJSON_AddItemToObject(humi_config, "state_topic", humi_state_topic);
    cJSON_AddItemToObject(humi_config, "unit_of_measurement", humi_unit);
    cJSON_AddItemToObject(humi_config, "unique_id", humi_unique_id);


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


    // Lumin sensor discovery
    cJSON *lumin_config = cJSON_CreateObject();
    cJSON *lumin_name = cJSON_CreateString("ESP32 SHT40 Illuminance");  
    cJSON *lumin_device_class = cJSON_CreateString("illuminance");       
    cJSON *lumin_state_topic = cJSON_CreateString(LUMIN_STATE_TOPIC);
    cJSON *lumin_unit = cJSON_CreateString("lx");
    cJSON *lumin_unique_id = cJSON_CreateString("esp32_sht40_lumin");

    
    cJSON_AddItemToObject(lumin_config, "name", lumin_name);
    cJSON_AddItemToObject(lumin_config, "device_class", lumin_device_class);
    cJSON_AddItemToObject(lumin_config, "state_topic", lumin_state_topic);
    cJSON_AddItemToObject(lumin_config, "unit_of_measurement", lumin_unit);
    cJSON_AddItemToObject(lumin_config, "unique_id", lumin_unique_id);


    // Reuse device info
    cJSON *lumin_device = cJSON_CreateObject();
    cJSON *lumin_identifiers = cJSON_CreateArray();
    cJSON *lumin_identifier = cJSON_CreateString(DEVICE_ID);
    cJSON_AddItemToArray(lumin_identifiers, lumin_identifier);
    cJSON *lumin_device_name = cJSON_CreateString("ESP32 SHT40 Sensor");
    cJSON *lumin_model = cJSON_CreateString(MODEL);
    cJSON *lumin_manufacturer = cJSON_CreateString(MANUFACTURER);
    
    cJSON_AddItemToObject(lumin_device, "identifiers", lumin_identifiers);
    cJSON_AddItemToObject(lumin_device, "name", lumin_device_name);
    cJSON_AddItemToObject(lumin_device, "model", lumin_model);
    cJSON_AddItemToObject(lumin_device, "manufacturer", lumin_manufacturer);
    cJSON_AddItemToObject(lumin_config, "device", lumin_device);
    
    char *lumin_config_string = cJSON_Print(lumin_config);
    esp_mqtt_client_publish(mqtt_client, LUMIN_CONFIG_TOPIC, lumin_config_string, 0, 0, 1);
    free(lumin_config_string);
    cJSON_Delete(lumin_config);


    // Pressure sensor discovery
    cJSON *press_config = cJSON_CreateObject();
    cJSON *press_name = cJSON_CreateString("ESP32 SHT40 Pressure");
    cJSON *press_device_class = cJSON_CreateString("pressure");
    cJSON *press_state_topic = cJSON_CreateString(PRESSURE_STATE_TOPIC);
    cJSON *press_unit = cJSON_CreateString("hPa");
    cJSON *press_unique_id = cJSON_CreateString("esp32_sht40_pressure");

    cJSON_AddItemToObject(press_config, "name", press_name);
    cJSON_AddItemToObject(press_config, "device_class", press_device_class);
    cJSON_AddItemToObject(press_config, "state_topic", press_state_topic);
    cJSON_AddItemToObject(press_config, "unit_of_measurement", press_unit);
    cJSON_AddItemToObject(press_config, "unique_id", press_unique_id);


    // Reuse device info
    cJSON *press_device = cJSON_CreateObject();
    cJSON *press_identifiers = cJSON_CreateArray();
    cJSON *press_identifier = cJSON_CreateString(DEVICE_ID);
    cJSON_AddItemToArray(press_identifiers, press_identifier);
    cJSON *press_device_name = cJSON_CreateString("ESP32 SHT40 Sensor");
    cJSON *press_model = cJSON_CreateString(MODEL);
    cJSON *press_manufacturer = cJSON_CreateString(MANUFACTURER);
    
    cJSON_AddItemToObject(press_device, "identifiers", press_identifiers);
    cJSON_AddItemToObject(press_device, "name", press_device_name);
    cJSON_AddItemToObject(press_device, "model", press_model);
    cJSON_AddItemToObject(press_device, "manufacturer", press_manufacturer);
    cJSON_AddItemToObject(press_config, "device", press_device);
    
    char *press_config_string = cJSON_Print(press_config);
    esp_mqtt_client_publish(mqtt_client, PRESSURE_CONFIG_TOPIC, press_config_string, 0, 0, 1);
    free(press_config_string);
    cJSON_Delete(press_config);


    // Battery Voltage sensor discovery
    cJSON *bat_volt_config = cJSON_CreateObject();
    cJSON *bat_volt_name = cJSON_CreateString("ESP32 Battery Voltage");
    cJSON *bat_volt_device_class = cJSON_CreateString("voltage");
    cJSON *bat_volt_state_topic = cJSON_CreateString(BAT_VOLTAGE_STATE_TOPIC);
    cJSON *bat_volt_unit = cJSON_CreateString("V");
    cJSON *bat_volt_unique_id = cJSON_CreateString("esp32_sht40_bat_voltage");

    
    cJSON_AddItemToObject(bat_volt_config, "name", bat_volt_name);
    cJSON_AddItemToObject(bat_volt_config, "device_class", bat_volt_device_class);
    cJSON_AddItemToObject(bat_volt_config, "state_topic", bat_volt_state_topic);
    cJSON_AddItemToObject(bat_volt_config, "unit_of_measurement", bat_volt_unit);
    cJSON_AddItemToObject(bat_volt_config, "unique_id", bat_volt_unique_id);


    // Reuse device info
    cJSON *bat_volt_device = cJSON_CreateObject();
    cJSON *bat_volt_identifiers = cJSON_CreateArray();
    cJSON *bat_volt_identifier = cJSON_CreateString(DEVICE_ID);
    cJSON_AddItemToArray(bat_volt_identifiers, bat_volt_identifier);
    cJSON *bat_volt_device_name = cJSON_CreateString("ESP32 SHT40 Sensor");
    cJSON *bat_volt_model = cJSON_CreateString(MODEL);
    cJSON *bat_volt_manufacturer = cJSON_CreateString(MANUFACTURER);
    
    cJSON_AddItemToObject(bat_volt_device, "identifiers", bat_volt_identifiers);
    cJSON_AddItemToObject(bat_volt_device, "name", bat_volt_device_name);
    cJSON_AddItemToObject(bat_volt_device, "model", bat_volt_model);
    cJSON_AddItemToObject(bat_volt_device, "manufacturer", bat_volt_manufacturer);
    cJSON_AddItemToObject(bat_volt_config, "device", bat_volt_device);
    
    char *bat_volt_config_string = cJSON_Print(bat_volt_config);
    esp_mqtt_client_publish(mqtt_client, BAT_VOLTAGE_CONFIG_TOPIC, bat_volt_config_string, 0, 0, 1);
    free(bat_volt_config_string);
    cJSON_Delete(bat_volt_config);

    // Battery Percentage sensor discovery
    cJSON *bat_pct_config = cJSON_CreateObject();
    cJSON *bat_pct_name = cJSON_CreateString("ESP32 Battery Level");
    cJSON *bat_pct_device_class = cJSON_CreateString("battery");
    cJSON *bat_pct_state_topic = cJSON_CreateString(BAT_PERCENTAGE_STATE_TOPIC);
    cJSON *bat_pct_unit = cJSON_CreateString("%");
    cJSON *bat_pct_unique_id = cJSON_CreateString("esp32_sht40_bat_percentage");
    
    cJSON_AddItemToObject(bat_pct_config, "name", bat_pct_name);
    cJSON_AddItemToObject(bat_pct_config, "device_class", bat_pct_device_class);
    cJSON_AddItemToObject(bat_pct_config, "state_topic", bat_pct_state_topic);
    cJSON_AddItemToObject(bat_pct_config, "unit_of_measurement", bat_pct_unit);
    cJSON_AddItemToObject(bat_pct_config, "unique_id", bat_pct_unique_id);

    // Reuse device info
    cJSON *bat_pct_device = cJSON_CreateObject();
    cJSON *bat_pct_identifiers = cJSON_CreateArray();
    cJSON *bat_pct_identifier = cJSON_CreateString(DEVICE_ID);
    cJSON_AddItemToArray(bat_pct_identifiers, bat_pct_identifier);
    cJSON *bat_pct_device_name = cJSON_CreateString("ESP32 SHT40 Sensor");
    cJSON *bat_pct_model = cJSON_CreateString(MODEL);
    cJSON *bat_pct_manufacturer = cJSON_CreateString(MANUFACTURER);
    
    cJSON_AddItemToObject(bat_pct_device, "identifiers", bat_pct_identifiers);
    cJSON_AddItemToObject(bat_pct_device, "name", bat_pct_device_name);
    cJSON_AddItemToObject(bat_pct_device, "model", bat_pct_model);
    cJSON_AddItemToObject(bat_pct_device, "manufacturer", bat_pct_manufacturer);
    cJSON_AddItemToObject(bat_pct_config, "device", bat_pct_device);
    
    char *bat_pct_config_string = cJSON_Print(bat_pct_config);
    esp_mqtt_client_publish(mqtt_client, BAT_PERCENTAGE_CONFIG_TOPIC, bat_pct_config_string, 0, 0, 1);
    free(bat_pct_config_string);
    cJSON_Delete(bat_pct_config);

    #if ENABLE_OTA_UPDATE
        // for OTA update triger
        cJSON *ota_cfg = cJSON_CreateObject();
        cJSON_AddStringToObject(ota_cfg, "name", "ESP32 OTA Update");
        cJSON_AddStringToObject(ota_cfg, "unique_id", "esp32_sht40_ota_trigger");
        cJSON_AddStringToObject(ota_cfg, "command_topic", OTA_TRIGGER_TOPIC);
        cJSON_AddStringToObject(ota_cfg, "payload_press", "true");
        cJSON_AddStringToObject(ota_cfg, "icon", "mdi:update");
        cJSON_AddStringToObject(ota_cfg, "entity_category", "diagnostic");
        cJSON_AddStringToObject(ota_cfg, "retain", "true");

        // Attach to same device info if you have one
        cJSON *device = cJSON_CreateObject();
        cJSON_AddStringToObject(device, "identifiers", DEVICE_ID);
        cJSON_AddStringToObject(device, "name", "ESP32 SHT40 Sensor");
        cJSON_AddStringToObject(device, "model", MODEL);
        cJSON_AddStringToObject(device, "manufacturer", MANUFACTURER);
        cJSON_AddItemToObject(ota_cfg, "device", device);

        char *ota_cfg_str = cJSON_Print(ota_cfg);
        esp_mqtt_client_publish(mqtt_client, OTA_TRIGGER_CONFIG_TOPIC, ota_cfg_str, 0, 0, 1);

        free(ota_cfg_str);
        cJSON_Delete(ota_cfg);

        // Software version discovery
       // Software version discovery
        cJSON *sw_version_config = cJSON_CreateObject();
        cJSON *sw_version_device = cJSON_CreateObject();

        // Device info
        cJSON *sw_device_identifiers = cJSON_CreateArray();
        cJSON_AddItemToArray(sw_device_identifiers, cJSON_CreateString(DEVICE_ID));
        cJSON_AddItemToObject(sw_version_device, "identifiers", sw_device_identifiers);
        cJSON_AddItemToObject(sw_version_device, "name", cJSON_CreateString("ESP32 SHT40 Sensor"));
        cJSON_AddItemToObject(sw_version_device, "model", cJSON_CreateString(MODEL));
        cJSON_AddItemToObject(sw_version_device, "manufacturer", cJSON_CreateString(MANUFACTURER));

        // Sensor config
        cJSON_AddItemToObject(sw_version_config, "name", cJSON_CreateString("ESP32 Software Version"));
        cJSON_AddItemToObject(sw_version_config, "state_topic", cJSON_CreateString(SW_VERSION_STATE_TOPIC));
        cJSON_AddItemToObject(sw_version_config, "unique_id", cJSON_CreateString("esp32_sht40_sw_version"));
        cJSON_AddItemToObject(sw_version_config, "icon", cJSON_CreateString("mdi:chip"));
        cJSON_AddItemToObject(sw_version_config, "entity_category", cJSON_CreateString("diagnostic"));
        cJSON_AddItemToObject(sw_version_config, "device", sw_version_device);

        // Publish discovery config
        char *sw_version_config_str = cJSON_Print(sw_version_config);
        esp_mqtt_client_publish(mqtt_client, SW_VERSION_CONFIG_TOPIC, sw_version_config_str, 0, 1, 1);
        free(sw_version_config_str);
        cJSON_Delete(sw_version_config);
    
    #endif
    #if ENABLE_DEBUG_LOGS
    ESP_LOGI(TAG, "Discovery configuration sent");
    #endif
}

bool mqtt_handler_publish_sensor_data(sht40_handler_t *sensor_data)
{
    char temp_str[10];
    int issuccess = -1;

    if (mqtt_connected) 
    {
        // Publish temperature
        snprintf(temp_str, sizeof(temp_str), "%.2f", sensor_data->temperature);
        issuccess = esp_mqtt_client_publish(mqtt_client, TEMP_STATE_TOPIC, temp_str, 0, 0, 0);
        #if ENABLE_DEBUG_LOGS
        ESP_LOGI(TAG, "Published temperature status: %i", issuccess); 
        #endif
        if (issuccess != 0)
        {
            return false;
        }
        
        // Publish humidity
        char humi_str[10];
        snprintf(humi_str, sizeof(humi_str), "%.2f", sensor_data->humidity);
        issuccess = esp_mqtt_client_publish(mqtt_client, HUMI_STATE_TOPIC, humi_str, 0, 0, 0);
        #if ENABLE_DEBUG_LOGS
        ESP_LOGI(TAG, "Published Humi status: %i", issuccess); 
        #endif
        if (issuccess != 0)
        {
            return false;
        }
        
        // Publish luminosity
        char lumin_str[15];
        snprintf(lumin_str, sizeof(lumin_str), "%.3f", sensor_data->luminosity);
        issuccess = esp_mqtt_client_publish(mqtt_client, LUMIN_STATE_TOPIC, lumin_str, 0, 0, 0);
        #if ENABLE_DEBUG_LOGS
        ESP_LOGI(TAG, "Published lumin status: %i", issuccess); 
        #endif
        if (issuccess != 0)
        {
            return false;
        }

        // Publish pressure
        char pressure_str[15];
        snprintf(pressure_str, sizeof(pressure_str), "%.2f", sensor_data->pressure);
        issuccess = esp_mqtt_client_publish(mqtt_client, PRESSURE_STATE_TOPIC, pressure_str, 0, 0, 0);
        #if ENABLE_DEBUG_LOGS
        ESP_LOGI(TAG, "Published pressure status: %i", issuccess); 
        #endif
        if (issuccess != 0)
        {
            return false;
        }

        // Publish battery voltage
        char bat_volt_str[10];
        snprintf(bat_volt_str, sizeof(bat_volt_str), "%.2f", sensor_data->bat_voltage);
        issuccess = esp_mqtt_client_publish(mqtt_client, BAT_VOLTAGE_STATE_TOPIC, bat_volt_str, 0, 0, 0);
        #if ENABLE_DEBUG_LOGS
        ESP_LOGI(TAG, "Published bat_volt status: %i", issuccess); 
        #endif
        if (issuccess != 0)
        {
            return false;
        }

        // Publish battery percentage
        char bat_pct_str[10];
        snprintf(bat_pct_str, sizeof(bat_pct_str), "%.2f", sensor_data->bat_precentage);
        issuccess = esp_mqtt_client_publish(mqtt_client, BAT_PERCENTAGE_STATE_TOPIC, bat_pct_str, 0, 0, 0);
        #if ENABLE_DEBUG_LOGS
        ESP_LOGI(TAG, "Published bat_pct status: %i", issuccess); 
        #endif
        if (issuccess != 0)
        {
            return false;
        }
        #if ENABLE_OTA_UPDATE
            // Publish software version using the same style as battery percentage
            char sw_version_str[20];
            snprintf(sw_version_str, sizeof(sw_version_str), "%s", SOFTWARE_VERSION);

            int issuccess = esp_mqtt_client_publish(mqtt_client, SW_VERSION_STATE_TOPIC, sw_version_str, 0, 0, 0);
            #if ENABLE_DEBUG_LOGS
            ESP_LOGI(TAG, "Published software version status: %i", issuccess);
            #endif
            if (issuccess != 0)
            {
                return false;
            }
        #endif
    } 
    else 
    {
        ESP_LOGW(TAG, "MQTT not connected, skipping publish");
    }
    return true;
}

// Also add a clean disconnect function to your header and call it before deep sleep or restart
void mqtt_handler_disconnect(void)
{
    if (mqtt_connected) {
        // Publish offline status before disconnecting
        esp_mqtt_client_publish(mqtt_client, AVAILABILITY_TOPIC, "offline", 0, 1, 1);
        
        // Give some time for the message to be sent
        vTaskDelay(pdMS_TO_TICKS(100));
        
        esp_mqtt_client_stop(mqtt_client);
        esp_mqtt_client_destroy(mqtt_client);
        mqtt_connected = false;
        #if ENABLE_DEBUG_LOGS
        ESP_LOGI(TAG, "MQTT client disconnected cleanly");
        #endif
    }
}


