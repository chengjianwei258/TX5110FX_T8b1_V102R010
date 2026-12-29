/*
 * GET_WIFI_STATS — Oceanus / Oceanus Lite (1x1, wsm_phy_for_drv_oceanus)
 */
#include <linux/jiffies.h>
#include <linux/netdevice.h>
#include <linux/nl80211.h>
#include <linux/version.h>
#include <stdarg.h>
#include <net/cfg80211.h>
#include <net/atbm_mac80211.h>

#include "apollo.h"
#include "apollo_plat.h"
#include "wsm.h"
#include "internal_cmd.h"
#include "atbm_vendor_stats.h"
#include "mac80211/ieee80211_i.h"
#include "mac80211/ieee80211_atbm_skb.h"
#include "mac80211/sta_info.h"
#include "mac80211/rc80211_hmac.h"

#define ATBM_COMPILE_TIME_ASSERT(cond, name) \
	typedef char name[(cond) ? 1 : -1] __attribute__((unused))

ATBM_COMPILE_TIME_ASSERT(WSM_PHY_FOR_DRV_OCEANUS_SIZE == 12,
			 atbm_phy_for_drv_oceanus_size_12);
ATBM_COMPILE_TIME_ASSERT(WSM_PHY_RATE_MIB_TAIL_SIZE == 4,
			 atbm_phy_rate_mib_tail_size_4);
ATBM_COMPILE_TIME_ASSERT(WSM_PHY_RATE_MIB_OCEANUS_SIZE == 28,
			 atbm_phy_rate_mib_oceanus_size_28);
ATBM_COMPILE_TIME_ASSERT(ATBM_VENDOR_WIFI_STATS_OCEANUS_SIZE == 16,
			 atbm_vendor_wifi_stats_oceanus_size_16);

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 4, 0)
#ifndef VENDOR_CMD_RAW_DATA
#define VENDOR_CMD_RAW_DATA ((const struct nla_policy *)(long)(-ENODATA))
#endif
#define ATBM_VENDOR_CMD_POLICY_INIT \
	.policy = VENDOR_CMD_RAW_DATA, \
	.maxattr = 0,
#else
#define ATBM_VENDOR_CMD_POLICY_INIT
#endif

static int atbm_vendor_stats_log_append(char *buf, int size, int len,
					const char *fmt, ...)
{
	va_list args;
	int n;

	if (len >= size - 1)
		return len;

	va_start(args, fmt);
	n = vscnprintf(buf + len, size - len, fmt, args);
	va_end(args);

	return len + n;
}

/*
 * 函数主要功能：将固件/hmac 的 rate_index 转为实际速率（0.1 Mbps）
 * 实现流程：
 * 1. rate_idx 为 0xFF 则返回无效哨兵
 * 2. 调用 atbm_get_rate_from_rateid 得到内部单位后 /50000
 * 3. 结果为 0 或超出 u16 有效范围则返回无效哨兵
 * 参数：
 *   rate_idx - WSM/hmac 速率索引
 *   dcm      - HE DCM 标志（0/1）
 *   bw40     - 是否按 40M 加倍（0/1）
 * 返回值：0.1 Mbps 单位的速率，无效为 ATBM_VENDOR_MIB_INVALID_U16
 */
static u16 oceanus_rate_index_to_Mbps(u8 rate_idx, u8 dcm, u8 bw40)
{
	unsigned int rate;

	if (rate_idx == ATBM_VENDOR_MIB_INVALID_U8)
		return ATBM_VENDOR_MIB_INVALID_U16;

	rate = atbm_get_rate_from_rateid(rate_idx, dcm, bw40) / 50000;
	if (rate == 0 || rate >= ATBM_VENDOR_MIB_INVALID_U16)
		return ATBM_VENDOR_MIB_INVALID_U16;

	return (u16)rate;
}

/*
 * 函数主要功能：根据已填充的 bandwidth 判断是否按 40M 换算速率
 * 实现流程：bandwidth>=2（40/80/160）视为 40M 符号加倍
 * 参数：
 *   bandwidth - nl80211 风格带宽编码
 * 返回值：1 表示 40M 加倍，0 表示 20M
 */
static u8 oceanus_bw_to_40m_flag(u8 bandwidth)
{
	if (bandwidth == ATBM_VENDOR_MIB_INVALID_U8)
		return 0;
	return bandwidth >= 2 ? 1 : 0;
}

