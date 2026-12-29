
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <errno.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <sys/types.h>

#include <getopt.h>//getopt_long,optarg...

#include "sample_comm_base.h"
#include "sample_comm_util.h"
#include "sample_comm_sys.h"
#include "sample_comm_vi.h"
#include "sample_comm_isp.h"
#include "sample_comm_vpss.h"
#include "sample_comm_venc.h"
#include "RtspServerApp.h"

#define echo_sysfs(x, y) system("echo \"" y "\" > \"" x "\"")
#define SAMPLE_VPSS_GRP_NUM_ONE 1
#define SAMPLE_VPSS_CHN_NUM_ONE 1
#define SAMPLE_VPSS_CHN_NUM_TWO 2
#define SAMPLE_VENC_CHN_NUM_ONE 1
#define SAMPLE_VENC_CHN_NUM_TWO 2
#define	SAMPLE_VENC_CAM_NUM	2

/******************************************************************************
* function : show usage
******************************************************************************/
void SAMPLE_VPSS_Usage(char* sPrgNm)
{
	printf("Tips:\n");
	printf("  Press Ctrl+C to exit.\n");
	printf("sample_vpss 0 --ldc			function: Lens distortion correction function; Press Ctrl+C to exit.\n");
	printf("sample_vpss 0 --spread		function: Spread correction function; Press Ctrl+C to exit.\n");
	printf("sample_vpss 1				function: Vpss crop function; Press Ctrl+C to exit.\n");
	printf("sample_vpss 2				function: Vpss lba function; Press Ctrl+C to exit.\n");
	printf("sample_vpss 3				function: Vpss draw box function; Press Ctrl+C to exit.\n");
	printf("sample_vpss 4				function: Crop first and then enlarge ; Press Ctrl+C to exit.\n");
	printf("sample_vpss 5				function: Crop first and then shrink ; Press Ctrl+C to exit.\n");

    return;
}

TS_S32 SAMPLE_VENC_VI_Init( SAMPLE_VI_CONFIG_S *pstViConfig)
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

TS_S32 SAMPLE_VENC_VPSS_Init(VPSS_GRP VpssGrp, SIZE_S * pPipeSize, SIZE_S * pChnlSize, TS_S32 * pMemCount, TS_S32 chnl_num)
{
    TS_S32 s32Ret = TS_FAILURE;
    VPSS_GRP_ATTR_S stVpssGrpAttr;
    VPSS_CHN_ATTR_S stVpssChnAttr[4];

	stVpssGrpAttr.enGrpMode = VPSS_GRP_MODE_STREAM;
    stVpssGrpAttr.enDynamicRange = DYNAMIC_RANGE_SDR8;
    stVpssGrpAttr.enPixelFormat  = PIXEL_FORMAT_NV_12;
    stVpssGrpAttr.u32MaxW        = pPipeSize->u32Width;
    stVpssGrpAttr.u32MaxH        = pPipeSize->u32Height;
    stVpssGrpAttr.stFrameRate.s32SrcFrameRate = -1;
    stVpssGrpAttr.stFrameRate.s32DstFrameRate = -1;

    for(TS_S32 i = 0; i < chnl_num; i ++)
    {
    	memset(&stVpssChnAttr[i], 0, sizeof(VPSS_CHN_ATTR_S));
		stVpssChnAttr[i].u32Width					  = pChnlSize[i].u32Width;
		stVpssChnAttr[i].u32Height					  = pChnlSize[i].u32Height;
		stVpssChnAttr[i].enChnMode					  = VPSS_CHN_MODE_USER;
		stVpssChnAttr[i].enCompressMode 			  = COMPRESS_MODE_NONE;
		stVpssChnAttr[i].enDynamicRange 			  = DYNAMIC_RANGE_SDR8;
		stVpssChnAttr[i].enVideoFormat				  = VIDEO_FORMAT_LINEAR;
		stVpssChnAttr[i].enPixelFormat				  = PIXEL_FORMAT_NV_12;
		stVpssChnAttr[i].stFrameRate.s32SrcFrameRate  = -1;
		stVpssChnAttr[i].stFrameRate.s32DstFrameRate  = -1;
		stVpssChnAttr[i].u32Depth					  = 3;
		stVpssChnAttr[i].bMirror						= TS_FALSE;
		stVpssChnAttr[i].bFlip							= TS_FALSE;
		stVpssChnAttr[i].enVideoFormat					= VIDEO_FORMAT_LINEAR;
		stVpssChnAttr[i].stAspectRatio.enMode			= ASPECT_RATIO_NONE;
		stVpssChnAttr[i].u32MaxW						= pChnlSize[i].u32Width;
		stVpssChnAttr[i].u32MaxH						= pChnlSize[i].u32Height;
		stVpssChnAttr[i].u32MemCount 					= pMemCount ? pMemCount[i] : 1;
		stVpssChnAttr[i].bVpuLoop						= TS_FALSE;
    }

    s32Ret = SAMPLE_COMM_VPSS_Start(VpssGrp, &stVpssGrpAttr,  stVpssChnAttr, chnl_num);
    if(s32Ret != TS_SUCCESS)
    {
        SAMPLE_PRT("start VPSS fail for %#x!\n", s32Ret);
    }
    return s32Ret;
}

TS_S32 SAMPLE_VENC_VPSS_Init_Crop(VPSS_GRP VpssGrp, SIZE_S * pPipeSize, SIZE_S * pChnlSize, TS_S32 * pMemCount, TS_S32 chnl_num)
{
    TS_S32 s32Ret = TS_FAILURE;
    VPSS_GRP_ATTR_S stVpssGrpAttr;
    VPSS_CHN_ATTR_S stVpssChnAttr[4];
	TS_S32          index = 1;

	stVpssGrpAttr.enGrpMode = VPSS_GRP_MODE_STREAM;
    stVpssGrpAttr.enDynamicRange = DYNAMIC_RANGE_SDR8;
    stVpssGrpAttr.enPixelFormat  = PIXEL_FORMAT_NV_12;
    stVpssGrpAttr.u32MaxW        = pPipeSize->u32Width;
    stVpssGrpAttr.u32MaxH        = pPipeSize->u32Height;
    stVpssGrpAttr.stFrameRate.s32SrcFrameRate = -1;
    stVpssGrpAttr.stFrameRate.s32DstFrameRate = -1;

    for(TS_S32 i = index; i < chnl_num+1; i ++)
    {
    	memset(&stVpssChnAttr[i], 0, sizeof(VPSS_CHN_ATTR_S));
		stVpssChnAttr[i].u32Width					  = pChnlSize[0].u32Width;
		stVpssChnAttr[i].u32Height					  = pChnlSize[0].u32Height;
		stVpssChnAttr[i].enChnMode					  = VPSS_CHN_MODE_USER;
		stVpssChnAttr[i].enCompressMode 			  = COMPRESS_MODE_NONE;
		stVpssChnAttr[i].enDynamicRange 			  = DYNAMIC_RANGE_SDR8;
		stVpssChnAttr[i].enVideoFormat				  = VIDEO_FORMAT_LINEAR;
		stVpssChnAttr[i].enPixelFormat				  = PIXEL_FORMAT_NV_12;
		stVpssChnAttr[i].stFrameRate.s32SrcFrameRate  = -1;
		stVpssChnAttr[i].stFrameRate.s32DstFrameRate  = -1;
		stVpssChnAttr[i].u32Depth					  = 3;
		stVpssChnAttr[i].bMirror						= TS_FALSE;
		stVpssChnAttr[i].bFlip							= TS_FALSE;
		stVpssChnAttr[i].enVideoFormat					= VIDEO_FORMAT_LINEAR;
		stVpssChnAttr[i].stAspectRatio.enMode			= ASPECT_RATIO_NONE;
		stVpssChnAttr[i].u32MaxW						= pChnlSize[0].u32Width;
		stVpssChnAttr[i].u32MaxH						= pChnlSize[0].u32Height;
		stVpssChnAttr[i].u32MemCount 					= 1;//pMemCount ? pMemCount[i] : 1;
		stVpssChnAttr[i].bVpuLoop						= TS_FALSE;
    }

	s32Ret = SAMPLE_COMM_VPSS_Start_Index(VpssGrp, &stVpssGrpAttr,  stVpssChnAttr,chnl_num+index,index);
    if(s32Ret != TS_SUCCESS)
    {
        SAMPLE_PRT("start VPSS fail for %#x!\n", s32Ret);
    }

    return s32Ret;
}

