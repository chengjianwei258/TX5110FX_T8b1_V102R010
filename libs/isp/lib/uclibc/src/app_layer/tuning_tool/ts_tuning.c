#include <unistd.h>
#include <dlfcn.h>
#include <stdlib.h>
#include <getopt.h>
#include <stdint.h>
#include <stddef.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

#include "ts_tuning.h"

extern int
getsubopt (char **optionp, char *const *tokens, char **valuep);

#define _VI_MAX_DEV_NUM MAX_CAMERA

#ifndef TX5336
#define ACK_AWB_STAT_LUT    (10086)
#define ACK_AE_HIST_LUT     (10087)
#endif

#ifdef TX5336
#define ISP_AAC_BLOCK_X                  32
#define ISP_AAC_BLOCK_Y                  32
#else
#define ISP_AAC_BLOCK_X                  15
#define ISP_AAC_BLOCK_Y                  15
#endif
#define ISP_AAC_BLOCK_NUM                (ISP_AAC_BLOCK_X * ISP_AAC_BLOCK_Y)

#define ISP_AF_BLOCK_NUM_MAX_X           9
#define ISP_AF_BLOCK_NUM_MAX_Y           9
#define ISP_AF_BLOCK_NUM_MAX             (ISP_AF_BLOCK_NUM_MAX_X * ISP_AF_BLOCK_NUM_MAX_Y)

#define ISP_AE_STATS_BIN    (1024)
#define ACK_AWB_BUF_MAX_LEN (3128)

typedef struct
{
    uint32_t ae0Hist[ISP_AE_STATS_BIN];
    uint32_t ae1Hist[ISP_AE_STATS_BIN];
    uint32_t ae2Hist[ISP_AE_STATS_BIN];
    uint32_t ae3Hist[ISP_AE_STATS_BIN];
    uint32_t ae4Hist[ISP_AE_STATS_BIN >> 2];
    uint32_t usAWBZonePixelsCounted[ISP_AAC_BLOCK_NUM];
    uint32_t ullAWBZoneRGRatioSum[ISP_AAC_BLOCK_NUM];
    uint32_t ullAWBZoneBGRatioSum[ISP_AAC_BLOCK_NUM];
    uint32_t ullAFSharpness[ISP_AF_BLOCK_NUM_MAX];
#ifdef TX5336
    uint32_t aeHistR[ISP_AE_STATS_BIN];
    uint32_t aeHistG[ISP_AE_STATS_BIN];
    uint32_t aeHistB[ISP_AE_STATS_BIN];
    isp_complex_t adbStats[ISP_ADB_BAND_NUM];
#endif
}ts_tuning_aaa_stats_t;

typedef struct _isp_tuning_private_t
{
	niss_t* pNissUart;
	niss_t* pNissTcpip;
	void *lib;
	int g_isp_tuning_running;
	app_config_t global_tuning_config_evt[MAX_CAMERA];
	device_t*	pTuningDev[_VI_MAX_DEV_NUM];
	app_config_t*	ppTuningConfig[_VI_MAX_DEV_NUM]; /**指向globalAppConfig**/
	ts_tuning_aaa_stats_t isp_3a_statistics[_VI_MAX_DEV_NUM]; /**3a数据**/
}isp_tuning_private_t;

static isp_tuning_private_t g_isp_tuning_private;
typedef niss_t* (*Niss_Get_Instance1)(niss_type_t);

#define ACK_ISP_LUT_BUF_MAX_LEN (6400)
static void fillAckIspLutBuf(char *ackGammaBuf, app_config_event_t *pEvt, int LutMaxNum,\
								uint64_t (*dataSelector)(int, int)) {
	int len = snprintf(ackGammaBuf, ACK_ISP_LUT_BUF_MAX_LEN, "camId = %u, type = %u, id = %u, dirt = %u, data = %u, buffer = ",
					   pEvt->camId, pEvt->type, pEvt->evtId, pEvt->direction, pEvt->data);
	for (int i = 0; i < LutMaxNum && len < ACK_ISP_LUT_BUF_MAX_LEN; i++) {
		len += snprintf(ackGammaBuf + len, ACK_ISP_LUT_BUF_MAX_LEN - len, "%llu/", dataSelector(pEvt->camId, i));
	}
	g_isp_tuning_private.pNissTcpip->Write(g_isp_tuning_private.pNissTcpip, ackGammaBuf, len + 1);
	printf("%s[%d] ACK AWB LEN %d\n",__func__, __LINE__, len);
}

static void fillAckAWBStatBuf(char8 *ackGammaBuf, app_config_event_t *pEvt, uint64_t (*dataSelector)(int, int)) {
	int len = snprintf(ackGammaBuf, ACK_AWB_BUF_MAX_LEN, "camId = %u, type = %u, id = %u, dirt = %u, data = %u, buffer = ",
					   pEvt->camId, pEvt->type, pEvt->evtId, pEvt->direction, pEvt->data);
	for (int i = 0; i < ISP_AAC_BLOCK_NUM && len < ACK_AWB_BUF_MAX_LEN; i++) {
		len += snprintf(ackGammaBuf + len, ACK_AWB_BUF_MAX_LEN - len, "%llu/", dataSelector(pEvt->camId, i));
	}
	g_isp_tuning_private.pNissTcpip->Write(g_isp_tuning_private.pNissTcpip, ackGammaBuf, len + 1);
	printf("%s[%d] ACK AWB LEN %d\n",__func__, __LINE__, len);
}

static uint64_t selectAWBZonePixelsCounted(int camId, int i) {
	return (uint64_t)g_isp_tuning_private.isp_3a_statistics[camId].usAWBZonePixelsCounted[i];
}

