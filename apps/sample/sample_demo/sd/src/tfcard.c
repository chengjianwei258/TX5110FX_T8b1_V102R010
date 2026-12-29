#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <pthread.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/vfs.h>
#include <sys/mount.h>
#include <sys/socket.h>
#include <sys/prctl.h>
#include <linux/netlink.h>
#include <mntent.h>
#include <fcntl.h>
#include "tfcard.h"
#include "common.h"

#define UEVENT_BUFFER_SIZE     2048
#define MAX_REMOUNT_RETRY      3
#define MONITOR_SELECT_TIMEOUT_MS 600

// 内部函数声明
static HW_BOOL tfcard_is_device_exist(const HW_S8 *s8Device);
static HW_BOOL tfcard_is_fat32(const HW_S8 *s8Device);
static HW_S32 tfcard_capacity_get(TFCARD_INFO_S *pstInfo);
static HW_S32 tfcard_check_mount_point(TFCARD_INFO_S *pstInfo);
static HW_S32 tfcard_mount_internal(TFCARD_INFO_S *pstInfo);
static HW_S32 tfcard_check_write_permission(TFCARD_INFO_S *pstInfo);
static HW_S32 tfcard_self_check(TFCARD_INFO_S *pstInfo);
static void* tfcard_monitor_thread(void* pArg);

// 获取默认配置
HW_S32 tfcard_get_default_config(TFCARD_CONFIG_S *pstConfig) {
    if (!pstConfig) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    strncpy(pstConfig->s8DevicePath, SD_DEFAULT_DEVICE, sizeof(pstConfig->s8DevicePath) - 1);
    strncpy(pstConfig->s8MountPath, SD_DEFAULT_MOUNT_PATH, sizeof(pstConfig->s8MountPath) - 1);
    strncpy(pstConfig->s8FsType, SD_DEFAULT_FS_TYPE, sizeof(pstConfig->s8FsType) - 1);
    pstConfig->u32RemountRetryCount = MAX_REMOUNT_RETRY;
    
    return HW_SUCCESS;
}

// 检查设备是否存在
static HW_BOOL tfcard_is_device_exist(const HW_S8 *s8Device) {
    if (!s8Device) {
        return HW_FALSE;
    }
    return (access(s8Device, F_OK) == 0) ? HW_TRUE : HW_FALSE;
}

// 检查是否为FAT32格式
static HW_BOOL tfcard_is_fat32(const HW_S8 *s8Device) {
    if (!s8Device || !tfcard_is_device_exist(s8Device)) {
        return HW_FALSE;
    }
    
    HW_S32 fd = open(s8Device, O_RDONLY);
    if (fd < 0) {
        printf("Failed to open device %s: %s\n", s8Device, strerror(errno));
        return HW_FALSE;
    }

    HW_U8 buffer[512];
    HW_BOOL bIsFat32 = HW_FALSE;
    
    ssize_t read_bytes = pread(fd, buffer, sizeof(buffer), 0);
    if (read_bytes == sizeof(buffer)) {
        // 检查引导扇区签名
        if (buffer[510] == 0x55 && buffer[511] == 0xAA) {
            // 检查FAT32文件系统标识
            if (buffer[82] == 'F' && buffer[83] == 'A' && 
                buffer[84] == 'T' && buffer[85] == '3' && buffer[86] == '2') {
                bIsFat32 = HW_TRUE;
            }
        }
    } else {
        printf("Failed to read from device %s: %s\n", s8Device, strerror(errno));
    }
    
    close(fd);
    return bIsFat32;
}

// 检查挂载点是否可写
static HW_S32 tfcard_check_write_permission(TFCARD_INFO_S *pstInfo) {
    if (!pstInfo) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    HW_S8 s8TempFile[256];
    snprintf(s8TempFile, sizeof(s8TempFile), "%s/.tfcard_test_XXXXXX", pstInfo->stConfig.s8MountPath);
    
    HW_S32 fd = mkstemp(s8TempFile);
    if (fd == -1) {
        printf("Mount point %s is not writable: %s\n", 
               pstInfo->stConfig.s8MountPath, strerror(errno));
        return HW_FAILURE;
    }
    
    // 写入测试数据
    const HW_S8* s8TestData = "test";
    if (write(fd, s8TestData, strlen(s8TestData)) < 0) {
        printf("Write test failed on %s: %s\n", s8TempFile, strerror(errno));
        close(fd);
        unlink(s8TempFile);
        return HW_FAILURE;
    }
    
    close(fd);
    
    // 读取验证
    fd = open(s8TempFile, O_RDONLY);
    if (fd >= 0) {
        HW_S8 s8ReadBuf[16] = {0};
        read(fd, s8ReadBuf, sizeof(s8ReadBuf) - 1);
        close(fd);
        
        if (strcmp(s8ReadBuf, s8TestData) != 0) {
            printf("Data verification failed on %s\n", s8TempFile);
            unlink(s8TempFile);
            return HW_FAILURE;
        }
    }
    
    unlink(s8TempFile);
    printf("Mount point %s is writable\n", pstInfo->stConfig.s8MountPath);
    return HW_SUCCESS;
}