TS_S32 SAMPLE_VENC_VPSS_Init_Lba(VPSS_GRP VpssGrp, SIZE_S * pPipeSize, SIZE_S * pChnlSize, TS_S32 * pMemCount, TS_S32 chnl_num,TS_S32 padding_w)
{
    TS_S32 s32Ret = TS_FAILURE;
    VPSS_GRP_ATTR_S stVpssGrpAttr;
    VPSS_CHN_ATTR_S stVpssChnAttr[4];

	stVpssGrpAttr.enGrpMode = VPSS_GRP_MODE_STREAM;
    stVpssGrpAttr.enDynamicRange = DYNAMIC_RANGE_SDR8;
    stVpssGrpAttr.enPixelFormat  = PIXEL_FORMAT_NV_12;
    stVpssGrpAttr.u32MaxW        = pPipeSize->u32Width;
    stVpssGrpAttr.u32MaxH        = pPipeSize->u32Height;
    stVpssGrpAttr.stFrameRate.s32SrcFrameRate = -1;
    stVpssGrpAttr.stFrameRate.s32DstFrameRate = -1;

    for(TS_S32 i = 0; i < chnl_num; i ++)
    {
    	memset(&stVpssChnAttr[i], 0, sizeof(VPSS_CHN_ATTR_S));
		stVpssChnAttr[i].u32Width					  = pChnlSize[i].u32Width+padding_w;
		stVpssChnAttr[i].u32Height					  = pChnlSize[i].u32Height;
		stVpssChnAttr[i].enChnMode					  = VPSS_CHN_MODE_USER;
		stVpssChnAttr[i].enCompressMode 			  = COMPRESS_MODE_NONE;
		stVpssChnAttr[i].enDynamicRange 			  = DYNAMIC_RANGE_SDR8;
		stVpssChnAttr[i].enVideoFormat				  = VIDEO_FORMAT_LINEAR;
		stVpssChnAttr[i].enPixelFormat				  = PIXEL_FORMAT_NV_12;
		stVpssChnAttr[i].stFrameRate.s32SrcFrameRate  = -1;
		stVpssChnAttr[i].stFrameRate.s32DstFrameRate  = -1;
		stVpssChnAttr[i].u32Depth					  = 3;
		stVpssChnAttr[i].bMirror						= TS_FALSE;
		stVpssChnAttr[i].bFlip							= TS_FALSE;
		stVpssChnAttr[i].enVideoFormat					= VIDEO_FORMAT_LINEAR;
		stVpssChnAttr[i].stAspectRatio.enMode			= ASPECT_RATIO_NONE;
		stVpssChnAttr[i].u32MaxW						= pChnlSize[i].u32Width+padding_w;
		stVpssChnAttr[i].u32MaxH						= pChnlSize[i].u32Height;
		stVpssChnAttr[i].u32MemCount 					= pMemCount ? pMemCount[i] : 1;
		stVpssChnAttr[i].bVpuLoop						= TS_FALSE;

		stVpssChnAttr[i].stAspectRatio.enMode = ASPECT_RATIO_MANUAL;
		stVpssChnAttr[i].stAspectRatio.u32BgColor = 0xffffff;

		stVpssChnAttr[i].stAspectRatio.stVideoRect.s32X = padding_w/2;
		stVpssChnAttr[i].stAspectRatio.stVideoRect.s32Y = 0;
		stVpssChnAttr[i].stAspectRatio.stVideoRect.u32Width = pChnlSize[i].u32Width;
		stVpssChnAttr[i].stAspectRatio.stVideoRect.u32Height = pChnlSize[i].u32Height;

    }

    s32Ret = SAMPLE_COMM_VPSS_Start(VpssGrp, &stVpssGrpAttr,  stVpssChnAttr, chnl_num);
    if(s32Ret != TS_SUCCESS)
    {
        SAMPLE_PRT("start VPSS fail for %#x!\n", s32Ret);
    }
    return s32Ret;
}

