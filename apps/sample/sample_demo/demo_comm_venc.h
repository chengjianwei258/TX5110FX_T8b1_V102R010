

#ifndef __DEMO_COMM_VENC_H__
#define __DEMO_COMM_VENC_H__

#include <pthread.h>
#include "sample_comm_venc.h"
#include <stdio.h>
#include "ts_alg_type.h"

typedef struct tsALG_DRAWBOX_S {
    ALG_INT_POINT_S stPoint;
    ALG_SIZE_S      stSize;
    TS_U32          u32Thick; //线宽
    TS_U32          u32Rgb;   //线色
} ALG_DRAWBOX_S;

#define TSALG_DRAWBOX_MAX_NUM     (32)

/*******************************************************
 *   function announce
 *******************************************************/


TS_S32 DEMO_COMM_VENC_StartGetStreamV2(VENC_CHN VeChn[],TS_S32 s32Cnt, SAMPLE_VENC_CONSUME_TYPE type);


/**
 * @brief get file size by file name
 *
 * @param pf : file handle
 *
 * @return Success returns file size, failure returns 0
 */
TS_U32 SAMPLE_ALGO_GetFileSize(FILE *pf);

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



#endif /* End of #ifndef __SAMPLE_COMMON_H__ */
