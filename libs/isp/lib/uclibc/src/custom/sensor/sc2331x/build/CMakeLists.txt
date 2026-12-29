################################################libsensor_sc2331x######################################################
set(LIB_SENSOR_SC2331X sensor_sc2331x)

add_library ( ${LIB_SENSOR_SC2331X}  
    ${ARMCB_ISP_CUSTOM}/sensor/sc2331x/sc2331x_sensor.c
    ${ARMCB_ISP_CUSTOM}/sensor/sc2331x/sc2331x_aux1_sensor.c
)
