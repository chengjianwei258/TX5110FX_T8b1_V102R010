################################################libtuning_sc4336p_normal######################################################
set(LIB_TUNING_SC4336P_NORMAL tuning_sc4336p_normal)

add_library ( ${LIB_TUNING_SC4336P_NORMAL}
    ${ARMCB_ISP_CUSTOM}/tuning/sc4336p/tuning_sc4336p_normal.c
    ${ARMCB_ISP_CUSTOM}/tuning/sc4336p/tuning_sc4336p_normal_ir.c
	${ARMCB_ISP_CUSTOM}/tuning/sc4336p/tuning_sc4336p_linear_dual.c
	${ARMCB_ISP_CUSTOM}/tuning/sc4336p/tuning_sc4336p_linear_dual_ir.c
)

target_link_libraries (${LIB_TUNING_SC4336P_NORMAL} isp_utils)
target_link_libraries (${LIB_TUNING_SC4336P_NORMAL} json_convert)
################################################libcalibration_sc4336p######################################################
set(LIB_CALIBRATION_SC4336P calibration_sc4336p)

add_library ( ${LIB_CALIBRATION_SC4336P}
    ${ARMCB_ISP_CUSTOM}/tuning/sc4336p/calibration_sc4336p.c
    ${ARMCB_ISP_CUSTOM}/tuning/sc4336p/calibration_sc4336p_ir.c
    ${ARMCB_ISP_CUSTOM}/tuning/sc4336p/calibration_sc4336p_dual.c
	${ARMCB_ISP_CUSTOM}/tuning/sc4336p/calibration_sc4336p_dual_ir.c
)

target_link_libraries (${LIB_CALIBRATION_SC4336P} isp_utils)
target_link_libraries (${LIB_CALIBRATION_SC4336P} json_convert)
# ################################################libtuning_sc4336p_dol2######################################################
# set(LIB_TUNING_SC4336P_DOL2 tuning_sc4336p_dol2)

# add_library ( ${LIB_TUNING_SC4336P_DOL2}
#    ${ARMCB_ISP_CUSTOM}/tuning/sc4336p/tuning_sc4336p_dol2.c
# )
# target_link_libraries (${LIB_TUNING_SC4336P_DOL2} isp_utils)
# target_link_libraries (${LIB_TUNING_SC4336P_DOL2} json_convert)
################################################ json install  ###################################################
# set (JSON_sc4336p_OCT
#     ${ARMCB_ISP_CUSTOM}/tuning/sc4336p/json_oct/415.cal
#     ${ARMCB_ISP_CUSTOM}/tuning/sc4336p/json_oct/415_TS.cal
#     ${ARMCB_ISP_CUSTOM}/tuning/sc4336p/json_oct/415_nor.tun
# )
#
# install(FILES ${JSON_sc4336p_OCT} DESTINATION ${ARMCB_GENERATED_OUT_DATA}/json_oct)
# install(FILES ${JSON_sc4336p_OCT} DESTINATION ${ARMCB_GENERATED_OUT_JSON}/json_oct)
# ############################################### Install target ###############################################
# if ( (ARMCB_PKG_FW_SSRNODE EQUAL 1) OR (ARMCB_CUST_BUILD EQUAL 1) )
#     install (TARGETS ${LIB_TUNING_SC4336P_NORMAL}
#              DESTINATION ${ARMCB_TEMP_LIB_DIR})
#     install (TARGETS ${LIB_CALIBRATION_SC4336P}
#              DESTINATION ${ARMCB_TEMP_LIB_DIR})
#     install (TARGETS ${LIB_TUNING_SC4336P_DOL2}
#     DESTINATION ${ARMCB_TEMP_LIB_DIR})
# endif ()

# set (ENV{ARMCB_ALL_LIBS} "$ENV{ARMCB_ALL_LIBS} -l${LIB_TUNING_SC4336P_NORMAL} -l${LIB_CALIBRATION_SC4336P} -l${LIB_TUNING_SC4336P_DOL2}")
