################################################libcsi_sc4336p######################################################
set(LIB_CSI2D_SC4336P csi2d_sc4336p)

add_library ( ${LIB_CSI2D_SC4336P}
	${ARMCB_ISP_CUSTOM}/csi2d/sc4336p/sc4336p_csi2d.c
	${ARMCB_ISP_CUSTOM}/csi2d/sc4336p/sc4336p_aux1_csi2d.c
)
