
#include <net/atbm_mac80211.h>
#include <linux/kthread.h>
#include <linux/dma-mapping.h>
#include <linux/skbuff.h>

#include "apollo.h"
#include "bh.h"
#include "hwio.h"
#include "wsm.h"
#include "sbus.h"
#include "debug.h"
#include "apollo_plat.h"
#include "sta.h"
#include "ap.h"
#include "scan.h"

#ifdef CONFIG_ATBM_PERF
//#define SDIO_SG_CAP						(20)
enum sdio_encap_state
{
	SDIO_ENCAP_FREE,
	SDIO_ENCAP_TX_THREAD,
	SDIO_ENCAP_XMIT_PATH,
	SDIO_ENCAP_WSMC_PATH,
	SDIO_ENCAP_TRY_WAKEUP_THREAD,
	SDIO_ENCAP_WAITING_THREAD_RUN,
	SDIO_ENCAP_ENCAP_EXIT,
	SDIO_ENCAP_LIST_EMPTY,
	SDIO_ENCAP_FREE_LIST,
	SDIO_ENCAP_BH_WAKEUP,
	SDIO_ENCAP_SUSPEND,
};
extern int atbm_sdio_tx_encap(struct sbus_priv *self,enum sdio_encap_state path);
struct sdio_scatterlist
{
	int sglen[SDIO_SG_CAP];
	char *sgs[SDIO_SG_CAP];
	char *cnfsg;
	int num_sgs;
	int totallen;
	int sg_in;
	int sg_out;
	char *cache;
	struct list_head head;
#ifdef CONFIG_ATBM_PERF
	void (*finish_notify)(void *priv);
	void *notify_priv;
#endif
};


/*End*/ 
void atbm_perf_req_add(struct atbm_common *hw_priv,struct atbm_perf_req *req)
{
    struct atbm_perf_manager *perf = &hw_priv->perf;

    spin_lock_bh(&perf->lock);

    list_add_tail(&req->head,&perf->req);

    perf->n_reqs ++;

    spin_unlock_bh(&perf->lock);

    //atbm_bh_setup_action(hw_priv,bh_action_bh_perf);
	struct sbus_priv *sbus_priv = hw_priv->sbus_priv;
	atbm_sdio_tx_encap(sbus_priv, SDIO_ENCAP_TX_THREAD);

}
static void atbm_perf_finished_notify(void *priv)
{
	//atbm_printk_err("%s: Enter\n",__func__);//xingyanyu
    struct atbm_perf_req *req = (struct atbm_perf_req*)priv;

    req->finished = ktime_get();

    if(req->ops && req->ops->notify)
        req->ops->notify(req);
}

enum atbm_perf_result atbm_perf_common_tx(struct hif_tx_encap *encap,struct atbm_perf_req *req)
{
	//atbm_printk_err("%s: Enter\n",__func__);//xingyanyu
    enum atbm_perf_result result = ATBM_PERF_RESULT_NORMAL;
    u32 total_len = 0;
    struct wsm_perf *wsm_h;

	struct wsm_hdr_tx * wsm_bus = (struct wsm_hdr_tx * )encap->data;

	if (req->mode != ATBM_PERF_MODE_TX) {
		result = ATBM_PERF_RESULT_MISMATCH;
		goto exit;
	}

    if(req->len > 1600){
        atbm_printk_err("%s: len %d err\n",__func__,req->len);
        result = ATBM_PERF_RESULT_NEXT;
        goto exit;
    }

    if(req->len > encap->buff_len){
        goto exit;
    }

    memset(encap->data,0,encap->hif_offset);

	wsm_bus->u.common.total_len =__cpu_to_le16(req->len);
	wsm_bus->u.common.checksum = wsm_checksum_u8(encap->data, 7);
	wsm_bus->u.common.flag = 0;

    wsm_h = (struct wsm_perf *)(encap->data + encap->hif_offset);

    wsm_h->len = __cpu_to_le16(req->len);
    wsm_h->id  = __cpu_to_le32(WSM_PERF_REQ_ID);
    wsm_h->mode= ATBM_PERF_MODE_TX;
            
    encap->tx_len = req->len;

    req->counter ++;
    req->total_len += req->len;

	//atbm_printk_err("%s:wsm_h: len %d,id 0x%04x,mode %d\n",__func__,__le16_to_cpu(wsm_h->len),__le32_to_cpu(wsm_h->id),wsm_h->mode);//xingyanyu
	/*xingyanyu*/
	//atbm_perf_bandwidth_stats(req->len);
	/*End*/

    if(req->counter == req->num){
		//atbm_printk_always("%s:counter %d, total_len %lld\n",__func__,req->counter,req->total_len);
        struct sdio_scatterlist *entry = encap->entry;
        entry->finish_notify = atbm_perf_finished_notify;
		//atbm_printk_err("Point %d: %s; entry->finish_notify set\n",__LINE__, __func__); //xingyanyu
        entry->notify_priv   = req;
        result = ATBM_PERF_RESULT_FREE;
    }
exit:
    return result;
}
enum atbm_perf_result atbm_perf_common_rx(struct wsm_rx_encap *encap,struct atbm_perf_req *req)
{
	//atbm_printk_err("%s: Enter\n",__func__);//xingyanyu
    enum atbm_perf_result result = ATBM_PERF_RESULT_NORMAL;
	struct wsm_perf *wsm_h = (struct wsm_perf *)encap->wsm;
	u32 pkg_len = wsm_h->len + 28;



    if(req->mode != ATBM_PERF_MODE_RX){
        result = ATBM_PERF_RESULT_MISMATCH;
        goto exit;
    }

    if(req->counter == 0){
        req->counter ++;
        req->start = ktime_get();
        goto exit;
    }

    req->total_len += req->len;
    req->counter ++;
    atbm_printk_debug("%s:[%d,%d]\n",__func__,req->counter,req->num);

	//atbm_printk_always("[PERF_DEBUG] TX: len=%u, counter=%d, num=%d\n", 
    //   req->len, req->counter, req->num);//xingyanyu

    if(req->counter == (req->num+1)){
        result = ATBM_PERF_RESULT_FREE;
        atbm_perf_finished_notify(req);
        goto exit;
    }
exit:
    return result;
}
enum atbm_perf_result atbm_hif_test_fill_tx(struct hif_tx_encap *encap,struct atbm_perf_req *req)
{
    enum atbm_perf_result ret = ATBM_PERF_RESULT_NORMAL;
	struct atbm_hif_test *t =  (struct atbm_hif_test *)req->priv;
	struct wsm_hif_test_hdr *hdr;
	u32 ptk_len;
	u32 cur;
    int state;

	struct wsm_hdr_tx * wsm_bus = (struct wsm_hdr_tx *)encap->data;

    // encap->cmd = 1; /*设置为CMD 模式*/
    // atbm_printk_err("req: [%p] \n", req);
	// atbm_printk_err("hif_test_fill_tx state=%d; encap->hif_offset: %d \n",atomic_read(&t->state), encap->hif_offset);
    state = atomic_read(&t->state);

	if(state == HIF_TEST_IDLE){
        ret = ATBM_PERF_RESULT_NORMAL;
		goto exit;
	}

	memset(encap->data, 0, encap->hif_offset);

	hdr = (struct wsm_hif_test_hdr *)(encap->data + encap->hif_offset);
	memset(hdr, 0, sizeof(*hdr));
	hdr->id = __cpu_to_le16(WSM_HIF_TEST_REQ_ID);

	switch (state){
	case HIF_TEST_SETUP:
        atbm_printk_err("case HIF_TEST_SETUP: \n");
        /*ptk_len = sizeof(wsm_hif_test_hdr) + payload*/
        ptk_len = sizeof(struct wsm_hif_test_hdr);
        hdr->sub_cmd = WSM_HIF_TEST_SUB_SETUP;
        hdr->ptk_len = __cpu_to_le16((u16)t->ptk_len);
        hdr->tx_per_rx = __cpu_to_le32(t->tx_per_rx);
        hdr->total_count = __cpu_to_le32(t->total_count);
        hdr->tx_rx = t->tx_rx;

        t->start_time = ktime_get();
        atomic_set(&t->rx_active, 1);
        atomic_set(&t->state, HIF_TEST_DATA);
        break;
	case HIF_TEST_DATA:
        // atbm_printk_err("case HIF_TEST_DATA: \n");
        ptk_len = t->ptk_len;

        

		// ptk_len = ALIGN(ptk_len, 512); //align to 512 bytes for SDIO transfer
        if (ptk_len + encap->hif_offset > encap->buff_len){
            // ptk_len = encap->buff_len - encap->hif_offset;
			ret = ATBM_PERF_RESULT_NORMAL;
			break;
        }

        // if (ptk_len < sizeof(struct wsm_hif_test_hdr)){
        //     BUG_ON(1);
        // }

        hdr->sub_cmd = WSM_HIF_TEST_SUB_DATA;
        hdr->ptk_len = __cpu_to_le16((u16)t->ptk_len);

        cur = atomic_inc_return(&t->tx_count);

        atomic_add(ALIGN(encap->hif_offset + ptk_len, 512), &t->tx_bytes); //encap->tx_len = ALIGN(encap->tx_len, 512);
        // atbm_printk_err("cur:%d \n", cur);
        if(cur >= t->total_count){
            if(atomic_cmpxchg(&t->state, HIF_TEST_DATA, HIF_TEST_STOP) == HIF_TEST_DATA){
                complete(&t->tx_done);
                atbm_printk_err("tx end \n");
            }

        }
		break;
	case HIF_TEST_STOP:
        atbm_printk_err("case HIF_TEST_STOP: \n");
        ptk_len = sizeof(struct wsm_hif_test_hdr);
        hdr->sub_cmd = WSM_HIF_TEST_SUB_STOP;
        atomic_set(&t->state, HIF_TEST_IDLE);
        break;

	default:
        ret = ATBM_PERF_RESULT_FREE;
        goto exit;
	}

	hdr->len = __cpu_to_le16(encap->hif_offset + ptk_len); //hw_hdr_len + wsm_len
	encap->tx_len = encap->hif_offset + ptk_len;
    ret = ATBM_PERF_RESULT_NORMAL;

    encap->tx_len = ALIGN(encap->tx_len, 512);
	wsm_bus->u.common.total_len = cpu_to_le16(encap->tx_len);
	wsm_bus->u.common.checksum = wsm_checksum_u8(encap->data, 7);
	wsm_bus->u.common.flag = 0;
	// atbm_printk_err("hdr->len:%d, encap->tx_len:%d \n", __le16_to_cpu(hdr->len), encap->tx_len);

exit:
	return ret;
}
enum atbm_perf_result atbm_hif_test_recv_rx(struct wsm_rx_encap  *encap,struct atbm_perf_req *req)
{
    enum atbm_perf_result ret = ATBM_PERF_RESULT_NORMAL;
	struct atbm_hif_test *t =  (struct atbm_hif_test *)req->priv;

    struct atbm_common *hw_priv =  encap->hw_priv;
    struct wsm_buf wsm_buf;
    struct wsm_hdr *wsm = encap->wsm;
    bool rx_done;

    wsm_buf.begin = (u8 *)&wsm[0];
    wsm_buf.data = (u8 *)&wsm[1];
    wsm_buf.end = &wsm_buf.begin[__le32_to_cpu(wsm->len)];
    if((encap->wsm_id != WSM_HIF_TEST_CNF_ID) && (encap->wsm_id != WSM_HIF_TEST_IND_ID)){
        atbm_printk_err("Mismatch! \n");
        ret = ATBM_PERF_RESULT_MISMATCH;
        goto exit;
    }
    if(atomic_read(&t->rx_active) == 0){
        atbm_printk_err("Received HIF test indication while RX is not active, ignoring.\n");
        ret = ATBM_PERF_RESULT_MISMATCH;
        goto exit;

    }
    atomic_inc(&t->rx_count);
    atomic_add((int)(le16_to_cpu(encap->wsm->len)), &t->rx_bytes);
    // atbm_printk_err("wsm_id:(%x) rx_count:(%d)\n", encap->wsm_id, atomic_read(&t->rx_count));
    // atbm_printk_err("Recv Length: %d \n", hw_priv->sbus_ops->hw_rx_hdr_size + (int)(wsm_buf.end - wsm_buf.begin));
    // atbm_printk_err("recv rx wsm len(%d), rx_count:(%d)\n", __le32_to_cpu(wsm->len), atomic_read(&t->rx_count));


    if (t->tx_rx == 0) {
        /* N TX : 1 RX */
        rx_done = ((u64)t->tx_per_rx * atomic_read(&t->rx_count) >= t->total_count);
        // atbm_printk_err("rx_done:(%d) \n", rx_done? 1 : 0);
    } else if (t->tx_rx == 1) {
        /* 1 TX : N RX */
        rx_done = (atomic_read(&t->rx_count) >= (u64)t->tx_per_rx * t->total_count);
        // atbm_printk_err("rx_done:(%d) \n", rx_done? 1 : 0);
    } else {
        rx_done = false;  /* 非法模式 */
         atbm_printk_err("rx_done error \n");
    }

    
    if(rx_done){ // tx_rx: 0; tx_rx: 1
        ret = ATBM_PERF_RESULT_FREE;
        atomic_set(&t->rx_active, 0);

        if(t->tx_rx == 0)
            atbm_printk_err("Received 1/%d Tx packets, stopping RX\n", t->tx_per_rx);
        
        if(t->tx_rx == 1)
             atbm_printk_err("Received %d times  Tx packets, stopping RX\n", t->tx_per_rx);

        // struct atbm_perf_req *req = (struct atbm_perf_req *)data;
        // struct atbm_hif_test *t = (struct atbm_hif_test *)req->priv;
        s64 elapsed_us;
        u32 tx_bytes, rx_bytes, tx_count, rx_count;

        atomic_set(&t->state, HIF_TEST_IDLE);
        atomic_set(&t->rx_active, 0);

        if(ktime_to_ns(t->start_time) == 0){
            atbm_printk_err("HIF test stopped before SETUP was sent, no statistics. \n");
            goto exit;
        }

        elapsed_us = ktime_us_delta(ktime_get(), t->start_time); 
        // elapsed_us = elapsed_us - (10LL * USEC_PER_SEC); // Subtract 10 seconds to compensate for the fact that the timer is set to 10 seconds, so the actual test duration is 10 seconds less than the time when the timer callback is called.
        if(elapsed_us <=0) {
            elapsed_us = 1;
        }

        tx_count = atomic_read(&t->tx_count);
        tx_bytes = atomic_read(&t->tx_bytes);
        rx_count = atomic_read(&t->rx_count);
        rx_bytes = atomic_read(&t->rx_bytes);

        atbm_printk_err("===HIF Speed Test Results ===\n");
        atbm_printk_err("Duration: %lld ms \n", elapsed_us / 1000);
        atbm_printk_err("TX: %u pkts, %u bus-bytes, %u Kbps\n", tx_count, tx_bytes, (u32)((u64)tx_bytes * 8000 / (u64)elapsed_us));
        atbm_printk_err("RX: %u pkts, %u bus-bytes, %u Kbps\n", rx_count, rx_bytes, (u32)((u64)rx_bytes * 8000 / (u64)elapsed_us));
        if(t->tx_rx == 0)
            atbm_printk_err("Config: ratio=%u:1, ptk_len=%u\n", t->tx_per_rx, t->ptk_len);
        if(t->tx_rx == 1)
            atbm_printk_err("Config: ratio=1:%u, ptk_len=%u\n", t->tx_per_rx, t->ptk_len);
        atbm_printk_err("=====================================\n");

        complete(&t->rx_done);
        atbm_printk_err("wakeup\n");

    }
exit:
	return ret;
}
struct atbm_perf_req *atbm_perf_alloc_req(size_t priv_len,enum atbm_perf_mode mode,struct atbm_perf_ops *ops)
{
    struct atbm_perf_req *req;

    req = atbm_kzalloc(ALIGN(sizeof(struct atbm_perf_req),64)+priv_len,GFP_KERNEL);

    if(req == NULL){
        goto exit;
    }

    req->priv = (void *)((u8*)req + ALIGN(sizeof(struct atbm_perf_req),64));
    req->ops  = ops;        

