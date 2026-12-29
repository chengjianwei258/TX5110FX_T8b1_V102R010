################################################libcsi_os04l10######################################################
set(LIB_CSI2D_gc20c3 csi2d_gc20c3)

add_library ( ${LIB_CSI2D_gc20c3}
	${ARMCB_ISP_CUSTOM}/csi2d/gc20c3/gc20c3_csi2d.c
 	${ARMCB_ISP_CUSTOM}/csi2d/gc20c3/gc20c3_aux1_csi2d.c
 	${ARMCB_ISP_CUSTOM}/csi2d/gc20c3/gc20c3_aux2_csi2d.c
)


############################################### Install target ###############################################
# if ( (ARMCB_PKG_FW_SSRNODE EQUAL 1) OR (ARMCB_CUST_BUILD EQUAL 1) )
#     install (TARGETS ${LIB_CSI2D_OS04l10}
#              DESTINATION ${ARMCB_TEMP_LIB_DIR})
# endif ()

# set (ENV{ARMCB_ALL_LIBS} "$ENV{ARMCB_ALL_LIBS} -l${LIB_CSI2D_OS04l10}")
