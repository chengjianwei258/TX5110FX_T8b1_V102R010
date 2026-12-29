/*
 * Copyright © 2019 TSING MICRO.com.cn All Rights Reserved
 * Description: mpi_vdec.h
 * Author:TsingMicro multimedia software group
 * Create: 2022/06/02
 */

#ifndef __MPI_VDEC_H__
#define __MPI_VDEC_H__

#include "ts_common.h"
#include "ts_comm_video.h"
#include "ts_comm_vb.h"
#include "ts_comm_vdec.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

TS_S32 TS_MPI_VDEC_GetFreeChn(PAYLOAD_TYPE_E enType);

TS_S32 TS_MPI_VDEC_CreateChn(VDEC_CHN VdChn, const VDEC_CHN_ATTR_S *pstAttr);
TS_S32 TS_MPI_VDEC_DestroyChn(VDEC_CHN VdChn);

TS_S32 TS_MPI_VDEC_GetChnAttr(VDEC_CHN VdChn, VDEC_CHN_ATTR_S *pstAttr);
TS_S32 TS_MPI_VDEC_SetChnAttr(VDEC_CHN VdChn, const VDEC_CHN_ATTR_S *pstAttr);

TS_S32 TS_MPI_VDEC_StartRecvStream(VDEC_CHN VdChn);
TS_S32 TS_MPI_VDEC_StopRecvStream(VDEC_CHN VdChn);

TS_S32 TS_MPI_VDEC_QueryStatus(VDEC_CHN VdChn, VDEC_CHN_STATUS_S *pstStatus);

TS_S32 TS_MPI_VDEC_GetFd(VDEC_CHN VdChn);
TS_S32 TS_MPI_VDEC_CloseFd(VDEC_CHN VdChn);

/* s32MilliSec: -1 is block,0 is no block,other positive number is timeout */
TS_S32 TS_MPI_VDEC_SendStream(VDEC_CHN VdChn, const VDEC_STREAM_S *pstStream, TS_S32 s32MilliSec);

TS_S32 TS_MPI_VDEC_GetFrame(VDEC_CHN VdChn, VIDEO_FRAME_INFO_S *pstFrameInfo, TS_S32 s32MilliSec);
TS_S32 TS_MPI_VDEC_ReleaseFrame(VDEC_CHN VdChn, const VIDEO_FRAME_INFO_S *pstFrameInfo);

/* *HC* */
/**
 * @brief   设置解码通道参数
 * 
 * @param   pstModParam 模块参数结构体指针
 * @return  0 成功 非0 失败
 */
TS_S32 TS_MPI_VDEC_SetModParam(const VDEC_MOD_PARAM_S *pstModParam);
/**
 * @brief   获取解码通道参数
 * 
 * @param   pstModParam 模块参数结构体指针
 * @return  0 成功 非0 失败 
 */
TS_S32 TS_MPI_VDEC_GetModParam(VDEC_MOD_PARAM_S *pstModParam);
/**
 * @brief   复位视频解码通道
 * 
 * @param   VdChn   视频解码通道号
 * @return  0 成功 非0 失败 
 * @note
 *      复位前必须保证通道已创建，否则会返回错误码 ERR_VDEC_UNEXIST
 *      复位后必须停止接收码流，否则返回错误码 ERR_VDEC_NOT_PERM
 */
TS_S32 TS_MPI_VDEC_ResetChn(VDEC_CHN VdChn);
/**
 * @brief   设置解码通道参数
 * 
 * @param   VdChn       视频解码通道号
 * @param   pstParam    通道参数
 * @return  0 成功 非0 失败 
 */
TS_S32 TS_MPI_VDEC_SetChnParam(VDEC_CHN VdChn, const VDEC_CHN_PARAM_S *pstParam);
/**
 * @brief   获取解码通道参数
 * 
 * @param   VdChn       视频解码通道号
 * @param   pstParam    通道参数
 * @return  0 成功 非0 失败 
 */
TS_S32 TS_MPI_VDEC_GetChnParam(VDEC_CHN VdChn, VDEC_CHN_PARAM_S *pstParam);
/**
 * @brief   设置协议相关的内存分配通道参数
 * 
 * @param   VdChn       视频解码通道号
 * @param   pstParam    通道参数
 * @return  0 成功 非0 失败 
 */
TS_S32 TS_MPI_VDEC_SetProtocolParam(VDEC_CHN VdChn, const VDEC_PRTCL_PARAM_S *pstParam);//
/**
 * @brief   获取协议相关的内存分配通道参数
 * 
 * @param   VdChn       视频解码通道号
 * @param   pstParam    通道参数
 * @return  0 成功 非0 失败
 */
