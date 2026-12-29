
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <errno.h>
#include <sys/time.h>
#include <getopt.h>//getopt_long,optarg...
#include <sys/prctl.h>
#include <semaphore.h>

#include "sample_comm_base.h"
#include "sample_comm_util.h"
#include "sample_comm_sys.h"
#include "sample_comm_vi.h"
#include "sample_comm_isp.h"
#include "sample_comm_vpss.h"
#include "sample_comm_venc.h"

#include "sample_comm_cpm.h"
#include "soft_line.h"
#include "ts_alg_log.h"
#include "ts_alg_info.h"
#include "ts_common.h"
#include "ts_comm_video.h"
#include "ts_comm_vpss.h"
#include "ts_alg_motiondetmvd.h"

    #define ONE_MMS_LEN       (48)  
    #define MMS_MVD_X_OFFSET  (8)
    #define MMS_MVD_Y_OFFSET  (4)
    #define TS_MVD_LCU_W      (16)
    #define TS_MVD_LCU_H      (16)

//#define TEST_MVD_PROFILE

#define  FILE_LEN    100
static char yuv_file[FILE_LEN] = {0};
static char *mvd_file = "mvd.bin";

typedef	struct {
	ALG_MOTION_MVD_INIT_S	 stMotionMvdInit;
    ALG_MOTION_MVD_INPUT_S   stMotionMvdInput;
    ALG_MOTION_MVD_PARAM_S   stMotionMvdParams;
    ALG_MOTION_MVD_RESULT_S  stMdResult;
    VIDEO_FRAME_INFO_S       inMvdFrame;

    TS_VOID                  *pHandle;
    TS_U8                    is_init; 
    TS_U8                    is_save;
    pthread_t				 stAlgProcPid;
	TS_U8			         status; //0: idle, 1:busy
	pthread_mutex_t          stAlgProcLock;
    TS_BOOL                  bAlgProcRunFlag;
} st_mvd_cpm_param_s;

static st_mvd_cpm_param_s  g_cpm_param;
static int g_st_mvd_terminal_all = 0;


    typedef struct
    {
        ts_u8  mode;           /* refIdx 2b, chromaIntraMode 2b, mbMode 4b */
        ts_u8  nonZeroCnt;
        ts_u16 bitCount;
        ts_s8  mvY[4];
        ts_s16 mvX[4];
        ts_u8  intra4x4[8];    /* 4 bits per block */
        ts_u16 intraSad;
        ts_u16 interSad;
        ts_u8  inputMad_div128;
        ts_u8  yMean;
        ts_u8  cbMean;
        ts_u8  crMean;
        ts_u8  boostQp;       /* H264 macroblock autoboost qp */
        ts_u8  dummy0;        /* Dummy (not used) place holder */
        ts_u16 varRecon[3];   /* Mb variance after reconstruction but before DB-filter */
        ts_u8  dummy1[2];     /* Dummy (not used) place holder */
        ts_u16 varInput[3];   /* Mb variance before encoding loop */
    } st_encMbInfo_s;


static TS_VOID SAMPLE_MVD_Usage(char *argv[])
{
	printf("Usage: st_mvd [mvd_pic_size] [move_thres] [min_num] [iou_thres] [area_thres]\n");
    printf("              mvd_pic_size: 0:360p, 1:720p, 2:1080p, 3:1440p, default: 360p\n");
	printf("Commands:\n");
	printf(" st_mvd: default mvd_pic_size=360p, move_thres=10, min_num=10, iou_thres=0.02, area_thres=0.001 \n");
	printf(" st_mvd mvd_pic_size move_thres min_num iou_thres(float) area_thres(float) \n\n\n");
    return;
}

static TS_U8 SAMPLE_MVD_GetSaveData(TS_U8 *pIsSave)
{
	FILE *file = fopen("./input_save", "r");
	if (!file) 
        return 0;

    char save_char;
	size_t ret = fread(&save_char, 1 ,1, file);
	if (ret != 1) {
		printf("error, SAMPLE_MVD_GetSaveData\n");
		fclose(file);
		return 0;
	}
	printf("SAMPLE_MVD_GetSaveData %c\n", save_char);
	fclose(file);
	system("rm -f ./input_save");

    switch(save_char) {
        case 'T':
            *pIsSave = 1;
            break;
        case 'F':
            *pIsSave = 0;
            break;
        default:
            printf("savedata not T or F\n");
            break;
    }
	return 1;
}


