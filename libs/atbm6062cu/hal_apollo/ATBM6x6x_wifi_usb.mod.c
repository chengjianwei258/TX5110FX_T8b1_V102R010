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

#ifdef CONFIG_RETPOLINE
MODULE_INFO(retpoline, "Y");
#endif

static const char __module_depends[]
__used
__attribute__((section(".modinfo"))) =
"depends=cfg80211";

MODULE_ALIAS("usb:v007Ap8888d*dc*dsc*dp*ic*isc*ip*in*");
MODULE_ALIAS("usb:v1B20p6052d*dc*dsc*dp*ic*isc*ip*in*");
MODULE_ALIAS("usb:v007Ap6052d*dc*dsc*dp*ic*isc*ip*in*");
MODULE_ALIAS("usb:v007Ap6055d*dc*dsc*dp*ic*isc*ip*in*");
MODULE_ALIAS("usb:v007Ap6162d*dc*dsc*dp*ic*isc*ip*in*");
MODULE_ALIAS("usb:v007Ap6164d*dc*dsc*dp*ic*isc*ip*in*");
MODULE_ALIAS("usb:v007Ap6165d*dc*dsc*dp*ic*isc*ip*in*");
MODULE_ALIAS("usb:v007Ap6063d*dc*dsc*dp*ic*isc*ip*in*");
MODULE_ALIAS("usb:v007Ap6064d*dc*dsc*dp*ic*isc*ip*in*");