static uint64_t selectAWBZoneRGRatioSum(int camId, int i) {
	return g_isp_tuning_private.isp_3a_statistics[camId].ullAWBZoneRGRatioSum[i];
}

static uint64_t selectAWBZoneBGRatioSum(int camId, int i) {
	return g_isp_tuning_private.isp_3a_statistics[camId].ullAWBZoneBGRatioSum[i];
}

static uint64_t selectAEHist_0(int camId, int i) {
	return (uint64_t)g_isp_tuning_private.isp_3a_statistics[camId].ae0Hist[i];
}
static uint64_t selectAEHist_1(int camId, int i) {
	return (uint64_t)g_isp_tuning_private.isp_3a_statistics[camId].ae1Hist[i];
}
static uint64_t selectAEHist_2(int camId, int i) {
	return (uint64_t)g_isp_tuning_private.isp_3a_statistics[camId].ae2Hist[i];
}
static uint64_t selectAEHist_3(int camId, int i) {
	return (uint64_t)g_isp_tuning_private.isp_3a_statistics[camId].ae3Hist[i];
}

/// define event param token list
static char8 *const g_paramEvtToken[] = {
	[PARAM_EVT_CAMID] = (char8 *const) "camid",
	[PARAM_EVT_TYPE] = (char8 *const) "type",
	[PARAM_EVT_ID] = (char8 *const) "id",
	[PARAM_EVT_DIRECTION] = (char8 *const) "dirt",
	[PARAM_EVT_DATA] = (char8 *const) "data",
	[PARAM_EVT_BUFFER] = (char8 *const) "buffer",
	[PARAM_EVT_MAX] = NULL,
};

/// define dump param token list
static char8 *const g_paramDumpToken[] = {
	[PARAM_DUMP_CAMID] = (char8 *const) "camid",
	[PARAM_DUMP_ANALYSIS] = (char8 *const) "analysis",
	[PARAM_DUMP_NUM] = (char8 *const) "num",
	[PARAM_DUMP_PERIOD] = (char8 *const) "period",
	[PARAM_DUMP_MAX] = NULL,
};

static void APP_Layer_Loop_Get_Input_Cmd_Niss(void * argv)
{

	device_t *device = (device_t *)argv;

	static char8 cmdLine[APP_CONFIG_CMDLINE_MAX_LEN] = { 0 };
	u32 readLen = 0;
	cmd_t *pCmd = NULL;

	memset(cmdLine, 0, sizeof(cmdLine));

	if (readLen == 0 &&
		g_isp_tuning_private.pNissTcpip &&
		g_isp_tuning_private.pNissTcpip->Read) {

		g_isp_tuning_private.pNissTcpip->Read(g_isp_tuning_private.pNissTcpip, cmdLine, &readLen);
		if (readLen != 0) {
			printf("Applayer accept NISS tcpip string(%d) : %s\n", readLen, cmdLine);
		}
	}

	if (readLen == 0 &&
		g_isp_tuning_private.pNissUart &&
		g_isp_tuning_private.pNissUart->Read) {
		g_isp_tuning_private.pNissUart->Read(g_isp_tuning_private.pNissUart, cmdLine, &readLen);
		if (readLen != 0) {
			//printf("Applayer accept NISS uart string(%d): %s\n", readLen, cmdLine);
		}
	}

	pCmd = App_Config_Parse_Cmdline(cmdLine, readLen);

	if (pCmd && (pCmd->cmdId == CMD_EVT || pCmd->cmdId == CMD_DUMP)) {
		printf("Got valid cmdline(%u): %s\n", readLen, cmdLine);
		Thread_OS_Msg_Enqueue(device->pInputThread, (void *)pCmd, 0);
	}else{
		//printf("invalid cmdline\n");
	}

}

/// Update APP internal metadata
static int ts_tuning_update_metadata(app_config_t *thiz)
{
	int res = ISP_RET_SUCCESS;

	if (ISP_RET_SUCCESS == res) {
		if (thiz->event.status == META_EVT_STATUS_PROCESSING)
			res = Metadata_Push_Event(thiz->pMetadata, &thiz->event);
	}

	return res;
}

/// Parse camer ID
static u32 App_Config_Parse_Camid(cmd_t *pCmd)
{
	isp_ret_t res = ISP_RET_SUCCESS;
	u32 camId = _VI_MAX_DEV_NUM;
	char8 *sParam = NULL;
	char8 *pParam = NULL;
	s32 paramId = -1;
	char8 *sValue = NULL;

	if (NULL == pCmd->sParam) {
		res = ISP_RET_INVALID;
		printf("Error! res = %d", res);
	}

	if (ISP_RET_SUCCESS == res) {
		size_t strSize = strlen(pCmd->sParam) + 1;

		sParam = MEM_OS_MALLOC(strSize);

		if (NULL == sParam) {
			res = ISP_RET_NOMEM;
			printf("Error! res = %d", res);
		} else {
			memcpy(sParam, pCmd->sParam, strSize);
			pParam = sParam;
		}
	}

	if (ISP_RET_SUCCESS == res) {
		/// define camid token
		static char8 *const g_paramCamIdToken[2] = {
			[0] = (char8 *const) "camid",
			[1] = NULL,
		};

		paramId = getsubopt(&pParam, g_paramCamIdToken, &sValue);
		if (paramId == 0) {
			camId = atoi(sValue);

			if (camId >= _VI_MAX_DEV_NUM) {
				res = ISP_RET_INVALID;
				printf("invalid camid = %u", camId);
			}
		} else {
			res = ISP_RET_INVALID;
			printf("Please set camid first");
		}
	}

	if (sParam)
		MEM_OS_FREE(&sParam);

	return camId;
}

