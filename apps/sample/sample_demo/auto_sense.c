#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>
#include "auto_sense.h"
#include "ts_type.h"
#include "ts_common.h"
#include "sample_comm_isp.h"
#include "sample_comm_util.h"


/////////////////////////////////////////

#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>

// Static file descriptors for GPIO control
static int gpio499_value_fd = -1;  // File descriptor for GPIO499 value
static int gpio492_value_fd = -1;  // File descriptor for GPIO492 value

// Initialize GPIOs and open value files
TS_S32 ircut_creat_open() {
    int export_fd, dir_fd;
    char path[100];

    // Check if GPIOs are already initialized
    if (gpio499_value_fd >= 0 && gpio492_value_fd >= 0) {
        fprintf(stderr, "GPIOs already initialized\n");
        return 0;  // Already initialized
    }

    // Open export file
    if ((export_fd = open("/sys/class/gpio/export", O_WRONLY)) < 0) {
        perror("Failed to open export file");
        return -1;
    }

    // Export GPIO499
    if (write(export_fd, "499", 3) != 3) {
        perror("Failed to export GPIO499");
        close(export_fd);
        return -1;
    }

    // Set GPIO499 direction to output
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio499/direction");
    if ((dir_fd = open(path, O_WRONLY)) < 0) {
        perror("Failed to open GPIO499 direction file");
        close(export_fd);
        return -1;
    }

    if (write(dir_fd, "out", 3) != 3) {
        perror("Failed to set GPIO499 direction");
        close(export_fd);
        close(dir_fd);
        return -1;
    }
    close(dir_fd);

    // Export GPIO492
    if (write(export_fd, "492", 3) != 3) {
        perror("Failed to export GPIO492");
        close(export_fd);
        return -1;
    }

    // Set GPIO492 direction to output
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio492/direction");
    if ((dir_fd = open(path, O_WRONLY)) < 0) {
        perror("Failed to open GPIO492 direction file");
        close(export_fd);
        return -1;
    }

    if (write(dir_fd, "out", 3) != 3) {
        perror("Failed to set GPIO492 direction");
        close(export_fd);
        close(dir_fd);
        return -1;
    }
    close(dir_fd);

    // Close export file
    close(export_fd);

    // Open and keep GPIO499 value file descriptor
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio499/value");
    if ((gpio499_value_fd = open(path, O_WRONLY)) < 0) {
        perror("Failed to open GPIO499 value file");
        return -1;
    }

    // Open and keep GPIO492 value file descriptor
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio492/value");
    if ((gpio492_value_fd = open(path, O_WRONLY)) < 0) {
        perror("Failed to open GPIO492 value file");
        close(gpio499_value_fd);
        gpio499_value_fd = -1;  // Reset state
        return -1;
    }

    return 0;
}

// Set day mode: GPIO499 low, GPIO492 high
TS_S32 ircut_today() {
    // Check if GPIOs are initialized
    if (gpio499_value_fd < 0 || gpio492_value_fd < 0) {
        fprintf(stderr, "GPIOs not initialized\n");
        return -1;
    }

    // Set GPIO499 to low
    if (write(gpio499_value_fd, "0", 1) != 1) {
        perror("Failed to set GPIO499 low");
        return -1;
    }

    // Set GPIO492 to high
    if (write(gpio492_value_fd, "1", 1) != 1) {
        perror("Failed to set GPIO492 high");
        return -1;
    }

    return 0;
}

// Set night mode: GPIO499 high, GPIO492 low
TS_S32 ircut_tonight() {
    // Check if GPIOs are initialized
    if (gpio499_value_fd < 0 || gpio492_value_fd < 0) {
        fprintf(stderr, "GPIOs not initialized\n");
        return -1;
    }

    // Set GPIO499 to high
    if (write(gpio499_value_fd, "1", 1) != 1) {
        perror("Failed to set GPIO499 high");
        return -1;
    }

    // Set GPIO492 to low
    if (write(gpio492_value_fd, "0", 1) != 1) {
        perror("Failed to set GPIO492 low");
        return -1;
    }

    return 0;
}

// Cleanup GPIO resources
void gpio_cleanup() {
    int unexport_fd;

    // Close value files if they are open
    if (gpio499_value_fd >= 0) {
        close(gpio499_value_fd);
        gpio499_value_fd = -1;
    }

    if (gpio492_value_fd >= 0) {
        close(gpio492_value_fd);
        gpio492_value_fd = -1;
    }

    // Unexport GPIOs
    if ((unexport_fd = open("/sys/class/gpio/unexport", O_WRONLY)) >= 0) {
        write(unexport_fd, "499", 3);
        write(unexport_fd, "492", 3);
        close(unexport_fd);
    }
}



