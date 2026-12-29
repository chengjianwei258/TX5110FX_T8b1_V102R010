## sample_wdt ##

#### 功能介绍 #### 
用于在 Linux 系统中控制 Watchdog (看门狗), 提供以下功能:

   - 设置 watchdog 超时时间（timeout）
   - 按固定间隔喂狗（interval）
   - 自动退出喂狗（基于运行总时长）
   - 多核平台指定禁用某个核的 watchdog
   - 信号中断时自动关闭 watchdog
   - 支持命令行参数和 `--help` 查看说明

#### 使用介绍 ####

1. 使用命令
```shell
   Usage: 
      ./sample_wdt [options]

   Options:
      -p, --interval <秒>      设置喂狗的时间间隔
      -t, --timeout <秒>       设置看门狗的超时时间
      -s, --time <秒>          设置程序运行的总时长，到达后自动退出
      -k, --kthread <核编号>   多核平台指定禁用某个核的 watchdog
      -h, --help               显示此帮助信息

```shell

   Example:
      ./sample_drv_wdt -p 1 -t 10 -s 15 -k 0

   ```

