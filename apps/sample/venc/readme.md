
[TOC]

# sample_venc 使用说明

## 1. 命令格式
```bash
sample_venc [index] [sub-option]
```

## 2. 功能索引
| 索引 | 功能描述 |
|------|-----------|
| **0** | H.265编码 + RTSP流输出 |
| **1** | MJPEG和JPEG捕获（按回车键捕获） |
| **2** | 从YUV输入编码200帧 |

---

## 3. 通用选项
> 提示：按 **Ctrl+C** 退出程序

### 3.1 系统参数
| 参数 | 描述 | 示例 |
|------|------|-------|
| **-h / --help** | 显示帮助信息 | `sample_venc 0 --help` |

### 3.2 输入配置
| 参数 | 描述 | 值类型 |
|------|------|--------|
| **--ispOnline** | 启用ISP双在线 | 布尔值 |
| **--viFps** | 设置传感器输入帧率 | 整数（如 `30`） |
| **--viSize** | 设置传感器输入分辨率 | 字符串（如 `2mp`, 1920x1080） |
| **--bitWidth** | 设置传感器输入位深 | 整数（如 `10`） |
| **--bayer** | 设置传感器输入格式 | 格式字符串 |
| **--viUserpic** | 启用VI用户图像 | 布尔值 |
| **--feedRaw** | 启用发送原始数据 | 布尔值 |
| **--camNum** | 设置摄像头数量 | 整数（如 `2`） |

### 3.3 VPSS配置
| 参数 | 描述 | 值类型 |
|------|------|--------|
| **--vpssOnline** | 启用VI-VPSS在线模式 | 布尔值 |
| **--vpssOffline** | 启用VI-VPSS离线模式 | 布尔值 |
| **--vpssSize** | 设置VPSS输出分辨率 | 字符串（如 `2mp`） |
| **--memCount** | 设置VPSS通道乒乓缓冲区数量 | 整数（如 `3`） |

### 3.4 编码参数
| 参数 | 描述 | 值类型 |
|------|------|--------|
| **--encType** | 设置编码类型 | H265/H264等 |
| **--gop** | 设置GOP长度 | 整数（如 `60`） |
| **--encFrate** | 设置编码帧率 | 整数，单位kbps（如 `30`） |
| **--encBrate** | 设置编码码率 | 整数，单位kbps（如 `4000`） |
| **--rcType** | 设置码率控制类型 | CBR/VBR等 |
| **--encRotateDegree** | 设置编码旋转角度 | 90/180/270 |

### 3.5 高级编码
| 参数 | 描述 | 值类型 |
|------|------|--------|
| **--encBufSize** | 设置VPU编码缓冲区大小 | 字节数 |
| **--supFrmMode** | 设置超帧模式 | 模式标识 |
| **--supIFrmThr** | 设置超I帧阈值 | 整数值 |
| **--supPFrmThr** | 设置超P帧阈值 | 整数值 |
| **--rtspQueueSize** | 设置RTSP队列最大长度 | 整数（如 `3000`） |

### 3.6 文件处理
| 参数 | 描述 | 值类型 |
|------|------|--------|
| **--infilePath** | 设置YUV输入文件路径 | 文件路径 |
| **--outfilePath** | 设置视频保存路径 | 文件路径 |
| **--yuvSize** | 设置YUV输入分辨率 | WxH格式 |

---

## 4. 示例命令

### 4.1 基础RTSP流

* 使用默认参数拉流

```bash
sample_venc 0
```
* 设置VPSS在线，VPSS输出分辨率，VI帧率，编码帧率
```
sample_venc 0 --vpssOnline --vpssSize=2mp --viFps=15 --encFrate=15
```

### 4.2 高级编码配置

```bash
sample_venc 0 \
  --vpssOnline \
  --viSize=4K \
  --encType=H265 \
  --gop=60 \
  --encBrate=4000 \
  --rcType=VBR \
  --rtspQueueSize=15
```

### 文件输入编码
```bash
sample_venc 2 \
  --infilePath=/input/raw.yuv \
  --outfilePath=/output/encoded.h264 \
  --yuvSize=1920x1080 \
  --encFrate=15 \
  --encBrate=1024 \
  --encType=h264
```
