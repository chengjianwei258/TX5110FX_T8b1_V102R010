#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <pthread.h>
#include "record.h"
#include "common.h"
#include "tfcard.h"
#include "s_file.h"
#include "ringBuffer.h"
#include <sys/prctl.h>
// 全局录制管理器
static RecordManager g_stRecordManager = {0};

// 默认配置
#define DEFAULT_RINGBUFFER_SIZE    (1 * 1024 * 1024)  // 2MB
#define DEFAULT_MAX_FRAME_COUNT    100                // 最大100
#define DEFAULT_SD_MOUNT_PATH      "/media/mmcblk0p1"

// 内部函数声明
static HW_S32 record_manager_init(const RecordConfig *pstConfig);
static HW_S32 record_manager_deinit(void);
static HW_S32 record_manager_start(void);
static HW_S32 record_manager_stop(void);
static void* record_channel_thread(void *pArg);
static HW_S32 record_check_sd_card(void);
static HW_S32 record_wait_for_key_frame(RecordChannel *pstChannel);

// 获取默认配置
static HW_S32 record_get_default_config(RecordConfig *pstConfig, HW_U32 u32ChnCount, MediaType eMediaType) {
    if (!pstConfig) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    memset(pstConfig, 0, sizeof(RecordConfig));
    pstConfig->u32ChnCount = u32ChnCount;
    pstConfig->eMediaType = eMediaType;
    strncpy(pstConfig->s8MountPath, DEFAULT_SD_MOUNT_PATH, sizeof(pstConfig->s8MountPath) - 1);
    pstConfig->u32RingBufferSize = DEFAULT_RINGBUFFER_SIZE;
    pstConfig->u32MaxFrameCount = DEFAULT_MAX_FRAME_COUNT;
    
    return HW_SUCCESS;
}
// SD卡事件处理函数
static void record_handle_sd_card_event(TFCARD_STATUS_E eOldStatus, TFCARD_STATUS_E eNewStatus, void* pContext) {
    RecordManager *pstManager = (RecordManager *)pContext;
    if (!pstManager) {
        return;
    }
    
    printf("SD card status changed: %d -> %d\n", eOldStatus, eNewStatus);
    
    common_lock(&pstManager->stLock);
    
    switch (eNewStatus) {
        case TFCARD_STATUS_MOUNTED:
            pstManager->bSdCardAvailable = HW_TRUE;
            pstManager->bWaitingSdRecovery = HW_FALSE;
            printf("SD card mounted, recording can continue\n");
            break;
            
        case TFCARD_STATUS_UNINSERT:
        case TFCARD_STATUS_UNMOUNT:
        case TFCARD_STATUS_BROKEN:
            pstManager->bSdCardAvailable = HW_FALSE;
            pstManager->bWaitingSdRecovery = HW_TRUE;
            printf("SD card unavailable, stopping file operations\n");
            
            // 关闭所有文件
            for (HW_U32 i = 0; i < pstManager->u32ChnCount; i++) {
                FileManager *pstFileManager = &pstManager->stFileGroup.pstManagers[i];
                file_manager_close_current_file(pstFileManager);
            }
            
            // 重置所有环形缓冲区（清空缓存数据）
            for (HW_U32 i = 0; i < pstManager->u32ChnCount; i++) {
                RingBuffer *pstBuffer = ringbuffer_group_get_buffer(&pstManager->stBufferGroup, i);
                if (pstBuffer) {
                    ringbuffer_reset(pstBuffer);
                }
            }
            break;
            
        default:
            break;
    }
    
    common_unlock(&pstManager->stLock);
}

