/*
 * Mac80211 power management API for altobeam APOLLO drivers
 * *
 * Copyright (c) 2016, altobeam
 * Author:
 *
 * Based on apollo code
 * Copyright (c) 2011, ST-Ericsson
 * Author: Dmitry Tarnyagin <dmitry.tarnyagin@stericsson.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/platform_device.h>
#include <linux/if_ether.h>
#include "apollo.h"
#include "pm.h"
#include "sta.h"
#include "bh.h"
#include "sbus.h"

#define ATBM_APOLLO_BEACON_SKIPPING_MULTIPLIER 3
#ifndef ETH_P_WAPI
#define ETH_P_WAPI     0x88B4
#endif
#ifdef ATBM_SUPPORT_WOW
struct atbm_udp_port_filter {
	struct wsm_udp_port_filter_hdr hdr;
	struct wsm_udp_port_filter dhcp;
	struct wsm_udp_port_filter upnp;
} __packed;

struct atbm_ether_type_filter {
	struct wsm_ether_type_filter_hdr hdr;
	struct wsm_ether_type_filter ip;
	struct wsm_ether_type_filter pae;
	struct wsm_ether_type_filter wapi;
} __packed;

static struct atbm_udp_port_filter atbm_udp_port_filter_on = {
	.hdr.nrFilters = 2,
	.dhcp = {
		.filterAction = WSM_FILTER_ACTION_FILTER_OUT,
		.portType = WSM_FILTER_PORT_TYPE_DST,
		.udpPort = __cpu_to_le16(67),
	},
	.upnp = {
		.filterAction = WSM_FILTER_ACTION_FILTER_OUT,
		.portType = WSM_FILTER_PORT_TYPE_DST,
		.udpPort = __cpu_to_le16(1900),
	},
	/* Please add other known ports to be filtered out here and
	 * update nrFilters field in the header.
	 * Up to 4 filters are allowed. */
};

static struct wsm_udp_port_filter_hdr atbm_udp_port_filter_off = {
	.nrFilters = 0,
};

static struct atbm_ether_type_filter atbm_ether_type_filter_on = {
	.hdr.nrFilters = 2,
/*	.ip = {
		.filterAction = WSM_FILTER_ACTION_FILTER_IN,
		.etherType = __cpu_to_le16(ETH_P_IP),
	},*/
	.pae = {
		.filterAction = WSM_FILTER_ACTION_FILTER_IN,
		.etherType = __cpu_to_le16(ETH_P_PAE),
	},
	.wapi = {
		.filterAction = WSM_FILTER_ACTION_FILTER_IN,
		.etherType = __cpu_to_le16(ETH_P_WAPI),
	},
	/* Please add other known ether types to be filtered out here and
	 * update nrFilters field in the header.
	 * Up to 4 filters are allowed. */
};

static struct wsm_ether_type_filter_hdr atbm_ether_type_filter_off = {
	.nrFilters = 0,
};
#if 0
static void atbm_pm_release(struct device *dev);
#endif
static int __atbm_wow_suspend(struct atbm_vif *priv,
				struct cfg80211_wowlan *wowlan);
static int __atbm_wow_resume(struct atbm_vif *priv);
#endif

static int atbm_pm_probe(struct platform_device *pdev);
static int atbm_suspend_late(struct device *dev);

/* private */
struct atbm_suspend_state {
	unsigned long bss_loss_tmo;
	unsigned long connection_loss_tmo;
	unsigned long join_tmo;
	bool beacon_skipping;
};

static const struct dev_pm_ops atbm_pm_ops = {
	.suspend_noirq = atbm_suspend_late,
};

static int atbm_pm_init_common(struct atbm_pm_state *pm,
				  struct atbm_common *hw_priv)
{
	int ret;

	spin_lock_init(&pm->lock);
	
	memset(&pm->pm_driver,0,sizeof(pm->pm_driver));
	pm->pm_driver.probe = atbm_pm_probe;
	pm->pm_driver.driver.pm = &atbm_pm_ops;
	pm->pm_driver.driver.name = ieee80211_alloc_name(hw_priv->hw,"atbm_power");
	if(pm->pm_driver.driver.name == NULL)
		return -1;
	
	ret = platform_driver_register(&pm->pm_driver);
	if (ret)
		return ret;
	pm->pm_dev = platform_device_alloc(pm->pm_driver.driver.name, 0);
	if (!pm->pm_dev) {
		platform_driver_unregister(&pm->pm_driver);
		return -ENOMEM;
	}

