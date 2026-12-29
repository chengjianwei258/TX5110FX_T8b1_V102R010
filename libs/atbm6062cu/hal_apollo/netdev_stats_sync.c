/*
 * 周期同步固件计数到网卡dev->stats（tx_errors / rx_errors）
 *
 * Copyright (c) 2026, altobeam
 */
#ifdef CONFIG_ATBM_NETDEV_STATS_SYNC

#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/sched.h>

#include "apollo.h"
#include "wsm.h"
#include "netdev_stats_sync.h"
#include "mac80211/ieee80211_i.h"

#define ATBM_NETDEV_STATS_SYNC_INTERVAL_MS	2000
#define ATBM_NETDEV_STATS_THREAD_NICE		19

/**
 * atbm_netdev_stats_sync_vif - 同步单个UP接口的TX/RX错误计数
 * @hw_priv: 硬件私有结构，保存各接口计数基线
 * @priv: 目标虚拟接口私有结构，提供if_id
 * @ndev: 目标网口，累加tx_errors和rx_errors
 *
 * 主要功能：
 * 1. 按priv->if_id调用wsm_get_counters_table读取该接口MIB；
 * 2. 对countTxFrameFailures做差分，累加到ndev->stats.tx_errors；
 * 3. 对三个RX失败计数求和后做差分，累加到ndev->stats.rx_errors。
 *
 * 参数：
 * - hw_priv: 当前设备的硬件私有结构，不能为空；
 * - priv: 已UP的目标VIF，不能为空；
 * - ndev: 与priv对应的网口，不能为空。
 *
 * 返回值：
 * - 无返回值。
 */
static void atbm_netdev_stats_sync_vif(struct atbm_common *hw_priv,
				       int if_id,
				       struct net_device *ndev)
{
	struct wsm_counters_table counters;
	u32 tx_failures, tx_delta;
	u64 rx_delta64;
	u64 rx_failures;
	u32 rx_delta;
	int ret;

	if (!hw_priv || !ndev)
		return;

	if (if_id < 0 || if_id >= ATBM_WIFI_MAX_VIFS)
		return;

	ret = wsm_get_counters_table(hw_priv, &counters, if_id);
	if (ret)
		return;

	tx_failures = __le32_to_cpu(counters.countTxFrameFailures);
	rx_failures = (u64)__le32_to_cpu(counters.countRxDecryptionFailures) +
		      (u64)__le32_to_cpu(counters.countRxMicFailures) +
		      (u64)__le32_to_cpu(counters.countRxNoKeyFailures);

	spin_lock_bh(&hw_priv->netdev_stats_lock);
	if (hw_priv->netdev_stats_last_valid[if_id]) {
		tx_delta = (tx_failures >= hw_priv->netdev_stats_last_tx_failures[if_id]) ?
			(tx_failures - hw_priv->netdev_stats_last_tx_failures[if_id]) :
			tx_failures;
		rx_delta64 = (rx_failures >= hw_priv->netdev_stats_last_rx_failures[if_id]) ?
			(rx_failures - hw_priv->netdev_stats_last_rx_failures[if_id]) :
			rx_failures;
		rx_delta = (rx_delta64 > U32_MAX) ? U32_MAX : (u32)rx_delta64;
	} else {
		tx_delta = 0;
		rx_delta = 0;
		hw_priv->netdev_stats_last_valid[if_id] = true;
	}
	hw_priv->netdev_stats_last_tx_failures[if_id] = tx_failures;
	hw_priv->netdev_stats_last_rx_failures[if_id] = rx_failures;
	spin_unlock_bh(&hw_priv->netdev_stats_lock);

	if (tx_delta)
		ndev->stats.tx_errors += tx_delta;
	if (rx_delta)
		ndev->stats.rx_errors += rx_delta;
}

/**
 * atbm_netdev_stats_sync_thread - 周期读取固件MIB并同步到网卡统计
 * @arg: 线程参数，类型为 struct atbm_common*
 *
 * 主要功能：
 * 1. 每2秒遍历所有UP的VIF；
 * 2. 按各VIF的if_id读取MIB计数；
 * 3. 将TX/RX错误增量分别累加到对应网口dev->stats；
 * 4. 线程优先级下调，尽量不干扰收发包主路径。
 *
 * 参数：
 * - arg: 传入的硬件私有结构指针，不能为空。
 *
 * 返回值：
 * - 0: 线程正常退出。
 */