/*
 * 函数主要功能：判断 Oceanus 系列是否需由驱动侧计算 tx_rate/tx_tp
 * 实现流程：
 * 1. 根据 chip_version 区分 Oceanus 与 Oceanus Lite
 * 2. Oceanus（含 ONLY_MIFI/NO_WIFI6）返回 true；Lite 返回 false（走 WSM）
 * 参数：
 *   hw_priv - 驱动公共私有数据
 * 返回值：true 表示用 hmac 计算；false 表示用 MIB
 */
static bool oceanus_tx_stats_from_hmac(const struct atbm_common *hw_priv)
{
	if (!hw_priv)
		return false;

	switch (hw_priv->chip_version) {
	case OCEANUS:
	case OCEANUS_ONLY_MIFI:
	case OCEANUS_NO_WIFI6:
		return true;
	default:
		return false;
	}
}

/*
 * 函数主要功能：从 hmac 速率控制私有数据覆盖 Oceanus 的 tx_rate/tx_tp
 * 实现流程：
 * 1. 在 sta_mtx 下按接口类型选取关联 STA（STA/P2P client 用 bssid；
 *    AP/GO 选 average_throughput 最大的关联 STA）
 * 2. max_tp_rate_idx 经 atbm_get_rate_from_rateid 转为 0.1 Mbps 写入 tx_rate
 * 3. average_throughput（钳位到 u16）写入 tx_tp
 * 参数：
 *   sdata - 子接口
 *   stats - 输出统计
 * 返回值：无
 */
static void oceanus_fill_tx_from_hmac(struct ieee80211_sub_if_data *sdata,
				      struct atbm_vendor_wifi_stats *stats)
{
	struct sta_info *sta, *best = NULL;
	RATE_CONTROL_RATE *rate_info;
	u32 best_tp = 0;
	u32 avg_tp;
	u8 dcm = 0;
	u8 bw40 = 0;
	u16 tx_rate;

	if (!sdata || !stats)
		return;

	mutex_lock(&sdata->local->sta_mtx);

	switch (sdata->vif.type) {
	case NL80211_IFTYPE_STATION:
	case NL80211_IFTYPE_P2P_CLIENT:
		if (sdata->u.mgd.associated)
			best = sta_info_get(sdata, sdata->u.mgd.bssid);
		break;
	case NL80211_IFTYPE_AP:
	case NL80211_IFTYPE_P2P_GO:
		list_for_each_entry(sta, &sdata->local->sta_list, list) {
			if (sta->dummy || sta->sdata != sdata)
				continue;
			rate_info = (RATE_CONTROL_RATE *)sta->rate_ctrl_priv;
			if (!rate_info || rate_info->max_tp_rate_idx == 0xff)
				continue;
			if (!best || rate_info->average_throughput >= best_tp) {
				best = sta;
				best_tp = rate_info->average_throughput;
			}
		}
		break;
	default:
		break;
	}

	if (!best || !best->rate_ctrl_priv)
		goto unlock;

	rate_info = (RATE_CONTROL_RATE *)best->rate_ctrl_priv;
	if (rate_info->tx_rc_flags & ATBM_IEEE80211_TX_RC_HE_DCM)
		dcm = 1;
	if (rate_info->bw_20M_cnt <= 0)
		bw40 = 1;

	if (rate_info->max_tp_rate_idx != 0xff) {
		tx_rate = oceanus_rate_index_to_Mbps(rate_info->max_tp_rate_idx,
						       dcm, bw40);
		if (tx_rate != ATBM_VENDOR_MIB_INVALID_U16)
			stats->tx_rate = tx_rate;
	}

	avg_tp = rate_info->average_throughput >> 11;//单位换算
	if (avg_tp != 0) {
		if (avg_tp > ATBM_VENDOR_MIB_INVALID_U16)
			avg_tp = ATBM_VENDOR_MIB_INVALID_U16 - 1;
		stats->tx_tp = (u16)avg_tp;
	}

unlock:
	mutex_unlock(&sdata->local->sta_mtx);
}

/*
 * 函数主要功能：从 Oceanus PHY_RATE MIB 解析链路质量与吞吐/速率字段到 stats
 * 实现流程：
 * 1. 校验入参，按 if_id 选取对应 PHY_FOR_DRV 条目（越界则回退 if0）
 * 2. 按无效哨兵过滤后填充 rssi/snr/noise 与吞吐、速率、ppm、init_gain
 * 3. 无返回值，无效字段保持 init_invalid 时的哨兵值
 * 参数：
 *   stats - 输出统计结构，不可为 NULL
 *   mib   - 固件 MIB 原始数据，不可为 NULL
 *   if_id - 接口索引，[0, WSM_PHY_FOR_DRV_NUM_IFACE)
 * 返回值：无
 */
