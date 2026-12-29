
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

#define echo_sysfs(x, y) system("echo \"" y "\" > \"" x "\"")
#define SAMPLE_VPSS_GRP_NUM_ONE 1
#define SAMPLE_VPSS_CHN_NUM_ONE 1
#define SAMPLE_VPSS_CHN_NUM_TWO 2
#define SAMPLE_VENC_CHN_NUM_ONE 1
#define SAMPLE_VENC_CHN_NUM_TWO 2
#define	SAMPLE_VENC_CAM_NUM	4

/******************************************************************************
* function : show usage
******************************************************************************/
void SAMPLE_VENC_Usage(char* sPrgNm)
{
	printf("\nUsage: %s [index] [sub-option]\n\n", sPrgNm);
	printf("Tips:\n");
	printf("  Press Ctrl+C to exit.\n");
	printf("\t Vi output frame sample.\n");
	printf("\t index:0 1,single camera and multi camera output frame; 2,send raw .\n");
	printf("\t\t sub-option:--camNum single camera and multi camera output frame.\n");
	printf("\t single camera example: sample_vi 0 --viSize=1080p --viFps=15.\n");
	printf("\t dual camera example: sample_vi 0 --camNum=2 --viSize=1080p --viFps=15.\n");
    return;
}

TS_S32 SAMPLE_ReleaseVb(TS_U64 phy_addr)
{
    VB_BLK blk_id =  TS_MPI_VB_PhysAddr2Handle(phy_addr);
    VB_POOL pool_id = TS_MPI_VB_Handle2PoolId(blk_id);
    TS_S32 ret = TS_MPI_VB_MunmapPool(pool_id);
    ret = TS_MPI_VB_DestroyPool(pool_id);
    return ret;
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

TS_S32 SAMPLE_VENC_SetFrameInfo_By_File(ALL_OPT_t * pOpts, VIDEO_FRAME_INFO_S *pFrmInfo)
{
	TS_S32 s32Ret = TS_SUCCESS;
	TS_U64 u64BlkSize = 0;
	VB_POOL_CONFIG_S stVbPoolCfg = {0};
	VB_BLK VbBlk = VB_INVALID_HANDLE;

	if ('0' == pOpts->infilePath[0]) {
		SAMPLE_PRT("Param Is Null !. \n");
		return TS_FAILURE;
	}

	FILE *pFile = NULL;
	pFile = fopen(pOpts->infilePath, "rb");
	if(!pFile){
		SAMPLE_PRT("open file [%s] faild\n", pOpts->infilePath);
		return TS_FAILURE;
	}
	TS_U32 bitwidth_value = 0;
	TS_U32 bitwidth_temp = pOpts->vi.bitwidth;
	switch(bitwidth_temp){
		case DATA_BITWIDTH_10:
			bitwidth_value = 10;
			break;
		case DATA_BITWIDTH_12:
			bitwidth_value = 12;
			break;
		case DATA_BITWIDTH_16:
			bitwidth_value = 16;
			break;
	}

	TS_U32 sinle_size = pOpts->vi.width_pipe * pOpts->vi.height_pipe * bitwidth_value / 8;
	struct stat fileInfo = {0};
	if(stat(pOpts->infilePath, &fileInfo) == -1){
		SAMPLE_PRT("bFeedRaw is true, but infilePath %s stat err\n", pOpts->infilePath);
		return TS_FAILURE;
	}

	if(fileInfo.st_size == 0 || (fileInfo.st_size % sinle_size) != 0){
		SAMPLE_PRT("bFeedRaw is true, but infilePath %s content err\n", pOpts->infilePath);
		return TS_FAILURE;
	}

	u64BlkSize = fileInfo.st_size;
	stVbPoolCfg.u64BlkSize = u64BlkSize;
	stVbPoolCfg.u32BlkCnt = 1;

	pFrmInfo->u32PoolId	= TS_MPI_VB_CreatePool(&stVbPoolCfg);
	if (pFrmInfo->u32PoolId == VB_INVALID_POOLID)
	{
		SAMPLE_PRT("TS_MPI_VB_CreatePool failed, blkSize=%lld, count=%d\n", stVbPoolCfg.u64BlkSize, stVbPoolCfg.u32BlkCnt);
		s32Ret = TS_FAILURE;
	}

	if(s32Ret == TS_SUCCESS){
		SAMPLE_PRT("TS_MPI_VB_CreatePool success, blkSize=%lld, u32BlkCnt=%d\n", u64BlkSize, stVbPoolCfg.u32BlkCnt);
		s32Ret = TS_MPI_VB_MmapPool(pFrmInfo->u32PoolId);
		if(s32Ret != TS_SUCCESS){
			SAMPLE_PRT("TS_MPI_VB_MmapPool failed!\n");
			TS_MPI_VB_DestroyPool(pFrmInfo->u32PoolId);
		}
	}

	// send frame
	if(s32Ret == TS_SUCCESS){

		pFrmInfo->stVFrame.size = u64BlkSize;
		VbBlk = TS_MPI_VB_GetBlock(pFrmInfo->u32PoolId, u64BlkSize, NULL);
		if (VB_INVALID_HANDLE == VbBlk)
		{
			SAMPLE_PRT("TS_MPI_VB_GetBlock err! size:%lld\n", u64BlkSize);
			TS_MPI_VB_MunmapPool(pFrmInfo->u32PoolId);
			TS_MPI_VB_DestroyPool(pFrmInfo->u32PoolId);
			s32Ret = TS_FAILURE;
		}
	}

	if(s32Ret == TS_SUCCESS){
		pFrmInfo->enModId = TS_ID_USER;
		switch (pOpts->vi.bitwidth){
			case DATA_BITWIDTH_10:
				pFrmInfo->stVFrame.enPixelFormat = PIXEL_FORMAT_RAW_10;
				break;
			case DATA_BITWIDTH_12:
				pFrmInfo->stVFrame.enPixelFormat = PIXEL_FORMAT_RAW_12;
				break;
			case DATA_BITWIDTH_16:
				pFrmInfo->stVFrame.enPixelFormat = PIXEL_FORMAT_RAW_16;
				break;
			default:
				s32Ret = TS_FAILURE;
				SAMPLE_PRT("bitwidth unsupport!\n");
				TS_MPI_VB_MunmapPool(pFrmInfo->u32PoolId);
				TS_MPI_VB_DestroyPool(pFrmInfo->u32PoolId);
				break;
		}
	}
	if(s32Ret == TS_SUCCESS){
		pFrmInfo->stVFrame.u32Width = pOpts->vi.width_pipe;
		pFrmInfo->stVFrame.u32Height = pOpts->vi.height_pipe;
		pFrmInfo->stVFrame.u64PhyAddr[0] = TS_MPI_VB_Handle2PhysAddr(VbBlk);
		if(pFrmInfo->stVFrame.u64PhyAddr[0] == 0){
			s32Ret = TS_FAILURE;
			SAMPLE_PRT("get u64PhyAddr failed!\n");
			TS_MPI_VB_MunmapPool(pFrmInfo->u32PoolId);
			TS_MPI_VB_DestroyPool(pFrmInfo->u32PoolId);
			return s32Ret;
		}
		TS_MPI_VB_GetBlockVirAddr(pFrmInfo->u32PoolId, pFrmInfo->stVFrame.u64PhyAddr[0], (TS_VOID **)&pFrmInfo->stVFrame.u64VirAddr[0]);
		if(pFrmInfo->stVFrame.u64VirAddr[0] == 0){
			s32Ret = TS_FAILURE;
			SAMPLE_PRT("get u64VirAddr failed!\n");
			TS_MPI_VB_MunmapPool(pFrmInfo->u32PoolId);
			TS_MPI_VB_DestroyPool(pFrmInfo->u32PoolId);
			return s32Ret;
		}
		TS_VOID *pAddr = (TS_VOID*)(TS_SL)pFrmInfo->stVFrame.u64VirAddr[0];
		TS_U64 readLen = fread(pAddr, 1, u64BlkSize, pFile);
		if (readLen != u64BlkSize)
		{
			SAMPLE_PRT("SAMPLE_VENC_READ_YUV failed!\n");
			TS_MPI_VB_MunmapPool(pFrmInfo->u32PoolId);
			TS_MPI_VB_DestroyPool(pFrmInfo->u32PoolId);
			s32Ret = TS_FAILURE;
		}
	}
	if(s32Ret == TS_SUCCESS){
		fclose(pFile);
	}

	return s32Ret;
}
TS_S32 SAMPLE_VENC_VPSS_Init(VPSS_GRP VpssGrp, PIXEL_FORMAT_E enPixelFormat, SIZE_S * pPipeSize, SIZE_S * pChnlSize, TS_S32 chnl_num)
{
    TS_S32 s32Ret = TS_FAILURE;
    VPSS_GRP_ATTR_S stVpssGrpAttr;
    VPSS_CHN_ATTR_S stVpssChnAttr[4];

	stVpssGrpAttr.enGrpMode = VPSS_GRP_MODE_STREAM;
    stVpssGrpAttr.enDynamicRange = DYNAMIC_RANGE_SDR8;
    stVpssGrpAttr.enPixelFormat  = enPixelFormat;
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

TS_S32 SAMPLE_VENC_WdrSwitch(ALL_OPT_t * pOpts)
{
	TS_S32			s32Ret, i;
	TS_BOOL 		bVivpssOnline = pOpts->bValid_VivpssOnlie ? pOpts->vivpss_bOnline : TS_FALSE;
	VI_PIPE 		ViPipe = 0;
	SAMPLE_VI_CONFIG_S stViConfig = {0};
	SIZE_S			stSize_vipipe = {pOpts->vi.width_pipe, pOpts->vi.height_pipe};

	VPSS_GRP		VpssGrp = 0;
	PIXEL_FORMAT_E	enPixelFmt = PIXEL_FORMAT_NV_12;
	SIZE_S			stSize_vpssChnl = {pOpts->vpss.chnl[0].width_out, pOpts->vpss.chnl[0].height_out};

	VENC_CHN		VencChn = 0;
	VENC_GOP_MODE_E enGopMode;
	VENC_GOP_ATTR_S stGopAttr;
	SAMPLE_VENC_CHNL_ATTR_S vencAttrs = {0};

	if(pOpts->camNum > 1){
		SAMPLE_PRT("only support one camera\n");
		return TS_FAILURE;
	}

	if(TS_TRUE == pOpts->vi.ispbyfly){
		SAMPLE_PRT("do not support ispbyfly\n");
		return TS_FAILURE;
	}

	stViConfig.s32WorkingViNum = 1;
	for(i = 0; i < stViConfig.s32WorkingViNum; i ++){

		SAMPLE_PIPE_INFO_S * pstPipeInfo = &stViConfig.astViInfo[i].stPipeInfo;
		SAMPLE_CHN_INFO_S * pstChnInfo = &stViConfig.astViInfo[i].stChnInfo;

		pstPipeInfo->aPipe		= i;
		pstPipeInfo->enBitWid	= pOpts->vi.bitwidth;
		pstPipeInfo->enBayer	= pOpts->vi.bayerformat;
		pstPipeInfo->width		= stSize_vipipe.u32Width;
		pstPipeInfo->height		= stSize_vipipe.u32Height;
		pstPipeInfo->frameRate	= pOpts->vi.fps;
		pstPipeInfo->enWdrMode	= WDR_MODE_NONE;
		pstPipeInfo->bIspByFly	= TS_FALSE;
		pstPipeInfo->bDynFpsSync= TS_TRUE;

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

	s32Ret = SAMPLE_VENC_VI_Init(&stViConfig);
	if(s32Ret != TS_SUCCESS)
	{
		SAMPLE_PRT("Init VI err for %#x!\n", s32Ret);
		return TS_FAILURE;
	}

	s32Ret = SAMPLE_VENC_VPSS_Init(VpssGrp, enPixelFmt, &stSize_vipipe, &stSize_vpssChnl, 1);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Init VPSS group[0] err for %#x!\n", s32Ret);
		goto EXIT_VI_STOP;
	}
	SAMPLE_PRT("Init VPSS group[0] success!\n");

	if (TS_SUCCESS != TS_MPI_VPSS_Start_Camera()) {
		SAMPLE_PRT("TS_MPI_VPSS_Start_Camera fail !\n");
	}

	if(TS_FALSE == bVivpssOnline){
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

	for(i = 0; i < SAMPLE_VENC_CHN_NUM_ONE; i ++){
		TS_U32 venc_idx = 0;
		SAMPLE_VENC_CHNL_ATTR_S * pVencAttr = &vencAttrs;

		pVencAttr->enType = pOpts->venc.chnl[venc_idx].pt_type;
		pVencAttr->u32FrameRate = pOpts->venc.chnl[venc_idx].framerate;
		pVencAttr->enRcMode = pOpts->venc.chnl[venc_idx].rc_type;
		pVencAttr->u32Profile = 0;
		pVencAttr->u32Bitrate = pOpts->venc.chnl[venc_idx].bitrate;
		pVencAttr->u32Gop = pOpts->venc.chnl[venc_idx].gop;
		pVencAttr->s32RotateDegree = pOpts->venc.chnl[venc_idx].rotateDegree;
		memcpy(&pVencAttr->stGopAttr, &stGopAttr, sizeof(stGopAttr));

		SAMPLE_COMM_SYS_GetPicSizeE(stSize_vpssChnl.u32Width, stSize_vpssChnl.u32Height, &pVencAttr->enSize);

		SAMPLE_PRT("venc[0] : payload=%s@%d, rcMode=%s@%d, fps=%d, gop=%d, wh=[%d,%d], sizeE=%d\n",
			pVencAttr->enType == PT_H265 ? "h265" : "otherPT", pVencAttr->enType,
			pVencAttr->enRcMode == SAMPLE_RC_CBR ? "cbr" : "otherRC", pVencAttr->enRcMode,
			pVencAttr->u32FrameRate,
			pVencAttr->u32Gop,
			stSize_vpssChnl.u32Width, stSize_vpssChnl.u32Height,
			pVencAttr->enSize);

		s32Ret = SAMPLE_COMM_VENC_StartEx(VencChn, pVencAttr);
			if (TS_SUCCESS != s32Ret)
			{
				SAMPLE_PRT("Venc Start failed for %#x!\n", s32Ret);
				goto EXIT_VI_VPSS_UNBIND;
			}

		s32Ret = SAMPLE_COMM_VPSS_Bind_VENC(VpssGrp, 0, VencChn);
		if (TS_SUCCESS != s32Ret)
		{
			SAMPLE_PRT("Venc Get GopAttr failed for %#x!\n", s32Ret);
			goto EXIT_VENC_H265_STOP;
		}
	}

	/******************************************
	 stream save process
	******************************************/
	SAMPLE_VENC_CONSUME_TYPE type = SAMPLE_VENC_RTSP;
	s32Ret = SAMPLE_COMM_VENC_StartGetStreamV2(&VencChn, 1, type);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Start Venc failed!\n");
		goto EXIT_VENC_H265_STOP;
	}

	sleep(5);

	SAMPLE_PRT("\n\n\tPlease enter \"w\" to enable WDR mode!\n\n");

	while(1){
		char c = getchar();
		if(c == 'q'){
			goto EXIT;
		}
		if (c != 'w')
			continue;
		break;
	}

	ISP_PUB_ATTR_S stPubAttr = {0};
	TS_MPI_ISP_GetPubAttr(ViPipe,&stPubAttr);

	stPubAttr.enWDRMode = WDR_MODE_2To1_FRAME_FULL_RATE;

	TS_MPI_ISP_ResetLock();
	TS_MPI_ISP_Exit(ViPipe);
	echo_sysfs("/proc/isp_stat", "isp_reset 0x1");
	TS_MPI_VPSS_RuntimeReset();
	sleep(1);
	echo_sysfs("/sys/class/ts_media/vpe_in_online/vpe_reset", "1");
	TS_MPI_VPSS_RuntimeRestart();
	echo_sysfs("/sys/class/ts_media/vpe_in_online/status_g0", "0");
	echo_sysfs("/sys/class/ts_media/vpe_in_online/status_g1", "0");
	// sleep(1);
	TS_MPI_ISP_SetPubAttr(ViPipe, &stPubAttr);
	TS_MPI_ISP_Init(ViPipe);
	usleep(5000);
	TS_MPI_VPSS_Start_Camera();
	TS_MPI_ISP_ResetUnLock();


	// 退出
	SAMPLE_COMM_SYS_LOOP_AND_WAIT(pOpts);

EXIT:
	SAMPLE_PRT("\nStart Exiting\n");

	/******************************************
	 exit process
	******************************************/
	SAMPLE_COMM_VENC_StopGetStream();

EXIT_VENC_H265_STOP:
	SAMPLE_COMM_VPSS_UnBind_VENC(VpssGrp, 0, VencChn);
	SAMPLE_COMM_VENC_Stop(VencChn);

EXIT_VI_VPSS_UNBIND:
	if(TS_FALSE == bVivpssOnline){
		SAMPLE_COMM_VI_UnBind_VPSS(ViPipe, 0, VpssGrp);
	}
	else{
		SAMPLE_PRT("do NOT need unbind vi and vpss\n");
	}

EXIT_VI_STOP:
	SAMPLE_COMM_VI_StopVi(&stViConfig);

EXIT_VPSS_STOP:
	SAMPLE_COMM_VPSS_Stop(VpssGrp, 1);
	SAMPLE_COMM_SYS_Exit();

	return s32Ret;
}

TS_S32 SAMPLE_VENC_H265_H264(ALL_OPT_t * pOpts)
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
	VENC_GOP_ATTR_S stGopAttr = {0};
	TS_S32			vencNum = camNum * VpssChnlNum;
	SAMPLE_VENC_CHNL_ATTR_S vencAttrs[VENC_MAX_CHN_NUM] = {0};
	PIXEL_FORMAT_E	enPixelFmt = PIXEL_FORMAT_NV_12;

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
		pstPipeInfo->enWdrMode	= WDR_MODE_NONE;
		if(pOpts->vi.wdr_dol2){
			pstPipeInfo->enWdrMode = WDR_MODE_2To1_LINE;
		}
		else if(pOpts->vi.wdr_stagger){
			pstPipeInfo->enWdrMode = WDR_MODE_2To1_FRAME_FULL_RATE;
		}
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
		s32Ret = SAMPLE_VENC_VPSS_Init(VpssGrp, enPixelFmt, &stSize_vipipe, stSize_vpssChnl, VpssChnlNum);
		if (TS_SUCCESS != s32Ret)
		{
			SAMPLE_PRT("Init VPSS group[%d] err for %#x!\n", VpssGrp, s32Ret);
			goto EXIT_VI_STOP;
		}
		SAMPLE_PRT("Init VPSS group[%d] success!\n", VpssGrp);

		if(pOpts->vpss.grp_crop.u32Width > 0 && pOpts->vpss.grp_crop.u32Height > 0){
			s32Ret = SAMPLE_COMM_VPSS_GrpCrop(VpssGrp, 0, 0, pOpts->vpss.width_crop, pOpts->vpss.height_crop);
		}
	}

	if(TS_FALSE == bVivpssOnline){
		for(i = 0; i < camNum; i ++){
			ViPipe = i;
			VpssGrp = i;
			s32Ret = SAMPLE_COMM_VI_Bind_VPSS(ViPipe, 0, VpssGrp);
			if(s32Ret != TS_SUCCESS)
			{
				SAMPLE_PRT("VI Bind VPSS err for %#x!\n", s32Ret);
				goto EXIT_VI_STOP;
			}
		}
	}
	else {
		SAMPLE_PRT("do NOT need VI Bind VPSS \n");
	}

   if (TS_SUCCESS != TS_MPI_VPSS_Start_Camera()) {
	   SAMPLE_PRT("TS_MPI_VPSS_Start_Camera fail !\n");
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
	//g_sample_venc_terminal_all = 0;

	// 退出
	SAMPLE_COMM_SYS_LOOP_AND_WAIT(pOpts);

	/******************************************
	 exit process
	******************************************/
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
	if(TS_TRUE == bVivpssOnline){
		SAMPLE_COMM_VI_StopVi(&stViConfig);
		for(i = 0; i <  camNum; i ++){
			SAMPLE_COMM_VPSS_Stop(i, VpssChnlNum);
		}
	} else {
		for(i = 0; i <	camNum; i ++){
			SAMPLE_COMM_VPSS_Stop(i, VpssChnlNum);
		}
		SAMPLE_COMM_VI_StopVi(&stViConfig);
	}
	SAMPLE_COMM_SYS_Exit();

	return s32Ret;
}

TS_S32 SAMPLE_VENC_SendRaw(ALL_OPT_t * pOpts)
{
	TS_S32			s32Ret, i, j;
	const TS_BOOL	bIspByfly = TS_FALSE;
	VI_PIPE 		ViPipe = 0;
	SAMPLE_VI_CONFIG_S stViConfig = {0};
	SIZE_S			stSize_vipipe = {pOpts->vi.width_pipe, pOpts->vi.height_pipe};
	TS_S32			camNum = pOpts->camNum;

	VPSS_GRP		VpssGrp;
	SIZE_S			stSize_vpssChnl[VPSS_MAX_PHY_CHN_NUM];
	TS_S32			VpssChnlNum = pOpts->vpss.chnl_count;

	VENC_CHN		VencChn[VENC_MAX_CHN_NUM]	= {0};
	VENC_GOP_MODE_E enGopMode;
	VENC_GOP_ATTR_S stGopAttr = {0};
	TS_S32			vencNum = camNum * VpssChnlNum;
	SAMPLE_VENC_CHNL_ATTR_S vencAttrs[VENC_MAX_CHN_NUM] = {0};
	PIXEL_FORMAT_E	enPixelFmt = PIXEL_FORMAT_NV_12;
	SAMPLE_PRT("camNum=%d, vpssChnlNum=%d, vipipeSize=[%d,%d]. ispByFly=%d\n",
		camNum,	VpssChnlNum, stSize_vipipe.u32Width,
		stSize_vipipe.u32Height, bIspByfly);

	for(i = 0; i < VpssChnlNum; i ++){
		stSize_vpssChnl[i].u32Width		= pOpts->vpss.chnl[i].width_out;
		stSize_vpssChnl[i].u32Height	= pOpts->vpss.chnl[i].height_out;
		SAMPLE_PRT("vpssChnl[%d:%d] : wh=[%d,%d]\n", VpssChnlNum, i,
			stSize_vpssChnl[i].u32Width, stSize_vpssChnl[i].u32Height);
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
			memcpy(&pVencAttr->stGopAttr, &stGopAttr, sizeof(stGopAttr));

			SAMPLE_COMM_SYS_GetPicSizeE(stSize_vpssChnl[j].u32Width, stSize_vpssChnl[j].u32Height, &pVencAttr->enSize);

			SAMPLE_PRT("venc[%d:%d] vpss[%d]: payload=%s@%d, rcMode=%s@%d,"
					" fps=%d, gop=%d, wh=[%d,%d], sizeE=%d\n", vencNum, venc_idx, j,
				pVencAttr->enType == PT_H265 ? "h265" : "otherPT", pVencAttr->enType,
				pVencAttr->enRcMode == SAMPLE_RC_CBR ? "cbr" : "otherRC", pVencAttr->enRcMode,
				pVencAttr->u32FrameRate,
				pVencAttr->u32Gop,
				stSize_vpssChnl[j].u32Width, stSize_vpssChnl[j].u32Height,
				pVencAttr->enSize);
		}
	}

	stViConfig.s32WorkingViNum = camNum;
	for(i = 0; i < camNum; i ++){

		SAMPLE_PIPE_INFO_S * pstPipeInfo = &stViConfig.astViInfo[i].stPipeInfo;
		SAMPLE_CHN_INFO_S * pstChnInfo = &stViConfig.astViInfo[i].stChnInfo;

		pstPipeInfo->aPipe		= i;
		pstPipeInfo->enBitWid	= pOpts->vi.bitwidth;
		pstPipeInfo->enBayer	= pOpts->vi.bayerformat;
		pstPipeInfo->width		= stSize_vipipe.u32Width;
		pstPipeInfo->height		= stSize_vipipe.u32Height;
		pstPipeInfo->frameRate = pOpts->vi.fps;
		// pstPipeInfo->frameRate	= 30;
		pstPipeInfo->enWdrMode	= WDR_MODE_NONE;
		pstPipeInfo->bIspByFly	= pOpts->vi.ispbyfly;

		if( TS_TRUE == pstPipeInfo->bIspByFly)
		{
			pstPipeInfo->bDynFpsSync = TS_TRUE;
		}
		else
		{
			pstPipeInfo->bDynFpsSync = TS_FALSE;
		}

		if(TS_TRUE == pOpts->vivpss_bOnline){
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
	for (i = 0; i < VpssChnlNum; i++)
	{
		stSize_vpssChnl[i].u32Width 	= stSize_vipipe.u32Width;
		stSize_vpssChnl[i].u32Height	= stSize_vipipe.u32Height;
	}

	for(i = 0; i < camNum; i ++){
		VpssGrp = i;
		s32Ret = SAMPLE_VENC_VPSS_Init(VpssGrp, enPixelFmt, &stSize_vipipe, stSize_vpssChnl, VpssChnlNum);
		if (TS_SUCCESS != s32Ret)
		{
			SAMPLE_PRT("Init VPSS group[%d] err for %#x!\n", VpssGrp, s32Ret);
			goto EXIT_VI_STOP;
		}
		SAMPLE_PRT("Init VPSS group[%d] success!\n", VpssGrp);

		if(pOpts->vpss.grp_crop.u32Width > 0 && pOpts->vpss.grp_crop.u32Height > 0){
			s32Ret = SAMPLE_COMM_VPSS_GrpCrop(VpssGrp, 0, 0, pOpts->vpss.width_crop, pOpts->vpss.height_crop);
		}
	}

	if(TS_FALSE == pOpts->vivpss_bOnline){
		for(i = 0; i < camNum; i++){
			ViPipe = i;
			VpssGrp = i;
			s32Ret = SAMPLE_COMM_VI_Bind_VPSS(ViPipe, 0, VpssGrp);
			if(s32Ret != TS_SUCCESS)
			{
				SAMPLE_PRT("VI Bind VPSS err for %#x!\n", s32Ret);
				goto EXIT_VI_STOP;
			}
		}
	}
	else {
		SAMPLE_PRT("do NOT need VI Bind VPSS \n");
	}


	if (TS_SUCCESS != TS_MPI_VPSS_Start_Camera()) {
		SAMPLE_PRT("TS_MPI_VPSS_Start_Camera fail !\n");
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
	s32Ret = SAMPLE_COMM_VENC_StartGetStreamV2(VencChn, vencNum, type);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Start Venc failed!\n");
		goto EXIT_VENC_H265_STOP;
	}

	sleep(5);
	// 退出
	SAMPLE_COMM_SYS_LOOP_AND_WAIT(pOpts);

	SAMPLE_PRT("\nStart Exiting\n");

	/******************************************
	 exit process
	******************************************/
	SAMPLE_COMM_VENC_StopGetStream();

EXIT_VENC_H265_STOP:
	for(i = 0; i < camNum; i ++){
		for(j = 0; j < VpssChnlNum; j ++){
			VENC_CHN vencIdx = VpssChnlNum * i + j;
			SAMPLE_COMM_VPSS_UnBind_VENC(i, j, VencChn[vencIdx]);
			SAMPLE_COMM_VENC_Stop(VencChn[vencIdx]);
		}
	}

EXIT_VI_VPSS_UNBIND:
	if(TS_FALSE == pOpts->vivpss_bOnline){
		for(i = 0; i < camNum; i ++){
			SAMPLE_COMM_VI_UnBind_VPSS(i, 0, i);
		}
	}
	else{
		SAMPLE_PRT("do NOT need unbind vi and vpss\n");
	}

EXIT_VI_STOP:
	SAMPLE_COMM_VI_StopVi(&stViConfig);
	for(i = 0; i < camNum; i ++){
		SAMPLE_COMM_VPSS_Stop(i, VpssChnlNum);
	}
	SAMPLE_COMM_SYS_Exit();

	return s32Ret;
}

TS_S32 SAMPLE_VI_LDC_SPREAD(ALL_OPT_t * pOpts)
{
	SAMPLE_PRT("SAMPLE_VI_LDC_SPREAD IN ldc:%d, spread:%d\n", pOpts->alg_ldc, pOpts->alg_spread);

	TS_S32			   s32Ret = TS_SUCCESS;
	TS_S32			   i;

	VI_PIPE 		   ViPipe		  = 0;
	SAMPLE_VI_CONFIG_S stViConfig = {0};

	SIZE_S			   stSize;
	SIZE_S			   stVpssSize;
	VB_CONFIG_S 	   stVbConf;

	DYNAMIC_RANGE_E    enDynamicRange = DYNAMIC_RANGE_SDR8;
	VIDEO_FORMAT_E	   enVideoFormat  = VIDEO_FORMAT_LINEAR;
	COMPRESS_MODE_E    enCompressMode = COMPRESS_MODE_NONE;

	VPSS_GRP		VpssGrp = 0;
	VPSS_GRP_ATTR_S    stVpssGrpAttr;
	VPSS_CHN		   VpssChn		  = VPSS_CHN0;
	VPSS_CHN_ATTR_S    astVpssChnAttr[VPSS_MAX_PHY_CHN_NUM] = {0};

	TS_S32			s32ChnNum	  = 2;

	VENC_CHN		VencChn[2]	  = {0,1};
	PAYLOAD_TYPE_E	enPayLoad[2]  = {PT_H265, PT_H265};
	VENC_GOP_MODE_E enGopMode;
	VENC_GOP_ATTR_S stGopAttr;

	/*get picture size*/
	s32Ret = SAMPLE_COMM_SYS_GetPicSize(PIC_3840x2160, &stSize);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("get picture size failed!\n");
		return s32Ret;
	}
	s32Ret = SAMPLE_COMM_SYS_GetPicSize(PIC_2560x1440, &stVpssSize);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("get picture size failed!\n");
		return s32Ret;
	}
	stViConfig.s32WorkingViNum = 1; 
	for(i = 0; i < stViConfig.s32WorkingViNum; i ++){
		SAMPLE_PIPE_INFO_S * pstPipeInfo = &stViConfig.astViInfo[i].stPipeInfo;
		SAMPLE_CHN_INFO_S * pstChnInfo = &stViConfig.astViInfo[i].stChnInfo;

		pstPipeInfo->aPipe		= i;
		pstPipeInfo->enBitWid	= DATA_BITWIDTH_8;
		pstPipeInfo->enBayer	= E_BAYER_GRBG;
		pstPipeInfo->width		= stSize.u32Width;
		pstPipeInfo->height 	= stSize.u32Height;
		pstPipeInfo->frameRate	= 15;
		pstPipeInfo->enWdrMode	= TS_FALSE;
		pstPipeInfo->bIspByFly	= TS_FALSE;
		pstPipeInfo->bDynFpsSync= TS_FALSE;

		pstPipeInfo->enPixFmt	= PIXEL_FORMAT_NV_12;

		pstChnInfo->ViChn[0]	= 0;
		pstChnInfo->width[0]	= stSize.u32Width;
		pstChnInfo->height[0]	= stSize.u32Height;
		pstChnInfo->validChnlNum = 1;
		pstChnInfo->enPixFormat = PIXEL_FORMAT_NV_12;
		pstPipeInfo->enMastPipeMode = VI_ONLINE_VPSS_OFFLINE;
	}

	SAMPLE_PRT("#######stSize.u32Width=%d, stSize.u32Height=%d\n", stSize.u32Width, stSize.u32Height);

	/*config vb*/
	memset(&stVbConf, 0, sizeof(VB_CONFIG_S));
	stVbConf.u32MaxPoolCnt				= 1;
	stVbConf.astCommPool[0].u64BlkSize	= 1024;
	stVbConf.astCommPool[0].u32BlkCnt	= 1;

	s32Ret = SAMPLE_COMM_SYS_Init(&stVbConf);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("system init failed with %d!\n", s32Ret);
		return s32Ret;
	}
	SAMPLE_PRT("#######SAMPLE_COMM_SYS_Init OK\n");

	/*start vi*/
	s32Ret = SAMPLE_COMM_VI_StartVi(&stViConfig);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("start vi failed.s32Ret:0x%x !\n", s32Ret);
		goto EXIT_VI_STOP;
	}
	SAMPLE_PRT("#######SAMPLE_COMM_VI_StartVi OK\n");
	/*config vpss*/
	memset(&stVpssGrpAttr, 0, sizeof(VPSS_GRP_ATTR_S));
	stVpssGrpAttr.enGrpMode = VPSS_GRP_MODE_STREAM;
	stVpssGrpAttr.stFrameRate.s32SrcFrameRate	 = -1;
	stVpssGrpAttr.stFrameRate.s32DstFrameRate	 = -1;
	stVpssGrpAttr.enDynamicRange				 = DYNAMIC_RANGE_SDR8;
	stVpssGrpAttr.enPixelFormat 				 = PIXEL_FORMAT_NV_12;//enPixFormat;
	stVpssGrpAttr.u32MaxW								= stSize.u32Width;
	stVpssGrpAttr.u32MaxH								= stSize.u32Height;
	for(VpssChn = 0; VpssChn < s32ChnNum; VpssChn ++)
	{
		memset(&astVpssChnAttr[VpssChn], 0, sizeof(VPSS_CHN_ATTR_S));
		astVpssChnAttr[VpssChn].u32MaxW 					= stVpssSize.u32Width;
		astVpssChnAttr[VpssChn].u32MaxH 					= stVpssSize.u32Height;
		astVpssChnAttr[VpssChn].u32Width					= stVpssSize.u32Width;
		astVpssChnAttr[VpssChn].u32Height					= stVpssSize.u32Height;
		astVpssChnAttr[VpssChn].enChnMode					= VPSS_CHN_MODE_USER;
		astVpssChnAttr[VpssChn].enCompressMode				= enCompressMode;
		astVpssChnAttr[VpssChn].enDynamicRange				= enDynamicRange;
		astVpssChnAttr[VpssChn].enVideoFormat				= enVideoFormat;
		astVpssChnAttr[VpssChn].enPixelFormat				= PIXEL_FORMAT_NV_12;
		astVpssChnAttr[VpssChn].stFrameRate.s32SrcFrameRate = -1;
		astVpssChnAttr[VpssChn].stFrameRate.s32DstFrameRate = -1;
		astVpssChnAttr[VpssChn].u32Depth					= 5;
		astVpssChnAttr[VpssChn].bMirror 					= TS_FALSE;
		astVpssChnAttr[VpssChn].bFlip						= TS_FALSE;
		astVpssChnAttr[VpssChn].stAspectRatio.enMode		= ASPECT_RATIO_NONE;
		astVpssChnAttr[VpssChn].u32MemCount 	   = 2;
		astVpssChnAttr[VpssChn].bVpuLoop						   = TS_FALSE;
	}

	/*start vpss*/
	s32Ret = SAMPLE_COMM_VPSS_Start(VpssGrp, &stVpssGrpAttr, astVpssChnAttr, s32ChnNum);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("start vpss group failed. s32Ret: 0x%x !\n", s32Ret);
		goto EXIT_VI_STOP;
	}
	SAMPLE_PRT("#######SAMPLE_COMM_VPSS_Start OK\n");

	if (TS_SUCCESS != TS_MPI_VPSS_Start_Camera()) {
		SAMPLE_PRT("TS_MPI_VPSS_Start_Camera fail !\n");
	}
	SAMPLE_PRT("#######TS_MPI_VPSS_Start_Camera OK\n");

	/*bind*/
	s32Ret = SAMPLE_COMM_VI_Bind_VPSS(ViPipe, 0, VpssGrp);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("SAMPLE_COMM_VI_Bind_VPSS failed for %#x!\n", s32Ret);
		goto EXIT_VENC_H265_STOP;
	}
	SAMPLE_PRT("#######SAMPLE_COMM_VI_Bind_VPSS OK\n");

	enGopMode = VENC_GOPMODE_NORMALP;

	s32Ret = SAMPLE_COMM_VENC_GetGopAttr(enGopMode,&stGopAttr);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Venc Get GopAttr for %#x!\n", s32Ret);
		goto EXIT_VI_VPSS_UNBIND;
	}

	/***encode h.265 **/
	s32Ret = SAMPLE_COMM_VENC_Start(VencChn[0], enPayLoad[0], PIC_2560x1440, 15, SAMPLE_RC_CBR, 0, &stGopAttr);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Venc0 Start failed for %#x!\n", s32Ret);
		goto EXIT_VI_VPSS_UNBIND;
	}

	/***encode h.265 **/
	s32Ret = SAMPLE_COMM_VENC_Start(VencChn[1], enPayLoad[1], PIC_2560x1440, 15, SAMPLE_RC_CBR, 0, &stGopAttr);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Venc0 Start failed for %#x!\n", s32Ret);
		goto EXIT_VI_VPSS_UNBIND;
	}

	SAMPLE_PRT("SAMPLE_COMM_VENC_Start success!\n");

	for(i = 0; i < s32ChnNum; i ++)
	{
		s32Ret = SAMPLE_COMM_VPSS_Bind_VENC(VpssGrp, i, VencChn[i]);
		if (TS_SUCCESS != s32Ret)
		{
			SAMPLE_PRT("SAMPLE_COMM_VI_Bind_VPSS failed for %#x!\n", s32Ret);
			goto EXIT_VENC_H265_STOP;
		}
	}
	SAMPLE_PRT("SAMPLE_COMM_CPM_Bind_VENC success!\n");

	s32Ret = SAMPLE_COMM_VENC_StartGetStreamV2(VencChn, s32ChnNum, SAMPLE_VENC_RTSP);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Start Venc failed!\n");
		goto EXIT_VENC_H265_STOP;
	}
	SAMPLE_PRT("SAMPLE_COMM_VENC_StartGetStreamV2 success!\n");


	

	SAMPLE_COMM_SYS_LOOP_AND_WAIT(pOpts);

	SAMPLE_COMM_VENC_StopUpdateFps();
	SAMPLE_COMM_VENC_StopGetStream();

