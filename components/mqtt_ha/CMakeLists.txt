if(CONFIG_MQTT_HOMEASSISTANT)
    idf_component_register(
        SRCS "mqtt_ha.c"
        INCLUDE_DIRS "include"
        PRIV_REQUIRES mqtt esp_event esp_wifi esp_netif esp_timer nvs_flash console cmd_router remote_console
    )
    target_compile_options(${COMPONENT_LIB} PRIVATE -Os)
else()
    # Register an empty component without applying compile options to a nonexistent target.
    idf_component_register(
        SRCS ""
        INCLUDE_DIRS "include"
    )
endif()