	pm->pm_dev->dev.platform_data = hw_priv;
	ret = platform_device_add(pm->pm_dev);
	if (ret) {
		atbm_kfree(pm->pm_dev);
		pm->pm_dev = NULL;
	}

	return ret;
}
static int atbm_pm_init_stayawake_lock(struct atbm_pm_stayawake_lock *stayawake_lock)
{
	unsigned long flags;
	spin_lock_init(&stayawake_lock->stayawak_spinlock);
	#ifdef CONFIG_PM
	#ifdef CONFIG_WAKELOCK
	wake_lock_init(&stayawake_lock->stayawak_lock,WAKE_LOCK_SUSPEND, 
				  ieee80211_alloc_name(stayawake_lock->hw_priv->hw,"atbm_wlan_stayawake"));
	#endif
	#endif
	spin_lock_irqsave(&stayawake_lock->stayawak_spinlock,flags);
	stayawake_lock->stayawak_cnt = 0;
	spin_unlock_irqrestore(&stayawake_lock->stayawak_spinlock,flags);
	
	return 0;
}
static int atbm_pm_deinit_stayawake_lock(struct atbm_pm_stayawake_lock *stayawake_lock)
{
	#ifdef CONFIG_PM
	#ifdef CONFIG_WAKELOCK
	unsigned long flags;
	spin_lock_irqsave(&stayawake_lock->stayawak_spinlock,flags);
	if (wake_lock_active(&stayawake_lock->stayawak_lock))
		wake_unlock(&stayawake_lock->stayawak_lock);
	stayawake_lock->stayawak_cnt = 0;
	spin_unlock_irqrestore(&stayawake_lock->stayawak_spinlock,flags);
	wake_lock_destroy(&stayawake_lock->stayawak_lock);
	#endif
	#endif
	
	return 0;
}
static void atbm_pm_deinit_common(struct atbm_pm_state *pm)
{
	platform_driver_unregister(&pm->pm_driver);
	if (pm->pm_dev) {
		pm->pm_dev->dev.platform_data = NULL;
		platform_device_unregister(pm->pm_dev);
		pm->pm_dev = NULL;
	}
}
#ifdef CONFIG_PM
#ifdef CONFIG_WAKELOCK

int atbm_pm_init(struct atbm_pm_state *pm,
		   struct atbm_common *hw_priv)
{
	int ret = atbm_pm_init_common(pm, hw_priv);
	if (!ret){
		wake_lock_init(&pm->wakelock,
			WAKE_LOCK_SUSPEND, ieee80211_alloc_name(hw_priv->hw,"atbm_wlan"));
		pm->stayawake_lock.hw_priv = hw_priv;
		atbm_pm_init_stayawake_lock(&pm->stayawake_lock);
		smp_mb();
		pm->b_init = 1;
	}
	return ret;
}

void atbm_pm_deinit(struct atbm_pm_state *pm)
{
	if(pm->b_init==0)
		return ;
	pm->b_init =0;
	smp_mb();
	if (wake_lock_active(&pm->wakelock))
		wake_unlock(&pm->wakelock);
	wake_lock_destroy(&pm->wakelock);
	atbm_pm_deinit_common(pm);
	atbm_pm_deinit_stayawake_lock(&pm->stayawake_lock);
}

void atbm_pm_stay_awake(struct atbm_pm_state *pm,
			  unsigned long tmo)
{
	long cur_tmo;
	unsigned long flags;
	
	if(pm->b_init==0)
		return ;
	spin_lock_irqsave(&pm->lock,flags);
#if (LINUX_VERSION_CODE >=KERNEL_VERSION(3,4,0))
	cur_tmo = pm->wakelock.ws.timer_expires - jiffies;
#else
 	cur_tmo = pm->wakelock.expires - jiffies;
#endif
	if (!wake_lock_active(&pm->wakelock) ||
			cur_tmo < (long)tmo)
		wake_lock_timeout(&pm->wakelock, tmo);
	spin_unlock_irqrestore(&pm->lock,flags);
}

#else /* CONFIG_WAKELOCK */

static void atbm_pm_stay_awake_tmo(unsigned long arg)
{
}

