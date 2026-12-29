#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <sys/poll.h>
#include <sys/time.h>
#include <sys/select.h>
#include <fcntl.h>
#include <errno.h>
#include <pthread.h>
#include <math.h>
#include <unistd.h>
#include <signal.h>
#include <sys/prctl.h>
#include <sys/sysinfo.h>

#include "sample_comm_util.h"
#include "sample_comm_venc.h"
#include "sample_comm_isp.h"
#include "sample_comm_sys.h"
#include "sample_comm_aov+.h"

#include "RtspServerApp.h"
#include <semaphore.h>
#include "ts_alg_imgproc.h"
#include "ts_alg_pcpp_detect.h"
#include "ts_alg_type.h"
#include "ts_alg_log.h"
#include "ts_common.h"
#include "ts_buffer.h"
#include "ts_comm_sys.h"
#include "ts_comm_vb.h"
#include "ts_comm_isp.h"
#include "ts_comm_vi.h"
#include "ts_comm_vo.h"
#include "ts_comm_venc.h"
#include "ts_comm_vdec.h"
#include "ts_comm_vpss.h"
#include "ts_comm_region.h"
#include "ts_comm_vgs.h"
#include "ts_comm_cpm.h"
#include "ts_comm_aio.h"
#include "ts_comm_adec.h"
#include "ts_comm_aenc.h"
#include "ts_comm_ai.h"
#include "ts_comm_ao.h"
#include "ts_defines.h"
#include "ts_comm_hdmi.h"
#include "ts_mipi.h"
#include "mpi_vb.h"
#include "mpi_isp.h"
#include "ts_rne_device.h"

#define WORKMODE_CHANGE_EN 1

#define RELEASE_MODE
#define VENC_STREM_FIRST_SAVE_NUM (10)

#define ALGO_RUN_TIMES (1)
#define EMPTY_VENC_STREAM_BUF 0
#define INSMOD_MMC_KO 1                 /* 1: insmod/rmmod mmc 0: use tmpfs */
#if INSMOD_MMC_KO
    #define MMC_CD_BYPASS_MODE 1       /* 1:use bypass mmc cd mode, need insmod_mmc before run sample, 0:use inmod_mmc mode（now can not use, because default mmc enable bypass cd） */
#endif
#if MMC_CD_BYPASS_MODE
    #define MMC_DELAY_NUM (20)     /* num*100ms */
#else
    #define MMC_DELAY_NUM (10)     /* num*100ms */
#endif
#define MMC_MOUNT_DELAY_NUM (MMC_DELAY_NUM)  
#define MMC_UNMOUNT_DELAY_NUM (MMC_DELAY_NUM)
#define VPE_OUT_FRM_STAT "cat /sys/devices/virtual/ts_media/vpe_in_online/dump_out_frms"

#define AOV_MAX_FILE_SIZE		209715200 //200MB   

typedef enum sampl_aov_work_mode {
    SAMPLE_AOV_WORK_MODE_AOV = 0,
    SAMPLE_AOV_WORK_MODE_NORMAL,
} sampl_aov_work_mode_E;

typedef enum sampl_aov_algo_det {
    SAMPLE_AOV_NOT_DETECT = 0,
    SAMPLE_AOV_DETECT,
} sampl_aov_algo_det_E;

typedef struct sample_aov_suspend_ctrl {
    TS_U32 frame_total;
    TS_U32 venc_stream0_num;
    TS_U32 venc_stream1_num;
    TS_U8 algo_run_flag;
    sampl_aov_algo_det_E algo_result;
    sampl_aov_work_mode_E work_mode;
#ifdef RELEASE_MODE
    TS_U32 aov_total;
    TS_U32 aov_rounds;
    TS_U8 aov_end_flag;
#endif
    pthread_t suspend_proc_pid;
} sample_aov_suspend_ctrl_t;

typedef struct sample_aov_algo_ctrl {
    TS_U32 alg_run_cnt;
    pthread_t gs_AlgProcPid;
    TS_VOID  *aov_algo_handle;
} sample_aov_algo_ctrl_t;

static TS_VOID  *aov_algo_handle;
static int venc_stream_debug_file_cnt = 0;  /* debug use*/
static TS_U32 __attribute__((unused)) alg_run_cnt = 0;
static char *stream_0_save_path = "/media/mmcblk0p1/stream0";
static char *stream_1_save_path = "/media/mmcblk0p1/stream1";
static sample_aov_suspend_ctrl_t g_sample_aov_suspend_ctrl = {0};
sample_aov_venc_stream_buf_t g_aov_venc_stream0_buf = {0};
sample_aov_venc_stream_buf_t g_aov_venc_stream1_buf = {0};
static volatile TS_BOOL bVencThreadStart = TS_FALSE;
static pthread_mutex_t gMutex_VencThreadStart = PTHREAD_MUTEX_INITIALIZER;
static TS_U32 stream_total_size[2] = {0};
static volatile TS_BOOL bReqIDRFlag = TS_FALSE;


static int sample_aov_venc_stream_buf_init(sample_aov_venc_stream_buf_t *aov_venc_stream_buf);
static int sample_aov_venc_stream_buf_recv_stream(char buf_num,
sample_aov_venc_stream_buf_t *aov_venc_stream_buf, TS_U8 *stream, TS_U32 stream_len);
static int sample_aov_recv_venc_stream(int chnl, VENC_STREAM_S *pstStream);
__attribute__((unused))static int sample_aov_insmod_mmc(void);
__attribute__((unused))static int sample_aov_rmmod_mmc(void);
__attribute__((unused))static int sample_enable_mmc_cd(void);
__attribute__((unused))static int sample_disable_mmc_cd(void);
__attribute__((unused))static int sample_mmc_ctrl(int ctrl);
int static sample_aov_venc_stream_save_stream(sample_aov_venc_stream_buf_t *aov_venc_stream_buf, char *file_name, TS_U32 *pstream_size);


int aovwrFd = 0;

#if 0
static int sample_aov_pipeline_ready(void)
{
    const int max_retry = 5000;
    int retry_count = 0;
    int vpe_valid = VPE_VALID;//0;
    int luma_stable = 0;

    do {
        // 1. 条件1：读取VPE输出帧统计
        if (!vpe_valid) {
            FILE *fp = popen(VPE_OUT_FRM_STAT, "r");
            if (fp) {
                char buf[64] = {0};
                size_t rd_cnt = fread(buf, 1, sizeof(buf)-1, fp);
                pclose(fp);

                if (rd_cnt > 0) {
                    char *endptr;
                    int num = (int)strtol(buf, &endptr, 10);
                    vpe_valid = (endptr != buf && num > 0);
                }
            }
        }
        // 2. 条件2：查询AE亮度状态
        if (!luma_stable) {
            unsigned char lumaStable0 = 0;//, lumaStable1 = 0;
            TS_MPI_ISP_Get_Luma_Stable(0, &lumaStable0);
            //TS_MPI_ISP_Get_Luma_Stable(1, &lumaStable1);
            luma_stable = ((lumaStable0) != 0);
            //printf("luma:%d %d %d\n", luma_stable, lumaStable0, lumaStable1);
        }
        if (vpe_valid && luma_stable) {
            break;
        }
        usleep(5000);  // 5ms延时
    } while (++retry_count < max_retry);

    return (vpe_valid && luma_stable) ? 0 : -1;
}
#endif

static int is_mmc_mounted(void)
{
    char line[256];
    int mounted = 0;
    FILE *mounts = fopen("/proc/mounts", "r");

    while (fgets(line, sizeof(line), mounts)) {
        if (strstr(line, "/mmcblk0p1")) {
            mounted = 1;
        } 
    }
    fclose(mounts);

    return mounted;
}

static int sample_aov_insmod_mmc(void)
{
    int ret = 0;
    int timeout = MMC_MOUNT_DELAY_NUM;

#if MMC_CD_BYPASS_MODE
    sample_enable_mmc_cd();
#else
    system("insmod_mmc");
#endif
    while (--timeout) {
        if (is_mmc_mounted())
            break;
        usleep(100 * 1000);
    }
    printf("insmod_mmc consume:%dms\n", (MMC_MOUNT_DELAY_NUM - timeout)*100);
    if (timeout == 0) {
        printf("wait for mmc mount timeout\n");
        ret = -1;
    }

    return ret;
}

