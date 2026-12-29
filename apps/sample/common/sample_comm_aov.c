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
#include "sample_comm_aov.h"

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
#define VENC_STREAM_BUF_SIZE (2 * 1024 * 1024)  /* Note: the buffer size must large than Max(VENC_STREM_NORMAL_SAVE_NUM, VENC_STREM_AOV_SAVE_NUM)*Max(1 encode frame size)*/
#define VENC_STREAM_BUF_NUM (2)
#define VENC_STREM_AOV_SAVE_NUM (1)
#define VENC_STREM_FIRST_SAVE_NUM (10)
#define VENC_STREM_NORMAL_SAVE_NUM (260)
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
#define VIN_SWITCH_EN	1
#define VPE_VALID		1   /* use vin ctrl, no need wait vpe valid */

#define AOV_MAX_FILE_SIZE		209715200 //200MB   

typedef enum sampl_aov_work_mode {
    SAMPLE_AOV_WORK_MODE_AOV = 0,
    SAMPLE_AOV_WORK_MODE_NORMAL,
} sampl_aov_work_mode_E;

typedef enum sampl_aov_algo_det {
    SAMPLE_AOV_NOT_DETECT = 0,
    SAMPLE_AOV_DETECT,
} sampl_aov_algo_det_E;

typedef struct sample_aov_venc_buf {
    TS_U8 buf[VENC_STREAM_BUF_NUM][VENC_STREAM_BUF_SIZE];
    TS_U32 buf_valid_size[VENC_STREAM_BUF_NUM];
    TS_U8 currrnt_buf_num;
    TS_U8 save_file_flag;
} sample_aov_venc_stream_buf_t;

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

typedef struct tsSAMPLE_VENC_GETSTREAM_PARA_S
{
    TS_BOOL bThreadStart;
    VENC_CHN VeChn[VENC_MAX_CHN_NUM];
    TS_S32  s32Cnt;
    TS_U32  u32GetStreamCnt[VENC_MAX_CHN_NUM];
	SAMPLE_VENC_CONSUME_TYPE consume_type;
} SAMPLE_VENC_GETSTREAM_PARA_S;

sem_t conv_sem;
sem_t det_done_sem;
sem_t encode_done_sem;
sem_t suspend_det_done_sem;
sem_t suspend_encode_done_sem;
sem_t save_stream_sem;
sem_t save_stream_done_sem;


static pthread_t gs_AlgProcPid;
static pthread_t save_file_pid;
static TS_VOID  *aov_algo_handle;
static int venc_stream_debug_file_cnt = 0;  /* debug use*/
static TS_U32 __attribute__((unused)) alg_run_cnt = 0;
static char *stream_0_save_path = "/media/mmcblk0p1/stream0";
static char *stream_1_save_path = "/media/mmcblk0p1/stream1";
static sample_aov_suspend_ctrl_t g_sample_aov_suspend_ctrl = {0};
static sample_aov_venc_stream_buf_t g_aov_venc_stream0_buf = {0};
static sample_aov_venc_stream_buf_t g_aov_venc_stream1_buf = {0};
static TS_U32 stream_total_size[2] = {0};
static char g_venc_save_path[128] = {0};
static SAMPLE_VENC_GETSTREAM_PARA_S gs_stPara;
static pthread_t gs_VencPid;
static volatile TS_BOOL bReqIDRFlag = TS_FALSE;

extern int g_aov_rounds;

static int ts_suspend(void);
static int sample_synchronous_init(void);
static int sample_aov_venc_stream_buf_init(sample_aov_venc_stream_buf_t *aov_venc_stream_buf);
static int sample_aov_venc_stream_buf_recv_stream(char buf_num,
sample_aov_venc_stream_buf_t *aov_venc_stream_buf, TS_U8 *stream, TS_U32 stream_len);
static TS_VOID *sample_aov_venc_stream_save_stream_proc(TS_VOID *p);
static int sample_aov_start_save_venc_strem();
static int sample_aov_recv_venc_stream(int chnl, VENC_STREAM_S *pstStream);
__attribute__((unused))static int sample_aov_start_venc_recv(void);
__attribute__((unused))static int sample_aov_empty_venc_stream_buf();
__attribute__((unused))static int sample_aov_wait_venc_strem_save_done();
static TS_VOID *sample_aov_suspend_proc(TS_VOID *p);
static int sample_aov_suspend_ctrl_init();
static int sample_aov_suspend_ctrl_set_to_aov_mode();
static int sample_aov_suspend_ctrl_set_to_normal_mode();
__attribute__((unused))static int sample_aov_change_work_mode(sampl_aov_work_mode_E work_mode);
__attribute__((unused))static int sample_aov_pipeline_ready(void);
__attribute__((unused))static int sample_aov_insmod_mmc(void);
__attribute__((unused))static int sample_aov_rmmod_mmc(void);
__attribute__((unused))static int sample_enable_mmc_cd(void);
__attribute__((unused))static int sample_disable_mmc_cd(void);
__attribute__((unused))static int sample_mmc_ctrl(int ctrl);
int static sample_aov_venc_stream_save_stream(sample_aov_venc_stream_buf_t *aov_venc_stream_buf, char *file_name, TS_U32 *pstream_size);
__attribute__((unused))static int sample_aov_wait_fps();


int aovwrFd = 0;
TS_U32 g_vin_stop_en = false;
TS_U32 g_alg_start = false;
TS_U32 g_enc_start = false;

TS_U32 g_vin_stop_cnt = 0;
TS_U32 g_vin_restart_cnt = 0;

#if 1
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

