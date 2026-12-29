[TOC]

## 基于MVD信息的移动侦测

### 1.1. 算法类型

图像

### 1.2. 算法描述

MVD移动侦测是基于MVD信息检测否存在移动的物体，返回移动目标数目和box框。

### **1.3.** API参考

- `TS_ALG_MotionDetMvd_Init`：初始化MVD移动侦测算法。
- `TS_ALG_MotionDetMvd_Process`：执行MVD移动侦测算法。
- `TS_ALG_MotionDetMvd_Exit`：释放MVD移动侦测算法资源。
- `TS_ALG_MotionDetMvd_SetParam`：设置MVD移动侦测算法参数。
- `TS_ALG_MotionDetMvd_GetParam`：获取MVD移动侦测算法法参数。
- `TS_ALG_MotionDetMvd_GetVersion`：获取MVD移动侦测算法版本信息。

#### `TS_ALG_MotionDetMvd_Init`

**[描述]**

初始化MVD移动侦测算法。

**[语法]**

`TS_S32 TS_ALG_MotionDetMvd_Init(TS_VOID **ppHandle, ALG_MOTION_MVD_INIT_S *pParam);`

**[参数]**

| 参数名称 |                 描述                  | 输入/输出 |
| :------: | :-----------------------------------: | :-------: |
| ppHandle | 用以返回MVD移动侦测算法的 HANDLE指针地址 |   输出    |
|  pParam  |       MVD移动侦测算法的初始化信息        |   输入    |

**[返回值]**

| 返回值 |       描述       |
| :----: | :--------------: |
|   0    |       成功       |
|  非0   | 失败，参见错误码 |



#### `TS_ALG_MotionDetMvd_Process`

**[描述]**

执行MVD移动侦测算法。

**[语法]**

TS_S32 `TS_ALG_MotionDetMvd_Process`(TS_VOID* pHandle, ALG_MOTION_MVD_INPUT_S *pInput, ALG_MOTION_MVD_RESULT_S *pResult);

**[参数]**

| 参数名称 |     描述     | 输入/输出 |
| :------: | :----------: | :-------: |
| pHandle  |  HANDLE信息  |   输入    |
|  pInput  | 输入信息 |   输入    |
| pResult  | MVD移动侦测结果 |   输出    |

**[返回值]**

| 返回值 |       描述       |
| :----: | :--------------: |
|   0    |       成功       |
|  非0   | 失败，参见错误码 |



#### `TS_ALG_MotionDetMvd_Exit`

**[描述]**

释放MVD移动侦测算法资源。

**[语法]**

TS_S32 `TS_ALG_MotionDetMvd_Exit`(TS_VOID* pHandle);

**[参数]**

| 参数名称 |    描述    | 输入/输出 |
| :------: | :--------: | :-------: |
| pHandle  | HANDLE信息 |   输入    |

**[返回值]**

| 返回值 |       描述       |
| :----: | :--------------: |
|   0    |       成功       |
|  非0   | 失败，参见错误码 |



#### `TS_ALG_MotionDetMvd_SetParam`

**[描述]**

配置MVD移动侦测算法参数。

**[语法]**

