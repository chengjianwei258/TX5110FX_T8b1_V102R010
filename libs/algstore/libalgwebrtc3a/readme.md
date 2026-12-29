[TOC]

# webrtc_3A算法

3A算法是由回声消除、语音降噪、自动增益控制三个算法组合而成。

## 1. 回声消除

### 1.1. 算法类型

音频

### 1.2. 算法描述

回声消除是指消除麦克风采集到喇叭发出的声音(回声)。

### 1.3. API参考

#### 初始化函数
TS_S32 TS_ALG_WebRTCAEC_Init(TS_VOID** ppHandle, ALG_WEBRTC_AEC_INIT_S* pParam);

+ 参数

|参数|说明|属性|
|:---:|:---:|:---:|
|ppHandle|返回句柄|output|
|pParam|需要用到的参数|input|

+ 数据类型
	+ ALG_WEBRTC_AEC_INIT_S

	|成员|说明|
	|:---|:---|
	|s32SampFreq|麦克风采样率，支持：8000/16000/32000|
	|s32ScSampFreq|声卡采样率，取值范围：[1, 96000]|
	|s32FrameLen|帧长，10ms/16ms|


#### 运行主处理函数
TS_S32 TS_ALG_WebRTCAEC_BufferFarend(TS_VOID* pHandle, ALG_WEBRTC_AEC_FAREND_PARAM_S* pFarParam);

+ 说明
	调用TS_ALG_WebRTCAEC_Process前，应先通过掉用改函数传入参考采样。

+ 参数

|参数|说明|属性|
|:---:|:---:|:---:|
|pHandle|句柄|input|
|pFarParam|需要用到的参数|input|

+ 数据类型
	+ ALG_WEBRTC_AEC_FAREND_PARAM_S

	|成员|说明|
	|:---|:---|
	|ps16FarEnd|喇叭数据的地址|
	|s16NRofSamples|喇叭传入采样的数量|

TS_S32 TS_ALG_WebRTCAEC_Process(TS_VOID* pHandle, ALG_WEBRTC_AEC_PROC_S* pInParam, ALG_WEBRTC_AEC_RESULT_S* pRslt);

+ 参数

|参数|说明|属性|
|:---:|:---:|:---:|
|pHandle|句柄|input|
|pInput|需要用到的参数|input|
|pOutput|输出处理音频采样|output|

+ 数据类型
	+ ALG_WEBRTC_AEC_PROC_S

	|成员|说明|
	|:---|:---|
	|s16NearEnd|麦克风采集到数据地址，当采样率为32K时，表示麦克风采集到低段数据|
	|s16NearEndH|采样率等于32K时需要配置，表示麦克风采集到高段数据，其他情况可设置为NULL|
	|s16FarEnd|喇叭数据的地址，暂未使用|
	|s16NRofSamples|输入采样长度|
	|s16MsInSndCardBuf|声卡接收和系统缓冲区的延时估计，单位ms，取值范围：[0, 500]|
	|s32Skew|播放和录制声音时声卡每帧的样本数量之间的差异。当ALG_AEC_PARAM_S结构体中的s16SkewMode使能时，会用到此参数。单位：采样数|

	+ ALG_WEBRTC_AEC_RESULT_S

	|成员|说明|
	|:---|:---|
	|ps16Out|完成回声消除的采样地址，当采样率为32K时，表示完成处理后的低段数据|
	|ps16OutH|当采样率等于32时需要配置，表示完成处理后高段数据，其他情况未使用|

#### 退出函数
TS_S32 TS_ALG_WebRTCAEC_Exit(TS_VOID* pHandle);

+ 参数

|参数|说明|属性|
|:---:|:---:|:---:|
|pHandle|句柄|input|

#### 参数设置函数
TS_S32 TS_ALG_WebRTCAEC_SetParam(TS_VOID* pHandle, ALG_WEBRTC_AEC_PARAM_S* pConfig);

+ 参数

|参数|说明|属性|
|:---:|:---:|:---:|
|pHandle|句柄|input|
|pConfig|需要设置的参数|input|

+ 数据类型
	+ ALG_WEBRTC_AEC_PARAM_S

	|成员|说明|
	|:---|:---:|
	|s16NlpMode|非线性处理器模式，默认：AUDIO_AEC_NLP_CONSERVATIVE|
	|s16SkewMode|时钟偏差校准模式，默认：TS_FALSE|
	|s16MetricsMode|衡量AEC效果模式，默认：TS_FALSE|
	|s32DelayLogging|延时信息记录模式，默认：TS_FALSE|

#### 参数获取函数
TS_S32 TS_ALG_WebRTCAEC_GetParam(TS_VOID* pHandle, ALG_WEBRTC_AEC_PARAM_S* pConfig);

+ 参数

|参数|说明|属性|
|:---:|:---:|:---:|
|pHandle|句柄|input|
|pConfig|需要设置的参数|output|

#### 版本获取函数
const TS_CHAR* TS_ALG_WebRTCAEC_GetVersion(TS_VOID);

## 2. 语音降噪

### 2.1. 算法类型

音频

### 2.2. 算法描述

语音降噪是指对语音信号内的噪声进行消减。

### 2.3. API参考

#### 初始化函数
TS_S32 TS_ALG_WebRTCNSX_Init(TS_VOID** nsxInst, ALG_WEBRTC_NSX_INIT_S *pParam);

+ 参数

