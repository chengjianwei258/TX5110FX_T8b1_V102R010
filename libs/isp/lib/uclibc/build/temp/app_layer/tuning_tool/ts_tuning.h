#ifndef __TS_TUNING_H__
#define __TS_TUNING_H__

#include "device.h"

typedef struct __niss niss_t;

typedef isp_ret_t (*niss_initialize_func)(niss_t*      thiz);
typedef isp_ret_t (*niss_deinitialize_func)(niss_t* thiz);
typedef isp_ret_t (*niss_configure_func)(niss_t*      thiz, void* params);
typedef isp_ret_t (*niss_read_func)(niss_t* thiz, void* pReadBuf, u32* len);
typedef isp_ret_t (*niss_write_func)(niss_t* thiz, void* pWriteBuf, u32 len);
typedef isp_ret_t (*niss_execute_func)(niss_t* thiz, void* arg);


typedef enum __niss_type
{
    NISS_PLATFORM = 0,
    NISS_UART,
    NISS_ETHERNET,
    NISS_USB,
    NISS_HDMI,
    NISS_ETH_USB,
    NISS_TCPIP,
} niss_type_t;

struct __niss
{
    niss_type_t                     type;

    niss_initialize_func            Initialize;
    niss_deinitialize_func          Deinitialize;

    niss_configure_func             Configure;

    BOOL                            IsBigData;
    niss_read_func                  Read;
    niss_write_func                 Write;
    niss_execute_func               Execute;
};

void ts_tuning_init(device_t* thiz);
void ts_tuning_process(device_t* thiz);
void ts_tuning_deinit(device_t* thiz);
void ts_tuning_execute(device_t* thiz);
void ts_tuning_notifyMsg(notify_t* pNotifyMsg);
void ts_tuning_metadata_transfer_event(device_t* thiz, metadata_t* pDstMetadata);

#define ACK_BUF_MAX_LEN (128+6528)
#define TEVT_BUFFER_SIZE (1024)
#define TEVT_LUT_LSC_SIZE (1024)
#define TEVT_LUT_AES_SIZE (225)
#define TEVT_LUT_GGC_SIZE (129)
#define TEVT_LUT_CCM_SIZE (9)
#define TEVT_LUT_NP_SIZE (128)

#define VIN_PIPE_PATH_NUM 2
#define VIN_PIPE_NUM 4
#define VIN_FILE_NAME_SIZE_MAX 32
typedef struct {
    coordinate_t start;
    coordinate_t end;
} vin_rect_t;
typedef struct {
    u32 chnl_sel;
    u32 acp_en;
    u32 mode;
    u32 loop_num;
    vin_rect_t rect[VIN_PIPE_PATH_NUM];
    char name[VIN_PIPE_NUM][VIN_FILE_NAME_SIZE_MAX];
    char sname[VIN_PIPE_NUM][VIN_FILE_NAME_SIZE_MAX];
} isp_dump_raw_t;

typedef struct __tevt_data_buffer {
  u32 buf[TEVT_BUFFER_SIZE];
} tevt_buffer_t;
typedef struct __evt_lsc_lut {
  u32 mesh[TEVT_LUT_LSC_SIZE];
} evt_lsc_lut_t;

typedef struct __evt_ggc_lut {
  u32 tone_curve[TEVT_LUT_GGC_SIZE];
  u32 gcc_or_gce;/*0 gcc, 1 gce*/
} evt_ggc_lut_t;

typedef struct __evt_ccm_lut {
  u32 matrix[TEVT_LUT_CCM_SIZE];
} evt_ccm_lut_t;

typedef struct __evt_ae_stat_lut {
  u32 weight[TEVT_LUT_AES_SIZE];
} evt_ae_stat_lut_t;

typedef struct __evt_np_lut {
  u32 curve[TEVT_LUT_NP_SIZE];
} evt_np_lut_t;

typedef union __evt_data_buffer {
  evt_lsc_lut_t lsc;
  evt_ggc_lut_t ggc;
  evt_ccm_lut_t ccm;
  evt_np_lut_t np;
  evt_ae_stat_lut_t ae_stat;
  isp_dump_raw_t tdumpraw;
  tevt_buffer_t tbuf;
} param_evt_buffer_t;

#endif
