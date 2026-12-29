#include <net/atbm_mac80211.h>
#include <linux/nl80211.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/netdevice.h>
#include <linux/types.h>
#include <linux/slab.h>
#include <linux/skbuff.h>
#include <linux/kthread.h>
#include <linux/sched.h>
#include <linux/freezer.h>
#include <linux/inetdevice.h>
#include <net/net_namespace.h>
#include <linux/poll.h>
#include <linux/fs.h>
#include <linux/aio.h>
#include <linux/suspend.h>
#include <linux/reboot.h>

#include <linux/platform_device.h>
#include <linux/irq.h>
#include <linux/param.h>
#include <linux/bitops.h>
#include <linux/termios.h>
#include <linux/gpio.h>
#include <linux/of_gpio.h>
#include <linux/of_platform.h>
//#include <linux/pm_wakeirq.h>
#include <linux/string.h>
#include <linux/input.h>

#include "ieee80211_i.h"
#include "driver-ops.h"
static void  ieee80211_ble_dump(const char *string,u8 *mem,size_t len);
#ifdef CONFIG_ATBM_SUPPORT_BLUEZ
#include <net/bluetooth/bluetooth.h>
#include <net/bluetooth/hci_core.h>
#endif
#define IEEE80211_BLE_SKB_HEADNEED	128

static char *ieee80211_ble_commb_ble_alloc_xmit(struct platform_device *pble_dev,size_t len);
static int ieee80211_ble_commb_unsubscribe(struct platform_device *pble_dev);
static int ieee80211_ble_commb_subscribe(struct platform_device *pble_dev,
			int (*recv)(struct platform_device *pble_dev, struct sk_buff *skb));
static int ieee80211_ble_commb_xmit(struct platform_device *pble_dev,u8 *xmit,size_t xmit_len);
static int ieee80211_ble_commb_stop(struct platform_device *pble_dev);
static int ieee80211_ble_commb_start(struct platform_device *pble_dev);

#ifdef CONFIG_ATBM_BLE_CDEV
#include "../dev_ioctl.h"
#include "../apollo.h"
#include "../wsm.h"
#include "../internal_cmd.h"

#define IEEE80211_BLE_IOCTL_DATA_SIZE		2048
struct ieee80211_ble_cdev;
struct ieee8021_ble_operations;

struct ieee80211_ble_file
{
	struct list_head head;
	struct device *dev;
#ifdef  CONFIG_BLE_RECV_DATA_HIGHT_LAYER

	struct platform_device *pdev;
#endif
	struct fasync_struct *connect_async;
	struct file *filp;
	struct inode *inode;
	struct ieee8021_ble_operations *ops;
	wait_queue_head_t read_wait;
	bool   exiting;
	bool   flushed;
	int    read_happens;
	struct sk_buff_head recv_queue;
	u8     ioctl_data[IEEE80211_BLE_IOCTL_DATA_SIZE];
};
struct ieee80211_ble_cdev
{
	struct list_head ble_files;
	spinlock_t lock;
	struct platform_device *pdev;
	struct device *ble_device;
	dev_t  ble_devt;

#ifdef ATBM_SUPPORT_WOW	
	struct notifier_block pm_notifier;
	struct notifier_block reboot_notifier;
#endif

#ifdef CONFIG_ATBM_SUPPORT_BLUEZ
	/*
	*use for bluez
	*/
	struct hci_dev *hdev;
	struct ieee80211_ble_file hdev_file;
#endif
};

struct ieee8021_ble_operations {
	enum ieee80211_ble_dev_type dev_type;
	size_t  cache_limit;
	/*ops for file read*/
	ssize_t (*read) (struct ieee80211_ble_cdev *, struct ieee80211_ble_file *,
					 struct sk_buff *,char __user *, size_t);
	/*ops for file write or writev*/
	ssize_t (*write) (struct ieee80211_ble_cdev *, struct ieee80211_ble_file *,size_t);
	/*ops for file ioctrl*/
	ssize_t (*ioctl) (struct ieee80211_ble_cdev *, struct ieee80211_ble_file *,unsigned int, unsigned long);
	/*ops for receive*/
	int (*recv)(struct ieee80211_ble_file *,struct sk_buff *);
};
static struct cdev ble_device_cdev;
static struct class *ble_class;
static dev_t ble_devt;

#define ATBM_BLE_DEVICE_MAJOR   100
#define ATBM_BLE_DEVICE_DEV		MKDEV(ATBM_BLE_DEVICE_MAJOR, 0)
#define ATBM_BLE_MAX			1
static void ieee8021_ble_operations_init(struct ieee80211_ble_file *ble_file);

static struct ieee80211_local *ble_to_local(struct platform_device *pble_dev) 
{
	return container_of(pble_dev, struct ieee80211_local, ble_dev);
}


#ifdef CONFIG_ATBM_BLE_ADV_COEXIST

/**
 * @brief 启动 BLE 共存模式
 * 
 * @details 该函数用于启动 BLE 与 WiFi 的共存模式，支持 BLE 广告和扫描功能。
 *          通过 WSM 命令将 BLE 共存配置发送到固件。
 * 
 * **处理流程**:
 * 1. **参数验证**:
 *    - 检查广告和扫描是否至少有一个启用（不能同时关闭）
 *    - 如果扫描启用，检查扫描窗口是否大于0
 * 2. **信道配置**:
 *    - 广告信道（37-39）：设置 `chan_flag` 的 bit 0-2
 *    - 扫描信道（37-39）：设置 `chan_flag` 的 bit 3-5
 * 3. **共存标志配置**:
 *    - BIT(0): 广告功能（`ble_adv`）
 *    - BIT(1): 扫描功能（`ble_scan`）
 * 4. **构建 WSM 消息**: 填充 `wsm_ble_msg_coex_start` 结构体
 * 5. **发送 WSM 命令**: 调用 `wsm_ble_msg_coexist_start()` 发送到固件
 * 
 * **BLE 信道说明**:
 * - BLE 使用 2.4GHz ISM 频段的 3 个广告信道：37、38、39
 * - 这些信道与 WiFi 2.4GHz 频段有重叠，需要通过时间分片机制避免冲突
 * 
 * @param local 指向ieee80211_local结构体的指针，表示本地802.11接口
 * @param data 指向ioctl_ble_start结构体的指针，包含BLE共存配置参数
 *             - ble_interval: BLE间隔时间（毫秒）
 *             - ble_scan_win: 扫描窗口大小（毫秒）
 *             - ble_adv: 是否启用广告（0=禁用，1=启用）
 *             - ble_scan: 是否启用扫描（0=禁用，1=启用）
 *             - ble_adv_chan: 广告信道（37-39）
 *             - ble_scan_chan: 扫描信道（37-39）
 * 
 * @return int 成功返回0，失败返回-1
 * 
 * @note 该函数需要固件支持 BLE 共存功能（使用 WiFi + BLE 组合固件）
 * @note 广告和扫描不能同时关闭
 * @note 如果扫描启用，扫描窗口必须大于0
 * @note BLE 信道范围为 37-39
 * 
 * @see wsm_ble_msg_coexist_start() - WSM BLE 共存启动命令
 * @see atbm_ioctl_ble_adv_coexit_stop() - 停止 BLE 共存模式
 */
static int atbm_ioctl_ble_adv_coexit_start(struct ieee80211_local* local,u8* data)
{
	struct ioctl_ble_start* ble_start = (struct ioctl_ble_start*)data;
	struct wsm_ble_msg_coex_start ble_coex = { 0 };
	struct atbm_common *hw_priv=local->hw.priv;
	if ((ble_start->ble_adv == 0) && (ble_start->ble_scan == 0)) {
		atbm_printk_err("both adv and scan is close!\n");
		return -1;
	}

	if ((ble_start->ble_scan) && (ble_start->ble_scan_win == 0)) {
		atbm_printk_err("ble scan enable, but scan_win is 0!\n");
		return -1;
	}

	if ((ble_start->ble_adv_chan != 0) && (ble_start->ble_adv_chan >= 37)
		&& (ble_start->ble_adv_chan <= 39)) {
		ble_coex.chan_flag |= BIT(ble_start->ble_adv_chan - 37);
	}

	if ((ble_start->ble_scan_chan != 0) && (ble_start->ble_scan_chan >= 37)
		&& (ble_start->ble_scan_chan <= 39)) {
		ble_coex.chan_flag |= BIT(ble_start->ble_scan_chan - 37 + 3);
	}

	if (ble_start->ble_adv) {
		ble_coex.coex_flag |= BIT(0);
	}

	if (ble_start->ble_scan) {
		ble_coex.coex_flag |= BIT(1);
	}

	ble_coex.interval = ble_start->ble_interval;
	ble_coex.scan_win = ble_start->ble_scan_win;
	ble_coex.ble_id = BLE_MSG_COEXIST_START;
	atbm_printk_init("atbm_ioctl_ble_adv_coexit_start\n");
	return wsm_ble_msg_coexist_start(hw_priv, &ble_coex, 0);
}

/**
 * @brief 停止 BLE 共存模式
 * 
 * @details 该函数用于停止 BLE 与 WiFi 的共存模式，通过 WSM 命令通知固件停止 BLE 功能。
 * 
 * **处理流程**:
 * 1. **构建 WSM 消息**: 设置 `ble_id = BLE_MSG_COEXIST_STOP`
 * 2. **发送 WSM 命令**: 调用 `wsm_ble_msg_coexist_stop()` 发送到固件
 * 
 * @param local 指向ieee80211_local结构体的指针，表示本地802.11接口
 * @param data 未使用（保留用于接口一致性）
 * 
 * @return int 成功返回0，失败返回错误码
 * 
 * @note 该函数会停止所有 BLE 功能（广告和扫描）
 * @note 停止后，BLE 事件将不再上报
 * 
 * @see wsm_ble_msg_coexist_stop() - WSM BLE 共存停止命令
 * @see atbm_ioctl_ble_adv_coexit_start() - 启动 BLE 共存模式
 */
static int atbm_ioctl_ble_adv_coexit_stop(struct ieee80211_local* local,u8* data)
{
	struct wsm_ble_msg ble_coex = { 0 };
	struct atbm_common *hw_priv=local->hw.priv;
	ble_coex.ble_id = BLE_MSG_COEXIST_STOP;
	return wsm_ble_msg_coexist_stop(hw_priv, &ble_coex, 0);
}
/**
 * @brief 设置 BLE 广告数据
 * 
 * @details 该函数用于设置 BLE 设备的广告数据，包括 MAC 地址和广告内容。
 *          广告数据会在 BLE 广告时广播给其他设备。
 * 
 * **处理流程**:
 * 1. **复制数据**: 从用户空间复制 `ioctl_ble_adv_data` 结构体
 * 2. **设置消息ID**: `ble_id = BLE_MSG_SET_ADV_DATA`
 * 3. **发送 WSM 命令**: 调用 `wsm_ble_msg_set_adv_data()` 发送到固件
 * 
 * **广告数据结构**:
 * - MAC 地址（6 字节）：BLE 设备的 MAC 地址
 * - 广告数据长度（1 字节）：广告数据长度，最大 31 字节
 * - 广告数据（31 字节）：广告内容（ASCII 字符串）
 * 
 * @param local 指向ieee80211_local结构体的指针，表示本地802.11接口
 * @param data 指向ioctl_ble_adv_data结构体的指针，包含广告数据
 *             - mac[6]: BLE 设备 MAC 地址
 *             - adv_data_len: 广告数据长度（最大 31）
 *             - adv_data[31]: 广告数据内容
 * 
 * @return int 成功返回0，失败返回错误码
 * 
 * @note 广告数据长度不能超过 31 字节
 * @note 需要在启动 BLE 共存模式后设置广告数据
 * @note 广告数据会在 BLE 广告时广播
 * 
 * @see wsm_ble_msg_set_adv_data() - WSM BLE 设置广告数据命令
 * @see atbm_ioctl_ble_adv_coexit_start() - 启动 BLE 共存模式
 */
static int atbm_ioctl_ble_set_adv_data(struct ieee80211_local* local,u8* data)
{
	struct ioctl_ble_adv_data* adv_data = (struct ioctl_ble_adv_data*)data;
	struct wsm_ble_msg_adv_data ble_adv_data = { 0 };
	struct atbm_common *hw_priv=local->hw.priv;
	memcpy(&ble_adv_data.mac[0], adv_data, sizeof(struct ioctl_ble_adv_data));
	ble_adv_data.ble_id = BLE_MSG_SET_ADV_DATA;
	return wsm_ble_msg_set_adv_data(hw_priv, &ble_adv_data, 0);
}

static int atbm_ioctl_ble_adv_resp_start(struct ieee80211_local* local,u8* data)
{
	struct ioctl_ble_adv_resp_start* ble_start = (struct ioctl_ble_adv_resp_start*)data;
	struct wsm_ble_msg_adv_resp_start ble_adv_resp_msg = { 0 };
	struct atbm_common *hw_priv=local->hw.priv;

	ble_adv_resp_msg.interval = ble_start->ble_interval;
	ble_adv_resp_msg.ble_id = BLE_MSG_ADV_RESP_MODE_START;
	return wsm_ble_msg_set_adv_data(hw_priv, (struct wsm_ble_msg_adv_data*)&ble_adv_resp_msg, 0);
}

static int atbm_ioctl_ble_set_resp_data(struct ieee80211_local* local,u8* data)
{
	struct ioctl_ble_resp_data* resp_data = (struct ioctl_ble_resp_data*)data;
	struct wsm_ble_msg_resp_data ble_resp_data = { 0 };
	struct atbm_common *hw_priv=local->hw.priv;
	memcpy(&ble_resp_data.resp_data_len, resp_data, sizeof(struct ioctl_ble_resp_data));
	ble_resp_data.ble_id = BLE_MSG_SET_RESP_DATA;
	return wsm_ble_msg_set_adv_data(hw_priv, (struct wsm_ble_msg_adv_data*)&ble_resp_data, 0);
}

