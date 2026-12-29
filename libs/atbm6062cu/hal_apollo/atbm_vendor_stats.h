/*
 * GET_WIFI_STATS: Oceanus / Oceanus Lite vendor + sysfs ops
 */
#ifndef ATBM_VENDOR_STATS_H
#define ATBM_VENDOR_STATS_H

#include <linux/types.h>

struct wiphy;
struct kobject;
struct atbm_common;
struct ieee80211_sub_if_data;

#define ATBM_NL80211_VENDOR_ID          0x00aabb
#define ATBM_VENDOR_STATS_VERSION       3

enum atbm_vendor_subcmd {
	ATBM_VENDOR_SUBCMD_GET_WIFI_STATS = 1,
};

#define ATBM_VENDOR_MIB_INVALID_U8  0xFF
#define ATBM_VENDOR_MIB_INVALID_U16 0xFFFF

struct atbm_vendor_wifi_stats {
	__u16 cur_channel;
	__u8  bandwidth;
	__s8  rRssi;
	__s8  iNoise0;
	__s8  iNoise1;
	__s8  iSnr;
	__s8  i4RSSI0;
	__s8  i4RSSI1;
	__s8  iSnrR0Phase2;
	__s8  iSnrR1Phase2;
	__u16 rx_tp_mean;
	__u16 tx_tp;
	/* tx_rate/rx_rate：实际速率，单位 0.1 Mbps（与 get_cur_max_rate 一致） */
	__u16 tx_rate;
	__u16 rx_rate;
	__s8  ppm;
	__u8  init_gain;
} __packed;

/* Oceanus nl80211 wire layout (16 bytes) */
struct atbm_vendor_wifi_stats_oceanus {
	__u16 cur_channel;
	__u8  bandwidth;
	__s8  rRssi;
	__s8  iNoise0;
	__s8  iSnr;
	__u16 rx_tp_mean;
	__u16 tx_tp;
	__u16 tx_rate;	/* 0.1 Mbps */
	__u16 rx_rate;	/* 0.1 Mbps */
	__s8  ppm;
	__u8  init_gain;
} __packed;

#define ATBM_VENDOR_WIFI_STATS_OCEANUS_SIZE	\
	sizeof(struct atbm_vendor_wifi_stats_oceanus)

struct atbm_vendor_wifi_stats_ops {
	const char *chip_name;
	size_t mib_buf_size;
	size_t reply_wire_size;

	void (*register_nl80211)(struct wiphy *wiphy);

	int (*fill_wifi_stats)(struct atbm_common *hw_priv,
			       struct ieee80211_sub_if_data *sdata,
			       struct atbm_vendor_wifi_stats *stats);
	int (*reply_write)(void *dst, size_t dst_len,
			   const struct atbm_vendor_wifi_stats *stats);
	ssize_t (*format_sysfs)(char *buf, size_t size, const char *ifname,
				const struct atbm_vendor_wifi_stats *stats,
				int mib_ret);
	void (*log_ok)(const char *ifname,
		       const struct atbm_vendor_wifi_stats *stats);
};

const struct atbm_vendor_wifi_stats_ops *
atbm_vendor_wifi_stats_ops_select(struct atbm_common *hw_priv);

extern const struct atbm_vendor_wifi_stats_ops atbm_vendor_wifi_stats_oceanus_ops;

void atbm_vendor_stats_init_invalid(struct atbm_vendor_wifi_stats *stats);
void atbm_vendor_fill_channel_bw(struct ieee80211_sub_if_data *sdata,
				 struct atbm_vendor_wifi_stats *stats);
bool atbm_vendor_mib_s8_valid(s8 v);
int atbm_vendor_read_phy_rate_mib(struct atbm_common *hw_priv, void *mib,
				  size_t mib_len);
ssize_t atbm_vendor_sysfs_show_wifi_stats(struct atbm_common *hw_priv,
					  struct ieee80211_sub_if_data *sdata,
					  const char *ifname, char *buf,
					  size_t size);

#endif /* ATBM_VENDOR_STATS_H */
