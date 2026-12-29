cmd_arch/arm/boot/dts/tsingmicro/ts-tx5110cv206-wifiptzliguan.dtb := mkdir -p arch/arm/boot/dts/tsingmicro/ ; /home/chengjianwei/tsing_5110/TX5110FX_T8b1_V102R010/prebuilts/host/gcc/gcc-ts-10.3-2023.10-x86_64-arm-none-linux-uclibcgnueabihf/bin/arm-ts-linux-uclibcgnueabihf-gcc -E -Wp,-MD,arch/arm/boot/dts/tsingmicro/.ts-tx5110cv206-wifiptzliguan.dtb.d.pre.tmp -nostdinc -I./scripts/dtc/include-prefixes -undef -D__DTS__ -x assembler-with-cpp -o arch/arm/boot/dts/tsingmicro/.ts-tx5110cv206-wifiptzliguan.dtb.dts.tmp arch/arm/boot/dts/tsingmicro/ts-tx5110cv206-wifiptzliguan.dts ; ./scripts/dtc/dtc -O dtb -o arch/arm/boot/dts/tsingmicro/ts-tx5110cv206-wifiptzliguan.dtb -b 0 -iarch/arm/boot/dts/tsingmicro/ -i./scripts/dtc/include-prefixes -Wno-unit_address_vs_reg -Wno-simple_bus_reg -Wno-unit_address_format -Wno-pci_bridge -Wno-pci_device_bus_num -Wno-pci_device_reg  -d arch/arm/boot/dts/tsingmicro/.ts-tx5110cv206-wifiptzliguan.dtb.d.dtc.tmp arch/arm/boot/dts/tsingmicro/.ts-tx5110cv206-wifiptzliguan.dtb.dts.tmp ; cat arch/arm/boot/dts/tsingmicro/.ts-tx5110cv206-wifiptzliguan.dtb.d.pre.tmp arch/arm/boot/dts/tsingmicro/.ts-tx5110cv206-wifiptzliguan.dtb.d.dtc.tmp > arch/arm/boot/dts/tsingmicro/.ts-tx5110cv206-wifiptzliguan.dtb.d

source_arch/arm/boot/dts/tsingmicro/ts-tx5110cv206-wifiptzliguan.dtb := arch/arm/boot/dts/tsingmicro/ts-tx5110cv206-wifiptzliguan.dts

deps_arch/arm/boot/dts/tsingmicro/ts-tx5110cv206-wifiptzliguan.dtb := \
  arch/arm/boot/dts/tsingmicro/ts-tx5110-wifiptzliguan.dtsi \
  scripts/dtc/include-prefixes/dt-bindings/interrupt-controller/arm-gic.h \
  scripts/dtc/include-prefixes/dt-bindings/interrupt-controller/irq.h \
  scripts/dtc/include-prefixes/dt-bindings/gpio/gpio.h \
  arch/arm/boot/dts/tsingmicro/ts-tx5110-clk.dtsi \
  scripts/dtc/include-prefixes/dt-bindings/clock/ts-tx5110-clk.h \
  arch/arm/boot/dts/tsingmicro/ts-tx5110-reset.dtsi \
  scripts/dtc/include-prefixes/dt-bindings/reset/ts-tx5110-resets.h \
  arch/arm/boot/dts/tsingmicro/ts-tx5110-wifiptzliguan-pinctrl.dtsi \
  scripts/dtc/include-prefixes/dt-bindings/pinctrl/pinctrl-ts-tx5110.h \

arch/arm/boot/dts/tsingmicro/ts-tx5110cv206-wifiptzliguan.dtb: $(deps_arch/arm/boot/dts/tsingmicro/ts-tx5110cv206-wifiptzliguan.dtb)

$(deps_arch/arm/boot/dts/tsingmicro/ts-tx5110cv206-wifiptzliguan.dtb):