    kref_init(&req->ref);
    //atbm_printk_init("%s:req[%pK]\n",__func__,req);

exit:
    return req;
}
static void atbm_perf_req_ref_release(struct kref *ref)
{
	//atbm_printk_err("%s: Enter\n",__func__);//xingyanyu
    struct atbm_perf_req *req = container_of(ref,struct atbm_perf_req,ref);
    
    //atbm_printk_err("%s:req[%pK]\n",__func__,req);

    atbm_kfree(req);
} 
void atbm_perf_req_release(struct atbm_perf_req *req)
{
	//atbm_printk_err("%s: Enter\n",__func__);//xingyanyu
    kref_put(&req->ref,atbm_perf_req_ref_release);
}
bool __atbm_perf_req_peak(struct atbm_common *hw_priv,enum atbm_perf_mode mode)
{
    struct atbm_perf_manager *perf = &hw_priv->perf;
    struct atbm_perf_req *req = NULL;

    req= perf->first;

    if((req) && (req->mode != mode)){
        atbm_printk_debug("%s:mode not match(%d:%d)\n",__func__,mode,req->mode);
        goto not_found;
    }

    if(req){
      goto found;
    }

    if(list_empty(&perf->req)){
        goto not_found;
    }

    req = list_first_entry(&perf->req,struct atbm_perf_req,head);

    if(req->mode != mode){
        atbm_printk_debug("%s:mode %d %d\n",__func__,mode,req->mode);
        goto not_found;
    }
found:
    return true;

not_found:
    return false;
}

static struct atbm_perf_req *atbm_perf_get_first(struct atbm_common *hw_priv)
{
	//atbm_printk_err("%s: Enter\n",__func__);//xingyanyu
    struct atbm_perf_manager *perf = &hw_priv->perf;
    struct atbm_perf_req *first;

    spin_lock_bh(&perf->lock);
    
    first = perf->first;

    if(first){
        goto exit;
    }

    if(list_empty(&perf->req)){
        //atbm_printk_err("%s:empty\n",__func__);
        goto exit;
    }

    first = list_first_entry(&perf->req,struct atbm_perf_req,head);

    first->counter = 0;
    first->total_len = 0;
    
    list_del(&first->head);
    perf->n_reqs --;
    perf->first = first;

    first->start = ktime_get();


exit:
    spin_unlock_bh(&perf->lock);
    //atbm_printk_err("%s:first(%pK)\n",__func__,first);
    return first;
}

static void atbm_perf_free_req(struct atbm_common *hw_priv,struct atbm_perf_req *req)
{
	//atbm_printk_err("%s: Enter\n",__func__);//xingyanyu
    struct atbm_perf_manager *perf = &hw_priv->perf;

    spin_lock_bh(&perf->lock);
    
    if(perf->first == req){
        perf->first = NULL;
    }else {
        list_del(&req->head);
    }

    atbm_perf_req_release(req);

    spin_unlock_bh(&perf->lock);
}
void atbm_perf_req_get(struct atbm_perf_req *req)
{
    kref_get(&req->ref);
}

void atbm_perf_init(struct atbm_common *hw_priv)
{
    struct atbm_perf_manager *perf = &hw_priv->perf;

    INIT_LIST_HEAD(&perf->req);
    spin_lock_init(&perf->lock);
    perf->n_reqs = 0;

}
void atbm_perf_exit(struct atbm_common *hw_priv)
{
    struct atbm_perf_manager *perf = &hw_priv->perf;

    spin_lock_bh(&perf->lock);

    while(!list_empty(&perf->req)){
        struct atbm_perf_req *req = list_first_entry(&perf->req,struct atbm_perf_req,head);

        list_del(&req->head);

        perf->n_reqs --;
        
        atbm_kfree(req);
    }
    
    WARN_ON(perf->n_reqs);

    if(perf->first){
        atbm_kfree(perf->first);
        perf->first = NULL;
    }

    spin_unlock_bh(&perf->lock);

}
bool atbm_perf_get_tx(struct hif_tx_encap *encap)
{
	//atbm_printk_err("%s:PERF TX DATA\n",__func__);//xingyanyu
    struct atbm_common *hw_priv = encap->hw_priv;
    struct atbm_perf_req *req;
    struct sdio_scatterlist *entry = encap->entry;
    
    encap->tx_len = 0;

    atbm_printk_debug("%s\n",__func__);

next_req:
    req = atbm_perf_get_first(hw_priv);

    if(req == NULL){
        goto exit;
    }

    //atbm_printk_err("%s: mode[%d],len[%d],num[%d]\n",__func__,req->mode,req->len,req->num);
   
    if((req->ops == NULL) || (req->ops->tx == NULL)){
        goto free;
    }

    switch(req->ops->tx(encap,req)){
	//atbm_printk_always("Point %d: %s; req->ops->tx return %d\n",__LINE__, __func__, req->ops->tx(encap,req)); //xingyanyu
    case ATBM_PERF_RESULT_NORMAL:
        goto exit;
    case ATBM_PERF_RESULT_NEXT:
        goto next;
    case ATBM_PERF_RESULT_FREE:
       // atbm_printk_err("%s,%d:req free\n",__func__, __LINE__);//xingyanyu
        goto free;
    case ATBM_PERF_RESULT_MISMATCH:
        goto exit;
    }
exit:
    return encap->tx_len ? true:false;
free:
	//atbm_printk_err("%s,%d:req free\n",__func__, __LINE__);//xingyanyu
    atbm_perf_free_req(hw_priv,req);
    goto exit;
next:
    atbm_perf_free_req(hw_priv,req);
    goto next_req;
}
bool atbm_perf_receive(struct wsm_rx_encap *encap)
{
	//atbm_printk_err("%s: Enter\n",__func__);//xingyanyu
    struct atbm_perf_req *req;
    bool res = false;
    atbm_printk_debug("%s\n",__func__);
next_req:
    req = atbm_perf_get_first(encap->hw_priv);

    if(req == NULL){
        goto exit;
    }

    if((req->ops == NULL) || (req->ops->rx == NULL)){
        goto exit;
    }

    switch(req->ops->rx(encap,req)){
    case ATBM_PERF_RESULT_NORMAL:
        res = true;
        goto exit;
    case ATBM_PERF_RESULT_NEXT:
        goto next;
    case ATBM_PERF_RESULT_FREE:
        res = true;
        goto free;
    case ATBM_PERF_RESULT_MISMATCH:
        goto exit;
    }
      
exit:
    return res;
free:
    atbm_perf_free_req(encap->hw_priv,req);
    goto exit;
next:
    atbm_perf_free_req(encap->hw_priv,req);
    goto next_req;
}
#endif



static bool atbm_rx_wsm_cmd_bh_cb(struct wsm_rx_encap *encap,struct sk_buff* skb);

/* Must be called from BH thraed. */
void atbm_enable_powersave(struct atbm_vif *priv,
			     bool enable)
{
	atbm_dbg(ATBM_APOLLO_DBG_MSG, "[BH] Powerave is %s.\n",
			enable ? "enabled" : "disabled");
	priv->powersave_enabled = enable;
}

void atbm_bh_wakeup(struct atbm_common *hw_priv)
{
	atbm_dbg(ATBM_APOLLO_DBG_MSG, "[BH] wakeup.\n");
	if(hw_priv->sbus_ops->sbus_xmit_schedule)
		hw_priv->sbus_ops->sbus_xmit_schedule(hw_priv->sbus_priv);
	else if (atomic_add_return(1, &hw_priv->bh_tx) == 1){
		wake_up(&hw_priv->bh_wq);
	}
}

int wsm_release_vif_tx_buffer(struct atbm_common *hw_priv, int if_id,
				int count)
{
	int ret = 0;

	spin_lock_bh(&hw_priv->tx_com_lock);
	hw_priv->hw_bufs_used_vif[if_id] -= count;

	if (WARN_ON(hw_priv->hw_bufs_used_vif[if_id] < 0)){
		atbm_printk_err( "%s:[%d][%d]\n",__func__,if_id,hw_priv->hw_bufs_used_vif[if_id]);
		hw_priv->hw_bufs_used_vif[if_id] = 0;
		//BUG_ON(1);
		//ret = -1;
	}

	spin_unlock_bh(&hw_priv->tx_com_lock);

	if (!hw_priv->hw_bufs_used_vif[if_id])
		wake_up(&hw_priv->bh_evt_wq);

	return ret;
}


int wsm_release_vif_tx_buffer_Nolock(struct atbm_common *hw_priv, int if_id,
				int count)
{
	int ret = 0;

	hw_priv->hw_bufs_used_vif[if_id] -= count;

	if (!hw_priv->hw_bufs_used_vif[if_id])
		wake_up(&hw_priv->bh_evt_wq);

	if (WARN_ON(hw_priv->hw_bufs_used_vif[if_id] < 0)){
		atbm_printk_err( "%s:[%d][%d]\n",__func__,if_id,hw_priv->hw_bufs_used_vif[if_id]);
		hw_priv->hw_bufs_used_vif[if_id] =0;
		//BUG_ON(1);
		//ret = -1;
	}

	return ret;
}
void atbm_monitor_pc(struct atbm_common *hw_priv)
{
	u32 testreg1[10] = {0};
	u32 testreg_pc = 0;
	u32 testreg_ipc = 0;
	u32 val28;
	u32 val20;
	int i = 0;

	if (hw_priv->chip_version == RHEA){
		atbm_direct_write_reg_32(hw_priv,0x16100050,5);
	}else{
		atbm_direct_write_reg_32(hw_priv,0x16100050,1);
	}
	//atbm_direct_read_reg_32(hw_priv,0x18e00014,&testreg1);
	atbm_direct_read_reg_32(hw_priv,0x16100054,&testreg_pc);
	atbm_direct_read_reg_32(hw_priv,0x16100058,&testreg_ipc);
	atbm_direct_read_reg_32(hw_priv,0x16101028,&val28);
	atbm_direct_read_reg_32(hw_priv,0x16101020,&val20);
	//atbm_direct_read_reg_32(hw_priv,0x16400000,&testreg_uart);

	for(i=0;i<10;i++){
		atbm_direct_read_reg_32(hw_priv,hw_priv->wsm_caps.exceptionaddr+4*i+4,&testreg1[i]);
	}
	atbm_direct_write_reg_32(hw_priv,0x16100050,0);

	atbm_printk_err("ERROR !! pc:[%x],ipc[%x] \n",testreg_pc,testreg_ipc);
	atbm_printk_err("ERROR !! reg0:[%x],reg1[%x],reg2[%x],reg3[%x],reg4[%x],reg5[%x],reg6[%x] \n",
														testreg1[0],
														testreg1[1],
														testreg1[2],
														testreg1[3],
														testreg1[4],
														testreg1[5],
														testreg1[6]);

	atbm_printk_err( "[PC]:0x16101028(%x)\n",val28);	
	atbm_printk_err( "[PC]:0x16101020(%x)\n",val20);
	
}


#ifdef	ATBM_WIFI_QUEUE_LOCK_BUG

void atbm_set_priv_queue_cap(struct atbm_vif *priv)
{
	struct atbm_common	*hw_priv = priv->hw_priv;
	struct atbm_vif *other_priv;
	u8 i = 0;

	priv->queue_cap = ATBM_QUEUE_SINGLE_CAP;
	atbm_for_each_vif(hw_priv, other_priv, i) {
		if(other_priv == NULL)
			continue;
		if(other_priv == priv)
			continue;
		if(other_priv->join_status <=  ATBM_APOLLO_JOIN_STATUS_MONITOR)
			continue;
		other_priv->queue_cap = ATBM_QUEUE_COMB_CAP;
		priv->queue_cap = ATBM_QUEUE_COMB_CAP;
	}

}

void atbm_clear_priv_queue_cap(struct atbm_vif *priv)
{
	struct atbm_common	*hw_priv = priv->hw_priv;
	struct atbm_vif *other_priv;
	struct atbm_vif *prev_priv = NULL;
	u8 i = 0;

	priv->queue_cap = ATBM_QUEUE_DEFAULT_CAP;

	atbm_for_each_vif(hw_priv, other_priv, i) {

		if(other_priv == NULL)
			continue;
		if(other_priv == priv)
			continue;
		if(other_priv->join_status <=  ATBM_APOLLO_JOIN_STATUS_MONITOR)
			continue;
		
		other_priv->queue_cap = ATBM_QUEUE_SINGLE_CAP;

		if(prev_priv == NULL){
			prev_priv = other_priv;
			continue;
		}

		prev_priv->queue_cap = ATBM_QUEUE_COMB_CAP;
		other_priv->queue_cap = ATBM_QUEUE_COMB_CAP;
		prev_priv = other_priv;
		
	}
}
#endif

void print_efuse_details(struct atbm_common *hw_priv,struct efuse_headr *efuse_save)
{
	if((NULL == hw_priv) || (NULL == efuse_save))
	{
		atbm_printk_err("Invalid ptr\n");
		return;
	}

	atbm_printk_always("specific:%d\n", efuse_save->specific);
	atbm_printk_always("version:%d\n", efuse_save->version);
	atbm_printk_always("dcxo_trim:%d\n", efuse_save->dcxo_trim);
	atbm_printk_always("delta_gain1:%d\n", efuse_save->delta_gain1);
	atbm_printk_always("delta_gain2:%d\n", efuse_save->delta_gain2);
	atbm_printk_always("delta_gain3:%d\n", efuse_save->delta_gain3);
	atbm_printk_always("Tj_room:%d\n", efuse_save->Tj_room);
	atbm_printk_always("topref_ctrl_bias_res_trim:%d\n", efuse_save->topref_ctrl_bias_res_trim);
	atbm_printk_always("PowerSupplySel:%d\n", efuse_save->PowerSupplySel);
	atbm_printk_always("mac:%02x:%02x:%02x:%02x:%02x:%02x\n", efuse_save->mac[0],efuse_save->mac[1],efuse_save->mac[2],
		efuse_save->mac[3],efuse_save->mac[4],efuse_save->mac[5]);
	if(hw_priv->chip_version == OCEANUS)
	{
		atbm_printk_always("delta_gain1_5g :%d\n", efuse_save->delta_gain1_5g);
		atbm_printk_always("delta_gain2_5g:%d\n", efuse_save->delta_gain2_5g);
		atbm_printk_always("delta_gain3_5g:%d\n", efuse_save->delta_gain3_5g);
		atbm_printk_always("delta_gain4_5g :%d\n", efuse_save->delta_gain4_5g);
		atbm_printk_always("delta_gain5_5g:%d\n", efuse_save->delta_gain5_5g);
		atbm_printk_always("delta_gain6_5g:%d\n", efuse_save->delta_gain6_5g);
		atbm_printk_always("delta_gain7_5g :%d\n", efuse_save->delta_gain7_5g);
		atbm_printk_always("delta_gain8_5g:%d\n", efuse_save->delta_gain8_5g);
		atbm_printk_always("delta_gain9_5g:%d\n", efuse_save->delta_gain9_5g);
		atbm_printk_always("delta_gain10_5g :%d\n", efuse_save->delta_gain10_5g);
	}
	
}