static int sample_aov_rmmod_mmc(void)
{
    int ret = 0;
    int timeout = MMC_UNMOUNT_DELAY_NUM;
#if MMC_CD_BYPASS_MODE
    sample_disable_mmc_cd();
#else
    system("rmmod_mmc");
#endif    
    while (--timeout) {
        if (0 == is_mmc_mounted())
            break;
        usleep(100 * 1000);
    }
    printf("rmmod_mmc consume:%dms\n", (MMC_MOUNT_DELAY_NUM - timeout)*100);
    if (timeout == 0) {
        printf("wait for mmc un-mount timeout\n");
        ret = -1;
    }

    return ret;
}

static int sample_aov_recv_venc_stream(int chnl, VENC_STREAM_S *pstStream)
{
    TS_U8 *stream_addr = (TS_U8 *)(pstStream->pstPack[0].pu8Addr + pstStream->pstPack[0].u32Offset);
    TS_S32 stream_len = pstStream->pstPack[0].u32Len - pstStream->pstPack[0].u32Offset;

    if (0 == chnl) {
        sample_aov_venc_stream_buf_recv_stream(chnl, &g_aov_venc_stream0_buf, stream_addr, stream_len);
        //g_sample_aov_suspend_ctrl.venc_stream0_num++;
        //SAMPLE_PRT("venc_stream0_num:%d total:%d\n", g_sample_aov_suspend_ctrl.venc_stream0_num,g_sample_aov_suspend_ctrl.frame_total);
    } else if (1 == chnl) {
        sample_aov_venc_stream_buf_recv_stream(chnl, &g_aov_venc_stream1_buf, stream_addr, stream_len);
        //g_sample_aov_suspend_ctrl.venc_stream1_num++;
        //SAMPLE_PRT("venc_stream1_num:%d total:%d\n", g_sample_aov_suspend_ctrl.venc_stream1_num, g_sample_aov_suspend_ctrl.frame_total);
    }

    return 0;
}

static int sample_aov_venc_stream_save_stream(sample_aov_venc_stream_buf_t *aov_venc_stream_buf, char *file_name, TS_U32 *pstream_size)
{
    TS_U8 temp_buf_index = 0;
    TS_S32 temp_stream_size = 0;
	TS_U32 stream_size = 0;

	if (!is_mmc_mounted())
	{
        SAMPLE_PRT("mmc not mounted\n");
		return 0;
	}

    FILE *fp = fopen(file_name, "a+");
    if (NULL == fp) {
        SAMPLE_PRT("venc stream open faile\n");
		return 0;
    }
    fseek(fp, 0L, SEEK_END);
	
    if (aov_venc_stream_buf->save_file_flag) {
        temp_buf_index = (aov_venc_stream_buf->currrnt_buf_num == 0) ? 1 : 0;
        temp_stream_size = aov_venc_stream_buf->buf_valid_size[temp_buf_index];
		SAMPLE_PRT("temp_buf_index:%d, temp_stream_size:%d\n", temp_buf_index, temp_stream_size);
		
        fwrite(aov_venc_stream_buf->buf[temp_buf_index], 1, temp_stream_size, fp);
		stream_size += temp_stream_size;
        aov_venc_stream_buf->buf_valid_size[temp_buf_index] = 0;
        fflush(fp);
        fsync(fileno(fp));
    }   
    temp_buf_index = aov_venc_stream_buf->currrnt_buf_num;
    temp_stream_size = aov_venc_stream_buf->buf_valid_size[temp_buf_index];
	SAMPLE_PRT("temp_buf_index:%d, temp_stream_size:%d\n", temp_buf_index, temp_stream_size);
	
    fwrite(aov_venc_stream_buf->buf[temp_buf_index], 1, temp_stream_size, fp);
	stream_size += temp_stream_size;
    aov_venc_stream_buf->buf_valid_size[temp_buf_index] = 0;

    fflush(fp);
    fsync(fileno(fp));
    fclose(fp);

    aov_venc_stream_buf->currrnt_buf_num = 0;
    aov_venc_stream_buf->save_file_flag = 0;

	*pstream_size = stream_size;

    return 0;
}

TS_VOID *sample_aov_venc_stream_save_stream_proc(TS_VOID)
{
    char file_name[50];
	TS_U32 stream_size = 0;

    //while (1) {
    //SAMPLE_PRT("wait stream sem\n");
    //sem_wait(&save_stream_sem);
	//SAMPLE_PRT("----- [aov]:get save_stream_sem ----- \n");
    //if (g_sample_aov_suspend_ctrl.aov_end_flag) 
    //    break;
	#if INSMOD_MMC_KO
    //sample_aov_insmod_mmc();
	#endif

	sprintf(file_name, "%s_%d.h264", stream_0_save_path, venc_stream_debug_file_cnt);
	sample_aov_venc_stream_save_stream(&g_aov_venc_stream0_buf, file_name, &stream_size);
	SAMPLE_PRT("save file...:%s, stream_size:%d \n", file_name, stream_size); 	   
	stream_total_size[0] += stream_size;
	
	sprintf(file_name, "%s_%d.h264", stream_1_save_path, venc_stream_debug_file_cnt);
	sample_aov_venc_stream_save_stream(&g_aov_venc_stream1_buf, file_name, &stream_size);
	SAMPLE_PRT("save file...:%s, stream_size:%d \n", file_name, stream_size); 	   
	stream_total_size[1] += stream_size;
	
	if ((stream_total_size[0] >= AOV_MAX_FILE_SIZE) || (stream_total_size[1] >= AOV_MAX_FILE_SIZE))
	{
		venc_stream_debug_file_cnt++;
		bReqIDRFlag = TS_TRUE;
		stream_total_size[0] = 0;
		stream_total_size[1] = 0;
	}
	
	#if INSMOD_MMC_KO
	//sample_aov_rmmod_mmc();
	#endif
    //sem_post(&save_stream_done_sem);
    //}

    return NULL;
}

static int sample_aov_venc_stream_buf_recv_stream(char buf_num, sample_aov_venc_stream_buf_t *aov_venc_stream_buf,
        TS_U8 *stream, TS_U32 stream_len)
{
    TS_U8 *temp_buf_addr = NULL;
    TS_U32 temp_valid_num = aov_venc_stream_buf->buf_valid_size[aov_venc_stream_buf->currrnt_buf_num];

    //SAMPLE_PRT("recv_stream:%d, cur len:%d, recv len:%d \n", buf_num, temp_valid_num, stream_len);
    if ((temp_valid_num + stream_len) <= VENC_STREAM_BUF_SIZE) {
        temp_buf_addr = &aov_venc_stream_buf->buf[aov_venc_stream_buf->currrnt_buf_num][temp_valid_num];
        memcpy(temp_buf_addr, stream, stream_len);
        aov_venc_stream_buf->buf_valid_size[aov_venc_stream_buf->currrnt_buf_num] += stream_len;
    } else {
        aov_venc_stream_buf->currrnt_buf_num = (aov_venc_stream_buf->currrnt_buf_num == 0) ? 1 : 0;
        temp_buf_addr = (TS_U8 *)&aov_venc_stream_buf->buf[aov_venc_stream_buf->currrnt_buf_num];
        memcpy(temp_buf_addr, stream, stream_len);
        aov_venc_stream_buf->buf_valid_size[aov_venc_stream_buf->currrnt_buf_num] = stream_len;
        aov_venc_stream_buf->save_file_flag = 1;
        //SAMPLE_PRT("buff %d:%d full(%s)\n", buf_num, (aov_venc_stream_buf->currrnt_buf_num == 0 ? 1 : 0), 
          //   (g_sample_aov_suspend_ctrl.work_mode==SAMPLE_AOV_WORK_MODE_AOV ? "aov" : "normal"));
        // sem_post(&aov_venc_stream_buf->save_stream_sem);
        //SAMPLE_PRT("buff full,sem post done.");
    }

    return 0;
}

static int sample_aov_venc_stream_buf_init(sample_aov_venc_stream_buf_t *aov_venc_stream_buf)
{
    int i = 0;

    for (i = 0; i < VENC_STREAM_BUF_NUM; i++) {
        aov_venc_stream_buf->buf_valid_size[i] = 0;
    }
    aov_venc_stream_buf->currrnt_buf_num = 0;

    return 0;
}

