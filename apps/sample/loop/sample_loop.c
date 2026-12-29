/*********************************************************************************************
 * Copyright (C) 2021-2025 Tsing Micro Intelligent Tech. Co., Ltd.
 *
 * @File Name: sample_loop.c
 * @Created Time: Tue 24 Dec 2024 06:59:49 PM CST
 * @Author: Tsingmicro .
 * @Description: .
 * @History: created .
 *
 ********************************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <errno.h>
#include <sys/time.h>
#include <getopt.h>  //getopt_long,optarg...
#include <termios.h>
#include <unistd.h>
#include <setjmp.h>
#include <execinfo.h>

#include "sample_comm_base.h"
#include "sample_comm_util.h"
#include "sample_comm_sys.h"
#include "sample_comm_vi.h"
#include "sample_comm_isp.h"
#include "sample_comm_vpss.h"
#include "sample_comm_venc.h"

static TS_BOOL s_bIsRunning = TS_FALSE;

static TS_BOOL s_bIsStitchMode = TS_FALSE;

static TS_BOOL s_bIsAfbcEnable = TS_FALSE;

/*
    1. query from isp drv
    2. get from UI
    3. get from config file
    4. initial
*/
static MODE_SETTING_S g_sample_venc_modeSetting_list[] = {
    // {1,TS_TRUE,PIC_1080P, 8, 15, 0, DATA_BITWIDTH_8, E_BAYER_GRBG},
    // {1,TS_TRUE,PIC_2560x1440, 8, 15, 0, DATA_BITWIDTH_8, E_BAYER_GRBG},
    // {1,TS_TRUE,PIC_2688x1520, 10, 25, 0, DATA_BITWIDTH_10, BAYER_RGGB},
    // {2,TS_TRUE,PIC_2560x1440, 8, 15, 0, DATA_BITWIDTH_8, E_BAYER_GRBG},
    { 2, TS_FALSE, PIC_1080P, 8, 12, 0, DATA_BITWIDTH_8, E_BAYER_GRBG },
    // { 1, TS_FALSE, PIC_2560x1440, 8, 12, 0, DATA_BITWIDTH_8, E_BAYER_GRBG },
    // { 1, TS_FALSE, PIC_3840x2160, 8, 12, 0, DATA_BITWIDTH_8, E_BAYER_GRBG },
    { 1, TS_FALSE, PIC_1080P, 8, 12, 0, DATA_BITWIDTH_8, E_BAYER_GRBG },
    { 1, TS_FALSE, PIC_1080P, 8, 23, 0, DATA_BITWIDTH_8, E_BAYER_GRBG },
    { 1, TS_FALSE, PIC_2560x1440, 8, 21, 0, DATA_BITWIDTH_8, E_BAYER_GRBG },
    { 2, TS_TRUE, PIC_1080P, 8, 12, 0, DATA_BITWIDTH_8, E_BAYER_GRBG },
    { 2, TS_FALSE, PIC_1080P, 8, 12, 0, DATA_BITWIDTH_8, E_BAYER_GRBG },
    { 3, TS_TRUE, PIC_1080P, 8, 10, 0, DATA_BITWIDTH_8, E_BAYER_GRBG },
    // { 2, TS_TRUE, PIC_2304x1296, 8, 13, 0, DATA_BITWIDTH_8, E_BAYER_GRBG },
};

/**
 * @brief
 * @param pArgs
 * @author Tsingmicro
 * @date 2024-12-24
 * @return
 */
static TS_VOID SAMPLE_VENC_Usage(const TS_CHAR *pArgs)
{
    printf("\nUsage: %s [index] [sub-option]\n\n", pArgs);

    printf("option list:\n");
    printf("\t 0) The supported resolution is 1920x1080 (Dual on-line) !.\n");
    printf("\t 1) The supported resolution is 2304x1296 (Dual on-line) !.\n");

    return;
}

/**
 * @brief
 * @param u32Index
 * @author Tsingmicro
 * @date 2024-12-23
 */
static TS_VOID SAMPLE_VENC_ShowModeInfo(const TS_U32 u32Index)
{
    printf("\n\n Tips: If you choose dual online, you will need to set the sensor timing in advance !. \n\n");

    printf("Index:\n");

    TS_S32 arraySize = sizeof(g_sample_venc_modeSetting_list) / sizeof(MODE_SETTING_S);
    for (TS_S32 i = 0; i < arraySize; i++) {
        SIZE_S          stSize  = { 0 };
        MODE_SETTING_S *setting = &(g_sample_venc_modeSetting_list[i]);

        SAMPLE_COMM_SYS_GetPicSize(setting->enSize, &stSize);

        // LOOP 拼接用例
        if (i == 4) {
             printf("\n\t stitch mode:\n");
        }

        // 三目用例
        if (i == 6) {
             printf("\n\t Triple-Camera mode:\n");
        }

        printf("\t %d) numSensor: %d, on-line: %s, enSize: %dx%d, minFps: %d, maxFps: %d, wdr_mode: %d, bit_width: %d, enBayer: %d\n", i, setting->numCam, setting->isOnLine ? "true" : "false",
               stSize.u32Width, stSize.u32Height, setting->minFps, setting->maxFps, setting->wdr_mode, setting->bit_width, setting->enBayer);
    }

    printf("\n");

    return;
}

