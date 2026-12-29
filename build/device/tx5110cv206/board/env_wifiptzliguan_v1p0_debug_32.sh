#!/bin/bash

export TARGET_UBOOT_DEFCONFIG="ts_tx5110cv206_wifiptzliguan_defconfig"
export TARGET_KERNEL_DEFCONFIG="ts_tx5110cv206_wifiptzliguan_defconfig"
export TARGET_DTB="ts-tx5110cv206-wifiptzliguan.dtb"
export TARGET_FIT_ITS="ts-tx5110cv206-wifiptzliguan.its"
export TARGET_FIT_ITB="ts-tx5110cv206-wifiptzliguan.itb"
export TARGET_IMAGE_TYPE="sflash"
export TARGET_ROOTFS_CUSTOM=""
################################################################################
# 						common env import from fastboot
################################################################################
export TARGET_KERNEL_TYPE="compressed"
export TARGET_LIBS_TYPE="static"
export TARGET_KERNEL_SYSFS="enable"
export TARGET_KERNEL_DRV_EXPORT="disable"
export TARGET_MPP_PRELOAD="disable"
export TARGET_SDK_ISP_DRV_PACK="TRUE"
export TARGET_INSTALL_MOD_PATH=""
################################################################################
# 						fastboot private config below
################################################################################
export TARGET_ROOTFS_TYPE=""
export TARGET_SYSTEM_PARTITION=""
export TARGET_KERNEL_RELEASE=""
export TARGET_NET_TYPE="wifi"
export TARGET_TEST_MODE=""
export TARGET_SDK_BOOT_MODE=""
export TARGET_FAST_APP=""
export TARGET_FAST_APP_PARA=""
export TARGET_DYNAMIC_DEV_FILE=""

#TARGET_LOADER_2="${TARGET_PREBUILTS_DIR}/tsbin/tx5110cv206/ddr_init.bin"
TARGET_LOADER_2="${TARGET_PREBUILTS_DIR}/tsbin/tx5110cv206/ddr2_1333.bin"
#TARGET_LOADER_2="${TARGET_PREBUILTS_DIR}/tsbin/tx5110cv206/ddr2_1333_aov.bin"

################################################################################
compiler_uclibc
#compiler_glibc