static void oceanus_parse_phy_rate_mib(struct atbm_vendor_wifi_stats *stats,
				       const struct wsm_phy_rate_mib_oceanus *mib,
				       int if_id)
{
	const struct wsm_phy_for_drv_oceanus *phy;
	u16 rx_tp_mean;
	u16 tx_tp;
	u8 bw40;
	u16 rate;

	if (!stats || !mib)
		return;

	if (if_id < 0 || if_id >= WSM_PHY_FOR_DRV_NUM_IFACE)
		if_id = 0;

	phy = &mib->phy[if_id];
	if (atbm_vendor_mib_s8_valid(phy->c.data_rssi))
		stats->rRssi = phy->c.data_rssi;
	if (atbm_vendor_mib_s8_valid(phy->c.rx_snr_mean))
		stats->iSnr = phy->c.rx_snr_mean;

	rx_tp_mean = le16_to_cpu(phy->c.rx_tp_mean);
	if (rx_tp_mean != ATBM_VENDOR_MIB_INVALID_U16)
		stats->rx_tp_mean = rx_tp_mean;

	tx_tp = le16_to_cpu(phy->c.tx_tp);
	if (tx_tp != ATBM_VENDOR_MIB_INVALID_U16)
		stats->tx_tp = tx_tp;

	/* rate_index -> 实际速率（0.1 Mbps）；rx 与 ioctl get_rx_rate 一致不带 DCM/40M */
	bw40 = oceanus_bw_to_40m_flag(stats->bandwidth);
	if (phy->c.tx_rate != ATBM_VENDOR_MIB_INVALID_U8) {
		rate = oceanus_rate_index_to_Mbps(phy->c.tx_rate, 0, bw40);
		if (rate != ATBM_VENDOR_MIB_INVALID_U16)
			stats->tx_rate = rate;
	}
	if (phy->c.rx_rate != ATBM_VENDOR_MIB_INVALID_U8) {
		rate = oceanus_rate_index_to_Mbps(phy->c.rx_rate, 0, 0);
		if (rate != ATBM_VENDOR_MIB_INVALID_U16)
			stats->rx_rate = rate;
	}
	if (atbm_vendor_mib_s8_valid(phy->c.ppm))
		stats->ppm = phy->c.ppm;

	if (atbm_vendor_mib_s8_valid(mib->tail.noise_level_dBm))
		stats->iNoise0 = mib->tail.noise_level_dBm;
	if (mib->tail.init_gain != ATBM_VENDOR_MIB_INVALID_U8)
		stats->init_gain = mib->tail.init_gain;
}

/*
 * 函数主要功能：读取 MIB 并填充 Oceanus/Lite 的 wifi stats
 * 实现流程：
 * 1. 初始化无效哨兵并填充信道/带宽
 * 2. 读取 WSM_MIB_ID_GET_PHY_RATE 并解析（含固件上报的 tx_*，Oceanus 侧可能不准）
 * 3. Oceanus（非 Lite）用 hmac_tx_statu 同源数据覆盖 tx_rate/tx_tp
 * 参数：
 *   hw_priv - 驱动公共私有数据
 *   sdata   - 子接口
 *   stats   - 输出统计
 * 返回值：0 成功，负 errno 失败
 */
static int oceanus_fill_wifi_stats(struct atbm_common *hw_priv,
				   struct ieee80211_sub_if_data *sdata,
				   struct atbm_vendor_wifi_stats *stats)
{
	struct wsm_phy_rate_mib_oceanus mib;
	struct atbm_vif *priv;
	int if_id;
	int ret;

	if (!hw_priv || !sdata || !stats)
		return -EINVAL;

	atbm_vendor_stats_init_invalid(stats);
	atbm_vendor_fill_channel_bw(sdata, stats);

	priv = (struct atbm_vif *)sdata->vif.drv_priv;
	if_id = priv ? priv->if_id : 0;

	memset(&mib, 0, sizeof(mib));
	ret = atbm_vendor_read_phy_rate_mib(hw_priv, &mib,
					    WSM_PHY_RATE_MIB_OCEANUS_SIZE);
	if (ret)
		return ret;