static TS_VOID SAMPLE_MVD_SetAlgParams(int argc, char *argv[], TS_U32 *pMvdW, TS_U32 *pMvdH, PIC_SIZE_E *pMvdPic)
{
    st_mvd_cpm_param_s *pCpmParam = &g_cpm_param;
    memset(pCpmParam, 0, sizeof(st_mvd_cpm_param_s));

    if (argc > 5) {
        switch (atoi(argv[1])) {
            case 0:
                *pMvdW = 640;
                *pMvdH = 360;
                *pMvdPic = PIC_360P;
                break;
            case 1:
                *pMvdW = 1280;
                *pMvdH = 720;
                *pMvdPic = PIC_720P;
                break;
            case 2:
                *pMvdW = 1920;
                *pMvdH = 1080;
                *pMvdPic = PIC_1080P;
                break;
            case 3:
                *pMvdW = 2560;
                *pMvdH = 1440;
                *pMvdPic = PIC_2560x1440;
                break;
            default:
                *pMvdW = 640;
                *pMvdH = 360;
                *pMvdPic = PIC_360P;
                break;
        }
        pCpmParam->stMotionMvdInit.u32ImgW = *pMvdW;
        pCpmParam->stMotionMvdInit.u32ImgH = *pMvdH;
 
        pCpmParam->stMotionMvdInit.u32LcuW = TS_MVD_LCU_W;
        pCpmParam->stMotionMvdInit.u32LcuH = TS_MVD_LCU_H;

        pCpmParam->stMotionMvdParams.u32MoveThres = atoi(argv[2]);
        pCpmParam->stMotionMvdParams.u32MinNum = atoi(argv[3]);
        pCpmParam->stMotionMvdParams.f32IouThres = atof(argv[4]);
        pCpmParam->stMotionMvdParams.f32AreaThres = atof(argv[5]);
    }
    else {
        pCpmParam->stMotionMvdInit.u32ImgW = 640;
        pCpmParam->stMotionMvdInit.u32ImgH = 360;
        pCpmParam->stMotionMvdInit.u32LcuW = TS_MVD_LCU_W;
        pCpmParam->stMotionMvdInit.u32LcuH = TS_MVD_LCU_H;

        pCpmParam->stMotionMvdParams.u32MoveThres = 10;
        pCpmParam->stMotionMvdParams.u32MinNum = 10;
        pCpmParam->stMotionMvdParams.f32IouThres = 0.02f;
        pCpmParam->stMotionMvdParams.f32AreaThres = 0.001f;

        *pMvdW = 640;
        *pMvdH = 360;
        *pMvdPic = PIC_360P;
    }

    //h.264
    pCpmParam->stMotionMvdInit.u32LcuRows = (pCpmParam->stMotionMvdInit.u32ImgH + 15) / pCpmParam->stMotionMvdInit.u32LcuH;
    pCpmParam->stMotionMvdInit.u32LcuCols =  (pCpmParam->stMotionMvdInit.u32ImgW + 15) / pCpmParam->stMotionMvdInit.u32LcuW;

    SAMPLE_PRT("Get mvd_resolution [src_w, src_h, lcu_row, lcu_col] = [%d, %d, %d, %d] \n", 
        pCpmParam->stMotionMvdInit.u32ImgW,
        pCpmParam->stMotionMvdInit.u32ImgH,
        pCpmParam->stMotionMvdInit.u32LcuRows,
        pCpmParam->stMotionMvdInit.u32LcuCols);

    SAMPLE_PRT("Get mvd_params [move_thres, min_num, iou_thres, area_thres] = [%d, %d, %f, %f] \n", 
        pCpmParam->stMotionMvdParams.u32MoveThres,
        pCpmParam->stMotionMvdParams.u32MinNum,
        pCpmParam->stMotionMvdParams.f32IouThres,
        pCpmParam->stMotionMvdParams.f32AreaThres);

}

static void SAMPLE_MVD_HandleSig(TS_S32 signo)
{
    signal(SIGINT, SIG_IGN);
    signal(SIGTERM, SIG_IGN);

    if (SIGINT == signo || SIGTERM == signo)
    {
		g_st_mvd_terminal_all = 1;
		printf("\033[0;31mprogram termination abnormally!\033[0;39m\n");
    }
	
}

static TS_VOID SAMPLE_MVD_WAIT_Q_EXIT()
{
	while( !g_st_mvd_terminal_all){
		usleep(100);
	}
}

