#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/time.h>
#include <pthread.h>
#include "ringBuffer.h"
#include "common.h"

// 内部函数声明
static HW_U32 ringbuffer_calculate_required_size(HW_U32 u32DataLen);
static HW_S32 ringbuffer_write_node(RingBuffer *pstBuffer, HW_U32 u32Index, 
                                  const FrameHeader *pstHeader, const HW_U8 *pData);
static HW_S32 ringbuffer_read_node(RingBuffer *pstBuffer, HW_U32 u32Index, 
                                 FrameHeader *pstHeader, HW_U8 *pData);
static HW_U32 ringbuffer_next_index(RingBuffer *pstBuffer, HW_U32 u32CurrentIndex);
// static HW_U64 ringbuffer_get_timestamp(void);
static HW_S32 ringbuffer_allocate_space(RingBuffer *pstBuffer, HW_U32 u32RequiredSize, 
                                      HW_U32 *pu32Offset);
static HW_S32 ringbuffer_free_oldest_frames(RingBuffer *pstBuffer, HW_U32 u32RequiredSize);
static void ringbuffer_update_free_space(RingBuffer *pstBuffer);

// 环形缓存区组初始化
HW_S32 ringbuffer_group_init(RingBufferGroup *pstGroup, HW_U32 u32BufferCount, 
                            HW_U32 u32BufferSize, HW_U32 u32MaxFrameCount) {
    if (!pstGroup || u32BufferCount == 0 || u32BufferSize == 0 || u32MaxFrameCount == 0) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    printf("Initializing ring buffer group with %u buffers, size: %u bytes, max frames: %u\n",
           u32BufferCount, u32BufferSize, u32MaxFrameCount);
    
    // 分配缓存区数组
    pstGroup->pstBuffers = (RingBuffer*)common_malloc(sizeof(RingBuffer) * u32BufferCount);
    if (!pstGroup->pstBuffers) {
        printf("Failed to allocate memory for ring buffers\n");
        return COMMON_ERR_MEMORY;
    }
    
    memset(pstGroup->pstBuffers, 0, sizeof(RingBuffer) * u32BufferCount);
    pstGroup->u32BufferCount = u32BufferCount;
    
    // 初始化每个缓存区
    for (HW_U32 i = 0; i < u32BufferCount; i++) {
        HW_S32 ret = ringbuffer_init(&pstGroup->pstBuffers[i], u32BufferSize, u32MaxFrameCount);
        if (ret != HW_SUCCESS) {
            printf("Failed to init ring buffer %u\n", i);
            // 清理已初始化的缓存区
            for (HW_U32 j = 0; j < i; j++) {
                ringbuffer_deinit(&pstGroup->pstBuffers[j]);
            }
            common_free(pstGroup->pstBuffers);
            pstGroup->pstBuffers = NULL;
            return ret;
        }
    }
    
    pstGroup->bInitialized = HW_TRUE;
    printf("Ring buffer group initialized successfully\n");
    return HW_SUCCESS;
}

HW_S32 ringbuffer_group_deinit(RingBufferGroup *pstGroup) {
    if (!pstGroup || !pstGroup->bInitialized) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    printf("Deinitializing ring buffer group\n");
    
    // 销毁所有缓存区
    if (pstGroup->pstBuffers) {
        for (HW_U32 i = 0; i < pstGroup->u32BufferCount; i++) {
            ringbuffer_deinit(&pstGroup->pstBuffers[i]);
        }
        common_free(pstGroup->pstBuffers);
        pstGroup->pstBuffers = NULL;
    }
    
    pstGroup->u32BufferCount = 0;
    pstGroup->bInitialized = HW_FALSE;
    
    printf("Ring buffer group deinitialized\n");
    return HW_SUCCESS;
}

RingBuffer* ringbuffer_group_get_buffer(RingBufferGroup *pstGroup, HW_U32 u32Index) {
    if (!pstGroup || !pstGroup->bInitialized || u32Index >= pstGroup->u32BufferCount) {
        return NULL;
    }
    
    return &pstGroup->pstBuffers[u32Index];
}

