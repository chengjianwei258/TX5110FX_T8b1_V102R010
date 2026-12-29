
set(SAMPLE_APP_FIT_IMAGE sample_fit_image)

set (SAMPLE_COMMON_DIR ${APP_SRC_DIR}/common)
set (SAMPLE_FIT_IMAGE_DIR ${APP_SRC_DIR}/fit_image)

set(START_GRP "-Wl,--start-group")
set(END_GRP "-Wl,--end-group")

link_directories($ENV{TARGET_STAGING_LIB})

if(TARGET_CHIPSERIES STREQUAL TX5336EX)
	add_executable(
		${SAMPLE_APP_FIT_IMAGE}
		${SAMPLE_COMMON_DIR}/sample_comm_isp.c
		${SAMPLE_COMMON_DIR}/sample_comm_sys.c
		${SAMPLE_COMMON_DIR}/sample_comm_vi.c
		${SAMPLE_COMMON_DIR}/sample_comm_vpss.c
		${SAMPLE_COMMON_DIR}/sample_comm_venc.c
		${SAMPLE_COMMON_DIR}/sample_comm_cpm.c
		${SAMPLE_FIT_IMAGE_DIR}/sample_fit_image.c
	)

	target_link_libraries(${SAMPLE_APP_FIT_IMAGE} ${START_GRP}
		${MPI_BASE_LIB}
		dl
		rt
		stdc++
	${END_GRP})
endif()