
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <errno.h>
#include <sys/time.h>
#include <getopt.h>//getopt_long,optarg...

#include "sample_comm_base.h"
#include "sample_comm_util.h"
#include "sample_comm_sys.h"
#include "sample_comm_vi.h"
#include "sample_comm_isp.h"
#include "sample_comm_vpss.h"
#include "sample_comm_venc.h"
#include "sample_comm_aov+.h"

#define echo_sysfs(x, y) system("echo \"" y "\" > \"" x "\"")

//static TS_CHAR **gppcArgv = NULL;
//static TS_S32 g_sample_venc_terminal_all = 0;

#define LOG(fmt, ...) printf(fmt, ##__VA_ARGS__)

typedef struct TS_AovThreadParam_s
{
    TS_BOOL bProcessExit;
    TS_BOOL bReadKeyBoardThreadExit;
    TS_BOOL bStreamProduceThreadExit;
    TS_BOOL bStreamConsumeThreadExit;
    TS_BOOL bStreamDetThreadExit;
    TS_BOOL bDetStateSwitchThreadExit;
    TS_BOOL bAudioThreadExit;
    TS_BOOL bHighFPSThreadExit;
} TS_AovThreadParam_t;

static TS_Common_AovHandle_t       gstAovHandle;
static TS_Common_AovStreamHandle_t gstStreamHandle;
static TS_AovThreadParam_t         gstAovThreadParm;

static pthread_cond_t  gCond_StateSwitchDoneForProduce  = PTHREAD_COND_INITIALIZER;
static pthread_mutex_t gMutex_StateSwitchDoneForProduce = PTHREAD_MUTEX_INITIALIZER;
static TS_BOOL         bFlag_ProduceStart               = TS_TRUE;

static pthread_cond_t  gCond_ProduceDone  = PTHREAD_COND_INITIALIZER;
static pthread_mutex_t gMutex_ProduceDone = PTHREAD_MUTEX_INITIALIZER;
static TS_BOOL         bFlag_ProduceDone  = TS_FALSE;

static pthread_cond_t  gCond_StateSwitchDoneForDet  = PTHREAD_COND_INITIALIZER;
static pthread_mutex_t gMutex_StateSwitchDoneForDet = PTHREAD_MUTEX_INITIALIZER;
static TS_BOOL         bFlag_DetStart               = TS_TRUE;

static pthread_cond_t  gCond_DetDone  = PTHREAD_COND_INITIALIZER;
static pthread_mutex_t gMutex_DetDone = PTHREAD_MUTEX_INITIALIZER;
static TS_BOOL         bFlag_DetDone  = TS_FALSE;

static pthread_cond_t  gCond_StateSwitchDoneForConsume  = PTHREAD_COND_INITIALIZER;
static pthread_mutex_t gMutex_StateSwitchDoneForConsume = PTHREAD_MUTEX_INITIALIZER;
static TS_BOOL         bFlag_ConsumeStart               = TS_FALSE;

static pthread_cond_t  gCond_ConsumeDone  = PTHREAD_COND_INITIALIZER;
static pthread_mutex_t gMutex_ConsumeDone = PTHREAD_MUTEX_INITIALIZER;
static TS_BOOL         bFlag_ConsumeDone  = TS_FALSE;

static volatile TS_BOOL bFlag_ConsumeWaitBegin = TS_FALSE;
static volatile TS_BOOL bFlag_InConsume        = TS_FALSE;

static pthread_cond_t  gCond_StateSwitchDoneForHighFPS  = PTHREAD_COND_INITIALIZER;
static pthread_mutex_t gMutex_StateSwitchDoneForHighFPS = PTHREAD_MUTEX_INITIALIZER;
static TS_BOOL         bFlag_HighFPSStart               = TS_FALSE;

static pthread_cond_t  gCond_HighFPSDone  = PTHREAD_COND_INITIALIZER;
static pthread_mutex_t gMutex_HighFPSDone = PTHREAD_MUTEX_INITIALIZER;
static TS_BOOL         bFlag_HighFPSDone  = TS_FALSE;

static SAMPLE_VENC_GETSTREAM_PARA_S gs_stPara;
extern sample_aov_venc_stream_buf_t g_aov_venc_stream0_buf;
extern sample_aov_venc_stream_buf_t g_aov_venc_stream1_buf;


static int system_exec(const char *cmd)
{
	FILE *fp;
	int res = -1;
	char buf[1024];
	if (cmd == NULL)
	{
		printf("my_system cmd is NULL!\n");
		return -1;
	}
	SAMPLE_PRT("system_exec cmd is :%s!\n", cmd);
	if ((fp = popen(cmd, "r")) == NULL)
	{
		SAMPLE_PRT("popen error: %s/n", strerror(errno));
		return -1;
	}
	else
	{
		while (fgets(buf, sizeof(buf), fp))
		{
			printf("cmdRet:%s", buf);
		}
		if ((res = pclose(fp)) == -1)
		{
			SAMPLE_PRT("close popen file pointer fp error!\n");
			return res;
		}

		else if (res == 0)
		{
			return res;
		}
		else
		{
			SAMPLE_PRT("popen res is :%d\n", res);
			return res;
		}
	}
	return res;
}

int is_mmc_mounted(void)
{
    char line[256];
    int mounted = 0;
    FILE *mounts = fopen("/proc/mounts", "r");
    while (fgets(line, sizeof(line), mounts)) 
	{
        if (strstr(line, "/mmcblk0p1")) {
            mounted = 1;
        } 
    }
    fclose(mounts);

    return mounted;
}

#if 0
static int insmod_mmc(void)
{
	#if 0	
	FILE *fp;
	char line[10] = { 0 };
	int bypass_cd = -1;
	const char *path = "/sys/module/dw_mmc/parameters/bypass_cd";
	fp = fopen(path, "r+");
	if (fp == NULL)
	{
		SAMPLE_PRT("Failed to open %s\n", path);
		return -1;
	}
	fread(line, sizeof(line) / sizeof(line[0]), 1, fp);
	bypass_cd = atoi(line);
	//SAMPLE_PRT("bypass_cd value is: %d !!!!!\n", bypass_cd);
	if (bypass_cd != 0)
	{
		bypass_cd = 0;
		snprintf(line, sizeof(line), "%d", bypass_cd);
		fwrite(line, 1, strlen(line), fp);
		SAMPLE_PRT("bypass_cd set to 0 !!!!!\n");
	}

	fclose(fp);
	#endif

	SAMPLE_PRT("mmc mount begin....!!!!!\n"); 
	system_exec("echo 0 > /sys/module/dw_mmc/parameters/bypass_cd");
	system_exec("cat /sys/module/dw_mmc/parameters/bypass_cd"); 


	return 0;
}
#endif

int rmmod_mmc(void)
{
	if (is_mmc_mounted() == 0)
	{
		//SAMPLE_PRT("mmc unmount no need !!!!!\n"); 
	}
	else
	{
		system("sync");
		system("echo 3 > /proc/sys/vm/drop_caches");
	
		system_exec("echo 1 > /sys/module/dw_mmc/parameters/bypass_cd"); 
		int tryCnt = 0;
		while (is_mmc_mounted())
		{
			tryCnt++;
			usleep(20 * 1000);
			if (tryCnt % 9 == 0)
			{
				//system_exec("umount -f /media/mmcblk0p1");
				SAMPLE_PRT("mmc unmount waiting.....[cnt:%d]!!!!!\n",tryCnt);
			}
			if (tryCnt >= 60)
			{
				SAMPLE_PRT("mmc unmount failed !!!!!\n"); 
				break;
			}
		}
		if (is_mmc_mounted()==0) SAMPLE_PRT("mmc unmount OK !!!!!\n"); 
	}
	return 0;
}