int atbm_pm_init(struct atbm_pm_state *pm,
		   struct atbm_common *hw_priv)
{
	int ret = atbm_pm_init_common(pm, hw_priv);
	if (!ret) {
		atbm_init_timer(&pm->stay_awake);
		pm->stay_awake.data = (unsigned long)pm;
		pm->stay_awake.function = atbm_pm_stay_awake_tmo;
		pm->stayawake_lock.hw_priv = hw_priv;
		atbm_pm_init_stayawake_lock(&pm->stayawake_lock);
	}
	return ret;
}

void atbm_pm_deinit(struct atbm_pm_state *pm)
{
	atbm_del_timer_sync(&pm->stay_awake);
	atbm_pm_deinit_common(pm);
	atbm_pm_deinit_stayawake_lock(&pm->stayawake_lock);
}

void atbm_pm_stay_awake(struct atbm_pm_state *pm,
			  unsigned long tmo)
{
	long cur_tmo;
	unsigned long flags;
	
	spin_lock_irqsave(&pm->lock,flags);
	cur_tmo = pm->stay_awake.expires - jiffies;
	if (!atbm_timer_pending(&pm->stay_awake) ||
			cur_tmo < (long)tmo)
		atbm_mod_timer(&pm->stay_awake, jiffies + tmo);
	spin_unlock_irqrestore(&pm->lock,flags);
}

#endif /* CONFIG_WAKELOCK */

void atbm_pm_stay_awake_lock(struct atbm_pm_state *pm)
{
	#ifdef CONFIG_WAKELOCK
	unsigned long flags;
	struct atbm_pm_stayawake_lock *stayawake_lock = &pm->stayawake_lock;
	if(pm->b_init==0)
		return ;
	spin_lock_irqsave(&stayawake_lock->stayawak_spinlock,flags);
	if(stayawake_lock->stayawak_cnt++ == 0){
		wake_lock(&stayawake_lock->stayawak_lock);
	}
	spin_unlock_irqrestore(&stayawake_lock->stayawak_spinlock,flags);
	#else
//	pm = pm;
	#endif
}

void atbm_pm_stay_awake_unlock(struct atbm_pm_state *pm)
{
	#ifdef CONFIG_WAKELOCK
	unsigned long flags;
	struct atbm_pm_stayawake_lock *stayawake_lock = &pm->stayawake_lock;
	if(pm->b_init==0)
		return ;

	spin_lock_irqsave(&stayawake_lock->stayawak_spinlock,flags);
	BUG_ON(stayawake_lock->stayawak_cnt == 0);
	if(--stayawake_lock->stayawak_cnt == 0){
		wake_unlock(&stayawake_lock->stayawak_lock);
	}
	spin_unlock_irqrestore(&stayawake_lock->stayawak_spinlock,flags);
	//bm_pm_stay_awake(pm,HZ);
	#else
//	pm = pm;
	#endif
}

#endif
#ifdef ATBM_SUPPORT_WOW
static long atbm_suspend_work(struct atbm_delayed_work *work)
{
	int ret = atbm_cancel_delayed_work(work);
	long tmo;
	if (ret > 0) {
		/* Timer is pending */
		tmo = work->timer.expires - jiffies;
		if (tmo < 0)
			tmo = 0;
	} else {
		tmo = -1;
	}
	return tmo;
}

