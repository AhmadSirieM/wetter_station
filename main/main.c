
#include "all_depend.h"


#include "wifi_handler.h"
#include "sht40_handler.h"
#include "mqtt_handler.h"
#include "sleep_handler.h"
#include "PMP280_handler.h"
#include "max17043_handler.h"

#include "esp_timer.h"
#include <freertos/queue.h>

static const char *TAG = "main";



#define NUMBER_OF_READING   5


// Sensor data
sht40_handler_t sensor_data;
float tempReading[NUMBER_OF_READING]      = {0.0, 0.0, 0.0, 0.0, 0.0};
float humReading[NUMBER_OF_READING]       = {0.0, 0.0, 0.0, 0.0, 0.0};
float luminReading[NUMBER_OF_READING]     = {0.0, 0.0, 0.0, 0.0, 0.0};
float pressureReading[NUMBER_OF_READING]  = {0.0, 0.0, 0.0, 0.0, 0.0};
int   pressureIndex = 0;
int   luminIndex    = 0;
int   readIndex     = 0;
bool  reading_on_going = true;
float PMP_temperature, PMP_pressure;

// Queue handle
QueueHandle_t sensor_data_queue;
QueueHandle_t sleep_queue;

// Add these global variables
TaskHandle_t sensor_task_handle = NULL;
TaskHandle_t mqtt_task_handle   = NULL;

bool ready_to_sleep = false;
bool queue_is_sent  = false;
// Define queue parameters
#define QUEUE_LENGTH 7
#define QUEUE_ITEM_SIZE sizeof(sht40_handler_t)


// local function prototypes
static void main_read_sensor_ongoning();
static void main_read_lumin_sensor();
static void main_read_pressure_Sensor();
static void main_calc_average_send_queue();
static void main_calc_average_lumin_sesnor();
static void main_calc_average_pressure_Sensor();



// Sensor reading task
void sensor_task(void *pvParameters)
{
    // Store our task handle
    sensor_task_handle = xTaskGetCurrentTaskHandle();
    while (1) 
    {
        if (reading_on_going)  // if the max number of reading is not reached
        {
            main_read_sensor_ongoning();
            main_read_lumin_sensor();
            main_read_pressure_Sensor();

        }
        else if (!queue_is_sent && !reading_on_going)  // if the max number of reading is reached and the queue is not sent yet
        {
            main_calc_average_lumin_sesnor();
            main_calc_average_pressure_Sensor();
            main_calc_average_send_queue();    
            

        }
        vTaskDelay(400 / portTICK_PERIOD_MS);
    }
}


