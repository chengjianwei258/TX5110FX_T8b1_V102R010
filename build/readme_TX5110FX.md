## TX5110FX 发布lunch说明

### 1.1. 硬件连接说明

lunch 901/902/904/913如下图：

#
![ccc]( ./hardware/TX5110FX/lunch901_902_904_913.jpg "")

主板：TX5110_QFN88L_EVB_C090_V1P0 x 1

芯片：TX5110CV206

sensor板：CSP35_MOD_C090_V1P0(OS04L10-1B) x 2

仅提供参考，更详细请参考发布文档《TX5110CV206开发板使用说明.pdf》
#

lunch 910如下图:

#
![ccc]( ./hardware/TX5110FX/lunch910.jpg "")

主板：TX5110_QFN88L_EVB_C090_V1P0 x 1

芯片：TX5110CV206

sensor板：CSP41_MOD_C090_V1P0(CV2003) x 2

仅提供参考，更详细请参考发布文档《TX5110CV206开发板使用说明.pdf》
#

lunch 912如下图:

#
![ccc]( ./hardware/TX5110FX/lunch912.jpg "")

主板：TX5110_QFN88L_EVB_C090_V1P0 x 1

转接板：GP_CTB_STD_SW_C090_V1P0 x 1

芯片：TX5110CV206

sensor板：CSP35_MOD_C090_V1P0(GC20C3) x 3

仅提供参考，更详细请参考发布文档《TX5110CV206开发板使用说明.pdf》
#

### 1.2. 烧录说明