static isp_ret_t App_Config_Parse_Cmd_Evt(cmd_t *pCmd, app_config_t **ppConfig)
{
	isp_ret_t res = ISP_RET_SUCCESS;
	s32 paramId = -1;
	u32 camId;
	char8 *pParam = pCmd->sParam;
	char8 *sValue = NULL;
	app_config_t *pConfig = NULL;
	app_config_event_t *pEvt = NULL;

	if (CMD_EVT != pCmd->cmdId) {
		res = ISP_RET_INVALID;
		printf("Error! res = %d", res);
	}

	if (ISP_RET_SUCCESS == res) {
		camId = App_Config_Parse_Camid(pCmd);

		if (camId >= _VI_MAX_DEV_NUM) {
			res = ISP_RET_INVALID;
			printf("Error! res = %d", res);
		} else {
			pConfig = &g_isp_tuning_private.global_tuning_config_evt[camId];

			if (APP_CFG_STATUS_UNINITIALIZED == pConfig->status || pConfig->camId != camId) {
				res = ISP_RET_UNINITIALIZED;
				printf("Error! res = %d", res);
				pConfig = NULL;
			}

			if (ISP_RET_SUCCESS == res) {
				pEvt = &g_isp_tuning_private.global_tuning_config_evt[camId].event;
				memset(pEvt, 0, sizeof(app_config_event_t));

				pEvt->status = META_EVT_STATUS_INVALID;
				pEvt->camId = camId;
				pEvt->buffer = NULL;
			}
		}
	}

	if (ISP_RET_SUCCESS == res) {
		while ('\0' != *pParam) {
			paramId = getsubopt(&pParam, g_paramEvtToken, &sValue);

			switch (paramId) {
			case PARAM_EVT_CAMID: {
				break;
			}
			case PARAM_EVT_TYPE: {
				u32 value = atoi(sValue);

				pEvt->type = value;

				break;
			}
			case PARAM_EVT_ID: {
#ifdef TX5336
				char* str = sValue;
				pEvt->evtId = strtol(str, &str, 0);
#else
				u32 value = atoi(sValue);
				pEvt->evtId = value;
#endif
				break;
			}
			case PARAM_EVT_DIRECTION: {
				u32 value = atoi(sValue);

				pEvt->direction = (u8)value;

				break;
			}
			case PARAM_EVT_DATA: {
				char8 *sValueEnd = NULL;

				s32 idata = strtol(sValue, &sValueEnd, 0);
				if ((sValueEnd - sValue) && ('\0' == *sValueEnd)) {
				  pEvt->data = idata;
				  break;
				}

				f32 fdata = strtod(sValue, &sValueEnd);
				if ((sValueEnd - sValue) && ('\0' == *sValueEnd)) {
				  memcpy(&pEvt->data, &fdata, sizeof(s32));
				  break;
				}

				break;
			}
			case PARAM_EVT_BUFFER: {
				pEvt->buffer = NULL;
				if (pEvt->type==2) {
					switch (pEvt->evtId) {
						case ISP_API_AE_STATS_WEIGHT_LUT:
							if (pEvt->type == 2) {
								static evt_ae_stat_lut_t evt_buffer;
								if (META_EVT_DIRT_WRITE == pEvt->direction) {
									memset(&evt_buffer, 0 , sizeof(evt_ae_stat_lut_t));
									char *p = strtok(sValue, "/");
									int i = 0;
									while (p!=NULL && i < TEVT_LUT_AES_SIZE && strncmp(p, "OK", 2)!=0 && strncmp(p, "ok", 2)!=0) {
										evt_buffer.weight[i++] = atol(p);
										p = strtok(NULL, "/");
									}
									pEvt->buffer = &evt_buffer;
								} else if (META_EVT_DIRT_READ == pEvt->direction) {
									pEvt->buffer = &evt_buffer;
								}
							}
							break;
						case ISP_API_TONE_CURVE_LUT:
							if (pEvt->type == 2) {
								static evt_ggc_lut_t evt_buffer;
								if (META_EVT_DIRT_WRITE == pEvt->direction) {
									memset(&evt_buffer, 0 , sizeof(evt_ggc_lut_t));
									char *p = strtok(sValue, "/");
									int i = 0;
									while(p!=NULL && i < TEVT_LUT_GGC_SIZE && strncmp(p, "OK", 2)!=0 && strncmp(p, "ok", 2)!=0)
									{
										evt_buffer.tone_curve[i++] = atol(p);
										p = strtok(NULL, "/");
									}
									pEvt->buffer = &evt_buffer;
								}
								else if (META_EVT_DIRT_READ == pEvt->direction) {
									pEvt->buffer = &evt_buffer;
								}
							}
							break;
//#ifndef TX5336
#if 1
						case ACK_AWB_STAT_LUT: {//AWB
							if (pEvt->type == 2) {
								char8 *ackAWBBuf = (char8 *)malloc(ACK_AWB_BUF_MAX_LEN * sizeof(char8));
								if (ackAWBBuf == NULL) {
									printf("Memory allocation for ackAWBBuf failed\n");
									break;
								}
								g_isp_tuning_private.pNissTcpip->IsBigData = TRUE;

								pEvt->data = 1;
								fillAckAWBStatBuf(ackAWBBuf, pEvt, selectAWBZonePixelsCounted);
								usleep(50000);
								pEvt->data = 2;
								fillAckAWBStatBuf(ackAWBBuf, pEvt, selectAWBZoneRGRatioSum);
								usleep(50000);
								pEvt->data = 3;
								fillAckAWBStatBuf(ackAWBBuf, pEvt, selectAWBZoneBGRatioSum);
								usleep(50000);

								printf("%s[%d] \n",__func__, __LINE__);
								g_isp_tuning_private.pNissTcpip->IsBigData = FALSE;
								free(ackAWBBuf);
							}
							break;
						}
						case ACK_AE_HIST_LUT: {
							if (pEvt->type == 2) {
								char8 *ackAEHistBuf = (char8 *)malloc(ACK_ISP_LUT_BUF_MAX_LEN * sizeof(char8));
								if (ackAEHistBuf == NULL) {
									printf("Memory allocation for ackAWBBuf failed\n");
									break;
								}
								g_isp_tuning_private.pNissTcpip->IsBigData = TRUE;

								pEvt->data = 0;
								fillAckIspLutBuf(ackAEHistBuf, pEvt, ISP_AE_STATS_BIN, selectAEHist_0);
								usleep(50000);
								pEvt->data = 1;
								fillAckIspLutBuf(ackAEHistBuf, pEvt, ISP_AE_STATS_BIN, selectAEHist_1);
								usleep(50000);
								pEvt->data = 2;
								fillAckIspLutBuf(ackAEHistBuf, pEvt, ISP_AE_STATS_BIN, selectAEHist_2);
								usleep(50000);
								pEvt->data = 3;
								fillAckIspLutBuf(ackAEHistBuf, pEvt, ISP_AE_STATS_BIN, selectAEHist_3);

								printf("%s[%d] \n",__func__, __LINE__);
								g_isp_tuning_private.pNissTcpip->IsBigData = FALSE;
								free(ackAEHistBuf);
							}
							break;
						}
#endif
						case ISP_API_NP_LUT:
							if (pEvt->type == 2) {
								static evt_np_lut_t evt_buffer;
								if (META_EVT_DIRT_WRITE == pEvt->direction) {
									memset(&evt_buffer, 0 , sizeof(evt_np_lut_t));
									char *p = strtok(sValue, "/");
									int i = 0;
									while(p!=NULL && i < TEVT_LUT_NP_SIZE && strncmp(p, "OK", 2)!=0 && strncmp(p, "ok", 2)!=0)
									{
										evt_buffer.curve[i++] = atol(p);
										p = strtok(NULL, "/");
									}
									pEvt->buffer = &evt_buffer;
								}
								else if (META_EVT_DIRT_READ == pEvt->direction) {
									pEvt->buffer = &evt_buffer;
								}
							}
							break;
						case ISP_API_LSC_MESH_LUT_R:
						case ISP_API_LSC_MESH_LUT_G:
						case ISP_API_LSC_MESH_LUT_B:
							if (pEvt->type == 2) {
								static evt_lsc_lut_t evt_buffer;
								if (META_EVT_DIRT_WRITE == pEvt->direction) {
									memset(&evt_buffer, 0 , sizeof(evt_lsc_lut_t));
									char *p = strtok(sValue, "/");
									int i = 0;
									while(p!=NULL && i < TEVT_LUT_LSC_SIZE && strncmp(p, "OK", 2)!=0 && strncmp(p, "ok", 2)!=0)
									{
										evt_buffer.mesh[i++] = atol(p);
										p = strtok(NULL, "/");
									}
									pEvt->buffer = &evt_buffer;
								}
								else if (META_EVT_DIRT_READ == pEvt->direction) {
									pEvt->buffer = &evt_buffer;
								}
							}
							break;
						default:
							break;
					}
				}

				break;
			}
			default: {
				break;
			}
			}
		}
	}

	if (ISP_RET_SUCCESS == res) {
		pEvt->needRestart = FALSE;
		pEvt->status = META_EVT_STATUS_PROCESSING;

		res = ts_tuning_update_metadata(pConfig);
		if (ISP_RET_SUCCESS != res) {
			printf("Error! res = %d", res);
		} else {
			printf("camId = %u, type = %u, evtId = %u, evtDirection = %u, evtData = %u", pEvt->camId,
				pEvt->type, pEvt->evtId, pEvt->direction, pEvt->data);
		}

		memset(pEvt, 0, sizeof(app_config_event_t));
	}

	if (ISP_RET_SUCCESS == res)
		ppConfig[pConfig->camId] = pConfig;

	return res;
}

