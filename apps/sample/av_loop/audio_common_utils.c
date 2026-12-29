#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "sample_comm_util.h"
#include "audio_common_utils.h"
#include "sample_comm_audio.h"
#include "mpi_log.h"

static TS_BOOL gs_bUserGetMode  = TS_FALSE;
PAYLOAD_TYPE_E gs_enPayloadType = PT_G711A;
AUDIO_SAMPLE_RATE_E g_enSampleRate = AUDIO_SAMPLE_RATE_16000;
/* 0: close, 1: talk*/
static TS_U32 u32AiVqeType = 1;
void *sol_conf_upvqe = NULL;
void *sol_conf_dnvqe = NULL;
FILE *g_pfd = NULL;

/******************************************************************************
* function : PT Number to String
******************************************************************************/
static char *SAMPLE_AUDIO_Pt2Str(PAYLOAD_TYPE_E enType)
{
	if (PT_G711A == enType) {
		return "g711a";
	} else if (PT_G711U == enType) {
		return "g711u";
	} else if (PT_ADPCMA == enType) {
		return "adpcm";
	} else if (PT_G726 == enType) {
		return "g726";
	} else if (PT_LPCM == enType) {
		return "pcm";
	} else if (PT_AAC == enType) {
		return "aac";
	} else if (PT_MP3 == enType) {
		return "mp3";
	} else if (PT_OPUS == enType) {
		return "opus";
	} else {
		return "data";
	}
}

/******************************************************************************
* function : Open Aenc File
******************************************************************************/
static FILE *SAMPLE_AUDIO_OpenAencFile(AENC_CHN AeChn, PAYLOAD_TYPE_E enType)
{
	FILE *pfd;
	TS_CHAR aszFileName[FILE_NAME_LEN] = { 0 };

	/* create file for save stream*/
	snprintf(aszFileName, FILE_NAME_LEN, "audio_chn%d.%s", AeChn, SAMPLE_AUDIO_Pt2Str(enType));

	pfd = fopen(aszFileName, "w+");
	if (NULL == pfd) {
		printf("%s: open file %s failed\n", __FUNCTION__, aszFileName);
		return NULL;
	}
	printf("open stream file:\"%s\" for aenc ok\n", aszFileName);
	return pfd;
}

/******************************************************************************
* function : Open Adec File
******************************************************************************/
static FILE *SAMPLE_AUDIO_OpenAdecFile(ADEC_CHN AdChn, PAYLOAD_TYPE_E enType)
{
	FILE *pfd;
	TS_CHAR aszFileName[FILE_NAME_LEN] = { 0 };

	/* create file for save stream*/
	snprintf(aszFileName, FILE_NAME_LEN, "audio_chn%d.%s", AdChn, SAMPLE_AUDIO_Pt2Str(enType));

	pfd = fopen(aszFileName, "rb");
	if (NULL == pfd) {
		printf("%s: open file %s failed\n", __FUNCTION__, aszFileName);
		return NULL;
	}
	printf("open stream file:\"%s\" for adec ok\n", aszFileName);
	return pfd;
}

