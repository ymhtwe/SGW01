idf_component_register(
    SRCS "src/sim7600_at.c"
         "src/sim7600_mqtt.c"
    INCLUDE_DIRS "include"
    REQUIRES driver esp_timer
)