int sample_enable_mmc_cd(void)
{    
    sample_mmc_ctrl(0);
    
    return 0;
}

int sample_disable_mmc_cd(void)
{    
    sample_mmc_ctrl(1);
    
    return 0;
}

int sample_mmc_ctrl(int ctrl)
{
    char mmc_ctrl[128] = {0};
 
    snprintf(mmc_ctrl, sizeof(mmc_ctrl), "echo %d > /sys/module/dw_mmc/parameters/bypass_cd", ctrl);
    // SAMPLE_PRT("------mmc_ctrl: %s------\r\n", mmc_ctrl);
    FILE *fp = popen(mmc_ctrl, "r");

    if (fp == NULL) {
        perror("open mmc_cd failed");
        return -1;
    }

    pclose(fp);

    return 0;
}

TS_S32 TS_SAMPLE_AOV_VencPackageStream(VENC_STREAM_S *pstVencStream, TS_S32 type, TS_S32 session_idx, int wrFd)
{
#ifdef OPEN_RTSP_DEBUG_LOG
    printf("pstVencStream:%p, i: %d wrFd：%d\n", pstVencStream, i, wrFd);
#endif

    if (NULL == pstVencStream) {
        printf(" %s %d Param Is Null !.. \n", __func__, __LINE__);
        return TS_FAILURE;
    }

    unsigned char *buffer;
    unsigned int size;
    unsigned long long timestamp = 0;
    buffer = pstVencStream->pstPack[0].pu8Addr + pstVencStream->pstPack[0].u32Offset;
    size = pstVencStream->pstPack[0].u32Len - pstVencStream->pstPack[0].u32Offset;

	 //VIDEO_FRAME_I = 0X01，VIDEO_FRAME_P = 0X02.
	if(pstVencStream->pstPack[0].DataType.enH265EType == H265E_NALU_IDRSLICE
	|| pstVencStream->pstPack[0].DataType.enH265EType == H265E_NALU_ISLICE
	|| pstVencStream->pstPack[0].DataType.enH264EType == H264E_NALU_IDRSLICE
	|| pstVencStream->pstPack[0].DataType.enH264EType == H264E_NALU_ISLICE){
		type = 1;
	}else{
		type = 2;
	}

	//SAMPLE_ShowStreamInfo(session_idx, pstVencStream);
    sendToRtspVencFrame(buffer, size, type, session_idx, timestamp);

    return TS_SUCCESS;
}

/******************************************************************************
* funciton : get file postfix according palyload_type.
******************************************************************************/
TS_S32 SAMPLE_COMM_AOV_VENC_GetFilePostfix(PAYLOAD_TYPE_E enPayload, char* szFilePostfix)
{
    if (PT_H264 == enPayload)
    {
        strcpy(szFilePostfix, ".h264");
    }
    else if (PT_H265 == enPayload)
    {
        strcpy(szFilePostfix, ".h265");
    }
    else if (PT_JPEG == enPayload)
    {
        strcpy(szFilePostfix, ".jpg");
    }
    else if (PT_MJPEG == enPayload)
    {
        strcpy(szFilePostfix, ".mjp");
    }
    else
    {
        SAMPLE_PRT("payload type err!\n");
        return TS_FAILURE;
    }
    return TS_SUCCESS;
}

void SetVencThreadStart(TS_BOOL bVal)
{
	pthread_mutex_lock(&gMutex_VencThreadStart);
	bVencThreadStart = bVal;
	pthread_mutex_unlock(&gMutex_VencThreadStart);
	return;
}

/******************************************************************************
* funciton : get stream from each channels and save them
******************************************************************************/
TS_VOID *SAMPLE_COMM_AOV_VENC_GetVencStreamProcV2(TS_VOID *p)
{
	TS_S32 i;
	TS_S32 s32ChnTotal;
	VENC_CHN_ATTR_S stVencChnAttr;
	SAMPLE_VENC_GETSTREAM_PARA_S *pstPara;
	TS_S32 maxfd = 0;
	struct timeval TimeoutVal;
	fd_set read_fds;
	TS_U32 u32PictureCnt[VENC_MAX_CHN_NUM] = {0};
	TS_S32 VencFd[VENC_MAX_CHN_NUM];
	char szFilePostfix[10];
	VENC_CHN_STATUS_S stStat;
	VENC_STREAM_S stStream;
	TS_S32 s32Ret;
	VENC_CHN VencChn;
	PAYLOAD_TYPE_E enPayLoadType[VENC_MAX_CHN_NUM];
	RTSP_STREAM_TYPE_E enRtspStreamType[VENC_MAX_CHN_NUM];
	TS_S32 rtsp_session_num = 0;
	SAMPLE_VENC_CONSUME_TYPE consume_type;
	prctl(PR_SET_NAME, "GetVencStream", 0, 0, 0);
	pstPara = (SAMPLE_VENC_GETSTREAM_PARA_S *)p;

	if (!pstPara)
		return NULL;

	consume_type = pstPara->consume_type;
	s32ChnTotal = pstPara->s32Cnt;
	SAMPLE_PRT("total chnl=%d \n", s32ChnTotal);

	/******************************************
	 step 1:  check & prepare save-file & venc-fd
	******************************************/
	if (s32ChnTotal >= VENC_MAX_CHN_NUM) {
		SAMPLE_PRT("input count invaild\n");
		return NULL;
	}

	for (i = 0; i < s32ChnTotal; i++) {
		/* decide the stream file name, and open file to save stream */
		VencChn = pstPara->VeChn[i];
		s32Ret = TS_MPI_VENC_GetChnAttr(VencChn, &stVencChnAttr);

		if (s32Ret != TS_SUCCESS) {
			SAMPLE_PRT("TS_MPI_VENC_GetChnAttr chn[%d] failed with %#x!\n", \
					   VencChn, s32Ret);
			return NULL;
		}

		enPayLoadType[i] = stVencChnAttr.stVencAttr.enType;

		if (PT_H264 == stVencChnAttr.stVencAttr.enType) {
			enRtspStreamType[i] = RTSP_STREAM_TYPE_H264;
			rtsp_session_num ++;
		} else if (PT_H265 == stVencChnAttr.stVencAttr.enType) {
			enRtspStreamType[i] = RTSP_STREAM_TYPE_H265;
			rtsp_session_num ++;
		}

		s32Ret = SAMPLE_COMM_AOV_VENC_GetFilePostfix(enPayLoadType[i], szFilePostfix);

		if (s32Ret != TS_SUCCESS)
		{
			SAMPLE_PRT("SAMPLE_COMM_VENC_GetFilePostfix [%d] failed with %#x!\n", \
					   stVencChnAttr.stVencAttr.enType, s32Ret);
			return NULL;
		}

		/* Set Venc Fd. */
		VencFd[i] = TS_MPI_VENC_GetFd(i);

		if (VencFd[i] < 0) {
			SAMPLE_PRT("TS_MPI_VENC_GetFd failed with %#x!\n",
					   VencFd[i]);
			return NULL;
		}

		if (maxfd <= VencFd[i]) {
			maxfd = VencFd[i];
		}
	}

	if (consume_type == SAMPLE_VENC_RTSP || consume_type == SAMPLE_VENC_BOTH) {
		if (rtsp_session_num > 0) {
			gb_rtsp_server_start(rtsp_session_num, enRtspStreamType);
		}
	}

	/******************************************
	 step 2:  Start to get streams of each channel.
	******************************************/
	while (TS_TRUE == pstPara->bThreadStart) {
		if (g_sample_aov_suspend_ctrl.aov_end_flag) {
			SAMPLE_PRT("----- [aov]:aov end ----- \n");
			break;
		}

		if(TS_FALSE == bVencThreadStart) {
			usleep(10000);
			continue;
		}
		
		FD_ZERO(&read_fds);

		for (i = 0; i < s32ChnTotal; i++) {
			FD_SET(VencFd[i], &read_fds);
		}

		TimeoutVal.tv_sec  = 0;
		TimeoutVal.tv_usec = 1000 * 1000;//15fps, 66.7ms per frame

		s32Ret = TS_MPI_VENC_SELECT(maxfd + 1, &read_fds, NULL, NULL, &TimeoutVal);

		if (s32Ret < 0) {
			SAMPLE_PRT("select failed!\n");
			break;
		} else if (s32Ret == 0) {
			SAMPLE_PRT("get venc stream time out, try again\n");
			//check_fifoflow_and_reset();
			continue;
		} else {
			for (i = 0; i < s32ChnTotal; i++) {
				if (FD_ISSET(VencFd[i], &read_fds)) {
					/*******************************************************
					step 2.1 : query how many packs in one-frame stream.
					*******************************************************/
					memset(&stStream, 0, sizeof(stStream));
					s32Ret = TS_MPI_VENC_QueryStatus(i, &stStat);

					if (TS_SUCCESS != s32Ret) {
						SAMPLE_PRT("TS_MPI_VENC_QueryStatus chn[%d] failed with %#x!\n", i, s32Ret);
						break;
					}
					
					/*******************************************************
					step 2.2 :suggest to check both u32CurPacks and u32LeftStreamFrames at the same time,for example:
					if(0 == stStat.u32CurPacks || 0 == stStat.u32LeftStreamFrames)
					{
						SAMPLE_PRT("NOTE: Current  frame is NULL!\n");
						continue;
					}
					*******************************************************/
					if (0 == stStat.u32CurPacks) {
						SAMPLE_PRT("NOTE: Current  frame is NULL!\n");
						continue;
					}

					/*******************************************************
					step 2.3 : malloc corresponding number of pack nodes.
					*******************************************************/
					stStream.pstPack = (VENC_PACK_S *)malloc(sizeof(VENC_PACK_S) * stStat.u32CurPacks);

					if (NULL == stStream.pstPack) {
						SAMPLE_PRT("malloc stream pack failed!\n");
						break;
					}

					/*******************************************************
					step 2.4 : call mpi to get one-frame stream
					*******************************************************/
					stStream.u32PackCount = stStat.u32CurPacks;
					s32Ret = TS_MPI_VENC_GetStream(i, &stStream, TS_TRUE);

					if (TS_SUCCESS != s32Ret) {
						free(stStream.pstPack);
						stStream.pstPack = NULL;
						SAMPLE_PRT("TS_MPI_VENC_GetStream failed with %#x!\n", \
								s32Ret);
						break;
					}

					/*******************************************************
					step 2.5 : save frame to file
					*******************************************************/
					sample_aov_recv_venc_stream(i, &stStream);

					if (consume_type == SAMPLE_VENC_RTSP || consume_type == SAMPLE_VENC_BOTH) {
						ts_s32 frame_type = -1;

						if (RTSP_STREAM_TYPE_H264 == enRtspStreamType[i]) {
							if (stStream.pstPack[0].DataType.enH264EType == H264E_NALU_IDRSLICE
								|| stStream.pstPack[0].DataType.enH264EType == H264E_NALU_ISLICE) {
								frame_type = 1;
							} else {
								frame_type = 2;
							}
						} else if (RTSP_STREAM_TYPE_H265 == enRtspStreamType[i]) {
							if (stStream.pstPack[0].DataType.enH265EType == H265E_NALU_IDRSLICE
								|| stStream.pstPack[0].DataType.enH265EType == H265E_NALU_ISLICE) {
								frame_type = 1;
							} else {
								frame_type = 2;
							}
						}

						TS_SAMPLE_AOV_VencPackageStream(&stStream, frame_type, i, aovwrFd);
					}

					if (TS_SUCCESS != s32Ret) {
						free(stStream.pstPack);
						stStream.pstPack = NULL;
						SAMPLE_PRT("save stream failed!\n");
						break;
					}

					/*******************************************************
					step 2.6 : release stream
					*******************************************************/
					s32Ret = TS_MPI_VENC_ReleaseStream(i, &stStream);

					if (TS_SUCCESS != s32Ret) {
						SAMPLE_PRT("TS_MPI_VENC_ReleaseStream failed!\n");
						free(stStream.pstPack);
						stStream.pstPack = NULL;
						break;
					}

					/*******************************************************
					step 2.7 : free pack nodes
					*******************************************************/
					free(stStream.pstPack);
					stStream.pstPack = NULL;
					u32PictureCnt[i]++;

					//SAMPLE_PRT("venc stream[%d] recv %d frames\n", i, u32PictureCnt[i]);
					if (u32PictureCnt[i] % 100 == 0) {
						SAMPLE_PRT("venc stream[%d] recv %d frames\n", i, u32PictureCnt[i]);
					}
				}
			}
		}
	}

	/*******************************************************
	* step 3 : close save-file
	*******************************************************/

	if (consume_type == SAMPLE_VENC_RTSP || consume_type == SAMPLE_VENC_BOTH) {
		//		ProconVideoClose(wrFd);
		aovwrFd = 0;
		gb_rtsp_server_stop();
		SAMPLE_PRT("ProconVideoClose close!\n");
	}

	return NULL;
}

