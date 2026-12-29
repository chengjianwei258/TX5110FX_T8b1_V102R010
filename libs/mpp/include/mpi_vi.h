/*
 * Copyright © 2019 TSING MICRO.com.cn All Rights Reserved
 * Description: mpi_vi.h
 * Author:TsingMicro multimedia software group
 * Create: 2022/06/02
 */
#ifndef __MPI_VI_H__
#define __MPI_VI_H__

#include "ts_comm_vi.h"
#include "ts_comm_vb.h"
#include "ts_comm_gdc.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */

TS_S32 TS_MPI_VI_CreatePipe(VI_PIPE ViPipe, const VI_PIPE_ATTR_S *pstPipeAttr);
TS_S32 TS_MPI_VI_DestroyPipe(VI_PIPE ViPipe);

TS_S32 TS_MPI_VI_SetPipeAttr(VI_PIPE ViPipe, const VI_PIPE_ATTR_S *pstPipeAttr);
TS_S32 TS_MPI_VI_GetPipeAttr(VI_PIPE ViPipe, VI_PIPE_ATTR_S *pstPipeAttr);

TS_S32 TS_MPI_VI_StartPipe(VI_PIPE ViPipe);
TS_S32 TS_MPI_VI_StopPipe(VI_PIPE ViPipe);
TS_S32 TS_MPI_VI_QueryPipeStatus(VI_PIPE ViPipe, VI_PIPE_STATUS_S *pstStatus);

/* mode   0:day  1:ir */
TS_S32 TS_MPI_VI_SetDayNight(VI_PIPE ViPipe, TS_S32 mode);
TS_S32 TS_MPI_VI_GetDayNight(VI_PIPE ViPipe, TS_S32 * pMode);



#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __MPI_VI_H__ */


