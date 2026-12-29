#!/bin/sh
#
# ota update test
#

# main 
ota_package=ID-P35-ota.bin
update_kernel_name=ts-tx5239dv200-ptz.itb
kernel_dump_name=kernel.dump
update_rootfs_name=rootfs.ubi
rootfs_dump_name=rootfs.dump

update_dir=/update/ota_upgrade_files
update_slot=0


print_log(){
	#echo "$1" >>/tmp/mmcDisk.log
	echo "[OTA_UPADTE]""$1" 
}

update_kernel() {

	#cp /media/mmcblk0p1/$update_kernel_name $update_dir

	if [ ! -f $update_dir/$update_kernel_name ]; then
		return 0
	fi

	touch /update/need_install_flag

	kernel_size=`ls -al $update_dir/$update_kernel_name | awk '{print $5}'`

	flash_erase /dev/$update_kernel_mtd 0 0
	nandwrite -p /dev/$update_kernel_mtd $update_dir/$update_kernel_name
	sync
	nanddump /dev/$update_kernel_mtd -f $update_dir/$kernel_dump_name -l $kernel_size

	kernel_md5sum=`md5sum $update_dir/$update_kernel_name  | awk '{print $1}'`
	kernel_dump_md5sum=`md5sum $update_dir/$kernel_dump_name  | awk '{print $1}'`

	if [ "$kernel_dump_md5sum" == "$kernel_md5sum" ]; then
		rm  $update_dir/need_install_flag  $update_dir/$kernel_dump_name

		print_log "kernel update success!"
		return 0
	else
		rm  $update_dir/need_install_flag  $update_dir/$kernel_dump_name
		print_log "kernel update failed!"
		return 1
	fi
}

update_rootfs() {
	#cp /media/mmcblk0p1/$update_rootfs_name $update_dir

	if [ ! -f $update_dir/$update_rootfs_name ]; then
		return 0
	fi

	touch /update/need_install_flag

	rootfs_size=`ls -al $update_dir/$update_rootfs_name | awk '{print $5}'`

	flash_erase /dev/$update_rootfs_mtd 0 0
	nandwrite -p /dev/$update_rootfs_mtd $update_dir/$update_rootfs_name
	sync
	nanddump /dev/$update_rootfs_mtd -f $update_dir/rootfs.dump -l $rootfs_size

	rootfs_md5sum=`md5sum $update_dir/$update_rootfs_name  | awk '{print $1}'`
	rootfs_dump_md5sum=`md5sum $update_dir/$rootfs_dump_name  | awk '{print $1}'`

	if [ "$rootfs_dump_md5sum" == "$rootfs_md5sum" ]; then
		rm  $update_dir/need_install_flag $update_dir/$rootfs_dump_name
		touch /update/update_finish
		print_log "rootfs update success!"
		return 0
	else
		rm  $update_dir/need_install_flag $update_dir/$rootfs_dump_name
		print_log "rootfs update failed!"
		return 1
	fi
}

remove_package() {
	rm $update_dir/$update_rootfs_name $update_dir/$update_kernel_name
	rm $update_dir/../*.bin
	sync
}

switch_boot() {
	fw_setenv boot_slot $update_slot
}

reboot_system() {
	sleep 5
	reboot -f
}

enable_wlan0() {

	insmod /usr/lib/modules/atbm603x_HT20.ko
	wpa_supplicant -Dnl80211 -iwlan0 -c /root/wpa_supplicant.conf -B
	udhcpc -i wlan0
}

download_images() {
	# wget ota package to update dir
	remove_package

	cd /update
	wget http://124.223.104.106:8081/$ota_package
	if [ $? -ne 0 ]; then
		print_log "wget failed!"
		return 1
	fi

	unzip -o $ota_package
	rm  -rf $ota_package  #no space, tmp delete
	cd -
}

start() {

	enable_wlan0
	#ping 10.11.0.182 -s 40960 &
	#ping 10.11.0.182 -s 40960 &

	boot_slot=`fw_printenv boot_slot | awk -F= '{print $2}'`
	print_log "boot_slot $boot_slot"

	if [ $boot_slot -eq 2 ]; then
		update_slot=1
	else
		update_slot=2
	fi

	update_kernel_mtd=`cat /proc/mtd |grep "kernel${update_slot}" | awk -F: '{print $1}'`
	update_rootfs_mtd=`cat /proc/mtd |grep "rootfs${update_slot}" | awk -F: '{print $1}'`

	print_log "0. download images"
	download_images
	if [ $? -ne 0 ]; then
		return 1
	fi

	if [ -f /update/update_finish ];then
		rm -rf /update/update_finish
	fi

	print_log "1. update kernel $update_slot"
	update_kernel
	if [ $? -ne 0 ]; then
		return 1
	fi


	print_log "2. update rootfs $update_slot"
	update_rootfs
	if [ $? -ne 0 ]; then
		return 1
	fi

	print_log "3. delete update package"
	remove_package

	print_log "4. set boot_slot to $update_slot !"
	switch_boot

	#print_log "5. reboot !"
	#reboot_system
}

start