int atbm_save_efuse(struct atbm_common *hw_priv,struct efuse_headr *efuse_save)
{
	int ret = 0;
	int iResult=0;
	//struct atbm_vif *vif;
	struct efuse_headr efuse_bak;
	int efuseLen = 0;
	
	/*
	*LMC_STATUS_CODE__EFUSE_VERSION_CHANGE	failed because efuse version change  
	*LMC_STATUS_CODE__EFUSE_FIRST_WRITE, 		failed because efuse by first write   
	*LMC_STATUS_CODE__EFUSE_PARSE_FAILED,		failed because efuse data wrong, cannot be parase
	*LMC_STATUS_CODE__EFUSE_FULL,				failed because efuse have be writen full
	*/
	if(IS_OCEANUS_LITE(hw_priv->chip_id))
		efuseLen = sizeof(struct efuse_headr);//oceanuslite
	else if(IS_OCEANUS(hw_priv->chip_id))
		efuseLen = sizeof(struct efuse_headr_mid);//oceanus
	else
		efuseLen = sizeof(struct efuse_headr_old);//cronus/cronuslite/demeter
	
	ret = wsm_efuse_change_data_cmd(hw_priv, efuse_save,0);
	if (ret == LMC_STATUS_CODE__EFUSE_FIRST_WRITE)
	{
		atbm_printk_err("first write\n");
		iResult = -3;
	}else if (ret == LMC_STATUS_CODE__EFUSE_PARSE_FAILED)
	{
		atbm_printk_err("parse failed\n");
		iResult = -4;
	}else if (ret == LMC_STATUS_CODE__EFUSE_FULL)
	{
		atbm_printk_err("efuse full\n");
		iResult = -5;
	}else if (ret == LMC_STATUS_CODE__EFUSE_VERSION_CHANGE)
	{
		atbm_printk_err("efuse version change\n");
		iResult = -6;
	}else
	{
		iResult = 0;
	}
	if (iResult == 0)
	{
		//frame_hexdump("efuse_d", efuse_save, sizeof(struct efuse_headr));
		memset(&efuse_bak,0,sizeof(struct efuse_headr));
		wsm_get_efuse_data(hw_priv,(void *)&efuse_bak, sizeof(struct efuse_headr));

		if(efuse_bak.specific != 0)
		{
			//sigmastar oid
			efuse_save->specific = efuse_bak.specific;
		}
		
		if(memcmp((void *)&efuse_bak, efuse_save, efuseLen) !=0)
		{
			atbm_printk_err("efuse_write:\n");
			print_efuse_details(hw_priv, efuse_save);
			atbm_printk_err("efuse_read:\n");
			print_efuse_details(hw_priv, &efuse_bak);
			iResult = -2;
		}else
		{
			iResult = 0;
		}
	}
	return iResult;
}

/**
 * @brief 销毁所有 WSM 命令，取消正在执行的命令
 *
 * 此函数在错误恢复流程中被调用，用于取消当前正在执行的 WSM 命令，
 * 并清理相关的状态和资源。
 *
 * **执行流程**:
 * 1. **取消当前 WSM 命令**:
 *    - 设置 `cmd = 0xFFFF`（标记为无效）
 *    - 设置 `ret = -1`（返回错误）
 *    - 设置 `done = 1`（标记为完成）
 *    - 唤醒等待命令完成的线程（`wake_up(&hw_priv->wsm_cmd_wq)`）
 * 2. **刷新工作队列**: 调用 `atbm_flush_workqueue()` 确保所有工作已完成
 * 3. **取消扫描**（如果正在进行）:
 *    - 如果扫描正在进行且状态不是超时，则强制停止扫描
 *    - 调用 `atbm_scan_timeout()` 处理扫描超时
 * 4. **释放 WSM 操作锁**:
 *    - 删除 PM 定时器（`atbm_del_timer_sync()`）
 *    - 如果 PM 正在运行，则停止并释放操作锁
 *
 * @param hw_priv 硬件私有数据结构指针
 *
 * @see wsm_oper_unlock() - 释放 WSM 操作锁
 * @see atbm_scan_timeout() - 扫描超时处理函数
 * @see doc/芯片错误恢复代码说明.md - 错误恢复机制详细说明
 */
void atbm_destroy_wsm_cmd(struct atbm_common *hw_priv)
{
	/*
	*cancle cmd,return err;
	*/
	spin_lock_bh(&hw_priv->wsm_cmd.lock);
	if(hw_priv->wsm_cmd.cmd != 0xFFFF){
		hw_priv->wsm_cmd.ret = -1;
		hw_priv->wsm_cmd.done = 1;
		hw_priv->wsm_cmd.cmd = 0xFFFF;
		if(hw_priv->wsm_cmd.ptr){
			hw_priv->wsm_cmd.ptr = NULL;
		}else {
		}
		wake_up(&hw_priv->wsm_cmd_wq);
	}
	spin_unlock_bh(&hw_priv->wsm_cmd.lock);
	/*
	*flush work
	*/
	atbm_flush_workqueue(hw_priv->workqueue);
	atbm_printk_exit("Flush hw_priv->workqueue\n");
	/*
	*release scan 
	*/
	if(atomic_read(&hw_priv->scan.in_progress)&&(hw_priv->scan.status != -ETIMEDOUT) &&
	   (atbm_hw_cancel_delayed_work(&hw_priv->scan.timeout,true) > 0)){
	    
	    wsm_oper_unlock(hw_priv);
	    /*
		*scan is running,wait timeout.....
		*/
		hw_priv->scan.status = 1;
		/*
		*force scan stop
		*/
		hw_priv->scan.req = NULL;
		
	    atbm_printk_exit("scan running,try to cancle\n");
		atbm_scan_timeout(&hw_priv->scan.timeout.work);
	}
	atbm_printk_exit("Flush pm and scan\n");
	/*
	*try to release wsm_oper_unlock
	*/
	atbm_del_timer_sync(&hw_priv->wsm_pm_timer);
	spin_lock_bh(&hw_priv->wsm_pm_spin_lock);
	if(atomic_read(&hw_priv->wsm_pm_running) == 1){
		atomic_set(&hw_priv->wsm_pm_running, 0);
		wsm_oper_unlock(hw_priv);
		atbm_release_suspend(hw_priv);
		atbm_printk_exit("%s,up pm lock\n",__func__);
	}
	spin_unlock_bh(&hw_priv->wsm_pm_spin_lock);

	/*
	*scan cmd may be need comp event
	*/
	if(down_trylock(&hw_priv->scan.lock)){
		WARN_ON(1);
	}else {
		up(&hw_priv->scan.lock);
	}
	synchronize_net();
}
/**
 * @brief 重新加载固件和初始化 LMAC
 * 
 * @details 在 USB 接口唤醒时，重新加载固件和初始化 LMAC。此函数用于恢复硬件状态，
 *          包括重新下载固件、重新初始化 LMAC 状态、恢复硬件寄存器状态和配置。
 * 
 * **主要步骤**:
 * 1. **重新加载固件**: 重新下载固件到硬件
 * 2. **初始化 LMAC**: 调用 `lmac_restart()`（通过 `hw_priv->sbus_ops->lmac_restart()`）
 *    重新初始化 LMAC 状态
 * 3. **恢复硬件状态**: 恢复硬件寄存器状态和配置
 * 
 * **线程上下文**:
 * - 调用上下文: USB resume 流程（`__atbm_usb_resume_comm()`）
 * - 可能阻塞: 是（等待固件下载、等待 LMAC 初始化）
 * 
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * 
 * @return 0 成功，负数表示错误
 * 
 * @note 此函数主要用于 USB 接口的 resume 流程
 * @note `lmac_restart()` 是硬件接口函数，USB 接口的实现为 `atbm_lmac_restart()`，
 *       SDIO 接口的实现为 `atbm_sdio_lmac_restart()`
 * @note 在 WOW 模式下，通常不需要重新加载固件
 * 
 * @see __atbm_usb_resume_comm() - USB 通用 resume 函数
 * @see __atbm_usb_hw_suspend() - USB 硬件 suspend 函数
 * @see doc/休眠唤醒流程说明.md - 完整的休眠唤醒流程说明
 */
/**
 * @brief 重新加载固件并初始化 LMAC
 *
 * 此函数在错误恢复流程中被调用，负责重新加载固件到芯片并完成初始化。
 *
 * **执行流程**:
 * 1. 设置 `wsm_caps.firmwareReady = 0`，标记固件未就绪
 * 2. 调用 `atbm_load_firmware()` 加载固件（下载 ITCM、DTCM 和 SRAM 数据）
 * 3. 等待固件就绪（`wait_event_interruptible_timeout()`，超时 3 秒）
 * 4. 清除 `bh_halt` 标志（`atomic_xchg(&hw_priv->bh_halt, 0)`）
 * 5. 调用 `atbm_firmware_init_check()` 检查固件初始化
 * 6. 为每个接口设置操作模式（`wsm_set_operational_mode()`，`wsm_power_mode_quiescent`）
 * 7. 为每个接口启用多 TX 确认（`wsm_use_multi_tx_conf(hw_priv, true, if_id)`）
 *
 * @param hw_priv 硬件私有数据结构指针
 *
 * @return 0 成功，负数表示失败
 *   - 0: 固件重新加载成功
 *   - -1: 固件加载失败或等待固件就绪超时
 *
 * @see atbm_load_firmware() - 加载固件函数
 * @see atbm_firmware_init_check() - 检查固件初始化函数
 * @see wsm_set_operational_mode() - 设置操作模式函数
 * @see wsm_use_multi_tx_conf() - 启用多 TX 确认函数
 * @see doc/芯片错误恢复代码说明.md - 错误恢复机制详细说明
 */
int atbm_reinit_firmware(struct atbm_common *hw_priv)
{
	struct wsm_operational_mode mode = {
		.power_mode = wsm_power_mode_quiescent,
		.disableMoreFlagUsage = true,
	};
	int ret = 0;
	u8 if_id = 0;

	/*
	*load firmware
	*/
	hw_priv->wsm_caps.firmwareReady = 0;
	ret = atbm_load_firmware(hw_priv);
	if (ret){
		atbm_printk_err( "atbm_load_firmware ERROR!\n");
		goto error_reload;
	}
	atbm_printk_init("mdelay wait wsm_startup_done  !!\n");
	if (wait_event_interruptible_timeout(hw_priv->wsm_startup_done,
			hw_priv->wsm_caps.firmwareReady,3*HZ)<=0){
		atbm_printk_err("%s: reload fw err\n",__func__);
		ret = -1;
		goto error_reload;
	}
	atomic_xchg(&hw_priv->bh_halt,0);
	atbm_firmware_init_check(hw_priv);
	for (if_id = 0; if_id < ABwifi_get_nr_hw_ifaces(hw_priv); if_id++) {
		/* Set low-power mode. */
		ret = wsm_set_operational_mode(hw_priv, &mode, if_id);
		if (ret) {
			WARN_ON(1);
			goto error_reload;
		}
		/* Enable multi-TX confirmation */
		ret = wsm_use_multi_tx_conf(hw_priv, true, if_id);
		if (ret) {
			ret = 0;
		}
	}
	
error_reload:
	return ret;
}
/**
 * @brief 刷新 RX 缓冲区，清空所有待处理的接收数据包
 *
 * 此函数在错误恢复流程中被调用，用于清空 `rx_frame_queue` 中的所有 skb，
 * 释放所有待处理的接收数据包。
 *
 * **功能**:
 * - 从 `rx_frame_queue` 中逐个取出 skb
 * - 释放每个 skb（`atbm_dev_kfree_skb()`）
 * - 直到队列为空
 *
 * @param hw_priv 硬件私有数据结构指针
 *
 * @return 0 总是返回成功
 *
 * @see atbm_skb_dequeue() - 从队列中取出 skb
 * @see doc/芯片错误恢复代码说明.md - 错误恢复机制详细说明
 */
int atbm_rx_bh_flush(struct atbm_common *hw_priv)
{
	struct sk_buff *skb ;

	while ((skb = atbm_skb_dequeue(&hw_priv->rx_frame_queue)) != NULL) {
		//printk("test=====>atbm_kfree skb %p \n",skb);
		atbm_dev_kfree_skb(skb);
	}
	return 0;
}
/**
 * @brief 设置 BH halt 标志，触发错误恢复流程
 *
 * 此函数是错误恢复机制的入口点。当驱动检测到严重错误（如 TX 超时、Assert、
 * 序列号错误、硬件通信异常等）时，调用此函数触发固件重启流程。
 *
 * **功能**:
 * - 原子性地增加 `bh_halt` 计数
 * - 如果这是第一次调用（计数为 1），则：
 *   - 标记设备为未插入状态（`atbm_pluged = 0`）
 *   - 唤醒 BH 线程（`wake_up(&hw_priv->bh_wq)`）
 *
 * **注意**: 此函数不会直接调用 `lmac_restart()`，而是通过唤醒 BH 线程，
 * 由 BH 线程检测到 `bh_halt` 标志后调用 `lmac_restart()`。
 *
 * **调用时机**:
 * - TX Timeout: `wsm_flush_tx()` 检测到 TX 确认超时
 * - Assert: `atbm_rx_wsm_cmd_bh_cb()` 接收到 WSM Exception 消息（0x0800）
 * - 序列号错误: `atbm_sdio_process_read_data()` 检测到 RX 序列号不连续
 * - 硬件通信异常: SDIO/USB 接口通信失败
 *
 * @param hw_priv 硬件私有数据结构指针
 *
 * @see atbm_sdio_lmac_restart() - SDIO 接口重启函数
 * @see atbm_lmac_restart() - USB 接口重启函数
 * @see doc/芯片错误恢复代码说明.md - 错误恢复机制详细说明
 */
void atbm_bh_halt(struct atbm_common *hw_priv)
{

#ifdef SDIO_BUS
	if (hw_priv->sdio_status == 1 && atomic_add_return(1, &hw_priv->bh_halt) == 1){
		atomic_set(&hw_priv->atbm_pluged,0);
		wake_up(&hw_priv->bh_wq);
	}
#else
	if (atomic_add_return(1, &hw_priv->bh_halt) == 1){
		atomic_set(&hw_priv->atbm_pluged,0);
		wake_up(&hw_priv->bh_wq);
	}
#endif 
}

int atbm_do_update_frame(struct ieee80211_hw *hw,struct ieee80211_vif *vif,
                          struct sk_buff *frame,
                          enum ieee80211_set_frame_type type)
{
    if(type == IEEE80211_SET_FRAME_TYPE_PROBE_REQ){
        return atbm_set_probe_req(hw,vif,frame);
    }

    return -ENOTSUPP;
}

void  atbm_bh_multrx_trace(struct atbm_common *hw_priv,u8 n_rx)
{
	hw_priv->multrx_trace[hw_priv->multrx_index++] = n_rx;
	hw_priv->multrx_index &= (64-1);
}
static u8 atbm_rx_need_alloc_skb(int wsm_id)
{
	int id = (wsm_id  & ~WSM_TX_LINK_ID(WSM_TX_LINK_ID_MAX));

	return (id==WSM_RECEIVE_INDICATION_ID)||(id == WSM_SMARTCONFIG_INDICATION_ID);
}
#ifdef  CONFIG_SUPPORT_HIF_TRACE
/**
 * @brief 获取 HIF 跟踪使用的 skb 缓冲区
 * 
 * @details 从硬件私有数据的跟踪结构中获取预分配的 skb 缓冲区，
 *          用于存储 HIF 跟踪信息。每次使用前会清空缓冲区内容。
 * 
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * 
 * @return 指向 skb 缓冲区的指针
 * 
 * @note 此函数会清空 skb 缓冲区（atbm_skb_trim），确保缓冲区为空
 * @note 如果 trace_skb 为 NULL，会触发 BUG_ON
 * 
 * @see atbm_hif_trace_init() - 初始化时分配 trace_skb
 * @see atbm_hif_trace_process_miss() - 处理丢失消息时使用此函数
 */
static struct sk_buff* atbm_hif_trace_skb_get(struct atbm_common *hw_priv)
{
	BUG_ON(hw_priv->trace.trace_skb == NULL);
	atbm_skb_trim(hw_priv->trace.trace_skb,0);
	return atbm_skb_get(hw_priv->trace.trace_skb);
}

/**
 * @brief 准备 HIF 跟踪，定位跟踪附加信息位置
 * 
 * @details 在接收 WSM 消息后，定位消息末尾的 HIF 跟踪附加信息。
 *          HIF 跟踪附加信息位于 WSM 消息数据之后，4 字节对齐的位置。
 * 
 * **计算方式**:
 * - trace = (u8*)wsm + ALIGN(le16_to_cpu(wsm->len), 4)
 * - 附加信息位置 = WSM 消息起始地址 + 4 字节对齐后的消息长度
 * 
 * @param encap 指向 wsm_rx_encap 结构体的指针，包含 WSM 消息和硬件私有数据
 * 
 * @note 此函数在接收 WSM 消息后立即调用，用于定位跟踪附加信息
 * @note 附加信息包含固件发送的历史记录索引和地址信息
 * 
 * @see atbm_hif_trace_post() - 处理跟踪附加信息
 * @see atbm_rx_wsm_cmd_bh_cb() - WSM 消息接收处理函数
 */
