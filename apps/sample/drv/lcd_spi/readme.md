## sample_lcd_spi ##

#### 功能介绍 #### 
用于测试驱动控制 GC9108 SPI 接口 LCD 屏的功能, 主要功能如下:

   - 循环显示多种颜色 (共 14 种)
   - 刷新屏幕内容
   - 支持 `--help` 参数显示使用说明 

#### 使用介绍 ####

1. 使用命令
```shell
   Usage: 
      ./sample_lcd_spi [options]

   Options:
      -h, --help               显示此帮助信息

```shell

   Example:
      ./sample_lcd_spi           # 默认执行循环刷屏测试（显示颜色变化）
      ./sample_lcd_spi --help    # 显示帮助说明

注意: 运行此程序需要确保 `/dev/gc9108` 设备存在且驱动已加载

   ```