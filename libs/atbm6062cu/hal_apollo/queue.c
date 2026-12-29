/*
 * O(1) TX queue with built-in allocator for altobeam APOLLO drivers
 * *
 * Copyright (c) 2016, altobeam
 * Author:
 *
 * Based on apollo code
 * Copyright (c) 2010, ST-Ericsson
 * Author: Dmitry Tarnyagin <dmitry.tarnyagin@stericsson.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <net/atbm_mac80211.h>
#include <linux/sched.h>
#include "apollo.h"
#include "queue.h"
#include "debug.h"

/* private */ struct atbm_queue_item
{
	struct list_head	head;
	struct sk_buff		*skb;
	u32			packetID;
	unsigned long		queue_timestamp;
	unsigned long		xmit_timestamp;
	struct atbm_txpriv	txpriv;
	u8			generation;
};


#ifndef ATBM_WIFI_QUEUE_LOCK_BUG
static inline void __atbm_queue_lock(struct atbm_queue *queue)
{
	struct atbm_queue_stats *stats = queue->stats;
	if (queue->tx_locked_cnt++ == 0) {
		ieee80211_stop_queue(stats->hw_priv->hw, queue->queue_id);
	}
}

static inline void __atbm_queue_unlock(struct atbm_queue *queue)
{
	struct atbm_queue_stats *stats = queue->stats;
	BUG_ON(!queue->tx_locked_cnt);
	if (--queue->tx_locked_cnt == 0) {
		ieee80211_wake_queue(stats->hw_priv->hw, queue->queue_id);
	}
}
#else
static inline void __atbm_queue_lock(struct atbm_queue *queue,u8 if_id)
{
	struct atbm_queue_stats *stats = queue->stats;
	if (queue->tx_locked_cnt[if_id]++ == 0){
		ieee80211_stop_queue(stats->hw_priv->hw, queue->queue_id+4*if_id);
	}else{
		BUG_ON(ieee80211_queue_stopped(stats->hw_priv->hw,queue->queue_id+4*if_id) == 0);
	}
}

static inline void __atbm_queue_unlock(struct atbm_queue *queue,u8 if_id)
{
	struct atbm_queue_stats *stats = queue->stats;
	BUG_ON(!queue->tx_locked_cnt[if_id]);
	if (--queue->tx_locked_cnt[if_id] == 0){
		ieee80211_wake_queue(stats->hw_priv->hw, queue->queue_id+4*if_id);
	}
}
#endif
/**
 * @brief 解析数据包ID
 * 
 * @details 从32位的packetID中解析出各个字段，包括队列代次、队列ID、项代次、项ID、接口ID、链路ID。
 *          用于根据packetID定位队列项。
 * 
 * **packetID结构**（32位）:
 * - bit 0-7: item_id（队列项索引，0-255）
 * - bit 8-15: item_generation（项代次，0-255）
 * - bit 16-19: queue_id（队列ID，0-15）
 * - bit 20-22: if_id（接口ID，0-7）
 * - bit 23-27: link_id（链路ID，0-31）
 * - bit 28-31: queue_generation（队列代次，0-15）
 * 
 * @param packetID 32位数据包ID
 * @param queue_generation 指向u8变量的指针，用于返回队列代次（输出）
 * @param queue_id 指向u8变量的指针，用于返回队列ID（输出）
 * @param item_generation 指向u8变量的指针，用于返回项代次（输出）
 * @param item_id 指向u8变量的指针，用于返回项ID（输出）
 * @param if_id 指向u8变量的指针，用于返回接口ID（输出）
 * @param link_id 指向u8变量的指针，用于返回链路ID（输出）
 * 
 * @note 该函数用于从packetID中提取各个字段
 * @note packetID用于唯一标识队列中的数据包
 */
static inline void atbm_queue_parse_id(u32 packetID, u8 *queue_generation,
						u8 *queue_id,
						u8 *item_generation,
						u8 *item_id,
						u8 *if_id,
						u8 *link_id)
{
	*item_id		= (packetID >>  0) & 0xFF;
	*item_generation	= (packetID >>  8) & 0xFF;
	*queue_id		= (packetID >> 16) & 0xF;
	*if_id			= (packetID >> 20) & 0x7;
	*link_id		= (packetID >> 23) & 0x1F;
	*queue_generation	= (packetID >> 28) & 0xF;
}

/**
 * @brief 生成数据包ID
 * 
 * @details 根据各个字段生成32位的packetID，用于唯一标识队列中的数据包。
 *          packetID包含队列代次、队列ID、项代次、项ID、接口ID、链路ID等信息。
 * 
 * **packetID结构**（32位）:
 * - bit 0-7: item_id（队列项索引，0-255）
 * - bit 8-15: item_generation（项代次，0-255）
 * - bit 16-19: queue_id（队列ID，0-15）
 * - bit 20-22: if_id（接口ID，0-7）
 * - bit 23-27: link_id（链路ID，0-31）
 * - bit 28-31: queue_generation（队列代次，0-15）
 * 
 * **代次机制**:
 * - queue_generation: 队列代次，每次清空队列时增加，用于防止使用已清空队列项的packetID
 * - item_generation: 项代次，每次重新入队或移除时增加，用于防止重复处理
 * 
 * @param queue_generation 队列代次（0-15）
 * @param queue_id 队列ID（0-15）
 * @param item_generation 项代次（0-255）
 * @param item_id 项ID（队列项索引，0-255）
 * @param if_id 接口ID（0-7）
 * @param link_id 链路ID（0-31）
 * 
 * @return u32 32位数据包ID
 * 
 * @note 该函数用于生成packetID，用于唯一标识队列中的数据包
 * @note packetID用于后续的队列操作（get、remove、requeue等）
 * @note 代次机制用于防止使用已清空或已处理的队列项
 */
static inline u32 atbm_queue_make_packet_id(u8 queue_generation, u8 queue_id,
						u8 item_generation, u8 item_id,
						u8 if_id, u8 link_id)
{
	/*TODO:COMBO: Add interfaceID to the packetID */
	return ((u32)item_id << 0) |
		((u32)item_generation << 8) |
		((u32)queue_id << 16) |
		((u32)if_id << 20) |
		((u32)link_id << 23) |
		((u32)queue_generation << 28);
}

static void atbm_queue_post_gc(struct atbm_queue_stats *stats,
				 struct list_head *gc_list)
{
	struct atbm_queue_item *item;

	while (!list_empty(gc_list)) {
		item = list_first_entry(
			gc_list, struct atbm_queue_item, head);
		list_del(&item->head);
		stats->skb_dtor(stats->hw_priv, item->skb, &item->txpriv);
		atbm_kfree(item);
	}
}

/**
 * @brief 注册队列项到垃圾回收列表
 * 
 * @details 将队列项复制到新分配的内存，并添加到gc_list。
 * 注意：分配的内存将由 atbm_queue_post_gc() 统一释放，不要单独释放。
 */
static void atbm_queue_register_post_gc(struct list_head *gc_list,
				     struct atbm_queue_item *item)
{
	struct atbm_queue_item *gc_item;
	gc_item = atbm_kmalloc(sizeof(struct atbm_queue_item),
			GFP_ATOMIC);
	BUG_ON(!gc_item);
	memcpy(gc_item, item, sizeof(struct atbm_queue_item));
	list_add_tail(&gc_item->head, gc_list);
	/* gc_item will be freed by atbm_queue_post_gc() */
}
#ifndef	ATBM_WIFI_QUEUE_LOCK_BUG

