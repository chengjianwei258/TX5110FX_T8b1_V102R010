
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <errno.h>
#include <sys/time.h>
#include <getopt.h>//getopt_long,optarg...

#include "sample_comm_base.h"
#include "sample_comm_util.h"
#include "sample_comm_sys.h"
#include "sample_comm_vi.h"
#include "sample_comm_isp.h"
#include "sample_comm_vpss.h"
#include "sample_comm_venc.h"
#include "sample_comm_aov.h"

#define echo_sysfs(x, y) system("echo \"" y "\" > \"" x "\"")

//static TS_CHAR **gppcArgv = NULL;
//static TS_S32 g_sample_venc_terminal_all = 0;

#define LOG(fmt, ...) printf(fmt, ##__VA_ARGS__)

void show_help(void)
{
    LOG(" Usage: sample_aov num\n");
	LOG("  > 0              run num round aov flow, save encode data when buffer full\n");
	LOG("  0                always run, save encode data every round\n");
	LOG("  -1               always run, save encode data when buffer full\n");
    LOG("\n");
}

/******************************************************************************
* function : show usage
******************************************************************************/
void SAMPLE_VENC_Usage(char* sPrgNm)
{

	printf("\nUsage: %s [index] [sub-option]\n\n", sPrgNm);

	printf("Tips:\n");
	printf("  Press Ctrl+C to exit.\n");

	printf("Index:\n");
	printf("\t  0) H.265 encoding with RTSP stream.\n");
	printf("\t  1) MJPEG and JPEG. Press \"Enter\" to capture.\n");
	printf("\t  2) Encode 200 frames from YUV input.\n");

    return;
}

TS_S32 SAMPLE_VENC_CheckArgs(ALL_OPT_t * pOpts)
{
	TS_S32 max_choise = 3;
	TS_S32 s32Ret = TS_FAILURE;

	if(!pOpts){
		return TS_FAILURE;
	}

	if(pOpts->choise >= max_choise){
		return TS_FAILURE;
	}

	do{
		if(0 == pOpts->choise){
			if(pOpts->vi.wdr == TS_TRUE){
				printf("case not support!!!\n");
				s32Ret = TS_FAILURE;
				return s32Ret;
			}
		}
		else if(1 == pOpts->choise){
			if(pOpts->camNum > 1) {
				printf("case not support!!!\n");
				s32Ret = TS_FAILURE;
				return s32Ret;
			}
			if(pOpts->vi.wdr == TS_TRUE){
				printf("case not support!!!\n");
				s32Ret = TS_FAILURE;
				return s32Ret;
			}
		}
		else if(2 == pOpts->choise){
			if(pOpts->camNum > 1) {
				printf("case not support!!!\n");
				s32Ret = TS_FAILURE;
				return s32Ret;
			}
			if(pOpts->vi.wdr == TS_TRUE){
				printf("case not support!!!\n");
				s32Ret = TS_FAILURE;
				return s32Ret;
			}
			if(strlen(pOpts->infilePath) == 0) {
				printf("Need yuv file input path!!!\n");
				s32Ret = TS_FAILURE;
				return s32Ret;
			}
			if(strlen(pOpts->outfilePath)  == 0) {
				printf("Need yuv file output path!!!\n");
				s32Ret = TS_FAILURE;
				return s32Ret;
			}
			if((pOpts->venc.chnl[0].height_yuv == 0) || (pOpts->venc.chnl[0].width_yuv == 0) ){
				printf("Need yuv file encoding size!!!\n");
				s32Ret = TS_FAILURE;
				return s32Ret;
			}
		}
		else if(3 == pOpts->choise){
		}
		else if(4 == pOpts->choise){
			if(pOpts->camNum > 1){
				SAMPLE_PRT("wdr do NOT support more than one camera\n");
				break;
			}
		}

		s32Ret = TS_SUCCESS;
	}while(0);

	return s32Ret;
}

#if 0
/******************************************************************************
* function : to process abnormal case
******************************************************************************/
void SAMPLE_VENC_HandleSig(TS_S32 signo)
{
	SAMPLE_PRT("\n\n\033[0;31mReceive signal %s, exit...!\033[0;39m\n\n", strsignal(signo));

    signal(SIGINT, SIG_IGN);
    signal(SIGTERM, SIG_IGN);
	g_sample_venc_terminal_all = 1;
}


