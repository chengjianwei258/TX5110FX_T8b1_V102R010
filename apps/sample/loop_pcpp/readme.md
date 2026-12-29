[TOC]

# sample_loop_pcpp 使用说明

## 1. 程序功能
该程序用于展示LOOP模式下，双目四流+pcpp算法的使用示例。

## 2. 基本用法

* 显示帮助信息
```bash
./sample_loop_pcpp --help
```
* 运行程序
```
./sample_loop_pcpp
```


> 📌 **重要提示**：
启流之前，需要先设置sensor时序，加载算法rne驱动。
```
insmod /usr/lib/modules/rne_driver.ko
echo dsync_ms 37 >/proc/isp_stat
echo 3 > /proc/sys/vm/drop_caches
```

---