static int sample_aov_wait_fps()
{
    TS_S32 s32Ret;
    TS_U8 fps_change_success = 0;
    VI_PIPE_STATUS_S pstStatus = {0};
    SAMPLE_PRT("sample_aov_wait_fps enter\n");

    while (3 != fps_change_success) {
        s32Ret = TS_MPI_VI_QueryPipeStatus(0, &pstStatus);

        if (TS_SUCCESS != s32Ret) {
            SAMPLE_PRT("TS_MPI_VI_QueryPipeStatus faild with %#x\n", s32Ret);
        }

        //SAMPLE_PRT("vipip 0 fps : %d\n", pstStatus.u32FrameRate);

        if (pstStatus.fFrameRate == 30) {
            fps_change_success |= 1 << 0;
        }

        s32Ret = TS_MPI_VI_QueryPipeStatus(1, &pstStatus);

        if (TS_SUCCESS != s32Ret) {
            SAMPLE_PRT("TS_MPI_VI_QueryPipeStatus faild with %#x\n", s32Ret);
        }

        //SAMPLE_PRT("vipip 1 fps : %d\n", pstStatus.u32FrameRate);

        if (pstStatus.fFrameRate == 30) {
            fps_change_success |= 1 << 1;
        }

        usleep(20 * 1000);
    }

    SAMPLE_PRT("sample_aov_wait_fps exit\n");
    return 0;
}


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

static int sample_aov_change_work_mode(sampl_aov_work_mode_E work_mode)
{
    // TS_S32 s32Ret = TS_SUCCESS;
    // VENC_RECV_PIC_PARAM_S  stRecvParam;
    SAMPLE_PRT("change work mode:%d enter.\n", work_mode);

    if (work_mode == SAMPLE_AOV_WORK_MODE_AOV) {
        if (SAMPLE_AOV_WORK_MODE_AOV != g_sample_aov_suspend_ctrl.work_mode) {
            sample_aov_suspend_ctrl_set_to_aov_mode();
            // TS_MPI_VENC_StopRecvFrame(0);
            // TS_MPI_VENC_StopRecvFrame(1);

            #if defined(AOV_CV2003_INIT_FPS_30)
			ISP_PUB_ATTR_S      stPubAttr;
			s32Ret = TS_MPI_ISP_GetPubAttr(0, &stPubAttr);
            if (s32Ret != TS_SUCCESS) {
                SAMPLE_PRT("GetPubAttr failed with %#x!\n", s32Ret);
            }
            stPubAttr.f32FrameRate = 30.0f;
            s32Ret = TS_MPI_ISP_SetPubAttr(0, &stPubAttr);

            if (s32Ret != TS_SUCCESS) {
                SAMPLE_PRT("setPubAttr failed with %#x!\n", s32Ret);
            }

            s32Ret = TS_MPI_ISP_GetPubAttr(1, &stPubAttr);

            if (s32Ret != TS_SUCCESS) {
                SAMPLE_PRT("GetPubAttr failed with %#x!\n", s32Ret);
            }

            stPubAttr.f32FrameRate = 30.0f;
            s32Ret = TS_MPI_ISP_SetPubAttr(1, &stPubAttr);

            if (s32Ret != TS_SUCCESS) {
                SAMPLE_PRT("setPubAttr failed with %#x!\n", s32Ret);
            }
			sample_aov_wait_fps();
			#endif
        }
    } else if (work_mode == SAMPLE_AOV_WORK_MODE_NORMAL) {
        if (SAMPLE_AOV_WORK_MODE_NORMAL != g_sample_aov_suspend_ctrl.work_mode) {
            sample_aov_suspend_ctrl_set_to_normal_mode();
            // TS_MPI_VENC_StopRecvFrame(0);
            // TS_MPI_VENC_StopRecvFrame(1);

            // stRecvParam.s32RecvPicNum = VENC_STREM_NORMAL_SAVE_NUM;
            // s32Ret = TS_MPI_VENC_StartRecvFrame(0, &stRecvParam);
            // if (TS_SUCCESS != s32Ret) {
            //     SAMPLE_PRT("TS_MPI_VENC_StartRecvPic faild with%#x! \n", s32Ret);
            // }

            // s32Ret = TS_MPI_VENC_StartRecvFrame(1, &stRecvParam);
            // if (TS_SUCCESS != s32Ret) {
            //     SAMPLE_PRT("TS_MPI_VENC_StartRecvPic faild with%#x! \n", s32Ret);
            // }
			#if defined(AOV_CV2003_INIT_FPS_30)
			ISP_PUB_ATTR_S      stPubAttr;
            s32Ret = TS_MPI_ISP_GetPubAttr(0, &stPubAttr);
            if (s32Ret != TS_SUCCESS) {
                SAMPLE_PRT("GetPubAttr failed with %#x!\n", s32Ret);
            }
			
            stPubAttr.f32FrameRate = 15.0f;
            s32Ret = TS_MPI_ISP_SetPubAttr(0, &stPubAttr);

            if (s32Ret != TS_SUCCESS) {
                SAMPLE_PRT("setPubAttr failed with %#x!\n", s32Ret);
            }

            s32Ret = TS_MPI_ISP_GetPubAttr(1, &stPubAttr);

            if (s32Ret != TS_SUCCESS) {
                SAMPLE_PRT("GetPubAttr failed with %#x!\n", s32Ret);
            }

            stPubAttr.f32FrameRate = 15.0f;
            s32Ret = TS_MPI_ISP_SetPubAttr(1, &stPubAttr);

            if (s32Ret != TS_SUCCESS) {
                SAMPLE_PRT("setPubAttr failed with %#x!\n", s32Ret);
            }
			#endif
        }
    }

    SAMPLE_PRT("change work mode:%d exit.\n", work_mode);
    return 0;
}