static void __atbm_queue_gc(struct atbm_queue *queue,
			      struct list_head *head,
			      bool unlock)
{
	struct atbm_queue_stats *stats = queue->stats;
	struct atbm_queue_item *item = NULL;
	struct atbm_vif *priv;
	int if_id;
	bool wakeup_stats = false;

	while (!list_empty(&queue->queue)) {
		struct atbm_txpriv *txpriv;
		item = list_first_entry(
			&queue->queue, struct atbm_queue_item, head);
		if (jiffies - item->queue_timestamp < queue->ttl)
			break;

		txpriv = &item->txpriv;
		if_id = txpriv->if_id;
		--queue->num_queued;
		--queue->num_queued_vif[if_id];
		--queue->link_map_cache[if_id][txpriv->link_id];
		spin_lock_bh(&stats->lock);
		--stats->num_queued[if_id];
		if (!--stats->link_map_cache[if_id][txpriv->link_id])
			wakeup_stats = true;
		spin_unlock_bh(&stats->lock);
		priv = ABwifi_hwpriv_to_vifpriv(stats->hw_priv, if_id);
		if (priv) {
			atbm_debug_tx_ttl(priv);
			atbm_priv_vif_list_read_unlock(&priv->vif_lock);
		}
		atbm_queue_register_post_gc(head, item);
		item->skb = NULL;
		list_move_tail(&item->head, &queue->free_pool);
	}

	if (wakeup_stats)
		wake_up(&stats->wait_link_id_empty);

	if (queue->overfull) {
		if (queue->num_queued <= (queue->capacity/2)) {
			queue->overfull = false;
			if (unlock)
				__atbm_queue_unlock(queue);
		} else if (item) {
			unsigned long tmo = item->queue_timestamp + queue->ttl;
			atbm_mod_timer(&queue->gc, tmo);
			#ifdef CONFIG_PM
			atbm_pm_stay_awake(&stats->hw_priv->pm_state,
					tmo - jiffies);
			#endif
		}
	}
}

static void atbm_queue_gc(unsigned long arg)
{
	LIST_HEAD(list);
	struct atbm_queue *queue =
		(struct atbm_queue *)arg;

	spin_lock_bh(&queue->lock);
	__atbm_queue_gc(queue, &list, true);
	spin_unlock_bh(&queue->lock);
	atbm_queue_post_gc(queue->stats, &list);
}
#else
static void __atbm_queue_gc(struct atbm_queue *queue,
			      struct list_head *head,
			      bool unlock,u8 if_id_clear)
{
	struct atbm_queue_stats *stats = queue->stats;
	struct atbm_queue_item *item = NULL;
	struct list_head *pos, *nx;
	struct atbm_vif *priv;
	int if_id;
	bool wakeup_stats = false;
	struct atbm_txpriv *txpriv;
	int loop = 0;
	
	//list_for_each_entry_safe(item, tmp_item, &queue->queue, head) {
	list_for_each_safe(pos,nx,&queue->queue){
	
		item = list_entry(pos,struct atbm_queue_item, head);
		txpriv = &item->txpriv;
		if_id = txpriv->if_id;
		BUG_ON(++loop > 300);
		if(if_id != if_id_clear){
			item = NULL;
			continue;
		}

		if (jiffies - item->queue_timestamp < queue->ttl)
			break;

		--queue->num_queued;
		--queue->num_queued_vif[if_id];
		--queue->link_map_cache[if_id][txpriv->link_id];
		spin_lock_bh(&stats->lock);
		--stats->num_queued[if_id];
		if (!--stats->link_map_cache[if_id][txpriv->link_id])
			wakeup_stats = true;
		spin_unlock_bh(&stats->lock);
		priv = ABwifi_hwpriv_to_vifpriv(stats->hw_priv, if_id);
		if (priv) {
			atbm_debug_tx_ttl(priv);
			atbm_priv_vif_list_read_unlock(&priv->vif_lock);
		}
		atbm_queue_register_post_gc(head, item);
		item->skb = NULL;
		list_move_tail(&item->head, &queue->free_pool);
		item = NULL;
	}
	
	if (wakeup_stats)
		wake_up(&stats->wait_link_id_empty);

	if (queue->overfull[if_id_clear]) {
		u32 capacity = 0;
		priv = __ABwifi_hwpriv_to_vifpriv(stats->hw_priv,if_id_clear);
		if(priv)
			capacity = priv->queue_cap*2/3;
		else
			capacity = queue->capacity/4;
		
		if (queue->num_queued_vif[if_id_clear] <= capacity) {
			queue->overfull[if_id_clear] = false;
			if (unlock){
				__atbm_queue_unlock(queue,if_id_clear);
			}
		} else if (item) {
			if(item->txpriv.if_id == if_id_clear){
				unsigned long tmo = item->queue_timestamp + queue->ttl;
				atbm_mod_timer(&queue->gc[if_id_clear], tmo);
				#ifdef CONFIG_PM
				atbm_pm_stay_awake(&stats->hw_priv->pm_state,
						tmo - jiffies);
				#endif
			}else {				
				atbm_printk_err("%s:if_id[%d],id_clear[%d],queued[%d]\n",__func__,item->txpriv.if_id,if_id_clear,queue->num_queued_vif[if_id_clear]);
			}
		}
	}
}

static void atbm_queue_gc(unsigned long arg)
{
	LIST_HEAD(list);
	u8 *pif_id = (u8*)arg;
	u8 if_id = *pif_id;
	u8 *timer_to_if_id = pif_id - if_id;
	struct atbm_queue *queue = container_of(timer_to_if_id, struct atbm_queue,
						 timer_to_if_id[0]);
	spin_lock_bh(&queue->lock);
	__atbm_queue_gc(queue, &list, true,if_id);
	spin_unlock_bh(&queue->lock);
	atbm_queue_post_gc(queue->stats, &list);
}
#endif
/**
 * @brief 初始化队列统计结构
 * 
 * @details 初始化队列统计结构体，包括分配链路映射缓存、初始化锁和等待队列。
 *          队列统计结构用于跟踪所有队列的状态，包括每个接口和链路的队列数量。
 * 
 * **初始化内容**:
 * 1. **清零结构体**: 使用 `memset()` 清零整个结构体
 * 2. **设置参数**: 
 *    - `map_capacity`: 链路映射容量（通常为50）
 *    - `skb_dtor`: SKB析构函数指针
 *    - `hw_priv`: 硬件私有数据指针
 * 3. **初始化锁**: 初始化自旋锁 `lock`
 * 4. **初始化等待队列**: 初始化 `wait_link_id_empty` 等待队列
 * 5. **分配链路映射缓存**: 为每个接口（最多ATBM_WIFI_MAX_VIFS个）分配链路映射缓存
 *    - 每个缓存大小为 `sizeof(int[50])`，用于跟踪每个链路的队列数量
 * 
 * **错误处理**:
 * - 如果分配失败，会清理已分配的缓存并返回 `-ENOMEM`
 * 
 * @param stats 指向atbm_queue_stats结构体的指针，表示队列统计结构
 * @param map_capacity 链路映射容量（通常为50）
 * @param skb_dtor SKB析构函数指针，用于释放SKB
 * @param hw_priv 指向atbm_common结构体的指针，表示硬件私有数据
 * 
 * @return int 成功返回0，失败返回-ENOMEM
 * 
 * @note 该函数在驱动初始化时调用（`atbm_init_common()`）
 * @note 链路映射缓存用于跟踪每个接口和链路的队列数量
 * @note 如果分配失败，会清理已分配的缓存
 */
int atbm_queue_stats_init(struct atbm_queue_stats *stats,
			    size_t map_capacity,
			    atbm_queue_skb_dtor_t skb_dtor,
			    struct atbm_common *hw_priv)
{
	int i;
	memset(stats, 0, sizeof(struct atbm_queue_stats));
	stats->map_capacity = map_capacity;
	stats->skb_dtor = skb_dtor;
	stats->hw_priv = hw_priv;
	spin_lock_init(&stats->lock);
	init_waitqueue_head(&stats->wait_link_id_empty);
	for (i = 0; i < ATBM_WIFI_MAX_VIFS; i++) {
		stats->link_map_cache[i] = atbm_kzalloc(sizeof(int[50]),
			GFP_KERNEL);//make sure the size is enough
		if (!stats->link_map_cache[i]) {
			for (; i >= 0; i--)
				atbm_kfree(stats->link_map_cache[i]);
			return -ENOMEM;
		}
	}

	return 0;
}

