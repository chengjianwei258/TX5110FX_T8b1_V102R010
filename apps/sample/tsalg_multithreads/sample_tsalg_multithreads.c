#include <pthread.h>
#include <signal.h>
#include <sys/prctl.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>

#include "ts_type.h"
#include "mpi_vb.h"
#include "sample_comm_util.h"
#include "ts_alg_pcpp_detect.h"
#include "ts_alg_body_detect.h"
#include "ts_alg_log.h"
#include "ts_rne_device.h"
#include "ts_rne_c_api.h"
#include "ts_rne_log.h"
#include "trp.h"
#include "body_rgb.h"  //input

#define TS_ALG_VIDEO_RGB_W  (640)
#define TS_ALG_VIDEO_RGB_H  (384)
#define TS_ALG_VIDEO_RGB_C  (3)


static TS_U32 gSampleAlgTerminal = 0;

static TS_VOID SAMPLE_TSALG_MultiThreads_Usage(TS_CHAR *sPrgNm)
{
	printf("Usage : %s\n", sPrgNm);

	printf("\n\nnote:\n");
	printf("this sample shows how different nn algorithms can be used in multiple threads\n");
	printf("     1、copy pcpp and body model's files to current directory\n\n");

}

static void SAMPLE_TSALG_HandleSig(TS_S32 signo)
{
    signal(SIGINT, SIG_IGN);
    signal(SIGTERM, SIG_IGN);
	gSampleAlgTerminal = 1;
	exit(-1);
}

static TS_U32 GetFileSize(FILE *pf)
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

static TS_VOID *pcppProc(TS_VOID *arg)                        
{
	ALG_IMAGE_S *pImage = (ALG_IMAGE_S *)arg;
	TS_VOID *phandle = NULL;
	TS_S32 s32Ret;

	FILE *pf_cfg = NULL;
	FILE *pf_weight = NULL;

    TS_U8 weightpath[] = "./pcppdetect_weight.weight";
	TS_U8 cfgpath[] = "./pcppdetect_cfg.cfg";

    pf_cfg = fopen((const char *)cfgpath, "rb");
    pf_weight = fopen((const char *)weightpath, "rb");
	if ((NULL == pf_cfg) || (NULL == pf_weight)) {
		ALG_LOGE("pcpp model file fopen failed !!!\n");
        ALG_LOGE("model_cfg: %s, model_weight:%s\n", cfgpath,  weightpath);
		return "pcppProc run fail";
	}

	TS_U32 u32WeightLen = GetFileSize(pf_weight);
    TS_U8 *pWeightBuf = (TS_U8 *)malloc(u32WeightLen);
	fread(pWeightBuf, u32WeightLen, 1, pf_weight);
	fclose(pf_weight);

	TS_U32 u32CfgLen = GetFileSize(pf_cfg);
	TS_U8 *pCfgBuf = (TS_U8 *)malloc(u32CfgLen);
	fread(pCfgBuf, u32CfgLen, 1, pf_cfg);
	fclose(pf_cfg);

	ALG_MODEL_INIT_S param;
    memset(&param, 0, sizeof(ALG_MODEL_INIT_S));
    param.pGraph = pCfgBuf;
	param.pWeight = pWeightBuf;
	param.u32GraphSize = u32CfgLen;
	param.u32WeightSize = u32WeightLen;
	param.eImageType = ALG_IMAGE_TYPE_INT_HWC;;
	param.bRneOff = 1;

	
	TS_MPI_TRP_RNE_MutexLockWithTimeout(2, 0);
	s32Ret = TS_ALG_PcppDet_Init(&(phandle), &param);
	TS_MPI_TRP_RNE_MutexUnlock();
	if (0 != s32Ret) {
		ALG_LOGE("TS_ALG_PcppDet_Init error\n");
		return "TS_ALG_PcppDet_Init fail";
	}
	
	free(pCfgBuf);
	free(pWeightBuf);
	SAMPLE_PRT("TS_ALG_PcppDet_GetVersion:%s\n", TS_ALG_PcppDet_GetVersion());

	prctl(PR_SET_NAME, (unsigned long)"tsalg_proc_pcpp", 0, 0, 0);
	while(1) {
		if (1 == gSampleAlgTerminal) {
			break;
		}

		ALG_PCPP_DET_RESULT_S stResult;
		memcpy(pImage->pData, body_rgb, pImage->s32W*pImage->s32H*pImage->s32C);
		TS_MPI_TRP_RNE_MutexLockWithTimeout(2, 0);
		s32Ret = TS_ALG_PcppDet_Process(phandle, pImage, &stResult);
		TS_MPI_TRP_RNE_MutexUnlock();
		if (0 != s32Ret) {
			ALG_LOGE("TS_ALG_PcppDetect_Process error\n");
		}
		
		SAMPLE_PRT("TS_ALG_PcppDet_Process objNum = %d\n", stResult.u32ObjNum);
		for (int i = 0; i < stResult.u32ObjNum; ++i) {
			SAMPLE_PRT("PcppDet [left top right bottom cls conf]= [%d %d %d %d %d %0.2f]\n", 
				(int)(stResult.stBox[i].f32Xmin*pImage->s32W),  (int)(stResult.stBox[i].f32Ymin*360) + 12,
				(int)(stResult.stBox[i].f32Xmax*pImage->s32W),  (int)(stResult.stBox[i].f32Ymax*360) + 12,
				stResult.u8ObjNo[i], stResult.stBox[i].f32Score);
		}
		usleep(1000);
	}

	s32Ret = TS_ALG_PcppDet_Exit(phandle);
	SAMPLE_PRT("TS_ALG_PcppDet_Exit:%d\n", s32Ret);

    return "pcppProc run success";
}