static int sample_aov_empty_venc_stream_buf()
{
    TS_U8 temp_buf_index = 0;
    TS_S32 temp_stream_size = 0;
    char file_name[50] = {0};
    SAMPLE_PRT("sample_aov_empty_venc_stream_buf enter\n");
    // sample_aov_wait_venc_strem_save_done();
	#if INSMOD_MMC_KO
    sample_aov_insmod_mmc();
	#endif
	SAMPLE_PRT("write file stream 1\n");
    temp_buf_index = g_aov_venc_stream1_buf.currrnt_buf_num;
    temp_stream_size = g_aov_venc_stream1_buf.buf_valid_size[temp_buf_index];
    sprintf(file_name, "%s_%d.h264", stream_1_save_path, venc_stream_debug_file_cnt);
    FILE *fp = fopen(file_name, "a+");

    if (NULL == fp) {
        SAMPLE_PRT("venc stream open faile\n");
    }

    fseek(fp, 0L, SEEK_END);
    fwrite(&g_aov_venc_stream1_buf.buf[temp_buf_index], 1, temp_stream_size, fp);
    fflush(fp);
    fsync(fileno(fp));
    fclose(fp);
    fp = NULL;
    g_aov_venc_stream1_buf.buf_valid_size[temp_buf_index] = 0;
	SAMPLE_PRT("write file stream 0\n");
    temp_buf_index = g_aov_venc_stream0_buf.currrnt_buf_num;
    temp_stream_size = g_aov_venc_stream0_buf.buf_valid_size[temp_buf_index];
    sprintf(file_name, "%s_%d.h264", stream_0_save_path, venc_stream_debug_file_cnt);
    fp = fopen(file_name, "a+");
    if (NULL == fp) {
        SAMPLE_PRT("venc stream open faile\n");
    }
    fseek(fp, 0L, SEEK_END);
    fwrite(&g_aov_venc_stream0_buf.buf[temp_buf_index], 1, temp_stream_size, fp);
    fflush(fp);
    fsync(fileno(fp));
    fclose(fp);
	#if INSMOD_MMC_KO
	sample_aov_rmmod_mmc();
	#endif
    g_aov_venc_stream0_buf.buf_valid_size[temp_buf_index] = 0;
    SAMPLE_PRT("sample_aov_empty_venc_stream_buf exit\n");
    return 0;
}

static int sample_synchronous_init(void)
{
    sem_init(&conv_sem, 0, 0);
    sem_init(&det_done_sem, 0, 0);
    sem_init(&encode_done_sem, 0, 0);
    sem_init(&save_stream_sem, 0, 0);
    sem_init(&save_stream_done_sem, 0, 0);
    sem_init(&suspend_det_done_sem, 0, 1);
    sem_init(&suspend_encode_done_sem, 0, 1);

    return 0;
}

static int sample_aov_wait_venc_strem_save_done()
{
    SAMPLE_PRT("wait_venc_strem_save_done!\n");

    if (1 == g_aov_venc_stream0_buf.save_file_flag 
        || 1 == g_aov_venc_stream1_buf.save_file_flag) {
        if (1 == g_aov_venc_stream0_buf.save_file_flag)
            SAMPLE_PRT("need save_stream_0!\n");
        if (1 == g_aov_venc_stream1_buf.save_file_flag)
            SAMPLE_PRT("need save_stream_1!\n");
        sem_post(&save_stream_sem);
        sem_wait(&save_stream_done_sem);
    }

#ifdef RELEASE_MODE
    if (g_sample_aov_suspend_ctrl.aov_rounds == g_sample_aov_suspend_ctrl.aov_total) {
        SAMPLE_PRT("aov rounds end!\n");
        sem_post(&save_stream_sem);
        sem_wait(&save_stream_done_sem);
    }
#endif

    return 0;
}

static int sample_aov_suspend_ctrl_set_to_aov_mode()
{
    g_sample_aov_suspend_ctrl.frame_total = VENC_STREM_AOV_SAVE_NUM;
    g_sample_aov_suspend_ctrl.venc_stream0_num = 0;
    g_sample_aov_suspend_ctrl.venc_stream1_num = 0;
    g_sample_aov_suspend_ctrl.work_mode = SAMPLE_AOV_WORK_MODE_AOV;
    g_sample_aov_suspend_ctrl.algo_result = SAMPLE_AOV_NOT_DETECT;

    return 0;
}

static int sample_set_to_aov_mode_first_time()
{
#ifdef RELEASE_MODE
    g_sample_aov_suspend_ctrl.aov_end_flag = 0;
    g_sample_aov_suspend_ctrl.aov_rounds = 0;
    g_sample_aov_suspend_ctrl.aov_total = g_aov_rounds;
#endif
    sample_aov_suspend_ctrl_set_to_aov_mode();

    return 0;
}

static int sample_aov_suspend_ctrl_set_to_normal_mode()
{
    g_sample_aov_suspend_ctrl.frame_total = VENC_STREM_NORMAL_SAVE_NUM;
    g_sample_aov_suspend_ctrl.venc_stream0_num = 0;
    g_sample_aov_suspend_ctrl.venc_stream1_num = 0;
    g_sample_aov_suspend_ctrl.work_mode = SAMPLE_AOV_WORK_MODE_NORMAL;
    g_sample_aov_suspend_ctrl.algo_result = SAMPLE_AOV_NOT_DETECT;

    return 0;
}