/**
 * @brief 初始化TX队列
 * 
 * @details 初始化一个TX队列，包括分配队列项池、初始化链表、设置定时器等。
 *          每个队列对应一个WMM优先级（VO、VI、BE、BK），用于管理该优先级的数据包。
 * 
 * **初始化内容**:
 * 1. **清零结构体**: 使用 `memset()` 清零整个队列结构体
 * 2. **设置基本参数**:
 *    - `stats`: 队列统计结构指针
 *    - `capacity`: 队列容量（最大队列项数）
 *    - `queue_id`: 队列ID（0-3，对应4个WMM队列）
 *    - `ttl`: 队列项生存时间（Time To Live）
 * 3. **初始化链表**:
 *    - `queue`: 待发送队列（已入队但未发送的数据包）
 *    - `pending`: 发送中队列（已发送但未确认的数据包）
 *    - `free_pool`: 空闲池（可用的队列项）
 * 4. **初始化锁**: 初始化队列自旋锁
 * 5. **初始化垃圾回收定时器**:
 *    - 如果未启用 `ATBM_WIFI_QUEUE_LOCK_BUG`：使用单个定时器
 *    - 如果启用 `ATBM_WIFI_QUEUE_LOCK_BUG`：为每个接口分配一个定时器
 * 6. **分配队列项池**: 分配 `capacity` 个队列项的内存
 * 7. **分配链路映射缓存**: 为每个接口分配链路映射缓存（用于跟踪每个链路的队列数量）
 * 8. **初始化空闲池**: 将所有队列项添加到空闲池
 * 
 * **队列状态**:
 * - `queue`: 待发送的数据包列表
 * - `pending`: 已发送但等待确认的数据包列表
 * - `free_pool`: 可用的队列项列表
 * 
 * **错误处理**:
 * - 如果队列项池分配失败，返回 `-ENOMEM`
 * - 如果链路映射缓存分配失败，清理已分配的资源并返回 `-ENOMEM`
 * 
 * @param queue 指向atbm_queue结构体的指针，表示要初始化的队列
 * @param stats 指向atbm_queue_stats结构体的指针，表示队列统计结构
 * @param queue_id 队列ID（0-3，对应VO、VI、BE、BK）
 * @param capacity 队列容量（最大队列项数）
 * @param ttl 队列项生存时间（jiffies）
 * 
 * @return int 成功返回0，失败返回-ENOMEM
 * 
 * @note 该函数在驱动初始化时调用（`atbm_init_common()`）
 * @note 每个队列对应一个WMM优先级，用于QoS管理
 * @note 队列项池是预分配的，避免运行时分配内存
 * @note 垃圾回收定时器用于清理超时的队列项
 */
int atbm_queue_init(struct atbm_queue *queue,
		      struct atbm_queue_stats *stats,
		      u8 queue_id,
		      size_t capacity,
		      unsigned long ttl)
{
	int i;

	memset(queue, 0, sizeof(struct atbm_queue));
	queue->stats = stats;
	queue->capacity = capacity;
	queue->queue_id = queue_id;
	queue->ttl = ttl;
	INIT_LIST_HEAD(&queue->queue);
	INIT_LIST_HEAD(&queue->pending);
	INIT_LIST_HEAD(&queue->free_pool);
	spin_lock_init(&queue->lock);
#ifndef	ATBM_WIFI_QUEUE_LOCK_BUG
	atbm_init_timer(&queue->gc);
	queue->gc.data = (unsigned long)queue;
	queue->gc.function = atbm_queue_gc;
#else
	for(i = 0;i<ATBM_WIFI_MAX_VIFS;i++){
		atbm_init_timer(&queue->gc[i]);
		queue->timer_to_if_id[i]=i;
		queue->gc[i].data = (unsigned long)(&queue->timer_to_if_id[i]);
		queue->gc[i].function = atbm_queue_gc;
	}
#endif
	queue->pool = atbm_kzalloc(sizeof(struct atbm_queue_item) * capacity,
			GFP_KERNEL);
	if (!queue->pool)
		return -ENOMEM;

	for (i = 0; i < ATBM_WIFI_MAX_VIFS; i++) {
		queue->link_map_cache[i] =
				atbm_kzalloc(sizeof(int[50]),
			GFP_KERNEL);//make sure the size is enough
		if (!queue->link_map_cache[i]) {
			for (; i >= 0; i--)
				atbm_kfree(queue->link_map_cache[i]);
			atbm_kfree(queue->pool);
			queue->pool = NULL;
			return -ENOMEM;
		}
	}

	for (i = 0; i < capacity; ++i)
		list_add_tail(&queue->pool[i].head, &queue->free_pool);

	return 0;
}

/**
 * @brief 清空队列
 * 
 * @details 清空指定接口的队列，移除所有待发送和发送中的数据包。
 *          可以清空单个接口的队列，也可以清空所有接口的队列。
 * 
 * **处理流程**:
 * 1. **增加队列代次**: 增加 `queue->generation`，使旧的packetID失效
 * 2. **清空pending队列**: 遍历pending队列，移除指定接口的数据包
 * 3. **清空queue队列**: 遍历queue队列，移除指定接口的数据包
 * 4. **更新统计信息**: 更新队列统计和链路映射缓存
 * 5. **解锁队列**: 如果队列已满，解锁队列
 * 6. **垃圾回收**: 调用 `atbm_queue_post_gc()` 释放SKB
 * 7. **唤醒等待队列**: 唤醒等待链路ID为空的等待队列
 * 
 * **接口ID说明**:
 * - `if_id == ATBM_WIFI_ALL_IFS`: 清空所有接口的队列
 * - `if_id >= 0`: 只清空指定接口的队列
 * 
 * **队列代次机制**:
 * - 每次清空队列时，`queue->generation` 会增加
 * - 旧的packetID会因为代次不匹配而失效
 * - 用于防止使用已清空队列项的packetID
 * 
 * @param queue 指向atbm_queue结构体的指针，表示要清空的队列
 * @param if_id 接口ID（ATBM_WIFI_ALL_IFS表示所有接口，>=0表示指定接口）
 * 
 * @return int 成功返回0
 * 
 * @note 该函数在接口移除、断开连接、驱动卸载时调用
 * @note 函数会释放所有SKB，调用skb_dtor回调函数
 * @note 如果队列已满，清空后会解锁队列
 * @note 队列代次机制用于防止使用已清空队列项的packetID
 */
/* TODO:COMBO: Flush only a particular interface specific parts */
int atbm_queue_clear(struct atbm_queue *queue, int if_id)
{
	int i, cnt, iter;
	struct atbm_queue_stats *stats = queue->stats;
	struct atbm_queue_item *item = NULL,*pitem=NULL;
	LIST_HEAD(gc_list);

	cnt = 0;
	spin_lock_bh(&queue->lock);
	queue->generation++;
	queue->generation &= 0xf;
	
	list_for_each_entry_safe(item, pitem,&queue->pending, head){
		if(ATBM_WIFI_ALL_IFS == if_id || item->txpriv.if_id == if_id){
			atbm_queue_register_post_gc(&gc_list, item);
			item->skb = NULL;
			list_move_tail(&item->head, &queue->free_pool);
			cnt++;
		}
	}
	WARN_ON(cnt > queue->num_pending);
	queue->num_pending -= cnt;

	list_for_each_entry_safe(item, pitem,&queue->queue, head){
		if(ATBM_WIFI_ALL_IFS == if_id || item->txpriv.if_id == if_id){
			atbm_queue_register_post_gc(&gc_list, item);
			item->skb = NULL;
			list_move_tail(&item->head, &queue->free_pool);
			cnt++;
		}
	}
	BUG_ON(cnt > queue->num_queued);
	queue->num_queued -= cnt;
	
	if (ATBM_WIFI_ALL_IFS != if_id) {
		queue->num_queued_vif[if_id] = 0;
		queue->num_pending_vif[if_id] = 0;
	} else {
		for (iter = 0; iter < ATBM_WIFI_MAX_VIFS; iter++) {
			queue->num_queued_vif[iter] = 0;
			queue->num_pending_vif[iter] = 0;
		}
	}
	spin_lock_bh(&stats->lock);
	if (ATBM_WIFI_ALL_IFS != if_id) {
		for (i = 0; i < stats->map_capacity; ++i) {
			stats->num_queued[if_id] -=
				queue->link_map_cache[if_id][i];
			stats->link_map_cache[if_id][i] -=
				queue->link_map_cache[if_id][i];
			queue->link_map_cache[if_id][i] = 0;
		}
	} else {
		for (iter = 0; iter < ATBM_WIFI_MAX_VIFS; iter++) {
			for (i = 0; i < stats->map_capacity; ++i) {
				stats->num_queued[iter] -=
					queue->link_map_cache[iter][i];
				stats->link_map_cache[iter][i] -=
					queue->link_map_cache[iter][i];
				queue->link_map_cache[iter][i] = 0;
			}
		}
	}
	spin_unlock_bh(&stats->lock);
#ifndef	ATBM_WIFI_QUEUE_LOCK_BUG
	if (unlikely(queue->overfull)) {
		queue->overfull = false;
		__atbm_queue_unlock(queue);
	}
#else
	if(ATBM_WIFI_ALL_IFS == if_id){
		for(i = 0;i<ATBM_WIFI_MAX_VIFS;i++)
			if(unlikely(queue->overfull[i])){
				queue->overfull[i] = false;
				__atbm_queue_unlock(queue,i);
			}
	}else if(unlikely(queue->overfull[if_id])){
		queue->overfull[if_id] = false;
		__atbm_queue_unlock(queue,if_id);
	}
#endif
	spin_unlock_bh(&queue->lock);
	atbm_queue_post_gc(stats, &gc_list);
	wake_up(&stats->wait_link_id_empty);
	return 0;
}

