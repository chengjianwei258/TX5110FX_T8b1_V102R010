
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
#include "sample_comm_vpss.h"
#include "demo_comm_venc.h"
#include "sample_comm_util.h"
#include "sample_comm_venc.h"
#include "sample_comm_sys.h"
#include "RtspServerApp.h"
#include "common.h"
#include "ringBuffer.h"
#include "record.h"

typedef struct tsSAMPLE_VENC_GETSTREAM_PARA_S
{
    TS_BOOL bThreadStart;
    VENC_CHN VeChn[VENC_MAX_CHN_NUM];
    TS_S32  s32Cnt;
    TS_U32  u32GetStreamCnt[VENC_MAX_CHN_NUM];
	SAMPLE_VENC_CONSUME_TYPE consume_type;
} SAMPLE_VENC_GETSTREAM_PARA_S;

static pthread_t gs_VencPid;

static SAMPLE_VENC_GETSTREAM_PARA_S gs_stPara;

static char g_venc_save_path[128] = {0};
int d_wrFd = 0;
static char angle_loop[] = {'|','/','-','\\','|','/','-','\\'};
#define UPDATE_COUNT_INTERVAL (30*10)
#define REFRESH_TARGET_RATE (4.0f) //per second
#ifndef ARRAY_SIZE
#define ARRAY_SIZE(arr) (sizeof(arr)/sizeof(arr)[0])//without check __must_be_array(arr)
#endif

TS_U32 DEMO_ALGO_GetFileSize(FILE *pf)
{
	TS_U32 fileSize = 0;
	if(NULL != pf){
		if(0 == fseek(pf, 0, SEEK_END)){
			fileSize = ftell(pf);
		}
		rewind(pf);
	}
	return fileSize;
}

TS_S32 SAMPLE_ALG_LOAD_MODEL(const TS_CHAR* fileName, TS_U32 *pModelSize, TS_U8 **ppAddr) 
{
	FILE *pf_File = fopen(fileName, "rb");
	if(!pf_File) {
		return TS_FAILURE;
	}
	*pModelSize = DEMO_ALGO_GetFileSize(pf_File);
	TS_U8 *pAddress = (TS_U8 *)malloc(*pModelSize*sizeof(TS_U8));

	fread(pAddress, *pModelSize, 1, pf_File);
	fclose(pf_File);
	*ppAddr = pAddress;
	return TS_SUCCESS;
}

TS_S32 SAMPLE_ALG_VPSS_DestroyBox(TS_U32 VpssGrp, TS_U32 VpssChn)
{
	TS_S32 s32Ret;
	if (VpssGrp >= VPSS_MAX_GRP_NUM || VpssChn >= VPSS_MAX_CHN_NUM) {
		return -1;
	}
    VPSS_BOX_ATTR_S stBox;
	for (int i = 0; i < TSALG_DRAWBOX_MAX_NUM; ++i) {
        stBox.stBoxsInfo[i].u32Status = 2;
	}
	s32Ret = TS_MPI_VPSS_SetChnBoxAttr(VpssGrp, VpssChn, &stBox);
	if (0 != s32Ret) {
		printf("error: %s %d\n", __FUNCTION__, __LINE__);
 	}
	return s32Ret;
}


TS_S32 SAMPLE_ALG_VPSS_DrawBox(TS_U32 VpssGrp, TS_U32 VpssChn, ALG_DRAWBOX_S* pstDrawBox, TS_U32 u32BoxNum)
{
	//TS_U32 time0, time1;
	//time0  = TS_ALG_GET_TIME();
    VPSS_BOX_ATTR_S stBox;
	TS_S32 s32Ret;
	if (VpssGrp >= VPSS_MAX_GRP_NUM || VpssChn >= VPSS_MAX_CHN_NUM) {
		return -1;
	}

	TS_U32 num = u32BoxNum;
	if (num > TSALG_DRAWBOX_MAX_NUM) {
		num = TSALG_DRAWBOX_MAX_NUM;
	}
	for (int i = 0; i < num; ++i) {
		stBox.stBoxsInfo[i].u32Status = 1;
		stBox.stBoxsInfo[i].u32StartX = pstDrawBox[i].stPoint.s32X;
		stBox.stBoxsInfo[i].u32StartY = pstDrawBox[i].stPoint.s32Y;
		stBox.stBoxsInfo[i].u32Width = pstDrawBox[i].stSize.s32Width;
		stBox.stBoxsInfo[i].u32Height = pstDrawBox[i].stSize.s32Height;
		stBox.stBoxsInfo[i].u32Thick = pstDrawBox[i].u32Thick;
		stBox.stBoxsInfo[i].u32Rgb = pstDrawBox[i].u32Rgb;
	}

	//将其余box隐藏
	for (int i = num; i < TSALG_DRAWBOX_MAX_NUM; ++i) {
		stBox.stBoxsInfo[i].u32Status = 2;
	}
	s32Ret = TS_MPI_VPSS_SetChnBoxAttr(VpssGrp, VpssChn, &stBox);
	if (0 != s32Ret) {
		printf("error: %s %d, s32Ret= %x\n", __FUNCTION__, __LINE__, s32Ret);
 	}

	//printf("SAMPLE_ALG_VPSS_DrawBox time(ms): %d, u32BoxNum=%d\n", time1 - time0, u32BoxNum);
	return s32Ret;

}

