

/*
 * Copyright (c) Beijing Tsing Micro Co.,Ltd. All rights reserved.
 * Description: the definitions of common functions
 * Author: Tsing Micro solution-application group
 * Create: 2024/01/22
 */

#ifndef __VIDEO_COMMON_UTILS_H__
#define __VIDEO_COMMON_UTILS_H__

#ifdef __cplusplus
extern "C" {
#endif 

#include <stdio.h>
#include "sample_comm_vpss.h"
#include "ts_alg_type.h"

    typedef struct tsALG_DRAWBOX_S {
        ALG_INT_POINT_S stPoint;
        ALG_SIZE_S      stSize;
        TS_U32          u32Thick; //线宽
        TS_U32          u32Rgb;   //线色
    } ALG_DRAWBOX_S;

    #define TSALG_DRAWBOX_MAX_NUM     (32)

/**
 * @brief get file size by file name
 *
 * @param pf : file handle
 *
 * @return Success returns file size, failure returns 0
 */
TS_U32 SAMPLE_ALG_GetFileSize(FILE *pf);

/**
 * @brief get model size and data pointers
 *
 * @param fileName : file name
 * @param pModelSize : return model size
 * @param ppAddr : return model data pointer potinter
 *
 * @return Success returns TS_SUCCESS, failure returns TS_FAILURE
 */
TS_S32 SAMPLE_ALG_LOAD_MODEL(const TS_CHAR* fileName, TS_U32 *pModelSize, TS_U8 **ppAddr);


TS_S32 SAMPLE_ALG_VPSS_CreateBox(TS_U32 VpssGrp, TS_U32 VpssChn);

TS_S32 SAMPLE_ALG_VPSS_DestroyBox(TS_U32 VpssGrp, TS_U32 VpssChn);

TS_S32 SAMPLE_ALG_VPSS_DrawBox(TS_U32 VpssGrp, TS_U32 VpssChn, ALG_DRAWBOX_S* pstDrawBox, TS_U32 u32BoxNum);

#ifdef __cplusplus
}
#endif /* End of #ifdef __cplusplus */

#endif /* __VIDEO_ALG_PTS_V1_0_H__ */
