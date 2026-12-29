#include <linux/udp.h>
#include <net/ip.h>
#include <linux/module.h>
#include <linux/time.h>
#include <linux/ktime.h>

#include "linux/ieee80211.h"
#include "wifi_log_snmp.h"

/* NOTE: 关于日志老化需要应用层处理，内核由于namespace限制无法直接删除过期日志 */

extern int ieee80211_is_dhcp_frame(struct sk_buff *skb);

/* proc 文件指针.  */
struct proc_dir_entry *proc_chr_atbmwifi = NULL;
/* 全局debug开关. */
int g_chr_atbmwifi_debug_sw = 0;
/* 全局日志文件指针 */
struct file *g_chr_atbmwifi_log_file = NULL;
/* 当前日志文件指向的日期 */
int g_chr_atbmwifi_log_year = 0;
int g_chr_atbmwifi_log_month = 0;
int g_chr_atbmwifi_log_day = 0;
/* log缓存链表 */
wifi_log_cxt_t g_log_cxt;

static void write_work_handler(struct atbm_work_struct *work);
static void flush_wifi_log_buf();
static int chr_wifi_create_log_file(void);
static void chr_wifi_close_log_file(void);
static void chr_wifi_delete_log_file(int year, int month, int day);
static void wifi_log_get_current_date(int *year, int *month, int *day, int *timestamp);

static int s_debug_level_show(struct seq_file *m, void *v)
{
	seq_printf(m, "usage: enable|disable\n");
	seq_printf(m, "curr %u\n", g_chr_atbmwifi_debug_sw);
	return 0;
}

static int s_debug_level_open(struct inode *inode, struct file *file)
{
	return single_open(file, s_debug_level_show, NULL);
}

static ssize_t s_debug_level_write( struct file *filp, const char __user *buff,size_t len, loff_t *ppos)
{
	char kbuff[16] = {0};
	int klen;
	
	klen = len;
	if (klen > sizeof(kbuff) - 1) 
		klen = sizeof(kbuff) - 1;

	if (copy_from_user(kbuff, buff, klen) != 0) {
		atbm_printk_err("copy_from_user failed.\n");
		return -EFAULT;
	}

	if( strstr(kbuff,"disable")){
		g_chr_atbmwifi_debug_sw = 0;
		chr_wifi_close_log_file();
		flush_wifi_log_buf();
	} else if( strstr(kbuff,"enable")){
		g_chr_atbmwifi_debug_sw = 1;
		chr_wifi_create_log_file();
	}

	atbm_printk_err("debug %s %d.\n", kbuff, g_chr_atbmwifi_debug_sw);
	
	return klen;
}

static const struct file_operations s_debug_level_ops = {
	.owner		= THIS_MODULE,
	.open		= s_debug_level_open,
	.read		= seq_read,
	.llseek		= seq_lseek,
	.release	= single_release,
	.write		= s_debug_level_write,
};


/**
 * chr_wifi_proc_init - Create procfs entries for ATBM WiFi debug control
 *
 * This function creates a top-level proc directory "atbmwifi" and a child entry
 * "debug_level" used to control or inspect the driver's debug verbosity.
 *
 */
int chr_wifi_proc_init()
{
	struct proc_dir_entry *proc_sub = NULL;

	proc_chr_atbmwifi = proc_mkdir("atbmwifi", NULL);
	if (proc_chr_atbmwifi) {
		proc_sub = proc_create("debug_level", 0644, proc_chr_atbmwifi, &s_debug_level_ops);
		if (!proc_sub) {
			remove_proc_entry("atbmwifi", NULL);
			proc_chr_atbmwifi = NULL;
			atbm_printk_err("Failed to create debug_level proc entry.\n");
			return -ENOMEM;
		}
	}

	INIT_LIST_HEAD(&g_log_cxt.list);
	atomic_set(&g_log_cxt.node_cnt, 0);
	spin_lock_init(&g_log_cxt.lock);
	ATBM_INIT_WORK(&g_log_cxt.work, write_work_handler);

	return 0;
}