static void atbm_hif_trace_prepare(struct wsm_rx_encap *encap)
{
	encap->trace  = (u8*)(encap->wsm) + ALIGN(le16_to_cpu(encap->wsm->len),4);
}

/**
 * @brief 处理 HIF 跟踪附加信息，检测消息丢失
 * 
 * @details 在接收 WSM 消息后，处理消息末尾的 HIF 跟踪附加信息。
 *          通过比较固件发送的历史记录索引和驱动期望的索引，检测是否有消息丢失。
 *          如果检测到消息丢失或系统处于挂起状态，创建跟踪索引并加入跟踪列表。
 * 
 * **处理流程**:
 * 1. **提取跟踪信息**: 从附加信息中提取历史记录索引（histories）和地址（sm_addr）
 * 2. **检测消息丢失**: 
 *    - 如果系统处于挂起状态（encap->suspend == true），记录跟踪索引
 *    - 如果历史记录索引与期望索引不匹配（trace->wsm_trace != histories），说明有消息丢失
 * 3. **创建跟踪索引**: 
 *    - 分配 hif_tracing_index 结构体
 *    - 记录起始索引和地址（start_idx, start_addr）
 *    - 记录结束索引和地址（end_idx, end_addr）
 *    - 加入跟踪列表（trace->trace）
 * 4. **唤醒 BH 线程**: 如果这是第一个跟踪索引（bh_tracehif 从 0 变为 1），唤醒 BH 线程处理
 * 5. **更新跟踪状态**: 更新 wsm_trace 和 wsm_trace_addr
 * 
 * @param encap 指向 wsm_rx_encap 结构体的指针，包含 WSM 消息、跟踪附加信息和硬件私有数据
 * 
 * @note 此函数在 atbm_hif_trace_prepare() 之后调用
 * @note 如果检测到消息丢失，会创建跟踪索引，由 BH 线程后续处理
 * @note 跟踪索引用于记录丢失消息的范围，BH 线程会从硬件读取这些消息
 * 
 * @see atbm_hif_trace_prepare() - 准备 HIF 跟踪
 * @see atbm_hif_trace_process() - BH 线程处理跟踪索引
 * @see atbm_rx_wsm_cmd_bh_cb() - WSM 消息接收处理函数
 */
static void atbm_hif_trace_post(struct wsm_rx_encap *encap)
{
	struct wsm_hif_append *append = encap->trace;
	struct hif_trace *trace =  &encap->hw_priv->trace;
	u32 histories ;
	u32 addr;
	BUG_ON(encap->trace == NULL);

	histories = __le32_to_cpu(append->histories);
	addr      = __le32_to_cpu(append->sm_addr);
	
	if(unlikely((encap->suspend == true) || 
	 	(trace->wsm_trace != histories))){
		struct hif_tracing_index *index;

		index = atbm_kzalloc(sizeof(struct hif_tracing_index), GFP_ATOMIC);
		
		if(index){
			index->start_idx  = trace->wsm_trace;
			index->start_addr = trace->wsm_trace_addr;

			index->end_idx    = histories;
			index->end_addr   = append->sm_addr;

			spin_lock_bh(&trace->lock);
			list_add_tail(&index->head,&trace->trace);

			if (atomic_add_return(1, &trace->bh_tracehif) == 1){
				wake_up(&encap->hw_priv->bh_wq);
			}
			spin_unlock_bh(&trace->lock);
		}
	}

	encap->hw_priv->trace.wsm_trace      = histories + 1;
	encap->hw_priv->trace.wsm_trace_addr = addr + 12;
	
}
/**
 * @brief 初始化 HIF 跟踪模块
 * 
 * @details 初始化 HIF（Host Interface）跟踪功能，用于检测和恢复 USB 接口传输过程中丢失的消息。
 *          分配跟踪缓冲区，初始化跟踪列表和锁。
 * 
 * **初始化内容**:
 * 1. **初始化原子变量**: 设置 bh_tracehif 为 0，表示没有待处理的跟踪
 * 2. **分配跟踪缓冲区**: 分配 1024 字节的 skb 缓冲区，用于存储跟踪信息
 * 3. **初始化锁**: 初始化跟踪列表的保护锁
 * 4. **初始化跟踪列表**: 初始化跟踪索引链表
 * 
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * 
 * @return true 成功，false 失败（内存分配失败）
 * 
 * @note 此函数在驱动初始化时调用（atbm_core_init）
 * @note 仅用于 USB 接口，SDIO 接口不使用 HIF 跟踪功能
 * @note 如果内存分配失败，返回 false，驱动初始化会失败
 * 
 * @see atbm_hif_trace_exit() - 退出 HIF 跟踪模块
 * @see atbm_core_init() - 核心层初始化函数
 */
bool atbm_hif_trace_init(struct atbm_common *hw_priv)
{
	struct hif_trace *trace = &hw_priv->trace;
	
	atomic_set(&trace->bh_tracehif,0);

	trace->trace_skb = atbm_alloc_skb(1024, GFP_KERNEL);

	if(trace->trace_skb == NULL){
		return false;
	}

	spin_lock_init(&trace->lock);
	INIT_LIST_HEAD(&trace->trace);
	return true;
}

/**
 * @brief 退出 HIF 跟踪模块，释放资源
 * 
 * @details 清理 HIF 跟踪模块的所有资源，包括跟踪缓冲区和跟踪索引列表。
 *          此函数在驱动卸载时调用。
 * 
 * **清理内容**:
 * 1. **释放跟踪缓冲区**: 释放 trace_skb 缓冲区
 * 2. **清空跟踪列表**: 遍历跟踪索引链表，删除所有节点并释放内存
 * 3. **重置指针**: 将 trace_skb 设置为 NULL
 * 
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * 
 * @return true 成功
 * 
 * @note 此函数在驱动卸载时调用（atbm_core_release）
 * @note 使用自旋锁保护跟踪列表的清理操作
 * @note 如果跟踪列表为空，不会执行任何操作
 * 
 * @see atbm_hif_trace_init() - 初始化 HIF 跟踪模块
 * @see atbm_core_release() - 核心层释放函数
 */
bool atbm_hif_trace_exit(struct atbm_common *hw_priv)
{
	struct hif_trace *trace = &hw_priv->trace;
	
	if(trace->trace_skb)
		atbm_kfree_skb(trace->trace_skb);

	trace->trace_skb = NULL;

	spin_lock_bh(&trace->lock);
	
	while(!list_empty(&trace->trace)){
		struct hif_tracing_index *index = list_first_entry(&trace->trace, struct hif_tracing_index, head);
		list_del(&index->head);
		atbm_kfree(index);
	}
	
	spin_unlock_bh(&trace->lock);
	return true;
}

/**
 * @brief 重启 HIF 跟踪，清空跟踪列表并重置跟踪标志
 *
 * 此函数在 USB 接口的错误恢复流程中被调用，用于清空 HIF 跟踪列表并重置
 * 跟踪相关的标志和地址。
 *
 * **功能**:
 * 1. **清空跟踪列表**: 从 `trace->trace` 链表中删除所有跟踪索引节点并释放内存
 * 2. **重置跟踪标志**:
 *    - `atomic_set(&trace->bh_tracehif, 0)` - 清除 BH trace HIF 标志
 *    - `trace->wsm_trace = 0` - 清除 WSM trace 标志
 *    - `trace->wsm_trace_addr = 0` - 清除 WSM trace 地址
 *
 * **注意**: 此函数仅用于 USB 接口，SDIO 接口不使用 HIF 跟踪功能。
 *
 * @param hw_priv 硬件私有数据结构指针
 *
 * @see _atbm_lmac_restart() - USB 接口重启函数（调用此函数）
 * @see doc/芯片错误恢复代码说明.md - 错误恢复机制详细说明
 */
void atbm_hif_trace_restart(struct atbm_common *hw_priv)
{
	struct hif_trace *trace = &hw_priv->trace;
	
	spin_lock_bh(&trace->lock);
	
	while(!list_empty(&trace->trace)){
		struct hif_tracing_index *index = list_first_entry(&trace->trace, struct hif_tracing_index, head);
		list_del(&index->head);
		atbm_kfree(index);
	}

	atomic_set(&trace->bh_tracehif,0);

	trace->wsm_trace = 0;
	trace->wsm_trace_addr = 0;
	spin_unlock_bh(&trace->lock);
}
/**
 * @brief 检查 HIF 跟踪是否正在运行
 * 
 * @details 检查是否有待处理的 HIF 跟踪索引，即是否有消息丢失需要处理。
 *          通过检查 bh_tracehif 原子变量来判断。
 * 
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * 
 * @return true 有待处理的跟踪，false 没有待处理的跟踪
 * 
 * @note 此函数用于判断是否需要调用 atbm_hif_trace_process() 处理跟踪
 * @note 在 BH 线程中调用，用于检查是否有跟踪需要处理
 * 
 * @see atbm_hif_trace_process() - 处理 HIF 跟踪
 * @see atbm_hif_trace_post() - 创建跟踪索引时设置 bh_tracehif
 */
bool atbm_hif_trace_running(struct atbm_common *hw_priv)
{
	return atomic_read(&hw_priv->trace.bh_tracehif) ? true : false;
}

/**
 * @brief 处理 HIF 跟踪，恢复丢失的消息
 * 
 * @details 处理跟踪索引列表，从硬件读取丢失的消息并重新处理。
 *          此函数在 BH 线程中调用，用于恢复 USB 传输过程中丢失的消息。
 * 
 * **处理流程**:
 * 1. **调用预处理回调**: 如果硬件接口支持，调用 sbus_pre_hif_trace() 预处理
 * 2. **获取跟踪索引列表**: 从跟踪列表中获取所有待处理的索引（使用 list_splice_tail_init 移动）
 * 3. **处理每个跟踪索引**:
 *    - 计算丢失消息数量: miss = end_idx - start_idx
 *    - 如果丢失数量在合理范围内（0 < miss <= 15）:
 *      - 遍历每个丢失的消息索引
 *      - 计算硬件地址: addr = sm_addr + ((start_idx + idx) % 16) * 12
 *      - 从硬件读取消息信息（3 个 32 位寄存器：id/len, data1, data2）
 *      - 调用 atbm_hif_trace_process_miss() 处理丢失的消息
 *    - 如果丢失数量超出范围，标记处理失败
 * 4. **释放跟踪索引**: 处理完成后删除索引节点并释放内存
 * 5. **继续处理**: 如果跟踪列表中还有新的索引，继续处理
 * 6. **清除标志**: 处理完成后清除 bh_tracehif 标志
 * 7. **调用后处理回调**: 如果硬件接口支持，调用 sbus_post_hif_trace() 后处理
 * 
 * **硬件地址计算**:
 * - sm_addr = NumOfHwXmitedAddr + 4（硬件发送地址 + 4）
 * - 每个消息占用 12 字节（3 个 32 位寄存器）
 * - 使用模 16 运算，因为硬件使用 16 个循环缓冲区
 * 
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * 
 * @return true 处理成功，false 处理失败（读取硬件失败或丢失数量超出范围）
 * 
 * @note 此函数在 BH 线程中调用（atbm_bh_thread）
 * @note 使用自旋锁保护跟踪列表的访问
 * @note 如果读取硬件失败，会继续处理下一个消息，但返回 false
 * @note 丢失消息数量必须 <= 15，超出范围会返回 false
 * 
 * @see atbm_hif_trace_running() - 检查是否有待处理的跟踪
 * @see atbm_hif_trace_process_miss() - 处理单个丢失的消息
 * @see atbm_hif_trace_post() - 创建跟踪索引
 * @see atbm_bh_thread() - BH 线程主循环
 */
bool  atbm_hif_trace_process(struct atbm_common *hw_priv)
{
	struct list_head _list;
	struct hif_trace *trace = &hw_priv->trace;
	bool ret = true;
    u32 sm_addr = hw_priv->wsm_caps.NumOfHwXmitedAddr + 4;
	
	if(hw_priv->sbus_ops->sbus_pre_hif_trace){
		hw_priv->sbus_ops->sbus_pre_hif_trace(hw_priv->sbus_priv);
	}
	INIT_LIST_HEAD(&_list);

	spin_lock_bh(&trace->lock);
continue_tracing:
	list_splice_tail_init(&trace->trace,&_list);
	
	if(list_empty(&_list)){
		goto empty;
	}
	spin_unlock_bh(&trace->lock);
	
	while(!list_empty(&_list)){
		struct hif_tracing_index *index = list_first_entry(&_list, struct hif_tracing_index, head);
		int miss = index->end_idx - index->start_idx;

		if((miss > 0) && (miss <= 15)){
			int idx = 0;
			u32 addr;

			atbm_printk_err("%s:[%x][%x][%x][%x]\n",__func__,index->start_idx,index->start_addr,index->end_idx,index->end_addr);
			for(idx = 0;idx < miss;idx ++){
				struct wsm_hif_trace_info info;
				memset(&info,0,sizeof(struct wsm_hif_trace_info));

				addr = sm_addr + ((index->start_idx + idx)%16)*12;

				if(atbm_direct_read_reg_32(hw_priv,addr,&info) < 0){
					ret = false;
					continue;
				}

				if(atbm_direct_read_reg_32(hw_priv,addr+4,&info.data1) < 0){
					ret = false;
					continue;
				}

				if(atbm_direct_read_reg_32(hw_priv,addr+8,&info.data2) < 0){
					ret = false;
					continue;
				}

				atbm_hif_trace_process_miss(hw_priv,&info);
			}

			
		}else {
			ret = false;
		}
		list_del(&index->head);
		atbm_kfree(index);
	}

	spin_lock_bh(&trace->lock);
	if(!list_empty(&trace->trace)){
		goto continue_tracing;
	}
empty:
	atomic_xchg(&trace->bh_tracehif,0);
	spin_unlock_bh(&trace->lock);
	
	if(hw_priv->sbus_ops->sbus_post_hif_trace){
		hw_priv->sbus_ops->sbus_post_hif_trace(hw_priv->sbus_priv);
	}
	return ret;
}
/**
 * @brief HIF 跟踪检查过滤器，判断特定消息类型是否可以通过检查
 * 
 * @details 当 atbm_hif_trace_check() 检查失败时，调用此函数进一步判断。
 *          某些特殊的消息类型（如启动指示消息）即使检查失败也可以接受。
 * 
 * **过滤规则**:
 * - 消息 ID 为 0x0800：通过检查（HIF_TRACE_RESULT_COMP）
 * - 消息 ID 为 WSM_STARTUP_IND_ID：通过检查（HIF_TRACE_RESULT_COMP）
 * - 其他消息：检查失败（HIF_TRACE_RESULT_FAIL）
 * 
 * **消息 ID 提取**:
 * 1. 从 WSM ID 中提取低 12 位（& 0xFFF）
 * 2. 清除 TX Link ID 位（& ~WSM_TX_LINK_ID(WSM_TX_LINK_ID_MAX)）
 * 
 * @param wsm 指向 WSM 消息头部的指针，包含 id 字段
 * 
 * @return enum wsm_hif_trace_result
 *         - HIF_TRACE_RESULT_COMP: 检查通过（特殊消息类型）
 *         - HIF_TRACE_RESULT_FAIL: 检查失败（需要处理）
 * 
 * @note 此函数由 atbm_hif_trace_check() 在检查失败时调用
 * @note 0x0800 和 WSM_STARTUP_IND_ID 是特殊的消息类型，允许检查失败
 * 
 * @see atbm_hif_trace_check() - HIF 跟踪检查函数
 */
enum wsm_hif_trace_result atbm_hif_trace_check_filter(struct wsm_hdr *wsm)
{
	u16 msg_id = le16_to_cpu(wsm->id) & 0xFFF;
	msg_id &= ~WSM_TX_LINK_ID(WSM_TX_LINK_ID_MAX);

	if((msg_id == 0x0800) || (msg_id == WSM_STARTUP_IND_ID)){
		return HIF_TRACE_RESULT_COMP;
	}