TS_S32 SAMPLE_VPSS_CROP_RESIZE(ALL_OPT_t * pOpts)
{
	TS_S32			s32Ret, i, j;
	TS_BOOL 		bVivpssOnline = pOpts->bValid_VivpssOnlie ? pOpts->vivpss_bOnline : TS_FALSE;

	TS_BOOL			bIspByfly = TS_FALSE;
	VI_PIPE 		ViPipe;
	SAMPLE_VI_CONFIG_S stViConfig = {0};
	SIZE_S			stSize_vipipe = {pOpts->vi.width_pipe, pOpts->vi.height_pipe};
	TS_S32			camNum = pOpts->camNum;

	VPSS_GRP		VpssGrp;
	SIZE_S			stSize_vpssChnl[VPSS_MAX_PHY_CHN_NUM];
	TS_S32			memCount_tbl[VPSS_MAX_PHY_CHN_NUM];
	TS_S32			VpssChnlNum = pOpts->vpss.chnl_count;

	VENC_CHN		VencChn[VENC_MAX_CHN_NUM];
	VENC_GOP_MODE_E enGopMode;
	VENC_GOP_ATTR_S stGopAttr;
	TS_S32			vencNum = 1;
	SAMPLE_VENC_CHNL_ATTR_S vencAttrs[VENC_MAX_CHN_NUM] = {0};
	ALL_OPT_t opts = {0};

	SAMPLE_PRT("camNum=%d, vpssChnlNum=%d, vipipeSize=[%d,%d]. ispByFly=%d, vivpssOnline=%d\n", camNum,	VpssChnlNum,
		stSize_vipipe.u32Width, stSize_vipipe.u32Height,
		bIspByfly, bVivpssOnline);

	for(i = 0; i < VpssChnlNum; i ++){
		stSize_vpssChnl[i].u32Width		= pOpts->vpss.chnl[i].width_out;
		stSize_vpssChnl[i].u32Height	= pOpts->vpss.chnl[i].height_out;
		memCount_tbl[i] = pOpts->vpss.chnl[i].bMemCountInit ? pOpts->vpss.chnl[i].memCount : 1;
		SAMPLE_PRT("vpssChnl[%d:%d] : wh=[%d,%d], memCount=%d\n", VpssChnlNum, i,
			stSize_vpssChnl[i].u32Width, stSize_vpssChnl[i].u32Height,
			memCount_tbl[i]);
	}

	for(i = 0; i < camNum; i ++){
		for(j = 0; j < VpssChnlNum; j ++){
			TS_U32 venc_idx = VpssChnlNum * i + j;
			SAMPLE_VENC_CHNL_ATTR_S * pVencAttr = &vencAttrs[venc_idx];

			VencChn[venc_idx] = venc_idx;
			pVencAttr->enType = pOpts->venc.chnl[venc_idx].pt_type;
			pVencAttr->u32FrameRate = pOpts->venc.chnl[venc_idx].framerate;
			pVencAttr->enRcMode = pOpts->venc.chnl[venc_idx].rc_type;
			pVencAttr->u32Profile = 0;
			pVencAttr->u32Bitrate = pOpts->venc.chnl[venc_idx].bitrate;
			pVencAttr->u32Gop = pOpts->venc.chnl[venc_idx].gop;
			enGopMode = VENC_GOPMODE_NORMALP;
		    s32Ret = SAMPLE_COMM_VENC_GetGopAttr(enGopMode,&stGopAttr);
			memcpy(&pVencAttr->stGopAttr, &stGopAttr, sizeof(stGopAttr));

			SAMPLE_COMM_SYS_GetPicSizeE(stSize_vpssChnl[j].u32Width, stSize_vpssChnl[j].u32Height, &pVencAttr->enSize);

			SAMPLE_PRT("venc[%d:%d] vpss[%d]: payload=%s@%d, rcMode=%s@%d, fps=%d, gop=%d, wh=[%d,%d], sizeE=%d\n", vencNum, venc_idx, j,
				pVencAttr->enType == PT_H265 ? "h265" : "otherPT", pVencAttr->enType,
				pVencAttr->enRcMode == SAMPLE_RC_CBR ? "cbr" : "otherRC", pVencAttr->enRcMode,
				pVencAttr->u32FrameRate,
				pVencAttr->u32Gop,
				stSize_vpssChnl[j].u32Width, stSize_vpssChnl[j].u32Height,
				pVencAttr->enSize);
		}
	}

	stViConfig.s32WorkingViNum		 = camNum;

	for(i = 0; i < camNum; i ++){
		SAMPLE_PIPE_INFO_S * pstPipeInfo = &stViConfig.astViInfo[i].stPipeInfo;
		SAMPLE_CHN_INFO_S * pstChnInfo = &stViConfig.astViInfo[i].stChnInfo;

		pstPipeInfo->aPipe		= i;
		pstPipeInfo->enBitWid	= pOpts->vi.bitwidth;
		pstPipeInfo->enBayer	= pOpts->vi.bayerformat;
		pstPipeInfo->width		= stSize_vipipe.u32Width;
		pstPipeInfo->height		= stSize_vipipe.u32Height;
		pstPipeInfo->frameRate	= pOpts->vi.fps;
		pstPipeInfo->enWdrMode	= pOpts->vi.wdr ? WDR_MODE_2To1_FRAME_FULL_RATE : WDR_MODE_NONE;
		pstPipeInfo->bIspByFly	= pOpts->vi.ispbyfly;
		if( TS_TRUE == pstPipeInfo->bIspByFly)
		{
			pstPipeInfo->bDynFpsSync = TS_TRUE;
		}
		else
		{
			pstPipeInfo->bDynFpsSync = TS_FALSE;
		}
		if(TS_TRUE == bVivpssOnline){
			pstPipeInfo->enMastPipeMode = VI_ONLINE_VPSS_ONLINE;
			pstPipeInfo->enPixFmt	= PIXEL_FORMAT_RGB_888;
		}
		else{
			pstPipeInfo->enMastPipeMode = VI_ONLINE_VPSS_OFFLINE;
			pstPipeInfo->enPixFmt	= PIXEL_FORMAT_NV_12;
		}

		pstChnInfo->ViChn[0]	= 0;
		pstChnInfo->width[0]	= stSize_vipipe.u32Width;
		pstChnInfo->height[0]	= stSize_vipipe.u32Height;
		pstChnInfo->validChnlNum= 1;
		pstChnInfo->enPixFormat = PIXEL_FORMAT_NV_12;
	}

	if(TS_TRUE == bIspByfly){
		SAMPLE_PRT("do something when ispByFly\n");
		system("echo dsync_ms 30 >/proc/isp_stat");
	}

	s32Ret = SAMPLE_VENC_VI_Init(&stViConfig);
	if(s32Ret != TS_SUCCESS)
	{
		SAMPLE_PRT("Init VI err for %#x!\n", s32Ret);
		return TS_FAILURE;
	}

	for(i = 0; i < camNum; i ++){
		VpssGrp = i;
		s32Ret = SAMPLE_VENC_VPSS_Init(VpssGrp, &stSize_vipipe, stSize_vpssChnl, memCount_tbl, VpssChnlNum);
		if (TS_SUCCESS != s32Ret)
		{
			SAMPLE_PRT("Init VPSS group[%d] err for %#x!\n", VpssGrp, s32Ret);
			goto EXIT_VI_STOP;
		}
		SAMPLE_PRT("Init VPSS group[%d] success!\n", VpssGrp);
	}

	if (TS_SUCCESS != TS_MPI_VPSS_Start_Camera()) {
		SAMPLE_PRT("TS_MPI_VPSS_Start_Camera fail !\n");
	}

	if(TS_FALSE == bVivpssOnline){
		for(i = 0; i < camNum; i ++){
			ViPipe = i;
			VpssGrp = i;
			s32Ret = SAMPLE_COMM_VI_Bind_VPSS(ViPipe, 0, VpssGrp);
			if(s32Ret != TS_SUCCESS)
			{
				SAMPLE_PRT("VI Bind VPSS err for %#x!\n", s32Ret);
				goto EXIT_VPSS_STOP;
			}
		}
	}
	else {
		SAMPLE_PRT("do NOT need VI Bind VPSS \n");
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

	 for(i = 0; i < camNum; i ++){
		 for(j = 0; j < VpssChnlNum; j ++){
			 VENC_CHN vencIdx = VpssChnlNum * i + j;
			 s32Ret = SAMPLE_COMM_VENC_StartEx(VencChn[vencIdx], &vencAttrs[vencIdx]);
			 if (TS_SUCCESS != s32Ret)
			 {
				 SAMPLE_PRT("Venc Start failed for %#x!\n", s32Ret);
				 goto EXIT_VI_VPSS_UNBIND;
			 }

			 s32Ret = SAMPLE_COMM_VPSS_Bind_VENC(i, j, VencChn[vencIdx]);
			 if (TS_SUCCESS != s32Ret)
			 {
				 SAMPLE_PRT("Venc Get GopAttr failed for %#x!\n", s32Ret);
				 goto EXIT_VENC_H265_STOP;
			 }
		 }

	 }

	/******************************************
	 stream save process
	******************************************/
	SAMPLE_VENC_CONSUME_TYPE type = SAMPLE_VENC_RTSP;
	if(pOpts->bOutfileValid){
		SAMPLE_COMM_VENC_SetTestSavePath(pOpts->outfilePath);
		type = SAMPLE_VENC_BOTH;
	}
	s32Ret = SAMPLE_COMM_VENC_StartGetStreamV2(VencChn, vencNum, type);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Start Venc failed!\n");
		goto EXIT_VENC_H265_STOP;
	}

	//SAMPLE_COMM_VPSS_GrpCrop(0, 0, 0, 800, 800);

	// 退出
	SAMPLE_COMM_SYS_LOOP_AND_WAIT(&opts);

	/******************************************
	 exit process
	******************************************/
	gb_rtsp_server_stop();
	SAMPLE_COMM_VENC_StopGetStream();
	SAMPLE_PRT("\nStart Exiting\n");

EXIT_VENC_H265_STOP:
	for(i = 0; i <  camNum; i ++){
		for(j = 0; j < VpssChnlNum; j ++){
			VENC_CHN vencIdx = VpssChnlNum * i + j;
			SAMPLE_COMM_VPSS_UnBind_VENC(i, j, VencChn[vencIdx]);
			SAMPLE_COMM_VENC_Stop(VencChn[vencIdx]);
		}
	}
EXIT_VI_VPSS_UNBIND:

	if(TS_FALSE == bVivpssOnline){
		for(i = 0; i <	camNum; i ++){
			SAMPLE_COMM_VI_UnBind_VPSS(i, 0, i);
		}
	}
	else{
		SAMPLE_PRT("do NOT need unbind vi and vpss\n");
	}
EXIT_VI_STOP:
	SAMPLE_COMM_VI_StopVi(&stViConfig);
EXIT_VPSS_STOP:
	for(i = 0; i <  camNum; i ++){
		SAMPLE_COMM_VPSS_Stop(i, VpssChnlNum);
	}
	SAMPLE_COMM_SYS_Exit();

	return s32Ret;
}


