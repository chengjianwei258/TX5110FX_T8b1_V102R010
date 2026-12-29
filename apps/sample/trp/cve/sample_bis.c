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

#include "ts_cve.h"
#include "mpi_cve.h"
#include "mpi_cpm.h"
#include "mpi_vb.h"
#include "soft_line.h"

#define BIS_SRC_WIDTH 1920
#define BIS_SRC_HEIGHT 1080
#define BIS2_SRC_WIDTH 2560
#define BIS2_SRC_HEIGHT 1440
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
	CVE_HANDLE handle;
	VB_POOL poolIdRotate;
	VB_POOL poolIdBis;
	TS_U32 inputCam;
	CVE_HANDLE pCveHandle;
	CVE_TASK_ATTR_S pstCveTask;
	TS_U64 u64PhyAddr[4];
	TS_U64 u64VirAddr[4];
	CVE_IMAGE_S output; 
} sample_cpm_handle_s;

SIZE_S g_cpm_insize;
SIZE_S g_st_outsize;
PIC_SIZE_E g_pic_size;
/******************************************************************************
 * function : show usage
 ******************************************************************************/
void SAMPLE_CPM_Usage(char *sPrgNm)
{
	printf("Usage : %s <index> <stream_flag> <result_flag>\n", sPrgNm);
	printf("index:\n");

	printf("\t 0)face&body detect algo\n"
	       "Example: ./sample_algo 0 f 1\n"
	       "stream_flag:\n"
	       "f means encoded stream only be written to file\n"
	       "f can be replaced with r or b\n"
	       "r means encoded stream only be sent to network with RTSP\n"
	       "b means both will be done\n"
	       "result_flag:\n"
	       "1 means enable algo result save, 0 means disable\n");
}

static TS_S32 g_sample_cpm_terminal_all;
static CVE_BIS_JOINT_MODE_E g_bisMode;
static TS_S8 g_bisCfgFile[128];

/******************************************************************************
 * function : to process abnormal case
 ******************************************************************************/
void SAMPLE_CPM_HandleSig(TS_S32 signo)
{
	signal(SIGINT, SIG_IGN);
	signal(SIGTERM, SIG_IGN);

	g_sample_cpm_terminal_all = 1;
}

TS_S32 SAMPLE_CPM_HANDLE_Init(TS_VOID **pHandle)
{
	sample_cpm_handle_s *pCpmHandle = TS_NULL;
	TS_U32 insize = 0;

	pCpmHandle = (sample_cpm_handle_s *)malloc(sizeof(sample_cpm_handle_s));
	if (!pCpmHandle) {
		SAMPLE_PRT("malloc faild \n");
		return TS_FAILURE;
	}

	if (TS_BIS_TWO_EYE_MODE == g_bisMode) {
		pCpmHandle->inputCam = 2;
	} else if (TS_BIS_FOUR_EYE_MODE == g_bisMode) {
		pCpmHandle->inputCam = 4;
	} else {
		pCpmHandle->inputCam = 2;
	}

	SAMPLE_PRT("malloc success\n");
	sprintf(pCpmHandle->name, "cpm test");
	TS_S32 s32Ret = TS_MPI_TRP_CVE_BeginJob(&pCpmHandle->handle);
	if (TS_FAILURE == s32Ret) {
		SAMPLE_PRT("CVE init failed\n");
		free(pCpmHandle);
		return TS_FAILURE;
	}

	// 
	s32Ret = TS_MPI_TRP_CVE_BeginJob(&pCpmHandle->pCveHandle);
	if (TS_FAILURE == s32Ret) {
		SAMPLE_PRT("CVE amr init failed\n");
		free(pCpmHandle);
		return TS_FAILURE;
	}

	pCpmHandle->pstCveTask.dmaInputNum = 1;
	pCpmHandle->pstCveTask.pstSrc[0].au32Stride = g_cpm_insize.u32Width;
	pCpmHandle->pstCveTask.pstSrc[0].u32Width = g_cpm_insize.u32Width;
	pCpmHandle->pstCveTask.pstSrc[0].u32Height = g_cpm_insize.u32Height;
	pCpmHandle->pstCveTask.pstSrc[0].enType = TS_CVE_IMAGE_TYPE_U8C1;
	pCpmHandle->pstCveTask.dmaOutputNum = 1;
	pCpmHandle->pstCveTask.pstDst[0].au32Stride = g_cpm_insize.u32Height;
	pCpmHandle->pstCveTask.pstDst[0].u32Width = g_cpm_insize.u32Height;
	pCpmHandle->pstCveTask.pstDst[0].u32Height = g_cpm_insize.u32Width;
	pCpmHandle->pstCveTask.pstDst[0].enType = TS_CVE_IMAGE_TYPE_U8C1;
	// 运算模式
	pCpmHandle->pstCveTask.pstCascade.cascadeType = TS_CVE_ROTATE_MODE;
	pCpmHandle->pstCveTask.pstCascade.operatorCtrl.pstRotateCtrl.eFormat = TS_ROTATION_YUV420SP_NV12;
	pCpmHandle->pstCveTask.pstCascade.operatorCtrl.pstRotateCtrl.eDegree = TS_ROTATION_90;
	/// 申请输出的两块 vb 用于给venc
	VB_POOL_CONFIG_S poolConfigRotate;
	poolConfigRotate.u32BlkCnt = 4;
	insize = g_cpm_insize.u32Width * g_cpm_insize.u32Height * 3 / 2;
	poolConfigRotate.u64BlkSize = insize;

	pCpmHandle->poolIdRotate = TS_MPI_VB_CreatePool(&poolConfigRotate);

	printf("+++++++++++++++ poolid=%u\n", pCpmHandle->poolIdRotate);

	s32Ret = TS_MPI_VB_MmapPool(pCpmHandle->poolIdRotate);
	if (TS_FAILURE == s32Ret) {
		SAMPLE_PRT("mmap pool failed\n");
		free(pCpmHandle);
		return TS_FAILURE;
	}
	for (int i=0; i<4; ++i) {
		VB_BLK vbBlock = TS_MPI_VB_GetBlock(pCpmHandle->poolIdRotate, insize, NULL);
		void *virAddrSrc = NULL;

		if (VB_INVALID_HANDLE == vbBlock) {
			SAMPLE_PRT("[ERROR] get cpm bis vb block failed poolIdRotate=%u block=%u size=%u\n",
				pCpmHandle->poolIdRotate, vbBlock, insize);
			return s32Ret;
		}
		pCpmHandle->u64PhyAddr[i] = TS_MPI_VB_Handle2PhysAddr(vbBlock);
		TS_MPI_VB_GetBlockVirAddr(pCpmHandle->poolIdRotate, pCpmHandle->u64PhyAddr[i], &virAddrSrc);
		pCpmHandle->u64VirAddr[i] = (TS_U64)virAddrSrc;
	}

	VB_POOL_CONFIG_S poolConfigBis;
	poolConfigBis.u32BlkCnt = 1;
	
	poolConfigBis.u64BlkSize = g_st_outsize.u32Width*g_st_outsize.u32Height*3/2;

	pCpmHandle->poolIdBis = TS_MPI_VB_CreatePool(&poolConfigBis);

	printf("+++++++++++++++bis poolid=%u\n", pCpmHandle->poolIdBis);

	s32Ret = TS_MPI_VB_MmapPool(pCpmHandle->poolIdBis);
	if (TS_FAILURE == s32Ret) {
		SAMPLE_PRT("mmap pool failed\n");
		free(pCpmHandle);
		return TS_FAILURE;
	}
	VB_BLK vbBlock = TS_MPI_VB_GetBlock(pCpmHandle->poolIdBis, poolConfigBis.u64BlkSize, NULL);
	void *virAddrSrc = NULL;

	if (VB_INVALID_HANDLE == vbBlock) {
		SAMPLE_PRT("[ERROR] get cpm bis vb block failed poolid=%u block=%u size=%llu\n",
				pCpmHandle->poolIdBis, vbBlock, poolConfigBis.u64BlkSize);
		return s32Ret;
	}
	pCpmHandle->output.au64PhyAddr[0] = TS_MPI_VB_Handle2PhysAddr(vbBlock);
	TS_MPI_VB_GetBlockVirAddr(pCpmHandle->poolIdBis, pCpmHandle->output.au64PhyAddr[0], &virAddrSrc);
	pCpmHandle->output.au64VirAddr[0] =  (TS_U64)virAddrSrc;
	
	
	*pHandle = pCpmHandle;

	return TS_SUCCESS;
}

