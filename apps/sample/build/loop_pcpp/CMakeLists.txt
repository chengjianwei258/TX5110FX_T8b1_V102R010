

set (SAMPLE_COMMON_DIR         ${APP_SRC_DIR}/common)
set (SAMPLE_LOOP_DIR            ${APP_SRC_DIR}/loop_pcpp)
# set (SAMPLE_OSD_DIR            ${APP_SRC_DIR}/common/osd)
#set (MPP_ROOT_DIR		   	   ${TARGET_LIBS_DIR}/mpp)

#################################### Include Directories #######################################
#include_directories(${MPP_ROOT_DIR})
#include_directories(${SAMPLE_COMMON_DIR})
#include_directories(${APP_SRC_DIR}/../include)
#include_directories(${APP_SRC_DIR}/../../libs/mpp/include)
#include_directories(${APP_SRC_DIR}/../../libs/live555/include/live555)
# include_directories(${SAMPLE_OSD_DIR})
set(TARGET_CHIPSERIES $ENV{TARGET_CHIPSERIES})
message("TARGET_CHIPSERIES = ${TARGET_CHIPSERIES}")

################################################ clock_app_test ###################################################
if("${MPP_USE_PCSIMULATOR}" STREQUAL "0")
	if(TARGET_CHIPSERIES STREQUAL "TX5368AX")
		add_definitions(-DSENSOR0_TYPE=EVB_SENSOR_4K)
	else()
		add_definitions(-DSENSOR0_TYPE=EVB_SENSOR_4MP)
	endif()
	add_definitions(-DSENSOR1_TYPE=EVB_SENSOR)

	add_definitions(-DIMPR_PRINT)
	set(SAMPLE_APP_LOOP_PCPP sample_loop_pcpp)
else()
	add_definitions(-DSENSOR0_TYPE=X86_LOGITECH_HD720)
	add_definitions(-DSENSOR1_TYPE=SONY_IMX327_MIPI_2M_30FPS_12BIT)
	set(SAMPLE_APP_LOOP sample_loop_x86)
endif()

set(TARGET_BOARD $ENV{TARGET_BOARD})
message("TARGET_BOARD = ${TARGET_BOARD}")
if(TARGET_BOARD STREQUAL "fpga")
message("fpga!")
add_compile_definitions(FPGA_DEBUG)
else()
message("not fpga!")
endif()

if(TARGET_CHIPSERIES STREQUAL TX5110FPGA OR TARGET_CHIPSERIES STREQUAL TX5110FX)

	add_executable(
		${SAMPLE_APP_LOOP_PCPP}
		${SAMPLE_COMMON_DIR}/sample_comm_isp.c
		${SAMPLE_COMMON_DIR}/sample_comm_sys.c
		${SAMPLE_COMMON_DIR}/sample_comm_vi.c
		${SAMPLE_COMMON_DIR}/sample_comm_venc.c
		${SAMPLE_COMMON_DIR}/sample_comm_vpss.c
		${SAMPLE_COMMON_DIR}/loadbmp.c
		${SAMPLE_COMMON_DIR}/soft_line.c
		${SAMPLE_LOOP_DIR}/video_common_utils.c
	)

	target_sources(${SAMPLE_APP_LOOP_PCPP} PRIVATE
		${SAMPLE_LOOP_DIR}/sample_loop_pcpp.c
	)
	SET(RNE_LIBS rne_rt rne_pal_linux rne_common)
	TARGET_LINK_LIBRARIES(${SAMPLE_APP_LOOP_PCPP} -Wl,--start-group dl pthread stdc++ ${MPI_BASE_LIB} algcommon algutil_cv algpcppdetect ${RNE_LIBS} -Wl,--end-group)

endif()