// 单个环形缓存区初始化
HW_S32 ringbuffer_init(RingBuffer *pstBuffer, HW_U32 u32BufferSize, HW_U32 u32MaxFrameCount) {
    if (!pstBuffer || u32BufferSize == 0 || u32MaxFrameCount == 0) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    printf("Initializing ring buffer, size: %u bytes, max frames: %u\n", 
           u32BufferSize, u32MaxFrameCount);
    
    memset(pstBuffer, 0, sizeof(RingBuffer));
    
    // 初始化锁
    if (common_lock_init(&pstBuffer->stLock) != HW_SUCCESS) {
        printf("Failed to initialize lock for ring buffer\n");
        return HW_FAILURE;
    }
    
    // 初始化条件变量
    if (pthread_cond_init(&pstBuffer->stCondNotEmpty, NULL) != 0) {
        printf("Failed to initialize not empty condition variable\n");
        common_lock_destroy(&pstBuffer->stLock);
        return HW_FAILURE;
    }
    
    if (pthread_cond_init(&pstBuffer->stCondNotFull, NULL) != 0) {
        printf("Failed to initialize not full condition variable\n");
        pthread_cond_destroy(&pstBuffer->stCondNotEmpty);
        common_lock_destroy(&pstBuffer->stLock);
        return HW_FAILURE;
    }
    
    // 分配数据缓冲区内存
    pstBuffer->pBuffer = (HW_U8*)common_malloc(u32BufferSize);
    if (!pstBuffer->pBuffer) {
        printf("Failed to allocate buffer memory\n");
        pthread_cond_destroy(&pstBuffer->stCondNotEmpty);
        pthread_cond_destroy(&pstBuffer->stCondNotFull);
        common_lock_destroy(&pstBuffer->stLock);
        return COMMON_ERR_MEMORY;
    }
    
    // 分配索引表内存
    pstBuffer->pIndexTable = (NodeIndex*)common_malloc(sizeof(NodeIndex) * u32MaxFrameCount);
    if (!pstBuffer->pIndexTable) {
        printf("Failed to allocate index table memory\n");
        common_free(pstBuffer->pBuffer);
        pstBuffer->pBuffer = NULL;
        pthread_cond_destroy(&pstBuffer->stCondNotEmpty);
        pthread_cond_destroy(&pstBuffer->stCondNotFull);
        common_lock_destroy(&pstBuffer->stLock);
        return COMMON_ERR_MEMORY;
    }
    
    memset(pstBuffer->pIndexTable, 0, sizeof(NodeIndex) * u32MaxFrameCount);
    memset(pstBuffer->pBuffer, 0, u32BufferSize);
    
    pstBuffer->u32BufferSize = u32BufferSize;
    pstBuffer->u32IndexTableSize = u32MaxFrameCount;
    pstBuffer->u32FrameCount = 0;
    pstBuffer->u32ReadIndex = 0;
    pstBuffer->u32WriteIndex = 0;
    pstBuffer->u32FrameSeq = 0;
    pstBuffer->u32DataStart = 0;
    pstBuffer->u32FreeSpaceStart = 0;
    pstBuffer->bInitialized = HW_TRUE;
    
    printf("Ring buffer initialized successfully (index table: %u entries)\n", u32MaxFrameCount);
    return HW_SUCCESS;
}

