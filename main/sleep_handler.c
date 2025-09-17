#include "sleep_handler.h"


static const char *TAG = "SLEEP_HANDLER";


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