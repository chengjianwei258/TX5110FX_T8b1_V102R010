#!/bin/bash

function genimg_update_ini()
{
	local ini=$TARGET_OUT_DIR/update.ini

	#if [ ! -f ${ini} ]; then
		echo "[env]" > ${ini}
		echo "swupdate_reset_env = y" >> ${ini}
		echo "[uboot]" >> ${ini}
		echo "swupdate_fip_flag = y" >> ${ini}
		echo "fit_name = fip_${TARGET_CHIP}_${TARGET_BOARD}.bin" >> ${ini}
		#echo "fit_mmc_size = 0x1000" >> ${ini}
		echo "[kernel]" >> ${ini}
		echo "swupdate_kernel_flag = y" >> ${ini}
		echo "kernel_name = ${TARGET_FIT_ITB}" >> ${ini}
		#echo "kernel_mmc_size = 0x8000" >> ${ini}

		if [ "x"${TARGET_IMAGE_TYPE} == "x""sflash" ]; then
			echo "[rootfs]" >> ${ini}
			echo "swupdate_rootfs_flag = y" >> ${ini}
			echo "rootfs_name = rootfs.squashfs" >> ${ini}
			echo "[usrfs]" >> ${ini}
			echo "swupdate_usrfs_flag = y" >> ${ini}
			echo "rootfs_name = usrfs.squashfs" >> ${ini}
		elif [ "x"${TARGET_IMAGE_TYPE} == "x""initrd" ]; then
			echo "[rootfs]" >> ${ini}
			echo "swupdate_rootfs_flag = y" >> ${ini}
			echo "rootfs_name = rootfs.initrd" >> ${ini}
			echo "[usrfs]" >> ${ini}
			echo "swupdate_usrfs_flag = y" >> ${ini}
			echo "rootfs_name = system.squashfs" >> ${ini}
		elif [ "x"${TARGET_IMAGE_TYPE} == "x""nand" ]; then
			echo "[rootfs]" >> ${ini}
			echo "swupdate_rootfs_flag = y" >> ${ini}
			echo "rootfs_name = rootfs.ubi" >> ${ini}
		else
			echo "[rootfs]" >> ${ini}
			echo "swupdate_rootfs_flag = y" >> ${ini}
			echo "rootfs_name = rootfs.ext4.gz" >> ${ini}
		fi
	#fi
}

function genimg_firmware_version_ini()
{
	if [ ! -d "${TARGET_KERNEL_DIR}/.git" -o ! -d "${TARGET_UBOOT_DIR}/.git" ]; then
		echo ".git not exist, genimg_firmware_version_ini bypass!"
		return 0
	else
		echo ".git exist, run genimg_firmware_version_ini!"
	fi

	local ini=$TARGET_OUT_DIR/rootfs/etc/firmware_version.ini

	local tag_ver=`cd $TARGET_UBOOT_DIR; git describe --tags --abbrev=0 2>/dev/null || true`
	local uboot_ver=`cd $TARGET_UBOOT_DIR; git describe --abbrev=12 2>/dev/null || true | \
			awk -F- '{printf("-%05d-%s", $(NF-1),substr($(NF),0,13))}'`
	uboot_ver="$tag_ver$uboot_ver"

	tag_ver=`cd $TARGET_KERNEL_DIR; git describe --tags --abbrev=0 2>/dev/null || true`
	local kernel_ver=`cd $TARGET_KERNEL_DIR; git describe --abbrev=12 2>/dev/null || true | \
			awk -F- '{printf("-%05d-%s", $(NF-1),substr($(NF),0,13))}'`
	kernel_ver="$tag_ver$kernel_ver"

	tag_ver=`cd $TARGET_OUT_DIR/../prebuilts/; git describe --tags --abbrev=0 2>/dev/null || true`
	local rootfs_ver=`cd $TARGET_OUT_DIR/../prebuilts/; git describe --abbrev=12 2>/dev/null || true | \
			awk -F- '{printf("-%05d-%s", $(NF-1),substr($(NF),0,13))}'`
	rootfs_ver="$tag_ver$rootfs_ver"
	#local libs_ver=`cd $TARGET_OUT_DIR/../libs/; git describe --abbrev=12 | \
	#		awk -F- '{printf("-%05d-%s", $(NF-1),substr($(NF),0,13))}'`

	if [ ! -d "$TARGET_OUT_DIR/rootfs/etc/" ]; then
		mkdir -p $TARGET_OUT_DIR/rootfs/etc/
	else
		rm -f $ini
	fi

	echo "[uboot]" > ${ini}
	echo "uboot_ver = $uboot_ver" >> ${ini}

	echo "[kernel]" >> ${ini}
	echo "kernel_ver = $kernel_ver" >> ${ini}

	echo "[rootfs]" >> ${ini}
	echo "rootfs_ver = $rootfs_ver" >> ${ini}

	#echo "[libs]" >> ${ini}
	#echo "libs_ver = $libs_ver" >> ${ini}
}

