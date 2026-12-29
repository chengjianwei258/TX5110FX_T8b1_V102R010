/*********************************************************************************************
 * Copyright (C) 2021-2025 Tsing Micro Intelligent Tech. Co., Ltd.
 *
 * @File Name: sample_vgs.c
 * @Created Time: 2025.05.12 17:00:00
 * @Author: Tsingmicro
 * @Description:
 * @History: created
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
#include <getopt.h> //getopt_long,optarg...

#include "sample_comm_util.h"
#include "mpi_vb.h"
#include "mpi_sys.h"
#include "mpi_vgs.h"

static TS_VOID SAMPLE_VENC_HandleSig(TS_S32 signo)
{
	SAMPLE_PRT("\n\n\033[0;31mReceive signal %s, exit...!\033[0;39m\n\n", strsignal(signo));
	signal(SIGINT, SIG_IGN);
	signal(SIGTERM, SIG_IGN);
}

static TS_VOID SAMPLE_VGS_Usage(TS_CHAR *sPrgNm)
{
	printf("Usage : %s <index>\n", sPrgNm);
    printf("index:\n");
	printf("\t 0) vgs draw line\n");
    printf("\t 1) vgs cover\n");
	printf("\t 2) vgs osd\n");
}

int main(int argc, char *argv[])
{
    int index = atoi(argv[1]);

    if (!strncmp(argv[1], "--help", 6)) {
		SAMPLE_VGS_Usage(argv[0]);
		return TS_SUCCESS;
	}

    struct timeval start_tm, end_tm;
    TS_CHAR szInFileName[128] = "data/1080p_nv12.raw";
    TS_CHAR szOutFileName[128] = "out/out_file_vgs.yuv";
	TS_S32 s32Ret = 0;
	VGS_HANDLE handle;
	VGS_TASK_ATTR_S task = {0};
    VGS_DRAW_LINE_S addDrawLine = {0};
    VGS_ADD_OSD_S addOsd = {0};
    VGS_ADD_COVER_S addCover = {0};
	TS_U32 u32Width = 1920;
	TS_U32 u32Height = 1080;
	TS_S32 insize = u32Width * u32Height * 3 / 2;
    VIDEO_FRAME_S *pInFrame;
    VIDEO_FRAME_S *pOutFrame;
    VB_CONFIG_S stVbConf;
    TS_S32 blk_size = 100 * 100;

	memset(&stVbConf, 0, sizeof(VB_CONFIG_S));
	stVbConf.u32MaxPoolCnt = 1;
	stVbConf.astCommPool[0].u64BlkSize = blk_size;
	stVbConf.astCommPool[0].u32BlkCnt = 2;

	signal(SIGINT, SAMPLE_VENC_HandleSig);
	signal(SIGTERM, SAMPLE_VENC_HandleSig);

    s32Ret = TS_MPI_VB_SetConfig(&stVbConf);

    s32Ret = TS_MPI_VB_Init();

    s32Ret = TS_MPI_SYS_Init();

    task.stImgIn.enModId = TS_ID_VGS;
    pInFrame = &task.stImgIn.stVFrame;
    pOutFrame = &task.stImgOut.stVFrame;
	s32Ret = TS_MPI_SYS_MmzAlloc(&pInFrame->u64PhyAddr[0], (void **)&pInFrame->u64VirAddr[0],
				     NULL, NULL, insize);
    if (TS_FAILURE == s32Ret) {
		SAMPLE_PRT("[ERROR] src alloc vb failed, val=0x%x\n", s32Ret);
		return s32Ret;
	}

    pOutFrame->u64PhyAddr[0] = pInFrame->u64PhyAddr[0];
    pOutFrame->u64VirAddr[0] = pInFrame->u64VirAddr[0];
    // s32Ret = TS_MPI_SYS_MmzAlloc(&pOutFrame->u64PhyAddr[0], (void **)&pOutFrame->u64VirAddr[0],
	// 			     NULL, NULL, insize);
    // if (TS_FAILURE == s32Ret) {
	// 	SAMPLE_PRT("[ERROR] src alloc vb failed, val=0x%x\n", s32Ret);
	// 	return s32Ret;
	// }
	
    // 填写输入参数
    pInFrame->u32Width = u32Width;
    pInFrame->u32Height = u32Height;
    // pInFrame->u32Stride[0] = pInFrame->u32Width;
    pInFrame->enPixelFormat = PIXEL_FORMAT_NV_12;
    pInFrame->size = insize;
    //加载测试数据
    FILE *pFileRead = fopen(szInFileName, "rb");
    if (!pFileRead)
    {
        SAMPLE_PRT("can't open file %s\n", szInFileName);
        return -1;
    }
    uintptr_t src_addr = (uintptr_t)pInFrame->u64VirAddr[0];
    // uintptr_t dst_addr = (uintptr_t)pOutFrame->u64VirAddr[0];
    fread((char *)src_addr, 1, insize, pFileRead);
    // memset((char *)dst_addr, 0, insize);
    // memcpy((char *)dst_addr, (char *)src_addr, insize);
    fclose(pFileRead);

    // 输出参数
    pOutFrame->u32Width = u32Width;
    pOutFrame->u32Height = u32Height;
    // pOutFrame->u32Stride[0] = pInFrame->u32Width;
    pOutFrame->enPixelFormat = PIXEL_FORMAT_NV_12;
    pOutFrame->size = insize;


    // 参数配置
    /// draw line
    addDrawLine.stStartPoint.s32X = 100;
    addDrawLine.stStartPoint.s32Y = 100;
    addDrawLine.stEndPoint.s32X = 600;
    addDrawLine.stEndPoint.s32Y = 600;
    addDrawLine.u32Color = 0xFF0000;
    addDrawLine.u32Thick = 6;
    /// cover
    addCover.u32Color = 0xFF0000;
    addCover.enCoverType = COVER_RECT;
    addCover.stDstRect.s32X = 100,
    addCover.stDstRect.s32Y = 100;
    addCover.stDstRect.u32Width = 600;
    addCover.stDstRect.u32Height = 600;
    /// osd
    addOsd.enPixelFmt = PIXEL_FORMAT_ARGB_1555;
    addOsd.stRect.s32X = 30;
    addOsd.stRect.s32Y = 30;
    addOsd.stRect.u32Width = 640;
    addOsd.stRect.u32Height = 384;
    addOsd.u32Stride = 640;
    addOsd.bOsdRevert = TS_FALSE;
    s32Ret = TS_MPI_SYS_MmzAlloc(&addOsd.u64PhyAddr, (void **)&addOsd.u64VirtAddr,
				     NULL, NULL, 640*384*2);
    if (TS_FAILURE == s32Ret) {
		SAMPLE_PRT("[ERROR] param alloc osd vb failed, val=0x%x\n", s32Ret);
		return s32Ret;
	}

    pFileRead = fopen("data/w640_h384.rgba1555", "rb");
    if (!pFileRead)
    {
        SAMPLE_PRT("can't open file %s\n", szInFileName);
        return -1;
    }
    uintptr_t osd_addr = (uintptr_t)addOsd.u64VirtAddr;
    fread((char *)osd_addr, 1, 640*384*2, pFileRead);
    // memcpy((char *)dst_addr, (char *)src_addr, insize);
    fclose(pFileRead);

	
    for(int i=0; i<20; ++i) {
        gettimeofday(&start_tm, NULL);
        s32Ret = TS_MPI_VGS_BeginJob(&handle);
        if (TS_FAILURE == s32Ret) {
            SAMPLE_PRT("[ERROR] begin job failed\n");
            return s32Ret;
        }
        
        if (index == 0) {
            s32Ret = TS_MPI_VGS_AddDrawLineTask(handle, &task, &addDrawLine);
        } else if (index == 1) {
            s32Ret = TS_MPI_VGS_AddCoverTask(handle, &task, &addCover);
        } else if (index == 2) {
            s32Ret = TS_MPI_VGS_AddOsdTask(handle, &task, &addOsd);
        } else {
            s32Ret = TS_MPI_VGS_AddCoverTask(handle, &task, &addCover);
        }

        if (TS_FAILURE == s32Ret) {
            SAMPLE_PRT("[ERROR] add osd task failed\n");
            return s32Ret;
        }

        s32Ret = TS_MPI_VGS_EndJob(handle);
        if (TS_FAILURE == s32Ret) {
            SAMPLE_PRT("[ERROR] end job failed\n");
            return s32Ret;
        }
        
        s32Ret = TS_MPI_VGS_CancelJob(handle);
        if (TS_FAILURE == s32Ret) {
            SAMPLE_PRT("[ERROR] cannel job failed\n");
            return s32Ret;
        }
        gettimeofday(&end_tm, NULL);
        
		float tm_used = 1000000 * (end_tm.tv_sec - start_tm.tv_sec) + end_tm.tv_usec - start_tm.tv_usec;
        printf("exe case count=%d time=%.2fms\n", i+1, tm_used/1000);
    }

    pFileRead = fopen(szOutFileName, "wb");
    if (pFileRead) {
        printf("out file w=%d h=%d, size=%d ptr=%p\n", u32Width, u32Height, insize, (char*)(intptr_t)pOutFrame->u64VirAddr[0]);
        fwrite((char*)(intptr_t)pOutFrame->u64VirAddr[0], 1, insize, pFileRead);
        fclose(pFileRead);
    }

     // 释放vb
    TS_MPI_SYS_MmzFree(addOsd.u64PhyAddr, (TS_VOID *)(intptr_t)addOsd.u64PhyAddr);
	TS_MPI_SYS_MmzFree(pInFrame->u64PhyAddr[0], (TS_VOID *)(intptr_t)pInFrame->u64VirAddr[0]);
    // TS_MPI_SYS_MmzFree(pOutFrame->u64PhyAddr[0], (TS_VOID *)(intptr_t)pOutFrame->u64VirAddr[0]);

    TS_MPI_SYS_Exit();
    TS_MPI_VB_Exit();

	s32Ret = TS_SUCCESS;
	if (TS_SUCCESS == s32Ret) {
		printf("program exit normally!\n");
	} else {
		printf("program exit abnormally!\n");
	}

	return s32Ret;
}
