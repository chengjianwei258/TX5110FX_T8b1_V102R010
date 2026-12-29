

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <sys/poll.h>
#include <sys/time.h>
#include <fcntl.h>
#include <errno.h>
#include <pthread.h>
#include <math.h>
#include <unistd.h>
#include <signal.h>
#include <sys/mman.h>
#include <stdbool.h>
#include <sys/ioctl.h>
#include <sys/prctl.h>


#include "sample_comm_base.h"
#include "sample_comm_util.h"
#include "sample_comm_sys.h"
#include "sample_comm_vi.h"
#include "sample_comm_isp.h"
#include "sample_comm_vpss.h"
#include "sample_comm_vo.h"

#include "mpi_hdmi.h"
#include "ts_lcd_tx.h"

#define SAMPLE_VO_DEF_VALUE (-1)
#define SAMPLE_VO_USE_DEFAULT_MIPI_TX 1

static int  g_vo_vdec_exit = 0;

/*******************************
* GLOBAL vars for mipi_tx
*******************************/





TS_S32 SAMPLE_COMM_VO_GetWH(VO_INTF_SYNC_E enIntfSync, TS_U32* pu32W, TS_U32* pu32H, TS_U32* pu32Frm)
{
    switch (enIntfSync)
    {
        case VO_OUTPUT_PAL       :
            *pu32W = 720;
            *pu32H = 576;
            *pu32Frm = 25;
            break;
        case VO_OUTPUT_NTSC      :
            *pu32W = 720;
            *pu32H = 480;
            *pu32Frm = 30;
            break;
        case VO_OUTPUT_1080P24   :
            *pu32W = 1920;
            *pu32H = 1080;
            *pu32Frm = 24;
            break;
        case VO_OUTPUT_1080P25   :
            *pu32W = 1920;
            *pu32H = 1080;
            *pu32Frm = 25;
            break;
        case VO_OUTPUT_1080P30   :
            *pu32W = 1920;
            *pu32H = 1080;
            *pu32Frm = 30;
            break;
        case VO_OUTPUT_720P50    :
            *pu32W = 1280;
            *pu32H = 720;
            *pu32Frm = 50;
            break;
        case VO_OUTPUT_720P60    :
            *pu32W = 1280;
            *pu32H = 720;
            *pu32Frm = 60;
            break;
        case VO_OUTPUT_1080I50   :
            *pu32W = 1920;
            *pu32H = 1080;
            *pu32Frm = 50;
            break;
        case VO_OUTPUT_1080I60   :
            *pu32W = 1920;
            *pu32H = 1080;
            *pu32Frm = 60;
            break;
        case VO_OUTPUT_1080P50   :
            *pu32W = 1920;
            *pu32H = 1080;
            *pu32Frm = 50;
            break;
        case VO_OUTPUT_1080P60   :
            *pu32W = 1920;
            *pu32H = 1080;
            *pu32Frm = 60;
            break;
        case VO_OUTPUT_576P50    :
            *pu32W = 720;
            *pu32H = 576;
            *pu32Frm = 50;
            break;
        case VO_OUTPUT_480P60    :
            *pu32W = 720;
            *pu32H = 480;
            *pu32Frm = 60;
            break;
        case VO_OUTPUT_800x600_60:
            *pu32W = 800;
            *pu32H = 600;
            *pu32Frm = 60;
            break;
        case VO_OUTPUT_1024x768_60:
            *pu32W = 1024;
            *pu32H = 768;
            *pu32Frm = 60;
            break;
        case VO_OUTPUT_1280x1024_60:
            *pu32W = 1280;
            *pu32H = 1024;
            *pu32Frm = 60;
            break;
        case VO_OUTPUT_1366x768_60:
            *pu32W = 1366;
            *pu32H = 768;
            *pu32Frm = 60;
            break;
        case VO_OUTPUT_1440x900_60:
            *pu32W = 1440;
            *pu32H = 900;
            *pu32Frm = 60;
            break;
        case VO_OUTPUT_1280x800_60:
            *pu32W = 1280;
            *pu32H = 800;
            *pu32Frm = 60;
            break;
        case VO_OUTPUT_1600x1200_60:
            *pu32W = 1600;
            *pu32H = 1200;
            *pu32Frm = 60;
            break;
        case VO_OUTPUT_1680x1050_60:
            *pu32W = 1680;
            *pu32H = 1050;
            *pu32Frm = 60;
            break;
        case VO_OUTPUT_1920x1200_60:
            *pu32W = 1920;
            *pu32H = 1200;
            *pu32Frm = 60;
            break;
        case VO_OUTPUT_640x480_60:
            *pu32W = 640;
            *pu32H = 480;
            *pu32Frm = 60;
            break;
        case VO_OUTPUT_960H_PAL:
            *pu32W = 960;
            *pu32H = 576;
            *pu32Frm = 50;
            break;
        case VO_OUTPUT_960H_NTSC:
            *pu32W = 960;
            *pu32H = 480;
            *pu32Frm = 60;
            break;
        case VO_OUTPUT_1920x2160_30:
            *pu32W = 1920;
            *pu32H = 2160;
            *pu32Frm = 30;
            break;
        case VO_OUTPUT_2560x1440_30:
            *pu32W = 2560;
            *pu32H = 1440;
            *pu32Frm = 30;
            break;
        case VO_OUTPUT_2560x1600_60:
            *pu32W = 2560;
            *pu32H = 1600;
            *pu32Frm = 60;
            break;
        case VO_OUTPUT_3840x2160_30    :
            *pu32W = 3840;
            *pu32H = 2160;
            *pu32Frm = 30;
            break;
        case VO_OUTPUT_3840x2160_60    :
            *pu32W = 3840;
            *pu32H = 2160;
            *pu32Frm = 60;
            break;
        case VO_OUTPUT_320x240_60    :
            *pu32W = 320;
            *pu32H = 240;
            *pu32Frm = 60;
            break;
        case VO_OUTPUT_320x240_50    :
            *pu32W = 320;
            *pu32H = 240;
            *pu32Frm = 50;
            break;
        case VO_OUTPUT_240x320_50    :
            *pu32W = 240;
            *pu32H = 320;
            *pu32Frm = 50;
            break;
        case VO_OUTPUT_240x320_60    :
            *pu32W = 240;
            *pu32H = 320;
            *pu32Frm = 60;
            break;
        case VO_OUTPUT_800x600_50    :
            *pu32W = 800;
            *pu32H = 600;
            *pu32Frm = 50;
            break;
        case VO_OUTPUT_720x1280_60    :
            *pu32W = 720;
            *pu32H = 1280;
            *pu32Frm = 60;
            break;
        case VO_OUTPUT_1080x1920_60    :
            *pu32W = 1080;
            *pu32H = 1920;
            *pu32Frm = 60;
            break;
        case VO_OUTPUT_7680x4320_30    :
            *pu32W = 7680;
            *pu32H = 4320;
            *pu32Frm = 30;
            break;
        case VO_OUTPUT_USER    :
            *pu32W = 720;
            *pu32H = 576;
            *pu32Frm = 25;
            break;
        case VO_OUTPUT_768P60:
	        *pu32W = 1280;
	        *pu32H = 768;
	        *pu32Frm = 60;
	        break;
        default:
            SAMPLE_PRT("vo enIntfSync %d not support!\n", enIntfSync);
            return TS_FAILURE;
    }


    return TS_SUCCESS;
}

