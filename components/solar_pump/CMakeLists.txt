idf_component_register(
    SRCS "src/solar_pump.c"
    INCLUDE_DIRS "include"
    REQUIRES modbus_rtu json
)
