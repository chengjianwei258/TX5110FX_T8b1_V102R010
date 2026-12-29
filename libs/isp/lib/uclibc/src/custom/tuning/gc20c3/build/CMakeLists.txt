################################################libtuning_gc20c3_normal######################################################
set(LIB_TUNING_gc20c3_NORMAL tuning_gc20c3_normal)

add_library(${LIB_TUNING_gc20c3_NORMAL} 
    ${ARMCB_ISP_CUSTOM}/tuning/gc20c3/tuning_gc20c3_normal.c
    ${ARMCB_ISP_CUSTOM}/tuning/gc20c3/tuning_gc20c3_normal_slave1.c
    ${ARMCB_ISP_CUSTOM}/tuning/gc20c3/tuning_gc20c3_normal_slave2.c
    ${ARMCB_ISP_CUSTOM}/tuning/gc20c3/tuning_gc20c3_ir.c
    ${ARMCB_ISP_CUSTOM}/tuning/gc20c3/tuning_gc20c3_ir_slave1.c
    ${ARMCB_ISP_CUSTOM}/tuning/gc20c3/tuning_gc20c3_ir_slave2.c
	${ARMCB_ISP_CUSTOM}/tuning/gc20c3/tuning_gc20c3_wl.c
    ${ARMCB_ISP_CUSTOM}/tuning/gc20c3/tuning_gc20c3_wl_slave1.c
    ${ARMCB_ISP_CUSTOM}/tuning/gc20c3/tuning_gc20c3_wl_slave2.c
)

target_link_libraries (${LIB_TUNING_gc20c3_NORMAL} isp_utils)
target_link_libraries (${LIB_TUNING_gc20c3_NORMAL} json_convert)
################################################libcalibration_gc20c3######################################################
set(LIB_CALIBRATION_gc20c3 calibration_gc20c3)

add_library ( ${LIB_CALIBRATION_gc20c3} 
    ${ARMCB_ISP_CUSTOM}/tuning/gc20c3/calibration_gc20c3.c
    ${ARMCB_ISP_CUSTOM}/tuning/gc20c3/calibration_gc20c3_ir.c
	${ARMCB_ISP_CUSTOM}/tuning/gc20c3/calibration_gc20c3_wl.c
)

target_link_libraries (${LIB_CALIBRATION_gc20c3} isp_utils)
target_link_libraries (${LIB_CALIBRATION_gc20c3} json_convert)