/**
 * @brief BLE 广告报告异步通知函数
 * 
 * @details 该函数用于处理从固件接收到的 BLE 广告报告事件，将事件数据封装成 SKB
 *          并通过 BLE 接收队列发送到用户空间。
 * 
 * **处理流程**:
 * 1. **分配 SKB**: 分配 `ioctl_status_async` 结构体大小的 SKB
 * 2. **设置控制块**: 设置 `ieee80211_ble_status` 控制块信息
 *    - `hw_hdr_size`: WSM 头部大小
 *    - `size`: 事件数据长度
 * 3. **复制事件数据**: 将事件数据复制到 `async->event_buffer`
 * 4. **设置事件类型**: `type = 0` 表示广告报告
 * 5. **发送到接收队列**: 调用 `ieee80211_ble_recv()` 将 SKB 加入接收队列
 * 
 * **事件数据结构**:
 * - `type = 0`: 广告报告
 * - `event_buffer`: 包含 `wsm_ble_adv_rpt` 结构体
 *   - mac[6]: 扫描到的设备 MAC 地址
 *   - adv_data_len: 广告数据长度
 *   - adv_data[31]: 广告数据内容
 * 
 * @param hw 指向ieee80211_hw结构体的指针，表示硬件设备
 * @param event_buffer 指向事件数据缓冲区的指针，包含BLE广告报告数据
 * @param event_len 事件数据长度（字节）
 * 
 * @note 该函数在中断上下文或软中断上下文中调用
 * @note 事件数据长度不能超过 `MAX_SYNC_EVENT_BUFFER_LEN`
 * @note SKB 会被加入到 BLE 接收队列，由接收线程处理
 * 
 * @see ieee80211_ble_recv() - BLE 接收处理函数
 * @see atbm_ioctl_ble_conn_rpt_async() - BLE 连接报告异步通知函数
 */
void atbm_ioctl_ble_adv_rpt_async(struct ieee80211_hw *hw,u8 *event_buffer, u16 event_len)
{
	struct sk_buff *skb;
	
	skb = atbm_dev_alloc_skb(sizeof(struct ioctl_status_async));
	if(skb){
		struct ioctl_status_async *async = (struct ioctl_status_async *)skb->data;
		struct ieee80211_ble_status *cb  = IEEE80211_BLE_SKB_CB(skb);
		cb->hw_hdr_size = sizeof(struct wsm_hdr);
		cb->size = event_len;
		BUG_ON(event_len > MAX_SYNC_EVENT_BUFFER_LEN);
		memcpy(async->event_buffer,event_buffer,event_len);
		async->driver_mode = 0;
		async->type        = 0;
		async->list_empty  = 0;
		atbm_skb_put(skb,sizeof(struct ioctl_status_async));
		ieee80211_ble_recv(hw,skb);
	}
}

/**
 * @brief BLE 连接报告异步通知函数
 * 
 * @details 该函数用于处理从固件接收到的 BLE 连接报告事件，将事件数据封装成 SKB
 *          并通过 BLE 接收队列发送到用户空间。
 * 
 * **处理流程**:
 * 1. **分配 SKB**: 分配 `ioctl_status_async` 结构体大小的 SKB
 * 2. **设置控制块**: 设置 `ieee80211_ble_status` 控制块信息
 *    - `hw_hdr_size`: WSM 头部大小
 *    - `size`: 事件数据长度
 * 3. **复制事件数据**: 将事件数据复制到 `async->event_buffer`
 * 4. **设置事件类型**: `type = 1` 表示连接报告
 * 5. **发送到接收队列**: 调用 `ieee80211_ble_recv()` 将 SKB 加入接收队列
 * 
 * **事件数据结构**:
 * - `type = 1`: 连接报告
 * - `event_buffer`: 包含 `wsm_ble_conn_rpt` 结构体
 *   - init_addr[6]: 发起连接的设备地址
 *   - adv_addr[6]: 广告设备地址
 * 
 * @param hw 指向ieee80211_hw结构体的指针，表示硬件设备
 * @param event_buffer 指向事件数据缓冲区的指针，包含BLE连接报告数据
 * @param event_len 事件数据长度（字节）
 * 
 * @note 该函数在中断上下文或软中断上下文中调用
 * @note 事件数据长度不能超过 `MAX_SYNC_EVENT_BUFFER_LEN`
 * @note SKB 会被加入到 BLE 接收队列，由接收线程处理
 * 
 * @see ieee80211_ble_recv() - BLE 接收处理函数
 * @see atbm_ioctl_ble_adv_rpt_async() - BLE 广告报告异步通知函数
 */
void atbm_ioctl_ble_conn_rpt_async(struct ieee80211_hw *hw,u8 *event_buffer, u16 event_len)
{
	struct sk_buff *skb;
	
	skb = atbm_dev_alloc_skb(sizeof(struct ioctl_status_async));
	if(skb){
		struct ioctl_status_async *async = (struct ioctl_status_async *)skb->data;
		struct ieee80211_ble_status *cb  = IEEE80211_BLE_SKB_CB(skb);
		cb->hw_hdr_size = sizeof(struct wsm_hdr);
		cb->size = event_len;
		BUG_ON(event_len > MAX_SYNC_EVENT_BUFFER_LEN);
		memcpy(async->event_buffer,event_buffer,event_len);
		async->driver_mode = 0;
		async->type        = 1;
		async->list_empty  = 0;
		atbm_skb_put(skb,sizeof(struct ioctl_status_async));
		
		ieee80211_ble_recv(hw,skb);
	}
	
}

#endif//#ifdefCONFIG_ATBM_BLE_ADV_COEXISTstatic int atbm_ioctl_notify_add(u8 type, u8 driver_mode, u8 *event_buffer, u16 event_len)

static void ieee80211_ble_cdev_lock(struct device *dev)
{
	device_lock(dev);
}

static void ieee80211_ble_cdev_unlock(struct device *dev)
{
	device_unlock(dev);
}
static void ieee80211_ble_cdev_set_priv(struct device *dev,void *priv)
{
	dev_set_drvdata(dev,priv);
}
static void *ieee80211_ble_cdev_get_priv(struct device *dev)
{
	void *priv;
	priv = dev_get_drvdata(dev);

	return priv;
}
static struct ieee80211_ble_cdev *ieee80211_get_ble_dev(struct file *filp)
{
	struct ieee80211_ble_file *ble_file = filp->private_data;
	struct ieee80211_ble_cdev *ble_cdev = NULL;
	
	BUG_ON(ble_file == NULL);
	BUG_ON(ble_file->dev ==  NULL);
	ieee80211_ble_cdev_lock(ble_file->dev);
	
	ble_cdev = ieee80211_ble_cdev_get_priv(ble_file->dev);
	if(ble_cdev == NULL){
		ieee80211_ble_cdev_unlock(ble_file->dev);
		return NULL;
	}
	return ble_cdev;
}
static void ieee80211_put_ble_dev(struct file *filp)
{
	struct ieee80211_ble_file *ble_file = filp->private_data;

	BUG_ON(ble_file == NULL);
	BUG_ON(ble_file->dev ==  NULL);
	
	ieee80211_ble_cdev_unlock(ble_file->dev);
}
static int __match_devt(struct device *dev, const void *data)
{
	const dev_t *devt = data;

	return dev->devt == *devt;
}

struct device *ieee80211_ble_device_find_by_devt(dev_t devt)
{
	struct device *dev;

	dev = class_find_device(ble_class, NULL, &devt, __match_devt);

	return dev;
}

static int ieee80211_ble_file_flush(struct ieee80211_ble_file *ble_file)
{
	unsigned long flags;

	BUG_ON(ble_file == NULL);
	if(ble_file->flushed == false){
		spin_lock_irqsave(&ble_file->recv_queue.lock,flags);
		__atbm_skb_queue_purge(&ble_file->recv_queue);
		spin_unlock_irqrestore(&ble_file->recv_queue.lock,flags);
		list_del(&ble_file->head);
		ble_file->flushed = true;
	}
	return atbm_skb_queue_len(&ble_file->recv_queue);
}

static int ieee80211_ble_ioctl_flush (struct file *filp, fl_owner_t id)
{
	struct ieee80211_ble_cdev *ble_cdev = ieee80211_get_ble_dev(filp);

	atbm_printk_ble("ioctl_flush(%p),%ld,[%s]\n",ble_cdev, file_count(filp), current->comm);

	if(ble_cdev == NULL){
		goto exit;
	}
	
	if(file_count(filp) > 1){
		ieee80211_put_ble_dev(filp);
		goto exit;
	}
	
	if(ble_cdev){
		spin_lock_bh(&ble_cdev->lock);
		ieee80211_ble_file_flush((struct ieee80211_ble_file *)filp->private_data);
		spin_unlock_bh(&ble_cdev->lock);
		ieee80211_put_ble_dev(filp);
	}
	
exit:	
	return 0;
}
static ssize_t ieee80211_ble_ioctl_write(struct file *filp, const char __user *buff, size_t len, loff_t *off)
{
	struct ieee80211_ble_cdev *ble_cdev = ieee80211_get_ble_dev(filp);
	struct ieee80211_ble_file *ble_file = filp->private_data;
	
	atbm_printk_ble("ioctl_write(%zu)\n",len);
	
	if(ble_cdev == NULL){
		return -1;
	}

	if(ble_file->ops->write == NULL){
		goto err;
	}
	
	if(len > IEEE80211_BLE_IOCTL_DATA_SIZE){
		atbm_printk_err("ble_ioctl_write len err (%zu)\n",len);
		goto err;
	}
		
	if (0 != copy_from_user(&ble_file->ioctl_data[0], buff, len)) {
		atbm_printk_err("%s: copy_from_user err.\n", __func__);
		goto err;
	}

	len = ble_file->ops->write(ble_cdev,ble_file,len);
	ieee80211_put_ble_dev(filp);
	return len;
err:
	ieee80211_put_ble_dev(filp);
	return -1;
}
static ssize_t ieee80211_ble_ioctl_writev(struct kiocb *iocb
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4, 0, 0))
		, const struct iovec *iov
		,unsigned long nr_segs, loff_t o
#else
		,struct iov_iter * iov
#endif
		)

{
	struct file *filp = iocb->ki_filp;
	struct ieee80211_ble_cdev *ble_cdev = ieee80211_get_ble_dev(filp);
	struct ieee80211_ble_file *ble_file = filp->private_data;
	size_t len = 0;
	u8 *xmit;
	
	if(ble_cdev == NULL){
		atbm_printk_err("writev: ble_dev err\n");
		return -1;
	}
	
	if(ble_file->ops->write == NULL){
		goto err;
	}
	
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4, 0, 0))
	len = iov_length(iov, nr_segs);
#else
	len = iov_iter_count(iov);
#endif
	
	atbm_printk_ble("ioctl_writev(%zu)\n",len);

	if(len > IEEE80211_BLE_IOCTL_DATA_SIZE){
		atbm_printk_err("writev: len err(%zu)\n",len);
		goto err;
	}

	xmit = ble_file->ioctl_data;

	memset(xmit,0,IEEE80211_BLE_IOCTL_DATA_SIZE);
	
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4, 0, 0))
	{
		int i = 0;
		for (i = 0; i < nr_segs; i++) {
			
			if (copy_from_user(xmit, iov[i].iov_base, iov[i].iov_len)){
				atbm_printk_err("writev: copy err\n");
				goto err;
			}
			xmit += iov[i].iov_len;
		}
	}
#else
	if (!copy_from_iter(xmit, len, iov)) {
		atbm_printk_err("writev: copy err\n");
		goto err;
	}
#endif

	len = ble_file->ops->write(ble_cdev,ble_file,len);
	
	ieee80211_put_ble_dev(filp);
	return len;
err:
	ieee80211_put_ble_dev(filp);
	return -1;	
}
static unsigned int ieee80211_ble_ioctl_poll(struct file *filp, struct poll_table_struct *wait)
{
	struct ieee80211_ble_file *ble_file = filp->private_data;

	poll_wait(filp, &ble_file->read_wait, wait);

	if (!skb_queue_empty(&ble_file->recv_queue))
		return POLLIN | POLLRDNORM;

	return POLLOUT | POLLWRNORM;
}

static int ieee80211_ble_ioctl_open(struct inode *inode, struct file *filp)
{
	struct device *dev = NULL;
	struct ieee80211_ble_file *ble_file;
	struct ieee80211_ble_cdev *ble_cdev;
	struct ieee80211_local *local ;
	struct atbm_common *hw_priv;//=local->hw.priv;
		
	

	
	ble_file = atbm_kzalloc(sizeof(struct ieee80211_ble_file), GFP_KERNEL);

	if(ble_file == NULL){
		atbm_printk_err("ioctl_open malloc err\n");
		goto err;
	}
	
	if (imajor(inode) == MAJOR(ble_devt)){
		dev = ieee80211_ble_device_find_by_devt(inode->i_rdev);
	}
	if (!dev)
		goto err;

	ieee80211_ble_cdev_lock(dev);
	ble_cdev = ieee80211_ble_cdev_get_priv(dev);
	
	if(ble_cdev == NULL){
		atbm_printk_err("ble_cdev is null ,can not open\n");
		goto err_ble;
	}
	local = ble_to_local(ble_cdev->pdev);
	hw_priv=local->hw.priv;
	if(hw_priv->loader_ble == 0){
		atbm_printk_err("ieee80211_ble_ioctl_open : not support ble\n");
		goto err_ble;
	}
		
	
	ble_file->dev   = dev;
	ble_file->filp  = filp;
	ble_file->inode = inode;
	
	atbm_skb_queue_head_init(&ble_file->recv_queue);
	init_waitqueue_head(&ble_file->read_wait);
	spin_lock_bh(&ble_cdev->lock);
	list_add_tail(&ble_file->head,&ble_cdev->ble_files);
	spin_unlock_bh(&ble_cdev->lock);
	
	ieee8021_ble_operations_init(ble_file);
	atbm_printk_always("ioctl_open(%p)(%p)\n",dev,dev_get_drvdata(dev));
	filp->private_data = ble_file;
	ieee80211_ble_cdev_unlock(dev);
	return 0;
err_ble:
	ieee80211_ble_cdev_unlock(dev);
	put_device(dev);
err:
	if(ble_file)
		atbm_kfree(ble_file);
	atbm_printk_err("open err dev(%d)(%d)\n",MAJOR(ble_devt),imajor(inode));
	return -1;
}
static int ieee80211_ble_ioctl_fasync(int fd, struct file *filp, int on)
{
	struct ieee80211_ble_file *ble_file = (struct ieee80211_ble_file *)filp->private_data;

	BUG_ON(ble_file == NULL);
	
	return fasync_helper(fd, filp, on, &ble_file->connect_async);
}

