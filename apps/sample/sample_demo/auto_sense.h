

/*
 * Copyright (c) Beijing Tsing Micro Co.,Ltd. All rights reserved.
 * Description: the definitions of common functions
 * Author: Tsing Micro solution-application group
 * Create: 2024/01/22
 */

#ifndef __AUTO_SENSE_H__
#define __AUTO_SENSE_H__

#ifdef __cplusplus
extern "C" {
#endif 

#include <stdio.h>
#include "ts_type.h"
#include "ts_comm_3a.h"

TS_S32 ircut_creat_open();
TS_S32 ircut_today();
TS_S32 ircut_tonight();
TS_S32 SAMPLE_COMM_ISP_Start_DN();

#ifdef __cplusplus
}
#endif /* End of #ifdef __cplusplus */

#endif /* __VIDEO_ALG_PTS_V1_0_H__ */