HW_S32 ringbuffer_deinit(RingBuffer *pstBuffer) {
    if (!pstBuffer || !pstBuffer->bInitialized) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    printf("Deinitializing ring buffer\n");
    
    common_lock(&pstBuffer->stLock);
    
    // 释放数据缓冲区内存
    if (pstBuffer->pBuffer) {
        common_free(pstBuffer->pBuffer);
        pstBuffer->pBuffer = NULL;
    }
    
    // 释放索引表内存
    if (pstBuffer->pIndexTable) {
        common_free(pstBuffer->pIndexTable);
        pstBuffer->pIndexTable = NULL;
    }
    
    pstBuffer->u32BufferSize = 0;
    pstBuffer->u32IndexTableSize = 0;
    pstBuffer->bInitialized = HW_FALSE;
    
    // 通知所有等待的线程
    pthread_cond_broadcast(&pstBuffer->stCondNotEmpty);
    pthread_cond_broadcast(&pstBuffer->stCondNotFull);
    
    common_unlock(&pstBuffer->stLock);
    
    // 销毁条件变量和锁
    pthread_cond_destroy(&pstBuffer->stCondNotEmpty);
    pthread_cond_destroy(&pstBuffer->stCondNotFull);
    common_lock_destroy(&pstBuffer->stLock);
    
    printf("Ring buffer deinitialized\n");
    return HW_SUCCESS;
}

HW_S32 ringbuffer_reset(RingBuffer *pstBuffer) {
    if (!pstBuffer || !pstBuffer->bInitialized) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    common_lock(&pstBuffer->stLock);
    
    // 重置索引表
    memset(pstBuffer->pIndexTable, 0, sizeof(NodeIndex) * pstBuffer->u32IndexTableSize);
    
    // 重置缓冲区指针和状态
    pstBuffer->u32ReadIndex = 0;
    pstBuffer->u32WriteIndex = 0;
    pstBuffer->u32FrameCount = 0;
    pstBuffer->u32FrameSeq = 0;
    pstBuffer->u32DataStart = 0;
    pstBuffer->u32FreeSpaceStart = 0;
    pstBuffer->u64TotalPushFrames = 0;
    pstBuffer->u64TotalPopFrames = 0;
    pstBuffer->u64DropFrames = 0;
    
    // 清空数据缓冲区（可选）
    memset(pstBuffer->pBuffer, 0, pstBuffer->u32BufferSize);
    
    // 通知所有等待的线程
    pthread_cond_broadcast(&pstBuffer->stCondNotEmpty);
    pthread_cond_broadcast(&pstBuffer->stCondNotFull);
    
    common_unlock(&pstBuffer->stLock);
    
    printf("Ring buffer reset\n");
    return HW_SUCCESS;
}

// 计算所需空间大小（帧头 + 数据）
static HW_U32 ringbuffer_calculate_required_size(HW_U32 u32DataLen) {
    return sizeof(FrameHeader) + u32DataLen;
}

// 获取下一个索引（处理回绕）
static HW_U32 ringbuffer_next_index(RingBuffer *pstBuffer, HW_U32 u32CurrentIndex) {
    return (u32CurrentIndex + 1) % pstBuffer->u32IndexTableSize;
}

// 获取当前时间戳（微秒）
// static HW_U64 ringbuffer_get_timestamp(void) {
//     struct timeval tv;
//     gettimeofday(&tv, NULL);
//     return (HW_U64)tv.tv_sec * 1000000 + tv.tv_usec;
// }

// 分配空间给新节点
static HW_S32 ringbuffer_allocate_space(RingBuffer *pstBuffer, HW_U32 u32RequiredSize, 
                                      HW_U32 *pu32Offset) {
    HW_U32 u32FreeSpaceStart = pstBuffer->u32FreeSpaceStart;
    HW_U32 u32DataStart = pstBuffer->u32DataStart;
    HW_U32 u32BufferSize = pstBuffer->u32BufferSize;

    // 情况1：有足够的连续空间在当前空闲空间之后
    if (u32FreeSpaceStart + u32RequiredSize <= u32BufferSize) {
        *pu32Offset = u32FreeSpaceStart;
        pstBuffer->u32FreeSpaceStart = u32FreeSpaceStart + u32RequiredSize;
        return HW_SUCCESS;
    }
    
    // 情况2：需要绕回到缓冲区开头
    // 检查从缓冲区开头到数据起始位置之间是否有足够空间
    if (u32RequiredSize <= u32DataStart) {
        *pu32Offset = 0;
        pstBuffer->u32FreeSpaceStart = u32RequiredSize;
        return HW_SUCCESS;
    }
    
    // 情况3：没有足够空间，需要整理碎片或丢弃旧数据
    return HW_FAILURE;
}