static int ieee80211_ble_ioctl_release(struct inode *inode, struct file *filp)
{
	struct ieee80211_ble_file *ble_file = (struct ieee80211_ble_file *)filp->private_data;
	struct ieee80211_ble_cdev *ble_cdev;
    char comm[TASK_COMM_LEN];	
	BUG_ON(ble_file->dev == NULL);
	ieee80211_ble_cdev_lock(ble_file->dev);
	ble_cdev = ieee80211_ble_cdev_get_priv(ble_file->dev);
	
	if(ble_cdev){
		spin_lock_bh(&ble_cdev->lock);
		ieee80211_ble_file_flush(ble_file);
		spin_unlock_bh(&ble_cdev->lock);
	}
    get_task_comm(comm,current);
	atbm_printk_always("ioctl_release(%p)(%p),task(%s)\n",ble_file->dev,ble_cdev,comm);
	filp->private_data = NULL;
	ieee80211_ble_cdev_unlock(ble_file->dev);
	put_device(ble_file->dev);
	atbm_kfree(ble_file);
	
	return 0;
}
#ifdef  CONFIG_BLE_RECV_DATA_HIGHT_LAYER
#define ETH_P_CUSTOM_BLE 0x88ff

int ieee80211_add_ble_8023_header(struct sk_buff *skb, const char *addr,
			   enum nl80211_iftype iftype)
{
  struct ieee80211_hdr *hdr = (struct ieee80211_hdr *)skb->data;
  unsigned short hdrlen;
  struct ethhdr *ehdr;
  unsigned short len;
  unsigned char dst[6];
  unsigned char src[6];
  char *da,*sa,*bssid;

  
  hdrlen = ieee80211_hdrlen(hdr->frame_control);
  
  if(iftype == NL80211_IFTYPE_AP || iftype == NL80211_IFTYPE_P2P_GO){
	  bssid = hdr->addr1;
	  sa = hdr->addr2;
	  da = hdr->addr3;
  }else{
	  da = hdr->addr1;
	  bssid = hdr->addr2;
	  sa = hdr->addr3;
	  
  }
  memcpy(dst, da, 6);
  memcpy(src, sa, 6);
  
  //atbm_skb_pull(skb, hdrlen);
  //len = htons(skb->len);
  len = sizeof(struct ethhdr);
  ehdr = (struct ethhdr *) atbm_skb_push(skb,len);
  memcpy(ehdr->h_dest, addr, 6);
  memcpy(ehdr->h_source, src, 6);
  ehdr->h_proto = htons(ETH_P_CUSTOM_BLE);
  return 0;
}

int ieee80211_send_ble_L2_2_hight_layer(struct ieee80211_sub_if_data *sdata,
											  struct sk_buff *skb,struct net_device *dev)
{
  int res = -1;
  struct sk_buff *xmit_skb = skb;
 // xmit_skb = atbm_skb_clone(skb, GFP_ATOMIC);
  if (!xmit_skb && net_ratelimit())
	  atbm_printk_err( "ieee80211_send_L2_2_hight_layer: failed to clone "
			 "multicast frame\n");
  res = ieee80211_add_ble_8023_header(xmit_skb, sdata->vif.addr, sdata->vif.type);
  if (res < 0){
	  atbm_printk_err("ieee80211_data_to_8023 faile!! \n");
	 // atbm_dev_kfree_skb(xmit_skb);
	  return res;
  } 	 
  if (xmit_skb && dev) {	  
	  xmit_skb->dev = dev;	  
	  eth_type_trans(xmit_skb, dev);
  //  atbm_printk_err("[atbm_netif_receive_skb] protocol ==> %x \n ",eth_type_trans(xmit_skb, dev));
	  xmit_skb->ip_summed = CHECKSUM_UNNECESSARY;
	  xmit_skb->protocol = htons(ETH_P_CUSTOM_BLE);
	  //xmit_skb->pkt_type = PACKET_OTHERHOST;
	  memset(xmit_skb->cb, 0, sizeof(xmit_skb->cb));
	  if(xmit_skb->len > 0){
		  res = atbm_netif_rx(xmit_skb);
		  if(res < 0){
			  atbm_printk_err("[error] ieee80211_send_L2_2_hight_layer err! \n ");
			 // atbm_dev_kfree_skb(xmit_skb);
		  }
	  }else{
		  atbm_printk_err("skb->len = 0 \n");
	  }
  }else{
	  atbm_printk_err("skb=%p dev=%p \n",xmit_skb,dev);
  }
  return res;
}
#endif
static int ieee80211_ble_file_submit_skb(struct ieee80211_ble_file *ble_file,struct sk_buff *skb)
{
	struct ieee80211_ble_status *cb;
	int ret = -1;
	
#ifdef  CONFIG_BLE_RECV_DATA_HIGHT_LAYER	
	struct ieee80211_local *local = NULL;//ble_cdev->pdev->dev.platform_data;
	struct ieee80211_sub_if_data *sdata = NULL;
	int i = 0,sdata_flag=0;
	char * ptr;
 
	if(!ble_file || !skb){
		atbm_printk_err("ieee80211_ble_file_submit_skb ble_file or skb is NULL\n");
		goto exit;
	}
	local = (struct ieee80211_local *)ble_file->pdev->dev.platform_data;
	if(!local){
		atbm_printk_err("ieee80211_ble_file_submit_skb local is NULL\n");
		goto exit;
	}	
	
	


	list_for_each_entry(sdata, &local->interfaces, list){	
		if(ieee80211_sdata_running(sdata)){
			//atbm_printk_err("%s is UP!\n",sdata->name);
			sdata_flag = 1;
			break;
		}

	}

	if(sdata_flag){
	#if 0
		atbm_printk_err("skb:%x \n",skb);
		ptr = (char *)skb;
		for(i = 0;i < 64 ; i++){
			atbm_printk_err("%x ",ptr[i]);
		}
		atbm_printk_err("\nskb->data:%x\n",skb->data);
		ptr = skb->data;
		for(i = 0;i < 64 ; i++){
			atbm_printk_err("%x ",ptr[i]);
		}
	#endif
		ret = ieee80211_send_ble_L2_2_hight_layer(sdata,skb,sdata->dev);
	}else
		ret = -1;
exit:
#else

	cb = IEEE80211_BLE_SKB_CB(skb);
	cb->nr   = 0;

	if(atbm_skb_queue_len(&ble_file->recv_queue) < ble_file->ops->cache_limit){
		atbm_skb_queue_tail(&ble_file->recv_queue,skb);
		ret = 0;
	}else {
		atbm_printk_always("blerx cache overflow(%zu)(%d)\n",ble_file->ops->cache_limit,atbm_skb_queue_len(&ble_file->recv_queue));
	}

	kill_fasync(&ble_file->connect_async, SIGIO, POLL_IN);
	wake_up_interruptible(&ble_file->read_wait);

#endif
	return ret;
}
/**
 * @brief BLE 字符设备接收处理函数
 * 
 * @details 该函数用于将接收到的 BLE 数据包分发给所有打开的字符设备文件。
 *          每个打开的设备文件都会收到一份数据包的副本。
 * 
 * **处理流程**:
 * 1. **获取设备结构**: 从 platform_device 获取 `ieee80211_ble_cdev` 结构体
 * 2. **遍历文件列表**: 遍历所有打开的 BLE 字符设备文件
 * 3. **复制数据包**: 为每个文件（除最后一个）复制一份 SKB
 * 4. **分发数据包**: 调用每个文件的 `recv` 操作函数处理数据包
 * 5. **处理最后一个文件**: 使用原始 SKB（不复制）
 * 
 * **多文件支持**:
 * - 如果有多个文件打开，每个文件都会收到一份数据包的副本
 * - 最后一个文件使用原始 SKB，其他文件使用复制的 SKB
 * - 如果 `recv` 操作返回非0，表示处理失败，释放 SKB
 * 
 * @param pdev 指向platform_device结构体的指针，表示BLE平台设备
 * @param skb 指向sk_buff结构体的指针，包含接收到的BLE数据包
 * 
 * @return int 返回最后一个文件的处理结果
 *         - 0: 成功
 *         - 非0: 失败
 * 
 * @note 该函数在 BLE 接收线程中调用
 * @note 函数会为每个文件复制 SKB，最后一个文件使用原始 SKB
 * @note 如果 `recv` 操作返回非0，会释放 SKB
 * 
 * @see ieee80211_ble_recv_thread() - BLE 接收线程处理函数
 * @see ieee80211_ble_file_submit_skb() - BLE 文件提交 SKB 函数
 */
static int ieee80211_ble_cdev_rx(struct platform_device *pdev, struct sk_buff *skb)
{
	struct ieee80211_ble_cdev *ble_cdev = dev_get_drvdata(&pdev->dev);
	struct ieee80211_ble_file *ble_file = NULL;
	struct ieee80211_ble_file *ble_file_prev = NULL;
	int ret = -1;
	int n_files = 0;
	
	BUG_ON(ble_cdev == NULL);
	
	spin_lock_bh(&ble_cdev->lock);

	/*
	*submit skb to each file 
	*/
	list_for_each_entry(ble_file, &ble_cdev->ble_files, head){
		struct sk_buff *new;
		
		if(ble_file_prev == NULL){
			ble_file_prev = ble_file;
			continue;
		}
		
		new = atbm_skb_copy(skb, GFP_ATOMIC);

		if(new){
			n_files ++ ;
#ifdef  CONFIG_BLE_RECV_DATA_HIGHT_LAYER

			ble_file_prev->pdev = pdev;
#endif
			if(ble_file_prev->ops->recv(ble_file_prev,new) != 0){
				atbm_kfree_skb(new);
			}
		}
		
		ble_file_prev = ble_file;
	}
	
	if(ble_file_prev){
		n_files ++ ;
#ifdef  CONFIG_BLE_RECV_DATA_HIGHT_LAYER

		ble_file_prev->pdev = pdev;
#endif
		ret = ble_file_prev->ops->recv(ble_file_prev,skb);
	}
	
	spin_unlock_bh(&ble_cdev->lock);

	return ret;
}
static ssize_t ieee80211_ble_read(struct file *filp, char __user *buff, size_t len, loff_t *off)
{
	struct ieee80211_ble_file *ble_file = filp->private_data;
	struct ieee80211_ble_cdev *ble_cdev = NULL;
	unsigned long flags;
	struct sk_buff *skb;
	int ret = 0;
	struct sk_buff_head list;
	
	//atbm_printk_ble("ble_read task[%p/%s],len[%zu][%d]\n",current,current->comm,len,ble_file->read_happens);
	
	while (len) {
		struct ieee80211_ble_status *cb;
		
		ble_cdev =  ieee80211_get_ble_dev(filp);
		
		if(ble_cdev == NULL){
			atbm_printk_err("ble_cdev has been flushed\n");
			ret = -1;
			goto err_dev;
		}
		
		if(ble_file->flushed == true){
			atbm_printk_err("ble_file has been flushed\n");
			goto err_file;
		}
		
		__atbm_skb_queue_head_init(&list);
		
		spin_lock_irqsave(&ble_file->recv_queue.lock,flags);

		if (atbm_skb_queue_empty(&ble_file->recv_queue)){
			atbm_printk_err("%s: recv_queue list is empty.\n", __func__);
			goto try_wait;
		}
		atbm_skb_queue_splice_tail_init(&ble_file->recv_queue, &list);
		spin_unlock_irqrestore(&ble_file->recv_queue.lock,flags);

		skb = atbm_skb_peek(&list);

		cb  = IEEE80211_BLE_SKB_CB(skb);

		if(cb->nr == 0){
			struct ioctl_status_async *status;

			status = (struct ioctl_status_async *)skb->data;

			if(atbm_skb_queue_len(&list) >= 2){
				status->list_empty = 0;
			}else {
				status->list_empty = 1;
			}
		}
		
		if(ble_file->ops->read){
			ret = ble_file->ops->read(ble_cdev,ble_file,skb,buff,len);
			
		}else {
			ret = skb->len;
		}
		
		if(ret >= skb->len){
			__atbm_skb_unlink(skb,&list);
			atbm_kfree_skb(skb);
		}else if(ret > 0){
			cb->nr ++;
			atbm_skb_pull(skb,ret);
		}else {
			atbm_printk_err("%s:copy err\n",__func__);
		}
		spin_lock_irqsave(&ble_file->recv_queue.lock,flags);
		atbm_skb_queue_splice_init(&list,&ble_file->recv_queue);
		spin_unlock_irqrestore(&ble_file->recv_queue.lock,flags);
		ieee80211_put_ble_dev(filp);
		
//		atbm_printk_ble("ble_read finished[%p/%s],len[%d][%d]\n",current,current->comm,ret,ble_file->read_happens);
		ble_file->read_happens ++;
		
		break;
		
try_wait:		
		spin_unlock_irqrestore(&ble_file->recv_queue.lock,flags);
		ieee80211_put_ble_dev(filp);
		
		if (filp->f_flags & O_NONBLOCK) {
			ret = -EAGAIN;
			atbm_printk_debug("read not need block\n");
			break;
		}

		if(ble_file->exiting == true){
			break;
		}
		//atbm_printk_ble("read waiting\n");
		
		ret = wait_event_interruptible(ble_file->read_wait,
					       !atbm_skb_queue_empty(&ble_file->recv_queue));
		if (ret < 0){
			
			break;
		}
		//atbm_printk_ble("wait_event up(%d)\n",ret);
	}
	
err_dev:
	return ret;
err_file:
	ieee80211_put_ble_dev(filp);
	return -1;
}
int ieee80211_ble_ioctl_start(struct ieee80211_ble_cdev *ble_cdev,u8 *data)
{
#ifdef CONFIG_WIFI_BT_COMB
	atbm_printk_init("atbm_ioctl_ble_start\n");
	return 0;
#else
	return atbm_ioctl_ble_adv_coexit_start(ble_cdev->pdev->dev.platform_data,data);
#endif
}
int ieee80211_ble_ioctl_stop(struct ieee80211_ble_cdev *ble_cdev, u8* data)
{
#ifdef CONFIG_WIFI_BT_COMB
	atbm_printk_init("atbm_ioctl_ble_stop\n");
	return 0;
#else
//ble adv/scan comb
	return atbm_ioctl_ble_adv_coexit_stop(ble_cdev->pdev->dev.platform_data,data);
#endif
}
static long ieee80211_ble_unlock_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	struct ieee80211_ble_cdev *ble_cdev = ieee80211_get_ble_dev(filp);
	struct ieee80211_ble_file *ble_file = filp->private_data;
	int ret = -1;
	
	if(ble_cdev == NULL){
		return -1;
	}
	
	if(ble_file->flushed == true){
		atbm_printk_err("ble_file has been flushed\n");
		goto err;
	}
	
	if(ble_file->ops->ioctl == NULL){
		goto err;
	}

	
	ret = ble_file->ops->ioctl(ble_cdev,ble_file,cmd,arg);