static void *mvd_thread_proc(void *p)
{
    prctl(PR_SET_NAME, __FUNCTION__, 0, 0, 0);

    st_mvd_cpm_param_s *pCpmParam = (st_mvd_cpm_param_s *)p;
	TS_S32 s32Ret;
    #ifdef TEST_MVD_PROFILE
    static int proc_cnt = 0;
    #endif

    while (1) {
		if (TS_FALSE == pCpmParam->bAlgProcRunFlag) {
			if (1 == pCpmParam->status) {
				VIDEO_FRAME_INFO_S *inMvdFrame = &(pCpmParam->inMvdFrame);
				VB_BLK tmp_vb_blk = TS_MPI_VB_PhysAddr2Handle(inMvdFrame->stVFrame.u64PhyAddr[0]);
				s32Ret = TS_MPI_VB_ReleaseBlock(tmp_vb_blk);
				if(s32Ret != 0) {
						SAMPLE_PRT("TS_MPI_VB_ReleaseBlock error\n");
				}
			}
			break;
		}

		if (0 == pCpmParam->status) {
			usleep(10000);
			continue;
		}

        //SAMPLE_PRT("%s:%d\n", __FUNCTION__, __LINE__);

        //printf("%s:%d\n", __FUNCTION__, __LINE__);

        VIDEO_FRAME_INFO_S *inMvdFrame = &(pCpmParam->inMvdFrame);
        s32Ret = TS_MPI_VENC_SendFrame(1, inMvdFrame, -1);
        if (s32Ret != TS_SUCCESS) {
            SAMPLE_PRT("TS_MPI_VENC_SendFrame Failed, s32Ret:%d\n", s32Ret);
            return TS_FALSE;
        }
        //printf("%s:%d\n", __FUNCTION__, __LINE__);

        VB_BLK tmp_vb_blk = TS_MPI_VB_PhysAddr2Handle(inMvdFrame->stVFrame.u64PhyAddr[0]);
        s32Ret = TS_MPI_VB_ReleaseBlock(tmp_vb_blk);
        if(s32Ret != 0) {
                SAMPLE_PRT("TS_MPI_VB_ReleaseBlock error\n");
        }
        
        VENC_MMS_INFO_S stMmsInfo;
        memset(&stMmsInfo, 0, sizeof(VENC_MMS_INFO_S));
       
        s32Ret = TS_MPI_VENC_GetMms(1, &stMmsInfo);
        if (s32Ret != TS_SUCCESS) {
            SAMPLE_PRT("TS_MPI_VENC_GetMms Failed, result:%d\n", s32Ret);
            return TS_FALSE;
        }
        //printf("%s:%d\n", __FUNCTION__, __LINE__);
     
        if (1 == pCpmParam->is_save) {
            sprintf(yuv_file, "w%d_h%d.yuv", pCpmParam->stMotionMvdInit.u32ImgW, pCpmParam->stMotionMvdInit.u32ImgH);
            FILE *pYuvF = fopen(yuv_file, "ab");
            if (TS_NULL != pYuvF ) {
                fwrite((void*)(uintptr_t)inMvdFrame->stVFrame.u64VirAddr[0], pCpmParam->stMotionMvdInit.u32ImgW*3/2,
                        pCpmParam->stMotionMvdInit.u32ImgH, pYuvF);
                fclose(pYuvF);  
            }
        }
         
        // SAMPLE_PRT("[src_w, src_h, lcu_num] = [%d, %d, %d] \n", 
        //     pCpmParam->stMotionMvdInit.u32ImgW, 
        //     pCpmParam->stMotionMvdInit.u32ImgH, pCpmParam->stMotionMvdInput.u32Len);

        //printf("\n\n @@@@@@@ mms_len = %d, lcu_num = %d \n", stMmsInfo.len, pCpmParam->stMotionMvdInput.u32Len);
        if (stMmsInfo.len >= (ONE_MMS_LEN*pCpmParam->stMotionMvdInput.u32Len)) {
        //if (0) {
            #ifdef TEST_MVD_PROFILE
                TS_FLOAT time0 = TS_ALG_GetTimeMS();
            #endif

            int i, j;
            st_encMbInfo_s *pMms = NULL;
            TS_U8 *pData = (TS_U8 *)stMmsInfo.buf;
            for (i = 0, j = 0; i < stMmsInfo.len; i +=ONE_MMS_LEN, pData +=ONE_MMS_LEN, j++ ) {
                pMms = (st_encMbInfo_s *)pData;
                    pCpmParam->stMotionMvdInput.s16Point[j].s16x = (pMms->mvX[0]) >> 2;
                    pCpmParam->stMotionMvdInput.s16Point[j].s16y = (pMms->mvY[0]);
            }
       
            
            if (1 == pCpmParam->is_save) {
                FILE *pBinF = fopen(mvd_file, "ab");
                if (TS_NULL != pBinF) {
                    fwrite(pCpmParam->stMotionMvdInput.s16Point, 1, 4*pCpmParam->stMotionMvdInput.u32Len, pBinF);
                    fclose(pBinF);
                }

                // printf("mvd info[x y, x y,...]\n");
                // for (j = 0; j < pCpmParam->stMotionMvdInput.u32Len; ++j) {
                //     printf("%d %d, ", pCpmParam->stMotionMvdInput.s16Point[j].s16x, pCpmParam->stMotionMvdInput.s16Point[j].s16y);
                // }
                // printf("\n\n");
            }

            ALG_MOTION_MVD_RESULT_S stMdResult;
            s32Ret = TS_ALG_MotionDetMvd_Process(pCpmParam->pHandle, &(pCpmParam->stMotionMvdInput), &stMdResult);
            if (0 != s32Ret) {
                SAMPLE_PRT("TS_ALG_MotionDetMvd_Process error\n");
            }

            pthread_mutex_lock(&(pCpmParam->stAlgProcLock));
            memcpy(&(pCpmParam->stMdResult), &stMdResult, sizeof(ALG_MOTION_MVD_RESULT_S));
            pthread_mutex_unlock(&(pCpmParam->stAlgProcLock));

            #ifdef TEST_MVD_PROFILE
                TS_FLOAT time1 = TS_ALG_GetTimeMS();
                proc_cnt++;
                SAMPLE_PRT("TS_ALG_MotionDetMvd_Process time(ms): %f , objnum = %d\n", time1 - time0, stMdResult.u32ObjNum);
                
                // for (int i = 0; i < stMdResult.u32ObjNum; ++i) {
                //     int left =  stMdResult.stBox[i].u32Xmin ;
                //     int top = stMdResult.stBox[i].u32Ymin;
                //     int right = stMdResult.stBox[i].u32Xmax;
                //     int bottom = stMdResult.stBox[i].u32Ymax;
                //     printf("[l t r b]= [%d %d %d %d]\n", left, top, right, bottom );
                // }
            #endif 
        }

        pCpmParam->status = 0;
    }

    SAMPLE_PRT("%s:%d\n", __FUNCTION__, __LINE__);

    return NULL;

}

