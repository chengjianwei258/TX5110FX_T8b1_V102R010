################################################libcsi_sc2331x######################################################
set(LIB_CSI2D_SC2331X csi2d_sc2331x)

add_library ( ${LIB_CSI2D_SC2331X}  
	${ARMCB_ISP_CUSTOM}/csi2d/sc2331x/sc2331x_csi2d.c
	${ARMCB_ISP_CUSTOM}/csi2d/sc2331x/sc2331x_aux1_csi2d.c
	${ARMCB_ISP_CUSTOM}/csi2d/sc2331x/sc2331x_aux2_csi2d.c
)

