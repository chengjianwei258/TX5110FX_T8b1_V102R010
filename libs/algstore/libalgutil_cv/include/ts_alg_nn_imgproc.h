
/**
 * @Copyright (c) Beijing Tsing Micro Co.,Ltd. All rights reserved.
 * Description: base img process NN funs of tsalg
 * Author: Tsing Micro solution-application group
 * Create: 2025/06/20
 */

#ifndef _TS_ALG_IMGPROC_H_
#define _TS_ALG_IMGPROC_H_

#include "ts_alg_type.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#define ALG_STRING_LEN 255
#define ALG_SOLUTION_NN_MAX_NUM  10

typedef enum tsALG_ROI_EXTEND_TYPE_E {
    EXTEND_SQUARE  = 0,
    EXTEND_SQUARE_REGESSION,
    EXTEND_RECT_ANGLE,
    EXTEND_RECT,
} ALG_ROI_EXTEND_TYPE_E;

typedef struct tsALG_IMG_BOX_S{
    TS_FLOAT f32Xmin;
    TS_FLOAT f32Ymin;
    TS_FLOAT f32Xmax;
    TS_FLOAT f32Ymax;
    TS_FLOAT f32Score;
    TS_FLOAT f32Reserve;
} ALG_IMG_BOX_S;

typedef struct tsALG_IMG_ROI_RESULT_S{
	ALG_SUB_IMAGE_S  sub;    //原图中ROI区域信息
	ALG_IMAGE_S  *pDst;      //输出ROI区域Resize后的RGB|RGBA|Gray图片
} ALG_IMG_ROI_RESULT_S;

typedef struct tsALG_LETTERBOX_PARAM_S{
    TS_U32    u32UnpadWidth;       //缩放图宽
    TS_U32    u32UnpadHeight;      //缩放图高
    TS_U32    u32PadTop;           //上填充的像素
    TS_U32    u32PadBottom;        //下填充的像素
    TS_U32    u32PadLeft;          //左填充的像素
    TS_U32    u32PadRight;         //右填充的像素
	TS_FLOAT  f32InvScale;         //缩放比例
}ALG_LETTERBOX_PARAM_S;

typedef struct tsALG_AFFINE2D_FACTOR_S{
	TS_FLOAT a;
	TS_FLOAT b;
	TS_FLOAT c;
	TS_FLOAT d;
	TS_FLOAT tx;
	TS_FLOAT ty;
}ALG_AFFINE2D_FACTOR_S;

typedef struct tsALG_IMG_AFFINE_S{
	uint32_t src_w;
	uint32_t src_h;
	uint32_t dst_w;
	uint32_t dst_h;
	uint32_t channel;
	ALG_AFFINE2D_FACTOR_S  factor;   //逆矩阵
	uint8_t *src_addr;
	uint8_t *dst_addr;
}ALG_IMG_AFFINE_S;


typedef struct tsALG_SOLUTION_FILE_INFO_S
{
	TS_U32    u32NNIdx;                       //算法方案中模型的索引
    TS_CHAR   strNNName[ALG_STRING_LEN];      //模型名称
    TS_CHAR   strParamTxt[ALG_STRING_LEN];    //模型参数配置文件路径
	TS_FLOAT  f32ROIExtScale;                 //ROI扩展比例
	TS_U32    u32ROIExtType;                  //ROI扩展方法类型
} ALG_SOLUTION_FILE_INFO_S;

typedef struct tsALG_SOLUTION_INIT_S{
	TS_U32    enDebugMode;        //调试模式，0:关闭，1:开启(输出中间结果)
	TS_U32    u32NNNum;           //算法方案中模型数量

	TS_CHAR strSlnInput[ALG_STRING_LEN];   //算法方案输入
	TS_U32 u32SlnInputType;                //输入格式类型，# 0: 640x384_rgba, 1: NV12
	TS_U32 u32SlnInShapeCHW[3];            //模型输入CHW形状, 如{3，384，640}

	TS_U32    enAffine;           //人脸特征识别是否使用仿射变换图作为输入
	ALG_SOLUTION_FILE_INFO_S  stSlnFileInfo[ALG_SOLUTION_NN_MAX_NUM]; 
}ALG_SOLUTION_INIT_S;

/*
 * @brief 加载txt中的NN文件和NN信息
 * @param[in]  filename,  txt filename
 * @param[out] config,  nn file info
 * @return 0:success, -1:fail
 */
int TS_ALG_NN_LoadSlnTxtInfo(const char *filename, ALG_SOLUTION_INIT_S *pInfo);

/**
 * @brief 通道扩展函数，1通道扩展为3或者4通道
 * @details
 *   1 ch -> 3 ch : a1, a2, a3 -> a1, a1, a1, a2, a2, a2, a3, a3, a3
 *   1 ch -> 4 ch : a1, a2, a3 -> a1, a1, a1, a1, a2, a2, a2, a2, a3, a3, a3, a3
 * @param[in]  pSrc, 输入的数据
 * @param[out] pDst, 输出的数据
 * @param[in] u32Len, 源数据大小w*h
 * @param[in] u32DstCh, 目标通道数
 * @return 0:success, -1:fail
 */
TS_S32 TS_ALG_ChanExpand_ACC(TS_U8 *pSrc, TS_U8 *pDst, TS_U32 u32Len, TS_U32 u32DstCh);