static TS_S32 ST_MVD_CPM_HANDLE_Init(TS_VOID **pHandle)
{
    st_mvd_cpm_param_s *pCpmParam = &g_cpm_param;

    int rows = pCpmParam->stMotionMvdInit.u32LcuRows;
    int cols = pCpmParam->stMotionMvdInit.u32LcuCols;
    int lcu_num = rows*cols;

    pCpmParam->stMotionMvdInput.s16Point = (ALG_MVD_POINT_S *) malloc(lcu_num*sizeof(ALG_MVD_POINT_S));
    pCpmParam->stMotionMvdInput.u32Len = lcu_num;

    SAMPLE_PRT("MVD [src_w, src_h, lcu_num] = [%d, %d, %d] \n", 
        pCpmParam->stMotionMvdInit.u32ImgW, 
        pCpmParam->stMotionMvdInit.u32ImgH, lcu_num);


    SAMPLE_PRT("MotionDetMvd version:%s\n", TS_ALG_MotionDetMvd_GetVersion());
	TS_S32 s32Ret = TS_ALG_MotionDetMvd_Init(&(pCpmParam->pHandle), &(pCpmParam->stMotionMvdInit));
	if(0 != s32Ret) {
		ALG_LOGE("TS_ALG_MotionDetMvd_Init error\n");
		return -1;
	}

    SAMPLE_PRT("TS_ALG_MotionDetMvd_Init success\n");

    ALG_MOTION_MVD_PARAM_S stMvdParams;
	s32Ret = TS_ALG_MotionDetMvd_GetParam(pCpmParam->pHandle, &stMvdParams);
	if(0 != s32Ret) {
		ALG_LOGE("TS_ALG_MotionDetMvd_GetParam error\n");
		return -1;
	}

	ALG_LOGI("default [move_thres, min_num, iou_thres, area_thres] = [%d, %d, %f, %f]\n", 
				stMvdParams.u32MoveThres, stMvdParams.u32MinNum, stMvdParams.f32IouThres, 
				stMvdParams.f32AreaThres);

    memcpy(&stMvdParams, &(pCpmParam->stMotionMvdParams), sizeof(ALG_MOTION_MVD_PARAM_S));
	s32Ret = TS_ALG_MotionDetMvd_SetParam(pCpmParam->pHandle, &stMvdParams);
	if(0 != s32Ret) {
		ALG_LOGE("TS_ALG_MotionDetMvd_SetParam error\n");
		return -1;
	}

	s32Ret = TS_ALG_MotionDetMvd_GetParam(pCpmParam->pHandle, &stMvdParams);
	if(0 != s32Ret) {
		ALG_LOGE("TS_ALG_MotionDetMvd_GetParam 2 error\n");
		return -1;
	}

    ALG_LOGI("new [move_thres, min_num, iou_thres, area_thres] = [%d, %d, %f, %f]\n", 
		stMvdParams.u32MoveThres, stMvdParams.u32MinNum, stMvdParams.f32IouThres, 
		stMvdParams.f32AreaThres);

    pthread_mutex_init(&(pCpmParam->stAlgProcLock), NULL);

	pthread_attr_t attr = { 0 };
	struct sched_param param = { 0 };

	s32Ret = pthread_attr_init(&attr);
	if (s32Ret < 0) {
		SAMPLE_PRT("pthread_attr_init err %d\n", s32Ret);
	}
	s32Ret = pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
	if (s32Ret < 0) {
		SAMPLE_PRT("pthread_attr_setinheritsched err %d\n", s32Ret);
	}

    pCpmParam->bAlgProcRunFlag = TS_TRUE;
	s32Ret = pthread_attr_setschedpolicy(&attr, SCHED_OTHER); // child thd should not inherit parent thd policy in cpm handle.init
	if (s32Ret < 0) {
		SAMPLE_PRT("pthread_attr_setschedpolicy err %d\n", s32Ret);
	}

	param.sched_priority = 0;
	s32Ret = pthread_attr_setschedparam(&attr, &param);
	if (s32Ret < 0) {
		SAMPLE_PRT("pthread_attr_setschedparam err %d\n", s32Ret);
	}

    pthread_create(&(pCpmParam->stAlgProcPid), &attr, mvd_thread_proc, pCpmParam);

	s32Ret = pthread_attr_destroy(&attr);
	if (s32Ret < 0) {
		SAMPLE_PRT("pthread_attr_destroy err %d\n", s32Ret);
	}
   
    pCpmParam->is_init = 1;
    SAMPLE_PRT("cpm handle init \n");
    *pHandle = (TS_VOID *)pCpmParam;
    return TS_SUCCESS;
}

static TS_VOID ST_MVD_CPM_HANDLE_Exit(TS_VOID *pHandle)
{
    st_mvd_cpm_param_s *pCpmParam = &g_cpm_param;
    pCpmParam->bAlgProcRunFlag = TS_FALSE;
    if (pCpmParam->stAlgProcPid > 0)
    {
        pthread_join(pCpmParam->stAlgProcPid, 0);
        pCpmParam->stAlgProcPid = 0;
    }

    if (TS_NULL != pCpmParam->stMotionMvdInput.s16Point) {
        free(pCpmParam->stMotionMvdInput.s16Point);
    }

    if (pCpmParam->is_init > 0)
    {
        TS_ALG_MotionDetMvd_Exit(pCpmParam->pHandle);	
        pCpmParam->is_init = 0;
    }
    SAMPLE_PRT("cpm handle exit \n");
    return;
}