static void SAMPLE_WAIT_Q_EXIT(ALL_OPT_t *pOpts)
{
	while(!g_sample_venc_terminal_all){
		if(pOpts->vi.userpic){
			if(access("/tmp/userpic_stop", F_OK) == 0)
			{
				remove("/tmp/userpic_stop");
				SAMPLE_PRT("vi userpic stop test\n");
				for(int i = 0; i < pOpts->camNum; i++){
					TS_MPI_VI_DisableUserPic(i);
				}
			}
			if(access("/tmp/userpic_start", F_OK) == 0)
			{
				remove("/tmp/userpic_start");
				SAMPLE_PRT("vi userpic start test\n");
				for(int i = 0; i < pOpts->camNum; i++){
					TS_MPI_VI_EnableUserPic(i);
				}
			}
		}
		usleep(100);
	}
}
#endif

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
        SAMPLE_PRT("SAMPLE_COMM_SYS_Init failed!\n");
        return s32Ret;
    }
	SAMPLE_PRT("SAMPLE_COMM_SYS_Init success!\n");

    s32Ret = SAMPLE_COMM_VI_StartVi(pstViConfig);
    if (TS_SUCCESS != s32Ret)
    {
        SAMPLE_COMM_SYS_Exit();
        SAMPLE_PRT("SAMPLE_COMM_VI_StartVi failed with %d!\n", s32Ret);
        return s32Ret;
    }

    return TS_SUCCESS;
}

TS_S32 SAMPLE_VENC_VPSS_Init(VPSS_GRP VpssGrp, SIZE_S * pPipeSize, SIZE_S * pChnlSize, TS_S32 * pMemCount,
	TS_S32 * pLoopDep, TS_BOOL * pbStitch, TS_S32 chnl_num)
{
#define ISP_VALID_FPS 13
#define ISP_VALID_FPS_TIME (int)(1000 / ISP_VALID_FPS)
#define ISP_VALID_WIDTH 20
#define ISP_VALID_MID_WIDTH 10 // 30(dsync_ms) - ISP_VALID_WIDTH
#define ISP_VALID_DELTA 8 // related to encode time joggle

	TS_S32 s32Ret = TS_FAILURE;
    VPSS_GRP_ATTR_S stVpssGrpAttr;
    VPSS_CHN_ATTR_S stVpssChnAttr[4];

#if 0
	LOOP_ENC_CFG_S stLoopEncCfg[2] = {
		{ 0, 1, 1 }, // inst_idx 0 sensorId 是否是主码流 下一帧编码通道
		{ 1, 1, 0 }, // inst_idx 1
	};
#else
	LOOP_ENC_CFG_S stLoopEncCfg[4] = {
		{ 0, 1, 1 }, // inst_idx 0 sensorId 是否是主码流 下一帧编码通道
		{ 0, 0, 2 }, // inst_idx 1
		{ 1, 1, 3 }, // inst_idx 2
		{ 1, 0, 0 } // inst_idx 3
	};
#endif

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
		stVpssChnAttr[i].u32Align						= 16;

		if(pLoopDep[i] > 0){
			int idx = VpssGrp * 2 + i;
			stVpssChnAttr[i].stFastFlow.stLoopEncCfg = stLoopEncCfg[idx];
			if (VpssGrp == 0) {
				if (i == 0) {
					stVpssChnAttr[i].stFastFlow.s8Index = 0;
					stVpssChnAttr[i].stFastFlow.enFastFlow = FAST_FLOW_MODE_LOOP1;
					stVpssChnAttr[i].stFastFlow.u32Depth = 24;
					stVpssChnAttr[i].stFastFlow.s8SyncChannel = 2;
					stVpssChnAttr[i].stFastFlow.u32MinTiming = ISP_VALID_WIDTH + ISP_VALID_MID_WIDTH;
					stVpssChnAttr[i].stFastFlow.u32MaxTiming = ISP_VALID_FPS_TIME - ISP_VALID_WIDTH - ISP_VALID_MID_WIDTH + ISP_VALID_DELTA;
				} else {
					stVpssChnAttr[i].stFastFlow.s8Index = -1;
					stVpssChnAttr[i].stFastFlow.enFastFlow = FAST_FLOW_MODE_NORMAL;
					stVpssChnAttr[i].stFastFlow.u32Depth = 0;
					stVpssChnAttr[i].stFastFlow.s8SyncChannel = 2;
				}
			} else {
				if (i == 0) {
					stVpssChnAttr[i].stFastFlow.s8Index = 2;
					stVpssChnAttr[i].stFastFlow.enFastFlow = FAST_FLOW_MODE_LOOP1;
					stVpssChnAttr[i].stFastFlow.u32Depth = 24;
					stVpssChnAttr[i].stFastFlow.s8SyncChannel = 2;
					stVpssChnAttr[i].stFastFlow.u32MinTiming = 0;
					stVpssChnAttr[i].stFastFlow.u32MaxTiming = ISP_VALID_FPS_TIME - ISP_VALID_WIDTH - ISP_VALID_MID_WIDTH + ISP_VALID_DELTA;
				} else {
					stVpssChnAttr[i].stFastFlow.s8Index = -1;
					stVpssChnAttr[i].stFastFlow.enFastFlow = FAST_FLOW_MODE_NORMAL;
					stVpssChnAttr[i].stFastFlow.u32Depth = 0;
					stVpssChnAttr[i].stFastFlow.s8SyncChannel = 2;
				}
			}
			SAMPLE_PRT(
				" --> stVpssChnAttr[%d].stFastFlow.s8Index: %d, enFastFlow: %d, u32Depth: %d, s8SyncChannel: %d, u32MinTiming: %d, u32MaxTiming: %d !\n",
				i, stVpssChnAttr[i].stFastFlow.s8Index, stVpssChnAttr[i].stFastFlow.enFastFlow,
				stVpssChnAttr[i].stFastFlow.u32Depth, stVpssChnAttr[i].stFastFlow.s8SyncChannel,
				stVpssChnAttr[i].stFastFlow.u32MinTiming, stVpssChnAttr[i].stFastFlow.u32MaxTiming);
		}
    }

    s32Ret = SAMPLE_COMM_VPSS_Start(VpssGrp, &stVpssGrpAttr,  stVpssChnAttr, chnl_num);
    if(s32Ret != TS_SUCCESS)
    {
        SAMPLE_PRT("start VPSS fail for %#x!\n", s32Ret);
    }
    return s32Ret;
}