// 释放最旧的帧以腾出空间
static HW_S32 ringbuffer_free_oldest_frames(RingBuffer *pstBuffer, HW_U32 u32RequiredSize) {
    HW_U32 u32FreedSize = 0;
    HW_U32 u32OldestDataStart = pstBuffer->u32DataStart;
    
    while (pstBuffer->u32FrameCount > 0 && u32FreedSize < u32RequiredSize) {
        // 获取最旧帧的信息
        HW_U32 u32OldestIndex = pstBuffer->u32ReadIndex;
        NodeIndex *pstOldestNode = &pstBuffer->pIndexTable[u32OldestIndex];
        
        // 累计释放的空间
        u32FreedSize += pstOldestNode->u32Size;
        
        // 更新数据起始位置
        u32OldestDataStart = pstOldestNode->u32Offset + pstOldestNode->u32Size;
        if (u32OldestDataStart >= pstBuffer->u32BufferSize) {
            u32OldestDataStart = 0; // 回绕
        }
        
        // 更新读索引
        pstBuffer->u32ReadIndex = ringbuffer_next_index(pstBuffer, pstBuffer->u32ReadIndex);
        pstBuffer->u32FrameCount--;
        pstBuffer->u64DropFrames++;
        
        printf("Freeing old frame at index %u (size: %u), drop count: %llu\n",
               u32OldestIndex, pstOldestNode->u32Size, pstBuffer->u64DropFrames);
    }
    
    // 更新数据起始位置
    pstBuffer->u32DataStart = u32OldestDataStart;
    
    // 如果数据起始位置改变了，可能需要调整空闲空间起始位置
    if (pstBuffer->u32FreeSpaceStart < pstBuffer->u32DataStart) {
        pstBuffer->u32FreeSpaceStart = pstBuffer->u32DataStart;
    }
    
    return (u32FreedSize >= u32RequiredSize) ? HW_SUCCESS : HW_FAILURE;
}

// 更新空闲空间信息
static void ringbuffer_update_free_space(RingBuffer *pstBuffer) {
    // 如果空闲空间起始位置到达缓冲区末尾，但数据起始位置不在0，则回绕到0
    if (pstBuffer->u32FreeSpaceStart >= pstBuffer->u32BufferSize) {
        pstBuffer->u32FreeSpaceStart = 0;
    }
    
    // 如果空闲空间起始位置追上了数据起始位置，说明缓冲区满了
    if (pstBuffer->u32FreeSpaceStart == pstBuffer->u32DataStart && 
        pstBuffer->u32FrameCount > 0) {
        printf("Buffer fragmentation detected, free space start: %u, data start: %u\n",
               pstBuffer->u32FreeSpaceStart, pstBuffer->u32DataStart);
        // 整理碎片
        ringbuffer_compact(pstBuffer);
    }
}

