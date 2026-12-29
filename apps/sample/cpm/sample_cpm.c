#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/prctl.h>
#include <errno.h>

#include "sample_comm_base.h"
#include "sample_comm_util.h"
#include "sample_comm_sys.h"
#include "sample_comm_vi.h"
#include "sample_comm_isp.h"
#include "sample_comm_vpss.h"
#include "sample_comm_cpm.h"
#include "sample_comm_venc.h"

#include "mpi_cpm.h"
#include "mpi_vb.h"
#include "soft_line.h"

typedef	struct{
	TS_S32	color[2];//	YUV_BLUE;
}sample_cpm_param_s;

typedef	struct{
	CPM_GRP		group;		// for test
	TS_CHAR		name[32];	// for test
	TS_U32	loop_count[2];
}sample_cpm_result_s;

typedef	struct{
	CPM_GRP				group;
	TS_CHAR				name[32];
	sample_cpm_param_s	param;
	sample_cpm_result_s	result;
}sample_cpm_handle_s;

/******************************************************************************
 * function : show usage
 ******************************************************************************/
void SAMPLE_CPM_Usage(char *sPrgNm)
{
	printf("Tips:\n");
	printf("  Press Ctrl+C to exit.\n");
}

TS_S32  SAMPLE_CPM_DRAW_BySoft(VIDEO_FRAME_INFO_S *in,	TS_S32 color)
{
	TS_U32 width = in->stVFrame.u32Width;
	TS_U32 height = in->stVFrame.u32Height;

    unsigned char * YuvBuf = (unsigned char *)(TS_UL)(in->stVFrame.u64VirAddr[0]);
    RECT rect = {0};

	rect.left = 100;
	rect.top = 100;
	rect.right = 200;
	rect.bottom = 200;

	YUV_Draw_Rect(YuvBuf, width, height, 12, &rect, color, 5);

    return TS_SUCCESS;
}

TS_S32  SAMPLE_CPM_HANDLE_Init(TS_VOID **pHandle)
{
	sample_cpm_handle_s * pCpmHandle = TS_NULL;

	pCpmHandle = (sample_cpm_handle_s *)malloc(sizeof(sample_cpm_handle_s));
	if(!pCpmHandle){
		SAMPLE_PRT("malloc faild \n");
		return TS_FAILURE;
	}

	SAMPLE_PRT("malloc success\n");
	pCpmHandle->param.color[0] = YUV_BLUE;
	pCpmHandle->param.color[1] = YUV_RED;
	sprintf(pCpmHandle->name, "cpm test");

	* pHandle = pCpmHandle;

    return TS_SUCCESS;
}

TS_VOID SAMPLE_CPM_HANDLE_Exit(TS_VOID *pHandle)
{
	if(pHandle){
		free(pHandle);
		SAMPLE_PRT("free success\n");
	}
	else{
		SAMPLE_PRT("double free\n");
	}
    return;
}

TS_S32 SAMPLE_CPM_VI_Init( SAMPLE_VI_CONFIG_S *pstViConfig, TS_BOOL bLowDelay)
{
    TS_S32              s32Ret;
    VB_CONFIG_S 		stVbConf;

	stVbConf.astCommPool[0].u64BlkSize   = 1024;
	stVbConf.astCommPool[0].u32BlkCnt	  = 1;
	stVbConf.u32MaxPoolCnt = 1;

	s32Ret = SAMPLE_COMM_SYS_Init(&stVbConf);
    if (TS_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("SAMPLE_COMM_SYS_GetPicSize failed!\n");
        return s32Ret;
    }

    s32Ret = SAMPLE_COMM_VI_StartVi(pstViConfig);
    if (TS_SUCCESS != s32Ret)
    {
        SAMPLE_COMM_SYS_Exit();
        SAMPLE_PRT("SAMPLE_COMM_VI_StartVi failed with %d!\n", s32Ret);
        return s32Ret;
    }

    return TS_SUCCESS;
}

