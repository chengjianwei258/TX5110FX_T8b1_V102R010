
#include <linux/module.h>
#include <linux/platform_device.h>

#include "font_digits_argb1555.h"
#include <linux/time.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <soc/ts/wrap/dma-mapping.h>
#include <linux/cdev.h>

typedef enum {
	TS_VENC_OSD_ARGB1555	= 0,
	TS_VENC_OSD_ARGB8888	= 0x1,
	TS_VENC_OSD_1BIT		= 0x2,
	TS_VENC_OSD_2BIT		= 0x3,
	TS_VENC_OSD_4BIT		= 0x4,
}TS_VENC_OSD_FORMAT_E;

typedef struct ts_VENC_OSD_ATTR_S{
	int venc_chn;
	int enable;
	int x;
	int y;
	int width;
	int height;
	int invertcoloren;
	TS_VENC_OSD_FORMAT_E format;
}VENC_OVERLAY_ATTR_S;

extern void *ts_kmalloc(size_t size, gfp_t flags);
extern void *ts_kzalloc(size_t size, gfp_t flags);
extern void ts_dev_set_drvdata(struct device *dev, void *data);
extern void ts_platform_set_drvdata(struct platform_device *pdev, void *data);
extern void *ts_dma_alloc_coherent(struct device *dev, size_t size,
		dma_addr_t *dma_handle, gfp_t flag);
extern void ts_dma_free_coherent(struct device *dev, size_t size,
		void *cpu_addr, dma_addr_t dma_handle);
extern struct cdev *ts_alloc_st_cdev(void);
extern int venc_set_osd(canvas_cfg_t *canvas_buf, VENC_OVERLAY_ATTR_S *overlay_attr);

struct osd_dev {
	struct class *class;
	struct device *dev;
	struct cdev *cdev;
	dev_t devno;
};

struct osd_dev *g_osd_dev;

struct platform_device *g_pOsdDev;

#define TS_OSD_CLASS_NAME "k_osd"

#define MODULE_NAME "k_osd"

#define MAX_OSD_DEVICE_NUM 1

static struct task_struct *osd_thread;
canvas_cfg_t canvas_buf;

static int g_osd_thread_flag = 0;

static void cleanup_thread(void)
{
    // 请求线程停止（会唤醒线程，使其检查 kthread_should_stop()）
    g_osd_thread_flag = 0;//kthread_stop(osd_thread);
    printk(KERN_INFO "Kernel thread stopped.\n");

}

void draw_char_at(int x, int y, int width, int height, int byte_piexl, int piexl_bytes, const uint8_t* glyph, void *virAddr)
{
	int row;
	int col;
	unsigned char *ptr_str = (unsigned char *)virAddr;
    for (row = 0; row < height; row++) {
        for (col = 0; col < byte_piexl * piexl_bytes; col++) {
            ptr_str[(y + row) * width + (x + col)] = glyph[row * byte_piexl * piexl_bytes + col];
        }
    }
}

