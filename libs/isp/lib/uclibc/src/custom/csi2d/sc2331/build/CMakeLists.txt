################################################libcsi_sc2331######################################################
set(LIB_CSI2D_SC2331 csi2d_sc2331)

add_library ( ${LIB_CSI2D_SC2331}  
	${ARMCB_ISP_CUSTOM}/csi2d/sc2331/sc2331_csi2d.c
	${ARMCB_ISP_CUSTOM}/csi2d/sc2331/sc2331_aux1_csi2d.c
)

