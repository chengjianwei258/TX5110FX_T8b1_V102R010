#include "common.h"

HW_S32 common_lock_init(COMMON_LOCK_S *lock) {
    if (!lock) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    pthread_mutexattr_t attr;
    int ret = pthread_mutexattr_init(&attr);
    if (ret != 0) {
        return HW_FAILURE;
    }
    
    // 设置为递归锁，避免同一线程重复加锁导致死锁
    pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    ret = pthread_mutex_init(lock, &attr);
    pthread_mutexattr_destroy(&attr);
    
    return (ret == 0) ? HW_SUCCESS : HW_FAILURE;
}

HW_S32 common_lock_destroy(COMMON_LOCK_S *lock) {
    if (!lock) {
        return COMMON_ERR_INVALID_PARAM;
    }
    return (pthread_mutex_destroy(lock) == 0) ? HW_SUCCESS : HW_FAILURE;
}

HW_S32 common_lock(COMMON_LOCK_S *lock) {
    if (!lock) {
        return COMMON_ERR_INVALID_PARAM;
    }
    return (pthread_mutex_lock(lock) == 0) ? HW_SUCCESS : HW_FAILURE;
}

HW_S32 common_unlock(COMMON_LOCK_S *lock) {
    if (!lock) {
        return COMMON_ERR_INVALID_PARAM;
    }
    return (pthread_mutex_unlock(lock) == 0) ? HW_SUCCESS : HW_FAILURE;
}

HW_S32 common_trylock(COMMON_LOCK_S *lock) {
    if (!lock) {
        return COMMON_ERR_INVALID_PARAM;
    }
    int ret = pthread_mutex_trylock(lock);
    if (ret == 0) {
        return HW_SUCCESS;
    } else if (ret == EBUSY) {
        return HW_FAILURE; // 锁被占用
    } else {
        return COMMON_ERR_INVALID_PARAM;
    }
}

HW_S32 common_get_current_time(HW_U32 *year, HW_U32 *month, HW_U32 *day,
                              HW_U32 *hour, HW_U32 *minute, HW_U32 *second) {
    time_t now;
    struct tm timeinfo;
    
    time(&now);
    // 使用线程安全的 localtime_r
    localtime_r(&now, &timeinfo);
    
    if (year) *year = timeinfo.tm_year + 1900;
    if (month) *month = timeinfo.tm_mon + 1;
    if (day) *day = timeinfo.tm_mday;
    if (hour) *hour = timeinfo.tm_hour;
    if (minute) *minute = timeinfo.tm_min;
    if (second) *second = timeinfo.tm_sec;
    
    return HW_SUCCESS;
}

HW_S32 common_get_time_string(HW_S8 *time_buf, HW_U32 buf_len) {
    if (!time_buf || buf_len < 9) { // HH_MM_SS + null = 9 bytes
        return COMMON_ERR_INVALID_PARAM;
    }
    
    HW_U32 hour, minute, second;
    if (common_get_current_time(NULL, NULL, NULL, &hour, &minute, &second) != HW_SUCCESS) {
        return HW_FAILURE;
    }
    
    snprintf(time_buf, buf_len, "%02u_%02u_%02u", hour, minute, second);
    return HW_SUCCESS;
}

HW_S32 common_get_date_string(HW_S8 *date_buf, HW_U32 buf_len) {
    if (!date_buf || buf_len < 11) { // YYYY_MM_DD + null = 11 bytes
        return COMMON_ERR_INVALID_PARAM;
    }
    
    HW_U32 year, month, day;
    if (common_get_current_time(&year, &month, &day, NULL, NULL, NULL) != HW_SUCCESS) {
        return HW_FAILURE;
    }
    
    snprintf(date_buf, buf_len, "%04u_%02u_%02u", year, month, day);
    return HW_SUCCESS;
}

HW_S32 common_get_datetime_string(HW_S8 *datetime_buf, HW_U32 buf_len) {
    if (!datetime_buf || buf_len < 20) { // YYYY_MM_DD_HH_MM_SS + null = 20 bytes
        return COMMON_ERR_INVALID_PARAM;
    }
    
    HW_U32 year, month, day, hour, minute, second;
    if (common_get_current_time(&year, &month, &day, &hour, &minute, &second) != HW_SUCCESS) {
        return HW_FAILURE;
    }
    
    snprintf(datetime_buf, buf_len, "%04u_%02u_%02u_%02u_%02u_%02u", 
             year, month, day, hour, minute, second);
    return HW_SUCCESS;
}

HW_S32 common_create_dir(const HW_S8 *path) {
    if (!path) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    // 检查目录是否已存在
    if (common_check_dir_exist(path) == HW_TRUE) {
        return HW_SUCCESS;
    }
    
    return (mkdir(path, 0755) == 0) ? HW_SUCCESS : HW_FAILURE;
}

HW_S32 common_create_dirs_recursive(const HW_S8 *path) {
    if (!path) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    HW_S8 tmp[256];
    HW_S8 *p = NULL;
    size_t len;
    
    snprintf(tmp, sizeof(tmp), "%s", path);
    len = strlen(tmp);
    
    // 去除末尾的'/'
    if (tmp[len - 1] == '/') {
        tmp[len - 1] = 0;
    }
    
    // 逐级创建目录
    for (p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = 0;
            if (common_create_dir(tmp) != HW_SUCCESS && errno != EEXIST) {
                return HW_FAILURE;
            }
            *p = '/';
        }
    }
    
    return common_create_dir(tmp);
}

HW_S32 common_check_dir_exist(const HW_S8 *path) {
    if (!path) {
        return HW_FALSE;
    }
    
    struct stat st;
    return (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) ? HW_TRUE : HW_FALSE;
}

HW_S32 common_remove_dir(const HW_S8 *path) {
    if (!path) {
        return COMMON_ERR_INVALID_PARAM;
    }
    return (rmdir(path) == 0) ? HW_SUCCESS : HW_FAILURE;
}

HW_S32 common_get_file_size(const HW_S8 *filename, HW_U64 *size) {
    if (!filename || !size) {
        return COMMON_ERR_INVALID_PARAM;
    }
    
    struct stat st;
    if (stat(filename, &st) != 0) {
        return HW_FAILURE;
    }
    
    *size = st.st_size;
    return HW_SUCCESS;
}

HW_S32 common_check_file_exist(const HW_S8 *filename) {
    if (!filename) {
        return HW_FALSE;
    }
    
    struct stat st;
    return (stat(filename, &st) == 0 && S_ISREG(st.st_mode)) ? HW_TRUE : HW_FALSE;
}

void* common_malloc(HW_U32 size) {
    if (size == 0) {
        return NULL;
    }
    return malloc(size);
}

void common_free(void *ptr) {
    if (ptr) {
        free(ptr);
    }
}