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

#include <arm_neon.h>

#define FIT_SRC_WIDTH 3840		// 2560
#define FIT_SRC_HEIGHT 2160		// 1440

typedef struct {
	TS_S32 color[2]; //	YUV_BLUE;
} sample_cpm_param_s;

typedef struct {
	CPM_GRP group; // for test
	TS_CHAR name[32]; // for test
	TS_U32 loop_count[2];
} sample_cpm_result_s;

typedef struct {
	CPM_GRP group;
	TS_CHAR name[32];
	sample_cpm_param_s param;
	sample_cpm_result_s result;
	VB_POOL poolId;
} sample_cpm_handle_s;


static TS_S32 g_sample_cpm_terminal_all;
static pthread_t g_sample_cpm_snap_thread_id;
static int g_sample_cpm_snap_stat;

/******************************************************************************
 * function : to process abnormal case
 ******************************************************************************/
static void SAMPLE_CPM_HandleSig(TS_S32 signo)
{
	signal(SIGINT, SIG_IGN);
	signal(SIGTERM, SIG_IGN);

	g_sample_cpm_terminal_all = 1;
	if (g_sample_cpm_snap_thread_id) {
		pthread_join(g_sample_cpm_snap_thread_id, NULL);
	}

}

static TS_S32 SAMPLE_CPM_HANDLE_Init(TS_VOID **pHandle)
{
	sample_cpm_handle_s *pCpmHandle = TS_NULL;
	TS_U32 insize = 0;

	pCpmHandle = (sample_cpm_handle_s *)malloc(sizeof(sample_cpm_handle_s));
	if (!pCpmHandle) {
		SAMPLE_PRT("malloc faild \n");
		return TS_FAILURE;
	}

	SAMPLE_PRT("malloc success\n");

	/// 申请输出的两块 vb 用于给venc
	VB_POOL_CONFIG_S poolConfig;
	poolConfig.u32BlkCnt = 4;
	insize = FIT_SRC_WIDTH * FIT_SRC_HEIGHT * 3 / 2 * 4;
	poolConfig.u64BlkSize = insize;

	pCpmHandle->poolId = TS_MPI_VB_CreatePool(&poolConfig);

	TS_S32 s32Ret = TS_MPI_VB_MmapPool(pCpmHandle->poolId);
	if (TS_FAILURE == s32Ret) {
		SAMPLE_PRT("mmap pool failed\n");
		free(pCpmHandle);
		return TS_FAILURE;
	}

	*pHandle = pCpmHandle;

	return TS_SUCCESS;
}

static TS_VOID SAMPLE_CPM_HANDLE_Exit(TS_VOID *pHandle)
{
	if (pHandle) {
		sample_cpm_handle_s *pCpmHandle = (sample_cpm_handle_s *)pHandle;
		TS_S32 s32Ret = TS_MPI_VB_MunmapPool(pCpmHandle->poolId);
		if (TS_FAILURE == s32Ret)
			SAMPLE_PRT("munmap pool failed\n");
		s32Ret = TS_MPI_VB_DestroyPool(pCpmHandle->poolId);
		if (TS_FAILURE == s32Ret)
			SAMPLE_PRT("destroy pool failed\n");
		free(pHandle);
		SAMPLE_PRT("free success\n");
	} else {
		SAMPLE_PRT("double free\n");
	}
	return;
}

