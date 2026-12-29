/*
 * 网卡收发包错误统计同步接口
 *
 * Copyright (c) 2016, altobeam
 */
#ifndef NETDEV_STATS_SYNC_H
#define NETDEV_STATS_SYNC_H

struct atbm_common;

#ifdef CONFIG_ATBM_NETDEV_STATS_SYNC
int atbm_netdev_stats_sync_start(struct atbm_common *hw_priv);
void atbm_netdev_stats_sync_stop(struct atbm_common *hw_priv);
#endif

#endif /* NETDEV_STATS_SYNC_H */