TS_S32 TS_MPI_VDEC_GetProtocolParam(VDEC_CHN VdChn, VDEC_PRTCL_PARAM_S *pstParam);//
/**
 * @brief   获取视频解码通道的用户数据
 * 
 * @param   VdChn       视频解码通道号
 * @param   pstUserData 获取的解码用户数据
 * @param   s32MilliSec 获取用户数据方式标志 -1 阻塞 0 非阻塞 正值 超时时间，没有上限值，以ms为单位动态属性
 * @return  0 成功 非0 失败
 */
TS_S32 TS_MPI_VDEC_GetUserData(VDEC_CHN VdChn, VDEC_USERDATA_S *pstUserData, TS_S32 s32MilliSec);
/**
 * @brief   释放用户数据
 * 
 * @param   VdChn       视频解码通道号
 * @param   pstUserData 解码后的用户数据指针，由 TS_MPI_VDEC_GetUserData 接口获取
 * @return  0 成功 非0 失败
 */
TS_S32 TS_MPI_VDEC_ReleaseUserData(VDEC_CHN VdChn, const VDEC_USERDATA_S *pstUserData);
/**
 * @brief   设置用户图片属性
 * 
 * @param   VdChn       视频解码通道号
 * @param   pstUsrPic   用户图片属性结构指针
 * @return  0 成功 非0 失败
 */
TS_S32 TS_MPI_VDEC_SetUserPic(VDEC_CHN VdChn, const VIDEO_FRAME_INFO_S *pstUsrPic);
/**
 * @brief   使能插入用户图片
 * 
 * @param   VdChn       视频解码通道号
 * @param   bInstant    事能用户图片方式 取值范围：0 使能延迟插入用户图片 1 使能立刻插入用户图片
 * @return  0 成功 非0 失败
 */
TS_S32 TS_MPI_VDEC_EnableUserPic(VDEC_CHN VdChn, TS_BOOL bInstant);
/**
 * @brief   禁止使能插入用户图片
 * 
 * @param   VdChn       视频解码通道号
 * @return  0 成功 非0 失败
 */
TS_S32 TS_MPI_VDEC_DisableUserPic(VDEC_CHN VdChn);
/**
 * @brief   设置显示模式
 * 
 * @param   VdChn       视频解码通道号
 * @param   enDisplayMode   显示模式枚举
 * @return  0 成功 非0 失败
 */
TS_S32 TS_MPI_VDEC_SetDisplayMode(VDEC_CHN VdChn, VIDEO_DISPLAY_MODE_E enDisplayMode);//
/**
 * @brief   获取显示方式
 * 
 * @param   VdChn       视频解码通道号
 * @param   penDisplayMode 显示模式枚举指针
 * @return  0 成功 非0 失败
 */
TS_S32 TS_MPI_VDEC_GetDisplayMode(VDEC_CHN VdChn, VIDEO_DISPLAY_MODE_E *penDisplayMode);//
/**
 * @brief   将解码通道绑定到某个视频缓存 VB 池中
 * 
 * @param   VdChn       视频解码通道号
 * @param   pstPool     视频缓存 VB 池信息
 * @return  0 成功 非0 失败
 */
TS_S32 TS_MPI_VDEC_AttachVbPool(VDEC_CHN VdChn, const VDEC_CHN_POOL_S *pstPool);
/**
 * @brief   将解码通道从某个视频缓存 VB 池中解绑完
 * 
 * @param   VdChn       视频解码通道号
 * @return  0 成功 非0 失败
 */
TS_S32 TS_MPI_VDEC_DetachVbPool(VDEC_CHN VdChn);
/**
 * @brief   设置解码图像旋转角度
 * 
 * @param   VdChn       视频解码通道号
 * @param   enRotation  旋转角度枚举
 * @return  0 成功 非0 失败 
 */
TS_S32 TS_MPI_VDEC_SetRotation(VDEC_CHN VdChn, ROTATION_E enRotation);//
/**
 * @brief   获取解码图像的旋转角度
 * 
 * @param   VdChn       视频解码通道号
 * @param   penRotation 旋转角度枚举指针
 * @return  0 成功 非0 失败 
 */
TS_S32 TS_MPI_VDEC_GetRotation(VDEC_CHN VdChn, ROTATION_E *penRotation);//



#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif /* End of #ifndef  __MPI_VDEC_H__ */


