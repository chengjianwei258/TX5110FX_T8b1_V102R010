#ifndef __RECORD_H__
#define __RECORD_H__

#include "common.h"
#include "tfcard.h"
#include "s_file.h"
#include "ringBuffer.h"

// 录制状态定义
typedef enum {
    RECORD_STATUS_UNINIT = 0,   // 未初始化
    RECORD_STATUS_INIT,         // 已初始化
    RECORD_STATUS_RUNNING,      // 运行中
    RECORD_STATUS_STOPPED,      // 已停止
    RECORD_STATUS_ERROR         // 错误状态
} RecordStatus;

// 录制配置
typedef struct {
    HW_U32 u32ChnCount;         // 通道数量
    MediaType eMediaType;       // 媒体类型
    HW_S8 s8MountPath[64];      // 挂载路径
    HW_U32 u32RingBufferSize;   // 环形缓存区大小
    HW_U32 u32MaxFrameCount;    // 最大帧数
} RecordConfig;

// 录制通道上下文
typedef struct {
    HW_U32 u32ChnId;            // 通道ID
    RingBuffer *pstRingBuffer;  // 环形缓存区
    FileManager *pstFileManager; // 文件管理器
    pthread_t tidRecord;        // 录制线程ID
    HW_BOOL bRunning;           // 运行标志
    HW_BOOL bWaitingKeyFrame;   // 等待关键帧标志
    HW_U64 u64TotalFrames;      // 总帧数
    HW_U64 u64WrittenFrames;    // 已写入帧数
} RecordChannel;

// 录制管理器
typedef struct {
    RecordStatus eStatus;        // 录制状态
    RecordConfig stConfig;       // 录制配置
    TFCARD_INFO_S stTfCard;      // SD卡信息
    FileManagerGroup stFileGroup; // 文件管理器组
    RingBufferGroup stBufferGroup; // 缓存区组
    RecordChannel *pstChannels;  // 录制通道数组
    HW_U32 u32ChnCount;         // 通道数量
    
    COMMON_LOCK_S stLock;       // 锁
    HW_BOOL bInitialized;       // 是否已初始化

    //SD卡相关状态
    HW_BOOL bSdCardAvailable;      // SD卡是否可用
    HW_BOOL bWaitingSdRecovery;    // 是否等待SD卡恢复

} RecordManager;

// 外部接口函数
HW_S32 record_init(HW_U32 u32ChnCount, MediaType eMediaType);
HW_S32 record_start(void);
HW_S32 record_stop(void);
HW_S32 record_destroy(void);
HW_S32 record_push_video_data(HW_U32 u32Chn, const HW_U8 *pData, HW_U32 u32DataLen, HW_BOOL bKeyFrame);

// 状态查询函数
HW_S32 record_get_status(void);
HW_S32 record_get_channel_info(HW_U32 u32Chn, HW_U64 *pu64TotalFrames, HW_U64 *pu64WrittenFrames);
HW_S32 record_is_sd_available(void);

// SD卡事件处理函数
// static void record_handle_sd_card_event(TFCARD_STATUS_E eOldStatus, TFCARD_STATUS_E eNewStatus, void* pContext);

#endif
