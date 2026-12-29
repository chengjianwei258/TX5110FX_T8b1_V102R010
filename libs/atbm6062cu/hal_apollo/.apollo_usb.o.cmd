cmd_/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/apollo_usb.o := /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/prebuilts/host/gcc/gcc-ts-10.3-2023.10-x86_64-arm-none-linux-uclibcgnueabihf/bin/arm-ts-linux-uclibcgnueabihf-gcc -Wp,-MD,/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/.apollo_usb.o.d -I/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/ -include /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-2.6.h -DCOMPAT_STATIC -I/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include -I/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/uapi  -I./arch/arm/include -I./arch/arm/include/generated  -I./include -I./arch/arm/include/uapi -I./arch/arm/include/generated/uapi -I./include/uapi -I./include/generated/uapi -include ./include/linux/kconfig.h -D__KERNEL__ -mlittle-endian -Wall -Werror -Wundef -Wstrict-prototypes -Wno-trigraphs -fno-strict-aliasing -fno-common -fshort-wchar -Werror-implicit-function-declaration -Wno-format-security -std=gnu89 -Werror -Wno-psabi -fno-PIE -fno-dwarf2-cfi-asm -fno-ipa-sra -mabi=aapcs-linux -mfpu=vfp -funwind-tables -marm -Wa,-mno-warn-deprecated -D__LINUX_ARM_ARCH__=7 -march=armv7-a -msoft-float -Uarm -fno-delete-null-pointer-checks -Wno-frame-address -Wno-format-truncation -Wno-format-overflow -Wno-int-in-bool-context -Wno-address-of-packed-member -Wno-attribute-alias -Os -fno-allow-store-data-races -DCC_HAVE_ASM_GOTO -Wframe-larger-than=1024 -fno-stack-protector -Wno-unused-but-set-variable -Wno-unused-const-variable -fomit-frame-pointer -fno-var-tracking-assignments -Wdeclaration-after-statement -Wno-pointer-sign -Wno-stringop-truncation -Wno-zero-length-bounds -Wno-array-bounds -Wno-stringop-overflow -Wno-restrict -Wno-maybe-uninitialized -fno-strict-overflow -fno-merge-all-constants -fmerge-constants -fno-stack-check -fconserve-stack -Werror=implicit-int -Werror=strict-prototypes -Werror=date-time -Werror=incompatible-pointer-types -Werror=designated-init -fmacro-prefix-map=./= -Wno-packed-not-aligned -Wno-error -Wno-error=vla -Wno-error=unused-function -Wno-error=strict-prototypes -DCONFIG_ATBM_BUILD_TIME=\"2026-12-29_14:31:58\" -DCONFIG_TXPOWER_DCXO_VALUE=\""/tmp/atbm_txpwer_dcxo_cfg.txt"\" -DCONFIG_RATE_TXPOWER=\""/tmp/set_rate_power.txt"\" -DCONFIG_RATE_TXPOWER_5G=\""/tmp/set_rate_power_5g.txt"\" -DCONFIG_TEMP_DCXO_TABLE=\""/tmp/temp_dcxo_table.txt"\" -DCONFIG_COUNTRY_VAL=\"CN\" -DCONFIG_IF1NAME=\"wlan%d\" -DCONFIG_IF2NAME=\"p2p%d\" -DCONFIG_USBVID=0x007a -DCONFIG_USBPID=0x8888 -DCONFIG_SDIOVID=0x007a -DCONFIG_SDIOPID=0x6011 -DCONFIG_MODDRVNAME=\"atbm_wlan\" -DCONFIG_PLFDEVNAME=\"atbm_dev_wifi\" -DCONFIG_MODPMSTAYAWK=\"atbm_dev_wifi\" -DCONFIG_FW_NAME=\"fw.bin\" -DCONFIG_ATBM_APOLLO_DISABLE_BEACON_HINTS -DOLD_RATE_POLICY=1 -DCONFIG_MAC80211_BRIDGE_MULTI_PORT -DMINSTREL_RSSI_USED -DATBM_P2P_ADDR_USE_LOCAL_BIT -DATBM_WIFI_QUEUE_LOCK_BUG -DATBM_CHANGE_AP_TIMESTAMP_TO_BOOTTIME -DATBM_FUNCTION -DATBM_WIFI_NO_P2P_PS -DATBM_SPECIAL_PKG_DOWN_RATE -DATBM_APOLLO_SUSPEND_RESUME_FILTER_ENABLE -DCONFIG_ATBM_IOCTRL -DOPER_CLOCK_USE_SEM -DEXIT_MODULE_RESET_USB=1 -DATBM_VIF_LIST_USE_RCU_LOCK -DCONFIG_ATBM_SUPPORT_SG -DCONFIG_ATBM_SUPPORT_TSO -DCONFIG_ATBM_SUPPORT_GRO -DCONFIG_ATBM_SUPPORT_GRO_AGGR -DCONFIG_ATBM_SUPPORT_REKEY -DCONFIG_ATBM_AP_CHANNEL_CHANGE_EVENT -DATBM_SUPPORT_WIDTH_40M -DATBM_SUPPORT_VHT2G -DWIFI_FW_DOWNLOAD -DATBM_PROBE_RESP_EXTRA_IE -DCONFIG_ATBM_SA_QUERY -DCONFIG_ATBM_IWPRIV_USELESS -DCONFIG_ATBM_SUPPORT_AP_CONFIG -DCONFIG_ATBM_SUPPORT_REALTIME_CHANGE_MAC -DCONFIG_LMAC_RATECTRL_RATE_BUG_FIX -DCONFIG_ATBM_DRIVER_PROCESS_BA -DCONFIG_ATBM_ONLY_COMB_FIRMWARE -DCONFIG_JUAN_MISC -DATBM_SAVE_BSS_ID_0=\"/data/fastlink_0.txt\" -DATBM_SAVE_BSS_ID_1=\"/data/fastlink_1.txt\" -DCONFIG_ATBM_SUPPORT_CSA -DCONFIG_ATBM_LOW_KERNEL_SUPPORT_CSA=0 -DCONFIG_ATBM_HE=1 -DCONFIG_ATBM_HE_AP -DCONFIG_ATBM_VHT -DCONFIG_CFG880211_SUPPORT_VHT -DCONFIG_SUPPORT_80M_ADAPTER -DCONFIG_CFG880211_SUPPORT_HE=1 -DCONFIG_CPTCFG_CFG80211=1 -DCONFIG_CFG80211_COMPAT_MODIFIED=1 -DCPTCFG_CFG80211=1 -DCONFIG_CPTCFG_CFG80211_WEXT=1 -DCPTCFG_CFG80211_WEXT=1 -DNEED_P2P0_INTERFACE=1 -DCONFIG_ATBM_BLE_CODE_SRAM -DCONFIG_WIFI_BT_COMB=1 -DCONFIG_ATBM_BLE=1 -DATBM_PRIVATE_IE -DCONFIG_ATBM_STA_LISTEN -DCONFIG_USE_FW_H -DATBM_NOT_SUPPORT_40M_CHW_2G -DATBM_SUPPORT_PKG_MONITOR -DCONFIG_TX_NO_CONFIRM -DCONFIG_ATBM_APOLLO_24GHZ_ONLY_SUPPORT -DCONFIG_ATBM_USE_SW_ENC -DCONFIG_ATBM_DEV_IOCTL -DCONFIG_ATBM_GET_TP_RATE -DCONFIG_IEEE80211_SPECIAL_FILTER -DCONFIG_IEEE80211_SEND_SPECIAL_MGMT -DCONFIG_ATBM_SUPPORT_SAE -DCONFIG_ATBM_PRODUCT_TEST_USE_GOLDEN_LED -DATBM_RADIO_MEAS_CHANGE -DATBM_PRODUCT_TEST_USE_FEATURE_ID -DCUSTOM_FEATURE_MAC -DCONFIG_ADD_HTC_HDR=0 -DCONFIG_ATBM_APOLLO_SUPPORT_SGI -DATBM_UAPSD_USE -DUSB_BUS -DUSB_USE_TASTLET_TXRX -DUSB_BUS_BUG -DATBM_WIFI6_COMPAT_6062_CX -DCONFIG_MAC80211_ATBM_RC_DEFAULT_MINSTREL -DCONFIG_MAC80211_ATBM_HT_DEBUG -DPROBE_RESP_EXTRA_IE -DCONFIG_MAC80211_ATBM_ROAMING_CHANGES -DCONFIG_ATBM_BLE_CDEV -D__CHECK_ENDIAN__  -DMODULE -DMODULE -fno-pic -DKBUILD_BASENAME='"apollo_usb"'  -DKBUILD_MODNAME='"ATBM6x6x_wifi_usb"' -c -o /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/apollo_usb.o /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/apollo_usb.c

source_/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/apollo_usb.o := /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/apollo_usb.c

