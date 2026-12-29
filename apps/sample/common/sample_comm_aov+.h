#ifndef __SAMPLE_COMM__AUDIO_H__
#define __SAMPLE_COMM__AUDIO_H__

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#include <pthread.h>

#include "ts_common.h"
#include "ts_buffer.h"
#include "ts_comm_sys.h"
#include "ts_comm_vb.h"
#include "ts_comm_aio.h"
#include "ts_comm_adec.h"
#include "ts_comm_aenc.h"
#include "ts_comm_ai.h"
#include "ts_comm_ao.h"
#include "ts_defines.h"

#define AOV_DEBUG 0
#if AOV_DEBUG
#define PRINT_AOV_DEBUG(...) printf(__VA_ARGS__)
#else
#define PRINT_AOV_DEBUG(...)
#endif

#define __CURRENT_TIME__ \
	({ \
		struct timeval __tv; \
		gettimeofday(&__tv, NULL); \
		struct tm *__tm = localtime(&__tv.tv_sec); \
		static char __buf[64]; \
		snprintf(__buf, sizeof(__buf), "%02d-%02d-%02d %02d:%02d:%02d.%03d", \
				 __tm->tm_year % 100, __tm->tm_mon + 1, __tm->tm_mday, \
				 __tm->tm_hour, __tm->tm_min, __tm->tm_sec, \
				 (int)(__tv.tv_usec / 1000)); \
		__buf; \
	})
#define AOV_LOG(_fmt_, ...)  do{printf("\033[1;34m AOV_LOG:%s:" _fmt_ "\033[0m",__CURRENT_TIME__, ##__VA_ARGS__);}while(0)

#define VENC_CHN_NUM				2
#define FPS_HIGH                    15
#define FPS_LOW                     1
#define MAX_FRAME_HANDLE            (32)
#define DET_THRESHOLD               0.7
#define DET_TARGETID                0
#define RTC_DEVICE_NAME             "/dev/rtc0"
#define WAKEUP_EVENT_FILE_NAME      "/sys/devices/virtual/sstar/rtcpwc/wakeup_event"
#define WAKEUP_EVENT_TIMER          "rtc_alarm"
#define WAKEUP_EVENT_PREVIEW        "rtc_io0"
#define WAKEUP_EVENT_PIR            "rtc_io1"
#define IS_DUALOS                   "/proc/dualos"
#define ALARM_DEVICE_NAME           "/sys/devices/virtual/sstar/rtcpwc/alarm_timer"
#define ALARM_THRESHOLD_DEVICE_NAME "/sys/devices/virtual/sstar/rtcpwc/alarm_threshold"
#define POWER_STATE                 "/sys/power/state"
#define PM_FREEZE_TIMEOUT           "/sys/power/pm_freeze_timeout"
#define PM_FREEZE_EXPECT_TIME       "300"
#define FAILED_FREEZE               "/sys/power/suspend_stats/failed_freeze"
#define RTCPWC_FOR_OS               "/sys/class/sstar/rtcpwc/save_in_sw3"
#define GPIO_EXPORT_NAME            "/sys/class/gpio/export"
#define GPIO_PIR_EVENT              9
#define GPIO_WIFI_EVENT             10
#define GPIO_EVENT_DONE             "11"
#define GPIO_PIR_FLAG               "9"
#define GPIO_USER_PREVIEW_FLAG      "10"
#define GPIO_SUSPEND_NOTICE         "12"
#define ALARM_THRESHOLD_VALUE       500
#define AOV_MAX_SENSOR_NUM          2
#define SENSOR_0                    0
#define SENSOR_1                    1
#define PIPE_VENC_GOP               30
#define VENC_STREAM_POOL_BUFFER     50
#define CMDID_SLEEP_MODE            (0x01)
#define AO_WRITE_SIZE               2048
#define DAYNIGHT_BV_THRESHOLD       -10000
#define DAYNIGHT_LUX_THRESHOLD      10
#define STABLEFRAMESBEFORETURNIR    2
#define STABLEFRAMESAFTERTURNIR     6

#define ALG_DETECT_IMAGE_H 360
#define ALG_DETECT_IMAGE_W 640
#define ALG_RGB_CHN 	   4
#define ALG_TOP_PADDING_H 12
#define ALG_BOTTOM_PADDING_H 12