static int atbm_netdev_stats_sync_thread(void *arg)
{
	struct atbm_common *hw_priv = (struct atbm_common *)arg;
	struct sched_param param = { .sched_priority = 0 };
	int i;

	sched_setscheduler_nocheck(current, SCHED_NORMAL, &param);
	set_user_nice(current, ATBM_NETDEV_STATS_THREAD_NICE);

	while (!kthread_should_stop()) {
		for (i = 0; i < ATBM_WIFI_MAX_VIFS; i++) {
			struct ieee80211_vif *vif;
			struct ieee80211_sub_if_data *sdata;
			struct atbm_vif *priv;
			struct net_device *ndev = NULL;
			int if_id;

			atbm_hw_vif_read_lock(&hw_priv->vif_list_lock);
			vif = ATBM_HW_VIF_GET(hw_priv->vif_list[i]);
			priv = NULL;
			if (vif) {
				priv = ABwifi_get_vif_from_ieee80211(vif);
				if (priv && priv->vif) {
					sdata = vif_to_sdata(priv->vif);
					if (ieee80211_sdata_running(sdata)) {
						ndev = sdata->dev;
						if_id = priv->if_id;
					}
						
				}
			}
			atbm_hw_vif_read_unlock(&hw_priv->vif_list_lock);

			if (!priv || !ndev)
				continue;

			atbm_netdev_stats_sync_vif(hw_priv, if_id, ndev);
		}

		if (kthread_should_stop())
			break;
		msleep(ATBM_NETDEV_STATS_SYNC_INTERVAL_MS);
	}

	return 0;
}

/**
 * atbm_netdev_stats_sync_start - 启动网卡收发包错误统计同步线程
 * @hw_priv: 硬件私有结构，保存线程状态与统计基线
 *
 * 主要功能：
 * 1. 检查线程是否已存在，避免重复创建；
 * 2. 重置MIB计数基线状态；
 * 3. 创建低优先级后台线程做2秒轮询同步。
 *
 * 参数：
 * - hw_priv: 当前设备的硬件私有结构，不能为空。
 *
 * 返回值：
 * - 0: 启动成功或已启动；
 * - 负值: 线程创建失败错误码。
 */
int atbm_netdev_stats_sync_start(struct atbm_common *hw_priv)
{
	struct task_struct *thread;

	if (!hw_priv)
		return -EINVAL;

	spin_lock_bh(&hw_priv->netdev_stats_lock);
	if (hw_priv->netdev_stats_thread) {
		spin_unlock_bh(&hw_priv->netdev_stats_lock);
		return 0;
	}
	memset(hw_priv->netdev_stats_last_tx_failures, 0,
	       sizeof(hw_priv->netdev_stats_last_tx_failures));
	memset(hw_priv->netdev_stats_last_rx_failures, 0,
	       sizeof(hw_priv->netdev_stats_last_rx_failures));
	memset(hw_priv->netdev_stats_last_valid, 0,
	       sizeof(hw_priv->netdev_stats_last_valid));
	spin_unlock_bh(&hw_priv->netdev_stats_lock);

	thread = kthread_run(atbm_netdev_stats_sync_thread, hw_priv,
			     "atbm_netdev_stats");
	if (IS_ERR(thread))
		return PTR_ERR(thread);

	spin_lock_bh(&hw_priv->netdev_stats_lock);
	hw_priv->netdev_stats_thread = thread;
	spin_unlock_bh(&hw_priv->netdev_stats_lock);
	return 0;
}

/**
 * atbm_netdev_stats_sync_stop - 停止网卡收发包错误统计同步线程
 * @hw_priv: 硬件私有结构，保存线程状态与统计基线
 *
 * 主要功能：
 * 1. 原子摘除线程句柄，避免并发重复stop；
 * 2. 调用kthread_stop等待线程退出；
 * 3. 清理计数基线，防止下次启动复用旧状态。
 *
 * 参数：
 * - hw_priv: 当前设备的硬件私有结构，不能为空。
 *
 * 返回值：
 * - 无返回值。
 */
void atbm_netdev_stats_sync_stop(struct atbm_common *hw_priv)
{
	struct task_struct *thread;

	if (!hw_priv)
		return;

	spin_lock_bh(&hw_priv->netdev_stats_lock);
	thread = hw_priv->netdev_stats_thread;
	hw_priv->netdev_stats_thread = NULL;
	memset(hw_priv->netdev_stats_last_tx_failures, 0,
	       sizeof(hw_priv->netdev_stats_last_tx_failures));
	memset(hw_priv->netdev_stats_last_rx_failures, 0,
	       sizeof(hw_priv->netdev_stats_last_rx_failures));
	memset(hw_priv->netdev_stats_last_valid, 0,
	       sizeof(hw_priv->netdev_stats_last_valid));
	spin_unlock_bh(&hw_priv->netdev_stats_lock);

	if (thread)
		kthread_stop(thread);
}

#endif /* CONFIG_ATBM_NETDEV_STATS_SYNC */
