#!/bin/bash

source ${TARGET_BUILD_DIR}/scripts/common_set.sh

# $1=all|clean

# do two things:
# 	1: build
# 	2: cp so to ${TARGET_OUT_DIR}/staging
# 	   cp ko to ${TARGET_OUT_DIR}/staging/module

function build_all()
{
	if [ -n "$(ls -A ./lib/${TARGET_LIBC})" ]; then
	    cp ./lib/${TARGET_LIBC}/* ${TARGET_STAGING_LIB}  -aprf
	fi
	if [ -n "$(ls -A ./lib/bin/${TARGET_LIBC})" ]; then
	    cp ./lib/bin/${TARGET_LIBC}/* ${TARGET_STAGING_BIN}  -aprf
	fi
	if [ "${TARGET_THUNDERBOOT}" = "enable" ]; then
		for ko in ./module/${TARGET_LIBC}/*.ko; do
			base_ko=$(basename "$ko")
			if [ "$base_ko" != "sys.ko" ] && [ "$base_ko" != "vpe.ko" ]; then
				cp -aprf "$ko" "${TARGET_STAGING_MODULE}"
			fi
		done
	else
        cp ./module/${TARGET_LIBC}/*ko ${TARGET_STAGING_MODULE}  -aprf
    fi
	if [ "$(ls -A ./config/)" ]; then
		cp ./config/* ${TARGET_OUT_DIR}/rootfs/root
	fi
}

function clean()
{
	echo "clean"
}

if [ $1 == "all" ] ; then
	build_all $1
elif [ $1 == "clean" ] ; then
	clean $1
else
	echo "$(pwd)/build.sh pere($1) err, should be all/clean"
fi
