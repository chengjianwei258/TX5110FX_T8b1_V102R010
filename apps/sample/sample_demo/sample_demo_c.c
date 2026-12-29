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
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/mount.h>
#include <execinfo.h>
#include <malloc.h>
#include "sample_comm_base.h"
#include "sample_comm_util.h"
#include "sample_comm_sys.h"
#include "sample_comm_vi.h"
#include "sample_comm_isp.h"
#include "sample_comm_vpss.h"
#include "sample_comm_venc.h"

#include "ts_rne_version.h"
#include "ts_alg_type.h"
#include "ts_alg_log.h"
#include "ts_alg_imgproc.h"
#include "ts_alg_pcpp_detect.h"
#include "soft_line.h"
#include "sample_comm_region.h"
#include "demo_comm_audio.h"
#include "demo_comm_venc.h"
#include "auto_sense.h"
#include "s_file.h"
#include "record.h"

static TS_BOOL s_bIsRunning = TS_FALSE;
static TS_BOOL s_bIsStitchMode = TS_FALSE;

#define USE_VPSS_DRAW
#define ALG_RGBA_CHN 	   4
#define SAMPLE_MODEL_FILE_LEN  200
#define SD_DEV				"/dev/mmcblk0"
#define SD_DEV1				"/dev/mmcblk0p1"
// #define SD_PATH				"/media/mmcblk0p1"
char *g_pcPcppModelRoot = TS_NULL;

pthread_t	stAlgPcppPid;

typedef struct {
	TS_VOID	*			        pHandle;
}SAMPLE_ALGO_HANDLE_S;


static MODE_SETTING_S g_sample_venc_modeSetting_list[] = {
    { 3, TS_TRUE, PIC_720P, 8, 10, 0, DATA_BITWIDTH_8, E_BAYER_GRBG },
};

