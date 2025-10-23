#include "OTA_handler.h"


static const char *TAG = "OTA_handler";


void start_ota_update(void)
{
    ESP_LOGI(TAG, "Starting OTA update...");

    // Configure the HTTP client
    esp_http_client_config_t http_cfg = 
    {
        .url = OTA_link,  
        .crt_bundle_attach = esp_crt_bundle_attach,  // Use certificate bundle
        .timeout_ms = 30000,
        .keep_alive_enable = true,
    };
    
    esp_https_ota_config_t ota_cfg = {
        .http_config = &http_cfg,
        .bulk_flash_erase = true,
        .partial_http_download = true,
    };
    

    ESP_LOGI(TAG, "Starting HTTPS OTA...");
    esp_err_t ret = esp_https_ota(&ota_cfg);
    
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "OTA successful! Restarting...");
        vTaskDelay(pdMS_TO_TICKS(2000));
        esp_restart();
    } else {
        ESP_LOGE(TAG, "OTA failed: %s", esp_err_to_name(ret));
    }
}