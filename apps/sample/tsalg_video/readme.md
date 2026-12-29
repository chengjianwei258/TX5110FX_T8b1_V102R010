## sample_alg_video

### 1.1. 功能介绍

sample_alg_video 是将算法通过CPM组件串接到视频通路中的使用示例。可参考该示例进行算法的快速应用开发，详细描述可参考配套《算法移植开发参考》第3.1章节。

### 1.2. 使用说明

./sample_alg_video [index] [model_file_directory]

#### 参数说明

**[index]** 代表要运行的算法，具体以./sample_alg_video --help中的提示为准。

**[model_file_directory]** 模型目录， 可不设置，默认从当前目录读取算法模型文件

### **1.3.** 使用示例

- ./sample_alg_video 0

### **1.4.** 注意事项

- 运行该sample前，需要先加载rne驱动，insmod /usr/lib/modules/rne_driver.ko