/******************************************************************************
* funciton : init aov stream bug
******************************************************************************/
TS_S32 SAMPLE_COMM_AOV_StreamBufInit()
{
    sample_aov_venc_stream_buf_init(&g_aov_venc_stream1_buf);
    sample_aov_venc_stream_buf_init(&g_aov_venc_stream0_buf);

	return TS_SUCCESS;
}

#define THREAD_SLEEP_TIME_US 10 * 1000

#define IPCAM_INI  "/root/mtd/ipcam.ini"

static int soc_getWakeSrc(int *value)
{
    FILE *fp = NULL;
    int val = -1;
    int ret = 0;
    if (value == NULL) return -1;
    fp = fopen("/sys/class/gpio/gpio482/value", "r");
    if (fp == NULL)
    {
        return -1;
    }
    ret = fscanf(fp, "%d", &val);
    fclose(fp);
    if (ret == 1)
    {
        *value = val;
        return 0;
    }
    return  -1;
}


/// 捕获压缩格式类型
enum capture_comp_t {
	CAPTURE_COMP_DIVX_MPEG4,	///< DIVX MPEG4。
	CAPTURE_COMP_MS_MPEG4,		///< MS MPEG4。
	CAPTURE_COMP_MPEG2,			///< MPEG2。
	CAPTURE_COMP_MPEG1,			///< MPEG1。
	CAPTURE_COMP_H263,			///< H.263
	CAPTURE_COMP_MJPG,			///< MJPG
	CAPTURE_COMP_FCC_MPEG4,		///< FCC MPEG4
	CAPTURE_COMP_H264,			///< H.264
	CAPTURE_COMP_H265,
	CAPTURE_COMP_H264H,  //<H.264+
	CAPTURE_COMP_H265H,  //<H.265+
	CAPTURE_COMP_NR				///< 枚举的压缩标准数目。
};

#define VIN_SWITCH_EN	0	/*1: vin stop;  0: set vin recv number*/
#define VPE_VALID		1   /* use vin ctrl, no need wait vpe valid */

TS_U32 g_vin_stop_en = TS_TRUE;
TS_U32 g_alg_start = TS_FALSE;
TS_U32 g_enc_start = TS_FALSE;
TS_U32 g_vin_stop_cnt = 0;
TS_U32 g_vin_restart_cnt = 0;

TS_S32 __AovWaitVencStreamEmpty(void)
{
	TS_S32			  s32Ret	   = TS_SUCCESS;
	TS_S32			  i = 0;
	VENC_CHN_STATUS_S stStat;
	int tryCnt = 0;

	for (i = 0; i < VENC_CHN_NUM; i++) {
		do
		{
			memset(&stStat, 0, sizeof(stStat));
			s32Ret = TS_MPI_VENC_QueryStatus(i, &stStat);
			if (TS_SUCCESS != s32Ret){
				SAMPLE_PRT("TS_MPI_VENC_Query chn[%d] failed with %#x!\n", i, s32Ret);
				break;
			}
			
			if (0 == stStat.u32CurPacks){
				SAMPLE_PRT("NOTE: Current  frame is NULL, Chn[%d]!\n", i);
				break;
			}

			tryCnt++;
			if (tryCnt >= 500)
			{
				SAMPLE_PRT("NOTE: __AovWaitVencStreamEmpty timeout!\n");
				return TS_SUCCESS;
			}

			usleep(1000);
		}
		while (1);
	}

	return s32Ret;
}