function genimg_sflash_cramfs()
{
	if [ "x"${TARGET_ROOTFS_CUSTOM} != "x""" ] ; then
		FAKEROOTDONTTRYCHOWN=1 fakeroot -- ${TARGET_BUILD_DIR}/tools/cramfs/fakeroot_custom_0
	else
		FAKEROOTDONTTRYCHOWN=1 fakeroot -- ${TARGET_BUILD_DIR}/tools/cramfs/fakeroot
	fi
	genimg_update_ini
}

function genimg_sflash_squashfs()
{
    if [ "x"${TARGET_ROOTFS_CUSTOM} != "x""" ] ; then
		FAKEROOTDONTTRYCHOWN=1 fakeroot -- ${TARGET_BUILD_DIR}/tools/squashfs/fakeroot_custom_0
	else
		FAKEROOTDONTTRYCHOWN=1 fakeroot -- ${TARGET_BUILD_DIR}/tools/squashfs/fakeroot
	fi
	genimg_update_ini
}

function genimg_initrd_squashfs()
{
	FAKEROOTDONTTRYCHOWN=1 fakeroot -- ${TARGET_BUILD_DIR}/tools/initrd/fakeroot
	genimg_update_ini
}

function gen_fip_kernel_bin()
{
	echo -e "\n\n=====gen fit bin====="

	local packtool=${TARGET_BUILD_DIR}/tools/pack-util/pack-util
	local bl2=${TARGET_LOADER_2%.bin}_start_kernel.bin
	local bl2_short
	local bl2_short_path
	local kernel=${TARGET_OUT_DIR}/${TARGET_FIT_ITB}
	local fip
	local fip_uart

	bl2_short=${bl2##*/}
	bl2_short=${bl2_short%.bin}

	fip=fip_${TARGET_CHIP}_${TARGET_BOARD}_${bl2_short}.bin
	fip_uart=fip_uart_${TARGET_CHIP}_${TARGET_BOARD}_${bl2_short}.bin

	if [ ! -f ${packtool} ]; then
		cd ${TARGET_BUILD_DIR}/tools/pack-util/
		make
		cd -
	fi

	if [ ! -f ${packtool} ] \
	  || [ -z ${bl2} ] \
	  || [ ! -f ${kernel} ] ; then
		echo "gen fip bin error, file not exist"
		echo "fiptool: ${packtool}"
		echo "bl2: ${bl2}"
		echo "kernel: ${kernel}"
		exit 1
	fi

	${packtool} -o ${TARGET_OUT_DIR}/ddr_init.bin ${bl2}
	${packtool} -o ${TARGET_OUT_DIR}/kernel.bin ${kernel}

	dd if=${TARGET_OUT_DIR}/ddr_init.bin of=${TARGET_OUT_DIR}/${fip} bs=512 seek=0
	dd if=${TARGET_OUT_DIR}/kernel.bin of=${TARGET_OUT_DIR}/${fip} bs=512 seek=128
	if [ $? == 0 ] ; then
		echo "generate $TARGET_OUT_DIR/${fip} success"
		#cp $TARGET_OUT_DIR/${fip} $TARGET_OUT_DIR/fip_${TARGET_CHIP}_${TARGET_BOARD}.bin
		mv ${TARGET_OUT_DIR}/ddr_init.bin $TARGET_OUT_DIR/${fip_uart}
	else
		echo "generate $TARGET_OUT_DIR/${fip} fail"
	fi

	rm  ${TARGET_OUT_DIR}/kernel.bin
}

function genimg_kernel_rootfs_fit()
{

	echo -e "\n\n=====packet fit====="

	local mkimage=${TARGET_UBOOT_DIR}/tools/mkimage
	local image=${TARGET_KERNEL_DIR}/arch/${TARGET_ARCH}/boot/Image
	local zImage=${TARGET_KERNEL_DIR}/arch/${TARGET_ARCH}/boot/zImage
	local dtb="${TARGET_KERNEL_DIR}/arch/${TARGET_ARCH}/boot/dts/"
	local dtb=${dtb}"${TARGET_VENTOR}/${TARGET_DTB}"

	local its=${TARGET_UBOOT_DIR}/fit/${TARGET_FIT_ITS}


	cd ${TARGET_OUT_DIR}

	cp ${image} ./
	cp ${zImage} ./
	cp ${dtb} ./
	cp ${its} ./

	echo mk ${mkimage}
	echo its ${its}
	echo itb ${TARGET_FIT_ITB}

	${mkimage} -f ${TARGET_FIT_ITS} ${TARGET_FIT_ITB_RAMDISK}

	#cat zImage > ${TARGET_FIT_ITB_RAMDISK};
	#cat ${TARGET_DTB} >> ${TARGET_FIT_ITB_RAMDISK}
	rm -rf Image zImage ${TARGET_FIT_ITS} ${TARGET_DTB}
}

function append_isp_bin()
{
	echo -e "\n\n=====append isp bin====="

	local packtool=${TARGET_BUILD_DIR}/tools/pack-util/pack-util
	local isp_bin=${TARGET_ISP_BARE_FILE}

	local fip=fip_${TARGET_CHIP}_${TARGET_BOARD}.bin

	if [ ! -f ${packtool} ]; then
		cd ${TARGET_BUILD_DIR}/tools/pack-util/
		make
		cd -
	fi

	if [ ! -f ${packtool} ] \
	  || [ ! -f ${fip} ] \
	  || [ ! -f ${isp_bin} ] ; then
		echo "append isp bin error, file not exist"
		echo "fiptool: ${packtool}"
		echo "fip: ${fip}"
		echo "isp_bin: ${isp_bin}"
		exit 1
	fi

	${packtool} -o ${TARGET_OUT_DIR}/isp_bare_p.bin ${isp_bin}

	dd if=${TARGET_OUT_DIR}/isp_bare_p.bin of=${TARGET_OUT_DIR}/${fip} bs=1024 seek=$((64+448+3584))
	if [ $? == 0 ] ; then
		echo "append isp bin to $TARGET_OUT_DIR/${fip} success"
	else
		echo "append isp bin to $TARGET_OUT_DIR/${fip} fail"
	fi

	rm ${TARGET_OUT_DIR}/isp_bare_p.bin
}

function size_append()
{
	local dec_size=$(stat -c "%s" $1)
	local out=$(printf "%08x\n" $dec_size | \
	sed 's/\(..\)/\1 /g' | { \
		read ch0 ch1 ch2 ch3; \
		for ch in $ch3 $ch2 $ch1 $ch0; do \
			printf '\\x'"$ch"; \
		done; \
	})
    printf "$out"
}

function compress_kernel()
{
	set -x
	echo -e "\n\n=====compress kernel image====="

	local packtool=${TARGET_BUILD_DIR}/tools/pack-util/pack-util
	local image=${TARGET_KERNEL_DIR}/arch/${TARGET_ARCH}/boot/Image
	local zImage=${TARGET_KERNEL_DIR}/arch/${TARGET_ARCH}/boot/zImage
	local dtb="${TARGET_KERNEL_DIR}/arch/${TARGET_ARCH}/boot/dts/"
	local dtb=${dtb}"${TARGET_VENTOR}/${TARGET_DTB}"
	local kernel=${TARGET_OUT_DIR}/kernel.bin
	local compressed_kernel=${TARGET_OUT_DIR}/compressed_kernel.bin
	local pack_compressed_kernel=${TARGET_OUT_DIR}/pack_compressed_kernel.bin

	if [ ! -f ${packtool} ] \
	  || [ ! -f ${image} ] \
	  || [ ! -f ${dtb} ] ; then
		echo "compress kernel image error, file not exist"
		echo "fiptool: ${packtool}"
		echo "image: ${image}"
		echo "dtb: ${dtb}"
		exit 1
	fi

	(cat ${image} | lz4c -l -c1 stdin stdout && size_append ${image}) > ${compressed_kernel}

	echo "" > ${pack_compressed_kernel}
	echo "" > dtb.bin

	${packtool} -o ${pack_compressed_kernel} ${compressed_kernel}
	${packtool} -o dtb.bin ${TARGET_DTB}
	cat ${pack_compressed_kernel} > ${TARGET_FIT_ITB}; cat dtb.bin >> ${TARGET_FIT_ITB}
	cp ${TARGET_FIT_ITB} ${kernel}
	rm -rf dtb.bin
	# rm -rf ${pack_compressed_kernel} ${compressed_kernel}

	if [ $? == 0 ] ; then
		echo "compress kernel image to ${kernel} success"
	else
		echo "compress kernel image to ${kernel} fail"
	fi
set +x
}
function gen_kernel_bin()
{
	echo -e "\n\n=====gen kernel bin====="

	local packtool=${TARGET_BUILD_DIR}/tools/pack-util/pack-util
	local kernel=${TARGET_OUT_DIR}/${TARGET_FIT_ITB}
	local fip

	fip=fip_${TARGET_CHIP}_${TARGET_BOARD}.bin

	if [ ! -f ${packtool} ]; then
		cd ${TARGET_BUILD_DIR}/tools/pack-util/
		make
		cd -
	fi

	if [ ! -f ${fip} ]; then
		gen_fip_bin
	fi

	if [ ! -f ${packtool} ] \
	  || [ ! -f ${kernel} ]  ; then
		echo "gen fip bin error, file not exist"
		echo "fiptool: ${packtool}"
		echo "kernel: ${kernel}"
		exit 1
	fi
	if [ "x"${TARGET_KERNEL_TYPE} == "x""compressed" ] ; then
		${packtool} -o ${TARGET_OUT_DIR}/kernel.bin ${kernel}
	else
		cp ${kernel} kernel.bin
	fi
	if [ "x"${TARGET_ISP_BARE} == "x""enable" ] ; then
		if [ "x"${TARGET_DECOMPRESS_KERNEL_IN_ISP_BARE} == "x""enable" ] ; then
			compress_kernel
		fi
	fi
	dd if=${TARGET_OUT_DIR}/kernel.bin of=${TARGET_OUT_DIR}/${fip} bs=512 seek=1024
	if [ $? == 0 ] ; then
		echo "generate $TARGET_OUT_DIR/${fip} success"
	else
		echo "generate $TARGET_OUT_DIR/${fip} fail"
	fi

	rm ${TARGET_OUT_DIR}/kernel.bin
	if [ "x"${TARGET_ISP_BARE} == "x""enable" ] ; then
		append_isp_bin
	fi
}

function genimg_kernel_fit()
{

	echo -e "\n\n=====packet fit====="

	local mkimage=${TARGET_UBOOT_DIR}/tools/mkimage
	local image=${TARGET_KERNEL_DIR}/arch/${TARGET_ARCH}/boot/Image
	local zImage=${TARGET_KERNEL_DIR}/arch/${TARGET_ARCH}/boot/zImage
	local dtb="${TARGET_KERNEL_DIR}/arch/${TARGET_ARCH}/boot/dts/"
	local dtb=${dtb}"${TARGET_VENTOR}/${TARGET_DTB}"

	local its=${TARGET_UBOOT_DIR}/fit/${TARGET_FIT_ITS}

	cd ${TARGET_OUT_DIR}

	cp ${image} ./
	cp ${zImage} ./
	cp ${dtb} ./
	cp ${its} ./

	echo mk ${mkimage}
	echo its ${its}
	echo itb ${TARGET_FIT_ITB}

	echo "TARGET_KERNEL_TYPE=${TARGET_KERNEL_TYPE}"

	#${mkimage} -f ${TARGET_FIT_ITS} ${TARGET_FIT_ITB}
	if [ "x"${TARGET_KERNEL_TYPE} == "x""compressed" ] ; then
		${mkimage} -f ${TARGET_FIT_ITS} ${TARGET_FIT_ITB}
		#cat zImage > ${TARGET_FIT_ITB}; cat ${TARGET_DTB} >> ${TARGET_FIT_ITB}
	else
		local packtool=${TARGET_BUILD_DIR}/tools/pack-util/pack-util

		if [ ! -f ${packtool} ]; then
			cd ${TARGET_BUILD_DIR}/tools/pack-util/
			make
			cd -
		fi
		${packtool} -o dtb.bin ${TARGET_DTB}
		${packtool} -o Image.bin Image
		cat Image.bin > ${TARGET_FIT_ITB}; cat dtb.bin >> ${TARGET_FIT_ITB}
		rm -rf dtb.bin Image.bin
	fi
	if [ "x"${TARGET_SDK_BOOT_MODE} == "x""fastboot" ] ; then
		gen_kernel_bin
	fi

	rm -rf Image zImage ${TARGET_FIT_ITS} ${TARGET_DTB}

	#gen_fip_kernel_bin
}

function genimg_emmc_ext4()
{
	#local genimage_tool=${TARGET_BUILD_DIR}/tools/genimage/genimage
	#local genimage_cfg=${TARGET_BUILD_DIR}/device/tx536/genimage_emmc.cfg
	#local image_name=emmc.img

	#genimg_kernel_fit

	FAKEROOTDONTTRYCHOWN=1 fakeroot -- ${TARGET_BUILD_DIR}/tools/ext4/fakeroot 16

	gzip -9 -c -n ${TARGET_OUT_DIR}/rootfs.ext4 > ${TARGET_OUT_DIR}/rootfs.ext4.gz

	cd ${TARGET_OUT_DIR}/rootfs
	tar -zcf ../rootfs.tar.gz *
	cd -

	#${genimage_tool} --config ${genimage_cfg}
	#gzip -kf ${image_name}
	#rm -rf ${TARGET_OUT_DIR}/tmp
	genimg_update_ini
}

function genimg_nand_ubi()
{
	FAKEROOTDONTTRYCHOWN=1 fakeroot -- ${TARGET_BUILD_DIR}/tools/mtd/fakeroot
	genimg_update_ini
}

function gen_fip_bin()
{
	echo -e "\n\n=====gen fit bin====="

	local packtool=${TARGET_BUILD_DIR}/tools/pack-util/pack-util
	local bl1=${TARGET_LOADER_1}
	local bl2=${TARGET_LOADER_2}
	local bl2_short
	local uboot=${TARGET_UBOOT_DIR}/u-boot.bin
	local fip
	local fip_uart

	bl2_short=${TARGET_LOADER_2##*/}
	bl2_short=${bl2_short%.bin}

	fip=fip_${TARGET_CHIP}_${TARGET_BOARD}_${bl2_short}.bin
	fip_uart=fip_uart_${TARGET_CHIP}_${TARGET_BOARD}_${bl2_short}.bin

	if [ ! -f ${packtool} ]; then
		cd ${TARGET_BUILD_DIR}/tools/pack-util/
		make
		cd -
	fi

	if [ ! -f ${packtool} ] \
	  || [ -z ${bl2} ] \
	  || [ ! -f ${uboot} ] ; then
		echo "gen fip bin error, file not exist"
		echo "fiptool: ${packtool}"
		echo "bl2: ${bl2}"
		echo "uboot: ${uboot}"
		exit 1
	fi

	if [ -n "${bl1}" ] && [ -f "${bl1}" ]; then
		echo "bl1 detected, using 3-part FIP layout"

		${packtool} -o ${TARGET_OUT_DIR}/pre_loader.bin ${bl1}
		${packtool} -o ${TARGET_OUT_DIR}/ddr_init.bin ${bl2}
		${packtool} -o ${TARGET_OUT_DIR}/uboot.bin ${uboot}

		dd if=${TARGET_OUT_DIR}/pre_loader.bin of=${TARGET_OUT_DIR}/${fip} bs=512 seek=0
		dd if=${TARGET_OUT_DIR}/ddr_init.bin of=${TARGET_OUT_DIR}/${fip} bs=512 seek=20
		dd if=${TARGET_OUT_DIR}/uboot.bin of=${TARGET_OUT_DIR}/${fip} bs=512 seek=128
	else
		echo "bl1 not defined or file missing, using 2-part FIP layout"

		${packtool} -o ${TARGET_OUT_DIR}/ddr_init.bin ${bl2}
		${packtool} -o ${TARGET_OUT_DIR}/uboot.bin ${uboot}

		dd if=${TARGET_OUT_DIR}/ddr_init.bin of=${TARGET_OUT_DIR}/${fip} bs=512 seek=0
		dd if=${TARGET_OUT_DIR}/uboot.bin of=${TARGET_OUT_DIR}/${fip} bs=512 seek=128
	fi

	if [ $? == 0 ] ; then
		echo "generate $TARGET_OUT_DIR/${fip} success"
		cp $TARGET_OUT_DIR/${fip} $TARGET_OUT_DIR/fip_${TARGET_CHIP}_${TARGET_BOARD}.bin
		if [ -n "$TARGET_LOADER_AOV_UART" ] && [ -f "$TARGET_LOADER_AOV_UART" ]; then
			echo "using TARGET_LOADER_AOV_UART bin"
    		${packtool} -o "$TARGET_OUT_DIR/${fip_uart}" "$TARGET_LOADER_AOV_UART"
		else
    		mv "${TARGET_OUT_DIR}/ddr_init.bin" "$TARGET_OUT_DIR/${fip_uart}"
		fi
	else
		echo "generate $TARGET_OUT_DIR/${fip} fail"
	fi

	[ -f "${TARGET_OUT_DIR}/pre_loader.bin" ] && rm -f "${TARGET_OUT_DIR}/pre_loader.bin"
	[ -f "${TARGET_OUT_DIR}/ddr_init.bin" ] && rm -f "${TARGET_OUT_DIR}/ddr_init.bin"

	rm ${TARGET_OUT_DIR}/uboot.bin
}

################################################################################
function genimg_entry()
{
	local image=$1
	sd_up="false"

	if [ $1 == "sd_update" ] ; then
		image="emmc"
		sd_up="true"
	fi

	genimg_firmware_version_ini

	case ${image} in
	ramfs)
		#genimg_kernel_fit
		genimg_kernel_rootfs_fit #for debug on fpga
		exit
		;;
	emmc)
		#genimg_kernel_fit
		genimg_emmc_ext4
		exit
		;;
	sd)
		genimg_kernel_fit
		exit
		;;
	sflash)
		#genimg_sflash_cramfs
		genimg_sflash_squashfs
		#genimg_kernel_rootfs_fit #for debug on fpga
		exit
		;;
	nand)
		genimg_nand_ubi
		exit
		;;
	initrd)
		genimg_initrd_squashfs
		# no exit,because initrd need rebuild kernel
		# exit
		;;
	?)
		echo "???????unkown input when generate image????????"
		exit
		;;
	esac
}