static int atbm_resume_work(struct atbm_common *hw_priv,
			       struct atbm_delayed_work *work,
			       unsigned long tmo)
{
	if ((long)tmo < 0)
		return 1;

	return atbm_hw_priv_queue_delayed_work(hw_priv, work, tmo);
}
#endif
static int atbm_suspend_late(struct device *dev)
{
	struct atbm_common *hw_priv = dev->platform_data;
	if (atomic_read(&hw_priv->bh_rx)) {
		atbm_printk_pm("Suspend interrupted.\n");
		return -EAGAIN;
	}
	return 0;
}
#if 0
static void atbm_pm_release(struct device *dev)
{
}
#endif
static int atbm_pm_probe(struct platform_device *pdev)
{
//	pdev->dev.release = atbm_pm_release;
	return 0;
}
#ifdef ATBM_SUPPORT_WOW
/**
 * @brief 驱动层 WOW 休眠处理函数（内部实现）
 * 
 * @details 这是驱动层 WOW 休眠的内部实现函数，由 `atbm_wow_suspend()` 调用。
 *          负责检查数据路径空闲、获取锁、配置 WOW、挂起 BH 线程、启用 IRQ 唤醒。
 * 
 * **主要步骤**:
 * 1. **检查数据路径**: 确保 TX 队列为空
 * 2. **获取扫描锁**: 确保没有扫描在进行
 * 3. **锁定 TX**: 防止新的 TX 请求
 * 4. **等待 BH 完成**: 等待所有硬件缓冲区释放（超时 100ms）
 * 5. **处理每个接口**: 调用 `__atbm_wow_suspend()` 配置 WOW
 * 6. **挂起 BH 线程**: 调用 `atbm_bh_suspend()`
 * 7. **启用 IRQ 唤醒**: 调用硬件接口的 `power_mgmt()` 启用唤醒
 * 
 * **线程上下文**:
 * - 调用上下文: mac80211 层 suspend 流程
 * - 可能阻塞: 是（等待 BH 完成、等待硬件响应）
 * 
 * @param hw 指向 ieee80211_hw 结构体的指针
 * @param wowlan 指向 cfg80211_wowlan 结构体的指针，包含 WOW 配置信息
 * 
 * @return 0 成功，负数表示错误（-EBUSY 表示无法休眠，-EAGAIN 表示有事件需要处理）
 * 
 * @note 如果数据路径不空闲或扫描正在进行，会返回 -EBUSY
 * @note 如果挂起过程中有事件到达，会返回 -EAGAIN 并自动恢复
 * 
 * @see atbm_wow_suspend() - 驱动层 WOW suspend 入口函数
 * @see __atbm_wow_suspend() - 接口级 WOW suspend 函数
 * @see atbm_bh_suspend() - BH 线程 suspend 函数
 * @see doc/休眠唤醒流程说明.md - 完整的休眠唤醒流程说明
 */