TS_S32 SAMPLE_VPSS_CROP_RESIZE_EX(ALL_OPT_t * pOpts)
{
	TS_S32			s32Ret, i, j;
	TS_BOOL 		bVivpssOnline = pOpts->bValid_VivpssOnlie ? pOpts->vivpss_bOnline : TS_FALSE;

	TS_BOOL			bIspByfly = TS_FALSE;
	VI_PIPE 		ViPipe;
	SAMPLE_VI_CONFIG_S stViConfig = {0};
	SIZE_S			stSize_vipipe = {pOpts->vi.width_pipe, pOpts->vi.height_pipe};
	TS_S32			camNum = pOpts->camNum;

	VPSS_GRP		VpssGrp;
	SIZE_S			stSize_vpssChnl[VPSS_MAX_PHY_CHN_NUM];
	TS_S32			memCount_tbl[VPSS_MAX_PHY_CHN_NUM];
	TS_S32			VpssChnlNum = pOpts->vpss.chnl_count;

	VENC_CHN		VencChn[VENC_MAX_CHN_NUM];
	VENC_GOP_MODE_E enGopMode;
	VENC_GOP_ATTR_S stGopAttr;
	TS_S32			vencNum = 1;
	SAMPLE_VENC_CHNL_ATTR_S vencAttrs[VENC_MAX_CHN_NUM] = {0};
	ALL_OPT_t opts = {0};

	SAMPLE_PRT("camNum=%d, vpssChnlNum=%d, vipipeSize=[%d,%d]. ispByFly=%d, vivpssOnline=%d\n", camNum,	VpssChnlNum,
		stSize_vipipe.u32Width, stSize_vipipe.u32Height,
		bIspByfly, bVivpssOnline);

	for(i = 0; i < VpssChnlNum; i ++){
		stSize_vpssChnl[i].u32Width		= pOpts->vpss.chnl[i].width_out;
		stSize_vpssChnl[i].u32Height	= pOpts->vpss.chnl[i].height_out;
		memCount_tbl[i] = pOpts->vpss.chnl[i].bMemCountInit ? pOpts->vpss.chnl[i].memCount : 1;
		SAMPLE_PRT("vpssChnl[%d:%d] : wh=[%d,%d], memCount=%d\n", VpssChnlNum, i,
			stSize_vpssChnl[i].u32Width, stSize_vpssChnl[i].u32Height,
			memCount_tbl[i]);
	}

	for(i = 0; i < camNum; i ++){
		for(j = 0; j < VpssChnlNum; j ++){
			TS_U32 venc_idx = VpssChnlNum * i + j;
			SAMPLE_VENC_CHNL_ATTR_S * pVencAttr = &vencAttrs[venc_idx];

			VencChn[venc_idx] = venc_idx;
			pVencAttr->enType = pOpts->venc.chnl[venc_idx].pt_type;
			pVencAttr->u32FrameRate = pOpts->venc.chnl[venc_idx].framerate;
			pVencAttr->enRcMode = pOpts->venc.chnl[venc_idx].rc_type;
			pVencAttr->u32Profile = 0;
			pVencAttr->u32Bitrate = pOpts->venc.chnl[venc_idx].bitrate;
			pVencAttr->u32Gop = pOpts->venc.chnl[venc_idx].gop;
			enGopMode = VENC_GOPMODE_NORMALP;
		    s32Ret = SAMPLE_COMM_VENC_GetGopAttr(enGopMode,&stGopAttr);
			memcpy(&pVencAttr->stGopAttr, &stGopAttr, sizeof(stGopAttr));

			SAMPLE_COMM_SYS_GetPicSizeE(stSize_vpssChnl[j].u32Width, stSize_vpssChnl[j].u32Height, &pVencAttr->enSize);

			SAMPLE_PRT("venc[%d:%d] vpss[%d]: payload=%s@%d, rcMode=%s@%d, fps=%d, gop=%d, wh=[%d,%d], sizeE=%d\n", vencNum, venc_idx, j,
				pVencAttr->enType == PT_H265 ? "h265" : "otherPT", pVencAttr->enType,
				pVencAttr->enRcMode == SAMPLE_RC_CBR ? "cbr" : "otherRC", pVencAttr->enRcMode,
				pVencAttr->u32FrameRate,
				pVencAttr->u32Gop,
				stSize_vpssChnl[j].u32Width, stSize_vpssChnl[j].u32Height,
				pVencAttr->enSize);

			pVencAttr->enSize = PIC_USER;
			pVencAttr->u32Width = stSize_vpssChnl[j].u32Width;
			pVencAttr->u32Height = stSize_vpssChnl[j].u32Height;
		}
	}

	stViConfig.s32WorkingViNum		 = camNum;

	for(i = 0; i < camNum; i ++){
		SAMPLE_PIPE_INFO_S * pstPipeInfo = &stViConfig.astViInfo[i].stPipeInfo;
		SAMPLE_CHN_INFO_S * pstChnInfo = &stViConfig.astViInfo[i].stChnInfo;

		pstPipeInfo->aPipe		= i;
		pstPipeInfo->enBitWid	= pOpts->vi.bitwidth;
		pstPipeInfo->enBayer	= pOpts->vi.bayerformat;
		pstPipeInfo->width		= stSize_vipipe.u32Width;
		pstPipeInfo->height		= stSize_vipipe.u32Height;
		pstPipeInfo->frameRate	= pOpts->vi.fps;
		pstPipeInfo->enWdrMode	= pOpts->vi.wdr ? WDR_MODE_2To1_FRAME_FULL_RATE : WDR_MODE_NONE;
		pstPipeInfo->bIspByFly	= pOpts->vi.ispbyfly;
		if( TS_TRUE == pstPipeInfo->bIspByFly)
		{
			pstPipeInfo->bDynFpsSync = TS_TRUE;
		}
		else
		{
			pstPipeInfo->bDynFpsSync = TS_FALSE;
		}
		if(TS_TRUE == bVivpssOnline){
			pstPipeInfo->enMastPipeMode = VI_ONLINE_VPSS_ONLINE;
			pstPipeInfo->enPixFmt	= PIXEL_FORMAT_RGB_888;
		}
		else{
			pstPipeInfo->enMastPipeMode = VI_ONLINE_VPSS_OFFLINE;
			pstPipeInfo->enPixFmt	= PIXEL_FORMAT_NV_12;
		}

		pstChnInfo->ViChn[0]	= 0;
		pstChnInfo->width[0]	= stSize_vipipe.u32Width;
		pstChnInfo->height[0]	= stSize_vipipe.u32Height;
		pstChnInfo->validChnlNum= 1;
		pstChnInfo->enPixFormat = PIXEL_FORMAT_NV_12;
	}

	if(TS_TRUE == bIspByfly){
		SAMPLE_PRT("do something when ispByFly\n");
		system("echo dsync_ms 30 >/proc/isp_stat");
	}

	s32Ret = SAMPLE_VENC_VI_Init(&stViConfig);
	if(s32Ret != TS_SUCCESS)
	{
		SAMPLE_PRT("Init VI err for %#x!\n", s32Ret);
		return TS_FAILURE;
	}

	for(i = 0; i < camNum; i ++){
		VpssGrp = i;
		s32Ret = SAMPLE_VENC_VPSS_Init_Crop(VpssGrp, &stSize_vipipe, stSize_vpssChnl, memCount_tbl, VpssChnlNum);
		if (TS_SUCCESS != s32Ret)
		{
			SAMPLE_PRT("Init VPSS group[%d] err for %#x!\n", VpssGrp, s32Ret);
			goto EXIT_VI_STOP;
		}
		SAMPLE_PRT("Init VPSS group[%d] success!\n", VpssGrp);
	}

	if (TS_SUCCESS != TS_MPI_VPSS_Start_Camera()) {
		SAMPLE_PRT("TS_MPI_VPSS_Start_Camera fail !\n");
	}

	if(TS_FALSE == bVivpssOnline){
		for(i = 0; i < camNum; i ++){
			ViPipe = i;
			VpssGrp = i;
			s32Ret = SAMPLE_COMM_VI_Bind_VPSS(ViPipe, 0, VpssGrp);
			if(s32Ret != TS_SUCCESS)
			{
				SAMPLE_PRT("VI Bind VPSS err for %#x!\n", s32Ret);
				goto EXIT_VPSS_STOP;
			}
		}
	}
	else {
		SAMPLE_PRT("do NOT need VI Bind VPSS \n");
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

	 for(i = 0; i < camNum; i ++){
		 for(j = 0; j < VpssChnlNum; j ++){
			 VENC_CHN vencIdx = VpssChnlNum * i + j;
			 s32Ret = SAMPLE_COMM_VENC_StartEx(VencChn[vencIdx], &vencAttrs[vencIdx]);
			 if (TS_SUCCESS != s32Ret)
			 {
				 SAMPLE_PRT("Venc Start failed for %#x!\n", s32Ret);
				 goto EXIT_VI_VPSS_UNBIND;
			 }

			 s32Ret = SAMPLE_COMM_VPSS_Bind_VENC(i, j+1, VencChn[vencIdx]);
			 if (TS_SUCCESS != s32Ret)
			 {
				 SAMPLE_PRT("Venc Get GopAttr failed for %#x!\n", s32Ret);
				 goto EXIT_VENC_H265_STOP;
			 }
		 }

	 }

	/******************************************
	 stream save process
	******************************************/
	SAMPLE_VENC_CONSUME_TYPE type = SAMPLE_VENC_RTSP;
	if(pOpts->bOutfileValid){
		SAMPLE_COMM_VENC_SetTestSavePath(pOpts->outfilePath);
		type = SAMPLE_VENC_BOTH;
	}
	s32Ret = SAMPLE_COMM_VENC_StartGetStreamV2(VencChn, vencNum, type);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Start Venc failed!\n");
		goto EXIT_VENC_H265_STOP;
	}

	SAMPLE_COMM_VPSS_GrpCrop(0, 0, 0, 800, 800);
	//SAMPLE_COMM_VPSS_GrpCrop(1, 0, 0, 800, 800);

	// 退出
	SAMPLE_COMM_SYS_LOOP_AND_WAIT(&opts);

	/******************************************
	 exit process
	******************************************/
	gb_rtsp_server_stop();
	SAMPLE_COMM_VENC_StopGetStream();
	SAMPLE_PRT("\nStart Exiting\n");

EXIT_VENC_H265_STOP:
	for(i = 0; i <  camNum; i ++){
		for(j = 0; j < VpssChnlNum; j ++){
			VENC_CHN vencIdx = VpssChnlNum * i + j;
			SAMPLE_COMM_VPSS_UnBind_VENC(i, j+1, VencChn[vencIdx]);
			SAMPLE_COMM_VENC_Stop(VencChn[vencIdx]);
		}
	}
EXIT_VI_VPSS_UNBIND:

	if(TS_FALSE == bVivpssOnline){
		for(i = 0; i <	camNum; i ++){
			SAMPLE_COMM_VI_UnBind_VPSS(i, 0, i);
		}
	}
	else{
		SAMPLE_PRT("do NOT need unbind vi and vpss\n");
	}
EXIT_VI_STOP:
	SAMPLE_COMM_VI_StopVi(&stViConfig);
EXIT_VPSS_STOP:
	for(i = 0; i <  camNum; i ++){
		SAMPLE_COMM_VPSS_Stop(i, VpssChnlNum + 1);
	}
	SAMPLE_COMM_SYS_Exit();

	return s32Ret;
}