TS_VOID SAMPLE_CPM_HANDLE_Exit(TS_VOID *pHandle)
{
	if (pHandle) {
		sample_cpm_handle_s *pCpmHandle = (sample_cpm_handle_s *)pHandle;
		TS_S32 s32Ret = TS_MPI_TRP_CVE_CancelJob(pCpmHandle->handle);
		if (TS_FAILURE == s32Ret) {
			SAMPLE_PRT("CVE uninit failed\n");
			return;
		}
		s32Ret = TS_MPI_TRP_CVE_CancelJob(pCpmHandle->pCveHandle);
		if (TS_FAILURE == s32Ret) {
			SAMPLE_PRT("CVE uninit failed\n");
			return;
		}
		s32Ret = TS_MPI_VB_MunmapPool(pCpmHandle->poolIdRotate);
		if (TS_FAILURE == s32Ret)
			SAMPLE_PRT("munmap pool failed\n");
		s32Ret = TS_MPI_VB_DestroyPool(pCpmHandle->poolIdRotate);
		if (TS_FAILURE == s32Ret)
			SAMPLE_PRT("destroy pool failed\n");

		s32Ret = TS_MPI_VB_MunmapPool(pCpmHandle->poolIdBis);
		if (TS_FAILURE == s32Ret)
			SAMPLE_PRT("munmap pool failed\n");
		s32Ret = TS_MPI_VB_DestroyPool(pCpmHandle->poolIdBis);
		if (TS_FAILURE == s32Ret)
			SAMPLE_PRT("destroy pool failed\n");
		free(pHandle);
		SAMPLE_PRT("free success\n");
	} else {
		SAMPLE_PRT("double free\n");
	}
	return;
}

TS_S32 SAMPLE_CPM_VI_Init(SAMPLE_VI_CONFIG_S *pstViConfig, TS_BOOL bLowDelay)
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

TS_S32 SAMPLE_CPM_VPSS_Init(VPSS_GRP VpssGrp, PIXEL_FORMAT_E enPixelFormat, SIZE_S *pPipeSize, SIZE_S *pChnlSize,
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
		stVpssChnAttr[i].u32MemCount = 3;
		stVpssChnAttr[i].bVpuLoop = TS_FALSE;
	}

	s32Ret = SAMPLE_COMM_VPSS_Start(VpssGrp, &stVpssGrpAttr, stVpssChnAttr, chnl_num);
	if (s32Ret != TS_SUCCESS) {
		SAMPLE_PRT("start VPSS fail for %#x!\n", s32Ret);
	}
	return s32Ret;
}