#define VENC_STREAM_BUF_SIZE (2 * 1024 * 1024)  /* Note: the buffer size must large than Max(VENC_STREM_NORMAL_SAVE_NUM, VENC_STREM_AOV_SAVE_NUM)*Max(1 encode frame size)*/
#define VENC_STREAM_BUF_NUM (2)

#ifndef TSCHECKRESULT
#define TSCHECKRESULT(_func_)                                                              \
    do                                                                                     \
    {                                                                                      \
        TS_S32 s32Ret = TS_SUCCESS;                                                        \
        s32Ret        = _func_;                                                            \
        if (s32Ret != TS_SUCCESS)                                                          \
        {                                                                                  \
            printf("[%s %d]exec function failed, error:%x\n", __func__, __LINE__, s32Ret); \
            return s32Ret;                                                                 \
        }                                                                                  \
        else                                                                               \
        {                                                                                  \
            printf("(%s %d)exec function pass\n", __FUNCTION__, __LINE__);                 \
        }                                                                                  \
    } while (0)
#endif

#define MIPIRX_CHECK_NULL_PTR(ptr)\
    do{\
        if(NULL == ptr)\
        {\
            TS_ERR("NULL point \r\n");\
            return TS_FAILURE;\
        }\
    } while(0)

#define CHECK_AOV_RESULT(_func_, _ret_, _exit_label_)                                     \
    do                                                                                    \
    {                                                                                     \
        _ret_ = _func_;                                                                   \
        if (_ret_ != TS_SUCCESS)                                                          \
        {                                                                                 \
            printf("[%s %d]exec function failed, error:%x\n", __func__, __LINE__, _ret_); \
            goto _exit_label_;                                                            \
        }                                                                                 \
    } while (0)

#define TS_CHECK_POINTER(pointer)        \
			{									 \
				if (pointer == NULL)			 \
				{								 \
					SAMPLE_PRT("NULL pointer!!!\n"); \
					return -1;					 \
				}								 \
			}

#define CMDID_EARLYINIT_SHUTTER_GAIN (0x03)
#define EARLYINIT_PARAM_TYPE_MASTER  (0x1)

#define VENC_STREM_AOV_SAVE_NUM (1)
#define VENC_STREM_NORMAL_SAVE_NUM (0x7fffffff)

typedef enum
{
    E_TS_WAKEUP_TIMER = 0,
    E_TS_WAKEUP_PIR,
    E_TS_WAKEUP_PREVIEW
} TS_WakeupType_e;

typedef enum
{
    E_TS_OS_PURELINUX = 0,
    E_TS_OS_DUALOS
} TS_OSType_e;

typedef enum
{
    E_TS_BATTERYLEVEL_NORMAL = 0,
    E_TS_BATTERYLEVEL_LOW
} TS_BatteryLevel_e;

typedef enum
{
    E_TS_REMOTE_DISCONNECT = 0,
    E_TS_REMOTE_CONNECTTING,
    E_TS_REMOTE_CONNECTED

} TS_RemoteStatus_e;

typedef enum
{
    E_TS_DET_DETECTED = 0,
    E_TS_DET_UNDETECTED,
    E_TS_DET_DELAYCONFIRM
} TS_DetResult_e;

typedef enum
{
    E_TS_FPS_LOW,
    E_TS_FPS_HIGH
} TS_FpsType_e;

typedef enum
{
    E_TS_SYSOFF_POWEROFF,
    E_TS_SYSOFF_REBOOT
} TS_SysoffType_e;

typedef enum
{
    E_TS_LIGHT_BRIGHT,
    E_TS_LIGHT_DARK
} TS_EnvBrightnessType_e;

typedef enum
{
    E_SWITCH_STATE_OFF,
    E_SWITCH_STATE_ON,
    E_SWITCH_STATE_KEEP = 8,
    E_SWITCH_STATE_ERROR,
} SSTAR_Switch_State_e;

typedef enum
{
    E_LIGHT_TYPE_IR,
    E_LIGHT_TYPE_LED,
    E_LIGHT_TYPE_MAX,
} SSTAR_Light_Type_e;

