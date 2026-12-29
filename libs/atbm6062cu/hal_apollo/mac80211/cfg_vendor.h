/*
 * nl80211 vendor command registration (chip ops in atbm_vendor_stats_*.c)
 */
#ifndef ATBM_CFG_VENDOR_H
#define ATBM_CFG_VENDOR_H

#include "../atbm_vendor_stats.h"

struct atbm_common;
struct wiphy;

void ieee80211_vendor_cmds_register(struct wiphy *wiphy,
				    struct atbm_common *hw_priv);

#endif /* ATBM_CFG_VENDOR_H */