TS_S32 SAMPLE_COMM_VO_StartDev(VO_DEV VoDev, VO_PUB_ATTR_S* pstPubAttr)
{
    TS_S32 s32Ret = TS_SUCCESS;

    s32Ret = TS_MPI_VO_SetPubAttr(VoDev, pstPubAttr);
    if (s32Ret != TS_SUCCESS)
    {
        SAMPLE_PRT("failed with %#x!\n", s32Ret);
        return TS_FAILURE;
    }

    s32Ret = TS_MPI_VO_Enable(VoDev);
    if (s32Ret != TS_SUCCESS)
    {
        SAMPLE_PRT("failed with %#x!\n", s32Ret);
        return TS_FAILURE;
    }

    return s32Ret;
}

TS_S32 SAMPLE_COMM_VO_StopDev(VO_DEV VoDev)
{
    TS_S32 s32Ret = TS_SUCCESS;

    s32Ret = TS_MPI_VO_Disable(VoDev);
    if (s32Ret != TS_SUCCESS)
    {
        SAMPLE_PRT("failed with %#x!\n", s32Ret);
        return TS_FAILURE;
    }

    return s32Ret;
}

TS_S32 SAMPLE_COMM_VO_StartLayer(VO_LAYER VoLayer, const VO_VIDEO_LAYER_ATTR_S* pstLayerAttr)
{
    TS_S32 s32Ret = TS_SUCCESS;

    s32Ret = TS_MPI_VO_SetVideoLayerAttr(VoLayer, pstLayerAttr);
    if (s32Ret != TS_SUCCESS)
    {
        SAMPLE_PRT("failed with %#x!\n", s32Ret);
        return TS_FAILURE;
    }

    s32Ret = TS_MPI_VO_EnableVideoLayer(VoLayer);
    if (s32Ret != TS_SUCCESS)
    {
        SAMPLE_PRT("failed with %#x!\n", s32Ret);
        return TS_FAILURE;
    }

    return s32Ret;
}

TS_S32 SAMPLE_COMM_VO_StopLayer(VO_LAYER VoLayer)
{
    TS_S32 s32Ret = TS_SUCCESS;

    s32Ret = TS_MPI_VO_DisableVideoLayer(VoLayer);
    if (s32Ret != TS_SUCCESS)
    {
        SAMPLE_PRT("failed with %#x!\n", s32Ret);
        return TS_FAILURE;
    }

    return s32Ret;
}

TS_S32 SAMPLE_COMM_VO_StartChn(VO_LAYER VoLayer, SAMPLE_VO_MODE_E enMode)
{
    TS_S32 i;
    TS_S32 s32Ret    = TS_SUCCESS;
    TS_U32 u32WndNum = 0;
    TS_U32 u32Square = 0;
    TS_U32 u32Row    = 0;
    TS_U32 u32Col    = 0;
    TS_U32 u32Width  = 0;
    TS_U32 u32Height = 0;
    VO_CHN_ATTR_S         stChnAttr;
    VO_VIDEO_LAYER_ATTR_S stLayerAttr;

    switch (enMode)
    {
        case VO_MODE_1MUX:
            u32WndNum = 1;
            u32Square = 1;
            break;
        case VO_MODE_2MUX:
            u32WndNum = 2;
            u32Square = 2;
            break;
		case VO_MODE_3MUX:
			u32WndNum = 3;
			u32Square = 2;
			break;
        case VO_MODE_4MUX:
            u32WndNum = 4;
            u32Square = 2;
            break;
        case VO_MODE_8MUX:
            u32WndNum = 8;
            u32Square = 3;
            break;
        case VO_MODE_9MUX:
            u32WndNum = 9;
            u32Square = 3;
            break;
        case VO_MODE_16MUX:
            u32WndNum = 16;
            u32Square = 4;
            break;
        case VO_MODE_25MUX:
            u32WndNum = 25;
            u32Square = 5;
            break;
        case VO_MODE_36MUX:
            u32WndNum = 36;
            u32Square = 6;
            break;
        case VO_MODE_49MUX:
            u32WndNum = 49;
            u32Square = 7;
            break;
        case VO_MODE_64MUX:
            u32WndNum = 64;
            u32Square = 8;
            break;
        case VO_MODE_2X4:
            u32WndNum = 8;
            u32Square = 3;
            u32Row    = 4;
            u32Col    = 2;
            break;
        default:
            SAMPLE_PRT("failed with %#x!\n", s32Ret);
            return TS_FAILURE;
    }

    s32Ret = TS_MPI_VO_GetVideoLayerAttr(VoLayer, &stLayerAttr);
    if (s32Ret != TS_SUCCESS)
    {
        SAMPLE_PRT("failed with %#x!\n", s32Ret);
        return TS_FAILURE;
    }
    u32Width  = stLayerAttr.stImageSize.u32Width;
    u32Height = stLayerAttr.stImageSize.u32Height;
    SAMPLE_PRT("u32Width:%d, u32Height:%d, u32Square:%d\n", u32Width, u32Height, u32Square);
    for (i = 0; i < u32WndNum; i++)
    {
        if( enMode == VO_MODE_1MUX  ||
            enMode == VO_MODE_2MUX  ||
            enMode == VO_MODE_3MUX  ||
            enMode == VO_MODE_4MUX  ||
            enMode == VO_MODE_8MUX  ||
            enMode == VO_MODE_9MUX  ||
            enMode == VO_MODE_16MUX ||
            enMode == VO_MODE_25MUX ||
            enMode == VO_MODE_36MUX ||
            enMode == VO_MODE_49MUX ||
            enMode == VO_MODE_64MUX )
        {
            stChnAttr.stRect.s32X       = ALIGN_DOWN((u32Width / u32Square) * (i % u32Square), 2);
            stChnAttr.stRect.s32Y       = ALIGN_DOWN((u32Height / u32Square) * (i / u32Square), 2);
            stChnAttr.stRect.u32Width   = ALIGN_DOWN(u32Width / u32Square, 2);
            stChnAttr.stRect.u32Height  = ALIGN_DOWN(u32Height / u32Square, 2);
            stChnAttr.u32Priority       = 0;
            stChnAttr.bDeflicker        = TS_FALSE;
        }
        else if(enMode == VO_MODE_2X4)
        {
            stChnAttr.stRect.s32X       = ALIGN_DOWN((u32Width / u32Col) * (i % u32Col), 2);
            stChnAttr.stRect.s32Y       = ALIGN_DOWN((u32Height / u32Row) * (i / u32Col), 2);
            stChnAttr.stRect.u32Width   = ALIGN_DOWN(u32Width / u32Col, 2);
            stChnAttr.stRect.u32Height  = ALIGN_DOWN(u32Height / u32Row, 2);
            stChnAttr.u32Priority       = 0;
            stChnAttr.bDeflicker        = TS_FALSE;
        }

        s32Ret = TS_MPI_VO_SetChnAttr(VoLayer, i, &stChnAttr);
        if (s32Ret != TS_SUCCESS)
        {
            printf("%s(%d):failed with %#x!\n", \
                   __FUNCTION__, __LINE__,  s32Ret);
            return TS_FAILURE;
        }

        s32Ret = TS_MPI_VO_EnableChn(VoLayer, i);
        if (s32Ret != TS_SUCCESS)
        {
            SAMPLE_PRT("failed with %#x!\n", s32Ret);
            return TS_FAILURE;
        }
    }

    return TS_SUCCESS;
}