////////////////// 打印流信息 - 开始 //////////////

TS_S32 DEMO_COMM_VENC_GetFilePostfix(PAYLOAD_TYPE_E enPayload, char* szFilePostfix)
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

static TS_S8 isNeedShowStreamInfo[VENC_MAX_CHN_NUM] = {0};
// TS_S32 g_smart_encode_type = SMART_ENCODE_TYPE_INVALID;

static TS_U64 DEMO_GetSysTimeUs(void)
{
	struct timeval tv;
	gettimeofday(&tv, NULL);
    return (TS_U64)tv.tv_sec * 1e6 + tv.tv_usec;
}

static TS_U64 DEMO_GetBootTimeUs(void)
{
#if defined(CLOCK_MONOTONIC)
	{
		struct timespec ts;
		clock_gettime(CLOCK_MONOTONIC_COARSE, &ts);
	    return (TS_U64)ts.tv_sec * 1e6 + ts.tv_nsec/1000;
	}
#endif
	return 0;
}

static TS_VOID DEMO_ShowStreamInfo(TS_S32 s32Chn, VENC_STREAM_S *pstVencStream){

    if(!pstVencStream || isNeedShowStreamInfo[s32Chn] <= 0)
        return;

    SAMPLE_PRT("stream: CHN[%d] PTS: %llu BOOTUP_TIME: %llu SYS_TIME: %llu\n",
            s32Chn,
            pstVencStream->pstPack[0].u64PTS,
            DEMO_GetBootTimeUs(),
            DEMO_GetSysTimeUs());

    isNeedShowStreamInfo[s32Chn]--;
}

TS_S32 TS_DEMO_VencPackageStream(VENC_STREAM_S *pstVencStream, TS_S32 type, TS_S32 session_idx, int d_wrFd)
{
#ifdef OPEN_RTSP_DEBUG_LOG
    printf("pstVencStream:%p, i: %d d_wrFd：%d\n", pstVencStream, i, d_wrFd);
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

	DEMO_ShowStreamInfo(session_idx, pstVencStream);
    sendToRtspVencFrame(buffer, size, type, session_idx, timestamp);

    return TS_SUCCESS;
}

void demo_update_refresh_interval(int *interval)
{
	static unsigned int count = 0;
	static time_t last = 0;
	static time_t now;
	float real_call_rate;

	if (0 == count % UPDATE_COUNT_INTERVAL) {
		now = time(NULL);
		real_call_rate = ((float)UPDATE_COUNT_INTERVAL) / ((float)(now - last));

		(*interval) = (int)(real_call_rate / REFRESH_TARGET_RATE);

		*interval = (*interval <= 0) ? 1 : (*interval);

//		printf("now=%ld, last=%ld, real_call_rate=%0.2f, interval=%d\n", now, last, rea                                                                                                                                                                                                                                                                                                                                         ll_rate,*interval);

		last = now;
	}
	count++;

	return;
}

static unsigned int forceIdrFlag;
static long long forceidrTime;
static TS_U32 framecount;

long long getCurSystemTime(void)
{
	struct timeval tv1;

	gettimeofday(&tv1, NULL);

	return (long long)(tv1.tv_sec * 1000) + (tv1.tv_usec / 1000);
}