	oceanus_parse_phy_rate_mib(stats, &mib, if_id);
	if (oceanus_tx_stats_from_hmac(hw_priv))
		oceanus_fill_tx_from_hmac(sdata, stats);
	return 0;
}

/*
 * 函数主要功能：将内部 stats 打包为 Oceanus vendor reply 线格式
 * 实现流程：
 * 1. 校验 dst/stats 与缓冲区长度
 * 2. 逐字段拷贝到 atbm_vendor_wifi_stats_oceanus
 * 3. memcpy 到 dst 并返回线格式长度
 * 参数：
 *   dst     - 输出缓冲区
 *   dst_len - 缓冲区长度
 *   stats   - 已填充的内部统计
 * 返回值：成功返回写入字节数，失败返回负 errno
 */
static int oceanus_reply_write(void *dst, size_t dst_len,
			       const struct atbm_vendor_wifi_stats *stats)
{
	struct atbm_vendor_wifi_stats_oceanus out;

	if (!dst || !stats)
		return -EINVAL;
	if (dst_len < sizeof(out))
		return -ENOSPC;

	out.cur_channel = stats->cur_channel;
	out.bandwidth = stats->bandwidth;
	out.rRssi = stats->rRssi;
	out.iNoise0 = stats->iNoise0;
	out.iSnr = stats->iSnr;
	out.rx_tp_mean = stats->rx_tp_mean;
	out.tx_tp = stats->tx_tp;
	out.tx_rate = stats->tx_rate;
	out.rx_rate = stats->rx_rate;
	out.ppm = stats->ppm;
	out.init_gain = stats->init_gain;
	memcpy(dst, &out, sizeof(out));
	return (int)sizeof(out);
}

/*
 * 函数主要功能：将 Oceanus wifi stats 格式化为 sysfs 可读文本
 * 实现流程：
 * 1. 打印 ifname/mib_ret/chip 公共头
 * 2. mib 成功时按无效哨兵过滤，追加有效字段
 * 3. 末尾补换行并以 '\0' 结尾
 * 参数：
 *   buf     - 输出缓冲区
 *   size    - 缓冲区大小
 *   ifname  - 接口名，可为 NULL
 *   stats   - 统计数据，mib 失败时可为 NULL
 *   mib_ret - MIB 读取返回值，<0 表示失败
 * 返回值：写入长度（含换行），失败返回负 errno
 */
static ssize_t oceanus_format_sysfs(char *buf, size_t size, const char *ifname,
				    const struct atbm_vendor_wifi_stats *stats,
				    int mib_ret)
{
	int len;

	if (!buf || !size)
		return -EINVAL;

	len = scnprintf(buf, size, "ifname=%s mib_ret=%d chip=oceanus/oceanus lite",
			ifname ? ifname : "?", mib_ret);
	if (len < 0 || len >= (int)size - 1 || mib_ret < 0 || !stats)
		goto done;

	if (stats->cur_channel != ATBM_VENDOR_MIB_INVALID_U16)
		len += scnprintf(buf + len, size - len, " cur_channel=%u",
				 stats->cur_channel);
	if (stats->bandwidth != ATBM_VENDOR_MIB_INVALID_U8)
		len += scnprintf(buf + len, size - len, " bandwidth=%u",
				 stats->bandwidth);
	if ((u8)stats->rRssi != ATBM_VENDOR_MIB_INVALID_U8)
		len += scnprintf(buf + len, size - len, " rRssi=%d", stats->rRssi);
	if ((u8)stats->iNoise0 != ATBM_VENDOR_MIB_INVALID_U8)
		len += scnprintf(buf + len, size - len, " iNoise0=%d",
				 stats->iNoise0);
	if ((u8)stats->iSnr != ATBM_VENDOR_MIB_INVALID_U8)
		len += scnprintf(buf + len, size - len, " iSnr=%d", stats->iSnr);
#if 0
	if (stats->rx_tp_mean != ATBM_VENDOR_MIB_INVALID_U16)
		len += scnprintf(buf + len, size - len, " rx_tp_mean=%u",
				 stats->rx_tp_mean);

	if (stats->tx_tp != ATBM_VENDOR_MIB_INVALID_U16)
		len += scnprintf(buf + len, size - len, " tx_tp=%u",
				 stats->tx_tp);
#endif
	if (stats->tx_rate != ATBM_VENDOR_MIB_INVALID_U16)
		len += scnprintf(buf + len, size - len, " tx_rate=%u",
				 stats->tx_rate);
	if (stats->rx_rate != ATBM_VENDOR_MIB_INVALID_U16)
		len += scnprintf(buf + len, size - len, " rx_rate=%u",
				 stats->rx_rate);
	if ((u8)stats->ppm != ATBM_VENDOR_MIB_INVALID_U8)
		len += scnprintf(buf + len, size - len, " ppm=%d", stats->ppm);
	if (stats->init_gain != ATBM_VENDOR_MIB_INVALID_U8)
		len += scnprintf(buf + len, size - len, " init_gain=%u",
				 stats->init_gain);

done:
	if (len < 0)
		return len;
	if (len < (int)size - 1) {
		buf[len++] = '\n';
		buf[len] = '\0';
	}
	return len;
}