/******************************************************************************
* function : Ai -> Ao
******************************************************************************/
TS_S32 SAMPLE_AUDIO_AIAO(void)
{
	TS_S32 s32Ret = TS_SUCCESS;
	AI_CHN AiChn = 0;
	AO_CHN AoChn = 0;
	TS_BOOL bEnableAiChn = TS_FALSE;

	if (gs_bUserGetMode)
		bEnableAiChn = TS_TRUE;

	// s32Ret = SAMPLE_AUDIO_SYS_Init();
	// if (TS_SUCCESS != s32Ret) {
	// 	SAMPLE_PRT("system init failed with %d!\n", s32Ret);
	// 	return s32Ret;
	// }

	AIO_ATTR_S stAioAttr = { 0 };
	stAioAttr.u8CardNum = 0;
	stAioAttr.aioMode = AIO_INNER_CODEC;
	stAioAttr.u32PtNumPerFrm = 320;
	stAioAttr.u8DeviceNum = 0;
	stAioAttr.enSamplerate = g_enSampleRate;
	stAioAttr.enBitwidth = AUDIO_BIT_WIDTH_16;
	stAioAttr.enSoundmode = AUDIO_SOUND_MODE_MONO;
	stAioAttr.u32FrmNum = 8;
	stAioAttr.aecEnable = TS_TRUE; //TS_FALSE;//TS_TRUE;
	if (AUDIO_SAMPLE_RATE_32000 == g_enSampleRate || AUDIO_SAMPLE_RATE_48000 == g_enSampleRate) {
		stAioAttr.u32PtNumPerFrm = 640;
	} else {
		stAioAttr.u32PtNumPerFrm = 320;
	}

	TS_S32 s32VqeFrmLen = 160;
#ifdef VQE_NN_MONO_16K
	stAioAttr.aioMode = AIO_INNER_CODEC;
	stAioAttr.u8CardNum = 0;
	stAioAttr.enSamplerate = AUDIO_SAMPLE_RATE_16000;
	stAioAttr.enSoundmode = AUDIO_SOUND_MODE_MONO;
	stAioAttr.u32PtNumPerFrm = 256;
	s32VqeFrmLen = 256;
#elif VQE_NN_STEREO_16K
	stAioAttr.aioMode = AIO_PDM_DUAL;
	stAioAttr.u8CardNum = 3;
	stAioAttr.enSamplerate = AUDIO_SAMPLE_RATE_16000;
	stAioAttr.enSoundmode = AUDIO_SOUND_MODE_MONO;
	stAioAttr.u32PtNumPerFrm = 256;
	s32VqeFrmLen = 256;
#elif VQE_NN_MONO_8K
	stAioAttr.u8CardNum = 0;
	stAioAttr.aioMode = AIO_INNER_CODEC;
	stAioAttr.enSamplerate = AUDIO_SAMPLE_RATE_8000;
	stAioAttr.enSoundmode = AUDIO_SOUND_MODE_MONO;
	stAioAttr.u32PtNumPerFrm = 256;
	s32VqeFrmLen = 128;
#elif VQE_NN_STEREO_8K
	stAioAttr.u8CardNum = 1;
	stAioAttr.aioMode = AIO_EXTERN_CODEC_DUAL;
	stAioAttr.enSamplerate = AUDIO_SAMPLE_RATE_8000;
	stAioAttr.enSoundmode = AUDIO_SOUND_MODE_MONO;
	stAioAttr.u32PtNumPerFrm = 256;
	s32VqeFrmLen = 128;
#endif

	AUDIO_VQE_CONFIG_S stVqeConfig;
	memset(&stVqeConfig, 0, sizeof(AUDIO_VQE_CONFIG_S));
#ifdef VQE_WEBRTC
	if (stAioAttr.enSamplerate == AUDIO_SAMPLE_RATE_8000)
		s32VqeFrmLen = 80;
	else if (stAioAttr.enSamplerate == AUDIO_SAMPLE_RATE_16000)
		s32VqeFrmLen = 160;
	ALG_VQE_SOL_WEBRTC3A_CONF_PARAM sol_conf;
	memset(&sol_conf, 0, sizeof(ALG_VQE_SOL_WEBRTC3A_CONF_PARAM));
	sol_conf.u32OpenMask = 0 | ALG_VQE_SOL_WEBRTC_AEC_MASK | ALG_VQE_SOL_WEBRTC_AGC_MASK |
			       ALG_VQE_SOL_WEBRTC_ANR_MASK | ALG_VQE_MMSENS_MASK | ALG_VQE_NOISEGATE_MASK;
	sol_conf.u32SmplRate = stAioAttr.enSamplerate;
	sol_conf.u16FrameLen = s32VqeFrmLen;
	sol_conf.u8ChanNum = 1;
	sol_conf.s16AgcMode = 3;
	sol_conf.s32NoiseSuppress = -15;
	sol_conf.fAttackTime = 0.005f;
	sol_conf.fReleaseTime = 0.005f;
	sol_conf.s32Threshold = -65;
	sol_conf.solVqeProc.s16MsInSndCardBuf = 0; // ms
	sol_conf.solVqeProc.s32Skew = 0;
	sol_conf.solVqeSetParam.algAecParams.s16NlpMode = 2;
	sol_conf.solVqeSetParam.algAecParams.s16SkewMode = 0;
	sol_conf.solVqeSetParam.algAecParams.s16MetricsMode = 0;
	sol_conf.solVqeSetParam.algAecParams.s32DelayLogging = 0;
	sol_conf.solVqeSetParam.algAnrParams.s32Mode = 2;
	sol_conf.solVqeSetParam.algAgcParams.s16TargetLevelDbfs = 3;
	sol_conf.solVqeSetParam.algAgcParams.s16CompressionGaindB = 9;
	sol_conf.solVqeSetParam.algAgcParams.u8LimiterEnable = 1;
	stVqeConfig.vqe_config = &sol_conf;
#elif VQE_NN
	SOL_VQE_NN_CONF_PARAM sol_conf;
	memset(&sol_conf, 0, sizeof(SOL_VQE_NN_CONF_PARAM));
	sol_conf.u32OpenMask = SOL_AGC_MASK | SOL_AEC_ANR_MASK;
	sol_conf.u32SmplRate = stAioAttr.enSamplerate;
	sol_conf.u16FrameLen = s32VqeFrmLen;
	if (stAioAttr.aioMode == AIO_INNER_CODEC_DUAL || stAioAttr.aioMode == AIO_EXTERN_CODEC_DUAL ||
	    stAioAttr.aioMode == AIO_PDM_DUAL )
		sol_conf.u8ChanNum = 2;
	else
		sol_conf.u8ChanNum = 1;
	sol_conf.solVqeInit.algAgcInit.s16AgcMode = 3;
	sol_conf.solVqeInit.algAgcInit.u32Fs = stAioAttr.enSamplerate;
	sol_conf.solVqeInit.algAgcInit.s16FrameLen = s32VqeFrmLen;
	sol_conf.solVqeInit.algAgcParam.s16TargetLevelDbfs = 3;
	sol_conf.solVqeInit.algAgcParam.s16CompressionGaindB = 20;
	sol_conf.solVqeInit.algAgcParam.u8LimiterEnable = 1;

	sol_conf.solVqeInit.algAnrAecInit.pGraph[0] = up_fullbank_cfg;
	sol_conf.solVqeInit.algAnrAecInit.pWeight[0] = up_fullbank_weight;
	sol_conf.solVqeInit.algAnrAecInit.u32GraphSize[0] = sizeof(up_fullbank_cfg);
	sol_conf.solVqeInit.algAnrAecInit.u32WeightSize[0] = sizeof(up_fullbank_weight);
	sol_conf.solVqeInit.algAnrAecInit.vpSelfBuf[0] = NULL;
	sol_conf.solVqeInit.algAnrAecInit.pGraph[1] = up_subbank_cfg;
	sol_conf.solVqeInit.algAnrAecInit.pWeight[1] = up_subbank_weight;
	sol_conf.solVqeInit.algAnrAecInit.u32GraphSize[1] = sizeof(up_subbank_cfg);
	sol_conf.solVqeInit.algAnrAecInit.u32WeightSize[1] = sizeof(up_subbank_weight);
	sol_conf.solVqeInit.algAnrAecInit.vpSelfBuf[1] = NULL;
	sol_conf.solVqeInit.algAnrAecInit.bRneOff = 0;
	sol_conf.solVqeInit.algAnrAecInit.s32SmplRatio = sol_conf.u32SmplRate;
	sol_conf.solVqeInit.algAnrAecInit.s16ChanNum = sol_conf.u8ChanNum;
	sol_conf.solVqeInit.algAnrAecInit.s16FrameLen = sol_conf.u16FrameLen;
	sol_conf.solVqeInit.algAnrAecInit.aecAlignMode = SKEW_NONE;

	sol_conf.solVqeProc.algAgcProcParam.s16Samples = s32VqeFrmLen;
	// sol_conf.solVqeProc.algAgcProcParam.s32InGainLevel = 8;
	// sol_conf.solVqeProc.algAgcProcParam.s32LimiterOnly = 0;

	sol_conf.solVqeProc.algAnrAecProcParam.s16MsInSndCardBuf = 0; // ms
#ifdef VQE_STEREO_MODEL
	SOL_VQE_NN_SET_PARAM_S mSolVqeSetParam;
	memset(&mSolVqeSetParam, 0, sizeof(SOL_VQE_NN_SET_PARAM_S));
	sol_conf.solVqeSetParam = &mSolVqeSetParam;
	TS_SOL_VQE_NN_GetParam(NULL, sol_conf.solVqeSetParam);
	SAMPLE_PRT("[0]:%d, [0]:%f, [0]:%d, [0]:%d\n", sol_conf.solVqeSetParam->algAnrAecSetParam.ps16HistNum,
		sol_conf.solVqeSetParam->algAnrAecSetParam.f32MaxCohxThreshold,
		sol_conf.solVqeSetParam->algAnrAecSetParam.laecMode,
		sol_conf.solVqeSetParam->algAnrAecSetParam.stereoAnrMode);

	sol_conf.solVqeSetParam->algAnrAecSetParam.stereoAnrMode = 0; // 0;NN;1:MVDR
#endif
	stVqeConfig.vqe_config = &sol_conf;
#endif

#if defined(VQE_NN_STEREO_16K) || defined(VQE_NN_STEREO_8K)
	stVqeConfig.in_len = s32VqeFrmLen * 2 * 2;
#else
	stVqeConfig.in_len = s32VqeFrmLen * 2;
#endif
	stVqeConfig.in_cnt = s32VqeFrmLen;
	stVqeConfig.out_len = s32VqeFrmLen * 2;
	stVqeConfig.out_cnt = s32VqeFrmLen;

	LOG_LEVEL_CONF_S stLogConf;
	stLogConf.enModId = TS_ID_AIO;
	stLogConf.s32Level = 7; // 7:DEBUG
	//stLogConf.cModName = MPP_MOD_AIO;
	TS_MPI_LOG_SetLevelConf(&stLogConf);

	/********************************************
	  step 1: start Ai
	********************************************/
	AUDIO_DEV AiDev = SAMPLE_AUDIO_INNER_AI_DEV;
	TS_S32 s32AiChnCnt = 1;
	s32Ret = SAMPLE_COMM_AUDIO_StartAi(AiDev, s32AiChnCnt, &stAioAttr, AUDIO_SAMPLE_RATE_BUTT, bEnableAiChn, TS_FALSE,
					   &stVqeConfig, u32AiVqeType);
	//s32Ret = SAMPLE_COMM_AUDIO_StartAi(AiDev, s32AiChnCnt, &stAioAttr, AUDIO_SAMPLE_RATE_BUTT, TS_FALSE, TS_FALSE, NULL, 0);
	if (TS_SUCCESS != s32Ret) {
		SAMPLE_PRT("SAMPLE_COMM_AUDIO_StartAi failed with %d!\n", s32Ret);
		return s32Ret;
	}

	/********************************************
	  step 2: start Ao
	********************************************/
	AUDIO_DEV AoDev = SAMPLE_AUDIO_INNER_AO_DEV;
	TS_S32 s32AoChnCnt = 1;
	stAioAttr.u8CardNum = 0;
	stAioAttr.aioMode = AIO_INNER_CODEC;
	s32Ret = SAMPLE_COMM_AUDIO_StartAo(AoDev, s32AoChnCnt, &stAioAttr, AUDIO_SAMPLE_RATE_BUTT, TS_FALSE, TS_NULL,
					   TS_FALSE);
	if (TS_SUCCESS != s32Ret) {
		SAMPLE_PRT("SAMPLE_COMM_AUDIO_StartAo failed with %d!\n", s32Ret);
		return s32Ret;
	}

	/********************************************
	  step 3: ai bind ao
	********************************************/
	if (TS_TRUE == gs_bUserGetMode) {
		s32Ret = SAMPLE_COMM_AUDIO_CreatTrdAiAo(AiDev, AiChn, AoDev, AoChn);
		if (s32Ret != TS_SUCCESS) {
			SAMPLE_PRT("SAMPLE_COMM_AUDIO_CreatTrdAiAo failed with %d", s32Ret);
			return s32Ret;
		}
	} else {
		s32Ret = SAMPLE_COMM_AI_Bind_AO(AiDev, AoDev);
		if (s32Ret != TS_SUCCESS) {
			SAMPLE_PRT("SAMPLE_COMM_AI_Bind_AO failed with %d", s32Ret);
			return s32Ret;
		}
	}

	// char c = 0;
	// while (1) {
	// 	printf("---------------Press enter 'q' to exit; ---------------\n");
	// 	c = getchar();
	// 	if (c == 'q')
	// 		break;
	// 	sleep(3);
	// }

	// if (TS_TRUE == gs_bUserGetMode) {
	// 	SAMPLE_COMM_AUDIO_StopTrdAiAo(AiDev, AiChn, AoDev, AoChn);
	// 	printf("---------------SAMPLE_COMM_AUDIO_StopTrdAiAo SUCCESS---------------\n");
	// } else {
	// 	SAMPLE_COMM_AI_UnBind_AO(AiChn, AoChn);
	// 	printf("---------------SAMPLE_COMM_AUDIO_AoUnbindAi SUCCESS---------------\n");
	// }

	// SAMPLE_COMM_AUDIO_StopAi(AiDev, s32AiChnCnt, TS_FALSE, TS_FALSE, TS_FALSE);
	// printf("---------------SAMPLE_COMM_AUDIO_StopAi SUCCESS---------------\n");

	// SAMPLE_COMM_AUDIO_StopAo(AoDev, s32AoChnCnt, TS_FALSE);
	// printf("---------------SAMPLE_COMM_AUDIO_StopAo SUCCESS---------------\n");

	// SAMPLE_COMM_SYS_Exit();

	// printf("---------------deinit SUCCESS---------------\n");

	return TS_SUCCESS;
}