typedef enum
{
    E_CONTROL_TYPE_LONG_TERM_OFF,
    E_CONTROL_TYPE_LONG_TERM_ON,
    E_CONTROL_TYPE_MULTI_FRAME,
    E_CONTROL_TYPE_MAX,
} SSTAR_Control_Type_e;

enum AOV_FRAME_TYPE
{
	AOV_FRAME_TYPE_I		 =	1,
	AOV_FRAME_TYPE_P		 =	0,
	AOV_FRAME_TYPE_B		 =	2,
	AOV_FRAME_TYPE_AUDIO	 =	3,
	AOV_FRAME_TYPE_JPEG 	 =	4,
	AOV_FRAME_TYPE_OTHERS	 =	5,
	AOV_FRAME_TYPE_INFO 	 =	6,
	AOV_FRAME_TYPE_NULL 	 =	0xFF,
};

struct aov_frameInfo_s
{
	int frameLen;			//帧数据长度
	int frameType;			//帧类型(I B P)				type: enum AOV_FRAME_TYPE
	int frameEnc;			//编码格式(264/265...)		 type: enum AOV_ENC_TYPE
	uint frameID;
	int width;
	int height;
	//uint64_t timestamp_ms;  //时间标签
	struct tm frameTime; 
	void *frameData;		//帧数据
};

typedef struct SSTAR_Light_Ctl_Attr_s
{
    SSTAR_Control_Type_e controlType;
    SSTAR_Light_Type_e   lightType;
    int                  delayOpenTimeMs;
    unsigned int         lightIntensity;
} SSTAR_Light_Ctl_Attr_t;

typedef struct SSTAR_Light_Misc_Callback_Param_s
{
    int           vifDevId;
    unsigned long fun_ptr_addr;
} SSTAR_Light_Misc_Callback_Param_t;



typedef struct
{
    unsigned short u16SnrEarlyFps;
    unsigned short u16SnrEarlyFlicker;
    unsigned long  u32SnrEarlyShutter;
    unsigned long  u32SnrEarlyGainX1024;
    unsigned long  u32SnrEarlyDGain;
    unsigned long  u32SnrEarlyShutterShort;
    unsigned long  u32SnrEarlyGainX1024Short;
    unsigned long  u32SnrEarlyDGainShort;
    unsigned short u16SnrEarlyAwbRGain;
    unsigned short u16SnrEarlyAwbGGain;
    unsigned short u16SnrEarlyAwbBGain;
    unsigned long  u32SnrEarlyShutterMedium;
    unsigned long  u32SnrEarlyGainX1024Medium;
    unsigned long  u32SnrEarlyDGainMedium;
} __attribute__((packed)) MasterEarlyInitParam_t;

typedef struct TS_Common_DetBufHandle_s
{
    //MI_SYS_BufInfo_t  stDetBufInfo;
    //MI_SYS_BUF_HANDLE hDetHandle;
} TS_Common_DetBufHandle_t;

typedef struct TS_Common_AovFrameSize_s
{
    TS_U16 u16Width;
    TS_U16 u16Height;
} TS_Common_AovFrameSize_t;

typedef struct TS_Common_AovStreamHandle_s
{
    TS_U32                    u32ListCnt;
    TS_U32                    u32StreamSize;
    pthread_mutex_t           ListMutex;
} TS_Common_AovStreamHandle_t;

typedef struct TS_Common_AovLightTable_s
{
    TS_S32 lux;
    TS_U32 u32Shutter;
    TS_U32 u32Sensorgain;
    TS_U32 u32Ispgain;
} TS_Common_AovLightTable_t;

typedef struct TS_Common_AovSWLightSensorParam_s
{
    TS_BOOL bEnableSWLightSensor;
    TS_BOOL bKeep;
    TS_U32  u32StableFramesBeforeTurnIr;
    TS_U32  u32StableFramesAfterTurnIr;
    TS_BOOL bCurrentRegardedStable;
    TS_BOOL bLastRegardedStable;
    TS_BOOL bFlagTurnIRLedCut;
} TS_Common_AovSWLightSensorParam_t;

typedef struct TS_Common_AovLightCtlParam_s
{
    SSTAR_Light_Ctl_Attr_t stLightCtlAttr;
    SSTAR_Switch_State_e   eSwitchState;
} TS_Common_AovLightCtlParam_t;

