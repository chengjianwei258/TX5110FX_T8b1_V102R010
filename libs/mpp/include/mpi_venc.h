/*
 * Copyright © 2019 TSING MICRO.com.cn All Rights Reserved
 * Description: mpi_venc.h
 * Author:TsingMicro multimedia software group
 * Create: 2022/06/02
 */
#ifndef __MPI_VENC_H__
#define __MPI_VENC_H__

#include "ts_comm_venc.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */

TS_S32 TS_MPI_VENC_GetFreeChn(PAYLOAD_TYPE_E enType);

TS_S32 TS_MPI_VENC_CreateChn(VENC_CHN VeChn, const VENC_CHN_ATTR_S *pstAttr);
TS_S32 TS_MPI_VENC_DestroyChn(VENC_CHN VeChn);
TS_S32 TS_MPI_VENC_ResetChn(VENC_CHN VeChn);

TS_S32 TS_MPI_VENC_StartRecvFrame(VENC_CHN VeChn, const VENC_RECV_PIC_PARAM_S *pstRecvParam);
TS_S32 TS_MPI_VENC_StopRecvFrame(VENC_CHN VeChn);

TS_S32 TS_MPI_VENC_QueryStatus(VENC_CHN VeChn, VENC_CHN_STATUS_S *pstStatus);

TS_S32 TS_MPI_VENC_SetChnAttr(VENC_CHN VeChn, const VENC_CHN_ATTR_S *pstAttr);
TS_S32 TS_MPI_VENC_GetChnAttr(VENC_CHN VeChn, VENC_CHN_ATTR_S *pstChnAttr);

TS_S32 TS_MPI_VENC_GetStream(VENC_CHN VeChn, VENC_STREAM_S *pstStream, TS_S32 s32MilliSec);
TS_S32 TS_MPI_VENC_ReleaseStream(VENC_CHN VeChn, VENC_STREAM_S *pstStream);

TS_S32 TS_MPI_VENC_SendFrame(VENC_CHN VeChn, const VIDEO_FRAME_INFO_S *pstFrame, TS_S32 s32MilliSec);

TS_S32 TS_MPI_VENC_RequestIDR(VENC_CHN VeChn, TS_BOOL bInstant);

int TS_MPI_VENC_SELECT(int nfds, fd_set *readfds, fd_set *writefds, fd_set *exceptfds, struct timeval *timeout);

TS_S32 TS_MPI_VENC_GetFd(VENC_CHN VeChn);
TS_S32 TS_MPI_VENC_CloseFd(VENC_CHN VeChn);

TS_S32 TS_MPI_VENC_SetRoiAttr(VENC_CHN VeChn, const VENC_ROI_ATTR_S *pstRoiAttr);
TS_S32 TS_MPI_VENC_GetRoiAttr(VENC_CHN VeChn, TS_U32 u32Index, VENC_ROI_ATTR_S *pstRoiAttr);

TS_S32 TS_MPI_VENC_SetJpegParam(VENC_CHN VeChn, const VENC_JPEG_PARAM_S *pstJpegParam);
TS_S32 TS_MPI_VENC_GetJpegParam(VENC_CHN VeChn, VENC_JPEG_PARAM_S *pstJpegParam);

TS_S32 TS_MPI_VENC_SetRcParam(VENC_CHN VeChn, const VENC_RC_PARAM_S *pstRcParam);
TS_S32 TS_MPI_VENC_GetRcParam(VENC_CHN VeChn, VENC_RC_PARAM_S *pstRcParam);

TS_S32 TS_MPI_VENC_SetChnParam(VENC_CHN VeChn, const VENC_CHN_PARAM_S *pstChnParam);
TS_S32 TS_MPI_VENC_GetChnParam(VENC_CHN VeChn, VENC_CHN_PARAM_S *pstChnParam);

TS_S32 TS_MPI_VENC_SetSuperFrameStrategy(VENC_CHN VeChn, const VENC_SUPERFRAME_CFG_S *pstSuperFrmParam);
TS_S32 TS_MPI_VENC_GetSuperFrameStrategy(VENC_CHN VeChn,VENC_SUPERFRAME_CFG_S *pstSuperFrmParam);

TS_S32 TS_MPI_VENC_SetModParam(const VENC_PARAM_MOD_S *pstModParam);
TS_S32 TS_MPI_VENC_GetModParam(VENC_PARAM_MOD_S *pstModParam);

TS_S32 TS_MPI_VENC_AttachVbPool(VENC_CHN VeChn, const VENC_CHN_POOL_S *pstVbPool);
TS_S32 TS_MPI_VENC_DetachVbPool(VENC_CHN VeChn);

TS_S32 TS_MPI_VENC_SetSmartEnable(VENC_CHN VeChn, TS_U8 bEnable);
TS_S32 TS_MPI_VENC_GetSmartEnable(VENC_CHN VeChn, TS_U8 *pbEnable);

TS_S32 TS_MPI_VENC_SetSmartEncodeParam(VENC_CHN VeChn, const VENC_SMART_ENC_PARA_S *pstSmartEncodeParam);
TS_S32 TS_MPI_VENC_GetSmartEncodeParam(VENC_CHN VeChn, VENC_SMART_ENC_PARA_S *pstSmartEncodeParam);

TS_S32 TS_MPI_VENC_SetMotionDetectParam(VENC_CHN VeChn, const VENC_MOTION_DETECT_RESULT_S *pstMotionDetectResult);

TS_S32 TS_MPI_VENC_AllocSharedMmsBuf(int width, int height);
TS_S32 TS_MPI_VENC_FreeSharedMmsBuf();

TS_S32 TS_MPI_VENC_EnableMms(VENC_CHN venc_chn);
TS_S32 TS_MPI_VENC_GetMms(VENC_CHN venc_chn, VENC_MMS_INFO_S *mms_info);

TS_S32 TS_MPI_VENC_QuickSnapShot(VENC_CHN InChn, VENC_CHN OutChn);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __MPI_VENC_H__ */
