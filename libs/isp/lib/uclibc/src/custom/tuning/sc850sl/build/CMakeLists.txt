################################################libtuning_sc850sl_normal######################################################
set(LIB_TUNING_sc850sl_NORMAL tuning_sc850sl_normal)

add_library ( ${LIB_TUNING_sc850sl_NORMAL}
    ${ARMCB_ISP_CUSTOM}/tuning/sc850sl/tuning_sc850sl_normal.c
    #${ARMCB_ISP_CUSTOM}/tuning/sc850sl/tuning_sc850sl_normal_ir.c
)

target_link_libraries (${LIB_TUNING_sc850sl_NORMAL} isp_utils)
target_link_libraries (${LIB_TUNING_sc850sl_NORMAL} json_convert)
################################################libcalibration_sc850sl######################################################
set(LIB_CALIBRATION_sc850sl calibration_sc850sl)

add_library ( ${LIB_CALIBRATION_sc850sl}
    ${ARMCB_ISP_CUSTOM}/tuning/sc850sl/calibration_sc850sl.c
    #${ARMCB_ISP_CUSTOM}/tuning/sc850sl/calibration_sc850sl_ir.c
)

target_link_libraries (${LIB_CALIBRATION_sc850sl} isp_utils)
target_link_libraries (${LIB_CALIBRATION_sc850sl} json_convert)