void mqtt_publish_task(void *pvParameters) 
{
    sht40_handler_t data;
    // Store our task handle
    mqtt_task_handle = xTaskGetCurrentTaskHandle();
    

    while (1) 
    {
        // Wait indefinitely for data to arrive in the queue
        if (xQueueReceive(sensor_data_queue, &data, portMAX_DELAY) == pdPASS) 
        {
           // ESP_LOGI(TAG, "Processing data from queue");
            
            // Try to publish with retry logic
            int retry_count = 0;
            bool success = false;
            
            while (retry_count < 3 && !success) 
            {
                success = mqtt_handler_publish_sensor_data(&data);
                
                if (!success) {
                    retry_count++;
                    //ESP_LOGW(TAG, "MQTT publish failed, retry %d/3", retry_count);
                    vTaskDelay(pdMS_TO_TICKS(8000 * retry_count)); // Exponential backoff
                }
            }
            
            if (success) 
            {
                //ESP_LOGI(TAG, "Data published successfully");
                // // Resume the sensor task
                // if (sensor_task_handle != NULL)
                // {
                //     vTaskResume(sensor_task_handle);
                // }
                               
                if (xQueueSend(sleep_queue, &ready_to_sleep, pdMS_TO_TICKS(100)) == pdPASS) 
                {
                    mqtt_handler_disconnect();
                    //ESP_LOGI(TAG, "Data queued for sleep");
                    vTaskSuspend(NULL);  // Suspend self after sending to sleep queue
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
           // gpio_set_level(SENSOR_POWER_PIN, 0);
            //ESP_LOGI(TAG, "going to sleep");
            sleep_go_to_deep_sleep(1000000 * 60 * 5); 
        }
    }
}



// void PMP280_test(void *pvParameters) 
// {

//     while (1) 
//     {
//         if (bmp280_read_data(&PMP_temperature, &PMP_pressure) == ESP_OK) {
//             ESP_LOGI(TAG, "Temperature: %.2f °C, Pressure: %.2f hPa", 
//                      PMP_temperature, PMP_pressure);
//         } else {
//             ESP_LOGE(TAG, "Failed to read sensor data");
//         }
        

//         vTaskDelay(1000 / portTICK_PERIOD_MS);
//     }
// }


void app_main(void)
{
    //esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();
    //ESP_LOGI(TAG, "Wakeup reason: %d", wakeup_reason);

   // ESP_LOGI(TAG, "Starting ESP32 SHT40 MQTT sensor");

  
    // Initialize NVS
    wifi_handler_init_NVM();

  
    // Initialize I2C
    ESP_ERROR_CHECK(sht40_i2c_master_init());

    // init PMP280 pressure Sensor 
    ESP_ERROR_CHECK(bmp280_init());


    
    // int64_t start_time_wifi = esp_timer_get_time();

    // Initialize WiFi
    wifi_handler_init_sta();  // 146344 microseconds 

    // int64_t end_time_wifi = esp_timer_get_time();
    // int64_t elapsed_time_wifi = end_time_wifi - start_time_wifi;
    // ESP_LOGI(TAG, "wifi TIME to init: %lld microseconds", elapsed_time_wifi);

    // Initialize MQTT
    mqtt_handler_mqtt_app_init();  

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

    if (sensor_data_queue == NULL) 
    {
        ESP_LOGE(TAG, "Queue creation failed!");
        return;
    }
    // Create the queue
    sleep_queue = xQueueCreate(QUEUE_LENGTH, sizeof(bool));
    if (sleep_queue == NULL) 
    {
        ESP_LOGE(TAG, "Sleep Queue creation failed!");
        return;
    }

    /*********************************** */
    /*         Battery Information       */
    max17043_init();

    sensor_data.bat_voltage    = max17043_get_voltage();
    sensor_data.bat_precentage = max17043_get_soc();

    ESP_LOGI(TAG, "Battery: %.3f V, %.2f %%", sensor_data.bat_voltage, sensor_data.bat_precentage);
    /*********************************** */

    // Start sensor reading task
    xTaskCreate(sensor_task, "sensor_task", 4096, NULL, 3, NULL);

    // Start sensor reading task
   // xTaskCreate(lumin_task, "lumin_task", 4096, NULL, 3, NULL);

    // Start sensor reading task
    xTaskCreate(sleep_task, "sleep_task", 4096, NULL, 4, NULL);

    // Create the MQTT publishing task
    xTaskCreate(mqtt_publish_task, "mqtt_publisher", 4096, NULL, 5, NULL);

    // creat a PMP test task
   // xTaskCreate(PMP280_test, "PMP_280_task", 4096, NULL, 3, NULL);
    
 
}


// Local function definitions
/********************************* */

static void main_read_sensor_ongoning()
{
    

    // Read sensor
    if (sht40_read_sht40(&sensor_data) ) 
    {
        tempReading[readIndex] = sensor_data.temperature;
        humReading[readIndex] = sensor_data.humidity;
        readIndex++;

        if (readIndex >= NUMBER_OF_READING) 
        {
            readIndex = 0;
            reading_on_going = false;
        }
        //ESP_LOGI(TAG, "Temperature: %.2f°C, Humidity: %.2f%%", sensor_data.temperature, sensor_data.humidity);
        
    } 
    else 
    {
        ESP_LOGE(TAG, "Failed to read SHT40 sensor");
    }
        
}

static void main_read_lumin_sensor()
{


        if (sht40_read_BH1750_sensor_Luminosity(&sensor_data))
        {
           // ESP_LOGI(TAG, "lumin: %.3f", sensor_data.luminosity);
            luminReading[luminIndex] = sensor_data.luminosity;
            luminIndex++;
        }
        
        if (readIndex >= NUMBER_OF_READING) 
        {
            readIndex = 0; 
        }

}

static void main_read_pressure_Sensor()
{
  
    if (bmp280_read_data(&PMP_temperature, &PMP_pressure) == ESP_OK) 
    {
        pressureReading[pressureIndex] = PMP_pressure;
        pressureIndex++;
        ESP_LOGI(TAG, "pressure : %.3f", PMP_pressure);
    } 
    else 
    {
       // ESP_LOGE(TAG, "Failed to read sensor data");
    }
    
    if (pressureIndex >= NUMBER_OF_READING) 
    {
        pressureIndex = 0; 
    }

}


static void main_calc_average_lumin_sesnor()
{
    double  avg_lumin = 0.0;
    // calc the avaerage    // calc the avaerage
    for (int i = 0; i < NUMBER_OF_READING; i++) 
    {
        avg_lumin  += luminReading[i];
       // ESP_LOGI(TAG, "Reading %d - lumin: %.3f", i+1, luminReading[i]);
    }
    if (avg_lumin != 0.0)
    {
        avg_lumin /= NUMBER_OF_READING;
    }
    else
    {
        avg_lumin = 0.0;
    }   
    
    ESP_LOGI(TAG, "Average - lumin: %.3f", avg_lumin);
    // copy back to struct and publish
    sensor_data.luminosity = avg_lumin;
}



static void main_calc_average_send_queue()
{
    float avg_temp = 0.0;
    float avg_humi = 0.0;

    // calc the avaerage
    for (int i = 0; i < NUMBER_OF_READING; i++) 
    {
        avg_temp += tempReading[i];
        avg_humi += humReading[i];
       // ESP_LOGI(TAG, "Reading %d - Temperature: %.2f°C, Humidity: %.2f%%", i+1, tempReading[i], humReading[i]);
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
    if (xQueueSend(sensor_data_queue, &sensor_data, pdMS_TO_TICKS(100)) == pdPASS) 
    {
       // ESP_LOGI(TAG, "Data queued for MQTT publishing");
        queue_is_sent = true;
        // Suspend the task before starting MQTT
        vTaskSuspend(NULL);  // NULL means suspend current task
    } 
    else 
    {
       // ESP_LOGW(TAG, "Queue full, could not add data");
    }
}

static void main_calc_average_pressure_Sensor()
{
    double  avg_pressure = 0.0;
    // calc the avaerage    // calc the avaerage
    for (int i = 0; i < NUMBER_OF_READING; i++) 
    {
        avg_pressure  += pressureReading[i];
       // ESP_LOGI(TAG, "Reading %d - pressure: %.3f", i+1, pressureReading[i]);
    }
    if (avg_pressure != 0.0)
    {
        avg_pressure /= NUMBER_OF_READING;
    }
    else
    {
        avg_pressure = 0.0;
    }   
    
    ESP_LOGI(TAG, "Average - pressure: %.3f", avg_pressure);
    // copy back to struct and publish
    sensor_data.pressure = avg_pressure;
}