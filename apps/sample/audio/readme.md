## sample_audio

### 1.1. 功能介绍

sample_audio 音频通路使用示例，上行录音和编码，下行解码和播放，以及上下行将音频算法串接到音频通路中的使用示例。

### 1.2. 使用说明

sample_audio [index] [encoder or decoder] [sample rate] [ip]

#### 参数说明

**[index]** 代表要运行的sample case 具体case以--help中的提示为准。
    当前已有case说明:
    case 0: ai直连ao, ai带vqe;
    case 1: ai绑定aenc录音;
    case 2: adec绑定ao播放;
    case 3: ai绑定aenc录音,  aenc编码后的文件送adec解码，adec绑定ao播放, ai/ao带vqe;
    case 4: ai绑定aenc录音, aenc编码后通过rtsp上行，ai带vqe，rtsp接收远端音频adec解码，adec绑定ao播放, ao带vqe;
    case 5: 两路adec绑定两路ao, 实现两路并行播放;
    名词解释：ai: 音频输入；ao: 音频输出; aenc: 音频编码; adec: 音频解码; vqe: 音频质量增强，包含音频3A。

**[encoder or decoder]** 代表要运行示例所用的编码器或者解码器类型，具体参数以--help中的提示为准。

**[sample rate]** 代表要运行示例所用的音频采样率，具体参数以--help中的提示为准。

**[ip]** 代表要运行示例（目前是case 4）所要链接的rtsp 服务器ip。


### **1.3.** 使用示例

- sample_audio 1 g711a 8000

### **1.4.** 注意事项

- 运行sample_audio前先cd到/tmp目录, 因为sample_audio运行时会生成音频文件