TS_U32 SAMPLE_AUDIO_AI2AO_DEINIT(){
	AUDIO_DEV AiDev = SAMPLE_AUDIO_INNER_AI_DEV;
	AUDIO_DEV AoDev = SAMPLE_AUDIO_INNER_AO_DEV;
	AI_CHN AiChn = 0;
	AO_CHN AoChn = 0;
	TS_S32 s32AiChnCnt = 1;
	TS_S32 s32AoChnCnt = 1;
	if (TS_TRUE == gs_bUserGetMode) {
		SAMPLE_COMM_AUDIO_StopTrdAiAo(AiDev, AiChn, AoDev, AoChn);
		printf("---------------SAMPLE_COMM_AUDIO_StopTrdAiAo SUCCESS---------------\n");
	} else {
		SAMPLE_COMM_AI_UnBind_AO(AiChn, AoChn);
		printf("---------------SAMPLE_COMM_AUDIO_AoUnbindAi SUCCESS---------------\n");
	}

	SAMPLE_COMM_AUDIO_StopAi(AiDev, s32AiChnCnt, TS_FALSE, TS_FALSE, TS_FALSE);
	printf("---------------SAMPLE_COMM_AUDIO_StopAi SUCCESS---------------\n");

	SAMPLE_COMM_AUDIO_StopAo(AoDev, s32AoChnCnt, TS_FALSE);
	printf("---------------SAMPLE_COMM_AUDIO_StopAo SUCCESS---------------\n");
	return 0;
}


