

set (SAMPLE_COMMON_DIR       ${APP_SRC_DIR}/common)
set (SAMPLE_LOOP_DIR         ${APP_SRC_DIR}/sample_demo)
set (SAMPLE_OSD_DIR          ${APP_SRC_DIR}/common/osd)
set (SAMPLE_AUDIO_DIR        ${APP_SRC_DIR}/audio)
set (DEMO_COMMON_DIR         ${SAMPLE_LOOP_DIR}/common)
set (SAMPLE_SD_SRC           ${APP_SRC_DIR}/sample_demo/sd/src)
set (SAMPLE_SD_INC           ${APP_SRC_DIR}/sample_demo/sd/inc)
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

	set(SAMPLE_APP_DEMO sample_demo)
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

if("${TARGET_CHIPSERIES}" STREQUAL "TX5339AX" OR "${TARGET_CHIPSERIES}" STREQUAL "TX5368AX" OR "${TARGET_CHIPSERIES}" STREQUAL "TX5336EX"
OR "${TARGET_CHIPSERIES}" STREQUAL "TX5326GX")
	option(USE_VQE_WEBRTC "use vqe webrtc type" ON)
	option(USE_VQE_WEBRTC_ARRCH64 "use vqe webrtc type" ON)
	option(USE_VQE_NN_MONO_8k "use vqe nn type" OFF)
	option(USE_VQE_NN_STEREO_8k "use vqe nn type" OFF)
	option(USE_VQE_NN_MONO_16k "use vqe nn type" OFF)
	option(USE_VQE_NN_STEREO_16k "use vqe nn type" OFF)
	option(USE_VQE_STEREO_MODEL "use vqe mvdr type" OFF) # OFF: dual mic use mvdr

	list(FIND MPI_BASE_LIB aiisp index)
	message(STATUS "aiisp_idx:${index}")
	if(index GREATER_EQUAL 0)
		set(AIISP_SO "libaiisp.so")
		list(REMOVE_ITEM MPI_BASE_LIB aiisp)
	endif()
	message(STATUS "MPI_BASE_LIB:${MPI_BASE_LIB}")
else()
	option(USE_VQE_WEBRTC "use vqe webrtc type" ON)
	option(USE_VQE_STEREO_MODEL "use vqe stereo model type" OFF)
	option(USE_VQE_NN_MONO_16k "use vqe nn type" OFF)
	option(USE_VQE_NN_MONO_8k "use vqe nn type" OFF)
	option(USE_VQE_NN_STEREO_16k "use vqe nn type" OFF)
	if("${TARGET_CHIPSERIES}" STREQUAL "TX5112DX" OR "${TARGET_CHIPSERIES}" STREQUAL "TX5239DX")
		option(USE_VQE_WEBRTC_NN "use vqe webrtc type" OFF)
	elseif("${TARGET_CHIPSERIES}" STREQUAL "TX5110FX")
		option(USE_VQE_WEBRTC_NN "use vqe webrtc type" OFF)
	endif()
endif()

if (USE_VQE_NN_MONO_8k OR USE_VQE_NN_STEREO_8k OR USE_VQE_NN_MONO_16k OR USE_VQE_NN_STEREO_16k)
	add_definitions(-DVQE_NN)
	set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wno-error=unused-variable")

	if (USE_VQE_NN_MONO_8k)
		add_definitions(-DVQE_NN_MONO_8K)
	elseif (USE_VQE_NN_STEREO_8k)
		add_definitions(-DVQE_NN_STEREO_8K)
	elseif (USE_VQE_NN_MONO_16k)
		add_definitions(-DVQE_NN_MONO_16K)
	elseif (USE_VQE_NN_STEREO_16k)
		add_definitions(-DVQE_NN_STEREO_16K)
	endif ()
	if(USE_VQE_STEREO_MODEL)
		add_definitions(-DVQE_STEREO_MODEL)
	endif ()

	set (VQE_LIB
		libalganraec.a
		libalgwebrtc3a.a
		libalgsolvqenn.a
		librne_common.a
		librne_rt.a
		librne_pal_linux.a
		libtrp.a
		libalgcommon.a
	)