static jmp_buf env;  // 用于 setjmp/longjmp 的跳转


#define BT_BUF_SIZE 100

// 打印堆栈跟踪信息
void print_stack_trace() {
    int nptrs;
    void *buffer[BT_BUF_SIZE];
    char **strings;

    // 获取当前堆栈帧
    nptrs = backtrace(buffer, BT_BUF_SIZE);
    fprintf(stderr, "\n--- Stack trace (depth: %d) ---\n", nptrs);

    // 转换地址为可读字符串
    strings = backtrace_symbols(buffer, nptrs);
    if (strings == NULL) {
        perror("backtrace_symbols");
        exit(EXIT_FAILURE);
    }

    // 打印堆栈信息
    for (int j = 0; j < nptrs; j++) {
        fprintf(stderr, "#%d %s\n", j, strings[j]);
    }

    free(strings);
    fprintf(stderr, "-------------------------------\n");
}


/**
 * @brief
 * @param signo
 * @author Tsingmicro
 * @date 2024-12-24
 * @return
 */
static TS_VOID SAMPLE_VENC_HandleSig(TS_S32 signo)
{
    SAMPLE_PRT("\n\n\033[0;31mReceive signal %s, exit...!\033[0;39m\n\n", strsignal(signo));

    signal(SIGINT, SIG_IGN);
    signal(SIGTERM, SIG_IGN);


	sleep(1);
    if (signo == SIGSEGV) {
        print_stack_trace();
    }

    s_bIsRunning = TS_FALSE;

    longjmp(env, 1);  // 跳回到 setjmp 处
}

/**
 * @brief
 * @author Tsingmicro
 * @date 2024-12-24
 * @return
 */
static TS_VOID SAMPLE_WAIT_Q_EXIT(TS_VOID)
{
    while (s_bIsRunning) {
        ts_usleep(1000 * 50);
    }
}

/**
 * @brief
 * @param pstViConfig
 * @author Tsingmicro
 * @date 2024-12-19
 * @return
 */
static TS_S32 SAMPLE_VI_Init(SAMPLE_VI_CONFIG_S *pstViConfig)
{
    TS_S32      s32Ret = TS_FAILURE;
    VB_CONFIG_S stVbConf;

    stVbConf.astCommPool[0].u64BlkSize = 640 * 360 * 3 / 2;  // u64BlkSize;
    stVbConf.astCommPool[0].u32BlkCnt  = 1;                  // SAMPLE_COMM_VENC_Get_int_fromKeyboard("blk cnt");
    stVbConf.u32MaxPoolCnt             = 1;
    printf("u64BlkSize: %llu, u32BlkCnt: %u, u32MaxPoolCnt: %u\n", stVbConf.astCommPool[0].u64BlkSize, stVbConf.astCommPool[0].u32BlkCnt, stVbConf.u32MaxPoolCnt);
    // stVbConf.astCommPool[0].u64BlkSize   = 1024;
    // stVbConf.astCommPool[0].u32BlkCnt	  = 1;
    // stVbConf.u32MaxPoolCnt = 1;

    s32Ret = SAMPLE_COMM_SYS_Init(&stVbConf);
    if (TS_SUCCESS != s32Ret) {
        SAMPLE_PRT("SAMPLE_COMM_SYS_GetPicSize failed!\n");
        return s32Ret;
    }

    s32Ret = SAMPLE_COMM_VI_StartVi(pstViConfig);
    if (TS_SUCCESS != s32Ret) {
        SAMPLE_COMM_SYS_Exit();
        SAMPLE_PRT("SAMPLE_COMM_VI_StartVi failed with %d!\n", s32Ret);
        return s32Ret;
    }

    return TS_SUCCESS;
}

#define ISP_VALID_FPS 13
#define ISP_VALID_FPS_TIME ( int )(1000 / ISP_VALID_FPS)
#define ISP_VALID_WIDTH 20
#define ISP_VALID_MID_WIDTH 10  // 30(dsync_ms) - ISP_VALID_WIDTH
#define ISP_VALID_DELTA 8       // related to encode time joggle


