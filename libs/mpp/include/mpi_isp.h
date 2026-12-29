/*
 * Copyright © 2019 TSING MICRO.com.cn All Rights Reserved
 * Description: mpi_isp.h
 * Author:TsingMicro multimedia software group
 * Create: 2022/06/02
 */
#ifndef __MPI_ISP_H__
#define __MPI_ISP_H__

#include "ts_comm_3a.h"
#include "ts_comm_video.h"


#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

TS_S32 TS_MPI_ISP_SensorRegCallBack(VI_PIPE ViPipe, ISP_SNS_ATTR_INFO_S	*pstSnsAttrInfo , ISP_SENSOR_REGISTER_S *pstRegister);
TS_S32 TS_MPI_ISP_SensorUnRegCallBack(VI_PIPE ViPipe, ISP_SNS_ATTR_INFO_S	*pstSnsAttrInfo , ISP_SENSOR_REGISTER_S *pstRegister);

/* Firmware Main Operation */
TS_S32 TS_MPI_ISP_Init(VI_PIPE ViPipe);
TS_S32 TS_MPI_ISP_MemInit(VI_PIPE ViPipe);
TS_S32 TS_MPI_ISP_Run(VI_PIPE ViPipe);
TS_S32 TS_MPI_ISP_RunOnce(VI_PIPE ViPipe);
TS_S32 TS_MPI_ISP_Exit(VI_PIPE ViPipe);
TS_S32 TS_MPI_ISP_SetPubAttr(VI_PIPE ViPipe, const ISP_PUB_ATTR_S *pstPubAttr);
TS_S32 TS_MPI_ISP_GetPubAttr(VI_PIPE ViPipe, ISP_PUB_ATTR_S *pstPubAttr);
TS_S32 TS_MPI_ISP_SetGeneralTop(VI_PIPE ViPipe, const ISP_GENERAL_TOP_S *pstGeneralTop);
TS_S32 TS_MPI_ISP_GetGeneralTop(VI_PIPE ViPipe, ISP_GENERAL_TOP_S *pstGeneralTop);
TS_S32 TS_MPI_ISP_GetVDTimeOut(VI_PIPE ViPipe, ISP_VD_TYPE_E enIspVDType, TS_U32 u32MilliSec);
TS_S32 TS_MPI_ISP_GetAEStatistics(VI_PIPE ViPipe, ISP_AE_STATISTICS_S *pstAeStat);
TS_S32 TS_MPI_ISP_GetWBStatistics(VI_PIPE ViPipe, ISP_WB_STATISTICS_S *pstWBStat);
TS_S32 TS_MPI_ISP_GetFocusStatistics(VI_PIPE ViPipe, ISP_AF_STATISTICS_S *pstAfStat);
TS_S32 TS_MPI_ISP_SetParamIndex(VI_PIPE ViPipe, TS_U32 paramSetIndex);
TS_S32 TS_MPI_ISP_GetParamIndex(VI_PIPE ViPipe, TS_U32 * pParamSetIndex);
TS_S32 TS_MPI_ISP_SetBayer(VI_PIPE ViPipe, ISP_BAYER_FORMAT_E bayerFormat);
TS_S32 TS_MPI_ISP_GetBayer(VI_PIPE ViPipe, ISP_BAYER_FORMAT_E *pBayerFormat);
TS_S32 TS_MPI_ISP_SetUsrPreference(VI_PIPE ViPipe, ISP_USR_PREFERENCE_S * pstUsrPreference);
TS_S32 TS_MPI_ISP_GetUsrPreference(VI_PIPE ViPipe, ISP_USR_PREFERENCE_S * pstUsrPreference);
TS_S32 TS_MPI_ISP_SetDol2NpAttr(VI_PIPE ViPipe, const ISP_DOL2_NP_ATTR_S *ptsDol2NpAttr);
TS_S32 TS_MPI_ISP_GetDol2NpAttr(VI_PIPE ViPipe, ISP_DOL2_NP_ATTR_S *ptsDol2NpAttr);
TS_S32 TS_MPI_ISP_SetScaleAttr(VI_PIPE ViPipe, const ISP_SCALE_ATTR_S *ptsScaleAttr);
TS_S32 TS_MPI_ISP_GetScaleAttr(VI_PIPE ViPipe, ISP_SCALE_ATTR_S *ptsScaleAttr);
TS_S32 TS_MPI_ISP_SetGeneralDumpAttr(VI_PIPE ViPipe, const ISP_GENERALDUMP_ATTR_S *pstGeneralDumpAttr);
TS_S32 TS_MPI_ISP_GetGeneralDumpAttr(VI_PIPE ViPipe, ISP_GENERALDUMP_ATTR_S *pstGeneralDumpAttr);