// 录制管理器初始化
static HW_S32 record_manager_init(const RecordConfig *pstConfig) {
    if (!pstConfig || pstConfig->u32ChnCount == 0) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    printf("Initializing record manager with %u channels, media type: %s\n",
           pstConfig->u32ChnCount, 
           pstConfig->eMediaType == MEDIA_TYPE_H264 ? "H.264" : "H.265");
    
    // 检查是否已初始化
    if (g_stRecordManager.bInitialized) {
        printf("Record manager already initialized\n");
        return HW_SUCCESS;
    }
    
    memset(&g_stRecordManager, 0, sizeof(RecordManager));
    
    // 初始化锁
    if (common_lock_init(&g_stRecordManager.stLock) != HW_SUCCESS) {
        printf("Failed to initialize record manager lock\n");
        return HW_FAILURE;
    }
    
    // 保存配置
    memcpy(&g_stRecordManager.stConfig, pstConfig, sizeof(RecordConfig));
    g_stRecordManager.u32ChnCount = pstConfig->u32ChnCount;
    g_stRecordManager.eStatus = RECORD_STATUS_INIT;
    
    // 初始化SD卡
    TFCARD_CONFIG_S stTfCardConfig;
    tfcard_get_default_config(&stTfCardConfig);
    snprintf(stTfCardConfig.s8MountPath, sizeof(stTfCardConfig.s8MountPath), "%s", pstConfig->s8MountPath);
    
    if (tfcard_init(&g_stRecordManager.stTfCard, &stTfCardConfig) != HW_SUCCESS) {
        printf("Failed to initialize SD card\n");
        common_lock_destroy(&g_stRecordManager.stLock);
        return HW_FAILURE;
    }

    // 注册SD卡事件回调
    if (tfcard_register_event_callback(&g_stRecordManager.stTfCard, 
                                      record_handle_sd_card_event, 
                                      &g_stRecordManager) != HW_SUCCESS) {
        printf("Failed to register SD card event callback\n");
        tfcard_deinit(&g_stRecordManager.stTfCard);
        common_lock_destroy(&g_stRecordManager.stLock);
        return HW_FAILURE;
    }
    
    // 等待SD卡就绪（最多等待5秒）
    printf("Waiting for SD card to be ready...\n");
    for (int i = 0; i < 50; i++) {
        if (tfcard_is_available(&g_stRecordManager.stTfCard)) {
            break;
        }
        usleep(100*1000); // 100ms
        if (i == 49) {
            printf("SD card not available after 5 seconds\n");
        }
    }

    // 初始化SD卡状态
    g_stRecordManager.bSdCardAvailable = tfcard_is_available(&g_stRecordManager.stTfCard);
    g_stRecordManager.bWaitingSdRecovery = !g_stRecordManager.bSdCardAvailable;
    
    // 初始化文件管理器组
    if (file_manager_group_init(&g_stRecordManager.stFileGroup, pstConfig->u32ChnCount,
                               pstConfig->s8MountPath, pstConfig->eMediaType) != HW_SUCCESS) {
        printf("Failed to initialize file manager group\n");
        tfcard_deinit(&g_stRecordManager.stTfCard);
        common_lock_destroy(&g_stRecordManager.stLock);
        return HW_FAILURE;
    }
    
    // 初始化环形缓存区组
    if (ringbuffer_group_init(&g_stRecordManager.stBufferGroup, pstConfig->u32ChnCount,
                             pstConfig->u32RingBufferSize, pstConfig->u32MaxFrameCount) != HW_SUCCESS) {
        printf("Failed to initialize ring buffer group\n");
        file_manager_group_deinit(&g_stRecordManager.stFileGroup);
        tfcard_deinit(&g_stRecordManager.stTfCard);
        common_lock_destroy(&g_stRecordManager.stLock);
        return HW_FAILURE;
    }
    
    // 分配录制通道
    g_stRecordManager.pstChannels = (RecordChannel*)common_malloc(sizeof(RecordChannel) * pstConfig->u32ChnCount);
    if (!g_stRecordManager.pstChannels) {
        printf("Failed to allocate memory for record channels\n");
        ringbuffer_group_deinit(&g_stRecordManager.stBufferGroup);
        file_manager_group_deinit(&g_stRecordManager.stFileGroup);
        tfcard_deinit(&g_stRecordManager.stTfCard);
        common_lock_destroy(&g_stRecordManager.stLock);
        return COMMON_ERR_MEMORY;
    }
    
    // 初始化每个录制通道
    for (HW_U32 i = 0; i < pstConfig->u32ChnCount; i++) {
        RecordChannel *pstChannel = &g_stRecordManager.pstChannels[i];
        memset(pstChannel, 0, sizeof(RecordChannel));
        
        pstChannel->u32ChnId = i;
        pstChannel->pstRingBuffer = ringbuffer_group_get_buffer(&g_stRecordManager.stBufferGroup, i);
        pstChannel->pstFileManager = &g_stRecordManager.stFileGroup.pstManagers[i];
        pstChannel->bRunning = HW_FALSE;
        pstChannel->bWaitingKeyFrame = HW_TRUE; // 初始状态等待关键帧
        pstChannel->u64TotalFrames = 0;
        pstChannel->u64WrittenFrames = 0;
    }
    
    g_stRecordManager.bInitialized = HW_TRUE;
    printf("Record manager initialized successfully\n");
    
    return HW_SUCCESS;
}

