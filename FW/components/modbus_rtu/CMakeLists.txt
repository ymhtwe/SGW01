idf_component_register(
    SRCS "src/modbus_rtu.c"
    INCLUDE_DIRS "include"
    REQUIRES driver esp_timer
)