/**
 * @brief 去初始化队列统计结构
 * 
 * @details 释放队列统计结构体分配的资源，包括链路映射缓存。
 *          该函数在驱动卸载时调用，用于清理资源。
 * 
 * **清理内容**:
 * - 释放所有接口的链路映射缓存
 * - 将缓存指针设置为NULL
 * 
 * @param stats 指向atbm_queue_stats结构体的指针，表示要清理的队列统计结构
 * 
 * @note 该函数在驱动卸载时调用（`atbm_unregister_common()`）
 * @note 函数会释放所有分配的内存资源
 */
void atbm_queue_stats_deinit(struct atbm_queue_stats *stats)
{
	int i;

	for (i = 0; i < ATBM_WIFI_MAX_VIFS ; i++) {
		atbm_kfree(stats->link_map_cache[i]);
		stats->link_map_cache[i] = NULL;
	}
}

/**
 * @brief 去初始化TX队列
 * 
 * @details 清理TX队列的所有资源，包括清空队列、删除定时器、释放内存等。
 *          该函数在驱动卸载时调用，用于清理资源。
 * 
 * **清理流程**:
 * 1. **清空队列**: 调用 `atbm_queue_clear()` 清空所有接口的队列
 * 2. **删除定时器**: 
 *    - 如果未启用 `ATBM_WIFI_QUEUE_LOCK_BUG`：删除单个垃圾回收定时器
 *    - 如果启用 `ATBM_WIFI_QUEUE_LOCK_BUG`：删除所有接口的垃圾回收定时器
 * 3. **初始化空闲池**: 重新初始化空闲池链表
 * 4. **释放队列项池**: 释放队列项池内存
 * 5. **释放链路映射缓存**: 释放所有接口的链路映射缓存
 * 6. **重置状态**: 将pool指针设置为NULL，capacity设置为0
 * 
 * @param queue 指向atbm_queue结构体的指针，表示要清理的队列
 * 
 * @note 该函数在驱动卸载时调用（`atbm_unregister_common()`）
 * @note 函数会清空队列、删除定时器、释放所有内存资源
 * @note 清空队列时会释放所有SKB，调用skb_dtor回调函数
 */
void atbm_queue_deinit(struct atbm_queue *queue)
{
	int i;

	atbm_queue_clear(queue, ATBM_WIFI_ALL_IFS);
#ifndef	ATBM_WIFI_QUEUE_LOCK_BUG
	atbm_del_timer_sync(&queue->gc);
#else
	for (i = 0; i < ATBM_WIFI_MAX_VIFS; i++) {
		atbm_del_timer_sync(&queue->gc[i]);
	}
#endif
	INIT_LIST_HEAD(&queue->free_pool);
	atbm_kfree(queue->pool);
	for (i = 0; i < ATBM_WIFI_MAX_VIFS; i++) {
		atbm_kfree(queue->link_map_cache[i]);
		queue->link_map_cache[i] = NULL;
	}
	queue->pool = NULL;
	queue->capacity = 0;
}

/**
 * @brief 获取队列中的数据包数量
 * 
 * @details 获取指定接口和链路在队列中的数据包数量（不包括pending的数据包）。
 *          用于查询队列状态，判断是否有数据待发送。
 * 
 * **计算方式**:
 * - **所有链路** (`link_id_map == (u32)-1`):
 *   - 返回 `num_queued_vif[if_id] - num_pending_vif[if_id]`
 *   - 即待发送的数据包数量（不包括正在发送的）
 * - **指定链路** (`link_id_map != (u32)-1`):
 *   - 遍历link_id_map中设置的链路，累加每个链路的数据包数量
 *   - 从 `link_map_cache[if_id][link_id]` 获取每个链路的数据包数量
 * 
 * **链路掩码说明**:
 * - `link_id_map` 是一个位掩码，每一位对应一个链路ID
 * - bit 0 对应链路ID 0，bit 1 对应链路ID 1，以此类推
 * - `(u32)-1` 表示所有链路
 * 
 * @param priv 指向atbm_vif结构体的指针，表示虚拟接口
 * @param queue 指向atbm_queue结构体的指针，表示目标队列
 * @param link_id_map 链路ID掩码（(u32)-1表示所有链路，否则为位掩码）
 * 
 * @return size_t 队列中的数据包数量（不包括pending的数据包）
 * 
 * @note 该函数用于查询队列状态，判断是否有数据待发送
 * @note 返回的数量不包括pending队列中的数据包（正在发送的）
 * @note 函数在加锁状态下访问队列，确保数据一致性
 */
size_t atbm_queue_get_num_queued(struct atbm_vif *priv,
				   struct atbm_queue *queue,
				   u32 link_id_map)
{
	size_t ret;
	int i, bit;
	size_t map_capacity = queue->stats->map_capacity;

	if (!link_id_map)
		return 0;

	spin_lock_bh(&queue->lock);
	if (likely(link_id_map == (u32) -1)) {
		ret = queue->num_queued_vif[priv->if_id] -
			queue->num_pending_vif[priv->if_id];
	} else {
		ret = 0;
		for (i = 0, bit = 1; i < map_capacity; ++i, bit <<= 1) {
			if (link_id_map & bit)
				ret +=
				queue->link_map_cache[priv->if_id][i];
		}
	}
	spin_unlock_bh(&queue->lock);
	return ret;
}
/**
 * @brief 将数据包放入队列
 * 
 * @details 从空闲池获取一个队列项，将数据包放入待发送队列。
 *          这是TX流程中的关键函数，负责管理数据包的排队。
 * 
 * **处理流程**:
 * 1. **参数验证**: 检查link_id是否有效（必须 < map_capacity）
 * 2. **获取队列项**: 从空闲池获取一个队列项
 * 3. **设置队列项信息**:
 *    - 设置skb指针
 *    - 复制txpriv信息（接口ID、链路ID、TID等）
 *    - 设置generation为0
 *    - 生成packetID（包含队列代次、队列ID、项ID、接口ID、链路ID等）
 *    - 记录入队时间戳
 * 4. **更新统计信息**:
 *    - 增加队列计数（`num_queued`、`num_queued_vif[if_id]`）
 *    - 增加链路映射缓存（`link_map_cache[if_id][link_id]`）
 *    - 更新全局统计（`stats->num_queued[if_id]`、`stats->link_map_cache[if_id][link_id]`）
 * 5. **检查队列溢出**:
 *    - 如果队列接近满（`num_queued >= capacity - num_present_cpus()`），标记为溢出
 *    - 锁定队列（调用 `ieee80211_stop_queue()` 停止mac80211队列）
 *    - 启动垃圾回收定时器
 * 
 * **队列溢出处理**:
 * - 当队列接近满时，会停止mac80211队列，防止继续入队
 * - 启动垃圾回收定时器，清理超时的数据包
 * - 如果启用 `ATBM_WIFI_QUEUE_LOCK_BUG`，按接口分别处理溢出
 * 
 * **packetID结构**:
 * - bit 0-7: item_id（队列项索引）
 * - bit 8-15: item_generation（项代次）
 * - bit 16-19: queue_id（队列ID）
 * - bit 20-22: if_id（接口ID）
 * - bit 23-27: link_id（链路ID）
 * - bit 28-31: queue_generation（队列代次）
 * 
 * @param queue 指向atbm_queue结构体的指针，表示目标队列
 * @param skb 指向sk_buff结构体的指针，表示要入队的数据包
 * @param txpriv 指向atbm_txpriv结构体的指针，包含发送私有信息（接口ID、链路ID、TID等）
 * 
 * @return int 成功返回0，失败返回错误码
 *         - 0: 成功
 *         - -EINVAL: link_id无效
 *         - -ENOENT: 空闲池为空（队列已满）
 * 
 * @note 该函数在TX流程中调用（`__atbm_tx()` -> `atbm_queue_put()`）
 * @note 函数会检查队列溢出，并在必要时停止mac80211队列
 * @note packetID用于后续的队列操作（get、remove、requeue等）
 * @note 队列项从空闲池移动到queue队列
 */