// 获取容量信息
static HW_S32 tfcard_capacity_get(TFCARD_INFO_S *pstInfo) {
    if (!pstInfo) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    struct statfs disk_info;
    HW_S32 ret = statfs(pstInfo->stConfig.s8MountPath, &disk_info);
    if (ret != 0) {
        printf("Failed to get filesystem stats: %s\n", strerror(errno));
        memset(&pstInfo->stCapacity, 0, sizeof(TFCARD_CAPACITY_S));
        return HW_FAILURE;
    }
    
    HW_U64 u64BlockSize = disk_info.f_bsize;
    pstInfo->stCapacity.u64TotalSize = disk_info.f_blocks * u64BlockSize;
    pstInfo->stCapacity.u64AvailableSize = disk_info.f_bavail * u64BlockSize;
    pstInfo->stCapacity.u64FreeSize = disk_info.f_bfree * u64BlockSize;
    pstInfo->stCapacity.u64UsedSize = pstInfo->stCapacity.u64TotalSize - pstInfo->stCapacity.u64FreeSize;
    
    return HW_SUCCESS;
}

// 检查挂载状态
__attribute__((unused)) static HW_S32 tfcard_check_mount_point(TFCARD_INFO_S *pstInfo) {
    if (!pstInfo) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    FILE *pMntFile = setmntent("/proc/mounts", "r");
    if (!pMntFile) {
        printf("Failed to open /proc/mounts: %s\n", strerror(errno));
        return HW_FAILURE;
    }
    
    struct mntent *pMntEnt = NULL;
    HW_S32 ret = HW_FAILURE;
    
    while ((pMntEnt = getmntent(pMntFile)) != NULL) {
        if (strcmp(pMntEnt->mnt_dir, pstInfo->stConfig.s8MountPath) == 0) {
            // 检查挂载选项
            if (strstr(pMntEnt->mnt_opts, "rw") != NULL) {
                ret = HW_SUCCESS;
            } else {
                printf("SD card is read-only, attempting remount...\n");
                if (mount(pMntEnt->mnt_fsname, pstInfo->stConfig.s8MountPath, 
                         pstInfo->stConfig.s8FsType, MS_REMOUNT, NULL) == 0) {
                    ret = HW_SUCCESS;
                }
            }
            break;
        }
    }
    
    endmntent(pMntFile);
    return ret;
}

// 内部挂载函数
static HW_S32 tfcard_mount_internal(TFCARD_INFO_S *pstInfo) {
    if (!pstInfo) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    // 创建挂载点目录
    if (!common_check_dir_exist(pstInfo->stConfig.s8MountPath)) {
        if (common_create_dirs_recursive(pstInfo->stConfig.s8MountPath) != HW_SUCCESS) {
            printf("Failed to create mount point directory: %s\n", strerror(errno));
            return HW_FAILURE;
        }
    }
    
    // 执行挂载
    HW_S32 ret = mount(pstInfo->stConfig.s8DevicePath, pstInfo->stConfig.s8MountPath, 
                      pstInfo->stConfig.s8FsType, 0, NULL);
    if (ret != 0) {
        printf("Mount failed: %s\n", strerror(errno));
        return HW_FAILURE;
    }
    
    // 验证挂载点可写
    if (tfcard_check_write_permission(pstInfo) != HW_SUCCESS) {
        umount(pstInfo->stConfig.s8MountPath);
        return HW_FAILURE;
    }
    
    return HW_SUCCESS;
}

// 事件回调管理
HW_S32 tfcard_register_event_callback(TFCARD_INFO_S *pstInfo, TFCardEventCallback pfnCallback, void* pContext) {
    if (!pstInfo) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    common_lock(&pstInfo->stLock);
    pstInfo->pfnEventCallback = pfnCallback;
    pstInfo->pCallbackContext = pContext;
    common_unlock(&pstInfo->stLock);
    
    return HW_SUCCESS;
}