static int osd_thread_func(void *data)
{
	int ret = 0;
	struct timeval now;
	struct tm current_time;
	struct timeval pre_now;
	char time_str[32] = {0}; // "HH:MM:SS" + null terminator
	int i;
	int chn;
	// 计算起始x坐标
	int x_offset = 0;
	VENC_OVERLAY_ATTR_S overlay_attr;
	//dma_addr_t dma_phy_addr;
#if 0
	struct file *file;
	loff_t pos;
#endif
	int digit_num_argb1555_piexl = 12;
	
	int digit_colon_argb1555_piexl = 8;
	
	int digit_null_argb1555_piexl = 8;

	int digit_argb1555_byte_piexl = 28;

	//unsigned char *time_ptr = "2025:12:24 17:06:06";
	uint32_t bite_width = digit_colon_argb1555_piexl * 4 + digit_num_argb1555_piexl * 14 + digit_null_argb1555_piexl;

	uint32_t canvas_width = bite_width * BYTES_FOR_ONE_PIXEL;
	uint32_t canvas_height = digit_argb1555_byte_piexl;
	printk(KERN_INFO "width = %d\n", canvas_width);

	canvas_buf.size = canvas_width * canvas_height;
	canvas_buf.kviraddr = ts_dma_alloc_coherent(&g_pOsdDev->dev, PAGE_ALIGN(canvas_buf.size), &canvas_buf.phyaddr, GFP_KERNEL|GFP_DMA);
	if(canvas_buf.kviraddr == NULL)
	{
		printk(KERN_INFO "My kernel osd thread ERROR!\n");
		return 0;
	}

    printk(KERN_INFO "My kernel osd thread started!\n");

    // 线程主循环
    while (g_osd_thread_flag) {
	    // 获取当前时间
	    do_gettimeofday(&now);
	    time_to_tm(now.tv_sec, 0, &current_time);
	#if 1
		if(pre_now.tv_sec == now.tv_sec)
		{
			msleep(10);
			continue;
		}
		else
		{
			pre_now.tv_sec = now.tv_sec;
		}
		#endif
	    // 3. 打印（注意：tm_year 是自 1900 年起的年数，tm_mon 从 0 开始）
	    snprintf(time_str, sizeof(time_str), "%04ld:%02d:%02d %02d:%02d:%02d",
	           current_time.tm_year + 1900,
	           current_time.tm_mon + 1,
	           current_time.tm_mday,
	           current_time.tm_hour,
	           current_time.tm_min,
	           current_time.tm_sec);
		x_offset = 0;
		memset(canvas_buf.kviraddr, 0, canvas_buf.size);
	    // 绘制每个字符
	    for (i = 0; time_str[i] != '\0'; i++) {
	        if (time_str[i] == ':') {
	            draw_char_at(x_offset, 0, canvas_width, canvas_height, 
								digit_colon_argb1555_piexl, BYTES_FOR_ONE_PIXEL, 
									digits_with_colon_argb1555[10], canvas_buf.kviraddr);
	            x_offset += digit_colon_argb1555_piexl * BYTES_FOR_ONE_PIXEL; // 冒号宽度所占像素
	        }
			else if(time_str[i] == ' ') {
				draw_char_at(x_offset, 0, canvas_width, canvas_height, 
								digit_null_argb1555_piexl,  BYTES_FOR_ONE_PIXEL, 
									digits_with_colon_argb1555[11], canvas_buf.kviraddr);
				x_offset += digit_null_argb1555_piexl * BYTES_FOR_ONE_PIXEL;
			}
			else {
	            int digit = time_str[i] - '0';
	            draw_char_at(x_offset, 0, canvas_width, canvas_height, 
	            				digit_num_argb1555_piexl, BYTES_FOR_ONE_PIXEL, 
	            					digits_with_colon_argb1555[digit], canvas_buf.kviraddr);
	            x_offset += digit_num_argb1555_piexl * BYTES_FOR_ONE_PIXEL; // 每个数字宽度所占像素
	        }
	    }

		#if 0
		file = filp_open("/mnt/osd", O_WRONLY | O_CREAT | O_APPEND, 0644);
		if (IS_ERR(file)) {
			pr_err("[in] failed to open file, error: %ld\n", PTR_ERR(file));
			continue;
		}
		pos = 0;
		vfs_write(file, canvas_buf.kviraddr, canvas_buf.size, &pos);

		filp_close(file, NULL);
		#endif
		#if 1
		//main stream
		chn = 0;

		overlay_attr.venc_chn = chn;
		overlay_attr.width = bite_width;
		overlay_attr.height = canvas_height;
		overlay_attr.x = 0;
		overlay_attr.y = 0;
		overlay_attr.format = TS_VENC_OSD_ARGB1555;
		overlay_attr.enable = 1;
		overlay_attr.invertcoloren = 1;
		ret = venc_set_osd(&canvas_buf, &overlay_attr);
		if(ret != 0)
		{
			cleanup_thread();
			break;
		}

		#endif
		//sub stream
		chn = 1;

		overlay_attr.venc_chn = chn;
		overlay_attr.width = bite_width;
		overlay_attr.height = canvas_height;
		overlay_attr.x = 0;
		overlay_attr.y = 0;
		overlay_attr.format = TS_VENC_OSD_ARGB1555;
		overlay_attr.invertcoloren = 1;
		overlay_attr.enable = 1;
		ret = venc_set_osd(&canvas_buf, &overlay_attr);
		if(ret != 0)
		{
			cleanup_thread();
			break;
		}

		//msleep(1000);
    }
	if(canvas_buf.phyaddr != 0)
	{
		ts_dma_free_coherent(&g_pOsdDev->dev, PAGE_ALIGN(canvas_buf.size), canvas_buf.kviraddr,
		canvas_buf.phyaddr);
	}

    printk(KERN_INFO "My kernel thread exiting.\n");
    return 0;
}