/// App_Config_Parse_Cmd_Dump
static isp_ret_t App_Config_Parse_Cmd_Dump(cmd_t *pCmd, app_config_t **ppConfig)
{
	isp_ret_t res = ISP_RET_SUCCESS;
	s32 paramId = -1;
	char8 *pParam = pCmd->sParam;
	char8 *sValue = NULL;
	app_config_t *pConfig = NULL;
	app_config_dump_t *pDumpSettings = NULL;
	u32 i = 0;

	if (CMD_DUMP != pCmd->cmdId) {
		res = ISP_RET_INVALID;
		printf("Error! res = %d", res);
	}

	if (ISP_RET_SUCCESS == res) {
		u32 camId = App_Config_Parse_Camid(pCmd);

		if (camId >= _VI_MAX_DEV_NUM) {
			res = ISP_RET_INVALID;
			printf("invalid camera id = %u", camId);
		} else {
			pConfig = &g_isp_tuning_private.global_tuning_config_evt[camId];
			pDumpSettings = &g_isp_tuning_private.global_tuning_config_evt[camId].dumpSettings;

			if (APP_CFG_STATUS_UNINITIALIZED == pConfig->status || pConfig->camId != camId) {
				res = ISP_RET_UNINITIALIZED;
				printf("Error! res = %d", res);
				pConfig = NULL;
			}

			memset(pDumpSettings, 0, sizeof(app_config_dump_t));
		}
	}

	if (ISP_RET_SUCCESS == res) {
		while ('\0' != *pParam) {
			paramId = getsubopt(&pParam, g_paramDumpToken, &sValue);

			switch (paramId) {
			case PARAM_DUMP_CAMID: {
				break;
			}
			case PARAM_DUMP_ANALYSIS: {
				sscanf(sValue, FMT_X64, &pDumpSettings->dumpAnalysis);

				APP_CFG("dumpAnalysis 0x%llx", pDumpSettings->dumpAnalysis);

				break;
			}
			case PARAM_DUMP_NUM: {
				u32 value = atoi(sValue);

				for (i = 0; i < BUF_STREAM_IDX_MAX; i++)
					pDumpSettings->num[i] = value;

				break;
			}
			case PARAM_DUMP_PERIOD: {
				u32 value = atoi(sValue);

				for (i = 0; i < BUF_STREAM_IDX_MAX; i++)
					pDumpSettings->period[i] = value;

				break;
			}
			default: {
				break;
			}
			}
		}
	}

	if (ISP_RET_SUCCESS == res)
		ppConfig[pConfig->camId] = pConfig;

	return res;
}

