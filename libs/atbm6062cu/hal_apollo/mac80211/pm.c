#include <net/atbm_mac80211.h>
#include <net/rtnetlink.h>

#include "ieee80211_i.h"
#include "mesh.h"
#include "driver-ops.h"
#if defined (ATBM_SUSPEND_REMOVE_INTERFACE) || defined (ATBM_SUPPORT_WOW)
/* return value indicates whether the driver should be further notified */
static bool ieee80211_quiesce(struct ieee80211_sub_if_data *sdata)
{
	switch (sdata->vif.type) {
	case NL80211_IFTYPE_STATION:
		ieee80211_sta_quiesce(sdata);
		return true;
#ifdef CONFIG_ATBM_SUPPORT_IBSS
	case NL80211_IFTYPE_ADHOC:
		ieee80211_ibss_quiesce(sdata);
		return true;
#endif
#ifdef CONFIG_MAC80211_ATBM_MESH
	case NL80211_IFTYPE_MESH_POINT:
		ieee80211_mesh_quiesce(sdata);
		return true;
#endif
	case NL80211_IFTYPE_AP_VLAN:
	case NL80211_IFTYPE_MONITOR:
		/* don't tell driver about this */
		return false;
	default:
		return true;
	}
}
#endif
static void ieee80211_suspend_sta_disconnect(struct ieee80211_sub_if_data *sdata)
{
	struct ieee80211_local *local = sdata->local;
	struct sta_info *sta;

	if(sdata->vif.type == NL80211_IFTYPE_STATION){
		if(!(sdata->flags & IEEE80211_SDATA_DISCONNECT_RESUME))
			ieee80211_connection_loss(&sdata->vif);
	}else if(sdata->vif.type == NL80211_IFTYPE_AP){	
		mutex_lock(&local->sta_mtx);
		list_for_each_entry(sta, &local->sta_list, list) {
			if ((sta->uploaded)&&(sta->sdata == sdata)) {				
				WARN_ON(ieee80211_rx_sta_cook_deauthen(sta)==false);
				WARN_ON(ieee80211_tx_sta_deauthen(sta)==false);		
			}
		}
		mutex_unlock(&local->sta_mtx);		
	}

	atbm_flush_workqueue(local->workqueue);

	drv_flush(local, sdata, false);
	sta_info_flush(local, sdata);
	synchronize_net();
}
/**
 * @brief mac80211 层的休眠处理函数
 * 
 * @details 负责停止所有活动、清理资源、调用驱动层 suspend。这是系统休眠流程中
 *          mac80211 层的入口函数，由 Linux PM 框架调用。
 * 
 * **主要步骤**:
 * 1. **检查互斥锁**: 确保没有正在进行的操作，如果锁已被占用，拒绝休眠
 * 2. **取消扫描**: 取消所有正在进行的扫描
 * 3. **停止所有接口工作**: 取消所有接口的 work，清理工作队列
 * 4. **停止聚合会话**: 如果支持 AMPDU，拆除所有 BA 会话
 * 5. **停止队列**: 停止所有 TX 队列
 * 6. **刷新数据包**: 同步网络并刷新所有接口的队列
 * 7. **设置 quiescing 标志**: 标记系统正在静默
 * 8. **刷新工作队列**: 确保所有工作完成
 * 9. **删除定时器**: 停止 STA 清理定时器
 * 10. **WOW 处理**: 如果支持 WOW，调用驱动层 suspend（即 `atbm_wow_suspend()`）
 * 
 * **线程上下文**:
 * - 调用上下文: Linux PM 框架（系统休眠流程）
 * - 可能阻塞: 是（等待工作完成、等待驱动层 suspend）
 * 
 * @param hw 指向 ieee80211_hw 结构体的指针，表示硬件抽象层
 * @param wowlan 指向 cfg80211_wowlan 结构体的指针，包含 WOW 配置信息
 *               （如果为 NULL，表示非 WOW 模式）
 * 
 * @return 0 成功，负数表示错误（-EBUSY 表示无法休眠）
 * 
 * @note 此函数有看门狗机制，如果 suspend 回调在几秒内未返回，会触发 BUG
 * @note 如果接口互斥锁已被占用，会拒绝休眠并返回 -EBUSY
 * @note 在 WOW 模式下，会调用驱动层的 `atbm_wow_suspend()` 进行 WOW 配置
 * 
 * @see atbm_wow_suspend() - 驱动层 WOW suspend 函数
 * @see doc/休眠唤醒流程说明.md - 完整的休眠唤醒流程说明
 */
