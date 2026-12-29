cmake_minimum_required(VERSION 3.5)
set(TARGET_NAME sample_mvd)
project(${TARGET_NAME})

set (TEST_SAMPLE_COMMON_DIR  $ENV{TARGET_APPS_DIR}/sample/common)
set (SAMPLE_MVD_DIR          ${APP_SRC_DIR}/mvd)

set(START_GRP "-Wl,--start-group")
set(END_GRP "-Wl,--end-group")

include_directories(${TEST_SAMPLE_COMMON_DIR})
include_directories($ENV{TARGET_STAGING_INC})
link_directories($ENV{TARGET_STAGING_LIB})

#include($ENV{TARGET_APPS_DIR}/sample/common.cmake) 

message("include_dir=$ENV{TARGET_STAGING_INC}")
message("link_dir=$ENV{TARGET_STAGING_LIB}")

set(ALGO_LIB 
	algmotiondetmvd
    algcommon
    algutil_cv
)

add_executable( ${TARGET_NAME}
    ${SAMPLE_MVD_DIR}/sample_mvd.c
    ${TEST_SAMPLE_COMMON_DIR}/sample_comm_isp.c
    ${TEST_SAMPLE_COMMON_DIR}/sample_comm_sys.c
    ${TEST_SAMPLE_COMMON_DIR}/sample_comm_vi.c
    ${TEST_SAMPLE_COMMON_DIR}/sample_comm_venc.c
    ${TEST_SAMPLE_COMMON_DIR}/sample_comm_vpss.c
    ${TEST_SAMPLE_COMMON_DIR}/sample_comm_cpm.c
    ${TEST_SAMPLE_COMMON_DIR}/soft_line.c
)


message( "MPI_BASE_LIB=${MPI_BASE_LIB}")

target_link_libraries(${TARGET_NAME} ${START_GRP} dl pthread stdc++ rtsp_server_gb 
           ${MPI_BASE_LIB} 
           ${ALGO_LIB} 
           ${END_GRP}
)

target_compile_options(${TARGET_NAME} PRIVATE -Wno-error=unused-variable)
install(TARGETS ${TARGET_NAME} DESTINATION bin)

