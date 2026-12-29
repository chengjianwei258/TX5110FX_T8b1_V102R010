################################################libsensor_sc4336p######################################################
set(LIB_SENSOR_sc4336p sensor_sc4336p)

add_library ( ${LIB_SENSOR_sc4336p}
    ${ARMCB_ISP_CUSTOM}/sensor/sc4336p/sc4336p_sensor.c
    ${ARMCB_ISP_CUSTOM}/sensor/sc4336p/sc4336p_aux1_sensor.c
)