TS_S32 SAMPLE_AUDIO_AiVqeAencProcess(void)
{
    TS_S32 s32Ret = TS_SUCCESS;
    AI_CHN      AiChn = 0;
    AENC_CHN    AeChn = 0;
    FILE *pfd = NULL;

    // s32Ret = SAMPLE_AUDIO_SYS_Init();
    // if (TS_SUCCESS != s32Ret) {
    //     SAMPLE_PRT("system init failed with %d!\n", s32Ret);
    //     return s32Ret;
    // }

    AIO_ATTR_S stAioAttr = { 0 };
    stAioAttr.u8DeviceNum = 0;
    stAioAttr.enBitwidth = AUDIO_BIT_WIDTH_16;
    stAioAttr.enSoundmode = AUDIO_SOUND_MODE_MONO;
    stAioAttr.u32FrmNum = 4;
    stAioAttr.aecEnable = TS_TRUE;

    TS_S32 s32VqeFrmLen = 80;
    AUDIO_VQE_CONFIG_S stVqeConfig;
    memset(&stVqeConfig, 0, sizeof(AUDIO_VQE_CONFIG_S));

    stAioAttr.enSamplerate = g_enSampleRate;

#ifdef VQE_WEBRTC
    stAioAttr.u8CardNum = 0;
    stAioAttr.aioMode = AIO_INNER_CODEC;
    if(AUDIO_SOUND_MODE_MONO == stAioAttr.enSoundmode) {
        if (stAioAttr.enSamplerate == AUDIO_SAMPLE_RATE_8000) {
            stAioAttr.u32PtNumPerFrm = 160;
            s32VqeFrmLen = 80;
        } else if (stAioAttr.enSamplerate == AUDIO_SAMPLE_RATE_16000) {
            stAioAttr.u32PtNumPerFrm = 320;
            s32VqeFrmLen = 160;
        } else 	if (AUDIO_SAMPLE_RATE_32000 == g_enSampleRate || AUDIO_SAMPLE_RATE_48000 == g_enSampleRate) {
            stAioAttr.u32PtNumPerFrm = 640;
        }

        sol_conf_upvqe = (ALG_VQE_SOL_WEBRTC3A_CONF_PARAM *)malloc(1 * sizeof(ALG_VQE_SOL_WEBRTC3A_CONF_PARAM));
        if(NULL == sol_conf_upvqe){
            SAMPLE_PRT("malloc sol_conf_upvqe error!\n");
            return -1;
        }
        memset(sol_conf_upvqe, 0, sizeof(ALG_VQE_SOL_WEBRTC3A_CONF_PARAM));
        ALG_VQE_SOL_WEBRTC3A_CONF_PARAM *sol_conf = sol_conf_upvqe;
        sol_conf->u32OpenMask =
            0 | ALG_VQE_SOL_WEBRTC_AEC_MASK | ALG_VQE_SOL_WEBRTC_AGC_MASK | ALG_VQE_SOL_WEBRTC_ANR_MASK
            | ALG_VQE_MMSENS_MASK
            | ALG_VQE_NOISEGATE_MASK;
            ;
        sol_conf->u32SmplRate = stAioAttr.enSamplerate;
        sol_conf->u16FrameLen = s32VqeFrmLen;
        sol_conf->u8ChanNum = 1;
        sol_conf->s16AgcMode = 3;
        sol_conf->s32NoiseSuppress = -15;
        sol_conf->fAttackTime = 0.005f;
        sol_conf->fReleaseTime = 0.005f;
        sol_conf->s32Threshold = -65;
        sol_conf->solVqeProc.s16MsInSndCardBuf = 0; // ms
        sol_conf->solVqeProc.s32Skew = 0;
        sol_conf->solVqeSetParam.algAecParams.s16NlpMode = 2;
        sol_conf->solVqeSetParam.algAecParams.s16SkewMode = 0;
        sol_conf->solVqeSetParam.algAecParams.s16MetricsMode = 0;
        sol_conf->solVqeSetParam.algAecParams.s32DelayLogging = 0;
        sol_conf->solVqeSetParam.algAnrParams.s32Mode = 2;
        sol_conf->solVqeSetParam.algAgcParams.s16TargetLevelDbfs = 3;
        sol_conf->solVqeSetParam.algAgcParams.s16CompressionGaindB = 9;
        sol_conf->solVqeSetParam.algAgcParams.u8LimiterEnable = 1;
        stVqeConfig.vqe_config = sol_conf;
    }
#endif /* VQE_WEBRTC */

    stVqeConfig.in_len = s32VqeFrmLen * 2;

    if(stAioAttr.enSoundmode == AUDIO_SOUND_MODE_STEREO){
        stVqeConfig.in_len = s32VqeFrmLen * 2 * 2;
        stVqeConfig.out_len = s32VqeFrmLen * 2 * 2;
    }else{
        stVqeConfig.out_len = s32VqeFrmLen * 2 * 2;
    }
    stVqeConfig.in_cnt = s32VqeFrmLen;
    stVqeConfig.out_cnt = s32VqeFrmLen;

    /********************************************
      step 1: start Ai
    ********************************************/
    AUDIO_DEV AiDev = SAMPLE_AUDIO_INNER_AI_DEV;
    TS_S32 s32AiChnCnt = 1;
    s32Ret = SAMPLE_COMM_AUDIO_StartAi(AiDev, s32AiChnCnt, &stAioAttr, AUDIO_SAMPLE_RATE_BUTT, TS_FALSE, TS_FALSE,
                       (void *)(&stVqeConfig), u32AiVqeType);
    if (TS_SUCCESS != s32Ret) {
        SAMPLE_PRT("SAMPLE_COMM_AUDIO_StartAi failed with %d!\n", s32Ret);
        return s32Ret;
    }

    /********************************************
      step 2: start Aenc
    ********************************************/
    TS_S32 s32AencChnCnt = s32AiChnCnt;
    s32Ret = SAMPLE_COMM_AUDIO_StartAencExtern(s32AencChnCnt, &stAioAttr, gs_enPayloadType);
    if (TS_SUCCESS != s32Ret) {
        SAMPLE_PRT("SAMPLE_COMM_AUDIO_StartAenc failed with %d!\n", s32Ret);
        return s32Ret;
    }

    pfd = SAMPLE_AUDIO_OpenAencFile(AeChn, gs_enPayloadType);
    if (!pfd) {
        SAMPLE_PRT("Open Aenc file failed!\n");
        s32Ret = TS_FAILURE;
		return s32Ret;
    }

    /********************************************
      step 3: Ai bind Aenc
    ********************************************/
    SAMPLE_COMM_AI_Bind_AENC(AiChn, AeChn);

    s32Ret = SAMPLE_COMM_AUDIO_CreatTrdAencAdec(AeChn, 0, pfd);
    if (s32Ret != TS_SUCCESS) {
        SAMPLE_PRT("Create Aenc thread failed with %d!\n", s32Ret);
        return s32Ret;
    }

    printf("AI Process Started Successfully!\n");
    return s32Ret;
}