/////////////////////////////////////////



// TS_S32 ircut_creat_open()
// {
// 	system("/root/ircut_creat_open.sh");
// 	return TS_SUCCESS;
// }

// TS_S32 ircut_today()
// {
// 	system("/root/ircut_today.sh");
// 	return TS_SUCCESS;
// }

// TS_S32 ircut_tonight()
// {
// 	system("/root/ircut_tonight.sh");
// 	return TS_SUCCESS;
// }

typedef enum tsMPI_ISP_DAYNIGHT_MODE_E {
    TS_MPI_MODE_DAY = 0,
    TS_MPI_MODE_IR_NIGHT,
    TS_MPI_MODE_WL_NIGHT,
    TS_MPI_MODE_QRCODE,
    TS_MPI_MODE_MAX
}TS_MPI_DAYNIGHT_MODE_E;

typedef struct Sensor_Calib_PARAM_S {
	float PureIRBG_Ratio;
	float BGDiff;
	TS_U64 Day2NightThresh;
	TS_U64 Night2DayThresh;

	float PureIRRG; //RG in Pure IR light
	float PureIRBG;
	float PureNaLightRG; //RG in Nature Light
	float PureNaLightBG;
	float RG_BG_Weight; //set R/G weight, and then BG wieght  = 1.0 - RG_BG_Weg
	float IR_RatioThr;
	float IR_RatioToler;
	TS_U16 ExpRatio;
	float   IR_DiffThr; //IR_DiffThr is used to avoid the situation where the rg/bg of the night scene changes nothing and immediately switches back to the daytime.
	float   IR_DiffThr2; //IR_DiffThr is used to avoid the situation where the rg/bg of the night scene changes nothing and immediately switches back to the daytime.
	float MixLightRG; //MixLight rg thresh
    double Local_Diff_Thr; //local diff thr
}TS_SenCalib_PARAM_S;

static int g_sample_comm_isp_terminal = 0;
pthread_t isp_DN_switch_thread_id;
static int LightType = 0;    				// 0 is IR, 1 is white light
static int last_daymode = TS_MPI_MODE_DAY;  // 0 is day, 1 is IR night, 2 is white light night
static int g_awb_err_cnt = 0;
static int change_cnt = 0;
#define ABS(x)          ( (x) >= 0 ? (x) : (-(x)) )


