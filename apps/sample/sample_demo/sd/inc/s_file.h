#ifndef __S_FILE_H__
#define __S_FILE_H__

#include "common.h"

// 媒体类型定义
typedef enum {
    MEDIA_TYPE_H264 = 0,
    MEDIA_TYPE_H265
} MediaType;

// 文件分片配置
typedef struct {
    HW_U32 u32MaxFileSize;      // 单个文件最大大小 (MB)
    HW_U32 u32MaxFileDuration;  // 单个文件最大时长 (秒)
    HW_U32 u32MaxDirSize;       // 单个目录最大大小 (MB)
} FileSplitConfig;

// 文件句柄
typedef struct {
    HW_S32 fd;                  // 文件描述符
    HW_S8 s8FilePath[512];      // 文件完整路径
    HW_U64 u64FileSize;         // 当前文件大小
    time_t tCreateTime;         // 文件创建时间
    time_t tLastWriteTime;      // 最后写入时间
    HW_BOOL bIsWriting;         // 是否正在写入
} FileHandle;

// 文件管理器（每个通道一个）
typedef struct {
    HW_U32 u32ChnId;            // 通道ID
    MediaType eMediaType;       // 媒体类型
    HW_S8 s8BasePath[256];      // 基础路径(SD卡挂载路径)
    HW_S8 s8FileSuffix[8];      // 文件后缀
    FileSplitConfig stSplitConfig; // 分片配置
    
    FileHandle stCurrentFile;   // 当前文件句柄
    HW_S8 s8CurrentDir[512];    // 当前目录路径
    
    // 当前时间信息（用于目录和文件命名）
    HW_U32 u32CurrentYear;
    HW_U32 u32CurrentMonth;
    HW_U32 u32CurrentDay;
    HW_U32 u32CurrentHour;
    
    COMMON_LOCK_S stLock;       // 锁
    HW_BOOL bInitialized;       // 是否已初始化
} FileManager;

// 文件管理器组（管理所有通道）
typedef struct {
    FileManager *pstManagers;   // 文件管理器数组
    HW_U32 u32ManagerCount;     // 管理器数量
    HW_BOOL bInitialized;       // 是否已初始化
} FileManagerGroup;

// 函数声明

// 文件管理器组操作
HW_S32 file_manager_group_init(FileManagerGroup *pstGroup, HW_U32 u32ChnCount, 
                              const HW_S8 *s8BasePath, MediaType eMediaType);
HW_S32 file_manager_group_deinit(FileManagerGroup *pstGroup);
HW_S32 file_manager_group_start(FileManagerGroup *pstGroup);
HW_S32 file_manager_group_stop(FileManagerGroup *pstGroup);

// 单个文件管理器操作
HW_S32 file_manager_init(FileManager *pstManager, HW_U32 u32ChnId, 
                        const HW_S8 *s8BasePath, MediaType eMediaType);
HW_S32 file_manager_deinit(FileManager *pstManager);
HW_S32 file_manager_start(FileManager *pstManager);
HW_S32 file_manager_stop(FileManager *pstManager);

// 文件写入操作
HW_S32 file_manager_write_frame(FileManager *pstManager, const HW_U8 *pData, 
                               HW_U32 u32DataLen, HW_BOOL bKeyFrame);
HW_S32 file_manager_write_data(FileManager *pstManager, const HW_U8 *pData, 
                              HW_U32 u32DataLen);

// 文件管理
HW_S32 file_manager_create_new_file(FileManager *pstManager, HW_BOOL bKeyFrame);
HW_S32 file_manager_close_current_file(FileManager *pstManager);
HW_S32 file_manager_check_need_split(FileManager *pstManager, HW_BOOL bKeyFrame);

// 配置操作
HW_S32 file_manager_set_split_config(FileManager *pstManager, 
                                    const FileSplitConfig *pstConfig);
HW_S32 file_manager_get_split_config(FileManager *pstManager, 
                                    FileSplitConfig *pstConfig);

// 状态查询
HW_S32 file_manager_get_current_file_info(FileManager *pstManager, 
                                         HW_S8 *s8FilePath, HW_U32 u32PathLen,
                                         HW_U64 *pu64FileSize);
HW_S32 file_manager_is_recording(FileManager *pstManager);

// 工具函数
HW_S32 file_cleanup_old_files(const HW_S8 *s8BasePath, HW_U32 u32ChnId, 
                             HW_U64 u64MaxTotalSize);

#endif