TS_S32 SAMPLE_COMM_VO_StopChn(VO_LAYER VoLayer, SAMPLE_VO_MODE_E enMode)
{
    TS_S32 i;
    TS_S32 s32Ret    = TS_SUCCESS;
    TS_U32 u32WndNum = 0;

    switch (enMode)
    {
        case VO_MODE_1MUX:
        {
            u32WndNum = 1;
            break;
        }
        case VO_MODE_2MUX:
        {
            u32WndNum = 2;
            break;
        }
        case VO_MODE_3MUX:
        {
            u32WndNum = 3;
            break;
        }
		case VO_MODE_4MUX:
        {
            u32WndNum = 4;
            break;
        }
        case VO_MODE_8MUX:
        {
            u32WndNum = 8;
            break;
        }
        default:
            SAMPLE_PRT("failed with %#x!\n", s32Ret);
            return TS_FAILURE;
    }


    for (i = 0; i < u32WndNum; i++)
    {
        s32Ret = TS_MPI_VO_DisableChn(VoLayer, i);
        if (s32Ret != TS_SUCCESS)
        {
            SAMPLE_PRT("failed with %#x!\n", s32Ret);
            return TS_FAILURE;
        }
    }

    return s32Ret;
}

TS_VOID SAMPLE_COMM_VO_HdmiConvertSync(VO_INTF_SYNC_E enIntfSync,
    TS_HDMI_VIDEO_FMT_E *penVideoFmt)
{
    switch (enIntfSync)
    {
        case VO_OUTPUT_PAL:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_PAL;
            break;
        case VO_OUTPUT_NTSC:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_NTSC;
            break;
        case VO_OUTPUT_1080P24:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_1080P_24;
            break;
        case VO_OUTPUT_1080P25:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_1080P_25;
            break;
        case VO_OUTPUT_1080P30:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_1080P_30;
            break;
        case VO_OUTPUT_720P50:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_720P_50;
            break;
        case VO_OUTPUT_720P60:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_720P_60;
            break;
        case VO_OUTPUT_1080I50:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_1080i_50;
            break;
        case VO_OUTPUT_1080I60:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_1080i_60;
            break;
        case VO_OUTPUT_1080P50:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_1080P_50;
            break;
        case VO_OUTPUT_1080P60:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_1080P_60;
            break;
        case VO_OUTPUT_576P50:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_576P_50;
            break;
        case VO_OUTPUT_480P60:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_480P_60;
            break;
        case VO_OUTPUT_800x600_60:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_VESA_800X600_60;
            break;
        case VO_OUTPUT_1024x768_60:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_VESA_1024X768_60;
            break;
        case VO_OUTPUT_1280x1024_60:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_VESA_1280X1024_60;
            break;
        case VO_OUTPUT_1366x768_60:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_VESA_1366X768_60;
            break;
        case VO_OUTPUT_1440x900_60:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_VESA_1440X900_60;
            break;
        case VO_OUTPUT_1280x800_60:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_VESA_1280X800_60;
            break;
        case VO_OUTPUT_1920x2160_30:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_1920x2160_30;
            break;
        case VO_OUTPUT_1600x1200_60:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_VESA_1600X1200_60;
            break;
        case VO_OUTPUT_1920x1200_60:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_VESA_1920X1200_60;
            break;
        case VO_OUTPUT_2560x1440_30:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_2560x1440_30;
            break;
        case VO_OUTPUT_2560x1600_60:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_2560x1600_60;
            break;
        case VO_OUTPUT_3840x2160_30:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_3840X2160P_30;
            break;
        case VO_OUTPUT_3840x2160_60:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_3840X2160P_60;
        break;
        default:
            *penVideoFmt = TS_HDMI_VIDEO_FMT_1080P_60;
            break;
    }

    return;
}



TS_S32 SAMPLE_COMM_VO_HdmiStart(VO_INTF_SYNC_E enIntfSync)
{
    TS_HDMI_ATTR_S      stAttr;
    TS_HDMI_VIDEO_FMT_E enVideoFmt;
    TS_HDMI_ID_E        enHdmiId    = TS_HDMI_ID_0;

    SAMPLE_COMM_VO_HdmiConvertSync(enIntfSync, &enVideoFmt);

    CHECK_RET(TS_MPI_HDMI_Init(), "TS_MPI_HDMI_Init");
    CHECK_RET(TS_MPI_HDMI_Open(enHdmiId), "TS_MPI_HDMI_Open");
    CHECK_RET(TS_MPI_HDMI_GetAttr(enHdmiId, &stAttr), "TS_MPI_HDMI_GetAttr");
    stAttr.bEnableHdmi           = TS_TRUE;
    stAttr.bEnableVideo          = TS_TRUE;
    stAttr.enVideoFmt            = enVideoFmt;
    stAttr.enVidOutMode          = TS_HDMI_VIDEO_MODE_YCBCR444;
    stAttr.enDeepColorMode       = TS_HDMI_DEEP_COLOR_24BIT;
    stAttr.bxvYCCMode            = TS_FALSE;
    stAttr.enOutCscQuantization  = HDMI_QUANTIZATION_LIMITED_RANGE;

    stAttr.bEnableAudio          = TS_FALSE;
    stAttr.enSoundIntf           = TS_HDMI_SND_INTERFACE_I2S;
    stAttr.bIsMultiChannel       = TS_FALSE;

    stAttr.enBitDepth            = TS_HDMI_BIT_DEPTH_16;

    stAttr.bEnableAviInfoFrame   = TS_TRUE;
    stAttr.bEnableAudInfoFrame   = TS_TRUE;
    stAttr.bEnableSpdInfoFrame   = TS_FALSE;
    stAttr.bEnableMpegInfoFrame  = TS_FALSE;

    stAttr.bDebugFlag            = TS_FALSE;
    stAttr.bHDCPEnable           = TS_FALSE;

    stAttr.b3DEnable             = TS_FALSE;
    stAttr.enDefaultMode         = TS_HDMI_FORCE_HDMI;

    CHECK_RET(TS_MPI_HDMI_SetAttr(enHdmiId, &stAttr), "TS_MPI_HDMI_SetAttr");
    CHECK_RET(TS_MPI_HDMI_Start(enHdmiId), "TS_MPI_HDMI_Start");

    return TS_SUCCESS;
}

