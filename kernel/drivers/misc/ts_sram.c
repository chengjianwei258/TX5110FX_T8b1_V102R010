/*
 * Copyright (C) 2023 TsingMicro.
 * sram driver.
 */
#include <linux/err.h>
#include <linux/errno.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/of_device.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/uaccess.h>
#include <linux/reset.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/miscdevice.h>
#include <linux/delay.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/mm.h>
#include <linux/fs.h>
#include <linux/types.h>
#include <linux/moduleparam.h>
#include <linux/slab.h>
#include <linux/ioctl.h>
#include <linux/cdev.h>
#include <linux/string.h>
#include <linux/list.h>
#include <linux/pci.h>
#include <linux/gpio.h>
#include <asm/siginfo.h>
#include <linux/pid.h>
#include <linux/sched/signal.h>
#include <linux/pid_namespace.h>
#include <linux/of_reserved_mem.h>
#include <linux/reset.h>

#define TS_SRAM_BACKUP		0
#define TS_SRAM_RESTORE		1

struct sram_mng {
	struct platform_device *pdev;

	dma_addr_t mem_addr;
	resource_size_t mem_size;
	void __iomem *mem_base;
	void *mem_backup;

	unsigned int suspend_cnt;
	unsigned int resume_cnt;
};

static int sram_probed;

static int ts_sram_remap_mem(struct platform_device *pdev)
{
	struct sram_mng *mng = platform_get_drvdata(pdev);
	struct resource *res;
	struct device *dev = &pdev->dev;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	mng->mem_addr = res->start;
	mng->mem_size = resource_size(res);
	mng->mem_base = devm_ioremap_resource(dev, res);
	if (IS_ERR(mng->mem_base)) {
		dev_err(dev, "remap mem space failed\n");
		return PTR_ERR(mng->mem_base);
	}
	dev_info(dev, "mem_addr 0x%x, size 0x%x, mem_base 0x%p\n",
		mng->mem_addr, mng->mem_size, mng->mem_base);

	mng->mem_backup = (void *)__get_free_pages(GFP_KERNEL | __GFP_ZERO,
		get_order(mng->mem_size));
	if (!mng->mem_backup) {
		dev_err(dev, "get mem_backup pages failed\n");
		return -ENOMEM;
	}
	dev_info(dev, "mem_backup 0x%p\n", mng->mem_backup);
	return 0;
}

static int ts_sram_backup(struct platform_device *pdev)
{
	struct sram_mng *mng = platform_get_drvdata(pdev);
	//struct device *dev = &pdev->dev;

	if ((mng->mem_backup != NULL) && (mng->mem_base != NULL)) {
		memcpy(mng->mem_backup, mng->mem_base, mng->mem_size);
		//dev_info(dev, "backup sram 0x%p -> 0x%p\n",
			//mng->mem_base, mng->mem_backup);
		return 0;
	}

	return -EFAULT;
}

static int ts_sram_restore(struct platform_device *pdev)
{
	struct sram_mng *mng = platform_get_drvdata(pdev);
	//struct device *dev = &pdev->dev;

	if ((mng->mem_backup != NULL) && (mng->mem_base != NULL)) {
		memcpy(mng->mem_base, mng->mem_backup, mng->mem_size);
		//dev_info(dev, "restore sram 0x%p -> 0x%p\n",
			//mng->mem_backup, mng->mem_base);
		return 0;
	}

	return -EFAULT;
}

static int ts_sram_resume(struct platform_device *pdev)
{
	/* do nothing */
	return 0;
}

static int __maybe_unused ts_sram_plat_suspend(struct device *dev)
{
	struct platform_device *pdev = container_of(dev, struct platform_device, dev);
	struct sram_mng *mng = platform_get_drvdata(pdev);
	int ret = ts_sram_restore(pdev);
	mng->suspend_cnt++;

	//dev_info(dev, "[%s] enter, dev 0x%p\n", __func__, dev);
	//dev_info(dev, "suspend_cnt 0x%x, ret %d\n", mng->suspend_cnt, ret);
	return ret;
}

