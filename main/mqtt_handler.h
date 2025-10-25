#ifndef MQTT_HANDLER_H
#define MQTT_HANDLER_H

#include "all_depend.h"

#include "mqtt_client.h"
#include "cJSON.h"

// to publish the sensor data
#include "sht40_handler.h"
#include "OTA_handler.h"

// MQTT Configuration
#define MQTT_BROKER_URI         "mqtt://192.168.0.225:1883"
#define MQTT_USERNAME           "ESP32_Temp_Sens"     // for yaml file
#define MQTT_PASSWORD           "MQTT_101_27"         // for yaml file

// Device Configuration
#define DEVICE_NAME             "esp32_sht40"
#define DEVICE_ID               "esp32_sht40_001"
#define MANUFACTURER            "DIY"
#define MODEL                   "ESP32 with SHT40"

// MQTT Topics
#define TEMP_STATE_TOPIC              "homeassistant/sensor/esp32_sht40/temperature/state"
#define HUMI_STATE_TOPIC              "homeassistant/sensor/esp32_sht40/humidity/state"
#define LUMIN_STATE_TOPIC             "homeassistant/sensor/esp32_sht40/lumin/state"
#define TEMP_CONFIG_TOPIC             "homeassistant/sensor/esp32_sht40/temperature/config"
#define HUMI_CONFIG_TOPIC             "homeassistant/sensor/esp32_sht40/humidity/config"
#define LUMIN_CONFIG_TOPIC            "homeassistant/sensor/esp32_sht40/lumin/config"
#define AVAILABILITY_TOPIC            "homeassistant/sensor/esp32_sht40/availability"
#define PRESSURE_CONFIG_TOPIC         "homeassistant/sensor/esp32_sht40/pressure/config"
#define PRESSURE_STATE_TOPIC          "homeassistant/sensor/esp32_sht40/pressure/state"
#define BAT_VOLTAGE_CONFIG_TOPIC      "homeassistant/sensor/esp32_sht40/bat_voltage/config"
#define BAT_VOLTAGE_STATE_TOPIC       "homeassistant/sensor/esp32_sht40/bat_voltage/state"
#define BAT_PERCENTAGE_CONFIG_TOPIC   "homeassistant/sensor/esp32_sht40/bat_percentage/config"
#define BAT_PERCENTAGE_STATE_TOPIC    "homeassistant/sensor/esp32_sht40/bat_percentage/state"

#if ENABLE_OTA_UPDATE

// Define software version
#define SOFTWARE_VERSION "2.0.1"

#define SW_VERSION_CONFIG_TOPIC       "homeassistant/sensor/esp32_sht40_sw_version/config"
#define SW_VERSION_STATE_TOPIC        "homeassistant/sensor/esp32_sht40_sw_version/state"

#define OTA_TRIGGER_CONFIG_TOPIC      "homeassistant/button/esp32_sht40_ota/config"
#define OTA_TRIGGER_TOPIC             "esp32_sht40/ota_trigger"

#endif 

void mqtt_handler_mqtt_app_init(void);
bool mqtt_handler_publish_sensor_data(sht40_handler_t *sensor_data);
bool mqtt_handler_is_connected(void);

void mqtt_handler_disconnect(void);



#endif // MQTT_HANDLER_H