/*
* Name : SAMPLE_COMM_VO_HdmiStartByDyRg
* Desc : Another function to start hdmi, according to video's dynamic range.
*/
TS_S32 SAMPLE_COMM_VO_HdmiStartByDyRg(VO_INTF_SYNC_E enIntfSync, DYNAMIC_RANGE_E enDyRg)
{
    TS_HDMI_ATTR_S          stAttr;
    TS_HDMI_VIDEO_FMT_E     enVideoFmt;
    TS_HDMI_ID_E            enHdmiId    = TS_HDMI_ID_0;

    SAMPLE_COMM_VO_HdmiConvertSync(enIntfSync, &enVideoFmt);

    CHECK_RET(TS_MPI_HDMI_Init(), "TS_MPI_HDMI_Init");
    CHECK_RET(TS_MPI_HDMI_Open(enHdmiId), "TS_MPI_HDMI_Open");
    CHECK_RET(TS_MPI_HDMI_GetAttr(enHdmiId, &stAttr), "TS_MPI_HDMI_GetAttr");
    stAttr.bEnableHdmi           = TS_TRUE;
    stAttr.bEnableVideo          = TS_TRUE;
    stAttr.enVideoFmt            = enVideoFmt;
    stAttr.enVidOutMode          = TS_HDMI_VIDEO_MODE_YCBCR444;
    switch(enDyRg)
    {
        case DYNAMIC_RANGE_SDR8:
            stAttr.enDeepColorMode = TS_HDMI_DEEP_COLOR_24BIT;
            break;
        case DYNAMIC_RANGE_HDR10:
            stAttr.enVidOutMode    = TS_HDMI_VIDEO_MODE_YCBCR422;
            break;
        default:
            stAttr.enDeepColorMode = TS_HDMI_DEEP_COLOR_24BIT;
            break;
    }
    stAttr.bxvYCCMode            = TS_FALSE;
    stAttr.enOutCscQuantization  = HDMI_QUANTIZATION_LIMITED_RANGE;

    stAttr.bEnableAudio          = TS_FALSE;
    stAttr.enSoundIntf           = TS_HDMI_SND_INTERFACE_I2S;
    stAttr.bIsMultiChannel       = TS_FALSE;

    stAttr.enBitDepth            = TS_HDMI_BIT_DEPTH_16;

    stAttr.bEnableAviInfoFrame   = TS_TRUE;
    stAttr.bEnableAudInfoFrame   = TS_TRUE;
    stAttr.bEnableSpdInfoFrame   = TS_FALSE;
    stAttr.bEnableMpegInfoFrame  = TS_FALSE;

    stAttr.bDebugFlag            = TS_FALSE;
    stAttr.bHDCPEnable           = TS_FALSE;

    stAttr.b3DEnable             = TS_FALSE;
    stAttr.enDefaultMode         = TS_HDMI_FORCE_HDMI;

    CHECK_RET(TS_MPI_HDMI_SetAttr(enHdmiId, &stAttr), "TS_MPI_HDMI_SetAttr");
    CHECK_RET(TS_MPI_HDMI_Start(enHdmiId), "TS_MPI_HDMI_Start");

    return TS_SUCCESS;
}


TS_S32 SAMPLE_COMM_VO_HdmiStop(TS_VOID)
{
    TS_HDMI_ID_E enHdmiId = TS_HDMI_ID_0;

    TS_MPI_HDMI_Stop(enHdmiId);
    TS_MPI_HDMI_Close(enHdmiId);
    TS_MPI_HDMI_DeInit();

    return TS_SUCCESS;
}

void SAMPLE_COMM_VO_StartMipiTx(VO_INTF_SYNC_E enVoIntfSync);

VO_PUB_ATTR_S PUB_ATTR_1080P = {
	enIntfSync:VO_OUTPUT_1080I60,
	format:VO_FORMAT_NV12,
};

VO_PUB_ATTR_S PUB_ATTR_3840x2160 = {
	enIntfSync:VO_OUTPUT_3840x2160_30,
	format:VO_FORMAT_NV12,
};

TS_S32 SAMPLE_COMM_VO_GetPubAttr(SAMPLE_SNS_TYPE_E enSnsType, VO_PUB_ATTR_S *pstViDevAttr)
{
    switch (enSnsType)
    {
        case EVB_SENSOR:
        case EVB_SENSOR_2MP:
            memcpy(pstViDevAttr, &PUB_ATTR_1080P, sizeof(VO_PUB_ATTR_S));
            break;
        case EVB_SENSOR_4K:
            memcpy(pstViDevAttr, &PUB_ATTR_3840x2160, sizeof(VO_PUB_ATTR_S));
            break;

        default:
            memcpy(pstViDevAttr, &PUB_ATTR_1080P, sizeof(VO_PUB_ATTR_S));
			break;
    }

    return TS_SUCCESS;
}

/*
* Name : SAMPLE_COMM_VO_GetDefConfig
* Desc : An instance of SAMPLE_VO_CONFIG_S, which allows you to use vo immediately.
*/
TS_S32 SAMPLE_COMM_VO_GetDefConfig(SAMPLE_VO_CONFIG_S *pstVoConfig)
{
    RECT_S  stDefDispRect  = {0, 0, 1920, 1080};
    SIZE_S  stDefImageSize = {1920, 1080};
    if(NULL == pstVoConfig)
    {
        SAMPLE_PRT("Error:argument can not be NULL\n");
        return TS_FAILURE;
    }

    pstVoConfig->VoDev             = SAMPLE_VO_DEV_UHD;

	pstVoConfig->enVoIntfType = VO_INTF_HDMI;
    pstVoConfig->enIntfSync        = VO_OUTPUT_1080P60;
    pstVoConfig->u32BgColor        = COLOR_RGB_BLUE;
    pstVoConfig->enPixFormat       = PIXEL_FORMAT_YVU_SEMIPLANAR_420;
    pstVoConfig->stDispRect        = stDefDispRect;
    pstVoConfig->stImageSize       = stDefImageSize;
    pstVoConfig->enVoPartMode      = VO_PART_MODE_SINGLE;
    pstVoConfig->u32DisBufLen      = 3;
    pstVoConfig->enDstDynamicRange = DYNAMIC_RANGE_SDR8;
    pstVoConfig->enVoMode          = VO_MODE_1MUX;

	if (SENSOR0_TYPE == EVB_SENSOR || SENSOR0_TYPE == EVB_SENSOR_2MP)
		pstVoConfig->enPixFormat       = PIXEL_FORMAT_NV_12;

    return TS_SUCCESS;
}