// 检查指定名称的内核模块是否已加载
int is_4G_loaded(void)
{
	FILE *fp;
	char line[256];
	int found = 0;
	const char *module_name[] =
	{
		"cdc_ether",
		"usbnet",
		"mii",
		"option",
		"usb_wwan",
		"usbserial",
	};
	// 打开 /proc/modules 文件
	fp = fopen("/proc/modules", "r");
	if (fp == NULL)
	{
		perror("Failed to open /proc/modules");
		return -1;
	}
	// 逐行读取文件内容
	while (fgets(line, sizeof(line), fp) != NULL)
	{
		// 检查当前行是否包含指定的模块名称
		int i = 0;
		for (i = 0; i < (sizeof(module_name) / sizeof(module_name[0]));i++)
		{
			if (strstr(line, module_name[i]) == line)
			{
				found ++;
				break;
			}
		}
	}
	// 关闭文件
	fclose(fp);
	return (found == (sizeof(module_name) / sizeof(module_name[0]))) ? 1 : 0;
}

int is_4G_unloaded(void)
{
	FILE *fp;
	char line[256];
	int found = 0;
	const char *module_name[] =
	{
		"cdc_ether",
		"usbnet",
		"mii",
		"option",
		"usb_wwan",
		"usbserial",
	};
	// 打开 /proc/modules 文件
	fp = fopen("/proc/modules", "r");
	if (fp == NULL)
	{
		perror("Failed to open /proc/modules");
		return -1;
	}
	// 逐行读取文件内容
	while (fgets(line, sizeof(line), fp) != NULL)
	{
		// 检查当前行是否包含指定的模块名称
		int i = 0;
		for (i = 0; i < (sizeof(module_name) / sizeof(module_name[0])); i++)
		{
			if (strstr(line, module_name[i]) == line)
			{
				found++;
				break;
			}
		}
		if (found) break;
	}
	// 关闭文件
	fclose(fp);
	return (found == 0) ? 1 : 0;
}

void *TS_StreamProduceThread(void *args)
{
    TS_S32 s32Ret = TS_SUCCESS;

	sleep(5);

    while (TS_FALSE == gstAovThreadParm.bStreamProduceThreadExit)
    {
        pthread_mutex_lock(&gMutex_StateSwitchDoneForProduce);
        while (TS_FALSE == bFlag_ProduceStart)
        {
            pthread_cond_wait(&gCond_StateSwitchDoneForProduce, &gMutex_StateSwitchDoneForProduce);
			//printf("@@@@@ StateSwitchDoneForProduce! \n");
        }
        bFlag_ProduceStart = TS_FALSE;
        pthread_mutex_unlock(&gMutex_StateSwitchDoneForProduce);
        if (TS_FALSE == gstAovThreadParm.bStreamProduceThreadExit)
        {
            s32Ret = TS_Common_AovStreamProduce();
			if (s32Ret != 0)
			{
				SAMPLE_PRT("Err in TS_Common_AovStreamProduce, s32Ret:%d\n", s32Ret);
			}

			AOV_LOG("@@@@@ ProduceDone! \n");

            pthread_mutex_lock(&gMutex_ProduceDone);
            bFlag_ProduceDone = TS_TRUE;
            pthread_cond_signal(&gCond_ProduceDone);
            pthread_mutex_unlock(&gMutex_ProduceDone);
        }
    }

    printf("Exit TS_StreamProduceThread\n");
    gstAovThreadParm.bStreamProduceThreadExit = TS_FALSE;

    return NULL;
}

void *TS_DetectThread(void *args)
{
    TS_S32 s32Ret = TS_SUCCESS;

	sleep(5);

    while (TS_FALSE == gstAovThreadParm.bStreamDetThreadExit)
    {
        pthread_mutex_lock(&gMutex_StateSwitchDoneForDet);
        while (TS_FALSE == bFlag_DetStart)
        {
            pthread_cond_wait(&gCond_StateSwitchDoneForDet, &gMutex_StateSwitchDoneForDet);
			//printf("@@@@@ StateSwitchDoneForDet! \n");
        }
        bFlag_DetStart = TS_FALSE;
        pthread_mutex_unlock(&gMutex_StateSwitchDoneForDet);
        gstAovHandle.eLastDetResult = gstAovHandle.eCurrentDetResult;

        if (TS_TRUE == gstAovHandle.stAovSWLightSensorParam.bCurrentRegardedStable)
        {
            CHECK_AOV_RESULT(TS_Common_AovDetect(&gstAovHandle), s32Ret, EXIT);
        }

		AOV_LOG("@@@@@ DetDone! \n");
        pthread_mutex_lock(&gMutex_DetDone);
        bFlag_DetDone = TS_TRUE;
        pthread_cond_signal(&gCond_DetDone);
        pthread_mutex_unlock(&gMutex_DetDone);
    }

EXIT:
    printf("Exit TS_DetectThread\n");
    gstAovThreadParm.bStreamDetThreadExit = TS_FALSE;

    return NULL;
}

void *TS_StreamConsumeThread(void *args)
{
    while (TS_FALSE == gstAovThreadParm.bStreamConsumeThreadExit)
    {
        pthread_mutex_lock(&gMutex_StateSwitchDoneForConsume);
        while (TS_FALSE == bFlag_ConsumeStart)
        {
            pthread_cond_wait(&gCond_StateSwitchDoneForConsume, &gMutex_StateSwitchDoneForConsume);
			//printf("@@@@@ StateSwitchDoneForConsume! \n");
        }
        bFlag_InConsume    = TS_TRUE;
        bFlag_ConsumeStart = TS_FALSE;

        pthread_mutex_unlock(&gMutex_StateSwitchDoneForConsume);

        //CHECK_AOV_RESULT(TS_Common_AovStreamConsume(&gstAovHandle, &gstStreamHandle), s32Ret, EXIT);
        sample_aov_venc_stream_save_stream_proc();

		AOV_LOG("@@@@@ ConsumeDone! \n");

        pthread_mutex_lock(&gMutex_ConsumeDone);
        bFlag_ConsumeDone = TS_TRUE;
        pthread_cond_signal(&gCond_ConsumeDone);
        pthread_mutex_unlock(&gMutex_ConsumeDone);
    }

    printf("Exit TS_StreamConsumeThread\n");
    gstAovThreadParm.bStreamConsumeThreadExit = TS_FALSE;

    return NULL;
}

void *TS_ConsumeWaitThread(void *args)
{
    pthread_mutex_lock(&gMutex_ConsumeDone);
    while (TS_FALSE == bFlag_ConsumeDone)
    {
        pthread_cond_wait(&gCond_ConsumeDone, &gMutex_ConsumeDone);
    }
    bFlag_ConsumeDone = TS_FALSE;
    bFlag_InConsume   = TS_FALSE;
    pthread_mutex_unlock(&gMutex_ConsumeDone);

    bFlag_ConsumeWaitBegin = TS_FALSE;
	//printf("@@@@@ WaitConsumeDone! \n");
    return NULL;
}

uint64_t SystemGetMSCount(void)
{
	struct timespec ts;
	uint64_t			ret;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	ret = ts.tv_sec * 1000 + ts.tv_nsec/1000/1000;
	return ret;
} /* end SystemGetMSCount */

void wait_highfps_thrd_exit(void)
{
	uint64_t startTime = SystemGetMSCount();
	int runTimeMax = 20;

	while (1)
	{
		sleep(1);
		uint64_t curTime = SystemGetMSCount();
		uint64_t runTime = curTime - startTime;

		//运行时间没超过限制
		if (runTime < (runTimeMax * 1000)) continue;
			
		printf("linux will exit,and into aov mode now \n");
		break;
	}
	
	return;
}

