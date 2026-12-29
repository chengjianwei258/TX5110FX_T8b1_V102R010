################################################libcsi_sc850sl######################################################
set(LIB_CSI2D_SC850SL csi2d_sc850sl)

add_library ( ${LIB_CSI2D_SC850SL}
	${ARMCB_ISP_CUSTOM}/csi2d/sc850sl/sc850sl_csi2d.c
)

############################################### Install target ###############################################
# if ( (ARMCB_PKG_FW_SSRNODE EQUAL 1) OR (ARMCB_CUST_BUILD EQUAL 1) )
#     install (TARGETS ${LIB_CSI2D_SC850SL}
#              DESTINATION ${ARMCB_TEMP_LIB_DIR})
# endif ()

# set (ENV{ARMCB_ALL_LIBS} "$ENV{ARMCB_ALL_LIBS} -l${LIB_CSI2D_SC850SL}")