TS_S32 SAMPLE_VPSS_LBA(ALL_OPT_t * pOpts)
{
	TS_S32			s32Ret, i, j;
	TS_BOOL 		bVivpssOnline = pOpts->bValid_VivpssOnlie ? pOpts->vivpss_bOnline : TS_FALSE;

	TS_BOOL			bIspByfly = TS_FALSE;
	VI_PIPE 		ViPipe;
	SAMPLE_VI_CONFIG_S stViConfig = {0};
	SIZE_S			stSize_vipipe = {pOpts->vi.width_pipe, pOpts->vi.height_pipe};
	TS_S32			camNum = pOpts->camNum;

	VPSS_GRP		VpssGrp;
	SIZE_S			stSize_vpssChnl[VPSS_MAX_PHY_CHN_NUM];
	TS_S32			memCount_tbl[VPSS_MAX_PHY_CHN_NUM];
	TS_S32			VpssChnlNum = pOpts->vpss.chnl_count;

	VENC_CHN		VencChn[VENC_MAX_CHN_NUM];
	VENC_GOP_MODE_E enGopMode;
	VENC_GOP_ATTR_S stGopAttr;
	TS_S32			vencNum = 1;
	SAMPLE_VENC_CHNL_ATTR_S vencAttrs[VENC_MAX_CHN_NUM] = {0};
	TS_S32          padding_w = 64;
	ALL_OPT_t opts = {0};

	SAMPLE_PRT("camNum=%d, vpssChnlNum=%d, vipipeSize=[%d,%d]. ispByFly=%d, vivpssOnline=%d\n", camNum,	VpssChnlNum,
		stSize_vipipe.u32Width, stSize_vipipe.u32Height,
		bIspByfly, bVivpssOnline);

	for(i = 0; i < VpssChnlNum; i ++){
		stSize_vpssChnl[i].u32Width		= pOpts->vpss.chnl[i].width_out;
		stSize_vpssChnl[i].u32Height	= pOpts->vpss.chnl[i].height_out;
		memCount_tbl[i] = pOpts->vpss.chnl[i].bMemCountInit ? pOpts->vpss.chnl[i].memCount : 1;
		SAMPLE_PRT("vpssChnl[%d:%d] : wh=[%d,%d], memCount=%d\n", VpssChnlNum, i,
			stSize_vpssChnl[i].u32Width, stSize_vpssChnl[i].u32Height,
			memCount_tbl[i]);
	}

	for(i = 0; i < camNum; i ++){
		for(j = 0; j < VpssChnlNum; j ++){
			TS_U32 venc_idx = VpssChnlNum * i + j;
			SAMPLE_VENC_CHNL_ATTR_S * pVencAttr = &vencAttrs[venc_idx];

			VencChn[venc_idx] = venc_idx;
			pVencAttr->enType = pOpts->venc.chnl[venc_idx].pt_type;
			pVencAttr->u32FrameRate = pOpts->venc.chnl[venc_idx].framerate;
			pVencAttr->enRcMode = pOpts->venc.chnl[venc_idx].rc_type;
			pVencAttr->u32Profile = 0;
			pVencAttr->u32Bitrate = pOpts->venc.chnl[venc_idx].bitrate;
			pVencAttr->u32Gop = pOpts->venc.chnl[venc_idx].gop;
			enGopMode = VENC_GOPMODE_NORMALP;
		    s32Ret = SAMPLE_COMM_VENC_GetGopAttr(enGopMode,&stGopAttr);
			memcpy(&pVencAttr->stGopAttr, &stGopAttr, sizeof(stGopAttr));

			SAMPLE_COMM_SYS_GetPicSizeE(stSize_vpssChnl[j].u32Width, stSize_vpssChnl[j].u32Height, &pVencAttr->enSize);

			SAMPLE_PRT("venc[%d:%d] vpss[%d]: payload=%s@%d, rcMode=%s@%d, fps=%d, gop=%d, wh=[%d,%d], sizeE=%d\n", vencNum, venc_idx, j,
				pVencAttr->enType == PT_H265 ? "h265" : "otherPT", pVencAttr->enType,
				pVencAttr->enRcMode == SAMPLE_RC_CBR ? "cbr" : "otherRC", pVencAttr->enRcMode,
				pVencAttr->u32FrameRate,
				pVencAttr->u32Gop,
				stSize_vpssChnl[j].u32Width, stSize_vpssChnl[j].u32Height,
				pVencAttr->enSize);
			pVencAttr->enSize = PIC_USER;
			pVencAttr->u32Width = stSize_vpssChnl[j].u32Width+padding_w;
			pVencAttr->u32Height = stSize_vpssChnl[j].u32Height;
		}
	}

	stViConfig.s32WorkingViNum		 = camNum;
	for(i = 0; i < camNum; i ++){
		SAMPLE_PIPE_INFO_S * pstPipeInfo = &stViConfig.astViInfo[i].stPipeInfo;
		SAMPLE_CHN_INFO_S * pstChnInfo = &stViConfig.astViInfo[i].stChnInfo;

		pstPipeInfo->aPipe		= i;
		pstPipeInfo->enBitWid	= pOpts->vi.bitwidth;
		pstPipeInfo->enBayer	= pOpts->vi.bayerformat;
		pstPipeInfo->width		= stSize_vipipe.u32Width;
		pstPipeInfo->height		= stSize_vipipe.u32Height;
		pstPipeInfo->frameRate	= pOpts->vi.fps;
		pstPipeInfo->enWdrMode	= pOpts->vi.wdr ? WDR_MODE_2To1_FRAME_FULL_RATE : WDR_MODE_NONE;
		pstPipeInfo->bIspByFly	= pOpts->vi.ispbyfly;
		if( TS_TRUE == pstPipeInfo->bIspByFly)
		{
			pstPipeInfo->bDynFpsSync = TS_TRUE;
		}
		else
		{
			pstPipeInfo->bDynFpsSync = TS_FALSE;
		}
		if(TS_TRUE == bVivpssOnline){
			pstPipeInfo->enMastPipeMode = VI_ONLINE_VPSS_ONLINE;
			pstPipeInfo->enPixFmt	= PIXEL_FORMAT_RGB_888;
		}
		else{
			pstPipeInfo->enMastPipeMode = VI_ONLINE_VPSS_OFFLINE;
			pstPipeInfo->enPixFmt	= PIXEL_FORMAT_NV_12;
		}

		pstChnInfo->ViChn[0]	= 0;
		pstChnInfo->width[0]	= stSize_vipipe.u32Width;
		pstChnInfo->height[0]	= stSize_vipipe.u32Height;
		pstChnInfo->validChnlNum= 1;
		pstChnInfo->enPixFormat = PIXEL_FORMAT_NV_12;
	}

	if(TS_TRUE == bIspByfly){
		SAMPLE_PRT("do something when ispByFly\n");
		system("echo dsync_ms 30 >/proc/isp_stat");
	}

	s32Ret = SAMPLE_VENC_VI_Init(&stViConfig);
	if(s32Ret != TS_SUCCESS)
	{
		SAMPLE_PRT("Init VI err for %#x!\n", s32Ret);
		return TS_FAILURE;
	}

	for(i = 0; i < camNum; i ++){
		VpssGrp = i;
		s32Ret = SAMPLE_VENC_VPSS_Init_Lba(VpssGrp, &stSize_vipipe, stSize_vpssChnl, memCount_tbl, VpssChnlNum,padding_w);
		if (TS_SUCCESS != s32Ret)
		{
			SAMPLE_PRT("Init VPSS group[%d] err for %#x!\n", VpssGrp, s32Ret);
			goto EXIT_VI_STOP;
		}
		SAMPLE_PRT("Init VPSS group[%d] success!\n", VpssGrp);
	}

	if (TS_SUCCESS != TS_MPI_VPSS_Start_Camera()) {
		SAMPLE_PRT("TS_MPI_VPSS_Start_Camera fail !\n");
	}

	if(TS_FALSE == bVivpssOnline){
		for(i = 0; i < camNum; i ++){
			ViPipe = i;
			VpssGrp = i;
			s32Ret = SAMPLE_COMM_VI_Bind_VPSS(ViPipe, 0, VpssGrp);
			if(s32Ret != TS_SUCCESS)
			{
				SAMPLE_PRT("VI Bind VPSS err for %#x!\n", s32Ret);
				goto EXIT_VPSS_STOP;
			}
		}
	}
	else {
		SAMPLE_PRT("do NOT need VI Bind VPSS \n");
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

	 for(i = 0; i < camNum; i ++){
		 for(j = 0; j < VpssChnlNum; j ++){
			 VENC_CHN vencIdx = VpssChnlNum * i + j;
			 s32Ret = SAMPLE_COMM_VENC_StartEx(VencChn[vencIdx], &vencAttrs[vencIdx]);
			 if (TS_SUCCESS != s32Ret)
			 {
				 SAMPLE_PRT("Venc Start failed for %#x!\n", s32Ret);
				 goto EXIT_VI_VPSS_UNBIND;
			 }

			 s32Ret = SAMPLE_COMM_VPSS_Bind_VENC(i, j, VencChn[vencIdx]);
			 if (TS_SUCCESS != s32Ret)
			 {
				 SAMPLE_PRT("Venc Get GopAttr failed for %#x!\n", s32Ret);
				 goto EXIT_VENC_H265_STOP;
			 }
		 }

	 }

	/******************************************
	 stream save process
	******************************************/
	SAMPLE_VENC_CONSUME_TYPE type = SAMPLE_VENC_RTSP;
	if(pOpts->bOutfileValid){
		SAMPLE_COMM_VENC_SetTestSavePath(pOpts->outfilePath);
		type = SAMPLE_VENC_BOTH;
	}
	s32Ret = SAMPLE_COMM_VENC_StartGetStreamV2(VencChn, vencNum, type);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Start Venc failed!\n");
		goto EXIT_VENC_H265_STOP;
	}

	// 退出
	SAMPLE_COMM_SYS_LOOP_AND_WAIT(&opts);

	/******************************************
	 exit process
	******************************************/
	gb_rtsp_server_stop();
	SAMPLE_COMM_VENC_StopGetStream();
	SAMPLE_PRT("\nStart Exiting\n");

EXIT_VENC_H265_STOP:
	for(i = 0; i <  camNum; i ++){
		for(j = 0; j < VpssChnlNum; j ++){
			VENC_CHN vencIdx = VpssChnlNum * i + j;
			SAMPLE_COMM_VPSS_UnBind_VENC(i, j, VencChn[vencIdx]);
			SAMPLE_COMM_VENC_Stop(VencChn[vencIdx]);
		}
	}
EXIT_VI_VPSS_UNBIND:

	if(TS_FALSE == bVivpssOnline){
		for(i = 0; i <	camNum; i ++){
			SAMPLE_COMM_VI_UnBind_VPSS(i, 0, i);
		}
	}
	else{
		SAMPLE_PRT("do NOT need unbind vi and vpss\n");
	}
EXIT_VI_STOP:
	SAMPLE_COMM_VI_StopVi(&stViConfig);
EXIT_VPSS_STOP:
	for(i = 0; i <  camNum; i ++){
		SAMPLE_COMM_VPSS_Stop(i, VpssChnlNum);
	}
	SAMPLE_COMM_SYS_Exit();

	return s32Ret;
}