typedef struct TS_Common_AovHWLightSensorParam_s
{
    TS_BOOL bEnableHWLightSensor;
    TS_BOOL bUpdateLight;
    TS_S32  lastLux;
    TS_S32  s32TigMode;
    TS_U8   u8LastIndex;
    TS_U32  u32DiffLux;
} TS_Common_AovHWLightSensorParam_t;

typedef struct TS_Common_AovLightMiscCtl_s
{
    TS_S32                            fd;
    TS_Common_AovLightCtlParam_t      stAovLightCtlParam;
    TS_Common_AovHWLightSensorParam_t stAovHWLightSensorParam;
} TS_Common_AovLightMiscCtlParam_t;

typedef struct TS_Common_AovAutoTestParam_s
{
    TS_BOOL        bAutoTest;
    struct timeval stTargetDetected;
    struct timeval stTargetBufferGet;
    char           au8KeyBoardInput[256];
} TS_Common_AovAutoTestParam_t;

typedef struct TS_Common_AovAudioParam_s
{
    TS_U8        stAiChnGrpId;
    //MI_AUDIO_DEV stAiDevId;
    //MI_AUDIO_DEV stAoDevId;
    TS_BOOL      bEnable;
    TS_BOOL      bAoEnable;
    TS_BOOL      bAudioRun;
    //MI_AI_If_e   enAiIf[2];
    //MI_AO_If_e   aenAoIf[2];
    char         au8AiFile[256];
    char         au8AoFile[256];
} TS_Common_AovAudioParam_t;

typedef struct TS_Common_AovFastAE_s
{
    TS_BOOL bEnableFastAE;
    TS_BOOL bIsDoFastAE;
} TS_Common_AovFastAE_t;

typedef struct TS_Common_AovVifParam_s
{
    TS_U32 u32SnrPadId;
    TS_U8  u8SensorIndex;
    TS_U32 u32VifGroupId;
    TS_U32 u32VifDevId;
    TS_U32 u32VifPortId;
} TS_Common_AovVifParam_t;


typedef struct
{
	TS_U32 width;
	TS_U32 height;
	PIXEL_FORMAT_E format;
} InputAttr_t;

typedef struct TS_Common_AovPipeAttr_s
{
    TS_U32                       u32SensorNum;
    TS_Common_AovVifParam_t      stVifParam[AOV_MAX_SENSOR_NUM];
    MPP_CHN_S             		stChnPortIsp[AOV_MAX_SENSOR_NUM];
    MPP_CHN_S             		stChnPortSclPreview[AOV_MAX_SENSOR_NUM];
    MPP_CHN_S             		stChnPortSclDetect[AOV_MAX_SENSOR_NUM];
    MPP_CHN_S             		stChnPortVenc[AOV_MAX_SENSOR_NUM];
    MPP_CHN_S             		stChnPortRgnAttached[AOV_MAX_SENSOR_NUM];
    TS_U32                       u32MaxStreamBufferNum;
    TS_U32                       u32MaxStreamBufferSize;
    TS_U32                       u32MaxFrameHandleNum;
    TS_S32						eVencType;
    //RGN_HANDLE                	ahFrame[MAX_FRAME_HANDLE];
    //RGN_HANDLE                	hOsd;
    //RGN_CHN_ATTR_S        		stChnPortFrameParam;
    //RGN_CHN_ATTR_S        		stChnPortOsdParam;
    //TS_Common_OsdDrawText_Attr_t stDrawTextAttr;
    void *                       pDetHandle;
    InputAttr_t                  stDetModelAttr;
    TS_Common_DetBufHandle_t *   pstDetBufHandle;
    char                         au8IqApiBinBrightPath[256];
    char                         au8IqApiBinDarkPath[256];
    TS_FpsType_e                 eCurrentFps;
    TS_FpsType_e                 eLastFps;
    TS_EnvBrightnessType_e       eCurrentLight;
    TS_EnvBrightnessType_e       eLastLight;
    TS_S32                       fdRtc;
    TS_Common_AovAudioParam_t    stAudioParam;
} TS_Common_AovPipeAttr_t;