static int _atbm_wow_suspend(struct ieee80211_hw *hw, struct cfg80211_wowlan *wowlan)
{
	struct atbm_common *hw_priv = hw->priv;
	struct atbm_vif *priv;
	int i, ret = 0;

	WARN_ON(!atomic_read(&hw_priv->num_vifs));

	/* Do not suspend when datapath is not idle */
	if (hw_priv->tx_queue_stats.num_queued[0]
			+ hw_priv->tx_queue_stats.num_queued[1])
		return -EBUSY;

	/* Make sure there is no configuration requests in progress. */
	//if (!mutex_trylock(&hw_priv->conf_mutex))
	//	return -EBUSY;


	/* Do not suspend when scanning or ROC*/
	if (down_trylock(&hw_priv->scan.lock))
		goto revert1;

	/* Lock TX. */
	wsm_lock_tx_async(hw_priv);

	/* Wait to avoid possible race with bh code.
	 * But do not wait too long... */
	if (atbm_wait_event_timeout_stay_awake(hw_priv,hw_priv->bh_evt_wq,
			!(hw_priv->hw_bufs_used), HZ / 10,false) <= 0)
		goto revert3;

	atbm_for_each_vif(hw_priv, priv, i) {

		if (!priv)
			continue;

		ret = __atbm_wow_suspend(priv,
						wowlan);
		if (ret) {
			for (; i >= 0; i--) {
				if (!hw_priv->vif_list[i])
					continue;
				priv = (struct atbm_vif *)
					hw_priv->vif_list[i]->drv_priv;
				__atbm_wow_resume(priv);
			}
			goto revert3;
		}
	}

	/* Stop serving thread */
	if (atbm_bh_suspend(hw_priv)) {
		atbm_printk_err("atbm_bh_suspend failed\n");
		atbm_wow_resume(hw);
		return -EBUSY;
	}

	/* Enable IRQ wake */
	ret = hw_priv->sbus_ops->power_mgmt(hw_priv->sbus_priv, true);
	if (ret) {
		atbm_printk_err( "PM request failed: %d. WoW is disabled.\n",ret);
		atbm_wow_resume(hw);
		return -EBUSY;
	}

	/* Force resume if event is coming from the device. */
	if (atomic_read(&hw_priv->bh_rx)) {
		atbm_printk_err("incoming event present - resume\n");
		atbm_wow_resume(hw);
		return -EAGAIN;
	}
	return 0;
revert3:
	wsm_unlock_tx(hw_priv);
revert2:
	up(&hw_priv->scan.lock);
revert1:
	//mutex_unlock(&hw_priv->conf_mutex);
	return -EBUSY;
}
#endif
/**
 * @brief 驱动层 WOW 休眠入口函数
 * 
 * @details 这是驱动层 WOW（Wake on Wireless）休眠的入口函数，由 mac80211 层调用。
 *          函数根据是否有 `wowlan` 参数来决定执行 WOW suspend 还是普通 suspend 处理。
 * 
 * **处理流程**:
 * 
 * **情况1：WOW suspend（`wowlan != NULL`）**:
 * - 如果启用 `ATBM_SUPPORT_WOW` 且 `wowlan` 参数不为空，调用 `_atbm_wow_suspend()` 执行 WOW suspend
 * - WOW suspend 会配置硬件进入低功耗模式，但保持网络连接，支持通过特定事件唤醒
 * 
 * **情况2：普通 suspend（`wowlan == NULL`）**:
 * - 如果 `wowlan` 参数为空或未启用 `ATBM_SUPPORT_WOW`，执行普通 suspend 处理：
 *   1. **获取扫描锁**: 调用 `down()` 获取扫描锁，确保没有扫描在进行
 *   2. **获取配置锁**: 调用 `mutex_lock()` 获取配置互斥锁
 *   3. **检查接口状态**: 遍历所有接口，检查接口类型和连接状态
 *      - STA 接口：如果已连接（`ATBM_APOLLO_JOIN_STATUS_STA`），保持状态
 *      - AP 接口：如果已启动（`ATBM_APOLLO_JOIN_STATUS_AP`），打印提示信息（应该停止AP）
 *   4. **释放锁**: 释放配置锁和扫描锁
 *   5. **刷新工作队列**: 调用 `atbm_flush_workqueue()` 刷新所有待处理的工作
 * 
 * **WOW suspend 特点**:
 * - 保持网络连接，设备可以接收特定类型的帧（如Magic Packet、Pattern Match等）
 * - 硬件进入低功耗模式，降低功耗
 * - 支持通过特定事件唤醒系统
 * - 需要配置 WOW 参数（过滤器、唤醒条件等）
 * 
 * **普通 suspend 特点**:
 * - 等待所有扫描和工作完成
 * - 检查接口状态，但不执行实际的硬件挂起
 * - 刷新工作队列，确保没有待处理的工作
 * - 主要用于准备系统休眠，但不配置 WOW
 * 
 * **调用上下文**:
 * - 由 mac80211 层的 `ieee80211_suspend()` 调用
 * - 通过 `drv_suspend()` 间接调用
 * - 在系统进入休眠状态时调用
 * 
 * @param hw 指向 ieee80211_hw 结构体的指针，表示硬件设备
 * @param wowlan 指向 cfg80211_wowlan 结构体的指针，包含 WOW 配置信息。
 *               如果为 NULL，执行普通 suspend 处理；如果不为 NULL，执行 WOW suspend
 * 
 * @return int 成功返回0，失败返回错误码
 *         - 0: 成功
 *         - -EBUSY: 无法休眠（数据路径不空闲、扫描进行中等）
 *         - -EAGAIN: 有事件到达，需要恢复
 * 
 * @note 该函数是驱动层 suspend 的入口点，在 `atbm_ops.suspend` 中注册
 * @note WOW suspend 需要启用 `ATBM_SUPPORT_WOW` 编译选项
 * @note 如果 WOW suspend 失败，会自动调用 `atbm_wow_resume()` 恢复
 * @note 普通 suspend 模式下，函数只做准备工作，不实际挂起硬件
 * 
 * @see _atbm_wow_suspend() - WOW suspend 内部实现函数
 * @see atbm_wow_resume() - WOW resume 函数
 * @see doc/休眠唤醒流程说明.md - 完整的休眠唤醒流程说明
 */