static TS_S32 SAMPLE_VENC_VPSS_SET_LOOP_PARAM(VPSS_GRP VpssGrp, TS_S32 i, VPSS_CHN_ATTR_S *stVpssChnAttr)
{

    if (VpssGrp == 0) {
        if (i == 0) {
            stVpssChnAttr[i].stFastFlow.s8Index       = 0;                     // all_opt->rsz0.index;
            stVpssChnAttr[i].stFastFlow.enFastFlow    = FAST_FLOW_MODE_LOOP1;  // FAST_FLOW_MODE_STITCH;//all_opt->rsz0.mode;
            stVpssChnAttr[i].stFastFlow.u32Depth      = 12*2;
            stVpssChnAttr[i].stFastFlow.s8SyncChannel = 2;
            stVpssChnAttr[i].stFastFlow.u32MinTiming  = ISP_VALID_WIDTH + ISP_VALID_MID_WIDTH;
            stVpssChnAttr[i].stFastFlow.u32MaxTiming  = ISP_VALID_FPS_TIME - ISP_VALID_WIDTH - ISP_VALID_MID_WIDTH + ISP_VALID_DELTA;
        } else {
            stVpssChnAttr[i].stFastFlow.s8Index       = -1;
            stVpssChnAttr[i].stFastFlow.enFastFlow    = FAST_FLOW_MODE_NORMAL;
            stVpssChnAttr[i].stFastFlow.u32Depth      = 0;
            stVpssChnAttr[i].stFastFlow.s8SyncChannel = 2;
        }
    } else {
        if (i == 0) {
            stVpssChnAttr[i].stFastFlow.s8Index       = 2;                     // all_opt->rsz1.index;
            stVpssChnAttr[i].stFastFlow.enFastFlow    = FAST_FLOW_MODE_LOOP1;  // FAST_FLOW_MODE_STITCH;//all_opt->rsz1.mode;
            stVpssChnAttr[i].stFastFlow.u32Depth      = 12*2;                    // all_opt->rsz1.depth; //?..............
            stVpssChnAttr[i].stFastFlow.s8SyncChannel = 2;
            stVpssChnAttr[i].stFastFlow.u32MinTiming  = 0;
            stVpssChnAttr[i].stFastFlow.u32MaxTiming  = ISP_VALID_FPS_TIME - ISP_VALID_WIDTH - ISP_VALID_MID_WIDTH + ISP_VALID_DELTA;
        } else {

            stVpssChnAttr[i].stFastFlow.s8Index       = -1;
            stVpssChnAttr[i].stFastFlow.enFastFlow    = FAST_FLOW_MODE_NORMAL;
            stVpssChnAttr[i].stFastFlow.u32Depth      = 0;
            stVpssChnAttr[i].stFastFlow.s8SyncChannel = 2;
        }
    }

    return TS_SUCCESS;
}
static TS_S32 SAMPLE_VENC_VPSS_SET_LOOP_STITCH_PARAM(VPSS_GRP VpssGrp, TS_S32 i, VPSS_CHN_ATTR_S *stVpssChnAttr){

    if (VpssGrp == 0) {
        if (i == 0) {
            stVpssChnAttr[i].stFastFlow.s8Index       = 0;                      // all_opt->rsz0.index;
            stVpssChnAttr[i].stFastFlow.enFastFlow    = FAST_FLOW_MODE_LOOP_STITCH;  // all_opt->rsz0.mode;
            stVpssChnAttr[i].stFastFlow.u32Depth      = 12*2;                    // all_opt->rsz1.depth; //?..............
            stVpssChnAttr[i].stFastFlow.s8SyncChannel = 3;
            stVpssChnAttr[i].stFastFlow.u32MinTiming  = ISP_VALID_WIDTH + ISP_VALID_MID_WIDTH;
            stVpssChnAttr[i].stFastFlow.u32MaxTiming  = ISP_VALID_FPS_TIME - ISP_VALID_WIDTH - ISP_VALID_MID_WIDTH + ISP_VALID_DELTA;
        } else {
            stVpssChnAttr[i].stFastFlow.s8Index       = 1;
            stVpssChnAttr[i].stFastFlow.enFastFlow    = FAST_FLOW_MODE_STITCH;
            stVpssChnAttr[i].stFastFlow.u32Depth      = 12*2;
            stVpssChnAttr[i].stFastFlow.s8SyncChannel = 3;
        }
    } else {
        if (i == 0) {
            stVpssChnAttr[i].stFastFlow.s8Index       = -1;                     // all_opt->rsz1.index;
            stVpssChnAttr[i].stFastFlow.enFastFlow    = FAST_FLOW_MODE_LOOP_STITCH;  // all_opt->rsz1.mode;
            stVpssChnAttr[i].stFastFlow.u32Depth      = 12*2;                    // all_opt->rsz1.depth; //?..............
            stVpssChnAttr[i].stFastFlow.s8SyncChannel = 3;
            stVpssChnAttr[i].stFastFlow.u32MinTiming  = 0;
            stVpssChnAttr[i].stFastFlow.u32MaxTiming  = ISP_VALID_FPS_TIME - ISP_VALID_WIDTH - ISP_VALID_MID_WIDTH + ISP_VALID_DELTA;
        } else {
            stVpssChnAttr[i].stFastFlow.s8Index       = -1;
            stVpssChnAttr[i].stFastFlow.enFastFlow    = FAST_FLOW_MODE_STITCH;  // FAST_FLOW_MODE_NORMAL;
            stVpssChnAttr[i].stFastFlow.u32Depth      = 12*2;
            stVpssChnAttr[i].stFastFlow.s8SyncChannel = 3;
        }
    }
    return TS_SUCCESS;
}