void *TS_HighFPSThread(void *args)
{
    TS_S32 s32Ret = TS_SUCCESS;
	static TS_BOOL bCreated = TS_FALSE;
	pthread_t venc_tid;
	
	int s32ChnNum	= VENC_CHN_NUM;
	//int aVencChn[4] = { 0,1,2,3};
	SAMPLE_VENC_CONSUME_TYPE type = SAMPLE_VENC_RTSP;	
	VENC_RECV_PIC_PARAM_S  stRecvParam = {0};

    while (TS_FALSE == gstAovThreadParm.bHighFPSThreadExit)
    {
        pthread_mutex_lock(&gMutex_StateSwitchDoneForHighFPS);
        while (TS_FALSE == bFlag_HighFPSStart)
        {
            pthread_cond_wait(&gCond_StateSwitchDoneForHighFPS, &gMutex_StateSwitchDoneForHighFPS);
			//printf("@@@@@ StateSwitchDoneForHighFPS! \n");
        }
        bFlag_HighFPSStart = TS_FALSE;
        pthread_mutex_unlock(&gMutex_StateSwitchDoneForHighFPS);
		printf("kurbylee:gstAovThreadParm.bHighFPSThreadExit:%d;bCreated:%d\n", gstAovThreadParm.bHighFPSThreadExit, bCreated);
        if (TS_FALSE == gstAovThreadParm.bHighFPSThreadExit)
        {
			/*Vin restart*/
			vin_restart();	
			
			gs_stPara.bThreadStart = TS_TRUE;
			SetVencThreadStart(TS_TRUE);
			gs_stPara.s32Cnt = s32ChnNum;
			gs_stPara.consume_type = type;
			
			for (int i = 0; i < VENC_CHN_NUM; i++) {
				gs_stPara.VeChn[i] = i;

				s32Ret = TS_MPI_VENC_StopRecvFrame(i);
				if(TS_SUCCESS != s32Ret){
					SAMPLE_PRT("TS_MPI_VENC_StopRecvFrame failed %#x, VencChn=%d\n", s32Ret, i);			
				}
				
				stRecvParam.s32RecvPicNum = -1;
				s32Ret = TS_MPI_VENC_StartRecvFrame(i, &stRecvParam);
				if (s32Ret) {
					SAMPLE_PRT("TS_MPI_VENC_StartRecvFrame %d failed 0x%x\n", i, s32Ret);
				}	
			}
			
			if (TS_FALSE == bCreated) {
				s32Ret = pthread_create(&venc_tid, NULL, SAMPLE_COMM_AOV_VENC_GetVencStreamProcV2, (TS_VOID *)&gs_stPara);
				if (s32Ret != 0)
				{
					SAMPLE_PRT("SAMPLE_COMM_AOV_VENC_GetVencStreamProcV2 create thread error\n");
				}	
				
				bCreated = TS_TRUE;
			}

			if (TS_TRUE == bCreated)
			{

				wait_highfps_thrd_exit(); 
				SAMPLE_PRT("kurbylee:HighFPS process finished\n");

				/*Stop the encoder from receiving frame data*/
				for (int i = 0; i < VENC_CHN_NUM; i++) {
					s32Ret = TS_MPI_VENC_StopRecvFrame(i);
					if(TS_SUCCESS != s32Ret){
						SAMPLE_PRT("TS_MPI_VENC_StopRecvFrame failed %#x, VencChn=%d\n", s32Ret, i);			
					}
				}
				/*Empty the stream buffer of the encoder*/
				s32Ret = __AovWaitVencStreamEmpty();
				if (s32Ret != 0)
				{
					SAMPLE_PRT("__AovWaitVencStreamEmpty error\n");
				}
					
				//g_stGetStreamPara.bThreadStart = TS_FALSE;
				SetVencThreadStart(TS_FALSE);
			}
		

			//printf("@@@@@ thrd_exit_extern out! \n");
			pthread_mutex_lock(&gMutex_HighFPSDone);
			
			bFlag_HighFPSDone = TS_TRUE;
			
			pthread_cond_signal(&gCond_HighFPSDone);
			pthread_mutex_unlock(&gMutex_HighFPSDone);

			//printf("@@@@@ HighFPSDone! \n");
        }
    }

    printf("Exit TS_HighFPSThread\n");
    gstAovThreadParm.bHighFPSThreadExit = TS_FALSE;

    return NULL;
}

void wait_consume_thrd_exit(void)
{
	int pthreadret		   = 0;
	bFlag_ConsumeWaitBegin = TS_TRUE;
    TS_BOOL           bThreadNeedFree = TS_FALSE;
    pthread_t         pConsumeWaitThread;
	
	pthreadret			   = pthread_create(&pConsumeWaitThread, NULL, TS_ConsumeWaitThread, NULL);
	if (pthreadret != 0)
	{
		printf("[%d]error! pthreadret:%d\n", __LINE__, pthreadret);
		bFlag_ConsumeWaitBegin = TS_FALSE;
	}
	else
	{
		bThreadNeedFree = TS_TRUE;
	}

	do
	{
		if (TS_FALSE == bFlag_ConsumeWaitBegin)
		{
			if (bThreadNeedFree)
			{
				pthread_join(pConsumeWaitThread, NULL);
				bThreadNeedFree = TS_FALSE;
			}
							
			break;
		}
	
		usleep(1 * 1000);
	} while (1);
	
	return;
}