HW_S32 tfcard_unregister_event_callback(TFCARD_INFO_S *pstInfo) {
    if (!pstInfo) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    common_lock(&pstInfo->stLock);
    pstInfo->pfnEventCallback = NULL;
    pstInfo->pCallbackContext = NULL;
    common_unlock(&pstInfo->stLock);
    
    return HW_SUCCESS;
}

// SD卡状态监控线程
static void* tfcard_monitor_thread(void* pArg) {
    TFCARD_INFO_S *pstInfo = (TFCARD_INFO_S*)pArg;
    if (!pstInfo) {
        return NULL;
    }
    
    prctl(PR_SET_NAME, "tfcard_monitor", 0, 0, 0);
    
    // 创建netlink socket监听uevent
    struct sockaddr_nl client;
    HW_S32 sockfd = socket(AF_NETLINK, SOCK_RAW, NETLINK_KOBJECT_UEVENT);
    if (sockfd < 0) {
        printf("Failed to create netlink socket: %s\n", strerror(errno));
        return NULL;
    }
    
    memset(&client, 0, sizeof(client));
    client.nl_family = AF_NETLINK;
    client.nl_pid = getpid();
    client.nl_groups = 1;  // 接收广播消息
    
    HW_S32 buffer_size = UEVENT_BUFFER_SIZE;
    setsockopt(sockfd, SOL_SOCKET, SO_RCVBUF, &buffer_size, sizeof(buffer_size));
    
    if (bind(sockfd, (struct sockaddr*)&client, sizeof(client)) < 0) {
        printf("Failed to bind netlink socket: %s\n", strerror(errno));
        close(sockfd);
        return NULL;
    }
    
    while (!pstInfo->bStopMonitor) {
        fd_set readfds;
        struct timeval tv;
        HW_S8 buf[UEVENT_BUFFER_SIZE] = {0};
        
        FD_ZERO(&readfds);
        FD_SET(sockfd, &readfds);
        tv.tv_sec = 0;
        tv.tv_usec = MONITOR_SELECT_TIMEOUT_MS * 1000;
        
        HW_S32 ret = select(sockfd + 1, &readfds, NULL, NULL, &tv);
        
        if (ret == 0) {
            // 超时，检查设备状态
            common_lock(&pstInfo->stLock);
            if (!tfcard_is_device_exist(pstInfo->stConfig.s8DevicePath)) {
                pstInfo->bSdInsert = HW_FALSE;
                pstInfo->bSdBroken = HW_FALSE;
                if (pstInfo->bCardMounted) {
                    umount2(pstInfo->stConfig.s8MountPath, MNT_DETACH);
                    pstInfo->bCardMounted = HW_FALSE;
                    pstInfo->eStatus = TFCARD_STATUS_UNINSERT;
                }
            }
            common_unlock(&pstInfo->stLock);
            continue;
        }
        
        if (ret < 0) {
            if (errno == EINTR) continue;
            printf("select error: %s\n", strerror(errno));
            break;
        }
        
        if (!FD_ISSET(sockfd, &readfds)) {
            continue;
        }
        
        // 接收uevent消息
        ssize_t rcvlen = recv(sockfd, buf, sizeof(buf) - 1, 0);
        if (rcvlen <= 0) {
            continue;
        }
        
        buf[rcvlen] = '\0';
        printf("UEVENT: %s\n", buf);
        
        common_lock(&pstInfo->stLock);
        TFCARD_STATUS_E eOldStatus = pstInfo->eStatus;
        if (strstr(buf, "add") && strstr(buf, SD_DEV_NAME_P)) {
            // SD卡插入
            pstInfo->bSdInsert = HW_TRUE;
            pstInfo->u32RemountCount = 0;
            
            if (!tfcard_is_fat32(pstInfo->stConfig.s8DevicePath)) {
                pstInfo->bSdBroken = HW_TRUE;
                pstInfo->eStatus = TFCARD_STATUS_BROKEN;
                printf("Unsupported filesystem format\n");
            } else if (tfcard_mount_internal(pstInfo) == HW_SUCCESS) {
                pstInfo->bCardMounted = HW_TRUE;
                pstInfo->bSdBroken = HW_FALSE;
                pstInfo->eStatus = TFCARD_STATUS_MOUNTED;
                printf("SD card mounted successfully\n");
                // 插入回调
                if (pstInfo->pfnEventCallback && eOldStatus != pstInfo->eStatus) {
                pstInfo->pfnEventCallback(eOldStatus, pstInfo->eStatus, pstInfo->pCallbackContext);
            }
            } else {
                pstInfo->bCardMounted = HW_FALSE;
                pstInfo->eStatus = TFCARD_STATUS_UNMOUNT;
                printf("SD card mount failed\n");
            }
        } else if (strstr(buf, "remove") && strstr(buf, SD_DEV_NAME_P)) {
            // SD卡移除
            TFCARD_STATUS_E eOldStatus = pstInfo->eStatus;
            if (pstInfo->bCardMounted) {
                umount2(pstInfo->stConfig.s8MountPath, MNT_DETACH);
            }
            pstInfo->bSdInsert = HW_FALSE;
            pstInfo->bCardMounted = HW_FALSE;
            pstInfo->bSdBroken = HW_FALSE;
            pstInfo->u32RemountCount = 0;
            pstInfo->eStatus = TFCARD_STATUS_UNINSERT;
            printf("SD card removed\n");
            // SD卡移除回调
            if (pstInfo->pfnEventCallback && eOldStatus != pstInfo->eStatus) {
                pstInfo->pfnEventCallback(eOldStatus, pstInfo->eStatus, pstInfo->pCallbackContext);
            }
        }
        
        common_unlock(&pstInfo->stLock);
    }
    
    close(sockfd);
    return NULL;
}