/* some thing not to do  */
static cmd_id_t
APP_Layer_Get_And_Parse_Cmd(device_t* thiz, app_config_t** ppTuningConfig)
{
	cmd_id_t cmdId = CMD_NOP;

	if (1) {
		cmd_t *pCmd = (cmd_t *)Thread_OS_Msg_Dequeue(thiz->pInputThread, 0);

		if (pCmd && pCmd->cmdId == CMD_EVT) {
			cmdId = pCmd->cmdId;

			/// cmd will be parsed and destroied
			App_Config_Parse_Cmd_Evt(pCmd, ppTuningConfig);
		} else if (pCmd && pCmd->cmdId == CMD_DUMP) {
			cmdId = pCmd->cmdId;
			/// cmd will be parsed and destroied
			App_Config_Parse_Cmd_Dump(pCmd, ppTuningConfig);
		}
		if (pCmd)
			MEM_OS_FREE(&pCmd);
	} else {
		cmdId = CMD_NOP;
	}

	return cmdId;
}

#define LIBNISS_DIR_0 "/usr/lib64/libniss.so"
#define LIBNISS_DIR_1 "/usr/lib/libniss.so"
#define LIBNISS_DIR_2 "/tmp/libniss.so"
#define LIBNISS_DIR_3 "./libniss.so"

static int ts_tuning_server_init(void)
{
    isp_ret_t res = ISP_RET_SUCCESS;
	Niss_Get_Instance1 niss_func = NULL;

	g_isp_tuning_private.lib = dlopen(LIBNISS_DIR_0, RTLD_LAZY);
	if (g_isp_tuning_private.lib == NULL) {
		g_isp_tuning_private.lib = dlopen(LIBNISS_DIR_1, RTLD_LAZY);
		if (g_isp_tuning_private.lib == NULL) {
			g_isp_tuning_private.lib = dlopen(LIBNISS_DIR_2, RTLD_LAZY);
			if (g_isp_tuning_private.lib == NULL) {
				g_isp_tuning_private.lib = dlopen(LIBNISS_DIR_3, RTLD_LAZY);
			}
		}
	}

	if (g_isp_tuning_private.lib == NULL) {
		return -1;
	}

	niss_func = dlsym(g_isp_tuning_private.lib, "Niss_Get_Instance");
	if (!niss_func) {
		printf("can't find module symbol: %s\n", dlerror());
		return -2;
	}

	g_isp_tuning_private.pNissUart = niss_func(NISS_UART);
	if (!g_isp_tuning_private.pNissUart) {
		printf("pNissUart null\n");
		return -3;
	}
	g_isp_tuning_private.pNissTcpip = niss_func(NISS_TCPIP);
	if (!g_isp_tuning_private.pNissTcpip) {
		printf("pNissTcpip null\n");
		return -4;
	}

	res = g_isp_tuning_private.pNissTcpip->Initialize(g_isp_tuning_private.pNissTcpip);
	if (res != ISP_RET_SUCCESS) {
		return -5;
	}

	res = g_isp_tuning_private.pNissUart->Initialize(g_isp_tuning_private.pNissUart);
	if (res != ISP_RET_SUCCESS) {
		return -6;
	}

	return 0;
}

static int ts_tuning_check_evt_is_bigbuffer(metadata_event_t *evt)
{
    static const int bigbuffer_evts[] = {
        ISP_API_AE_STATS_WEIGHT_LUT,
        ISP_API_TONE_CURVE_LUT,
        ISP_API_NP_LUT,
        ISP_API_LSC_MESH_LUT_R,
        ISP_API_LSC_MESH_LUT_G,
        ISP_API_LSC_MESH_LUT_B,
        ACK_AWB_STAT_LUT,
    };

    int buffer_size = sizeof(bigbuffer_evts) / sizeof(bigbuffer_evts[0]);
    if (evt->type != 2) {
        return FALSE;
    }

    for (size_t i = 0; i < buffer_size; i++) {
        if (evt->evtId == bigbuffer_evts[i]) {
            printf("check_evt_is_bigbuffer true\n");
            return TRUE;
        }
    }

    return FALSE;
}