/**
 * @brief
 * @param VpssGrp
 * @param enPixelFormat
 * @param pVpssGrpSize
 * @param pVpssChnSize
 * @param chnNum
 * @author Tsingmicro
 * @date 2024-12-23
 * @return
 */
static TS_S32 SAMPLE_VENC_VPSS_Init(VPSS_GRP VpssGrp, PIXEL_FORMAT_E enPixelFormat, SIZE_S *pVpssGrpSize, SIZE_S *pVpssChnSize, const TS_U32 chnNum, TS_S32 s32ViNum)
{
    TS_S32          s32Ret           = TS_FAILURE;
    VPSS_GRP_ATTR_S stVpssGrpAttr    = { 0 };
    VPSS_CHN_ATTR_S stVpssChnAttr[4] = { 0 };

    stVpssGrpAttr.enPixelFormat               = enPixelFormat;
    stVpssGrpAttr.enGrpMode                   = VPSS_GRP_MODE_STREAM;
    stVpssGrpAttr.enDynamicRange              = DYNAMIC_RANGE_SDR8;
    stVpssGrpAttr.u32MaxW                     = pVpssGrpSize->u32Width;
    stVpssGrpAttr.u32MaxH                     = pVpssGrpSize->u32Height;
    stVpssGrpAttr.stFrameRate.s32SrcFrameRate = -1;
    stVpssGrpAttr.stFrameRate.s32DstFrameRate = -1;

    for (TS_S32 i = 0; i < chnNum; i++) {
        memset(&stVpssChnAttr[i], 0, sizeof(VPSS_CHN_ATTR_S));
        SAMPLE_PRT("pVpssChnSize[%d].u32Width: %d, pVpssChnSize[%d].u32Height: %d !\n", i, pVpssChnSize[i].u32Width, i, pVpssChnSize[i].u32Height);

        stVpssChnAttr[i].u32Width                    = pVpssChnSize[i].u32Width;
        stVpssChnAttr[i].u32Height                   = pVpssChnSize[i].u32Height;
        stVpssChnAttr[i].enChnMode                   = VPSS_CHN_MODE_USER;
        stVpssChnAttr[i].enCompressMode              = COMPRESS_MODE_NONE;  // COMPRESS_MODE_SEG;
        stVpssChnAttr[i].enDynamicRange              = DYNAMIC_RANGE_SDR8;
        stVpssChnAttr[i].enPixelFormat               = enPixelFormat;
        stVpssChnAttr[i].enVideoFormat               = VIDEO_FORMAT_LINEAR;
        stVpssChnAttr[i].stFrameRate.s32SrcFrameRate = -1;
        stVpssChnAttr[i].stFrameRate.s32DstFrameRate = -1;
        stVpssChnAttr[i].u32Depth                    = 3;
        stVpssChnAttr[i].bMirror                     = TS_FALSE;
        stVpssChnAttr[i].bFlip                       = TS_FALSE;
        stVpssChnAttr[i].stAspectRatio.enMode        = ASPECT_RATIO_NONE;
        stVpssChnAttr[i].u32MaxW                     = pVpssChnSize[i].u32Width;
        stVpssChnAttr[i].u32MaxH                     = pVpssChnSize[i].u32Height;
        stVpssChnAttr[i].u32MemCount                 = 1;
        stVpssChnAttr[i].bVpuLoop                    = TS_FALSE;

        if(s32ViNum == 3 && s_bIsStitchMode == TS_FALSE){
            stVpssChnAttr[i].stFastFlow.u8VpeNotOut = 1;
        }

        if(s_bIsAfbcEnable){
            if(i%2 == 0){
                stVpssChnAttr[i].bAfbcEnable = TS_TRUE;
            }
        }
#if 1
        LOOP_ENC_CFG_S stLoopEncCfg[4] = {
            { 0, 1, 1 },  // inst_idx 0 sensorId 是否是主码流 下一帧编码通道
            { 0, 0, 2 },  // inst_idx 1
            { 1, 1, 3 },  // inst_idx 2
            { 1, 0, 0 }   // inst_idx 3
        };



        int idx                                  = VpssGrp * 2 + i;
        stVpssChnAttr[i].stFastFlow.stLoopEncCfg = stLoopEncCfg[idx];

        if(s_bIsStitchMode == TS_FALSE){
            SAMPLE_VENC_VPSS_SET_LOOP_PARAM(VpssGrp, i, stVpssChnAttr);
        }else{
            SAMPLE_VENC_VPSS_SET_LOOP_STITCH_PARAM(VpssGrp, i, stVpssChnAttr);
        }

        SAMPLE_PRT(" --> stVpssChnAttr[%d].stFastFlow.s8Index: %d, enFastFlow: %d, u32Depth: %d, s8SyncChannel: %d, u32MinTiming: %d, u32MaxTiming: %d !\n", i, stVpssChnAttr[i].stFastFlow.s8Index,
                   stVpssChnAttr[i].stFastFlow.enFastFlow, stVpssChnAttr[i].stFastFlow.u32Depth, stVpssChnAttr[i].stFastFlow.s8SyncChannel, stVpssChnAttr[i].stFastFlow.u32MinTiming,
                   stVpssChnAttr[i].stFastFlow.u32MaxTiming);
    }
#endif

    s32Ret = SAMPLE_COMM_VPSS_Start(VpssGrp, &stVpssGrpAttr, stVpssChnAttr, chnNum);
    if (s32Ret != TS_SUCCESS) {
        SAMPLE_PRT("VPSS Start failed for %#x!\n", s32Ret);
    }

    return s32Ret;
}


