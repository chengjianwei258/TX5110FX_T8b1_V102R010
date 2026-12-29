################################################libsensor_ov02n10######################################################
set(LIB_SENSOR_OS02N10 sensor_os02n10)

add_library ( ${LIB_SENSOR_OS02N10}
    ${ARMCB_ISP_CUSTOM}/sensor/os02n10/os02n10_sensor.c
    ${ARMCB_ISP_CUSTOM}/sensor/os02n10/os02n10_aux1_sensor.c
    ${ARMCB_ISP_CUSTOM}/sensor/os02n10/os02n10_aux2_sensor.c
)