|参数|说明|属性|
|:---:|:---:|:---:|
|nsxInst|返回句柄|output|
|pParam|需要用到的参数|input|

+ 数据类型
	+ ALG_WEBRTC_NSX_INIT_S

	|成员|说明|
	|:---|:---|
	|u32Fs|采样率，支持：8000/16000/32000|
	|u32FrameLen|帧长，支持：10ms/16ms|

#### 运行主处理函数

TS_S32 TS_ALG_WebRTCNSX_Process(TS_VOID* nsxInst, ALG_WEBRTC_NSX_RROC_S *pParam, ALG_WEBRTC_NSX_RESULT_S *pRslt);

+ 参数

|参数|说明|属性|
|:---:|:---:|:---:|
|nsxInst|句柄|input|
|pParam|需要用到的参数|input|
|pRslt|输出处理音频采样|output|

+ 数据类型
	+ ALG_WEBRTC_NSX_RROC_S

	|成员|说明|
	|:---|:---|
	|ps16SpeechFrame|语音数据地址，当采样率为32K时，表示语音的低段数据|
	|ps16SpeechFrameHB|采样率等于32K时需要配置，表示语音的高段数据，其他情况可置位NULL|
	|u32InLen|输入采样长度|

	+ ALG_WEBRTC_AEC_RESULT_S

	|成员|说明|
	|:---|:---|
	|ps16OutFrame|完成回声消除的采样地址，当采样率为32K时，表示完成处理后的低段数据|
	|ps16OutFrameHB|当采样率等于32时需要配置，表示完成处理后高段数据，其他情况未使用|

#### 退出函数
TS_S32 TS_ALG_WebRTCNSX_Exit(TS_VOID* nsxInst);

+ 参数

|参数|说明|属性|
|:---:|:---:|:---:|
|nsxInst|句柄|input|

#### 参数设置函数
TS_S32 TS_ALG_WebRTCNSX_SetParam(TS_VOID* nsxInst, ALG_WEBRTC_NSX_PARAM_S *pParam);

+ 参数

|参数|说明|属性|
|:---:|:---:|:---:|
|nsxInst|句柄|input|
|pParam|需要设置的参数|input|

+ 数据类型
	+ ALG_WEBRTC_NSX_PARAM_S

	|成员|说明|
	|:---|:---:|
	|s32Mode|语音降噪模式化：0：保守模式；1：中等模式；2：激进模式；3：剧烈模式|

#### 参数获取函数
TS_S32 TS_ALG_WebRTCNSX_GetParam(TS_VOID* nsxInst, ALG_WEBRTC_NSX_PARAM_S *pParam);

+ 参数

|参数|说明|属性|
|:---:|:---:|:---:|
|nsxInst|句柄|input|
|pParam|需要设置的参数|output|

#### 版本获取函数
const TS_CHAR *TS_ALG_WebRTCNSX_GetVersion(TS_VOID);

## 3. 自动增益控制

### 3.1. 算法类型

音频

### 3.2. 算法描述

自动增益是指对语音信号的增益进行自动调节。

### 3.3. API参考

#### 初始化函数
TS_S32 TS_ALG_WebRTCAGC_Init(TS_VOID **ppHandle, ALG_WEBRTC_AGC_INIT_S *pParam);

+ 参数

|参数|说明|属性|
|:---:|:---:|:---:|
|ppHandle|返回句柄|output|
|pParam|需要用到的参数|input|

+ 数据类型
	+ ALG_WEBRTC_AGC_INIT_S

	|成员|说明|
	|:---|:---|
	|s16AgcMode|自动增益控制模式|
	|u32Fs|采样率，支持：8000/16000/32000|
	|u32FrameLen|帧长，支持：10ms/16ms|

	s16AgcMode可选模式：

	|模式名称|描述|
	|:---:|:---:|
	|WEBRTC_AGC_MODE_UNCHANGED|AGC算法仅对输入做饱和处理|
	|WEBRTC_AGC_MODE_ADAPTIVE_ANALOG|采用模拟AGC模式|
	|WEBRTC_AGC_MODE_ADAPTIVE_DIGITAL|采用数字AGC模式|
	|WEBRTC_AGC_MODE_FIXED_DIGITAL|采用固定数字增益模式|

#### 运行主处理函数

TS_S32 TS_ALG_WebRTCAGC_Process(TS_VOID* pHandle, ALG_WEBRTC_AGC_PROC_S *pInParam, ALG_WEBRTC_AGC_RESULT_S *pRslt);

+ 参数

|参数|说明|属性|
|:---:|:---:|:---:|
|pHandle|句柄|input|
|pParam|需要用到的参数|input|
|pRslt|输出处理音频采样|output|

+ 数据类型
	+ ALG_WEBRTC_AGC_PROC_S

	|成员|说明|
	|:---|:---|
	|ps16In|语音数据地址|
	|s16Samples|采样长度，10ms/16ms|
	|s32InGainLevel|预留接口，可配位0|
	|s32LimiterOnly|预留接口，可配位0|

	+ ALG_WEBRTC_AGC_RESULT_S

	|成员|说明|
	|:---|:---|
	|ps16Out|输出采样地址|

#### 退出函数
TS_S32 TS_ALG_WebRTCAGC_Exit(TS_VOID *pHandle);

+ 参数

|参数|说明|属性|
|:---:|:---:|:---:|
|pHandle|句柄|input|

#### 版本获取函数
const TS_CHAR *TS_ALG_WebRTCAGC_GetVersion(TS_VOID);
