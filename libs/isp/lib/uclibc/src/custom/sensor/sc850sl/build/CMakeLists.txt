################################################libsensor_os04a10######################################################
set(LIB_SENSOR_SC850SL sensor_sc850sl)

add_library ( ${LIB_SENSOR_SC850SL}
    ${ARMCB_ISP_CUSTOM}/sensor/sc850sl/sc850sl_sensor.c
)

############################################### Install target ###############################################
# if ( (ARMCB_PKG_FW_SSRNODE EQUAL 1) OR (ARMCB_CUST_BUILD EQUAL 1) )
# 	install (TARGETS ${LIB_SENSOR_SC850SL}
#              DESTINATION ${ARMCB_TEMP_LIB_DIR})
# endif ()

# set (ENV{ARMCB_ALL_LIBS} "$ENV{ARMCB_ALL_LIBS} -l${LIB_SENSOR_SC850SL}")