static int __maybe_unused ts_sram_plat_resume(struct device *dev)
{
	struct platform_device *pdev = container_of(dev, struct platform_device, dev);
	struct sram_mng *mng = platform_get_drvdata(pdev);
	int ret = ts_sram_resume(pdev);
	mng->resume_cnt++;

	//dev_info(dev, "[%s] enter, dev 0x%p\n", __func__, dev);
	//dev_info(dev, "resume_cnt 0x%x, ret %d\n", mng->resume_cnt, ret);
	(void)ret;
	return 0;
}

static ssize_t ts_sram_stat_show(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	struct platform_device *pdev = container_of(dev, struct platform_device, dev);
	struct sram_mng *mng = platform_get_drvdata(pdev);
	int len = 0;

	len += sprintf(buf + len, "mem_addr    : 0x%x\n", mng->mem_addr);
	len += sprintf(buf + len, "mem_size    : 0x%x\n", mng->mem_size);
	len += sprintf(buf + len, "mem_base    : 0x%p\n", mng->mem_base);
	len += sprintf(buf + len, "mem_backup  : 0x%p\n", mng->mem_backup);
	len += sprintf(buf + len, "suspend_cnt : 0x%x\n", mng->suspend_cnt);
	len += sprintf(buf + len, "resume_cnt  : 0x%x\n", mng->resume_cnt);
	len += sprintf(buf + len, "------------------------\n");
	return len;
}

static ssize_t ts_sram_stat_store(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	struct platform_device *pdev = container_of(dev, struct platform_device, dev);
	unsigned long val;
	int err;

	err = kstrtoul(buf, 0, &val);
	if (err)
		return err;

	if (val == TS_SRAM_BACKUP) {
		dev_info(dev, "backup sram by sysfs\n");
		ts_sram_backup(pdev);
	} else if (val == TS_SRAM_RESTORE) {
		dev_info(dev, "restore sram by sysfs\n");
		ts_sram_restore(pdev);
	} else {
		dev_info(dev, "invalid input %lu\n", val);
	}

	return count;
}

static DEVICE_ATTR(sram_stat, 0644,
	ts_sram_stat_show, ts_sram_stat_store);

static int ts_sram_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct sram_mng *mng;
	int ret;

	if (sram_probed) {
		dev_info(dev, "ts sram already probed\n");
		return 0;
	}

	mng = devm_kzalloc(dev, sizeof(*mng), GFP_KERNEL);
	if (!mng)
		return -ENOMEM;

	mng->pdev = pdev;
	platform_set_drvdata(pdev, mng);

	/* Obtain and remap controller address. */
	ret = ts_sram_remap_mem(pdev);
	if (ret) {
		dev_err(dev, "failed to remap mem\n");
		return ret;
	}

	ts_sram_backup(pdev);

	ret = device_create_file(dev, &dev_attr_sram_stat);
	if (ret) {
		dev_err(dev, "failed to create attr stat\n");
		return ret;
	}

	sram_probed = true;
	return 0;
}

static int ts_sram_remove(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct sram_mng *mng = platform_get_drvdata(pdev);

	if (mng->mem_backup) {
		free_pages((long unsigned int)mng->mem_backup, get_order(mng->mem_size));
		mng->mem_backup = NULL;
	}

	device_remove_file(dev, &dev_attr_sram_stat);
	return 0;
}

static const struct of_device_id sram_dt_ids[] = {
	{
		.compatible = "ts,sram",
		.data = (void *)0,
	},
	{ /* end of table */ }
};

static const struct dev_pm_ops ts_sram_plat_pm_ops = {
	SET_LATE_SYSTEM_SLEEP_PM_OPS(ts_sram_plat_suspend, ts_sram_plat_resume)
};

MODULE_DEVICE_TABLE(of, sram_dt_ids);

static struct platform_driver ts_sram_platform_driver = {
	.probe = ts_sram_probe,
	.remove = ts_sram_remove,
	.driver = {
		.name = "ts_sram",
		.pm = &ts_sram_plat_pm_ops,
		.of_match_table = sram_dt_ids,
	},
};

module_platform_driver(ts_sram_platform_driver);

MODULE_DESCRIPTION("SRAM Driver");
MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("TsingMicro");
