
#include "video_alg_mod8c.h"
#include "soft_line.h"
#include "soft_alphabet_overlay.h"
#include "video_common_utils.h"

#if ALG_MOD8C
TS_S32 VIDEO_ALG_Mod8c_Init(TS_VOID **pHandle)
{
	TS_S32 s32Ret = TS_SUCCESS;

	ALG_MODEL_INIT_S param;
	TS_ALG_SetLogLevel(ALG_LOG_ERROR);
	//log_set_level(ALG_LOG_DEBUG);

    SAMPLE_ALG_INSTANCE_S* pInst = *((SAMPLE_ALG_INSTANCE_S**)pHandle);
    
    FILE *pf_cfg = NULL;
	FILE *pf_weight = NULL;

    TS_U8 weightpath[] = "./mod8c_weight.weight";
	TS_U8 cfgpath[] = "./mod8c_cfg.cfg";

	char cfg_file[SAMPLE_MODEL_FILE_LEN] = {0};
	char weight_file[SAMPLE_MODEL_FILE_LEN] = {0};
	if (TS_NULL == g_pcModelRoot){
		sprintf(cfg_file, "%s", cfgpath);
		sprintf(weight_file, "%s", weightpath);
	}else {
		sprintf(cfg_file, "%s/%s", g_pcModelRoot, cfgpath);
		sprintf(weight_file, "%s/%s", g_pcModelRoot, weightpath);
	}

    pf_cfg = fopen((const char *)cfg_file, "rb");
    pf_weight = fopen((const char *)weight_file, "rb");
	if ((NULL == pf_cfg) || (NULL == pf_weight)) {
		ALG_LOGE("mod8c model file fopen failed !!!\n");
        ALG_LOGE("model_cfg: %s, model_weight:%s\n", cfg_file,  weight_file);
		return TS_FAILURE;
	}

	TS_U32 u32WeightLen = SAMPLE_ALG_GetFileSize(pf_weight);
    TS_U8 *pWeightBuf = (TS_U8 *)malloc(u32WeightLen);
	fread(pWeightBuf, u32WeightLen, 1, pf_weight);
	fclose(pf_weight);

	TS_U32 u32CfgLen = SAMPLE_ALG_GetFileSize(pf_cfg);
	TS_U8 *pCfgBuf = (TS_U8 *)malloc(u32CfgLen);
	fread(pCfgBuf, u32CfgLen, 1, pf_cfg);
	fclose(pf_cfg);

    memset(&param, 0, sizeof(ALG_MODEL_INIT_S));
    param.pGraph = pCfgBuf;
	param.pWeight = pWeightBuf;
	param.u32GraphSize = u32CfgLen;
	param.u32WeightSize = u32WeightLen;
	param.eImageType = ALG_IMAGE_TYPE_INT_HWC_RGB0;
	param.vpSelfBuf = NULL;
	param.bRneOff = 0;

	s32Ret = TS_ALG_Mod8c_Init(&(pInst->pHandle), &param);
	if (0 != s32Ret) {
		ALG_LOGE("TS_ALG_Mod8c_Init error\n");
		goto init_exit;
	}

	SAMPLE_PRT("TS_ALG_Mod8c_GetVersion:%s\n", TS_ALG_Mod8c_GetVersion());
    s32Ret = TS_SUCCESS;
    pInst->pf_Exit = VIDEO_ALG_Mod8c_Exit;
    pInst->pf_Result_Process = VIDEO_ALG_Mod8c_ResultProc;
    pInst->pf_Process = VIDEO_ALG_Mod8c_Proc;

init_exit:	
	free(pCfgBuf);
	free(pWeightBuf);

    return s32Ret;
}

TS_S32 VIDEO_ALG_Mod8c_Proc(TS_VOID *pHandle, ALG_IMAGE_S *pImage, ALG_IMAGE_S *pImageDet, TS_VOID *pResult)
{
	TS_S32 s32Ret = TS_SUCCESS;
    SAMPLE_ALG_INSTANCE_S* pInst = (SAMPLE_ALG_INSTANCE_S*)pHandle;
	if (!pHandle|| !pImageDet || !pResult) {
		ALG_LOGE("VIDEO_ALG_PbceDet_Proc param is null\n");
		return TS_FAILURE;
	}

	SAMPLE_ALG_RESULT_S *pCurResult = (SAMPLE_ALG_RESULT_S *)pResult;
    ALG_MOD8C_RESULT_S *pTmpResult = &(pCurResult->gstAlgMod8cResult);
	s32Ret = TS_ALG_Mod8c_Process(pInst->pHandle, pImageDet, pTmpResult);
	if (0 != s32Ret) {
		ALG_LOGE("TS_ALG_Mod8c_Process error\n");
	}
    return s32Ret;
}

