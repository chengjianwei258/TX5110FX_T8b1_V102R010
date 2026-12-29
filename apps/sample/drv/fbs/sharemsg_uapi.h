/***************************************************************************
 *                      COPYRIGHT NOTICE
 *               Copyright 2022 Tsingmicro, Inc.
 *                     All rights reserved.
 ***************************************************************************/

#ifndef __TS_SHAREMSG_UAPI_H__
#define __TS_SHAREMSG_UAPI_H__

#include <linux/ioctl.h>
#include "ts_alg.h"

/* command for ioctl() */
#define SHAREMSG_IOC_MAGIC 's'

#define SHAREMSG_IOC_GET_STATUS		    _IOR(SHAREMSG_IOC_MAGIC, 0, struct sharemsg_status)
#define SHAREMSG_IOC_FREE_MEM		    _IO(SHAREMSG_IOC_MAGIC, 1)
#define SHAREMSG_IOC_FREE_ISP_MEM		_IO(SHAREMSG_IOC_MAGIC, 2)

#define VPE_MAIN_YUV_COMBINE
#ifdef VPE_MAIN_YUV_COMBINE
#define MAX_MAIN_INST_NUM 		(1)
#else
#define MAX_MAIN_INST_NUM 		(2)
#endif
#define MAX_SUB_INST_NUM 		(2)

#define SNAP_BS_MAX_CHN			(1)
#define SNAP_JPEG_NUM			(1)

#define SAVE_ISP_REG_OFF				(0x1D00000)
#define SAVE_ISP_REG_SIZE				(0x100000)

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef unsigned long long u64;

// typedef struct {
// 	uint32_t fbs_base;
// 	uint32_t fbs_len;
// 	uint32_t fbs_eof;
// } venc_status_t;

// typedef struct {
// 	uint32_t det;
// } alg_status_t;

// struct sharemsg_status {
// 	venc_status_t venc_status[MAX_MAIN_INST_NUM];
// 	alg_status_t alg_status[MAX_SUB_INST_NUM];
// };

#define BS_MAGIC				0x42535452   // BSTR
#define BS_TYPE_H265			0

typedef struct {
	u32 chn;
	u32 width;
	u32 height;

	u32 rne_run_cnt;
	u32 rne_ok_cnt;
	u32 rne_fail_cnt;
	u32 rne_err_code;
	u32 reserved;

	u32 curr_perdestrain_det;
	u32 curr_car_det;
	u32 curr_pet_det;
	u32 curr_pkg_det;

	u64 perdestrain_det_cnt;
	u64 car_det_cnt;
	u64 pet_det_cnt;
	u64 pkg_det_cnt;

	ALG_PCPP_DET_RESULT_S curr_alg_res;
} rne_alg_para_t;

typedef struct {
	u16 year;
	u8 month;
	u8 day;
	u8 reserved;
	u8 hour;
	u8 minute;
	u8 seconds;
} time_stamp_t;

typedef struct {
	u32 magic;
	u32 bs_type;
	u32 frm_id;
	u32 bs_len;
	time_stamp_t tm;
} bs_hdr_t;

typedef struct {
	u32 chn;
	u32 width;
	u32 height;
	u32 enc_run_cnt;
	u32 enc_ok_cnt;
	u32 enc_fail_cnt;
	u32 enc_err_code;

	void *fbs_base;
	u32 fbs_len;
	u32 fbs_max_size;
	u32 fbs_eof;
	u32 fbs_rewind;
	void *rd_ptr1;
	u32 rd_len1;
	void *rd_ptr2;
	u32 rd_len2;
} venc_para_t;

typedef struct {
	u32 chn;
	u32 width;
	u32 height;
	u32 enc_run_cnt;
	u32 enc_ok_cnt;
	u32 enc_fail_cnt;
	u32 enc_err_code;

	void *fbs_base;
	u32 fbs_len;
	u32 fbs_max_size;
} snap_bs_para_t;

typedef struct {
	u32 chn;
	u32 width;
	u32 height;
	u32 enc_run_cnt;
	u32 enc_ok_cnt;
	u32 enc_fail_cnt;
	u32 enc_err_code;

	void *pic_base;
	u32 pic_len;
	u32 pic_max_size;
} snap_jpeg_para_t;

typedef struct {
	u32 magic;
	u32 crc;
	rne_alg_para_t alg_paras[MAX_SUB_INST_NUM];
	venc_para_t venc_paras[MAX_MAIN_INST_NUM];
	snap_bs_para_t snap_bs_paras[SNAP_BS_MAX_CHN];
	snap_jpeg_para_t snap_jpeg_paras[SNAP_JPEG_NUM];
} bare_paras_t;

struct sharemsg_status {
	uint32_t mem_len;
	uint32_t phy_addr;
};

#endif