static TS_S32 ST_MVD_CPM_HANDLE_Process(TS_VOID *pHandle, TS_VOID **in, TS_VOID **out)
{
	CHECK_NULL_PTR(in);
    CHECK_NULL_PTR(*in);
    CHECK_NULL_PTR(out);
    CHECK_NULL_PTR(*out);
    
    st_mvd_cpm_param_s *pCpmParam = &g_cpm_param;
    #ifdef TEST_MVD_PROFILE
    static int cnt = 0;
    #endif

    TS_ALG_SetLogLevel(ALG_LOG_ERROR);

    SAMPLE_MVD_GetSaveData(&(pCpmParam->is_save));

    if ( 1 == pCpmParam->is_init) {

        // pthread_mutex_lock(&(pCpmParam->stAlgProcLock));
        if (!pCpmParam->status)
        // pthread_mutex_unlock(&(pCpmParam->stAlgProcLock));
        {
            memcpy(&(pCpmParam->inMvdFrame), (VIDEO_FRAME_INFO_S*)in[1], sizeof(VIDEO_FRAME_INFO_S));
            //pCpmParam->inMvdFrame = (VIDEO_FRAME_INFO_S *)in[1];
            TS_MPI_VB_DupBlock_UID(pCpmParam->inMvdFrame.u32PoolId, pCpmParam->inMvdFrame.stVFrame.u64PhyAddr[0], VB_UID_USER);

            pCpmParam->status = 1;
            //printf("mvd post sem\n\n");
        }
        
        //osd mvd result
        #ifdef TEST_MVD_PROFILE
            TS_FLOAT time0 = TS_ALG_GetTimeMS();
        #endif
        int Color = YUV_BLUE;
        RECT stRect;
        
        VIDEO_FRAME_INFO_S *inPipeFrameVenc = in[0];
        int srcW = inPipeFrameVenc->stVFrame.u32Width;
        int srcH = inPipeFrameVenc->stVFrame.u32Height;

        unsigned char *YuvBuf = (unsigned char *)(TS_UL)(inPipeFrameVenc->stVFrame.u64VirAddr[0]);

        ALG_MOTION_MVD_RESULT_S stMdResult;
        pthread_mutex_lock(&(pCpmParam->stAlgProcLock));
        memcpy(&stMdResult, &(pCpmParam->stMdResult), sizeof(ALG_MOTION_MVD_RESULT_S));
        pthread_mutex_unlock(&(pCpmParam->stAlgProcLock));
        for (int i = 0; i < stMdResult.u32ObjNum; ++i) {
            stRect.left =  stMdResult.stBox[i].u32Xmin  * srcW / pCpmParam->stMotionMvdInit.u32ImgW;
            stRect.top = stMdResult.stBox[i].u32Ymin *  srcH / pCpmParam->stMotionMvdInit.u32ImgH;
            stRect.right = stMdResult.stBox[i].u32Xmax * srcW / pCpmParam->stMotionMvdInit.u32ImgW;
            stRect.bottom = stMdResult.stBox[i].u32Ymax * srcH / pCpmParam->stMotionMvdInit.u32ImgH;
            YUV_Draw_Rect(YuvBuf, srcW, srcH, 12, &stRect, Color, 5);
        }

        TS_MPI_SYS_MflushCache(inPipeFrameVenc->stVFrame.u64PhyAddr[0],
                    (TS_VOID *)(uintptr_t)(inPipeFrameVenc->stVFrame.u64VirAddr[0]),
                    srcW * srcH * 3 / 2);
        #ifdef TEST_MVD_PROFILE
            TS_FLOAT time1 = TS_ALG_GetTimeMS();
            cnt++;
            if (cnt % 100 == 0) {
                SAMPLE_PRT(" osd time(ms): %f, [srcW, srcH] = [%d, %d], u32ObjNum=%d \n", time1 - time0, srcW, srcH, stMdResult.u32ObjNum);
            }
        #endif
    }
  
	memcpy(out[0], in[0], sizeof(VIDEO_FRAME_INFO_S));
    VIDEO_FRAME_INFO_S *bufinfo = (VIDEO_FRAME_INFO_S *)in[0];
    if(bufinfo)
		TS_MPI_VB_DupBlock_UID(bufinfo->u32PoolId, bufinfo->stVFrame.u64PhyAddr[0], VB_UID_CPM);
    return TS_SUCCESS;
}

static TS_S32 ST_MVD_CPM_HANDLE_SetParam(TS_VOID *pHandle, TS_VOID *pParam)
{
    printf("cpm handle setparam \n");
    return TS_SUCCESS;
}

static TS_S32  ST_MVD_CPM_HANDLE_GetParam(TS_VOID *pHandle, TS_VOID *pParam)
{
    printf("cpm hanle getparam \n");
    return TS_SUCCESS;
}

static TS_S32  ST_MVD_CPM_HANDLE_GetResult(TS_VOID *pHandle, TS_VOID *pResult)
{
    printf("cpm hanle getresult \n");
    return TS_SUCCESS;
}

static TS_S32  ST_MVD_CPM_HANDLE_ReleaseResult(TS_VOID *pHandle, TS_VOID *pResult)
{
    printf("cpm hanle releaseresult \n");
    return TS_SUCCESS;
}