TS_S32 `TS_ALG_MotionDetMvd_SetParam`(TS_VOID* pHandle, ALG_MOTION_MVD_PARAM_S *pParam)`;

**[参数]**

| 参数名称 |    描述    | 输入/输出 |
| :------: | :--------: | :-------: |
| pHandle  | HANDLE信息 |   输入    |
|  pParam  |  参数信息  |   输入    |

**[返回值]**

| 返回值 |       描述       |
| :----: | :--------------: |
|   0    |       成功       |
|  非0   | 失败，参见错误码 |



#### `TS_ALG_MotionDetMvd_GetParam`

**[描述]**

获取MVD移动侦测算法参数。

**[语法]**

TS_S32 `TS_ALG_MotionDetMvd_GetParam`(TS_VOID* pHandle, ALG_MOTION_MVD_PARAM_S *pParam);

**[参数]**

| 参数名称 |    描述    | 输入/输出 |
| :------: | :--------: | :-------: |
| pHandle  | HANDLE信息 |   输入    |
|  pParam  |  参数信息  |   输出    |

**[返回值]**

| 返回值 |       描述       |
| :----: | :--------------: |
|   0    |       成功       |
|  非0   | 失败，参见错误码 |



#### `TS_ALG_MotionDetMvd_GetVersion`

**[描述]**

获取MVD移动侦测算法版本信息。

**[语法]**

const `TS_CHAR`* `TS_ALG_MotionDetMvd_GetVersion`(TS_VOID);

**[返回值]**

| 返回值  |        描述        |
| :-----: | :----------------: |
| Version | 当前算法的版本信息 |



### **1.4.** 数据类型

- ALG_MOTION_MVD_INIT_S：定义MVD移动侦测初始化信息。
- ALG_MOTION_MVD_BOX_S：定义MVD移动侦测结果框。
- ALG_MOTION_MVD_PARAM_S：定义MVD移动侦测参数信息。
- ALG_MOTION_MVD_RESULT_S: 定义MVD移动侦测结果信息。
- ALG_MOTION_MVD_INPUT_S: 定义MVD移动侦测输入信息。
- ALG_MVD_POINT_S： 定义MVD信息。

#### ALG_MOTION_MVD_INIT_S

**[说明]**

定义MVD移动侦测初始化信息。

**[定义]**

`typedef struct tsALG_MOTION_MVD_INIT_S{`

​	`TS_U32 u32ImgW;`

​	`TS_U32 u32ImgH;`

​	`TS_U32 u32LcuW;`

​	`TS_U32 u32LcuH;`

​	`TS_U32 u32LcuRows;`

​	`TS_U32 u32LcuCols;`

`} ALG_MOTION_MVD_INIT_S;`

**[成员]**

| 成员名称 |      描述      |
| :------: | :------------: |
| u32ImgW  |  MVD信息对应的图像宽度  |
| u32ImgH  |  MVD信息对应的图像高度  |
| u32LcuW  | LCU宏块的宽 |
| u32LcuH  | LCU宏块的高 |
| u32LcuRows  | 一帧图像中lcu块的行数 |
| u32LcuCols  | 一帧图像中lcu块的列数 |


#### ALG_MOTION_MVD_BOX_S

**[说明]**

定义MVD移动侦测结果框。

**[定义]**

`typedef struct tsALG_MOTION_MVD_BOX_S{`

​	`TS_U32 u32Xmin;`

​	`TS_U32 u32Ymin;`

​	`TS_U32 u32Xmax;`

​	`TS_U32 u32Ymax;`

`} ALG_MOTION_MVD_BOX_S;`

**[成员]**

|  成员名称  |   描述    |
| :--------: | :-------: |
|  f32Xmin   | 左上角x坐标 |
|  f32Ymin   | 左上角y坐标 |
|  f32Xmax   | 右下角x坐标 |
|  f32Ymax   | 右下角y坐标 |



#### ALG_MOTION_MVD_PARAM_S

**[说明]**

定义MVD移动侦测参数信息。

**[定义]**

`typedef struct tsALG_MOTION_MVD_PARAM_S{`

​	`TS_U32   u32MoveThres;`

​	`TS_U32   u32MinNum;`

​	`TS_FLOAT f32IouThres;`

​	`TS_FLOAT f32AreaThres;`

`} ALG_MOTION_MVD_PARAM_S;`

**[成员]**

|   成员名称   |      描述      |
| :----------: | :------------: |
| u32MoveThres | x、y方向移动阈值 |
| u32MinNum    | 移动数目阈值 |
| f32IouThres | IOU交并比阈值 |
| f32AreaThres | 面积阈值，含义： 移动物体占有LCU总数的比例|

#### ALG_MOTION_MVD_RESULT_S

**[说明]**

定义MVD移动侦测结果信息。

**[定义]**

`typedef struct tsALG_MOTION_MVD_RESULT_S{`

​	`TS_U32 u32ObjNum;`

​	`ALG_MOTION_MVD_BOX_S stBox[MAX_MOTIONDETMVD_NUM];`

`} ALG_MOTION_MVD_RESULT_S;`

**[成员]**

| 成员名称  |   描述   |
| :-------: | :------: |
| u32ObjNum | 目标数量 |
|   stBox   |  目标框  |

**[注意事项]**

最大支持100个目标框，即MAX_MOTIONDETMVD_NUM = 100。

#### ALG_MOTION_MVD_INPUT_S

**[说明]**

定义MVD移动侦测输入信息。

**[定义]**

`typedef struct tsALG_MOTION_MVD_INPUT_S{`

​	`ALG_MVD_POINT_S *s16Point;`

​	`TS_U32 u32Len;`

`} ALG_MOTION_MVD_INPUT_S;`



**[成员]**

| 成员名称  |   描述   |
| :-------: | :------: |
| s16Point | 一帧图像的mvd信息 |
|   u32Len   |  一帧图像的mvd数目  |

**[注意事项]**

mvd信息需要与初始化中的相关信息一致。


#### ALG_MVD_POINT_S

**[说明]**

定义MVD信息。

**[定义]**

`typedef struct tsALG_MVD_POINT_S{`

​	`TS_S16 s16x;`

​	`TS_S16 s16y;`

`} ALG_MVD_POINT_S;`


**[成员]**

| 成员名称  |   描述   |
| :-------: | :------: |
| s16x   | x方向移动数目 |
| s16y   | y方向移动数目 |


### **1.5.** 需求

#### 头文件

`#include "ts_alg_motiondetmvd.h"`

#### 库文件

- `libalgcommon.a`

- `libalgmotiondetmvd.a`

  

### **1.6.** 模型说明

无

### **1.7.** EXAMPLE

**[示例目录]**

example/motiondetmvd_main.c