TS_S32 SAMPLE_CPM_VPSS_Init(VPSS_GRP VpssGrp, PIXEL_FORMAT_E enPixelFormat, SIZE_S * pPipeSize, SIZE_S * pChnlSize, TS_S32 chnl_num)
{
    TS_S32 i;
    TS_S32 s32Ret;
    VPSS_GRP_ATTR_S stVpssGrpAttr;
    VPSS_CHN_ATTR_S stVpssChnAttr[4];

	stVpssGrpAttr.enGrpMode = VPSS_GRP_MODE_STREAM;
    stVpssGrpAttr.enDynamicRange = DYNAMIC_RANGE_SDR8;
    stVpssGrpAttr.enPixelFormat  = enPixelFormat;
    stVpssGrpAttr.u32MaxW        = pPipeSize->u32Width;
    stVpssGrpAttr.u32MaxH        = pPipeSize->u32Height;
    stVpssGrpAttr.stFrameRate.s32SrcFrameRate = -1;
    stVpssGrpAttr.stFrameRate.s32DstFrameRate = -1;

    for(i = 0; i < chnl_num; i ++)
    {
    	memset(&stVpssChnAttr[i], 0, sizeof(VPSS_CHN_ATTR_S));
		stVpssChnAttr[i].u32Width					  = pChnlSize[i].u32Width;
		stVpssChnAttr[i].u32Height					  = pChnlSize[i].u32Height;
		stVpssChnAttr[i].enChnMode					  = VPSS_CHN_MODE_USER;
		stVpssChnAttr[i].enCompressMode 			  = COMPRESS_MODE_NONE;
		stVpssChnAttr[i].enDynamicRange 			  = DYNAMIC_RANGE_SDR8;
		stVpssChnAttr[i].enVideoFormat				  = VIDEO_FORMAT_LINEAR;
		stVpssChnAttr[i].enPixelFormat				  = enPixelFormat;
		stVpssChnAttr[i].stFrameRate.s32SrcFrameRate  = -1;
		stVpssChnAttr[i].stFrameRate.s32DstFrameRate  = -1;
		stVpssChnAttr[i].u32Depth					  = 3;
		stVpssChnAttr[i].bMirror						= TS_FALSE;
		stVpssChnAttr[i].bFlip							= TS_FALSE;
		stVpssChnAttr[i].enVideoFormat					= VIDEO_FORMAT_LINEAR;
		stVpssChnAttr[i].stAspectRatio.enMode			= ASPECT_RATIO_NONE;
		stVpssChnAttr[i].u32MaxW						= pChnlSize[i].u32Width;
		stVpssChnAttr[i].u32MaxH						= pChnlSize[i].u32Height;
		stVpssChnAttr[i].u32MemCount 					= 1;
		stVpssChnAttr[i].bVpuLoop						= TS_FALSE;
    }

    s32Ret = SAMPLE_COMM_VPSS_Start(VpssGrp, &stVpssGrpAttr,  stVpssChnAttr, chnl_num);
    if(s32Ret != TS_SUCCESS)
    {
        SAMPLE_PRT("start VPSS fail for %#x!\n", s32Ret);
    }
    return s32Ret;
}

TS_S32  SAMPLE_CPM_HANDLE_Process(TS_VOID *pHandle, TS_VOID **in, TS_VOID **out)
{
	sample_cpm_handle_s * pCpmHandle = (sample_cpm_handle_s *)pHandle;
	TS_S32 i;

	CHECK_NULL_PTR(in);
    CHECK_NULL_PTR(*in);
    CHECK_NULL_PTR(out);
    CHECK_NULL_PTR(*out);

	for(i = 0; i < 2; i ++){
		VIDEO_FRAME_INFO_S *bufinfo = (VIDEO_FRAME_INFO_S *)in[i];

		if(bufinfo){
			//SAMPLE_PRT("hjh, cpmPipe[%d]: poolId=%d, paddr=%llx\n", i, bufinfo->u32PoolId, bufinfo->stVFrame.u64PhyAddr[0]);
			TS_MPI_VB_DupBlock_UID(bufinfo->u32PoolId, bufinfo->stVFrame.u64PhyAddr[0], VB_UID_CPM);
		}
		else{
			//SAMPLE_PRT("hjh, cpmPipe[%d]: no buffer\n", i);
		}

		SAMPLE_CPM_DRAW_BySoft(bufinfo, pCpmHandle->param.color[i]);
		memcpy(out[i], in[i], sizeof(VIDEO_FRAME_INFO_S));

		pCpmHandle->result.loop_count[i] ++;
	}

    return TS_SUCCESS;
}