static TS_S32 SAMPLE_SETUP_VI_CONFIG(SAMPLE_VI_CONFIG_S *pstViConfig, TS_S32 s32ViNum,
    SIZE_S *pstViPipvSize, TS_S32 s32MaxFps, ISP_BAYER_FORMAT_E  enBayer,
    TS_S32 s32IsOnLine, TS_S32 s32BitWidth, TS_BOOL bLowDelay){

    pstViConfig->s32WorkingViNum = s32ViNum;

    for (TS_S32 i = 0; i < pstViConfig->s32WorkingViNum; i++) {

        SAMPLE_CHN_INFO_S  *pstChnInfo  = &pstViConfig->astViInfo[i].stChnInfo;
        SAMPLE_PIPE_INFO_S *pstPipeInfo = &pstViConfig->astViInfo[i].stPipeInfo;

        pstPipeInfo->aPipe       = i;
        pstPipeInfo->enWdrMode   = WDR_MODE_NONE;
        pstPipeInfo->width       = pstViPipvSize->u32Width;
        pstPipeInfo->height      = pstViPipvSize->u32Height;
        pstPipeInfo->frameRate   = s32MaxFps;
        pstPipeInfo->enBayer     = enBayer;
        pstPipeInfo->enBitWid    = s32BitWidth;
        pstPipeInfo->bIspByFly   = s32IsOnLine;
        pstPipeInfo->bDynFpsSync = TS_FALSE;
        if(s32ViNum == 1 && (pstPipeInfo->bIspByFly != TS_FALSE || pstPipeInfo->bDynFpsSync != TS_FALSE)){
            SAMPLE_PRT("ERROR: s32ViNum %d bIspByFly %d bDynFpsSync %d \n", s32ViNum, pstPipeInfo->bIspByFly, pstPipeInfo->bDynFpsSync);
            return TS_FAILURE;
        }
		else if((TS_TRUE == s32IsOnLine) && (2 == s32ViNum)){
			pstPipeInfo->bDynFpsSync = TS_TRUE;
		}

        if (TS_TRUE == bLowDelay) {
            pstPipeInfo->enMastPipeMode = VI_ONLINE_VPSS_ONLINE;
            pstPipeInfo->enPixFmt       = PIXEL_FORMAT_RGB_888;
        } else {
            pstPipeInfo->enMastPipeMode = VI_ONLINE_VPSS_OFFLINE;
            pstPipeInfo->enPixFmt       = PIXEL_FORMAT_NV_12;
        }

        pstChnInfo->ViChn[0]     = 0;
        pstChnInfo->width[0]     = pstViPipvSize->u32Width;
        pstChnInfo->height[0]    = pstViPipvSize->u32Height;
        pstChnInfo->validChnlNum = 1;
        pstChnInfo->enPixFormat  = PIXEL_FORMAT_NV_12;
    }

    return TS_SUCCESS;
}


static TS_S32 SAMPLE_VPSS_Init(TS_S32 s32ViNum, TS_S32 s32VpssChnNum, SIZE_S *pVpssGrpSize,
    SIZE_S *pstVpssChnSize, PIXEL_FORMAT_E enPixFormat)
{

    for (TS_S32 i = 0; i < s32ViNum; i++) {

        VPSS_GRP vpssGrp = i;
        CHECK_RET_GOTO(SAMPLE_VENC_VPSS_Init(vpssGrp, enPixFormat, pVpssGrpSize, pstVpssChnSize, s32VpssChnNum, s32ViNum), FAIL);

    }

    return TS_SUCCESS;

FAIL:
    return TS_FAILURE;
}