	return HIF_TRACE_RESULT_FAIL;
}
/**
 * @brief HIF 跟踪检查函数
 * 
 * @details 验证 WSM 头部和 HIF 附加信息的完整性，用于检测数据包传输错误。
 *          检查接收长度是否与 WSM 头部声明的长度（4 字节对齐）匹配，以及
 *          WSM 头部和附加信息中的 ID 和长度是否一致。
 * 
 * **检查逻辑**:
 * 1. **长度对齐检查**: 
 *    - 计算期望长度: recv_len = ALIGN(le16_to_cpu(wsm->len), 4) + 12
 *    - 验证接收长度: recv_len == true_len 或 recv_len + 1 == true_len（允许 1 字节误差）
 * 2. **附加信息检查**: 
 *    - 定位附加信息: append = (struct wsm_hif_append *)((u8*)wsm + ALIGN(le16_to_cpu(wsm->len), 4))
 *    - 验证 ID 一致性: wsm->id == append->id
 *    - 验证长度一致性: wsm->len == append->len
 * 3. **失败处理**: 如果检查失败，调用 atbm_hif_trace_check_filter() 进一步判断
 * 
 * **返回值**:
 * - HIF_TRACE_RESULT_COMP: 检查通过
 * - HIF_TRACE_RESULT_FAIL: 检查失败（调用 atbm_hif_trace_check_filter() 进一步判断）
 * - HIF_TRACE_RESULT_IGNORE: 忽略检查（某些特殊消息类型）
 * 
 * **调用位置**:
 * - hal_apollo/apollo_usb.c:2253 - USB 接口接收数据后
 * 
 * @param wsm 指向 WSM 消息头部的指针，包含 len 和 id 字段
 * @param true_len 实际接收到的数据长度（字节）
 * 
 * @return enum wsm_hif_trace_result
 *         - HIF_TRACE_RESULT_COMP: 检查通过
 *         - HIF_TRACE_RESULT_FAIL: 检查失败
 *         - HIF_TRACE_RESULT_IGNORE: 忽略检查
 * 
 * @note 此函数用于检测 USB 接口的数据包传输错误
 * @note 允许 1 字节的长度误差，以处理某些特殊情况
 * @note 如果检查失败，会调用 atbm_hif_trace_check_filter() 进一步判断是否为可忽略的消息类型
 * 
 * @see atbm_hif_trace_check_filter() - HIF 跟踪检查过滤器
 * @see atbm_usb_receive_data_complete() - USB 接收完成回调函数
 */
enum wsm_hif_trace_result atbm_hif_trace_check(struct wsm_hdr *wsm,size_t true_len)
{
	size_t recv_len = ALIGN(le16_to_cpu(wsm->len),4) + 12;
	
	if(unlikely((recv_len != true_len) && (recv_len + 1 != true_len))){
		atbm_printk_err("%s len err(%zu)(%d)(%x)\n",__func__,true_len,le16_to_cpu(wsm->len),le16_to_cpu(wsm->id));
		goto fail;
	}else {
		struct wsm_hif_append *append;

		append = (struct wsm_hif_append *)((u8*)wsm + ALIGN(le16_to_cpu(wsm->len),4));

		if(wsm->id != append->id){
			atbm_printk_err("%s:append id err(%zu)(%d)(%x)(%x)\n",__func__,true_len,le16_to_cpu(wsm->len),
								le16_to_cpu(wsm->id),le16_to_cpu(append->id));
			goto fail;
		}

		if(wsm->len != append->len){
			atbm_printk_err("%s:append len err(%zu)(%d)(%x)(%d)\n",__func__,true_len,le16_to_cpu(wsm->len),
								le16_to_cpu(wsm->id),le16_to_cpu(append->len));
			goto fail;
		}
	}

	return HIF_TRACE_RESULT_COMP;
fail:
	return atbm_hif_trace_check_filter(wsm);
}
/**
 * @brief 判断消息 ID 是否应该被忽略（不处理丢失的消息）
 * 
 * @details 某些消息类型即使丢失也不需要处理，因为这些消息：
 * - 是调试信息，不影响功能
 * - 是周期性消息，可以等待下次发送
 * - 是 BLE 相关消息，不影响 WiFi 功能
 * 
 * **忽略的消息类型**:
 * - BLE 相关消息（如果启用 BLE 功能）
 * - 智能配置指示消息（WSM_SMARTCONFIG_INDICATION_ID）
 * - 调试打印消息（WSM_DEBUG_PRINT_IND_ID）
 * - 启动指示消息（WSM_STARTUP_IND_ID）
 * - 接收指示消息（WSM_RECEIVE_INDICATION_ID）
 * - 切换信道指示消息（WSM_SWITCH_CHANNLE_IND_ID）
 * - 查找完成指示消息（WSM_FIND_CMPL_IND_ID）
 * - 调试指示消息（WSM_DEBUG_IND_ID）
 * - 多接收指示消息（WSM_SINGLE_CHANNLE_MULTI_RECEIVE_INDICATION_ID, WSM_MULTI_RECEIVE_INDICATION_ID）
 * 
 * @param msg_id 消息 ID（已清除 TX Link ID 位）
 * 
 * @return 非 0 表示应该忽略，0 表示需要处理
 * 
 * @note 此函数由 atbm_hif_trace_process_miss() 调用
 * @note 如果消息应该被忽略，不会重新处理丢失的消息
 * 
 * @see atbm_hif_trace_process_miss() - 处理丢失的消息
 */
static int atbm_hif_trace_msg_ignore(u16 msg_id)
{
	return 0
#ifdef CONFIG_ATBM_BLE_ADV_COEXIST
		   || (WSM_BLE_IND_ID == msg_id)
#endif
#ifdef CONFIG_WIFI_BT_COMB
           || (HI_MSG_ID_BLE_EVENT == msg_id)
           || (HI_MSG_ID_BLE_ACK   == msg_id)
#endif
		   || (WSM_SMARTCONFIG_INDICATION_ID == msg_id) 
		   || (WSM_DEBUG_PRINT_IND_ID == msg_id)
		   || (WSM_DEBUG_PRINT_IND_ID == msg_id)
		   || (WSM_STARTUP_IND_ID     == msg_id)
		   || (WSM_RECEIVE_INDICATION_ID == msg_id)
		   || (WSM_SWITCH_CHANNLE_IND_ID == msg_id)
		   || (WSM_FIND_CMPL_IND_ID == msg_id)
		   || (WSM_FIND_CMPL_IND_ID == msg_id)
		   || (WSM_DEBUG_IND_ID == msg_id)
		   || (WSM_SINGLE_CHANNEL_MULTI_RECEIVE_INDICATION_ID == msg_id)
		   || (WSM_MULTI_RECEIVE_INDICATION_ID == msg_id);
}

/**
 * @brief 处理单个丢失的消息，重新处理消息内容
 * 
 * @details 当检测到消息丢失时，从硬件读取消息信息并重新处理。
 *          如果消息不应该被忽略，将其封装为 WSM 消息并调用接收处理函数。
 * 
 * **处理流程**:
 * 1. **提取消息 ID**: 从跟踪信息中提取消息 ID（清除 TX Link ID 位）
 * 2. **判断是否忽略**: 调用 atbm_hif_trace_msg_ignore() 判断是否应该忽略
 * 3. **处理消息**（如果不忽略）:
 *    - 分配 wsm_rx_encap 结构体
 *    - 获取跟踪 skb 缓冲区
 *    - 将跟踪信息复制到 skb 缓冲区
 *    - 调用 atbm_rx_wsm_cmd_bh_cb() 重新处理消息
 * 
 * @param hw_priv 指向 atbm_common 结构体的指针，表示硬件私有数据
 * @param info 指向 wsm_hif_trace_info 结构体的指针，包含丢失消息的信息
 * 
 * @return true 处理完成（无论是否实际处理）
 * 
 * @note 此函数由 atbm_hif_trace_process() 调用
 * @note 如果消息应该被忽略，不会重新处理，但函数仍返回 true
 * @note 使用跟踪 skb 缓冲区存储消息数据，避免额外内存分配
 * 
 * @see atbm_hif_trace_process() - 处理 HIF 跟踪
 * @see atbm_hif_trace_msg_ignore() - 判断消息是否应该忽略
 * @see atbm_rx_wsm_cmd_bh_cb() - WSM 消息接收处理函数
 */
bool atbm_hif_trace_process_miss(struct atbm_common *hw_priv,struct wsm_hif_trace_info *info)
{
	u16 msg_id = le16_to_cpu(info->id) & 0xFFF;
//	int interface_link_id = (msg_id >> 6) & 0x0F;
	
	msg_id &= ~WSM_TX_LINK_ID(WSM_TX_LINK_ID_MAX);
	atbm_printk_err("miss msg_id[%x][%x][%x][%x][%x]\n",msg_id,info->len,info->id,info->data1,info->data2);

	if(atbm_hif_trace_msg_ignore(msg_id) == 0){
		struct wsm_rx_encap encap;

		memset(&encap,0,sizeof(struct wsm_rx_encap));

		encap.hw_priv = hw_priv;
		encap.skb     = atbm_hif_trace_skb_get(hw_priv);

		memcpy(encap.skb->data,info,sizeof(struct wsm_hif_trace_info));

		atbm_printk_err("process miss msg_id[%x][%x][%x][%x][%x]\n",msg_id,info->len,info->id,info->data1,info->data2);
		atbm_rx_wsm_cmd_bh_cb(&encap,encap.skb);
	}
	
	return true;
}
#endif
/**
 * @brief WSM 序列号检查函数
 * 
 * @details 检查接收到的 WSM 消息的序列号是否正确，防止重复接收或乱序接收。
 *          序列号从 WSM ID 中提取（wsm_seq = (__le32_to_cpu(encap->wsm->id) >> 13) & 7），
 *          与期望的序列号（hw_priv->wsm_rx_seq）进行比较。
 * 
 * **检查逻辑**:
 * 1. **跳过检查条件**: 
 *    - 如果 encap->check_seq == false，跳过序列号检查
 *    - 如果 wsm_id == 0x0800，跳过序列号检查
 * 2. **提取序列号**: 从 WSM ID 中提取序列号（wsm_seq = (__le32_to_cpu(encap->wsm->id) >> 13) & 7）
 * 3. **固件未就绪检查**: 
 *    - 如果固件未就绪（firmwareReady == 0），检查序列号或是否为启动指示（WSM_STARTUP_IND_ID）
 *    - 如果不是启动指示且序列号不匹配，返回 false
 * 4. **序列号匹配检查**: 
 *    - 如果序列号不匹配，设置 encap->suspend = true 并触发 BH halt
 *    - 返回 false 表示序列号检查失败
 * 5. **更新序列号**: 如果检查通过，更新 hw_priv->wsm_rx_seq = (wsm_seq + 1) & 7
 * 
 * **返回值**:
 * - true: 序列号检查通过
 * - false: 序列号检查失败（需要丢弃数据包）
 * 
 * **调用位置**:
 * - hal_apollo/bh_sdio.c:339 - SDIO 接口接收数据后
 * - hal_apollo/util.c:1394 - 聚合帧解聚合过程中
 * - hal_apollo/util.c:1648, 1667, 1689, 1715 - atbm_rx_directly() 分发处理中
 * 
 * @param encap 指向 wsm_rx_encap 结构体的指针，包含接收上下文信息
 *              - encap->check_seq: 是否检查序列号标志
 *              - encap->wsm: 指向 WSM 消息头部的指针
 *              - encap->wsm_id: WSM 消息 ID
 *              - encap->hw_priv: 硬件私有数据指针（包含 wsm_rx_seq）
 * 
 * @return bool
 *         - true: 序列号检查通过
 *         - false: 序列号检查失败（需要丢弃数据包）
 * 
 * @note 序列号检查失败会导致设置 HIF 错误状态并触发 BH halt（严重错误）
 * @note 序列号范围是 0-7（3 位），使用模 8 运算循环
 * @note 启动指示（WSM_STARTUP_IND_ID）在固件未就绪时可以接受任意序列号
 * 
 * @see atbm_rx_directly() - 接收数据分发函数
 * @see atbm_rx_multi_rx() - 聚合帧解聚合函数
 */
bool atbm_rx_serial(struct wsm_rx_encap *encap)
{
	bool serial_rx = true;
	int wsm_seq;
	
	if(encap->check_seq == false){
		goto ret;
	}
	
	if(encap->wsm_id == 0x0800){
		goto ret;
	}

	wsm_seq = (__le32_to_cpu(encap->wsm->id) >> 13) & 7;
	//
	//add because usb not reset when rmmod driver, just drop error frame  
	//
	if((encap->hw_priv->wsm_caps.firmwareReady==0)
		&&((wsm_seq != encap->hw_priv->wsm_rx_seq)
		||((encap->wsm_id & ~WSM_TX_LINK_ID(WSM_TX_LINK_ID_MAX)) != WSM_STARTUP_IND_ID))){
		atbm_printk_err("rx wsm_seq err1 (rxseq=%d need_rxseq=%d)  wsm_id %x firmwareReady %d\n",wsm_seq,
						encap->hw_priv->wsm_rx_seq,encap->wsm_id,encap->hw_priv->wsm_caps.firmwareReady);
		if((encap->wsm_id & ~WSM_TX_LINK_ID(WSM_TX_LINK_ID_MAX)) != WSM_STARTUP_IND_ID){
			serial_rx = false;
			goto ret;
		}
		atbm_printk_err("startup seq(%d)\n",wsm_seq);
	}
	else if (wsm_seq != encap->hw_priv->wsm_rx_seq) {

		atbm_printk_err("rx wsm_seq error wsm_seq[%d] wsm_rx_seq[%d] wsm_id[%x]\n",
			wsm_seq,encap->hw_priv->wsm_rx_seq,encap->wsm_id);
		/*
		*tell the rx process,then must go to suspend;
		*/
		encap->suspend = true;

#ifdef CONFIG_SUPPORT_HIF_TRACE
		/*
		*trace err,do not restart
		*/
#else
	//	frame_hexdump("rxdata",encap->wsm,64);
		atbm_hif_status_set(1);
		atbm_bh_halt(encap->hw_priv);
		serial_rx = false;
		goto ret;
#endif
#if 0		
		if(encap->hw_priv->wsm_caps.firmwareCap & CAPABILITIES_HIF_TRACE){
			struct atbm_common *hw_priv = encap->hw_priv;
			int rxs = __le32_to_cpu(*((u32 *)encap->trace));
			u16 *msg = (u8*)encap->trace + 4/*all packages*/ + 2/*curren msg id*/;
			u8  index;
			int miss = rxs - hw_priv->wsm_rxs;
			
			atbm_printk_err("wsm_rxs[%x][%x][%x]\n",rxs,hw_priv->wsm_rxs,miss);
			
			if(miss > 7 || miss <= 0){
				atbm_hif_status_set(1);
				atbm_bh_halt(encap->hw_priv);
				serial_rx = false;
				goto ret;
			}

			for(index = 0;index < miss;index ++){
				u16 msg_id = le16_to_cpu(msg[index]) & 0xFFF;
				int interface_link_id = (msg_id >> 6) & 0x0F;
				
				msg_id &= ~WSM_TX_LINK_ID(WSM_TX_LINK_ID_MAX);
				atbm_printk_err("miss msg_id[%x]\n",msg_id);
				if (msg_id == WSM_TX_REQ_ID) {
					/*release pending package*/
					wsm_release_tx_buffer(hw_priv, 1);
					spin_lock_bh(&hw_priv->tx_com_lock);
					hw_priv->wsm_txconfirm_num++;
					spin_unlock_bh(&hw_priv->tx_com_lock);
					wsm_release_vif_tx_buffer(hw_priv,interface_link_id, 1);

					atbm_printk_err("miss confirm package\n");
				}else if(msg_id & WSM_CNF_BASE){
					u16 wsm_cmd;
					
					spin_lock_bh(&hw_priv->wsm_cmd.lock);
					wsm_cmd = hw_priv->wsm_cmd.cmd &
							~WSM_TX_LINK_ID(WSM_TX_LINK_ID_MAX);
					hw_priv->wsm_cmd.last_send_cmd=hw_priv->wsm_cmd.cmd = 0xFFFF;

					if (WARN_ON((wsm_cmd & ~WSM_CNF_BASE) != wsm_cmd)) {
						
					}else {
						hw_priv->wsm_cmd.ret = 0;
						hw_priv->wsm_cmd.done = 1;

						wake_up(&hw_priv->wsm_cmd_wq);
					}
					spin_unlock_bh(&hw_priv->wsm_cmd.lock);
				}else if(msg_id & WSM_IND_BASE){
					if(msg_id == WSM_SET_PM_MODE_CMPL_IND_ID){
						spin_lock_bh(&hw_priv->wsm_pm_spin_lock);
						if(atomic_read(&hw_priv->wsm_pm_running) == 1){
							atomic_set(&hw_priv->wsm_pm_running, 0);
							atbm_del_timer(&hw_priv->wsm_pm_timer);
							wsm_oper_unlock(hw_priv);
							atbm_release_suspend(hw_priv);
							atbm_printk_pm("[PM]:up pm lock\n");
						}
						spin_unlock_bh(&hw_priv->wsm_pm_spin_lock);
					}
				}
			}
		}else {
			frame_hexdump("rxdata",encap->wsm,64);
			atbm_hif_status_set(1);
			atbm_bh_halt(encap->hw_priv);
			serial_rx = false;
			goto ret;
		}
#endif
	}
	
	encap->hw_priv->wsm_rx_seq = (wsm_seq + 1) & 7;
ret:
	return serial_rx;
}