int atbm_wow_suspend(struct ieee80211_hw *hw, struct cfg80211_wowlan *wowlan)
{
	struct atbm_common *hw_priv = hw->priv;
	struct atbm_vif *priv;
	int i, ret = 0;
#ifdef ATBM_SUPPORT_WOW
	if(wowlan){
		atbm_printk_pm("wow_suspend\n");
		return _atbm_wow_suspend(hw,wowlan);
	}
#endif
	/*
	*wait scan or other work complete
	*/
	down(&hw_priv->scan.lock);
	mutex_lock(&hw_priv->conf_mutex);
	atbm_for_each_vif(hw_priv, priv, i) {
		if (!priv)
			continue;
		if((priv->vif->type == NL80211_IFTYPE_STATION)
		&& (priv->join_status == ATBM_APOLLO_JOIN_STATUS_STA)) {
		}else if(priv->join_status == ATBM_APOLLO_JOIN_STATUS_AP){
			atbm_printk_pm("should stop ap\n");
		}
	}
	mutex_unlock(&hw_priv->conf_mutex);
	up(&hw_priv->scan.lock);
	/*
	*flush all work before susupend
	*/
	atbm_flush_workqueue(hw_priv->workqueue);
	return ret;
}
#ifdef ATBM_SUPPORT_WOW
/**
 * @brief 接口级 WOW 休眠处理函数
 * 
 * @details 为单个接口配置 WOW 参数，包括电源管理模式、过滤器配置、WOL 配置等。
 *          这是 WOW 休眠流程中针对每个接口的配置函数。
 * 
 * **主要步骤**:
 * 1. **设置电源管理模式**: 切换到 `WSM_PSM_FAST_PS`（快速省电模式）
 * 2. **设置 UDP 端口过滤**: 过滤 DHCP（端口 67）和 UPnP（端口 1900）
 * 3. **启动 WOL**: 写入 MIB `WSM_MIB_ID_START_WOL`
 * 4. **设置 Keepalive 过滤**: 如果是 AP 模式
 * 5. **设置组播/广播过滤**: 如果启用 `ATBM_APOLLO_SUSPEND_RESUME_FILTER_ENABLE`
 * 6. **设置 Beacon 跳过**: 如果是 STA 模式且没有组播订阅，设置 Beacon 唤醒周期
 * 7. **分配状态结构**: 分配 `atbm_suspend_state` 保存休眠状态
 * 
 * **线程上下文**:
 * - 调用上下文: 驱动层 WOW suspend 流程（`_atbm_wow_suspend()`）
 * - 可能阻塞: 是（等待 WSM 命令完成）
 * 
 * @param priv 指向 atbm_vif 结构体的指针，表示虚拟接口
 * @param wowlan 指向 cfg80211_wowlan 结构体的指针，包含 WOW 配置信息
 * 
 * @return 0 成功，负数表示错误
 * 
 * @note 此函数为每个接口单独调用，支持多接口场景
 * @note 如果配置失败，需要调用 `__atbm_wow_resume()` 恢复
 * @note Beacon 跳过机制可以节省功耗，但需要满足特定条件
 * 
 * @see _atbm_wow_suspend() - 驱动层 WOW suspend 函数
 * @see __atbm_wow_resume() - 接口级 WOW resume 函数
 * @see doc/休眠唤醒流程说明.md - 完整的休眠唤醒流程说明
 */
static int __atbm_wow_suspend(struct atbm_vif *priv,
				struct cfg80211_wowlan *wowlan)
{
	struct atbm_common *hw_priv = ABwifi_vifpriv_to_hwpriv(priv);
	struct atbm_pm_state_vif *pm_state_vif = &priv->pm_state_vif;
	struct atbm_suspend_state *state;
	int ret;
	int val32 = 1;

#ifdef MCAST_FWDING
        struct wsm_forwarding_offload fwdoffload = {
                .fwenable = 0x1,
                .flags = 0x1,
        };
#endif

	/*wifi powersave enable*/
	priv->powersave_mode.pmMode = WSM_PSM_FAST_PS;
	priv->powersave_mode.fastPsmIdlePeriod = 0xFF;
	atbm_set_pm(priv, &priv->powersave_mode);

	wsm_write_mib(hw_priv, WSM_MIB_ID_START_WOL,
				&val32, sizeof(val32), priv->if_id);
	


	/* Set UDP filter */
	wsm_set_udp_port_filter(hw_priv, &atbm_udp_port_filter_on.hdr,
				priv->if_id);

	/* Set ethernet frame type filter */
	wsm_set_ether_type_filter(hw_priv, &atbm_ether_type_filter_on.hdr,
				  priv->if_id);

        if (priv->join_status == ATBM_APOLLO_JOIN_STATUS_AP)
                WARN_ON(wsm_set_keepalive_filter(priv, true));

#ifdef ATBM_APOLLO_SUSPEND_RESUME_FILTER_ENABLE
       /* Set Multicast Address Filter */
       if (priv->multicast_filter.numOfAddresses) {
               priv->multicast_filter.enable = 1;
               wsm_set_multicast_filter(hw_priv, &priv->multicast_filter, priv->if_id);
       }

       /* Set Enable Broadcast Address Filter */

       priv->broadcast_filter.action_mode = 1;
       if (priv->join_status == ATBM_APOLLO_JOIN_STATUS_AP)
                priv->broadcast_filter.address_mode = 3;