TS_S32 SAMPLE_AUDIO_AdecAoVqeProcess(void)
{
    TS_S32 s32Ret = TS_SUCCESS;
    AO_CHN      AoChn = 0;
    ADEC_CHN    AdChn = 0;
    FILE *pfd = NULL;

    AIO_ATTR_S stAioAttr = { 0 };
    stAioAttr.u8DeviceNum = 0;
    stAioAttr.enBitwidth = AUDIO_BIT_WIDTH_16;
    stAioAttr.enSoundmode = AUDIO_SOUND_MODE_MONO;
    stAioAttr.u32FrmNum = 4;
    stAioAttr.aecEnable = TS_FALSE; // AO不需要AEC

    TS_S32 s32VqeFrmLen = 80;
    AUDIO_VQE_CONFIG_S stVqeConfig;
    memset(&stVqeConfig, 0, sizeof(AUDIO_VQE_CONFIG_S));

    stAioAttr.enSamplerate = g_enSampleRate;
    stAioAttr.u8CardNum = 0;
    stAioAttr.aioMode = AIO_INNER_CODEC;
    stAioAttr.enSoundmode = AUDIO_SOUND_MODE_MONO;

    if(AUDIO_SOUND_MODE_MONO == stAioAttr.enSoundmode) {
        if (stAioAttr.enSamplerate == AUDIO_SAMPLE_RATE_8000) {
            stAioAttr.u32PtNumPerFrm = 160;
            s32VqeFrmLen = 80;
        } else if (stAioAttr.enSamplerate == AUDIO_SAMPLE_RATE_16000) {
            stAioAttr.u32PtNumPerFrm = 320;
            s32VqeFrmLen = 160;
        } else if (AUDIO_SAMPLE_RATE_32000 == g_enSampleRate || AUDIO_SAMPLE_RATE_48000 == g_enSampleRate) {
            stAioAttr.u32PtNumPerFrm = 640;
            s32VqeFrmLen = 320;
        }
    }

#ifdef VQE_WEBRTC
    sol_conf_dnvqe = (ALG_VQE_SOL_WEBRTC3A_CONF_PARAM *)malloc(1 * sizeof(ALG_VQE_SOL_WEBRTC3A_CONF_PARAM));
    if(NULL == sol_conf_dnvqe){
        SAMPLE_PRT("malloc sol_conf_dnvqe error!\n");
        return -1;
    }
    memset(sol_conf_dnvqe, 0, sizeof(ALG_VQE_SOL_WEBRTC3A_CONF_PARAM));
    ALG_VQE_SOL_WEBRTC3A_CONF_PARAM *sol_conf_ao = sol_conf_dnvqe;
    sol_conf_ao->u32OpenMask = 0
                 | ALG_VQE_SOL_WEBRTC_AGC_MASK
                 | ALG_VQE_SOL_WEBRTC_ANR_MASK
                 ;
    sol_conf_ao->u32SmplRate = stAioAttr.enSamplerate;
    sol_conf_ao->u16FrameLen = s32VqeFrmLen;
    sol_conf_ao->u8ChanNum = 1;
    sol_conf_ao->s16AgcMode = 3;
    sol_conf_ao->solVqeSetParam.algAnrParams.s32Mode = 2;
    sol_conf_ao->solVqeSetParam.algAgcParams.s16TargetLevelDbfs = 3;
    sol_conf_ao->solVqeSetParam.algAgcParams.s16CompressionGaindB = 30;
    sol_conf_ao->solVqeSetParam.algAgcParams.u8LimiterEnable = 1;
    stVqeConfig.vqe_config = sol_conf_ao;
    printf("sol_conf_ao->u32OpenMask:%d, sol_conf_ao->u32SmplRate:%d\n", sol_conf_ao->u32OpenMask,
           sol_conf_ao->u32SmplRate);
#endif
    stVqeConfig.in_len = s32VqeFrmLen * 2;
    stVqeConfig.in_cnt = s32VqeFrmLen;
    stVqeConfig.out_len = s32VqeFrmLen * 2;
    stVqeConfig.out_cnt = s32VqeFrmLen;

    /********************************************
    step 1: start Ao
    ********************************************/
    AUDIO_DEV AoDev = SAMPLE_AUDIO_INNER_AO_DEV;
    TS_S32 s32AoChnCnt = 1;
    s32Ret = SAMPLE_COMM_AUDIO_StartAo(AoDev, s32AoChnCnt, &stAioAttr, AUDIO_SAMPLE_RATE_BUTT, TS_FALSE,
                       &stVqeConfig, u32AiVqeType);
    if (TS_SUCCESS != s32Ret) {
        SAMPLE_PRT("SAMPLE_COMM_AUDIO_StartAo failed with %d!\n", s32Ret);
        return s32Ret;
    }

    /********************************************
      step 2: open audio file for decoding
    ********************************************/
    pfd = SAMPLE_AUDIO_OpenAdecFile(AdChn, gs_enPayloadType);
    if (!pfd) {
        SAMPLE_PRT("Open Adec file failed!\n");
        s32Ret = TS_FAILURE;
        return s32Ret;
    }else{
        g_pfd = pfd;
    }

    /********************************************
      step 3: start Adec
    ********************************************/
    s32Ret = SAMPLE_COMM_AUDIO_StartAdecExtern(AdChn, gs_enPayloadType);
    if (TS_SUCCESS != s32Ret) {
        SAMPLE_PRT("TS_MPI_ADEC_CreateChn failed with %d!\n", s32Ret);
        return s32Ret;
    }

    /********************************************
      step 4: Adec bind Ao
    ********************************************/
    SAMPLE_COMM_ADEC_Bind_AO(AdChn, AoDev, AoChn);

    /********************************************
      step 5: create decode thread
    ********************************************/
    s32Ret = SAMPLE_COMM_AUDIO_CreatTrdFileAdec(AdChn, pfd);
    if (s32Ret != TS_SUCCESS) {
        SAMPLE_PRT("Create Adec thread failed with %d!\n", s32Ret);
        return s32Ret;
    }

    // Set AO volume
    TS_S32 volume = 0;
    s32Ret = TS_MPI_AO_SetVolume(0, volume);
    if (TS_SUCCESS != s32Ret) {
        SAMPLE_PRT("Set AO volume failed with %d!\n", s32Ret);
    }

    printf("AO Process Started Successfully!\n");
    return s32Ret;
}