// 写入节点数据到缓存区（使用索引表）
static HW_S32 ringbuffer_write_node(RingBuffer *pstBuffer, HW_U32 u32Index, 
                                  const FrameHeader *pstHeader, const HW_U8 *pData) {
    if (!pstBuffer || !pstHeader || !pData) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    // 计算节点所需大小
    HW_U32 u32NodeSize = ringbuffer_calculate_required_size(pstHeader->u32DataLen);
    
    // 尝试分配空间
    HW_U32 u32Offset = 0;
    HW_S32 ret = ringbuffer_allocate_space(pstBuffer, u32NodeSize, &u32Offset);
    
    if (ret != HW_SUCCESS) {
        // 分配失败，尝试释放旧数据
        ret = ringbuffer_free_oldest_frames(pstBuffer, u32NodeSize);
        if (ret != HW_SUCCESS) {
            printf("Failed to allocate space for new node (size: %u)\n", u32NodeSize);
            return HW_FAILURE;
        }
        
        // 再次尝试分配
        ret = ringbuffer_allocate_space(pstBuffer, u32NodeSize, &u32Offset);
        if (ret != HW_SUCCESS) {
            printf("Failed to allocate space after freeing old frames\n");
            return HW_FAILURE;
        }
    }
    
    // 检查是否会越界
    if (u32Offset + u32NodeSize > pstBuffer->u32BufferSize) {
        printf("Buffer overflow: offset %u + size %u > total %u\n", 
               u32Offset, u32NodeSize, pstBuffer->u32BufferSize);
        return HW_FAILURE;
    }
    
    // 更新索引表
    NodeIndex *pstNodeIndex = &pstBuffer->pIndexTable[u32Index];
    pstNodeIndex->u32Offset = u32Offset;
    pstNodeIndex->u32Size = u32NodeSize;
    memcpy(&pstNodeIndex->stHeader, pstHeader, sizeof(FrameHeader));
    
    // 写入帧头到数据缓冲区
    memcpy(pstBuffer->pBuffer + u32Offset, pstHeader, sizeof(FrameHeader));
    
    // 写入数据到数据缓冲区
    memcpy(pstBuffer->pBuffer + u32Offset + sizeof(FrameHeader), 
           pData, pstHeader->u32DataLen);
    
    // 更新空闲空间信息
    ringbuffer_update_free_space(pstBuffer);
    
    // printf("Write node at index %u, offset %u, size %u\n", 
    //        u32Index, u32Offset, u32NodeSize);
    
    return HW_SUCCESS;
}

// 从缓存区读取节点数据
static HW_S32 ringbuffer_read_node(RingBuffer *pstBuffer, HW_U32 u32Index, 
                                 FrameHeader *pstHeader, HW_U8 *pData) {
    if (!pstBuffer || !pstHeader) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    // 检查索引是否有效
    if (u32Index >= pstBuffer->u32IndexTableSize) {
        printf("Invalid index: %u >= %u\n", u32Index, pstBuffer->u32IndexTableSize);
        return HW_FAILURE;
    }
    
    // 获取节点索引信息
    NodeIndex *pstNodeIndex = &pstBuffer->pIndexTable[u32Index];
    if (pstNodeIndex->u32Size == 0) {
        printf("Node at index %u is empty\n", u32Index);
        return HW_FAILURE;
    }
    
    // 读取帧头信息
    memcpy(pstHeader, &pstNodeIndex->stHeader, sizeof(FrameHeader));
    
    // 读取数据
    if (pData && pstHeader->u32DataLen > 0) {
        HW_U32 u32Offset = pstNodeIndex->u32Offset;
        HW_U32 u32DataSize = pstHeader->u32DataLen;
        
        // 检查是否会越界
        if (u32Offset + sizeof(FrameHeader) + u32DataSize > pstBuffer->u32BufferSize) {
            printf("Buffer read overflow: offset %u + size %u > total %u\n", 
                   u32Offset, sizeof(FrameHeader) + u32DataSize, pstBuffer->u32BufferSize);
            return HW_FAILURE;
        }
        
        memcpy(pData, pstBuffer->pBuffer + u32Offset + sizeof(FrameHeader), u32DataSize);
    }
    
    // printf("Read node at index %u, offset %u, size %u\n", 
    //        u32Index, pstNodeIndex->u32Offset, pstNodeIndex->u32Size);
    
    return HW_SUCCESS;
}