static TS_VOID SAMPLE_VENC_ShowModeInfo(const TS_U32 u32Index)
{
    printf("\n\n Tips: If you choose dual online, you will need to set the sensor timing in advance !. \n\n");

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

static TS_VOID SAMPLE_VENC_Usage(const TS_CHAR *pArgs)
{
    printf("\nUsage: %s [index] [sub-option]\n\n", pArgs);

    printf("option list:\n");
    printf("\t 0) The supported resolution is 1920x1080 (Dual on-line) !.\n");
    printf("\t 1) The supported resolution is 2304x1296 (Dual on-line) !.\n");

    return;
}

static TS_VOID SAMPLE_VENC_HandleSig(TS_S32 signo)
{
    SAMPLE_PRT("\n\n\033[0;31mReceive signal %s, exit...!\033[0;39m\n\n", strsignal(signo));

    signal(SIGINT, SIG_IGN);
    signal(SIGTERM, SIG_IGN);
    if (signo == SIGSEGV) {
        print_stack_trace();
    }

    s_bIsRunning = TS_FALSE;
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
        ts_usleep(1000 * 200);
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
    VB_CONFIG_S stVbConf = {0};

    // stVbConf.astCommPool[0].u64BlkSize = 640 * 360 * 3 / 2;  // u64BlkSize;
    // stVbConf.astCommPool[0].u32BlkCnt  = 1;                  // SAMPLE_COMM_VENC_Get_int_fromKeyboard("blk cnt");
    // stVbConf.u32MaxPoolCnt             = 1;
    // printf("u64BlkSize: %llu, u32BlkCnt: %u, u32MaxPoolCnt: %u\n", stVbConf.astCommPool[0].u64BlkSize, stVbConf.astCommPool[0].u32BlkCnt, stVbConf.u32MaxPoolCnt);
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
        if(i == 0){
             stVpssChnAttr[i].u32MemCount                 = 1;
        }else if(i == 1){
            stVpssChnAttr[i].u32MemCount                 = 2;
        }

        stVpssChnAttr[i].bVpuLoop                    = TS_FALSE;

        if(s32ViNum == 3 && s_bIsStitchMode == TS_FALSE){
            stVpssChnAttr[i].stFastFlow.u8VpeNotOut = 1;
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

static TS_U32 getFileSize(FILE *pf)
{
	TS_U32 fileSize = 0;
	if (NULL != pf) {
		if (0 == fseek(pf, 0, SEEK_END)) {
			fileSize = ftell(pf);
		}
		rewind(pf);
	}
	return fileSize;
}

static TS_S32 SAMPLE_ALGO_Yuv2Rgb(TS_U8 *y_image, TS_U8 *uv_image, TS_U8 *rgb_image,TS_U32 src_width, TS_U32 src_height, TS_U32 des_width, TS_U32 des_height, ALG_RGB_TYPE_E rgb_type)
{
#if 0
    FILE *fp0 = NULL;
	FILE *fp1 = NULL;
    fp0 = fopen("./420sp.yuv", "r");
	if (fp0 == NULL)
	{
		printf("open fp0 error\n");
		return;
	}
	fread(yuv_image, 1, image_width * image_height * 3 /2, fp0);
	fclose(fp0);
#endif
	if(!y_image || !uv_image || !rgb_image){
		SAMPLE_PRT("buf buf buf is NULL!\n");
	}
	TS_ALG_YUV2RGB(y_image, uv_image, rgb_image, src_width, src_height, des_width, des_height, rgb_type);
#if 0
	fp1 = fopen("./out.rgb", "w+");
	fwrite(rgb_image, 1, image_width * image_height * 3, fp1);
	fclose(fp1);
#endif
    return TS_SUCCESS;
}


static TS_S32 SAMPLE_ALGO_Init(SAMPLE_ALGO_HANDLE_S* pInst)
{
	TS_S32 s32Ret = TS_SUCCESS;

	ALG_MODEL_INIT_S param;
	TS_ALG_SetLogLevel(ALG_LOG_ERROR);

    
    FILE *pf_cfg = NULL;
	FILE *pf_weight = NULL;

    TS_U8 weightpath[] = "pcppdetect_weight.weight";
	TS_U8 cfgpath[] = "pcppdetect_cfg.cfg";

	char cfg_file[SAMPLE_MODEL_FILE_LEN] = {0};
	char weight_file[SAMPLE_MODEL_FILE_LEN] = {0};
	if (TS_NULL == g_pcPcppModelRoot){
		sprintf(cfg_file, "%s", cfgpath);
		sprintf(weight_file, "%s", weightpath);
	}else {
		sprintf(cfg_file, "%s/%s", g_pcPcppModelRoot, cfgpath);
		sprintf(weight_file, "%s/%s", g_pcPcppModelRoot, weightpath);
	}

    pf_cfg = fopen((const char *)cfg_file, "rb");
    pf_weight = fopen((const char *)weight_file, "rb");
	if ((NULL == pf_cfg) || (NULL == pf_weight)) {
		SAMPLE_PRT("pcpp model file fopen failed !!!\n");
        SAMPLE_PRT("model_cfg: %s, model_weight:%s\n", cfg_file,  weight_file);
		return TS_FAILURE;
	}

	TS_U32 u32WeightLen = getFileSize(pf_weight);
    TS_U8 *pWeightBuf = (TS_U8 *)malloc(u32WeightLen);
	fread(pWeightBuf, u32WeightLen, 1, pf_weight);
	fclose(pf_weight);

	TS_U32 u32CfgLen = getFileSize(pf_cfg);
	TS_U8 *pCfgBuf = (TS_U8 *)malloc(u32CfgLen);
	fread(pCfgBuf, u32CfgLen, 1, pf_cfg);
	fclose(pf_cfg);

    memset(&param, 0, sizeof(ALG_MODEL_INIT_S));
    param.pGraph = pCfgBuf;
	param.pWeight = pWeightBuf;
	param.u32GraphSize = u32CfgLen;
	param.u32WeightSize = u32WeightLen;
	param.eImageType = ALG_IMAGE_TYPE_INT_HWC_RGB0;
	param.bRneOff = 0;

	//s32Ret = TS_ALG_PcppDet_Init(&(pInst->pHandle), &param);
	s32Ret = TS_ALG_PcppDet_Init(&(pInst->pHandle), &param);
	if (0 != s32Ret) {
		SAMPLE_PRT("TS_ALG_PcppDet_Init error\n");
		goto init_exit;
	}

	SAMPLE_PRT("TS_ALG_PcppDet_GetVersion:%s\n", TS_ALG_PcppDet_GetVersion());
    s32Ret = TS_SUCCESS;

init_exit:	
	free(pCfgBuf);
	free(pWeightBuf);
	system("echo 3 > /proc/sys/vm/drop_caches");
    return s32Ret;

}

static TS_S32 SAMPLE_ALGO_EXIT(SAMPLE_ALGO_HANDLE_S* pInst)
{
	TS_S32 s32Ret = TS_SUCCESS;
	if (!pInst) {
		SAMPLE_PRT("SAMPLE_ALGO_EXIT pHandle is null\n");
		return TS_FAILURE;
	}

	s32Ret = TS_ALG_PcppDet_Exit(pInst->pHandle);
	return s32Ret;

}

static TS_S32 SAMPLE_ALGO_PROC(SAMPLE_ALGO_HANDLE_S* pInst, ALG_IMAGE_S *pImageDet, ALG_PCPP_DET_RESULT_S *gstAlgPcppResult)
{
	TS_S32 s32Ret = TS_SUCCESS;

	if (!pInst) {
		SAMPLE_PRT("pHandle  is null\n");
		return TS_FAILURE;
	}
	if(!pImageDet){
		SAMPLE_PRT("pImageDet  is null\n");
		return TS_FAILURE;
	}
	if(!gstAlgPcppResult){
		SAMPLE_PRT("gstAlgPcppResult  is null\n");
		return TS_FAILURE;
	}
	s32Ret = TS_ALG_PcppDet_Process(pInst->pHandle, pImageDet, gstAlgPcppResult);
	if (0 != s32Ret) {
		SAMPLE_PRT("SAMPLE_ALGO_PROC error\n");
		return s32Ret;
	}

	//printf("SAMPLE_ALGO_PROC %d object\n", gstAlgPcppResult->u32ObjNum);

    return s32Ret;

}

static TS_S32 SAMPLE_ALGO_RESULTPROC(TS_U32 VpssGrp, TS_U32 width, TS_U32 height, TS_U32 u32ImageRatio, ALG_PCPP_DET_RESULT_S *pResult)
{
	RECT rect;
    TS_U32 i;
    float fThres = 0.0001f;

	if(pResult == NULL){
		SAMPLE_PRT("pResult is NULL!\n");
		return TS_FAILURE;
	}

	//char *label;
	TS_U32  u32Rgb;
	TS_U32 u32BoxNum = 0;
	ALG_DRAWBOX_S stBox[TSALG_DRAWBOX_MAX_NUM];
	for (i = 0; i < pResult->u32ObjNum; i ++) {
		if (pResult->stBox[i].f32Score > fThres) {
			if (pResult->stBox[i].f32Xmin < 0 || pResult->stBox[i].f32Xmax > 1
				|| pResult->stBox[i].f32Ymin < 0 || pResult->stBox[i].f32Ymax > 1) { 
				SAMPLE_PRT("pcppdetect get invalid box xy=[%f,%f][%f,%f]. skip this one\n",
				pResult->stBox[i].f32Xmin, pResult->stBox[i].f32Xmax,
				pResult->stBox[i].f32Ymin, pResult->stBox[i].f32Ymax);
				continue;
			}

			switch (pResult->u8ObjNo[i]) {
				case 0:{
					//SAMPLE_ALGO_OBJ_TYPE_PEDESTRIAN; red
					u32Rgb = 0xff0000;
					//label = "person";
					break;
				}
				case 1:{
					//SAMPLE_ALGO_OBJ_TYPE_CAR; yellow
					u32Rgb = 0xffff00;
					//label = "car";
					break;
				}
				case 2:{
					//SAMPLE_ALGO_OBJ_TYPE_PET; green
					u32Rgb = 0x00ff00;
					//label = "pet";
					break;
				}
				case 3:{
					//SAMPLE_ALGO_OBJ_TYPE_PACKAGE; purple
					u32Rgb = 0xff00ff;
					//label = "package";
					break;
				}
				default:{
					//pResult->type = SAMPLE_ALGO_OBJ_TYPE_PEDESTRIAN;
					u32Rgb = 0x000000;
					//label = "";
					break;
				}
			}
			
			rect.left = u32ImageRatio * pResult->stBox[i].f32Xmin  * width;
            rect.top = u32ImageRatio * pResult->stBox[i].f32Ymin *  height;
            rect.right = u32ImageRatio * pResult->stBox[i].f32Xmax * width;
            rect.bottom = u32ImageRatio *pResult->stBox[i].f32Ymax * height;
			//SAMPLE_PRT("pcppdetect get invalid box rect=[%d,%d][%d,%d]\n",
				//rect.left,rect.top,rect.right, rect.bottom);

			if (u32BoxNum < TSALG_DRAWBOX_MAX_NUM) {
				stBox[u32BoxNum].stPoint.s32X = rect.left;
				stBox[u32BoxNum].stPoint.s32Y = rect.top;
				stBox[u32BoxNum].stSize.s32Width = MIN(rect.right, width) - rect.left;
				stBox[u32BoxNum].stSize.s32Height = MIN(rect.bottom, height) - rect.top;
                if(width == 640){
                    stBox[u32BoxNum].u32Thick = 2;
                }else{
                    stBox[u32BoxNum].u32Thick = 5;
                }
				
				stBox[u32BoxNum].u32Rgb = u32Rgb;
				u32BoxNum++;
			} else {
				printf("box > 32\n");
			}
			
		}
		
	}
	// SAMPLE_PRT("drawbox %d\n", u32BoxNum);
    if(width == 1280 || width ==1920){
        SAMPLE_ALG_VPSS_DrawBox(VpssGrp, 0, stBox, u32BoxNum);
    }else if(width == 640){
        SAMPLE_ALG_VPSS_DrawBox(VpssGrp, 1, stBox, u32BoxNum);
    }else{
        printf("the width is not support !!!\n");
    }


	return TS_SUCCESS;
}

__attribute__((unused)) static TS_VOID* SAMPLE_ALGO_Process(void* pstModeSetting)
{
    TS_S32 s32Ret = TS_SUCCESS;
    TS_U32 VpssGrp = 0;
    SAMPLE_ALGO_HANDLE_S* pInst;
    ALG_PCPP_DET_RESULT_S gstAlgPcppResult = {0};
    VIDEO_FRAME_INFO_S stFrameInfo[3] = {0};
    TS_U32 alg_chn_w = 640;
    TS_U32 alg_chn_h = 360;
    TS_U32 alg_chn_h_ex = 24;
    TS_S32 alg_rgb_size = (alg_chn_h + alg_chn_h_ex) * alg_chn_w * ALG_RGBA_CHN;
    ALG_IMAGE_S AlgoFaceIn;
    MODE_SETTING_S *pMode = pstModeSetting;
    memset(&AlgoFaceIn, 0, sizeof(ALG_IMAGE_S));

    s32Ret = TS_MPI_SYS_MmzAlloc_Cached(&(AlgoFaceIn.pDataPhy), &(AlgoFaceIn.pData), NULL, NULL, alg_rgb_size);
    if(0 != s32Ret) {
        SAMPLE_PRT("TS_MPI_SYS_MmzAlloc_Cached error\n");
        return TS_NULL;
    }

    memset(AlgoFaceIn.pData, 114, alg_rgb_size);

    pInst = (SAMPLE_ALGO_HANDLE_S *)malloc(sizeof(SAMPLE_ALGO_HANDLE_S));
    if(!pInst) {
        TS_MPI_SYS_MmzFree(AlgoFaceIn.pDataPhy, AlgoFaceIn.pData);
        return TS_NULL;
    }

    memset(pInst, 0, sizeof(SAMPLE_ALGO_HANDLE_S));

    // 算法初始化
    s32Ret = SAMPLE_ALGO_Init(pInst);
    if(s32Ret != TS_SUCCESS){
        SAMPLE_PRT("SAMPLE_ALGO_Init failed!\n");
        free(pInst);
        TS_MPI_SYS_MmzFree(AlgoFaceIn.pDataPhy, AlgoFaceIn.pData);
        return TS_NULL;
    }

    while(s_bIsRunning){
        for(TS_U32 i = 0; i < pMode->numCam; i++) {
            VpssGrp = i;
            
            s32Ret = TS_MPI_VPSS_GetChnFrame(VpssGrp, 1, &stFrameInfo[i], -1);
            if (TS_SUCCESS != s32Ret) {
                SAMPLE_PRT("TS_MPI_VPSS_GetChnFrame faild with %#x!\n", s32Ret);
                continue;
            }

            if((TS_U8*)(uintptr_t)stFrameInfo[i].stVFrame.u64VirAddr[0] == NULL){
                // 如果pipeline没起来，就不工作
                TS_MPI_VPSS_ReleaseChnFrame(VpssGrp, 1, &stFrameInfo[i]);
                continue;
            }
            
            SAMPLE_ALGO_Yuv2Rgb((TS_U8*)(uintptr_t)(stFrameInfo[i].stVFrame.u64VirAddr[0]),
                            (TS_U8*)(uintptr_t)(stFrameInfo[i].stVFrame.u64VirAddr[0]) + alg_chn_w * alg_chn_h,
                            (((TS_U8*)(uintptr_t)AlgoFaceIn.pData) + ALG_RGBA_CHN * alg_chn_h_ex/2 * alg_chn_w), 
                            alg_chn_w, alg_chn_h, alg_chn_w, alg_chn_h, ALG_RGB_TYPE_RGBA32);
            
            AlgoFaceIn.s32H = alg_chn_h + alg_chn_h_ex;
            AlgoFaceIn.s32W = alg_chn_w;
            AlgoFaceIn.s32C = ALG_RGBA_CHN;

            s32Ret = TS_MPI_SYS_MmzFlushCache(AlgoFaceIn.pDataPhy, AlgoFaceIn.pData, alg_rgb_size);
            if (0 != s32Ret) {
                SAMPLE_PRT("###error SAMPLE_CPM_ALG_Process, TS_MPI_SYS_MmzFlushcache\n");
                TS_MPI_VPSS_ReleaseChnFrame(VpssGrp, 1, &stFrameInfo[i]);
                continue;
            }
            
            // 送小图yuv给算法
            s32Ret = SAMPLE_ALGO_PROC(pInst, &AlgoFaceIn, &gstAlgPcppResult);
            if(s32Ret != TS_SUCCESS){
                SAMPLE_PRT("SAMPLE_ALGO_PROC failed!\n");
                TS_MPI_VPSS_ReleaseChnFrame(VpssGrp, 1, &stFrameInfo[i]);
                continue;
            }
            
            // 释放拿到的yuv小图
            s32Ret = TS_MPI_VPSS_ReleaseChnFrame(VpssGrp, 1, &stFrameInfo[i]);
            if (TS_SUCCESS != s32Ret){
                SAMPLE_PRT("TS_MPI_VPSS_ReleaseChnFrame faild with %#x!\n", s32Ret);
            }

            // 画框W
            // s32Ret = SAMPLE_ALGO_RESULTPROC(VpssGrp, 1920, 1080, 1, &gstAlgPcppResult);
            if(pMode->enSize == PIC_1080P){
                s32Ret = SAMPLE_ALGO_RESULTPROC(VpssGrp, 1920, 1080, 1, &gstAlgPcppResult);
            }else if(pMode->enSize == PIC_720P){
                s32Ret = SAMPLE_ALGO_RESULTPROC(VpssGrp, 1280, 720, 1, &gstAlgPcppResult);
            }
            s32Ret = SAMPLE_ALGO_RESULTPROC(VpssGrp, 640, 360, 1, &gstAlgPcppResult);
            if(s32Ret != TS_SUCCESS){
                SAMPLE_PRT("SAMPLE_ALGO_RESULTPROC failed!\n");
            }
            
            memset(&gstAlgPcppResult.stBox, 0, sizeof(ALG_PCPP_DET_BOX_S)*MAX_PCPP_DET_NUM);
        }
    }

    // 清理资源
    for(TS_U32 i = 0; i < pMode->numCam; i++) {
        if((TS_U8*)(uintptr_t)stFrameInfo[i].stVFrame.u64VirAddr[0] != NULL){
            s32Ret = TS_MPI_VPSS_ReleaseChnFrame(i, 1, &stFrameInfo[i]);
            if (TS_SUCCESS != s32Ret){
                SAMPLE_PRT("TS_MPI_VPSS_ReleaseChnFrame faild with %#x!\n", s32Ret);
            }
        }
    }

    s32Ret = TS_MPI_SYS_MmzFree(AlgoFaceIn.pDataPhy, AlgoFaceIn.pData);
    if(s32Ret != 0) {
        SAMPLE_PRT("##### TS_MPI_SYS_MmzFree error\n");
    }

    // 算法销毁
    s32Ret = SAMPLE_ALGO_EXIT(pInst);
    if(s32Ret != TS_SUCCESS){
        SAMPLE_PRT("SAMPLE_ALGO_EXIT failed!\n");
    }

    if(pInst) {
        free(pInst);
    }
    
    return TS_NULL;
}

TS_S32 DEMO_AUDIO_INIT(){
    TS_S32 s32Ret = TS_SUCCESS;
    // SAMPLE_AUDIO_AIAO();
    s32Ret = SAMPLE_AUDIO_AiVqeAencProcessAdecAo();
    return s32Ret;
}

TS_S32 DEMO_AUDIO_DEINIT(){
    TS_S32 s32Ret = TS_SUCCESS;
    // SAMPLE_AUDIO_DEINIT();
    s32Ret = SAMPLE_AUDIO_AiAenc2AdecAo_DEINIT();
    return s32Ret;
}
TS_S32 DEMO_OSD_SET(int Sennum)
{
    MPP_CHN_S mpp_chn = {0};
    TS_S32 s32Ret = TS_SUCCESS;
    int i, j;

    mpp_chn.enModId = TS_ID_VENC;
    // mpp_chn.s32DevId = 0;
    mpp_chn.s32ChnId = 0;

    // 设置时间戳
    for (i = 0; i < Sennum; i++) {
        // mpp_chn.s32DevId = i;
        for (j = 0; j < 2; j++) {
            mpp_chn.s32ChnId = j + i * 2;
            s32Ret = SAMPLE_COMM_REGION_Osd_Timestamp(&mpp_chn, TS_FALSE, PIXEL_FORMAT_ARGB_2BIT);
            if (TS_SUCCESS != s32Ret) {
                SAMPLE_PRT("SAMPLE_COMM_REGION_Osd_Timestamp failed for Dev%d Chn%d!\n", i, j);
                // return s32Ret;
            }
        }
    }

    return TS_SUCCESS;
}

TS_S32 DEMO_OSD_DEINIT(int Sennum)
{
    MPP_CHN_S mpp_chn = {0};
    TS_S32 s32Ret = TS_SUCCESS;
    int i, j;

    mpp_chn.enModId = TS_ID_VENC;
    // mpp_chn.s32DevId = 0;
    mpp_chn.s32ChnId = 0;

    // 设置时间戳
    for (i = 0; i < Sennum; i++) {
        mpp_chn.s32DevId = i;
        for (j = 0; j < 2; j++) {
            mpp_chn.s32ChnId = j + i * 2;
            s32Ret =SAMPLE_COMM_REGION_Dettach_Common_Rgn(&mpp_chn);
            if (TS_SUCCESS != s32Ret) {
                SAMPLE_PRT("SAMPLE_COMM_REGION_Dettach_Common_Rgn failed for Dev%d Chn%d!\n", i, j);
                // return s32Ret;
            }
        }
    }

    return TS_SUCCESS;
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



static TS_S32 SAMPLE_VENC_LOOP(ALL_OPT_t * pOpts, MODE_SETTING_S *pstModeSetting)
{

#define VPSS_CHN_NUM_TWO 2

    TS_S32 s32Ret = TS_FAILURE;
    TS_S32 i      = 0;

    TS_U32  u32Profile = 0;
    TS_BOOL bLowDelay  = TS_TRUE;
    TS_BOOL alg_pcpp   = pOpts->alg_pcpp;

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
	// ALL_OPT_t tmpOpt = {0};
	// if (s_bIsAfbcEnable) {
	// 	for (i = 0; i < s32SensorNum*2; i++){
	// 		if(i%2 == 0)
	// 		{
	// 			tmpOpt.venc.chnl[i].bAfbc = 1;
	// 		}
	// 	}
	// 	SAMPLE_COMM_VENC_SET_ALL_OPT(&tmpOpt);
	// }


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

    s32Ret = DEMO_COMM_VENC_StartGetStreamV2(VencChn, s32SensorNum*2, SAMPLE_VENC_RTSP);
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
	sleep(1);
    if(alg_pcpp){
        pthread_create(&stAlgPcppPid, 0, SAMPLE_ALGO_Process, pstModeSetting);
    }
    sleep(1);
    DEMO_AUDIO_INIT();
    sleep(1);
    DEMO_OSD_SET(s32SensorNum);
	system("rm /tmp/stop_camera -rf");
	system("touch /tmp/start_camera");
    sleep(3);
    // 初始化2路H.265录制
    if(access("/tmp/record",F_OK) == 0){

        if (record_init(3, MEDIA_TYPE_H264) != HW_SUCCESS) {
            printf("Failed to initialize record system\n");
            return -1;
        }
        // 开始录制
        if (record_start() != HW_SUCCESS) {
            printf("Failed to start recording\n");
            record_destroy();
            return -1;
        }
    }
    // 日夜切换测试
    // ircut_creat_open();
    // SAMPLE_COMM_ISP_Start_DN();
    // TS_U32 ret = 0;
    // while(s_bIsRunning){
    //     if (access("/tmp/adjustir", F_OK) == 0){
    //         for(int i = 0; i < 3; i++){
    //             ret = SAMPLE_COMM_ISP_SetParamIndex(i, 1);
    //             if(TS_SUCCESS != ret){
    //                 SAMPLE_PRT("SAMPLE_COMM_ISP_SetParamIndex [%d] to IR mode failed!\n", i);
    //             }
    //             else{
    //                 SAMPLE_PRT("SAMPLE_COMM_ISP_SetParamIndex [%d] to IR mode success!\n", i);
    //             }
    //         }
    //         ircut_tonight();
    //         sleep(10);
    //         for(int i = 0; i < 3; i++){
    //             ret = SAMPLE_COMM_ISP_SetParamIndex(i, 0);
    //             if(TS_SUCCESS != ret){
    //                 SAMPLE_PRT("SAMPLE_COMM_ISP_SetParamIndex [%d] to normal mode failed!\n",i );
    //             }
    //             else{
    //                 SAMPLE_PRT("SAMPLE_COMM_ISP_SetParamIndex [%d] to normal mode success!\n",i);
    //             }
    //         }
    //         ircut_today();
    //         sleep(10);
    //     }else{
    //         sleep(1);
    //     }
	// }

    // 退出
    SAMPLE_WAIT_Q_EXIT();
    if(access("/tmp/record",F_OK) == 0){
        record_destroy();
    }
	system("rm /tmp/stop_camera -rf;rm /tmp/start_camera -rf");
    sleep(1);
    DEMO_OSD_DEINIT(3);
    sleep(1);
    DEMO_AUDIO_DEINIT();
    if(alg_pcpp){
        pthread_join(stAlgPcppPid, 0);
        for(int i = 0; i < s32SensorNum * 2; i++){
            SAMPLE_ALG_VPSS_DestroyBox(i % s32SensorNum, i / s32SensorNum);
        }
    }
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



int main(int argc, char *argv[])
{

    TS_S32 s32Ret = 0;
	ALL_OPT_t all_opt = {0};
    MODE_SETTING_S stModeSetting;

	SAMPLE_COMM_SYS_ShowVersion(argv[0]);
    SAMPLE_VENC_ShowModeInfo(0);

	if(TS_SUCCESS != sample_comm_parse_args(argc, argv, 3, SAMPLE_VENC_CheckArgs, &all_opt)){
		SAMPLE_VENC_Usage(argv[0]);
		return TS_FAILURE;
	}

    signal(SIGINT, SAMPLE_VENC_HandleSig);
    signal(SIGTERM, SAMPLE_VENC_HandleSig);
    signal(SIGSEGV, SAMPLE_VENC_HandleSig);
    // printf("stdout write to /dev/null\n");
    // freopen("/dev/null", "w", stdout);

	SAMPLE_COMM_SYS_CLEAR_FLAGS();
    s_bIsRunning = TS_TRUE;

    stModeSetting = g_sample_venc_modeSetting_list[0];
    if(all_opt.camNum > 0)
        stModeSetting.numCam = all_opt.camNum;
    if(all_opt.vi.fps > 0)
        stModeSetting.maxFps = all_opt.vi.fps;
    if(all_opt.vpss.chnl[0].height_out == 1080){
        stModeSetting.enSize = PIC_1080P;
    }else if(all_opt.vpss.chnl[0].height_out == 720){
        stModeSetting.enSize = PIC_720P;
    }else{
        printf("the current video frame size is %d.\n", stModeSetting.enSize);
    }
    if(all_opt.camNum == 1){
        stModeSetting.isOnLine = false;
    }
	switch (all_opt.choise)
	{
		case 0:
			// s32Ret = SAMPLE_VENC_H265_H264(&all_opt);
            s32Ret = SAMPLE_VENC_LOOP(&all_opt, &stModeSetting);
			break;
		// case 1:
		// 	s32Ret = SAMPLE_VENC_MJPEG_JPEG(&all_opt);
		// 	break;
		// case 2:
		// 	s32Ret = SAMPLE_VENC_FEED_YUV(&all_opt);
		// 	break;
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