TS_VOID  VIDEO_ALG_Mod8c_ResultProc(TS_U8 *pYuvBuf,  TS_U32 width, TS_U32 height, TS_U32 u32ImageRatio, TS_VOID *pAlgResult) 
{
    RECT rect;
    float fThres = 0.0001f;
    enYuvColorIdx enColor = YUV_RED;

    SAMPLE_ALG_RESULT_S *pCurResult = (SAMPLE_ALG_RESULT_S *)pAlgResult;
	ALG_MOD8C_RESULT_S *pResult = &(pCurResult->gstAlgMod8cResult);

	// ALG_LOGI("TS_ALG_Mod8c_Process num: %d\n", pResult->u32ObjNum);
	char *label;
	for (int i = 0; i < pResult->u32ObjNum; i++) {
        if (pResult->stBox[i].f32Score > fThres) {
            if (pResult->stBox[i].f32Xmin < 0 || pResult->stBox[i].f32Xmax > 1
				|| pResult->stBox[i].f32Ymin < 0 || pResult->stBox[i].f32Ymax > 1) { 
                SAMPLE_PRT("mod8c get invalid box xy=[%f,%f][%f,%f]. skip this one\n",
				pResult->stBox[i].f32Xmin, pResult->stBox[i].f32Xmax,
				pResult->stBox[i].f32Ymin, pResult->stBox[i].f32Ymax);
				continue;
			}

            rect.left = u32ImageRatio * pResult->stBox[i].f32Xmin  * width;
            rect.top = u32ImageRatio * pResult->stBox[i].f32Ymin *  height;
            rect.right = u32ImageRatio * pResult->stBox[i].f32Xmax * width;
            rect.bottom = u32ImageRatio *pResult->stBox[i].f32Ymax * height;

			switch (pResult->stBox[i].u32Lab) {
				case ALG_MOD8C_DET_PEDESTRIAN:{
					enColor = YUV_RED;
					label = "person";
					break;
				}
				case ALG_MOD8C_DET_CAR:{
					enColor = YUV_YELLOW;
					label = "car";
					break;
				}
				case ALG_MOD8C_DET_BICYCLE:{
					enColor = YUV_DARK_GREEN;
					label = "bicycle";
					break;
				}
				case ALG_MOD8C_DET_EBIKE:{
					enColor = YUV_PURPLE;
					label = "ebike";
					break;
				}
				case ALG_MOD8C_DET_ETRICYCLE:{
					enColor = YUV_GRAY;
					label = "tricycle";
					break;
				}
				case ALG_MOD8C_DET_PACKAGE:{
					enColor = YUV_RED;
					label = "package";
					break;
				}
				case ALG_MOD8C_DET_CAT:{
					enColor = YUV_YELLOW;
					label = "cat";
					break;
				}
				case ALG_MOD8C_DET_DOG:{
					enColor = YUV_GREEN;
					label = "dog";
					break;
				}
				default:{
					//pResult->type = SAMPLE_ALGO_OBJ_TYPE_PEDESTRIAN;
					label = "no";
					break;
				}
			}

            YUV_Draw_Rect(pYuvBuf, width, height, 12, &rect, enColor, 5);
			overlay_letter(label, pYuvBuf, width, height, rect.left, rect.top);
		}
	}
}

TS_S32 VIDEO_ALG_Mod8c_Exit(TS_VOID *pHandle)
{
	TS_S32 s32Ret = TS_SUCCESS;
	if (!pHandle) {
		SAMPLE_PRT("VIDEO_ALG_Mod8c_Exit param is null\n");
		return TS_FAILURE;
	}

	SAMPLE_ALG_INSTANCE_S* pInst = (SAMPLE_ALG_INSTANCE_S*)pHandle;
	s32Ret = TS_ALG_Mod8c_Exit(pInst->pHandle);
	return s32Ret;
}
#endif
