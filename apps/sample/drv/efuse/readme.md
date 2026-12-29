## sample_efuse ##

#### 功能介绍 #### 
efuse 控制台工具, 用于在 Linux 系统中读取和写入 SoC 的 OTP (One-Time Programmable) 区域

支持以下功能:

   - 读取完整 efuse 显示（以十六进制格式展示）
   - 精确写入指定 word（4 字节）位置
   - 支持命令行展示帮助信息

#### 使用介绍 ####

1. 使用命令
```shell
   Usage:
      ./sample_efuse [options]
      ./sample_drv_efuse <read | write <word_index> <hex_value>>

   Options:
      read                             Read the eFuse data
      write <word_index> <hex_value>   Write data to the eFuse
      --help                           Show this help message
```shell

   Example:
      ./sample_efuse read
      ./sample_efuse write 13 0x12
      ./sample_efuse --help

注意: 写入 eFuse 是不可逆的, 执行前请仔细检查!!!
```