TS_S32 SAMPLE_VPSS_DRAW_BOX(ALL_OPT_t * pOpts)
{
	TS_S32			s32Ret, i, j;
	TS_BOOL 		bVivpssOnline = pOpts->bValid_VivpssOnlie ? pOpts->vivpss_bOnline : TS_FALSE;

	TS_BOOL			bIspByfly = TS_FALSE;
	VI_PIPE 		ViPipe;
	SAMPLE_VI_CONFIG_S stViConfig = {0};
	SIZE_S			stSize_vipipe = {pOpts->vi.width_pipe, pOpts->vi.height_pipe};
	TS_S32			camNum = pOpts->camNum;

	VPSS_GRP		VpssGrp;
	SIZE_S			stSize_vpssChnl[VPSS_MAX_PHY_CHN_NUM];
	TS_S32			memCount_tbl[VPSS_MAX_PHY_CHN_NUM];
	TS_S32			VpssChnlNum = pOpts->vpss.chnl_count;

	VENC_CHN		VencChn[VENC_MAX_CHN_NUM];
	VENC_GOP_MODE_E enGopMode;
	VENC_GOP_ATTR_S stGopAttr;
	TS_S32			vencNum = 1;
	SAMPLE_VENC_CHNL_ATTR_S vencAttrs[VENC_MAX_CHN_NUM] = {0};
	TS_S32          padding_w = 0;
	ALL_OPT_t opts = {0};

	SAMPLE_PRT("camNum=%d, vpssChnlNum=%d, vipipeSize=[%d,%d]. ispByFly=%d, vivpssOnline=%d\n", camNum,	VpssChnlNum,
		stSize_vipipe.u32Width, stSize_vipipe.u32Height,
		bIspByfly, bVivpssOnline);

	for(i = 0; i < VpssChnlNum; i ++){
		stSize_vpssChnl[i].u32Width		= pOpts->vpss.chnl[i].width_out;
		stSize_vpssChnl[i].u32Height	= pOpts->vpss.chnl[i].height_out;
		memCount_tbl[i] = pOpts->vpss.chnl[i].bMemCountInit ? pOpts->vpss.chnl[i].memCount : 1;
		SAMPLE_PRT("vpssChnl[%d:%d] : wh=[%d,%d], memCount=%d\n", VpssChnlNum, i,
			stSize_vpssChnl[i].u32Width, stSize_vpssChnl[i].u32Height,
			memCount_tbl[i]);
	}

	for(i = 0; i < camNum; i ++){
		for(j = 0; j < VpssChnlNum; j ++){
			TS_U32 venc_idx = VpssChnlNum * i + j;
			SAMPLE_VENC_CHNL_ATTR_S * pVencAttr = &vencAttrs[venc_idx];

			VencChn[venc_idx] = venc_idx;
			pVencAttr->enType = pOpts->venc.chnl[venc_idx].pt_type;
			pVencAttr->u32FrameRate = pOpts->venc.chnl[venc_idx].framerate;
			pVencAttr->enRcMode = pOpts->venc.chnl[venc_idx].rc_type;
			pVencAttr->u32Profile = 0;
			pVencAttr->u32Bitrate = pOpts->venc.chnl[venc_idx].bitrate;
			pVencAttr->u32Gop = pOpts->venc.chnl[venc_idx].gop;
			enGopMode = VENC_GOPMODE_NORMALP;
		    s32Ret = SAMPLE_COMM_VENC_GetGopAttr(enGopMode,&stGopAttr);
			memcpy(&pVencAttr->stGopAttr, &stGopAttr, sizeof(stGopAttr));

			SAMPLE_COMM_SYS_GetPicSizeE(stSize_vpssChnl[j].u32Width, stSize_vpssChnl[j].u32Height, &pVencAttr->enSize);

			SAMPLE_PRT("venc[%d:%d] vpss[%d]: payload=%s@%d, rcMode=%s@%d, fps=%d, gop=%d, wh=[%d,%d], sizeE=%d\n", vencNum, venc_idx, j,
				pVencAttr->enType == PT_H265 ? "h265" : "otherPT", pVencAttr->enType,
				pVencAttr->enRcMode == SAMPLE_RC_CBR ? "cbr" : "otherRC", pVencAttr->enRcMode,
				pVencAttr->u32FrameRate,
				pVencAttr->u32Gop,
				stSize_vpssChnl[j].u32Width, stSize_vpssChnl[j].u32Height,
				pVencAttr->enSize);
			pVencAttr->enSize = PIC_USER;
			pVencAttr->u32Width = stSize_vpssChnl[j].u32Width+padding_w;
			pVencAttr->u32Height = stSize_vpssChnl[j].u32Height;
		}
	}

	stViConfig.s32WorkingViNum		 = camNum;
	for(i = 0; i < camNum; i ++){
		SAMPLE_PIPE_INFO_S * pstPipeInfo = &stViConfig.astViInfo[i].stPipeInfo;
		SAMPLE_CHN_INFO_S * pstChnInfo = &stViConfig.astViInfo[i].stChnInfo;

		pstPipeInfo->aPipe		= i;
		pstPipeInfo->enBitWid	= pOpts->vi.bitwidth;
		pstPipeInfo->enBayer	= pOpts->vi.bayerformat;
		pstPipeInfo->width		= stSize_vipipe.u32Width;
		pstPipeInfo->height		= stSize_vipipe.u32Height;
		pstPipeInfo->frameRate	= pOpts->vi.fps;
		pstPipeInfo->enWdrMode	= pOpts->vi.wdr ? WDR_MODE_2To1_FRAME_FULL_RATE : WDR_MODE_NONE;
		pstPipeInfo->bIspByFly	= pOpts->vi.ispbyfly;
		if( TS_TRUE == pstPipeInfo->bIspByFly)
		{
			pstPipeInfo->bDynFpsSync = TS_TRUE;
		}
		else
		{
			pstPipeInfo->bDynFpsSync = TS_FALSE;
		}
		if(TS_TRUE == bVivpssOnline){
			pstPipeInfo->enMastPipeMode = VI_ONLINE_VPSS_ONLINE;
			pstPipeInfo->enPixFmt	= PIXEL_FORMAT_RGB_888;
		}
		else{
			pstPipeInfo->enMastPipeMode = VI_ONLINE_VPSS_OFFLINE;
			pstPipeInfo->enPixFmt	= PIXEL_FORMAT_NV_12;
		}

		pstChnInfo->ViChn[0]	= 0;
		pstChnInfo->width[0]	= stSize_vipipe.u32Width;
		pstChnInfo->height[0]	= stSize_vipipe.u32Height;
		pstChnInfo->validChnlNum= 1;
		pstChnInfo->enPixFormat = PIXEL_FORMAT_NV_12;
	}

	if(TS_TRUE == bIspByfly){
		SAMPLE_PRT("do something when ispByFly\n");
		system("echo dsync_ms 30 >/proc/isp_stat");
	}

	s32Ret = SAMPLE_VENC_VI_Init(&stViConfig);
	if(s32Ret != TS_SUCCESS)
	{
		SAMPLE_PRT("Init VI err for %#x!\n", s32Ret);
		return TS_FAILURE;
	}

	for(i = 0; i < camNum; i ++){
		VpssGrp = i;
		s32Ret = SAMPLE_VENC_VPSS_Init_Lba(VpssGrp, &stSize_vipipe, stSize_vpssChnl, memCount_tbl, VpssChnlNum,padding_w);
		if (TS_SUCCESS != s32Ret)
		{
			SAMPLE_PRT("Init VPSS group[%d] err for %#x!\n", VpssGrp, s32Ret);
			goto EXIT_VI_STOP;
		}
		SAMPLE_PRT("Init VPSS group[%d] success!\n", VpssGrp);
	}

	if (TS_SUCCESS != TS_MPI_VPSS_Start_Camera()) {
		SAMPLE_PRT("TS_MPI_VPSS_Start_Camera fail !\n");
	}

	if(TS_FALSE == bVivpssOnline){
		for(i = 0; i < camNum; i ++){
			ViPipe = i;
			VpssGrp = i;
			s32Ret = SAMPLE_COMM_VI_Bind_VPSS(ViPipe, 0, VpssGrp);
			if(s32Ret != TS_SUCCESS)
			{
				SAMPLE_PRT("VI Bind VPSS err for %#x!\n", s32Ret);
				goto EXIT_VPSS_STOP;
			}
		}
	}
	else {
		SAMPLE_PRT("do NOT need VI Bind VPSS \n");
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

	 for(i = 0; i < camNum; i ++){
		 for(j = 0; j < VpssChnlNum; j ++){
			 VENC_CHN vencIdx = VpssChnlNum * i + j;
			 s32Ret = SAMPLE_COMM_VENC_StartEx(VencChn[vencIdx], &vencAttrs[vencIdx]);
			 if (TS_SUCCESS != s32Ret)
			 {
				 SAMPLE_PRT("Venc Start failed for %#x!\n", s32Ret);
				 goto EXIT_VI_VPSS_UNBIND;
			 }

			 s32Ret = SAMPLE_COMM_VPSS_Bind_VENC(i, j, VencChn[vencIdx]);
			 if (TS_SUCCESS != s32Ret)
			 {
				 SAMPLE_PRT("Venc Get GopAttr failed for %#x!\n", s32Ret);
				 goto EXIT_VENC_H265_STOP;
			 }
		 }

	 }

	/******************************************
	 stream save process
	******************************************/
	SAMPLE_VENC_CONSUME_TYPE type = SAMPLE_VENC_RTSP;
	if(pOpts->bOutfileValid){
		SAMPLE_COMM_VENC_SetTestSavePath(pOpts->outfilePath);
		type = SAMPLE_VENC_BOTH;
	}
	s32Ret = SAMPLE_COMM_VENC_StartGetStreamV2(VencChn, vencNum, type);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Start Venc failed!\n");
		goto EXIT_VENC_H265_STOP;
	}

	VPSS_BOX_ATTR_S vpss_line_attr;

	for(int i = 0; i < 16; i++)
	{
		vpss_line_attr.stBoxsInfo[i].u32Status = 1;
		vpss_line_attr.stBoxsInfo[i].u32Width = 64;
		vpss_line_attr.stBoxsInfo[i].u32Height = 64;
		vpss_line_attr.stBoxsInfo[i].u32Thick = 4;
		vpss_line_attr.stBoxsInfo[i].u32Rgb = 0xff0000;
		vpss_line_attr.stBoxsInfo[i].u32StartX = i*32;
		vpss_line_attr.stBoxsInfo[i].u32StartY = 0;
	}

	for(int i = 16; i < 32; i++)
	{
		vpss_line_attr.stBoxsInfo[i].u32Status = 1;
		vpss_line_attr.stBoxsInfo[i].u32Width = 64;
		vpss_line_attr.stBoxsInfo[i].u32Height = 64;
		vpss_line_attr.stBoxsInfo[i].u32Thick = 4;
		vpss_line_attr.stBoxsInfo[i].u32StartX = (i-16)*80;
		vpss_line_attr.stBoxsInfo[i].u32StartY = 96;
		vpss_line_attr.stBoxsInfo[i].u32Rgb = 0x00ff00;


	}
	s32Ret = TS_MPI_VPSS_SetChnBoxAttr(0, 0, &vpss_line_attr);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("TS_MPI_VPSS_CreateChnBox failed for %#x!\n", s32Ret);
	}

	// 退出
	SAMPLE_COMM_SYS_LOOP_AND_WAIT(&opts);


	/******************************************
	 exit process
	******************************************/
	gb_rtsp_server_stop();
	SAMPLE_COMM_VENC_StopGetStream();
	SAMPLE_PRT("\nStart Exiting\n");