TS_S32 SAMPLE_COMM_VO_StartVO(SAMPLE_VO_CONFIG_S *pstVoConfig)
{
    RECT_S                 stDefDispRect  = {0, 0, 1920, 1080};
    SIZE_S                 stDefImageSize = {1920, 1080};

    /*******************************************
    * VO device VoDev# information declaration.
    ********************************************/
    VO_DEV                 VoDev          = 0;
    VO_LAYER               VoLayer        = 0;
    SAMPLE_VO_MODE_E       enVoMode       = 0;
    VO_INTF_TYPE_E         enVoIntfType   = VO_INTF_LCD;
    VO_INTF_SYNC_E         enIntfSync     = VO_OUTPUT_1080P30;
    DYNAMIC_RANGE_E        enDstDyRg      = DYNAMIC_RANGE_SDR8;
    //VO_PART_MODE_E         enVoPartMode   = VO_PART_MODE_SINGLE;
    VO_PUB_ATTR_S          stVoPubAttr    = {0};
    VO_VIDEO_LAYER_ATTR_S  stLayerAttr    = {0};
    VO_CSC_S               stVideoCSC     = {0};
    TS_S32                 s32Ret         = TS_SUCCESS;

    if (NULL == pstVoConfig)
    {
        SAMPLE_PRT("Error:argument can not be NULL\n");
        return TS_FAILURE;
    }
    
    VoDev          = pstVoConfig->VoDev;
    VoLayer        = pstVoConfig->VoLayer;
	enVoIntfType   = pstVoConfig->enVoIntfType;
    enVoMode       = pstVoConfig->enVoMode;
    enDstDyRg      = pstVoConfig->enDstDynamicRange;


    /******************************
    * Start hdmi device.
    * Note : do this after vo device started.
    ********************************/
    if(VO_INTF_HDMI & enVoIntfType)
    {
        SAMPLE_COMM_VO_HdmiStartByDyRg(enIntfSync, enDstDyRg);
    }

    /******************************
    * Start mipi_tx device.
    * Note : do this after vo device started.
    ********************************/
    if(VO_INTF_MIPI & enVoIntfType)
    {
        SAMPLE_COMM_VO_StartMipiTx(enIntfSync);
    }

    /********************************
    * Set and start VO device VoDev .
    *********************************/
    s32Ret = TS_MPI_VO_Enable(VoDev);
    if (s32Ret != TS_SUCCESS)
    {
        SAMPLE_PRT("failed with %#x!\n", s32Ret);
        return TS_FAILURE;
    }

    /******************************
    * Set and start layer VoDev#.
    ********************************/

    s32Ret = SAMPLE_COMM_VO_GetWH(stVoPubAttr.enIntfSync,
                                  &stLayerAttr.stDispRect.u32Width, &stLayerAttr.stDispRect.u32Height,
                                  &stLayerAttr.u32DispFrmRt);
    if (TS_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("SAMPLE_COMM_VO_GetWH failed!\n");
        SAMPLE_COMM_VO_StopDev(VoDev);
        return s32Ret;
    }
    stLayerAttr.bClusterMode     = TS_FALSE;
    stLayerAttr.enPixFormat       = pstVoConfig->enPixFormat;

    stLayerAttr.stDispRect.s32X = 0;
    stLayerAttr.stDispRect.s32Y = 0;
	stLayerAttr.u8Depth = 3;

    /******************************
    // Set display rectangle if changed.
    ********************************/
    if (0 != memcmp(&pstVoConfig->stDispRect, &stDefDispRect, sizeof(RECT_S)))
    {
        stLayerAttr.stDispRect = pstVoConfig->stDispRect;
    }

    stLayerAttr.stImageSize.u32Width  = stLayerAttr.stDispRect.u32Width;
    stLayerAttr.stImageSize.u32Height = stLayerAttr.stDispRect.u32Height;

    /******************************
    //Set image size if changed.
    ********************************/
    if (0 != memcmp(&pstVoConfig->stImageSize, &stDefImageSize, sizeof(SIZE_S)))
    {
        stLayerAttr.stImageSize = pstVoConfig->stImageSize;
    }
    stLayerAttr.enDstDynamicRange     = pstVoConfig->enDstDynamicRange;

    if (pstVoConfig->u32DisBufLen)
    {
        s32Ret = TS_MPI_VO_SetDisplayBufLen(VoLayer, pstVoConfig->u32DisBufLen);
        if (TS_SUCCESS != s32Ret)
        {
            SAMPLE_PRT("TS_MPI_VO_SetDisplayBufLen failed with %#x!\n",s32Ret);
            SAMPLE_COMM_VO_StopDev(VoDev);
            return s32Ret;
        }
    }

    s32Ret = SAMPLE_COMM_VO_StartLayer(VoLayer, &stLayerAttr);
    if (TS_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("SAMPLE_COMM_VO_Start video layer failed!\n");
        SAMPLE_COMM_VO_StopDev(VoDev);
        return s32Ret;
    }

    if(VO_INTF_MIPI == enVoIntfType)
    {
        s32Ret = TS_MPI_VO_GetVideoLayerCSC(VoLayer, &stVideoCSC);
        if (TS_SUCCESS != s32Ret)
        {
            SAMPLE_PRT("TS_MPI_VO_GetVideoLayerCSC failed!\n");
            SAMPLE_COMM_VO_StopDev(VoDev);
            return s32Ret;
        }
        stVideoCSC.enCscMatrix =VO_CSC_MATRIX_BT709_TO_RGB_PC;
        s32Ret = TS_MPI_VO_SetVideoLayerCSC(VoLayer, &stVideoCSC);
        if (TS_SUCCESS != s32Ret)
        {
            SAMPLE_PRT("TS_MPI_VO_SetVideoLayerCSC failed!\n");
            SAMPLE_COMM_VO_StopDev(VoDev);
            return s32Ret;
        }
    }

    /******************************
    * start vo channels.
    ********************************/
    s32Ret = SAMPLE_COMM_VO_StartChn(VoLayer, enVoMode);
    if (TS_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("SAMPLE_COMM_VO_StartChn failed!\n");
        SAMPLE_COMM_VO_StopLayer(VoLayer);
        SAMPLE_COMM_VO_StopDev(VoDev);
        return s32Ret;
    }

    return TS_SUCCESS;
}

TS_S32 SAMPLE_COMM_VO_StopVO(SAMPLE_VO_CONFIG_S *pstVoConfig)
{
    VO_DEV                VoDev     = 0;
    VO_LAYER              VoLayer   = 0;
    SAMPLE_VO_MODE_E      enVoMode  = VO_MODE_BUTT;

    if (NULL == pstVoConfig)
    {
        SAMPLE_PRT("Error:argument can not be NULL\n");
        return TS_FAILURE;
    }

    VoDev     = pstVoConfig->VoDev;
    VoLayer   = pstVoConfig->VoDev;
    enVoMode  = pstVoConfig->enVoMode;

    if(VO_INTF_HDMI & pstVoConfig->enVoIntfType)
    {
        SAMPLE_COMM_VO_HdmiStop();
    }
    SAMPLE_COMM_VO_StopChn(VoLayer, enVoMode);
    SAMPLE_COMM_VO_StopLayer(VoLayer);
    SAMPLE_COMM_VO_StopDev(VoDev);

    return TS_SUCCESS;
}

TS_S32 SAMPLE_COMM_VO_GetDefLayerConfig(SAMPLE_COMM_VO_LAYER_CONFIG_S * pstVoLayerConfig)
{

    RECT_S  stDefDispRect  = {0, 0, 1920, 1080};
    SIZE_S  stDefImageSize = {1920, 1080};

    if (NULL == pstVoLayerConfig)
    {
        SAMPLE_PRT("Error:argument can not be NULL\n");
        return TS_FAILURE;
    }
    pstVoLayerConfig->VoLayer        = SAMPLE_VO_LAYER_VHD2;
    pstVoLayerConfig->enIntfSync     = VO_OUTPUT_1080P30;
    pstVoLayerConfig->stDispRect     = stDefDispRect;
    pstVoLayerConfig->stImageSize    = stDefImageSize;
    pstVoLayerConfig->enPixFormat    = PIXEL_FORMAT_YVU_SEMIPLANAR_420;
    pstVoLayerConfig->u32DisBufLen   = 3;
    pstVoLayerConfig->enVoMode       = VO_MODE_1MUX;

    return TS_SUCCESS;
}

