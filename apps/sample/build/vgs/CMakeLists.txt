

set (SAMPLE_COMMON_DIR	${APP_SRC_DIR}/common)
set (SAMPLE_VGS_DIR	${APP_SRC_DIR}/vgs)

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

	set(SAMPLE_APP_VGS sample_vgs)
else()
	add_definitions(-DSENSOR0_TYPE=X86_LOGITECH_HD720)
	add_definitions(-DSENSOR1_TYPE=SONY_IMX327_MIPI_2M_30FPS_12BIT)
	set(SAMPLE_APP_VGS sample_vgs_x86)
endif()

set(TARGET_BOARD $ENV{TARGET_BOARD})
message("TARGET_BOARD = ${TARGET_BOARD}")
if(TARGET_BOARD STREQUAL "fpga")
	message("fpga!")
	add_compile_definitions(FPGA_DEBUG)
else()
	message("not fpga!")
endif()

add_executable(
    ${SAMPLE_APP_VGS}
	${SAMPLE_VGS_DIR}/sample_vgs.c
)
message(STATUS, "777777777777-MPI_BASE_LIB=${MPI_BASE_LIB}")
TARGET_LINK_LIBRARIES(${SAMPLE_APP_VGS}
	-Wl,--start-group
	dl
	pthread
	stdc++
	${MPI_BASE_LIB}
	-Wl,--end-group
)

