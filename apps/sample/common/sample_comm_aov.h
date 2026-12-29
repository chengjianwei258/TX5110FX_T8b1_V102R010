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

#if 0
#define MAX_PCPP_DET_NUM     25		// max obj detect number

typedef struct tsALG_PCPP_DET_BOX_S {
    // the range of x and y is 0.0f~1.0f
    float f32Xmin;
    float f32Ymin;
    float f32Xmax;
    float f32Ymax;
    float f32Score;
    float f32Reserve;
} ALG_PCPP_DET_BOX_S;

typedef struct tsALG_PCPP_DET_RESULT_S {
	uint32_t u32ObjNum;
	ALG_PCPP_DET_BOX_S stBox[MAX_PCPP_DET_NUM];
	uint8_t u8ObjNo[MAX_PCPP_DET_NUM];
} ALG_PCPP_DET_RESULT_S;
#endif

TS_S32 SAMPLE_COMM_AOV_SET_VinRecvNum(int num);
TS_S32 SAMPLE_COMM_AOV_StartStream();
TS_S32 SAMPLE_COMM_AOV_VENC_StartGetStreamV2(VENC_CHN VeChn[], TS_S32 s32Cnt,
        SAMPLE_VENC_CONSUME_TYPE type);
TS_S32 SAMPLE_COMM_AOV_VENC_StopGetStream(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* End of #ifndef __SAMPLE_COMM__AUDIO_H__ */