/**
 * chr_wifi_proc_deinit - Remove procfs entries created by chr_wifi_proc_init
 *
 * This function removes the "debug_level" entry from the "atbmwifi" proc
 * directory and then removes the "atbmwifi" directory itself. After removal,
 * the global proc_chr_atbmwifi is set to NULL.
 *
 */
void chr_wifi_proc_deinit()
{
	atbm_cancel_work_sync(&g_log_cxt.work);

	chr_wifi_close_log_file();

	flush_wifi_log_buf();
	
	if (proc_chr_atbmwifi) {
		remove_proc_entry("debug_level", proc_chr_atbmwifi);
		remove_proc_entry("atbmwifi", NULL);
		proc_chr_atbmwifi = NULL;
	}
}

static void flush_wifi_log_buf()
{
	wifi_log_list_node_t *node, *tmp; 
	if (list_empty(&g_log_cxt.list))
		return;

	spin_lock_bh(&g_log_cxt.lock);
	list_for_each_entry_safe(node, tmp, &g_log_cxt.list, list) {
		list_del_init(&node->list);
		atbm_kfree(node);
		node = NULL;
	}
	atomic_set(&g_log_cxt.node_cnt, 0);
	spin_unlock_bh(&g_log_cxt.lock);
}

// 驱动创建日志文件，使用全局文件指针g_chr_atbmwifi_log_file来保存句柄，该句柄在此函数中永久打开
static int chr_wifi_create_log_file(void)
{
	char log_path[256] = {0};
	int year, month, day, timestamp;

	if (g_chr_atbmwifi_log_file) {
		atbm_printk_debug("Log file already exists.\n");
		return 0;
	}

	// 获取当前日期，格式化日志路径
	wifi_log_get_current_date(&year, &month, &day, &timestamp);
	snprintf(log_path, sizeof(log_path), "%s/atbmwifi_%04d%02d%02d.log", LOG_DIR, year, month, day);

	g_chr_atbmwifi_log_file = filp_open(log_path, O_WRONLY | O_CREAT | O_APPEND, 0644);

	if (IS_ERR(g_chr_atbmwifi_log_file)) {
		atbm_printk_err("Failed to create log file.\n");
		return PTR_ERR(g_chr_atbmwifi_log_file);
	}

	// 保存当前日志的时间，用于后续老化
	g_chr_atbmwifi_log_year = year;
	g_chr_atbmwifi_log_month = month;
	g_chr_atbmwifi_log_day = day;

	return 0;
}

//驱动关闭日志文件句柄
static void chr_wifi_close_log_file(void)
{
	if (g_chr_atbmwifi_log_file) {
		filp_close(g_chr_atbmwifi_log_file, NULL);
		g_chr_atbmwifi_log_file = NULL;
	}
}

static void chr_wifi_delete_log_file(int year, int month, int day)
{
	//由应用层老化文件，kernel没有接口删除，涉及到namespace
	return ;
#if 0
	struct tm target_tm = {
		.tm_year = year - 1900,
		.tm_mon  = month - 1,
		.tm_mday = day,
		.tm_hour = 0,
		.tm_min  = 0,
		.tm_sec  = 0
	};
	time_t target_sec = mktime(target_tm.tm_year + 1900,
									target_tm.tm_mon + 1,
									target_tm.tm_mday, 0, 0, 0);
	time_t expire_sec = target_sec - LOG_EXPIRE_DAYS * 24 * 3600;

	struct tm expire_tm;
	time_to_tm(expire_sec, 0, &expire_tm);

	char log_path[256] = {0};
	snprintf(log_path, sizeof(log_path), "%s/atbmwifi_%04d%02d%02d.log",
			 LOG_DIR,
			 expire_tm.tm_year + 1900,
			 expire_tm.tm_mon + 1,
			 expire_tm.tm_mday);
#endif
	
}