TS_S32 DEMO_VENC_ForceIdr(TS_S32 vencchn)
{
	TS_S32 s32Ret;

	if (vencchn >= VENC_MAX_CHN_NUM) {
		SAMPLE_PRT("input count invaild\n");
		return -1;
	}

	forceidrTime = getCurSystemTime();
	s32Ret = TS_MPI_VENC_RequestIDR(vencchn, TS_TRUE);
	forceIdrFlag = ++framecount;
	if (1 == vencchn)
		forceIdrFlag = 0x80000000 | forceIdrFlag;

	SAMPLE_PRT("TS_MPI_VENC_RequestIDR chn[%d] start! forceIdrFlag=%d, forceidrTime: %lld\n", vencchn,
		forceIdrFlag, forceidrTime);
	return s32Ret;
}

TS_VOID DEMO_COMM_VENC_GetTestSavePath(TS_VOID)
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

void demo_show_running_fan(void)
{
	static int REFRESH_INTERVAL = 1;
	static int tick = 0;
	static int idx = 0;
	if (0 == tick % REFRESH_INTERVAL) {
		printf("\r Running <%c>", angle_loop[idx]);
		fflush(stdout);
		idx++;
		idx = (idx >= ARRAY_SIZE(angle_loop)) ? 0 : idx;
	}
	tick++;
	demo_update_refresh_interval(&REFRESH_INTERVAL);
	return;
}

