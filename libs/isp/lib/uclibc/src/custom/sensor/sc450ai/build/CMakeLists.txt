################################################libsensor_sc450ai######################################################
set(LIB_SENSOR_SC450AI sensor_sc450ai)

add_library ( ${LIB_SENSOR_SC450AI}
    ${ARMCB_ISP_CUSTOM}/sensor/sc450ai/sc450ai_sensor_dvp_fpga.c
    ${ARMCB_ISP_CUSTOM}/sensor/sc450ai/sc450ai_sensor_dvp_aux1_fpga.c
)

############################################### Install target ###############################################
if ( ARMCB_STATIC_COMPILE EQUAL 1 )
    install (TARGETS ${LIB_SENSOR_SC450AI}
             DESTINATION ${ARMCB_TEMP_LIB_DIR})
endif ()