/**
 * @brief 通道压缩函数，3或4通道压缩为1通道
 * @details 
 * @comment
 *   3 ch -> 1 ch : a1, a1, a1, a2, a2, a2, a3, a3, a3 -> a1, a2, a3
 *   4 ch -> 1 ch : a1, a1, a1, a1, a2, a2, a2, a2, a3, a3, a3, a3 -> a1, a2, a3
 * @param[in]  pSrc, 输入的数据
 * @param[out] pDst, 输出的数据
 * @param[in] u32Len, 源数据大小w*h
 * @param[in] u32SrcCh, 源通道数
 * @return 0:success, -1:fail
 */
TS_S32 TS_ALG_ChanCompress_ACC(TS_U8 *pSrc, TS_U8 *pDst, TS_U32 u32Len, TS_U32 u32SrcCh);

/**
 * @brief 3通道转换为4通道
 * @param[in] pSrc, 输入rgb数据
 * @param[out] pDst, 输出rgba数据
 * @param[in] imgW, 输入数据宽度
 * @param[in] imgH, 输入数据高度
 * @return 0:success, -1:fail
 */
TS_S32 TS_ALG_HWC3ToHWC4_ACC(TS_U8 *pSrc, TS_U8 *pDst, TS_U32 imgW, TS_U32 imgH);

/**
 * @brief 4通道转换为3通道
 * @param[in] pSrc, 输入rgba数据
 * @param[out] pDst, 输出rgb数据
 * @param[in] imgW, 输入数据宽度
 * @param[in] imgH, 输入数据高度
 * @return 0:success, -1:fail
 */
TS_S32 TS_ALG_HWC4ToHWC3_ACC(TS_U8 *pSrc, TS_U8 *pDst, TS_U32 imgW, TS_U32 imgH);

/**
 * @brief 从RGB/RGBA图象的ROI区域获取其缩放图象
 * @param[in]  pBox, 原图ROI的归一化坐标值
 * @param[in]  pSrc, 输入原图
 * @param[out] pResult, 输出ROI缩放后的图像和区域信息
 * @param[in] extend_scale, ROI扩展系数
 * @param[in] extend, ROI扩展计算类别
 * @return 0:success, -1:fail
 */
int TS_ALG_IMG_GetROIResizeImg( ALG_IMG_BOX_S *pBox, ALG_IMAGE_S *pSrc, ALG_IMG_ROI_RESULT_S *pResult,float extend_scale, ALG_ROI_EXTEND_TYPE_E extend);

/**
 * @brief 从YUV大图象的ROI区域获取其缩放的RGBA/RGB/Gray图象
 * @param[in]  pBox, 原图ROI的归一化坐标值
 * @param[in]  pSrc, 输入原图
 * @param[out] pResult, 输出ROI缩放后的图像和区域信息
 * @param[in] extend_scale, ROI扩展系数
 * @param[in] extend, ROI扩展计算类别
 * @return 0:success, -1:fail
 */
int TS_ALG_IMG_YuvGetROIResizeImg( ALG_IMG_BOX_S *pBox, ALG_IMAGE_S *pSrc, ALG_IMG_ROI_RESULT_S *pResult, float extend_scale, ALG_ROI_EXTEND_TYPE_E extend);

/**
 * @brief 对YUV图象的ROI区域进行Y或UV缩放
 * @param[in]  pSrc, 输入原图
 * @param[out] pDst, 输出ROI缩放后的图像
 * @param[in]  srcW, 输入原图宽
 * @param[in]  srcH, 输入原图高
 * @param[in]  RoiW, ROI宽
 * @param[in]  RoiH, ROI高
 * @param[in]  dstW, 输出图宽
 * @param[in]  dstH, 输出图高
 * @param[in] channels, 需要缩放的通道数，Y为1，UV为2
 * @param[in] pTmp, 临时缓存，大小为输出图宽*高*2
 * @return 0:success, -1:fail
 */
int TS_ALG_ROIResize(const unsigned char* pSrc, unsigned char* pDst, int srcW, int srcH, int RoiW, int RoiH, int dstW, int dstH, int channels, unsigned char *pTmp);

/**
 * @brief 获取RGB图象ROI区域的缩放图象
 * @param[in]  pYuvImage, 输入的YUV原图
 * @param[out] pImage, 输出等比例缩放填充的RGBA图像
 * @param[out] pLetterBox, 填充像素信息
 * @return 0:success, -1:fail
 */
int TS_ALG_IMG_YuvLetterBox(const ALG_IMAGE_S *pYuvImage, const ALG_IMAGE_S *pImage, ALG_LETTERBOX_PARAM_S *pLetterBox);

/**
 * @brief 通过源大图获取仿射变化后的子图象
 * @param[in]  src, 原大图
 * @param[out] dst, 仿射变化后的ROI子图
 * @param[in] pointMaskland, 25个人脸关键点相对子图的坐标
 * @param[in] pointMaskland, 人脸关键点子图的ROI信息
 * @return 0:success, -1:fail
 */
int TS_ALG_IMG_GetAffineTransfImg(ALG_IMAGE_S* src,  ALG_IMAGE_S* dst, ALG_FLOAT_POINT_S *pointMaskland, ALG_SUB_IMAGE_S *subBoxMaskland);

/**
 * @brief Bin图片中绘制关键点
 * @param[in]  image,  图片
 * @param[in]  result, 关键点归一化坐标
 * @param[in]  pointsNum,  关键点数量
 * @param[out]  outpath,  save resutl file
 * @return 0:success, -1:fail
 */
int TS_ALG_DrawKeypoints_BIN(ALG_IMAGE_S *image, ALG_FLOAT_POINT_S *result, int pointsNum, const char *outpath, int colorR, int colorG, int colorB);


#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif

