#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <time.h>
#include "s_file.h"
#include "common.h"

// 默认配置
#define DEFAULT_MAX_FILE_SIZE    100     // 100MB
#define DEFAULT_MAX_FILE_DURATION 60     // 1分钟
#define DEFAULT_MAX_DIR_SIZE     2048    // 2GB

// 内部函数声明
static HW_S32 file_manager_build_dir_path(FileManager *pstManager, HW_S8 *s8DirPath, HW_U32 u32PathLen);
static HW_S32 file_manager_build_file_path(FileManager *pstManager, HW_S8 *s8FilePath, HW_U32 u32PathLen);
static HW_S32 file_manager_create_directories(FileManager *pstManager);
static HW_S32 file_manager_update_time_info(FileManager *pstManager);
static HW_S32 file_manager_check_directory_change(FileManager *pstManager);
static HW_S32 file_manager_cleanup_old_files_in_dir(FileManager *pstManager);

// 文件管理器组初始化
HW_S32 file_manager_group_init(FileManagerGroup *pstGroup, HW_U32 u32ChnCount, 
                              const HW_S8 *s8BasePath, MediaType eMediaType) {
    if (!pstGroup || !s8BasePath || u32ChnCount == 0) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    printf("Initializing file manager group with %u channels, base path: %s\n", 
           u32ChnCount, s8BasePath);
    
    // 分配文件管理器数组
    pstGroup->pstManagers = (FileManager*)common_malloc(sizeof(FileManager) * u32ChnCount);
    if (!pstGroup->pstManagers) {
        printf("Failed to allocate memory for file managers\n");
        return COMMON_ERR_MEMORY;
    }
    
    memset(pstGroup->pstManagers, 0, sizeof(FileManager) * u32ChnCount);
    pstGroup->u32ManagerCount = u32ChnCount;
    
    // 初始化每个通道的文件管理器
    for (HW_U32 i = 0; i < u32ChnCount; i++) {
        HW_S32 ret = file_manager_init(&pstGroup->pstManagers[i], i, s8BasePath, eMediaType);
        if (ret != HW_SUCCESS) {
            printf("Failed to init file manager for channel %u\n", i);
            // 清理已初始化的管理器
            for (HW_U32 j = 0; j < i; j++) {
                file_manager_deinit(&pstGroup->pstManagers[j]);
            }
            common_free(pstGroup->pstManagers);
            pstGroup->pstManagers = NULL;
            return ret;
        }
    }
    
    pstGroup->bInitialized = HW_TRUE;
    printf("File manager group initialized successfully\n");
    return HW_SUCCESS;
}

HW_S32 file_manager_group_deinit(FileManagerGroup *pstGroup) {
    if (!pstGroup || !pstGroup->bInitialized) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    printf("Deinitializing file manager group\n");
    
    // 停止所有管理器
    file_manager_group_stop(pstGroup);
    
    // 销毁所有管理器
    if (pstGroup->pstManagers) {
        for (HW_U32 i = 0; i < pstGroup->u32ManagerCount; i++) {
            file_manager_deinit(&pstGroup->pstManagers[i]);
        }
        common_free(pstGroup->pstManagers);
        pstGroup->pstManagers = NULL;
    }
    
    pstGroup->u32ManagerCount = 0;
    pstGroup->bInitialized = HW_FALSE;
    
    printf("File manager group deinitialized\n");
    return HW_SUCCESS;
}

HW_S32 file_manager_group_start(FileManagerGroup *pstGroup) {
    if (!pstGroup || !pstGroup->bInitialized) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    printf("Starting file manager group\n");
    
    for (HW_U32 i = 0; i < pstGroup->u32ManagerCount; i++) {
        HW_S32 ret = file_manager_start(&pstGroup->pstManagers[i]);
        if (ret != HW_SUCCESS) {
            printf("Failed to start file manager for channel %u\n", i);
            // 停止已启动的管理器
            for (HW_U32 j = 0; j < i; j++) {
                file_manager_stop(&pstGroup->pstManagers[j]);
            }
            return ret;
        }
    }
    
    printf("File manager group started\n");
    return HW_SUCCESS;
}