// 录制管理器销毁
static HW_S32 record_manager_deinit(void) {
    if (!g_stRecordManager.bInitialized) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    printf("Deinitializing record manager\n");
    
    common_lock(&g_stRecordManager.stLock);
    
    // 取消SD卡事件回调注册
    tfcard_unregister_event_callback(&g_stRecordManager.stTfCard);

    // 确保已停止
    record_manager_stop();
    
    // 释放录制通道
    if (g_stRecordManager.pstChannels) {
        common_free(g_stRecordManager.pstChannels);
        g_stRecordManager.pstChannels = NULL;
    }
    
    // 销毁环形缓存区组
    ringbuffer_group_deinit(&g_stRecordManager.stBufferGroup);
    
    // 销毁文件管理器组
    file_manager_group_deinit(&g_stRecordManager.stFileGroup);
    
    // 销毁SD卡
    tfcard_deinit(&g_stRecordManager.stTfCard);
    
    g_stRecordManager.u32ChnCount = 0;
    g_stRecordManager.eStatus = RECORD_STATUS_UNINIT;
    g_stRecordManager.bInitialized = HW_FALSE;
    
    common_unlock(&g_stRecordManager.stLock);
    common_lock_destroy(&g_stRecordManager.stLock);
    
    printf("Record manager deinitialized\n");
    return HW_SUCCESS;
}

// 录制管理器启动
static HW_S32 record_manager_start(void) {
    if (!g_stRecordManager.bInitialized) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    printf("Starting record manager\n");
    
    common_lock(&g_stRecordManager.stLock);
    
    if (g_stRecordManager.eStatus == RECORD_STATUS_RUNNING) {
        printf("Record manager is already running\n");
        common_unlock(&g_stRecordManager.stLock);
        return HW_SUCCESS;
    }
    
    // 检查SD卡状态
    if (!tfcard_is_available(&g_stRecordManager.stTfCard)) {
        printf("SD card is not available, cannot start recording\n");
        common_unlock(&g_stRecordManager.stLock);
        return HW_FAILURE;
    }
    
    // 启动文件管理器组
    if (file_manager_group_start(&g_stRecordManager.stFileGroup) != HW_SUCCESS) {
        printf("Failed to start file manager group\n");
        common_unlock(&g_stRecordManager.stLock);
        return HW_FAILURE;
    }
    
    // 启动每个通道的录制线程
    for (HW_U32 i = 0; i < g_stRecordManager.u32ChnCount; i++) {
        RecordChannel *pstChannel = &g_stRecordManager.pstChannels[i];
        
        pstChannel->bRunning = HW_TRUE;
        pstChannel->bWaitingKeyFrame = HW_TRUE; // 重新开始等待关键帧
        
        if (pthread_create(&pstChannel->tidRecord, NULL, record_channel_thread, pstChannel) != 0) {
            printf("Failed to create record thread for channel %u\n", i);
            pstChannel->bRunning = HW_FALSE;
            
            // 停止已启动的线程
            for (HW_U32 j = 0; j < i; j++) {
                g_stRecordManager.pstChannels[j].bRunning = HW_FALSE;
                pthread_join(g_stRecordManager.pstChannels[j].tidRecord, NULL);
            }
            
            file_manager_group_stop(&g_stRecordManager.stFileGroup);
            common_unlock(&g_stRecordManager.stLock);
            return HW_FAILURE;
        }
        
        printf("Record thread started for channel %u\n", i);
    }
    
    g_stRecordManager.eStatus = RECORD_STATUS_RUNNING;
    
    common_unlock(&g_stRecordManager.stLock);
    
    printf("Record manager started successfully\n");
    return HW_SUCCESS;
}

