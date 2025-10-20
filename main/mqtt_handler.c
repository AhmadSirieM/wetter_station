#include "mqtt_handler.h"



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
        .session.last_will.topic = AVAILABILITY_TOPIC,
        .session.last_will.msg = "offline",
        .session.last_will.msg_len = 7,
        .session.last_will.qos = 1,
        .session.last_will.retain = true,
    };

    mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(mqtt_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(mqtt_client);
}

static bool mqtt_connected = false;
// MQTT event handler
static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t event = event_data;
    
    switch ((esp_mqtt_event_id_t)event_id) 
    {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT_EVENT_CONNECTED");
        mqtt_connected = true;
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
    cJSON *temp_availability_topic = cJSON_CreateString(AVAILABILITY_TOPIC);

    // Add payload_available and payload_not_available for better control
    cJSON *temp_payload_available = cJSON_CreateString("online");
    cJSON *temp_payload_not_available = cJSON_CreateString("offline");
    
    cJSON_AddItemToObject(temp_config, "name", temp_name);
    cJSON_AddItemToObject(temp_config, "device_class", temp_device_class);
    cJSON_AddItemToObject(temp_config, "state_topic", temp_state_topic);
    cJSON_AddItemToObject(temp_config, "unit_of_measurement", temp_unit);
    cJSON_AddItemToObject(temp_config, "unique_id", temp_unique_id);
    cJSON_AddItemToObject(temp_config, "availability_topic", temp_availability_topic);
    cJSON_AddItemToObject(temp_config, "payload_available", temp_payload_available);
    cJSON_AddItemToObject(temp_config, "payload_not_available", temp_payload_not_available);
    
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

    // Add availability payloads for humidity
    cJSON *humi_payload_available = cJSON_CreateString("online");
    cJSON *humi_payload_not_available = cJSON_CreateString("offline");
    
    cJSON_AddItemToObject(humi_config, "name", humi_name);
    cJSON_AddItemToObject(humi_config, "device_class", humi_device_class);
    cJSON_AddItemToObject(humi_config, "state_topic", humi_state_topic);
    cJSON_AddItemToObject(humi_config, "unit_of_measurement", humi_unit);
    cJSON_AddItemToObject(humi_config, "unique_id", humi_unique_id);
    cJSON_AddItemToObject(humi_config, "availability_topic", humi_availability_topic);
    cJSON_AddItemToObject(humi_config, "payload_available", humi_payload_available);
    cJSON_AddItemToObject(humi_config, "payload_not_available", humi_payload_not_available);
    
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
    cJSON *lumin_availability_topic = cJSON_CreateString(AVAILABILITY_TOPIC);

    // Add availability payloads for luminosity
    cJSON *lumin_payload_available = cJSON_CreateString("online");
    cJSON *lumin_payload_not_available = cJSON_CreateString("offline");

    
    cJSON_AddItemToObject(lumin_config, "name", lumin_name);
    cJSON_AddItemToObject(lumin_config, "device_class", lumin_device_class);
    cJSON_AddItemToObject(lumin_config, "state_topic", lumin_state_topic);
    cJSON_AddItemToObject(lumin_config, "unit_of_measurement", lumin_unit);
    cJSON_AddItemToObject(lumin_config, "unique_id", lumin_unique_id);
    cJSON_AddItemToObject(lumin_config, "availability_topic", lumin_availability_topic);
    cJSON_AddItemToObject(lumin_config, "payload_available", lumin_payload_available);
    cJSON_AddItemToObject(lumin_config, "payload_not_available", lumin_payload_not_available);
    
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
    
    // Publish availability
    esp_mqtt_client_publish(mqtt_client, AVAILABILITY_TOPIC, "online", 0, 0, 1);
    
    ESP_LOGI(TAG, "Discovery configuration sent");
}

bool mqtt_handler_publish_sensor_data(sht40_handler_t *sensor_data)
{
    // Publish temperature
    char temp_str[10];
    int issuccess = -1;

    // In your publish function
    if (mqtt_connected) 
    {
       snprintf(temp_str, sizeof(temp_str), "%.2f", sensor_data->temperature);
       issuccess = esp_mqtt_client_publish(mqtt_client, TEMP_STATE_TOPIC, temp_str, 0, 0, 0);
       ESP_LOGI(TAG, "Published temperature status: %i", issuccess); 
       if (issuccess != 0)
        {
            return false;
        }
        // Publish humidity
        char humi_str[10];
        snprintf(humi_str, sizeof(humi_str), "%.2f", sensor_data->humidity);
        issuccess = esp_mqtt_client_publish(mqtt_client, HUMI_STATE_TOPIC, humi_str, 0, 0, 0);
        if (issuccess != 0)
        {
            return false;
        }
                // Publish humidity
        char lumin_str[15];
        snprintf(lumin_str, sizeof(lumin_str), "%.3f", sensor_data->luminosity);
        issuccess = esp_mqtt_client_publish(mqtt_client, LUMIN_STATE_TOPIC, lumin_str, 0, 0, 0);
        if (issuccess != 0)
        {
            return false;
        }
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
        
        ESP_LOGI(TAG, "MQTT client disconnected cleanly");
    }
}