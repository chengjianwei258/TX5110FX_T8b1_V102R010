sample功能介绍：其为快起出流使用sample,与其他正常出流sample对比，其部分驱动后加载，以加快启动时间
## 首帧测试sample使用说明 ##
1. sample_fastbs没有握手操作，注意mcu使用非规避版本固件；
2. sample_fastbs修改自sample_fastboot, 取消了其中的驱动后加载并使用在线模式；
3. 修改/build/device/tx5112dv300/board/env_aov-fast_v1p0_debug_32.sh文件：
   ```shell
   export TARGET_FAST_APP="sample_fastbs"
   export TARGET_FAST_APP_PARA="0"
   export TARGET_TEST_MODE="disable"
   ``` 
4. 修改/apps/sample/fastbs/sample_fastbs.c
   * 把main函数中dsync_ms改成板子适配的值（也可把设置此值放在脚本里）
   ```c
   system("echo dsync_ms 32 >/proc/isp_stat");
   ```  
5. sample里在main最开始关闭控制台，收到首帧编码后重定向回去
   ```c
   fclose(stdout);
   ```
   ```c
   FILE *new_stdout = freopen("/dev/ttyS0", "w", stdout);
   if (new_stdout == NULL) {
         perror("resume stdout fail"); 
         return NULL;
   }
   ```
6. 启动后, kill -9 杀掉自启进程，随后输入如下指令进入AOV模式
   ```shell
   echo 502 > /sys/class/gpio/export
   echo out > /sys/class/gpio/gpio502/direction
   echo 1 > /sys/class/gpio/gpio502/value 
   ``` 
7. 在AOV模式，人员进入镜头，识别唤醒，其中WA与^^^^^^^^^^^^^^^^^^got first frame!^^^^^^^^^^^^^^^^^^
   为唤醒帧与下一帧间隔，如下约为927ms（不同板子会有少量误差）。
   ```log
   [17:27:41.559]SPIFLASH_33
   [17:27:41.605]s1
   [17:27:41.635]e
   [17:27:41.636]r
   [17:27:41.636]E
   [17:27:41.636]R1
   [17:27:41.636]M0
   [17:27:41.803]Y
   [17:27:41.959][ch0] frm29(P)
   [17:27:42.005]pullup wakeup pin
   [17:27:42.006]pulldown wakeup pin
   [17:27:42.144]clean flag
   [17:27:42.144]WA
   [17:27:42.312]----div_id 12 frac div
   [17:27:42.313]----
   [17:27:42.313]----div_id 13 frac div
   [17:27:42.313]----
   [17:27:42.420]dwc2 f2000000.usb0: invalid fifo sizes
   [17:27:42.421]Freeing initrd memory: 2520K
   [17:27:42.527]Freeing unused kernel memory: 152K
   [17:27:42.544]r
   [17:27:42.606]L
   [17:27:42.606]L
   [17:27:42.607]
   [17:27:42.654]Please press Enter to activate this console. mpp_proc_open uid=59 !
   [17:27:42.654]mpp_proc_open uid=59 !
   [17:27:42.715]mpp_proc_open uid=59 !
   [17:27:42.715]mpp_proc_open uid=59 !
   [17:27:42.744]mpp_proc_open uid=59 !
   [17:27:42.745]mpp_proc_open uid=59 !
   [17:27:43.071]^^^^^^^^^^^^^^^^^^got first frame!^^^^^^^^^^^^^^^^^^
    ```


