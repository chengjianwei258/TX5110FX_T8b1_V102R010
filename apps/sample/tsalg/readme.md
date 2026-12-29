## sample_tsalg_alg

### 1.1. 功能介绍

sample_tsalg_alg 是算法移植示例，包括1个人形检测算法移植示例以及1个颜色空间（YUV-->RGB/RGBA）转换算法示例，具体可参考配套《算法移植开发参考》第2章节。

### 1.2. 使用说明

./sample_tsalg_alg [index] 

#### 参数说明

**[index]** 代表要运行的算法，具体以./sample_tsalg_alg --help中的提示为准。

### **1.3.** 使用示例

- ./sample_tsalg_alg 0

### **1.4.** 注意事项

- 运行该sample前，需要先加载rne驱动，insmod /usr/lib/modules/rne_driver.ko

- 将 input_rgba.bin 拷贝到当前目录