err:
	ieee80211_put_ble_dev(filp);
	return ret;
}
#ifdef CONFIG_ATBM_SUPPORT_BLUEZ
static void ieee80211_ble_bluez_recv(struct hci_dev *hdev,struct sk_buff *skb)
{
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(3, 12, 0))
	hci_recv_frame(hdev,skb);
#else
	skb->dev = (void *)hdev;
	hci_recv_frame(skb);
#endif
}
static int ieee80211_ble_bluez_submit_skb(struct ieee80211_ble_file *ble_file,struct sk_buff *skb)
{
	struct ieee80211_ble_status *cb = IEEE80211_BLE_SKB_CB(skb);
	struct hci_dev *hdev = container_of(ble_file->dev, struct hci_dev, dev);
	struct sk_buff *bt_skb = NULL;
	u8 pkt_type;
	
	atbm_printk_ble("bluezsubmit in (%zu)(%d)(%zu)\n",cb->size,skb->len,cb->nr);
	
	BUG_ON(cb->nr != 0);
	/*
	*remove type,driver_mode,list_empty;
	*/
	atbm_skb_pull(skb,offsetof(struct ioctl_status_async, event_buffer));
	/*
	*remove hw hdr
	*/
	atbm_skb_pull(skb,cb->hw_hdr_size);

	cb->size -= cb->hw_hdr_size;

	atbm_skb_trim(skb, cb->size);

	pkt_type = skb->data[0];

	atbm_skb_pull(skb,1);
	
	atbm_printk_ble("bluezsubmit out(%zu)(%d)(%d)\n",cb->size,skb->len,pkt_type);

	bt_skb = bt_skb_alloc(skb->len,GFP_ATOMIC);

	if(bt_skb == NULL){
		goto exit;
	}

	WARN_ON(skb_copy_bits(skb,0,skb_put(bt_skb,skb->len),skb->len));

	memset(bt_skb->cb,0,sizeof(bt_skb->cb));
	
	bt_cb((bt_skb))->expect = 0;
	bt_cb((bt_skb))->pkt_type = pkt_type;

	
	ieee80211_ble_bluez_recv(hdev,bt_skb);
exit:
	atbm_kfree_skb(skb);
	return 0;
}

static struct ieee8021_ble_operations ieee880211_blez_ops = {
	.dev_type    = BLE_DEV_TYPE_BLUEZ,
	.cache_limit = 256,
	.recv  = ieee80211_ble_bluez_submit_skb,
};

static int ieee80211_ble_bluez_open(struct hci_dev *hdev)
{
	struct ieee80211_ble_cdev *ble_cdev = dev_get_drvdata(&hdev->dev);
	struct ieee80211_ble_file *ble_file;
	struct ieee80211_local *local ;
	struct atbm_common *hw_priv;//=local->hw.priv;
	
	if(ble_cdev == NULL){
		goto err_cdev;
	}
	local = ble_to_local(ble_cdev->pdev);
	hw_priv=local->hw.priv;
	if(hw_priv->loader_ble == 0){
		atbm_printk_err("ieee80211_ble_bluez_open : not support ble\n");
		goto err_cdev;
	}
	
	ble_file = &ble_cdev->hdev_file;
	memset(ble_file,0,sizeof(struct ieee80211_ble_file));
	
	ble_file->dev = &hdev->dev;
	ble_file->ops = &ieee880211_blez_ops;

	atbm_skb_queue_head_init(&ble_file->recv_queue);
	init_waitqueue_head(&ble_file->read_wait);
	
	spin_lock_bh(&ble_cdev->lock);
	list_add_tail(&ble_file->head,&ble_cdev->ble_files);
	spin_unlock_bh(&ble_cdev->lock);

	atbm_printk_ble("bluez open\n");
	
	return 0;
err_cdev:
	return -1;
}

static int ieee80211_ble_bluez_close(struct hci_dev *hdev)
{
	struct ieee80211_ble_cdev *ble_cdev = dev_get_drvdata(&hdev->dev);
	struct ieee80211_ble_file *ble_file;
	
	
	if(ble_cdev ==  NULL){
		goto exit;
	}
	
	ble_file = &ble_cdev->hdev_file;
	
	spin_lock_bh(&ble_cdev->lock);
	ieee80211_ble_file_flush(ble_file);
	spin_unlock_bh(&ble_cdev->lock);
	atbm_printk_ble("bluez close\n");
	return 0;
exit:
	return -1;
}

static int ieee80211_ble_bluez_flush(struct hci_dev *hdev)
{
	struct ieee80211_ble_cdev *ble_cdev = dev_get_drvdata(&hdev->dev);
	struct ieee80211_ble_file *ble_file;
	unsigned long flags;
	
	if(ble_cdev == NULL){
		goto exit;	
	}

	ble_file = &ble_cdev->hdev_file;
	
	spin_lock_irqsave(&ble_file->recv_queue.lock,flags);
	__atbm_skb_queue_purge(&ble_file->recv_queue);
	spin_unlock_irqrestore(&ble_file->recv_queue.lock,flags);
exit:
	return 0;
}
#if (LINUX_VERSION_CODE <= KERNEL_VERSION(3, 4, 0))
static void ieee80211_ble_bluez_destruct(struct hci_dev *hdev)
{
	
}
#endif
int ieee80211_ble_bluez_send_frame(
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(3, 12, 0))
			struct hci_dev *hdev,
#endif
			struct sk_buff *skb)
{
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3, 12, 0))
	struct hci_dev *hdev = (struct hci_dev *)skb->dev;
#endif
	char *xmit_buff;
	struct ieee80211_ble_cdev *ble_cdev = dev_get_drvdata(&hdev->dev);
	struct platform_device *pdev;
	
	if(ble_cdev == NULL){
		goto exit;
	}

	pdev = ble_cdev->pdev;

	if(pdev == NULL){
		goto exit;
	}
	switch (bt_cb(skb)->pkt_type) {
	case HCI_COMMAND_PKT:
		hdev->stat.cmd_tx++;
		break;
	case HCI_ACLDATA_PKT:
		hdev->stat.acl_tx++;
		break;
	case HCI_SCODATA_PKT:
		hdev->stat.sco_tx++;
		break;
	};
	atbm_printk_ble("bluez send(%d)(%d)\n",bt_cb(skb)->pkt_type,skb->len);

	/* Prepend skb with frame type */
	memcpy(skb_push(skb, 1), &bt_cb(skb)->pkt_type, 1);

	xmit_buff = ieee80211_ble_commb_ble_alloc_xmit(ble_cdev->pdev,skb->len);

	if (xmit_buff == NULL) {
		goto exit;
	}
	
	atbm_printk_ble("bluez send (%d)\n",skb->len);
	
	WARN_ON(skb_copy_bits(skb,0,xmit_buff,skb->len));

	ieee80211_ble_commb_xmit(pdev, xmit_buff, skb->len);
exit:
	kfree_skb(skb);
	return 0;
}
struct hci_dev *f_hdev;
static int ieee80211_ble_bluez_init(struct ieee80211_ble_cdev *ble_cdev)
{
	struct hci_dev *hdev = NULL;
	
	hdev = hci_alloc_dev();
	f_hdev=hdev;
	if(hdev == NULL){
		goto hdev_err;
	}

	ble_cdev->hdev = hdev;
	hdev->bus = HCI_USB;
	SET_HCIDEV_DEV(hdev, &ble_cdev->pdev->dev);
	dev_set_drvdata(&hdev->dev, ble_cdev);

	hdev->open     = ieee80211_ble_bluez_open;
	hdev->close    = ieee80211_ble_bluez_close;
	hdev->flush    = ieee80211_ble_bluez_flush;
	hdev->send     = ieee80211_ble_bluez_send_frame;
#if (LINUX_VERSION_CODE <= KERNEL_VERSION(3, 4, 0))
	hdev->destruct = ieee80211_ble_bluez_destruct;
#endif
	if(hci_register_dev(hdev) < 0){
		atbm_printk_err("register hdev err\n");
		goto hdev_err;
	}
	return 0;
hdev_err:
	ble_cdev->hdev = NULL;
	if(hdev)
		hci_free_dev(hdev);
	return -ENOMEM;
}
static int ieee80211_ble_bluez_deinit(struct ieee80211_ble_cdev *ble_cdev)
{
	struct hci_dev *hdev = ble_cdev->hdev;

	if(hdev == NULL){
		goto exit;
	}

	dev_set_drvdata(&hdev->dev, NULL);
	
	ble_cdev->hdev = NULL;
	

	hci_unregister_dev(hdev);

	
	hci_free_dev(hdev);
exit:
	return 0;
}
#endif

#ifdef ATBM_SUPPORT_WOW

#define ATBM_BT_CONFIG_FILE "/data/atbm_bt.conf"  // 配置文件路径
#define MAX_FILTERS 3
#define VALUES_PER_FILTER 31

struct bt_filter_entry {
    char values[VALUES_PER_FILTER];
    int value_count;
};

struct bt_filter_config {
    struct bt_filter_entry filters[MAX_FILTERS];
    int filter_count;
};

static struct bt_filter_config bt_config;

static int parse_separated_values(const char *str, struct bt_filter_entry *entry)
{
    char *buf, *token, *ptr;
    int value;
    
    buf = kstrdup(str, GFP_KERNEL);
    if (!buf) {
        return -ENOMEM;
    }
    
    entry->value_count = 0;
    ptr = buf;
    
    while ((token = strsep(&ptr, ",")) != NULL) {
        while (*token == ' ') token++;
        
        if (*token == '\0') {
            continue;
        }
        
        if (kstrtoint(token, 0, &value) == 0) {
            if (entry->value_count < VALUES_PER_FILTER) {
                entry->values[entry->value_count] = value;
                entry->value_count++;
            } else {
                atbm_printk_err("too many values, maximum is %d\n", VALUES_PER_FILTER);
                break;
            }
        } else {
            atbm_printk_err("unable to parse the number: '%s'\n", token);
        }
    }
    
    kfree(buf);
    return entry->value_count;
}

static int parse_bt_filter_line(const char *line)
{
    char *buf, *key, *value, *ptr;
    int filter_index;
    int ret = 0;
    
    if (line[0] == '\0' || line[0] == '#') {
        return 0;
    }
    
    buf = kstrdup(line, GFP_KERNEL);
    if (!buf) {
        return -ENOMEM;
    }
    
    ptr = buf;
    
    // parse key=value
    key = strsep(&ptr, "=");
    value = strsep(&ptr, "=");
    
    if (!key || !value) {
        atbm_printk_err("Invalid configuration line format: %s\n", line);
        kfree(buf);
        return -EINVAL;
    }
    
    while (*key == ' ') key++;
    while (*value == ' ') value++;
    
    if (sscanf(key, "bt_filter%d", &filter_index) != 1) {
        atbm_printk_err("Unknown configuration key: %s\n", key);
        kfree(buf);
        return -EINVAL;
    }
    
    if (filter_index < 0 || filter_index >= MAX_FILTERS) {
        atbm_printk_err("Filter index out of range: %d (maximum %d)\n", filter_index, MAX_FILTERS - 1);
        kfree(buf);
        return -EINVAL;
    }
    
    if (filter_index < bt_config.filter_count) {
        atbm_printk_err("bt_filter%d already existed，will be covered\n", filter_index);
    } else {
        bt_config.filter_count = filter_index + 1;
    }
    
    ret = parse_separated_values(value, &bt_config.filters[filter_index]);
    
    if (ret > 0) {
        atbm_printk_ble("bt_filter%d: parse %d values\n", filter_index, ret);
    } else {
        atbm_printk_err("bt_filter%d: unable to parse: %s\n", filter_index, value);
    }
    
    kfree(buf);
    return ret;
}

void print_bt_filter_config(void)
{
    int i, j;
    
    atbm_printk_err("=== BT Filter Configuration ===\n");
    atbm_printk_err("Total filters: %d\n", bt_config.filter_count);
    
    for (i = 0; i < bt_config.filter_count; i++) {
        if (bt_config.filters[i].value_count > 0) {
            atbm_printk_err("bt_filter%d: ", i);
            for (j = 0; j < bt_config.filters[i].value_count; j++) {
                atbm_printk_err("%d", bt_config.filters[i].values[j]);
                if (j < bt_config.filters[i].value_count - 1) {
                    atbm_printk_err(", ");
                }
            }
            atbm_printk_err(" (%d values)\n", bt_config.filters[i].value_count);
        } else {
            atbm_printk_err("bt_filter%d: <not configured>\n", i);
        }
    }
    atbm_printk_err("=== End of Configuration ===\n");
}

