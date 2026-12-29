

/*
 * Copyright (c) Beijing Tsing Micro Co.,Ltd. All rights reserved.
 * Description: the definitions of common functions
 * Author: Tsing Micro solution-application group
 * Create: 2024/01/22
 */

#ifndef __AUDIO_COMMON_UTILS_H__
#define __AUDIO_COMMON_UTILS_H__

#ifdef __cplusplus
extern "C" {
#endif 

#include <stdio.h>
#include "ts_type.h"

TS_S32 SAMPLE_AUDIO_AIAO(void);
TS_U32 SAMPLE_AUDIO_AI2AO_DEINIT();
TS_U32 SAMPLE_AUDIO_AiVqeAencProcessAdecAo(void);
TS_U32 SAMPLE_AUDIO_AiAenc2AdecAo_DEINIT();
#ifdef __cplusplus
}
#endif /* End of #ifdef __cplusplus */

#endif /* __VIDEO_ALG_PTS_V1_0_H__ */