       atbm_set_macaddrfilter(hw_priv, priv, (u8 *)&priv->broadcast_filter);

#endif

#ifdef MCAST_FWDING
        if (priv->join_status == ATBM_APOLLO_JOIN_STATUS_AP)
                WARN_ON(wsm_set_forwarding_offlad(hw_priv,
				&fwdoffload,priv->if_id));
#endif

	/* Allocate state */
	state = atbm_kzalloc(sizeof(struct atbm_suspend_state), GFP_KERNEL);
	if (!state)
		goto revert2;
	/* Enable beacon skipping */
	if (priv->join_status == ATBM_APOLLO_JOIN_STATUS_STA
			&& priv->join_dtim_period
			&& !priv->has_multicast_subscription) {
		state->beacon_skipping = true;
		wsm_set_beacon_wakeup_period(hw_priv,
					     priv->join_dtim_period,
					     ATBM_APOLLO_BEACON_SKIPPING_MULTIPLIER
					     * priv->join_dtim_period,
					     priv->if_id);
	}

	ret = atbm_timer_pending(&priv->mcast_timeout);
	if (ret)
		goto revert3;

	/* Store suspend state */
	pm_state_vif->suspend_state = state;

#ifdef CONFIG_ATBM_SUPPORT_REKEY
    if(priv->vif->rekey_set){
        atbm_set_rekey_data(hw_priv->hw, priv->vif, true);
    }
#endif

	return 0;

revert3:
	atbm_kfree(state);
revert2:
	wsm_set_udp_port_filter(hw_priv, &atbm_udp_port_filter_off,
				priv->if_id);
	wsm_set_ether_type_filter(hw_priv, &atbm_ether_type_filter_off,
				  priv->if_id);

        if (priv->join_status == ATBM_APOLLO_JOIN_STATUS_AP)
                WARN_ON(wsm_set_keepalive_filter(priv, false));

#ifdef ATBM_APOLLO_SUSPEND_RESUME_FILTER_ENABLE
       /* Set Multicast Address Filter */
       if (priv->multicast_filter.numOfAddresses) {
               priv->multicast_filter.enable = 0;
               wsm_set_multicast_filter(hw_priv, &priv->multicast_filter, priv->if_id);
       }

       /* Set Enable Broadcast Address Filter */

       priv->broadcast_filter.action_mode = 0;
        if (priv->join_status == ATBM_APOLLO_JOIN_STATUS_AP)
                priv->broadcast_filter.address_mode = 0;
       atbm_set_macaddrfilter(hw_priv, priv, (u8 *)&priv->broadcast_filter);

#endif

#ifdef MCAST_FWDING
	fwdoffload.flags = 0x0;	
        if (priv->join_status == ATBM_APOLLO_JOIN_STATUS_AP)
                WARN_ON(wsm_set_forwarding_offlad(hw_priv, &fwdoffload,priv->if_id));
#endif
revert1:
	//mutex_unlock(&hw_priv->conf_mutex);
	return -EBUSY;
}
#endif
/**
 * @brief 驱动层 WOW 唤醒处理函数
 * 
 * @details 这是驱动层 WOW 唤醒的入口函数，由 mac80211 层的 `drv_resume()` 调用。
 *          负责禁用 IRQ 唤醒、恢复 BH 线程、恢复每个接口的配置、解锁 TX。
 * 
 * **主要步骤**:
 * 1. **禁用 IRQ 唤醒**: 调用硬件接口的 `power_mgmt()` 禁用唤醒
 * 2. **释放扫描锁**: 恢复扫描功能
 * 3. **恢复 BH 线程**: 调用 `atbm_bh_resume()`
 * 4. **处理每个接口**: 调用 `__atbm_wow_resume()` 恢复配置
 * 5. **解锁 TX**: 恢复 TX 功能
 * 
 * **线程上下文**:
 * - 调用上下文: mac80211 层 resume 流程（`drv_resume()`）
 * - 可能阻塞: 是（等待 BH 恢复、等待配置恢复）
 * 
 * @param hw 指向 ieee80211_hw 结构体的指针
 * 
 * @return 0 成功，负数表示错误
 * 
 * @note 此函数是驱动层 resume 的回调函数（`drv_resume()`）
 * @note 如果 `hw_priv->wow_suspend == 0`，表示未进入 WOW 休眠，直接返回
 * @note 必须与 `atbm_wow_suspend()` 配对使用
 * 
 * @see atbm_wow_suspend() - 驱动层 WOW suspend 函数
 * @see __atbm_wow_resume() - 接口级 WOW resume 函数
 * @see atbm_bh_resume() - BH 线程 resume 函数
 * @see __ieee80211_resume() - mac80211 层 resume 函数
 * @see doc/休眠唤醒流程说明.md - 完整的休眠唤醒流程说明
 */