static int read_bt_filter_config(void)
{
    struct file *filp;
    loff_t pos = 0;
    char *file_buf = NULL;
    char *file_ptr;
    char *line;
    ssize_t file_size, bytes_read;
    int ret = 0;
    int line_num = 0;
    
    // 初始化配置结构
    memset(&bt_config, 0, sizeof(bt_config));
    
    atbm_printk_ble("begin read config file : %s\n", ATBM_BT_CONFIG_FILE);
    
    filp = filp_open(ATBM_BT_CONFIG_FILE, O_RDONLY, 0);
    if (IS_ERR(filp)) {
        atbm_printk_err("unable to open : %s, error : %ld\n", ATBM_BT_CONFIG_FILE, PTR_ERR(filp));
        return PTR_ERR(filp);
    }
    
    file_size = vfs_llseek(filp, 0, SEEK_END);
    if (file_size <= 0) {
        atbm_printk_err("unable to get size of file or file is null\n");
        ret = -EINVAL;
        goto out_cleanup;
    }
    
    vfs_llseek(filp, 0, SEEK_SET);
    
    file_buf = kzalloc(file_size + 1, GFP_KERNEL);
    if (!file_buf) {
        atbm_printk_err("kzalloc fail\n");
        ret = -ENOMEM;
        goto out_cleanup;
    }
    
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 19, 0))
    bytes_read = kernel_read(filp, file_buf, file_size, &filp->f_pos);
#elif (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 9, 84))
    bytes_read = kernel_read(filp, filp->f_pos, file_buf, file_size);
#elif (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 9, 14))
    bytes_read = kernel_read(filp, &filp->f_pos, file_buf, file_size);
#else
    bytes_read = vfs_read(filp, file_buf, file_size, &filp->f_pos);
#endif

    if (bytes_read != file_size) {
        atbm_printk_err("read file fail : expect %ld, real %ld\n", file_size, bytes_read);
        ret = -EIO;
        goto out_free;
    }
    
    file_buf[file_size] = '\0';

    file_ptr = file_buf;
    while ((line = strsep(&file_ptr, "\n")) != NULL) {
        line_num++;
        
        if (line[0] == '\0') {
            continue;
        }
        
        ret = parse_bt_filter_line(line);
        if (ret < 0) {
            atbm_printk_err("line %d parse fail : %s\n", line_num, line);
        }
    }

    print_bt_filter_config();
out_free:
    kfree(file_buf);
out_cleanup:
    filp_close(filp, NULL);
    
    if (ret < 0) {
        bt_config.filter_count = 0;
    }
    
    return ret;
}

#define ARRAY_TO_STREAM(p, a, len)                                \
  {                                                               \
    int ijk;                                                      \
    for (ijk = 0; ijk < (len); ijk++) *(p)++ = (uint8_t)(a)[ijk]; \
  }

#define UINT16_TO_STREAM(p, u16)    \
  {                                 \
    *(p)++ = (uint8_t)(u16);        \
    *(p)++ = (uint8_t)((u16) >> 8); \
  }

#define UINT8_TO_STREAM(p, u8) \
  { *(p)++ = (uint8_t)(u8); }

#define HCI_GRP_HOST_CONT_BASEBAND_CMDS (0x03 << 10) /* 0x0C00 */
#define HCI_GRP_VENDOR_SPECIFIC 	(0x3F << 10) /* 0xFC00 */
#define BLE_HCI_VS_SCAN_FILT_CTL  	(0x320 | HCI_GRP_VENDOR_SPECIFIC)
#define BLE_HCI_VS_WOL_EN  			(0x322 | HCI_GRP_VENDOR_SPECIFIC)
#define HCI_RESET 					(0x0003 | HCI_GRP_HOST_CONT_BASEBAND_CMDS)

uint8_t pm_tx = 0;


void send_hci_cmd(struct ieee80211_ble_cdev *cdev, char * hcicmd,int len)
{
	char* xmit_buff;

	xmit_buff = ieee80211_ble_commb_ble_alloc_xmit(cdev->pdev,len);

	if (xmit_buff == NULL) {
		atbm_printk_err("xmit_buff alloc  err\n");
		return;
	}
	
	
	memcpy(xmit_buff, hcicmd, len);
	pm_tx = 1;
	ieee80211_ble_commb_xmit(cdev->pdev, xmit_buff, len);
	msleep(1);
	//printk("tx end.\n");
    pm_tx = 0;
}

void ble_hci_scan_filt_ctl(struct ieee80211_ble_cdev *cdev,uint8_t flag,uint8_t index,uint8_t *string, uint8_t len)
{
    uint8_t hcicmd[48];
	uint8_t *p;
	if(len > 29){
		atbm_printk_err("ble_hci_scan_filt_ctl  err\n");
		return;
	}
		
	hcicmd[0] = 0x01;
	p= &hcicmd[1];
	UINT16_TO_STREAM(p,BLE_HCI_VS_SCAN_FILT_CTL);
	UINT8_TO_STREAM(p,3 + len);
	UINT8_TO_STREAM(p,flag);
	UINT8_TO_STREAM(p,index);
	UINT8_TO_STREAM(p,len);


	ARRAY_TO_STREAM(p,string,len);
	//printf_hexdump(hcicmd,3 + len + 4);
	send_hci_cmd(cdev, hcicmd, 3 + len + 4);
}

void ble_hci_wol_scan_en(struct ieee80211_ble_cdev *cdev, uint8_t en,uint16_t itv,uint16_t win)
{
    uint8_t hcicmd[10];
	uint8_t *p;
	hcicmd[0] = 0x01;
	p= &hcicmd[1];
	UINT16_TO_STREAM(p,BLE_HCI_VS_WOL_EN);
	UINT8_TO_STREAM(p,5);
	UINT8_TO_STREAM(p,en);
	UINT16_TO_STREAM(p,itv);
	UINT16_TO_STREAM(p,win);

	send_hci_cmd(cdev, hcicmd, 9);
}

void ble_hci_reset(struct ieee80211_ble_cdev *cdev)
{
    uint8_t hcicmd[10];
	uint8_t *p;
	hcicmd[0] = 0x01;
	p= &hcicmd[1];
	UINT16_TO_STREAM(p,HCI_RESET);
	UINT8_TO_STREAM(p,0);

	send_hci_cmd(cdev, hcicmd, 4);
}
uint8_t ble_suspand = 0;
void ble_suspend_handle(struct ieee80211_ble_cdev *cdev)
{
	//uint8_t dev_addr[6] = { 0x5e,0x2a,0x53,0xa4,0x16,0x92}; //92:16:a4:53:2a:5e
	// uint8_t dev_addr[6] = { 0xcb,0x1d,0x5d,0x3b,0xa7,0x4b};
	// uint8_t flag[3] = { 0x02,0x01,0x06};
	// uint8_t specific[3] = { 0x12,0xff,0xd6};

	ble_hci_reset(cdev);   

	ble_hci_scan_filt_ctl(cdev,0,0,NULL,0);  //clear

//  ble_hci_scan_filt_ctl(cdev,1,0,dev_addr,sizeof(dev_addr)); 
//	ble_hci_scan_filt_ctl(cdev,1,6,flag,sizeof(flag)); 
//	ble_hci_scan_filt_ctl(cdev,1,18,specific,sizeof(specific)); 
	int i;
  for (i = 0; i < bt_config.filter_count; i++) {
      if (bt_config.filters[i].value_count > 0) {
      		uint8_t flag = bt_config.filters[i].values[0];
      		uint8_t index = bt_config.filters[i].values[1];

      		size_t  filter_adv_data_len = bt_config.filters[i].value_count -2;
      		char filter_adv_data[filter_adv_data_len];
      		atbm_printk_err("flag %d, index %d, data len %d \n", flag, index, filter_adv_data_len);
      		memcpy(filter_adv_data, &bt_config.filters[i].values[2], filter_adv_data_len);

      		ble_hci_scan_filt_ctl(cdev, flag, index, filter_adv_data, filter_adv_data_len);
      }
  }

	ble_hci_wol_scan_en(cdev,1,0x50,0x50);
	pm_tx = 0;
	msleep(10);
}

#include <linux/gpio.h>
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 14, 0)
static struct wakeup_source *wlan_irq_ws;
static struct wakeup_source *wakeup_source_ws;
#else
#include <linux/wakelock.h>
static struct wake_lock wlan_irq_wl;
static struct wake_lock wakeup_source_wl;
#endif
static struct input_dev *bluetooth_remoter = NULL;
static void ieee80211_ble_file_prepare_exit(struct ieee80211_ble_cdev *ble_cdev);

static int match_by_bustype(struct device *dev, const void *data)
{
    struct input_dev *input_dev;
    __u16 target_bustype = *(const __u16 *)data;

    input_dev = to_input_dev(dev);
    if (!input_dev) {
        atbm_printk_err("input_dev is NULL");
        return 0;
    }

    if (input_dev->id.bustype == target_bustype) {
        atbm_printk_always("find bluetooth input device name %s ! \n", input_dev->name);
        return 1;
    }

    return 0;
}

static struct input_dev *find_bluetooth_input_device()
{
    struct device *dev;
    struct input_dev *input_dev = NULL;
    __u16 bustype = BUS_BLUETOOTH;

    dev = class_find_device(&input_class, NULL, &bustype, match_by_bustype);

    if (dev) {
        input_dev = to_input_dev(dev);
        put_device(dev);
    }

    return input_dev;
}

int send_key_to_bluetooth_device(struct input_dev *bt_dev,
                                 unsigned int key_code,
                                 int pressed)
{
    int ret = 0;

    if (!bt_dev) {
        atbm_printk_err("BT Key: bt_dev is NULL\n");
        return -EINVAL;
    }

    atbm_printk_always("BT Key: Sent key %s (code=%u) to device '%s'\n",
           pressed ? "PRESS" : "RELEASE", key_code,
           bt_dev->name ? bt_dev->name : "unknown");

    if (!pressed && pressed != 0) {  // pressed只能是0或1
        atbm_printk_err("BT Key: pressed must be 0 or 1, got %d\n", pressed);
        return -EINVAL;
    }

    if (!test_bit(EV_KEY, bt_dev->evbit)) {
        atbm_printk_err("BT Key: Device does not support EV_KEY events\n");
        return -ENOTSUPP;
    }

    if (key_code >= KEY_MAX) {
        atbm_printk_err("BT Key: Key code %u out of range\n", key_code);
        return -ERANGE;
    }

    if (!test_bit(key_code, bt_dev->keybit)) {
        atbm_printk_err("BT Key: Key code %u not supported by device\n", key_code);
    }

    input_report_key(bt_dev, key_code, pressed);
    input_sync(bt_dev);

    return ret;
}

static int wakeup_reason_pm_event(struct notifier_block *notifier,
        unsigned long pm_event, void *unused)
{
	struct ieee80211_ble_cdev *ble_cdev;
	int ret = NOTIFY_DONE;
	struct ieee80211_local *local ;
	struct atbm_common *hw_priv;
	char active_wakeup_sources[35];
	struct atbm_vif *priv;
	int val32 = 1;
	int i = 0;

	ble_cdev = container_of(notifier, struct ieee80211_ble_cdev, pm_notifier);
	   if (ble_cdev == NULL) {
        atbm_printk_err("ble_cdev is null ,can not set command when wakeup\n");
        return ret;
    }
	local = ble_to_local(ble_cdev->pdev);
	hw_priv=local->hw.priv;
	
    switch (pm_event) {
    case PM_SUSPEND_PREPARE:
		atbm_printk_always("ble suspend...\n");
		//ieee80211_ble_file_prepare_exit(ble_cdev);
		if(!ble_suspand){
			bluetooth_remoter = find_bluetooth_input_device();

			val32 = 1;
        	wsm_write_mib(hw_priv, WSM_MIB_ID_START_WOL,
                                &val32, sizeof(val32), 0);
			atbm_printk_err("suspend wol=%d\n", val32);

			ble_suspend_handle(ble_cdev);
			//msleep(1000);
			ble_suspand = 1;
		}
		
		atbm_printk_always("ble suspend ok.\n");
		ret = NOTIFY_OK;
        break;
	case PM_POST_SUSPEND :
        atbm_printk_always("ble resume...\n");
        if (ble_suspand) {
            ble_suspand--;

            pm_get_active_wakeup_sources(active_wakeup_sources, sizeof(active_wakeup_sources));
            atbm_printk_always("%s\n", active_wakeup_sources);

			val32=0;
        	wsm_write_mib(hw_priv, WSM_MIB_ID_START_WOL,
                                &val32, sizeof(val32), 0);
			atbm_printk_err("resume wol=%d\n", val32);

#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 14, 0)
            if (wlan_irq_ws->active) {
#else
            if (wake_lock_active(&wlan_irq_wl)) {
#endif
                send_key_to_bluetooth_device(bluetooth_remoter, KEY_POWER, 1);
                msleep(10);
                ieee80211_ble_file_prepare_exit(ble_cdev);
            } else {
                if (strstr(active_wakeup_sources, "[timerfd]")) {
                    atbm_printk_always("rtc wake up\n");
                } else {
                    atbm_printk_always("non bluetooth or rtc wake up\n");
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 14, 0)
                    __pm_wakeup_event(wakeup_source_ws, 2 * HZ);
#else
                    wake_lock_timeout(&wakeup_source_wl, msecs_to_jiffies(2000));
#endif
                    ble_hci_wol_scan_en(ble_cdev,0,0,0);
                    ieee80211_ble_file_prepare_exit(ble_cdev);
                }
            }
        }

		ret = NOTIFY_OK;
		break;
	default:
		break;
    }
	
	return ret;
}

extern int atbm_set_pm(struct atbm_vif *priv, const struct wsm_set_pm *arg);
static int reboot_notifier_call(struct notifier_block *nb,
				unsigned long action, void *unused) {
    struct ieee80211_ble_cdev *ble_cdev;
    int ret = NOTIFY_DONE;
    struct ieee80211_local *local ;
    struct atbm_common *hw_priv;
    struct atbm_vif *priv;
    int val32 = 1;
    int i = 0;

    ble_cdev = container_of(nb, struct ieee80211_ble_cdev, reboot_notifier);
    if (ble_cdev == NULL) {
        atbm_printk_err("ble_cdev is null ,can not set command when reboot\n");
        return ret;
    }

    local = ble_to_local(ble_cdev->pdev);
    hw_priv = local->hw.priv;
    if (!hw_priv) {
        atbm_printk_err("hw_priv is null\n");
        return ret;
    }

    switch (action) {
        case SYS_RESTART:
            atbm_printk_always("SYS_RESTART\n");
            atbm_for_each_vif(hw_priv, priv, i) {
                if (!priv) {
                    atbm_printk_err("priv is null, direct write mib command\n");
                    wsm_write_mib(hw_priv, WSM_MIB_ID_START_WOL,
                                            &val32, sizeof(val32), 0);
                    continue;
                }

                priv->powersave_mode.pmMode = WSM_PSM_FAST_PS;
                priv->powersave_mode.fastPsmIdlePeriod = 0xFF;
                atbm_set_pm(priv, &priv->powersave_mode);

                wsm_write_mib(hw_priv, WSM_MIB_ID_START_WOL,
                                        &val32, sizeof(val32), priv->if_id);
            }

            ble_suspend_handle(ble_cdev);
            ret = NOTIFY_OK;
            break;
        case SYS_POWER_OFF:
            atbm_printk_always("SYS_POWER_OFF\n");
            ret = NOTIFY_OK;
            break;
        case SYS_HALT:
            atbm_printk_always("SYS_HALT\n");
            ret = NOTIFY_OK;
            break;
        default:
            atbm_printk_err("Unknown reboot action: 0x%x\n", action);
            break;
    }

    return ret;
}