static int osd_init(void)
{
	g_osd_thread_flag = 1;
	osd_thread = kthread_run(osd_thread_func, NULL, "osd_kthread");
	if (IS_ERR(osd_thread)) {
		printk(KERN_ERR "Failed to create thread\n");
		return PTR_ERR(osd_thread);
	}

	return 0;
}

static int osd_deinit(void)
{
	//venc_set_osd(canvas_buf.phyaddr, 0, 0, 0);
	cleanup_thread();
	//msleep(10);
	return 0;
}

static int osd_open(struct inode *node, struct file *filp)
{
	return 0;
}

static int osd_close(struct inode *node, struct file *filp)
{
	return 0;
}

static long osd_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	return 0;
}

static const struct file_operations osd_fops = {
	.owner = THIS_MODULE,
	.open = osd_open,
	.release = osd_close,
	.unlocked_ioctl = osd_ioctl,
};

static int osd_device_node_init(struct osd_dev *pOsd)
{
	int ret = 0;

	ret = alloc_chrdev_region(&pOsd->devno, 0, MAX_OSD_DEVICE_NUM, TS_OSD_CLASS_NAME);
	if (ret < 0) {
		pr_err("Error %d while alloc chrdev kppl\n", ret);
		goto err_req_cdev;
	}
#if 1
	pOsd->cdev = ts_alloc_st_cdev();
	if (!pOsd->cdev) {
		pr_err("Error %d while alloc cdev kppl\n", ret);
		goto err_req_cdev;
	}

	cdev_init(pOsd->cdev, &osd_fops);
	pOsd->cdev->owner = THIS_MODULE;
	ret = cdev_add(pOsd->cdev, pOsd->devno, MAX_OSD_DEVICE_NUM);
	if (ret) {
		pr_err("Error %d while adding kppl cdev\n", ret);
		goto err_req_cdev;
	}
#endif
	pOsd->class = class_create(THIS_MODULE, TS_OSD_CLASS_NAME);
	if (IS_ERR(pOsd->class)) {
		ret = -EINVAL;
		pr_err("Error kppl class create\n");
		goto err_create_class;
	}

	pOsd->dev = device_create(pOsd->class, NULL, MKDEV(MAJOR(pOsd->devno), 0), NULL, TS_OSD_CLASS_NAME);
	if (IS_ERR(pOsd->dev)) {
		ret = -EINVAL;
		pr_err("kppl device create fail\n");
		goto err_dev;
	}

	return ret;

err_dev:
	device_destroy(pOsd->class, MKDEV(MAJOR(pOsd->devno), 0));
err_create_class:
	//cdev_del(pOsd->cdev);
err_req_cdev:
	unregister_chrdev_region(pOsd->devno, MAX_OSD_DEVICE_NUM);
	return ret;
}

static int ts_fast_osd_probe(struct platform_device *pdev)
{
	struct osd_dev *p_osd;
	int ret = 0;
	g_pOsdDev = pdev;

	p_osd = ts_kzalloc(sizeof(struct osd_dev), GFP_KERNEL);
	if (!p_osd) {
		pr_err("kzmalloc kppl err\n");
		return -1;
	}

	ret = osd_device_node_init(p_osd);
	if(ret != 0)
	{
		pr_err("osd node init err\n");
		return -1;
	}

	ts_dev_set_drvdata(p_osd->dev, p_osd);

	ts_platform_set_drvdata(pdev, p_osd);

	g_osd_dev = p_osd;
	osd_init();
	return 0;
}

static int ts_fast_osd_remove(struct platform_device *pdev)
{
	osd_deinit();
	return 0;
}

static const struct of_device_id ts_fast_osd_match_table[] = {
	{ .compatible = "ts,k_osd", },
	{},
};

static struct platform_driver fast_osd_driver = {
	.driver = {
		.name   = "k_osd",
		.owner = THIS_MODULE,
		.of_match_table = ts_fast_osd_match_table,
	},
	.probe      = ts_fast_osd_probe,
	.remove     = ts_fast_osd_remove,
};

int __init osd_fast_module_init(void)
{
	int ret;

	ret = platform_driver_register(&fast_osd_driver);

	return 0;
}

EXPORT_SYMBOL(osd_fast_module_init);


static void __exit osd_fast_module_deinit(void)
{
	platform_driver_unregister(&fast_osd_driver);
}

module_exit(osd_fast_module_deinit);