void vin_stop_en(TS_Common_AovHandle_t *pstAovHandle)
{
#if VIN_SWITCH_EN
	g_vin_stop_en = TS_TRUE;
    if (E_TS_FPS_LOW == pstAovHandle->stAovPipeAttr.eCurrentFps) {
        g_alg_start = TS_FALSE;
        g_enc_start = TS_FALSE;
     } 
	 else if (E_TS_FPS_HIGH == pstAovHandle->stAovPipeAttr.eCurrentFps) {
        g_alg_start = TS_TRUE;         /* sample normal mode do not detect */
        g_enc_start = TS_FALSE;
     }   
#endif
}

int vin_ctrl(int val)
{
    char vin_ctrl[128] = {0};	
    snprintf(vin_ctrl, sizeof(vin_ctrl), "echo isp_stop %d > /proc/isp_stat", val);
    // SAMPLE_PRT("------vin_ctrl: %s------\r\n", vin_ctrl);    
    FILE *fp = popen(vin_ctrl, "r");
    if (fp == NULL) {
        perror("open vin ctrl failed");
        return -1;
    }	
    pclose(fp);

    return 0;
}

void vin_stop(void)
{
#if VIN_SWITCH_EN
	if ((g_vin_stop_en == TS_TRUE) && (g_alg_start == TS_TRUE) && (g_enc_start == TS_TRUE)) {
		g_vin_stop_en = TS_FALSE; 
		/* only for tx5112 */
        vin_ctrl(1);
		g_vin_stop_cnt++;
		SAMPLE_PRT("------vin_stop %u------\r\n", g_vin_stop_cnt);
	}
#endif
}

void vin_restart(void)
{
    vin_ctrl(0);
}

int vin_recv_num(int val)
{
    char recv_num[128] = {0}; 
    snprintf(recv_num, sizeof(recv_num), "echo set_receive_num %d > /proc/isp_stat", val);
    // SAMPLE_PRT("------recv_num: %s------\r\n", recv_num);
    FILE *fp = popen(recv_num, "r");
    if (fp == NULL) {
        perror("open recv num failed");
        return -1;
    }
    pclose(fp);
   
    return 0;
}

TS_S32 sample_aov_set_vin_recv_num(int num)
{
#if VIN_SWITCH_EN
	return TS_SUCCESS;
#else
    vin_recv_num(num);    
    return TS_SUCCESS;
#endif
}


void SetReqIDRFlag(TS_BOOL bVal)
{
	bReqIDRFlag = bVal;
	return;
}

extern  int rmmod_mmc(void);

int ts_isp_stop_event_queue(void)
{    
    FILE *fp = popen("echo stop_event_queue 1 > /proc/isp_stat", "r");

    if (fp == NULL) {
        perror("open state failed");
        return -1;
    }

    pclose(fp);
    
    return 0;
}

static int get_suspend_cnt(void)
{
    char line[256];
    unsigned int susp_cnt = -1;
    FILE *fp = fopen("/sys/devices/platform/soc/f4000000.sram/sram_stat", "r");
    if (fp) {
        while (fgets(line, sizeof(line), fp)) {
            if (strstr(line, "suspend_cnt")) {
                sscanf(line, "%*[^0]0x%x", &susp_cnt);
                // SAMPLE_PRT("suspend_cnt is:%d\n", susp_cnt);
                break;
            }
        }
        fclose(fp);
    } else {
        perror("open suspend_cnt failed");
    }

    return (int)susp_cnt;
}

int ts_suspend(void)
{
    int ret = 0;
    int susp_cnt = 0;

    ret = ts_isp_stop_event_queue();
    if (-1 == ret) {
        perror("isp stop event queue faild");
        return -1;
    }
    
    susp_cnt = get_suspend_cnt();
    do
    {
        FILE *fp = popen("echo mem > /sys/power/state", "r");
        if (fp == NULL) {
            perror("open state failed");
            return -1;
        }
        pclose(fp);
        if (get_suspend_cnt() != susp_cnt) 
            break;
        usleep(5 * 1000);
    } while (1);

    return 0;
}

TS_S32 TS_Common_AovEnterSuspend(void)
{
	//struct sysinfo info;
    //static TS_U32 s32FrameSeq = 0;
	//int iRetVal = -1;

	fflush(stdout);
	fsync(fileno(stdout));

	//enter sleep
    AOV_LOG("tx51 sleep enter !\n");
	ts_suspend();
    AOV_LOG("tx51 sleep exit !\n");

	//iRetVal = sysinfo(&info);
	//SAMPLE_PRT("resume, seq[%d], iRetVal:%d, totalram: %lu, freeram: %lu \n", s32FrameSeq++, iRetVal, info.totalram, info.freeram);
	
    return 0;
}

TS_WakeupType_e TS_Common_AovWakeupCheck(TS_Common_AovHandle_t *pstAovHandle)
{
    //TS_CHECK_POINTER(pstAovHandle);

    TS_WakeupType_e eWakeupType = E_TS_WAKEUP_TIMER;
	TS_S32			iRet = TS_SUCCESS;
	TS_S32 			iWakeSource = 0; //[0:AOV TIMER, 1:4G]
	
	iRet = soc_getWakeSrc(&iWakeSource);
	if(iRet != 0)
	{
		printf("soc_getWakeSrc fail:%d;\n",iRet);
		return eWakeupType;
	}

	/*Wakeup from 4G*/
	if (iWakeSource != 0)
	{
		printf("kurbylee: wakeup from 4G module, iWakeSource:%d;\n", iWakeSource);
		eWakeupType = E_TS_WAKEUP_PREVIEW;
	}

    return eWakeupType;
}

TS_RemoteStatus_e TS_Common_AovRemoteStatusCheck(TS_U8 *pu8SimulateCmd)
{
    // The provided API does not have a specific implementation.
    // Customers are required to complete the implementation of this API based on their specific needs.

    //TS_CHECK_POINTER(pu8SimulateCmd);
    TS_RemoteStatus_e eRemoteStatus = E_TS_REMOTE_CONNECTED;

    return eRemoteStatus;
}