TS_S32 SAMPLE_CPM_HANDLE_SetParam(TS_VOID *pHandle, TS_VOID *pParam)
{
	sample_cpm_handle_s	*pCpmHandle = (sample_cpm_handle_s *)pHandle;

	memcpy(&pCpmHandle->param, pParam, sizeof(sample_cpm_param_s));

    SAMPLE_PRT("cpm set param \n");
    return TS_SUCCESS;
}

TS_S32  SAMPLE_CPM_HANDLE_GetParam(TS_VOID *pHandle, TS_VOID *pParam)
{
	sample_cpm_handle_s	*pCpmHandle = (sample_cpm_handle_s *)pHandle;

	memcpy(pParam, &pCpmHandle->param, sizeof(sample_cpm_param_s));

    SAMPLE_PRT("cpm get param \n");
    return TS_SUCCESS;
}

TS_S32  SAMPLE_CPM_HANDLE_GetResult(TS_VOID *pHandle, TS_VOID *pResult)
{
	sample_cpm_handle_s	*pCpmHandle = (sample_cpm_handle_s *)pHandle;

	pCpmHandle->result.group = pCpmHandle->group;
	strcpy(pCpmHandle->result.name, pCpmHandle->name);

	memcpy(pResult, &pCpmHandle->result, sizeof(sample_cpm_result_s));

    SAMPLE_PRT("cpm get result \n");

    return TS_SUCCESS;
}

TS_S32  SAMPLE_CPM_HANDLE_ConfigCpmAttr(TS_VOID *pHandle, CPM_GRP_ATTR_S *pCpmAttr)
{
	sample_cpm_handle_s	*pCpmHandle = (sample_cpm_handle_s *)pHandle;

	pCpmHandle->group = pCpmAttr->u32GrpId;

    SAMPLE_PRT("cpm config\n");

    return TS_SUCCESS;
}