static void write_work_handler(struct atbm_work_struct *work)
{
	loff_t pos = 0;
	mm_segment_t old_fs;
	wifi_log_list_node_t *node, *tmp; 
	static struct list_head local_list;
	INIT_LIST_HEAD(&local_list);

	if (!g_chr_atbmwifi_log_file)
		return;

	if (list_empty(&g_log_cxt.list)) {
		return;
	}

	/*
	 * 1) 在锁内仅做链表摘取，避免锁内执行可能睡眠的文件写操作；
	 * 2) 在锁外逐条写文件并释放节点；
	 * 3) 保证 node_cnt 与链表状态一致。
	 */
	spin_lock_bh(&g_log_cxt.lock);
	list_splice_init(&g_log_cxt.list, &local_list);
	atomic_set(&g_log_cxt.node_cnt, 0);
	spin_unlock_bh(&g_log_cxt.lock);

	old_fs = get_fs();
	set_fs(KERNEL_DS);
	list_for_each_entry_safe(node, tmp, &local_list, list) {
		list_del_init(&node->list);
		vfs_write(g_chr_atbmwifi_log_file, node->buf, node->size, &pos);
		atbm_kfree(node);
		node = NULL;
	}
	set_fs(old_fs);
}

void schedule_write(void *buf, size_t size)
{
	/*
	 * 1) 校验输入参数与链表长度上限；
	 * 2) 原子上下文分配节点并拷贝日志；
	 * 3) 加锁入队并唤醒工作队列。
	 */
	if (!buf || size == 0)
		return;
	
	//避免缓存的log无限增长
	if (atomic_read(&g_log_cxt.node_cnt) > MAX_LOG_LIST_NODE)
		return;

	wifi_log_list_node_t *wdata = atbm_kmalloc(sizeof(wifi_log_list_node_t) + size, GFP_ATOMIC);
	if (!wdata)
		return;

	wdata->buf = wdata + 1;
	memcpy(wdata->buf, buf, size);
	wdata->size = size;

	spin_lock_bh(&g_log_cxt.lock);
	list_add_tail(&wdata->list, &g_log_cxt.list);
	atomic_inc(&g_log_cxt.node_cnt);
	spin_unlock_bh(&g_log_cxt.lock);

	atbm_schedule_work(&g_log_cxt.work);  // 提交到工作队列
	return;
}

//将日志信息写入到日志文件中
void chr_wifi_write_log(const char *fmt, ...)
{
	if (!g_chr_atbmwifi_log_file)
		return;

	if (!g_chr_atbmwifi_debug_sw)
		return;

	va_list args;
	char log_buf[256];
	char timestamp_buf[288];

	int year, month, day, timestamp;
	wifi_log_get_current_date(&year, &month, &day, &timestamp);
	// 如果日期发生变化，重新创建日志文件
	if (year != g_chr_atbmwifi_log_year || month != g_chr_atbmwifi_log_month || day != g_chr_atbmwifi_log_day) {
		chr_wifi_close_log_file();
		chr_wifi_create_log_file();

		//删除旧的日志文件
		chr_wifi_delete_log_file(year, month, day);
	}

	va_start(args, fmt);
	vsnprintf(log_buf, sizeof(log_buf), fmt, args);
	va_end(args);
	//将timestamp添加到日志内容的开头
	snprintf(timestamp_buf, sizeof(timestamp_buf), "[%d] %s", timestamp, log_buf);

	schedule_write(timestamp_buf, strlen(timestamp_buf));

}