static TS_VOID *bodyProc(TS_VOID *arg)                        
{
	ALG_IMAGE_S *pImage = (ALG_IMAGE_S *)arg;
	TS_VOID *phandle = NULL;
	TS_S32 s32Ret;

	FILE *pf_cfg = NULL;
	FILE *pf_weight = NULL;

    TS_U8 weightpath[] = "./bodydetect_weight.weight";
	TS_U8 cfgpath[] = "./bodydetect_cfg.cfg";

    pf_cfg = fopen((const char *)cfgpath, "rb");
    pf_weight = fopen((const char *)weightpath, "rb");
	if ((NULL == pf_cfg) || (NULL == pf_weight)) {
		ALG_LOGE("body model file fopen failed !!!\n");
        ALG_LOGE("model_cfg: %s, model_weight:%s\n", cfgpath,  weightpath);
		return "bodyProc run fail";
	}

	TS_U32 u32WeightLen = GetFileSize(pf_weight);
    TS_U8 *pWeightBuf = (TS_U8 *)malloc(u32WeightLen);
	fread(pWeightBuf, u32WeightLen, 1, pf_weight);
	fclose(pf_weight);

	TS_U32 u32CfgLen = GetFileSize(pf_cfg);
	TS_U8 *pCfgBuf = (TS_U8 *)malloc(u32CfgLen);
	fread(pCfgBuf, u32CfgLen, 1, pf_cfg);
	fclose(pf_cfg);

	ALG_MODEL_INIT_S param;
    memset(&param, 0, sizeof(ALG_MODEL_INIT_S));
    param.pGraph = pCfgBuf;
	param.pWeight = pWeightBuf;
	param.u32GraphSize = u32CfgLen;
	param.u32WeightSize = u32WeightLen;
	param.eImageType = ALG_IMAGE_TYPE_INT_HWC;;
	param.bRneOff = 1;

	TS_MPI_TRP_RNE_MutexLockWithTimeout(2, 0);
	s32Ret = TS_ALG_BodyDet_Init(&(phandle), &param);
	TS_MPI_TRP_RNE_MutexUnlock();
	if (0 != s32Ret) {
		ALG_LOGE("TS_ALG_BodyDet_Init error\n");
		return "TS_ALG_BodyDet_Init fail";
	}

	free(pCfgBuf);
	free(pWeightBuf);
	SAMPLE_PRT("TS_ALG_BodyDet_GetVersion:%s\n", TS_ALG_BodyDet_GetVersion());

	prctl(PR_SET_NAME, (unsigned long)"tsalg_proc_body", 0, 0, 0);
	while(1) {
		if (1 == gSampleAlgTerminal) {
			break;
		}

		ALG_BODYDET_RESULT_S stResult;
		memcpy(pImage->pData, body_rgb, pImage->s32W*pImage->s32H*pImage->s32C);
		TS_MPI_TRP_RNE_MutexLockWithTimeout(2, 0);
		s32Ret = TS_ALG_BodyDet_Process(phandle, pImage, &stResult);
		TS_MPI_TRP_RNE_MutexUnlock();
		if (0 != s32Ret) {
			ALG_LOGE("TS_ALG_BodyDet_Process error\n");
		}
		
		SAMPLE_PRT("TS_ALG_BodyDet_Process objNum = %d\n", stResult.u32BodyNum);
		for (int i = 0; i < stResult.u32BodyNum; ++i) {
			SAMPLE_PRT("BodyDet [left top right bottom cls conf]= [%d %d %d %d %d %0.2f]\n", 
				(int)(stResult.stBox[i].f32Xmin*pImage->s32W),  (int)(stResult.stBox[i].f32Ymin*360) + 12,
				(int)(stResult.stBox[i].f32Xmax*pImage->s32W),  (int)(stResult.stBox[i].f32Ymax*360) + 12,
				0, stResult.stBox[i].f32Score);
		}
		usleep(1000);
	}

	s32Ret = TS_ALG_BodyDet_Exit(phandle);
	SAMPLE_PRT("TS_ALG_BodyDet_Exit:%d\n", s32Ret);

    return "bodyProc run success";
}