TS_S32 SAMPLE_CPM_Double_Chnl()
{
	TS_S32			s32Ret, i;
	PIC_SIZE_E		enSize = PIC_1080P;
	DATA_BITWIDTH_E	bit_width = DATA_BITWIDTH_8;
	ISP_BAYER_FORMAT_E  enBayer = E_BAYER_GRBG;
	TS_FLOAT		maxFps = 15;

	TS_BOOL 		bLowDelay = TS_TRUE;
	VI_PIPE 		ViPipe = 0;
	SAMPLE_VI_CONFIG_S stViConfig = {0};
	SIZE_S			stSize_vipipe;

	VPSS_GRP		VpssGrp = 0;
	PIXEL_FORMAT_E	enPixelFmt = PIXEL_FORMAT_NV_12;
	SIZE_S			stSize_vpssChnl[2];
	TS_S32			VpssChnlNum = 2;

    CPM_GRP         CPMGrp = 0;
    TS_S32          u32CpmPipeNUm = 2;
    TS_S32          u32CpmChnNum  = 2;
	CPM_GRP_ATTR_S stCpmGrpAttr = {0};
	CPM_Handle_S stCPMHandle = {0};
	sample_cpm_result_s cpmResult;

	VENC_CHN		VencChn[2]	= {0, 1};
	TS_U32			u32Profile[2] = {0, 0};
	PAYLOAD_TYPE_E	enPayLoad[2]  = {PT_H264, PT_H264};
	VENC_GOP_MODE_E enGopMode;
	VENC_GOP_ATTR_S stGopAttr;
	SAMPLE_RC_E 	enRcMode = SAMPLE_RC_CBR;
	ALL_OPT_t opts = {0};

	SAMPLE_COMM_SYS_GetPicSize(enSize, &stSize_vipipe);

	stViConfig.s32WorkingViNum		 = 1;
	for(i = 0; i < stViConfig.s32WorkingViNum; i ++){
		SAMPLE_PIPE_INFO_S * pstPipeInfo = &stViConfig.astViInfo[i].stPipeInfo;

		pstPipeInfo->aPipe		= i;
		pstPipeInfo->enBitWid	= bit_width;
		pstPipeInfo->enBayer	= enBayer;
		pstPipeInfo->width		= stSize_vipipe.u32Width;
		pstPipeInfo->height		= stSize_vipipe.u32Height;
		pstPipeInfo->frameRate	= maxFps;
		pstPipeInfo->enWdrMode	= WDR_MODE_NONE;
		pstPipeInfo->bIspByFly	= TS_FALSE;
		pstPipeInfo->bDynFpsSync= TS_FALSE;
		if(TS_TRUE == bLowDelay){
			pstPipeInfo->enMastPipeMode = VI_ONLINE_VPSS_ONLINE;
			pstPipeInfo->enPixFmt	= PIXEL_FORMAT_RGB_888;
		}
		else{
			SAMPLE_CHN_INFO_S * pstChnInfo = &stViConfig.astViInfo[i].stChnInfo;
			
			pstPipeInfo->enMastPipeMode = VI_ONLINE_VPSS_OFFLINE;
			pstPipeInfo->enPixFmt	= PIXEL_FORMAT_NV_12;
			
			pstChnInfo->ViChn[0]	= 0;
			pstChnInfo->width[0]	= stSize_vipipe.u32Width;
			pstChnInfo->height[0]	= stSize_vipipe.u32Height;
			pstChnInfo->validChnlNum= 1;
			pstChnInfo->enPixFormat = PIXEL_FORMAT_NV_12;
		}

	}

	s32Ret = SAMPLE_CPM_VI_Init(&stViConfig, bLowDelay);
	if(s32Ret != TS_SUCCESS){
		SAMPLE_PRT("Init VI err for %#x!\n", s32Ret);
		return TS_FAILURE;
	}

	stSize_vpssChnl[0].u32Width 	= stSize_vipipe.u32Width;
	stSize_vpssChnl[0].u32Height	= stSize_vipipe.u32Height;
	stSize_vpssChnl[1].u32Width 	= stSize_vipipe.u32Width;
	stSize_vpssChnl[1].u32Height	= stSize_vipipe.u32Height;
	s32Ret = SAMPLE_CPM_VPSS_Init(VpssGrp, enPixelFmt, &stSize_vipipe, stSize_vpssChnl, VpssChnlNum);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Init VPSS group[%d] err for %#x!\n", VpssGrp, s32Ret);
		goto EXIT_VI_STOP;
	}
	SAMPLE_PRT("Init VPSS group[%d] success!\n", VpssGrp);

	if (TS_SUCCESS != TS_MPI_VPSS_Start_Camera()) {
		SAMPLE_PRT("TS_MPI_VPSS_Start_Camera fail !\n");
		goto EXIT_VI_STOP;
	}

	if(TS_FALSE == bLowDelay){
		s32Ret = SAMPLE_COMM_VI_Bind_VPSS(ViPipe, 0, VpssGrp);
		if(s32Ret != TS_SUCCESS)
		{
			SAMPLE_PRT("VI Bind VPSS err for %#x!\n", s32Ret);
			goto EXIT_VPSS_STOP;
		}
	}
	else {
		SAMPLE_PRT("do NOT need VI Bind VPSS \n");
	}

   stCpmGrpAttr.u32GrpId	   = CPMGrp;
   stCpmGrpAttr.u32PipeNum	   = u32CpmPipeNUm;
   stCpmGrpAttr.u32ChnNum	   = u32CpmChnNum;
   stCpmGrpAttr.u32Interval    = 1;
   stCpmGrpAttr.bSyncPipe	   = TS_FALSE;
   stCpmGrpAttr.stChnAttr[0].u32Width	   = stSize_vipipe.u32Width;
   stCpmGrpAttr.stChnAttr[0].u32Height	   = stSize_vipipe.u32Height;
   stCpmGrpAttr.stChnAttr[0].enPixelFormat = PIXEL_FORMAT_NV_12;
   stCpmGrpAttr.stChnAttr[1].u32Width	   = stSize_vipipe.u32Width;
   stCpmGrpAttr.stChnAttr[1].u32Height	   = stSize_vipipe.u32Height;
   stCpmGrpAttr.stChnAttr[1].enPixelFormat = PIXEL_FORMAT_NV_12;

   stCPMHandle.s32PipeNum	   = u32CpmPipeNUm;
   stCPMHandle.stPipeAttr[0].u32Width	   = stSize_vipipe.u32Width;
   stCPMHandle.stPipeAttr[0].u32Height	   = stSize_vipipe.u32Height;
   stCPMHandle.stPipeAttr[0].enPixelFormat = PIXEL_FORMAT_NV_12;

   stCPMHandle.stPipeAttr[1].u32Width	   = stSize_vipipe.u32Width;
   stCPMHandle.stPipeAttr[1].u32Height	   = stSize_vipipe.u32Height;
   stCPMHandle.stPipeAttr[1].enPixelFormat = PIXEL_FORMAT_NV_12;

   stCPMHandle.init = SAMPLE_CPM_HANDLE_Init;
   stCPMHandle.exit = SAMPLE_CPM_HANDLE_Exit;
   stCPMHandle.process = SAMPLE_CPM_HANDLE_Process;
   stCPMHandle.set_param = SAMPLE_CPM_HANDLE_SetParam;
   stCPMHandle.get_param = SAMPLE_CPM_HANDLE_GetParam;
   stCPMHandle.get_result = SAMPLE_CPM_HANDLE_GetResult;
   stCPMHandle.release_result = SAMPLE_CPM_HANDLE_GetResult;
   stCPMHandle.config_cpm_attr = SAMPLE_CPM_HANDLE_ConfigCpmAttr;

   /*start cpm*/
   s32Ret = SAMPLE_COMM_CPM_Start(CPMGrp, &stCpmGrpAttr, &stCPMHandle);
   if (TS_SUCCESS != s32Ret)
   {
	   SAMPLE_PRT("SAMPLE_COMM_CPM_Start failed for %#x!\n", s32Ret);
	   goto EXIT_VENC_H265_STOP;
   }

   for(i = 0; i < u32CpmPipeNUm; i ++){
	   s32Ret = SAMPLE_COMM_VPSS_Bind_CPM(VpssGrp, i, CPMGrp, i);
	   if (TS_SUCCESS != s32Ret)
	   {
		   SAMPLE_PRT("SAMPLE_COMM_VPSS_Bind_CPM failed for %#x!\n", s32Ret);
		   goto EXIT_VENC_H265_STOP;
	   }
	   SAMPLE_PRT("vpss bind cpm success, [%d,%d ---> %d,%d]\n",
		   VpssGrp, i, CPMGrp, i);
   }

   /******************************************
	start stream venc
	******************************************/
	enGopMode = VENC_GOPMODE_NORMALP;

	s32Ret = SAMPLE_COMM_VENC_GetGopAttr(enGopMode,&stGopAttr);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Venc Get GopAttr for %#x!\n", s32Ret);
		goto EXIT_VI_VPSS_UNBIND;
	}

	for(i = 0; i < u32CpmChnNum; i ++){
		s32Ret = SAMPLE_COMM_VENC_Start(VencChn[i], enPayLoad[i], enSize, maxFps, enRcMode,u32Profile[i], &stGopAttr);
		if (TS_SUCCESS != s32Ret)
		{
			SAMPLE_PRT("venc[%d] : Venc Start failed for %#x!\n", VencChn[i], s32Ret);
			goto EXIT_VI_VPSS_UNBIND;
		}

		s32Ret = SAMPLE_COMM_CPM_Bind_VENC(CPMGrp, i, VencChn[i]);
		if (TS_SUCCESS != s32Ret)
		{
			SAMPLE_PRT("SAMPLE_COMM_CPM_Bind_VENC failed for %#x!\n", s32Ret);
			goto EXIT_VENC_H265_STOP;
		}
	}

	/******************************************
	 stream save process
	******************************************/
	SAMPLE_VENC_CONSUME_TYPE type = SAMPLE_VENC_RTSP;
	s32Ret = SAMPLE_COMM_VENC_StartGetStreamV2(VencChn, u32CpmChnNum, type);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Start Venc failed!\n");
		goto EXIT_VENC_H265_STOP;
	}

	TS_S32 	check_count = 0;
	do{
		sample_cpm_param_s cpmParam = {0};
		TS_MPI_CPM_GetParam(CPMGrp, &cpmParam);
		cpmParam.color[0] = check_count % 2 ? YUV_BLUE : YUV_RED;
		cpmParam.color[1] = check_count % 2 ? YUV_RED : YUV_BLUE;
		TS_MPI_CPM_SetParam(CPMGrp, &cpmParam);

		TS_MPI_CPM_GetResult(CPMGrp, &cpmResult);
		check_count ++;
		SAMPLE_PRT("check[%d] : cpmGrp[%d][%s] result=[%d,%d]\n", check_count,
			cpmResult.group, cpmResult.name,
			cpmResult.loop_count[0], cpmResult.loop_count[1]);

		sleep(5);
	}while(!SAMPLE_COMM_SYS_bNEED_STOP());

	SAMPLE_COMM_SYS_LOOP_AND_WAIT(&opts);

	/******************************************
	 exit process
	******************************************/
	SAMPLE_COMM_VENC_StopGetStream();
	SAMPLE_PRT("\nStart Exiting\n");

