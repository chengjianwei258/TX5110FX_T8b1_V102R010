#!/bin/bash

source ${TARGET_BUILD_DIR}/scripts/common_set.sh

# $1=all|clean

# do two things:
# 	1: build
# 	2: cp so to ${TARGET_OUT_DIR}/staging
# 	   cp ko to ${TARGET_OUT_DIR}/staging/module

function build_all()
{
	if [ "${TARGET_THUNDERBOOT}" = "enable" ]; then
		for ko in ./module/${TARGET_LIBC}/*.ko; do
            base_ko=$(basename "$ko")
            if [ "$base_ko" != "hx280enc.ko" ]; then
                cp -aprf "$ko" "${TARGET_OUT_DIR}/staging/module"
            fi
        done
    else
        cp ./module/${TARGET_LIBC}/*ko ${TARGET_OUT_DIR}/staging/module  -aprf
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