TS_S32 SAMPLE_COMM_VO_StartLayerChn(SAMPLE_COMM_VO_LAYER_CONFIG_S * pstVoLayerConfig)
{
    RECT_S                  stDefDispRect     = {0, 0, 1920, 1080};
    SIZE_S                  stDefImageSize    = {1920, 1080};
    VO_LAYER                VoLayer           = 0;
    VO_INTF_SYNC_E          enIntfSync        = VO_OUTPUT_1080P30;
    SAMPLE_VO_MODE_E        enVoMode          = VO_MODE_BUTT;
    TS_S32                  s32Ret            = TS_SUCCESS;
    VO_VIDEO_LAYER_ATTR_S   stLayerAttr;
    TS_U32                  u32Frmt, u32Width, u32Height;

    if (NULL == pstVoLayerConfig)
    {
        SAMPLE_PRT("Error:argument can not be NULL\n");
        return TS_FAILURE;
    }

    VoLayer           = pstVoLayerConfig->VoLayer;
    enIntfSync        = pstVoLayerConfig->enIntfSync;
    enVoMode          = pstVoLayerConfig->enVoMode;

    /******************************
    * start vo layer.
    ********************************/
    s32Ret = SAMPLE_COMM_VO_GetWH(enIntfSync, &u32Width, &u32Height, &u32Frmt);
    if (TS_SUCCESS != s32Ret)
    {
        printf("Can not get synchronization information!\n");
        return TS_FAILURE;
    }

    stLayerAttr.stDispRect.s32X       = 0;
    stLayerAttr.stDispRect.s32Y       = 0;
    stLayerAttr.stDispRect.u32Width   = u32Width;
    stLayerAttr.stDispRect.u32Height  = u32Height;
    stLayerAttr.stImageSize.u32Width  = u32Width;
    stLayerAttr.stImageSize.u32Height = u32Height;
    stLayerAttr.u32DispFrmRt          = u32Frmt;
    stLayerAttr.bClusterMode          = TS_FALSE;
    stLayerAttr.enDstDynamicRange     = DYNAMIC_RANGE_SDR8;

    stLayerAttr.enPixFormat           = pstVoLayerConfig->enPixFormat;

    stLayerAttr.stDispRect.s32X = 0;
    stLayerAttr.stDispRect.s32Y = 0;
    /******************************
    // Set display rectangle if changed.
    ********************************/
    if (0 != memcmp(&pstVoLayerConfig->stDispRect, &stDefDispRect, sizeof(RECT_S)))
    {
        stLayerAttr.stDispRect = pstVoLayerConfig->stDispRect;
    }
    stLayerAttr.stImageSize.u32Width  = stLayerAttr.stDispRect.u32Width;
    stLayerAttr.stImageSize.u32Height = stLayerAttr.stDispRect.u32Height;

    stLayerAttr.stImageSize.u32Width  = stLayerAttr.stDispRect.u32Width;
    stLayerAttr.stImageSize.u32Height = stLayerAttr.stDispRect.u32Height;
	stLayerAttr.u8Depth = 3;

    /******************************
    //Set image size if changed.
    ********************************/
    if (0 != memcmp(&pstVoLayerConfig->stImageSize, &stDefImageSize, sizeof(SIZE_S)))
    {
        stLayerAttr.stImageSize = pstVoLayerConfig->stImageSize;
    }
    stLayerAttr.enDstDynamicRange     = pstVoLayerConfig->enDstDynamicRange;

    if (pstVoLayerConfig->u32DisBufLen)
    {
        s32Ret = TS_MPI_VO_SetDisplayBufLen(VoLayer, pstVoLayerConfig->u32DisBufLen);
        if (TS_SUCCESS != s32Ret)
        {
            SAMPLE_PRT("TS_MPI_VO_SetDisplayBufLen failed with %#x!\n",s32Ret);
            return s32Ret;
        }
    }

    s32Ret = SAMPLE_COMM_VO_StartLayer(VoLayer, &stLayerAttr);
    if (TS_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("SAMPLE_COMM_VO_Start video layer failed!\n");
        return s32Ret;
    }

    /******************************
    * start vo channels.
    ********************************/
    s32Ret = SAMPLE_COMM_VO_StartChn(VoLayer, enVoMode);
    if (TS_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("SAMPLE_COMM_VO_StartChn failed!\n");
        SAMPLE_COMM_VO_StopLayer(VoLayer);
        return s32Ret;
    }
    return s32Ret;
}

TS_S32 SAMPLE_COMM_VO_StopLayerChn(SAMPLE_COMM_VO_LAYER_CONFIG_S * pstVoLayerConfig)
{
    VO_LAYER              VoLayer   = 0;
    SAMPLE_VO_MODE_E      enVoMode  = VO_MODE_BUTT;

    if (NULL == pstVoLayerConfig)
    {
        SAMPLE_PRT("Error:argument can not be NULL\n");
        return TS_FAILURE;
    }

    VoLayer   = pstVoLayerConfig->VoLayer;
    enVoMode  = pstVoLayerConfig->enVoMode;

    SAMPLE_COMM_VO_StopChn(VoLayer, enVoMode);
    SAMPLE_COMM_VO_StopLayer(VoLayer);

    return TS_SUCCESS;
}

TS_VOID SAMPLE_COMM_VO_Exit(void)
{
    TS_S32 i=0, j=0;

    for (i=0; i < VO_MAX_LAYER_NUM; i++)
    {
        for (j=0; j<VO_MAX_CHN_NUM; j++)
        {
            TS_MPI_VO_DisableChn(i, j);
        }
    }

    for (i = 0; i < VO_MAX_LAYER_NUM; i++)
    {
        TS_MPI_VO_DisableVideoLayer(i);
    }

    for (i = 0; i < VO_MAX_DEV_NUM; i++)
    {
        TS_MPI_VO_Disable(i);
    }
}

/*
* Name: SAMPLE_COMM_VO_StartMipiTx
* Desc: start mipi_tx units.
*/
void SAMPLE_COMM_VO_StartMipiTx(VO_INTF_SYNC_E enVoIntfSync)
{
    return ;
}