TS_S32 TS_Common_AovStreamProduce(TS_VOID)
{
	int i;
	VENC_CHN 		  VencChn;
    TS_S32            s32Ret = TS_SUCCESS;
    TS_S32 			  VencFd[VENC_MAX_CHN_NUM];
    VENC_CHN_STATUS_S stStat;
    fd_set            read_fds;
    struct timeval    TimeoutVal;
    TS_S32 maxfd = 0;	
	//VENC_RECV_PIC_PARAM_S  stRecvParam = {0};
	VENC_STREAM_S stStream;
    static TS_U32 s32FrameSeq = 0;

	//sample_aov_pipeline_ready();

	for (i = 0; i < VENC_CHN_NUM; i++) {

		if (TS_TRUE == bReqIDRFlag)
		{
			s32Ret = TS_MPI_VENC_RequestIDR(i, TS_TRUE);
			if(s32Ret != TS_SUCCESS)
			{
				SAMPLE_PRT("TS_MPI_VENC_RequestIDR failed %#X\n", s32Ret);
			}
		}
		#if 0
		stRecvParam.s32RecvPicNum = 1;
		s32Ret = TS_MPI_VENC_StartRecvFrame(i, &stRecvParam);
		if (s32Ret) {
			SAMPLE_PRT("TS_MPI_VENC_StartRecvFrame %d failed 0x%x\n", i, s32Ret);
		}
		#endif
	}

	if (TS_TRUE == bReqIDRFlag)
	{
		SetReqIDRFlag(TS_FALSE);
	}

	for (i = 0; i < VENC_CHN_NUM; i++) {
		VencFd[i] = TS_MPI_VENC_GetFd(i);
		if (maxfd <= VencFd[i]) {
			maxfd = VencFd[i];
		}
	}

	for (i = 0; i < VENC_CHN_NUM; i++) {
		VencChn = i;
		FD_ZERO(&read_fds);
		FD_SET(VencFd[VencChn], &read_fds);

		TimeoutVal.tv_sec = 0;
		TimeoutVal.tv_usec = 500 * 1000;			
		s32Ret = TS_MPI_VENC_SELECT(maxfd + 1, &read_fds, NULL, NULL, &TimeoutVal);
		if (s32Ret < 0) 
		{
			SAMPLE_PRT("select err\n");
			break;
		}
		else if (0 == s32Ret)
		{
			SAMPLE_PRT("TS_Common_AovStreamProduce timeout, VencChn:%d \n", VencChn);
			if(0 == VencChn){
				g_enc_start = TS_TRUE;
				vin_stop();		
			}

			continue;
		}
		else
		{
			if(0 == VencChn){
				g_enc_start = TS_TRUE;
				vin_stop();		
			}

			if (FD_ISSET(VencFd[VencChn], &read_fds)) {					
				s32Ret = TS_MPI_VENC_QueryStatus(VencChn, &stStat);
				if (TS_SUCCESS != s32Ret){
					SAMPLE_PRT("TS_MPI_VENC_Query chn[%d] failed with %#x!\n", VencChn, s32Ret);
					break;
				}
	
				if (0 == stStat.u32CurPacks){
					SAMPLE_PRT("NOTE: VencID:%d Current frame is NULL!\n",VencChn);
					continue;
				}


				/*******************************************************
				step 2.3 : malloc corresponding number of pack nodes.
				*******************************************************/
				memset(&stStream, 0, sizeof(stStream));
				stStream.pstPack = (VENC_PACK_S *)malloc(sizeof(VENC_PACK_S) * stStat.u32CurPacks);

				if (NULL == stStream.pstPack) {
					SAMPLE_PRT("malloc stream pack failed!\n");
					break;
				}

				/*******************************************************
				step 2.4 : call mpi to get one-frame stream
				*******************************************************/
				stStream.u32PackCount = stStat.u32CurPacks;
				s32Ret = TS_MPI_VENC_GetStream(i, &stStream, TS_TRUE);

				if (TS_SUCCESS != s32Ret) {
					free(stStream.pstPack);
					stStream.pstPack = NULL;
					SAMPLE_PRT("TS_MPI_VENC_GetStream failed with %#x!\n", \
							s32Ret);
					break;
				}

				sample_aov_recv_venc_stream(i, &stStream);

				if (0 == i)
				{
					AOV_LOG("Got a AOV frame for channel[%d]\n", VencChn);
					AOV_LOG("@@@@@@@@@@ s32FrameSeq:[%d], frameLen:[%d]\n", s32FrameSeq++, stStream.pstPack[0].u32Len - stStream.pstPack[0].u32Offset);
				}

				/*******************************************************
				step 2.6 : release stream
				*******************************************************/
				s32Ret = TS_MPI_VENC_ReleaseStream(i, &stStream);
				
				if (TS_SUCCESS != s32Ret) {
					SAMPLE_PRT("TS_MPI_VENC_ReleaseStream failed!\n");
					free(stStream.pstPack);
					stStream.pstPack = NULL;
					break;
				}
				
				/*******************************************************
				step 2.7 : free pack nodes
				*******************************************************/
				free(stStream.pstPack);
				stStream.pstPack = NULL;
			}
		}
	}

	//printf("@@@@@ GetVencDone! \n");

	#if 0
	for (i = 0; i < VENC_CHN_NUM; i++) {
	
		s32Ret = TS_MPI_VENC_StopRecvFrame(i);
		if(TS_SUCCESS != s32Ret){
			SAMPLE_PRT("TS_MPI_VENC_StopRecvFrame failed %#x, VencChn=%d\n", s32Ret, i);			
		}
	}
	#endif
	
    return s32Ret;
}

extern int is_mmc_mounted(void);

TS_S32 SAMPLE_AOV_ALGO_Yuv2Rgb(TS_VOID *yuv_image, TS_VOID *rgb_image, TS_U32 image_width,
                               TS_U32 image_height)
{
    ALG_RGB_TYPE_E rgb_type = ALG_RGB_TYPE_RGBA32;
    //TS_ALG_YUV2RGB(yuv_image,rgb_image,image_width,image_height,rgb_type);
    TS_ALG_YUV2RGB(yuv_image, yuv_image + (image_width * image_height), rgb_image, image_width,
                   image_height, image_width, image_height, rgb_type);
    return TS_SUCCESS;
}

TS_U32 SAMPLE_COMM_AOV_ALGO_GetFileSize(FILE *pf)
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

static TS_VOID  *aov_algo_handle;
TS_S32 TS_Common_AOV_ALGO_Proc(ALG_PCPP_DET_RESULT_S *pResult)
{
    static ALG_IMAGE_S AlgoFaceIn;
    TS_S32  s32Ret = TS_FAILURE;
    VIDEO_FRAME_INFO_S frame = {0};
    AlgoFaceIn.s32H = 384;
    AlgoFaceIn.s32W = 640;
    AlgoFaceIn.s32C = 4;
    TS_U32 blkSize = AlgoFaceIn.s32C * AlgoFaceIn.s32H * AlgoFaceIn.s32W;
    TS_U32 blkCnt = 1;
    FILE *pf_cfg = NULL;
    FILE *pf_weight = NULL;
	static TS_U8 *pCfgAddr = NULL;
	static TS_U8 *pWeightAddr = NULL;	
	static TS_U32 u32CfgSize = 0;
	static TS_U32 u32WeightSize = 0;	
    ALG_MODEL_INIT_S param = {0};
    TS_U32 i = 0;
    static int alg_first_run = 1;
	VB_POOL_CONFIG_S stVbPoolCfg;
	VB_POOL poolId;
	VB_BLK VbHandle;
	
	if (1 == alg_first_run)
	{
		stVbPoolCfg.u64BlkSize = blkSize;
		stVbPoolCfg.u32BlkCnt = blkCnt;
		poolId = TS_MPI_VB_CreatePool(&stVbPoolCfg);
	    if (poolId == VB_INVALID_POOLID)
	    {
	        SAMPLE_PRT("failed, blkSize=%lld, count=%d\n",stVbPoolCfg.u64BlkSize, stVbPoolCfg.u32BlkCnt);
	        return TS_FAILURE;
	    }		
		VbHandle = TS_MPI_VB_GetBlock(poolId, blkSize, TS_NULL);
		if (VbHandle == VB_INVALID_HANDLE) {
			SAMPLE_PRT("TS_MPI_VB_GetBlock failed!\n");
			return TS_FAILURE;
		}
		
		TS_U64 phyAddrSrc = TS_MPI_VB_Handle2PhysAddr(VbHandle);
		if (0 == phyAddrSrc) {
			SAMPLE_PRT("TS_MPI_VB_Handle2PhysAddr err! ret:%lld\n", phyAddrSrc);
			return TS_FAILURE;
		}
		
		s32Ret = TS_MPI_VB_MmapPool(poolId);
		if (TS_FAILURE == s32Ret) {
			SAMPLE_PRT("TS_MPI_VB_MmapPool err! ret:%lld\n", phyAddrSrc);
			return TS_FAILURE;
		}

		void *virAddrSrc = NULL;
		TS_MPI_VB_GetBlockVirAddr(poolId, phyAddrSrc, &virAddrSrc);
		AlgoFaceIn.pDataPhy = phyAddrSrc;
		AlgoFaceIn.pData = virAddrSrc;
		memset(virAddrSrc, 0x80, 640 * 384 * 4);
		
		pf_cfg = fopen("pcppdetect_cfg.cfg", "rb");
		pf_weight = fopen("pcppdetect_weight.weight", "rb");
		if ((NULL == pf_cfg) || (NULL == pf_weight))
		{
			SAMPLE_PRT("model file fopen failed !!!\n");
	        return TS_FAILURE;
		}
		u32CfgSize = SAMPLE_COMM_AOV_ALGO_GetFileSize(pf_cfg);
		u32WeightSize = SAMPLE_COMM_AOV_ALGO_GetFileSize(pf_weight);
		pCfgAddr = (TS_U8 *)malloc(u32CfgSize * sizeof(TS_U8));
		pWeightAddr = (TS_U8 *)malloc(u32WeightSize * sizeof(TS_U8));
		
		fread(pCfgAddr, u32CfgSize, 1, pf_cfg);
		fread(pWeightAddr, u32WeightSize, 1, pf_weight);

		/*Alg Pcpp Initialization*/
		param.pGraph = pCfgAddr;
		param.pWeight = pWeightAddr;
		param.u32GraphSize = u32CfgSize;
		param.u32WeightSize = u32WeightSize;
		param.eImageType = ALG_IMAGE_TYPE_INT_HWC_RGB0;
		param.bRneOff = TS_FALSE;
		TS_ALG_SetLogLevel(ALG_LOG_ERROR);
		SAMPLE_PRT("pcpp init\n");
		s32Ret = TS_ALG_PcppDet_Init(&aov_algo_handle, &param);
		if (TS_SUCCESS != s32Ret) {
			SAMPLE_PRT("TS_ALG_PcppDet_Init failed !!!\n");
		}
		SAMPLE_PRT("TS_ALG_PcppDet_Init succeed !!!\n");
		SAMPLE_PRT("PcppDet_GetVersion %s\n", TS_ALG_PcppDet_GetVersion());


		free(pWeightAddr);
		free(pCfgAddr);
		fclose(pf_cfg);
		fclose(pf_weight);

		alg_first_run = 0;
	}
		
    s32Ret = TS_MPI_VPSS_GetChnFrame(0, 1, &frame, 1000);
    if (s32Ret != 0) {
        SAMPLE_PRT("TS_MPI_VPSS_GetChnFrame 0 1 fail %#x\n", s32Ret);
		g_alg_start = TS_TRUE;
		vin_stop();
        return TS_SUCCESS;
    }

	AOV_LOG("TS_MPI_VPSS_GetChnFrame u64VirAddr %llx\n", frame.stVFrame.u64VirAddr[0]);
	g_alg_start = TS_TRUE;
	vin_stop();

	SAMPLE_AOV_ALGO_Yuv2Rgb((TS_VOID *)(uintptr_t)frame.stVFrame.u64VirAddr[0], (AlgoFaceIn.pData + ALG_RGB_CHN * ALG_TOP_PADDING_H * ALG_DETECT_IMAGE_W), 640, 360);
	
	s32Ret = TS_MPI_VPSS_ReleaseChnFrame(0, 1, &frame);
	if (s32Ret != 0) {
		SAMPLE_PRT("TS_MPI_VPSS_ReleaseChnFrame 0 1 fail %#x\n", s32Ret);
	}
	
	/*Call the algorithm module for processing.*/
	AOV_LOG("do pcppdect.\n");
    s32Ret = TS_ALG_PcppDet_Process(aov_algo_handle, &AlgoFaceIn, pResult);
    if (TS_SUCCESS == s32Ret) {
	    for (i = 0; i < pResult->u32ObjNum; i ++) {
	        SAMPLE_PRT("type:[%x].\n", pResult->u8ObjNo[i]);

	        if (pResult->stBox[i].f32Xmin < 0
	            || pResult->stBox[i].f32Xmax > 1
	            || pResult->stBox[i].f32Ymin < 0
	            || pResult->stBox[i].f32Ymax > 1) {
	            SAMPLE_PRT("pcpp detect get invalid box xy=[%f,%f][%f,%f]. skip this one\n",
	                       pResult->stBox[i].f32Xmin, pResult->stBox[i].f32Xmax,
	                       pResult->stBox[i].f32Ymin, pResult->stBox[i].f32Ymax);
	            continue;
	        }
	    }
		AOV_LOG("detected num:[%x].\n", pResult->u32ObjNum);
    }
	else{
		SAMPLE_PRT("TS_ALG_PcppDet_Process failed:[%x].\n", s32Ret);
	}

	#if 0
	SAMPLE_PRT("TS_ALG_PcppDet_Exit.\n");
	s32Ret = TS_ALG_PcppDet_Exit(aov_algo_handle);
	if (0 != s32Ret) {
		SAMPLE_PRT("TS_ALG_PcppDet_Exit error\n");
	}	
	TS_MPI_TRP_RNE_CloseDevice();
	#endif

    return TS_SUCCESS;
}