EXIT_VENC_H265_STOP:
	for(i = 0; i <  u32CpmChnNum; i ++){
		SAMPLE_COMM_CPM_UnBind_VENC(CPMGrp, i, VencChn[i]);
		SAMPLE_COMM_VENC_Stop(VencChn[i]);
	}
EXIT_VI_VPSS_UNBIND:

	if(TS_FALSE == bLowDelay){
		SAMPLE_COMM_VI_UnBind_VPSS(ViPipe, 0, VpssGrp);
	}
	else{
		SAMPLE_PRT("do NOT need unbind vi and vpss\n");
	}
	for(i = 0; i <	u32CpmPipeNUm; i ++){
		SAMPLE_COMM_VPSS_UnBind_CPM(VpssGrp, i, CPMGrp, i);
	}
	SAMPLE_COMM_CPM_Stop(CPMGrp);
EXIT_VI_STOP:
	SAMPLE_COMM_VI_StopVi(&stViConfig);
EXIT_VPSS_STOP:
	SAMPLE_COMM_VPSS_Stop(VpssGrp, VpssChnlNum);
	SAMPLE_COMM_SYS_Exit();

	return s32Ret;
}

/******************************************************************************
 * function    : main()
 * Description : main
 ******************************************************************************/
int main(int argc, char *argv[])
{
	TS_S32 s32Ret = TS_FAILURE;

	if (argc > 1){
		if(strstr(argv[1], "--help")){
			SAMPLE_CPM_Usage(argv[0]);
			return TS_SUCCESS;
		}
		else{
			SAMPLE_PRT("invalid param\n");
			return TS_FAILURE;
		}
	}

	SAMPLE_COMM_SYS_ShowVersion(argv[0]);

    signal(SIGINT, SAMPLE_COMM_SYS_HandleSig);
    signal(SIGTERM, SAMPLE_COMM_SYS_HandleSig);

	s32Ret = SAMPLE_CPM_Double_Chnl();

	if (TS_SUCCESS == s32Ret)
		SAMPLE_PRT("program exit normally!\n");
	else
		SAMPLE_PRT("program exit abnormally!\n");

	return s32Ret;
}