void vin_stop_en(void)
{
#if VIN_SWITCH_EN
	g_vin_stop_en = true;
    if (SAMPLE_AOV_WORK_MODE_AOV == g_sample_aov_suspend_ctrl.work_mode) {
        g_alg_start = false;
        g_enc_start = false;
     } else if (SAMPLE_AOV_WORK_MODE_NORMAL == g_sample_aov_suspend_ctrl.work_mode) {
        g_alg_start = true;         /* sample normal mode do not detect */
        g_enc_start = false;
     }   
#endif
	return;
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
	if ((g_vin_stop_en == true) && 
		(g_alg_start == true) && 
		(g_enc_start == true)) {
		g_vin_stop_en = false;
		/* only for tx5112 */
        vin_ctrl(1);
		g_vin_stop_cnt++;
		SAMPLE_PRT("------vin_stop %u------\r\n", g_vin_stop_cnt);
	}
#endif
	return;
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


TS_S32 SAMPLE_COMM_AOV_SET_VinRecvNum(int num)
{
    vin_recv_num(num);
    
    return TS_SUCCESS;
}

static int sample_aov_start_venc_recv(void)
{
    TS_S32 s32Ret = TS_SUCCESS;
    VENC_RECV_PIC_PARAM_S  stRecvParam;

    stRecvParam.s32RecvPicNum = VENC_STREM_AOV_SAVE_NUM;
    s32Ret = TS_MPI_VENC_StartRecvFrame(0, &stRecvParam);
    if (TS_SUCCESS != s32Ret) {
        SAMPLE_PRT("TS_MPI_VENC_StartRecvPic faild with%#x! \n", s32Ret);
    }
    s32Ret = TS_MPI_VENC_StartRecvFrame(1, &stRecvParam);
    if (TS_SUCCESS != s32Ret) {
        SAMPLE_PRT("TS_MPI_VENC_StartRecvPic faild with%#x! \n", s32Ret);
    }    

    return s32Ret;
}

static int soc_getWakeSrc(int *value)
{
    FILE *fp = NULL;
    int val = -1;
    int ret = 0;
    if (value == NULL) return -1;
    fp = fopen("/sys/class/gpio/gpio504/value", "r");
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

/*sample状态切换控制线程*/
static TS_VOID *sample_aov_suspend_proc(TS_VOID *p)
{
    static TS_U32 s32FrameSeq = 0;
	struct sysinfo info;
	int iRetVal = -1;/*用于获取函数的返回值，默认为-1*/
	int wakeSrc = 0; //[0:AOV, 1:4G]
	VENC_RECV_PIC_PARAM_S  stRecvParam = {0};
	TS_U32 vencNum = 2;
	int i;

	system("echo 504 > /sys/class/gpio/export");
	system("echo in > /sys/class/gpio/gpio504/direction");
	
    while (1) {
        if (SAMPLE_AOV_WORK_MODE_AOV == g_sample_aov_suspend_ctrl.work_mode) {            
            if (0 != g_sample_aov_suspend_ctrl.aov_total){
                g_sample_aov_suspend_ctrl.aov_rounds++;
            }
			
            sample_aov_suspend_ctrl_set_to_aov_mode();
            sem_wait(&det_done_sem);
			SAMPLE_PRT("----- [aov]:get det done ----- \n");
        }
		
        sem_wait(&encode_done_sem);
		SAMPLE_PRT("----- [aov]:get venc done ----- \n");

#if EMPTY_VENC_STREAM_BUF
        sample_aov_empty_venc_stream_buf();
#else
        sample_aov_wait_venc_strem_save_done();
#endif
		wakeSrc = 0; //[0:AOV, 1:4G],用4G唤醒模拟PIR触发，测试电池相机PIR触发场景

        if (SAMPLE_AOV_WORK_MODE_NORMAL == g_sample_aov_suspend_ctrl.work_mode) {
            sample_aov_change_work_mode(SAMPLE_AOV_WORK_MODE_AOV);
        } 
		else {
	        soc_getWakeSrc(&wakeSrc);
	        if (wakeSrc != 0){
	            SAMPLE_PRT("kurbylee: wakeup from 4G module; wakeSrc:%d;\n", wakeSrc);
	        }
		}
		
        if (SAMPLE_AOV_WORK_MODE_AOV == g_sample_aov_suspend_ctrl.work_mode) {
            if ((SAMPLE_AOV_NOT_DETECT == g_sample_aov_suspend_ctrl.algo_result) && (0 == wakeSrc)) {    
				//SAMPLE_PRT("---- start set vin! ----\n");
                SAMPLE_PRT("suspend\n");
                fflush(stdout);
                fsync(fileno(stdout));
                ts_suspend();
				//SAMPLE_COMM_AOV_SET_VinRecvNum(VENC_STREM_AOV_SAVE_NUM);
				stRecvParam.s32RecvPicNum = VENC_STREM_AOV_SAVE_NUM;
				for (i = 0; i < vencNum; i++) {
					if (TS_TRUE == bReqIDRFlag)
					{
						iRetVal = TS_MPI_VENC_RequestIDR(i, TS_TRUE);
						if(iRetVal != TS_SUCCESS)
						{
							SAMPLE_PRT("TS_MPI_VENC_RequestIDR failed %#X\n", iRetVal);
						}
					}
				
					iRetVal = TS_MPI_VENC_StartRecvFrame(i, &stRecvParam);
					if (iRetVal) {
						SAMPLE_PRT("TS_MPI_VENC_StartRecvFrame %d failed 0x%x\n", i, iRetVal);
					}
				}

				if (TS_TRUE == bReqIDRFlag) {
					bReqIDRFlag = TS_FALSE;
				}
				
				vin_stop_en();
				system("hwclock -s");
				iRetVal = sysinfo(&info);
                //TS_MPI_ISP_Reset_Luma_Stable();
                SAMPLE_PRT("resume, seq[%d], iRetVal:%d, totalram: %lu, freeram: %lu \n", s32FrameSeq++, iRetVal, info.totalram, info.freeram);

				#ifdef RELEASE_MODE
                if ((g_sample_aov_suspend_ctrl.aov_rounds == g_sample_aov_suspend_ctrl.aov_total)
                                                    && (g_sample_aov_suspend_ctrl.aov_total > 0)) {
                    g_sample_aov_suspend_ctrl.aov_end_flag = 1;
                    //SAMPLE_COMM_DEBUG_LOOP_STOP();
                    sem_post(&save_stream_sem);
                    sem_post(&suspend_det_done_sem);
                    sem_post(&suspend_encode_done_sem);
                    break;
                }
				#endif
            } 
			else {
				//低帧率切到高帧率时，AOV录像先写文件
				sem_post(&save_stream_sem);
				sem_wait(&save_stream_done_sem);
			
                //SAMPLE_COMM_AOV_SET_VinRecvNum(260);//VENC_STREM_NORMAL_SAVE_NUM
				vin_restart();

				stRecvParam.s32RecvPicNum = -1;
				for (i = 0; i < vencNum; i++) {
					if (TS_TRUE == bReqIDRFlag)
					{
						iRetVal = TS_MPI_VENC_RequestIDR(i, TS_TRUE);
						if(iRetVal != TS_SUCCESS)
						{
							SAMPLE_PRT("TS_MPI_VENC_RequestIDR failed %#X, VencChn=%d\n", iRetVal, i);
						}
					}
				
					iRetVal = TS_MPI_VENC_StopRecvFrame(i);
					if(TS_SUCCESS != iRetVal){
						SAMPLE_PRT("TS_MPI_VENC_StopRecvFrame failed %#x, VencChn=%d\n", iRetVal, i);			
					}
				
					iRetVal = TS_MPI_VENC_StartRecvFrame(i, &stRecvParam);
					if (iRetVal) {
						SAMPLE_PRT("TS_MPI_VENC_StartRecvFrame %d failed 0x%x\n", i, iRetVal);
					}
				}

				if (TS_TRUE == bReqIDRFlag) {
					bReqIDRFlag = TS_FALSE;
				}
				
                sample_aov_change_work_mode(SAMPLE_AOV_WORK_MODE_NORMAL);
            }
        }
      
        if (SAMPLE_AOV_WORK_MODE_AOV == g_sample_aov_suspend_ctrl.work_mode) {
            sem_post(&suspend_det_done_sem);
        }
		
        sem_post(&suspend_encode_done_sem);
		
    }

    return NULL;
}


int sample_aov_suspend_ctrl_init()
{    
    sample_set_to_aov_mode_first_time();
    pthread_create(&g_sample_aov_suspend_ctrl.suspend_proc_pid, 0, sample_aov_suspend_proc,
                   NULL);
    return 0;
}

static int sample_aov_recv_venc_stream(int chnl, VENC_STREAM_S *pstStream)
{
    TS_U8 *stream_addr = (TS_U8 *)(pstStream->pstPack[0].pu8Addr + pstStream->pstPack[0].u32Offset);
    TS_S32 stream_len = pstStream->pstPack[0].u32Len - pstStream->pstPack[0].u32Offset;

    if (0 == chnl) {
        if (g_sample_aov_suspend_ctrl.venc_stream0_num < g_sample_aov_suspend_ctrl.frame_total) {
            sample_aov_venc_stream_buf_recv_stream(chnl, &g_aov_venc_stream0_buf, stream_addr, stream_len);
            g_sample_aov_suspend_ctrl.venc_stream0_num++;
            //SAMPLE_PRT("venc_stream0_num:%d total:%d\n", g_sample_aov_suspend_ctrl.venc_stream0_num,g_sample_aov_suspend_ctrl.frame_total);
        }
    } else if (1 == chnl) {
        if (g_sample_aov_suspend_ctrl.venc_stream1_num < g_sample_aov_suspend_ctrl.frame_total) {
            sample_aov_venc_stream_buf_recv_stream(chnl, &g_aov_venc_stream1_buf, stream_addr, stream_len);
            g_sample_aov_suspend_ctrl.venc_stream1_num++;
            //SAMPLE_PRT("venc_stream1_num:%d total:%d\n", g_sample_aov_suspend_ctrl.venc_stream1_num, g_sample_aov_suspend_ctrl.frame_total);
        }
    }

    return 0;
}

static int sample_aov_start_save_venc_strem()
{
    pthread_create(&save_file_pid, 0, sample_aov_venc_stream_save_stream_proc,
                   NULL);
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
		//SAMPLE_PRT("temp_buf_index:%d, temp_stream_size:%d\n", temp_buf_index, temp_stream_size);
		
        fwrite(aov_venc_stream_buf->buf[temp_buf_index], 1, temp_stream_size, fp);
		stream_size += temp_stream_size;
        aov_venc_stream_buf->buf_valid_size[temp_buf_index] = 0;
        fflush(fp);
        fsync(fileno(fp));
    }   
    temp_buf_index = aov_venc_stream_buf->currrnt_buf_num;
    temp_stream_size = aov_venc_stream_buf->buf_valid_size[temp_buf_index];
	//SAMPLE_PRT("temp_buf_index:%d, temp_stream_size:%d\n", temp_buf_index, temp_stream_size);
	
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

static TS_VOID *sample_aov_venc_stream_save_stream_proc(TS_VOID *p)
{
    char file_name[50];
	TS_U32 stream_size = 0;

    while (1) {
        SAMPLE_PRT("wait stream sem\n");
        sem_wait(&save_stream_sem);
		SAMPLE_PRT("----- [aov]:get save_stream_sem ----- \n");
        if (g_sample_aov_suspend_ctrl.aov_end_flag) 
            break;
		#if INSMOD_MMC_KO
        //sample_aov_insmod_mmc();
		#endif
 
        sprintf(file_name, "%s_%d.h264", stream_0_save_path, venc_stream_debug_file_cnt);
        SAMPLE_PRT("save file...:%s\n", file_name);         
        sample_aov_venc_stream_save_stream(&g_aov_venc_stream0_buf, file_name, &stream_size);
		stream_total_size[0] += stream_size;
		
        sprintf(file_name, "%s_%d.h264", stream_1_save_path, venc_stream_debug_file_cnt);
        SAMPLE_PRT("save file...:%s\n", file_name);        
        sample_aov_venc_stream_save_stream(&g_aov_venc_stream1_buf, file_name, &stream_size);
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
        sem_post(&save_stream_done_sem);
    }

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

TS_VOID *SAMPLE_COMM_AOV_ALGO_Proc(TS_VOID *p)
{
    ALG_IMAGE_S AlgoFaceIn;
    TS_S32  s32Ret = TS_FAILURE;
    //TS_U8  temp_detect_type = 100;

	#if 0
    TS_U8 *YuvImage = NULL;
    TS_S32  algo_yuv_size = 640 * 360 * 3 / 2;
    char rgb_file_name[50] = {0};
    TS_U32 yuv_file_cnt = 0;
    //TS_U32 rgb_file_cnt = 0;
    #endif

    VIDEO_FRAME_INFO_S frame = {0};
    AlgoFaceIn.s32H = 384;
    AlgoFaceIn.s32W = 640;
    AlgoFaceIn.s32C = 4;
    TS_U32 blkSize = AlgoFaceIn.s32C * AlgoFaceIn.s32H * AlgoFaceIn.s32W;
    TS_U32 blkCnt = 1;
    FILE *pf_cfg = NULL;
    FILE *pf_weight = NULL;
    ALG_MODEL_INIT_S param = {0};
    ALG_PCPP_DET_RESULT_S result = {0};
    TS_U32 i = 0;
    VB_POOL_CONFIG_S stVbPoolCfg;
    stVbPoolCfg.u64BlkSize = blkSize;
    stVbPoolCfg.u32BlkCnt = blkCnt;
    VB_POOL poolId = TS_MPI_VB_CreatePool(&stVbPoolCfg);
    VB_BLK VbHandle = TS_MPI_VB_GetBlock(poolId, blkSize, TS_NULL);

    if (VB_INVALID_HANDLE == VbHandle) {
        SAMPLE_PRT("TS_MPI_VB_GetBlock failed!\n");
    }
    TS_U64 phyAddrSrc = TS_MPI_VB_Handle2PhysAddr(VbHandle);
    if (0 == phyAddrSrc) {
        SAMPLE_PRT("TS_MPI_VB_Handle2PhysAddr err! ret:%lld\n", phyAddrSrc);
    }
    s32Ret = TS_MPI_VB_MmapPool(poolId);
    if (TS_FAILURE == s32Ret) {
        SAMPLE_PRT("TS_MPI_VB_MmapPool err! ret:%lld\n", phyAddrSrc);
    }
    void *virAddrSrc = NULL;
    TS_MPI_VB_GetBlockVirAddr(poolId, phyAddrSrc, &virAddrSrc);
    AlgoFaceIn.pDataPhy = phyAddrSrc;
    AlgoFaceIn.pData = virAddrSrc;
    memset(virAddrSrc, 0x80, 640 * 384 * 4);

	#if 0
    YuvImage = (TS_U8 *)malloc(algo_yuv_size);
    if (TS_NULL == YuvImage) {
	    SAMPLE_PRT("RgbImage malloc is null error\n");
    }
    #endif

    SAMPLE_PRT("SAMPLE_COMM_AOV_ALGO run,phydate:%llx virdate:%p \n", AlgoFaceIn.pDataPhy,
               AlgoFaceIn.pData);
    pf_cfg = fopen("/tmp/pcppdetect_cfg.cfg", "rb");
    pf_weight = fopen("/tmp/pcppdetect_weight.weight", "rb");
    if ((NULL == pf_cfg) || (NULL == pf_weight)) {
        SAMPLE_PRT("model file fopen failed !!!\n");
    }   
    TS_U32 u32CfgSize = SAMPLE_COMM_AOV_ALGO_GetFileSize(pf_cfg);
    TS_U32 u32WeightSize = SAMPLE_COMM_AOV_ALGO_GetFileSize(pf_weight);
    TS_U8 *pCfgAddr = (TS_U8 *)malloc(u32CfgSize * sizeof(TS_U8));
    TS_U8 *pWeightAddr = (TS_U8 *)malloc(u32WeightSize * sizeof(TS_U8));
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
	
    fclose(pf_cfg);
    fclose(pf_weight);

    while (1) {
        sem_wait(&suspend_det_done_sem);
        if (g_sample_aov_suspend_ctrl.aov_end_flag) 
            break;
		
        memset(&frame, 0, sizeof(frame));
        s32Ret = TS_MPI_VPSS_GetChnFrame(0, 1, &frame, 1000);
        if (0 == s32Ret) {
			SAMPLE_PRT("TS_MPI_VPSS_GetChnFrame u64VirAddr %llx\n", frame.stVFrame.u64VirAddr[0]);
		
			#if 0
			if (yuv_file_cnt < 10)
			{
				memcpy(YuvImage, (void *)(uintptr_t)frame.stVFrame.u64VirAddr[0], algo_yuv_size);
				sprintf(rgb_file_name, "/media/mmcblk0p1/yuv_%d.yuv", yuv_file_cnt);
				yuv_file_cnt++;
				FILE *yuv_fp = fopen(rgb_file_name, "a+");
				
				if (NULL == yuv_fp) {
					SAMPLE_PRT("yuv file open failed\n");
				}
				
				fwrite(YuvImage, 1, 640 * 360 * 3 / 2, yuv_fp);
				fflush(yuv_fp);
				fclose(yuv_fp);
			}
			#endif
			#if 0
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
			#endif
			
			g_alg_start = true;
			vin_stop();

            SAMPLE_AOV_ALGO_Yuv2Rgb((TS_VOID *)(uintptr_t)frame.stVFrame.u64VirAddr[0],
                                    virAddrSrc + (4 * 12 * 640),
                                    640, 360);
            s32Ret = TS_MPI_VPSS_ReleaseChnFrame(0, 1, &frame);
            if (s32Ret != 0) {
                SAMPLE_PRT("TS_MPI_VPSS_ReleaseChnFrame 0 1 fail %#x\n", s32Ret);
            }

			#if 0
			if (rgb_file_cnt < 10)
			{
				sprintf(rgb_file_name, "/media/mmcblk0p1/rgb_%d.rgba", rgb_file_cnt);
				rgb_file_cnt++;
				FILE *rgb_fp = fopen(rgb_file_name, "a+");
				
				if (NULL == rgb_fp) {
					SAMPLE_PRT("rgb file open failed\n");
				}
				
				fwrite(virAddrSrc, 1, 640 * 384 * 4, rgb_fp);
				fflush(rgb_fp);
				fclose(rgb_fp);
			}

			#endif

            SAMPLE_PRT("do pcppdect.\n");
            s32Ret = TS_ALG_PcppDet_Process(aov_algo_handle, &AlgoFaceIn, &result);
            if (TS_SUCCESS != s32Ret) {
                SAMPLE_PRT("TS_ALG_PcppDet_Process failed:[%x].\n", s32Ret);
            }
            for (i = 0; i < result.u32ObjNum; i ++) {
                SAMPLE_PRT("type:[%x].\n", result.u8ObjNo[i]);

                if (result.u8ObjNo[i] == 0) {
                    //temp_detect_type = 0;
                }

                if (result.stBox[i].f32Xmin < 0
                    || result.stBox[i].f32Xmax > 1
                    || result.stBox[i].f32Ymin < 0
                    || result.stBox[i].f32Ymax > 1) {
                    SAMPLE_PRT("pcpp detect get invalid box xy=[%f,%f][%f,%f]. skip this one\n",
                            result.stBox[i].f32Xmin, result.stBox[i].f32Xmax,
                            result.stBox[i].f32Ymin, result.stBox[i].f32Ymax);
                    continue;
                }
            }
            SAMPLE_PRT("detected num:[%x].\n", result.u32ObjNum);
            // temp_detect_type = 0;
            //if (0 == temp_detect_type) {
			if (result.u32ObjNum > 0) {
                //temp_detect_type = 100;
                g_sample_aov_suspend_ctrl.algo_result = SAMPLE_AOV_DETECT;
            }
			#if 0
			SAMPLE_PRT("TS_ALG_PcppDet_Exit.\n");
			s32Ret = TS_ALG_PcppDet_Exit(aov_algo_handle);
			if (0 != s32Ret) {
				SAMPLE_PRT("TS_ALG_PcppDet_Exit error\n");
			}
			
			TS_MPI_TRP_RNE_CloseDevice();
			#endif
        } else {
            SAMPLE_PRT("TS_MPI_VPSS_GetChnFrame 0 1 fail %#x\n", s32Ret);
        }


        SAMPLE_PRT("----- [aov]:det done ----- \n");
        sem_post(&det_done_sem);
    }

    free(pWeightAddr);
    free(pCfgAddr);

    return NULL;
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
* funciton : save stream
******************************************************************************/
TS_S32 SAMPLE_COMM_AOV_VENC_SaveStream(FILE* pFd, VENC_STREAM_S* pstStream)
{
    TS_S32 i;
	int ret;
	size_t nmemb;

    for (i = 0; i < pstStream->u32PackCount; i++)
    {
#ifndef IMPR_PRINT
		printf("once write stream[%p:%d]\n", pstStream->pstPack[i].pu8Addr + pstStream->pstPack[i].u32Offset,
			pstStream->pstPack[i].u32Len - pstStream->pstPack[i].u32Offset);
#endif
        nmemb = fwrite(pstStream->pstPack[i].pu8Addr + pstStream->pstPack[i].u32Offset,
               pstStream->pstPack[i].u32Len - pstStream->pstPack[i].u32Offset, 1, pFd);
		if (nmemb != 1)
			SAMPLE_PRT("nmemb 1 should be written, but %zd actually, error %d\n", nmemb, errno);

        ret = fflush(pFd);
		if (ret)
			SAMPLE_PRT("fflush ret %d, error %d\n", ret, errno);
    }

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

TS_VOID SAMPLE_COMM_AOV_VENC_GetTestSavePath(TS_VOID)
{
	if(g_venc_save_path[0]){
		return;
	}

	FILE *fp = fopen("/tmp/save_path.txt", "r");
	if (NULL == fp)
	{
		goto exit;
	}
	fgets(g_venc_save_path, sizeof(g_venc_save_path) - 1, fp);
	g_venc_save_path[strlen(g_venc_save_path)-1] = 0;
	fclose(fp);
	return;
exit:
	sprintf(g_venc_save_path, "/tmp");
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
	TS_CHAR aszFileName[VENC_MAX_CHN_NUM][256];
	FILE *pFile[VENC_MAX_CHN_NUM];
	//FILE *pFile2[VENC_MAX_CHN_NUM];
	//VENC_CHN_ATTR_S chn_attr = {0};
	char szFilePostfix[10];
	VENC_CHN_STATUS_S stStat;
	VENC_STREAM_S stStream;
	TS_S32 s32Ret;
	VENC_CHN VencChn;
	PAYLOAD_TYPE_E enPayLoadType[VENC_MAX_CHN_NUM];
	RTSP_STREAM_TYPE_E enRtspStreamType[VENC_MAX_CHN_NUM];
	TS_S32 rtsp_session_num = 0;
	SAMPLE_VENC_CONSUME_TYPE consume_type;
	//VENC_CHN_ATTR_S chn_attr = {0};
	int streamGetCount[4] = {0, 0, 0, 0};
#ifdef TARGET_SDK_MODE_FASTBOOT
	static TS_U32 first_frame = 0;
#endif
	prctl(PR_SET_NAME, "GetVencStream", 0, 0, 0);
	pstPara = (SAMPLE_VENC_GETSTREAM_PARA_S *)p;

	if (!pstPara)
		return NULL;

	consume_type = pstPara->consume_type;
	s32ChnTotal = pstPara->s32Cnt;
	SAMPLE_COMM_AOV_VENC_GetTestSavePath();
	SAMPLE_PRT("total chnl=%d, venc save path:[%s]\n", s32ChnTotal, g_venc_save_path);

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
		if(!(PT_JPEG == enPayLoadType[i] || PT_MJPEG == enPayLoadType[i]))
		{
			if (consume_type == SAMPLE_VENC_FILE || consume_type == SAMPLE_VENC_BOTH) {
				snprintf(aszFileName[i], 256, "%s/stream_chn%d%s", g_venc_save_path, i, szFilePostfix);
				pFile[i] = fopen(aszFileName[i], "wb");
				if (!pFile[i])
				{
					SAMPLE_PRT("open file[%s] failed!\n", aszFileName[i]);
					return NULL;
				}
			}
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
		sem_wait(&suspend_encode_done_sem);
		SAMPLE_PRT("----- [aov]:get suspend_encode_done_sem ----- \n");
		if (g_sample_aov_suspend_ctrl.aov_end_flag) {
			SAMPLE_PRT("----- [aov]:aov end ----- \n");
			break;
		}
		
		do {
#ifdef IMPR_PRINT
			//show_running_fan();
#endif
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
				if (s32ChnTotal > 2) {
					if (abs(streamGetCount[0] - streamGetCount[2]) > 100) {
						printf("chn0:%d,chn2:%d,overflow reset\n", streamGetCount[0], streamGetCount[2]);

						for (int j = 0; j < 4; j++) {
							streamGetCount[j] = 0;
						}

						//fifoflow_reset();
					}

					if (streamGetCount[0] > 1000 || streamGetCount[2] > 1000) {
						for (int j = 0; j < 4; j++) {
							streamGetCount[j] = 0;
						}
					}
				}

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

#if 0
						if (((g_sample_aov_suspend_ctrl.venc_stream0_num + 1) == g_sample_aov_suspend_ctrl.frame_total)
							&& ((g_sample_aov_suspend_ctrl.venc_stream1_num + 1) == g_sample_aov_suspend_ctrl.frame_total)) {
							if (i == 0) {
								//printf("<<g_enc_start>>\r\n");
								g_enc_start = true;
								vin_stop();
							}
						}
#endif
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

#ifdef TARGET_SDK_MODE_FASTBOOT

						if (0 == first_frame) {
#ifdef TARGET_SDK_MUTE_LOG
							FILE *new_stdout = freopen("/dev/ttyS0", "w", stdout);

							if (new_stdout == NULL) {
								perror("resume stdout fail");
								return NULL;
							}
#endif
							printf("^^^^^^^^^^^^^^^^^^got first frame!^^^^^^^^^^^^^^^^^^\n");
							first_frame = 1;
						}

#endif
						//SAMPLE_PRT("packCount=%d, type=%d, wh=[%d,%d]\n", stStream.u32PackCount,
						//	stStream.pstPack->DataType.enH265EType,
						//	stStream.u32Width, stStream.u32Height);
						//static int cunt=1;
						// char time_start[40];
						// get_time_ms(time_start, sizeof(time_start));
						// printf("TS_MPI_VENC_GetStream cunt=%d,%s\n", cunt++, time_start);
						//for overflow reset
						streamGetCount[i]++;

						/*******************************************************
						step 2.5 : save frame to file
						*******************************************************/
						if (PT_JPEG == enPayLoadType[i]) {
							if (consume_type == SAMPLE_VENC_FILE || consume_type == SAMPLE_VENC_BOTH) {
								snprintf(aszFileName[i], 256, "%s/stream_chn%d_%d%s", g_venc_save_path, i, u32PictureCnt[i],
										szFilePostfix);
								pFile[i] = fopen(aszFileName[i], "wb");

								if (!pFile[i]) {
									SAMPLE_PRT("open file err!\n");
									return NULL;
								}
							}
						}

						sample_aov_recv_venc_stream(i, &stStream);

						if (consume_type == SAMPLE_VENC_FILE || consume_type == SAMPLE_VENC_BOTH) {
							s32Ret = SAMPLE_COMM_AOV_VENC_SaveStream(pFile[i], &stStream);
						}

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

						if (PT_JPEG == enPayLoadType[i]) {
							if (consume_type == SAMPLE_VENC_FILE || consume_type == SAMPLE_VENC_BOTH) {
								fclose(pFile[i]);
							}
						}
					}
				}
				if ((g_sample_aov_suspend_ctrl.venc_stream0_num >= g_sample_aov_suspend_ctrl.frame_total)
				&& (g_sample_aov_suspend_ctrl.venc_stream1_num >= g_sample_aov_suspend_ctrl.frame_total)) {
					SAMPLE_PRT("venc_stream0_num[%d] venc_stream1_num %d frame_total:%d \n", g_sample_aov_suspend_ctrl.venc_stream0_num, g_sample_aov_suspend_ctrl.venc_stream1_num, g_sample_aov_suspend_ctrl.frame_total);

					for (i = 0; i < s32ChnTotal; i++) {
						s32Ret = TS_MPI_VENC_StopRecvFrame(i);
						if(TS_SUCCESS != s32Ret){
							SAMPLE_PRT("TS_MPI_VENC_StopRecvFrame failed %#x, VencChn=%d\n", s32Ret, i);			
						}
					}
					
					g_enc_start = true;
					vin_stop();
					break;
				}
			}
		} while(1);
		SAMPLE_PRT("----- [aov]:venc done ----- \n");
		sem_post(&encode_done_sem);
	}

	/*******************************************************
	* step 3 : close save-file
	*******************************************************/
	for (i = 0; i < s32ChnTotal; i++) {
		if (PT_JPEG != enPayLoadType[i]) {
			if (consume_type == SAMPLE_VENC_FILE || consume_type == SAMPLE_VENC_BOTH) {
				if(pFile[i] != NULL) {
					 fclose(pFile[i]);
					 pFile[i] = NULL;
				}
			}
		}
	}

	if (consume_type == SAMPLE_VENC_RTSP || consume_type == SAMPLE_VENC_BOTH) {
		//		ProconVideoClose(wrFd);
		aovwrFd = 0;
		gb_rtsp_server_stop();
		SAMPLE_PRT("ProconVideoClose close!\n");
	}

	return NULL;
}



/******************************************************************************
* funciton : start get venc stream process thread
******************************************************************************/
TS_S32 SAMPLE_COMM_AOV_VENC_StartGetStreamV2(VENC_CHN VeChn[], TS_S32 s32Cnt,
        SAMPLE_VENC_CONSUME_TYPE type)
{
    TS_U32 i;
    gs_stPara.bThreadStart = TS_TRUE;
    gs_stPara.s32Cnt = s32Cnt;

    for (i = 0; i < s32Cnt; i++) {
        gs_stPara.VeChn[i] = VeChn[i];
    }

    gs_stPara.consume_type = type;
    sample_synchronous_init();
    pthread_create(&gs_AlgProcPid, 0, SAMPLE_COMM_AOV_ALGO_Proc, NULL);
    sample_aov_venc_stream_buf_init(&g_aov_venc_stream1_buf);
    sample_aov_venc_stream_buf_init(&g_aov_venc_stream0_buf);
    sample_aov_suspend_ctrl_init();
    sample_aov_start_save_venc_strem();
    return pthread_create(&gs_VencPid, 0, SAMPLE_COMM_AOV_VENC_GetVencStreamProcV2,
                          (TS_VOID *)&gs_stPara);
}

/******************************************************************************
* funciton : stop get venc stream process.
******************************************************************************/
TS_S32 SAMPLE_COMM_AOV_VENC_StopGetStream(void)
{

	if (TS_TRUE == gs_stPara.bThreadStart)
	{
		gs_stPara.bThreadStart = TS_FALSE;
		// gb_rtsp_server_stop();
		pthread_join(gs_VencPid, 0);
	}

    pthread_join(gs_AlgProcPid, NULL);
    pthread_join(g_sample_aov_suspend_ctrl.suspend_proc_pid, NULL);
    pthread_join(save_file_pid, NULL);
	
	return TS_SUCCESS;
}


#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