int TS_MPI_IR_DN_Switch(ISP_DEV ispDev, TS_SenCalib_PARAM_S *stCalibParam, TS_MPI_DAYNIGHT_MODE_E *pstdymode)
{
#define CHANGE_THRESH 5

	ISP_EXP_INFO_S stExpInfo;
	TS_MPI_ISP_QueryExposureInfo(ispDev, &stExpInfo);
	TS_U64 cur_exp = (TS_U64)stExpInfo.u32TotalGain * (TS_U64)stExpInfo.u32ExpTime;
	ISP_WB_INFO_S stWBInfo;
	TS_MPI_ISP_QueryWBInfo(ispDev, &stWBInfo);
	ISP_WB_STATISTICS_S awb_stats = {0};
	int i = 0;
    int ir_log = 0;
    float local_cur_rg = 10;
    float local_cur_bg = 10;
    double local_diff = 0;
    float cur_rg = 0;
	float cur_bg = 0;
    double rg_tmp = 0;
	double bg_tmp = 0;
	double diff = 0;

	TS_MPI_ISP_GetWBStatistics(ispDev, &awb_stats);
	TS_U64 Zonesum[2] = { 0 };
    float LocalZonesum[2][225] = {0};
	int total_size = 15 * 15;
	int blkCnt = 0;

    for (i = 0; i < total_size; i++)
    {
        if (awb_stats.usAWBZonePixelsCounted[i] >= 4000)
        {
            Zonesum[0] = Zonesum[0] + (awb_stats.ullAWBZoneRGRatioSum[i] /
                                       awb_stats.usAWBZonePixelsCounted[i] * 256 / stWBInfo.awbRGain);
            Zonesum[1] = Zonesum[1] + (awb_stats.ullAWBZoneBGRatioSum[i] /
                                       awb_stats.usAWBZonePixelsCounted[i] * 256 / stWBInfo.awbBGain);

            LocalZonesum[0][i] = (awb_stats.ullAWBZoneRGRatioSum[i] /
                awb_stats.usAWBZonePixelsCounted[i] * 256 / stWBInfo.awbRGain);
            LocalZonesum[1][i] = (awb_stats.ullAWBZoneBGRatioSum[i] /
                awb_stats.usAWBZonePixelsCounted[i] * 256 / stWBInfo.awbBGain);

            LocalZonesum[0][i] = LocalZonesum[0][i] / 4096;
            LocalZonesum[1][i] = LocalZonesum[1][i] / 4096;
            blkCnt++;
        }else{
            LocalZonesum[0][i] =  0;
            LocalZonesum[1][i] =  0;
        }
    }

	if (0 == blkCnt) {
		SAMPLE_PRT("Wrong AWB stats data !. \n");
		*pstdymode = TS_MPI_MODE_IR_NIGHT;
		last_daymode = *pstdymode;
		g_awb_err_cnt++;
		return TS_FAILURE;
	} else {
		g_awb_err_cnt = 0;
		// SAMPLE_PRT("Normal AWB stats data, blkCnt = %d\n", blkCnt);
	}

	cur_rg = (float)Zonesum[0] / 4096 / blkCnt;
	cur_bg = (float)Zonesum[1] / 4096 / blkCnt;
    //local rb/rg
    for(i = 0; i < total_size; i++){

        if (LocalZonesum[0][i] < local_cur_rg && LocalZonesum[0][i] != 0 ) {
            local_cur_rg = (float)LocalZonesum[0][i];
        }
        if (LocalZonesum[1][i] < local_cur_bg && LocalZonesum[1][i] != 0) {
            local_cur_bg = (float)LocalZonesum[1][i];
        }
    }

	if (TS_MPI_MODE_DAY == last_daymode) {
		if (cur_exp > stCalibParam->Day2NightThresh) {
			*pstdymode = TS_MPI_MODE_IR_NIGHT;
            SAMPLE_PRT(" ==Day To Night ==\n");
		} else {
			*pstdymode = TS_MPI_MODE_DAY;
		}
	} else {
		if (cur_exp < stCalibParam->Night2DayThresh) {
			if (cur_rg <= stCalibParam->PureNaLightRG || cur_bg <= stCalibParam->PureNaLightBG) {
				*pstdymode = TS_MPI_MODE_DAY;
                SAMPLE_PRT(" == Night To DAY 1: cur_rg <= PureNaLightRG || cur_bg <= PureNaLightBG\n");
			} else {
                if (cur_rg > stCalibParam->PureIRRG)
                    cur_rg = stCalibParam->PureIRRG;
                if (cur_bg > stCalibParam->PureIRBG)
                    cur_bg = stCalibParam->PureIRBG;
				rg_tmp = cur_rg - stCalibParam->PureNaLightRG;
				rg_tmp = rg_tmp / (stCalibParam->PureIRRG - stCalibParam->PureNaLightRG);

				bg_tmp = cur_bg - stCalibParam->PureNaLightBG;
				bg_tmp = bg_tmp / (stCalibParam->PureIRBG - stCalibParam->PureNaLightBG);

                local_diff = (local_cur_bg + local_cur_rg) / 2;

				diff = ABS(rg_tmp - bg_tmp);

				if (diff >= stCalibParam->IR_DiffThr2) {
					//day scene
					*pstdymode = TS_MPI_MODE_DAY;
                    SAMPLE_PRT(" == Night To Day 2: diff:%f >= IR_DiffThr2:%f ==\n", diff, stCalibParam->IR_DiffThr2);
				}else if(local_diff < stCalibParam->Local_Diff_Thr) {
                    *pstdymode = TS_MPI_MODE_DAY;
                }else if (diff <= stCalibParam->IR_DiffThr) {
					//ir scene
					*pstdymode = TS_MPI_MODE_IR_NIGHT;
				} else {
					//mix lightSource
					if (cur_exp < (stCalibParam->Night2DayThresh / stCalibParam->ExpRatio)) {
						*pstdymode = TS_MPI_MODE_DAY;
                        if(1 == ir_log){
                            SAMPLE_PRT(" == DAY:cur_exp:%lld < (thr/%d):%lld ==\n", cur_exp, stCalibParam->ExpRatio, (stCalibParam->Night2DayThresh / stCalibParam->ExpRatio));
						    SAMPLE_PRT(" == DAY:IR_DiffThr:%f < diff:%f < IR_DiffThr2:%f ==\n", stCalibParam->IR_DiffThr, diff, stCalibParam->IR_DiffThr2);
                        }
					}
				}
			}
		} else {
			*pstdymode = TS_MPI_MODE_IR_NIGHT;
            if(1 == ir_log){
                SAMPLE_PRT(" == Night:[cur_exp:%lld > stCalibParam->Night2DayThresh:%lld]==\n", cur_exp, stCalibParam->Night2DayThresh);
            }
		}
	}

	if (last_daymode != *pstdymode) {
		change_cnt++;
	} else {
		change_cnt = 0;
	}

	if (CHANGE_THRESH == change_cnt) {
		last_daymode = *pstdymode;
		change_cnt = 0;
	}

	return TS_SUCCESS;
}



