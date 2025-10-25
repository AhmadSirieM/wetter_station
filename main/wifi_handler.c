#include "wifi_handler.h"





static const char *TAG = "wifi_handler";


int max_connection_try = 0;

// function to check if wifi is connected and got ip
static void event_handler(void* arg, esp_event_base_t event_base,
                         int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) 
    {
        max_connection_try = 0;
        esp_wifi_connect();
    } 
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED && max_connection_try < MAX_CONNECTION_TRIES ) 
    {
        max_connection_try++;
        #if ENABLE_DEBUG_LOGS
        ESP_LOGI(TAG, "Disconnected. Reconnecting...");
        #endif
        esp_wifi_connect();
    } 
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) 
    {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        #if ENABLE_DEBUG_LOGS
        ESP_LOGI(TAG, "Connected! Got IP:" IPSTR, IP2STR(&event->ip_info.ip));
        ESP_LOGI(TAG, "Connected! to Network: %s" , WIFI_SSID);
        #endif
    }
}

// function to configure the Wifi 
void wifi_handler_init_sta(void)
{
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    esp_event_handler_instance_register(WIFI_EVENT,
                                        ESP_EVENT_ANY_ID,
                                        &event_handler,
                                        NULL,
                                        &instance_any_id);
    esp_event_handler_instance_register(IP_EVENT,
                                        IP_EVENT_STA_GOT_IP,
                                        &event_handler,
                                        NULL,
                                        &instance_got_ip);

    wifi_config_t wifi_config = 
    {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASS,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
    esp_wifi_start();
}


void wifi_handler_deinit_sta(void)
{
    esp_wifi_stop();
    esp_wifi_deinit();
}

void component_init_NVM(void)
{
    // Initialize NVS to save the wifi credentails
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
}




/*             Sleep handler                 */
/******************************************* */

void component_go_to_deep_sleep(uint64_t time_in_us)
{
    #if ENABLE_DEBUG_LOGS
    ESP_LOGI(TAG, "Preparing to sleep");
    #endif
    // Flush any pending serial output
    fflush(stdout);
    vTaskDelay(100 / portTICK_PERIOD_MS);
    
    // Configure wakeup sources
    esp_sleep_enable_timer_wakeup(time_in_us);
    
    // Enter deep sleep
    esp_deep_sleep_start();
    //esp_deep_sleep(time_in_us);
}
/******************************************* */






/*             time handler                 */
/******************************************* */

int64_t start_time = 0;
int64_t end_time   = 0;

void component_start_time_measurement()
{
   start_time = esp_timer_get_time();
}

void component_end_time_measurement()
{
    end_time = esp_timer_get_time();
    int64_t elapsed_time = end_time - start_time;
    
    ESP_LOGI(TAG, "time duration: %lld microseconds  %.2f in sec", elapsed_time , (float) elapsed_time / 1000000.0f);
    vTaskDelay(100 / portTICK_PERIOD_MS);
}

/******************************************* */