// 整理碎片（压缩数据）
HW_S32 ringbuffer_compact(RingBuffer *pstBuffer) {
    if (!pstBuffer || !pstBuffer->bInitialized) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    common_lock(&pstBuffer->stLock);
    
    printf("Compacting ring buffer...\n");
    
    // 如果缓冲区为空或只有一个帧，不需要整理
    if (pstBuffer->u32FrameCount <= 1) {
        common_unlock(&pstBuffer->stLock);
        return HW_SUCCESS;
    }
    
    // 创建临时缓冲区用于整理
    HW_U8 *pTempBuffer = (HW_U8*)common_malloc(pstBuffer->u32BufferSize);
    if (!pTempBuffer) {
        printf("Failed to allocate temporary buffer for compaction\n");
        common_unlock(&pstBuffer->stLock);
        return COMMON_ERR_MEMORY;
    }
    
    HW_U32 u32CurrentOffset = 0;
    HW_U32 u32CurrentIndex = pstBuffer->u32ReadIndex;
    
    // 复制所有有效数据到临时缓冲区，并更新索引表
    for (HW_U32 i = 0; i < pstBuffer->u32FrameCount; i++) {
        NodeIndex *pstNode = &pstBuffer->pIndexTable[u32CurrentIndex];
        
        // 复制数据
        memcpy(pTempBuffer + u32CurrentOffset, 
               pstBuffer->pBuffer + pstNode->u32Offset, 
               pstNode->u32Size);
        
        // 更新索引表中的偏移
        pstNode->u32Offset = u32CurrentOffset;
        u32CurrentOffset += pstNode->u32Size;
        
        // 移动到下一个逻辑索引
        u32CurrentIndex = ringbuffer_next_index(pstBuffer, u32CurrentIndex);
    }
    
    // 将整理后的数据复制回原缓冲区
    memcpy(pstBuffer->pBuffer, pTempBuffer, u32CurrentOffset);
    
    // 更新缓冲区指针
    pstBuffer->u32DataStart = 0;
    pstBuffer->u32FreeSpaceStart = u32CurrentOffset;
    
    // 释放临时缓冲区
    common_free(pTempBuffer);
    
    printf("Compaction complete. New data start: %u, free space start: %u\n",
           pstBuffer->u32DataStart, pstBuffer->u32FreeSpaceStart);
    
    common_unlock(&pstBuffer->stLock);
    return HW_SUCCESS;
}

// 推送帧到环形缓存区
HW_S32 ringbuffer_push_frame(RingBuffer *pstBuffer, const HW_U8 *pData, 
                           HW_U32 u32DataLen, HW_BOOL bKeyFrame) {
    if (!pstBuffer || !pstBuffer->bInitialized || !pData || u32DataLen == 0) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    common_lock(&pstBuffer->stLock);
    
    // 检查索引表是否已满
    if (pstBuffer->u32FrameCount >= pstBuffer->u32IndexTableSize) {
        // 索引表满，需要丢弃最旧的帧
        printf("Index table full, dropping oldest frame\n");
        ringbuffer_free_oldest_frames(pstBuffer, 0); // 只丢弃一帧
    }
    
    // 准备帧头
    FrameHeader stHeader;
    // stHeader.u32FrameSeq = pstBuffer->u32FrameSeq++;
    stHeader.bKeyFrame = bKeyFrame;
    stHeader.u32DataLen = u32DataLen;
    // stHeader.u64Timestamp = ringbuffer_get_timestamp();
    // memset(stHeader.u32Reserved, 0, sizeof(stHeader.u32Reserved));
    
    // 写入节点
    HW_S32 ret = ringbuffer_write_node(pstBuffer, pstBuffer->u32WriteIndex, &stHeader, pData);
    if (ret != HW_SUCCESS) {
        printf("Failed to write frame to ring buffer\n");
        common_unlock(&pstBuffer->stLock);
        return ret;
    }
    
    // 更新写指针和帧计数
    pstBuffer->u32WriteIndex = ringbuffer_next_index(pstBuffer, pstBuffer->u32WriteIndex);
    pstBuffer->u32FrameCount++;
    pstBuffer->u64TotalPushFrames++;
    
    // 通知消费者有数据可用
    pthread_cond_signal(&pstBuffer->stCondNotEmpty);
    
    common_unlock(&pstBuffer->stLock);
    
    return HW_SUCCESS;
}