static int isp_evt_set_evttype(metadata_event_t *pevt)
{
#ifdef ISP_CORE_LIN_I51//add day 2024.9.1
	if(pevt->evtId>MOTOR_API_START && pevt->evtId<MOTOR_API_END){
		pevt->type = 0;
	} else if(pevt->evtId>SENSOR_API_START && pevt->evtId<SENSOR_NORMAL_API_END){
		pevt->type = 1;
	} else if((pevt->evtId>=SPECIAL_API_MANUAL_MODE_ALL_MODULE && pevt->evtId<=SPECIAL_API_MANUAL_MODE_PCE) ||
		(pevt->evtId>=SPECIAL_API_SENSOR_HDR_MODE && pevt->evtId<SENSOR_SPECIAL_API_END) ||
		(pevt->evtId>=SPECIAL_API_CCM_LOG_ENABLE && pevt->evtId<=SPECIAL_API_CCM_INTER_PARAM) ||
		(pevt->evtId>=SPECIAL_API_ISP_GAIN && pevt->evtId<=SPECIAL_API_ISP_GAIN_X) ||
		(pevt->evtId>=SPECIAL_API_GGC_LOG_LEVEL && pevt->evtId<=SPECIAL_API_GGC_DEFOG_SMOOTH_RATIO) ||
		pevt->evtId==SPECIAL_API_CALI_LNC_ENABLE || pevt->evtId==SPECIAL_API_LSH_SDE_SHARPEN ||
		(pevt->evtId>=SPECIAL_API_LTM_MANUAL_SET_PARAM_ENABLE && pevt->evtId<=SPECIAL_API_LTM_DARK_PRC_RO) ||
		(pevt->evtId>=SPECIAL_API_LTM_DARK_PRC && pevt->evtId<=SPECIAL_API_LTM_CONTRAST_LIMIT_STR) ||
		(pevt->evtId>=SPECIAL_API_DOL_NP_LGAIN && pevt->evtId<=SPECIAL_API_DOL_NP_FIT_ORDER_MS) ||
		(pevt->evtId>=SPECIAL_API_AE_ENABLE && pevt->evtId<=SPECIAL_API_FACE_NOSE_Y)){
		pevt->type = 3;
	} else {
		pevt->type = 2;
	}
#endif
	return 0;
}

