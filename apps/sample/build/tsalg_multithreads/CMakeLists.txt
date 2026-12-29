set (SAMPLE_ALG_THREADS_DIR            ${APP_SRC_DIR}/tsalg_multithreads)
set (SAMPLE_COMMON_DIR                 ${APP_SRC_DIR}/common)
#################################### Include Directories #######################################
include_directories(${MPP_ROOT_DIR})
include_directories(${SAMPLE_ALG_THREADS_DIR}/include)

if ($ENV{TARGET_UCLIBC} MATCHES uclibc)
    set(LIBC uclibc)
else ()
    set(LIBC glibc)
endif ()

################################################ clock_app_test ###################################################
set(SAMPLE_APP_ALG_THREADS sample_tsalg_multithreads)

set(ALGO_LIB 
	trp
	algbodydetect
	algpcppdetect
	algcommon
	algutil_cv
)


add_executable(${SAMPLE_APP_ALG_THREADS}
	${SAMPLE_ALG_THREADS_DIR}/sample_tsalg_multithreads.c
	${SAMPLE_COMMON_DIR}/sample_comm_util.c
)

TARGET_LINK_LIBRARIES(${SAMPLE_APP_ALG_THREADS} -Wl,--start-group dl pthread stdc++ 
	${MPI_BASE_LIB}
	${RNE_LIBS}
	${ALGO_LIB}
	-Wl,--end-group
)