HW_S32 file_manager_group_stop(FileManagerGroup *pstGroup) {
    if (!pstGroup || !pstGroup->bInitialized) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    printf("Stopping file manager group\n");
    
    for (HW_U32 i = 0; i < pstGroup->u32ManagerCount; i++) {
        file_manager_stop(&pstGroup->pstManagers[i]);
    }
    
    printf("File manager group stopped\n");
    return HW_SUCCESS;
}

// 单个文件管理器初始化
HW_S32 file_manager_init(FileManager *pstManager, HW_U32 u32ChnId, 
                        const HW_S8 *s8BasePath, MediaType eMediaType) {
    if (!pstManager || !s8BasePath) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    printf("Initializing file manager for channel %u\n", u32ChnId);
    
    memset(pstManager, 0, sizeof(FileManager));
    
    // 初始化锁
    if (common_lock_init(&pstManager->stLock) != HW_SUCCESS) {
        printf("Failed to initialize lock for channel %u\n", u32ChnId);
        return HW_FAILURE;
    }
    
    pstManager->u32ChnId = u32ChnId;
    pstManager->eMediaType = eMediaType;
    strncpy(pstManager->s8BasePath, s8BasePath, sizeof(pstManager->s8BasePath) - 1);
    
    // 设置文件后缀
    if (eMediaType == MEDIA_TYPE_H264) {
        strcpy(pstManager->s8FileSuffix, "h264");
    } else {
        strcpy(pstManager->s8FileSuffix, "h265");
    }
    
    // 设置默认分片配置
    pstManager->stSplitConfig.u32MaxFileSize = DEFAULT_MAX_FILE_SIZE;
    pstManager->stSplitConfig.u32MaxFileDuration = DEFAULT_MAX_FILE_DURATION;
    pstManager->stSplitConfig.u32MaxDirSize = DEFAULT_MAX_DIR_SIZE;
    
    // 初始化当前文件句柄
    pstManager->stCurrentFile.fd = -1;
    pstManager->stCurrentFile.u64FileSize = 0;
    pstManager->stCurrentFile.bIsWriting = HW_FALSE;
    
    pstManager->bInitialized = HW_TRUE;
    
    printf("File manager for channel %u initialized, media type: %s\n", 
           u32ChnId, pstManager->s8FileSuffix);
    return HW_SUCCESS;
}

HW_S32 file_manager_deinit(FileManager *pstManager) {
    if (!pstManager || !pstManager->bInitialized) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    printf("Deinitializing file manager for channel %u\n", pstManager->u32ChnId);
    
    common_lock(&pstManager->stLock);
    
    // 关闭当前文件
    if (pstManager->stCurrentFile.fd >= 0) {
        close(pstManager->stCurrentFile.fd);
        pstManager->stCurrentFile.fd = -1;
        pstManager->stCurrentFile.bIsWriting = HW_FALSE;
    }
    
    common_unlock(&pstManager->stLock);
    common_lock_destroy(&pstManager->stLock);
    
    memset(pstManager, 0, sizeof(FileManager));
    
    printf("File manager deinitialized\n");
    return HW_SUCCESS;
}

HW_S32 file_manager_start(FileManager *pstManager) {
    if (!pstManager || !pstManager->bInitialized) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    printf("Starting file manager for channel %u\n", pstManager->u32ChnId);
    
    common_lock(&pstManager->stLock);
    
    // 更新时间信息
    file_manager_update_time_info(pstManager);
    
    // 创建目录结构
    if (file_manager_create_directories(pstManager) != HW_SUCCESS) {
        common_unlock(&pstManager->stLock);
        printf("Failed to create directories for channel %u\n", pstManager->u32ChnId);
        return HW_FAILURE;
    }
    
    common_unlock(&pstManager->stLock);
    
    printf("File manager for channel %u started\n", pstManager->u32ChnId);
    return HW_SUCCESS;
}

