// tfcard.h
#ifndef __TFCARD_H__
#define __TFCARD_H__

#include "common.h"

// 默认SD卡相关常量定义
#define SD_DEFAULT_DEVICE      "/dev/mmcblk0p1"
#define SD_DEFAULT_MOUNT_PATH  "/media/mmcblk0p1"
#define SD_DEFAULT_FS_TYPE     "vfat"
#define SD_DEV_NAME           "mmcblk"
#define SD_DEV_NAME_P           "mmcblk0p1"

// SD卡状态定义
typedef enum {
    TFCARD_STATUS_UNINSERT = 0,
    TFCARD_STATUS_UNMOUNT = 1,
    TFCARD_STATUS_MOUNTED = 2,
    TFCARD_STATUS_BROKEN = 3,
    TFCARD_STATUS_UNKNOW = 4
} TFCARD_STATUS_E;

// SD卡容量信息
typedef struct {
    HW_U64 u64TotalSize;
    HW_U64 u64UsedSize; 
    HW_U64 u64FreeSize;
    HW_U64 u64AvailableSize;
} TFCARD_CAPACITY_S;

// SD卡配置
typedef struct {
    HW_S8 s8DevicePath[64];
    HW_S8 s8MountPath[64];
    HW_S8 s8FsType[16];
    HW_U32 u32RemountRetryCount;
} TFCARD_CONFIG_S;

typedef void (*TFCardEventCallback)(TFCARD_STATUS_E eOldStatus, TFCARD_STATUS_E eNewStatus, void* pContext);
// SD卡信息
typedef struct {
    TFCARD_STATUS_E eStatus;
    TFCARD_CONFIG_S stConfig;
    TFCARD_CAPACITY_S stCapacity;
    COMMON_LOCK_S stLock;
    
    // 内部状态
    HW_BOOL bSdInsert;
    HW_BOOL bSdBroken;
    HW_BOOL bCardMounted;
    HW_U32 u32RemountCount;
    HW_BOOL bStopMonitor;
    pthread_t tidMonitor;

    // 事件回调机制
    TFCardEventCallback pfnEventCallback;
    void* pCallbackContext;
} TFCARD_INFO_S;


// 函数声明
HW_S32 tfcard_init(TFCARD_INFO_S *pstInfo, const TFCARD_CONFIG_S *pstConfig);
HW_S32 tfcard_deinit(TFCARD_INFO_S *pstInfo);
HW_S32 tfcard_check_status(TFCARD_INFO_S *pstInfo);
HW_S32 tfcard_mount(TFCARD_INFO_S *pstInfo);
HW_S32 tfcard_umount(TFCARD_INFO_S *pstInfo);
HW_S32 tfcard_get_space(TFCARD_INFO_S *pstInfo);
HW_S32 tfcard_check_format(TFCARD_INFO_S *pstInfo);
HW_S32 tfcard_is_available(TFCARD_INFO_S *pstInfo);
HW_S32 tfcard_get_free_capacity(TFCARD_INFO_S *pstInfo, HW_U32 *pu32FreeSizeMB);
HW_S32 tfcard_get_capacity_info(TFCARD_INFO_S *pstInfo, HW_U32 *pu32TotalSizeMB, HW_U32 *pu32FreeSizeMB);

// 回调函数声明
HW_S32 tfcard_register_event_callback(TFCARD_INFO_S *pstInfo, TFCardEventCallback pfnCallback, void* pContext);
HW_S32 tfcard_unregister_event_callback(TFCARD_INFO_S *pstInfo);

// 配置函数
HW_S32 tfcard_get_default_config(TFCARD_CONFIG_S *pstConfig);

#endif