static irqreturn_t rfkill_wake_host_irq(int irq, void *dev)
{
        atbm_printk_err("wake host\n");
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 14, 0)
        __pm_wakeup_event(wlan_irq_ws, 20 * HZ);
#else
        wake_lock_timeout(&wlan_irq_wl,
                          msecs_to_jiffies(20000));
#endif
        return IRQ_HANDLED;
}

static int gpio_irq;
static int atbm_request_wol_irq(void)
{
        int gpio = 208;
        int ret = 0;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 14, 0)
        wlan_irq_ws = wakeup_source_register(NULL, "rfkill_rk_irq_wl");
        wakeup_source_ws = wakeup_source_register(NULL, "ohter_wakeup_source_wl");
#else
        wake_lock_init(&wlan_irq_wl, WAKE_LOCK_SUSPEND,
                       "rfkill_rk_irq_wl");
        wake_lock_init(&wakeup_source_wl, WAKE_LOCK_SUSPEND,
                       "ohter_wakeup_source_wl");
#endif

        if(gpio_is_valid(gpio)){
                gpio_request(gpio, "wake_host");
//              gpio_direction_output(gpio,0);
                gpio_direction_input(gpio);
                atbm_printk_err("valid wol_irq = %d\n",gpio);
                gpio_irq = gpio_to_irq(gpio);
                ret = request_irq(gpio_irq, rfkill_wake_host_irq,IRQF_TRIGGER_RISING,
                                  "atbm_wol", NULL);
                enable_irq_wake(gpio_irq);

        }
        atbm_printk_err("atbm_request_wol_irq ret = %d\n",ret);
        return ret;
}

static void atbm_release_wol_irq(void){
        int gpio = 208;

        disable_irq_wake(gpio_irq);
        free_irq(gpio_irq,NULL);
        gpio_free(gpio);
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 14, 0)
        wakeup_source_unregister(wlan_irq_ws);
        wakeup_source_unregister(wakeup_source_ws);
#else
        wake_lock_destroy(&wlan_irq_wl);
        wake_lock_destroy(&wakeup_source_wl);
#endif
}

#endif



static int ieee80211_ble_cdev_init(struct ieee80211_ble_cdev *ble_cdev)
{	
	spin_lock_init(&ble_cdev->lock);
	INIT_LIST_HEAD(&ble_cdev->ble_files);
	return 0;
}

static int ieee80211_ble_cdev_deinit(struct ieee80211_ble_cdev *ble_cdev)
{
	struct ieee80211_ble_file *ble_file;
	spin_lock_bh(&ble_cdev->lock);
	while(!list_empty(&ble_cdev->ble_files)){
		ble_file = list_first_entry(&ble_cdev->ble_files, struct ieee80211_ble_file, head);
		/*
		*del list
		*/
		ieee80211_ble_file_flush(ble_file);	
	}
	spin_unlock_bh(&ble_cdev->lock);
	return 0;
}

static int atbm_ble_platform_probe(struct platform_device *pdev)
{
	
	struct ieee80211_ble_cdev *ble_cdev;

	ble_cdev = atbm_kzalloc(sizeof(struct ieee80211_ble_cdev),GFP_KERNEL);

	if(ble_cdev == NULL){
		goto err;
	}
		
	if(ieee80211_ble_commb_start(pdev)){
		goto err;
	}
	
	ieee80211_ble_commb_subscribe(pdev, ieee80211_ble_cdev_rx);
	ble_cdev->pdev = pdev;
	ieee80211_ble_cdev_init(ble_cdev);
	dev_set_drvdata(&pdev->dev,ble_cdev);
	ble_cdev->ble_devt = ble_devt;
	ble_cdev->ble_device = device_create(ble_class, &pdev->dev,ble_cdev->ble_devt, ble_cdev, "atbm_ioctl");

	if(ble_cdev->ble_device == NULL){
		goto err;
	}

#ifdef ATBM_SUPPORT_WOW
	ble_cdev->pm_notifier.notifier_call = wakeup_reason_pm_event;
	ble_cdev->pm_notifier.priority  = 255;
	register_pm_notifier(&ble_cdev->pm_notifier);

	ble_cdev->reboot_notifier.notifier_call = reboot_notifier_call;
	ble_cdev->reboot_notifier.priority = 255;
	register_reboot_notifier(&ble_cdev->reboot_notifier);

	atbm_request_wol_irq();
	read_bt_filter_config();
#endif

	ieee80211_ble_cdev_lock(ble_cdev->ble_device);
	ieee80211_ble_cdev_set_priv(ble_cdev->ble_device,ble_cdev);
	ieee80211_ble_cdev_unlock(ble_cdev->ble_device);
	atbm_printk_always("ble_platform_probe(%p)\n",ble_cdev);
#ifdef CONFIG_ATBM_SUPPORT_BLUEZ
	if(ieee80211_ble_bluez_init(ble_cdev)){
		goto err;
	}
#endif

	
	return 0;
err:
	if(ble_cdev){
		ieee80211_ble_cdev_deinit(ble_cdev);
		atbm_kfree(ble_cdev);
	}
	ieee80211_ble_commb_unsubscribe(pdev);
	return -1;
}
static void	ieee80211_ble_file_prepare_skb_destructor(struct sk_buff *skb)
{
	struct ieee80211_ble_status *cb  = IEEE80211_BLE_SKB_CB(skb);
	struct completion	*done  = cb->context2;

	if(done){
		complete(done);
		atbm_printk_err("ble_file skb destructor\n");
	}
}

static void ieee80211_ble_file_prepare_exit(struct ieee80211_ble_cdev *ble_cdev)
{
	struct ieee80211_ble_file *ble_file;
	struct sk_buff *new = NULL;
	struct completion	done;
	
	init_completion(&done);
	
	spin_lock_bh(&ble_cdev->lock);
	
	list_for_each_entry(ble_file, &ble_cdev->ble_files, head){
		
		
		if(ble_file->ops->dev_type != BLE_DEV_TYPE_BLUEDROID){
			continue;
		}

		atbm_printk_ble("ble_file bluedroid exit\n");
		
		new = atbm_dev_alloc_skb(sizeof(struct ioctl_status_async));
		
		if(new){
			int idx = 0;
			struct ioctl_status_async *async = (struct ioctl_status_async *)new->data;
			struct ieee80211_ble_status *cb  = IEEE80211_BLE_SKB_CB(new);

			cb->hw_hdr_size = sizeof(struct wsm_hdr);
			cb->size        = 8;
			cb->context1    = ble_file;
			cb->context2    = &done;

			async->event_buffer[idx++] = 0;
			async->event_buffer[idx++] = 0;
			async->event_buffer[idx++] = 0;
			async->event_buffer[idx++] = 0;
			async->event_buffer[idx++] = 0x04;
			async->event_buffer[idx++] = 0x10;
			async->event_buffer[idx++] = 0x01;
			async->event_buffer[idx++] = 0x32;
			async->driver_mode = 0;
			async->type        = 0;
			async->list_empty  = 0;
			ble_file->exiting  = true;
			atbm_skb_put(new,sizeof(struct ioctl_status_async));
			
			new->destructor = ieee80211_ble_file_prepare_skb_destructor;
			
			if(ble_file->ops->recv(ble_file,new) != 0){
				atbm_kfree_skb(new);
			}

			
		}

		break;
	}
	
	if(new == NULL)
		complete(&done);
	
	spin_unlock_bh(&ble_cdev->lock);

	if (!wait_for_completion_timeout(&done, 10*HZ)){
		atbm_printk_err("%s:waiting read timeout\n",__func__);
		ieee80211_ble_cdev_deinit(ble_cdev);
	}
}
static int atbm_ble_platform_remove(struct platform_device *pdev)
{
	struct ieee80211_ble_cdev *ble_cdev = dev_get_drvdata(&pdev->dev);

	ieee80211_ble_file_prepare_exit(ble_cdev);
	
	ieee80211_ble_commb_stop(pdev);
	ieee80211_ble_commb_unsubscribe(pdev);

	ieee80211_ble_cdev_lock(ble_cdev->ble_device);
#ifdef CONFIG_ATBM_SUPPORT_BLUEZ
	ieee80211_ble_bluez_deinit(ble_cdev);
#endif
	ieee80211_ble_cdev_set_priv(ble_cdev->ble_device,NULL);
	ieee80211_ble_cdev_deinit(ble_cdev);
	ieee80211_ble_cdev_unlock(ble_cdev->ble_device);
	synchronize_rcu();

#ifdef ATBM_SUPPORT_WOW
	unregister_pm_notifier(&ble_cdev->pm_notifier);
	unregister_reboot_notifier(&ble_cdev->reboot_notifier);
	atbm_release_wol_irq();
#endif

	device_destroy(ble_class,ble_cdev->ble_devt);
	
	dev_set_drvdata(&pdev->dev,NULL);
	atbm_printk_always("ble_platform_remove(%p)\n",ble_cdev);
	atbm_kfree(ble_cdev);
	return 0;
}

static struct platform_driver atbm_ble_platform_driver = {
	.probe = atbm_ble_platform_probe,
	.remove = atbm_ble_platform_remove,
	.driver = {
		.name = "atbm_ble",
	},
};
#ifdef BLUEDROID
ssize_t ieee8021_ble_operations_bluedriod_read (struct ieee80211_ble_cdev *cdev, 
					struct ieee80211_ble_file *ble_file,struct sk_buff *skb,
					char __user *buff, size_t len)
{
	struct ieee80211_ble_status *cb = IEEE80211_BLE_SKB_CB(skb);
	ssize_t ret = 0;
	ssize_t copy_len = 0;

	atbm_printk_ble("read_bluedroid in (%zu)(%d)(%zu)(%zu)\n",cb->size,skb->len,len,cb->nr);
	if(cb->nr == 0){
		/*
		*remove type,driver_mode,list_empty;
		*/
		atbm_skb_pull(skb,offsetof(struct ioctl_status_async, event_buffer));
		/*
		*remove hw hdr
		*/
		atbm_skb_pull(skb,cb->hw_hdr_size);

		cb->size -= cb->hw_hdr_size;

		atbm_skb_trim(skb, cb->size);
	}
	atbm_printk_ble("read_bluedroid out(%zu)(%d)(%zu)\n",cb->size,skb->len,len);
	
	copy_len = min(len,(size_t)skb->len);
		
	ret = copy_to_user(buff, skb->data,copy_len);
		
	if(ret == 0){
		ret = copy_len;		
	}else {
		ret = -1;
	}

	return ret;
}
static ssize_t ieee8021_ble_operations_bluedriod_write (struct ieee80211_ble_cdev *cdev, 
					struct ieee80211_ble_file *ble_file,size_t len)
{
	char* xmit_buff;

	xmit_buff = ieee80211_ble_commb_ble_alloc_xmit(cdev->pdev,len);

	if (xmit_buff == NULL) {
		goto err;
	}
	
	atbm_printk_ble("bluedriod_write (%zu)\n",len);
	
	memcpy(xmit_buff, ble_file->ioctl_data, len);

	ieee80211_ble_commb_xmit(cdev->pdev, xmit_buff, len);

	return len;
err:
	return -1;
}
static ssize_t ieee8021_ble_operations_bluedriod_ioctl(struct ieee80211_ble_cdev *ble_cdev, 
					struct ieee80211_ble_file *ble_file,unsigned int cmd, unsigned long arg)
{
	atbm_printk_ble("bluedroid not support ioctl\n");
	return -1;
}
static struct ieee8021_ble_operations ieee880211_ble_ops = {
	.dev_type	 = BLE_DEV_TYPE_BLUEDROID,
	.cache_limit = 128,
	.read  = ieee8021_ble_operations_bluedriod_read,
	.write = ieee8021_ble_operations_bluedriod_write,
	.ioctl = ieee8021_ble_operations_bluedriod_ioctl,
	.recv  = ieee80211_ble_file_submit_skb,
};
#else
ssize_t ieee8021_ble_operations_default_read (struct ieee80211_ble_cdev *cdev, 
					struct ieee80211_ble_file *ble_file,struct sk_buff *skb,
					char __user *buff, size_t len)
{
	ssize_t copy_len = min(len,sizeof(struct ioctl_status_async));
	ssize_t ret;
	struct ieee80211_ble_status *cb = IEEE80211_BLE_SKB_CB(skb);

	if(cb->nr != 0){
		atbm_printk_err("ieee8021_ble_operations_default_read:nr != 0 \n");
		return -1;
	}
	
	ret = copy_to_user(buff, skb->data,copy_len);
		
	if(ret == 0){
		ret = copy_len;
	}else {
		ret = -1;
	}

	return ret;	
}
static void ieee80211_ble_ioctl_tx(struct ieee80211_ble_cdev *ble_cdev,uint8_t* buf)
{
#ifdef CONFIG_WIFI_BT_COMB
	char* xmit_buff;
	uint8_t* tx_pkt = &buf[2];
	u16 tx_len = *(u16*)buf;
	xmit_buff = NULL;
	rcu_read_lock();

	xmit_buff = ieee80211_ble_commb_ble_alloc_xmit(ble_cdev->pdev,HCI_ACL_SHARE_SIZE);

	if (xmit_buff == NULL) {
		goto pkt_free;
	}
	memcpy(xmit_buff, tx_pkt, tx_len);
	ieee80211_ble_commb_xmit(ble_cdev->pdev, xmit_buff, tx_len);
pkt_free:
	rcu_read_unlock();
	return;
#else
	atbm_printk_always("unsupport ble mode\n");
#endif //#ifdef CONFIG_WIFI_BT_COMB
}
static ssize_t ieee8021_ble_operations_default_write (struct ieee80211_ble_cdev *cdev, 
					struct ieee80211_ble_file *ble_file,size_t len)
{
	ieee80211_ble_ioctl_tx(cdev,ble_file->ioctl_data);