// 自检函数
static HW_S32 tfcard_self_check(TFCARD_INFO_S *pstInfo) {
    if (!pstInfo) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    pstInfo->bSdInsert = tfcard_is_device_exist(pstInfo->stConfig.s8DevicePath);
    
    if (pstInfo->bSdInsert) {
        pstInfo->bSdBroken = !tfcard_is_fat32(pstInfo->stConfig.s8DevicePath);
        
        if (!pstInfo->bSdBroken) {
            if (tfcard_mount_internal(pstInfo) == HW_SUCCESS) {
                pstInfo->bCardMounted = HW_TRUE;
                pstInfo->eStatus = TFCARD_STATUS_MOUNTED;
            } else {
                pstInfo->bCardMounted = HW_FALSE;
                pstInfo->eStatus = TFCARD_STATUS_UNMOUNT;
            }
        } else {
            pstInfo->eStatus = TFCARD_STATUS_BROKEN;
        }
    } else {
        pstInfo->eStatus = TFCARD_STATUS_UNINSERT;
    }
    
    return HW_SUCCESS;
}

// 公共接口实现
HW_S32 tfcard_init(TFCARD_INFO_S *pstInfo, const TFCARD_CONFIG_S *pstConfig) {
    if (!pstInfo) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    printf("Initializing SD card module\n");
    memset(pstInfo, 0, sizeof(TFCARD_INFO_S));
    
    // 初始化配置
    if (pstConfig) {
        memcpy(&pstInfo->stConfig, pstConfig, sizeof(TFCARD_CONFIG_S));
    } else {
        tfcard_get_default_config(&pstInfo->stConfig);
    }
    
    // 初始化锁
    if (common_lock_init(&pstInfo->stLock) != HW_SUCCESS) {
        printf("Failed to initialize lock\n");
        return HW_FAILURE;
    }
    
    pstInfo->eStatus = TFCARD_STATUS_UNKNOW;
    
    // 执行自检
    tfcard_self_check(pstInfo);
    
    // 启动监控线程
    pstInfo->bStopMonitor = HW_FALSE;
    if (pthread_create(&pstInfo->tidMonitor, NULL, tfcard_monitor_thread, pstInfo) != 0) {
        printf("Failed to create monitor thread\n");
        common_lock_destroy(&pstInfo->stLock);
        return HW_FAILURE;
    }
    
    printf("SD card module initialized, status: %d\n", pstInfo->eStatus);
    return HW_SUCCESS;
}

HW_S32 tfcard_deinit(TFCARD_INFO_S *pstInfo) {
    if (!pstInfo) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    printf("Deinitializing SD card module\n");
    
    // common_lock(&pstInfo->stLock);
    
    // 停止监控线程
    pstInfo->bStopMonitor = HW_TRUE;
    if (pstInfo->tidMonitor != 0) {
        pthread_join(pstInfo->tidMonitor, NULL);
        pstInfo->tidMonitor = 0;
    }
    
    // 卸载SD卡
    if (pstInfo->bCardMounted) {
        umount2(pstInfo->stConfig.s8MountPath, MNT_DETACH);
        pstInfo->bCardMounted = HW_FALSE;
    }
    
    // common_unlock(&pstInfo->stLock);
    common_lock_destroy(&pstInfo->stLock);
    
    printf("SD card module deinitialized\n");
    return HW_SUCCESS;
}