int atbm_queue_put(struct atbm_queue *queue,
		     struct sk_buff *skb,
		     struct atbm_txpriv *txpriv)
{
	int ret = 0;
	LIST_HEAD(gc_list);
	struct atbm_queue_stats *stats = queue->stats;
	/* TODO:COMBO: Add interface ID info to queue item */

	if (txpriv->link_id >= queue->stats->map_capacity)
		return -EINVAL;

	spin_lock_bh(&queue->lock);
	if (!WARN_ON(list_empty(&queue->free_pool))) {
		struct atbm_queue_item *item = list_first_entry(
			&queue->free_pool, struct atbm_queue_item, head);
		BUG_ON(item->skb);

		list_move_tail(&item->head, &queue->queue);
		item->skb = skb;
		item->txpriv = *txpriv;
		item->generation = 0;
		item->packetID = atbm_queue_make_packet_id(
			queue->generation, queue->queue_id,
			item->generation, item - queue->pool,
			txpriv->if_id, txpriv->raw_link_id);
		item->queue_timestamp = jiffies;

		++queue->num_queued;
		++queue->num_queued_vif[txpriv->if_id];
		++queue->link_map_cache[txpriv->if_id][txpriv->link_id];

		spin_lock_bh(&stats->lock);
		++stats->num_queued[txpriv->if_id];
		++stats->link_map_cache[txpriv->if_id][txpriv->link_id];
		spin_unlock_bh(&stats->lock);
		atbm_printk_debug("[QueuePut][%d][%x][%p]\n", queue->num_queued, item->packetID, item->skb);
		/*
		 * TX may happen in parallel sometimes.
		 * Leave extra queue slots so we don't overflow.
		 */
#ifndef ATBM_WIFI_QUEUE_LOCK_BUG
		if (queue->overfull == false &&
				queue->num_queued >= (queue->capacity - (num_present_cpus()))) {
			queue->overfull = true;
			__atbm_queue_lock(queue);
			atbm_mod_timer(&queue->gc, jiffies);
		}
#else
		{
			#define xIF_QUEUE_OVERFLOW(__queue,_if_id,_if_cap) \
				(__queue->num_queued_vif[_if_id] >= (_if_cap - (num_present_cpus())))
			#define ALLIF_QUEUE_OVERFLOW(__queue) \
				(__queue->num_queued >= (__queue->capacity - (num_present_cpus())))
			
			if(queue->overfull[txpriv->if_id]==false){
			    struct atbm_vif *priv;
				u32 capacity = 0;
				
				priv = __ABwifi_hwpriv_to_vifpriv(stats->hw_priv,txpriv->if_id);
				if(priv)
					capacity = priv->queue_cap;
				else
					capacity = queue->capacity/2;
				if(xIF_QUEUE_OVERFLOW(queue,txpriv->if_id,capacity) || ALLIF_QUEUE_OVERFLOW(queue)){
					queue->overfull[txpriv->if_id] = true;
					__atbm_queue_lock(queue,txpriv->if_id);
					atbm_mod_timer(&queue->gc[txpriv->if_id], jiffies);

				}
			}else {
			#if 0
				struct atbm_common	*hw_priv = queue->stats->hw_priv;
				atbm_printk_err( "%s queue_locked:if_id[%d],num_queued_vif[%d],queue[%d],all queued(%d),reason[%ld],lockcnt(%d)\n",
				__func__,txpriv->if_id,queue->num_queued_vif[txpriv->if_id],queue->queue_id,queue->num_queued,
				hw_to_local(hw_priv->hw)->queue_stop_reasons[queue->queue_id + 4*txpriv->if_id],queue->tx_locked_cnt[txpriv->if_id]);
			#endif
			}
		}
#endif
	} else {
		#ifdef ATBM_WIFI_QUEUE_LOCK_BUG
		#if 0
		struct atbm_common	*hw_priv = queue->stats->hw_priv;
		atbm_printk_err( "%s free_pool:if_id[%d],num_queued_vif[%d],queue[%d],all queued(%d),reason[%ld],lockcnt(%d)\n",
			__func__,txpriv->if_id,queue->num_queued_vif[txpriv->if_id],queue->queue_id,queue->num_queued,
			hw_to_local(hw_priv->hw)->queue_stop_reasons[queue->queue_id + 4*txpriv->if_id],queue->tx_locked_cnt[txpriv->if_id]);
		#endif
		#endif
		ret = -ENOENT;
	}
#if 0
	printk(KERN_ERR "queue_put queue %d, %d, %d\n",
		queue->num_queued,
		queue->link_map_cache[txpriv->if_id][txpriv->link_id],
		queue->num_pending);
	printk(KERN_ERR "queue_put stats %d, %d\n", stats->num_queued,
		stats->link_map_cache[txpriv->if_id][txpriv->link_id]);
#endif
	spin_unlock_bh(&queue->lock);
	return ret;
}

/**
 * @brief 从队列获取数据包
 * 
 * @details 从待发送队列中查找并获取一个符合条件的数据包，将其移动到pending队列。
 *          这是TX发送流程中的关键函数，用于从队列中取出数据包进行发送。
 * 
 * **查找条件**:
 * - 接口ID匹配：`item->txpriv.if_id == wsm_encap->priv->if_id`
 * - 链路ID允许：`wsm_encap->tx_allowed_mask & BIT(item->txpriv.link_id)`
 * 
 * **处理流程**:
 * 1. **查找匹配的队列项**: 遍历queue队列，查找符合条件的数据包
 * 2. **更新packetID**: 如果队列代次已更新，更新packetID的队列代次字段
 * 3. **移动到pending队列**: 将队列项从queue队列移动到pending队列
 * 4. **更新统计信息**:
 *    - 增加pending计数（`num_pending`、`num_pending_vif[if_id]`）
 *    - 减少queue计数（`num_queued`、`num_queued_vif[if_id]`）
 *    - 更新链路映射缓存
 *    - 更新全局统计
 * 5. **记录发送时间戳**: 记录数据包的发送时间戳
 * 6. **设置WSM封装**: 将skb和txpriv设置到wsm_encap中
 * 7. **唤醒等待队列**: 如果链路映射缓存为空，唤醒等待队列
 * 
 * **队列状态转换**:
 * - queue（待发送） → pending（发送中）
 * - 数据包从queue队列移动到pending队列
 * 
 * **packetID更新**:
 * - 如果队列代次已更新，会更新packetID的队列代次字段（bit 28-31）
 * - 确保packetID始终反映当前的队列代次
 * 
 * @param wsm_encap 指向wsm_tx_encap结构体的指针，包含队列指针、接口指针、允许发送的链路掩码等
 *                  - queue: 队列指针（输入）
 *                  - priv: 接口指针（输入）
 *                  - tx_allowed_mask: 允许发送的链路掩码（输入）
 *                  - skb: SKB指针（输出）
 *                  - txpriv: TX私有信息指针（输出）
 *                  - packetID: 数据包ID（输出）
 * 
 * @return int 成功返回0，失败返回-ENOENT
 *         - 0: 成功获取数据包
 *         - -ENOENT: 未找到符合条件的数据包
 * 
 * @note 该函数在TX发送流程中调用（`wsm_get_tx()` -> `atbm_queue_get()`）
 * @note 函数会查找符合接口ID和链路ID条件的数据包
 * @note 数据包从queue队列移动到pending队列，表示正在发送
 * @note 如果链路映射缓存为空，会唤醒等待队列
 */
