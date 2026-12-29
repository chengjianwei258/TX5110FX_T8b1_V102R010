/*
 * nl80211 vendor: dispatch registration to Oceanus ops (probe-time)
 */
#include <linux/nl80211.h>
#include <net/atbm_mac80211.h>
#include <net/cfg80211.h>

#include "cfg_vendor.h"
#include "../apollo.h"

void ieee80211_vendor_cmds_register(struct wiphy *wiphy,
				    struct atbm_common *hw_priv)
{
	if (!wiphy || !hw_priv || !hw_priv->vendor_stats_ops) {
		atbm_printk_err("vendor: skip nl80211 register (no ops)\n");
		return;
	}

	if (!hw_priv->vendor_stats_ops->register_nl80211) {
		atbm_printk_err("vendor: skip nl80211 register (no register_nl80211)\n");
		return;
	}

	hw_priv->vendor_stats_ops->register_nl80211(wiphy);
}
