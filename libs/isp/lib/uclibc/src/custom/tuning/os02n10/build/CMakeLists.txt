################################################libtuning_os02n10_normal######################################################
set(LIB_TUNING_OS02N10_NORMAL tuning_os02n10_normal)

add_library(${LIB_TUNING_OS02N10_NORMAL} 
    ${ARMCB_ISP_CUSTOM}/tuning/os02n10/tuning_os02n10_normal.c
    ${ARMCB_ISP_CUSTOM}/tuning/os02n10/tuning_os02n10_normal_slave1.c
    ${ARMCB_ISP_CUSTOM}/tuning/os02n10/tuning_os02n10_normal_slave2.c
    ${ARMCB_ISP_CUSTOM}/tuning/os02n10/tuning_os02n10_normal_qr.c
    ${ARMCB_ISP_CUSTOM}/tuning/os02n10/tuning_os02n10_normal_slave1_qr.c
    ${ARMCB_ISP_CUSTOM}/tuning/os02n10/tuning_os02n10_normal_slave2_qr.c
    ${ARMCB_ISP_CUSTOM}/tuning/os02n10/tuning_os02n10_ir.c
    ${ARMCB_ISP_CUSTOM}/tuning/os02n10/tuning_os02n10_ir_slave1.c
    ${ARMCB_ISP_CUSTOM}/tuning/os02n10/tuning_os02n10_ir_slave2.c
	${ARMCB_ISP_CUSTOM}/tuning/os02n10/tuning_os02n10_wl.c
    ${ARMCB_ISP_CUSTOM}/tuning/os02n10/tuning_os02n10_wl_slave1.c
    ${ARMCB_ISP_CUSTOM}/tuning/os02n10/tuning_os02n10_wl_slave2.c
)

target_link_libraries (${LIB_TUNING_OS02N10_NORMAL} isp_utils)
target_link_libraries (${LIB_TUNING_OS02N10_NORMAL} json_convert)
################################################libcalibration_os02n10######################################################
set(LIB_CALIBRATION_OS02N10 calibration_os02n10)

add_library ( ${LIB_CALIBRATION_OS02N10} 
    ${ARMCB_ISP_CUSTOM}/tuning/os02n10/calibration_os02n10.c
    ${ARMCB_ISP_CUSTOM}/tuning/os02n10/calibration_os02n10_ir.c
	${ARMCB_ISP_CUSTOM}/tuning/os02n10/calibration_os02n10_wl.c
)

target_link_libraries (${LIB_CALIBRATION_OS02N10} isp_utils)
target_link_libraries (${LIB_CALIBRATION_OS02N10} json_convert)