static TS_S32 SAMPLE_MVD_Algs(TS_U32 u32MvdW, TS_U32 u32MvdH, PIC_SIZE_E eMvdPic, PIC_SIZE_E eSrcPic)
{
    TS_S32             s32Ret = TS_SUCCESS;
    TS_S32             i;

    VI_PIPE            ViPipe         = 0;
    SAMPLE_VI_CONFIG_S stViConfig = {0};

    SIZE_S             stSize;
    VB_CONFIG_S        stVbConf;

    DYNAMIC_RANGE_E    enDynamicRange = DYNAMIC_RANGE_SDR8;
    VIDEO_FORMAT_E     enVideoFormat  = VIDEO_FORMAT_LINEAR;
    COMPRESS_MODE_E    enCompressMode = COMPRESS_MODE_NONE;
    VI_VPSS_MODE_E     enMastPipeMode = VI_OFFLINE_VPSS_ONLINE;

	VPSS_GRP		VpssGrp = 0;
    VPSS_GRP_ATTR_S    stVpssGrpAttr;
    VPSS_CHN           VpssChn        = 0;
    VPSS_CHN_ATTR_S    astVpssChnAttr[VPSS_MAX_PHY_CHN_NUM] = {0};

    CPM_GRP         CPMGrp = 0;
    TS_S32          u32CpmPipeNUm = 2;//1, 2;
    TS_S32          s32ChnNum     = 2;
	CPM_GRP_ATTR_S stCpmGrpAttr = {0};
	CPM_Handle_S stCPMHandle = {0};
    TS_S32     s32FrameRate = 15;

    VENC_CHN        VencChn[2]    = {0,1};
    PAYLOAD_TYPE_E  enPayLoad[2]  = {PT_H264, PT_H264};

    VENC_GOP_MODE_E enGopMode;
    VENC_GOP_ATTR_S stGopAttr;

    /*get picture size*/
    s32Ret = SAMPLE_COMM_SYS_GetPicSize(eSrcPic, &stSize);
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
		pstPipeInfo->height		= stSize.u32Height;
		pstPipeInfo->frameRate	= s32FrameRate;
		pstPipeInfo->enWdrMode	= TS_FALSE;
		pstPipeInfo->bIspByFly	= TS_FALSE;
		pstPipeInfo->bDynFpsSync= TS_FALSE;

		pstPipeInfo->enMastPipeMode = VI_ONLINE_VPSS_ONLINE;
		pstPipeInfo->enPixFmt	= PIXEL_FORMAT_RGB_888;

		pstChnInfo->ViChn[0]	= 0;
		pstChnInfo->width[0]	= stSize.u32Width;
		pstChnInfo->height[0]	= stSize.u32Height;
		pstChnInfo->validChnlNum = 1;
		pstChnInfo->enPixFormat = PIXEL_FORMAT_NV_12;
	}

    SAMPLE_PRT("#######stSize.u32Width=%d, stSize.u32Height=%d\n", stSize.u32Width, stSize.u32Height);

    /*config vb*/
    memset(&stVbConf, 0, sizeof(VB_CONFIG_S));
    stVbConf.u32MaxPoolCnt              = 1;
    stVbConf.astCommPool[0].u64BlkSize  = 1024;
    stVbConf.astCommPool[0].u32BlkCnt   = 1;

    s32Ret = SAMPLE_COMM_SYS_Init(&stVbConf);
    if (TS_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("system init failed with %d!\n", s32Ret);
        return s32Ret;
    }
    SAMPLE_PRT("#######SAMPLE_COMM_SYS_Init OK\n");

    s32Ret = SAMPLE_COMM_VI_SetParam(&stViConfig);
    if (TS_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("SAMPLE_COMM_VI_SetParam failed with %d!\n", s32Ret);
        return s32Ret;
    }

    /*start vi*/
    s32Ret = SAMPLE_COMM_VI_StartVi(&stViConfig);
    if (TS_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("start vi failed.s32Ret:0x%x !\n", s32Ret);
        goto EXIT;
    }
    SAMPLE_PRT("#######SAMPLE_COMM_VI_StartVi OK\n");

    /*config vpss*/
    memset(&stVpssGrpAttr, 0, sizeof(VPSS_GRP_ATTR_S));
	stVpssGrpAttr.enGrpMode = VPSS_GRP_MODE_STREAM;
    stVpssGrpAttr.stFrameRate.s32SrcFrameRate    = -1;
    stVpssGrpAttr.stFrameRate.s32DstFrameRate    = -1;
    stVpssGrpAttr.enDynamicRange                 = DYNAMIC_RANGE_SDR8;
    if(enMastPipeMode == VI_OFFLINE_VPSS_OFFLINE || enMastPipeMode == VI_ONLINE_VPSS_OFFLINE)
    {
        stVpssGrpAttr.enPixelFormat                  = PIXEL_FORMAT_NV_12;//enPixFormat;
    }
    else
    {
        stVpssGrpAttr.enPixelFormat                  = PIXEL_FORMAT_RGB_888;//enPixFormat;
    }
    stVpssGrpAttr.u32MaxW                               = stSize.u32Width;
    stVpssGrpAttr.u32MaxH                               = stSize.u32Height;
	VpssChn = 0;
    astVpssChnAttr[VpssChn].u32MaxW                     = stSize.u32Width;
    astVpssChnAttr[VpssChn].u32MaxH                     = stSize.u32Height;
    astVpssChnAttr[VpssChn].u32Width                    = stSize.u32Width;
    astVpssChnAttr[VpssChn].u32Height                   = stSize.u32Height;
    astVpssChnAttr[VpssChn].enChnMode                   = VPSS_CHN_MODE_USER;
    astVpssChnAttr[VpssChn].enCompressMode              = enCompressMode;
    astVpssChnAttr[VpssChn].enDynamicRange              = enDynamicRange;
    astVpssChnAttr[VpssChn].enVideoFormat               = enVideoFormat;
    astVpssChnAttr[VpssChn].enPixelFormat               = PIXEL_FORMAT_NV_12;//PIXEL_FORMAT_NV_12;//enPixFormat;
    astVpssChnAttr[VpssChn].stFrameRate.s32SrcFrameRate = -1;
    astVpssChnAttr[VpssChn].stFrameRate.s32DstFrameRate = -1;
    astVpssChnAttr[VpssChn].u32Depth                    = 5;
    astVpssChnAttr[VpssChn].bMirror                     = TS_FALSE;
    astVpssChnAttr[VpssChn].bFlip                       = TS_FALSE;
    astVpssChnAttr[VpssChn].stAspectRatio.enMode        = ASPECT_RATIO_NONE;
    astVpssChnAttr[VpssChn].u32MemCount        = 2;
	astVpssChnAttr[VpssChn].bVpuLoop						   = TS_FALSE;

    /*start vpss*/
    VpssChn = 1;
    astVpssChnAttr[VpssChn].u32MaxW                     = u32MvdW;
    astVpssChnAttr[VpssChn].u32MaxH                     = u32MvdH;
    astVpssChnAttr[VpssChn].u32Width                    = u32MvdW;
    astVpssChnAttr[VpssChn].u32Height                   = u32MvdH;
    astVpssChnAttr[VpssChn].enChnMode                   = VPSS_CHN_MODE_USER;
    astVpssChnAttr[VpssChn].enCompressMode              = enCompressMode;
    astVpssChnAttr[VpssChn].enDynamicRange              = enDynamicRange;
    astVpssChnAttr[VpssChn].enVideoFormat               = enVideoFormat;
    astVpssChnAttr[VpssChn].enPixelFormat               = PIXEL_FORMAT_NV_12;//PIXEL_FORMAT_NV_12;//enPixFormat;
    astVpssChnAttr[VpssChn].stFrameRate.s32SrcFrameRate = -1;
    astVpssChnAttr[VpssChn].stFrameRate.s32DstFrameRate = -1;
    astVpssChnAttr[VpssChn].u32Depth                    = 5;
    astVpssChnAttr[VpssChn].bMirror                     = TS_FALSE;
    astVpssChnAttr[VpssChn].bFlip                       = TS_FALSE;
    astVpssChnAttr[VpssChn].stAspectRatio.enMode        = ASPECT_RATIO_NONE;
    astVpssChnAttr[VpssChn].u32MemCount        = 2;
	astVpssChnAttr[VpssChn].bVpuLoop						   = TS_FALSE;
    /*start vpss*/

    s32Ret = SAMPLE_COMM_VPSS_Start(VpssGrp, &stVpssGrpAttr, astVpssChnAttr, 2);
    if (TS_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("start vpss group failed. s32Ret: 0x%x !\n", s32Ret);
        goto EXIT1;
    }
    SAMPLE_PRT("/n/n ####### SAMPLE_COMM_VPSS_Start OK\n");

	if (TS_SUCCESS != TS_MPI_VPSS_Start_Camera()) {
		SAMPLE_PRT("TS_MPI_VPSS_Start_Camera fail !\n");
	}
    SAMPLE_PRT("/n/n #######TS_MPI_VPSS_Start_Camera OK\n");

    /*bind*/
    if(enMastPipeMode == VI_OFFLINE_VPSS_OFFLINE || enMastPipeMode == VI_ONLINE_VPSS_OFFLINE)
    {
        s32Ret = SAMPLE_COMM_VI_Bind_VPSS(ViPipe, 0, VpssGrp);
        if (TS_SUCCESS != s32Ret)
        {
            SAMPLE_PRT("SAMPLE_COMM_VI_Bind_VPSS failed for %#x!\n", s32Ret);
            goto EXIT_VENC_H265_STOP;
        }
		SAMPLE_PRT("/n/n ####### SAMPLE_COMM_VI_Bind_VPSS OK\n");
    }

	stCpmGrpAttr.u32GrpId		= 0;
	stCpmGrpAttr.u32PipeNum		= u32CpmPipeNUm;
	stCpmGrpAttr.u32ChnNum		= 1;
    stCpmGrpAttr.u32Interval	= 1;
    stCpmGrpAttr.bSyncPipe		= TS_FALSE;
	stCpmGrpAttr.stChnAttr[0].u32Width		= stSize.u32Width;
	stCpmGrpAttr.stChnAttr[0].u32Height		= stSize.u32Height;
	stCpmGrpAttr.stChnAttr[0].enPixelFormat	= PIXEL_FORMAT_NV_12;

	stCPMHandle.s32PipeNum		= u32CpmPipeNUm;
	stCPMHandle.stPipeAttr[0].u32Width		= stSize.u32Width;
	stCPMHandle.stPipeAttr[0].u32Height		= stSize.u32Height;
	stCPMHandle.stPipeAttr[0].enPixelFormat	= PIXEL_FORMAT_NV_12;

	stCPMHandle.stPipeAttr[1].u32Width		= u32MvdW;
	stCPMHandle.stPipeAttr[1].u32Height		= u32MvdH;
	stCPMHandle.stPipeAttr[1].enPixelFormat	= PIXEL_FORMAT_NV_12;

    stCPMHandle.init = ST_MVD_CPM_HANDLE_Init;
    stCPMHandle.exit = ST_MVD_CPM_HANDLE_Exit;
    stCPMHandle.process = ST_MVD_CPM_HANDLE_Process;
    stCPMHandle.set_param = ST_MVD_CPM_HANDLE_SetParam;
    stCPMHandle.get_param = ST_MVD_CPM_HANDLE_GetParam;
    stCPMHandle.get_result = ST_MVD_CPM_HANDLE_GetResult;
    stCPMHandle.release_result = ST_MVD_CPM_HANDLE_ReleaseResult;


    /*start cpm*/
    s32Ret = SAMPLE_COMM_CPM_Start(CPMGrp, &stCpmGrpAttr, &stCPMHandle);
    if (TS_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("SAMPLE_COMM_CPM_Start failed for %#x!\n", s32Ret);
        goto EXIT2;
    }
	SAMPLE_PRT("/n/n ####### SAMPLE_COMM_CPM_Start success!\n");

	for(i = 0; i < u32CpmPipeNUm; i ++){
		s32Ret = SAMPLE_COMM_VPSS_Bind_CPM(VpssGrp, i, CPMGrp, i);
		if (TS_SUCCESS != s32Ret)
		{
			SAMPLE_PRT("SAMPLE_COMM_VPSS_Bind_CPM failed for %#x!\n", s32Ret);
			goto EXIT_VENC_H265_STOP;
		}
		SAMPLE_PRT("vpss bind cpm success, [%d,%d ---> %d,%d]\n",
			VpssGrp, i, CPMGrp, i);
	}

	 enGopMode = VENC_GOPMODE_NORMALP;

	 s32Ret = SAMPLE_COMM_VENC_GetGopAttr(enGopMode,&stGopAttr);
	 if (TS_SUCCESS != s32Ret)
	 {
		 SAMPLE_PRT("Venc Get GopAttr for %#x!\n", s32Ret);
	 }

	/***encode **/
	 s32Ret = SAMPLE_COMM_VENC_Start(VencChn[0], enPayLoad[0], eSrcPic, s32FrameRate, SAMPLE_RC_CBR, 0, &stGopAttr);
	 if (TS_SUCCESS != s32Ret)
	 {
		 SAMPLE_PRT("Venc0 Start failed for %#x!\n", s32Ret);
	 }

     //这一路用于获取VENC矢量
     s32Ret = SAMPLE_COMM_VENC_Start(VencChn[1], enPayLoad[1], eMvdPic, s32FrameRate, SAMPLE_RC_CBR, 0, &stGopAttr);
	 if (TS_SUCCESS != s32Ret)
	 {
		 SAMPLE_PRT("Venc1 Start failed for %#x!\n", s32Ret);
	 }
	SAMPLE_PRT("/n/n ####### SAMPLE_COMM_VENC_Start success!\n");

	TS_MPI_VENC_EnableMms(VencChn[1]);
    s32Ret = SAMPLE_COMM_CPM_Bind_VENC(CPMGrp, 0, VencChn[0]);
    if (TS_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("SAMPLE_COMM_VI_Bind_VPSS failed for %#x!\n", s32Ret);
        goto EXIT_VENC_H265_UnBind;
    }
	SAMPLE_PRT("SAMPLE_COMM_CPM_Bind_VENC success!\n");

    s32Ret = SAMPLE_COMM_VENC_StartGetStreamV2(VencChn, s32ChnNum, SAMPLE_VENC_RTSP);
    if (TS_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("Start Venc failed!\n");
        goto EXIT4;
    }
	SAMPLE_PRT("SAMPLE_COMM_VENC_StartGetStreamV2 success!\n");

    // s32Ret = SAMPLE_COMM_VENC_UpdateFps(VencChn, 1);
	// if (TS_SUCCESS != s32Ret) {
	// 	SAMPLE_PRT("Update fps failed!\n");
	// } else {
	// 	SAMPLE_PRT("Update fps thread start.\n");
	// }


    g_st_mvd_terminal_all = 0;

    SAMPLE_MVD_WAIT_Q_EXIT();

	//SAMPLE_COMM_VENC_StopUpdateFps();
	SAMPLE_COMM_VENC_StopGetStream();