TS_S32 SAMPLE_AOV(ALL_OPT_t * pOpts)
{
	TS_S32			s32Ret, i;
	TS_BOOL 		bVivpssOnline = TS_TRUE;

	TS_BOOL			bIspByfly = TS_FALSE;
	VI_PIPE 		ViPipe;
	SAMPLE_VI_CONFIG_S stViConfig = {0};
	SIZE_S			stSize_vipipe = {1920, 1080};
	TS_S32			camNum = 2;

	VPSS_GRP		VpssGrp;
	SIZE_S			stSize_vpssChnl[] = {{1920, 1080}, {640, 360}};
	TS_S32			memCount_tbl[] = {1, 1};
	TS_S32			loopDep_tbl[] = {0};
	TS_BOOL			stitch_tbl[] = {0};
	TS_S32			VpssChnlNum = 2;

	VENC_CHN		VencChn[] = {0, 1};
	VENC_GOP_MODE_E enGopMode;
	VENC_GOP_ATTR_S stGopAttr = {0};
	TS_S32			vencNum = 2;
	SAMPLE_VENC_CHNL_ATTR_S vencAttrs[2] = {0};
	SAMPLE_VENC_CHNL_ATTR_S * pVencAttr = &vencAttrs[0];

	pVencAttr->enType = PT_H264;
	pVencAttr->u32FrameRate = pOpts->vi.fps;
	pVencAttr->enRcMode = SAMPLE_RC_CBR;
	pVencAttr->u32Profile = 0;
	pVencAttr->u32Bitrate = 1000;
	pVencAttr->u32Gop = 50;
	pVencAttr->s32RotateDegree = 0;
	memcpy(&pVencAttr->stGopAttr, &stGopAttr, sizeof(stGopAttr));
	if(loopDep_tbl[0] > 0){
		pVencAttr->fast_flow_mode = TS_VENC_FAST_FLOW_MODE_LOOP;
	}
	
	pVencAttr->buf_size = 2000000;
	pVencAttr->super_frame_mode = SUPERFRM_NONE;
	pVencAttr->super_I_frm_bits_thr = 0;//10000000;
	pVencAttr->super_P_frm_bits_thr = 0;//10000000;
	
	SAMPLE_COMM_SYS_GetPicSizeE(stSize_vpssChnl[0].u32Width, stSize_vpssChnl[0].u32Height, &pVencAttr->enSize);
	memcpy(&vencAttrs[1], &vencAttrs[0], sizeof(SAMPLE_VENC_CHNL_ATTR_S));

	SAMPLE_PRT("venc[%d] : payload=%s@%d, rcMode=%s@%d, fps=%d, gop=%d, wh=[%d,%d], sizeE=%d, is_shared_ring_buf=%d, shared_ring_buf_size=%d bufSize=%d\n",
		vencNum, 
		pVencAttr->enType == PT_H265 ? "h265" : "otherPT", pVencAttr->enType,
		pVencAttr->enRcMode == SAMPLE_RC_CBR ? "cbr" : "otherRC", pVencAttr->enRcMode,
		pVencAttr->u32FrameRate,
		pVencAttr->u32Gop,
		stSize_vpssChnl[0].u32Width, stSize_vpssChnl[0].u32Height,
		pVencAttr->enSize,
		pVencAttr->is_shared_ring_buf,
		pVencAttr->shared_ring_buf_size,
		pVencAttr->buf_size);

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
		//system("echo dsync_ms 30 >/proc/isp_stat");
	}

	s32Ret = SAMPLE_VENC_VI_Init(&stViConfig);
	if(s32Ret != TS_SUCCESS)
	{
		SAMPLE_PRT("Init VI err for %#x!\n", s32Ret);
		return TS_FAILURE;
	}

	for(i = 0; i < camNum; i ++){
		VpssGrp = i;
		s32Ret = SAMPLE_VENC_VPSS_Init(VpssGrp, &stSize_vipipe, stSize_vpssChnl, memCount_tbl, loopDep_tbl, stitch_tbl, VpssChnlNum);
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

	s32Ret = SAMPLE_COMM_VENC_StartEx(VencChn[0], &vencAttrs[0]);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Venc Start failed for %#x!\n", s32Ret);
		goto EXIT_VI_VPSS_UNBIND;
	}
	
	s32Ret = SAMPLE_COMM_VPSS_Bind_VENC(0, 0, VencChn[0]);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Venc Get GopAttr failed for %#x!\n", s32Ret);
		goto EXIT_VENC_H265_STOP;
	}

	s32Ret = SAMPLE_COMM_VENC_StartEx(VencChn[1], &vencAttrs[1]);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Venc Start failed for %#x!\n", s32Ret);
		goto EXIT_VI_VPSS_UNBIND;
	}
	
	s32Ret = SAMPLE_COMM_VPSS_Bind_VENC(1, 0, VencChn[1]);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Venc Get GopAttr failed for %#x!\n", s32Ret);
		goto EXIT_VENC_H265_STOP;
	}

	/******************************************
	 stream save process
	******************************************/
	SAMPLE_VENC_CONSUME_TYPE type = SAMPLE_VENC_RTSP;
	if(pOpts->bOutfileValid){
		SAMPLE_COMM_VENC_SetTestSavePath(pOpts->outfilePath);
		type = SAMPLE_VENC_RTSP;
	}
	s32Ret = SAMPLE_COMM_AOV_VENC_StartGetStreamV2(VencChn, vencNum, type);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Start Venc failed!\n");
		goto EXIT_VENC_H265_STOP;
	}

    //SAMPLE_COMM_AOV_SET_VinRecvNum(260);
    if (TS_SUCCESS != TS_MPI_VPSS_Start_Camera()) {
		SAMPLE_PRT("TS_MPI_VPSS_Start_Camera fail !\n");
    }

	// 退出
	SAMPLE_COMM_SYS_LOOP_AND_WAIT(pOpts);

	/******************************************
	 exit process
	******************************************/
	SAMPLE_COMM_AOV_VENC_StopGetStream();
	SAMPLE_PRT("\nStart Exiting\n");

