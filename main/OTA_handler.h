#ifndef OTA_HANDLER_H
#define OTA_HANDLER_H

#include "all_depend.h"
#include "esp_ota_ops.h"
#include "esp_http_client.h"
#include "esp_https_ota.h"

#include "esp_crt_bundle.h" // for Cert

// secret Infos file
#include  "secret_handler.h" 

void start_ota_update(void);

#endif