static TS_S32 SAMPLE_VPSS_BIND_VI(TS_S32 s32ViNum, TS_BOOL bLowDelay)
{

    if (TS_FALSE != bLowDelay) {
        return TS_SUCCESS;
    }

    for (TS_S32 i = 0; i < s32ViNum; i++) {

        VPSS_GRP vpssGrp = i;
        VI_PIPE  viPipe = i;

        CHECK_RET_GOTO(SAMPLE_COMM_VI_Bind_VPSS(viPipe, 0, vpssGrp), FAIL);
    }

    return TS_SUCCESS;

FAIL:
    return TS_FAILURE;
}


static TS_S32 SAMPLE_VENC_STOP(VENC_CHN VencChn){

	TS_S32 s32Ret;

	s32Ret = TS_MPI_VENC_StopRecvFrame(VencChn);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("TS_MPI_VENC_StopRecvFrame VencChn[%d] failed with %#x!\n", VencChn, s32Ret);
		return TS_FAILURE;
	}
	SAMPLE_PRT("TS_MPI_VENC_StopRecvFrame VencChn[%d] success!\n", VencChn);
	return TS_SUCCESS;
}

static TS_S32 SAMPLE_VENC_DESTORY(VENC_CHN VencChn){

	TS_S32 s32Ret;

	s32Ret = TS_MPI_VENC_DestroyChn(VencChn);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("TS_MPI_VENC_DestroyChn VencChn[%d] failed with %#x!\n", VencChn, s32Ret);
		return TS_FAILURE;
	}
	SAMPLE_PRT("TS_MPI_VENC_DestroyChn VencChn[%d] success!\n", VencChn);
	return TS_SUCCESS;
}


/**
 * @brief LOOP 功能，支持单路多路。（TODO: 支持开关子码流）
 * @param pstModeSetting
 * @author Tsingmicro
 * @date 2024-12-23
 * @return
 */