deps_/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/apollo_usb.o := \
    $(wildcard include/config/support/hif/trace.h) \
    $(wildcard include/config/usb/aggr/urb/tx.h) \
    $(wildcard include/config/use/dma/addr/buffer.h) \
    $(wildcard include/config/atbm/func/restore/key/log.h) \
    $(wildcard include/config/has/earlysuspend.h) \
    $(wildcard include/config/wsm/cmd/xmit/directly.h) \
    $(wildcard include/config/usb/data/xmit/directly.h) \
    $(wildcard include/config/moddrvname.h) \
    $(wildcard include/config/plfdevname.h) \
    $(wildcard include/config/usbvid.h) \
    $(wildcard include/config/usbpid.h) \
    $(wildcard include/config/atbm/ble.h) \
    $(wildcard include/config/nfrac/40m.h) \
    $(wildcard include/config/nfrac/26m.h) \
    $(wildcard include/config/atbm/build/time.h) \
    $(wildcard include/config/atbm/usb/auto/wakeup.h) \
    $(wildcard include/config/atbm/usb/interval.h) \
    $(wildcard include/config/usb/urb/rx/submit/directly.h) \
    $(wildcard include/config/pm.h) \
    $(wildcard include/config/tx/no/confirm.h) \
    $(wildcard include/config/pm/sleep.h) \
    $(wildcard include/config/atbm/ble/cdev.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-2.6.h \
    $(wildcard include/config/cptcfg/cfg80211.h) \
    $(wildcard include/config/cfg80211/compat/modified.h) \
    $(wildcard include/config/net/ns.h) \
  include/generated/uapi/linux/version.h \
  include/linux/compiler_types.h \
    $(wildcard include/config/have/arch/compiler/h.h) \
    $(wildcard include/config/enable/must/check.h) \
    $(wildcard include/config/enable/warn/deprecated.h) \
  include/linux/compiler-gcc.h \
    $(wildcard include/config/arch/supports/optimized/inlining.h) \
    $(wildcard include/config/optimize/inlining.h) \
    $(wildcard include/config/retpoline.h) \
    $(wildcard include/config/arm64.h) \
    $(wildcard include/config/gcov/kernel.h) \
    $(wildcard include/config/arch/use/builtin/bswap.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include/backport/backport.h \
    $(wildcard include/config/backport/integrate.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include/backport/checks.h \
    $(wildcard include/config/wireless.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/overflow.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compiler.h \
  include/linux/compiler.h \
    $(wildcard include/config/trace/branch/profiling.h) \
    $(wildcard include/config/profile/all/branches.h) \
    $(wildcard include/config/stack/validation.h) \
    $(wildcard include/config/kasan.h) \
  include/uapi/linux/types.h \
  arch/arm/include/uapi/asm/types.h \
  include/asm-generic/int-ll64.h \
  include/uapi/asm-generic/int-ll64.h \
  arch/arm/include/generated/uapi/asm/bitsperlong.h \
  include/asm-generic/bitsperlong.h \
    $(wildcard include/config/64bit.h) \
  include/uapi/asm-generic/bitsperlong.h \
  include/uapi/linux/posix_types.h \
  include/linux/stddef.h \
  include/uapi/linux/stddef.h \
  arch/arm/include/uapi/asm/posix_types.h \
  include/uapi/asm-generic/posix_types.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include/asm/barrier.h \
  arch/arm/include/asm/barrier.h \
    $(wildcard include/config/cpu/32v6k.h) \
    $(wildcard include/config/thumb2/kernel.h) \
    $(wildcard include/config/cpu/xsc3.h) \
    $(wildcard include/config/cpu/fa526.h) \
    $(wildcard include/config/arm/heavy/mb.h) \
    $(wildcard include/config/arm/dma/mem/bufferable.h) \
    $(wildcard include/config/smp.h) \
    $(wildcard include/config/cpu/spectre.h) \
  include/asm-generic/barrier.h \
  include/linux/kasan-checks.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compiler_attributes.h \
  include/uapi/linux/limits.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include/linux/kernel.h \
  include/linux/kernel.h \
    $(wildcard include/config/lbdaf.h) \
    $(wildcard include/config/preempt/voluntary.h) \
    $(wildcard include/config/debug/atomic/sleep.h) \
    $(wildcard include/config/mmu.h) \
    $(wildcard include/config/prove/locking.h) \
    $(wildcard include/config/arch/has/refcount.h) \
    $(wildcard include/config/panic/timeout.h) \
    $(wildcard include/config/tracing.h) \
    $(wildcard include/config/ftrace/mcount/record.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/prebuilts/host/gcc/gcc-ts-10.3-2023.10-x86_64-arm-none-linux-uclibcgnueabihf/lib/gcc/arm-ts-linux-uclibcgnueabihf/10.3.0/include/stdarg.h \
  include/linux/linkage.h \
  include/linux/stringify.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/export.h \
  include/linux/export.h \
    $(wildcard include/config/have/underscore/symbol/prefix.h) \
    $(wildcard include/config/modules.h) \
    $(wildcard include/config/modversions.h) \
    $(wildcard include/config/module/rel/crcs.h) \
    $(wildcard include/config/trim/unused/ksyms.h) \
    $(wildcard include/config/unused/symbols.h) \
  arch/arm/include/asm/linkage.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/types.h \
  include/linux/types.h \
    $(wildcard include/config/have/uid16.h) \
    $(wildcard include/config/uid16.h) \
    $(wildcard include/config/arch/dma/addr/t/64bit.h) \
    $(wildcard include/config/phys/addr/t/64bit.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/bitops.h \
    $(wildcard include/config/generic/find/first/bit.h) \
    $(wildcard include/config/generic/find/last/bit.h) \
    $(wildcard include/config/generic/find/next/bit.h) \
  include/linux/bitops.h \
  include/linux/bits.h \
  arch/arm/include/asm/bitops.h \
  include/linux/irqflags.h \
    $(wildcard include/config/trace/irqflags.h) \
    $(wildcard include/config/irqsoff/tracer.h) \
    $(wildcard include/config/preempt/tracer.h) \
    $(wildcard include/config/trace/irqflags/support.h) \
  include/linux/typecheck.h \
  arch/arm/include/asm/irqflags.h \
    $(wildcard include/config/cpu/v7m.h) \
  arch/arm/include/asm/ptrace.h \
    $(wildcard include/config/arm/thumb.h) \
  arch/arm/include/uapi/asm/ptrace.h \
    $(wildcard include/config/cpu/endian/be8.h) \
  arch/arm/include/asm/hwcap.h \
  arch/arm/include/uapi/asm/hwcap.h \
  include/asm-generic/irqflags.h \
  include/asm-generic/bitops/non-atomic.h \
  include/asm-generic/bitops/fls64.h \
  include/asm-generic/bitops/sched.h \
  include/asm-generic/bitops/hweight.h \
  include/asm-generic/bitops/arch_hweight.h \
  include/asm-generic/bitops/const_hweight.h \
  include/asm-generic/bitops/lock.h \
  include/asm-generic/bitops/le.h \
  arch/arm/include/uapi/asm/byteorder.h \
  include/linux/byteorder/little_endian.h \
    $(wildcard include/config/cpu/big/endian.h) \
  include/uapi/linux/byteorder/little_endian.h \
  include/linux/swab.h \
  include/uapi/linux/swab.h \
  arch/arm/include/asm/swab.h \
  arch/arm/include/uapi/asm/swab.h \
  include/linux/byteorder/generic.h \
  include/asm-generic/bitops/ext2-atomic-setbit.h \
  include/linux/log2.h \
    $(wildcard include/config/arch/has/ilog2/u32.h) \
    $(wildcard include/config/arch/has/ilog2/u64.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/printk.h \
    $(wildcard include/config/dynamic/debug.h) \
    $(wildcard include/config/printk.h) \
  include/linux/printk.h \
    $(wildcard include/config/message/loglevel/default.h) \
    $(wildcard include/config/console/loglevel/default.h) \
    $(wildcard include/config/early/printk.h) \
    $(wildcard include/config/printk/nmi.h) \
  include/linux/init.h \
    $(wildcard include/config/strict/kernel/rwx.h) \
    $(wildcard include/config/strict/module/rwx.h) \
  include/linux/kern_levels.h \
  include/linux/cache.h \
    $(wildcard include/config/arch/has/cache/line/size.h) \
  include/uapi/linux/kernel.h \
  include/uapi/linux/sysinfo.h \
  include/uapi/linux/const.h \
  arch/arm/include/asm/cache.h \
    $(wildcard include/config/arm/l1/cache/shift.h) \
    $(wildcard include/config/aeabi.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/build_bug.h \
  include/linux/build_bug.h \
  include/linux/bug.h \
    $(wildcard include/config/generic/bug.h) \
    $(wildcard include/config/bug/on/data/corruption.h) \
  arch/arm/include/asm/bug.h \
    $(wildcard include/config/debug/bugverbose.h) \
    $(wildcard include/config/arm/lpae.h) \
  arch/arm/include/asm/opcodes.h \
    $(wildcard include/config/cpu/endian/be32.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include/asm-generic/bug.h \
  include/asm-generic/bug.h \
    $(wildcard include/config/bug.h) \
    $(wildcard include/config/generic/bug/relative/pointers.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-2.6.22.h \
    $(wildcard include/config/ax25.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-2.6.23.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-2.6.24.h \
    $(wildcard include/config/net.h) \
    $(wildcard include/config/netdevices/multiqueue.h) \
    $(wildcard include/config/debug/sg.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-2.6.25.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-2.6.26.h \
    $(wildcard include/config/alpha.h) \
    $(wildcard include/config/arm.h) \
    $(wildcard include/config/avr32.h) \
    $(wildcard include/config/blackfin.h) \
    $(wildcard include/config/cris.h) \
    $(wildcard include/config/frv.h) \
    $(wildcard include/config/h8300.h) \
    $(wildcard include/config/ia64.h) \
    $(wildcard include/config/m32r.h) \
    $(wildcard include/config/m68k.h) \
    $(wildcard include/config/coldfire.h) \
    $(wildcard include/config/mips.h) \
    $(wildcard include/config/mn10300.h) \
    $(wildcard include/config/parisc.h) \
    $(wildcard include/config/ppc.h) \
    $(wildcard include/config/s390.h) \
    $(wildcard include/config/superh.h) \
    $(wildcard include/config/sparc.h) \
    $(wildcard include/config/uml.h) \
    $(wildcard include/config/v850.h) \
    $(wildcard include/config/x86.h) \
    $(wildcard include/config/xtensa.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-2.6.27.h \
    $(wildcard include/config/compat.h) \
    $(wildcard include/config/debug/fs.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-2.6.28.h \
    $(wildcard include/config/pcmcia.h) \
    $(wildcard include/config/usb.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-2.6.29.h \
    $(wildcard include/config/net/poll/controller.h) \
    $(wildcard include/config/fcoe.h) \
    $(wildcard include/config/atbm/support/realtime/change/mac.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include/linux/netdevice.h \
    $(wildcard include/config/bql.h) \
  include/linux/netdevice.h \
    $(wildcard include/config/dcb.h) \
    $(wildcard include/config/hyperv/net.h) \
    $(wildcard include/config/wlan.h) \
    $(wildcard include/config/mac80211/mesh.h) \
    $(wildcard include/config/net/ipip.h) \
    $(wildcard include/config/net/ipgre.h) \
    $(wildcard include/config/ipv6/sit.h) \
    $(wildcard include/config/ipv6/tunnel.h) \
    $(wildcard include/config/rps.h) \
    $(wildcard include/config/netpoll.h) \
    $(wildcard include/config/sysfs.h) \
    $(wildcard include/config/xps.h) \
    $(wildcard include/config/numa.h) \
    $(wildcard include/config/rfs/accel.h) \
    $(wildcard include/config/xfrm/offload.h) \
    $(wildcard include/config/libfcoe.h) \
    $(wildcard include/config/wireless/ext.h) \
    $(wildcard include/config/net/switchdev.h) \
    $(wildcard include/config/net/l3/master/dev.h) \
    $(wildcard include/config/ipv6.h) \
    $(wildcard include/config/xfrm.h) \
    $(wildcard include/config/vlan/8021q.h) \
    $(wildcard include/config/net/dsa.h) \
    $(wildcard include/config/tipc.h) \
    $(wildcard include/config/mpls/routing.h) \
    $(wildcard include/config/net/cls/act.h) \
    $(wildcard include/config/netfilter/ingress.h) \
    $(wildcard include/config/net/sched.h) \
    $(wildcard include/config/garp.h) \
    $(wildcard include/config/mrp.h) \
    $(wildcard include/config/cgroup/net/prio.h) \
    $(wildcard include/config/net/flow/limit.h) \
    $(wildcard include/config/proc/fs.h) \
  include/linux/timer.h \
    $(wildcard include/config/lockdep.h) \
    $(wildcard include/config/debug/objects/timers.h) \
    $(wildcard include/config/no/hz/common.h) \
    $(wildcard include/config/hotplug/cpu.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include/linux/list.h \
  include/linux/list.h \
    $(wildcard include/config/debug/list.h) \
  include/linux/poison.h \
    $(wildcard include/config/illegal/pointer/value.h) \
    $(wildcard include/config/page/poisoning/zero.h) \
  include/linux/ktime.h \
  include/linux/time.h \
    $(wildcard include/config/arch/uses/gettimeoffset.h) \
  include/linux/seqlock.h \
    $(wildcard include/config/debug/lock/alloc.h) \
  include/linux/spinlock.h \
    $(wildcard include/config/debug/spinlock.h) \
    $(wildcard include/config/generic/lockbreak.h) \
    $(wildcard include/config/preempt.h) \
  include/linux/preempt.h \
    $(wildcard include/config/preempt/count.h) \
    $(wildcard include/config/debug/preempt.h) \
    $(wildcard include/config/preempt/notifiers.h) \
  arch/arm/include/generated/asm/preempt.h \
  include/asm-generic/preempt.h \
  include/linux/thread_info.h \
    $(wildcard include/config/thread/info/in/task.h) \
    $(wildcard include/config/have/arch/within/stack/frames.h) \
    $(wildcard include/config/hardened/usercopy.h) \
  include/linux/restart_block.h \
  include/linux/errno.h \
  include/uapi/linux/errno.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include/asm/errno.h \
  arch/arm/include/generated/uapi/asm/errno.h \
  include/uapi/asm-generic/errno.h \
  include/uapi/asm-generic/errno-base.h \
  arch/arm/include/asm/thread_info.h \
    $(wildcard include/config/crunch.h) \
    $(wildcard include/config/arm/thumbee.h) \
  arch/arm/include/asm/fpstate.h \
    $(wildcard include/config/vfpv3.h) \
    $(wildcard include/config/iwmmxt.h) \
  arch/arm/include/asm/page.h \
    $(wildcard include/config/cpu/copy/v4wt.h) \
    $(wildcard include/config/cpu/copy/v4wb.h) \
    $(wildcard include/config/cpu/copy/feroceon.h) \
    $(wildcard include/config/cpu/copy/fa.h) \
    $(wildcard include/config/cpu/sa1100.h) \
    $(wildcard include/config/cpu/xscale.h) \
    $(wildcard include/config/cpu/copy/v6.h) \
    $(wildcard include/config/kuser/helpers.h) \
    $(wildcard include/config/have/arch/pfn/valid.h) \
  arch/arm/include/asm/glue.h \
  arch/arm/include/asm/pgtable-2level-types.h \
  arch/arm/include/asm/memory.h \
    $(wildcard include/config/need/mach/memory/h.h) \
    $(wildcard include/config/page/offset.h) \
    $(wildcard include/config/highmem.h) \
    $(wildcard include/config/dram/base.h) \
    $(wildcard include/config/dram/size.h) \
    $(wildcard include/config/xip/kernel.h) \
    $(wildcard include/config/have/tcm.h) \
    $(wildcard include/config/arm/patch/phys/virt.h) \
    $(wildcard include/config/phys/offset.h) \
    $(wildcard include/config/xip/phys/addr.h) \
    $(wildcard include/config/debug/virtual.h) \
  include/linux/sizes.h \
  include/asm-generic/memory_model.h \
    $(wildcard include/config/flatmem.h) \
    $(wildcard include/config/discontigmem.h) \
    $(wildcard include/config/sparsemem/vmemmap.h) \
    $(wildcard include/config/sparsemem.h) \
  include/linux/pfn.h \
  include/asm-generic/getorder.h \
  include/linux/bottom_half.h \
  include/linux/spinlock_types.h \
  include/linux/spinlock_types_up.h \
  include/linux/lockdep.h \
    $(wildcard include/config/lock/stat.h) \
    $(wildcard include/config/lockdep/crossrelease.h) \
  include/linux/rwlock_types.h \
  include/linux/spinlock_up.h \
  arch/arm/include/asm/processor.h \
    $(wildcard include/config/have/hw/breakpoint.h) \
    $(wildcard include/config/arm/errata/754327.h) \
  arch/arm/include/asm/hw_breakpoint.h \
  arch/arm/include/asm/unified.h \
  include/linux/rwlock.h \
  include/linux/spinlock_api_up.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/atomic.h \
  include/linux/atomic.h \
    $(wildcard include/config/generic/atomic64.h) \
  arch/arm/include/asm/atomic.h \
  include/linux/prefetch.h \
  arch/arm/include/asm/cmpxchg.h \
    $(wildcard include/config/cpu/sa110.h) \
    $(wildcard include/config/cpu/v6.h) \
  include/asm-generic/cmpxchg-local.h \
  include/asm-generic/atomic-long.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/math64.h \
  include/linux/math64.h \
    $(wildcard include/config/arch/supports/int128.h) \
  arch/arm/include/asm/div64.h \
  arch/arm/include/asm/compiler.h \
  include/asm-generic/div64.h \
  include/linux/time64.h \
  include/uapi/linux/time.h \
  include/linux/jiffies.h \
  include/linux/timex.h \
  include/uapi/linux/timex.h \
  include/uapi/linux/param.h \
  arch/arm/include/generated/uapi/asm/param.h \
  include/asm-generic/param.h \
    $(wildcard include/config/hz.h) \
  include/uapi/asm-generic/param.h \
  arch/arm/include/asm/timex.h \
  include/generated/timeconst.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include/linux/timekeeping.h \
  include/linux/timekeeping.h \
  include/linux/debugobjects.h \
    $(wildcard include/config/debug/objects.h) \
    $(wildcard include/config/debug/objects/free.h) \
  include/linux/delay.h \
  arch/arm/include/asm/delay.h \
  include/linux/percpu.h \
    $(wildcard include/config/need/per/cpu/embed/first/chunk.h) \
    $(wildcard include/config/need/per/cpu/page/first/chunk.h) \
    $(wildcard include/config/have/setup/per/cpu/area.h) \
  include/linux/mmdebug.h \
    $(wildcard include/config/debug/vm.h) \
    $(wildcard include/config/debug/vm/pgflags.h) \
  include/linux/smp.h \
    $(wildcard include/config/up/late/init.h) \
  include/linux/cpumask.h \
    $(wildcard include/config/cpumask/offstack.h) \
    $(wildcard include/config/debug/per/cpu/maps.h) \
  include/linux/threads.h \
    $(wildcard include/config/nr/cpus.h) \
    $(wildcard include/config/base/small.h) \
  include/linux/bitmap.h \
  include/linux/string.h \
    $(wildcard include/config/binary/printf.h) \
    $(wildcard include/config/fortify/source.h) \
  include/uapi/linux/string.h \
  arch/arm/include/asm/string.h \
  include/linux/llist.h \
    $(wildcard include/config/arch/have/nmi/safe/cmpxchg.h) \
  arch/arm/include/asm/percpu.h \
  include/asm-generic/percpu.h \
  include/linux/percpu-defs.h \
    $(wildcard include/config/debug/force/weak/per/cpu.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include/linux/rculist.h \
  include/linux/rculist.h \
  include/linux/rcupdate.h \
    $(wildcard include/config/preempt/rcu.h) \
    $(wildcard include/config/rcu/stall/common.h) \
    $(wildcard include/config/no/hz/full.h) \
    $(wildcard include/config/rcu/nocb/cpu.h) \
    $(wildcard include/config/tasks/rcu.h) \
    $(wildcard include/config/tree/rcu.h) \
    $(wildcard include/config/tiny/rcu.h) \
    $(wildcard include/config/debug/objects/rcu/head.h) \
    $(wildcard include/config/prove/rcu.h) \
    $(wildcard include/config/rcu/boost.h) \
    $(wildcard include/config/arch/weak/release/acquire.h) \
  include/linux/rcutree.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include/linux/workqueue.h \
  include/linux/workqueue.h \
    $(wildcard include/config/debug/objects/work.h) \
    $(wildcard include/config/freezer.h) \
    $(wildcard include/config/wq/watchdog.h) \
  include/linux/dynamic_queue_limits.h \
  include/linux/ethtool.h \
  include/linux/compat.h \
    $(wildcard include/config/compat/old/sigaction.h) \
    $(wildcard include/config/odd/rt/sigaction.h) \
  include/uapi/linux/ethtool.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/if_ether.h \
  include/linux/if_ether.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/skbuff.h \
  include/linux/skbuff.h \
    $(wildcard include/config/nf/conntrack.h) \
    $(wildcard include/config/bridge/netfilter.h) \
    $(wildcard include/config/ipv6/ndisc/nodetype.h) \
    $(wildcard include/config/net/rx/busy/poll.h) \
    $(wildcard include/config/network/secmark.h) \
    $(wildcard include/config/network/phy/timestamping.h) \
    $(wildcard include/config/netfilter/xt/target/trace.h) \
    $(wildcard include/config/nf/tables.h) \
    $(wildcard include/config/ip/vs.h) \
  include/linux/rbtree.h \
  include/linux/socket.h \
  arch/arm/include/generated/uapi/asm/socket.h \
  include/uapi/asm-generic/socket.h \
  arch/arm/include/generated/uapi/asm/sockios.h \
  include/uapi/asm-generic/sockios.h \
  include/uapi/linux/sockios.h \
  include/linux/uio.h \
    $(wildcard include/config/arch/has/uaccess/flushcache.h) \
  include/uapi/linux/uio.h \
  include/uapi/linux/socket.h \
  include/linux/refcount.h \
    $(wildcard include/config/refcount/full.h) \
  include/linux/mutex.h \
    $(wildcard include/config/mutex/spin/on/owner.h) \
    $(wildcard include/config/debug/mutexes.h) \
  arch/arm/include/generated/asm/current.h \
  include/asm-generic/current.h \
  include/linux/osq_lock.h \
  include/linux/debug_locks.h \
    $(wildcard include/config/debug/locking/api/selftests.h) \
  include/linux/net.h \
  include/linux/random.h \
    $(wildcard include/config/gcc/plugin/latent/entropy.h) \
    $(wildcard include/config/arch/random.h) \
  include/linux/once.h \
  include/linux/jump_label.h \
    $(wildcard include/config/jump/label.h) \
  include/uapi/linux/random.h \
  include/uapi/linux/ioctl.h \
  arch/arm/include/generated/uapi/asm/ioctl.h \
  include/asm-generic/ioctl.h \
  include/uapi/asm-generic/ioctl.h \
  include/linux/irqnr.h \
  include/uapi/linux/irqnr.h \
  include/linux/prandom.h \
  include/linux/wait.h \
  include/uapi/linux/wait.h \
  include/linux/fcntl.h \
  include/uapi/linux/fcntl.h \
  arch/arm/include/uapi/asm/fcntl.h \
  include/uapi/asm-generic/fcntl.h \
  include/linux/fs.h \
    $(wildcard include/config/fs/posix/acl.h) \
    $(wildcard include/config/security.h) \
    $(wildcard include/config/cgroup/writeback.h) \
    $(wildcard include/config/ima.h) \
    $(wildcard include/config/fsnotify.h) \
    $(wildcard include/config/fs/encryption.h) \
    $(wildcard include/config/epoll.h) \
    $(wildcard include/config/file/locking.h) \
    $(wildcard include/config/quota.h) \
    $(wildcard include/config/fs/dax.h) \
    $(wildcard include/config/mandatory/file/locking.h) \
    $(wildcard include/config/block.h) \
    $(wildcard include/config/migration.h) \
  include/linux/wait_bit.h \
  include/linux/kdev_t.h \
  include/uapi/linux/kdev_t.h \
  include/linux/dcache.h \
  include/linux/rculist_bl.h \
  include/linux/list_bl.h \
  include/linux/bit_spinlock.h \
  include/linux/lockref.h \
    $(wildcard include/config/arch/use/cmpxchg/lockref.h) \
  include/generated/bounds.h \
  include/linux/stringhash.h \
    $(wildcard include/config/dcache/word/access.h) \
  include/linux/hash.h \
    $(wildcard include/config/have/arch/hash.h) \
  include/linux/path.h \
  include/linux/stat.h \
  arch/arm/include/uapi/asm/stat.h \
  include/uapi/linux/stat.h \
  include/linux/uidgid.h \
    $(wildcard include/config/multiuser.h) \
    $(wildcard include/config/user/ns.h) \
  include/linux/highuid.h \
  include/linux/list_lru.h \
    $(wildcard include/config/memcg.h) \
    $(wildcard include/config/slob.h) \
  include/linux/nodemask.h \
  include/linux/numa.h \
    $(wildcard include/config/nodes/shift.h) \
  include/linux/shrinker.h \
  include/linux/radix-tree.h \
    $(wildcard include/config/radix/tree/multiorder.h) \
  include/linux/pid.h \
  include/linux/rwsem.h \
    $(wildcard include/config/rwsem/spin/on/owner.h) \
    $(wildcard include/config/rwsem/generic/spinlock.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include/linux/err.h \
  include/linux/err.h \
  arch/arm/include/generated/asm/rwsem.h \
  include/asm-generic/rwsem.h \
  include/linux/mm_types.h \
    $(wildcard include/config/have/cmpxchg/double.h) \
    $(wildcard include/config/have/aligned/struct/page.h) \
    $(wildcard include/config/transparent/hugepage.h) \
    $(wildcard include/config/userfaultfd.h) \
    $(wildcard include/config/have/arch/compat/mmap/bases.h) \
    $(wildcard include/config/pgtable/levels.h) \
    $(wildcard include/config/membarrier.h) \
    $(wildcard include/config/aio.h) \
    $(wildcard include/config/mmu/notifier.h) \
    $(wildcard include/config/numa/balancing.h) \
    $(wildcard include/config/arch/want/batched/unmap/tlb/flush.h) \
    $(wildcard include/config/hugetlb/page.h) \
    $(wildcard include/config/hmm.h) \
  include/linux/mm_types_task.h \
    $(wildcard include/config/split/ptlock/cpus.h) \
    $(wildcard include/config/arch/enable/split/pmd/ptlock.h) \
  include/linux/auxvec.h \
  include/uapi/linux/auxvec.h \
  arch/arm/include/asm/auxvec.h \
  arch/arm/include/uapi/asm/auxvec.h \
  include/linux/completion.h \
    $(wildcard include/config/lockdep/completions.h) \
  include/linux/uprobes.h \
    $(wildcard include/config/uprobes.h) \
  include/linux/page-flags-layout.h \
  arch/arm/include/asm/mmu.h \
    $(wildcard include/config/cpu/has/asid.h) \
    $(wildcard include/config/vdso.h) \
  include/linux/capability.h \
  include/uapi/linux/capability.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/semaphore.h \
  include/linux/semaphore.h \
  include/uapi/linux/fiemap.h \
  include/linux/migrate_mode.h \
  include/linux/percpu-rwsem.h \
  include/linux/rcuwait.h \
  include/linux/rcu_sync.h \
  include/linux/delayed_call.h \
  include/linux/uuid.h \
  include/uapi/linux/uuid.h \
  include/linux/errseq.h \
  include/uapi/linux/fs.h \
  include/linux/quota.h \
    $(wildcard include/config/quota/netlink/interface.h) \
  include/linux/percpu_counter.h \
  include/linux/gfp.h \
    $(wildcard include/config/zone/dma.h) \
    $(wildcard include/config/zone/dma32.h) \
    $(wildcard include/config/zone/device.h) \
    $(wildcard include/config/memory/isolation.h) \
    $(wildcard include/config/compaction.h) \
    $(wildcard include/config/cma.h) \
  include/linux/mmzone.h \
    $(wildcard include/config/force/max/zoneorder.h) \
    $(wildcard include/config/zsmalloc.h) \
    $(wildcard include/config/memory/hotplug.h) \
    $(wildcard include/config/flat/node/mem/map.h) \
    $(wildcard include/config/page/extension.h) \
    $(wildcard include/config/no/bootmem.h) \
    $(wildcard include/config/deferred/struct/page/init.h) \
    $(wildcard include/config/have/memory/present.h) \
    $(wildcard include/config/have/memoryless/nodes.h) \
    $(wildcard include/config/need/node/memmap/size.h) \
    $(wildcard include/config/have/memblock/node/map.h) \
    $(wildcard include/config/need/multiple/nodes.h) \
    $(wildcard include/config/have/arch/early/pfn/to/nid.h) \
    $(wildcard include/config/sparsemem/extreme.h) \
    $(wildcard include/config/memory/hotremove.h) \
    $(wildcard include/config/holes/in/zone.h) \
    $(wildcard include/config/arch/has/holes/memorymodel.h) \
  include/linux/pageblock-flags.h \
    $(wildcard include/config/hugetlb/page/size/variable.h) \
  include/linux/memory_hotplug.h \
    $(wildcard include/config/arch/has/add/pages.h) \
    $(wildcard include/config/have/arch/nodedata/extension.h) \
    $(wildcard include/config/have/bootmem/info/node.h) \
  include/linux/notifier.h \
  include/linux/srcu.h \
    $(wildcard include/config/tiny/srcu.h) \
    $(wildcard include/config/tree/srcu.h) \
    $(wildcard include/config/srcu.h) \
  include/linux/rcu_segcblist.h \
  include/linux/srcutree.h \
  include/linux/rcu_node_tree.h \
    $(wildcard include/config/rcu/fanout.h) \
    $(wildcard include/config/rcu/fanout/leaf.h) \
  include/linux/topology.h \
    $(wildcard include/config/use/percpu/numa/node/id.h) \
    $(wildcard include/config/sched/smt.h) \
  arch/arm/include/asm/topology.h \
    $(wildcard include/config/arm/cpu/topology.h) \
  include/asm-generic/topology.h \
  include/uapi/linux/dqblk_xfs.h \
  include/linux/dqblk_v1.h \
  include/linux/dqblk_v2.h \
  include/linux/dqblk_qtree.h \
  include/linux/projid.h \
  include/uapi/linux/quota.h \
  include/linux/nfs_fs_i.h \
  include/uapi/linux/net.h \
  include/linux/textsearch.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/slab.h \
  include/linux/slab.h \
    $(wildcard include/config/debug/slab.h) \
    $(wildcard include/config/failslab.h) \
    $(wildcard include/config/have/hardened/usercopy/allocator.h) \
    $(wildcard include/config/slab.h) \
    $(wildcard include/config/slub.h) \
  include/linux/kmemleak.h \
    $(wildcard include/config/debug/kmemleak.h) \
  include/linux/vmalloc.h \
  include/linux/kasan.h \
  include/net/checksum.h \
  include/linux/uaccess.h \
  include/linux/sched.h \
    $(wildcard include/config/virt/cpu/accounting/native.h) \
    $(wildcard include/config/sched/info.h) \
    $(wildcard include/config/schedstats.h) \
    $(wildcard include/config/fair/group/sched.h) \
    $(wildcard include/config/rt/group/sched.h) \
    $(wildcard include/config/cgroup/sched.h) \
    $(wildcard include/config/blk/dev/io/trace.h) \
    $(wildcard include/config/compat/brk.h) \
    $(wildcard include/config/cgroups.h) \
    $(wildcard include/config/cc/stackprotector.h) \
    $(wildcard include/config/arch/has/scaled/cputime.h) \
    $(wildcard include/config/virt/cpu/accounting/gen.h) \
    $(wildcard include/config/posix/timers.h) \
    $(wildcard include/config/sysvipc.h) \
    $(wildcard include/config/detect/hung/task.h) \
    $(wildcard include/config/auditsyscall.h) \
    $(wildcard include/config/rt/mutexes.h) \
    $(wildcard include/config/ubsan.h) \
    $(wildcard include/config/task/xacct.h) \
    $(wildcard include/config/cpusets.h) \
    $(wildcard include/config/intel/rdt.h) \
    $(wildcard include/config/futex.h) \
    $(wildcard include/config/perf/events.h) \
    $(wildcard include/config/task/delay/acct.h) \
    $(wildcard include/config/fault/injection.h) \
    $(wildcard include/config/latencytop.h) \
    $(wildcard include/config/function/graph/tracer.h) \
    $(wildcard include/config/kcov.h) \
    $(wildcard include/config/bcache.h) \
    $(wildcard include/config/vmap/stack.h) \
    $(wildcard include/config/livepatch.h) \
  include/uapi/linux/sched.h \
  include/linux/sem.h \
  include/uapi/linux/sem.h \
  include/linux/ipc.h \
  include/linux/rhashtable.h \
  include/linux/jhash.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/unaligned/packed_struct.h \
  include/linux/list_nulls.h \
  include/uapi/linux/ipc.h \
  arch/arm/include/generated/uapi/asm/ipcbuf.h \
  include/uapi/asm-generic/ipcbuf.h \
  arch/arm/include/generated/uapi/asm/sembuf.h \
  include/uapi/asm-generic/sembuf.h \
  include/linux/shm.h \
  include/uapi/linux/shm.h \
  include/uapi/asm-generic/hugetlb_encode.h \
  arch/arm/include/generated/uapi/asm/shmbuf.h \
  include/uapi/asm-generic/shmbuf.h \
  arch/arm/include/asm/shmparam.h \
  include/linux/kcov.h \
  include/uapi/linux/kcov.h \
  include/linux/plist.h \
    $(wildcard include/config/debug/pi/list.h) \
  include/linux/hrtimer.h \
    $(wildcard include/config/high/res/timers.h) \
    $(wildcard include/config/time/low/res.h) \
    $(wildcard include/config/timerfd.h) \
  include/linux/timerqueue.h \
  include/linux/seccomp.h \
    $(wildcard include/config/seccomp.h) \
    $(wildcard include/config/have/arch/seccomp/filter.h) \
    $(wildcard include/config/seccomp/filter.h) \
    $(wildcard include/config/checkpoint/restore.h) \
  include/uapi/linux/seccomp.h \
  include/linux/resource.h \
  include/uapi/linux/resource.h \
  arch/arm/include/generated/uapi/asm/resource.h \
  include/asm-generic/resource.h \
  include/uapi/asm-generic/resource.h \
  include/linux/latencytop.h \
  include/linux/sched/prio.h \
  include/linux/signal_types.h \
    $(wildcard include/config/old/sigaction.h) \
  include/uapi/linux/signal.h \
  arch/arm/include/asm/signal.h \
  arch/arm/include/uapi/asm/signal.h \
  include/uapi/asm-generic/signal-defs.h \
  arch/arm/include/uapi/asm/sigcontext.h \
  arch/arm/include/generated/uapi/asm/siginfo.h \
  include/uapi/asm-generic/siginfo.h \
  include/linux/task_io_accounting.h \
    $(wildcard include/config/task/io/accounting.h) \
  arch/arm/include/asm/uaccess.h \
    $(wildcard include/config/cpu/sw/domain/pan.h) \
    $(wildcard include/config/cpu/use/domains.h) \
    $(wildcard include/config/uaccess/with/memcpy.h) \
  arch/arm/include/asm/domain.h \
    $(wildcard include/config/io/36.h) \
    $(wildcard include/config/cpu/cp15/mmu.h) \
  arch/arm/include/generated/asm/extable.h \
  include/asm-generic/extable.h \
  arch/arm/include/asm/checksum.h \
  include/linux/in6.h \
  include/uapi/linux/in6.h \
  include/uapi/linux/libc-compat.h \
    $(wildcard include/config/data.h) \
  include/linux/dma-mapping.h \
    $(wildcard include/config/have/generic/dma/coherent.h) \
    $(wildcard include/config/has/dma.h) \
    $(wildcard include/config/arch/has/dma/set/coherent/mask.h) \
    $(wildcard include/config/need/dma/map/state.h) \
    $(wildcard include/config/dma/api/debug.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include/linux/device.h \
    $(wildcard include/config/of.h) \
  include/linux/device.h \
    $(wildcard include/config/debug/devres.h) \
    $(wildcard include/config/generic/msi/irq/domain.h) \
    $(wildcard include/config/pinctrl.h) \
    $(wildcard include/config/generic/msi/irq.h) \
    $(wildcard include/config/dma/cma.h) \
    $(wildcard include/config/devtmpfs.h) \
    $(wildcard include/config/sysfs/deprecated.h) \
  include/linux/ioport.h \
  include/linux/kobject.h \
    $(wildcard include/config/uevent/helper.h) \
    $(wildcard include/config/debug/kobject/release.h) \
  include/linux/sysfs.h \
  include/linux/kernfs.h \
    $(wildcard include/config/kernfs.h) \
  include/linux/idr.h \
  include/linux/kobject_ns.h \
  include/linux/kref.h \
  include/linux/klist.h \
  include/linux/pinctrl/devinfo.h \
  include/linux/pinctrl/consumer.h \
  include/linux/seq_file.h \
  include/linux/cred.h \
    $(wildcard include/config/debug/credentials.h) \
    $(wildcard include/config/keys.h) \
  include/linux/key.h \
    $(wildcard include/config/sysctl.h) \
  include/linux/sysctl.h \
  include/uapi/linux/sysctl.h \
  include/linux/assoc_array.h \
    $(wildcard include/config/associative/array.h) \
  include/linux/selinux.h \
    $(wildcard include/config/security/selinux.h) \
  include/linux/sched/user.h \
    $(wildcard include/config/fanotify.h) \
    $(wildcard include/config/posix/mqueue.h) \
    $(wildcard include/config/bpf/syscall.h) \
  include/linux/pinctrl/pinctrl-state.h \
  include/linux/pm.h \
    $(wildcard include/config/vt/console/sleep.h) \
    $(wildcard include/config/pm/clk.h) \
    $(wildcard include/config/pm/generic/domains.h) \
  include/linux/ratelimit.h \
  arch/arm/include/asm/device.h \
    $(wildcard include/config/dmabounce.h) \
    $(wildcard include/config/iommu/api.h) \
    $(wildcard include/config/arm/dma/use/iommu.h) \
    $(wildcard include/config/xen.h) \
    $(wildcard include/config/arch/omap.h) \
  include/linux/pm_wakeup.h \
  include/linux/dma-debug.h \
  include/linux/ts_dma_trace.h \
  include/linux/dma-direction.h \
  include/linux/scatterlist.h \
    $(wildcard include/config/need/sg/dma/length.h) \
    $(wildcard include/config/sgl/alloc.h) \
    $(wildcard include/config/arch/has/sg/chain.h) \
    $(wildcard include/config/sg/pool.h) \
  include/linux/mm.h \
    $(wildcard include/config/have/arch/mmap/rnd/bits.h) \
    $(wildcard include/config/have/arch/mmap/rnd/compat/bits.h) \
    $(wildcard include/config/mem/soft/dirty.h) \
    $(wildcard include/config/arch/uses/high/vma/flags.h) \
    $(wildcard include/config/x86/intel/memory/protection/keys.h) \
    $(wildcard include/config/metag.h) \
    $(wildcard include/config/x86/intel/mpx.h) \
    $(wildcard include/config/stack/growsup.h) \
    $(wildcard include/config/device/private.h) \
    $(wildcard include/config/device/public.h) \
    $(wildcard include/config/shmem.h) \
    $(wildcard include/config/debug/vm/rb.h) \
    $(wildcard include/config/page/poisoning.h) \
    $(wildcard include/config/debug/pagealloc.h) \
    $(wildcard include/config/hibernation.h) \
    $(wildcard include/config/hugetlbfs.h) \
  include/linux/range.h \
  include/linux/percpu-refcount.h \
  include/linux/page_ext.h \
    $(wildcard include/config/idle/page/tracking.h) \
  include/linux/stacktrace.h \
    $(wildcard include/config/stacktrace.h) \
    $(wildcard include/config/user/stacktrace/support.h) \
  include/linux/stackdepot.h \
  include/linux/page_ref.h \
    $(wildcard include/config/debug/page/ref.h) \
  include/linux/page-flags.h \
    $(wildcard include/config/arch/uses/pg/uncached.h) \
    $(wildcard include/config/memory/failure.h) \
    $(wildcard include/config/swap.h) \
    $(wildcard include/config/thp/swap.h) \
    $(wildcard include/config/ksm.h) \
  include/linux/tracepoint-defs.h \
  include/linux/static_key.h \
  include/linux/memremap.h \
  arch/arm/include/asm/pgtable.h \
    $(wildcard include/config/highpte.h) \
  arch/arm/include/asm/proc-fns.h \
    $(wildcard include/config/big/little.h) \
    $(wildcard include/config/harden/branch/predictor.h) \
  arch/arm/include/asm/glue-proc.h \
    $(wildcard include/config/cpu/arm7tdmi.h) \
    $(wildcard include/config/cpu/arm720t.h) \
    $(wildcard include/config/cpu/arm740t.h) \
    $(wildcard include/config/cpu/arm9tdmi.h) \
    $(wildcard include/config/cpu/arm920t.h) \
    $(wildcard include/config/cpu/arm922t.h) \
    $(wildcard include/config/cpu/arm925t.h) \
    $(wildcard include/config/cpu/arm926t.h) \
    $(wildcard include/config/cpu/arm940t.h) \
    $(wildcard include/config/cpu/arm946e.h) \
    $(wildcard include/config/cpu/arm1020.h) \
    $(wildcard include/config/cpu/arm1020e.h) \
    $(wildcard include/config/cpu/arm1022.h) \
    $(wildcard include/config/cpu/arm1026.h) \
    $(wildcard include/config/cpu/mohawk.h) \
    $(wildcard include/config/cpu/feroceon.h) \
    $(wildcard include/config/cpu/v6k.h) \
    $(wildcard include/config/cpu/pj4b.h) \
    $(wildcard include/config/cpu/v7.h) \
  include/asm-generic/pgtable-nopud.h \
  include/asm-generic/pgtable-nop4d-hack.h \
  include/asm-generic/5level-fixup.h \
  arch/arm/include/asm/pgtable-hwdef.h \
  arch/arm/include/asm/pgtable-2level-hwdef.h \
  arch/arm/include/asm/tlbflush.h \
    $(wildcard include/config/smp/on/up.h) \
    $(wildcard include/config/cpu/tlb/v4wt.h) \
    $(wildcard include/config/cpu/tlb/fa.h) \
    $(wildcard include/config/cpu/tlb/v4wbi.h) \
    $(wildcard include/config/cpu/tlb/feroceon.h) \
    $(wildcard include/config/cpu/tlb/v4wb.h) \
    $(wildcard include/config/cpu/tlb/v6.h) \
    $(wildcard include/config/cpu/tlb/v7.h) \
    $(wildcard include/config/arm/errata/720789.h) \
    $(wildcard include/config/arm/errata/798181.h) \
  arch/arm/include/asm/pgtable-2level.h \
  include/asm-generic/pgtable.h \
    $(wildcard include/config/have/arch/transparent/hugepage/pud.h) \
    $(wildcard include/config/have/arch/soft/dirty.h) \
    $(wildcard include/config/arch/enable/thp/migration.h) \
    $(wildcard include/config/have/arch/huge/vmap.h) \
    $(wildcard include/config/x86/espfix64.h) \
  include/linux/huge_mm.h \
  include/linux/sched/coredump.h \
    $(wildcard include/config/core/dump/default/elf/headers.h) \
  include/linux/vmstat.h \
    $(wildcard include/config/vm/event/counters.h) \
    $(wildcard include/config/debug/tlbflush.h) \
    $(wildcard include/config/debug/vm/vmacache.h) \
  include/linux/vm_event_item.h \
    $(wildcard include/config/memory/balloon.h) \
    $(wildcard include/config/balloon/compaction.h) \
  arch/arm/include/asm/io.h \
    $(wildcard include/config/pci.h) \
    $(wildcard include/config/need/mach/io/h.h) \
    $(wildcard include/config/pcmcia/soc/common.h) \
    $(wildcard include/config/isa.h) \
    $(wildcard include/config/pccard.h) \
  include/asm-generic/pci_iomap.h \
    $(wildcard include/config/no/generic/pci/ioport/map.h) \
    $(wildcard include/config/generic/pci/iomap.h) \
  include/xen/xen.h \
    $(wildcard include/config/xen/pvh.h) \
    $(wildcard include/config/xen/dom0.h) \
  include/asm-generic/io.h \
    $(wildcard include/config/generic/iomap.h) \
    $(wildcard include/config/has/ioport/map.h) \
    $(wildcard include/config/virt/to/bus.h) \
  include/linux/mem_encrypt.h \
    $(wildcard include/config/arch/has/mem/encrypt.h) \
    $(wildcard include/config/amd/mem/encrypt.h) \
  arch/arm/include/asm/dma-mapping.h \
  arch/arm/include/asm/xen/hypervisor.h \
  include/xen/arm/hypervisor.h \
  include/linux/netdev_features.h \
  include/linux/sched/clock.h \
    $(wildcard include/config/have/unstable/sched/clock.h) \
    $(wildcard include/config/irq/time/accounting.h) \
  include/net/flow_dissector.h \
  include/linux/siphash.h \
    $(wildcard include/config/have/efficient/unaligned/access.h) \
  include/uapi/linux/if_ether.h \
  include/linux/splice.h \
  include/linux/pipe_fs_i.h \
  include/uapi/linux/if_packet.h \
  include/net/flow.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include/net/net_namespace.h \
  include/net/net_namespace.h \
    $(wildcard include/config/ieee802154/6lowpan.h) \
    $(wildcard include/config/ip/sctp.h) \
    $(wildcard include/config/ip/dccp.h) \
    $(wildcard include/config/netfilter.h) \
    $(wildcard include/config/nf/defrag/ipv6.h) \
    $(wildcard include/config/netfilter/netlink/acct.h) \
    $(wildcard include/config/nf/ct/netlink/timeout.h) \
    $(wildcard include/config/wext/core.h) \
    $(wildcard include/config/mpls.h) \
    $(wildcard include/config/can.h) \
  include/net/netns/core.h \
  include/net/netns/mib.h \
    $(wildcard include/config/xfrm/statistics.h) \
  include/net/snmp.h \
  include/uapi/linux/snmp.h \
  include/linux/u64_stats_sync.h \
  include/net/netns/unix.h \
  include/net/netns/packet.h \
  include/net/netns/ipv4.h \
    $(wildcard include/config/ip/multiple/tables.h) \
    $(wildcard include/config/ip/route/classid.h) \
    $(wildcard include/config/ip/mroute.h) \
    $(wildcard include/config/ip/mroute/multiple/tables.h) \
    $(wildcard include/config/ip/route/multipath.h) \
  include/net/inet_frag.h \
  include/net/netns/ipv6.h \
    $(wildcard include/config/ipv6/multiple/tables.h) \
    $(wildcard include/config/ipv6/mroute.h) \
    $(wildcard include/config/ipv6/mroute/multiple/tables.h) \
  include/net/dst_ops.h \
  include/net/netns/ieee802154_6lowpan.h \
  include/net/netns/sctp.h \
  include/net/netns/dccp.h \
  include/net/netns/netfilter.h \
    $(wildcard include/config/nf/defrag/ipv4.h) \
  include/linux/netfilter_defs.h \
  include/uapi/linux/netfilter.h \
  include/linux/in.h \
  include/uapi/linux/in.h \
  include/net/netns/x_tables.h \
    $(wildcard include/config/bridge/nf/ebtables.h) \
  include/net/netns/nftables.h \
  include/net/netns/xfrm.h \
  include/uapi/linux/xfrm.h \
  include/net/netns/mpls.h \
  include/net/netns/can.h \
  include/linux/ns_common.h \
  include/linux/seq_file_net.h \
  include/linux/nsproxy.h \
  include/net/netprio_cgroup.h \
  include/linux/cgroup.h \
    $(wildcard include/config/sock/cgroup/data.h) \
    $(wildcard include/config/cgroup/net/classid.h) \
    $(wildcard include/config/cgroup/data.h) \
  include/uapi/linux/cgroupstats.h \
  include/uapi/linux/taskstats.h \
  include/linux/user_namespace.h \
    $(wildcard include/config/inotify/user.h) \
    $(wildcard include/config/persistent/keyrings.h) \
  include/linux/cgroup-defs.h \
  include/linux/bpf-cgroup.h \
    $(wildcard include/config/cgroup/bpf.h) \
  include/uapi/linux/bpf.h \
    $(wildcard include/config/efficient/unaligned/access.h) \
  include/uapi/linux/bpf_common.h \
  include/linux/hardirq.h \
  include/linux/ftrace_irq.h \
    $(wildcard include/config/ftrace/nmi/enter.h) \
    $(wildcard include/config/hwlat/tracer.h) \
  include/linux/vtime.h \
    $(wildcard include/config/virt/cpu/accounting.h) \
  include/linux/context_tracking_state.h \
    $(wildcard include/config/context/tracking.h) \
  arch/arm/include/asm/hardirq.h \
  arch/arm/include/asm/irq.h \
    $(wildcard include/config/sparse/irq.h) \
    $(wildcard include/config/multi/irq/handler.h) \
  include/linux/irq_cpustat.h \
  include/uapi/linux/neighbour.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include/linux/netlink.h \
  include/linux/netlink.h \
  include/net/scm.h \
    $(wildcard include/config/security/network.h) \
  include/linux/security.h \
    $(wildcard include/config/security/infiniband.h) \
    $(wildcard include/config/security/network/xfrm.h) \
    $(wildcard include/config/security/path.h) \
    $(wildcard include/config/audit.h) \
    $(wildcard include/config/securityfs.h) \
  include/uapi/linux/netlink.h \
  include/uapi/linux/netdevice.h \
  include/uapi/linux/if.h \
  include/uapi/linux/hdlc/ioctl.h \
  include/linux/if_link.h \
  include/uapi/linux/if_link.h \
    $(wildcard include/config/pending.h) \
  include/uapi/linux/if_bonding.h \
  include/uapi/linux/pkt_cls.h \
    $(wildcard include/config/net/cls/ind.h) \
  include/uapi/linux/pkt_sched.h \
  include/linux/hashtable.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include/backport/magic.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-2.6.32.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-2.6.30.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-2.6.31.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-2.6.33.h \
    $(wildcard include/config/fw/loader.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-2.6.34.h \
    $(wildcard include/config/preempt/rt.h) \
    $(wildcard include/config/preempt/desktop.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-2.6.35.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-2.6.36.h \
    $(wildcard include/config/compat/usb/urb/thread/fix.h) \
    $(wildcard include/config/lock/kernel.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-2.6.37.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-2.6.38.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-2.6.39.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-3.0.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-3.1.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-3.2.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-3.3.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-3.4.h \
    $(wildcard include/config/x86/x32/abi.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-3.5.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include/linux/etherdevice.h \
  include/linux/etherdevice.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include/asm/unaligned.h \
  arch/arm/include/asm/unaligned.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/unaligned/le_struct.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/unaligned/be_byteshift.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/unaligned/generic.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-3.8.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/compat-3.10.h \
  include/linux/module.h \
    $(wildcard include/config/modules/tree/lookup.h) \
    $(wildcard include/config/module/unload.h) \
    $(wildcard include/config/module/sig.h) \
    $(wildcard include/config/kallsyms.h) \
    $(wildcard include/config/tracepoints.h) \
    $(wildcard include/config/event/tracing.h) \
    $(wildcard include/config/constructors.h) \
  include/linux/kmod.h \
    $(wildcard include/config/mpp/drv/load.h) \
  include/linux/umh.h \
  include/linux/elf.h \
  arch/arm/include/asm/elf.h \
  arch/arm/include/asm/vdso_datapage.h \
  arch/arm/include/asm/user.h \
  include/uapi/linux/elf.h \
  include/uapi/linux/elf-em.h \
  include/linux/moduleparam.h \
    $(wildcard include/config/ppc64.h) \
  include/linux/rbtree_latch.h \
  arch/arm/include/asm/module.h \
    $(wildcard include/config/arm/unwind.h) \
    $(wildcard include/config/arm/module/plts.h) \
  include/asm-generic/module.h \
    $(wildcard include/config/have/mod/arch/specific.h) \
    $(wildcard include/config/modules/use/elf/rel.h) \
    $(wildcard include/config/modules/use/elf/rela.h) \
  include/linux/gpio.h \
    $(wildcard include/config/gpiolib.h) \
    $(wildcard include/config/arch/have/custom/gpio/h.h) \
  arch/arm/include/asm/gpio.h \
    $(wildcard include/config/arch/nr/gpio.h) \
  include/asm-generic/gpio.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/of.h \
  include/linux/of.h \
    $(wildcard include/config/of/dynamic.h) \
    $(wildcard include/config/attach/node.h) \
    $(wildcard include/config/detach/node.h) \
    $(wildcard include/config/add/property.h) \
    $(wildcard include/config/remove/property.h) \
    $(wildcard include/config/update/property.h) \
    $(wildcard include/config/of/numa.h) \
    $(wildcard include/config/no/change.h) \
    $(wildcard include/config/change/add.h) \
    $(wildcard include/config/change/remove.h) \
    $(wildcard include/config/of/resolve.h) \
    $(wildcard include/config/of/overlay.h) \
  include/linux/mod_devicetable.h \
  include/linux/property.h \
  include/linux/fwnode.h \
  include/linux/gpio/driver.h \
    $(wildcard include/config/gpio/generic.h) \
    $(wildcard include/config/gpiolib/irqchip.h) \
    $(wildcard include/config/of/gpio.h) \
  include/linux/irq.h \
    $(wildcard include/config/generic/irq/effective/aff/mask.h) \
    $(wildcard include/config/generic/irq/ipi.h) \
    $(wildcard include/config/irq/domain/hierarchy.h) \
    $(wildcard include/config/generic/irq/migration.h) \
    $(wildcard include/config/generic/pending/irq.h) \
    $(wildcard include/config/hardirqs/sw/resend.h) \
    $(wildcard include/config/generic/irq/legacy/alloc/hwirq.h) \
    $(wildcard include/config/generic/irq/legacy.h) \
  include/linux/irqhandler.h \
  include/linux/irqreturn.h \
  include/linux/io.h \
  arch/arm/include/generated/asm/irq_regs.h \
  include/asm-generic/irq_regs.h \
  include/linux/irqdesc.h \
    $(wildcard include/config/irq/preflow/fasteoi.h) \
    $(wildcard include/config/generic/irq/debugfs.h) \
    $(wildcard include/config/handle/domain/irq.h) \
  arch/arm/include/asm/hw_irq.h \
  include/linux/irqchip/chained_irq.h \
  include/linux/irqdomain.h \
    $(wildcard include/config/irq/domain.h) \
  include/linux/pinctrl/pinctrl.h \
    $(wildcard include/config/generic/pinconf.h) \
  include/linux/pinctrl/pinconf-generic.h \
    $(wildcard include/config/bias/bus/hold.h) \
    $(wildcard include/config/bias/disable.h) \
    $(wildcard include/config/bias/high/impedance.h) \
    $(wildcard include/config/bias/pull/down.h) \
    $(wildcard include/config/bias/pull/pin/default.h) \
    $(wildcard include/config/bias/pull/up.h) \
    $(wildcard include/config/drive/open/drain.h) \
    $(wildcard include/config/drive/open/source.h) \
    $(wildcard include/config/drive/push/pull.h) \
    $(wildcard include/config/drive/strength.h) \
    $(wildcard include/config/input/debounce.h) \
    $(wildcard include/config/input/enable.h) \
    $(wildcard include/config/input/schmitt.h) \
    $(wildcard include/config/input/schmitt/enable.h) \
    $(wildcard include/config/low/power/mode.h) \
    $(wildcard include/config/output/enable.h) \
    $(wildcard include/config/output.h) \
    $(wildcard include/config/power/source.h) \
    $(wildcard include/config/sleep/hardware/state.h) \
    $(wildcard include/config/slew/rate.h) \
    $(wildcard include/config/end.h) \
    $(wildcard include/config/max.h) \
    $(wildcard include/config/voltage.h) \
  include/linux/pinctrl/machine.h \
  include/linux/gpio/consumer.h \
    $(wildcard include/config/gpio/sysfs.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/net/atbm_mac80211.h \
    $(wildcard include/config/atbm/moule/fs.h) \
    $(wildcard include/config/support/he/mcs/nss/set.h) \
    $(wildcard include/config/atbm/self/workqueue.h) \
    $(wildcard include/config/atbm/he.h) \
    $(wildcard include/config/support/80m/adapter.h) \
    $(wildcard include/config/atbm/support/rekey.h) \
    $(wildcard include/config/mac80211/atbm/mesh.h) \
    $(wildcard include/config/atbm/support/acs.h) \
    $(wildcard include/config/ieee80211/special/filter.h) \
    $(wildcard include/config/nl80211/testmode.h) \
    $(wildcard include/config/atbm/test/tool.h) \
    $(wildcard include/config/atbm/support/csa.h) \
    $(wildcard include/config/atbm/ble/adv/coexist.h) \
    $(wildcard include/config/mac80211/atbm/leds.h) \
    $(wildcard include/config/atbm/support/sched/scan.h) \
    $(wildcard include/config/atbm/support/p2p.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/ieee80211.h \
    $(wildcard include/config/timeout.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/net/cfg80211.h \
    $(wildcard include/config/4.h) \
    $(wildcard include/config/5.h) \
    $(wildcard include/config/6.h) \
    $(wildcard include/config/7.h) \
    $(wildcard include/config/8.h) \
    $(wildcard include/config/9.h) \
    $(wildcard include/config/10.h) \
    $(wildcard include/config/11.h) \
    $(wildcard include/config/12.h) \
    $(wildcard include/config/13.h) \
    $(wildcard include/config/14.h) \
    $(wildcard include/config/15.h) \
    $(wildcard include/config/attr/retry/short.h) \
    $(wildcard include/config/attr/retry/long.h) \
  include/linux/debugfs.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include/linux/nl80211.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/uapi/linux/nl80211.h \
    $(wildcard include/config/min.h) \
    $(wildcard include/config/attr/override.h) \
    $(wildcard include/config/enable.h) \
    $(wildcard include/config/disable.h) \
    $(wildcard include/config/attr/pad.h) \
    $(wildcard include/config/attr/vif/supp.h) \
    $(wildcard include/config/attr/tids.h) \
    $(wildcard include/config/attr/peer/supp.h) \
    $(wildcard include/config/attr/noack.h) \
    $(wildcard include/config/attr/tid.h) \
    $(wildcard include/config/attr/ampdu/ctrl.h) \
    $(wildcard include/config/attr/rtscts/ctrl.h) \
    $(wildcard include/config/attr/amsdu/ctrl.h) \
    $(wildcard include/config/attr/tx/rate/type.h) \
    $(wildcard include/config/attr/tx/rate.h) \
    $(wildcard include/config/attr/invalid.h) \
    $(wildcard include/config/attr/after/last.h) \
    $(wildcard include/config/attr/max.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/net/regulatory.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include/net/netlink.h \
  include/net/netlink.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/net/ieee80211_radiotap.h \
  include/linux/platform_device.h \
    $(wildcard include/config/suspend.h) \
    $(wildcard include/config/hibernate/callbacks.h) \
  include/uapi/linux/sched/types.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/bitfield.h \
  include/linux/kthread.h \
  include/linux/usb.h \
    $(wildcard include/config/usb/mon.h) \
    $(wildcard include/config/acpi.h) \
    $(wildcard include/config/usb/led/trig.h) \
  include/linux/usb/ch9.h \
  include/uapi/linux/usb/ch9.h \
    $(wildcard include/config/size.h) \
    $(wildcard include/config/att/one.h) \
    $(wildcard include/config/att/selfpower.h) \
    $(wildcard include/config/att/wakeup.h) \
    $(wildcard include/config/att/battery.h) \
  include/linux/interrupt.h \
    $(wildcard include/config/irq/forced/threading.h) \
    $(wildcard include/config/generic/irq/probe.h) \
    $(wildcard include/config/irq/timings.h) \
  arch/arm/include/asm/sections.h \
  include/asm-generic/sections.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/pm_runtime.h \
  include/linux/pm_runtime.h \
  include/linux/reboot.h \
  include/uapi/linux/reboot.h \
  arch/arm/include/generated/asm/emergency-restart.h \
  include/asm-generic/emergency-restart.h \
  include/linux/suspend.h \
    $(wildcard include/config/vt.h) \
    $(wildcard include/config/pm/sleep/debug.h) \
    $(wildcard include/config/pm/autosleep.h) \
    $(wildcard include/config/arch/save/page/keys.h) \
  include/linux/swap.h \
    $(wildcard include/config/frontswap.h) \
    $(wildcard include/config/memcg/swap.h) \
  include/linux/memcontrol.h \
  include/linux/page_counter.h \
  include/linux/vmpressure.h \
  include/linux/eventfd.h \
    $(wildcard include/config/eventfd.h) \
  include/linux/writeback.h \
  include/linux/flex_proportions.h \
  include/linux/backing-dev-defs.h \
  include/linux/blk_types.h \
    $(wildcard include/config/blk/cgroup.h) \
    $(wildcard include/config/blk/dev/throttling/low.h) \
    $(wildcard include/config/blk/dev/integrity.h) \
  include/linux/bvec.h \
  include/linux/node.h \
    $(wildcard include/config/memory/hotplug/sparse.h) \
  include/linux/freezer.h \
    $(wildcard include/config/cgroup/freezer.h) \
  include/linux/rtnetlink.h \
    $(wildcard include/config/net/ingress.h) \
    $(wildcard include/config/net/egress.h) \
  include/uapi/linux/rtnetlink.h \
  include/uapi/linux/if_addr.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/mac80211/ieee80211_i.h \
    $(wildcard include/config/atbm/low/kernel/support/csa.h) \
    $(wildcard include/config/atbm/he/ap.h) \
    $(wildcard include/config/atbm/sta/dynamic/ps.h) \
    $(wildcard include/config/atbm/support/sae.h) \
    $(wildcard include/config/atbm/smps.h) \
    $(wildcard include/config/mac80211/atbm/roaming/changes.h) \
    $(wildcard include/config/atbm/support/chanswitch/test.h) \
    $(wildcard include/config/mac80211/bridge.h) \
    $(wildcard include/config/mac80211/atbm/debugfs.h) \
    $(wildcard include/config/atbm/radar/detect.h) \
    $(wildcard include/config/atbm/ap/channel/change/event.h) \
    $(wildcard include/config/atbm/support/gro.h) \
    $(wildcard include/config/support/miap/bug.h) \
    $(wildcard include/config/atbm/support/ibss.h) \
    $(wildcard include/config/atbm/use/sw/enc.h) \
    $(wildcard include/config/cptcfg/cfg80211/country/code.h) \
    $(wildcard include/config/mac80211/atbm/debug/counters.h) \
    $(wildcard include/config/inet.h) \
    $(wildcard include/config/atbm/sta/listen.h) \
    $(wildcard include/config/atbm/support/ap/config.h) \
    $(wildcard include/config/atbm/support/multi/channel.h) \
    $(wildcard include/config/atbm/spectrum/mgmt.h) \
    $(wildcard include/config/atbm/support/mic/failure/report.h) \
    $(wildcard include/config/mac80211/atbm/noinline.h) \
    $(wildcard include/config/atbm/vht.h) \
  include/linux/leds.h \
    $(wildcard include/config/leds/triggers.h) \
    $(wildcard include/config/leds/brightness/hw/changed.h) \
    $(wildcard include/config/leds/trigger/disk.h) \
    $(wildcard include/config/leds/trigger/mtd.h) \
    $(wildcard include/config/leds/trigger/camera.h) \
    $(wildcard include/config/new/leds.h) \
    $(wildcard include/config/leds/trigger/cpu.h) \
  include/linux/cdev.h \
  include/net/ndisc.h \
    $(wildcard include/config/ipv6/route/info.h) \
  include/linux/icmpv6.h \
    $(wildcard include/config/nf/nat.h) \
  include/linux/ipv6.h \
    $(wildcard include/config/ipv6/router/pref.h) \
    $(wildcard include/config/ipv6/optimistic/dad.h) \
    $(wildcard include/config/ipv6/seg6/hmac.h) \
    $(wildcard include/config/ipv6/mip6.h) \
    $(wildcard include/config/ipv6/subtrees.h) \
  include/uapi/linux/ipv6.h \
  include/uapi/linux/icmpv6.h \
  include/linux/tcp.h \
    $(wildcard include/config/tcp/md5sig.h) \
  include/linux/win_minmax.h \
  include/net/sock.h \
  include/linux/filter.h \
    $(wildcard include/config/arch/has/set/memory.h) \
    $(wildcard include/config/bpf/jit.h) \
    $(wildcard include/config/have/ebpf/jit.h) \
  include/linux/cryptohash.h \
  include/linux/set_memory.h \
  arch/arm/include/asm/set_memory.h \
  include/net/sch_generic.h \
  include/uapi/linux/pkt_cls.h \
  include/net/gen_stats.h \
  include/uapi/linux/gen_stats.h \
  include/net/rtnetlink.h \
  include/uapi/linux/filter.h \
  include/linux/rculist_nulls.h \
  include/linux/poll.h \
  include/uapi/linux/poll.h \
  arch/arm/include/generated/uapi/asm/poll.h \
  include/uapi/asm-generic/poll.h \
  include/net/dst.h \
  include/net/neighbour.h \
  include/net/tcp_states.h \
  include/uapi/linux/net_tstamp.h \
  include/net/smc.h \
  include/net/inet_connection_sock.h \
  include/net/inet_sock.h \
  include/net/request_sock.h \
  include/net/netns/hash.h \
  include/net/l3mdev.h \
  include/net/fib_rules.h \
  include/uapi/linux/fib_rules.h \
  include/net/fib_notifier.h \
  include/net/inet_timewait_sock.h \
  include/net/timewait_sock.h \
  include/uapi/linux/tcp.h \
  include/linux/udp.h \
  include/uapi/linux/udp.h \
  include/linux/if_arp.h \
    $(wildcard include/config/firewire/net.h) \
  include/uapi/linux/if_arp.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/mac80211/key.h \
  include/linux/crypto.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/mac80211/sta_info.h \
    $(wildcard include/config/atbm/get/tp/rate.h) \
    $(wildcard include/config/support/amsdu.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/average.h \
  include/linux/average.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/mac80211/atbm_workqueue.h \
    $(wildcard include/config/atbm/wk/test.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/mac80211/ieee80211_atbm_mem.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/mac80211/ieee80211_atbm_skb.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/mac80211/atbm_common.h \
    $(wildcard include/config/atbm/apollo/5ghz/support.h) \
    $(wildcard include/config/atbm/5g/pretend/2g.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/mac80211/driver-ops.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/mac80211/ieee80211_i.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/mac80211/driver-trace.h \
    $(wildcard include/config/mac80211/atbm/driver/api/tracer.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/linux/tracepoint.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/../include/backport-include/linux/tracepoint.h \
  include/linux/tracepoint.h \
    $(wildcard include/config/have/syscall/tracepoints.h) \
    $(wildcard include/config/tracepoint.h) \
  include/trace/define_trace.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/hwio.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/hwio_usb.h \
    $(wildcard include/config/wifi/bt/comb.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/apollo_plat.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/apollo.h \
    $(wildcard include/config/tcp/ack/offload.h) \
    $(wildcard include/config/atbm/wifi4.h) \
    $(wildcard include/config/atbm/apollo/testmode.h) \
    $(wildcard include/config/atbm/apollo/txrx/debug.h) \
    $(wildcard include/config/atbm/apollo/debug.h) \
    $(wildcard include/config/atbm/apollo/debugfs.h) \
    $(wildcard include/config/atbm/perf.h) \
    $(wildcard include/config/support/sdd.h) \
    $(wildcard include/config/air/p2p/monitor/support.h) \
    $(wildcard include/config/atbm/netdev/stats/sync.h) \
    $(wildcard include/config/has/wakelock.h) \
    $(wildcard include/config/ieee80211/send/special/mgmt.h) \
    $(wildcard include/config/atbm/support/csi.h) \
    $(wildcard include/config/atbm/apollo/use/gpio/irq.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/mac80211/atbm_common.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/offload_tcpack.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/queue.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/wsm.h \
    $(wildcard include/config/start.h) \
    $(wildcard include/config/tx/power.h) \
    $(wildcard include/config/indication/id.h) \
    $(wildcard include/config/atbm/lmac/filter/ip/frame.h) \
    $(wildcard include/config/atbm/country/mcs/power/lut.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/scan.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/txrx.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/ht.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/pm.h \
    $(wildcard include/config/wakelock.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/fwio.h \
    $(wildcard include/config/fw/name.h) \
    $(wildcard include/config/fw/ble/name.h) \
    $(wildcard include/config/atbm/ble/code/sram.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/atbm_testmode.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/debug.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/sbus.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/bh.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/bh_usb.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/svn_version.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/module_fs.h \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/internal_cmd.h \
    $(wildcard include/config/atbm/monitor/special/mac.h) \
    $(wildcard include/config//function/configd.h) \
    $(wildcard include/config//input.h) \
    $(wildcard include/config//output.h) \
    $(wildcard include/config//pup.h) \
    $(wildcard include/config//pud.h) \
    $(wildcard include/config/req.h) \
  /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/dbg_event.h \

/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/apollo_usb.o: $(deps_/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/apollo_usb.o)

$(deps_/home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/libs/atbm6062cu/hal_apollo/apollo_usb.o):
