
set(SAMPLE_APP_CVE sample_cve)
set(SAMPLE_APP_BIS sample_bis)

set (SAMPLE_COMMON_DIR ${APP_SRC_DIR}/common)
set (SAMPLE_CVE_DIR ${APP_SRC_DIR}/trp/cve)

set(START_GRP "-Wl,--start-group")
set(END_GRP "-Wl,--end-group")

link_directories($ENV{TARGET_STAGING_LIB}/opencv4/3rdparty)
link_directories($ENV{TARGET_STAGING_LIB})

add_executable(
	${SAMPLE_APP_CVE}
	${SAMPLE_CVE_DIR}/sample_cve.c
)

if(TARGET_CHIPSERIES STREQUAL TX5336EX)
    target_link_libraries(${SAMPLE_APP_CVE} ${START_GRP}
		libcve.a
		stich
		opencv_world
		opencv_img_hash
		ade
		zlib
		libopenjp2
		libjpeg-turbo
		libpng
		libwebp
		quirc
		tegra_hal
		${MPI_BASE_LIB}
		dl
		rt
	${END_GRP})

	add_executable(
		${SAMPLE_APP_BIS}
		${SAMPLE_COMMON_DIR}/sample_comm_isp.c
		${SAMPLE_COMMON_DIR}/sample_comm_sys.c
		${SAMPLE_COMMON_DIR}/sample_comm_vi.c
		${SAMPLE_COMMON_DIR}/sample_comm_vpss.c
		${SAMPLE_COMMON_DIR}/sample_comm_venc.c
		${SAMPLE_COMMON_DIR}/sample_comm_cpm.c
		${SAMPLE_CVE_DIR}/sample_bis.c
	)

	target_link_libraries(${SAMPLE_APP_BIS} ${START_GRP}
		${MPI_BASE_LIB}
		cve
		stich
		dl
		rt
		stdc++
	${END_GRP})

else()
	target_link_libraries(${SAMPLE_APP_CVE} ${START_GRP} libcve.a dl rt ${MPI_BASE_LIB} ${END_GRP})
endif()