extern void NTP_syncAgain(void); 
void *TS_StateSwitchThread(void *args)
{
    TS_S32            s32Ret           = TS_SUCCESS;
    struct timeval    stbegin          = {0, 0};
    TS_RemoteStatus_e eRemoteStatus;
    pthread_t         pConsumeWaitThread;
    TS_BOOL           bThreadNeedFree = TS_FALSE;
	TS_S32			  i;
	VENC_RECV_PIC_PARAM_S  stRecvParam = {0};

    gettimeofday(&(gstAovHandle.stResumeTime), NULL);

	system("echo 482 > /sys/class/gpio/export");
	system("echo in > /sys/class/gpio/gpio482/direction");

    while (TS_FALSE == gstAovThreadParm.bDetStateSwitchThreadExit)
    {
		//SAMPLE_PRT("eCurrentFps:%d;eCurrentWakeupType:%d\n", gstAovHandle.stAovPipeAttr.eCurrentFps, gstAovHandle.eCurrentWakeupType);
		if (E_TS_FPS_HIGH == gstAovHandle.stAovPipeAttr.eCurrentFps)
		{
			pthread_mutex_lock(&gMutex_HighFPSDone);
			while (TS_FALSE == bFlag_HighFPSDone)
			{
				pthread_cond_wait(&gCond_HighFPSDone, &gMutex_HighFPSDone);
			}
			bFlag_HighFPSDone = TS_FALSE;
			pthread_mutex_unlock(&gMutex_HighFPSDone);

			/*高帧率休眠前，高帧率录像落盘*/
			pthread_mutex_lock(&gMutex_StateSwitchDoneForConsume);
			bFlag_ConsumeStart = TS_TRUE;
			pthread_cond_signal(&gCond_StateSwitchDoneForConsume);
			pthread_mutex_unlock(&gMutex_StateSwitchDoneForConsume);			
			wait_consume_thrd_exit();
			
			printf("@@@@@ Aov Enter Sleep from HighFPS! \n");
			CHECK_AOV_RESULT(TS_Common_AovEnterSuspend(), s32Ret, EXIT);
			//printf("@@@@@ Aov Wakeup from HighFPS! \n");			
			sample_aov_set_vin_recv_num(VENC_STREM_AOV_SAVE_NUM);
			
			/*从高帧率休眠后获得唤醒源*/
			gstAovHandle.eLastWakeupType	= gstAovHandle.eCurrentWakeupType;
			gstAovHandle.eCurrentWakeupType = TS_Common_AovWakeupCheck(&gstAovHandle);
			
			gettimeofday(&(gstAovHandle.stAovStartTime), NULL);

			/*将低帧率模式切换放在生产线程启动前，确保切换到低帧率后第一帧产生I帧*/
			CHECK_AOV_RESULT(TS_Common_AovSetLowFps(&gstAovHandle), s32Ret, EXIT);

			vin_stop_en(&gstAovHandle);

			/*Start the encoder from receiving frame data*/
			for (i = 0; i < VENC_CHN_NUM; i++) {
				stRecvParam.s32RecvPicNum = -1;
				s32Ret = TS_MPI_VENC_StartRecvFrame(i, &stRecvParam);
				if (s32Ret) {
					printf("TS_MPI_VENC_StartRecvFrame %d failed 0x%x\n", i, s32Ret);
				}
			}

			pthread_mutex_lock(&gMutex_StateSwitchDoneForProduce);
			bFlag_ProduceStart = TS_TRUE;
			pthread_cond_signal(&gCond_StateSwitchDoneForProduce);
			pthread_mutex_unlock(&gMutex_StateSwitchDoneForProduce);
			
			pthread_mutex_lock(&gMutex_StateSwitchDoneForDet);
			bFlag_DetStart = TS_TRUE;
			pthread_cond_signal(&gCond_StateSwitchDoneForDet);
			pthread_mutex_unlock(&gMutex_StateSwitchDoneForDet);
		}
	
        pthread_mutex_lock(&gMutex_ProduceDone);
        while (TS_FALSE == bFlag_ProduceDone)
        {
            pthread_cond_wait(&gCond_ProduceDone, &gMutex_ProduceDone);
        }
        bFlag_ProduceDone = TS_FALSE;
        pthread_mutex_unlock(&gMutex_ProduceDone);

        pthread_mutex_lock(&gMutex_DetDone);
        while (TS_FALSE == bFlag_DetDone)
        {
            pthread_cond_wait(&gCond_DetDone, &gMutex_DetDone);
        }
        bFlag_DetDone = TS_FALSE;
        pthread_mutex_unlock(&gMutex_DetDone);


        switch (gstAovHandle.eCurrentWakeupType)
        {
            case E_TS_WAKEUP_TIMER:
                if (E_TS_DET_UNDETECTED == gstAovHandle.eCurrentDetResult)
                {
					//printf("@@@@@ E_TS_WAKEUP_TIMER UNDETECTED! \n");
                    CHECK_AOV_RESULT(TS_Common_AovSetLowFps(&gstAovHandle), s32Ret, EXIT);

                    /*Now never enter into the branch*/
                    if ((TS_TRUE == bFlag_InConsume) && (TS_FALSE == bFlag_ConsumeWaitBegin))
                    {
                        int pthreadret         = 0;
                        bFlag_ConsumeWaitBegin = TS_TRUE;
                        pthreadret             = pthread_create(&pConsumeWaitThread, NULL, TS_ConsumeWaitThread, NULL);
                        if (pthreadret != 0)
                        {
                            printf("[%d]error! pthreadret:%d\n", __LINE__, pthreadret);
                            bFlag_ConsumeWaitBegin = TS_FALSE;
                        }
                        else
                        {
                            bThreadNeedFree = TS_TRUE;
                        }
                    }
					
                    if ((TS_TRUE == gstAovHandle.stAovSWLightSensorParam.bEnableSWLightSensor)
                        && (TS_FALSE == gstAovHandle.stAovSWLightSensorParam.bCurrentRegardedStable))
                    {
                        printf("Continue to handle the next frame while AE unstable\n");
                    }
                    else
                    {
                        do
                        {
                            if (TS_FALSE == bFlag_ConsumeWaitBegin)
                            {
                                if (bThreadNeedFree)
                                {
                                    pthread_join(pConsumeWaitThread, NULL);
                                    bThreadNeedFree = TS_FALSE;
                                }
								
                                CHECK_AOV_RESULT(TS_Common_AovEnterSuspend(), s32Ret, EXIT);								
								sample_aov_set_vin_recv_num(VENC_STREM_AOV_SAVE_NUM);								
                                break;
                            }

							usleep(1 * 1000);

                        } while (1);
                    }

                    gstAovHandle.eLastWakeupType    = gstAovHandle.eCurrentWakeupType;
                    gstAovHandle.eCurrentWakeupType = TS_Common_AovWakeupCheck(&gstAovHandle);
                }
                else
                {
	                sample_aov_set_vin_recv_num(VENC_STREM_NORMAL_SAVE_NUM);
					//vin_restart();                
					printf("@@@@@ TS_Common_AovSetHighFps:DET_DETECTED! \n");
                    CHECK_AOV_RESULT(TS_Common_AovSetHighFps(&gstAovHandle), s32Ret, EXIT);
                }

                break;

            case E_TS_WAKEUP_PIR:
				printf("@@@@@ E_TS_WAKEUP_PIR! \n");
				if (E_TS_DET_UNDETECTED == gstAovHandle.eCurrentDetResult)
				{
					//printf("@@@@@ E_TS_WAKEUP_TIMER UNDETECTED! \n");
					CHECK_AOV_RESULT(TS_Common_AovSetLowFps(&gstAovHandle), s32Ret, EXIT);
				
					/*Now never enter into the branch*/
					if ((TS_TRUE == bFlag_InConsume) && (TS_FALSE == bFlag_ConsumeWaitBegin))
					{
						int pthreadret		   = 0;
						bFlag_ConsumeWaitBegin = TS_TRUE;
						pthreadret			   = pthread_create(&pConsumeWaitThread, NULL, TS_ConsumeWaitThread, NULL);
						if (pthreadret != 0)
						{
							printf("[%d]error! pthreadret:%d\n", __LINE__, pthreadret);
							bFlag_ConsumeWaitBegin = TS_FALSE;
						}
						else
						{
							bThreadNeedFree = TS_TRUE;
						}
					}
				
					if ((TS_TRUE == gstAovHandle.stAovSWLightSensorParam.bEnableSWLightSensor)
						&& (TS_FALSE == gstAovHandle.stAovSWLightSensorParam.bCurrentRegardedStable))
					{
						printf("Continue to handle the next frame while AE unstable\n");
					}
					else
					{
						do
						{
							if (TS_FALSE == bFlag_ConsumeWaitBegin)
							{
								if (bThreadNeedFree)
								{
									pthread_join(pConsumeWaitThread, NULL);
									bThreadNeedFree = TS_FALSE;
								}
								
								CHECK_AOV_RESULT(TS_Common_AovEnterSuspend(), s32Ret, EXIT);								
								sample_aov_set_vin_recv_num(VENC_STREM_AOV_SAVE_NUM);								
								break;
							}
				
							usleep(1 * 1000);
				
						} while (1);
					}
				
					gstAovHandle.eLastWakeupType	= gstAovHandle.eCurrentWakeupType;
					gstAovHandle.eCurrentWakeupType = TS_Common_AovWakeupCheck(&gstAovHandle);
				}
				else
				{
					sample_aov_set_vin_recv_num(VENC_STREM_NORMAL_SAVE_NUM);
					//vin_restart();				  
					printf("@@@@@ TS_Common_AovSetHighFps:DET_DETECTED! \n");
					CHECK_AOV_RESULT(TS_Common_AovSetHighFps(&gstAovHandle), s32Ret, EXIT);
				}
				
				break;


            case E_TS_WAKEUP_PREVIEW:
				printf("@@@@@ E_TS_WAKEUP_PREVIEW! \n");

                eRemoteStatus = TS_Common_AovRemoteStatusCheck((TS_U8 *)gstAovHandle.stAutoTestParam.au8KeyBoardInput);
                if (E_TS_REMOTE_DISCONNECT == eRemoteStatus)
                {
                    CHECK_AOV_RESULT(TS_Common_AovSetLowFps(&gstAovHandle), s32Ret, EXIT);

                    /*Now never enter into the branch*/
                    if ((TS_TRUE == bFlag_InConsume) && (TS_FALSE == bFlag_ConsumeWaitBegin))
                    {
                        int pthreadret         = 0;
                        bFlag_ConsumeWaitBegin = TS_TRUE;
                        pthreadret             = pthread_create(&pConsumeWaitThread, NULL, TS_ConsumeWaitThread, NULL);
                        if (pthreadret != 0)
                        {
                            printf("[%d]error! pthreadret:%d\n", __LINE__, pthreadret);
                            bFlag_ConsumeWaitBegin = TS_FALSE;
                        }
                        else
                        {
                            bThreadNeedFree = TS_TRUE;
                        }
                    }

                    if ((TS_TRUE == gstAovHandle.stAovSWLightSensorParam.bEnableSWLightSensor)
                        && (TS_FALSE == gstAovHandle.stAovSWLightSensorParam.bCurrentRegardedStable))
                    {
                        printf("Continue to handle the next frame while AE unstable\n");
                    }
                    else
                    {
                        do
                        {
                            if (TS_FALSE == bFlag_ConsumeWaitBegin)
                            {
                                if (bThreadNeedFree)
                                {
                                    pthread_join(pConsumeWaitThread, NULL);
                                    bThreadNeedFree = TS_FALSE;
                                }
								
                                CHECK_AOV_RESULT(TS_Common_AovEnterSuspend(), s32Ret, EXIT);								
								sample_aov_set_vin_recv_num(VENC_STREM_AOV_SAVE_NUM);								
                                break;
                            }

							usleep(1 * 1000);

                        } while (1);
                    }


                    gstAovHandle.eLastWakeupType    = gstAovHandle.eCurrentWakeupType;
                    gstAovHandle.eCurrentWakeupType = TS_Common_AovWakeupCheck(&gstAovHandle);
                }
                else
                {
                    sample_aov_set_vin_recv_num(VENC_STREM_NORMAL_SAVE_NUM);
					//vin_restart();
					printf("@@@@@ TS_Common_AovSetHighFps:PREVIEW_DETECTED! \n");                
                    CHECK_AOV_RESULT(TS_Common_AovSetHighFps(&gstAovHandle), s32Ret, EXIT);
                }

                break;

            default:
				printf("@@@@@ default! \n");
                SAMPLE_PRT("TS_Common_AovWakeupCheck fail\n");
                goto EXIT;
        }

        gettimeofday(&stbegin, NULL);
        gettimeofday(&(gstAovHandle.stResumeTime), NULL);

		if (E_TS_FPS_LOW == gstAovHandle.stAovPipeAttr.eCurrentFps)
		{
			if (E_TS_WAKEUP_TIMER == gstAovHandle.eCurrentWakeupType)
			{
			
				//if ((__AovStreamListSize(&gstStreamHandle) >= gstAovHandle.stAovParam.u32WriteStreamTriggerSize)
					//|| (s32DiffTime >= gstAovHandle.stAovParam.u32WriteStreamTriggerTime))

				if ((1 == g_aov_venc_stream0_buf.save_file_flag) 
					|| (1 == g_aov_venc_stream1_buf.save_file_flag)) 
				
				{
					printf("@@@@@ gMutex_StateSwitchDoneForConsume LowFPS! \n");

				    gettimeofday(&(gstAovHandle.stAovStartTime), NULL);					
					//insmod_mmc(); //加载mmc驱动
					gstAovHandle.uStoreFrameNum = gstStreamHandle.u32ListCnt;
					SetReqIDRFlag(TS_TRUE);
					
					pthread_mutex_lock(&gMutex_StateSwitchDoneForConsume);
					bFlag_ConsumeStart = TS_TRUE;
					pthread_cond_signal(&gCond_StateSwitchDoneForConsume);
					pthread_mutex_unlock(&gMutex_StateSwitchDoneForConsume);

					wait_consume_thrd_exit();
				}
			}
			else // E_TS_WAKEUP_PIR || E_TS_WAKEUP_PREVIEW
			{
				/*do nothing*/
			}	

			vin_stop_en(&gstAovHandle);
			
			pthread_mutex_lock(&gMutex_StateSwitchDoneForProduce);
			bFlag_ProduceStart = TS_TRUE;
			pthread_cond_signal(&gCond_StateSwitchDoneForProduce);
			pthread_mutex_unlock(&gMutex_StateSwitchDoneForProduce);
			
			pthread_mutex_lock(&gMutex_StateSwitchDoneForDet);
			bFlag_DetStart = TS_TRUE;
			pthread_cond_signal(&gCond_StateSwitchDoneForDet);
			pthread_mutex_unlock(&gMutex_StateSwitchDoneForDet);
		}
		else
		{
			printf("@@@@@ gMutex_StateSwitchDoneForConsume HighFPS! \n");
			//insmod_mmc(); //加载mmc驱动，
			vin_stop_en(&gstAovHandle);

			pthread_mutex_lock(&gMutex_StateSwitchDoneForConsume);
			bFlag_ConsumeStart = TS_TRUE;
			pthread_cond_signal(&gCond_StateSwitchDoneForConsume);
			pthread_mutex_unlock(&gMutex_StateSwitchDoneForConsume);

			wait_consume_thrd_exit();
			
			pthread_mutex_lock(&gMutex_StateSwitchDoneForHighFPS);
			bFlag_HighFPSStart = TS_TRUE;
			pthread_cond_signal(&gCond_StateSwitchDoneForHighFPS);
			pthread_mutex_unlock(&gMutex_StateSwitchDoneForHighFPS);
		}
    }

EXIT:
    printf("Exit TS_StateSwitchThread\n");
    gstAovThreadParm.bDetStateSwitchThreadExit = TS_FALSE;

    sleep(1);

    return NULL;
}