TS_VOID* DN_sense_switch_by_software()
{
    ISP_DEV ispDev = 0;
    TS_MPI_DAYNIGHT_MODE_E pstdymode;
    TS_SenCalib_PARAM_S stCalibParam = {0};
    static TS_BOOL DayToggle_Flag   = TS_FALSE;
    static TS_BOOL NightToggle_Flag = TS_FALSE;

	stCalibParam.PureNaLightRG = 0.7319;
	stCalibParam.PureNaLightBG = 0.7064;
	stCalibParam.RG_BG_Weight = 0.6;
	stCalibParam.IR_RatioThr = 0.84;
	stCalibParam.ExpRatio = 32;
	stCalibParam.IR_RatioToler = 1.04;
	stCalibParam.Day2NightThresh = 7736 * 17240 ; //7736 * 25901;//7736 * 31072;// * 1.2; //7736 * 2900;
	stCalibParam.Night2DayThresh = 7736 * 9010 ;//* 0.8; //2398 * 1024;  //7736 * 1600;
	stCalibParam.BGDiff = 0.5;
	stCalibParam.PureIRRG = 1.0498;
	stCalibParam.PureIRBG = 0.9810;
	stCalibParam.IR_DiffThr = 0.025;
	stCalibParam.IR_DiffThr2 = 0.4;
	stCalibParam.Local_Diff_Thr = 0.75;

    sleep(5);

    while(0 == g_sample_comm_isp_terminal)
    {
        if (0 == LightType)
        {
            TS_MPI_IR_DN_Switch(ispDev, &stCalibParam, &pstdymode);
        }
        // else if (1 == LightType)
        // {
            // DN_switch_with_white_light(ispDev, &stCalibParam, &pstdymode);
        // }
        else
        {
            SAMPLE_PRT("Wrong Light Type\n");
        }

        if (last_daymode == TS_MPI_MODE_DAY && DayToggle_Flag == TS_FALSE) {
            DayToggle_Flag   = TS_TRUE;
            NightToggle_Flag = TS_FALSE;
			SAMPLE_COMM_ISP_SetParamIndex(ispDev, 0);
			SAMPLE_COMM_ISP_SetParamIndex(ispDev + 1, 0);
			SAMPLE_COMM_ISP_SetParamIndex(ispDev + 2, 0);
			sleep(1);
			ircut_today();

        } else if (last_daymode == TS_MPI_MODE_IR_NIGHT && NightToggle_Flag == TS_FALSE) {
            NightToggle_Flag = TS_TRUE;
            DayToggle_Flag   = TS_FALSE;
			SAMPLE_COMM_ISP_SetParamIndex(ispDev, 1);
			SAMPLE_COMM_ISP_SetParamIndex(ispDev + 1, 1);
			SAMPLE_COMM_ISP_SetParamIndex(ispDev + 2, 1);
			sleep(1);
			ircut_tonight();
        }
        // usleep(1000 * 1000 * 300);
		sleep(1);
    }

	return TS_NULL;
}

TS_S32 SAMPLE_COMM_ISP_Start_DN()
{
    TS_S32 ret = pthread_create(&isp_DN_switch_thread_id, 0, DN_sense_switch_by_software, 0);

    if (ret != 0) {
        SAMPLE_PRT("Failed to create DN_sense_switch_by_software\n");
        return -1;
    }else{
        SAMPLE_PRT("create DN_sense_switch_by_software success\n");
    }
	return TS_SUCCESS;
}

TS_S32 SAMPLE_COMM_ISP_Stop_DN()
{
	g_sample_comm_isp_terminal = 1;
	if(isp_DN_switch_thread_id > 0){
		pthread_join(isp_DN_switch_thread_id, 0);
		isp_DN_switch_thread_id = 0;
	}

	return TS_SUCCESS;
}