<table border="1" cellpadding="5" cellspacing="0" style="border-collapse: collapse; width: 100%;">
    <thead>
        <tr>
            <th style="text-align: left; background-color: #333;">lunch</th>
            <th style="text-align: left; background-color: #333;">烧录类型</th>
            <th style="text-align: left; background-color: #333;">操作步骤</th>
        </tr>
    </thead>
    <tbody>
        <tr>
            <td style="vertical-align: top;" rowspan="2">901</td>
            <td style="vertical-align: top;">固件烧录（uart启动烧录）</td>
            <td style="vertical-align: top;">
                1. 进入uart烧录方式特殊（1下，2上，3上），需参考发布文档《TX5110 Linux SDK安装及升级使用说明.pdf》 <br>
                2. 根据提示先用ymodem传输烧录<br>
                   fip_uart_tx5110cv206_evb_ddr2_1333.bin<br>
                3. 根据提示先用ymodem传输烧录fip_uart_tx5110cv206_evb_ddr2_1333.bin<br>
                4. 此时应该会引导到uboot，再烧录，分别对应以下命令：<br>
                   run update_fip_spinor<br>
                   run update_rootfs_spinor<br>
                   run update_kernel_spinor<br>
                   run update_usrfs_spinor<br>
                5. 断电，将bootpin拨到从存储启动模式（1下，2上，3上），重启即可
            </td>
        </tr>
        <tr>
            <td style="vertical-align: top;">固件烧录（uboot中烧录）</td>
            <td style="vertical-align: top;">
                1. 将bootpin拨到从存储启动模式（1下,2上,3上）<br>
                2. 进入uboot（连续按b键）<br>
                3. 执行以下命令：<br>
                   run update_fip_spinor<br>
                   run update_rootfs_spinor<br>
                   run update_kernel_spinor<br>
                   run update_usrfs_spinor<br>
                4. 重启即可
            </td>
        </tr>
        <tr>
            <td style="vertical-align: top;" rowspan="2">902</td>
            <td style="vertical-align: top;">固件烧录（uart启动烧录）</td>
            <td style="vertical-align: top;">
                1. 进入uart烧录方式特殊（1下，2上，3上），需参考发布文档《TX5110 Linux SDK安装及升级使用说明.pdf》 <br>
                2. 根据提示先用ymodem传输烧录<br>
                   fip_uart_tx5110cv206_evb88fast_ddr2_1333_fast.bin<br>
                3. 根据提示先用ymodem传输烧录fip_tx5110cv206_evb88fast_ddr2_1333_fast.bin<br>
                4. 此时应该会引导到uboot，再烧录，分别对应以下命令：<br>
                   run update_fip_spinor<br>
                   run update_rootfs_spinor<br>
                   run update_usrfs_spinor<br>
                5. 断电，将bootpin拨到从存储启动模式（1下，2上，3上），重启即可
            </td>
        </tr>
        <tr>
            <td style="vertical-align: top;">固件烧录（uboot中烧录）</td>
            <td style="vertical-align: top;">
                1. 将bootpin拨到从存储启动模式（1下,2上,3上）<br>
                2. 进入uboot（连续按b键）<br>
                3. 执行以下命令：<br>
                   run update_fip_spinor<br>
                   run update_rootfs_spinor<br>
                   run update_usrfs_spinor<br>
                4. 重启即可
            </td>
        </tr>
        <tr>
            <td style="vertical-align: top;" rowspan="2">904</td>
            <td style="vertical-align: top;">固件烧录（uart启动烧录）</td>
            <td style="vertical-align: top;">
                1. 进入uart烧录方式特殊（1下，2上，3上），需参考发布文档《TX5110 Linux SDK安装及升级使用说明.pdf》 <br>
                2. 根据提示先用ymodem传输烧录<br>
                   fip_uart_tx5110cv206_evbnand_ddr2_1333_qspi_51MHz.bin<br>
                3. 根据提示先用ymodem传输烧录fip_tx5110cv206_evbnand_ddr2_1333_qspi_51MHz.bin<br>
                4. 此时应该会引导到uboot，再烧录，分别对应以下命令：<br>
                   run update_fip_spinor<br>
                   run update_rootfs_spinor<br>
                   run update_kernel_spinor<br>
                   run update_usrfs_spinor<br>
                5. 断电，将bootpin拨到从存储启动模式（1下，2上，3上），重启即可
            </td>
        </tr>
        <tr>
            <td style="vertical-align: top;">固件烧录（uboot中烧录）</td>
            <td style="vertical-align: top;">
                1. 将bootpin拨到从存储启动模式（1下,2上,3上）<br>
                2. 进入uboot（连续按b键）<br>
                3. 执行以下命令：<br>
                   run update_fip_spinor<br>
                   run update_rootfs_spinor<br>
                   run update_kernel_spinor<br>
                   run update_usrfs_spinor<br>
                4. 重启即可
            </td>
        </tr>
        <tr>
            <td style="vertical-align: top;" rowspan="2">910</td>
            <td style="vertical-align: top;">固件烧录（uart启动烧录）</td>
            <td style="vertical-align: top;">
                1. 进入uart烧录方式特殊（1下，2上，3上），需参考发布文档《TX5110 Linux SDK安装及升级使用说明.pdf》 <br>
                2. 根据提示先用ymodem传输烧录<br>
                   fip_uart_tx5110cv206_aovonevb_ddr2_1333_aovonevb.bin<br>
                3. 根据提示先用ymodem传输烧录fip_tx5110cv206_aovonevb_ddr2_1333_aovonevb.bin<br>
                4. 此时应该会引导到uboot，再烧录，分别对应以下命令：<br>
                   run update_fip_spinor<br>
                   run update_rootfs_spinor<br>
                   run update_kernel_spinor<br>
                   run update_usrfs_spinor<br>
                5. 断电，将bootpin拨到从存储启动模式（1下，2上，3上），重启即可
            </td>
        </tr>
        <tr>
            <td style="vertical-align: top;">固件烧录（uboot中烧录）</td>
            <td style="vertical-align: top;">
                1. 将bootpin拨到从存储启动模式（1下,2上,3上）<br>
                2. 进入uboot（连续按b键）<br>
                3. 执行以下命令：<br>
                   run update_fip_spinor<br>
                   run update_rootfs_spinor<br>
                   run update_kernel_spinor<br>
                   run update_usrfs_spinor<br>
                4. 重启即可
            </td>
        </tr>
        <tr>
            <td style="vertical-align: top;" rowspan="2">912</td>
            <td style="vertical-align: top;">固件烧录（uart启动烧录）</td>
            <td style="vertical-align: top;">
                1. 进入uart烧录方式特殊（1下，2上，3上），需参考发布文档《TX5110 Linux SDK安装及升级使用说明.pdf》 <br>
                2. 根据提示先用ymodem传输烧录<br>
                   fip_uart_tx5110cv206_evbTrip_ddr2_1333_qspi_51MHz.bin<br>
                3. 根据提示先用ymodem传输烧录fip_tx5110cv206_evbTrip_ddr2_1333_qspi_51MHz.bin<br>
                4. 此时应该会引导到uboot，再烧录，分别对应以下命令：<br>
                   run update_fip_spinor<br>
                   run update_rootfs_spinor<br>
                   run update_kernel_spinor<br>
                   run update_usrfs_spinor<br>
                5. 断电，将bootpin拨到从存储启动模式（1下，2上，3上），重启即可
            </td>
        </tr>
        <tr>
            <td style="vertical-align: top;">固件烧录（uboot中烧录）</td>
            <td style="vertical-align: top;">
                1. 将bootpin拨到从存储启动模式（1下,2上,3上）<br>
                2. 进入uboot（连续按b键）<br>
                3. 执行以下命令：<br>
                   run update_fip_spinor<br>
                   run update_rootfs_spinor<br>
                   run update_kernel_spinor<br>
                   run update_usrfs_spinor<br>
                4. 重启即可
            </td>
        </tr>
        <tr>
            <td style="vertical-align: top;" rowspan="2">913</td>
            <td style="vertical-align: top;">固件烧录（uart启动烧录）</td>
            <td style="vertical-align: top;">
                1. 进入uart烧录方式特殊（1下，2上，3上），需参考发布文档《TX5110 Linux SDK安装及升级使用说明.pdf》 <br>
                2. 根据提示先用ymodem传输烧录<br>
                   fip_uart_tx5110cv206_evb88-battery-cam_ddr2_1333_battery-cam.bin<br>
                3. 根据提示先用ymodem传输烧录fip_tx5110cv206_evb88-battery-cam_ddr2_1333_battery-cam.bin<br>
                4. 此时应该会引导到uboot，再烧录，分别对应以下命令：<br>
                   run update_fip_spinor<br>
                   run update_rootfs_spinor<br>
                   run update_usrfs_spinor<br>
                5. 断电，将bootpin拨到从存储启动模式（1下，2上，3上），重启即可
            </td>
        </tr>
        <tr>
            <td style="vertical-align: top;">固件烧录（uboot中烧录）</td>
            <td style="vertical-align: top;">
                1. 将bootpin拨到从存储启动模式（1下,2上,3上）<br>
                2. 进入uboot（连续按b键）<br>
                3. 执行以下命令：<br>
                   run update_fip_spinor<br>
                   run update_rootfs_spinor<br>
                   run update_usrfs_spinor<br>
                4. 重启即可
            </td>
        </tr>
    </tbody>
</table>


### 1.3. 功能与差异说明

1、lunch 901 支持双目1080P出流，采用OS04L10 sensor,64M 内置ddr,普通系统。

2、lunch 902 支持双目1080P出流，采用OS04L10 sensor,64M 内置ddr,快起系统（文件系统有裁剪，kernel配置有差异）。

3、lunch 904 支持双目1080P出流，采用OS04L10 sensor,64M 内置ddr,普通系统，nandflash存储介质。

4、lunch 910 支持双目1080p出流，采用cv2003 sensor，64M 内置ddr,aov。

5、lunch 912 支持三目1080p出流，采用gc20c3 sensor, 64M 内置ddr,普通系统。

6、lunch 913 支持双目1080p出流，采用OS04L10 sensor,64M 内置ddr,电池相机。