int atbm_queue_get(struct wsm_tx_encap *wsm_encap)
{
	int ret = -ENOENT;
	struct atbm_queue_item *item;
	struct atbm_queue *queue = wsm_encap->queue;
	struct atbm_queue_stats *stats = queue->stats;
	bool wakeup_stats = false;
	u8 queue_generation = 0;

	spin_lock_bh(&queue->lock);
	list_for_each_entry(item, &queue->queue, head) {
		if ((item->txpriv.if_id == wsm_encap->priv->if_id) &&
			(wsm_encap->tx_allowed_mask & BIT(item->txpriv.link_id))) {
			ret = 0;
			break;
		}
	}

	if (!WARN_ON(ret)) {
		wsm_encap->skb = item->skb;
		wsm_encap->txpriv = &item->txpriv;
		queue_generation = (item->packetID >> 28) & 0xF;
		/*
		*queue_generation must be equal to queue->generation
		*/
		if(queue_generation != (queue->generation&0xF)){
			item->packetID &= 0x0fffffff;//BIT(28):BIT(31)->0
			item->packetID |= ((u32)(queue->generation&0xF))<<28;
			BUG_ON(((item->packetID >> 28) & 0xF) != queue->generation);
		}
		wsm_encap->packetID = __cpu_to_le32(item->packetID);
		list_move_tail(&item->head, &queue->pending);
		++queue->num_pending;
		++queue->num_pending_vif[item->txpriv.if_id];
		--queue->link_map_cache[item->txpriv.if_id]
				[item->txpriv.link_id];
		++queue->num_put;
		item->xmit_timestamp = jiffies;

		spin_lock_bh(&stats->lock);
		--stats->num_queued[item->txpriv.if_id];
		if (!--stats->link_map_cache[item->txpriv.if_id]
					[item->txpriv.link_id])
			wakeup_stats = true;

		spin_unlock_bh(&stats->lock);
		atbm_printk_debug("[QueueGet][%x][%p]\n", wsm_encap->packetID, wsm_encap->skb);
#if 0
		printk(KERN_ERR "queue_get queue %d, %d, %d\n",
		queue->num_queued,
		queue->link_map_cache[item->txpriv.if_id][item->txpriv.link_id],
		queue->num_pending);
		printk(KERN_ERR "queue_get stats %d, %d\n", stats->num_queued,
		stats->link_map_cache[item->txpriv.if_id]
		[item->txpriv.link_id]);
#endif
	}
	spin_unlock_bh(&queue->lock);
	if (wakeup_stats)
		wake_up(&stats->wait_link_id_empty);
	return ret;
}

/**
 * @brief 将数据包重新入队
 * 
 * @details 将pending队列中的数据包重新放回queue队列，用于重传或取消发送。
 *          数据包会从pending队列移动到queue队列，并更新generation和packetID。
 * 
 * **处理流程**:
 * 1. **解析packetID**: 从packetID中提取队列代次、队列ID、项ID、接口ID、链路ID等
 * 2. **验证队列项**: 
 *    - 检查队列ID是否匹配
 *    - 检查队列代次是否匹配
 *    - 检查项ID是否有效
 *    - 检查项代次是否匹配
 * 3. **检查offchannel接口**: 
 *    - 如果check=true且offchannel_if_id为GENERIC_IF_ID，丢弃数据包
 *    - 如果check=false，设置offchannel_if_id为GENERIC_IF_ID
 * 4. **更新统计信息**:
 *    - 减少pending计数
 *    - 增加queue计数
 *    - 更新链路映射缓存
 * 5. **更新generation和packetID**: 
 *    - 增加item->generation
 *    - 重新生成packetID
 * 6. **移动到queue队列**: 将队列项从pending队列移动到queue队列
 * 
 * **使用场景**:
 * - TX确认失败，需要重传
 * - 取消发送操作
 * - 接口切换或状态变化
 * 
 * **offchannel处理**:
 * - offchannel接口（GENERIC_IF_ID）的数据包在check模式下会被丢弃
 * - 用于处理offchannel发送的数据包
 * 
 * @param queue 指向atbm_queue结构体的指针，表示目标队列
 * @param packetID 数据包ID，用于定位队列项
 * @param check 是否检查offchannel接口（true=检查并可能丢弃，false=不检查）
 * 
 * @return int 成功返回0，失败返回错误码
 *         - 0: 成功
 *         - -ENOENT: 队列项不存在或代次不匹配
 *         - -EINVAL: 项ID无效
 * 
 * @note 该函数在TX确认失败、取消发送等场景中调用
 * @note 函数会更新队列项的generation，防止重复处理
 * @note offchannel接口的数据包在check模式下会被丢弃
 * @note 数据包从pending队列移动到queue队列
 */
int atbm_queue_requeue(struct atbm_queue *queue, u32 packetID, bool check)
{
	int ret = 0;
	u8 queue_generation, queue_id, item_generation, item_id, if_id, link_id;
	struct atbm_queue_item *item;
	struct atbm_queue_stats *stats = queue->stats;

	atbm_queue_parse_id(packetID, &queue_generation, &queue_id,
				&item_generation, &item_id, &if_id, &link_id);

	item = &queue->pool[item_id];
	if (check && item->txpriv.offchannel_if_id == ATBM_WIFI_GENERIC_IF_ID) {
		atbm_printk_err("Requeued frame dropped for "
						"generic interface id.\n");
		atbm_queue_remove(queue, packetID);
		return 0;
	}

	if (!check)
		item->txpriv.offchannel_if_id = ATBM_WIFI_GENERIC_IF_ID;

	/*if_id = item->txpriv.if_id;*/

	spin_lock_bh(&queue->lock);
	BUG_ON(queue_id != queue->queue_id);
	if (unlikely(queue_generation != queue->generation)) {
		ret = -ENOENT;
	} else if (unlikely(item_id >= (unsigned) queue->capacity)) {
		WARN_ON(1);
		ret = -EINVAL;
	} else if (unlikely(item->generation != item_generation)) {
		WARN_ON(1);
		ret = -ENOENT;
	} else {
		--queue->num_pending;
		--queue->num_pending_vif[if_id];
		++queue->link_map_cache[if_id][item->txpriv.link_id];

		spin_lock_bh(&stats->lock);
		++stats->num_queued[item->txpriv.if_id];
		++stats->link_map_cache[if_id][item->txpriv.link_id];
		spin_unlock_bh(&stats->lock);

		item->generation = ++item_generation;
		item->packetID = atbm_queue_make_packet_id(
			queue_generation, queue_id, item_generation, item_id,
			if_id, link_id);
		list_move(&item->head, &queue->queue);
#if 0
		printk(KERN_ERR "queue_requeue queue %d, %d, %d\n",
		queue->num_queued,
		queue->link_map_cache[if_id][item->txpriv.link_id],
		queue->num_pending);
		printk(KERN_ERR "queue_requeue stats %d, %d\n",
		stats->num_queued,
		stats->link_map_cache[if_id][item->txpriv.link_id]);
#endif
	}
	spin_unlock_bh(&queue->lock);
	return ret;
}
#if 0
int atbm_queue_requeue_all(struct atbm_queue *queue)
{
	struct atbm_queue_stats *stats = queue->stats;
	spin_lock_bh(&queue->lock);
	while (!list_empty(&queue->pending)) {
		struct atbm_queue_item *item = list_entry(
			queue->pending.prev, struct atbm_queue_item, head);

		--queue->num_pending;
		--queue->num_pending_vif[item->txpriv.if_id];
		++queue->link_map_cache[item->txpriv.if_id]
				[item->txpriv.link_id];

		spin_lock_bh(&stats->lock);
		++stats->num_queued[item->txpriv.if_id];
		++stats->link_map_cache[item->txpriv.if_id]
				[item->txpriv.link_id];
		spin_unlock_bh(&stats->lock);

		++item->generation;
		item->packetID = atbm_queue_make_packet_id(
			queue->generation, queue->queue_id,
			item->generation, item - queue->pool,
			item->txpriv.if_id, item->txpriv.raw_link_id);
		list_move(&item->head, &queue->queue);
	}
	spin_unlock_bh(&queue->lock);

	return 0;
}
#endif
/**
 * @brief 从队列移除数据包
 * 
 * @details 从队列中移除指定的数据包，通常在TX确认成功时调用。
 *          数据包会从pending或queue队列中移除，返回到空闲池，并释放SKB。
 * 
 * **处理流程**:
 * 1. **解析packetID**: 从packetID中提取队列代次、队列ID、项ID、接口ID、链路ID等
 * 2. **验证队列项**: 
 *    - 检查队列ID是否匹配
 *    - 检查队列代次是否匹配
 *    - 检查项ID是否有效
 *    - 检查项代次是否匹配
 * 3. **保存SKB和txpriv**: 保存SKB和txpriv指针，用于后续释放
 * 4. **清空队列项**: 设置item->skb = NULL
 * 5. **更新统计信息**:
 *    - 减少pending和queue计数
 *    - 增加sent计数（表示已成功发送）
 *    - 更新链路映射缓存
 * 6. **更新generation**: 增加item->generation，使旧的packetID失效
 * 7. **移动到空闲池**: 将队列项移动到free_pool
 * 8. **检查队列溢出**: 如果队列之前溢出，检查是否需要解锁
 * 9. **释放SKB**: 调用skb_dtor释放SKB
 * 
 * **使用场景**:
 * - TX确认成功，移除数据包
 * - 取消发送，移除数据包
 * - 队列清空，移除所有数据包
 * 
 * **队列溢出处理**:
 * - 如果队列之前溢出，检查队列数量是否降到阈值以下
 * - 如果降到阈值以下，解锁队列（调用 `ieee80211_wake_queue()`）
 * 
 * @param queue 指向atbm_queue结构体的指针，表示目标队列
 * @param packetID 数据包ID，用于定位队列项
 * 
 * @return int 成功返回0，失败返回错误码
 *         - 0: 成功
 *         - -ENOENT: 队列项不存在或代次不匹配
 *         - -EINVAL: 项ID无效
 * 
 * @note 该函数在TX确认成功时调用（`atbm_tx_confirm_cb()` -> `atbm_queue_remove()`）
 * @note 函数会释放SKB，调用skb_dtor回调函数
 * @note 队列项会返回到空闲池，可以重复使用
 * @note 如果队列之前溢出，移除后可能会解锁队列
 */
