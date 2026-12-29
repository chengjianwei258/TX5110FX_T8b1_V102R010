################################################libtuning_sc2331_normal######################################################
set(LIB_TUNING_sc2331_NORMAL tuning_sc2331_normal)

add_library ( ${LIB_TUNING_sc2331_NORMAL}
    ${ARMCB_ISP_CUSTOM}/tuning/sc2331/tuning_sc2331_normal.c
    ${ARMCB_ISP_CUSTOM}/tuning/sc2331/tuning_sc2331_normal_ir.c
    ${ARMCB_ISP_CUSTOM}/tuning/sc2331/tuning_sc2331_normal_wl.c
    #${ARMCB_ISP_CUSTOM}/tuning/sc2331/tuning_sc2331_dol2.c
)

target_link_libraries (${LIB_TUNING_sc2331_NORMAL} isp_utils)
target_link_libraries (${LIB_TUNING_sc2331_NORMAL} json_convert)
################################################libcalibration_sc2331######################################################
set(LIB_CALIBRATION_sc2331 calibration_sc2331)

add_library ( ${LIB_CALIBRATION_sc2331}
    ${ARMCB_ISP_CUSTOM}/tuning/sc2331/calibration_sc2331.c
    ${ARMCB_ISP_CUSTOM}/tuning/sc2331/calibration_sc2331_ir.c
    ${ARMCB_ISP_CUSTOM}/tuning/sc2331/calibration_sc2331_wl.c
)

target_link_libraries (${LIB_CALIBRATION_sc2331} isp_utils)
target_link_libraries (${LIB_CALIBRATION_sc2331} json_convert)
# ################################################libtuning_os04l10_dol2######################################################
#set(LIB_TUNING_os04l10_DOL2 tuning_os04l10_dol2)
#
#add_library ( ${LIB_TUNING_os04l10_DOL2} ${ARMCB_LIB_FLAG}
#    ${ARMCB_ISP_CUSTOM}/tuning/os04l10/tuning_os04l10_dol2.c
#)
#target_link_libraries (${LIB_TUNING_os04l10_DOL2} isp_utils)
#target_link_libraries (${LIB_TUNING_os04l10_DOL2} json_convert)
################################################ json install  ###################################################
# set (JSON_os04l10_OCT
#     ${ARMCB_ISP_CUSTOM}/tuning/os04l10/json_oct/415.cal
#     ${ARMCB_ISP_CUSTOM}/tuning/os04l10/json_oct/415_TS.cal
#     ${ARMCB_ISP_CUSTOM}/tuning/os04l10/json_oct/415_nor.tun
# )
#
# install(FILES ${JSON_os04l10_OCT} DESTINATION ${ARMCB_GENERATED_OUT_DATA}/json_oct)
# install(FILES ${JSON_os04l10_OCT} DESTINATION ${ARMCB_GENERATED_OUT_JSON}/json_oct)
############################################### Install target ###############################################
# if ( (ARMCB_PKG_FW_SSRNODE EQUAL 1) OR (ARMCB_CUST_BUILD EQUAL 1) )
#     install (TARGETS ${LIB_TUNING_os04l10_NORMAL}
#              DESTINATION ${ARMCB_TEMP_LIB_DIR})
#     install (TARGETS ${LIB_CALIBRATION_os04l10}
#              DESTINATION ${ARMCB_TEMP_LIB_DIR})
# endif ()

# set (ENV{ARMCB_ALL_LIBS} "$ENV{ARMCB_ALL_LIBS} -l${LIB_TUNING_os04l10_NORMAL} -l${LIB_CALIBRATION_os04l10}")
