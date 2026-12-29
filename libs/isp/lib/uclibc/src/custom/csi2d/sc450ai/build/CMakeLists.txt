################################################libcsi_sc450ai######################################################
set(LIB_CSI2D_SC450AI csi2d_sc450ai)

add_library ( ${LIB_CSI2D_SC450AI}  
    ${ARMCB_ISP_CUSTOM}/csi2d/sc450ai/sc450ai_dvp_csi2d.c
	${ARMCB_ISP_CUSTOM}/csi2d/sc450ai/sc450ai_dvp_aux1_csi2d.c
)

############################################### Install target ###############################################
if ( ARMCB_STATIC_COMPILE EQUAL 1 )
    install (TARGETS ${LIB_CSI2D_SC450AI}
             DESTINATION ${ARMCB_TEMP_LIB_DIR})
endif ()