TS_S32 SAMPLE_CPM_HANDLE_Process(TS_VOID *pHandle, TS_VOID **in, TS_VOID **out)
{
	static int idx = 0;
	static float all_tm_used = 0.0;
	static float all_bis_tm_used = 0.0;
	struct timeval start_tm, end_tm;
	struct timeval bis_start_tm, bis_end_tm;
	TS_S32 s32Ret = TS_FAILURE;
	sample_cpm_handle_s *pCpmHandle = (sample_cpm_handle_s *)pHandle;

	CHECK_NULL_PTR(in);
	CHECK_NULL_PTR(*in);
	CHECK_NULL_PTR(out);
	CHECK_NULL_PTR(*out);

	CVE_TASK_ATTR_S stTask;
	memset(&stTask, 0, sizeof(CVE_TASK_ATTR_S));
	VIDEO_FRAME_INFO_S *outinfo = (VIDEO_FRAME_INFO_S *)out[0];
	gettimeofday(&start_tm, NULL);
	stTask.dmaInputNum = pCpmHandle->inputCam;
	stTask.dmaOutputNum = 1;
	stTask.pstCascade.cascadeType = TS_CVE_BIS_MODE;
	stTask.pstCascade.operatorCtrl.pstBisCtrl.joint_mode = g_bisMode;
	sprintf((char *)stTask.pstCascade.operatorCtrl.pstBisCtrl.cfgPath, "%s", g_bisCfgFile);
	for (int i = 0; i < pCpmHandle->inputCam; ++i) {
		VIDEO_FRAME_INFO_S *bufinfo = (VIDEO_FRAME_INFO_S *)in[i];
		if (bufinfo) { 
			if (TS_BIS_TWO_EYE_MODE == g_bisMode) {
				stTask.pstSrc[i].enType = TS_CVE_IMAGE_TYPE_U8C1;
				stTask.pstSrc[i].u32Width = bufinfo->stVFrame.u32Width;
				stTask.pstSrc[i].u32Height = bufinfo->stVFrame.u32Height;
				stTask.pstSrc[i].au32Stride = bufinfo->stVFrame.u32Stride[0];
				stTask.pstSrc[i].au64VirAddr[0] = bufinfo->stVFrame.u64VirAddr[0];
				stTask.pstSrc[i].au64PhyAddr[0] = bufinfo->stVFrame.u64PhyAddr[0];
			} else if (TS_BIS_FOUR_EYE_MODE == g_bisMode) {
				if (i==0) {
					pCpmHandle->pstCveTask.pstSrc[0].au64VirAddr[0] = bufinfo->stVFrame.u64VirAddr[0];
					pCpmHandle->pstCveTask.pstSrc[0].au64PhyAddr[0] = bufinfo->stVFrame.u64PhyAddr[0];
					pCpmHandle->pstCveTask.pstDst[0].au64VirAddr[0] = pCpmHandle->u64VirAddr[i];
					pCpmHandle->pstCveTask.pstDst[0].au64PhyAddr[0] = pCpmHandle->u64PhyAddr[i];
					pCpmHandle->pstCveTask.pstCascade.operatorCtrl.pstRotateCtrl.eDegree = TS_ROTATION_90;
					s32Ret = TS_MPI_TRP_CVE_AddTask(pCpmHandle->pCveHandle, &pCpmHandle->pstCveTask);
					if (TS_SUCCESS != s32Ret) {
						SAMPLE_PRT("cve add task error\n");
						return TS_FAILURE;
					}
					CVE_RESULT_S cveResult;
					s32Ret = TS_MPI_TRP_CVE_EndJob(pCpmHandle->pCveHandle, &cveResult);
					if (TS_SUCCESS != s32Ret) {
						SAMPLE_PRT("cve end job error\n");
						return TS_FAILURE;
					}
					stTask.pstSrc[1].enType = TS_CVE_IMAGE_TYPE_U8C1;
					stTask.pstSrc[1].u32Width = pCpmHandle->pstCveTask.pstDst[0].u32Width;
					stTask.pstSrc[1].u32Height = pCpmHandle->pstCveTask.pstDst[0].u32Height;
					stTask.pstSrc[1].au32Stride = pCpmHandle->pstCveTask.pstDst[0].au32Stride;
					stTask.pstSrc[1].au64VirAddr[0] = pCpmHandle->u64VirAddr[i];
					stTask.pstSrc[1].au64PhyAddr[0] = pCpmHandle->u64PhyAddr[i];
				} else if (i==1) {
					pCpmHandle->pstCveTask.pstSrc[0].au64VirAddr[0] = bufinfo->stVFrame.u64VirAddr[0];
					pCpmHandle->pstCveTask.pstSrc[0].au64PhyAddr[0] = bufinfo->stVFrame.u64PhyAddr[0];
					pCpmHandle->pstCveTask.pstDst[0].au64VirAddr[0] = pCpmHandle->u64VirAddr[i];
					pCpmHandle->pstCveTask.pstDst[0].au64PhyAddr[0] = pCpmHandle->u64PhyAddr[i];
					pCpmHandle->pstCveTask.pstCascade.operatorCtrl.pstRotateCtrl.eDegree = TS_ROTATION_270;
					s32Ret = TS_MPI_TRP_CVE_AddTask(pCpmHandle->pCveHandle, &pCpmHandle->pstCveTask);
					if (TS_SUCCESS != s32Ret) {
						SAMPLE_PRT("cve add task error\n");
						return TS_FAILURE;
					}
					CVE_RESULT_S cveResult;
					s32Ret = TS_MPI_TRP_CVE_EndJob(pCpmHandle->pCveHandle, &cveResult);
					if (TS_SUCCESS != s32Ret) {
						SAMPLE_PRT("cve end job error\n");
						return TS_FAILURE;
					}
					stTask.pstSrc[0].enType = TS_CVE_IMAGE_TYPE_U8C1;
					stTask.pstSrc[0].u32Width = pCpmHandle->pstCveTask.pstDst[0].u32Width;
					stTask.pstSrc[0].u32Height = pCpmHandle->pstCveTask.pstDst[0].u32Height;
					stTask.pstSrc[0].au32Stride = pCpmHandle->pstCveTask.pstDst[0].au32Stride;
					stTask.pstSrc[0].au64VirAddr[0] = pCpmHandle->u64VirAddr[i];
					stTask.pstSrc[0].au64PhyAddr[0] = pCpmHandle->u64PhyAddr[i];
				} else if (i == 2) {
					pCpmHandle->pstCveTask.pstSrc[0].au64VirAddr[0] = bufinfo->stVFrame.u64VirAddr[0];
					pCpmHandle->pstCveTask.pstSrc[0].au64PhyAddr[0] = bufinfo->stVFrame.u64PhyAddr[0];
					pCpmHandle->pstCveTask.pstDst[0].au64VirAddr[0] = pCpmHandle->u64VirAddr[i];
					pCpmHandle->pstCveTask.pstDst[0].au64PhyAddr[0] = pCpmHandle->u64PhyAddr[i];
					pCpmHandle->pstCveTask.pstCascade.operatorCtrl.pstRotateCtrl.eDegree = TS_ROTATION_90;
					s32Ret = TS_MPI_TRP_CVE_AddTask(pCpmHandle->pCveHandle, &pCpmHandle->pstCveTask);
					if (TS_SUCCESS != s32Ret) {
						SAMPLE_PRT("cve add task error\n");
						return TS_FAILURE;
					}
					CVE_RESULT_S cveResult;
					s32Ret = TS_MPI_TRP_CVE_EndJob(pCpmHandle->pCveHandle, &cveResult);
					if (TS_SUCCESS != s32Ret) {
						SAMPLE_PRT("cve end job error\n");
						return TS_FAILURE;
					}
					stTask.pstSrc[3].enType = TS_CVE_IMAGE_TYPE_U8C1;
					stTask.pstSrc[3].u32Width = pCpmHandle->pstCveTask.pstDst[0].u32Width;
					stTask.pstSrc[3].u32Height = pCpmHandle->pstCveTask.pstDst[0].u32Height;
					stTask.pstSrc[3].au32Stride = pCpmHandle->pstCveTask.pstDst[0].au32Stride;
					stTask.pstSrc[3].au64VirAddr[0] = pCpmHandle->u64VirAddr[i];
					stTask.pstSrc[3].au64PhyAddr[0] = pCpmHandle->u64PhyAddr[i];
				} else if (i == 3) {
					pCpmHandle->pstCveTask.pstSrc[0].au64VirAddr[0] = bufinfo->stVFrame.u64VirAddr[0];
					pCpmHandle->pstCveTask.pstSrc[0].au64PhyAddr[0] = bufinfo->stVFrame.u64PhyAddr[0];
					pCpmHandle->pstCveTask.pstDst[0].au64VirAddr[0] = pCpmHandle->u64VirAddr[i];
					pCpmHandle->pstCveTask.pstDst[0].au64PhyAddr[0] = pCpmHandle->u64PhyAddr[i];
					pCpmHandle->pstCveTask.pstCascade.operatorCtrl.pstRotateCtrl.eDegree = TS_ROTATION_270;
					s32Ret = TS_MPI_TRP_CVE_AddTask(pCpmHandle->pCveHandle, &pCpmHandle->pstCveTask);
					if (TS_SUCCESS != s32Ret) {
						SAMPLE_PRT("cve add task error\n");
						return TS_FAILURE;
					}
					CVE_RESULT_S cveResult;
					s32Ret = TS_MPI_TRP_CVE_EndJob(pCpmHandle->pCveHandle, &cveResult);
					if (TS_SUCCESS != s32Ret) {
						SAMPLE_PRT("cve end job error\n");
						return TS_FAILURE;
					}
					stTask.pstSrc[2].enType = TS_CVE_IMAGE_TYPE_U8C1;
					stTask.pstSrc[2].u32Width = pCpmHandle->pstCveTask.pstDst[0].u32Width;
					stTask.pstSrc[2].u32Height = pCpmHandle->pstCveTask.pstDst[0].u32Height;
					stTask.pstSrc[2].au32Stride = pCpmHandle->pstCveTask.pstDst[0].au32Stride;
					stTask.pstSrc[2].au64VirAddr[0] = pCpmHandle->u64VirAddr[i];
					stTask.pstSrc[2].au64PhyAddr[0] = pCpmHandle->u64PhyAddr[i];
				}
			}
		}
	}
	
	if (outinfo) {

#if 0
		if (saveIdx == 200) {
			VB_BLK vbBlock1[3] = {0};
			void *virAddrSrc1[3] = {NULL};
			TS_U64 u64PhyAddr1[3] = {0};
			for(int i = 0; i < 3; ++i) {
				vbBlock1[i] = TS_MPI_VB_GetBlock(pCpmHandle->poolIdBis, outSize, NULL);

				if (VB_INVALID_HANDLE == vbBlock1[i]) {
					SAMPLE_PRT("[ERROR] get cpm bis vb block failed poolid=%u block=%u size=%llu\n",
						pCpmHandle->poolIdBis, vbBlock1[i], outSize);
					return s32Ret;
				}
				u64PhyAddr1[i] = TS_MPI_VB_Handle2PhysAddr(vbBlock1[i]);
				TS_MPI_VB_GetBlockVirAddr(pCpmHandle->poolIdBis, u64PhyAddr1[i], &virAddrSrc1[i]);
				char cSaveName[100] = {0};
				sprintf(cSaveName, "block_%d.yuv", i);
				FILE *pfSaveFile = fopen(cSaveName, "wb");
				if (pfSaveFile) {
					printf("save file name %s\n", cSaveName);
					fwrite((char *)virAddrSrc1[i], outSize, 1, pfSaveFile);
					fclose(pfSaveFile);
				}
			}

			for(int i = 0; i < 3; ++i) {
				TS_MPI_VB_ReleaseBlock(vbBlock1[i]);
			}
		}
#endif
		
		stTask.pstDst[0].enType = TS_CVE_IMAGE_TYPE_U8C1;

		stTask.pstDst[0].u32Width =g_st_outsize.u32Width ;
		stTask.pstDst[0].u32Height = g_st_outsize.u32Height;
		
		stTask.pstDst[0].au32Stride = stTask.pstDst[0].u32Width;
		stTask.pstDst[0].au64VirAddr[0] = pCpmHandle->output.au64VirAddr[0];
		stTask.pstDst[0].au64PhyAddr[0] = pCpmHandle->output.au64PhyAddr[0];
		
		
		CVE_RESULT_S result;
		gettimeofday(&bis_start_tm, NULL);
		s32Ret = TS_MPI_TRP_CVE_AddTask(pCpmHandle->handle, &stTask);
		s32Ret = TS_MPI_TRP_CVE_EndJob(pCpmHandle->handle, &result);
		gettimeofday(&bis_end_tm, NULL);
		float bis_tm_used = 1000000 * (bis_end_tm.tv_sec - bis_start_tm.tv_sec) + bis_end_tm.tv_usec - bis_start_tm.tv_usec;
		all_bis_tm_used += bis_tm_used;
		outinfo->stVFrame.u32Width = result.image[0].u32Width;
		outinfo->stVFrame.u32Height = result.image[0].u32Height;
		outinfo->stVFrame.u32Stride[0] = result.image[0].au32Stride;
		outinfo->stVFrame.u64VirAddr[0] = stTask.pstDst[0].au64VirAddr[0];
		outinfo->stVFrame.u64PhyAddr[0] = stTask.pstDst[0].au64PhyAddr[0];
		
		outinfo->stVFrame.enPixelFormat = PIXEL_FORMAT_NV_12;
		outinfo->stVFrame.size = outinfo->stVFrame.u32Width * outinfo->stVFrame.u32Height * 3 / 2;
		outinfo->u32PoolId = pCpmHandle->poolIdBis;
		outinfo->stVFrame.fd = 0;	// 这个赋值很重要，框架中并没有对video_frame的初始化，所以这个地方要赋值为0，让vpu底层自己获取对应的fd

		outinfo->enModId = TS_ID_CPM;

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
	}
	return TS_SUCCESS;
}

