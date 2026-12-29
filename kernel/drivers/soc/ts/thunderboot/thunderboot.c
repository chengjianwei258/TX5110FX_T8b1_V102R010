#include <linux/init.h>

extern int sys_init(void);
extern int vpe_module_init(void);
extern int kppl_module_init(void);
extern int vpu_module_init(void);
extern int marker_proc_init(void);
extern int osd_fast_module_init(void);

static int __init thunder_boot(void)
{
	marker_proc_init();
	sys_init();
	vpe_module_init();
	vpu_module_init();
	kppl_module_init();
	osd_fast_module_init();

	return 0;
}
fs_initcall_sync(thunder_boot);