extern void NTP_syncAgain(void); 

TS_S32 TS_Common_AovDetect(TS_Common_AovHandle_t *pstAovHandle)
{
    TS_CHECK_POINTER(pstAovHandle);

    TS_S32         s32Ret = TS_SUCCESS;

    ALG_PCPP_DET_RESULT_S result = {0};
	s32Ret = TS_Common_AOV_ALGO_Proc(&result);
	if ((TS_SUCCESS == s32Ret) && (result.u32ObjNum > 0))
	{
		//printf("@@@@@ Obj detected in TS_Common_AovDetect! \n");
		pstAovHandle->eCurrentDetResult = E_TS_DET_DETECTED;
	}
	else
	{
		//printf("@@@@@ Obj undetected in TS_Common_AovDetect! \n");
		pstAovHandle->eCurrentDetResult = E_TS_DET_UNDETECTED;
	}

    return s32Ret;
}

TS_S32 TS_Common_AovSetLowFps(TS_Common_AovHandle_t *pstAovHandle)
{
    TS_CHECK_POINTER(pstAovHandle);

    TS_S32           s32Ret    = TS_SUCCESS;

    pstAovHandle->stAovPipeAttr.eLastFps    = pstAovHandle->stAovPipeAttr.eCurrentFps;
    pstAovHandle->stAovPipeAttr.eCurrentFps = E_TS_FPS_LOW;

   
    if (pstAovHandle->stAovPipeAttr.eCurrentFps != pstAovHandle->stAovPipeAttr.eLastFps)
    {
        for (TS_U32 i = 0; i < VENC_CHN_NUM; i++)
        {
			s32Ret = TS_MPI_VENC_RequestIDR(i, TS_TRUE);
			if(s32Ret != TS_SUCCESS)
			{
				SAMPLE_PRT("TS_MPI_VENC_RequestIDR failed %#X, VencChn=%d\n", s32Ret, i);
				return TS_FAILURE;
			}
        }
    }
	
    return s32Ret;
}

TS_S32 TS_Common_AovSetHighFps(TS_Common_AovHandle_t *pstAovHandle)
{
    TS_CHECK_POINTER(pstAovHandle);
    TS_S32           s32Ret = TS_SUCCESS;

    pstAovHandle->stAovPipeAttr.eLastFps    = pstAovHandle->stAovPipeAttr.eCurrentFps;
    pstAovHandle->stAovPipeAttr.eCurrentFps = E_TS_FPS_HIGH;

    if (pstAovHandle->stAovPipeAttr.eCurrentFps != pstAovHandle->stAovPipeAttr.eLastFps)
    {
        for (TS_U32 i = 0; i < VENC_CHN_NUM; i++)
        {
			s32Ret = TS_MPI_VENC_RequestIDR(i, TS_TRUE);
			if(s32Ret != TS_SUCCESS)
			{
				SAMPLE_PRT("TS_MPI_VENC_RequestIDR failed %#X, VencChn=%d\n", s32Ret, i);
				return TS_FAILURE;
			}
        }
    }
	
    return s32Ret;
}