HW_S32 tfcard_check_status(TFCARD_INFO_S *pstInfo) {
    if (!pstInfo) {
        return TFCARD_STATUS_UNKNOW;
    }
    
    common_lock(&pstInfo->stLock);
    TFCARD_STATUS_E eStatus = pstInfo->eStatus;
    common_unlock(&pstInfo->stLock);
    
    return eStatus;
}

HW_S32 tfcard_mount(TFCARD_INFO_S *pstInfo) {
    if (!pstInfo) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    common_lock(&pstInfo->stLock);
    HW_S32 ret = tfcard_mount_internal(pstInfo);
    if (ret == HW_SUCCESS) {
        pstInfo->bCardMounted = HW_TRUE;
        pstInfo->eStatus = TFCARD_STATUS_MOUNTED;
    }
    common_unlock(&pstInfo->stLock);
    
    return ret;
}

HW_S32 tfcard_umount(TFCARD_INFO_S *pstInfo) {
    if (!pstInfo) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    common_lock(&pstInfo->stLock);
    HW_S32 ret = umount2(pstInfo->stConfig.s8MountPath, MNT_DETACH);
    if (ret == 0) {
        pstInfo->bCardMounted = HW_FALSE;
        pstInfo->eStatus = TFCARD_STATUS_UNMOUNT;
    }
    common_unlock(&pstInfo->stLock);
    
    return ret;
}

HW_S32 tfcard_get_space(TFCARD_INFO_S *pstInfo) {
    if (!pstInfo) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    common_lock(&pstInfo->stLock);
    HW_S32 ret = tfcard_capacity_get(pstInfo);
    common_unlock(&pstInfo->stLock);
    
    return ret;
}

HW_S32 tfcard_check_format(TFCARD_INFO_S *pstInfo) {
    if (!pstInfo) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    common_lock(&pstInfo->stLock);
    HW_BOOL bIsFat32 = tfcard_is_fat32(pstInfo->stConfig.s8DevicePath);
    common_unlock(&pstInfo->stLock);
    
    return bIsFat32 ? HW_SUCCESS : HW_FAILURE;
}

HW_S32 tfcard_is_available(TFCARD_INFO_S *pstInfo) {
    if (!pstInfo) {
        return HW_FALSE;
    }
    
    common_lock(&pstInfo->stLock);
    HW_BOOL bAvailable = (pstInfo->bCardMounted && !pstInfo->bSdBroken);
    common_unlock(&pstInfo->stLock);
    
    return bAvailable ? HW_TRUE : HW_FALSE;
}

HW_S32 tfcard_get_free_capacity(TFCARD_INFO_S *pstInfo, HW_U32 *pu32FreeSizeMB) {
    if (!pstInfo || !pu32FreeSizeMB) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    if (tfcard_check_status(pstInfo) != TFCARD_STATUS_MOUNTED) {
        *pu32FreeSizeMB = 0;
        return HW_FAILURE;
    }
    
    common_lock(&pstInfo->stLock);
    HW_S32 ret = tfcard_capacity_get(pstInfo);
    if (ret == HW_SUCCESS) {
        *pu32FreeSizeMB = (HW_U32)(pstInfo->stCapacity.u64FreeSize >> 20); // 转换为MB
    } else {
        *pu32FreeSizeMB = 0;
    }
    common_unlock(&pstInfo->stLock);
    
    return ret;
}

HW_S32 tfcard_get_capacity_info(TFCARD_INFO_S *pstInfo, HW_U32 *pu32TotalSizeMB, HW_U32 *pu32FreeSizeMB) {
    if (!pstInfo || !pu32TotalSizeMB || !pu32FreeSizeMB) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    if (tfcard_check_status(pstInfo) != TFCARD_STATUS_MOUNTED) {
        *pu32TotalSizeMB = 0;
        *pu32FreeSizeMB = 0;
        return HW_FAILURE;
    }
    
    common_lock(&pstInfo->stLock);
    HW_S32 ret = tfcard_capacity_get(pstInfo);
    if (ret == HW_SUCCESS) {
        *pu32TotalSizeMB = (HW_U32)(pstInfo->stCapacity.u64TotalSize >> 20);
        *pu32FreeSizeMB = (HW_U32)(pstInfo->stCapacity.u64FreeSize >> 20);
    } else {
        *pu32TotalSizeMB = 0;
        *pu32FreeSizeMB = 0;
    }
    common_unlock(&pstInfo->stLock);
    
    return ret;
}