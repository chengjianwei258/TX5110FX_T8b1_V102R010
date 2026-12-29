################################################libsensor_os04a10######################################################
set(LIB_SENSOR_OS04L10 sensor_os04l10)

add_library ( ${LIB_SENSOR_OS04L10}
    ${ARMCB_ISP_CUSTOM}/sensor/os04l10/os04l10_sensor.c
    ${ARMCB_ISP_CUSTOM}/sensor/os04l10/os04l10_aux1_sensor.c
)

############################################### Install target ###############################################
# if ( (ARMCB_PKG_FW_SSRNODE EQUAL 1) OR (ARMCB_CUST_BUILD EQUAL 1) )
# 	install (TARGETS ${LIB_SENSOR_OS04L10}
#              DESTINATION ${ARMCB_TEMP_LIB_DIR})
# endif ()

# set (ENV{ARMCB_ALL_LIBS} "$ENV{ARMCB_ALL_LIBS} -l${LIB_SENSOR_OS04L10}")
