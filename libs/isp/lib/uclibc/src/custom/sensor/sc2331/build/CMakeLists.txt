################################################libsensor_sc2331######################################################
set(LIB_SENSOR_SC2331 sensor_sc2331)

add_library ( ${LIB_SENSOR_SC2331}  
    ${ARMCB_ISP_CUSTOM}/sensor/sc2331/sc2331_sensor.c
    ${ARMCB_ISP_CUSTOM}/sensor/sc2331/sc2331_aux1_sensor.c
)
