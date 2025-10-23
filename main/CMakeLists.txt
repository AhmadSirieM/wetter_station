# main/CMakeLists.txt
idf_component_register(SRCS "max17043_handler.c" "wifi_handler.c" "main.c" "sht40_handler.c" "mqtt_handler.c" "sleep_handler.c" "PMP280_handler.c" "OTA_handler.c"
                    INCLUDE_DIRS "."
                    )