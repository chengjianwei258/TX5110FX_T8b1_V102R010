/*
 * GET_WIFI_STATS 共享辅助函数 + Oceanus 系列 ops 选择
 */
#include <net/atbm_mac80211.h>

#include "apollo.h"
#include "apollo_plat.h"
#include "wsm.h"
#include "atbm_vendor_stats.h"
#include "mac80211/ieee80211_i.h"
#include "mac80211/sta_info.h"

const struct atbm_vendor_wifi_stats_ops *
atbm_vendor_wifi_stats_ops_select(struct atbm_common *hw_priv)
{
	if (!hw_priv)
		return NULL;

	switch (hw_priv->chip_version) {
	case OCEANUS:
	case OCEANUS_ONLY_MIFI:
	case OCEANUS_NO_WIFI6:
	case OCEANUS_LITE:
	case OCEANUS_LITE_NO_WIFI6:
	case OCEANUS_LITE_ONLY_MIFI:
		return &atbm_vendor_wifi_stats_oceanus_ops;
	default:
		return NULL;
	}
}

void atbm_vendor_stats_init_invalid(struct atbm_vendor_wifi_stats *stats)
{
	if (!stats)
		return;

	memset(stats, 0, sizeof(*stats));
	stats->cur_channel = ATBM_VENDOR_MIB_INVALID_U16;
	stats->bandwidth = ATBM_VENDOR_MIB_INVALID_U8;
	stats->rRssi = (s8)ATBM_VENDOR_MIB_INVALID_U8;
	stats->iNoise0 = (s8)ATBM_VENDOR_MIB_INVALID_U8;
	stats->iNoise1 = (s8)ATBM_VENDOR_MIB_INVALID_U8;
	stats->iSnr = (s8)ATBM_VENDOR_MIB_INVALID_U8;
	stats->i4RSSI0 = (s8)ATBM_VENDOR_MIB_INVALID_U8;
	stats->i4RSSI1 = (s8)ATBM_VENDOR_MIB_INVALID_U8;
	stats->iSnrR0Phase2 = (s8)ATBM_VENDOR_MIB_INVALID_U8;
	stats->iSnrR1Phase2 = (s8)ATBM_VENDOR_MIB_INVALID_U8;
	stats->rx_tp_mean = ATBM_VENDOR_MIB_INVALID_U16;
	stats->tx_tp = ATBM_VENDOR_MIB_INVALID_U16;
	stats->tx_rate = ATBM_VENDOR_MIB_INVALID_U16;
	stats->rx_rate = ATBM_VENDOR_MIB_INVALID_U16;
	stats->ppm = (s8)ATBM_VENDOR_MIB_INVALID_U8;
	stats->init_gain = ATBM_VENDOR_MIB_INVALID_U8;
}

bool atbm_vendor_mib_s8_valid(s8 v)
{
	return (u8)v != ATBM_VENDOR_MIB_INVALID_U8;
}

static u8 atbm_vendor_channel_type_to_nl80211(enum nl80211_channel_type chtype)
{
	switch (chtype) {
	case NL80211_CHAN_NO_HT:
		return 0;
	case NL80211_CHAN_HT20:
		return 1;
	case NL80211_CHAN_HT40PLUS:
	case NL80211_CHAN_HT40MINUS:
		return 2;
	default:
		return ATBM_VENDOR_MIB_INVALID_U8;
	}
}

static u8 atbm_vendor_sta_rx_bw_to_nl80211(enum atbm_ieee80211_sta_rx_bandwidth bw)
{
	switch (bw) {
	case ATBM_IEEE80211_STA_RX_BW_20:
		return 1;
	case ATBM_IEEE80211_STA_RX_BW_40:
		return 2;
	case ATBM_IEEE80211_STA_RX_BW_80:
		return 3;
	case ATBM_IEEE80211_STA_RX_BW_160:
		return 5;
	default:
		return ATBM_VENDOR_MIB_INVALID_U8;
	}
}

static u8 atbm_vendor_pick_bandwidth(u8 bw_a, u8 bw_b)
{
	if (bw_a == ATBM_VENDOR_MIB_INVALID_U8)
		return bw_b;
	if (bw_b == ATBM_VENDOR_MIB_INVALID_U8)
		return bw_a;
	return bw_a > bw_b ? bw_a : bw_b;
}

static struct sta_info *atbm_vendor_get_max_bw_sta(struct ieee80211_sub_if_data *sdata)
{
	struct sta_info *sta, *best = NULL;
	u8 best_bw = 0;

	if (!sdata)
		return NULL;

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
			u8 bw;

			if (sta->dummy || sta->sdata != sdata)
				continue;
			bw = atbm_vendor_sta_rx_bw_to_nl80211(sta->cur_max_bandwidth);
			if (bw != ATBM_VENDOR_MIB_INVALID_U8 && bw > best_bw) {
				best_bw = bw;
				best = sta;
			}
		}
		break;
	default:
		break;
	}

	mutex_unlock(&sdata->local->sta_mtx);
	return best;
}

void atbm_vendor_fill_channel_bw(struct ieee80211_sub_if_data *sdata,
				 struct atbm_vendor_wifi_stats *stats)
{
	struct ieee80211_channel *chan;
	struct sta_info *sta;
	u8 bw_vif = ATBM_VENDOR_MIB_INVALID_U8;
	u8 bw_sta = ATBM_VENDOR_MIB_INVALID_U8;
	u32 center_freq;

	if (!sdata || !stats)
		return;

	chan = sdata->local->hw.conf.chan_conf->channel;
	if (chan) {
		center_freq = channel_center_freq(chan);
		if (center_freq <= 0xFFFF)
			stats->cur_channel = (u16)center_freq;
	}

	bw_vif = atbm_vendor_channel_type_to_nl80211(sdata->vif.bss_conf.channel_type);

	sta = atbm_vendor_get_max_bw_sta(sdata);
	if (sta)
		bw_sta = atbm_vendor_sta_rx_bw_to_nl80211(sta->cur_max_bandwidth);

	stats->bandwidth = atbm_vendor_pick_bandwidth(bw_vif, bw_sta);
}

int atbm_vendor_read_phy_rate_mib(struct atbm_common *hw_priv, void *mib,
				  size_t mib_len)
{
	if (!hw_priv || !mib)
		return -EINVAL;

	return wsm_read_mib_tmo(hw_priv, WSM_MIB_ID_GET_PHY_RATE, mib,
				mib_len, -1, WSM_CMD_STATS_TIMEOUT);
}

ssize_t atbm_vendor_sysfs_show_wifi_stats(struct atbm_common *hw_priv,
					  struct ieee80211_sub_if_data *sdata,
					  const char *ifname, char *buf,
					  size_t size)
{
	struct atbm_vendor_wifi_stats stats;
	const struct atbm_vendor_wifi_stats_ops *ops;
	int ret;

	if (!hw_priv || !sdata || !buf || !size)
		return -EINVAL;

	ops = hw_priv->vendor_stats_ops;
	if (!ops || !ops->fill_wifi_stats || !ops->format_sysfs) {
		atbm_printk_err("vendor: skip nl80211 register (no ops), only support oceanus and oceanus lite\n");
		return -ENODEV;
	}

	ret = ops->fill_wifi_stats(hw_priv, sdata, &stats);
	return ops->format_sysfs(buf, size, ifname, &stats, ret);
}