static TS_S32 SAMPLE_CPM_VI_Init(SAMPLE_VI_CONFIG_S *pstViConfig, TS_BOOL bLowDelay)
{
	TS_S32 s32Ret;
	VB_CONFIG_S stVbConf;

	stVbConf.astCommPool[0].u64BlkSize = 1024;
	stVbConf.astCommPool[0].u32BlkCnt = 1;
	stVbConf.u32MaxPoolCnt = 1;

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

static TS_S32 SAMPLE_CPM_VPSS_Init(VPSS_GRP VpssGrp, PIXEL_FORMAT_E enPixelFormat, SIZE_S *pPipeSize, SIZE_S *pChnlSize,
			    TS_S32 chnl_num)
{
	TS_S32 i;
	TS_S32 s32Ret;
	VPSS_GRP_ATTR_S stVpssGrpAttr;
	VPSS_CHN_ATTR_S stVpssChnAttr[4];

	stVpssGrpAttr.enGrpMode = VPSS_GRP_MODE_STREAM;
	stVpssGrpAttr.enDynamicRange = DYNAMIC_RANGE_SDR8;
	stVpssGrpAttr.enPixelFormat = enPixelFormat;
	stVpssGrpAttr.u32MaxW = pPipeSize->u32Width;
	stVpssGrpAttr.u32MaxH = pPipeSize->u32Height;
	stVpssGrpAttr.stFrameRate.s32SrcFrameRate = -1;
	stVpssGrpAttr.stFrameRate.s32DstFrameRate = -1;

	for (i = 0; i < chnl_num; i++) {
		memset(&stVpssChnAttr[i], 0, sizeof(VPSS_CHN_ATTR_S));
		stVpssChnAttr[i].u32Width = pChnlSize[i].u32Width;
		stVpssChnAttr[i].u32Height = pChnlSize[i].u32Height;
		stVpssChnAttr[i].enChnMode = VPSS_CHN_MODE_USER;
		stVpssChnAttr[i].enCompressMode = COMPRESS_MODE_NONE;
		stVpssChnAttr[i].enDynamicRange = DYNAMIC_RANGE_SDR8;
		stVpssChnAttr[i].enVideoFormat = VIDEO_FORMAT_LINEAR;
		stVpssChnAttr[i].enPixelFormat = enPixelFormat;
		stVpssChnAttr[i].stFrameRate.s32SrcFrameRate = -1;
		stVpssChnAttr[i].stFrameRate.s32DstFrameRate = -1;
		stVpssChnAttr[i].u32Depth = 3;
		stVpssChnAttr[i].bMirror = TS_FALSE;
		stVpssChnAttr[i].bFlip = TS_FALSE;
		stVpssChnAttr[i].enVideoFormat = VIDEO_FORMAT_LINEAR;
		stVpssChnAttr[i].stAspectRatio.enMode = ASPECT_RATIO_NONE;
		stVpssChnAttr[i].u32MaxW = pChnlSize[i].u32Width;
		stVpssChnAttr[i].u32MaxH = pChnlSize[i].u32Height;
		stVpssChnAttr[i].u32MemCount = 1;
		stVpssChnAttr[i].bVpuLoop = TS_FALSE;
	}

	s32Ret = SAMPLE_COMM_VPSS_Start(VpssGrp, &stVpssGrpAttr, stVpssChnAttr, chnl_num);
	if (s32Ret != TS_SUCCESS) {
		SAMPLE_PRT("start VPSS fail for %#x!\n", s32Ret);
	}
	return s32Ret;
}

// NEON 优化的内存复制函数
// static void neon_memcpy(ts_u8 *pDst, ts_u8 *pSrc, size_t size) {
//     size_t i = 0;
//     for (; i + 16 <= size; i += 16) {
//         uint8x16_t data = vld1q_u8(pSrc + i);  // 加载 16 字节数据
//         vst1q_u8(pDst + i, data);             // 存储 16 字节数据
//     }
//     // 处理剩余的小于 16 字节的部分
//     for (; i < size; i++) {
//         pDst[i] = pSrc[i];
//     }
// }

static TS_S32 SAMPLE_CPM_HANDLE_Process(TS_VOID *pHandle, TS_VOID **in, TS_VOID **out)
{
	static int idx = 0;
	// static int saveIdx = 0;
	static float all_tm_used = 0.0;
	static float all_bis_tm_used = 0.0;
	struct timeval start_tm, end_tm;
	TS_S32 s32Ret = TS_FAILURE;
	TS_U8 *pDstY = NULL;
	TS_U8 *pDstUV = NULL;
	sample_cpm_handle_s *pCpmHandle = (sample_cpm_handle_s *)pHandle;
	TS_U64 outSize = FIT_SRC_WIDTH * FIT_SRC_HEIGHT * 3 / 2 * 4;

	CHECK_NULL_PTR(in);
	CHECK_NULL_PTR(*in);
	CHECK_NULL_PTR(out);
	CHECK_NULL_PTR(*out);

	VIDEO_FRAME_INFO_S *outinfo = (VIDEO_FRAME_INFO_S *)out[0];
	
	if (outinfo) {
		VB_BLK vbBlock = TS_MPI_VB_GetBlock(pCpmHandle->poolId, outSize, NULL);
		void *virAddrSrc = NULL;

		if (VB_INVALID_HANDLE == vbBlock) {
			SAMPLE_PRT("[ERROR] get cpm bis vb block failed poolid=%u block=%u size=%llu\n",
				   pCpmHandle->poolId, vbBlock, outSize);
			return s32Ret;
		}
		outinfo->stVFrame.u64PhyAddr[0] = TS_MPI_VB_Handle2PhysAddr(vbBlock);
		TS_MPI_VB_GetBlockVirAddr(pCpmHandle->poolId, outinfo->stVFrame.u64PhyAddr[0], &virAddrSrc);
		
		outinfo->stVFrame.u64VirAddr[0] = (TS_U64)virAddrSrc;
		outinfo->stVFrame.u32Width = FIT_SRC_WIDTH * 2;
		outinfo->stVFrame.u32Height = FIT_SRC_HEIGHT * 2;
		outinfo->stVFrame.u32Stride[0] = FIT_SRC_WIDTH * 2;
		outinfo->stVFrame.enPixelFormat = PIXEL_FORMAT_NV_12;
		outinfo->stVFrame.size = outSize;
		outinfo->u32PoolId = pCpmHandle->poolId;
		outinfo->enModId = TS_ID_CPM;

		pDstY = (TS_U8 *)outinfo->stVFrame.u64VirAddr[0];
		pDstUV = (TS_U8 *)outinfo->stVFrame.u64VirAddr[0] + outinfo->stVFrame.u32Width * outinfo->stVFrame.u32Height;
	}
	gettimeofday(&start_tm, NULL);
	for (int i = 0; i < 4; ++i) {
		VIDEO_FRAME_INFO_S *bufinfo = (VIDEO_FRAME_INFO_S *)in[i];
		if (bufinfo) {
			{
				TS_U8 *pSrcY = (TS_U8 *)bufinfo->stVFrame.u64VirAddr[0];
				TS_U8 *pSrcUV = (TS_U8 *)bufinfo->stVFrame.u64VirAddr[0] + bufinfo->stVFrame.u32Width * bufinfo->stVFrame.u32Height;
				int width = bufinfo->stVFrame.u32Width;
				int height = bufinfo->stVFrame.u32Height;
				int row = i / 2;
				int col = i % 2;
				int row_offset_y = row * height;
				int col_offset_y = col * width;
				int row_offset_uv = row * height / 2;
				int col_offset_uv = col * width;
				// printf("i=%d row=%d col=%d w=%d h=%d\n", i, row, col, width, height);
				// Y分量处理
				for(int j=0; j<height; ++j)
				{
					memcpy(pDstY + (j + row_offset_y) * width * 2 + col_offset_y, pSrcY + j * width, width);
					// memcpy(pDstY+(j+row*height)*width*2 + col*width, pSrcY+j*width, width);
					// neon_memcpy(pDstY+(j+row*height)*width*2 + col*width, pSrcY+j*width, width);
				}
				// UV分量处理
				for(int j=0; j<height/2; ++j)
				{
					memcpy(pDstUV + (j + row_offset_uv) * width * 2 + col_offset_uv, pSrcUV + j * width, width);
					// memcpy(pDstUV+(j+row*height/2)*width*2 + col*width, pSrcUV+j*width, width);
					// neon_memcpy(pDstUV+(j+row*height/2)*width*2 + col*width, pSrcUV+j*width, width);
				}
			}
			
		}
	}
	gettimeofday(&end_tm, NULL);
	float tm_used = 1000000 * (end_tm.tv_sec - start_tm.tv_sec) + end_tm.tv_usec - start_tm.tv_usec;
	all_tm_used += tm_used;
	if (idx++ >= 100) {
		printf("exe case count=%d time=%.2fms once=%.2f bis=%.2f\n\r", idx - 1, all_tm_used / 1000,
				all_tm_used / 1000 / 100.0, all_bis_tm_used / 1000 / 100.0);
		idx = 0;
		all_tm_used = 0;
		all_bis_tm_used = 0;
	}
	// ++saveIdx;
	return TS_SUCCESS;
}

static TS_S32 SAMPLE_CPM_HANDLE_Process2(TS_VOID *pHandle, TS_VOID **in, TS_VOID **out)
{
	TS_S32 s32Ret = TS_FAILURE;
	TS_U8 *pDst = NULL;
	sample_cpm_handle_s *pCpmHandle = (sample_cpm_handle_s *)pHandle;
	TS_U64 outSize = FIT_SRC_WIDTH * FIT_SRC_HEIGHT * 3 / 2;

	CHECK_NULL_PTR(in);
	CHECK_NULL_PTR(*in);
	CHECK_NULL_PTR(out);
	CHECK_NULL_PTR(*out);

	VIDEO_FRAME_INFO_S *outinfo = (VIDEO_FRAME_INFO_S *)out[0];
	
	if (outinfo) {
		VB_BLK vbBlock = TS_MPI_VB_GetBlock(pCpmHandle->poolId, outSize, NULL);
		void *virAddrSrc = NULL;

		if (VB_INVALID_HANDLE == vbBlock) {
			SAMPLE_PRT("[ERROR] get cpm bis vb block failed poolid=%u block=%u size=%llu\n",
				   pCpmHandle->poolId, vbBlock, outSize);
			return s32Ret;
		}
		outinfo->stVFrame.u64PhyAddr[0] = TS_MPI_VB_Handle2PhysAddr(vbBlock);
		TS_MPI_VB_GetBlockVirAddr(pCpmHandle->poolId, outinfo->stVFrame.u64PhyAddr[0], &virAddrSrc);
		
		outinfo->stVFrame.u64VirAddr[0] = (TS_U64)virAddrSrc;
		outinfo->stVFrame.u32Width = FIT_SRC_WIDTH ;
		outinfo->stVFrame.u32Height = FIT_SRC_HEIGHT;
		outinfo->stVFrame.u32Stride[0] = FIT_SRC_WIDTH;
		outinfo->stVFrame.enPixelFormat = PIXEL_FORMAT_NV_12;
		outinfo->stVFrame.size = outSize;
		outinfo->u32PoolId = pCpmHandle->poolId;
		outinfo->enModId = TS_ID_CPM;

		pDst = (TS_U8 *)outinfo->stVFrame.u64VirAddr[0];
	}

	for (int i = 0; i < 1; ++i) {
		VIDEO_FRAME_INFO_S *bufinfo = (VIDEO_FRAME_INFO_S *)in[i];
		if (bufinfo) {
			{
				memcpy(pDst, (TS_U8 *)bufinfo->stVFrame.u64VirAddr[0], bufinfo->stVFrame.size);
			}
		}
	}
	static int saveIdx = 0;
	static char* pSaveBuf = NULL;
	if(g_sample_cpm_snap_stat == 1 && saveIdx == 0) {
		saveIdx = 4;
		pSaveBuf = (char*)malloc(7680 * 4320 * 3 / 2);
	}
	if (saveIdx > 0) {
		VIDEO_FRAME_INFO_S *bufinfo = (VIDEO_FRAME_INFO_S *)in[0];
		TS_U8 *pSrcY = (TS_U8 *)bufinfo->stVFrame.u64VirAddr[0];
		TS_U8 *pSrcUV = (TS_U8 *)bufinfo->stVFrame.u64VirAddr[0] + bufinfo->stVFrame.u32Width * bufinfo->stVFrame.u32Height;
		int width = bufinfo->stVFrame.u32Width;
		int height = bufinfo->stVFrame.u32Height;
		int row = (saveIdx-1) / 2;
		int col = (saveIdx-1) % 2;
		printf("i=%d row=%d col=%d w=%d h=%d\n", saveIdx, row, col, width, height);
		// Y分量处理
		for(int j=0; j<height; ++j)
		{
			memcpy(pSaveBuf+(j+row*height)*width*2 + col*width, pSrcY+j*width, width);
		}
		// UV分量处理
		for(int j=0; j<height/2; ++j)
		{
			memcpy(pSaveBuf+7680*4320+(j+row*height/2)*width*2 + col*width, pSrcUV+j*width, width);
		}
		--saveIdx;
	}
	if (g_sample_cpm_snap_stat == 1 && saveIdx == 0) {
		FILE *pfSnap = fopen("snap_image.yuv", "wb");
		if (pfSnap) {
			fwrite(pSaveBuf, 1, 7680 * 4320 * 3 / 2, pfSnap);
			fclose(pfSnap);
			pfSnap = NULL;
		}
		g_sample_cpm_snap_stat = 0;
		free(pSaveBuf);
		pSaveBuf = NULL;
	}
	// ++saveIdx;
	return TS_SUCCESS;
}

static TS_S32 SAMPLE_CPM_HANDLE_SetParam(TS_VOID *pHandle, TS_VOID *pParam)
{
	sample_cpm_handle_s *pCpmHandle = (sample_cpm_handle_s *)pHandle;

	memcpy(&pCpmHandle->param, pParam, sizeof(sample_cpm_param_s));

	SAMPLE_PRT("cpm set param \n");
	return TS_SUCCESS;
}

static TS_S32 SAMPLE_CPM_HANDLE_GetParam(TS_VOID *pHandle, TS_VOID *pParam)
{
	sample_cpm_handle_s *pCpmHandle = (sample_cpm_handle_s *)pHandle;

	memcpy(pParam, &pCpmHandle->param, sizeof(sample_cpm_param_s));

	SAMPLE_PRT("cpm get param \n");
	return TS_SUCCESS;
}

static TS_S32 SAMPLE_CPM_HANDLE_GetResult(TS_VOID *pHandle, TS_VOID *pResult)
{
	sample_cpm_handle_s *pCpmHandle = (sample_cpm_handle_s *)pHandle;

	pCpmHandle->result.group = pCpmHandle->group;
	strcpy(pCpmHandle->result.name, pCpmHandle->name);

	memcpy(pResult, &pCpmHandle->result, sizeof(sample_cpm_result_s));

	// SAMPLE_PRT("cpm get result \n");

	return TS_SUCCESS;
}

static TS_S32 SAMPLE_CPM_HANDLE_ConfigCpmAttr(TS_VOID *pHandle, CPM_GRP_ATTR_S *pCpmAttr)
{
	sample_cpm_handle_s *pCpmHandle = (sample_cpm_handle_s *)pHandle;

	pCpmHandle->group = pCpmAttr->u32GrpId;

	SAMPLE_PRT("cpm config\n");

	return TS_SUCCESS;
}

static TS_S32 SAMPLE_CPM_Double_Chnl_v2()
{
	TS_BOOL bLowDelay = TS_TRUE;
	TS_S32 s32Ret;
	// BAYER_GRBG BAYER_RGGB
	MODE_SETTING_S sns_mode_set = { 4, TS_TRUE, PIC_2560x1440, 1, 4, WDR_MODE_NONE, DATA_BITWIDTH_8, E_BAYER_GRBG };

	TS_BOOL bIspByfly = TS_FALSE;
	VI_PIPE ViPipe = 0;
	SAMPLE_VI_CONFIG_S stViConfig = { 0 };
	SIZE_S stSize_vipipe;

	VPSS_GRP VpssGrp = 0;
	PIXEL_FORMAT_E enPixelFmt = PIXEL_FORMAT_NV_12;
	SIZE_S stSize_vpssChnl[VPSS_MAX_PHY_CHN_NUM];
	TS_S32 VpssChnlNum = 1;

	CPM_GRP CPMGrp = 0;
	TS_S32 camNum = sns_mode_set.numCam;
	TS_S32 u32CpmChnNum = 1;
	CPM_GRP_ATTR_S stCpmGrpAttr = { 0 };
	CPM_Handle_S stCPMHandle = { 0 };
	sample_cpm_result_s cpmResult;

	VENC_CHN VencChn[2] = { 0, 1 };
	TS_U32 u32Profile[2] = { 0, 0 };
	PAYLOAD_TYPE_E enPayLoad[2] = { PT_H265, PT_H265 };
	VENC_GOP_MODE_E enGopMode;
	VENC_GOP_ATTR_S stGopAttr;
	SAMPLE_RC_E enRcMode = SAMPLE_RC_CBR;

	// if(TS_SUCCESS != SAMPLE_COMM_SYS_SelectMode(&sns_mode_set)){
	// 	SAMPLE_PRT("sample select mode faild\n");
	// 	return TS_FAILURE;
	// }
	SAMPLE_COMM_SYS_GetPicSize(sns_mode_set.enSize, &stSize_vipipe);

	stViConfig.s32WorkingViNum = camNum;
	for (int i = 0; i < camNum; i++) {
		SAMPLE_PIPE_INFO_S *pstPipeInfo = &stViConfig.astViInfo[i].stPipeInfo;
		SAMPLE_CHN_INFO_S *pstChnInfo = &stViConfig.astViInfo[i].stChnInfo;

		pstPipeInfo->aPipe = i;
		pstPipeInfo->enBitWid = sns_mode_set.bit_width;
		pstPipeInfo->enBayer = sns_mode_set.enBayer;
		pstPipeInfo->width = stSize_vipipe.u32Width;
		pstPipeInfo->height = stSize_vipipe.u32Height;
		pstPipeInfo->frameRate = sns_mode_set.maxFps;
		pstPipeInfo->enWdrMode = WDR_MODE_NONE;
		pstPipeInfo->bIspByFly = TS_FALSE;
		pstPipeInfo->bDynFpsSync = TS_FALSE;
		if (TS_TRUE == bLowDelay) {
			pstPipeInfo->enMastPipeMode = VI_ONLINE_VPSS_ONLINE;
			pstPipeInfo->enPixFmt = PIXEL_FORMAT_RGB_888;
		} else {
			pstPipeInfo->enMastPipeMode = VI_ONLINE_VPSS_OFFLINE;
			pstPipeInfo->enPixFmt = PIXEL_FORMAT_NV_12;
		}

		pstChnInfo->ViChn[0] = 0;
		pstChnInfo->width[0] = stSize_vipipe.u32Width;
		pstChnInfo->height[0] = stSize_vipipe.u32Height;
		pstChnInfo->validChnlNum = 1;
		pstChnInfo->enPixFormat = PIXEL_FORMAT_NV_12;
	}

	if (TS_TRUE == bIspByfly) {
		SAMPLE_PRT("do something when ispByFly\n");
	}

	s32Ret = SAMPLE_CPM_VI_Init(&stViConfig, bLowDelay);
	if (s32Ret != TS_SUCCESS) {
		SAMPLE_PRT("Init VI err for %#x!\n", s32Ret);
		return TS_FAILURE;
	}

	// stSize_vpssChnl[0].u32Width 	= stSize_vipipe.u32Width;
	// stSize_vpssChnl[0].u32Height	= stSize_vipipe.u32Height;
	// stSize_vpssChnl[1].u32Width 	= stSize_vipipe.u32Width;
	// stSize_vpssChnl[1].u32Height	= stSize_vipipe.u32Height;
	for (int i = 0; i < camNum; ++i) {
		VpssGrp = i;
		stSize_vpssChnl[i].u32Width = stSize_vipipe.u32Width;
		stSize_vpssChnl[i].u32Height = stSize_vipipe.u32Height;
		s32Ret = SAMPLE_CPM_VPSS_Init(VpssGrp, enPixelFmt, &stSize_vipipe, stSize_vpssChnl, VpssChnlNum);
		if (TS_SUCCESS != s32Ret) {
			SAMPLE_PRT("Init VPSS group[%d] err for %#x!\n", VpssGrp, s32Ret);
			goto EXIT_VI_STOP;
		}
		SAMPLE_PRT("Init VPSS group[%d] success!\n", VpssGrp);
	}

	if (TS_FALSE == bLowDelay) {
		for (int i = 0; i < camNum; ++i) {
			ViPipe = i;
			VpssGrp = i;
			s32Ret = SAMPLE_COMM_VI_Bind_VPSS(ViPipe, 0, VpssGrp);
			if (s32Ret != TS_SUCCESS) {
				SAMPLE_PRT("VI Bind VPSS err for %#x!\n", s32Ret);
				goto EXIT_VPSS_STOP;
			}
		}
	} else {
		SAMPLE_PRT("do NOT need VI Bind VPSS \n");
	}

	if (TS_SUCCESS != TS_MPI_VPSS_Start_Camera()) {
		SAMPLE_PRT("TS_MPI_VPSS_Start_Camera fail !\n");
	}

	stCpmGrpAttr.u32GrpId = CPMGrp;
	stCpmGrpAttr.u32PipeNum = camNum;
	stCpmGrpAttr.u32ChnNum = u32CpmChnNum;
	stCpmGrpAttr.u32Interval = 1;
	stCpmGrpAttr.bSyncPipe = TS_FALSE;
	stCpmGrpAttr.stChnAttr[0].u32Width = stSize_vipipe.u32Height * 2;
	stCpmGrpAttr.stChnAttr[0].u32Height = stSize_vipipe.u32Width * 2;
	
	stCpmGrpAttr.stChnAttr[0].enPixelFormat = PIXEL_FORMAT_NV_12;

	stCPMHandle.s32PipeNum = camNum;
	for (int i=0; i<camNum; ++i) {
		stCPMHandle.stPipeAttr[i].u32Width = stSize_vipipe.u32Width;
		stCPMHandle.stPipeAttr[i].u32Height = stSize_vipipe.u32Height;
		stCPMHandle.stPipeAttr[i].enPixelFormat = PIXEL_FORMAT_NV_12;
	}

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
	if (TS_SUCCESS != s32Ret) {
		SAMPLE_PRT("SAMPLE_COMM_CPM_Start failed for %#x!\n", s32Ret);
		goto EXIT_VENC_H265_STOP;
	}

	for (int i = 0; i < camNum; i++) {
		VpssGrp = i;
		s32Ret = SAMPLE_COMM_VPSS_Bind_CPM(VpssGrp, 0, CPMGrp, i);
		if (TS_SUCCESS != s32Ret) {
			SAMPLE_PRT("SAMPLE_COMM_VPSS_Bind_CPM failed for %#x!\n", s32Ret);
			goto EXIT_VENC_H265_STOP;
		}
		SAMPLE_PRT("vpss bind cpm success, [%d,%d, %d,%d,w%d,h%d --->cpm out %d %d]\n",
				VpssGrp, 0, CPMGrp, i, stSize_vipipe.u32Width, stSize_vipipe.u32Height,
				stCpmGrpAttr.stChnAttr[0].u32Width, stCpmGrpAttr.stChnAttr[0].u32Height);
	}

	// start stream venc
	enGopMode = VENC_GOPMODE_NORMALP;

	s32Ret = SAMPLE_COMM_VENC_GetGopAttr(enGopMode, &stGopAttr);
	if (TS_SUCCESS != s32Ret) {
		SAMPLE_PRT("Venc Get GopAttr for %#x!\n", s32Ret);
		goto EXIT_VI_VPSS_UNBIND;
	}

	for (int i = 0; i < u32CpmChnNum; i++) {
		s32Ret = SAMPLE_COMM_VENC_Start(VencChn[i], enPayLoad[i], PIC_5120x2880, sns_mode_set.maxFps, enRcMode,
					u32Profile[i], &stGopAttr);
		
		if (TS_SUCCESS != s32Ret) {
			SAMPLE_PRT("venc[%d] : Venc Start failed for %#x!\n", VencChn[i], s32Ret);
			goto EXIT_VI_VPSS_UNBIND;
		}

		s32Ret = SAMPLE_COMM_CPM_Bind_VENC(CPMGrp, i, VencChn[i]);
		if (TS_SUCCESS != s32Ret) {
			SAMPLE_PRT("SAMPLE_COMM_CPM_Bind_VENC failed for %#x!\n", s32Ret);
			goto EXIT_VENC_H265_STOP;
		}
	}

	/******************************************
	 stream save process
	******************************************/
	SAMPLE_VENC_CONSUME_TYPE type = SAMPLE_VENC_RTSP;
	s32Ret = SAMPLE_COMM_VENC_StartGetStreamV2(VencChn, u32CpmChnNum, type);
	if (TS_SUCCESS != s32Ret) {
		SAMPLE_PRT("Start Venc failed!\n");
		goto EXIT_VENC_H265_STOP;
	}

	g_sample_cpm_terminal_all = 0;
	TS_S32 check_count = 0;
	do {
		// sample_cpm_param_s cpmParam = {0};
		// TS_MPI_CPM_GetParam(CPMGrp, &cpmParam);
		// cpmParam.color[0] = check_count % 2 ? YUV_BLUE : YUV_RED;
		// cpmParam.color[1] = check_count % 2 ? YUV_RED : YUV_BLUE;
		// TS_MPI_CPM_SetParam(CPMGrp, &cpmParam);

		TS_MPI_CPM_GetResult(CPMGrp, &cpmResult);
		check_count++;
		// SAMPLE_PRT("check[%d] : cpmGrp[%d][%s] result=[%d,%d]\n", check_count, cpmResult.group, cpmResult.name,
		// 	   cpmResult.loop_count[0], cpmResult.loop_count[1]);

		sleep(10);
	} while (!g_sample_cpm_terminal_all);

	/******************************************
	 exit process
	******************************************/
	SAMPLE_COMM_VENC_StopGetStream();
	SAMPLE_PRT("\nStart Exiting\n");

EXIT_VENC_H265_STOP:
	for (int i = 0; i < u32CpmChnNum; i++) {
		SAMPLE_COMM_CPM_UnBind_VENC(CPMGrp, i, VencChn[i]);
		SAMPLE_COMM_VENC_Stop(VencChn[i]);
	}

EXIT_VI_VPSS_UNBIND:
	if (TS_FALSE == bLowDelay) {
		SAMPLE_COMM_VI_UnBind_VPSS(ViPipe, 0, VpssGrp);
	} else {
		SAMPLE_PRT("do NOT need unbind vi and vpss\n");
	}
	for (int i = 0; i < camNum; i++) {
		VpssGrp = i;
		SAMPLE_COMM_VPSS_UnBind_CPM(VpssGrp, 0, CPMGrp, i);
	}
	SAMPLE_COMM_CPM_Stop(CPMGrp);

EXIT_VI_STOP:
	SAMPLE_COMM_VI_StopVi(&stViConfig);

EXIT_VPSS_STOP:
	SAMPLE_COMM_VPSS_Stop(VpssGrp, VpssChnlNum);
	SAMPLE_COMM_SYS_Exit();

	return s32Ret;
}

static void* SAMPLE_CPM_SNAP_THREAD(void *arg)
{
	char cCmd[10] = {0};
	while(!g_sample_cpm_terminal_all) {
		FILE *pfSnap = fopen("/tmp/cpm_snap", "rb");
		if (pfSnap) {
			int len = fread(cCmd, 1, 10, pfSnap);
			g_sample_cpm_snap_stat = atoi(cCmd);
			fclose(pfSnap);
			pfSnap = NULL;
			if (len > 0) {
				SAMPLE_PRT("snap stat = %d\n", g_sample_cpm_snap_stat);
			}
			system("rm -rf /tmp/cpm_snap");
		}
		usleep(500);
	}
	return NULL;
}

static TS_S32 SAMPLE_CPM_Single_Chnl_v2()
{
	TS_BOOL bLowDelay = TS_TRUE;
	TS_S32 s32Ret;
	// BAYER_GRBG BAYER_RGGB
	MODE_SETTING_S sns_mode_set = { 1, TS_TRUE, PIC_3840x2160, 8, 15, WDR_MODE_NONE, DATA_BITWIDTH_8, E_BAYER_GRBG };

	TS_BOOL bIspByfly = TS_FALSE;
	VI_PIPE ViPipe = 0;
	SAMPLE_VI_CONFIG_S stViConfig = { 0 };
	SIZE_S stSize_vipipe;

	VPSS_GRP VpssGrp = 0;
	PIXEL_FORMAT_E enPixelFmt = PIXEL_FORMAT_NV_12;
	SIZE_S stSize_vpssChnl[VPSS_MAX_PHY_CHN_NUM];
	TS_S32 VpssChnlNum = 1;

	CPM_GRP CPMGrp = 0;
	TS_S32 camNum = sns_mode_set.numCam;
	TS_S32 u32CpmChnNum = 1;
	CPM_GRP_ATTR_S stCpmGrpAttr = { 0 };
	CPM_Handle_S stCPMHandle = { 0 };
	sample_cpm_result_s cpmResult;

	VENC_CHN VencChn[2] = { 0, 1 };
	TS_U32 u32Profile[2] = { 0, 0 };
	PAYLOAD_TYPE_E enPayLoad[2] = { PT_H265, PT_H265 };
	VENC_GOP_MODE_E enGopMode;
	VENC_GOP_ATTR_S stGopAttr;
	SAMPLE_RC_E enRcMode = SAMPLE_RC_CBR;

	// if(TS_SUCCESS != SAMPLE_COMM_SYS_SelectMode(&sns_mode_set)){
	// 	SAMPLE_PRT("sample select mode faild\n");
	// 	return TS_FAILURE;
	// }
	SAMPLE_COMM_SYS_GetPicSize(sns_mode_set.enSize, &stSize_vipipe);

	stViConfig.s32WorkingViNum = camNum;
	for (int i = 0; i < camNum; i++) {
		SAMPLE_PIPE_INFO_S *pstPipeInfo = &stViConfig.astViInfo[i].stPipeInfo;
		SAMPLE_CHN_INFO_S *pstChnInfo = &stViConfig.astViInfo[i].stChnInfo;

		pstPipeInfo->aPipe = i;
		pstPipeInfo->enBitWid = sns_mode_set.bit_width;
		pstPipeInfo->enBayer = sns_mode_set.enBayer;
		pstPipeInfo->width = stSize_vipipe.u32Width;
		pstPipeInfo->height = stSize_vipipe.u32Height;
		pstPipeInfo->frameRate = sns_mode_set.maxFps;
		pstPipeInfo->enWdrMode = WDR_MODE_NONE;
		pstPipeInfo->bIspByFly = TS_FALSE;
		pstPipeInfo->bDynFpsSync = TS_FALSE;
		if (TS_TRUE == bLowDelay) {
			pstPipeInfo->enMastPipeMode = VI_ONLINE_VPSS_ONLINE;
			pstPipeInfo->enPixFmt = PIXEL_FORMAT_RGB_888;
		} else {
			pstPipeInfo->enMastPipeMode = VI_ONLINE_VPSS_OFFLINE;
			pstPipeInfo->enPixFmt = PIXEL_FORMAT_NV_12;
		}

		pstChnInfo->ViChn[0] = 0;
		pstChnInfo->width[0] = stSize_vipipe.u32Width;
		pstChnInfo->height[0] = stSize_vipipe.u32Height;
		pstChnInfo->validChnlNum = 1;
		pstChnInfo->enPixFormat = PIXEL_FORMAT_NV_12;
	}

	if (TS_TRUE == bIspByfly) {
		SAMPLE_PRT("do something when ispByFly\n");
	}

	s32Ret = SAMPLE_CPM_VI_Init(&stViConfig, bLowDelay);
	if (s32Ret != TS_SUCCESS) {
		SAMPLE_PRT("Init VI err for %#x!\n", s32Ret);
		return TS_FAILURE;
	}

	// stSize_vpssChnl[0].u32Width 	= stSize_vipipe.u32Width;
	// stSize_vpssChnl[0].u32Height	= stSize_vipipe.u32Height;
	// stSize_vpssChnl[1].u32Width 	= stSize_vipipe.u32Width;
	// stSize_vpssChnl[1].u32Height	= stSize_vipipe.u32Height;
	for (int i = 0; i < camNum; ++i) {
		VpssGrp = i;
		stSize_vpssChnl[i].u32Width = stSize_vipipe.u32Width;
		stSize_vpssChnl[i].u32Height = stSize_vipipe.u32Height;
		s32Ret = SAMPLE_CPM_VPSS_Init(VpssGrp, enPixelFmt, &stSize_vipipe, stSize_vpssChnl, VpssChnlNum);
		if (TS_SUCCESS != s32Ret) {
			SAMPLE_PRT("Init VPSS group[%d] err for %#x!\n", VpssGrp, s32Ret);
			goto EXIT_VI_STOP;
		}
		SAMPLE_PRT("Init VPSS group[%d] success!\n", VpssGrp);
	}

	if (TS_FALSE == bLowDelay) {
		for (int i = 0; i < camNum; ++i) {
			ViPipe = i;
			VpssGrp = i;
			s32Ret = SAMPLE_COMM_VI_Bind_VPSS(ViPipe, 0, VpssGrp);
			if (s32Ret != TS_SUCCESS) {
				SAMPLE_PRT("VI Bind VPSS err for %#x!\n", s32Ret);
				goto EXIT_VPSS_STOP;
			}
		}
	} else {
		SAMPLE_PRT("do NOT need VI Bind VPSS \n");
	}

	if (TS_SUCCESS != TS_MPI_VPSS_Start_Camera()) {
		SAMPLE_PRT("TS_MPI_VPSS_Start_Camera fail !\n");
	}

	stCpmGrpAttr.u32GrpId = CPMGrp;
	stCpmGrpAttr.u32PipeNum = camNum;
	stCpmGrpAttr.u32ChnNum = u32CpmChnNum;
	stCpmGrpAttr.u32Interval = 1;
	stCpmGrpAttr.bSyncPipe = TS_FALSE;
	stCpmGrpAttr.stChnAttr[0].u32Width = stSize_vipipe.u32Height;
	stCpmGrpAttr.stChnAttr[0].u32Height = stSize_vipipe.u32Width;
	
	stCpmGrpAttr.stChnAttr[0].enPixelFormat = PIXEL_FORMAT_NV_12;

	stCPMHandle.s32PipeNum = camNum;
	for (int i=0; i<camNum; ++i) {
		stCPMHandle.stPipeAttr[i].u32Width = stSize_vipipe.u32Width;
		stCPMHandle.stPipeAttr[i].u32Height = stSize_vipipe.u32Height;
		stCPMHandle.stPipeAttr[i].enPixelFormat = PIXEL_FORMAT_NV_12;
	}

	stCPMHandle.init = SAMPLE_CPM_HANDLE_Init;
	stCPMHandle.exit = SAMPLE_CPM_HANDLE_Exit;
	stCPMHandle.process = SAMPLE_CPM_HANDLE_Process2;
	stCPMHandle.set_param = SAMPLE_CPM_HANDLE_SetParam;
	stCPMHandle.get_param = SAMPLE_CPM_HANDLE_GetParam;
	stCPMHandle.get_result = SAMPLE_CPM_HANDLE_GetResult;
	stCPMHandle.release_result = SAMPLE_CPM_HANDLE_GetResult;
	stCPMHandle.config_cpm_attr = SAMPLE_CPM_HANDLE_ConfigCpmAttr;

	/*start cpm*/
	s32Ret = SAMPLE_COMM_CPM_Start(CPMGrp, &stCpmGrpAttr, &stCPMHandle);
	if (TS_SUCCESS != s32Ret) {
		SAMPLE_PRT("SAMPLE_COMM_CPM_Start failed for %#x!\n", s32Ret);
		goto EXIT_VENC_H265_STOP;
	}

	for (int i = 0; i < camNum; i++) {
		VpssGrp = i;
		s32Ret = SAMPLE_COMM_VPSS_Bind_CPM(VpssGrp, 0, CPMGrp, i);
		if (TS_SUCCESS != s32Ret) {
			SAMPLE_PRT("SAMPLE_COMM_VPSS_Bind_CPM failed for %#x!\n", s32Ret);
			goto EXIT_VENC_H265_STOP;
		}
		SAMPLE_PRT("vpss bind cpm success, [%d,%d, %d,%d,w%d,h%d --->cpm out %d %d]\n",
				VpssGrp, 0, CPMGrp, i, stSize_vipipe.u32Width, stSize_vipipe.u32Height,
				stCpmGrpAttr.stChnAttr[0].u32Width, stCpmGrpAttr.stChnAttr[0].u32Height);
	}

	// start stream venc
	enGopMode = VENC_GOPMODE_NORMALP;

	s32Ret = SAMPLE_COMM_VENC_GetGopAttr(enGopMode, &stGopAttr);
	if (TS_SUCCESS != s32Ret) {
		SAMPLE_PRT("Venc Get GopAttr for %#x!\n", s32Ret);
		goto EXIT_VI_VPSS_UNBIND;
	}

	for (int i = 0; i < u32CpmChnNum; i++) {
		s32Ret = SAMPLE_COMM_VENC_Start(VencChn[i], enPayLoad[i], PIC_3840x2160, sns_mode_set.maxFps, enRcMode,
					u32Profile[i], &stGopAttr);
		
		if (TS_SUCCESS != s32Ret) {
			SAMPLE_PRT("venc[%d] : Venc Start failed for %#x!\n", VencChn[i], s32Ret);
			goto EXIT_VI_VPSS_UNBIND;
		}

		s32Ret = SAMPLE_COMM_CPM_Bind_VENC(CPMGrp, i, VencChn[i]);
		if (TS_SUCCESS != s32Ret) {
			SAMPLE_PRT("SAMPLE_COMM_CPM_Bind_VENC failed for %#x!\n", s32Ret);
			goto EXIT_VENC_H265_STOP;
		}
	}

	/******************************************
	 stream save process
	******************************************/
	SAMPLE_VENC_CONSUME_TYPE type = SAMPLE_VENC_RTSP;
	s32Ret = SAMPLE_COMM_VENC_StartGetStreamV2(VencChn, u32CpmChnNum, type);
	if (TS_SUCCESS != s32Ret) {
		SAMPLE_PRT("Start Venc failed!\n");
		goto EXIT_VENC_H265_STOP;
	}

	s32Ret = pthread_create(&g_sample_cpm_snap_thread_id, NULL, SAMPLE_CPM_SNAP_THREAD, NULL);

	g_sample_cpm_terminal_all = 0;
	TS_S32 check_count = 0;
	do {
		// sample_cpm_param_s cpmParam = {0};
		// TS_MPI_CPM_GetParam(CPMGrp, &cpmParam);
		// cpmParam.color[0] = check_count % 2 ? YUV_BLUE : YUV_RED;
		// cpmParam.color[1] = check_count % 2 ? YUV_RED : YUV_BLUE;
		// TS_MPI_CPM_SetParam(CPMGrp, &cpmParam);

		TS_MPI_CPM_GetResult(CPMGrp, &cpmResult);
		check_count++;
		// SAMPLE_PRT("check[%d] : cpmGrp[%d][%s] result=[%d,%d]\n", check_count, cpmResult.group, cpmResult.name,
		// 	   cpmResult.loop_count[0], cpmResult.loop_count[1]);

		sleep(10);
	} while (!g_sample_cpm_terminal_all);

	/******************************************
	 exit process
	******************************************/
	SAMPLE_COMM_VENC_StopGetStream();
	SAMPLE_PRT("\nStart Exiting\n");

EXIT_VENC_H265_STOP:
	for (int i = 0; i < u32CpmChnNum; i++) {
		SAMPLE_COMM_CPM_UnBind_VENC(CPMGrp, i, VencChn[i]);
		SAMPLE_COMM_VENC_Stop(VencChn[i]);
	}

EXIT_VI_VPSS_UNBIND:
	if (TS_FALSE == bLowDelay) {
		SAMPLE_COMM_VI_UnBind_VPSS(ViPipe, 0, VpssGrp);
	} else {
		SAMPLE_PRT("do NOT need unbind vi and vpss\n");
	}
	for (int i = 0; i < camNum; i++) {
		VpssGrp = i;
		SAMPLE_COMM_VPSS_UnBind_CPM(VpssGrp, 0, CPMGrp, i);
	}
	SAMPLE_COMM_CPM_Stop(CPMGrp);

EXIT_VI_STOP:
	SAMPLE_COMM_VI_StopVi(&stViConfig);

EXIT_VPSS_STOP:
	SAMPLE_COMM_VPSS_Stop(VpssGrp, VpssChnlNum);
	SAMPLE_COMM_SYS_Exit();

	return s32Ret;
}

static void SAMPLE_SOFT_FIT_IMAGE()
{
	struct timeval start_tm, end_tm;
	float all_tm_used = 0.0;
	int count = 10;
	int width = FIT_SRC_WIDTH;
	int height = FIT_SRC_HEIGHT;
	int insize = width * height * 3 / 2;
	char *pSrc = (char *)malloc(insize);
	char *pDst = (char *)malloc(insize*4);

	char *pSrcY = pSrc;
	char *pSrcUV = pSrcY + width * height;
	char *pDstY = pDst;
	char *pDstUV = pDstY + width * height * 4;

	FILE *fpSrc = fopen("yuv420_nv12_3840x2160.bin", "rb");
	if(fpSrc) {
		fread(pSrc, insize, 1, fpSrc);
		fclose(fpSrc);
		for(int idx = 0; idx < count; ++idx) {
			memset(pDst, 0, insize*4);
			gettimeofday(&start_tm, NULL);
			for(int i=0; i<4; ++i) {
				int row = i / 2;
				int col = i % 2;
				// printf("i=%d row=%d col=%d w=%d h=%d\n", i, row, col, width, height);
				// Y分量处理
				for(int j=0; j<height; ++j)
				{
					memcpy(pDstY+(j+row*height)*width*2 + col*width, pSrcY+j*width, width);
				}
				// UV分量处理
				for(int j=0; j<height/2; ++j)
				{
					memcpy(pDstUV+(j+row*height/2)*width*2 + col*width, pSrcUV+j*width, width);
				}
			}
			gettimeofday(&end_tm, NULL);
			float tm_used = 1000000 * (end_tm.tv_sec - start_tm.tv_sec) + end_tm.tv_usec - start_tm.tv_usec;
			all_tm_used += tm_used;
		}
		printf("soft exe case count=%d time=%.2fms once=%.2fms\n", count, all_tm_used / 1000,
				all_tm_used / 1000 / 10.0);
		FILE *pfSave = fopen("yuv420_neon_3840x2160.bin", "wb");
		if(pfSave) {
			fwrite(pDst, insize*4, 1, pfSave);
			fclose(pfSave);
		}
	}
}

static TS_VOID SAMPLE_FIT_IMAGE_Usage(TS_CHAR *sPrgNm)
{
	printf("Usage : %s 1\n", sPrgNm);
    printf("index:\n");
	printf("\t 1) snap four image to fit 2x2 one image\n");
}

/******************************************************************************
 * function    : main()
 * Description : main
 ******************************************************************************/
int main(int argc, char *argv[])
{
	TS_S32 s32Ret = TS_FAILURE;

	SAMPLE_COMM_SYS_ShowVersion(argv[0]);

	if (!strncmp(argv[1], "--help", 6)) {
		SAMPLE_FIT_IMAGE_Usage(argv[0]);
		return TS_SUCCESS;
	}

	signal(SIGINT, SAMPLE_CPM_HandleSig);
	signal(SIGTERM, SAMPLE_CPM_HandleSig);

	int index = atoi(argv[1]);
	if(index == 0) {
		SAMPLE_CPM_Double_Chnl_v2();
	} else if(index == 1) {
		SAMPLE_CPM_Single_Chnl_v2();
	}
	else {
		SAMPLE_SOFT_FIT_IMAGE();
	}

	if (TS_SUCCESS == s32Ret)
		SAMPLE_PRT("program exit normally!\n");
	else
		SAMPLE_PRT("program exit abnormally!\n");

	return s32Ret;
}