/*
 * 函数主要功能：GET_WIFI_STATS 成功后限频打印关键字段日志
 * 实现流程：
 * 1. 10 秒内重复调用则跳过，避免刷屏
 * 2. 组装公共前缀后按无效哨兵追加有效字段
 * 3. 通过 atbm_printk_always 输出
 * 参数：
 *   ifname - 接口名
 *   stats  - 已填充统计
 * 返回值：无
 */
static void oceanus_log_ok(const char *ifname,
			   const struct atbm_vendor_wifi_stats *stats)
{
	static unsigned long log_jiffies;
	char msg[384];
	int len;

	if (!ifname || !stats)
		return;

	if (time_before(jiffies, log_jiffies + HZ * 10)) {
		atbm_printk_err("less than 10 seconds, skip log\n");
		return;
	}
	log_jiffies = jiffies;

	len = scnprintf(msg, sizeof(msg),
			"vendor: GET_WIFI_STATS ok if=%s oceanus", ifname);

	if (stats->cur_channel != ATBM_VENDOR_MIB_INVALID_U16)
		len = atbm_vendor_stats_log_append(msg, sizeof(msg), len,
						   " ch=%u", stats->cur_channel);
	if (stats->bandwidth != ATBM_VENDOR_MIB_INVALID_U8)
		len = atbm_vendor_stats_log_append(msg, sizeof(msg), len,
						   " bw=%u", stats->bandwidth);
	if ((u8)stats->rRssi != ATBM_VENDOR_MIB_INVALID_U8)
		len = atbm_vendor_stats_log_append(msg, sizeof(msg), len,
						   " rssi=%d", stats->rRssi);
	if ((u8)stats->iNoise0 != ATBM_VENDOR_MIB_INVALID_U8)
		len = atbm_vendor_stats_log_append(msg, sizeof(msg), len,
						   " noise=%d", stats->iNoise0);
	if ((u8)stats->iSnr != ATBM_VENDOR_MIB_INVALID_U8)
		len = atbm_vendor_stats_log_append(msg, sizeof(msg), len,
						   " snr=%d", stats->iSnr);
#if 0
	if (stats->rx_tp_mean != ATBM_VENDOR_MIB_INVALID_U16)
		len = atbm_vendor_stats_log_append(msg, sizeof(msg), len,
						   " rx_tp_mean=%u",
						   stats->rx_tp_mean);
	if (stats->tx_tp != ATBM_VENDOR_MIB_INVALID_U16)
		len = atbm_vendor_stats_log_append(msg, sizeof(msg), len,
						   " tx_tp=%u", stats->tx_tp);
#endif
	if (stats->tx_rate != ATBM_VENDOR_MIB_INVALID_U16)
		len = atbm_vendor_stats_log_append(msg, sizeof(msg), len,
						   " tx_rate=%u", stats->tx_rate);
	if (stats->rx_rate != ATBM_VENDOR_MIB_INVALID_U16)
		len = atbm_vendor_stats_log_append(msg, sizeof(msg), len,
						   " rx_rate=%u", stats->rx_rate);
	if ((u8)stats->ppm != ATBM_VENDOR_MIB_INVALID_U8)
		len = atbm_vendor_stats_log_append(msg, sizeof(msg), len,
						   " ppm=%d", stats->ppm);
	if (stats->init_gain != ATBM_VENDOR_MIB_INVALID_U8)
		len = atbm_vendor_stats_log_append(msg, sizeof(msg), len,
						   " init_gain=%u",
						   stats->init_gain);

	atbm_printk_always("%s\n", msg);
}

