
#include "all_depend.h"


#include "wifi_handler.h"
#include "sht40_handler.h"
#include "mqtt_handler.h"

#include "esp_sleep.h"
#include "esp_timer.h"
#include <freertos/queue.h>

static const char *TAG = "main";


// Sensor data
sht40_handler_t sensor_data;
#define NUMBER_OF_READING   5
float tempReading[NUMBER_OF_READING] = {0.0, 0.0, 0.0, 0.0, 0.0};
float humReading[NUMBER_OF_READING] = {0.0, 0.0, 0.0, 0.0, 0.0};
int   readIndex = 0;
bool reading_on_going = true;


// Queue handle
QueueHandle_t sensor_data_queue;
// Queue handle
QueueHandle_t sleep_queue;

// Add these global variables
TaskHandle_t sensor_task_handle = NULL;
TaskHandle_t mqtt_task_handle = NULL;

bool ready_to_sleep = false;

// Define queue parameters
#define QUEUE_LENGTH 5
#define QUEUE_ITEM_SIZE sizeof(sht40_handler_t)



bool queue_is_sent = false;

void sleep_go_to_deep_sleep(uint64_t time_in_us)
{
    ESP_LOGI(TAG, "Preparing to sleep");
    
    // Flush any pending serial output
    fflush(stdout);
    vTaskDelay(100 / portTICK_PERIOD_MS);
    
    // Configure wakeup sources
    esp_sleep_enable_timer_wakeup(time_in_us);
    
    // Enter deep sleep
    esp_deep_sleep_start();
    //esp_deep_sleep(time_in_us);
}


// Sensor reading task
void sensor_task(void *pvParameters)
{
    // Store our task handle
    sensor_task_handle = xTaskGetCurrentTaskHandle();

    while (1) 
    {
        if (reading_on_going) 
        {
            // Power on sensor
            gpio_set_level(SENSOR_POWER_PIN, 1);
            vTaskDelay(100 / portTICK_PERIOD_MS);
        
        // Read sensor
        if (sht40_read_sht40(&sensor_data)) 
        {
 
            tempReading[readIndex] = sensor_data.temperature;
            humReading[readIndex] = sensor_data.humidity;
            readIndex++;
            if (readIndex >= NUMBER_OF_READING) 
            {
                readIndex = 0;
                reading_on_going = false;
            }
            
            ESP_LOGI(TAG, "Temperature: %.2f°C, Humidity: %.2f%%", sensor_data.temperature, sensor_data.humidity);
        } 
        else 
        {
            ESP_LOGE(TAG, "Failed to read SHT40 sensor");
        }
        
        // Power off sensor
        gpio_set_level(SENSOR_POWER_PIN, 0);

       // mqtt_handler_publish_sensor_data(&sensor_data);

        }
        else if (!queue_is_sent )
        {
            float avg_temp = 0.0;
            float avg_humi = 0.0;
            // calc the avaerage
            for (int i = 0; i < NUMBER_OF_READING; i++) 
            {
                avg_temp += tempReading[i];
                avg_humi += humReading[i];
                ESP_LOGI(TAG, "Reading %d - Temperature: %.2f°C, Humidity: %.2f%%", i+1, tempReading[i], humReading[i]);
            }
            if (avg_humi != 0.0 || avg_temp != 0.0)
            {
                avg_temp /= NUMBER_OF_READING;
                avg_humi /= NUMBER_OF_READING;
            }
            else
            {
                avg_temp = 0.0;
                avg_humi = 0.0;
            }

            ESP_LOGI(TAG, "Average - Temperature: %.2f°C, Humidity: %.2f%%", avg_temp, avg_humi);
            // copy back to struct and publish
            sensor_data.temperature = avg_temp;
            sensor_data.humidity = avg_humi;

            // Send to queue instead of directly publishing
            if (xQueueSend(sensor_data_queue, &sensor_data, pdMS_TO_TICKS(100)) == pdPASS) {
                ESP_LOGI(TAG, "Data queued for MQTT publishing");
                queue_is_sent = true;
                // Suspend ourselves before starting MQTT
                vTaskSuspend(NULL);  // NULL means suspend current task
            } else {
                ESP_LOGW(TAG, "Queue full, could not add data");
            }

        }



        vTaskDelay(400 / portTICK_PERIOD_MS);
    }
}