void ts_tuning_notifyMsg(notify_t* pNotifyMsg)
{

	if (!g_isp_tuning_private.pNissTcpip ||
		!g_isp_tuning_private.pNissUart ||
		!pNotifyMsg)
		return ;

	/// process msg
	switch (pNotifyMsg->type) {
		case NOTIFY_MSG_AAA_STATS:
		{
			sw3a_info_t aaa_isp_info = {0};
			sw3a_info_t *pstats = &aaa_isp_info;
			memcpy(pstats, pNotifyMsg->msg, sizeof(sw3a_info_t));
			if(!pstats->pIspStats)
				break;
#ifndef TX5336
			memcpy(&g_isp_tuning_private.isp_3a_statistics[pNotifyMsg->camId], pstats->pIspStats, sizeof(hw3a_stats_t));
#else
			memcpy(&g_isp_tuning_private.isp_3a_statistics[pNotifyMsg->camId], pstats->pIspStats, sizeof(u32)*4*AE_STATS_BIN);
			for(int i=0; i<ISP_AAC_BLOCK_NUM;i++){
				g_isp_tuning_private.isp_3a_statistics[pNotifyMsg->camId].usAWBZonePixelsCounted[i] = pstats->pIspStats->statG[i].validPixelCnt;
				g_isp_tuning_private.isp_3a_statistics[pNotifyMsg->camId].ullAWBZoneRGRatioSum[i] =
					(pstats->pIspStats->statG[i].validSumX > 0) ? AWB_ZONE_RATIO_KFACTOR*pstats->pIspStats->statR[i].validSumX/pstats->pIspStats->statG[i].validSumX : 0;
				g_isp_tuning_private.isp_3a_statistics[pNotifyMsg->camId].ullAWBZoneBGRatioSum[i] =
					(pstats->pIspStats->statG[i].validSumX > 0) ? AWB_ZONE_RATIO_KFACTOR*pstats->pIspStats->statB[i].validSumX/pstats->pIspStats->statG[i].validSumX : 0;
			}

			for(int i=0; i<ISP_AE_STATS_BIN; i++)
			{
				g_isp_tuning_private.isp_3a_statistics[pNotifyMsg->camId].aeHistR[i] = pstats->pIspStats->histR[i];
				g_isp_tuning_private.isp_3a_statistics[pNotifyMsg->camId].aeHistG[i] = pstats->pIspStats->histG[i];
				g_isp_tuning_private.isp_3a_statistics[pNotifyMsg->camId].aeHistB[i] = pstats->pIspStats->histB[i];
			}
			memcpy(g_isp_tuning_private.isp_3a_statistics[pNotifyMsg->camId].adbStats, pstats->pIspStats->adbStats, sizeof(isp_complex_t) * ISP_ADB_BAND_NUM);

#endif

			for(int i=0; i<ISP_AF_BLOCK_NUM_MAX;i++){
				g_isp_tuning_private.isp_3a_statistics[pNotifyMsg->camId].ullAFSharpness[i] = pstats->pIspStats->ullAFSharpness[i];

			}

			break;
		}
		case NOTIFY_MSG_EVT_ACK:
		{
			metadata_event_t evt = { 0 };

			memcpy(&evt, pNotifyMsg->msg, sizeof(metadata_event_t));
#ifdef TX5336
			if(evt.direction == 0 && evt.status == META_EVT_STATUS_PROCESSING)
				evt.status = META_EVT_STATUS_PROCESSED;
#endif

			if (evt.status == META_EVT_STATUS_PROCESSED) {
				static char8 ackBuf[ACK_BUF_MAX_LEN] = { 0 };
#ifdef TX5336
				if(evt.evtId==SPECIAL_API_SENSOR_MIN_FPS || evt.evtId==SPECIAL_API_SENSOR_MAX_FPS){
					ts_float fdata = 0;
					memcpy(&fdata, &evt.data, sizeof(ts_u32));
					snprintf(ackBuf, sizeof(ackBuf), "camId = %u, id = 0x%x, dirt = %u, data = %f",
						evt.camId, evt.evtId, evt.direction, fdata);
				}else{
					snprintf(ackBuf, sizeof(ackBuf), "camId = %u, id = 0x%x, dirt = %u, data = %d",
						evt.camId, evt.evtId, evt.direction, evt.data);
				}
#else
				if(evt.type==3 && (evt.evtId==SPECIAL_API_SENSOR_MIN_FPS || evt.evtId==SPECIAL_API_SENSOR_MAX_FPS)){
					float fdata = 0;
					memcpy(&fdata, &evt.data, sizeof(uint32_t));
					snprintf(ackBuf, sizeof(ackBuf), "camId = %u, type = %u, id = %u, dirt = %u, data = %f",
						evt.camId, evt.type, evt.evtId, evt.direction, fdata);
				}else{
					snprintf(ackBuf, sizeof(ackBuf), "camId = %u, type = %u, id = %u, dirt = %u, data = %u",
						evt.camId, evt.type, evt.evtId, evt.direction, evt.data);
				}
#endif

				isp_evt_set_evttype(&evt);

				if(!ts_tuning_check_evt_is_bigbuffer(&evt))
				{
					//deal_notify_evt_callback(&evt);
				}
				else
				{
					//special deal
					switch (evt.evtId)
					{
						case ISP_API_AE_STATS_WEIGHT_LUT:
							if (evt.type == 2)
							{
								snprintf((char8*)ackBuf+strlen(ackBuf), ACK_BUF_MAX_LEN-strlen(ackBuf), ", buffer = ");
								evt_ae_stat_lut_t *evt_buffer = (evt_ae_stat_lut_t *)evt.buffer;
								for(int i=0; i<TEVT_LUT_AES_SIZE; i++)
								{
									snprintf((char8*)ackBuf+strlen(ackBuf), ACK_BUF_MAX_LEN-strlen(ackBuf), "%u/", evt_buffer->weight[i]);
								}
							}
							break;
						case ISP_API_TONE_CURVE_LUT:
							if (evt.type == 2)
							{
								snprintf((char8*)ackBuf+strlen(ackBuf), ACK_BUF_MAX_LEN-strlen(ackBuf), ", buffer = ");
								evt_ggc_lut_t *evt_buffer = (evt_ggc_lut_t *)evt.buffer;
								for(int i=0; i<TEVT_LUT_GGC_SIZE; i++)
								{
									snprintf((char8*)ackBuf+strlen(ackBuf), ACK_BUF_MAX_LEN-strlen(ackBuf), "%u/", evt_buffer->tone_curve[i]);
								}
							}
							break;
						case ISP_API_NP_LUT:
							if (evt.type == 2)
							{
								snprintf((char8*)ackBuf+strlen(ackBuf), ACK_BUF_MAX_LEN-strlen(ackBuf), ", buffer = ");
								evt_np_lut_t *evt_buffer = (evt_np_lut_t *)evt.buffer;
								for(int i=0; i<TEVT_LUT_NP_SIZE; i++)
								{
									snprintf((char8*)ackBuf+strlen(ackBuf), ACK_BUF_MAX_LEN-strlen(ackBuf), "%u/", evt_buffer->curve[i]);
								}
							}
							break;
						case ISP_API_LSC_MESH_LUT_R:
						case ISP_API_LSC_MESH_LUT_G:
						case ISP_API_LSC_MESH_LUT_B:
							if (evt.type == 2)
							{
								snprintf((char8*)ackBuf+strlen(ackBuf), ACK_BUF_MAX_LEN-strlen(ackBuf), ", buffer = ");
								evt_lsc_lut_t *evt_buffer = (evt_lsc_lut_t *)evt.buffer;
								for(int i=0; i<TEVT_LUT_LSC_SIZE; i++)
								{
									snprintf((char8*)ackBuf+strlen(ackBuf), ACK_BUF_MAX_LEN-strlen(ackBuf), "%u/", evt_buffer->mesh[i]);
								}
							}
							break;
					}

				}
				if (evt.direction == META_EVT_DIRT_READ) {
					//printf("%s META_EVT_DIRT_READ %s\n", __func__, ackBuf);
				} else {
					//printf("%s META_EVT_DIRT_WRITE %s\n", __func__, ackBuf);
					snprintf(ackBuf, sizeof(ackBuf), "OKOK");
				}

				if (g_isp_tuning_private.pNissTcpip && g_isp_tuning_private.pNissTcpip->Write) {
					g_isp_tuning_private.pNissTcpip->Write(g_isp_tuning_private.pNissTcpip, ackBuf, strlen(ackBuf) + 1);
					printf("niss tcpip ackBuf is %s\n", ackBuf);
				}
			}
			break;
		}
		default:
			break;
		}
}