int main(int argc, char *argv[])
{
	TS_S32 s32Ret = TS_FAILURE;
    if (argc > 1) {
		SAMPLE_TSALG_MultiThreads_Usage(argv[0]);
		return TS_SUCCESS;
	}

	signal(SIGINT, SAMPLE_TSALG_HandleSig);
    signal(SIGTERM, SAMPLE_TSALG_HandleSig);

	VB_CONFIG_S stVbConf;
	memset(&stVbConf, 0, sizeof(VB_CONFIG_S));
	s32Ret = TS_MPI_VB_SetConfig(&stVbConf);
    if (TS_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("TS_MPI_VB_SetConf failed!\n");
        return s32Ret;
    }
    s32Ret = TS_MPI_VB_Init();
    if (TS_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("TS_MPI_VB_Init failed!\n");
        return s32Ret;
    }

	ALG_IMAGE_S image1;
	ALG_IMAGE_S image2;

	system("insmod /usr/lib/modules/rne_driver.ko");

	//create vb pool, and get first vb
	VB_POOL poolId;
	image1.s32C = TS_ALG_VIDEO_RGB_C;
	image1.s32H = TS_ALG_VIDEO_RGB_H;
	image1.s32W = TS_ALG_VIDEO_RGB_W;
	TS_U32 blkSize = image1.s32C*image1.s32H*image1.s32W;
	TS_U32 blkCnt = 2;
	VB_POOL_CONFIG_S stVbPoolCfg;
	stVbPoolCfg.u64BlkSize = blkSize;
    stVbPoolCfg.u32BlkCnt = blkCnt;
	poolId = TS_MPI_VB_CreatePool(&stVbPoolCfg);
	s32Ret = TS_MPI_VB_MmapPool(poolId);
	VB_BLK VbHandle = TS_MPI_VB_GetBlock(poolId, blkSize, TS_NULL);
	if (VB_INVALID_HANDLE == VbHandle)
    {
        SAMPLE_PRT("TS_MPI_VB_GetBlock failed!\n");
        goto exit3;
    }
	TS_U64 phyAddrSrc = TS_MPI_VB_Handle2PhysAddr(VbHandle);
	if(0 == phyAddrSrc){
		SAMPLE_PRT("TS_MPI_VB_Handle2PhysAddr err! ret:%lld\n", phyAddrSrc);
		goto exit3;
	}
    
	void *virAddrSrc = NULL;
	TS_MPI_VB_GetBlockVirAddr(poolId, phyAddrSrc, &virAddrSrc);
	

	image1.pDataPhy = phyAddrSrc;
	image1.pData = virAddrSrc;
	SAMPLE_PRT("image1.pDataPhy: %llx: image1.pData: %p\n", image1.pDataPhy, image1.pData);

	//get second vb
	VbHandle = TS_MPI_VB_GetBlock(poolId, blkSize, TS_NULL);
	if (VB_INVALID_HANDLE == VbHandle)
    {
        SAMPLE_PRT("TS_MPI_VB_GetBlock2 failed!\n");
        goto exit3;
    }
	phyAddrSrc = TS_MPI_VB_Handle2PhysAddr(VbHandle);
	if(0 == phyAddrSrc){
		SAMPLE_PRT("TS_MPI_VB_Handle2PhysAddr2 err! ret:%lld\n", phyAddrSrc);
		goto exit3;
	}
	TS_MPI_VB_GetBlockVirAddr(poolId, phyAddrSrc, &virAddrSrc);
	
	
	image2.pDataPhy = phyAddrSrc;
	image2.pData = virAddrSrc;	
	image2.s32C = TS_ALG_VIDEO_RGB_C;
	image2.s32H = TS_ALG_VIDEO_RGB_H;
	image2.s32W = TS_ALG_VIDEO_RGB_W;
	SAMPLE_PRT("image2.pDataPhy: %llx: image2.pData: %p\n", image2.pDataPhy, image2.pData);

	TS_ALG_SetLogLevel(ALG_LOG_ERROR);
	s32Ret = TS_MPI_TRP_RNE_OpenDevice(NULL, NULL);
	if (0 != s32Ret) {
		ALG_LOGE("TS_MPI_TRP_RNE_OpenDevice error\n");
		goto exit3;
	}


	s32Ret = TS_MPI_TRP_RNE_MutexInit();
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("trp rne init failed !\n");
		goto exit2;
	}

	pthread_t pcppThread;
	pthread_t bodyThread;

	if (pthread_create(&pcppThread, NULL, pcppProc, (TS_VOID*)&image1) != 0) {
        SAMPLE_PRT("create pcpp thread failed !\n");
        goto exit1;
    }
    if (pthread_create(&bodyThread, NULL, bodyProc, (TS_VOID*)&image2) != 0) {
        printf("create body thread failed !\n");
       goto exit1;
    }

	pthread_join(pcppThread, NULL);
    pthread_join(bodyThread, NULL);

exit1:
	s32Ret = TS_MPI_TRP_RNE_MutexDeInit();
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("trp rne lock deinit failed !\n");
	}

exit2:
	s32Ret = TS_MPI_TRP_RNE_CloseDevice();
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("TS_MPI_TRP_RNE_CloseDevice failed !\n");
	}

exit3:
	//release vb
	s32Ret = TS_MPI_VB_MunmapPool(poolId);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("TS_MPI_VB_MunmapPool failed !\n");
	}
	s32Ret = TS_MPI_VB_DestroyPool(poolId);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("TS_MPI_VB_DestroyPool failed !\n");
	}

	s32Ret = TS_MPI_VB_Exit();
	if(TS_SUCCESS != s32Ret){
		SAMPLE_PRT("TS_MPI_VB_Exit failed. ret %#x\n", s32Ret);
	}
	else{
		SAMPLE_PRT("TS_MPI_VB_Exit success\n");
	}

    return s32Ret;
}