// 从环形缓存区弹出帧
// 修改后的 ringbuffer_pop_frame
HW_S32 ringbuffer_pop_frame(RingBuffer *pstBuffer, HW_U8 *pData, 
                          HW_U32 *pu32DataLen, FrameHeader *pstHeader) {
    if (!pstBuffer || !pstBuffer->bInitialized || !pu32DataLen) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    common_lock(&pstBuffer->stLock);
    
    // 等待缓存区非空
    while (pstBuffer->u32FrameCount == 0) {
        pthread_cond_wait(&pstBuffer->stCondNotEmpty, &pstBuffer->stLock);
        
        // 检查是否在等待过程中被中断
        if (!pstBuffer->bInitialized) {
            common_unlock(&pstBuffer->stLock);
            return HW_FAILURE;
        }
    }
    
    // 获取当前读索引对应的节点
    HW_U32 u32ReadIndex = pstBuffer->u32ReadIndex;
    NodeIndex *pstNode = &pstBuffer->pIndexTable[u32ReadIndex];
    
    // 检查节点是否有效
    if (pstNode->u32Size == 0) {
        printf("Node at read index %u is empty\n", u32ReadIndex);
        common_unlock(&pstBuffer->stLock);
        return HW_FAILURE;
    }
    
    // 获取帧头信息
    FrameHeader stLocalHeader;
    memcpy(&stLocalHeader, &pstNode->stHeader, sizeof(FrameHeader));
    
    // 检查输出缓冲区是否足够
    if (pData && *pu32DataLen < stLocalHeader.u32DataLen) {
        printf("Output buffer too small: required %u, provided %u\n", 
               stLocalHeader.u32DataLen, *pu32DataLen);
        common_unlock(&pstBuffer->stLock);
        return HW_FAILURE;
    }
    
    // 读取数据（如果需要）
    if (pData && stLocalHeader.u32DataLen > 0) {
        HW_U32 u32Offset = pstNode->u32Offset;
        HW_U32 u32DataSize = stLocalHeader.u32DataLen;
        
        // 检查是否会越界
        if (u32Offset + sizeof(FrameHeader) + u32DataSize > pstBuffer->u32BufferSize) {
            printf("Buffer read overflow: offset %u + size %u > total %u\n", 
                   u32Offset, sizeof(FrameHeader) + u32DataSize, pstBuffer->u32BufferSize);
            common_unlock(&pstBuffer->stLock);
            return HW_FAILURE;
        }
        
        // 直接从数据缓冲区拷贝数据
        memcpy(pData, pstBuffer->pBuffer + u32Offset + sizeof(FrameHeader), u32DataSize);
    }
    
    // 返回帧头信息（如果提供了输出参数）
    if (pstHeader) {
        memcpy(pstHeader, &stLocalHeader, sizeof(FrameHeader));
    }
    
    // 返回数据长度
    *pu32DataLen = stLocalHeader.u32DataLen;
    
    // 清理索引表中的条目（标记为可用）
    pstNode->u32Size = 0; // 标记为空
    
    // 更新读指针和帧计数
    pstBuffer->u32ReadIndex = ringbuffer_next_index(pstBuffer, u32ReadIndex);
    pstBuffer->u32FrameCount--;
    pstBuffer->u64TotalPopFrames++;
    
    // 如果这是最后一个数据帧，重置数据起始位置
    if (pstBuffer->u32FrameCount == 0) {
        pstBuffer->u32DataStart = pstBuffer->u32FreeSpaceStart;
    }

    // 通知生产者有空间可用
    pthread_cond_signal(&pstBuffer->stCondNotFull);
    
    common_unlock(&pstBuffer->stLock);
    
    return HW_SUCCESS;
}

// 查看下一帧（但不弹出）
HW_S32 ringbuffer_peek_frame(RingBuffer *pstBuffer, FrameHeader *pstHeader) {
    if (!pstBuffer || !pstBuffer->bInitialized || !pstHeader) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    common_lock(&pstBuffer->stLock);
    
    if (pstBuffer->u32FrameCount == 0) {
        common_unlock(&pstBuffer->stLock);
        return HW_FAILURE; // 缓存区为空
    }
    
    // 读取帧头
    HW_S32 ret = ringbuffer_read_node(pstBuffer, pstBuffer->u32ReadIndex, pstHeader, NULL);
    
    common_unlock(&pstBuffer->stLock);
    return ret;
}