/**
 * @brief 处理 SDIO 接口接收到的聚合帧，将多个 WSM 接收指示帧从聚合结构中拆分出来，逐个处理
 * 
 * @details 此函数用于处理 SDIO 接口接收到的聚合帧（WSM_MULTI_RECEIVE_INDICATION_ID 或 
 *          WSM_SINGLE_CHANNEL_MULTI_RECEIVE_INDICATION_ID）。硬件将多个接收帧聚合在一个 
 *          entry->cache 中传输，此函数负责将聚合帧拆分为多个独立的 WSM 接收指示帧，并
 *          逐个调用接收处理函数进行处理。
 * 
 * @param encap 指向 wsm_rx_encap 结构体的指针，包含：
 *              - encap->skb: 指向包含聚合帧的 skb 缓冲区（聚合帧头部在 skb->data）
 *              - encap->wsm: 在函数内部会被更新为指向当前处理的 WSM 帧头部
 *              - encap->rx_func: 接收处理函数指针（用于处理每个解聚合的帧）
 *              - encap->hw_priv: 硬件私有数据指针
 * 
 * @note 聚合帧结构：
 *       - 聚合帧头部：struct wsm_multi_rx（包含 MsgLen, MsgId, RxFrameNum）
 *       - 每个聚合的帧：struct wsm_hdr + struct wsm_rx + 802.11/802.3 数据
 *       - 帧之间通过 4 字节对齐，确保下一个帧的 wsm_hdr 在 4 字节边界上
 * 
 * @note 对齐规则：
 *       - RX_ALLOC_BUFF_OFFLOAD = (56+16)[RX_DESC_OVERHEAD]+4[FCS_LEN] -16 [WSM_HI_RX_IND] = 60 字节
 *       - 每个帧的实际占用空间: ALIGN(wsm_len + RX_ALLOC_BUFF_OFFLOAD, 4) 字节
 * 
 * @note 处理流程：
 *       1. 解析聚合帧头部，获取帧数量（RxFrameNum）和总长度（MsgLen）
 *          - 从 encap->skb->data 获取 struct wsm_multi_rx 指针
 *          - 提取 RxFrameNum（聚合的帧数量）和 MsgLen（消息总长度）
 *       2. 计算可用数据长度：data_len = MsgLen - sizeof(struct wsm_multi_rx)
 *       3. 定位第一个 WSM 帧：wsm = (struct wsm_hdr *)(multi_rx + 1)
 *       4. 循环处理每个聚合的帧（do-while 循环）：
 *          - 验证数据长度：检查 data_len >= wsm_len
 *          - 验证 WSM ID：确保为 WSM_RECEIVE_INDICATION_ID (0x0801)
 *          - 更新 encap->wsm 指向当前帧的 WSM 头部
 *          - 设置 encap->wsm_id = WSM_RECEIVE_INDICATION_ID
 *          - 检查序列号（atbm_rx_serial），失败则跳过当前帧
 *          - 分配 skb 缓冲区（atbm_rx_alloc_frame）
 *            * 在 atbm_rx_alloc_frame() 中会判断帧格式（802.3 或 802.11）
 *            * 并设置 skb->pkt_type 为 ATBM_RX_WSM_8023_DATA_FRAME 或 ATBM_RX_WSM_DATA_FRAME
 *          - 调用接收处理函数（encap->rx_func(encap, atbm_skb_copy)）
 *          - 移动到下一个帧（考虑对齐）：
 *            * data_len -= ALIGN(wsm_len + RX_ALLOC_BUFF_OFFLOAD, 4)
 *            * RxFrameNum--
 *            * wsm = (struct wsm_hdr *)((u8 *)wsm + ALIGN(wsm_len + RX_ALLOC_BUFF_OFFLOAD, 4))
 *            * 重新读取下一个帧的 wsm_len 和 wsm_id
 *       5. 验证所有帧都已处理：BUG_ON(RxFrameNum != 0)
 * 
 * @note 优势：
 *       - 提高传输效率：SDIO 接口通过聚合多个小帧，减少 SDIO 传输次数
 *       - 降低中断开销：一次中断处理多个接收帧
 *       - 减少上下文切换：批量处理多个帧，减少函数调用开销
 * 
 * @see atbm_rx_directly() - 调用此函数处理聚合帧
 * @see atbm_rx_alloc_frame() - 为每个帧分配 skb 缓冲区（内部会判断帧格式并设置 pkt_type）
 * @see atbm_rx_serial() - 检查接收序列号
 * 
 * @note 数据来源：
 *       - 聚合帧头部从 encap->skb->data 获取，不是从 encap->wsm
 *       - encap->wsm 在函数内部会被更新为指向当前处理的 WSM 帧头部
 * 
 * @note 帧格式判断：
 *       - 帧格式判断（802.3 或 802.11）不在本函数中完成
 *       - 而是在 atbm_rx_alloc_frame() 函数内部通过 wsm_8023_format() 判断
 *       - atbm_rx_alloc_frame() 会根据帧格式设置 skb->pkt_type
 */
void atbm_rx_multi_rx(struct wsm_rx_encap *encap)
{
	
#define RX_ALLOC_BUFF_OFFLOAD (  (56+16)/*RX_DESC_OVERHEAD*/+4/*FCS_LEN*/ -16 /*WSM_HI_RX_IND*/)
	/* 从 skb->data 获取聚合帧头部，注意不是从 encap->wsm */
	struct wsm_multi_rx *  multi_rx = (struct wsm_multi_rx *)encap->skb->data;			
	int RxFrameNum = multi_rx->RxFrameNum;	/* 聚合的帧数量 */
	struct sk_buff *atbm_skb_copy;
	struct wsm_hdr *wsm;	/* 当前处理的 WSM 帧头部指针 */
	u32 wsm_len;		/* 当前 WSM 帧的长度 */
	int wsm_id;		/* 当前 WSM 帧的 ID */
	int data_len;		/* 剩余数据长度 */
	
	/* 获取消息总长度（需要小端序转换） */
	data_len = __le32_to_cpu(multi_rx->MsgLen);
	
	/* 减去聚合帧头部大小，得到所有聚合帧的总长度 */
	data_len -= sizeof(struct wsm_multi_rx);
	
	/* 定位第一个 WSM 帧，紧跟在 wsm_multi_rx 结构体之后 */
	wsm = (struct wsm_hdr *)(multi_rx+1);
	
	/* 读取第一个帧的长度和 ID（需要小端序转换） */
	wsm_len = __le32_to_cpu(wsm->len);
	wsm_id	= __le32_to_cpu(wsm->id) & 0xFFF;
	
	/* 设置 encap->wsm_id 为单帧接收 ID */
	encap->wsm_id = WSM_RECEIVE_INDICATION_ID;
	/* 循环处理每个聚合的帧 */
	do {
		/* 验证数据长度：检查是否有足够的数据 */
		if(data_len < wsm_len){
			atbm_printk_err("skb->len %x,wsm_len %x\n",encap->skb->len,wsm_len);
			break;
		}
		
		/* 验证 WSM ID：确保每个帧都是接收指示帧（ID = 0x0801） */
		BUG_ON((wsm_id  & ~WSM_TX_LINK_ID(WSM_TX_LINK_ID_MAX)) !=  WSM_RECEIVE_INDICATION_ID);
		
		/* 更新 encap->wsm 指向当前帧的 WSM 头部 */
		encap->wsm = wsm;
		
		/* 检查序列号：防止重复接收 */
		if(unlikely(WARN_ON(atbm_rx_serial(encap) == false))){
		    goto next_skb;
		}
		
		/* 分配 skb 缓冲区：atbm_rx_alloc_frame() 内部会判断帧格式（802.3 或 802.11）
		 * 并设置 skb->pkt_type 为 ATBM_RX_WSM_8023_DATA_FRAME 或 ATBM_RX_WSM_DATA_FRAME
		 */
		atbm_skb_copy = atbm_rx_alloc_frame(encap);
		
		/* 如果分配失败，跳过当前帧，继续处理下一个帧 */
		if (unlikely(!atbm_skb_copy)){
			atbm_printk_err("alloc--skb Error(%d)1,move to next skb\n",wsm_len + 16);
			WARN_ON(1);	
			goto next_skb;
		}
		
		/* 调用接收处理函数处理当前帧 */
		encap->rx_func(encap,atbm_skb_copy);
		
next_skb:
		/* 移动到下一个帧：减少剩余数据长度 */
		data_len -= ALIGN(wsm_len + RX_ALLOC_BUFF_OFFLOAD,4);
		RxFrameNum--;
		
		/* 如果剩余数据长度不足一个 WSM 头部，退出循环 */
		//if(data_len < sizeof(struct wsm_hdr)){
		//	break;
		//}
		
		/* 计算下一个帧的起始地址（考虑对齐） */
		wsm = (struct wsm_hdr *)((u8 *)wsm +ALIGN(( wsm_len + RX_ALLOC_BUFF_OFFLOAD),4));
		
		/* 读取下一个帧的长度和 ID（需要小端序转换） */
		wsm_len = __le32_to_cpu(wsm->len);
		wsm_id	= __le32_to_cpu(wsm->id) & 0xFFF;
		
	}while((RxFrameNum>0) /*&& (data_len > 32) not need ，in monitor mode will error*/);
	
	/* 验证所有帧都已处理：RxFrameNum 应该为 0 */
	BUG_ON(RxFrameNum != 0);
}
static struct sk_buff *atbm_alloc_bh_skb(unsigned int length)
{
	#ifdef USB_USE_TASTLET_TXRX
	#define __atbm_allo_bh_skb(_length) atbm_dev_alloc_skb(_length)
	#else
	#define __atbm_allo_bh_skb(_length) __atbm_dev_alloc_skb(_length,GFP_KERNEL);
	#endif
	#ifdef ALLOC_SKB_NULL_TEST
	static u32 skb_alloc_cnt = 0;

	skb_alloc_cnt++;
	if((skb_alloc_cnt%4096) == 0)
		return NULL;
	#endif
	return __atbm_allo_bh_skb(length);
}
struct sk_buff * atbm_rx_alloc_frame(struct wsm_rx_encap *encap)
{
	struct sk_buff *skb;
	/*
	*alloc 8023 frame
	*/
	if(wsm_8023_format(encap->wsm)){
		
		skb = wsm_rx_alloc_8023_frame(encap->hw_priv,encap->wsm);
		if(skb){
			skb->pkt_type = ATBM_RX_WSM_8023_DATA_FRAME;
		}else {
			atbm_printk_err("alloc 8023 skb err\n");
		}

		return skb;
	}
	skb = atbm_alloc_bh_skb(encap->wsm->len + 16);
	
	if(skb){
		memmove(skb->data, encap->wsm, encap->wsm->len);
		atbm_skb_put(skb,encap->wsm->len);
		skb->pkt_type = ATBM_RX_WSM_DATA_FRAME;
	}
	
	return skb;
}
/**
 * @brief WSM 命令回调函数，处理接收到的 WSM 消息
 *
 * 此函数处理从固件接收到的 WSM 消息，特别是检测和处理 WSM Exception 消息（0x0800），
 * 当检测到固件异常时触发错误恢复流程。
 *
 * **处理流程**:
 * 1. 解析 WSM 头部，获取消息长度和 ID
 * 2. 调整 skb 大小以匹配消息长度
 * 3. **检测 Exception 消息**（`wsm_id == 0x0800`）:
 *    - 调用 `wsm_handle_exception()` 处理异常（解析异常原因、寄存器状态、文件名等）
 *    - 调用 `atbm_bh_halt()` 触发错误恢复流程
 *    - 跳转到 `__free` 释放 skb
 * 4. 对于其他 WSM 消息，继续正常处理流程
 *
 * **触发条件**:
 * - 接收到 WSM Exception 消息（WSM ID = `0x0800`）
 * - 固件内部发生 Assert 失败或异常
 *
 * @param encap RX 封装结构指针，包含硬件私有数据指针
 * @param skb 接收到的数据包缓冲区
 *
 * @return true 表示消息已处理，false 表示需要继续处理
 *
 * @see wsm_handle_exception() - 处理固件异常函数
 * @see atbm_bh_halt() - 触发错误恢复函数
 * @see doc/芯片错误恢复代码说明.md - 错误恢复机制详细说明
 */
static bool atbm_rx_wsm_cmd_bh_cb(struct wsm_rx_encap *encap,struct sk_buff* skb)
{
	struct wsm_hdr *wsm;
	u32 wsm_len;
	int wsm_id;
	
	wsm = (struct wsm_hdr *)skb->data;

	wsm_len = __le16_to_cpu(wsm->len);

	wsm_id	= __le16_to_cpu(wsm->id) & 0xFFF;

	//BUG_ON(wsm_len > 4096);
	atbm_skb_trim(skb,0);
	atbm_skb_put(skb,wsm_len);

	if (unlikely(wsm_id == 0x0800)) {
		wsm_handle_exception(encap->hw_priv, &skb->data[sizeof(*wsm)],wsm_len - sizeof(*wsm));
//		while(1){
//			msleep(200);
//		}
		atbm_bh_halt(encap->hw_priv);
		goto __free;
	}
	//frame_hexdump("dump  wsm rx ->",wsm,32);
	if (wsm_id & 0x0400) {
		int rc = wsm_release_tx_buffer(encap->hw_priv, 1);
		if (WARN_ON(rc < 0))
			goto __free;
	}

	/* atbm_wsm_rx takes care on SKB livetime */
	if (WARN_ON(wsm_handle_rx(encap->hw_priv, wsm_id, wsm,&skb))){
		atbm_printk_err("%s %d \n",__func__,__LINE__);
		goto __free;
	}

__free:
	if(skb != NULL){
		atbm_dev_kfree_skb(skb);
	}

	return true;
}
/**
 * @brief WSM 命令帧处理函数
 * 
 * @details 此函数处理接收到的 WSM 命令帧，复制 skb 并调用 atbm_rx_wsm_cmd_bh_cb() 处理。
 *          WSM 命令帧是硬件发送给驱动的命令响应或事件通知。
 * 
 * **处理流程**:
 * 1. **提取 WSM 信息**: 从 encap->skb->data 获取 wsm_hdr，提取 wsm_len 和 wsm_id
 * 2. **验证分配需求**: 调用 atbm_rx_need_alloc_skb() 验证是否需要分配新的 skb
 * 3. **复制 skb**: 调用 atbm_skb_get() 复制 skb，设置长度为 wsm_len
 * 4. **设置帧类型**: 复制 pkt_type 到新的 skb
 * 5. **调用处理函数**: 调用 atbm_rx_wsm_cmd_bh_cb() 处理 WSM 命令帧
 * 6. **调试跟踪**: 调用 atbm_skb_tx_debug() 进行调试跟踪
 * 
 * **线程上下文**:
 * - 调用上下文: tasklet 或软中断上下文
 * - 无线程切换: 在当前上下文完成
 * 
 * **队列切换**:
 * - 无直接队列切换，数据通过 atbm_rx_wsm_cmd_bh_cb() 处理
 * 
 * @param encap 指向 wsm_rx_encap 结构体的指针，包含接收上下文信息
 *              - encap->skb: 指向接收到的网络数据包的指针（包含 WSM 命令帧）
 * 
 * @return bool
 *         - true: 处理成功
 * 
 * @note 此函数通常由 atbm_rx_tasklet_process_encap() 根据 pkt_type 调用
 * @note WSM 命令帧需要复制 skb，因为原始 skb 可能被其他处理流程使用
 * @note 如果 atbm_rx_need_alloc_skb() 返回 true，会触发警告
 * 
 * @see atbm_rx_wsm_cmd_bh_cb() - WSM 命令帧回调处理函数
 * @see atbm_rx_tasklet_process_encap() - Tasklet 接收处理函数
 */