//dt57B isp moduel get set mpi
TS_S32 TS_MPI_ISP_Set_SdeAttr(VI_PIPE ViPipe, const ISP_SDE_S *pstSdeInfo);
TS_S32 TS_MPI_ISP_Get_SdeAttr(VI_PIPE ViPipe, ISP_SDE_S *pstSdeInfo);
TS_S32 TS_MPI_ISP_Set_LshAttr(VI_PIPE ViPipe, const ISP_LSH_S *pstLshInfo);
TS_S32 TS_MPI_ISP_Get_LshAttr(VI_PIPE ViPipe, ISP_LSH_S *pstLshInfo);
TS_S32 TS_MPI_ISP_Set_TnrAttr(VI_PIPE ViPipe, const ISP_TNR_S *pstTnrAttr);
TS_S32 TS_MPI_ISP_Get_TnrAttr(VI_PIPE ViPipe, ISP_TNR_S *pstTnrAttr);
TS_S32 TS_MPI_ISP_Set_MvdAttr(VI_PIPE ViPipe, const ISP_MVD_S *pstMvdAttr);
TS_S32 TS_MPI_ISP_Get_MvdAttr(VI_PIPE ViPipe, ISP_MVD_S *pstMvdAttr);
TS_S32 TS_MPI_ISP_Set_DmsAttr(VI_PIPE ViPipe, const ISP_DMS_S *pstDmsAttr);
TS_S32 TS_MPI_ISP_Get_DmsAttr(VI_PIPE ViPipe, ISP_DMS_S *pstDmsAttr);
TS_S32 TS_MPI_ISP_Set_GgcAttr(VI_PIPE ViPipe, const ISP_GGC_S *pstGammaAttr);
TS_S32 TS_MPI_ISP_Get_GgcAttr(VI_PIPE ViPipe, ISP_GGC_S *pstGammaAttr);
TS_S32 TS_MPI_ISP_Set_RnrAttr(VI_PIPE ViPipe, const ISP_RNR_S *ptsRnrAttr);
TS_S32 TS_MPI_ISP_Get_RnrAttr(VI_PIPE ViPipe, ISP_RNR_S *ptsRnrAttr);
TS_S32 TS_MPI_ISP_Set_CcmAttr(VI_PIPE ViPipe, const ISP_CCM_S *pstCcmAttr);
TS_S32 TS_MPI_ISP_Get_CcmAttr(VI_PIPE ViPipe, ISP_CCM_S *pstCcmAttr);
TS_S32 TS_MPI_ISP_Set_DpcAttr(VI_PIPE ViPipe, const ISP_DPC_S *pstDpcAttr);
TS_S32 TS_MPI_ISP_Get_DpcAttr(VI_PIPE ViPipe, ISP_DPC_S *pstDpcAttr);
TS_S32 TS_MPI_ISP_Set_BlcAttr(VI_PIPE ViPipe, const ISP_BLC_S *pstBlackLevelAttr);
TS_S32 TS_MPI_ISP_Get_BlcAttr(VI_PIPE ViPipe, ISP_BLC_S *pstBlackLevelAttr);
TS_S32 TS_MPI_ISP_Set_LscAttr(VI_PIPE ViPipe, const ISP_LSC_S *pstLscAttr);
TS_S32 TS_MPI_ISP_Get_LscAttr(VI_PIPE ViPipe, ISP_LSC_S *pstLscAttr);
TS_S32 TS_MPI_ISP_Set_DpfAttr(VI_PIPE ViPipe, const ISP_DPF_S *pstDpfAttr);
TS_S32 TS_MPI_ISP_Get_DpfAttr(VI_PIPE ViPipe, ISP_DPF_S *pstDpfAttr);
TS_S32 TS_MPI_ISP_Set_CnrAttr(VI_PIPE ViPipe, const ISP_CNR_S *pstCnrAttr);
TS_S32 TS_MPI_ISP_Get_CnrAttr(VI_PIPE ViPipe, ISP_CNR_S *pstCnrAttr);
TS_S32 TS_MPI_ISP_Set_NpAttr(VI_PIPE ViPipe, const ISP_NP_S *pstAwbAttr);
TS_S32 TS_MPI_ISP_Get_NpAttr(VI_PIPE ViPipe, ISP_NP_S *pstAwbAttr);
TS_S32 TS_MPI_ISP_Set_AecAttr(VI_PIPE ViPipe, const ISP_AEC_S *pstCnrAttr);
TS_S32 TS_MPI_ISP_Get_AecAttr(VI_PIPE ViPipe, ISP_AEC_S *pstAecAttr);
TS_S32 TS_MPI_ISP_Set_AwbAttr(VI_PIPE ViPipe, const ISP_AWB_S *pstAwbAttr);
TS_S32 TS_MPI_ISP_Get_AwbAttr(VI_PIPE ViPipe, ISP_AWB_S *pstAwbAttr);
TS_S32 TS_MPI_ISP_Reset_Luma_Stable(TS_VOID);
TS_S32 TS_MPI_ISP_Get_Luma_Stable(VI_PIPE ViPipe, TS_U8 *pLumaStable);
TS_S32 TS_MPT_ISP_IrAuto(VI_PIPE ViPipe, ISP_IR_AUTO_ATTR_S *pstIrAttr);

TS_S32 TS_MPI_ISP_Set_ComplexScene(VI_PIPE ViPipe,     ISP_COMPLEX_SCENE_OPT_E opt_mode);

TS_S32 TS_MPI_ISP_ResetTryLock(TS_VOID);
TS_VOID TS_MPI_ISP_ResetLock(TS_VOID);
TS_VOID TS_MPI_ISP_ResetUnLock(TS_VOID);
TS_S32 TS_MPI_ISP_StartTuningToolServer(void);
TS_S32 TS_MPI_ISP_StopTuningToolServer(void);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif /* __MPI_ISP_H__ */