int atbm_queue_remove(struct atbm_queue *queue, u32 packetID)
{
	int ret = 0;
	u8 queue_generation, queue_id, item_generation, item_id, if_id, link_id;
	struct atbm_queue_item *item;
	struct atbm_queue_stats *stats = queue->stats;
	struct sk_buff *gc_skb = NULL;
	struct atbm_txpriv gc_txpriv;

	atbm_queue_parse_id(packetID, &queue_generation, &queue_id,
				&item_generation, &item_id, &if_id, &link_id);

	item = &queue->pool[item_id];

	spin_lock_bh(&queue->lock);
	BUG_ON(queue_id != queue->queue_id);
	/*TODO:COMBO:Add check for interface ID also */
	if (unlikely(queue_generation != queue->generation)) {
		ret = -ENOENT;
	} else if (unlikely(item_id >= (unsigned) queue->capacity)) {
		WARN_ON(1);
		ret = -EINVAL;
	} else if (unlikely(item->generation != item_generation)) {
		WARN_ON(1);
		ret = -ENOENT;
	} else {
		gc_txpriv = item->txpriv;
		gc_skb = item->skb;
		item->skb = NULL;
		--queue->num_pending;
		--queue->num_pending_vif[if_id];
		--queue->num_queued;
		--queue->num_queued_vif[if_id];
		++queue->num_sent;
		++item->generation;
		/* Do not use list_move_tail here, but list_move:
		 * try to utilize cache row.
		 */
		list_move(&item->head, &queue->free_pool);

#ifndef ATBM_WIFI_QUEUE_LOCK_BUG
		if (unlikely(queue->overfull) &&
		    (queue->num_queued <= (queue->capacity / 2))) {
			queue->overfull = false;
			__atbm_queue_unlock(queue);
		}
#else
		{
			if (unlikely(queue->overfull[if_id])){
				
				u32 capacity = 0;
				struct atbm_vif *priv;
				priv = __ABwifi_hwpriv_to_vifpriv(stats->hw_priv,if_id);
				if(priv)
					capacity = priv->queue_cap*2/3;
				else
					capacity = queue->capacity/4;
				
				if(queue->num_queued_vif[if_id] <= capacity) {
					queue->overfull[if_id] = false;
					__atbm_queue_unlock(queue,if_id);
				}
			}
		}
#endif
	}
	spin_unlock_bh(&queue->lock);

#if 0
	printk(KERN_ERR "queue_drop queue %d, %d, %d\n",
		queue->num_queued, queue->link_map_cache[if_id][0],
		queue->num_pending);
	printk(KERN_ERR "queue_drop stats %d, %d\n", stats->num_queued,
		stats->link_map_cache[if_id][0]);
#endif
	if (gc_skb)
		stats->skb_dtor(stats->hw_priv, gc_skb, &gc_txpriv);

	return ret;
}

/**
 * @brief 根据packetID获取SKB和TX私有信息
 * 
 * @details 根据packetID查找队列项，返回对应的SKB和TX私有信息。
 *          该函数不移动队列项，只是读取信息，用于查询或验证。
 * 
 * **处理流程**:
 * 1. **解析packetID**: 从packetID中提取队列代次、队列ID、项ID、接口ID、链路ID等
 * 2. **验证队列项**: 
 *    - 检查队列ID是否匹配
 *    - 检查队列代次是否匹配
 *    - 检查项ID是否有效
 *    - 检查项代次是否匹配
 * 3. **返回信息**: 如果验证通过，返回SKB和txpriv指针
 * 
 * **与atbm_queue_get的区别**:
 * - `atbm_queue_get()`: 获取数据包并移动到pending队列（用于发送）
 * - `atbm_queue_get_skb()`: 只读取信息，不移动队列项（用于查询）
 * 
 * @param queue 指向atbm_queue结构体的指针，表示目标队列
 * @param packetID 数据包ID，用于定位队列项
 * @param skb 指向sk_buff指针的指针，用于返回SKB指针（输出）
 * @param txpriv 指向atbm_txpriv指针的指针，用于返回TX私有信息指针（输出）
 * 
 * @return int 成功返回0，失败返回错误码
 *         - 0: 成功
 *         - -ENOENT: 队列项不存在或代次不匹配
 *         - -EINVAL: 项ID无效
 * 
 * @note 该函数只读取信息，不移动队列项
 * @note 函数在加锁状态下访问队列，确保数据一致性
 * @note 用于查询或验证队列项的信息
 */
int atbm_queue_get_skb(struct atbm_queue *queue, u32 packetID,
			 struct sk_buff **skb,
			 const struct atbm_txpriv **txpriv)
{
	int ret = 0;
	u8 queue_generation, queue_id, item_generation, item_id, if_id, link_id;
	struct atbm_queue_item *item;

	atbm_queue_parse_id(packetID, &queue_generation, &queue_id,
				&item_generation, &item_id, &if_id, &link_id);

	item = &queue->pool[item_id];

	spin_lock_bh(&queue->lock);
	BUG_ON(queue_id != queue->queue_id);
	/* TODO:COMBO: Add check for interface ID here */
	if (unlikely(queue_generation != queue->generation)) {
		ret = -ENOENT;
	} else if (unlikely(item_id >= (unsigned) queue->capacity)) {
		WARN_ON(1);
		ret = -EINVAL;
	} else if (unlikely(item->generation != item_generation)) {
		WARN_ON(1);
		ret = -ENOENT;
	} else {
		*skb = item->skb;
		*txpriv = &item->txpriv;
	}
	spin_unlock_bh(&queue->lock);
	return ret;
}
#ifndef ATBM_WIFI_QUEUE_LOCK_BUG
/**
 * @brief 锁定队列
 * 
 * @details 锁定队列，停止mac80211队列，防止继续入队。
 *          当队列接近满时，会自动调用此函数。
 * 
 * **功能**:
 * - 增加 `tx_locked_cnt` 计数
 * - 如果计数从0变为1，调用 `ieee80211_stop_queue()` 停止mac80211队列
 * 
 * @param queue 指向atbm_queue结构体的指针，表示要锁定的队列
 * 
 * @note 该函数在队列溢出时自动调用，也可以手动调用
 * @note 锁定队列会停止mac80211队列，防止继续入队
 * @note 必须与 `atbm_queue_unlock()` 配对使用
 */
void atbm_queue_lock(struct atbm_queue *queue)
{
	spin_lock_bh(&queue->lock);
	__atbm_queue_lock(queue);
	spin_unlock_bh(&queue->lock);
}