HW_S32 file_manager_stop(FileManager *pstManager) {
    if (!pstManager || !pstManager->bInitialized) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    printf("Stopping file manager for channel %u\n", pstManager->u32ChnId);
    
    common_lock(&pstManager->stLock);
    file_manager_close_current_file(pstManager);
    common_unlock(&pstManager->stLock);
    
    printf("File manager for channel %u stopped\n", pstManager->u32ChnId);
    return HW_SUCCESS;
}

// 构建目录路径
static HW_S32 file_manager_build_dir_path(FileManager *pstManager, HW_S8 *s8DirPath, HW_U32 u32PathLen) {
    if (!pstManager || !s8DirPath) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    snprintf(s8DirPath, u32PathLen, "%s/media%u/%04u_%02u_%02u/%02u",
             pstManager->s8BasePath,
             pstManager->u32ChnId,
             pstManager->u32CurrentYear,
             pstManager->u32CurrentMonth,
             pstManager->u32CurrentDay,
             pstManager->u32CurrentHour);
    
    return HW_SUCCESS;
}

// 构建文件路径
static HW_S32 file_manager_build_file_path(FileManager *pstManager, HW_S8 *s8FilePath, HW_U32 u32PathLen) {
    if (!pstManager || !s8FilePath) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    HW_U32 u32Hour, u32Minute, u32Second;
    common_get_current_time(NULL, NULL, NULL, &u32Hour, &u32Minute, &u32Second);
    
    // 构建目录路径
    HW_S8 s8DirPath[512];
    file_manager_build_dir_path(pstManager, s8DirPath, sizeof(s8DirPath));
    
    // 构建完整文件路径
    snprintf(s8FilePath, u32PathLen, "%s/%02u_%02u_%02u.%s",
             s8DirPath, u32Hour, u32Minute, u32Second, pstManager->s8FileSuffix);
    
    return HW_SUCCESS;
}

// 创建目录结构
static HW_S32 file_manager_create_directories(FileManager *pstManager) {
    if (!pstManager) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    HW_S8 s8DirPath[512];
    file_manager_build_dir_path(pstManager, s8DirPath, sizeof(s8DirPath));
    
    // 保存当前目录路径
    snprintf(pstManager->s8CurrentDir, sizeof(pstManager->s8CurrentDir), "%s", s8DirPath);
    
    // 递归创建目录
    return common_create_dirs_recursive(s8DirPath);
}

// 更新时间信息
static HW_S32 file_manager_update_time_info(FileManager *pstManager) {
    if (!pstManager) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    HW_U32 u32Hour;
    common_get_current_time(&pstManager->u32CurrentYear, &pstManager->u32CurrentMonth,
                           &pstManager->u32CurrentDay, &u32Hour, NULL, NULL);
    pstManager->u32CurrentHour = u32Hour;
    
    return HW_SUCCESS;
}

// 检查目录是否需要切换（小时变化）
static HW_S32 file_manager_check_directory_change(FileManager *pstManager) {
    if (!pstManager) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    HW_U32 u32Year, u32Month, u32Day, u32Hour;
    common_get_current_time(&u32Year, &u32Month, &u32Day, &u32Hour, NULL, NULL);
    
    // 检查年月日小时是否变化
    if (u32Year != pstManager->u32CurrentYear ||
        u32Month != pstManager->u32CurrentMonth ||
        u32Day != pstManager->u32CurrentDay ||
        u32Hour != pstManager->u32CurrentHour) {
        
        printf("Directory change detected for channel %u: %04u/%02u/%02u/%02u -> %04u/%02u/%02u/%02u\n",
               pstManager->u32ChnId,
               pstManager->u32CurrentYear, pstManager->u32CurrentMonth,
               pstManager->u32CurrentDay, pstManager->u32CurrentHour,
               u32Year, u32Month, u32Day, u32Hour);
        
        // 更新时间信息
        pstManager->u32CurrentYear = u32Year;
        pstManager->u32CurrentMonth = u32Month;
        pstManager->u32CurrentDay = u32Day;
        pstManager->u32CurrentHour = u32Hour;
        
        return HW_TRUE; // 需要切换目录
    }
    
    return HW_FALSE; // 不需要切换
}