typedef struct TS_Common_AovParam_s
{
    TS_U32                   u32DelayConfirmFrameNum;
    TS_U32                   u32SuspendTime;
    char                     au8StreamDumpPath[256];
    char                     au8DetectModelPath[256];
    TS_U32                   u32WriteStreamTriggerNum;
    TS_U32                   u32WriteStreamTriggerSize;
    TS_U32                   u32WriteStreamTriggerTime;//ms
    TS_Common_AovFrameSize_t stPreviewSize;
} TS_Common_AovParam_t;

typedef struct TS_Common_AovHandle_s
{
    TS_Common_AovParam_t              stAovParam;
    TS_Common_AovPipeAttr_t           stAovPipeAttr;
    TS_WakeupType_e                   eCurrentWakeupType;
    TS_WakeupType_e                   eLastWakeupType;
    TS_DetResult_e                    eCurrentDetResult;
    TS_DetResult_e                    eLastDetResult;
    TS_Common_AovAutoTestParam_t      stAutoTestParam;
    TS_Common_AovFastAE_t             stFastAEParam;
    TS_Common_AovLightMiscCtlParam_t  stLightMiscCtlParam;
    TS_Common_AovSWLightSensorParam_t stAovSWLightSensorParam;
    TS_BOOL                           bStressTest;
	TS_U32                            uLastFrameType;
	TS_U32                            uStoreFrameNum;
    struct timeval                    stResumeTime;
    struct timeval                    stAovStartTime;
} TS_Common_AovHandle_t;

typedef struct tsSAMPLE_VENC_GETSTREAM_PARA_S
{
    TS_BOOL bThreadStart;
    VENC_CHN VeChn[VENC_MAX_CHN_NUM];
    TS_S32  s32Cnt;
    TS_U32  u32GetStreamCnt[VENC_MAX_CHN_NUM];
	SAMPLE_VENC_CONSUME_TYPE consume_type;
} SAMPLE_VENC_GETSTREAM_PARA_S;

typedef struct sample_aov_venc_buf {
    TS_U8 buf[VENC_STREAM_BUF_NUM][VENC_STREAM_BUF_SIZE];
    TS_U32 buf_valid_size[VENC_STREAM_BUF_NUM];
    TS_U8 currrnt_buf_num;
    TS_U8 save_file_flag;
} sample_aov_venc_stream_buf_t;


TS_S32 sample_aov_set_vin_recv_num(int num);
TS_S32 SAMPLE_COMM_AOV_StartStream();
TS_S32 SAMPLE_COMM_AOV_VENC_StartGetStreamV2(VENC_CHN VeChn[], TS_S32 s32Cnt,
        SAMPLE_VENC_CONSUME_TYPE type);
TS_S32 SAMPLE_COMM_AOV_VENC_StopGetStream(void);
void SetVencThreadStart(TS_BOOL bVal);
TS_S32 TS_Common_AovStreamProduce(TS_VOID);
TS_S32 TS_Common_AovDetect(TS_Common_AovHandle_t *pstAovHandle);
TS_VOID *sample_aov_venc_stream_save_stream_proc(TS_VOID);
void vin_restart(void);
TS_VOID *SAMPLE_COMM_AOV_VENC_GetVencStreamProcV2(TS_VOID *p);
TS_S32 SAMPLE_COMM_AOV_StreamBufInit();
TS_S32 __AovWaitVencStreamEmpty(void);
TS_S32 TS_Common_AovEnterSuspend(void);
TS_WakeupType_e TS_Common_AovWakeupCheck(TS_Common_AovHandle_t *pstAovHandle);
TS_S32 TS_Common_AovSetLowFps(TS_Common_AovHandle_t *pstAovHandle);
TS_S32 TS_Common_AovSetHighFps(TS_Common_AovHandle_t *pstAovHandle);
void vin_stop_en(TS_Common_AovHandle_t *pstAovHandle);
TS_RemoteStatus_e TS_Common_AovRemoteStatusCheck(TS_U8 *pu8SimulateCmd);
void SetReqIDRFlag(TS_BOOL bVal);
TS_S32 TS_Common_AovGetDefaultAttr(TS_Common_AovHandle_t *pstAovHandle);


#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* End of #ifndef __SAMPLE_COMM__AUDIO_H__ */