int atbm_wow_resume(struct ieee80211_hw *hw)
{
#ifdef ATBM_SUPPORT_WOW
	struct atbm_common *hw_priv = hw->priv;
	struct atbm_vif *priv;
	int i, ret = 0;

	WARN_ON(!atomic_read(&hw_priv->num_vifs));

	/* Disable IRQ wake */
	hw_priv->sbus_ops->power_mgmt(hw_priv->sbus_priv, false);

	up(&hw_priv->scan.lock);

	/* Resume BH thread */
	WARN_ON(atbm_bh_resume(hw_priv));

	atbm_for_each_vif(hw_priv, priv, i) {

		if (!priv)
			continue;
		ret = __atbm_wow_resume(priv);
		if (ret)
			break;
	}

	wsm_unlock_tx(hw_priv);
	/* Unlock configuration mutex */
	//mutex_unlock(&hw_priv->conf_mutex);

	return ret;
#else
	return 0;
#endif
}
#ifdef ATBM_SUPPORT_WOW
static int __atbm_wow_resume(struct atbm_vif *priv)
{
	struct atbm_common *hw_priv = ABwifi_vifpriv_to_hwpriv(priv);
	struct atbm_pm_state_vif *pm_state_vif = &priv->pm_state_vif;
	struct atbm_suspend_state *state;
	int val32 = 0;
	
#ifdef MCAST_FWDING
        struct wsm_forwarding_offload fwdoffload = {
                .fwenable = 0x1,
                .flags = 0x0,
        };
#endif
	state = pm_state_vif->suspend_state;
	pm_state_vif->suspend_state = NULL;
	if (state->beacon_skipping) {
		wsm_set_beacon_wakeup_period(hw_priv, priv->beacon_int *
				priv->join_dtim_period >
				MAX_BEACON_SKIP_TIME_MS ? 1 :
				priv->join_dtim_period, 0, priv->if_id);
		state->beacon_skipping = false;
	}
		wsm_write_mib(hw_priv, WSM_MIB_ID_START_WOL,
					&val32, sizeof(val32), priv->if_id);


        if (priv->join_status == ATBM_APOLLO_JOIN_STATUS_AP)
                WARN_ON(wsm_set_keepalive_filter(priv, false));

#ifdef ATBM_APOLLO_SUSPEND_RESUME_FILTER_ENABLE
       /* Set Multicast Address Filter */
       if (priv->multicast_filter.numOfAddresses) {
               priv->multicast_filter.enable = 0;
               wsm_set_multicast_filter(hw_priv, &priv->multicast_filter, priv->if_id);
       }

       /* Set Enable Broadcast Address Filter */

       priv->broadcast_filter.action_mode = 0;
        if (priv->join_status == ATBM_APOLLO_JOIN_STATUS_AP)
                priv->broadcast_filter.address_mode = 0;

       atbm_set_macaddrfilter(hw_priv, priv, (u8 *)&priv->broadcast_filter);

#endif

#ifdef MCAST_FWDING
        if (priv->join_status == ATBM_APOLLO_JOIN_STATUS_AP)
                WARN_ON(wsm_set_forwarding_offlad(hw_priv, &fwdoffload,priv->if_id));
#endif

	/* Remove UDP port filter */
	wsm_set_udp_port_filter(hw_priv, &atbm_udp_port_filter_off,
				priv->if_id);

	/* Remove ethernet frame type filter */
	wsm_set_ether_type_filter(hw_priv, &atbm_ether_type_filter_off,
				  priv->if_id);

	/*wifi powersave disable*/
	priv->powersave_mode.pmMode = WSM_PSM_ACTIVE;
	atbm_set_pm(priv, &priv->powersave_mode);

#ifdef CONFIG_ATBM_SUPPORT_REKEY
    if(priv->vif->rekey_set){
        atbm_set_rekey_data(hw_priv->hw, priv->vif, false);
    }
#endif

	/* Free memory */
	atbm_kfree(state);

	return 0;
}
#endif