//记录管理帧关键日志信息
void atbm_wifi_log_mgmt_record(u8 vif_type, const u8 *mac, u8 fc, u8 action,
			u16 status, u16 reason)
{
	if (!g_chr_atbmwifi_log_file)
		return;

	if (!g_chr_atbmwifi_debug_sw)
		return;

	const char *action_str = "NULL_ACTION";
	const char *fromto_str = "";
	const char *frame_str = "UNKNOWN";
		
	switch(action) {
		case FRAME_ACTION_SEND:
			action_str = "SEND";
			fromto_str = "to";
			break;
		case FRAME_ACTION_RECV:
			action_str = "RECV";
			fromto_str = "from";
			break;
		default:
			break;
	}

	if (fc == IEEE80211_STYPE_AUTH) {
		frame_str = "AUTH";
	} else if (fc == IEEE80211_STYPE_DEAUTH) {
		frame_str = "DEAUTH";
	} else if (fc == IEEE80211_STYPE_ASSOC_REQ) {
		frame_str = "ASSOC_REQ";
	} else if (fc == IEEE80211_STYPE_ASSOC_RESP) {
		frame_str = "ASSOC_RESP";
	} else if (fc == IEEE80211_STYPE_REASSOC_REQ) {
		frame_str = "REASSOC_REQ";
	} else if (fc == IEEE80211_STYPE_REASSOC_RESP) {
		frame_str = "REASSOC_RESP";
	} else if (fc == IEEE80211_STYPE_DISASSOC) {
		frame_str = "DISASSOC";
	} else {
		return ;
	}

	if (fc == IEEE80211_STYPE_DEAUTH ||
		fc == IEEE80211_STYPE_DISASSOC) {
		/* deauth 和 disassoc 需要打印reason */
		chr_wifi_write_log(
			"[%s] %s %s ["ATBM_MACSTR"], reason=%u\n",
			action_str, frame_str, fromto_str, 
			ATBM_MAC2STR(mac), reason);
	} else if (fc == IEEE80211_STYPE_AUTH &&
		((vif_type== NL80211_IFTYPE_STATION && action == FRAME_ACTION_RECV) ||
		 (vif_type == NL80211_IFTYPE_AP && action == FRAME_ACTION_SEND))) {
		/* sta收到的auth 和 ap发出的auth 需要打印status */
		chr_wifi_write_log(
			"[%s] %s %s ["ATBM_MACSTR"], status=%u\n",
			action_str, frame_str, fromto_str, 
			ATBM_MAC2STR(mac), status);
	} else if (fc == IEEE80211_STYPE_ASSOC_RESP ||
			   fc == IEEE80211_STYPE_REASSOC_RESP) {
		/* 收到的assoc resp需要打印status */
		chr_wifi_write_log(
			"[%s] %s %s ["ATBM_MACSTR"], status=%u\n",
			action_str, frame_str, fromto_str, 
			ATBM_MAC2STR(mac), status);
	} else {
		chr_wifi_write_log(
			"[%s] %s %s ["ATBM_MACSTR"]\n",
			action_str, frame_str, fromto_str, 
			ATBM_MAC2STR(mac));
	}
}



static inline const char *eap_get_type(int type)
{
	if (type > EAPOL_ENCAP_ASF_ALERT) return "Unknown";
		return eap_types[type];
}

static int ieee80211_is_eapol_frame(struct sk_buff *skb)
{
	struct ethhdr *eth = NULL;
	struct ieee802_1x_hdr *hdr = NULL;

	eth = (struct ethhdr *) skb->data;
	if (NULL == eth) {
		return 0;
	}

	if (eth->h_proto != __be16_to_cpu(ETH_P_PAE)) {
		return 0;
	}

	return 1;
}

static void ieee80211_debug_eap(struct sk_buff *skb, u8 action)
{
	struct ethhdr   *eth;
	struct ieee802_1x_hdr *hdr;

	eth = (struct ethhdr *) skb->data;
	hdr = (struct ieee802_1x_hdr *)((char *)eth+ sizeof(struct ethhdr));

	if (action == FRAME_ACTION_SEND) {
		chr_wifi_write_log(
			"[SEND] %s to ["ATBM_MACSTR"] eap version=%u len:%u\n", 
			eap_get_type(hdr->type), ATBM_MAC2STR(eth->h_dest),
			hdr->version, ntohs(hdr->length));
	} else if (action == FRAME_ACTION_RECV) {
		chr_wifi_write_log(
			"[RECV] %s from ["ATBM_MACSTR"] eap version=%u len:%u\n",
			eap_get_type(hdr->type), ATBM_MAC2STR(eth->h_source),
			hdr->version, ntohs(hdr->length));
	}
}