static int oceanus_vendor_get_wifi_stats(struct wiphy *wiphy,
					 struct wireless_dev *wdev,
					 const void *data, int data_len)
{
	struct ieee80211_sub_if_data *sdata;
	struct ieee80211_local *local;
	struct atbm_common *hw_priv;
	struct atbm_vendor_wifi_stats stats;
	struct sk_buff *skb;
	u8 reply[ATBM_VENDOR_WIFI_STATS_OCEANUS_SIZE];
	int wire_len;
	int err;

	if (!wdev || !wdev->netdev)
		return -EINVAL;

	if (data_len != 0 && data_len != ETH_ALEN)
		return -EINVAL;

	sdata = IEEE80211_DEV_TO_SUB_IF(wdev->netdev);
	local = sdata->local;
	hw_priv = local->hw.priv;

	if (!hw_priv || !hw_priv->vendor_stats_ops) {
		atbm_printk_err("vendor: skip nl80211 register (no ops), only support oceanus and oceanus lite\n");
		return -ENODEV;
	}
		
	if (!hw_priv->vendor_stats_ops->fill_wifi_stats ||
	    !hw_priv->vendor_stats_ops->reply_write ||
	    !hw_priv->vendor_stats_ops->log_ok)
		return -EOPNOTSUPP;

	atbm_printk_always("vendor: GET_WIFI_STATS enter if=%s len=%d\n",
			   sdata->name, data_len);

	err = hw_priv->vendor_stats_ops->fill_wifi_stats(hw_priv, sdata, &stats);
	if (err) {
		atbm_printk_err("vendor: GET_PHY_RATE mib 0x109f if=%s failed (%d)\n",
				sdata->name, err);
		return err;
	}

	wire_len = hw_priv->vendor_stats_ops->reply_write(reply, sizeof(reply),
							  &stats);
	if (wire_len < 0) {
		atbm_printk_err("vendor: pack reply failed (%d)\n", wire_len);
		return wire_len;
	}

	skb = cfg80211_vendor_cmd_alloc_reply_skb(wiphy, wire_len);
	if (!skb)
		return -ENOMEM;

	atbm_skb_put_data(skb, reply, wire_len);

	err = cfg80211_vendor_cmd_reply(skb);
	if (err)
		return err;

	hw_priv->vendor_stats_ops->log_ok(sdata->name, &stats);
	return 0;
}

static const struct wiphy_vendor_command oceanus_vendor_cmds[] = {
	{
		.info = {
			.vendor_id = ATBM_NL80211_VENDOR_ID,
			.subcmd = ATBM_VENDOR_SUBCMD_GET_WIFI_STATS,
		},
		.flags = WIPHY_VENDOR_CMD_NEED_WDEV |
			 WIPHY_VENDOR_CMD_NEED_NETDEV |
			 WIPHY_VENDOR_CMD_NEED_RUNNING,
		.doit = oceanus_vendor_get_wifi_stats,
		ATBM_VENDOR_CMD_POLICY_INIT
	},
};

static void oceanus_register_nl80211(struct wiphy *wiphy)
{
	wiphy->vendor_commands = oceanus_vendor_cmds;
	wiphy->n_vendor_commands = ARRAY_SIZE(oceanus_vendor_cmds);

	atbm_printk_always("nl80211 vendor: id=0x%06x subcmds=%d stats v%u oceanus/oceanus lite reply=%uB\n",
			   ATBM_NL80211_VENDOR_ID,
			   wiphy->n_vendor_commands,
			   ATBM_VENDOR_STATS_VERSION,
			   (unsigned)ATBM_VENDOR_WIFI_STATS_OCEANUS_SIZE);
}

const struct atbm_vendor_wifi_stats_ops atbm_vendor_wifi_stats_oceanus_ops = {
	.chip_name = "oceanus/oceanus lite",
	.mib_buf_size = WSM_PHY_RATE_MIB_OCEANUS_SIZE,
	.reply_wire_size = ATBM_VENDOR_WIFI_STATS_OCEANUS_SIZE,
	.register_nl80211 = oceanus_register_nl80211,
	.fill_wifi_stats = oceanus_fill_wifi_stats,
	.reply_write = oceanus_reply_write,
	.format_sysfs = oceanus_format_sysfs,
	.log_ok = oceanus_log_ok,
};