bool atbm_process_wsm_cmd_frame(struct wsm_rx_encap *encap)
{
	struct wsm_hdr *wsm;
	u32 wsm_len;
	int wsm_id;
	struct sk_buff *atbm_skb_copy;
	
	wsm = (struct wsm_hdr *)encap->skb->data;
	wsm_len = __le32_to_cpu(wsm->len);
	wsm_id	= __le32_to_cpu(wsm->id) & 0xFFF;

	WARN_ON(atbm_rx_need_alloc_skb(wsm_id));

	atbm_skb_copy = atbm_skb_get(encap->skb);
	atbm_skb_put(atbm_skb_copy,wsm_len);
	atbm_skb_copy->pkt_type = encap->skb->pkt_type;
	atbm_rx_wsm_cmd_bh_cb(encap,atbm_skb_copy);
	atbm_skb_tx_debug(atbm_skb_copy);

	return true;
}
/**
 * @brief 802.11 数据帧处理函数
 * 
 * @details 此函数处理接收到的 802.11 MPDU（MAC Protocol Data Unit）数据帧，
 *          提取 WSM 头部信息，调整 skb 长度，并调用 wsm_handle_rx() 处理。
 * 
 * **处理流程**:
 * 1. **提取 WSM 信息**: 从 skb->data 获取 wsm_hdr，提取 wsm_len 和 wsm_id
 * 2. **调整 skb 长度**: 
 *    - atbm_skb_trim(encap->skb, 0): 清空 skb 数据
 *    - atbm_skb_put(encap->skb, wsm_len): 设置 skb 长度为 WSM 帧长度
 * 3. **调用 WSM 处理**: 调用 wsm_handle_rx() 处理 802.11 MPDU
 * 4. **释放 skb**: 如果处理失败，释放 skb
 * 
 * **线程上下文**:
 * - 调用上下文: tasklet 或软中断上下文
 * - 无线程切换: 在当前上下文完成
 * 
 * **队列切换**:
 * - 无直接队列切换，数据通过 wsm_handle_rx() 处理
 * 
 * @param encap 指向 wsm_rx_encap 结构体的指针，包含接收上下文信息
 *              - encap->skb: 指向接收到的网络数据包的指针
 *              - encap->hw_priv: 硬件私有数据指针
 * 
 * @return int
 *         - 0: 处理成功
 * 
 * @note 此函数通常由 atbm_rx_tasklet_process_encap() 根据 pkt_type 调用
 * @note skb 的生命周期由 wsm_handle_rx() 管理
 * @note 如果 wsm_handle_rx() 返回错误，会释放 skb
 * 
 * @see wsm_handle_rx() - WSM 接收处理函数
 * @see atbm_rx_tasklet_process_encap() - Tasklet 接收处理函数
 */
static int atbm_rx_80211_mpdu_bh_cb(struct wsm_rx_encap *encap)
{
	struct wsm_hdr *wsm;
	u32 wsm_len;
	int wsm_id;
	struct sk_buff* skb = encap->skb;
	
	wsm = (struct wsm_hdr *)skb->data;

	wsm_len = __le16_to_cpu(wsm->len);

	wsm_id	= __le16_to_cpu(wsm->id) & 0xFFF;

	//BUG_ON(wsm_len > 4096);
	atbm_skb_trim(encap->skb,0);
	atbm_skb_put(encap->skb,wsm_len);

	/* atbm_wsm_rx takes care on SKB livetime */
	if (WARN_ON(wsm_handle_rx(encap->hw_priv, wsm_id, wsm,&skb))){
		atbm_printk_err("%s %d \n",__func__,__LINE__);
		goto __free;
	}

__free:
	if(skb != NULL){
		atbm_dev_kfree_skb(skb);
	}

	return 0;
}
/**
 * @brief 802.3 数据帧处理函数
 * 
 * @details 此函数处理硬件已转换为 802.3 格式的数据帧，调用 wsm_receive_indication_8023_frame()
 *          处理 802.3 帧。802.3 帧是硬件已经完成 802.11 到 802.3 格式转换的帧。
 * 
 * **处理流程**:
 * 1. 调用 wsm_receive_indication_8023_frame() 处理 802.3 帧
 * 2. 返回处理结果
 * 
 * **线程上下文**:
 * - 调用上下文: tasklet 或软中断上下文
 * - 无线程切换: 在当前上下文完成
 * 
 * **队列切换**:
 * - 无直接队列切换，数据通过 wsm_receive_indication_8023_frame() 处理
 * 
 * @param encap 指向 wsm_rx_encap 结构体的指针，包含接收上下文信息
 *              - encap->skb: 指向接收到的网络数据包的指针（802.3 格式）
 *              - encap->hw_priv: 硬件私有数据指针
 * 
 * @return int
 *         - 返回值由 wsm_receive_indication_8023_frame() 决定
 * 
 * @note 此函数通常由 atbm_rx_tasklet_process_encap() 根据 pkt_type 调用
 * @note 802.3 帧是硬件已经完成格式转换的帧，不需要软件层再次转换
 * @note skb 的生命周期由 wsm_receive_indication_8023_frame() 管理
 * 
 * @see wsm_receive_indication_8023_frame() - WSM 802.3 帧接收处理函数
 * @see atbm_rx_tasklet_process_encap() - Tasklet 接收处理函数
 */
static int  atbm_rx_8023_framme_bh_cb(struct wsm_rx_encap *encap)
{
	return wsm_receive_indication_8023_frame(encap->hw_priv,encap->skb);
}

/**
 * @brief 根据 WSM ID 分发接收数据到相应的处理函数
 * 
 * @details 此函数是接收数据的分发中心，根据 WSM 消息 ID 将接收数据分发到相应的处理函数。
 *          支持多种消息类型：聚合帧、单数据包、BLE 事件、WSM 命令帧等。
 * 
 * **处理流程**:
 * 1. 准备 HIF 跟踪（atbm_hif_trace_prepare）
 * 2. 提取 WSM ID: encap->wsm_id = (__le32_to_cpu(encap->wsm->id) & 0xFFF) & (~WSM_TX_LINK_ID(...))
 * 3. 性能优化处理（如果启用 CONFIG_ATBM_PERF）
 * 4. 根据 encap->wsm_id 判断消息类型并分发:
 *    - WSM_SINGLE_CHANNEL_MULTI_RECEIVE_INDICATION_ID (0x0813): 单信道多数据包接收
 *      → 检查序列号后，调用 atbm_rx_multi_rx() 处理聚合帧
 *    - WSM_MULTI_RECEIVE_INDICATION_ID (0x0811): 多数据包接收
 *      → 调用 atbm_rx_multi_rx() 处理聚合帧
 *    - WSM_RECEIVE_INDICATION_ID (0x0801): 单数据包接收
 *      → 检查序列号后，分配 skb 并调用 encap->rx_func() 处理
 *    - WSM_SMARTCONFIG_INDICATION_ID: SmartConfig 指示
 *      → 与单数据包接收相同的处理流程
 *    - HI_MSG_ID_BLE_EVENT / HI_MSG_ID_BLE_ACK: BLE 事件（如果启用 CONFIG_WIFI_BT_COMB）
 *      → 检查序列号后，分配 skb 并设置 pkt_type = ATBM_RX_BLE_FRAME，调用 encap->rx_func() 处理
 *    - 其他: WSM 命令帧
 *      → 设置 pkt_type = ATBM_RX_WSM_CMD_FRAME，调用 encap->rx_func() 处理
 * 5. 完成 HIF 跟踪（atbm_hif_trace_post）
 * 
 * **分发逻辑**:
 * - **聚合帧**: 调用 atbm_rx_multi_rx() 处理聚合帧（解聚合并逐个处理）
 * - **单数据包**: 分配 skb 缓冲区（atbm_rx_alloc_frame），调用 encap->rx_func() 处理
 * - **BLE 事件**: 分配 skb 缓冲区，设置 pkt_type 为 ATBM_RX_BLE_FRAME，调用 encap->rx_func() 处理
 * - **命令帧**: 设置 pkt_type 为 ATBM_RX_WSM_CMD_FRAME，调用 encap->rx_func() 处理
 * 
 * **序列号检查**:
 * - 对于数据包接收（WSM_RECEIVE_INDICATION_ID, WSM_MULTI_RECEIVE_INDICATION_ID 等），需要检查序列号（atbm_rx_serial）
 * - 如果序列号检查失败，设置 HIF 错误状态并触发 BH halt（严重错误）
 * - 序列号检查成功后，设置 encap->check_seq = false，后续处理不再检查序列号
 * 
 * @param encap 指向 wsm_rx_encap 结构体的指针，包含：
 *              - encap->wsm: 指向 WSM 消息头部的指针
 *              - encap->wsm_id: WSM 消息 ID（用于分发，从此函数中提取）
 *              - encap->skb: 网络数据包指针
 *              - encap->rx_func: 接收处理函数指针
 *              - encap->hw_priv: 硬件私有数据指针
 * 
 * @return bool
 *         - true: 处理成功（已处理或已跳过）
 *         - false: 处理失败（通常不会返回 false）
 * 
 * @note 处理的消息类型：
 *       - WSM_SINGLE_CHANNEL_MULTI_RECEIVE_INDICATION_ID (0x0813): 单信道多数据包接收
 *         → 检查序列号后，调用 atbm_rx_multi_rx() 处理聚合帧
 *       - WSM_MULTI_RECEIVE_INDICATION_ID (0x0811): 多数据包接收
 *         → 调用 atbm_rx_multi_rx() 处理聚合帧
 *       - WSM_RECEIVE_INDICATION_ID (0x0801): 单数据包接收
 *         → 检查序列号后，分配 skb 并调用 encap->rx_func() 处理
 *       - WSM_SMARTCONFIG_INDICATION_ID: SmartConfig 指示
 *         → 与单数据包接收相同的处理流程
 *       - HI_MSG_ID_BLE_EVENT / HI_MSG_ID_BLE_ACK: BLE 事件
 *         → 检查序列号后，分配 skb 并设置 pkt_type 为 ATBM_RX_BLE_FRAME，调用 encap->rx_func() 处理
 *       - 其他: WSM 命令帧
 *         → 设置 pkt_type 为 ATBM_RX_WSM_CMD_FRAME，调用 encap->rx_func() 处理
 * 
 * @note 序列号检查：
 *       - 对于数据包接收（WSM_RECEIVE_INDICATION_ID, WSM_MULTI_RECEIVE_INDICATION_ID 等），
 *         需要检查序列号（atbm_rx_serial）
 *       - 如果序列号检查失败，设置 HIF 错误状态并触发 BH halt（严重错误）
 *       - 序列号检查成功后，设置 encap->check_seq = false，后续处理不再检查序列号
 * 
 * @note 性能优化：
 *       - 如果启用 CONFIG_ATBM_PERF，调用 atbm_perf_receive() 进行性能统计
 *       - 如果性能统计返回 true，直接跳过处理（用于性能测试）
 * 
 * @note HIF 跟踪：
 *       - 调用 atbm_hif_trace_prepare() 准备 HIF 跟踪
 *       - 处理完成后调用 atbm_hif_trace_post() 完成 HIF 跟踪
 * 
 * @see atbm_rx_multi_rx() - 处理聚合帧
 * @see atbm_rx_serial() - 检查接收序列号
 * @see atbm_rx_alloc_frame() - 为单数据包分配 skb 缓冲区
 * @see atbm_rx_tasklet_process_encap() - 通常作为 encap->rx_func 被调用
 */
bool atbm_rx_directly(struct wsm_rx_encap *encap)
{
	bool process = false;
	struct sk_buff *atbm_skb_copy;

	atbm_hif_trace_prepare(encap);
	encap->wsm_id = (__le32_to_cpu(encap->wsm->id) & 0xFFF)  & (~WSM_TX_LINK_ID(WSM_TX_LINK_ID_MAX));
	encap->suspend = false;
	
#ifdef CONFIG_ATBM_PERF
	if(atbm_perf_receive(encap) == true){
		goto processed;
	}
#endif

	switch(encap->wsm_id){
	case WSM_SINGLE_CHANNEL_MULTI_RECEIVE_INDICATION_ID:
		/*
		*rx single channel but mult data package
		*/		
		if (unlikely(WARN_ON(atbm_rx_serial(encap) == false))) {			
			atbm_hif_status_set(1);
			atbm_bh_halt(encap->hw_priv);
			goto processed;
		}
		encap->check_seq = false;
		/*no break here*/
		atbm_fallthrough;
	case WSM_MULTI_RECEIVE_INDICATION_ID:
		/*
		*rx muilt data package
		*/		
		atbm_rx_multi_rx(encap);
		goto processed;
	case WSM_RECEIVE_INDICATION_ID:
	case WSM_SMARTCONFIG_INDICATION_ID:
		/*
		*rx single data package
		*/
		if (unlikely(WARN_ON(atbm_rx_serial(encap) == false))) {			
			atbm_hif_status_set(1);
			atbm_bh_halt(encap->hw_priv);
			goto processed;
		}
		
		encap->check_seq = false;
		
		atbm_skb_copy = atbm_rx_alloc_frame(encap);
		if (unlikely(!atbm_skb_copy)){
			atbm_printk_err("alloc--skb Error\n");
			WARN_ON(1);
			goto processed;
		}
		encap->rx_func(encap,atbm_skb_copy);
		goto processed;
#ifdef CONFIG_WIFI_BT_COMB
	case HI_MSG_ID_BLE_EVENT:
	case HI_MSG_ID_BLE_ACK:
		/*
		*rx ble
		*/
		if (unlikely(WARN_ON(atbm_rx_serial(encap) == false))) {			
			atbm_hif_status_set(1);
			atbm_bh_halt(encap->hw_priv);
			goto processed;
		}

		atbm_skb_copy = atbm_alloc_bh_skb(encap->wsm->len + 16);

		if (unlikely(!atbm_skb_copy)){
			atbm_printk_err("alloc--skb Error\n");
			WARN_ON(1);
			goto processed;
		}
		
		memmove(atbm_skb_copy->data, encap->wsm, encap->wsm->len);
		atbm_skb_put(atbm_skb_copy,encap->wsm->len);
		atbm_skb_copy->pkt_type = ATBM_RX_BLE_FRAME;		
		encap->check_seq = false;

		encap->rx_func(encap,atbm_skb_copy);
		break;
#endif
	default:
		
		encap->skb->pkt_type = ATBM_RX_WSM_CMD_FRAME;
		
		if (unlikely(WARN_ON(atbm_rx_serial(encap) == false))) {			
			atbm_hif_status_set(1);
			atbm_bh_halt(encap->hw_priv);
			
		}else{
			encap->check_seq = false;
			encap->rx_func(encap,encap->skb);
		}
		break;
	}
exit:
	atbm_hif_trace_post(encap);
	return process;
processed:
	process = true;
	goto exit;
}
#ifdef CONFIG_WIFI_BT_COMB
static int  atbm_rx_ble_framme_bh_cb(struct wsm_rx_encap *encap)
{
	struct wsm_hdr *wsm = encap->wsm;
	u16 wsm_len;
	u16 wsm_id;

	wsm_len = __le16_to_cpu(wsm->len);
	wsm_id	= (__le32_to_cpu(wsm->id) & 0xFFF) & (~WSM_TX_LINK_ID(WSM_TX_LINK_ID_MAX));
	
	atbm_printk_debug("%s:ble(%x)(%x)\n",__func__,wsm_id,wsm_len);
	
	if(wsm_id == HI_MSG_ID_BLE_EVENT){
		wsm->id = BLE_MSG_TYPE_EVT;
	}
	else if (wsm_id == HI_MSG_ID_BLE_ACK) {
		wsm->id = BLE_MSG_TYPE_ACK;
	}else {
		atbm_printk_err("unkown type(%x)\n",wsm_id);
		//BUG_ON(1);
		return 0;
	}

	ieee80211_ble_dev_recv(encap->hw_priv->hw,(u8 *)wsm,wsm_len);
	
	atbm_dev_kfree_skb(encap->skb);
	return 0;
}

