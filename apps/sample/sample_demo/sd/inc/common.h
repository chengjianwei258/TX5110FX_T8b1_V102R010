// common.h
#ifndef __COMMON_H__
#define __COMMON_H__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>

// 类型定义
typedef int HW_S32;
typedef unsigned int HW_U32;
typedef unsigned long long HW_U64;
typedef unsigned char HW_U8;
typedef char HW_S8;
typedef int HW_BOOL;

#define HW_TRUE 1
#define HW_FALSE 0
#define HW_SUCCESS 0
#define HW_FAILURE -1

// 错误码定义
#define COMMON_ERR_INVALID_PARAM -1
#define COMMON_ERR_MEMORY -2
#define COMMON_ERR_FILE_OPER -3
#define COMMON_ERR_TIMEOUT -4

// 锁操作
typedef pthread_mutex_t COMMON_LOCK_S;

HW_S32 common_lock_init(COMMON_LOCK_S *lock);
HW_S32 common_lock_destroy(COMMON_LOCK_S *lock);
HW_S32 common_lock(COMMON_LOCK_S *lock);
HW_S32 common_unlock(COMMON_LOCK_S *lock);
HW_S32 common_trylock(COMMON_LOCK_S *lock);

// 时间操作
HW_S32 common_get_current_time(HW_U32 *year, HW_U32 *month, HW_U32 *day, 
                              HW_U32 *hour, HW_U32 *minute, HW_U32 *second);
HW_S32 common_get_time_string(HW_S8 *time_buf, HW_U32 buf_len);
HW_S32 common_get_date_string(HW_S8 *date_buf, HW_U32 buf_len);
HW_S32 common_get_datetime_string(HW_S8 *datetime_buf, HW_U32 buf_len);

// 目录操作
HW_S32 common_create_dir(const HW_S8 *path);
HW_S32 common_create_dirs_recursive(const HW_S8 *path);
HW_S32 common_check_dir_exist(const HW_S8 *path);
HW_S32 common_remove_dir(const HW_S8 *path);

// 文件操作
HW_S32 common_get_file_size(const HW_S8 *filename, HW_U64 *size);
HW_S32 common_check_file_exist(const HW_S8 *filename);

// 内存操作
void* common_malloc(HW_U32 size);
void common_free(void *ptr);

#endif