/******************************************************************************
* funciton : save stream
******************************************************************************/
TS_S32 DEMO_COMM_VENC_SaveStream(FILE* pFd, VENC_STREAM_S* pstStream)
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
* funciton : get stream from each channels and save them
******************************************************************************/
TS_VOID* DEMO_COMM_VENC_GetVencStreamProcV2(TS_VOID* p)
{
    TS_S32 i;
    TS_S32 s32ChnTotal;
    VENC_CHN_ATTR_S stVencChnAttr;
    SAMPLE_VENC_GETSTREAM_PARA_S* pstPara;
    TS_S32 maxfd = 0;
    struct timeval TimeoutVal;
    fd_set read_fds;
    TS_U32 u32PictureCnt[VENC_MAX_CHN_NUM]={0};
    TS_S32 VencFd[VENC_MAX_CHN_NUM];
    TS_CHAR aszFileName[VENC_MAX_CHN_NUM][256];
    FILE* pFile[VENC_MAX_CHN_NUM];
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
    int streamGetCount[4] = {0,0,0,0};
#ifdef TARGET_SDK_MODE_FASTBOOT
    static TS_U32 first_frame = 0;
#endif

    prctl(PR_SET_NAME, "GetVencStream", 0,0,0);

    pstPara = (SAMPLE_VENC_GETSTREAM_PARA_S*)p;
	if (!pstPara)
		return NULL;
	consume_type = pstPara->consume_type;
    s32ChnTotal = pstPara->s32Cnt;

	DEMO_COMM_VENC_GetTestSavePath();
	SAMPLE_PRT("total chnl=%d, venc save path:[%s]\n", s32ChnTotal, g_venc_save_path);

    /******************************************
     step 1:  check & prepare save-file & venc-fd
    ******************************************/
    if (s32ChnTotal >= VENC_MAX_CHN_NUM)
    {
        SAMPLE_PRT("input count invaild\n");
        return NULL;
    }
    for (i = 0; i < s32ChnTotal; i++)
    {
        /* decide the stream file name, and open file to save stream */
        VencChn = pstPara->VeChn[i];
        s32Ret = TS_MPI_VENC_GetChnAttr(VencChn, &stVencChnAttr);
        if (s32Ret != TS_SUCCESS)
        {
            SAMPLE_PRT("TS_MPI_VENC_GetChnAttr chn[%d] failed with %#x!\n", \
                       VencChn, s32Ret);
            return NULL;
        }
        enPayLoadType[i] = stVencChnAttr.stVencAttr.enType;
		if(PT_H264 == stVencChnAttr.stVencAttr.enType){
			enRtspStreamType[i] = RTSP_STREAM_TYPE_H264;
			rtsp_session_num ++;
		}
		else if(PT_H265 == stVencChnAttr.stVencAttr.enType){
			enRtspStreamType[i] = RTSP_STREAM_TYPE_H265;
			rtsp_session_num ++;
		}

        s32Ret = DEMO_COMM_VENC_GetFilePostfix(enPayLoadType[i], szFilePostfix);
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
        if (VencFd[i] < 0)
        {
            SAMPLE_PRT("TS_MPI_VENC_GetFd failed with %#x!\n", VencFd[i]);
            return NULL;
        }

        if (maxfd <= VencFd[i])
        {
            maxfd = VencFd[i];
        }
    }
	if (consume_type == SAMPLE_VENC_RTSP || consume_type == SAMPLE_VENC_BOTH){
		if(rtsp_session_num > 0){
			gb_rtsp_server_start(rtsp_session_num, enRtspStreamType);
		}
	}

	pstPara->bThreadStart = TS_TRUE;

    /******************************************
     step 2:  Start to get streams of each channel.
    ******************************************/
    while (TS_TRUE == pstPara->bThreadStart)
    {
#ifdef IMPR_PRINT
		demo_show_running_fan();
#endif
        FD_ZERO(&read_fds);
        for (i = 0; i < s32ChnTotal; i++)
        {
            FD_SET(VencFd[i], &read_fds);
        }

        TimeoutVal.tv_sec  = 0;
        TimeoutVal.tv_usec = 4000 * 1000;//15fps, 66.7ms per frame

        s32Ret = TS_MPI_VENC_SELECT(maxfd + 1, &read_fds, NULL, NULL, &TimeoutVal);
        if (s32Ret < 0)
        {
            SAMPLE_PRT("select failed!\n");
            break;
        }
        else if (s32Ret == 0)
        {
            SAMPLE_PRT("get venc stream time out, try again\n");
            //check_fifoflow_and_reset();
            continue;
        }
        else
        {

            if (s32ChnTotal > 2)
            {
                if (abs(streamGetCount[0] - streamGetCount[2]) > 100)
                {
                    for (int j = 0; j < 4; j++)
                    {
                        streamGetCount[j] = 0;
                    }
                }
                if (streamGetCount[0] > 1000 || streamGetCount[2] > 1000)
                {
                    for (int j = 0; j < 4; j++)
                    {
                        streamGetCount[j] = 0;
                    }
                }
            }
            for (i = 0; i < s32ChnTotal; i++)
            {
                if (FD_ISSET(VencFd[i], &read_fds))
                {
                    /*******************************************************
                     step 2.1 : query how many packs in one-frame stream.
                    *******************************************************/
                    memset(&stStream, 0, sizeof(stStream));

                    s32Ret = TS_MPI_VENC_QueryStatus(i, &stStat);
                    if (TS_SUCCESS != s32Ret)
                    {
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
                    if(0 == stStat.u32CurPacks)
                    {
                          SAMPLE_PRT("NOTE: Current  frame is NULL!\n");
                          continue;
                    }
                    /*******************************************************
                     step 2.3 : malloc corresponding number of pack nodes.
                    *******************************************************/
                    stStream.pstPack = (VENC_PACK_S*)malloc(sizeof(VENC_PACK_S) * stStat.u32CurPacks);
                    if (NULL == stStream.pstPack)
                    {
                        SAMPLE_PRT("malloc stream pack failed!\n");
                        break;
                    }

                    /*******************************************************
                     step 2.4 : call mpi to get one-frame stream
                    *******************************************************/
                    stStream.u32PackCount = stStat.u32CurPacks;
                    s32Ret = TS_MPI_VENC_GetStream(i, &stStream, TS_TRUE);
                    if (TS_SUCCESS != s32Ret)
                    {
                        free(stStream.pstPack);
                        stStream.pstPack = NULL;
                        SAMPLE_PRT("TS_MPI_VENC_GetStream failed with chn %d ret %#x!\n", \
                                   i, s32Ret);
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


                    /*******************************************************
                     step 2.5 : save frame to file
                    *******************************************************/
                    if (PT_JPEG == enPayLoadType[i] || PT_MJPEG == enPayLoadType[i])
                    {
						if (consume_type == SAMPLE_VENC_FILE || consume_type == SAMPLE_VENC_BOTH) {
							snprintf(aszFileName[i], 256, "%s/stream_chn%d_%d%s", g_venc_save_path, i, u32PictureCnt[i],szFilePostfix);

	                        pFile[i] = fopen(aszFileName[i], "wb");
	                        if (!pFile[i])
	                        {
	                            SAMPLE_PRT("open file err!\n");
	                            return NULL;
	                        }
                            SAMPLE_PRT("open file %s success!\n", aszFileName[i]);
						}
                    }

					if (consume_type == SAMPLE_VENC_FILE || consume_type == SAMPLE_VENC_BOTH) {
						s32Ret = DEMO_COMM_VENC_SaveStream(pFile[i], &stStream);
					}

                    streamGetCount[i]++;
                    gs_stPara.u32GetStreamCnt[i]++;

					if (consume_type == SAMPLE_VENC_RTSP || consume_type == SAMPLE_VENC_BOTH) {
						ts_s32 frame_type = -1;

						if(RTSP_STREAM_TYPE_H264 == enRtspStreamType[i]){
							if(stStream.pstPack[0].DataType.enH264EType == H264E_NALU_IDRSLICE
								|| stStream.pstPack[0].DataType.enH264EType == H264E_NALU_ISLICE){
								frame_type = 1;
							}
							else{
								frame_type = 2;
							}
						}
						else if(RTSP_STREAM_TYPE_H265 == enRtspStreamType[i]){
							if(stStream.pstPack[0].DataType.enH265EType == H265E_NALU_IDRSLICE
								|| stStream.pstPack[0].DataType.enH265EType == H265E_NALU_ISLICE){
								frame_type = 1;
							}
							else{
								frame_type = 2;
							}
						}
						TS_DEMO_VencPackageStream(&stStream, frame_type, i, d_wrFd);
                        if((access("/tmp/record", F_OK) == 0)){
                            if(frame_type ==2){
                                frame_type = 0;
                            }	
                            /* 存 0 2 4 主码流, 或者 1 3 4 辅码流, buffer都映射到 0 1 2
                            streamid = 0 -> 0
                            streamid = 1 -> 0
                            streamid = 2 -> 1
                            streamid = 3 -> 1
                            streamid = 4 -> 2
                            streamid = 5 -> 2
                            */
                           int session_idx = i;
                            if(session_idx % 2 == 0){
                                session_idx = session_idx >> 1;
                                unsigned char *buffer;
                                unsigned int size;
                                buffer = stStream.pstPack[0].pu8Addr + stStream.pstPack[0].u32Offset;
                                size = stStream.pstPack[0].u32Len - stStream.pstPack[0].u32Offset;
                                record_push_video_data(session_idx, buffer, size, frame_type);
                            }    
                        }
					}

                    if (TS_SUCCESS != s32Ret)
                    {
                        free(stStream.pstPack);
                        stStream.pstPack = NULL;
                        SAMPLE_PRT("save stream failed!\n");
                        break;
                    }
                    /*******************************************************
                     step 2.6 : release stream
                     *******************************************************/
                    s32Ret = TS_MPI_VENC_ReleaseStream(i, &stStream);
                    if (TS_SUCCESS != s32Ret)
                    {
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
					if(u32PictureCnt[i] % 100 == 0){
						SAMPLE_PRT("venc stream[%d] recv %d frames\n", i, u32PictureCnt[i]);
					}
                    if(PT_JPEG == enPayLoadType[i] || PT_MJPEG == enPayLoadType[i])
                    {
						if (consume_type == SAMPLE_VENC_FILE || consume_type == SAMPLE_VENC_BOTH) {
                        	fclose(pFile[i]);
						}
                    }
                }
            }
        }
    }
    /*******************************************************
    * step 3 : close save-file
    *******************************************************/
    for (i = 0; i < s32ChnTotal; i++)
    {
        if(PT_JPEG != enPayLoadType[i] && PT_MJPEG != enPayLoadType[i])
        {
			if (consume_type == SAMPLE_VENC_FILE || consume_type == SAMPLE_VENC_BOTH) {
				if(pFile[i] != NULL) {
					 fclose(pFile[i]);
                     pFile[i] = NULL;
				}
			}
        }
    }
	if (consume_type == SAMPLE_VENC_RTSP || consume_type == SAMPLE_VENC_BOTH) {
//		ProconVideoClose(d_wrFd);
		d_wrFd = 0;
        SAMPLE_PRT("ProconVideoClose start11!\n");
		gb_rtsp_server_stop();
		SAMPLE_PRT("ProconVideoClose close!\n");
	}
    return NULL;
}

/******************************************************************************
* funciton : start get venc stream process thread
******************************************************************************/
TS_S32 DEMO_COMM_VENC_StartGetStreamV2(VENC_CHN VeChn[],TS_S32 s32Cnt, SAMPLE_VENC_CONSUME_TYPE type)
{
    TS_U32 i;

    gs_stPara.bThreadStart = TS_TRUE;
    gs_stPara.s32Cnt = s32Cnt;
    for(i=0; i<s32Cnt; i++)
    {
        gs_stPara.VeChn[i] = VeChn[i];
    }
	gs_stPara.consume_type = type;
    return pthread_create(&gs_VencPid, 0, DEMO_COMM_VENC_GetVencStreamProcV2, (TS_VOID*)&gs_stPara);
}