EXIT_VENC_H265_STOP:
	for(i = 0; i < s32ChnNum; i ++){
		SAMPLE_COMM_VPSS_UnBind_VENC(VpssGrp, i, VencChn[i]);
		SAMPLE_COMM_VENC_Stop(VencChn[i]);
	}

EXIT_VI_VPSS_UNBIND:
	SAMPLE_COMM_VI_UnBind_VPSS(ViPipe, 0, VpssGrp);
EXIT_VI_STOP:
	SAMPLE_COMM_VPSS_Stop(VpssGrp, s32ChnNum);
	SAMPLE_COMM_VI_StopVi(&stViConfig);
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

	if(TS_SUCCESS != sample_comm_parse_args(argc, argv, 8, NULL, &all_opt)){
		SAMPLE_VENC_Usage(argv[0]);
		return TS_FAILURE;
	}

	signal(SIGINT, SAMPLE_COMM_SYS_HandleSig);
	signal(SIGTERM, SAMPLE_COMM_SYS_HandleSig);

	switch (all_opt.choise)
	{
		case 0:
			if(all_opt.bFeedRaw)
				s32Ret = SAMPLE_VENC_SendRaw(&all_opt);
			else
				s32Ret = SAMPLE_VENC_H265_H264(&all_opt);
			break;
		case 1:
			s32Ret = SAMPLE_VENC_WdrSwitch(&all_opt);
			break;
		case 2:
			s32Ret = SAMPLE_VI_LDC_SPREAD(&all_opt);
			break;
		default:
			printf("the index is invaild!\n");
			SAMPLE_VENC_Usage(argv[0]);
			return TS_FAILURE;
	}

	if (TS_SUCCESS == s32Ret)
	{ printf("program exit normally!\n"); }
	else
	{ printf("program exit abnormally!\n"); }

	exit(s32Ret);
}