EXIT_VENC_H265_STOP:
	for(i = 0; i <  camNum; i ++){
		for(j = 0; j < VpssChnlNum; j ++){
			VENC_CHN vencIdx = VpssChnlNum * i + j;
			SAMPLE_COMM_VPSS_UnBind_VENC(i, j, VencChn[vencIdx]);
			SAMPLE_COMM_VENC_Stop(VencChn[vencIdx]);
		}
	}
EXIT_VI_VPSS_UNBIND:

	if(TS_FALSE == bVivpssOnline){
		for(i = 0; i <	camNum; i ++){
			SAMPLE_COMM_VI_UnBind_VPSS(i, 0, i);
		}
	}
	else{
		SAMPLE_PRT("do NOT need unbind vi and vpss\n");
	}
EXIT_VI_STOP:
	SAMPLE_COMM_VI_StopVi(&stViConfig);
EXIT_VPSS_STOP:
	for(i = 0; i <  camNum; i ++){
		SAMPLE_COMM_VPSS_Stop(i, VpssChnlNum);
	}
	SAMPLE_COMM_SYS_Exit();

	return s32Ret;
}


/******************************************************************************
* function	  : main()
* Description : video venc sample
******************************************************************************/
int main(int argc, char *argv[])
{
	TS_S32 s32Ret = 0;
	ALL_OPT_t all_opt = {0};

	if (argc > 1){
		if(strstr(argv[1], "--help")){
			SAMPLE_VPSS_Usage(argv[0]);
			return TS_SUCCESS;
		}
	}

	if(TS_SUCCESS != sample_comm_parse_args(argc, argv, 8, NULL, &all_opt)){
		SAMPLE_VPSS_Usage(argv[0]);
		return TS_FAILURE;
	}

	signal(SIGINT, SAMPLE_COMM_SYS_HandleSig);
	signal(SIGTERM, SAMPLE_COMM_SYS_HandleSig);

	switch (all_opt.choise)
	{
		case 1:
			all_opt.bValid_VivpssOnlie = TS_TRUE;
			all_opt.vivpss_bOnline = TS_TRUE;
			all_opt.vi.width_pipe = 1920;
			all_opt.vi.height_pipe = 1080;
			all_opt.camNum = 1;
			all_opt.vpss.chnl_count = 1;
			all_opt.venc.chnl[0].pt_type = PT_H264;
			all_opt.vpss.chnl[0].width_out = 800;
			all_opt.vpss.chnl[0].height_out = 800;
			s32Ret = SAMPLE_VPSS_CROP_RESIZE_EX(&all_opt);
			break;
		case 2:
			all_opt.bValid_VivpssOnlie = TS_TRUE;
			all_opt.vivpss_bOnline = TS_TRUE;
			all_opt.vi.width_pipe = 1920;
			all_opt.vi.height_pipe = 1080;
			all_opt.camNum = 1;
			all_opt.vpss.chnl_count = 1;
			all_opt.venc.chnl[0].pt_type = PT_H264;
			all_opt.venc.chnl[1].pt_type = PT_H264;
			all_opt.venc.chnl[2].pt_type = PT_H264;
			all_opt.venc.chnl[3].pt_type = PT_H264;
			s32Ret = SAMPLE_VPSS_LBA(&all_opt);
			break;
		case 3:
			all_opt.bValid_VivpssOnlie = TS_TRUE;
			all_opt.vivpss_bOnline = TS_TRUE;
			all_opt.vi.width_pipe = 1920;
			all_opt.vi.height_pipe = 1080;
			all_opt.camNum = 1;
			all_opt.vpss.chnl_count = 1;
			all_opt.venc.chnl[0].pt_type = PT_H264;
			s32Ret = SAMPLE_VPSS_DRAW_BOX(&all_opt);
			break;
		case 4:
			all_opt.bValid_VivpssOnlie = TS_TRUE;
			all_opt.vivpss_bOnline = TS_TRUE;
			all_opt.vi.width_pipe = 1920;
			all_opt.vi.height_pipe = 1080;
			all_opt.camNum = 1;
			all_opt.vpss.chnl_count = 1;
			all_opt.venc.chnl[0].pt_type = PT_H264;
			all_opt.vpss.chnl[0].width_out = 1920;
			all_opt.vpss.chnl[0].height_out = 1080;
			s32Ret = SAMPLE_VPSS_CROP_RESIZE_EX(&all_opt);
			break;
		case 5:
			all_opt.bValid_VivpssOnlie = TS_TRUE;
			all_opt.vivpss_bOnline = TS_TRUE;
			all_opt.vi.width_pipe = 1920;
			all_opt.vi.height_pipe = 1080;
			all_opt.camNum = 1;
			all_opt.vpss.chnl_count = 1;
			all_opt.venc.chnl[0].pt_type = PT_H264;
			all_opt.vpss.chnl[0].width_out = 640;
			all_opt.vpss.chnl[0].height_out = 360;
			s32Ret = SAMPLE_VPSS_CROP_RESIZE_EX(&all_opt);
			break;
		default:
			printf("the index is invaild!\n");
			SAMPLE_VPSS_Usage(argv[0]);
			return TS_FAILURE;
	}

	if (TS_SUCCESS == s32Ret)
	{ printf("program exit normally!\n"); }
	else
	{ printf("program exit abnormally!\n"); }

	exit(s32Ret);
}


