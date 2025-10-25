#ifndef WIFI_HANDLER_H
#define WIFI_HANDLER_H


#include "all_depend.h"

#include "secret_handler.h"
// sleep handler
#include "esp_sleep.h"


#define MAX_CONNECTION_TRIES      5 

void wifi_handler_init_sta(void);

void wifi_handler_deinit_sta(void);

// NVM 
void component_init_NVM(void);

// sleep handler
void component_go_to_deep_sleep(uint64_t time_in_us);

// time handler
void component_start_time_measurement();
void component_end_time_measurement();

#endif // WIFI_HANDLER_H