// 获取缓存区状态
HW_S32 ringbuffer_get_status(RingBuffer *pstBuffer, HW_U32 *pu32FrameCount, 
                           HW_U32 *pu32FreeSpace, HW_U32 *pu32UsedSpace) {
    if (!pstBuffer || !pstBuffer->bInitialized) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    common_lock(&pstBuffer->stLock);
    
    if (pu32FrameCount) {
        *pu32FrameCount = pstBuffer->u32FrameCount;
    }
    
    if (pu32FreeSpace) {
        // 计算实际空闲空间（考虑循环）
        if (pstBuffer->u32FreeSpaceStart >= pstBuffer->u32DataStart) {
            *pu32FreeSpace = pstBuffer->u32BufferSize - (pstBuffer->u32FreeSpaceStart - pstBuffer->u32DataStart);
        } else {
            *pu32FreeSpace = pstBuffer->u32DataStart - pstBuffer->u32FreeSpaceStart;
        }
    }
    
    if (pu32UsedSpace) {
        *pu32UsedSpace = pstBuffer->u32BufferSize - (pu32FreeSpace ? *pu32FreeSpace : 0);
    }
    
    common_unlock(&pstBuffer->stLock);
    return HW_SUCCESS;
}

HW_BOOL ringbuffer_is_empty(RingBuffer *pstBuffer) {
    if (!pstBuffer || !pstBuffer->bInitialized) {
        return HW_TRUE;
    }
    
    common_lock(&pstBuffer->stLock);
    HW_BOOL bEmpty = (pstBuffer->u32FrameCount == 0);
    common_unlock(&pstBuffer->stLock);
    
    return bEmpty;
}

HW_BOOL ringbuffer_is_full(RingBuffer *pstBuffer) {
    if (!pstBuffer || !pstBuffer->bInitialized) {
        return HW_FALSE;
    }
    
    common_lock(&pstBuffer->stLock);
    
    // 检查索引表是否满
    HW_BOOL bFull = (pstBuffer->u32FrameCount >= pstBuffer->u32IndexTableSize);
    
    // 如果索引表没满，但数据缓冲区没有足够连续空间，也需要整理
    if (!bFull) {
        // 简化检查：如果空闲空间起始位置等于数据起始位置且缓冲区非空，则认为是满的
        bFull = (pstBuffer->u32FreeSpaceStart == pstBuffer->u32DataStart && 
                pstBuffer->u32FrameCount > 0);
    }
    
    common_unlock(&pstBuffer->stLock);
    return bFull;
}

HW_U32 ringbuffer_available_frames(RingBuffer *pstBuffer) {
    if (!pstBuffer || !pstBuffer->bInitialized) {
        return 0;
    }
    
    common_lock(&pstBuffer->stLock);
    HW_U32 u32Count = pstBuffer->u32FrameCount;
    common_unlock(&pstBuffer->stLock);
    
    return u32Count;
}

// 获取统计信息
HW_S32 ringbuffer_get_stats(RingBuffer *pstBuffer, HW_U64 *pu64TotalPush, 
                          HW_U64 *pu64TotalPop, HW_U64 *pu64DropFrames) {
    if (!pstBuffer || !pstBuffer->bInitialized) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    common_lock(&pstBuffer->stLock);
    
    if (pu64TotalPush) {
        *pu64TotalPush = pstBuffer->u64TotalPushFrames;
    }
    
    if (pu64TotalPop) {
        *pu64TotalPop = pstBuffer->u64TotalPopFrames;
    }
    
    if (pu64DropFrames) {
        *pu64DropFrames = pstBuffer->u64DropFrames;
    }
    
    common_unlock(&pstBuffer->stLock);
    return HW_SUCCESS;
}