void ts_tuning_init(device_t* thiz)
{
	int ret;

	if (thiz->camId == 0) {
		memset(&g_isp_tuning_private, 0, sizeof(g_isp_tuning_private));
	}

	g_isp_tuning_private.pTuningDev[thiz->camId] = thiz;
	g_isp_tuning_private.global_tuning_config_evt[thiz->camId].camId = thiz->camId;
	memset(&g_isp_tuning_private.global_tuning_config_evt[thiz->camId].event, 0, sizeof(app_config_event_t));
	if (NULL == g_isp_tuning_private.global_tuning_config_evt[thiz->camId].pMetadata) {
		g_isp_tuning_private.global_tuning_config_evt[thiz->camId].pMetadata = Metadata_Create();
		if (NULL == g_isp_tuning_private.global_tuning_config_evt[thiz->camId].pMetadata) {
			printf("Error! res = %s:%d\n", __func__, __LINE__);
			g_isp_tuning_private.global_tuning_config_evt[thiz->camId].pMetadata = NULL;
			return ;
		}
		g_isp_tuning_private.global_tuning_config_evt[thiz->camId].status = APP_CFG_STATUS_INITIALIZED;
	}

	if (thiz->camId != 0)
		return ;

	ret = ts_tuning_server_init();
	if (ret < 0) {
		return ;
	}

	if (g_isp_tuning_private.g_isp_tuning_running)
		return;

	g_isp_tuning_private.g_isp_tuning_running = 1;

	thread_os_create_info_t threadCreateInfo =
	{
		.loop	  = APP_Layer_Loop_Get_Input_Cmd_Niss,
		.blocking = FALSE,
		.msgQNum  = 1,
		.sleepUs  = 10*1000,
		.arg	  = thiz,

	};

	snprintf(threadCreateInfo.name,
		sizeof(threadCreateInfo.name),
		"Niss_Input_Thread_%u",
		thiz->camId);

	thiz->pInputThread = Thread_OS_Create(&threadCreateInfo);

	printf("%s success\n", __func__);

}

void ts_tuning_process(device_t* thiz)
{
	if (!g_isp_tuning_private.pNissTcpip || !g_isp_tuning_private.pNissUart)
		return ;

	cmd_id_t cmdId =
		APP_Layer_Get_And_Parse_Cmd(thiz, g_isp_tuning_private.ppTuningConfig);
	if (cmdId == CMD_DUMP)
	{
		for(int i = 0; i < _VI_MAX_DEV_NUM; i++) {
			if (g_isp_tuning_private.ppTuningConfig[i] &&
				g_isp_tuning_private.ppTuningConfig[i]->dumpSettings.dumpAnalysis &&
					g_isp_tuning_private.pTuningDev[i] &&
					g_isp_tuning_private.pTuningDev[i]->Dump)
			{
				g_isp_tuning_private.pTuningDev[i]->Dump(g_isp_tuning_private.pTuningDev[i],
						g_isp_tuning_private.ppTuningConfig[i]->dumpSettings.dumpAnalysis);
				g_isp_tuning_private.ppTuningConfig[i]->dumpSettings.dumpAnalysis = 0;
			}
		}
	}
}

void ts_tuning_metadata_transfer_event(device_t* thiz, metadata_t* pDstMetadata)
{
	if (!g_isp_tuning_private.pNissTcpip || !g_isp_tuning_private.pNissUart)
		return ;

	Metadata_Transfer_Event(pDstMetadata,
		g_isp_tuning_private.global_tuning_config_evt[thiz->camId].pMetadata);
}

void ts_tuning_execute(device_t* thiz)
{
	if (!g_isp_tuning_private.pNissTcpip || !g_isp_tuning_private.pNissUart)
		return ;

	g_isp_tuning_private.pNissTcpip->Execute(g_isp_tuning_private.pNissTcpip, NULL);
	g_isp_tuning_private.pNissUart->Execute(g_isp_tuning_private.pNissUart, NULL);
}

void ts_tuning_deinit(device_t* thiz)
{
    isp_ret_t res = ISP_RET_SUCCESS;

	if (g_isp_tuning_private.global_tuning_config_evt[thiz->camId].pMetadata) {
		Metadata_Destroy(&g_isp_tuning_private.global_tuning_config_evt[thiz->camId].pMetadata);
		g_isp_tuning_private.global_tuning_config_evt[thiz->camId].pMetadata = NULL;
		g_isp_tuning_private.global_tuning_config_evt[thiz->camId].status = APP_CFG_STATUS_UNINITIALIZED;
	}

	if (thiz->camId != 0)
		return ;

	if (!g_isp_tuning_private.pNissTcpip || !g_isp_tuning_private.pNissUart)
		return ;

	res = g_isp_tuning_private.pNissTcpip->Deinitialize(g_isp_tuning_private.pNissTcpip);
	if (res != ISP_RET_SUCCESS) {
		printf("%s %d res = %d\n", __func__, __LINE__, res);
	}

	g_isp_tuning_private.pNissUart->Deinitialize(g_isp_tuning_private.pNissUart);
	if (res != ISP_RET_SUCCESS) {
		printf("%s %d res = %d\n", __func__, __LINE__, res);
	}


    if (ISP_RET_SUCCESS == res &&
        thiz->pInputThread)
    {
        Thread_OS_Destroy(&thiz->pInputThread);
    }

	dlclose(g_isp_tuning_private.lib);
	g_isp_tuning_private.pNissTcpip = NULL;
	g_isp_tuning_private.pNissUart = NULL;
	g_isp_tuning_private.lib = NULL;
	g_isp_tuning_private.g_isp_tuning_running = 0;

	printf("%s success\n", __func__);
}