// 录制管理器停止
static HW_S32 record_manager_stop(void) {
    if (!g_stRecordManager.bInitialized) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    printf("Stopping record manager\n");
    
    common_lock(&g_stRecordManager.stLock);
    
    if (g_stRecordManager.eStatus != RECORD_STATUS_RUNNING) {
        printf("Record manager is not running\n");
        common_unlock(&g_stRecordManager.stLock);
        return HW_SUCCESS;
    }
    
    // 停止所有录制线程
    for (HW_U32 i = 0; i < g_stRecordManager.u32ChnCount; i++) {
        RecordChannel *pstChannel = &g_stRecordManager.pstChannels[i];
        
        if (pstChannel->bRunning) {
            pstChannel->bRunning = HW_FALSE;
            if (pstChannel->tidRecord != 0) {
                pthread_join(pstChannel->tidRecord, NULL);
                pstChannel->tidRecord = 0;
                printf("Record thread stopped for channel %u\n", i);
            }
        }
    }
    
    // 停止文件管理器组
    file_manager_group_stop(&g_stRecordManager.stFileGroup);
    
    g_stRecordManager.eStatus = RECORD_STATUS_STOPPED;
    
    common_unlock(&g_stRecordManager.stLock);
    
    printf("Record manager stopped\n");
    return HW_SUCCESS;
}

// 录制通道线程函数
static void* record_channel_thread(void *pArg) {
    RecordChannel *pstChannel = (RecordChannel *)pArg;
    if (!pstChannel) {
        return NULL;
    }
    
    HW_S8 s8ThreadName[32];
    snprintf(s8ThreadName, sizeof(s8ThreadName), "record_chn_%u", pstChannel->u32ChnId);
    prctl(PR_SET_NAME, (unsigned long)s8ThreadName, 0, 0, 0);
    
    printf("Record thread started for channel %u\n", pstChannel->u32ChnId);
    
    HW_U8 *pFrameData = NULL;
    HW_U32 u32MaxFrameSize = 100 * 1024; // 100kb，假设最大帧大小
    
    // 分配帧数据缓冲区
    pFrameData = (HW_U8*)common_malloc(u32MaxFrameSize);
    if (!pFrameData) {
        printf("Failed to allocate frame buffer for channel %u\n", pstChannel->u32ChnId);
        return NULL;
    }
    
    while (pstChannel->bRunning) {
        // 检查SD卡状态
        if (!tfcard_is_available(&g_stRecordManager.stTfCard)) {
            // SD卡不可用，等待恢复
            if (g_stRecordManager.bWaitingSdRecovery) {
                printf("SD card not available, waiting for recovery...\n");
                sleep(1);
                continue;
            }
        }
        
        HW_U32 u32DataLen = u32MaxFrameSize;
        FrameHeader stFrameHeader;
        
        // 从环形缓存区获取帧
        HW_S32 ret = ringbuffer_pop_frame(pstChannel->pstRingBuffer, pFrameData, &u32DataLen, &stFrameHeader);
        if (ret != HW_SUCCESS) {
            // 如果没有数据，短暂休眠后继续
            usleep(10000); // 10ms
            continue;
        }
        
        pstChannel->u64TotalFrames++;
        
        // 检查是否需要等待关键帧
        if (pstChannel->bWaitingKeyFrame) {
            if (stFrameHeader.bKeyFrame) {
                pstChannel->bWaitingKeyFrame = HW_FALSE;
                printf("Key frame received, start recording for channel %u\n", pstChannel->u32ChnId);
            } else {
                // 不是关键帧，跳过
                printf("Skipping non-key frame while waiting for key frame, channel %u\n", pstChannel->u32ChnId);
                continue;
            }
        }
        
        // 写入文件
        ret = file_manager_write_frame(pstChannel->pstFileManager, pFrameData, u32DataLen, stFrameHeader.bKeyFrame);
        if (ret == HW_SUCCESS) {
            // pstChannel->u64WrittenFrames++;
            
            // // 定期打印统计信息（每100帧）
            // if (pstChannel->u64WrittenFrames % 100 == 0) {
            //     printf("Channel %u: total frames %llu, written frames %llu\n",
            //            pstChannel->u32ChnId, pstChannel->u64TotalFrames, pstChannel->u64WrittenFrames);
            // }
        } else {
            printf("Failed to write frame to file for channel %u\n", pstChannel->u32ChnId);
            
            // 如果写入失败，可能文件需要切换，重新等待关键帧
            if (ret == HW_FAILURE) {
                pstChannel->bWaitingKeyFrame = HW_TRUE;
            }
        }
    }
    
    // 释放帧数据缓冲区
    if (pFrameData) {
        common_free(pFrameData);
    }
    
    printf("Record thread exited for channel %u\n", pstChannel->u32ChnId);
    return NULL;
}