#endif
/**
 * @brief Tasklet 处理接收数据，根据帧类型分发到相应的处理函数
 * 
 * @details 此函数是 tasklet 上下文中的接收处理函数，根据数据包类型（pkt_type）将接收数据
 *          分发到相应的处理函数。此函数通常在 tasklet 或软中断上下文中被调用，用于处理
 *          从硬件接收到的数据包。
 * 
 * @param encap 指向 wsm_rx_encap 结构体的指针，用于传递接收上下文
 * @param skb 指向接收到的网络数据包的指针，包含接收数据和 pkt_type 信息
 * 
 * @return bool
 *         - true: 数据包已被消费（consume），调用者不应再使用此 skb
 *         - false: 数据包未被消费，调用者可以继续使用此 skb
 * 
 * @note 处理的帧类型：
 *       - ATBM_RX_RAW_FRAME: 原始帧（从硬件直接接收）
 *         → 调用 atbm_rx_directly() 进行分发处理
 *       - ATBM_RX_WSM_CMD_FRAME: WSM 命令帧
 *         → 调用 atbm_process_wsm_cmd_frame() 处理 WSM 命令
 *       - ATBM_RX_BLE_FRAME: BLE 帧（如果启用 CONFIG_WIFI_BT_COMB）
 *         → 调用 atbm_rx_ble_framme_bh_cb() 处理 BLE 事件
 *       - ATBM_RX_WSM_DATA_FRAME: 802.11 数据帧
 *         → 调用 atbm_rx_80211_mpdu_bh_cb() 处理 802.11 MPDU
 *       - ATBM_RX_WSM_8023_DATA_FRAME: 802.3 数据帧（硬件已转换）
 *         → 调用 atbm_rx_8023_framme_bh_cb() 处理 802.3 帧
 *       - ATBM_RX_DERICTLY_DATA_FRAME: 直接数据帧（不应出现）
 *         → 警告并释放 skb
 *       - ATBM_RX_WSM_GRO_FLUSH: GRO 刷新指示
 *         → 触发 NAPI 调度（ieee80211_napi_sched）
 * 
 * @note 线程上下文：
 *       - 调用上下文: tasklet 或软中断上下文
 *       - 无线程切换: 在当前上下文完成所有处理
 * 
 * @note 数据包生命周期：
 *       - 如果返回 true（consume），数据包已被处理函数消费，调用者不应再使用此 skb
 *       - 如果返回 false，数据包未被消费，调用者可以继续使用此 skb（例如用于 GRO 聚合）
 * 
 * @see atbm_rx_directly() - 处理原始帧
 * @see atbm_rx_80211_mpdu_bh_cb() - 处理 802.11 数据帧
 * @see atbm_rx_8023_framme_bh_cb() - 处理 802.3 数据帧
 * @see atbm_process_wsm_cmd_frame() - 处理 WSM 命令帧
 *
 * pkt_type 分发与调用关系（来源: `hal_apollo/util.c`、`bh_sdio.c` 与项目文档 `doc/RX流程说明.md`）：
 *  - ATBM_RX_RAW_FRAME
 *      - 含义: 硬件/固件直接返回的 "原始" 帧，通常不经过 WSM 解封装。
 *      - 处理: 直接调用 atbm_rx_directly() 或等价路径将 skb 原样分发到上层。
 *      - 场景: 固件/设备以未封装格式发送数据；见 `apollo_usb.c`/`bh_sdio.c` 中对原始帧的设置。
 *
 *  - ATBM_RX_WSM_CMD_FRAME
 *      - 含义: WSM 命令/控制帧（不是常规数据帧），例如固件事件或命令回复。
 *      - 处理: 将 pkt_type 设置为 ATBM_RX_WSM_CMD_FRAME 后，调用 encap->rx_func()（通常映射到 `atbm_process_wsm_cmd_frame()`）进行命令解析和处理。
 *      - 场景: 固件发送控制/事件消息，需进入命令处理路径（不做普通数据的 mac80211 交付）。
 *
 *  - ATBM_RX_WSM_DATA_FRAME
 *      - 含义: WSM 格式的 802.11 数据帧（MPDU），需要按 802.11 处理并交给 mac80211。
 *      - 处理: 调用 `atbm_rx_80211_mpdu_bh_cb()`（或 `atbm_rx_tasklet_process_encap` 内部路由到该回调）-> `wsm_handle_rx()` -> 最终交给 mac80211。
 *      - 场景: 常规 Wi-Fi 数据帧，固件返回的帧保留为 802.11 格式。
 *
 *  - ATBM_RX_WSM_8023_DATA_FRAME
 *      - 含义: 硬件/固件已将帧转换为 802.3 (Ethernet) 格式并返回（通常用于桥接或特定 offload 场景）。
 *      - 处理: 调用 `atbm_rx_8023_framme_bh_cb()` 或 `wsm_receive_indication_8023_frame()` 走 802.3 数据路径，最终交付给网络栈作为以太网帧。
 *      - 场景: 硬件做了 L2 转换/封装，驱动不需要再做 802.11 解封装。
 *
 *  - ATBM_RX_WSM_GRO_FLUSH
 *      - 含义: 表示需要刷新 GRO（Generic Receive Offload）或触发上层合并/处理的指示帧。
 *      - 处理: 驱动会用该指示来触发 NAPI 调度或强制刷新 GRO 队列（可见在 `bh_sdio.c`/`util.c` 的分支处理），
 *        常用于固件通知上层现在应提交/刷新聚合的接收数据。
 *      - 场景: 固件/硬件在特定时刻要求内核完成当前 GRO/聚合的合并并交付。
 *
 * 关系与判定顺序:
 *  - RX 解包/路由代码会首先依据帧头或固件标记确定是 RAW（直接分发）还是 WSM 包；
 *  - 对于 WSM 包会进一步解析 WSM 子类型（命令 vs 数据）并设置相应 pkt_type；
 *  - 对于数据帧还需判断是否为 802.3 已转换格式（ATBM_RX_WSM_8023_DATA_FRAME）或 802.11 格式（ATBM_RX_WSM_DATA_FRAME）；
 *  - ATBM_RX_WSM_GRO_FLUSH 是控制类的“刷新”指示，通常不会包含需要交付的 payload，而是触发上层刷新/调度。
 *
 * 参考实现位置:
 *  - `hal_apollo/util.c`（主要的 WSM 解封装、pkt_type 赋值和分发逻辑）
 *  - `hal_apollo/bh_sdio.c` / `hal_apollo/apollo_usb.c`（不同总线如何生成/设置 pkt_type）
 */
/**
 * @brief Tasklet：根据 pkt_type 分发并调用相应的接收处理函数
 *
 * 详细说明：此函数在 tasklet/软中断上下文中运行，根据 skb->pkt_type 将接收帧
 * 分发到对应的处理路径（数据/命令/原始/GRO 刷新等）。函数返回 true 表示
 * skb 已被消费（调用者不应再使用），返回 false 表示 skb 未被消费（调用者可
 * 继续复用或释放）。
 *
 * pkt_type 的来源与处理（简要映射，便于追踪）:
 *  - ATBM_RX_RAW_FRAME
 *      - 在哪里设置：SDIO 路径 `hal_apollo/bh_sdio.c` 的 `atbm_sdio_process_read_data()`（read 后设置）；
 *        USB 路径在 `hal_apollo/apollo_usb.c` 也有设置 RAW 的位置。
 *      - 含义：固件/硬件返回的“原始”未封装帧
 *      - 处理函数：`atbm_rx_directly()`（在本文件中实现），直接分发到上层
 *
 *  - ATBM_RX_WSM_CMD_FRAME
 *      - 在哪里设置：WSM 分发入口 `atbm_rx_directly()` 中的 default 分支（见本文件 `switch(encap->wsm_id)`），
 *        将非数据的 WSM 消息标为 CMD_FRAME 并调用 encap->rx_func()
 *      - 含义：WSM 命令/事件帧（固件事件、命令应答等）
 *      - 处理函数：`atbm_process_wsm_cmd_frame()`
 *
 *  - ATBM_RX_WSM_DATA_FRAME
 *      - 在哪里设置：`atbm_rx_alloc_frame()`（本文件）在检测为 802.11 格式时为 skb 设置该类型；
 *      - 含义：WSM 封装的 802.11 数据帧（MPDU）
 *      - 处理函数：`atbm_rx_80211_mpdu_bh_cb()` -> `wsm_handle_rx()` -> mac80211
 *
 *  - ATBM_RX_WSM_8023_DATA_FRAME
 *      - 在哪里设置：`atbm_rx_alloc_frame()`（本文件）在检测为 802.3/以太网格式时由
 *        `wsm_rx_alloc_8023_frame()` 分配并设置 pkt_type
 *      - 含义：固件/硬件已将帧转换为 802.3 格式（用于桥接/offload）
 *      - 处理函数：`atbm_rx_8023_framme_bh_cb()` / `wsm_receive_indication_8023_frame()`（以太网交付路径）
 *
 *  - ATBM_RX_WSM_GRO_FLUSH
 *      - 在哪里设置/触发：SDIO 路径 `hal_apollo/bh_sdio.c` 中的 `atbm_sdio_napi_sched()`：
 *          - 如果 `encap->gro_flush == true`，直接调用 `ieee80211_napi_sched()`；
 *          - 否则会分配一个空 skb（`skb_flush`），设置 `skb_flush->pkt_type = ATBM_RX_WSM_GRO_FLUSH`，
 *            并通过 `encap->rx_func(encap, skb_flush)` 把该刷新请求提交到通用分发路径；
 *      - 含义：请求刷新 GRO（Generic Receive Offload）或触发上层合并/提交
 *      - 处理函数/效果：在本函数 case 分支中调用 `ieee80211_napi_sched(encap->hw_priv->hw)` 触发 NAPI；
 *        SDIO 的接收 BH（`atbm_sdio_rx_bh`）期望 `atbm_rx_tasklet_process_encap()` 对该 skb 返回 false，
 *        然后会 `BUG_ON(skb->pkt_type != ATBM_RX_WSM_GRO_FLUSH)` 并释放该 skb（即仅作为信号使用）。
 *
 * 判定顺序与注意事项：
 *  - WSM 解包/分发首先根据 WSM 消息头（encap->wsm_id）判断是否为聚合/单帧/命令等；
 *  - 对于数据帧，调用 `atbm_rx_alloc_frame()` 决定是 802.11 还是 802.3 并设置对应 pkt_type；
 *  - GRO 刷新既可能被直接触发（encap->gro_flush），也可能以特殊 skb 的形式注入到分发链路；
 *  - SDIO 路径在处理 GRO_FLUSH 时会以特殊方式提交/释放 skb，请勿把该 skb 当普通数据帧处理。
 *
 * 返回语义：
 *  - 返回 true：表示 skb 已被消费/交付（如数据帧被送上 mac80211 或命令帧被处理），调用者不再使用该 skb；
 *  - 返回 false：表示 skb 未被消费（例如 GRO_FLUSH 情况或某些控制路径），调用者可复用或释放该 skb。
 *
 * 参考位置：
 *  - 分发与分配：`hal_apollo/util.c`（atbm_rx_directly, atbm_rx_alloc_frame, atbm_rx_multi_rx 等）
 *  - SDIO GRO 路径：`hal_apollo/bh_sdio.c`（atbm_sdio_napi_sched(), atbm_sdio_rx_bh()）
 *  - USB 路径示例：`hal_apollo/apollo_usb.c`
 */
bool atbm_rx_tasklet_process_encap(struct wsm_rx_encap *encap,struct sk_buff *skb)
{
	enum atbm_rx_frame_type frame_type = skb->pkt_type;
	
	encap->skb = skb;
	encap->wsm = (struct wsm_hdr *)skb->data;
	switch (frame_type) {
	case ATBM_RX_RAW_FRAME:
		atbm_printk_bh("%s:RX_RAW_FRAME\n",__func__);
		atbm_rx_directly(encap);
		break;
	case ATBM_RX_WSM_CMD_FRAME:
		atbm_printk_bh("%s:WSM_CMD_FRAME\n",__func__);
		atbm_process_wsm_cmd_frame(encap);
		break;
#ifdef CONFIG_WIFI_BT_COMB
	case ATBM_RX_BLE_FRAME:
		atbm_printk_debug("%s:ble\n",__func__);
		atbm_rx_ble_framme_bh_cb(encap);
		goto consume;
#endif
	case ATBM_RX_WSM_DATA_FRAME:
		atbm_printk_bh("%s:RX_SLOW_MGMT_FRAME\n",__func__);
		atbm_rx_80211_mpdu_bh_cb(encap);
		goto consume;
	case ATBM_RX_WSM_8023_DATA_FRAME:
		atbm_rx_8023_framme_bh_cb(encap);
		goto consume;
	case ATBM_RX_DERICTLY_DATA_FRAME:
		WARN_ON(1);
		atbm_dev_kfree_skb(encap->skb);
		goto consume;
	case ATBM_RX_WSM_GRO_FLUSH:
		atbm_printk_bh("ATBM_RX_GRO_FLUSH\n");
		ieee80211_napi_sched(encap->hw_priv->hw);
		break;
	default:
		BUG_ON(1);
		break;
	}

	return false;
consume:
	return true;
}
#ifdef CONFIG_ATBM_BLE
int atbm_ble_do_ble_xmit(struct ieee80211_hw *hw,u8* xmit,size_t len)
{
	struct atbm_common *hw_priv = hw->priv;

	return wsm_ble_xmit(hw_priv,xmit,len);
}
#endif
#ifdef CONFIG_ATBM_SUPPORT_CSA
int atbm_do_csa_concurrent(struct ieee80211_hw *hw,struct list_head *head)
{
	struct atbm_common *hw_priv = hw->priv;
	struct wsm_csa_concurrent concurrent;
	struct ieee80211_csa_work *work;
	struct wsm_csa_concurrent_vif *vif;
	
	atbm_printk_csa("csa concurrent");

	if(atbm_bh_is_term(hw_priv)){
		return -ENOENT;
	}

	memset(&concurrent,0,sizeof(struct wsm_csa_concurrent));
	concurrent.vifs[0].if_id = 0xff;
	concurrent.vifs[1].if_id = 0xff;
	
	vif = &concurrent.vifs[0];
	
	list_for_each_entry(work, head, list){
		struct atbm_vif *priv =  (struct atbm_vif *)work->vif->drv_priv;

		if(atomic_read(&priv->enabled) == 0){
			continue;
		}

		vif->if_id    = priv->if_id;
		vif->channel  = channel_hw_value(work->chan);
		vif->chantyep = work->chan_type;

		if(vif == &concurrent.vifs[1]){
			break;
		}

		vif++;
	}

	if(concurrent.vifs[0].if_id == 0xff){
		return -ENOENT;
	}

	return 	wsm_csa_concurrent_req(hw_priv,&concurrent,0);
}
#endif

u32 atbm_get_fw_version(struct atbm_common *hw_priv)
{
	if (hw_priv->wsm_caps.firmwareVersion == 0xFFFF)
		return hw_priv->wsm_caps.firmwareGitVersion;
	else
		return hw_priv->wsm_caps.firmwareVersion;
}