TS_S32 TS_Common_AovGetDefaultAttr(TS_Common_AovHandle_t *pstAovHandle)
{
    TS_CHECK_POINTER(pstAovHandle);

    //MI_SNR_PlaneInfo_t stPlaneInfo;

    pstAovHandle->stAovPipeAttr.stChnPortIsp[0].enModId    = TS_ID_ISP;
    pstAovHandle->stAovPipeAttr.stChnPortIsp[0].s32DevId  = 0;
    pstAovHandle->stAovPipeAttr.stChnPortIsp[0].s32ChnId  = 0;

    pstAovHandle->stAovPipeAttr.stChnPortSclPreview[0].enModId    = TS_ID_VPSS;
    pstAovHandle->stAovPipeAttr.stChnPortSclPreview[0].s32DevId  = 0;
    pstAovHandle->stAovPipeAttr.stChnPortSclPreview[0].s32ChnId  = 0;

    pstAovHandle->stAovPipeAttr.stChnPortSclDetect[0].enModId    = TS_ID_VPSS;
    pstAovHandle->stAovPipeAttr.stChnPortSclDetect[0].s32DevId  = 0;
    pstAovHandle->stAovPipeAttr.stChnPortSclDetect[0].s32ChnId  = 0;

    pstAovHandle->stAovPipeAttr.stChnPortVenc[0].enModId    = TS_ID_VENC;
    pstAovHandle->stAovPipeAttr.stChnPortVenc[0].s32DevId  = 0;
    pstAovHandle->stAovPipeAttr.stChnPortVenc[0].s32ChnId  = 0;

    pstAovHandle->stAovPipeAttr.stChnPortRgnAttached[0].enModId    = TS_ID_VENC;
    pstAovHandle->stAovPipeAttr.stChnPortRgnAttached[0].s32DevId  = 0;
    pstAovHandle->stAovPipeAttr.stChnPortRgnAttached[0].s32ChnId  = 0;
    //pstAovHandle->stAovPipeAttr.stChnPortRgnAttached[0].s32PortId = 0;

    pstAovHandle->stAovPipeAttr.stVifParam[0].u8SensorIndex = 0xFF;
    pstAovHandle->stAovPipeAttr.stVifParam[0].u32SnrPadId   = 0;
    pstAovHandle->stAovPipeAttr.stVifParam[0].u32VifDevId   = 0;
    pstAovHandle->stAovPipeAttr.stVifParam[0].u32VifGroupId = 0;
    pstAovHandle->stAovPipeAttr.stVifParam[0].u32VifPortId  = 0;

    if (pstAovHandle->stAovPipeAttr.u32SensorNum == 2)
    {
        pstAovHandle->stAovPipeAttr.stChnPortIsp[1].enModId    = TS_ID_ISP;
        pstAovHandle->stAovPipeAttr.stChnPortIsp[1].s32DevId  = 0;
        pstAovHandle->stAovPipeAttr.stChnPortIsp[1].s32ChnId  = 1;

        pstAovHandle->stAovPipeAttr.stChnPortSclPreview[1].enModId    = TS_ID_VPSS;
        pstAovHandle->stAovPipeAttr.stChnPortSclPreview[1].s32DevId  = 0;
        pstAovHandle->stAovPipeAttr.stChnPortSclPreview[1].s32ChnId  = 1;

        pstAovHandle->stAovPipeAttr.stChnPortSclDetect[1].enModId    = TS_ID_VPSS;
        pstAovHandle->stAovPipeAttr.stChnPortSclDetect[1].s32DevId  = 0;
        pstAovHandle->stAovPipeAttr.stChnPortSclDetect[1].s32ChnId  = 1;

        pstAovHandle->stAovPipeAttr.stChnPortVenc[1].enModId    = TS_ID_VENC;
        pstAovHandle->stAovPipeAttr.stChnPortVenc[1].s32DevId  = 0;
        pstAovHandle->stAovPipeAttr.stChnPortVenc[1].s32ChnId  = 1;

        pstAovHandle->stAovPipeAttr.stChnPortRgnAttached[1].enModId    = TS_ID_VENC;
        pstAovHandle->stAovPipeAttr.stChnPortRgnAttached[1].s32DevId  = 0;
        pstAovHandle->stAovPipeAttr.stChnPortRgnAttached[1].s32ChnId  = 1;
        //pstAovHandle->stAovPipeAttr.stChnPortRgnAttached[1].s32PortId = 0;

        pstAovHandle->stAovPipeAttr.stVifParam[1].u8SensorIndex = 0xFF;
        pstAovHandle->stAovPipeAttr.stVifParam[1].u32SnrPadId   = 2;
        pstAovHandle->stAovPipeAttr.stVifParam[1].u32VifDevId   = 4;
        pstAovHandle->stAovPipeAttr.stVifParam[1].u32VifGroupId = 1;
        pstAovHandle->stAovPipeAttr.stVifParam[1].u32VifPortId  = 0;
    }
    pstAovHandle->stAovParam.u32SuspendTime = 1; // Second

    //pstAovHandle->stAovPipeAttr.stAudioParam.stAiDevId    = 0;
    //pstAovHandle->stAovPipeAttr.stAudioParam.stAoDevId    = 0;
    pstAovHandle->stAovPipeAttr.stAudioParam.stAiChnGrpId = 0;

    pstAovHandle->eCurrentWakeupType = E_TS_WAKEUP_PREVIEW;
    pstAovHandle->eLastWakeupType    = E_TS_WAKEUP_PREVIEW;
    pstAovHandle->eCurrentDetResult  = E_TS_DET_UNDETECTED;
    pstAovHandle->eLastDetResult     = E_TS_DET_UNDETECTED;

    /* 冷启动直接进高帧率 */
    pstAovHandle->stAovPipeAttr.eCurrentFps = E_TS_FPS_HIGH;
    pstAovHandle->stAovPipeAttr.eLastFps    = E_TS_FPS_LOW;

    pstAovHandle->stAovPipeAttr.eCurrentLight = E_TS_LIGHT_BRIGHT;
    pstAovHandle->stAovPipeAttr.eLastLight    = E_TS_LIGHT_BRIGHT;

    pstAovHandle->stAovPipeAttr.pstDetBufHandle = NULL;

    //memset(&pstAovHandle->stSNRSleepParam, 0x00, sizeof(TS_Common_SNRSleepParam_t));

    strcpy(pstAovHandle->stAovParam.au8StreamDumpPath, ".");

    // For auto test
    pstAovHandle->stAutoTestParam.bAutoTest = TS_FALSE;
    memset(&pstAovHandle->stAutoTestParam.stTargetDetected, 0x00, sizeof(struct timeval));
    memset(&pstAovHandle->stAutoTestParam.stTargetBufferGet, 0x00, sizeof(struct timeval));
    memset(pstAovHandle->stAutoTestParam.au8KeyBoardInput, '*', sizeof(pstAovHandle->stAutoTestParam.au8KeyBoardInput));

    // For Aux Conv
    pstAovHandle->stAovSWLightSensorParam.bEnableSWLightSensor        = TS_FALSE;
    pstAovHandle->stAovSWLightSensorParam.u32StableFramesBeforeTurnIr = 0;
    pstAovHandle->stAovSWLightSensorParam.u32StableFramesAfterTurnIr  = 0;
    pstAovHandle->stAovSWLightSensorParam.bCurrentRegardedStable      = TS_TRUE;
    pstAovHandle->stAovSWLightSensorParam.bLastRegardedStable         = TS_TRUE;
    pstAovHandle->stAovSWLightSensorParam.bKeep                       = TS_FALSE;
    pstAovHandle->stAovSWLightSensorParam.bFlagTurnIRLedCut           = TS_FALSE;

    // For light misc
    memset(&pstAovHandle->stLightMiscCtlParam, 0x00, sizeof(TS_Common_AovLightMiscCtlParam_t));
    // For HW light sensor
    pstAovHandle->stLightMiscCtlParam.stAovHWLightSensorParam.bEnableHWLightSensor = TS_FALSE;
    pstAovHandle->stLightMiscCtlParam.stAovHWLightSensorParam.lastLux              = 0;
    pstAovHandle->stLightMiscCtlParam.stAovHWLightSensorParam.u32DiffLux           = 30;
    pstAovHandle->stLightMiscCtlParam.stAovHWLightSensorParam.s32TigMode           = 0;
    pstAovHandle->stLightMiscCtlParam.stAovHWLightSensorParam.u8LastIndex          = 0;
    pstAovHandle->stLightMiscCtlParam.stAovHWLightSensorParam.bUpdateLight         = TS_FALSE;
    // For light ctl
    pstAovHandle->stLightMiscCtlParam.stAovLightCtlParam.stLightCtlAttr.controlType     = E_CONTROL_TYPE_LONG_TERM_OFF;
    pstAovHandle->stLightMiscCtlParam.stAovLightCtlParam.stLightCtlAttr.lightType       = E_LIGHT_TYPE_IR;
    pstAovHandle->stLightMiscCtlParam.stAovLightCtlParam.stLightCtlAttr.lightIntensity  = 0;
    pstAovHandle->stLightMiscCtlParam.stAovLightCtlParam.stLightCtlAttr.delayOpenTimeMs = 0;
    pstAovHandle->stLightMiscCtlParam.stAovLightCtlParam.eSwitchState                   = E_SWITCH_STATE_KEEP;

    // For fast ae
    pstAovHandle->stFastAEParam.bEnableFastAE = TS_FALSE;
    pstAovHandle->stFastAEParam.bIsDoFastAE   = TS_FALSE;

    // For stresstest
    pstAovHandle->bStressTest = TS_FALSE;

    pstAovHandle->stAovParam.u32WriteStreamTriggerNum = 300;
    pstAovHandle->stAovParam.u32WriteStreamTriggerSize = 1 * 1024 * 1024; //4194304; //4M
    pstAovHandle->stAovParam.u32WriteStreamTriggerTime = 300000;//10min

    return TS_SUCCESS;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