/**
 * @brief 解锁队列
 * 
 * @details 解锁队列，恢复mac80211队列，允许继续入队。
 *          当队列数量降到阈值以下时，会自动调用此函数。
 * 
 * **功能**:
 * - 减少 `tx_locked_cnt` 计数
 * - 如果计数从1变为0，调用 `ieee80211_wake_queue()` 恢复mac80211队列
 * 
 * @param queue 指向atbm_queue结构体的指针，表示要解锁的队列
 * 
 * @note 该函数在队列数量降到阈值以下时自动调用，也可以手动调用
 * @note 解锁队列会恢复mac80211队列，允许继续入队
 * @note 必须与 `atbm_queue_lock()` 配对使用
 */
void atbm_queue_unlock(struct atbm_queue *queue)
{
	spin_lock_bh(&queue->lock);
	__atbm_queue_unlock(queue);
	spin_unlock_bh(&queue->lock);
}
#else
/**
 * @brief 锁定队列（按接口）
 * 
 * @details 锁定指定接口的队列，停止mac80211队列，防止继续入队。
 *          当队列接近满时，会自动调用此函数。
 * 
 * **功能**:
 * - 增加 `tx_locked_cnt[if_id]` 计数
 * - 如果计数从0变为1，调用 `ieee80211_stop_queue()` 停止mac80211队列
 * - 队列ID为 `queue_id + 4*if_id`（每个接口有4个队列）
 * 
 * @param queue 指向atbm_queue结构体的指针，表示要锁定的队列
 * @param if_id 接口ID（0-7）
 * 
 * @note 该函数在队列溢出时自动调用，也可以手动调用
 * @note 锁定队列会停止mac80211队列，防止继续入队
 * @note 必须与 `atbm_queue_unlock()` 配对使用
 * @note 启用 `ATBM_WIFI_QUEUE_LOCK_BUG` 时使用此版本
 */
void atbm_queue_lock(struct atbm_queue *queue,int if_id)
{
	spin_lock_bh(&queue->lock);
	__atbm_queue_lock(queue,if_id);
	spin_unlock_bh(&queue->lock);
}

/**
 * @brief 解锁队列（按接口）
 * 
 * @details 解锁指定接口的队列，恢复mac80211队列，允许继续入队。
 *          当队列数量降到阈值以下时，会自动调用此函数。
 * 
 * **功能**:
 * - 减少 `tx_locked_cnt[if_id]` 计数
 * - 如果计数从1变为0，调用 `ieee80211_wake_queue()` 恢复mac80211队列
 * - 队列ID为 `queue_id + 4*if_id`（每个接口有4个队列）
 * 
 * @param queue 指向atbm_queue结构体的指针，表示要解锁的队列
 * @param if_id 接口ID（0-7）
 * 
 * @note 该函数在队列数量降到阈值以下时自动调用，也可以手动调用
 * @note 解锁队列会恢复mac80211队列，允许继续入队
 * @note 必须与 `atbm_queue_lock()` 配对使用
 * @note 启用 `ATBM_WIFI_QUEUE_LOCK_BUG` 时使用此版本
 */
void atbm_queue_unlock(struct atbm_queue *queue,int if_id)
{
	spin_lock_bh(&queue->lock);
	__atbm_queue_unlock(queue,if_id);
	spin_unlock_bh(&queue->lock);
}
#endif
/**
 * @brief 获取pending队列中最早的发送时间戳
 * 
 * @details 遍历pending队列，查找指定接口的最早发送时间戳。
 *          用于计算数据包在队列中的等待时间，用于超时检测或统计。
 * 
 * **处理流程**:
 * 1. **检查pending队列**: 如果pending队列为空，返回false
 * 2. **遍历pending队列**: 遍历所有pending队列项
 * 3. **接口匹配**: 
 *    - 如果 `if_id == ATBM_WIFI_GENERIC_IF_ID` 或 `ATBM_WIFI_ALL_IFS`，匹配所有接口
 *    - 否则只匹配指定接口
 * 4. **排除指定数据包**: 排除 `pending_frameID` 指定的数据包
 * 5. **查找最早时间戳**: 找到最早的 `xmit_timestamp`
 * 
 * **接口ID说明**:
 * - `ATBM_WIFI_GENERIC_IF_ID`: 匹配所有接口
 * - `ATBM_WIFI_ALL_IFS`: 匹配所有接口
 * - `>= 0`: 只匹配指定接口
 * 
 * @param queue 指向atbm_queue结构体的指针，表示目标队列
 * @param timestamp 指向unsigned long变量的指针，用于返回最早的时间戳（输入/输出）
 * @param if_id 接口ID（ATBM_WIFI_GENERIC_IF_ID或ATBM_WIFI_ALL_IFS表示所有接口，>=0表示指定接口）
 * @param pending_frameID 要排除的数据包ID（通常为当前正在处理的数据包）
 * 
 * @return bool 返回true表示pending队列不为空，false表示pending队列为空
 * 
 * @note 该函数用于计算数据包在队列中的等待时间
 * @note 函数会更新timestamp为最早的时间戳
 * @note 如果pending队列为空，返回false且不修改timestamp
 */
bool atbm_queue_get_xmit_timestamp(struct atbm_queue *queue,
				     unsigned long *timestamp, int if_id,
				     u32 pending_frameID)
{
	struct atbm_queue_item *item;
	bool ret;

	spin_lock_bh(&queue->lock);
	ret = !list_empty(&queue->pending);
	if (ret) {
		list_for_each_entry(item, &queue->pending, head) {
			if (((if_id == ATBM_WIFI_GENERIC_IF_ID) ||
				(if_id == ATBM_WIFI_ALL_IFS) ||
					(item->txpriv.if_id == if_id)) &&
					(item->packetID != pending_frameID)) {
				if (time_before(item->xmit_timestamp,*timestamp))
					*timestamp = item->xmit_timestamp;
			}
		}
	}
	spin_unlock_bh(&queue->lock);
	return ret;
}

/**
 * @brief 检查队列统计是否为空
 * 
 * @details 检查指定接口和链路的队列统计是否为空（没有待发送的数据包）。
 *          用于判断是否可以进入省电模式或执行其他操作。
 * 
 * **检查方式**:
 * - **所有链路** (`link_id_map == (u32)-1`):
 *   - 检查 `stats->num_queued[if_id] == 0`
 *   - 如果为0，返回true（队列为空）
 * - **指定链路** (`link_id_map != (u32)-1`):
 *   - 遍历所有接口和link_id_map中设置的链路
 *   - 检查每个链路的 `link_map_cache[if_id][link_id]`
 *   - 如果任何一个链路有数据包，返回false（队列不为空）
 * 
 * **链路掩码说明**:
 * - `link_id_map` 是一个位掩码，每一位对应一个链路ID
 * - bit 0 对应链路ID 0，bit 1 对应链路ID 1，以此类推
 * - `(u32)-1` 表示所有链路
 * 
 * **使用场景**:
 * - 检查是否可以进入省电模式
 * - 检查是否可以执行接口切换
 * - 检查队列状态用于统计或调试
 * 
 * @param stats 指向atbm_queue_stats结构体的指针，表示队列统计结构
 * @param link_id_map 链路ID掩码（(u32)-1表示所有链路，否则为位掩码）
 * @param if_id 接口ID（用于所有链路模式）
 * 
 * @return bool 返回true表示队列为空，false表示队列不为空
 * 
 * @note 该函数用于判断队列状态，用于省电模式决策等
 * @note 函数在加锁状态下访问统计信息，确保数据一致性
 * @note 如果link_id_map不是-1，会检查所有接口的指定链路
 */
bool atbm_queue_stats_is_empty(struct atbm_queue_stats *stats,
				 u32 link_id_map, int if_id)
{
	bool empty = true;

	spin_lock_bh(&stats->lock);
	if (link_id_map == (u32)-1)
		empty = stats->num_queued[if_id] == 0;
	else {
		int i, if_id;
		for (if_id = 0; if_id < ATBM_WIFI_MAX_VIFS; if_id++) {
			for (i = 0; i < stats->map_capacity; ++i) {
				if (link_id_map & BIT(i)) {
					if (stats->link_map_cache[if_id][i]) {
						empty = false;
						break;
					}
				}
			}
		}
	}
	spin_unlock_bh(&stats->lock);

	return empty;
}

#if 0
unsigned long  atbm_queue_ttl(struct atbm_queue *queue){
	struct atbm_queue_item *item = list_first_entry(
				&queue->queue, struct atbm_queue_item, head);
	return (jiffies - item->queue_timestamp)*(1000/HZ);
}
#endif