EXIT4:
    SAMPLE_COMM_CPM_UnBind_VENC(CPMGrp, 0, VencChn[0]);
EXIT_VENC_H265_UnBind:
    if(enMastPipeMode == VI_OFFLINE_VPSS_OFFLINE || enMastPipeMode == VI_ONLINE_VPSS_OFFLINE)
    {
        SAMPLE_COMM_VI_UnBind_VPSS(ViPipe, 0, VpssGrp);
    }
EXIT_VENC_H265_STOP:
    SAMPLE_COMM_VENC_Stop(VencChn[0]);
    SAMPLE_COMM_VENC_Stop(VencChn[1]);
EXIT2:
	for(i = 0; i < u32CpmPipeNUm; i ++){
		s32Ret = SAMPLE_COMM_VPSS_UnBind_CPM(VpssGrp, i, CPMGrp, i);
		if (TS_SUCCESS != s32Ret)
		{
			SAMPLE_PRT("SAMPLE_COMM_VPSS_UnBind_CPM failed for %#x!\n", s32Ret);
		}
		else{
			SAMPLE_PRT("vpss unBind CPM success! [%d,%d ---> %d,%d]\n",
				VpssGrp, i, CPMGrp, i);
		}
	}
	SAMPLE_COMM_CPM_Stop(CPMGrp);
	SAMPLE_COMM_VI_StopVi(&stViConfig);
EXIT1:
    SAMPLE_COMM_VPSS_Stop(VpssGrp, 2);
EXIT:
    SAMPLE_COMM_SYS_Exit();
    return s32Ret;
}

int main(int argc, char *argv[])
{
	TS_S32 s32Ret = TS_FAILURE;
    SAMPLE_MVD_Usage(argv);

	if ( 1 != argc && argc != 6) {
		SAMPLE_PRT("please see Usage \n");
		return TS_FAILURE;
	}

    signal(SIGINT, SAMPLE_MVD_HandleSig);
	signal(SIGTERM, SAMPLE_MVD_HandleSig);

    TS_U32 u32MvdW;
    TS_U32 u32MvdH;
    PIC_SIZE_E eMvdPic; //mvd通道分辨率
    SAMPLE_MVD_SetAlgParams(argc, argv, &u32MvdW, &u32MvdH, &eMvdPic);
    

    PIC_SIZE_E eSrcPic = PIC_2560x1440;  //主通道分辨率
    //PIC_SIZE_E eSrcPic = PIC_1080P;

    s32Ret = SAMPLE_MVD_Algs(u32MvdW, u32MvdH, eMvdPic, eSrcPic);
    return s32Ret;
}