	return len;
}
static ssize_t ieee8021_ble_operations_default_ioctl(struct ieee80211_ble_cdev *ble_cdev, 
					struct ieee80211_ble_file *ble_file,unsigned int cmd, unsigned long arg)
{
	if (copy_from_user(ble_file->ioctl_data, (struct at_cmd_direct *)arg,IEEE80211_BLE_IOCTL_DATA_SIZE)){
		atbm_printk_err("%s: copy_from_user err.\n", __func__);
		goto err;
	}
	
	switch(cmd){
	case ATBM_BLE_COEXIST_START:
		ieee80211_ble_ioctl_start(ble_cdev,ble_file->ioctl_data);
		break;
	case ATBM_BLE_COEXIST_STOP:
		ieee80211_ble_ioctl_stop(ble_cdev,ble_file->ioctl_data);
		break;
#ifdef CONFIG_ATBM_BLE_ADV_COEXIST
	case ATBM_BLE_SET_ADV_DATA:
		atbm_ioctl_ble_set_adv_data(ble_cdev->pdev->dev.platform_data,ble_file->ioctl_data);		
		break;
	case ATBM_BLE_ADV_RESP_MODE_START:
		atbm_ioctl_ble_adv_resp_start(ble_cdev->pdev->dev.platform_data,ble_file->ioctl_data); 
		break;
	case ATBM_BLE_SET_RESP_DATA:
		atbm_ioctl_ble_set_resp_data(ble_cdev->pdev->dev.platform_data,ble_file->ioctl_data);	
		break;
#endif  //#ifdef CONFIG_ATBM_BLE_ADV_COEXIST
	case ATBM_BLE_HIF_TXDATA:
		ieee80211_ble_ioctl_tx(ble_cdev,ble_file->ioctl_data);
		break;
	default:
		atbm_printk_err("%s cmd %d invalid.\n", __func__, cmd);
		goto err;
	}
	return 0;
err:
	return -1;
}
static struct ieee8021_ble_operations ieee880211_ble_ops = {
	.dev_type    = BLE_DEV_TYPE_NBLE,
	.cache_limit = 32,
	.read  = ieee8021_ble_operations_default_read,
	.write = ieee8021_ble_operations_default_write,
	.ioctl = ieee8021_ble_operations_default_ioctl,
	.recv  = ieee80211_ble_file_submit_skb,
};
#endif
static void ieee8021_ble_operations_init(struct ieee80211_ble_file *ble_file)
{
	ble_file->ops = &ieee880211_ble_ops;
}
static struct file_operations ieee880211_ble_ioctl_fops = {
    .owner 			= THIS_MODULE,
    .open 			= ieee80211_ble_ioctl_open,
    .release 		= ieee80211_ble_ioctl_release,
    .read 			= ieee80211_ble_read,
    .unlocked_ioctl = ieee80211_ble_unlock_ioctl,
    .fasync 		= ieee80211_ble_ioctl_fasync,
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4, 0, 0))
	.aio_write 		= ieee80211_ble_ioctl_writev,
#else
	.write_iter 	= ieee80211_ble_ioctl_writev,
#endif
	.write 			= ieee80211_ble_ioctl_write,
	.poll 			= ieee80211_ble_ioctl_poll,
	.flush 			= ieee80211_ble_ioctl_flush,
};

int  ieee80211_ble_platform_init(void)
{
	int ret = -1;
	atbm_printk_err("ieee80211_ble_platform_init\n");
	ret = platform_driver_register(&atbm_ble_platform_driver);
	
	if (ret){
		goto err;
	}
	
	ret = alloc_chrdev_region(&ble_devt, 0, ATBM_BLE_MAX, "atbm_ioctl");
	
	if (ret) {
		atbm_printk_err("Unable to lock minors for atbm_ioctl\n");
		goto error_region;
	}
	atbm_printk_err("atbm_ioctl ok\n");
	ble_class = class_create(THIS_MODULE, "atbm_ioctl_class");

	if(ble_class == NULL){
		ret = -1;
		atbm_printk_err("fail to alloc class\n");
		goto error_class;
	}
	
	ble_device_cdev.owner = THIS_MODULE;
	cdev_init(&ble_device_cdev, &ieee880211_ble_ioctl_fops);
	
	ret = cdev_add(&ble_device_cdev, ble_devt, ATBM_BLE_MAX);
	
	if (ret) {
		atbm_printk_err("Unable to get ble dev major %d\n",ble_devt);
		goto error_cdev;
	}
	atbm_printk_always("platform_init(%d)\n",MAJOR(ble_devt));
	return ret;
error_cdev:
	class_destroy(ble_class);
error_class:
	unregister_chrdev_region(ble_devt, ATBM_BLE_MAX);
error_region:
	platform_driver_unregister(&atbm_ble_platform_driver);
err:
	return ret;
}

void  ieee80211_ble_platform_exit(void)
{
	platform_driver_unregister(&atbm_ble_platform_driver);
	class_destroy(ble_class);
	cdev_del(&ble_device_cdev);
	unregister_chrdev_region(ble_devt, ATBM_BLE_MAX);
}
#endif
/**
 * @brief BLE 设备接收处理函数（底层接口）
 * 
 * @details 该函数是 BLE 接收处理的底层接口，从 WSM 层接收 BLE 事件数据，
 *          封装成 SKB 后调用上层接收函数。该函数在 tasklet 或软中断上下文中调用。
 * 
 * **处理流程**:
 * 1. **分配 SKB**: 分配 `ioctl_status_async` 结构体大小的 SKB
 * 2. **设置控制块**: 设置 `ieee80211_ble_status` 控制块信息
 *    - `hw_hdr_size`: WSM 头部大小
 *    - `size`: 事件数据长度
 *    - `context1`, `context2`: 上下文指针（设置为 NULL）
 * 3. **复制事件数据**: 将事件数据复制到 `async->event_buffer`
 * 4. **设置事件类型**: `type = 0` 表示广告报告（默认）
 * 5. **调用上层接收函数**: 调用 `ieee80211_ble_recv()` 将 SKB 加入接收队列
 * 
 * **事件数据格式**:
 * - `event_buffer`: 包含 WSM BLE 事件数据（`wsm_ble_adv_rpt` 或 `wsm_ble_conn_rpt`）
 * - `type`: 事件类型（0=广告报告，1=连接报告，默认0）
 * 
 * @param hw 指向ieee80211_hw结构体的指针，表示硬件设备
 * @param event_buffer 指向事件数据缓冲区的指针，包含WSM BLE事件数据
 * @param event_len 事件数据长度（字节）
 * 
 * @note 该函数在 tasklet 或软中断上下文中调用（从 `atbm_rx_ble_framme_bh_cb()` 调用）
 * @note 事件数据长度不能超过 `MAX_SYNC_EVENT_BUFFER_LEN`
 * @note SKB 会被加入到 BLE 接收队列，由接收线程处理
 * 
 * @see atbm_rx_ble_framme_bh_cb() - BLE 帧接收处理函数（tasklet上下文）
 * @see ieee80211_ble_recv() - BLE 接收处理函数（上层接口）
 * @see wsm_ble_indication() - WSM BLE 指示事件处理函数
 */
void ieee80211_ble_dev_recv(struct ieee80211_hw *hw,u8 *event_buffer, u16 event_len)
{
	struct sk_buff *skb;

	skb = atbm_dev_alloc_skb(sizeof(struct ioctl_status_async));

	if(skb){
		struct ioctl_status_async *async = (struct ioctl_status_async *)skb->data;
		struct ieee80211_ble_status *cb  = IEEE80211_BLE_SKB_CB(skb);
		
		cb->hw_hdr_size = sizeof(struct wsm_hdr);
		cb->size = event_len;
		cb->context1 = NULL;
		cb->context2 = NULL;
		
		BUG_ON(event_len > MAX_SYNC_EVENT_BUFFER_LEN);
		memcpy(async->event_buffer,event_buffer,event_len);
		async->driver_mode = 0;
		async->type        = 0;
		async->list_empty  = 0;
		atbm_skb_put(skb,sizeof(struct ioctl_status_async));
		
		ieee80211_ble_recv(hw,skb);
	}
}
static void  ieee80211_ble_dump(const char *string,u8 *mem,size_t len)
{
#if 0
	size_t i = 0;
	atbm_printk_err("[%s]:\n",string);

	for(i = 0; i< len ; i++){
		if(!(i % 16)){
			atbm_printk_err("\n");
		}
		atbm_printk_err("[%x]",mem[i]);
	}
#endif	
}
static int ieee80211_ble_thread_wakeup(struct ieee80211_ble_thread *thread)
{

	void *bh;
	rcu_read_lock();
	if(test_and_set_bit(THREAD_ACTION_WAKEUP, &thread->flags) == 0){
		bh = rcu_dereference(thread->thread);
		if(bh){			
			wake_up_process((struct task_struct *)bh);
		}
	}
	rcu_read_unlock();
	return 0;
}

static int ieee80211_ble_thread_deinit(struct ieee80211_ble_thread *thread)
{
	void *bh;
	struct ieee80211_local *local = thread->local;
	struct ieee80211_ble_local *ble_local = &local->ble_local;
	
	set_bit(THREAD_ACTION_SHOULD_STOP,&thread->flags);
	spin_lock_bh(&ble_local->ble_spin_lock);
	bh = rcu_dereference(thread->thread);
	rcu_assign_pointer(thread->thread,NULL);
	spin_unlock_bh(&ble_local->ble_spin_lock);
	if (bh){
		synchronize_rcu();
		kthread_stop(bh);
	}

	return 0;
}

static int ieee80211_ble_kthread_should_stop(struct ieee80211_ble_thread *thread)
{
	if(!kthread_should_stop()){
		return 0;
	}
	
	set_bit(THREAD_ACTION_SHOULD_STOP,&thread->flags);
	if(test_bit(THREAD_ACTION_SHOULD_SUSPEND, &thread->flags)) {
		if (!test_and_set_bit(THREAD_ACTION_SUSPENED, &thread->flags))
			complete(&thread->suspended);
	}

	return 1;
}
static void ieee80211_ble_schedule_timeout(struct ieee80211_ble_thread *thread)
{
	signed long timeout = schedule_timeout(thread->wakeup_period);

	if (timeout == 0 && thread->period_handle){
		thread->period_handle(thread);
	}
}

static int ieee80211_ble_wait_action(struct ieee80211_ble_thread *thread)
{
	set_current_state(TASK_INTERRUPTIBLE);	
	while (!ieee80211_ble_kthread_should_stop(thread)) {
		if (test_and_clear_bit(THREAD_ACTION_WAKEUP,
				       &thread->flags)) {
			__set_current_state(TASK_RUNNING);
			return 0;
		}
		if (!ieee80211_ble_kthread_should_stop(thread))
			ieee80211_ble_schedule_timeout(thread);
		set_current_state(TASK_INTERRUPTIBLE);
		
	}
	__set_current_state(TASK_RUNNING);
	return -1;
}

static int ieee80211_ble_thread_process(void *val)
{
	struct ieee80211_ble_thread *thread = (struct ieee80211_ble_thread *)val;
	atbm_printk_init("[%s] start\n",thread->name);
	while(!ieee80211_ble_wait_action(thread)){
		thread->thread_fn(thread);
	}
	atbm_printk_init("[%s] stop\n",thread->name);
	return 0;
}

static int ieee80211_ble_thread_init(struct ieee80211_ble_thread *thread)
{	
	thread->thread = kthread_create(ieee80211_ble_thread_process,thread, thread->name);
	
	if (IS_ERR(thread->thread)){
		thread->thread = NULL;
		atbm_printk_err("sdio %s err\n",thread->name);
		return -1;
	}
	init_completion(&thread->suspended);
	return  0;
}
/**
 * @brief BLE 发送线程处理函数
 * 
 * @details 该函数是 BLE 发送线程的主处理函数，从发送队列中取出数据包并通过
 *          硬件操作函数发送到固件。
 * 
 * **处理流程**:
 * 1. **处理队列数据包**: 循环从发送队列中取出数据包
 * 2. **调用硬件操作函数**: 调用 `local->ops->do_ble_xmit()` 发送数据包
 * 3. **释放 SKB**: 发送完成后释放 SKB
 * 
 * **硬件操作函数**:
 * - `do_ble_xmit`: 硬件层的 BLE 发送函数（通常是 `atbm_ble_do_ble_xmit()`）
 * - 该函数会将数据包通过 WSM 接口发送到固件
 * 
 * **发送队列**:
 * - `ble_local->ble_xmit_queue`: BLE 发送队列，用于缓存待发送的数据包
 * - 数据包由字符设备的 `write` 操作函数加入队列
 * 
 * @param thread 指向ieee80211_ble_thread结构体的指针，表示BLE发送线程
 * 
 * @return int 始终返回0
 * 
 * @note 该函数在 BLE 发送线程中运行
 * @note 函数会处理队列中的所有数据包，直到队列为空
 * @note 发送完成后会释放 SKB
 * 
 * @see ieee80211_ble_ioctl_write() - BLE 字符设备写入函数（将数据包加入队列）
 * @see atbm_ble_do_ble_xmit() - BLE 发送硬件操作函数
 * @see wsm_ble_xmit() - WSM BLE 数据发送函数
 */