/*
* Name:     SAMPLE_COMM_VO_SetSceenParam
* Desc:     screen param setting for dt53, support mipi and rgb.
* Input:    screen_type
* Output:   TS_SUCCESS
*/
TS_S32 SAMPLE_COMM_VO_SetSceenParam(SAMPLE_VO_SCREEB_TYPE_E screen_type)
{
    TS_S32  s32Ret = TS_SUCCESS;
    VO_PUB_ATTR_S voDevAttr = {0};  
    memset(&voDevAttr, 0x00, sizeof(VO_PUB_ATTR_S));
    s32Ret = TS_MPI_VO_GetPubAttr(SAMPLE_VO_DEV_UHD, &voDevAttr);
    if (TS_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("vo dev get pub failed. s32Ret: 0x%x !\n", s32Ret);
        return TS_FAILURE;
    }

    if(VO_SCREEN_TYPE_MIPI == screen_type )
    {
        SAMPLE_PRT("find VO_SCREEN_TYPE_MIPI, mipi screen param setting ...\n");  

        voDevAttr.enIntfType = VO_INTF_MIPI;
        voDevAttr.enIntfSync = VO_OUTPUT_1080x1920_60;
    
        // mipi stSyncInfo 屏参设置
        voDevAttr.stSyncInfo.pixelclock = 76923077;
        voDevAttr.stSyncInfo.u16Hact = 1080;
        voDevAttr.stSyncInfo.u16Hbb = 262;
        voDevAttr.stSyncInfo.u16Hfb = 80;
        voDevAttr.stSyncInfo.u16Hpw = 10;
    
        voDevAttr.stSyncInfo.u16Vact = 1920;
        voDevAttr.stSyncInfo.u16Vbb = 15;
        voDevAttr.stSyncInfo.u16Vfb = 8;
        voDevAttr.stSyncInfo.u16Vpw = 5;
		voDevAttr.stSyncInfo.u8Mode = 1;
		voDevAttr.stUserInfo.enPolarityInfo.hsyncPolarity = TS_POLARITY_ACTIVE_HIGH;
		voDevAttr.stUserInfo.enPolarityInfo.vsyncPolarity = TS_POLARITY_ACTIVE_HIGH;
		voDevAttr.stUserInfo.enPolarityInfo.dePolarity = TS_POLARITY_ACTIVE_HIGH;

		voDevAttr.stUserInfo.stDelay.prepare = 5;
		voDevAttr.stUserInfo.stDelay.reset = 1;
		voDevAttr.stUserInfo.stDelay.init = 8;
		voDevAttr.stUserInfo.stDelay.enable = 120;
		voDevAttr.stUserInfo.stDelay.disable = 10;
		voDevAttr.stUserInfo.stDelay.unPrepare = 5;

		voDevAttr.stUserInfo.stPhySize.widthMm = 68;
		voDevAttr.stUserInfo.stPhySize.heightMm = 121;

		voDevAttr.stUserInfo.stMipiCfg.laneNum = 4;
		voDevAttr.stUserInfo.stMipiCfg.format = TS_MIPI_DSI_FMT_RGB888;
		voDevAttr.stUserInfo.stMipiCfg.forceLaneSpeed = TS_PANEL_SET_LANE_SPEED(1000);
		voDevAttr.stUserInfo.stMipiCfg.modeFlags = TS_MIPI_DSI_MODE_VIDEO | TS_MIPI_DSI_MODE_VIDEO_BURST |
			TS_MIPI_DSI_MODE_LPM | TS_MIPI_DSI_MODE_EOT_PACKET;
        s32Ret = TS_MPI_VO_SetPubAttr(SAMPLE_VO_DEV_UHD, &voDevAttr);
        if (TS_SUCCESS != s32Ret)
        {         
            SAMPLE_PRT("TS_MPI_VO_SetPubAttr failed, s32Ret: 0x%x !\n", s32Ret);  
            return TS_FAILURE;
        }
    }
    else if(VO_SCREEN_TYPE_RGB == screen_type )
    {

    }
    else if(VO_SCREEN_TYPE_SPI == screen_type )
    {
    	SAMPLE_PRT("find VO_SCREEN_TYPE_SPI, reg iomux config ...\n");
		voDevAttr.enIntfType = VO_INTF_LCD_16BIT;
		voDevAttr.enIntfSync = VO_OUTPUT_240x320_60;

		voDevAttr.stSyncInfo.pixelclock = 68757120;
		voDevAttr.stSyncInfo.u16Hact = 240;
		voDevAttr.stSyncInfo.u16Hbb = 2;
		voDevAttr.stSyncInfo.u16Hfb = 2;
		voDevAttr.stSyncInfo.u16Hpw = 2;
	
		voDevAttr.stSyncInfo.u16Vact = 320;
		voDevAttr.stSyncInfo.u16Vbb = 2;
		voDevAttr.stSyncInfo.u16Vfb = 2;
		voDevAttr.stSyncInfo.u16Vpw = 2;
		voDevAttr.stSyncInfo.u8Mode = 1;
		voDevAttr.stUserInfo.enPolarityInfo.hsyncPolarity = TS_POLARITY_ACTIVE_HIGH;
		voDevAttr.stUserInfo.enPolarityInfo.vsyncPolarity = TS_POLARITY_ACTIVE_LOW;
		
		voDevAttr.stUserInfo.stDelay.prepare = 5;
		voDevAttr.stUserInfo.stDelay.reset = 1;
		voDevAttr.stUserInfo.stDelay.init = 120;
		voDevAttr.stUserInfo.stDelay.enable = 120;
		voDevAttr.stUserInfo.stDelay.disable = 10;
		voDevAttr.stUserInfo.stDelay.unPrepare = 5;
		s32Ret = TS_MPI_VO_SetPubAttr(SAMPLE_VO_DEV_UHD, &voDevAttr);
		if (TS_SUCCESS != s32Ret)
		{		  
			SAMPLE_PRT("TS_MPI_VO_SetPubAttr failed, s32Ret: 0x%x !\n", s32Ret);  
			return TS_FAILURE;
		}
        
    }
    else
    {
        SAMPLE_PRT("unknow screen_type:%d!\n", screen_type); 
        return TS_FAILURE;
    }

    return TS_SUCCESS;
}