void ieee80211_debug_dhcp(struct sk_buff *skb, u8 action)
{
	struct ethhdr *eth = NULL;
	struct iphdr *iph = NULL;
	struct udphdr *udph = NULL;
	int iphlen = 0;
	int offset;
	struct dhcphdr *dhcp = NULL;

	u8 *opttype = NULL;
	u8 *optlen = NULL;
	u8 *optval = NULL;  
	u8 *log_mac = NULL;
	u8 nameidx = 0;

	// 上下文中已经检查了skb是否为空，这里不再重复检查
	eth = (struct ethhdr *) skb->data;
	iph = (struct iphdr *)(skb->data + sizeof(struct ethhdr));	 
	iphlen = iph->ihl*4;  
	udph = (struct udphdr *)(skb->data + sizeof(struct ethhdr) + iphlen);		
	dhcp = (struct dhcphdr *)(udph + 1);
	
	opttype = (u8 *)(dhcp + 1); /* dhcp报文类型一般都是在第一个选项，简化处理 */
	if (0x35 == *opttype)
	{
		optlen = opttype + 1;
		if (1 == *optlen)
		{
			optval = opttype + 2;
			nameidx = *optval;
		}
	}

	if (action == FRAME_ACTION_SEND) {
		chr_wifi_write_log("[SEND] %s to ["ATBM_MACSTR"], "
			"xid=0x%x, ciaddr=["ATBM_IPSTR"], yiaddr=["ATBM_IPSTR"], siaddr=["ATBM_IPSTR"], giaddr=["ATBM_IPSTR"].\n",
			dhcp_types[nameidx], ATBM_MAC2STR(eth->h_dest),
			dhcp->xid, ATBM_IP2STR(dhcp->ciaddr), ATBM_IP2STR(dhcp->yiaddr), ATBM_IP2STR(dhcp->siaddr), ATBM_IP2STR(dhcp->giaddr));
	} else if (action == FRAME_ACTION_RECV) {
		chr_wifi_write_log("[RECV] %s from ["ATBM_MACSTR"], "
			"xid=0x%x, ciaddr=["ATBM_IPSTR"], yiaddr=["ATBM_IPSTR"], siaddr=["ATBM_IPSTR"], giaddr=["ATBM_IPSTR"].\n",
			dhcp_types[nameidx], ATBM_MAC2STR(eth->h_source),
			dhcp->xid, ATBM_IP2STR(dhcp->ciaddr), ATBM_IP2STR(dhcp->yiaddr), ATBM_IP2STR(dhcp->siaddr), ATBM_IP2STR(dhcp->giaddr));
	}
}

//记录tx方向的数据帧关键日志信息
void atbm_wifi_log_data_tx_record(struct sk_buff *skb)
{
	if (!g_chr_atbmwifi_log_file)
		return;

	if (!g_chr_atbmwifi_debug_sw)
		return;

	if(ieee80211_is_eapol_frame(skb)) {
		ieee80211_debug_eap(skb, FRAME_ACTION_SEND);
	} else if (ieee80211_is_dhcp_frame(skb)) {
		ieee80211_debug_dhcp(skb, FRAME_ACTION_SEND);
	}
}

//记录rx方向的数据帧关键日志信息
void atbm_wifi_log_data_rx_record(struct sk_buff *skb)
{
	if (!g_chr_atbmwifi_log_file)
		return;

	if (!g_chr_atbmwifi_debug_sw)
		return;

	if(ieee80211_is_eapol_frame(skb)) {
		ieee80211_debug_eap(skb, FRAME_ACTION_RECV);
	} else if (ieee80211_is_dhcp_frame(skb)) {
		ieee80211_debug_dhcp(skb, FRAME_ACTION_RECV);
	}
}

//记录关键事件的日志信息
void atbm_wifi_log_event_record(enum e_log_event type, const char *fmt, ...)
{
	if (!g_chr_atbmwifi_log_file)
		return;

	if (!g_chr_atbmwifi_debug_sw)
		return;

	if (type >= ATBM_LOG_EVENT_MAX) {
		return;
	}
	char log_buf[256];
	va_list args;

	va_start(args, fmt);
	vsnprintf(log_buf, sizeof(log_buf), fmt, args);
	va_end(args);

	chr_wifi_write_log("EVENT[%d] %s\n", type, log_buf);
}

static void wifi_log_get_current_date(int *year, int *month, int *day, int *timestamp)
{
	struct timespec ts;
	struct tm tm;

	ktime_get_real_ts(&ts);
	time_to_tm(ts.tv_sec, 0, &tm);
	*year = tm.tm_year + 1900;
	*month = tm.tm_mon + 1;
	*day = tm.tm_mday;
	*timestamp = (int)ts.tv_sec;
}