static TS_S32 SAMPLE_VENC_LOOP(const MODE_SETTING_S *pstModeSetting)
{

#define VPSS_CHN_NUM_TWO 2

    TS_S32 s32Ret = TS_FAILURE;
    TS_S32 i      = 0;

    TS_U32  u32Profile = 0;
    TS_BOOL bLowDelay  = TS_TRUE;


    PIXEL_FORMAT_E enPixFormat = PIXEL_FORMAT_NV_12;

    SAMPLE_RC_E        enRcMode;
    VENC_GOP_MODE_E    enGopMode;
    VENC_GOP_ATTR_S    stGopAttr;
    SAMPLE_VI_CONFIG_S stViConfig = {0};
    TS_S32 s32SensorNum = pstModeSetting->numCam;

    SIZE_S stViPipvSize = { .u32Width = 2560, .u32Height = 1440 };
    SIZE_S stVpssChnSize[VPSS_CHN_NUM_TWO] = {
        { .u32Width = 1920, .u32Height = 1080 },
        { .u32Width = 640, .u32Height = 360 }
    };
    PIC_SIZE_E     szPicSize[]          = { PIC_1080P, PIC_360P };
    PIC_SIZE_E     szStitchPicSize[]    = { PIC_1080EX, PIC_360EX, PIC_PATTERN, PIC_PATTERN };

    // 根据输入的VI配置更新VPSS配置
    SAMPLE_COMM_SYS_GetPicSize(pstModeSetting->enSize, &stViPipvSize);
    szPicSize[0] = pstModeSetting->enSize;
    stVpssChnSize[0].u32Width  = stViPipvSize.u32Width;
    stVpssChnSize[0].u32Height = stViPipvSize.u32Height;


    SAMPLE_SETUP_VI_CONFIG(&stViConfig, s32SensorNum, &stViPipvSize, pstModeSetting->maxFps,
        pstModeSetting->enBayer, pstModeSetting->isOnLine, pstModeSetting->bit_width, bLowDelay);
    CHECK_RET_GOTO(SAMPLE_VI_Init(&stViConfig), FAIL);


    CHECK_RET_GOTO(SAMPLE_VPSS_Init(s32SensorNum, VPSS_CHN_NUM_TWO, &stViPipvSize,
        stVpssChnSize, enPixFormat), EXIT_VI_VPSS_UNBIND);

    CHECK_RET_GOTO(SAMPLE_VPSS_BIND_VI(s32SensorNum, bLowDelay), EXIT_VI_VPSS_UNBIND);


    if (TS_MPI_VENC_AllocSharedMmsBuf(stVpssChnSize[0].u32Width, stVpssChnSize[0].u32Height))
			SAMPLE_PRT("TS_MPI_VENC_AllocSharedMmsBuf failed\n");

    enRcMode  = SAMPLE_RC_CBR;
    enGopMode = VENC_GOPMODE_NORMALP;
    s32Ret    = SAMPLE_COMM_VENC_GetGopAttr(enGopMode, &stGopAttr);
    if (TS_SUCCESS != s32Ret) {
        SAMPLE_PRT("Venc Get GopAttr for %#x!\n", s32Ret);
        goto EXIT_VI_VPSS_UNBIND;
    }

    TS_U32         u32FrameRate     = pstModeSetting->maxFps;
    VENC_CHN       VencChn[]       = { 0, 1, 2, 3, 4, 5 };
    VENC_CHN       JpegChn          = s32SensorNum * 2;
    PAYLOAD_TYPE_E szPayLoadType[2] = { PT_H264, PT_H264 };

    if (2304 == stViPipvSize.u32Width || 1296 == stViPipvSize.u32Height) {
        szPicSize[0] = PIC_2304x1296;
    }

    // 传递afbc参数
	ALL_OPT_t tmpOpt = {0};
	if (s_bIsAfbcEnable) {
		for (i = 0; i < s32SensorNum*2; i++){
			if(i%2 == 0)
			{
				tmpOpt.venc.chnl[i].bAfbc = 1;
			}
		}
		SAMPLE_COMM_VENC_SET_ALL_OPT(&tmpOpt);
	}


    // 启动VENC，主子码流
    for (i = 0; i < s32SensorNum*2; i++)
    {
        if(s_bIsStitchMode){
            CHECK_RET_GOTO(SAMPLE_COMM_VENC_Start(VencChn[i], szPayLoadType[i%2], szStitchPicSize[i], u32FrameRate,
                enRcMode, u32Profile, &stGopAttr), EXIT_VENC_STOP);
        }else{
            // if(i%2 == 0)
            CHECK_RET_GOTO(SAMPLE_COMM_VENC_Start(VencChn[i], szPayLoadType[i%2], szPicSize[i%2], u32FrameRate,
                enRcMode, u32Profile, &stGopAttr), EXIT_VENC_STOP);
        }
    }

    // 绑定VPSS和VENC
    for (i = 0; i < s32SensorNum*2; i++){
        VPSS_GRP vpssGrp = i/2;
        VPSS_CHN vpssChn = i%2;
                    // if(i%2 == 0)
        CHECK_RET_GOTO(SAMPLE_COMM_VPSS_Bind_VENC(vpssGrp, vpssChn, VencChn[i]), EXIT_VENC_UNBIND);
    }

    s32Ret = SAMPLE_COMM_VENC_StartGetStreamV2(VencChn, s32SensorNum*2, SAMPLE_VENC_RTSP);
    if (TS_SUCCESS != s32Ret) {
        SAMPLE_PRT("Start Get Stream failed !.\n");
        goto EXIT_VENC_UNBIND;
    }

    // 创建JPEG通道
	if(s_bIsStitchMode){
		SAMPLE_COMM_VENC_Start(JpegChn, PT_JPEG, szStitchPicSize[1], 1, SAMPLE_RC_CBR, u32Profile, &stGopAttr);
	}else{
		SAMPLE_COMM_VENC_Start(JpegChn, PT_JPEG, szPicSize[1], 1, SAMPLE_RC_CBR, u32Profile, &stGopAttr);
	}

	if (TS_SUCCESS != TS_MPI_VPSS_Start_Camera()) {
		SAMPLE_PRT("TS_MPI_VPSS_Start_Camera fail!\n");
	}

    if(setjmp(env) == 0){

        // JPEG 输入回车截图
        tcflush(STDIN_FILENO, TCIFLUSH);
        char c;
        while (1) {
            c = getchar();
            if (c == '\n') {
                SAMPLE_PRT("== quick snapshot ==\n");
                // JPEG截图
                TS_MPI_VENC_QuickSnapShot(1, JpegChn);
                SAMPLE_COMM_VENC_QuickSnapShot(JpegChn, 1, 1000);
            } else if (c == 'q') {
                break; // 退出
            }
        }
    }


    // 退出
    SAMPLE_WAIT_Q_EXIT();
	for (i = 0; i < s32SensorNum*2; i++)
	{
		SAMPLE_VENC_STOP(VencChn[i]);
	}
    SAMPLE_VENC_STOP(JpegChn); // JPEG

    /** exit process */
    SAMPLE_COMM_VENC_StopGetStream();

EXIT_VENC_UNBIND:
	for (i = 0; i < s32SensorNum*2; i++)
	{
		VPSS_GRP vpssGrp = i/2;
		VPSS_CHN vpssChn = i%2;
		SAMPLE_COMM_VPSS_UnBind_VENC(vpssGrp, vpssChn, VencChn[i]);
	}

EXIT_VENC_STOP:
    for (i = 0; i < s32SensorNum*2; i++)
    {
        SAMPLE_VENC_DESTORY(VencChn[i]);
    }
    SAMPLE_VENC_DESTORY(JpegChn); // JPEG

    TS_MPI_VENC_FreeSharedMmsBuf();

EXIT_VI_VPSS_UNBIND:
    if (TS_FALSE == bLowDelay) {
        SAMPLE_PRT("unbind vi and vpss\n");
        for(i = 0; i <	s32SensorNum; i ++){
			SAMPLE_COMM_VI_UnBind_VPSS(i, 0, i);
		}
    }

	if(TS_TRUE == bLowDelay){
		SAMPLE_COMM_VI_StopVi(&stViConfig);
		for(i = 0; i <  s32SensorNum; i ++){
			SAMPLE_COMM_VPSS_Stop(i, VPSS_CHN_NUM_TWO);
		}
	} else {
		for(i = 0; i <	s32SensorNum; i ++){
			SAMPLE_COMM_VPSS_Stop(i, VPSS_CHN_NUM_TWO);
		}
		SAMPLE_COMM_VI_StopVi(&stViConfig);
	}

    SAMPLE_COMM_SYS_Exit();

FAIL:
    return s32Ret;
}