static TS_S32 TS_AOV_Preview()
{
    pthread_t pStateSwitchThread;
    pthread_t pStreamProduceThread;
    pthread_t pStreamConsumeThread;
    pthread_t pDetectThread;
    pthread_t pHighFPSThread;

    gstAovThreadParm.bProcessExit              = TS_FALSE;
    gstAovThreadParm.bStreamProduceThreadExit  = TS_FALSE;
    gstAovThreadParm.bStreamConsumeThreadExit  = TS_FALSE;
    gstAovThreadParm.bDetStateSwitchThreadExit = TS_FALSE;
    gstAovThreadParm.bStreamDetThreadExit      = TS_FALSE;
    gstAovThreadParm.bAudioThreadExit          = TS_FALSE;

    gstAovHandle.stAovPipeAttr.u32SensorNum = 1;

    TSCHECKRESULT(TS_Common_AovGetDefaultAttr(&gstAovHandle));
    gstAovHandle.stAovPipeAttr.stVifParam[0].u8SensorIndex = 0;
    gstAovHandle.stAovPipeAttr.stVifParam[1].u8SensorIndex = 1;
    gstAovHandle.stAutoTestParam.bAutoTest                 = TS_FALSE;
    gstAovHandle.stAovPipeAttr.stAudioParam.bEnable        = TS_FALSE;
    gstAovHandle.stAovPipeAttr.stAudioParam.bAoEnable      = TS_FALSE;

    SAMPLE_COMM_AOV_StreamBufInit();

    //TSCHECKRESULT(TS_Common_AovStreamCreate(&gstStreamHandle));

    pthread_create(&pStreamProduceThread, NULL, TS_StreamProduceThread, NULL);
    pthread_create(&pStreamConsumeThread, NULL, TS_StreamConsumeThread, NULL);
    pthread_create(&pDetectThread, NULL, TS_DetectThread, NULL);
    pthread_create(&pHighFPSThread, NULL, TS_HighFPSThread, NULL);
    pthread_create(&pStateSwitchThread, NULL, TS_StateSwitchThread, NULL);

    /* 冷启动直接进高帧率 */
    pthread_mutex_lock(&gMutex_StateSwitchDoneForHighFPS);
    bFlag_HighFPSStart = TS_TRUE;
    pthread_cond_signal(&gCond_StateSwitchDoneForHighFPS);
    pthread_mutex_unlock(&gMutex_StateSwitchDoneForHighFPS);

	SAMPLE_PRT("TS_AOV_Preview ok\n");
    return TS_SUCCESS;
}

