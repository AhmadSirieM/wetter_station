# main/CMakeLists.txt
idf_component_register(SRCS "wifi_handler.c" "main.c" "sht40_handler.c" "mqtt_handler.c" "sleep_handler.c" "PMP280_handler.c"
                    INCLUDE_DIRS ".")