void mqtt_publish_task(void *pvParameters) 
{
    sht40_handler_t data;
    // Store our task handle
    mqtt_task_handle = xTaskGetCurrentTaskHandle();
    while (1) {
        // Wait indefinitely for data to arrive in the queue
        if (xQueueReceive(sensor_data_queue, &data, portMAX_DELAY) == pdPASS) 
        {
            ESP_LOGI(TAG, "Processing data from queue");
            
            // Try to publish with retry logic
            int retry_count = 0;
            bool success = false;
            
            while (retry_count < 3 && !success) 
            {
                success = mqtt_handler_publish_sensor_data(&data);
                
                if (!success) {
                    retry_count++;
                    ESP_LOGW(TAG, "MQTT publish failed, retry %d/3", retry_count);
                    vTaskDelay(pdMS_TO_TICKS(8000 * retry_count)); // Exponential backoff
                }
            }
            
            if (success) 
            {
                ESP_LOGI(TAG, "Data published successfully");
                // // Resume the sensor task
                // if (sensor_task_handle != NULL)
                // {
                //     vTaskResume(sensor_task_handle);
                // }
                               
                if (xQueueSend(sleep_queue, &ready_to_sleep, pdMS_TO_TICKS(100)) == pdPASS) {
                    ESP_LOGI(TAG, "Data queued for sleep");

                } 
                else 
                {
                    ESP_LOGW(TAG, "Queue full, could not add data");
                }
            } 
            else 
            {
                ESP_LOGE(TAG, "Failed to publish after %d attempts", retry_count);
            }
        }
    }
}



void sleep_task(void *pvParameters) 
{
    while (1) 
    {
        // Wait indefinitely for data to arrive in the queue
        if (xQueueReceive(sleep_queue, &ready_to_sleep, portMAX_DELAY) == pdPASS) 
        {
            ESP_LOGI(TAG, "going to sleep");
            sleep_go_to_deep_sleep(30000000);
           
        }
    }
}








void app_main(void)
{
    esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();
    ESP_LOGI(TAG, "Wakeup reason: %d", wakeup_reason);

    ESP_LOGI(TAG, "Starting ESP32 SHT40 MQTT sensor");


    // Initialize NVS
    wifi_handler_init_NVM();

    // initialize power pin
    sht40_init_power_pin();

    // Initialize I2C
    ESP_ERROR_CHECK(sht40_i2c_master_init());
    
    // int64_t start_time_wifi = esp_timer_get_time();

    // Initialize WiFi
    wifi_handler_init_sta();  // 146344 microseconds 


    // int64_t end_time_wifi = esp_timer_get_time();
    // int64_t elapsed_time_wifi = end_time_wifi - start_time_wifi;
    // ESP_LOGI(TAG, "wifi TIME to init: %lld microseconds", elapsed_time_wifi);

    // Initialize MQTT
    mqtt_handler_mqtt_app_init();  //  MQTT TIME to init: 55734 microseconds
    vTaskDelay(9000 / portTICK_PERIOD_MS); // wait for mqtt to connect
    if (mqtt_handler_is_connected())
    {
        ESP_LOGI(TAG, "MQTT connected");
    }
    else
    {
        ESP_LOGW(TAG, "MQTT not connected");
    }

    // Create the queue
    sensor_data_queue = xQueueCreate(QUEUE_LENGTH, QUEUE_ITEM_SIZE);
    if (sensor_data_queue == NULL) {
        ESP_LOGE(TAG, "Queue creation failed!");
        return;
    }
    // Create the queue
    sleep_queue = xQueueCreate(QUEUE_LENGTH, sizeof(bool));
    if (sleep_queue == NULL) {
        ESP_LOGE(TAG, "Sleep Queue creation failed!");
        return;
    }

    // Start sensor reading task
    xTaskCreate(sensor_task, "sensor_task", 4096, NULL, 4, NULL);

    // Start sensor reading task
    xTaskCreate(sleep_task, "sleep_task", 4096, NULL, 5, NULL);

    // Create the MQTT publishing task
    xTaskCreate(mqtt_publish_task, "mqtt_publisher", 4096, NULL, 5, NULL);

    
}