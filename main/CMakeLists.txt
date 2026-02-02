idf_component_register(
    SRCS "app_main.c" 
         "sim7600_task.c" 
         "modbus_task.c" 
         "mqtt_task.c"
    INCLUDE_DIRS "."
    REQUIRES sim7600_driver modbus_rtu solar_pump nvs_flash esp_timer driver json esp_event
)