// 检查SD卡状态
static HW_S32 record_check_sd_card(void) {
    if (!g_stRecordManager.bInitialized) {
        return HW_FALSE;
    }
    
    return tfcard_is_available(&g_stRecordManager.stTfCard);
}

// 等待关键帧
__attribute__((unused)) static HW_S32 record_wait_for_key_frame(RecordChannel *pstChannel) {
    if (!pstChannel) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    pstChannel->bWaitingKeyFrame = HW_TRUE;
    printf("Waiting for key frame for channel %u\n", pstChannel->u32ChnId);
    
    return HW_SUCCESS;
}

// ========== 外部接口函数 ==========

// 初始化录制系统
HW_S32 record_init(HW_U32 u32ChnCount, MediaType eMediaType) {
    printf("Initializing record system with %u channels, media type: %s\n",
           u32ChnCount, eMediaType == MEDIA_TYPE_H264 ? "H.264" : "H.265");
    
    if (u32ChnCount == 0) {
        printf("Invalid channel count: %u\n", u32ChnCount);
        return COMMON_ERR_INVALID_PARAM;
    }
    
    RecordConfig stConfig;
    record_get_default_config(&stConfig, u32ChnCount, eMediaType);
    
    return record_manager_init(&stConfig);
}

// 开始录制
HW_S32 record_start(void) {
    return record_manager_start();
}

// 停止录制
HW_S32 record_stop(void) {
    return record_manager_stop();
}

// 销毁录制系统
HW_S32 record_destroy(void) {
    return record_manager_deinit();
}

// 推送视频数据
HW_S32 record_push_video_data(HW_U32 u32Chn, const HW_U8 *pData, HW_U32 u32DataLen, HW_BOOL bKeyFrame) {
    if (!g_stRecordManager.bInitialized) {
        printf("Record manager not initialized\n");
        return COMMON_ERR_INVALID_PARAM;
    }
    
    if (u32Chn >= g_stRecordManager.u32ChnCount) {
        // printf("Invalid channel ID: %u, max channel: %u\n", u32Chn, g_stRecordManager.u32ChnCount - 1);
        return COMMON_ERR_INVALID_PARAM;
    }
    
    if (!pData || u32DataLen == 0) {
        printf("Invalid data parameters\n");
        return COMMON_ERR_INVALID_PARAM;
    }

    // 检查SD卡状态
    if (!g_stRecordManager.bSdCardAvailable) {
        // SD卡不可用，直接返回成功但不推送数据
        printf("SD card not available, dropping frame for channel %u\n", u32Chn);
        sleep(1);
        return HW_SUCCESS;
    }
    
    // 获取对应的环形缓存区
    RingBuffer *pstBuffer = ringbuffer_group_get_buffer(&g_stRecordManager.stBufferGroup, u32Chn);
    if (!pstBuffer) {
        printf("Failed to get ring buffer for channel %u\n", u32Chn);
        return HW_FAILURE;
    }
    // 推送数据到环形缓存区
    HW_S32 ret = ringbuffer_push_frame(pstBuffer, pData, u32DataLen, bKeyFrame);
    if (ret != HW_SUCCESS) {
        printf("Failed to push frame to ring buffer for channel %u\n", u32Chn);
        return ret;
    }
    
    return HW_SUCCESS;
}

// 获取录制状态
HW_S32 record_get_status(void) {
    if (!g_stRecordManager.bInitialized) {
        return RECORD_STATUS_UNINIT;
    }
    
    return g_stRecordManager.eStatus;
}

// 获取通道信息
HW_S32 record_get_channel_info(HW_U32 u32Chn, HW_U64 *pu64TotalFrames, HW_U64 *pu64WrittenFrames) {
    if (!g_stRecordManager.bInitialized || u32Chn >= g_stRecordManager.u32ChnCount) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    common_lock(&g_stRecordManager.stLock);
    
    RecordChannel *pstChannel = &g_stRecordManager.pstChannels[u32Chn];
    
    if (pu64TotalFrames) {
        *pu64TotalFrames = pstChannel->u64TotalFrames;
    }
    
    if (pu64WrittenFrames) {
        *pu64WrittenFrames = pstChannel->u64WrittenFrames;
    }
    
    common_unlock(&g_stRecordManager.stLock);
    
    return HW_SUCCESS;
}

// 检查SD卡是否可用
HW_S32 record_is_sd_available(void) {
    return record_check_sd_card();
}