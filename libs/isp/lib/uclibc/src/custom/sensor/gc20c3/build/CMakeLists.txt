set(LIB_SENSOR_gc20c3 sensor_gc20c3)

add_library ( ${LIB_SENSOR_gc20c3}
    ${ARMCB_ISP_CUSTOM}/sensor/gc20c3/gc20c3_sensor.c
    ${ARMCB_ISP_CUSTOM}/sensor/gc20c3/gc20c3_aux1_sensor.c
    ${ARMCB_ISP_CUSTOM}/sensor/gc20c3/gc20c3_aux2_sensor.c
)