static TS_VOID * SAMPLE_VO_VDEC_Thread_SendStream(TS_VOID *pArgs)
{
    VDEC_THREAD_PARAM_S *pstVdecThreadParam =(VDEC_THREAD_PARAM_S *)pArgs;
    TS_BOOL bEndOfStream = TS_FALSE;
    TS_S32 s32UsedBytes = 0, s32ReadLen = 0;
    FILE *fpStrm=NULL;
    TS_U8 *pu8Buf = NULL;
    VDEC_STREAM_S stStream;
    TS_BOOL bFindStart, bFindEnd;
    TS_U64 u64PTS = 0;
    TS_U32 u32Len, u32Start;
    TS_S32 s32Ret = TS_FALSE,  i = 0;
    TS_CHAR cStreamFile[256];
	
	pthread_detach(pthread_self());

    prctl(PR_SET_NAME, "VideoSendStream", 0,0,0);
    snprintf(cStreamFile, sizeof(cStreamFile), "%s/%s", pstVdecThreadParam->cFilePath,pstVdecThreadParam->cFileName); 
    if(cStreamFile != 0)
    {
        fpStrm = fopen(cStreamFile, "rb");
        if(fpStrm == NULL)
        {
            SAMPLE_PRT("chn %d can't open file %s in send stream thread!\n", pstVdecThreadParam->s32ChnId, cStreamFile);
            return (TS_VOID *)(TS_FAILURE);
        }
    }
    printf("\n \033[0;36m chn %d, stream file:%s, userbufsize: %d \033[0;39m\n", pstVdecThreadParam->s32ChnId,
        pstVdecThreadParam->cFileName, pstVdecThreadParam->s32MinBufSize);

    pu8Buf = malloc(pstVdecThreadParam->s32MinBufSize);
    if(pu8Buf == NULL)
    {
        SAMPLE_PRT("chn %d can't alloc %d in send stream thread!\n", pstVdecThreadParam->s32ChnId, pstVdecThreadParam->s32MinBufSize);
        fclose(fpStrm);
        return (TS_VOID *)(TS_FAILURE);
    }
    fflush(stdout);

    u64PTS = pstVdecThreadParam->u64PtsInit;
    while (1)
    {
        if(g_vo_vdec_exit == 1)
        {
            SAMPLE_PRT("thread SAMPLE_VO_VDEC_SendStream exit now!\n");
            break;
        }

        if (pstVdecThreadParam->eThreadCtrl == THREAD_CTRL_STOP)
        {
            break;
        }
        else if (pstVdecThreadParam->eThreadCtrl == THREAD_CTRL_PAUSE)
        {
            sleep(1);
            continue;
        }

        bEndOfStream = TS_FALSE;
        bFindStart   = TS_FALSE;
        bFindEnd     = TS_FALSE;
        u32Start     = 0;
        fseek(fpStrm, s32UsedBytes, SEEK_SET);
        s32ReadLen = fread(pu8Buf, 1, pstVdecThreadParam->s32MinBufSize, fpStrm);
        // printf("## s32ReadLen = %d\n", s32ReadLen);

        if (s32ReadLen < pstVdecThreadParam->s32MinBufSize)
        {
            if (pstVdecThreadParam->bCircleSend == TS_TRUE)
            {
                memset(&stStream, 0, sizeof(VDEC_STREAM_S) );
                stStream.bEndOfStream = TS_TRUE;
                s32UsedBytes = 0;
                fseek(fpStrm, 0, SEEK_SET);
                s32ReadLen = fread(pu8Buf, 1, pstVdecThreadParam->s32MinBufSize, fpStrm);
		    }else{
                 printf("\n\n####### exit?????? size %d\n\n", stStream.u32Len);
                break;
            }
        }


        if (pstVdecThreadParam->s32StreamMode==VIDEO_MODE_FRAME
            && (pstVdecThreadParam->enType == PT_H265 || pstVdecThreadParam->enType == PT_H264))
        {

			// 因为一次读取数据较多，所以肯定能找到！！！
			// find nalu header
			int headerBytes = 0;
			i = 0;

refind:
			for (; i < s32ReadLen - 4; i++) {
				if (pu8Buf[i + 0] == 0 && pu8Buf[i + 1] == 0 && pu8Buf[i + 2] == 1) {
					headerBytes = 3;
					bFindStart = TS_TRUE;
					break;
				}
				if ((pu8Buf[i + 0] == 0 && pu8Buf[i + 1] == 0 && pu8Buf[i + 2] == 0 &&
				     pu8Buf[i + 3] == 1)) {
					headerBytes = 4;
					bFindStart = TS_TRUE;
					break;
				}
			}

			i += headerBytes;

			for (; i < s32ReadLen - 4; i++) {
				if (pu8Buf[i + 0] == 0 && pu8Buf[i + 1] == 0 && pu8Buf[i + 2] == 1) {
					bFindEnd = TS_TRUE;
					break;
				}
				if ((pu8Buf[i + 0] == 0 && pu8Buf[i + 1] == 0 && pu8Buf[i + 2] == 0 &&
				     pu8Buf[i + 3] == 1)) {
					bFindEnd = TS_TRUE;
					break;
				}
			}

			if(i < 1024){
				goto refind;
			}

			if (bFindStart && bFindEnd) {
				s32ReadLen = i + 1;
			} else {
				SAMPLE_PRT("EOS reached? chn[%d] can not find start code! s32ReadLen %d, s32UsedBytes %d.!\n",
					   pstVdecThreadParam->s32ChnId, s32ReadLen, s32UsedBytes);
                s32UsedBytes = 0;
                continue;
			}

            if(i>0)s32ReadLen = i;

            if (bFindEnd == TS_FALSE)
            {
                s32ReadLen = i+6;
            }

        }
        else if (pstVdecThreadParam->enType == PT_MJPEG || pstVdecThreadParam->enType == PT_JPEG)
        {
            for (i=0; i<s32ReadLen-1; i++)
            {
                if (pu8Buf[i] == 0xFF && pu8Buf[i+1] == 0xD8)
                {
                    u32Start = i;
                    bFindStart = TS_TRUE;
                    i = i + 2;
                    break;
                }
            }

            for (; i<s32ReadLen-3; i++)
            {
                if ((pu8Buf[i] == 0xFF) && (pu8Buf[i+1]& 0xF0) == 0xE0)
                {
                     u32Len = (pu8Buf[i+2]<<8) + pu8Buf[i+3];
                     i += 1 + u32Len;
                }
                else
                {
                    break;
                }
            }

            for (; i<s32ReadLen-1; i++)
            {
                if (pu8Buf[i] == 0xFF && pu8Buf[i+1] == 0xD9)
                {
                    bFindEnd = TS_TRUE;
                    break;
                }
            }
            s32ReadLen = i+2;

            if (bFindStart == TS_FALSE)
            {
                SAMPLE_PRT("chn %d can not find JPEG start code!s32ReadLen %d, s32UsedBytes %d.!\n",
                    pstVdecThreadParam->s32ChnId, s32ReadLen, s32UsedBytes);
            }
        }
        else
        {
            if((s32ReadLen != 0) && (s32ReadLen < pstVdecThreadParam->s32MinBufSize))
            {
                bEndOfStream = TS_TRUE;
            }
            SAMPLE_PRT("not find frame end,i =%d\n",i);
        }

        stStream.u64PTS       = u64PTS;
        stStream.pu8Addr      = pu8Buf + u32Start;
        stStream.u32Len       = s32ReadLen;
        stStream.bEndOfFrame  = (pstVdecThreadParam->s32StreamMode==VIDEO_MODE_FRAME)? TS_TRUE: TS_FALSE;
        stStream.bEndOfStream = bEndOfStream;
        stStream.bDisplay     = 1;
        // SAMPLE_PRT("send data[%d,%d,%d,%d,%d,%d,%d,%d]\n",stStream.pu8Addr[0],stStream.pu8Addr[1],stStream.pu8Addr[2],stStream.pu8Addr[3]
        // ,stStream.pu8Addr[4],stStream.pu8Addr[5],stStream.pu8Addr[6],stStream.pu8Addr[7]);

SendAgain:
        // printf("send %d\n", stStream.u32Len);
        s32Ret=TS_MPI_VDEC_SendStream(pstVdecThreadParam->s32ChnId, &stStream, pstVdecThreadParam->s32MilliSec);
        // printf("send %d ok!\n", stStream.u32Len);
        if( (TS_SUCCESS != s32Ret) && (THREAD_CTRL_START == pstVdecThreadParam->eThreadCtrl) )
        {
            usleep(pstVdecThreadParam->s32IntervalTime);
            goto SendAgain;
        }
        else
        {
            bEndOfStream = TS_FALSE;
            s32UsedBytes = s32UsedBytes +s32ReadLen + u32Start;
            u64PTS += pstVdecThreadParam->u64PtsIncrease;
        }

        usleep(pstVdecThreadParam->s32IntervalTime);
    }

    /* send the flag of stream end */
    memset(&stStream, 0, sizeof(VDEC_STREAM_S) );
    stStream.bEndOfStream = TS_TRUE;
//    TS_MPI_VDEC_SendStream(pstVdecThreadParam->s32ChnId, &stStream, -1);

    SAMPLE_PRT("\033[0;31m chn %d send steam thread return ... \033[0;39m \n", pstVdecThreadParam->s32ChnId);
    fflush(stdout);
    if (pu8Buf != TS_NULL)
    {
        free(pu8Buf);
    }
    fclose(fpStrm);

    return (TS_VOID *)TS_SUCCESS;
}

TS_VOID SAMPLE_VO_VDEC_StartSendStream(TS_S32 s32ChnNum, VDEC_THREAD_PARAM_S *pstVdecSend, pthread_t *pVdecThread)
{
    TS_S32  i;
    pthread_attr_t attr;
    pthread_attr_init(&attr);

    for(i=0; i<s32ChnNum; i++)
    {
        pVdecThread[i] = 0;
#if 0 
        struct sched_param sched;
        pthread_attr_setschedpolicy(&attr, SCHED_RR);
        sched.sched_priority = 90;
        pthread_attr_setschedparam(&attr, &sched);
#else 
        pthread_attr_setschedpolicy(&attr, SCHED_OTHER);
#endif
        pthread_attr_setstacksize(&attr, 0x20000);   
        pthread_attr_setinheritsched(&attr,PTHREAD_EXPLICIT_SCHED);
        pthread_attr_setdetachstate (&attr, PTHREAD_CREATE_JOINABLE);  
        pthread_create(&pVdecThread[i], &attr, &SAMPLE_VO_VDEC_Thread_SendStream, (TS_VOID *)&pstVdecSend[i]);
        // pthread_setname_np(pVdecThread[i], "SAMPLE_VO_VDEC_Thread_SendStream");
        pthread_attr_destroy(&attr);
    }
}

TS_VOID SAMPLE_VO_VDEC_StopSendStream(TS_S32 s32ChnNum, pthread_t *pVdecThread) 
{
    TS_S32  i;
	
	g_vo_vdec_exit = 1;

    for(i=0; i<s32ChnNum; i++)
    {
        if(0 != pVdecThread[i])
        {
            SAMPLE_PRT("pthread_join pVdecThread[%d]=%lu success \n", i, pVdecThread[i]);
            pVdecThread[i] = 0;
        }
    }
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
