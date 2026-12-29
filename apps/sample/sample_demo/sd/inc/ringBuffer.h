#ifndef __RINGBUFFER_H__
#define __RINGBUFFER_H__

#include "common.h"

// 帧头信息
typedef struct {
    HW_U32 u32FrameSeq;         // 帧序列号
    HW_BOOL bKeyFrame;          // 是否为关键帧
    HW_U32 u32DataLen;          // 数据长度
    HW_U64 u64Timestamp;        // 时间戳(微秒)
    HW_U32 u32Reserved[4];      // 保留字段
} FrameHeader;

// 节点索引信息（存储在索引表中）
typedef struct {
    HW_U32 u32Offset;           // 数据在缓冲区中的偏移
    HW_U32 u32Size;             // 节点总大小（帧头+数据）
    FrameHeader stHeader;       // 帧头信息
} NodeIndex;

// 环形缓存区
typedef struct {
    HW_U8 *pBuffer;             // 数据缓冲区内存指针
    NodeIndex *pIndexTable;     // 索引表指针
    HW_U32 u32BufferSize;       // 数据缓冲区总大小
    HW_U32 u32IndexTableSize;   // 索引表大小（最大帧数）
    HW_U32 u32FrameCount;       // 当前帧数量
    
    // 读写指针
    HW_U32 u32ReadIndex;        // 读索引（逻辑索引）
    HW_U32 u32WriteIndex;       // 写索引（逻辑索引）
    HW_U32 u32FrameSeq;         // 帧序列号计数器
    
    // 缓冲区管理
    HW_U32 u32DataStart;        // 数据缓冲区起始偏移（用于循环）
    HW_U32 u32FreeSpaceStart;   // 空闲空间起始偏移
    
    // 统计信息
    HW_U64 u64TotalPushFrames;  // 总推送帧数
    HW_U64 u64TotalPopFrames;   // 总弹出帧数
    HW_U64 u64DropFrames;       // 丢弃帧数
    
    // 同步控制
    COMMON_LOCK_S stLock;       // 锁
    pthread_cond_t stCondNotEmpty; // 非空条件变量
    pthread_cond_t stCondNotFull;  // 非满条件变量
    
    HW_BOOL bInitialized;       // 是否已初始化
} RingBuffer;

// 环形缓存区组（管理多个缓存区）
typedef struct {
    RingBuffer *pstBuffers;     // 缓存区数组
    HW_U32 u32BufferCount;      // 缓存区数量
    HW_BOOL bInitialized;       // 是否已初始化
} RingBufferGroup;

// 函数声明

// 环形缓存区组操作
HW_S32 ringbuffer_group_init(RingBufferGroup *pstGroup, HW_U32 u32BufferCount, 
                            HW_U32 u32BufferSize, HW_U32 u32MaxFrameCount);
HW_S32 ringbuffer_group_deinit(RingBufferGroup *pstGroup);
RingBuffer* ringbuffer_group_get_buffer(RingBufferGroup *pstGroup, HW_U32 u32Index);

// 单个环形缓存区操作
HW_S32 ringbuffer_init(RingBuffer *pstBuffer, HW_U32 u32BufferSize, HW_U32 u32MaxFrameCount);
HW_S32 ringbuffer_deinit(RingBuffer *pstBuffer);
HW_S32 ringbuffer_reset(RingBuffer *pstBuffer);

// 帧操作
HW_S32 ringbuffer_push_frame(RingBuffer *pstBuffer, const HW_U8 *pData, 
                           HW_U32 u32DataLen, HW_BOOL bKeyFrame);
HW_S32 ringbuffer_pop_frame(RingBuffer *pstBuffer, HW_U8 *pData, 
                          HW_U32 *pu32DataLen, FrameHeader *pstHeader);
HW_S32 ringbuffer_peek_frame(RingBuffer *pstBuffer, FrameHeader *pstHeader);

// 状态查询
HW_S32 ringbuffer_get_status(RingBuffer *pstBuffer, HW_U32 *pu32FrameCount, 
                           HW_U32 *pu32FreeSpace, HW_U32 *pu32UsedSpace);
HW_BOOL ringbuffer_is_empty(RingBuffer *pstBuffer);
HW_BOOL ringbuffer_is_full(RingBuffer *pstBuffer);
HW_U32 ringbuffer_available_frames(RingBuffer *pstBuffer);

// 统计信息
HW_S32 ringbuffer_get_stats(RingBuffer *pstBuffer, HW_U64 *pu64TotalPush, 
                          HW_U64 *pu64TotalPop, HW_U64 *pu64DropFrames);

// 内部辅助函数
HW_S32 ringbuffer_compact(RingBuffer *pstBuffer);  // 整理碎片

#endif
