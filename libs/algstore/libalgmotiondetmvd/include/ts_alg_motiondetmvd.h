/*
 * Copyright (c) Beijing Tsing Micro Co.,Ltd. All rights reserved.
 * Description: the definitions of body detection
 * Author: Tsing Micro solution-application group
 * Create: 2025/04/11
 */
#ifndef _TS_ALG_MOTIONDETMVD_H_
#define _TS_ALG_MOTIONDETMVD_H_

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */

#include "ts_alg_type.h"
#include "ts_alg_log.h"

#define MAX_MOTIONDETMVD_NUM     100		// max detect number

typedef struct tsALG_MOTION_MVD_INIT_S {
	TS_U32 u32ImgW;  //vpu mvd image's width
	TS_U32 u32ImgH;  //vpu mvd image's height
	TS_U32 u32LcuW;  //vpu mvd lcu width
	TS_U32 u32LcuH;  //vpu mvd lcu height
	TS_U32 u32LcuRows;  //lcu rows
	TS_U32 u32LcuCols;
} ALG_MOTION_MVD_INIT_S;

typedef struct tsALG_MOTION_MVD_BOX_S {
	TS_U32 u32Xmin;
	TS_U32 u32Ymin;
	TS_U32 u32Xmax;
	TS_U32 u32Ymax;
} ALG_MOTION_MVD_BOX_S;

typedef struct tsALG_MVD_POINT_S {
	TS_S16 s16x;
	TS_S16 s16y;
} ALG_MVD_POINT_S;


typedef struct tsALG_MOTION_MVD_INPUT_S {
	ALG_MVD_POINT_S *s16Point;  //mvd infos in every frame
	TS_U32 u32Len;
} ALG_MOTION_MVD_INPUT_S;

typedef struct tsALG_MOTION_MVD_RESULT_S {
	TS_U32 u32ObjNum;
	ALG_MOTION_MVD_BOX_S stBox[MAX_MOTIONDETMVD_NUM];
} ALG_MOTION_MVD_RESULT_S;

typedef struct tsALG_MOTION_MVD_PARAM_S {
	TS_U32   u32MoveThres;	  // move threshold in x、y direction
	TS_U32   u32MinNum;       // minimum move counts
	TS_FLOAT f32IouThres;     // iou threshold
	TS_FLOAT f32AreaThres;    //面积阈值
} ALG_MOTION_MVD_PARAM_S;

/**
 * @brief  alg's initiate
 *
 * @param ppHandle : detect handle
 * @param pParam   : input param
 *
 * @attention : If the function fails, you also need to call the release api
 * @return error code
 */
TS_S32 TS_ALG_MotionDetMvd_Init(TS_VOID **ppHandle, ALG_MOTION_MVD_INIT_S *pParam);

/**
 * @brief alg's process
 *
 * @param pHandle : detect handle
 * @param pImage  : input image struct
 * @param pResult : detect result
 *
 * @return error code
 */
int TS_ALG_MotionDetMvd_Process(TS_VOID *pHandle, ALG_MOTION_MVD_INPUT_S *pInput, ALG_MOTION_MVD_RESULT_S *pResult);

/**
 * @brief alg's release memory
 *
 * @param pHandle : detect handle
 *
 * @return error code
 */
TS_S32 TS_ALG_MotionDetMvd_Exit(TS_VOID *pHandle);

/**
 * @brief set alg's param
 *
 * @param pHandle : detect handle
 * @param pParam  : input param
 *
 * @return 0 or error code
 */
TS_S32 TS_ALG_MotionDetMvd_SetParam(TS_VOID *pHandle, ALG_MOTION_MVD_PARAM_S *pParam);

/**
 * @brief get alg's param
 *
 * @param pHandle : detect handle
 * @param pParam  : output param
 *
 * @return 0 or error code
 */
TS_S32 TS_ALG_MotionDetMvd_GetParam(TS_VOID *pHandle, ALG_MOTION_MVD_PARAM_S *pParam);

/**
 * @brief  get alg's version
 *
 * @param void
 *
 * @return version
 */
const TS_CHAR *TS_ALG_MotionDetMvd_GetVersion();

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /*  */