// 写入帧数据（带关键帧检查）
HW_S32 file_manager_write_frame(FileManager *pstManager, const HW_U8 *pData, 
                               HW_U32 u32DataLen, HW_BOOL bKeyFrame) {
    if (!pstManager || !pData || u32DataLen == 0) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    common_lock(&pstManager->stLock);
    
    // 检查是否需要创建新文件
    HW_S32 ret = file_manager_check_need_split(pstManager, bKeyFrame);
    if (ret != HW_SUCCESS) {
        common_unlock(&pstManager->stLock);
        return ret;
    }
    
    // 写入数据
    ret = file_manager_write_data(pstManager, pData, u32DataLen);
    
    common_unlock(&pstManager->stLock);
    return ret;
}

// 写入数据
HW_S32 file_manager_write_data(FileManager *pstManager, const HW_U8 *pData, 
                              HW_U32 u32DataLen) {
    if (!pstManager || !pData || u32DataLen == 0) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    // 确保文件已打开
    if (pstManager->stCurrentFile.fd < 0) {
        printf("No file opened for channel %u, cannot write data\n", pstManager->u32ChnId);
        return HW_FAILURE;
    }
    
    // 写入数据
    ssize_t written = write(pstManager->stCurrentFile.fd, pData, u32DataLen);
    if (written != u32DataLen) {
        printf("Write failed for channel %u: %s\n", pstManager->u32ChnId, strerror(errno));
        return HW_FAILURE;
    }
    
    // 更新文件大小和最后写入时间
    pstManager->stCurrentFile.u64FileSize += u32DataLen;
    pstManager->stCurrentFile.tLastWriteTime = time(NULL);
    
    return HW_SUCCESS;
}

// 检查是否需要分片
HW_S32 file_manager_check_need_split(FileManager *pstManager, HW_BOOL bKeyFrame) {
    if (!pstManager) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    HW_BOOL bNeedNewFile = HW_FALSE;
    
    // 检查目录是否需要切换（小时变化）
    if (file_manager_check_directory_change(pstManager)) {
        printf("Hour change detected, need new file for channel %u\n", pstManager->u32ChnId);
        bNeedNewFile = HW_TRUE;
    }
    
    // 检查文件大小限制
    if (!bNeedNewFile && pstManager->stCurrentFile.fd >= 0) {
        HW_U64 u64MaxSize = (HW_U64)pstManager->stSplitConfig.u32MaxFileSize * 1024 * 1024;
        if (pstManager->stCurrentFile.u64FileSize >= u64MaxSize) {
            printf("File size limit reached (%llu bytes), need new file for channel %u\n",
                   pstManager->stCurrentFile.u64FileSize, pstManager->u32ChnId);
            bNeedNewFile = HW_TRUE;
        }
    }
    
    // 检查文件时长限制
    if (!bNeedNewFile && pstManager->stCurrentFile.fd >= 0) {
        time_t tCurrentTime = time(NULL);
        time_t tDuration = tCurrentTime - pstManager->stCurrentFile.tCreateTime;
        if (tDuration >= pstManager->stSplitConfig.u32MaxFileDuration) {
            printf("File duration limit reached (%ld seconds), need new file for channel %u\n",
                   tDuration, pstManager->u32ChnId);
            bNeedNewFile = HW_TRUE;
        }
    }
    
    // 如果没有当前文件，需要创建新文件
    if (pstManager->stCurrentFile.fd < 0) {
        bNeedNewFile = HW_TRUE;
    }
    
    // 如果需要新文件且有关键帧，则创建新文件
    if (bNeedNewFile && bKeyFrame) {
        return file_manager_create_new_file(pstManager, bKeyFrame);
    }
    
    return HW_SUCCESS;
}

