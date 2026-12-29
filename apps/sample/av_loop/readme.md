[TOC]

# sample_av_loop 使用说明

## 1. 程序功能
该程序用于展示LOOP模式下，三目六流+pcpp算法+音频的使用示例。

## 2. 基本用法

* 显示帮助信息
```bash
./sample_av_loop --help
```
* 运行程序
```
./sample_av_loop
```


> 📌 **重要提示**：
启流之前，需要先设置sensor时序，加载算法rne驱动。
```
insmod /usr/lib/modules/rne_driver.ko
echo 3 > /proc/sys/vm/drop_caches

音频需要在/root/下创建audio文件
```

---