void show_help(void)
{
    LOG(" Usage: sample_aov num\n");
	LOG("  > 0              run num round aov flow, save encode data when buffer full\n");
	LOG("  0                always run, save encode data every round\n");
	LOG("  -1               always run, save encode data when buffer full\n");
    LOG("\n");
}

/******************************************************************************
* function : show usage
******************************************************************************/
void SAMPLE_VENC_Usage(char* sPrgNm)
{

	printf("\nUsage: %s [index] [sub-option]\n\n", sPrgNm);

	printf("Tips:\n");
	printf("  Press Ctrl+C to exit.\n");

	printf("Index:\n");
	printf("\t  0) H.265 encoding with RTSP stream.\n");
	printf("\t  1) MJPEG and JPEG. Press \"Enter\" to capture.\n");
	printf("\t  2) Encode 200 frames from YUV input.\n");

    return;
}

TS_S32 SAMPLE_VENC_CheckArgs(ALL_OPT_t * pOpts)
{
	#ifdef DX5336
	TS_S32 max_choise = 4;
	#else
	TS_S32 max_choise = 3;
	#endif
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

#if 0
/******************************************************************************
* function : to process abnormal case
******************************************************************************/
void SAMPLE_VENC_HandleSig(TS_S32 signo)
{
	SAMPLE_PRT("\n\n\033[0;31mReceive signal %s, exit...!\033[0;39m\n\n", strsignal(signo));

    signal(SIGINT, SIG_IGN);
    signal(SIGTERM, SIG_IGN);
	g_sample_venc_terminal_all = 1;
}


static void SAMPLE_WAIT_Q_EXIT(ALL_OPT_t *pOpts)
{
	while(!g_sample_venc_terminal_all){
		if(pOpts->vi.userpic){
			if(access("/tmp/userpic_stop", F_OK) == 0)
			{
				remove("/tmp/userpic_stop");
				SAMPLE_PRT("vi userpic stop test\n");
				for(int i = 0; i < pOpts->camNum; i++){
					TS_MPI_VI_DisableUserPic(i);
				}
			}
			if(access("/tmp/userpic_start", F_OK) == 0)
			{
				remove("/tmp/userpic_start");
				SAMPLE_PRT("vi userpic start test\n");
				for(int i = 0; i < pOpts->camNum; i++){
					TS_MPI_VI_EnableUserPic(i);
				}
			}
		}
		usleep(100);
	}
}
#endif

TS_S32 SAMPLE_VENC_VI_Init( SAMPLE_VI_CONFIG_S *pstViConfig)
{
    TS_S32              s32Ret;
    VB_CONFIG_S 		stVbConf;

	stVbConf.astCommPool[0].u64BlkSize   = 1024;
	stVbConf.astCommPool[0].u32BlkCnt	  = 1;
	stVbConf.u32MaxPoolCnt = 1;

	s32Ret = SAMPLE_COMM_SYS_Init(&stVbConf);
    if (TS_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("SAMPLE_COMM_SYS_Init failed!\n");
        return s32Ret;
    }
	SAMPLE_PRT("SAMPLE_COMM_SYS_Init success!\n");

    s32Ret = SAMPLE_COMM_VI_StartVi(pstViConfig);
    if (TS_SUCCESS != s32Ret)
    {
        SAMPLE_COMM_SYS_Exit();
        SAMPLE_PRT("SAMPLE_COMM_VI_StartVi failed with %d!\n", s32Ret);
        return s32Ret;
    }

    return TS_SUCCESS;
}

TS_S32 SAMPLE_VENC_VPSS_Init(VPSS_GRP VpssGrp, SIZE_S * pPipeSize, SIZE_S * pChnlSize, TS_S32 * pMemCount,
	TS_S32 * pLoopDep, TS_BOOL * pbStitch, TS_S32 chnl_num)
{
#define ISP_VALID_FPS 13
#define ISP_VALID_FPS_TIME (int)(1000 / ISP_VALID_FPS)
#define ISP_VALID_WIDTH 20
#define ISP_VALID_MID_WIDTH 10 // 30(dsync_ms) - ISP_VALID_WIDTH
#define ISP_VALID_DELTA 8 // related to encode time joggle

	TS_S32 s32Ret = TS_FAILURE;
    VPSS_GRP_ATTR_S stVpssGrpAttr;
    VPSS_CHN_ATTR_S stVpssChnAttr[4];

#if 0
	LOOP_ENC_CFG_S stLoopEncCfg[2] = {
		{ 0, 1, 1 }, // inst_idx 0 sensorId 是否是主码流 下一帧编码通道
		{ 1, 1, 0 }, // inst_idx 1
	};
#else
	LOOP_ENC_CFG_S stLoopEncCfg[4] = {
		{ 0, 1, 1 }, // inst_idx 0 sensorId 是否是主码流 下一帧编码通道
		{ 0, 0, 2 }, // inst_idx 1
		{ 1, 1, 3 }, // inst_idx 2
		{ 1, 0, 0 } // inst_idx 3
	};
#endif

	stVpssGrpAttr.enGrpMode = VPSS_GRP_MODE_STREAM;
    stVpssGrpAttr.enDynamicRange = DYNAMIC_RANGE_SDR8;
    stVpssGrpAttr.enPixelFormat  = PIXEL_FORMAT_NV_12;
    stVpssGrpAttr.u32MaxW        = pPipeSize->u32Width;
    stVpssGrpAttr.u32MaxH        = pPipeSize->u32Height;
    stVpssGrpAttr.stFrameRate.s32SrcFrameRate = -1;
    stVpssGrpAttr.stFrameRate.s32DstFrameRate = -1;

    for(TS_S32 i = 0; i < chnl_num; i ++)
    {
    	memset(&stVpssChnAttr[i], 0, sizeof(VPSS_CHN_ATTR_S));
		stVpssChnAttr[i].u32Width					  = pChnlSize[i].u32Width;
		stVpssChnAttr[i].u32Height					  = pChnlSize[i].u32Height;
		stVpssChnAttr[i].enChnMode					  = VPSS_CHN_MODE_USER;
		stVpssChnAttr[i].enCompressMode 			  = COMPRESS_MODE_NONE;
		stVpssChnAttr[i].enDynamicRange 			  = DYNAMIC_RANGE_SDR8;
		stVpssChnAttr[i].enVideoFormat				  = VIDEO_FORMAT_LINEAR;
		stVpssChnAttr[i].enPixelFormat				  = PIXEL_FORMAT_NV_12;
		stVpssChnAttr[i].stFrameRate.s32SrcFrameRate  = -1;
		stVpssChnAttr[i].stFrameRate.s32DstFrameRate  = -1;
		stVpssChnAttr[i].u32Depth					  = 3;
		stVpssChnAttr[i].bMirror						= TS_FALSE;
		stVpssChnAttr[i].bFlip							= TS_FALSE;
		stVpssChnAttr[i].enVideoFormat					= VIDEO_FORMAT_LINEAR;
		stVpssChnAttr[i].stAspectRatio.enMode			= ASPECT_RATIO_NONE;
		stVpssChnAttr[i].u32MaxW						= pChnlSize[i].u32Width;
		stVpssChnAttr[i].u32MaxH						= pChnlSize[i].u32Height;
		stVpssChnAttr[i].u32MemCount 					= pMemCount ? pMemCount[i] : 1;
		stVpssChnAttr[i].bVpuLoop						= TS_FALSE;
		stVpssChnAttr[i].u32Align						= 16;

		if(pLoopDep[i] > 0){
			int idx = VpssGrp * 2 + i;
			stVpssChnAttr[i].stFastFlow.stLoopEncCfg = stLoopEncCfg[idx];
			if (VpssGrp == 0) {
				if (i == 0) {
					stVpssChnAttr[i].stFastFlow.s8Index = 0;
					stVpssChnAttr[i].stFastFlow.enFastFlow = FAST_FLOW_MODE_LOOP1;
					stVpssChnAttr[i].stFastFlow.u32Depth = 24;
					stVpssChnAttr[i].stFastFlow.s8SyncChannel = 2;
					stVpssChnAttr[i].stFastFlow.u32MinTiming = ISP_VALID_WIDTH + ISP_VALID_MID_WIDTH;
					stVpssChnAttr[i].stFastFlow.u32MaxTiming = ISP_VALID_FPS_TIME - ISP_VALID_WIDTH - ISP_VALID_MID_WIDTH + ISP_VALID_DELTA;
				} else {
					stVpssChnAttr[i].stFastFlow.s8Index = -1;
					stVpssChnAttr[i].stFastFlow.enFastFlow = FAST_FLOW_MODE_NORMAL;
					stVpssChnAttr[i].stFastFlow.u32Depth = 0;
					stVpssChnAttr[i].stFastFlow.s8SyncChannel = 2;
				}
			} else {
				if (i == 0) {
					stVpssChnAttr[i].stFastFlow.s8Index = 2;
					stVpssChnAttr[i].stFastFlow.enFastFlow = FAST_FLOW_MODE_LOOP1;
					stVpssChnAttr[i].stFastFlow.u32Depth = 24;
					stVpssChnAttr[i].stFastFlow.s8SyncChannel = 2;
					stVpssChnAttr[i].stFastFlow.u32MinTiming = 0;
					stVpssChnAttr[i].stFastFlow.u32MaxTiming = ISP_VALID_FPS_TIME - ISP_VALID_WIDTH - ISP_VALID_MID_WIDTH + ISP_VALID_DELTA;
				} else {
					stVpssChnAttr[i].stFastFlow.s8Index = -1;
					stVpssChnAttr[i].stFastFlow.enFastFlow = FAST_FLOW_MODE_NORMAL;
					stVpssChnAttr[i].stFastFlow.u32Depth = 0;
					stVpssChnAttr[i].stFastFlow.s8SyncChannel = 2;
				}
			}
			SAMPLE_PRT(
				" --> stVpssChnAttr[%d].stFastFlow.s8Index: %d, enFastFlow: %d, u32Depth: %d, s8SyncChannel: %d, u32MinTiming: %d, u32MaxTiming: %d !\n",
				i, stVpssChnAttr[i].stFastFlow.s8Index, stVpssChnAttr[i].stFastFlow.enFastFlow,
				stVpssChnAttr[i].stFastFlow.u32Depth, stVpssChnAttr[i].stFastFlow.s8SyncChannel,
				stVpssChnAttr[i].stFastFlow.u32MinTiming, stVpssChnAttr[i].stFastFlow.u32MaxTiming);
		}
    }

    s32Ret = SAMPLE_COMM_VPSS_Start(VpssGrp, &stVpssGrpAttr,  stVpssChnAttr, chnl_num);
    if(s32Ret != TS_SUCCESS)
    {
        SAMPLE_PRT("start VPSS fail for %#x!\n", s32Ret);
    }
    return s32Ret;
}

TS_S32 SAMPLE_AOV(ALL_OPT_t * pOpts)
{
	TS_S32			s32Ret, i;
	TS_BOOL 		bVivpssOnline = TS_TRUE;

	TS_BOOL			bIspByfly = TS_FALSE;
	VI_PIPE 		ViPipe;
	SAMPLE_VI_CONFIG_S stViConfig = {0};
	SIZE_S			stSize_vipipe = {1920, 1080};
	TS_S32			camNum = 2;

	VPSS_GRP		VpssGrp;
	SIZE_S			stSize_vpssChnl[] = {{1920, 1080}, {640, 360}};
	TS_S32			memCount_tbl[] = {1, 1};
	TS_S32			loopDep_tbl[] = {0};
	TS_BOOL			stitch_tbl[] = {0};
	TS_S32			VpssChnlNum = 2;

	VENC_CHN		VencChn[] = {0, 1};
	VENC_GOP_MODE_E enGopMode;
	VENC_GOP_ATTR_S stGopAttr = {0};
	TS_S32			vencNum = 2;
	SAMPLE_VENC_CHNL_ATTR_S vencAttrs[2] = {0};
	SAMPLE_VENC_CHNL_ATTR_S * pVencAttr = &vencAttrs[0];

	pVencAttr->enType = PT_H264;
	pVencAttr->u32FrameRate = pOpts->vi.fps;
	pVencAttr->enRcMode = SAMPLE_RC_CBR;
	pVencAttr->u32Profile = 0;
	pVencAttr->u32Bitrate = 1000;
	pVencAttr->u32Gop = 50;
	pVencAttr->s32RotateDegree = 0;
	memcpy(&pVencAttr->stGopAttr, &stGopAttr, sizeof(stGopAttr));
	if(loopDep_tbl[0] > 0){
		pVencAttr->fast_flow_mode = TS_VENC_FAST_FLOW_MODE_LOOP;
	}
	
	pVencAttr->buf_size = 2000000;
	pVencAttr->super_frame_mode = SUPERFRM_NONE;
	pVencAttr->super_I_frm_bits_thr = 10000000;
	pVencAttr->super_P_frm_bits_thr = 10000000;
	
	SAMPLE_COMM_SYS_GetPicSizeE(stSize_vpssChnl[0].u32Width, stSize_vpssChnl[0].u32Height, &pVencAttr->enSize);
	memcpy(&vencAttrs[1], &vencAttrs[0], sizeof(SAMPLE_VENC_CHNL_ATTR_S));

	SAMPLE_PRT("venc[%d] : payload=%s@%d, rcMode=%s@%d, fps=%d, gop=%d, wh=[%d,%d], sizeE=%d, is_shared_ring_buf=%d, shared_ring_buf_size=%d bufSize=%d\n",
		vencNum, 
		pVencAttr->enType == PT_H265 ? "h265" : "otherPT", pVencAttr->enType,
		pVencAttr->enRcMode == SAMPLE_RC_CBR ? "cbr" : "otherRC", pVencAttr->enRcMode,
		pVencAttr->u32FrameRate,
		pVencAttr->u32Gop,
		stSize_vpssChnl[0].u32Width, stSize_vpssChnl[0].u32Height,
		pVencAttr->enSize,
		pVencAttr->is_shared_ring_buf,
		pVencAttr->shared_ring_buf_size,
		pVencAttr->buf_size);

	stViConfig.s32WorkingViNum		 = camNum;
	for(i = 0; i < camNum; i ++){
		SAMPLE_PIPE_INFO_S * pstPipeInfo = &stViConfig.astViInfo[i].stPipeInfo;
		SAMPLE_CHN_INFO_S * pstChnInfo = &stViConfig.astViInfo[i].stChnInfo;

		pstPipeInfo->aPipe		= i;
		pstPipeInfo->enBitWid	= pOpts->vi.bitwidth;
		pstPipeInfo->enBayer	= pOpts->vi.bayerformat;
		pstPipeInfo->width		= stSize_vipipe.u32Width;
		pstPipeInfo->height		= stSize_vipipe.u32Height;
		pstPipeInfo->frameRate	= pOpts->vi.fps;
		pstPipeInfo->enWdrMode	= WDR_MODE_NONE;
		if(pOpts->vi.wdr_dol2){
			pstPipeInfo->enWdrMode = WDR_MODE_2To1_LINE;
		}
		else if(pOpts->vi.wdr_stagger){
			pstPipeInfo->enWdrMode = WDR_MODE_2To1_FRAME_FULL_RATE;
		}

		pstPipeInfo->bIspByFly	= pOpts->vi.ispbyfly;
		if( TS_TRUE == pstPipeInfo->bIspByFly)
		{
			pstPipeInfo->bDynFpsSync = TS_TRUE;
		}
		else
		{
			pstPipeInfo->bDynFpsSync = TS_FALSE;
		}
		
		if(TS_TRUE == bVivpssOnline){
			pstPipeInfo->enMastPipeMode = VI_ONLINE_VPSS_ONLINE;
			pstPipeInfo->enPixFmt	= PIXEL_FORMAT_RGB_888;
		}
		else{
			pstPipeInfo->enMastPipeMode = VI_ONLINE_VPSS_OFFLINE;
			pstPipeInfo->enPixFmt	= PIXEL_FORMAT_NV_12;
		}

		pstChnInfo->ViChn[0]	= 0;
		pstChnInfo->width[0]	= stSize_vipipe.u32Width;
		pstChnInfo->height[0]	= stSize_vipipe.u32Height;
		pstChnInfo->validChnlNum= 1;
		pstChnInfo->enPixFormat = PIXEL_FORMAT_NV_12;
	}

	if(TS_TRUE == bIspByfly){
		SAMPLE_PRT("do something when ispByFly\n");
		//system("echo dsync_ms 30 >/proc/isp_stat");
	}

	s32Ret = SAMPLE_VENC_VI_Init(&stViConfig);
	if(s32Ret != TS_SUCCESS)
	{
		SAMPLE_PRT("Init VI err for %#x!\n", s32Ret);
		return TS_FAILURE;
	}

	for(i = 0; i < camNum; i ++){
		VpssGrp = i;
		s32Ret = SAMPLE_VENC_VPSS_Init(VpssGrp, &stSize_vipipe, stSize_vpssChnl, memCount_tbl, loopDep_tbl, stitch_tbl, VpssChnlNum);
		if (TS_SUCCESS != s32Ret)
		{
			SAMPLE_PRT("Init VPSS group[%d] err for %#x!\n", VpssGrp, s32Ret);
			goto EXIT_VI_STOP;
		}
		SAMPLE_PRT("Init VPSS group[%d] success!\n", VpssGrp);

		if(pOpts->vpss.grp_crop.u32Width > 0 && pOpts->vpss.grp_crop.u32Height > 0){
			s32Ret = SAMPLE_COMM_VPSS_GrpCrop(VpssGrp, 0, 0, pOpts->vpss.width_crop, pOpts->vpss.height_crop);
		}
	}

	if(TS_FALSE == bVivpssOnline){
		for(i = 0; i < camNum; i ++){
			ViPipe = i;
			VpssGrp = i;
			s32Ret = SAMPLE_COMM_VI_Bind_VPSS(ViPipe, 0, VpssGrp);
			if(s32Ret != TS_SUCCESS)
			{
				SAMPLE_PRT("VI Bind VPSS err for %#x!\n", s32Ret);
				goto EXIT_VI_STOP;
			}
		}
	}
	else {
		SAMPLE_PRT("do NOT need VI Bind VPSS \n");
	}


    /******************************************
	start stream venc
	******************************************/
	enGopMode = VENC_GOPMODE_NORMALP;

	s32Ret = SAMPLE_COMM_VENC_GetGopAttr(enGopMode,&stGopAttr);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Venc Get GopAttr for %#x!\n", s32Ret);
		goto EXIT_VI_VPSS_UNBIND;
	}

	s32Ret = SAMPLE_COMM_VENC_StartEx(VencChn[0], &vencAttrs[0]);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Venc Start failed for %#x!\n", s32Ret);
		goto EXIT_VI_VPSS_UNBIND;
	}
	
	s32Ret = SAMPLE_COMM_VPSS_Bind_VENC(0, 0, VencChn[0]);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Venc Get GopAttr failed for %#x!\n", s32Ret);
		goto EXIT_VENC_H265_STOP;
	}

	s32Ret = SAMPLE_COMM_VENC_StartEx(VencChn[1], &vencAttrs[1]);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Venc Start failed for %#x!\n", s32Ret);
		goto EXIT_VI_VPSS_UNBIND;
	}
	
	s32Ret = SAMPLE_COMM_VPSS_Bind_VENC(1, 0, VencChn[1]);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Venc Get GopAttr failed for %#x!\n", s32Ret);
		goto EXIT_VENC_H265_STOP;
	}

	#if 0
	s32Ret = SAMPLE_COMM_AOV_VENC_StartGetStreamV2(VencChn, vencNum, type);
	if (TS_SUCCESS != s32Ret)
	{
		SAMPLE_PRT("Start Venc failed!\n");
		goto EXIT_VENC_H265_STOP;
	}
	#endif

	s32Ret = TS_AOV_Preview();
	if (TS_SUCCESS != s32Ret) {
		SAMPLE_PRT("TS_AOV_Preview failed!\n");
		goto EXIT_VENC_H265_STOP;
	}

    sample_aov_set_vin_recv_num(0x7fffffff);
    if (TS_SUCCESS != TS_MPI_VPSS_Start_Camera()) {
		SAMPLE_PRT("TS_MPI_VPSS_Start_Camera fail !\n");
    }

	// 退出
	SAMPLE_COMM_SYS_LOOP_AND_WAIT(pOpts);

	/******************************************
	 exit process
	******************************************/
	//SAMPLE_COMM_AOV_VENC_StopGetStream();
	SAMPLE_PRT("\nStart Exiting\n");

