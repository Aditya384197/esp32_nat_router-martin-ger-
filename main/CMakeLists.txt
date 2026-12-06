idf_component_register(SRCS "main.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES esp_wifi esp_netif esp_event nvs_flash
                                     esp_http_server app_update esp_timer
                                     esp_system lwip log)
target_compile_options(${COMPONENT_LIB} PRIVATE -O2)