static int ieee80211_ble_xmit_thread(struct ieee80211_ble_thread *thread)
{
	struct sk_buff *skb;
	struct ieee80211_local *local = thread->local;
	struct ieee80211_ble_local *ble_local = &local->ble_local;

	while((skb  =  atbm_skb_dequeue(&ble_local->ble_xmit_queue))){
		
		/*
		*start tx
		*/
		BUG_ON(local->ops->do_ble_xmit == NULL);
		//printk("[ble xmit]:len [%d]\n",skb->len);
		ieee80211_ble_dump(__func__,skb->data,skb->len);
		local->ops->do_ble_xmit(&local->hw,skb->data,skb->len);
		/*
		*free skb
		*/
		atbm_dev_kfree_skb(skb);
	}

	return 0;
}
static int ieee80211_ble_xmit_init(struct ieee80211_local *local)
{
	struct ieee80211_ble_local *ble_local = &local->ble_local;
	struct ieee80211_ble_thread *thread = &ble_local->xmit_thread;
	
	atbm_skb_queue_head_init(&ble_local->ble_xmit_queue);

	thread->flags = 0;
	thread->name  = ieee80211_alloc_name(&local->hw,"ble_xmit");
	thread->period_handle = NULL;
	thread->thread_fn = ieee80211_ble_xmit_thread;
	thread->local = local;
	thread->wakeup_period = MAX_SCHEDULE_TIMEOUT;

	if(ieee80211_ble_thread_init(thread)){
		atbm_printk_err("ble_xmit thread err\n");
		return -1;
	}
	ieee80211_ble_thread_wakeup(thread);
	return 0;
}
/**
 * @brief BLE 接收处理函数（上层接口）
 * 
 * @details 该函数是 BLE 接收处理的上层接口，将接收到的 BLE 数据包加入到接收队列，
 *          并唤醒接收线程进行处理。该函数在中断上下文或软中断上下文中调用。
 * 
 * **处理流程**:
 * 1. **获取本地结构**: 从 `ieee80211_hw` 获取 `ieee80211_local` 和 `ieee80211_ble_local`
 * 2. **检查省电模式**: 如果处于省电模式（`pm_tx`），直接释放 SKB 并返回
 * 3. **检查 BLE 状态**: 如果 BLE 已启动（`ble_started == true`）：
 *    - 将 SKB 加入到接收队列（`ble_recv_queue`）
 *    - 唤醒接收线程（`ieee80211_ble_thread_wakeup()`）
 * 4. **BLE 未启动**: 如果 BLE 未启动，直接释放 SKB
 * 
 * **接收队列**:
 * - `ble_local->ble_recv_queue`: BLE 接收队列，用于缓存接收到的数据包
 * - 接收线程会从队列中取出数据包并分发给字符设备文件
 * 
 * **线程唤醒**:
 * - 调用 `ieee80211_ble_thread_wakeup()` 唤醒接收线程
 * - 接收线程会处理队列中的所有数据包
 * 
 * @param hw 指向ieee80211_hw结构体的指针，表示硬件设备
 * @param skb 指向sk_buff结构体的指针，包含接收到的BLE数据包
 * 
 * @note 该函数在中断上下文或软中断上下文中调用
 * @note 如果 BLE 未启动，数据包会被丢弃
 * @note 如果处于省电模式，数据包会被丢弃
 * @note SKB 会被加入到接收队列，由接收线程处理
 * 
 * @see ieee80211_ble_recv_thread() - BLE 接收线程处理函数
 * @see ieee80211_ble_thread_wakeup() - BLE 线程唤醒函数
 * @see atbm_ioctl_ble_adv_rpt_async() - BLE 广告报告异步通知函数
 * @see atbm_ioctl_ble_conn_rpt_async() - BLE 连接报告异步通知函数
 */
void  ieee80211_ble_recv(struct ieee80211_hw *hw,struct sk_buff *skb)
{
	struct ieee80211_local *local = hw_to_local(hw);
	struct ieee80211_ble_local *ble_local = &local->ble_local;

	spin_lock_bh(&ble_local->ble_spin_lock);

	
#ifdef ATBM_SUPPORT_WOW
	if(pm_tx){
	//	pm_tx = 0;
		atbm_dev_kfree_skb(skb);
		spin_unlock_bh(&ble_local->ble_spin_lock);
		atbm_printk_err("%s return due to pm_tx\n", __func__);
		return ;
	}
#endif

	if(ble_local->ble_started == true){
		atbm_skb_queue_tail(&ble_local->ble_recv_queue,skb);
		ieee80211_ble_thread_wakeup(&ble_local->recv_thread);
	}else {
		atbm_dev_kfree_skb(skb);
	}
	
	spin_unlock_bh(&ble_local->ble_spin_lock);
}
/**
 * @brief BLE 接收线程处理函数
 * 
 * @details 该函数是 BLE 接收线程的主处理函数，从接收队列中取出数据包并分发给
 *          注册的回调函数（通常是 `ieee80211_ble_cdev_rx()`）。
 * 
 * **处理流程**:
 * 1. **获取回调函数**: 通过 RCU 读取 `ble_recv_callback` 回调函数指针
 * 2. **处理队列数据包**: 循环从接收队列中取出数据包
 * 3. **调用回调函数**: 调用注册的回调函数处理数据包
 * 4. **释放失败的数据包**: 如果回调函数返回非0，释放 SKB
 * 
 * **回调函数**:
 * - `ble_recv_callback`: 注册的接收回调函数（通常是 `ieee80211_ble_cdev_rx()`）
 * - 回调函数负责将数据包分发给所有打开的字符设备文件
 * 
 * **线程同步**:
 * - 使用 `ble_mutex_lock` 保护回调函数的访问
 * - 使用 RCU 机制读取回调函数指针，避免加锁
 * 
 * @param thread 指向ieee80211_ble_thread结构体的指针，表示BLE接收线程
 * 
 * @return int 始终返回0
 * 
 * @note 该函数在 BLE 接收线程中运行
 * @note 函数会处理队列中的所有数据包，直到队列为空
 * @note 如果回调函数返回非0，会释放 SKB
 * 
 * @see ieee80211_ble_cdev_rx() - BLE 字符设备接收处理函数（回调函数）
 * @see ieee80211_ble_recv() - BLE 接收处理函数（将数据包加入队列）
 * @see ieee80211_ble_thread_wakeup() - BLE 线程唤醒函数
 */
static int ieee80211_ble_recv_thread(struct ieee80211_ble_thread *thread)
{
	struct sk_buff *skb;
	struct ieee80211_local *local = thread->local;
	struct ieee80211_ble_local *ble_local = &local->ble_local;
	int  (*ble_cb)(struct platform_device *pble_dev, struct sk_buff *skb);
	
	mutex_lock(&ble_local->ble_mutex_lock);

	ble_cb = rcu_dereference(ble_local->ble_recv_callback);
	
	while((skb  =  atbm_skb_dequeue(&ble_local->ble_recv_queue))){
		int ret = -1;
		atbm_printk_debug("%s:ble(%d)\n",__func__,skb->len);
		if(ble_cb) 
			ret = ble_cb(&local->ble_dev,skb);
		if(ret)
			atbm_dev_kfree_skb(skb);
	}
	
	mutex_unlock(&ble_local->ble_mutex_lock);

	return 0;
}
static int ieee80211_ble_recv_init(struct ieee80211_local *local)
{
	struct ieee80211_ble_local *ble_local = &local->ble_local;
	struct ieee80211_ble_thread *thread = &ble_local->recv_thread;
	
	atbm_skb_queue_head_init(&ble_local->ble_recv_queue);

	thread->flags = 0;
	thread->name  = ieee80211_alloc_name(&local->hw,"ble_recv");
	thread->period_handle = NULL;
	thread->thread_fn = ieee80211_ble_recv_thread;
	thread->local = local;
	thread->wakeup_period = MAX_SCHEDULE_TIMEOUT;

	if(ieee80211_ble_thread_init(thread)){
		atbm_printk_err("ble_recv thread err\n");
		return -1;
	}
	ieee80211_ble_thread_wakeup(thread);
	return 0;
}
static int ieee80211_ble_xmit_exit(struct ieee80211_local *local)
{
	struct ieee80211_ble_local *ble_local = &local->ble_local;
	struct ieee80211_ble_thread *thread = &ble_local->xmit_thread;
	
	ieee80211_ble_thread_deinit(thread);

	atbm_skb_queue_purge(&ble_local->ble_xmit_queue);
	return  0;
}

static int ieee80211_ble_recv_exit(struct ieee80211_local *local)
{
	struct ieee80211_ble_local *ble_local = &local->ble_local;
	struct ieee80211_ble_thread *thread = &ble_local->recv_thread;
	
	ieee80211_ble_thread_deinit(thread);

	atbm_skb_queue_purge(&ble_local->ble_recv_queue);
	return  0;
}



static int ieee80211_ble_commb_start(struct platform_device *pble_dev)
{
	struct ieee80211_local *local = ble_to_local(pble_dev);
	struct ieee80211_ble_local *ble_local = &local->ble_local;

	atbm_printk_init("ble start\n");
	if(ieee80211_ble_recv_init(local)){
		goto fail_recv;
	}

	if(ieee80211_ble_xmit_init(local)){
		goto fail_xmit;
	}
	/*
	*start sucess
	*/
	spin_lock_bh(&ble_local->ble_spin_lock);
	ble_local->ble_started = true;
	spin_unlock_bh(&ble_local->ble_spin_lock);
	return 0;
fail_xmit:
	ieee80211_ble_recv_exit(local);
fail_recv:
	atbm_printk_init("ble start err\n");
	return -1;

}

static int ieee80211_ble_commb_stop(struct platform_device *pble_dev)
{
	struct ieee80211_local *local = ble_to_local(pble_dev);
	struct ieee80211_ble_local *ble_local = &local->ble_local;

	spin_lock_bh(&ble_local->ble_spin_lock);
	ble_local->ble_started = false;
	spin_unlock_bh(&ble_local->ble_spin_lock);
	
	synchronize_rcu();
	
	ieee80211_ble_xmit_exit(local);
	ieee80211_ble_recv_exit(local);
	atbm_printk_init("ble stop\n");
	return 0;
}

static int ieee80211_ble_commb_xmit(struct platform_device *pble_dev,u8 *xmit,size_t xmit_len)
{
	struct ieee80211_local *local = ble_to_local(pble_dev);
	struct ieee80211_ble_buff *ble_buff;
	struct ieee80211_ble_local *ble_local = &local->ble_local;
	
	struct sk_buff *skb;
	ieee80211_ble_dump(__func__,xmit,xmit_len);
	ble_buff = container_of((void *)xmit, struct ieee80211_ble_buff, mem);

	skb = ble_buff->skb;

	BUG_ON((skb->data + IEEE80211_BLE_SKB_HEADNEED) != (u8*)ble_buff);
	
	atbm_skb_reserve(skb, IEEE80211_BLE_SKB_HEADNEED+sizeof(struct ieee80211_ble_buff));
	atbm_skb_put(skb,xmit_len);
	
	spin_lock_bh(&ble_local->ble_spin_lock);
	
	if(ble_local->ble_started == true){
		atbm_printk_debug("[%s]:len [%d]\n",__func__,skb->len);
		atbm_skb_queue_tail(&ble_local->ble_xmit_queue,skb);
		ieee80211_ble_thread_wakeup(&ble_local->xmit_thread);
	}else {
		atbm_dev_kfree_skb(skb);
	}
	
	spin_unlock_bh(&ble_local->ble_spin_lock);
	return 0;
}

static int ieee80211_ble_commb_subscribe(struct platform_device *pble_dev,
			int (*recv)(struct platform_device *pble_dev, struct sk_buff *skb))
{
	struct ieee80211_local *local = ble_to_local(pble_dev);
	struct ieee80211_ble_local *ble_local = &local->ble_local;

	atbm_printk_init("ble subscribe\n");
	mutex_lock(&ble_local->ble_mutex_lock);
	rcu_assign_pointer(ble_local->ble_recv_callback,recv);
	mutex_unlock(&ble_local->ble_mutex_lock);
	
	return 0;
}
static int ieee80211_ble_commb_unsubscribe(struct platform_device *pble_dev)
{
	struct ieee80211_local *local = ble_to_local(pble_dev);
	struct ieee80211_ble_local *ble_local = &local->ble_local;
	atbm_printk_init("ble unsubscribe\n");
	mutex_lock(&ble_local->ble_mutex_lock);
	rcu_assign_pointer(ble_local->ble_recv_callback,NULL);
	mutex_unlock(&ble_local->ble_mutex_lock);

	synchronize_rcu();
	return 0;
}
static char *ieee80211_ble_commb_ble_alloc_xmit(struct platform_device *pble_dev,size_t len)
{
	struct sk_buff *skb;
	struct  ieee80211_ble_buff *ble_buff;
	
	skb = atbm_dev_alloc_skb(len +  IEEE80211_BLE_SKB_HEADNEED + sizeof(struct  ieee80211_ble_buff));

	if(skb == NULL){
		return  NULL;
	}

	ble_buff = (struct  ieee80211_ble_buff *)(skb->data + IEEE80211_BLE_SKB_HEADNEED);
	ble_buff->skb = skb;

	return (char *)ble_buff->mem;
}
static void ieee80211_ble_device_release(struct device *dev)
{
	atbm_printk_exit("ble_device_release\n");
}
int ieee80211_ble_dev_int(struct ieee80211_local *local)
{
	struct ieee80211_ble_local *ble_local = &local->ble_local;
	
	struct platform_device *pble_dev = &local->ble_dev;

	pble_dev->name = "atbm_ble";
	pble_dev->id   = 0;
	pble_dev->dev.platform_data = local;
	pble_dev->dev.release = ieee80211_ble_device_release;
	
	ble_local->ble_recv_callback = 0;
	spin_lock_init(&ble_local->ble_spin_lock);
	mutex_init(&ble_local->ble_mutex_lock);
	return 0;
	
}

int ieee80211_ble_dev_register(struct ieee80211_local *local)
{	
	//struct atbm_common *hw_priv=local->hw.priv;
	//struct ieee80211_ble_local *ble_local = &local->ble_local;

	if(platform_device_register(&local->ble_dev)){
		goto fail_dev;
	}

	return 0;
fail_dev:
	return -1;
}
void ieee80211_ble_dev_deregister(struct ieee80211_local *local)
{
	struct ieee80211_ble_local *ble_local = &local->ble_local;
	
	//struct atbm_common *hw_priv=local->hw.priv;

	platform_device_unregister(&local->ble_dev);
	mutex_destroy(&ble_local->ble_mutex_lock);
	
}