/******************************************************************************
* function : Ai -> Aenc -> file -> Adec -> Ao (volume adjust)
******************************************************************************/
TS_U32 SAMPLE_AUDIO_AiVqeAencProcessAdecAo(void){
	TS_S32 s32Ret = TS_SUCCESS;
	s32Ret = SAMPLE_AUDIO_AiVqeAencProcess();
	if(s32Ret != TS_SUCCESS){
		printf("AI Process Started failed!\n");
		return s32Ret;
	}
    s32Ret = SAMPLE_AUDIO_AdecAoVqeProcess();
	if(s32Ret != TS_SUCCESS){
		printf("AO Process Started failed!\n");
		return s32Ret;
	}
	return TS_SUCCESS;
}

TS_U32 SAMPLE_AUDIO_AiAenc2AdecAo_DEINIT(){

	AI_CHN      AiChn = 0;
	AO_CHN      AoChn = 0;
	ADEC_CHN    AdChn = 0;
	AENC_CHN    AeChn = 0;
    AUDIO_DEV AiDev = SAMPLE_AUDIO_INNER_AI_DEV;
    AUDIO_DEV AoDev = SAMPLE_AUDIO_INNER_AO_DEV;
    TS_S32 s32AoChnCnt = 1;
    TS_S32 s32AiChnCnt = 1;
	TS_S32 s32AencChnCnt = s32AiChnCnt;
	SAMPLE_PRT("---------------deinit ---------------\n");
	SAMPLE_COMM_ADEC_UnBind_AO(AdChn, AoDev, AoChn);
	SAMPLE_PRT("---------------SAMPLE_COMM_ADEC_UnBind_AO success---------------\n");

	SAMPLE_COMM_AUDIO_StopTrdFileAdec(AdChn, g_pfd);
	SAMPLE_PRT("---------------SAMPLE_COMM_AUDIO_StopTrdFileAdec success---------------\n");

	SAMPLE_COMM_AI_UnBind_AENC(AiChn, AeChn);
	SAMPLE_PRT("---------------SAMPLE_COMM_AI_UnBind_AENC success---------------\n");

	SAMPLE_COMM_AUDIO_StopAdec(AdChn);
	SAMPLE_PRT("---------------SAMPLE_COMM_AUDIO_StopAdec success---------------\n");

	SAMPLE_COMM_AUDIO_StopAo(AoDev, s32AoChnCnt, TS_FALSE);
	SAMPLE_PRT("---------------SAMPLE_COMM_AUDIO_StopAo success---------------\n");

	SAMPLE_COMM_AUDIO_StopAenc(s32AencChnCnt);
	SAMPLE_PRT("---------------SAMPLE_COMM_AUDIO_StopAenc success---------------\n");

	SAMPLE_COMM_AUDIO_StopAi(AiDev, s32AiChnCnt, TS_FALSE, TS_FALSE, TS_TRUE);
	SAMPLE_PRT("---------------SAMPLE_COMM_AUDIO_StopAi success---------------\n");

	SAMPLE_COMM_AUDIO_StopTrdAencAdec(AeChn, AdChn, g_pfd);
	SAMPLE_PRT("---------------SAMPLE_COMM_AUDIO_StopTrdAencAdec success---------------\n");
	// SAMPLE_COMM_SYS_Exit();

#ifdef VQE_NN
	TS_MPI_TRP_RNE_CloseDevice();
	SAMPLE_PRT("---------------rne close device success ---------------\n");
#endif /* VQE_NN */
	if(NULL != sol_conf_upvqe){
		free(sol_conf_upvqe);
		sol_conf_upvqe = NULL;
	}
	if(NULL != sol_conf_dnvqe){
		free(sol_conf_dnvqe);
		sol_conf_dnvqe = NULL;
	}
	SAMPLE_PRT("---------------deinit success ---------------\n");
	return TS_SUCCESS;
}