TS_S32 SAMPLE_CPM_HANDLE_SetParam(TS_VOID *pHandle, TS_VOID *pParam)
{
	sample_cpm_handle_s *pCpmHandle = (sample_cpm_handle_s *)pHandle;

	memcpy(&pCpmHandle->param, pParam, sizeof(sample_cpm_param_s));

	SAMPLE_PRT("cpm set param \n");
	return TS_SUCCESS;
}

TS_S32 SAMPLE_CPM_HANDLE_GetParam(TS_VOID *pHandle, TS_VOID *pParam)
{
	sample_cpm_handle_s *pCpmHandle = (sample_cpm_handle_s *)pHandle;

	memcpy(pParam, &pCpmHandle->param, sizeof(sample_cpm_param_s));

	SAMPLE_PRT("cpm get param \n");
	return TS_SUCCESS;
}

TS_S32 SAMPLE_CPM_HANDLE_GetResult(TS_VOID *pHandle, TS_VOID *pResult)
{
	sample_cpm_handle_s *pCpmHandle = (sample_cpm_handle_s *)pHandle;

	pCpmHandle->result.group = pCpmHandle->group;
	strcpy(pCpmHandle->result.name, pCpmHandle->name);

	memcpy(pResult, &pCpmHandle->result, sizeof(sample_cpm_result_s));

	SAMPLE_PRT("cpm get result \n");

	return TS_SUCCESS;
}

TS_S32 SAMPLE_CPM_HANDLE_ConfigCpmAttr(TS_VOID *pHandle, CPM_GRP_ATTR_S *pCpmAttr)
{
	sample_cpm_handle_s *pCpmHandle = (sample_cpm_handle_s *)pHandle;

	pCpmHandle->group = pCpmAttr->u32GrpId;

	SAMPLE_PRT("cpm config\n");

	return TS_SUCCESS;
}