int __ieee80211_suspend(struct ieee80211_hw *hw, struct cfg80211_wowlan *wowlan)
{
	struct ieee80211_local *local = hw_to_local(hw);
	struct ieee80211_sub_if_data *sdata;
	struct sta_info *sta;

	/* PM code has a watchdog to trigger a BUG when
	 * suspend callback is not returning in several seconds.
	 * Some WLAN hardware has longer timeouts for non-interruptible
	 * configuration-related operations, leading to the watchdog
	 * timeout while ieee80211_scan_cancel is waiting on the mutex.
	 *
	 * The code below checks if interface mutex is already held
	 * and rejects suspend if there is a possibility of locking.
	 *
	 * It's a bit racy, but handles most of cases.
	 */
	/* 步骤 1: 检查接口互斥锁
	 * 尝试获取接口互斥锁，如果锁已被占用，说明有其他操作正在进行，
	 * 此时拒绝休眠以避免死锁。这是一个竞态检查，但能处理大部分情况。
	 */
	if (mutex_trylock(&local->mtx))
		mutex_unlock(&local->mtx);
	else {
		atbm_printk_warn("Suspend when operation is in progress. Suspend aborted.\n");
		return -EBUSY;
	}

	/* 步骤 2: 检查 open_count（WOW 设置前提条件 1）
	 * 如果 open_count 为 0，说明没有任何接口处于打开状态，
	 * 此时直接跳到 suspend 标签，跳过后续所有处理（包括 WOW 设置）。
	 * 只有当 open_count > 0 时，才会继续执行后续的 WOW 设置流程。
	 */
	if (!local->open_count)
		goto suspend;

	/* 步骤 3: 取消所有正在进行的扫描
	 * 在休眠前必须取消所有扫描操作，避免扫描操作阻塞休眠流程。
	 */
	ieee80211_scan_cancel(local);
	
	/* 步骤 4: 停止所有接口工作
	 * 遍历所有接口，清理每个接口的工作队列和待处理操作。
	 */
	list_for_each_entry(sdata, &local->interfaces, list) {
		/* 取消接口的 work，等待其完成 */
		atbm_cancel_work_sync(&sdata->work);
	
		/* 如果接口未运行，跳过后续处理 */
		if (!ieee80211_sdata_running(sdata))
			continue;

		/* 处理待处理的扫描请求
		 * 如果有待处理的扫描请求且当前接口是扫描接口，
		 * 将其恢复为当前扫描请求并取消扫描。
		 */
		if(local->pending_scan_sdata&&(local->pending_scan_sdata == sdata))
		{
			local->scan_sdata = local->pending_scan_sdata;
			local->scan_req = local->pending_scan_req;
			local->pending_scan_sdata = NULL;
			local->pending_scan_req = NULL;
			ieee80211_scan_cancel(local);
		}
		
		/* 清理接口的所有工作项 */
		ieee80211_work_purge(sdata,NULL,IEEE80211_WORK_MAX,true);
#ifdef CONFIG_ATBM_SUPPORT_P2P
		/* 如果支持 P2P，清理 ROC（Remain On Channel）请求 */
		ieee80211_roc_purge(sdata);
#endif
#ifdef ATBM_SUPPORT_WOW
		/* 如果是非 WOW 模式（wowlan == NULL），断开 STA 连接或清理 AP 的 STA */
		if(wowlan == NULL)
#endif
		{
			ieee80211_suspend_sta_disconnect(sdata);
		}
	}
	/* 步骤 5: 停止聚合会话（如果支持 AMPDU）
	 * 如果硬件支持 AMPDU 聚合，需要拆除所有 BA（Block Ack）会话。
	 * 遍历所有 STA，设置 BLOCK_BA 标志并拆除所有 BA 会话。
	 */
	if (hw->flags & IEEE80211_HW_AMPDU_AGGREGATION) {
		mutex_lock(&local->sta_mtx);
		list_for_each_entry(sta, &local->sta_list, list) {
			set_sta_flag(sta, WLAN_STA_BLOCK_BA);
			ieee80211_sta_tear_down_BA_sessions(sta, true);
		}
		mutex_unlock(&local->sta_mtx);
	}

	/* 步骤 6: 停止所有 TX 队列
	 * 停止所有发送队列，防止新的数据包进入队列。
	 */
	ieee80211_stop_queues_by_reason(hw,
			IEEE80211_QUEUE_STOP_REASON_SUSPEND);

	/* flush out all packets */
	/* 步骤 7: 刷新所有数据包
	 * 同步网络操作，确保所有网络操作完成，
	 * 然后刷新所有接口的队列，清空待发送的数据包。
	 */
	synchronize_net();
	list_for_each_entry(sdata, &local->interfaces, list)
		drv_flush(local, sdata, false);

	/* 步骤 8: 设置 quiescing 标志
	 * 标记系统正在静默状态，所有定时器应该停止。
	 * 使用内存屏障确保 quiescing 标志对所有 CPU 可见。
	 */
	local->quiescing = true;
	/* make quiescing visible to timers everywhere */
	mb();

	/* 步骤 9: 刷新工作队列
	 * 确保所有工作队列中的工作项都已完成。
	 */
	atbm_flush_workqueue(local->workqueue);

	/* Don't try to run timers while suspended. */
	/* 步骤 10: 删除定时器
	 * 停止 STA 清理定时器，避免在休眠期间运行定时器。
	 */
	atbm_del_timer_sync(&local->sta_cleanup);
	
	/* 步骤 11: WOW 设置前提条件检查（WOW 设置前提条件 2）
	 * WOW 的设置需要同时满足以下条件：
	 * 1. wowlan 参数不为 NULL（系统要求启用 WOW）
	 * 2. local->open_count > 0（至少有一个接口处于打开状态）
	 * 如果任一条件不满足，local->wowlan 将被设置为 false，不会执行 WOW 休眠流程。
	 */
	local->wowlan = wowlan && local->open_count;
	atbm_printk_pm( "enable wowlan(%d)\n",local->wowlan);
#ifndef ATBM_SUPPORT_WOW
	/* 如果未编译支持 WOW，强制禁用 WOW */
	local->wowlan = 0;
#endif
#ifdef ATBM_SUPPORT_WOW
	/* 步骤 12: WOW 处理
	 * 如果 local->wowlan == true，说明满足 WOW 设置的前提条件，执行 WOW 休眠流程。
	 */
	if (local->wowlan) {
		/* 调用驱动层的 suspend 函数（即 atbm_wow_suspend()）进行 WOW 配置 */
		int err = drv_suspend(local, wowlan);
		if (err < 0) {
			/* WOW suspend 失败，恢复状态并返回错误 */
			local->quiescing = false;
			ieee80211_wake_queues_by_reason(hw,
					IEEE80211_QUEUE_STOP_REASON_SUSPEND);
			return err;
		} else if (err > 0) {
			/* WOW suspend 返回特殊值（通常为 1），表示驱动层不支持 WOW，
			 * 禁用 WOW 标志，继续执行非 WOW 模式的休眠流程。
			 */
			WARN_ON(err != 1);
			local->wowlan = false;
		} else {
			/* WOW suspend 成功（err == 0），取消所有接口的 work 并静默接口 */
			list_for_each_entry(sdata, &local->interfaces, list) {
				atbm_cancel_work_sync(&sdata->work);
				ieee80211_quiesce(sdata);
			}
			goto suspend;
		}
		/* WOW suspend 成功但需要额外处理，取消所有接口的 work 后跳转到 suspend */
		list_for_each_entry(sdata, &local->interfaces, list) {
			atbm_cancel_work_sync(&sdata->work);
		}
		goto suspend;
	}
#endif
#ifdef ATBM_SUSPEND_REMOVE_INTERFACE
	/* 非 WOW 模式：休眠时移除接口的处理流程
	 * 此模式下，在休眠时会完全移除所有接口，唤醒时重新添加。
	 */
	/* 禁用所有接口的密钥 */
	#pragma message("Suspend Remove Interface")
	list_for_each_entry(sdata, &local->interfaces, list)
		ieee80211_disable_keys(sdata);

	/* tear down aggregation sessions and remove STAs */
	/* 拆除聚合会话并移除所有 STA
	 * 遍历所有 STA，如果 STA 已上传到硬件，则从硬件移除。
	 */
	mutex_lock(&local->sta_mtx);
	list_for_each_entry(sta, &local->sta_list, list) {
		if (sta->uploaded) {
			sdata = sta->sdata;
			/* 如果是 AP_VLAN 类型，需要找到对应的主 AP 接口 */
			if (sdata->vif.type == NL80211_IFTYPE_AP_VLAN)
				sdata = container_of(sdata->bss,
					     struct ieee80211_sub_if_data,
					     u.ap);

			drv_sta_remove(local, sdata, &sta->sta);
		}

		mesh_plink_quiesce(sta);
	}
	mutex_unlock(&local->sta_mtx);

	/* 移除所有接口
	 * 遍历所有接口，静默接口并禁用 Beacon，然后从驱动层移除接口。
	 */
	list_for_each_entry(sdata, &local->interfaces, list) {
		atbm_cancel_work_sync(&sdata->work);

		if (!ieee80211_quiesce(sdata))
			continue;

		if (!ieee80211_sdata_running(sdata))
			continue;

		/* 禁用 Beacon */
		ieee80211_bss_info_change_notify(sdata,
			BSS_CHANGED_BEACON_ENABLED);

		drv_remove_interface(local, &sdata->vif);
	}

	/* 停止硬件 - 这必须停止 RX
	 * 如果 open_count > 0，停止硬件设备，停止接收数据包。
	 */
	if (local->open_count)
		ieee80211_stop_device(local);
#else
	/* 非 WOW 模式：保持接口的处理流程
	 * 此模式下，在休眠时保持接口存在，但会停止硬件。
	 */
	if(local->wowlan == 0){
		int err = 0;
		/* 再次清理所有接口的工作项 */
		list_for_each_entry(sdata, &local->interfaces, list) {
			atbm_cancel_work_sync(&sdata->work);
		
			if (!ieee80211_sdata_running(sdata))
				continue;
			ieee80211_work_purge(sdata,NULL,IEEE80211_WORK_MAX,true);
#ifdef CONFIG_ATBM_SUPPORT_P2P
			ieee80211_roc_purge(sdata);
		#endif
		}
		/* 再次取消扫描，确保没有扫描在进行 */
		ieee80211_scan_cancel(local);
		/* 调用驱动层的 suspend 函数（非 WOW 模式，wowlan 参数为 NULL） */
		err = drv_suspend(local, NULL);
	}
#endif
 suspend:
	/* 步骤 13: 设置 suspended 标志
	 * 标记系统已进入休眠状态。
	 * 使用内存屏障确保 suspended 标志在 quiescing 标志清除前对所有 CPU 可见。
	 */
	local->suspended = true;
	/* need suspended to be visible before quiescing is false */
	barrier();
	/* 清除 quiescing 标志，表示静默状态结束 */
	local->quiescing = false;
	return 0;
}

/*
 * __ieee80211_resume() is a static inline which just calls
 * ieee80211_reconfig(), which is also needed for hardware
 * hang/firmware failure/etc. recovery.
 */