EXIT_VENC_H265_STOP:
	SAMPLE_COMM_VPSS_UnBind_VENC(0, 0, VencChn[0]);
	SAMPLE_COMM_VENC_Stop(VencChn[0]);
	SAMPLE_COMM_VPSS_UnBind_VENC(1, 0, VencChn[1]);
	SAMPLE_COMM_VENC_Stop(VencChn[1]);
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

int g_aov_rounds = 1000000;

/******************************************************************************
* function	  : main()
* Description : video venc sample
******************************************************************************/
int main(int argc, char *argv[])
{
	TS_S32 s32Ret = 0;
	ALL_OPT_t all_opt = {0};

	SAMPLE_COMM_SYS_ShowVersion(argv[0]);

	if(TS_SUCCESS != sample_comm_parse_args(argc, argv, 3, SAMPLE_VENC_CheckArgs, &all_opt)){
		SAMPLE_VENC_Usage(argv[0]);
		return TS_FAILURE;
	}

	signal(SIGINT, SAMPLE_COMM_SYS_HandleSig);
	signal(SIGTERM, SAMPLE_COMM_SYS_HandleSig);

	SAMPLE_COMM_SYS_CLEAR_FLAGS();

	#if 0
    g_aov_rounds = atoi(argv[1]);
    SAMPLE_PRT("aov_rounds:%d\n", g_aov_rounds);
    if (g_aov_rounds < -1 ) {
        show_help();
        return -1;
    }
	#endif

	SAMPLE_AOV(&all_opt);
	
	if (TS_SUCCESS == s32Ret)
	{ printf("program exit normally!\n"); }
	else
	{ printf("program exit abnormally!\n"); }

	exit(s32Ret);
}



