################################################libcsi_ov02n10######################################################
set(LIB_CSI2D_OS02N10 csi2d_os02n10)

add_library ( ${LIB_CSI2D_OS02N10}
	${ARMCB_ISP_CUSTOM}/csi2d/os02n10/os02n10_csi2d.c
 	${ARMCB_ISP_CUSTOM}/csi2d/os02n10/os02n10_aux1_csi2d.c
 	${ARMCB_ISP_CUSTOM}/csi2d/os02n10/os02n10_aux2_csi2d.c
)