static int SAMPLE_SHOW_USAGE(){

    printf("\nsample_loop_venc - Video Encoding Demo in LOOP Mode\n");
    printf("===================================================\n");
    printf("Description:\n");
    printf("  Demonstrates single-sensor, dual-sensor and stitch use cases in loop mode\n\n");

    printf("Basic Usage:\n");
    printf("  1. Show help information:\n");
    printf("     $ ./sample_loop_venc -h\n");
    printf("     $ ./sample_loop_venc --help\n\n");

    printf("  2. Run program interactively:\n");
    printf("     $ ./sample_loop_venc\n");
    printf("     => Program displays config list (index 0-6)\n");
    printf("     => Enter index number to select configuration\n\n");

    printf("  3. other option: --encAfbc  --viSize=4mp/--viSize=4k\n\n");

    return TS_SUCCESS;
}

/**
 * @brief
 * @param argc
 * @param argv
 * @author Tsingmicro
 * @date 2024-12-18
 * @return
 */
int main(int argc, char *argv[])
{
    TS_S32 s32Ret = 0;
    TS_U32 u32Opt = 0;


    if(argc >= 2){
        for(int i = 1; i < argc && i <= 2; i++) {
            if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
                SAMPLE_SHOW_USAGE();
                exit(0);
            } else if (strcmp(argv[i], "--encAfbc") == 0) {
            } else if (strcmp(argv[i], "--viSize=4mp") == 0) {
                g_sample_venc_modeSetting_list[1].enSize = PIC_2560x1440;
            } else if (strcmp(argv[i], "--viSize=4k") == 0) {
                g_sample_venc_modeSetting_list[1].enSize = PIC_3840x2160;
            }
        }

    }


    printf("Usage: %s [index] \n", argv[0]);
    SAMPLE_VENC_ShowModeInfo(0);

    char line_buf[1000];
    printf("\r\n=>");

    while (1) {
        memset(line_buf, 0, sizeof(line_buf));
        setbuf(stdin, NULL);
        if (fgets(line_buf, sizeof(line_buf), stdin) != NULL) {
            break;
        }

        if (strcmp(line_buf, "\n") == 0) {
            printf("\n=> ");
        }

        if (strstr(line_buf, "q") != NULL) {
            // break;
            exit(s32Ret);
        }
    }

    line_buf[strlen(line_buf) - 1] = '\0';

    u32Opt = atoi(line_buf);

    if (u32Opt > sizeof(g_sample_venc_modeSetting_list) / sizeof(MODE_SETTING_S) - 1) {
        SAMPLE_VENC_Usage(argv[0]);
        exit(TS_FAILURE);
    }

    if(u32Opt >= 4 && u32Opt <= 5){
        s_bIsStitchMode = TS_TRUE;
    }

    printf("\nTips:\n");
    printf("  Press Ctrl+C to exit !.\n\n");

    signal(SIGINT, SAMPLE_VENC_HandleSig);
    signal(SIGTERM, SAMPLE_VENC_HandleSig);
    signal(SIGSEGV, SAMPLE_VENC_HandleSig);
	SAMPLE_COMM_SYS_CLEAR_FLAGS();

    s_bIsRunning = TS_TRUE;

    MODE_SETTING_S stModeSetting = g_sample_venc_modeSetting_list[u32Opt];


    s32Ret = SAMPLE_VENC_LOOP(&stModeSetting);

    if (TS_SUCCESS == s32Ret) {
        printf("program exit normally!\n");
    } else {
        printf("program exit abnormally!\n");
    }

    exit(s32Ret);
}
