#include <linux/module.h>
#include <linux/vermagic.h>
#include <linux/compiler.h>

MODULE_INFO(vermagic, VERMAGIC_STRING);
MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__attribute__((section(".gnu.linkonce.this_module"))) = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};

MODULE_INFO(intree, "Y");

#ifdef CONFIG_RETPOLINE
MODULE_INFO(retpoline, "Y");
#endif

static const char __module_depends[]
__used
__attribute__((section(".modinfo"))) =
"depends=";

MODULE_ALIAS("of:N*T*Ccdns,qspi-nor");
MODULE_ALIAS("of:N*T*Ccdns,qspi-norC*");
MODULE_ALIAS("of:N*T*Cti,k2g-qspi");
MODULE_ALIAS("of:N*T*Cti,k2g-qspiC*");
MODULE_ALIAS("of:N*T*Cti,am654-ospi");
MODULE_ALIAS("of:N*T*Cti,am654-ospiC*");
MODULE_ALIAS("of:N*T*Cintel,lgm-qspi");
MODULE_ALIAS("of:N*T*Cintel,lgm-qspiC*");
MODULE_ALIAS("of:N*T*Cxlnx,versal-ospi-1.0");
MODULE_ALIAS("of:N*T*Cxlnx,versal-ospi-1.0C*");
MODULE_ALIAS("of:N*T*Cintel,socfpga-qspi");
MODULE_ALIAS("of:N*T*Cintel,socfpga-qspiC*");
MODULE_ALIAS("of:N*T*Ctsm,qspi-nand");
MODULE_ALIAS("of:N*T*Ctsm,qspi-nandC*");
