#!/bin/bash
# build atbm6062cu wifi driver by vendor build_driver.sh

DRV_DIR=$(cd "$(dirname "$0")" && pwd)

function build_all()
{
	if [ "x${TARGET_NET_TYPE}" != "x""wifi" ] ; then
		echo "skip atbm6062cu wifi driver, TARGET_NET_TYPE=${TARGET_NET_TYPE}"
		return
	fi

	echo -e "\n\n=====build atbm6062cu wifi driver====="
	cd ${DRV_DIR}
	./build_driver.sh tx5110
	if [ $? -ne 0 ] ; then
		echo "build atbm6062cu wifi driver error"
		exit 1
	fi

	cp ${DRV_DIR}/driver_install/ATBM6x6x_wifi_usb.ko ${TARGET_STAGING_MODULE}/
	cp ${DRV_DIR}/driver_install/cfg80211.ko ${TARGET_STAGING_MODULE}/

	# sync wifi driver into rootfs_patch for manual update
	mkdir -p ${DRV_DIR}/out/rootfs_patch/usr/lib/modules
	cp ${DRV_DIR}/driver_install/ATBM6x6x_wifi_usb.ko ${DRV_DIR}/out/rootfs_patch/usr/lib/modules/
	cp ${DRV_DIR}/driver_install/cfg80211.ko ${DRV_DIR}/out/rootfs_patch/usr/lib/modules/

	# sync ble host files for manual update
	# - atbm_cli / atbm_tool: ble test tools over /dev/atbm_ioctl, go to rootfs_patch
	# - libnimble_linux.a: ble host stack, statically linked by the app in
	#   tx5110cv206_project/mixed_tsing_project (third_party_lib), not installed to rootfs
	mkdir -p ${DRV_DIR}/out/rootfs_patch/usr/bin
	cp ${DRV_DIR}/driver_install/atbm_cli \
	   ${DRV_DIR}/driver_install/atbm_tool \
	   ${DRV_DIR}/out/rootfs_patch/usr/bin/

	# app project lives beside the sdk: <sdk>/../tx5110cv206_project/mixed_tsing_project
	APP_THIRD_PARTY_LIB=${NIMBLE_LIB_DIR:-$(cd ${DRV_DIR}/../.. && pwd)/../tx5110cv206_project/mixed_tsing_project/third_party_lib}
	if [ -d ${APP_THIRD_PARTY_LIB} ]; then
		cp ${DRV_DIR}/driver_install/libnimble_linux.a ${APP_THIRD_PARTY_LIB}/
	else
		echo "warn: ${APP_THIRD_PARTY_LIB} not found, skip libnimble_linux.a sync"
	fi
}

function clean()
{
	echo -e "\n\n=====clean atbm6062cu wifi driver====="
	cd ${DRV_DIR}
	./build_driver.sh tx5110 clean
	rm -f ${TARGET_STAGING_MODULE}/ATBM6x6x_wifi_usb.ko
	rm -f ${TARGET_STAGING_MODULE}/cfg80211.ko
}

if [ $1 == "all" ] ; then
	build_all $1
elif [ $1 == "clean" ] ; then
	clean $1
else
	echo "$(pwd)/build.sh pere($1) err, should be all/clean"
fi