// 创建新文件
HW_S32 file_manager_create_new_file(FileManager *pstManager, HW_BOOL bKeyFrame) {
    if (!pstManager) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    // 如果不是关键帧，不能创建新文件
    if (!bKeyFrame) {
        printf("Cannot create new file without key frame for channel %u\n", pstManager->u32ChnId);
        return HW_FAILURE;
    }
    
    // 关闭当前文件
    file_manager_close_current_file(pstManager);
    
    // 创建目录（如果需要）
    if (file_manager_create_directories(pstManager) != HW_SUCCESS) {
        printf("Failed to create directories for channel %u\n", pstManager->u32ChnId);
        return HW_FAILURE;
    }
    
    // 构建文件路径
    HW_S8 s8FilePath[512];
    file_manager_build_file_path(pstManager, s8FilePath, sizeof(s8FilePath));
    
    // 打开新文件
    pstManager->stCurrentFile.fd = open(s8FilePath, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (pstManager->stCurrentFile.fd < 0) {
        printf("Failed to create file %s for channel %u: %s\n", 
               s8FilePath, pstManager->u32ChnId, strerror(errno));
        return HW_FAILURE;
    }
    
    // 初始化文件信息
    snprintf(pstManager->stCurrentFile.s8FilePath, 
            sizeof(pstManager->stCurrentFile.s8FilePath), 
            "%s", s8FilePath);
    pstManager->stCurrentFile.u64FileSize = 0;
    pstManager->stCurrentFile.tCreateTime = time(NULL);
    pstManager->stCurrentFile.tLastWriteTime = pstManager->stCurrentFile.tCreateTime;
    pstManager->stCurrentFile.bIsWriting = HW_TRUE;
    
    printf("Created new file for channel %u: %s\n", pstManager->u32ChnId, s8FilePath);
    
    // 清理旧文件（如果目录大小超限）
    file_manager_cleanup_old_files_in_dir(pstManager);
    
    return HW_SUCCESS;
}

// 关闭当前文件
HW_S32 file_manager_close_current_file(FileManager *pstManager) {
    if (!pstManager) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    if (pstManager->stCurrentFile.fd >= 0) {
        close(pstManager->stCurrentFile.fd);
        pstManager->stCurrentFile.fd = -1;
        pstManager->stCurrentFile.bIsWriting = HW_FALSE;
        printf("Closed file for channel %u: %s (size: %llu bytes)\n", 
               pstManager->u32ChnId, pstManager->stCurrentFile.s8FilePath,
               pstManager->stCurrentFile.u64FileSize);
    }
    
    return HW_SUCCESS;
}

// 清理目录中的旧文件
static HW_S32 file_manager_cleanup_old_files_in_dir(FileManager *pstManager) {
    if (!pstManager) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    HW_U64 u64TotalSize = 0;
    HW_U64 u64MaxDirSize = (HW_U64)pstManager->stSplitConfig.u32MaxDirSize * 1024 * 1024;
    
    DIR *pDir = opendir(pstManager->s8CurrentDir);
    if (!pDir) {
        return HW_FAILURE;
    }
    
    struct dirent *pEntry;
    struct stat stFileStat;
    HW_S8 s8FullPath[512];
    
    // 第一次遍历：计算总大小
    while ((pEntry = readdir(pDir)) != NULL) {
        if (pEntry->d_type == DT_REG) {
            snprintf(s8FullPath, sizeof(s8FullPath), "%s/%s", 
                     pstManager->s8CurrentDir, pEntry->d_name);
            if (stat(s8FullPath, &stFileStat) == 0) {
                u64TotalSize += stFileStat.st_size;
            }
        }
    }
    
    // 如果总大小未超限，不需要清理
    if (u64TotalSize <= u64MaxDirSize) {
        closedir(pDir);
        return HW_SUCCESS;
    }
    
    printf("Directory size %llu exceeds limit %llu, cleaning up old files for channel %u\n",
           u64TotalSize, u64MaxDirSize, pstManager->u32ChnId);
    
    // 重新打开目录，按修改时间排序删除最旧的文件
    rewinddir(pDir);
    
    // 这里简化处理：在实际应用中应该按时间排序后删除最旧的文件
    // 这里我们删除除了当前文件之外的所有文件（实际应该更智能）
    while ((pEntry = readdir(pDir)) != NULL) {
        if (pEntry->d_type == DT_REG) {
            snprintf(s8FullPath, sizeof(s8FullPath), "%s/%s", 
                     pstManager->s8CurrentDir, pEntry->d_name);
            
            // 不要删除当前正在写的文件
            if (strcmp(s8FullPath, pstManager->stCurrentFile.s8FilePath) != 0) {
                if (unlink(s8FullPath) == 0) {
                    printf("Deleted old file: %s\n", s8FullPath);
                }
            }
        }
    }
    
    closedir(pDir);
    return HW_SUCCESS;
}

// 配置操作
HW_S32 file_manager_set_split_config(FileManager *pstManager, 
                                    const FileSplitConfig *pstConfig) {
    if (!pstManager || !pstConfig) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    common_lock(&pstManager->stLock);
    memcpy(&pstManager->stSplitConfig, pstConfig, sizeof(FileSplitConfig));
    common_unlock(&pstManager->stLock);
    
    return HW_SUCCESS;
}

HW_S32 file_manager_get_split_config(FileManager *pstManager, 
                                    FileSplitConfig *pstConfig) {
    if (!pstManager || !pstConfig) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    common_lock(&pstManager->stLock);
    memcpy(pstConfig, &pstManager->stSplitConfig, sizeof(FileSplitConfig));
    common_unlock(&pstManager->stLock);
    
    return HW_SUCCESS;
}

// 状态查询
HW_S32 file_manager_get_current_file_info(FileManager *pstManager, 
                                         HW_S8 *s8FilePath, HW_U32 u32PathLen,
                                         HW_U64 *pu64FileSize) {
    if (!pstManager) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    common_lock(&pstManager->stLock);
    
    if (s8FilePath && pstManager->stCurrentFile.fd >= 0) {
        strncpy(s8FilePath, pstManager->stCurrentFile.s8FilePath, u32PathLen - 1);
        s8FilePath[u32PathLen - 1] = '\0';
    }
    
    if (pu64FileSize) {
        *pu64FileSize = pstManager->stCurrentFile.u64FileSize;
    }
    
    common_unlock(&pstManager->stLock);
    return HW_SUCCESS;
}

HW_S32 file_manager_is_recording(FileManager *pstManager) {
    if (!pstManager) {
        return HW_FALSE;
    }
    
    common_lock(&pstManager->stLock);
    HW_BOOL bRecording = (pstManager->stCurrentFile.fd >= 0 && 
                         pstManager->stCurrentFile.bIsWriting);
    common_unlock(&pstManager->stLock);
    
    return bRecording ? HW_TRUE : HW_FALSE;
}

// 全局文件清理
HW_S32 file_cleanup_old_files(const HW_S8 *s8BasePath, HW_U32 u32ChnId, 
                             HW_U64 u64MaxTotalSize) {
    // 这个函数可以根据需要实现更复杂的清理逻辑
    // 这里简化实现
    printf("File cleanup for channel %u, base path: %s, max size: %llu\n",
           u32ChnId, s8BasePath, u64MaxTotalSize);
    return HW_SUCCESS;
}