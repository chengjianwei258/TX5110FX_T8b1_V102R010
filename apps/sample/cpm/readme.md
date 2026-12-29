## sample_cpm

### 1.1. 功能介绍

sample_cpm 用于演示MPI_CPM模块接口的使用。可参考该示例进行cpm通路的快速应用开发，详细描述可参考配套《MPP开发参考》的相关章节。

### 1.2. 使用说明

./sample_cpm

#### 参数说明

无参数

### **1.3.** 使用示例

- ./sample_cpm

### **1.4.** 注意事项

- 一路2MP的sensor输入，vi和vpss走online在线模式
- vpss输出两路2MP通道，分别绑定到CPM的两路输入
- CPM的注册函数里，在输入的2MP yuv上画框，并定期交换框的颜色
- 画完框后，cpm将yuv送到下级VENC通道做编码