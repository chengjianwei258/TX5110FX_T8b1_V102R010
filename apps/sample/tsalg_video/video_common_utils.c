#include "video_common_utils.h"
#include <stdlib.h>

TS_U32 SAMPLE_ALG_GetFileSize(FILE *pf)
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
	*pModelSize = SAMPLE_ALG_GetFileSize(pf_File);
	TS_U8 *pAddress = (TS_U8 *)malloc(*pModelSize*sizeof(TS_U8));

	fread(pAddress, *pModelSize, 1, pf_File);
	fclose(pf_File);
	*ppAddr = pAddress;
	return TS_SUCCESS;
}


	TS_S32 SAMPLE_ALG_VPSS_CreateBox(TS_U32 VpssGrp, TS_U32 VpssChn)
	{
#if 0
	TS_S32 s32Ret;
	if (VpssGrp >= VPSS_MAX_GRP_NUM || VpssChn >= VPSS_MAX_CHN_NUM) {
		printf("invalid input: %s %d\n", __FUNCTION__, __LINE__);
		return -1;
	}

	for (int i = 0; i < TSALG_DRAWBOX_MAX_NUM; ++i) {
		VPSS_BOX_ATTR_S stBox;
		vpss_line_attr.stBoxsInfo[i].u32Status = 2;
		s32Ret = TS_MPI_VPSS_CreateChnBox(VpssGrp, VpssChn, i, &stBox);
		if (0 != s32Ret) {
			printf("error: %s %d\n", __FUNCTION__, __LINE__);
			break;
		}
	}

	return s32Ret;
#else
	return 0;
#endif
}


TS_S32 SAMPLE_ALG_VPSS_DestroyBox(TS_U32 VpssGrp, TS_U32 VpssChn)
{
#if 0
	TS_S32 s32Ret;
	if (VpssGrp >= VPSS_MAX_GRP_NUM || VpssChn >= VPSS_MAX_CHN_NUM) {
		printf("invalid input: %s %d\n", __FUNCTION__, __LINE__);
		return -1;
	}

	for (int i = 0; i < TSALG_DRAWBOX_MAX_NUM; ++i) {
		s32Ret = TS_MPI_VPSS_DestroyChnBox(VpssGrp, VpssChn, i);
		if (0 != s32Ret) {
			printf("error: %s %d\n", __FUNCTION__, __LINE__);
			break;
		}
	}

	return s32Ret;
#else
	return 0;
#endif
}


TS_S32 SAMPLE_ALG_VPSS_DrawBox(TS_U32 VpssGrp, TS_U32 VpssChn, ALG_DRAWBOX_S* pstDrawBox, TS_U32 u32BoxNum)
{
	// TS_U32 time0, time1;
	// time0  = TS_ALG_GET_TIME();
	TS_S32 s32Ret;
	VPSS_BOX_ATTR_S vpss_line_attr = {0};

	if (VpssGrp >= VPSS_MAX_GRP_NUM || VpssChn >= VPSS_MAX_CHN_NUM) {
		printf("invalid input: %s %d\n", __FUNCTION__, __LINE__);
		return -1;
	}

	TS_U32 num = u32BoxNum;
	if (num > TSALG_DRAWBOX_MAX_NUM) {
		num = TSALG_DRAWBOX_MAX_NUM;
	}
	for (int i = 0; i < num; ++i) {
		vpss_line_attr.stBoxsInfo[i].u32Status = 1;
		vpss_line_attr.stBoxsInfo[i].u32StartX = pstDrawBox[i].stPoint.s32X;
		vpss_line_attr.stBoxsInfo[i].u32StartY = pstDrawBox[i].stPoint.s32Y;
		vpss_line_attr.stBoxsInfo[i].u32Width = pstDrawBox[i].stSize.s32Width;
		vpss_line_attr.stBoxsInfo[i].u32Height = pstDrawBox[i].stSize.s32Height;
		vpss_line_attr.stBoxsInfo[i].u32Thick = pstDrawBox[i].u32Thick;
		vpss_line_attr.stBoxsInfo[i].u32Rgb = pstDrawBox[i].u32Rgb;
	}

	s32Ret = TS_MPI_VPSS_SetChnBoxAttr(VpssGrp, VpssChn, &vpss_line_attr);
	if (0 != s32Ret) {
		printf("error: %s %d, s32Ret= %x\n", __FUNCTION__, __LINE__, s32Ret);
	}

	//将其余box隐藏
	for (int i = num; i < TSALG_DRAWBOX_MAX_NUM; ++i) {
		vpss_line_attr.stBoxsInfo[i].u32Status = 2;
	}
	s32Ret = TS_MPI_VPSS_SetChnBoxAttr(VpssGrp, VpssChn, &vpss_line_attr);
	if (0 != s32Ret) {
		printf("error: %s %d, s32Ret= %x\n", __FUNCTION__, __LINE__, s32Ret);
	}
	//time1  = TS_ALG_GET_TIME();
	//printf("SAMPLE_ALG_VPSS_DrawBox time(ms): %d, u32BoxNum=%d\n", time1 - time0, u32BoxNum);

	return s32Ret;
}