EXIT_VENC_H265_STOP:
	SAMPLE_COMM_VPSS_UnBind_VENC(0, 0, VencChn[0]);
	SAMPLE_COMM_VENC_Stop(VencChn[0]);
	SAMPLE_COMM_VPSS_UnBind_VENC(1, 0, VencChn[1]);
	SAMPLE_COMM_VENC_Stop(VencChn[1]);
EXIT_VI_VPSS_UNBIND:

	if(TS_FALSE == bVivpssOnline){
		for(i = 0; i <	camNum; i ++){
			SAMPLE_COMM_VI_UnBind_VPSS(i, 0, i);
		}
	}
	else{
		SAMPLE_PRT("do NOT need unbind vi and vpss\n");
	}

EXIT_VI_STOP:
	if(TS_TRUE == bVivpssOnline){
		SAMPLE_COMM_VI_StopVi(&stViConfig);
		for(i = 0; i <  camNum; i ++){
			SAMPLE_COMM_VPSS_Stop(i, VpssChnlNum);
		}
	} else {
		for(i = 0; i <	camNum; i ++){
			SAMPLE_COMM_VPSS_Stop(i, VpssChnlNum);
		}
		SAMPLE_COMM_VI_StopVi(&stViConfig);
	}
	SAMPLE_COMM_SYS_Exit();

	return s32Ret;
}

/******************************************************************************
* function	  : main()
* Description : video venc sample
******************************************************************************/
int main(int argc, char *argv[])
{
	TS_S32 s32Ret = 0;
	ALL_OPT_t all_opt = {0};

	SAMPLE_COMM_SYS_ShowVersion(argv[0]);

	if(TS_SUCCESS != sample_comm_parse_args(argc, argv, 3, SAMPLE_VENC_CheckArgs, &all_opt)){
		SAMPLE_VENC_Usage(argv[0]);
		return TS_FAILURE;
	}

	signal(SIGINT, SAMPLE_COMM_SYS_HandleSig);
	signal(SIGTERM, SAMPLE_COMM_SYS_HandleSig);

	SAMPLE_COMM_SYS_CLEAR_FLAGS();

	#if 0
    g_aov_rounds = atoi(argv[1]);
    SAMPLE_PRT("aov_rounds:%d\n", g_aov_rounds);
    if (g_aov_rounds < -1 ) {
        show_help();
        return -1;
    }
	#endif

	SAMPLE_AOV(&all_opt);
	
	if (TS_SUCCESS == s32Ret)
	{ printf("program exit normally!\n"); }
	else
	{ printf("program exit abnormally!\n"); }

	exit(s32Ret);
}



