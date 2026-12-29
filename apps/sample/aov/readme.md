# AOV sample使用说明


## 一、 操作说明

1. 编译sdk
2. 烧录好固件
3. 拷贝sample所需文件到tf卡
      ```path
      out/staging/include/pcppdetect_weight.weight
      out/staging/include/pcppdetect_cfg.cfg
      out/staging/usr/bin/sample_aov
      ```
4. 系统启动后插入tf卡
5. 加载tf卡驱动
      ```shell
      insmod_mmc
      ```
6. 使能tf卡检测
      ```shell
      echo 0 > /sys/module/dw_mmc/parameters/bypass_cd
      ```
7. 拷贝sample所需文件到/tmp目录
      ```shell
      cp /media/mmcblk0p1/sample_aov /tmp
      cp /media/mmcblk0p1/pcppdetect_cfg.cfg /tmp
      cp /media/mmcblk0p1/pcppdetect_weight.weight /tmp
      sync
      sync
      sync
      ```
8. 去使能tf卡检测
      ```shell
      echo 1 > /sys/module/dw_mmc/parameters/bypass_cd
      ```

9. 执行sample,以aov模式执行10轮为例
      ```shell
      /tmp/sample_aov 0 --camNum=2 --encType=h264 --viFps=13 --ispOnline
      ```
10. 执行完后，码流会保存到tf卡中
    ```shell
    /media/mmcblk0p1/stream0_0.h265
    /media/mmcblk0p1/stream1_0.h265
    ```




## 二、 处理流程


![](aov_sample_flow.jpg) 

sample执行后，首先运行在aov模式，主从sensor主码流各收一帧，主sensor子码流进行检测；
若检测到人，则切换到normal模式，主从sensor主码流各收100帧，此时不进行检测，收完进入到低功耗模式，等待唤醒；若未检测到，则进入到低功耗模式，等待唤醒。




## 三、 sample参数说明

1.sample参数

   ```shell
   Usage: sample_aov 0 --camNum=2 --encType=h264 --viFps=13 --ispOnline
   0                H.264 encoding with RTSP stream
   camNum=2         [camNum][--camNum] : Set the number of cameras
   encType=h264     [encType][--encType] : Set the encoding type
   viFps=13         [viFps][--viFps] : Set the input frame rate of the sensor
   ispOnline        [ispOnline][--ispOnline] : Enable ISP dual online
   ```