elseif (USE_VQE_WEBRTC)
	add_definitions(-DVQE_WEBRTC)
	
	if(USE_VQE_WEBRTC_ARRCH64)
		set (VQE_LIB
			libalgwebrtc3a.a
			libalgmmsens.a
			libalgomlsa.a
			libalgnoisegate.a
			libalgvqesolwebrtc3a.a
			libalgcommon.a
		)
		if("${TARGET_CHIPSERIES}" STREQUAL "TX5336EX" OR "${TARGET_CHIPSERIES}" STREQUAL "TX5326GX")
			set (VQE_LIB ${VQE_LIB}
				libalgadaptaec.a
				libalgsolvqestereo.a
				libalganrnn.a
				libalgutil_sp.a
				librne_common.a
				librne_pal_linux.a
				librne_rt.a
				libtrp.a)
		endif()
	else()
		set (VQE_LIB
			libalgwebrtc3a.a
			libalgmmsens.a
			libalgomlsa.a
			libalgnoisegate.a
			libalgvqesolwebrtc3a.a
			libalgcommon.a
			libNE10_intrinsic.a
		)
		if("${TARGET_CHIPSERIES}" STREQUAL "TX5112DX" OR
		   "${TARGET_CHIPSERIES}" STREQUAL "TX5239DX" OR
		   "${TARGET_CHIPSERIES}" STREQUAL "TX5110FX")
			set (VQE_LIB ${VQE_LIB}
				libalganrnn.a
				libalgutil_sp.a
				librne_common.a
				librne_pal_linux.a
				librne_rt.a
				libtrp.a
			)
		endif()
	endif()
	if(USE_VQE_WEBRTC_NN)
		add_definitions(-DVQE_WEBRTC_NN)
	endif()
endif()

message(STATUS "AIISP_SO:${AIISP_SO}")

if(TARGET_CHIPSERIES STREQUAL TX5110FPGA OR TARGET_CHIPSERIES STREQUAL TX5110FX OR TARGET_CHIPSERIES STREQUAL TX5326GX)

	add_executable(
		${SAMPLE_APP_DEMO}
		${SAMPLE_COMMON_DIR}/sample_comm_isp.c
		${SAMPLE_COMMON_DIR}/sample_comm_sys.c
		${SAMPLE_COMMON_DIR}/sample_comm_vi.c
		${SAMPLE_COMMON_DIR}/sample_comm_vpss.c
		${SAMPLE_COMMON_DIR}/loadbmp.c
		${SAMPLE_COMMON_DIR}/soft_line.c
		${SAMPLE_COMMON_DIR}/sample_comm_venc.c
		# ${DEMO_COMMON_DIR}/sample_comm_venc.c
		${DEMO_COMMON_DIR}/sample_comm_util.c
		${DEMO_COMMON_DIR}/sample_comm_region.c
		${DEMO_COMMON_DIR}/sample_comm_audio.c
		${SAMPLE_OSD_DIR}/bitmap.c
		${SAMPLE_OSD_DIR}/osd_truetype.c
		${SAMPLE_OSD_DIR}/osd_timestamp.c
		${SAMPLE_LOOP_DIR}/demo_comm_venc.c
		${SAMPLE_LOOP_DIR}/demo_comm_audio.c
		${SAMPLE_LOOP_DIR}/auto_sense.c
		${SAMPLE_SD_SRC}/record.c
		${SAMPLE_SD_SRC}/common.c
		${SAMPLE_SD_SRC}/ringBuffer.c
		${SAMPLE_SD_SRC}/s_file.c
		${SAMPLE_SD_SRC}/tfcard.c
	)
	target_compile_options(${SAMPLE_APP_DEMO} PRIVATE -Wno-format-truncation)
	target_include_directories(${SAMPLE_APP_DEMO} PRIVATE ${SAMPLE_SD_INC})
	target_sources(${SAMPLE_APP_DEMO} PRIVATE
		${SAMPLE_LOOP_DIR}/sample_demo_c.c
	)
	SET(RNE_LIBS rne_rt rne_pal_linux rne_common)
	TARGET_LINK_LIBRARIES(${SAMPLE_APP_DEMO} -Wl,--start-group dl pthread stdc++ 
	${MPI_BASE_LIB} 
	${VQE_LIB}
	libalgopus.a
	libalgaacenc.a
	libalgaacdec.a
	libalgg726.a
	libalgadpcm.a
	libalgg711.a
	libavformat.a
	libavcodec.a
	libavutil.a
	algcommon algutil_cv algpcppdetect ${RNE_LIBS} -Wl,--end-group)

endif()

