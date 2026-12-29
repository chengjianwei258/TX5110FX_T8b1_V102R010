wpa_supplicant 2.10 交叉编译说明
================================

一、版本与功能
--------------
- wpa_supplicant：2.10（同时编译 wpa_cli）
- OpenSSL：1.1.1w（静态）
- libnl：3.11.0（静态）
- 目标平台：ARM32 / uClibc-ng，EABI5
- 链接方式：全静态可执行文件，设备上无需额外库

保留功能：
- WPA2-PSK
- PMF / 802.11w
- 11ac / 11ax
- nl80211 驱动
- wpa_ctrl 控制接口

已裁剪：
- WPA3-SAE
- EAP / WPA-Enterprise
- WPS、P2P、AP、Mesh、DBus
- 标准输出调试日志


二、目录说明
------------
build_wpa_supplicant.sh  编译脚本
dl/                      源码包
  wpa_supplicant-2.10.tar.gz
  openssl-1.1.1w.tar.gz
  libnl-3.11.0.tar.gz
out/bin/                 最终产物
  wpa_supplicant
  wpa_cli
out/sysroot/             OpenSSL/libnl 的已构建静态库和头文件缓存（含版本标记）


三、环境要求
------------
Linux 主机，且具备：
- curl、tar、make
- perl（编译 OpenSSL 需要）
- pkg-config
- bison、flex（编译 libnl 需要）

交叉编译器默认路径：
/home/lxin/work/work/gk7203/sdk/XMIPCLinuxV200R001C00SPC023/tools/linux/toolchains/arm-gcc12.2.0-linux-uclibceabi/bin/arm-gcc12.2.0-linux-uclibceabi-

可修改脚本顶部的 CROSS_COMPILE，或编译时通过环境变量覆盖。


四、编译
--------
cd /home/lxin/work/work/gk7203/some/wifi/wpa
./build_wpa_supplicant.sh

常用选项：
./build_wpa_supplicant.sh --help    查看帮助
JOBS=8 ./build_wpa_supplicant.sh    指定并行编译线程数
STATIC=0 ./build_wpa_supplicant.sh  依赖库静态、libc 动态（体积更小，设备需带 libc）
CROSS_COMPILE=/path/to/arm-xxx- ./build_wpa_supplicant.sh

本地优先逻辑：
1. 先检测 out/sysroot 中已构建的 OpenSSL/libnl，版本标记匹配则直接复用；
2. 再检测 build/ 中已解压源码；
3. 再检测 dl/ 中源码包；
4. 以上都没有才联网下载。

依赖版本变化时会自动清理 out/sysroot 并重新构建。
手动下载源码时，文件名必须与 dl/ 中要求的文件名一致。


五、清理
--------
./build_wpa_supplicant.sh --clean
    删除 build/ 和 out/，保留 dl/ 源码包，然后重新编译。

rm -rf build
    只删除构建目录，保留 out/bin 产物、out/sysroot 缓存和 dl/ 源码包。

rm -rf build out
    只保留脚本和 dl/ 源码包，最终二进制也会被删除。


六、产物与运行
--------------
out/bin/wpa_supplicant   804,672 字节（约 786K）
out/bin/wpa_cli          141,124 字节（约 138K）

两个文件均为 ARM32 静态链接、已 strip，可直接拷贝到设备运行。

示例：
wpa_supplicant -i wlan0 -c /etc/wpa_supplicant.conf -B
wpa_cli -i wlan0 scan
wpa_cli -i wlan0 add_network
wpa_cli -i wlan0 status

wpa_cli 未启用 readline/行编辑，以保持静态和小体积；普通命令和交互模式可用。


七、注意事项
------------
1. 当前不支持 WPA3-only AP。
   WPA2/WPA3 混合 AP 会使用 WPA2 连接。
   如需 WPA3-SAE：需要启用 CONFIG_SAE，并让 OpenSSL 开启 EC（去掉 no-ec），
   体积会超过 1MB（实测约 1.05MB）。

2. 调试输出已关闭以减小体积。
   如需现场日志，编辑脚本中的 .config 段，去掉：
   CONFIG_NO_STDOUT_DEBUG=y
   然后重新编译。

3. 11ac/11ax 已编入；若只关心基本连接、不关心吞吐，可去掉
   CONFIG_IEEE80211AC / CONFIG_IEEE80211AX 以进一步减小体积。

4. OpenSSL 1.1.1w 是 1.1.1 分支的最后版本，已无后续安全更新。
   如安全要求较高，应评估升级 OpenSSL 3.x（体积会明显增加）。

5. 脚本按 wpa_supplicant 2.10 + OpenSSL 1.1.1w 定制。
   不要随意修改 WPA_VER / OPENSSL_VER，否则 Configure 选项和裁剪配置可能需要同步调整。