TS_S32 SAMPLE_CPM_Double_Chnl_v2()
{
	TS_BOOL bLowDelay = TS_TRUE;
	TS_S32 s32Ret;
	// BAYER_GRBG BAYER_RGGB
	MODE_SETTING_S sns_mode_set = { 2, TS_TRUE, PIC_2560x1440, 8, 25, WDR_MODE_NONE, DATA_BITWIDTH_8, E_BAYER_GRBG };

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
	

	VENC_CHN VencChn[2] = { 0, 1 };
	TS_U32 u32Profile[2] = { 0, 0 };
	PAYLOAD_TYPE_E enPayLoad[2] = { PT_H265, PT_H265 };
	VENC_GOP_MODE_E enGopMode;
	VENC_GOP_ATTR_S stGopAttr;
	SAMPLE_RC_E enRcMode = SAMPLE_RC_CBR;

	if (TS_BIS_TWO_EYE_MODE == g_bisMode) {
		camNum = 2;
		sns_mode_set.enSize = PIC_2560x1440;
		sns_mode_set.maxFps = 25;
		g_pic_size = PIC_5088x1440;
		
	} else if (TS_BIS_FOUR_EYE_MODE == g_bisMode) {
		camNum = 4;
		sns_mode_set.enSize = PIC_1080P;
		sns_mode_set.maxFps = 20;
		g_pic_size = PIC_4320x1920;
	} else {
		camNum = 2;
		sns_mode_set.enSize = PIC_2560x1440;
		sns_mode_set.maxFps = 25;
		g_pic_size = PIC_5088x1440;
	}

	// if(TS_SUCCESS != SAMPLE_COMM_SYS_SelectMode(&sns_mode_set)){
	// 	SAMPLE_PRT("sample select mode faild\n");
	// 	return TS_FAILURE;
	// }
	SAMPLE_COMM_SYS_GetPicSize(sns_mode_set.enSize, &stSize_vipipe);
	SAMPLE_COMM_SYS_GetPicSize(g_pic_size, &g_st_outsize);
	g_cpm_insize.u32Width = stSize_vipipe.u32Width;
	g_cpm_insize.u32Height = stSize_vipipe.u32Height;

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
	stCpmGrpAttr.stChnAttr[0].u32Width = g_st_outsize.u32Width;
	stCpmGrpAttr.stChnAttr[0].u32Height = g_st_outsize.u32Height;
	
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
		// PIC_3840x1080 sns_mode_set.enSize
		s32Ret = SAMPLE_COMM_VENC_Start(VencChn[i], enPayLoad[i], g_pic_size, sns_mode_set.maxFps, enRcMode,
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
	sample_cpm_result_s cpmResult;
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
		SAMPLE_PRT("check[%d] : cpmGrp[%d][%s] result=[%d,%d]\n", check_count, cpmResult.group, cpmResult.name,
			   cpmResult.loop_count[0], cpmResult.loop_count[1]);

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
		for(int i = 0; i <	camNum; i ++){
			SAMPLE_COMM_VI_UnBind_VPSS(i, 0, i);
		}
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

static TS_U32 SAMPLE_BIS_TWO()
{
	TS_S32 s32Ret = TS_FAILURE;
	CVE_RESULT_S cveResult;
	CVE_TASK_ATTR_S pstTask;
	memset(&pstTask, 0, sizeof(CVE_TASK_ATTR_S));
	TS_S32 src_w = BIS_SRC_WIDTH;
	TS_S32 src_h = BIS_SRC_HEIGHT;
	TS_S32 dst_w = BIS_SRC_WIDTH * 2;
	TS_S32 dst_h = BIS_SRC_HEIGHT;
	CVE_HANDLE pBisHandle;
	s32Ret = TS_MPI_TRP_CVE_BeginJob(&pBisHandle);
	if (TS_SUCCESS != s32Ret) {
		SAMPLE_PRT("CVE pBisHandle BeginJob failed!\n");
		return TS_FAILURE;
	}
	// 输入
	pstTask.dmaInputNum = 2;
	pstTask.pstSrc[0].au32Stride = src_w;
	pstTask.pstSrc[0].u32Width = src_w;
	pstTask.pstSrc[0].u32Height = src_h;
	pstTask.pstSrc[0].enType = TS_CVE_IMAGE_TYPE_U8C1;

	pstTask.pstSrc[1].au32Stride = src_w;
	pstTask.pstSrc[1].u32Width = src_w;
	pstTask.pstSrc[1].u32Height = src_h;
	pstTask.pstSrc[1].enType = TS_CVE_IMAGE_TYPE_U8C1;

	// 输出
	pstTask.dmaOutputNum = 1;
	pstTask.pstDst[0].au32Stride = dst_w;
	pstTask.pstDst[0].u32Width = dst_w;
	pstTask.pstDst[0].u32Height = dst_h;
	pstTask.pstDst[0].enType = TS_CVE_IMAGE_TYPE_U8C1;
	// 运算模式
	pstTask.pstCascade.cascadeType = TS_CVE_BIS_MODE;
	// 运算参数 TS_BIS_TWO_EYE_MODE TS_BIS_THREE_EYE_MODE TS_BIS_FOUR_EYE_MODE
	pstTask.pstCascade.operatorCtrl.pstBisCtrl.joint_mode = TS_BIS_TWO_EYE_MODE;
	// 申请VB资源
	TS_S32 insize = src_w * src_h * 3 / 2;
	TS_S32 outsize = dst_w * dst_h * 3 / 2;
	s32Ret = TS_MPI_SYS_MmzAlloc(&pstTask.pstSrc[0].au64PhyAddr[0], (void **)&pstTask.pstSrc[0].au64VirAddr[0],
				     NULL, NULL, insize);
	s32Ret = TS_MPI_SYS_MmzAlloc(&pstTask.pstSrc[1].au64PhyAddr[0], (void **)&pstTask.pstSrc[1].au64VirAddr[0],
				     NULL, NULL, insize);
	s32Ret = TS_MPI_SYS_MmzAlloc(&pstTask.pstDst[0].au64PhyAddr[0], (void **)&pstTask.pstDst[0].au64VirAddr[0],
				     NULL, NULL, outsize);
	// 测试数据赋值
	TS_S8 *pSrcData1 = (TS_S8 *)pstTask.pstSrc[0].au64VirAddr[0];
	memset(pSrcData1, 0, insize);
	// FILE* pfInput1 = fopen("data/two_0_nv12.yuv", "rb");
	FILE *pfInput1 = fopen("data/left.yuv", "rb");
	if (pfInput1) {
		fread(pSrcData1, 1, insize, pfInput1);
		fclose(pfInput1);
	}
	TS_S8 *pSrcData2 = (TS_S8 *)pstTask.pstSrc[1].au64VirAddr[0];
	memset(pSrcData2, 0, insize);
	// FILE* pfInput2 = fopen("data/two_1_nv12.yuv", "rb");
	FILE *pfInput2 = fopen("data/right.yuv", "rb");
	if (pfInput2) {
		fread(pSrcData2, 1, insize, pfInput2);
		fclose(pfInput2);
	}
	for (int i = 0; i < 200; ++i) {
		// 调用流程
		s32Ret = TS_MPI_TRP_CVE_AddTask(pBisHandle, &pstTask);
		s32Ret = TS_MPI_TRP_CVE_EndJob(pBisHandle, &cveResult);
	}

	sleep(2);
	// 验证结果
	TS_U32 num = cveResult.num;
	SAMPLE_PRT("debug, output num %d\n", num);
	const TS_S8 *pData = (const TS_S8 *)pstTask.pstDst[0].au64VirAddr[0];
	char cname[100] = { 0 };
	sprintf(cname, "rst_bistwo_%d_%d.bin", cveResult.image[0].u32Width, cveResult.image[0].u32Height);
	outsize = cveResult.image[0].u32Width * cveResult.image[0].u32Height * 3 / 2;
	FILE *pfOutput = fopen(cname, "wb");
	if (pfOutput) {
		fwrite(pData, 1, outsize, pfOutput);
		fclose(pfOutput);
	}

	// 释放资源
	TS_MPI_SYS_MmzFree(pstTask.pstSrc[0].au64PhyAddr[0], (void *)pstTask.pstSrc[0].au64VirAddr[0]);
	TS_MPI_SYS_MmzFree(pstTask.pstSrc[1].au64PhyAddr[0], (void *)pstTask.pstSrc[1].au64VirAddr[0]);
	TS_MPI_SYS_MmzFree(pstTask.pstDst[0].au64PhyAddr[0], (void *)pstTask.pstDst[0].au64VirAddr[0]);

	s32Ret = TS_MPI_TRP_CVE_CancelJob(pBisHandle);
	return TS_SUCCESS;
}

static TS_U32 SAMPLE_BIS_THREE()
{
	TS_S32 s32Ret = TS_FAILURE;
	CVE_RESULT_S cveResult;
	CVE_TASK_ATTR_S pstTask;
	memset(&pstTask, 0, sizeof(CVE_TASK_ATTR_S));
	TS_S32 src_w = BIS_SRC_WIDTH;
	TS_S32 src_h = BIS_SRC_HEIGHT;
	TS_S32 dst_w = BIS_SRC_WIDTH * 3;
	TS_S32 dst_h = BIS_SRC_HEIGHT;

	CVE_HANDLE pBisHandle;
	s32Ret = TS_MPI_TRP_CVE_BeginJob(&pBisHandle);
	if (TS_SUCCESS != s32Ret) {
		SAMPLE_PRT("CVE pBisHandle BeginJob failed!\n");
		return TS_FAILURE;
	}

	// 输入
	pstTask.dmaInputNum = 3;
	pstTask.pstSrc[0].au32Stride = src_w;
	pstTask.pstSrc[0].u32Width = src_w;
	pstTask.pstSrc[0].u32Height = src_h;
	pstTask.pstSrc[0].enType = TS_CVE_IMAGE_TYPE_U8C1;

	pstTask.pstSrc[1].au32Stride = src_w;
	pstTask.pstSrc[1].u32Width = src_w;
	pstTask.pstSrc[1].u32Height = src_h;
	pstTask.pstSrc[1].enType = TS_CVE_IMAGE_TYPE_U8C1;

	pstTask.pstSrc[2].au32Stride = src_w;
	pstTask.pstSrc[2].u32Width = src_w;
	pstTask.pstSrc[2].u32Height = src_h;
	pstTask.pstSrc[2].enType = TS_CVE_IMAGE_TYPE_U8C1;

	// 输出
	pstTask.dmaOutputNum = 1;
	pstTask.pstDst[0].au32Stride = dst_w;
	pstTask.pstDst[0].u32Width = dst_w;
	pstTask.pstDst[0].u32Height = dst_h;
	pstTask.pstDst[0].enType = TS_CVE_IMAGE_TYPE_U8C1;
	// 运算模式
	pstTask.pstCascade.cascadeType = TS_CVE_BIS_MODE;
	// 运算参数 TS_BIS_TWO_EYE_MODE TS_BIS_THREE_EYE_MODE TS_BIS_FOUR_EYE_MODE
	pstTask.pstCascade.operatorCtrl.pstBisCtrl.joint_mode = TS_BIS_THREE_EYE_MODE;
	// 申请VB资源
	TS_S32 insize = src_w * src_h * 3 / 2;
	TS_S32 outsize = dst_w * dst_h * 3 / 2;
	s32Ret = TS_MPI_SYS_MmzAlloc(&pstTask.pstSrc[0].au64PhyAddr[0], (void **)&pstTask.pstSrc[0].au64VirAddr[0],
				     NULL, NULL, insize);

	s32Ret = TS_MPI_SYS_MmzAlloc(&pstTask.pstSrc[1].au64PhyAddr[0], (void **)&pstTask.pstSrc[1].au64VirAddr[0],
				     NULL, NULL, insize);

	s32Ret = TS_MPI_SYS_MmzAlloc(&pstTask.pstSrc[2].au64PhyAddr[0], (void **)&pstTask.pstSrc[2].au64VirAddr[0],
				     NULL, NULL, insize);

	s32Ret = TS_MPI_SYS_MmzAlloc(&pstTask.pstDst[0].au64PhyAddr[0], (void **)&pstTask.pstDst[0].au64VirAddr[0],
				     NULL, NULL, outsize);

	// 测试数据赋值
	TS_S8 *pSrcData1 = (TS_S8 *)pstTask.pstSrc[0].au64VirAddr[0];
	memset(pSrcData1, 0, insize);
	FILE *pfInput1 = fopen("data/three_0_nv12.yuv", "rb");
	if (pfInput1) {
		fread(pSrcData1, 1, insize, pfInput1);
		fclose(pfInput1);
	}
	TS_S8 *pSrcData2 = (TS_S8 *)pstTask.pstSrc[1].au64VirAddr[0];
	memset(pSrcData2, 0, insize);
	FILE *pfInput2 = fopen("data/three_1_nv12.yuv", "rb");
	if (pfInput2) {
		fread(pSrcData2, 1, insize, pfInput2);
		fclose(pfInput2);
	}
	TS_S8 *pSrcData3 = (TS_S8 *)pstTask.pstSrc[2].au64VirAddr[0];
	memset(pSrcData3, 0, insize);
	FILE *pfInput3 = fopen("data/three_2_nv12.yuv", "rb");
	if (pfInput3) {
		fread(pSrcData3, 1, insize, pfInput3);
		fclose(pfInput3);
	}
	for (int i = 0; i < 20; ++i) {
		// 调用流程
		s32Ret = TS_MPI_TRP_CVE_AddTask(pBisHandle, &pstTask);
		s32Ret = TS_MPI_TRP_CVE_EndJob(pBisHandle, &cveResult);
	}
	// 验证结果
	TS_U32 num = cveResult.num;
	SAMPLE_PRT("debug, output num %d\n", num);
	char cname[100] = { 0 };
	sprintf(cname, "rst_bisThree_%d_%d.bin", cveResult.image[0].u32Width, cveResult.image[0].u32Height);
	outsize = cveResult.image[0].u32Width * cveResult.image[0].u32Height * 3 / 2;
	const TS_S8 *pData = (const TS_S8 *)pstTask.pstDst[0].au64VirAddr[0];
	FILE *pfOutput = fopen(cname, "wb");
	if (pfOutput) {
		fwrite(pData, 1, outsize, pfOutput);
		fclose(pfOutput);
	}

	s32Ret = TS_MPI_TRP_CVE_CancelJob(pBisHandle);

	// 释放资源
	TS_MPI_SYS_MmzFree(pstTask.pstSrc[0].au64PhyAddr[0], (void *)pstTask.pstSrc[0].au64VirAddr[0]);
	TS_MPI_SYS_MmzFree(pstTask.pstSrc[1].au64PhyAddr[0], (void *)pstTask.pstSrc[1].au64VirAddr[0]);
	TS_MPI_SYS_MmzFree(pstTask.pstSrc[2].au64PhyAddr[0], (void *)pstTask.pstSrc[2].au64VirAddr[0]);
	TS_MPI_SYS_MmzFree(pstTask.pstDst[0].au64PhyAddr[0], (void *)pstTask.pstDst[0].au64VirAddr[0]);
	return TS_SUCCESS;
}

static TS_U32 SAMPLE_BIS_FOUR()
{
	TS_S32 s32Ret = TS_FAILURE;
	CVE_RESULT_S cveResult;
	CVE_TASK_ATTR_S pstTask;
	memset(&pstTask, 0, sizeof(CVE_TASK_ATTR_S));
	TS_S32 src_w = BIS_SRC_WIDTH;
	TS_S32 src_h = BIS_SRC_HEIGHT;
	TS_S32 dst_w = 4320;
	TS_S32 dst_h = BIS_SRC_HEIGHT;

	CVE_HANDLE pBisHandle;
	s32Ret = TS_MPI_TRP_CVE_BeginJob(&pBisHandle);
	if (TS_SUCCESS != s32Ret) {
		SAMPLE_PRT("CVE pBisHandle BeginJob failed!\n");
		return TS_FAILURE;
	}

	// 输入
	pstTask.dmaInputNum = 4;
	pstTask.pstSrc[0].au32Stride = src_w;
	pstTask.pstSrc[0].u32Width = src_w;
	pstTask.pstSrc[0].u32Height = src_h;
	pstTask.pstSrc[0].enType = TS_CVE_IMAGE_TYPE_U8C1;

	pstTask.pstSrc[1].au32Stride = src_w;
	pstTask.pstSrc[1].u32Width = src_w;
	pstTask.pstSrc[1].u32Height = src_h;
	pstTask.pstSrc[1].enType = TS_CVE_IMAGE_TYPE_U8C1;

	pstTask.pstSrc[2].au32Stride = src_w;
	pstTask.pstSrc[2].u32Width = src_w;
	pstTask.pstSrc[2].u32Height = src_h;
	pstTask.pstSrc[2].enType = TS_CVE_IMAGE_TYPE_U8C1;

	pstTask.pstSrc[3].au32Stride = src_w;
	pstTask.pstSrc[3].u32Width = src_w;
	pstTask.pstSrc[3].u32Height = src_h;
	pstTask.pstSrc[3].enType = TS_CVE_IMAGE_TYPE_U8C1;

	// 输出
	pstTask.dmaOutputNum = 1;
	pstTask.pstDst[0].au32Stride = dst_w;
	pstTask.pstDst[0].u32Width = dst_w;
	pstTask.pstDst[0].u32Height = dst_h;
	pstTask.pstDst[0].enType = TS_CVE_IMAGE_TYPE_U8C1;
	// 运算模式
	pstTask.pstCascade.cascadeType = TS_CVE_BIS_MODE;
	// 运算参数 TS_BIS_TWO_EYE_MODE TS_BIS_THREE_EYE_MODE TS_BIS_FOUR_EYE_MODE
	pstTask.pstCascade.operatorCtrl.pstBisCtrl.joint_mode = TS_BIS_FOUR_EYE_MODE;
	// 申请VB资源
	TS_S32 insize = src_w * src_h * 3 / 2;
	TS_S32 outsize = dst_w * dst_h * 3 / 2;
	s32Ret = TS_MPI_SYS_MmzAlloc(&pstTask.pstSrc[0].au64PhyAddr[0], (void **)&pstTask.pstSrc[0].au64VirAddr[0],
				     NULL, NULL, insize);

	s32Ret = TS_MPI_SYS_MmzAlloc(&pstTask.pstSrc[1].au64PhyAddr[0], (void **)&pstTask.pstSrc[1].au64VirAddr[0],
				     NULL, NULL, insize);

	s32Ret = TS_MPI_SYS_MmzAlloc(&pstTask.pstSrc[2].au64PhyAddr[0], (void **)&pstTask.pstSrc[2].au64VirAddr[0],
				     NULL, NULL, insize);

	s32Ret = TS_MPI_SYS_MmzAlloc(&pstTask.pstSrc[3].au64PhyAddr[0], (void **)&pstTask.pstSrc[3].au64VirAddr[0],
				     NULL, NULL, insize);

	s32Ret = TS_MPI_SYS_MmzAlloc(&pstTask.pstDst[0].au64PhyAddr[0], (void **)&pstTask.pstDst[0].au64VirAddr[0],
				     NULL, NULL, outsize);

	// 测试数据赋值
	TS_S8 *pSrcData1 = (TS_S8 *)pstTask.pstSrc[0].au64VirAddr[0];
	memset(pSrcData1, 0, insize);
	FILE *pfInput1 = fopen("data/four_0_nv12.yuv", "rb");
	if (pfInput1) {
		fread(pSrcData1, 1, insize, pfInput1);
		fclose(pfInput1);
	}
	TS_S8 *pSrcData2 = (TS_S8 *)pstTask.pstSrc[1].au64VirAddr[0];
	memset(pSrcData2, 0, insize);
	FILE *pfInput2 = fopen("data/four_1_nv12.yuv", "rb");
	if (pfInput2) {
		fread(pSrcData2, 1, insize, pfInput2);
		fclose(pfInput2);
	}
	TS_S8 *pSrcData3 = (TS_S8 *)pstTask.pstSrc[2].au64VirAddr[0];
	memset(pSrcData3, 0, insize);
	FILE *pfInput3 = fopen("data/four_2_nv12.yuv", "rb");
	if (pfInput3) {
		fread(pSrcData3, 1, insize, pfInput3);
		fclose(pfInput3);
	}
	TS_S8 *pSrcData4 = (TS_S8 *)pstTask.pstSrc[3].au64VirAddr[0];
	memset(pSrcData4, 0, insize);
	FILE *pfInput4 = fopen("data/four_3_nv12.yuv", "rb");
	if (pfInput4) {
		fread(pSrcData4, 1, insize, pfInput4);
		fclose(pfInput4);
	}
	for (int i = 0; i < 18; ++i) {
		// 调用流程
		s32Ret = TS_MPI_TRP_CVE_AddTask(pBisHandle, &pstTask);
		s32Ret = TS_MPI_TRP_CVE_EndJob(pBisHandle, &cveResult);
	}

	// 验证结果
	TS_U32 num = cveResult.num;
	SAMPLE_PRT("debug, output num %d\n", num);
	char cname[100] = { 0 };
	sprintf(cname, "rst_bisFour_%d_%d.bin", cveResult.image[0].u32Width, cveResult.image[0].u32Height);
	outsize = cveResult.image[0].u32Width * cveResult.image[0].u32Height * 3 / 2;
	const TS_S8 *pData = (const TS_S8 *)pstTask.pstDst[0].au64VirAddr[0];
	FILE *pfOutput = fopen(cname, "wb");
	if (pfOutput) {
		fwrite(pData, 1, outsize, pfOutput);
		fclose(pfOutput);
	}

	s32Ret = TS_MPI_TRP_CVE_CancelJob(pBisHandle);

	// 释放资源
	TS_MPI_SYS_MmzFree(pstTask.pstSrc[0].au64PhyAddr[0], (void *)pstTask.pstSrc[0].au64VirAddr[0]);
	TS_MPI_SYS_MmzFree(pstTask.pstSrc[1].au64PhyAddr[0], (void *)pstTask.pstSrc[1].au64VirAddr[0]);
	TS_MPI_SYS_MmzFree(pstTask.pstSrc[2].au64PhyAddr[0], (void *)pstTask.pstSrc[2].au64VirAddr[0]);
	TS_MPI_SYS_MmzFree(pstTask.pstSrc[3].au64PhyAddr[0], (void *)pstTask.pstSrc[3].au64VirAddr[0]);
	TS_MPI_SYS_MmzFree(pstTask.pstDst[0].au64PhyAddr[0], (void *)pstTask.pstDst[0].au64VirAddr[0]);
	return TS_SUCCESS;
}

TS_S32 SAMPLE_SYS_Init()
{
	TS_S32 s32Ret = TS_FAILURE;

	TS_MPI_SYS_Exit();
	TS_MPI_VB_Exit();

	VB_CONFIG_S stVbConf;
	memset(&stVbConf, 0, sizeof(VB_CONFIG_S));
	stVbConf.u32MaxPoolCnt = 1;
	TS_S32 blk_size = 100 * 100;
	stVbConf.astCommPool[0].u64BlkSize = blk_size;
	stVbConf.astCommPool[0].u32BlkCnt = 2;

	s32Ret = TS_MPI_VB_SetConfig(&stVbConf);

	if (TS_SUCCESS != s32Ret) {
		SAMPLE_PRT("TS_MPI_VB_SetConf failed!\n");
		return TS_FAILURE;
	}

	s32Ret = TS_MPI_VB_Init();

	if (TS_SUCCESS != s32Ret) {
		SAMPLE_PRT("TS_MPI_VB_Init failed!\n");
		return TS_FAILURE;
	}

	s32Ret = TS_MPI_SYS_Init();
	if (TS_SUCCESS != s32Ret) {
		SAMPLE_PRT("TS_MPI_SYS_Init failed!\n");
		TS_MPI_VB_Exit();
		return TS_FAILURE;
	}

	return s32Ret;
}

/******************************************************************************
* function : vb exit & MPI system exit
******************************************************************************/
TS_VOID SAMPLE_SYS_Exit()
{
	TS_MPI_SYS_Exit();
	TS_MPI_VB_Exit();
}

TS_VOID SAMPLE_BIS_Usage(char *sPrgNm)
{
	printf("Usage: %s <index> <config file>\n", sPrgNm);
	printf("index:\n");
	printf("\t 2) online two eyed stitching\n");
	printf("\t 4) online four eyed stitching\n");
	printf("\t 22) two eyed stitching by file\n");
	printf("\t 22) threee eyed stitching by file\n");
	printf("\t 44) four eyed stitching by file\n\n");

	printf("Example: %s 2 lut2.txt\n", sPrgNm);
	printf("\t 2 two eyed stitching\n");
	printf("\t lut2.txt is the config file for two eyed stitching\n");
}

/******************************************************************************
 * function    : main()
 * Description : main
 ******************************************************************************/
int main(int argc, char *argv[])
{
	TS_S32 s32Ret = TS_FAILURE;
	
	if (!strncmp(argv[1], "--help", 6)) {
		SAMPLE_BIS_Usage(argv[0]);
		return -1;
	}

	if (argc != 3)
	{
		SAMPLE_BIS_Usage(argv[0]);
		return -1;
	}
	
	sprintf((char *)g_bisCfgFile, "%s", argv[2]);

	SAMPLE_COMM_SYS_ShowVersion(argv[0]);

	signal(SIGINT, SAMPLE_CPM_HandleSig);
	signal(SIGTERM, SAMPLE_CPM_HandleSig);
	int index = atoi(argv[1]);
	if (index == 22) {
		SAMPLE_SYS_Init();
		SAMPLE_BIS_TWO();
		SAMPLE_SYS_Exit();
	} else if (index == 33) {
		SAMPLE_SYS_Init();
		SAMPLE_BIS_THREE();
		SAMPLE_SYS_Exit();
	} else if (index == 44) {
		SAMPLE_SYS_Init();
		SAMPLE_BIS_FOUR();
		SAMPLE_SYS_Exit();
	} else if (index == 2 || index == 4) {
		if (index == 2)
			g_bisMode = TS_BIS_TWO_EYE_MODE;
		else
			g_bisMode = TS_BIS_FOUR_EYE_MODE;
		SAMPLE_CPM_Double_Chnl_v2();
	} else {
		printf("[Error]: Invalid index.\n");
		SAMPLE_BIS_Usage(argv[0]);
		return -1;
	}

	if (TS_SUCCESS == s32Ret)
		SAMPLE_PRT("program exit normally!\n");
	else
		SAMPLE_PRT("program exit abnormally!\n");

	return s32Ret;
}
