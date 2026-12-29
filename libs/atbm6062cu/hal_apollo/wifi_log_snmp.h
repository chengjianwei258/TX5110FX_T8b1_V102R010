#ifndef __WIFILOG_SNMP_H__
#define __WIFILOG_SNMP_H__

#include <linux/hash.h>
#include <linux/list.h>
#include "mac80211/ieee80211_i.h"

#define LOG_EXPIRE_DAYS  (7)
#define LOG_DIR          "/var/log"

enum {
	FRAME_ACTION_SEND = 0,
	FRAME_ACTION_RECV = 1,
};

struct ieee802_1x_hdr {
    u8 version;
    u8 type;
    u16 length;
    /* followed by length octets of data */
} __packed;

#define DHCP_MAGIC        0x63825363
struct dhcphdr
{
    u8 op;
    u8 htype;
    u8 hlen;
    u8 hops;
    u32 xid;
    u16 secs;
    u16 flags;
    u32 ciaddr;
    u32 yiaddr;
    u32 siaddr;
    u32 giaddr;
    u8 chaddr[16];
    u8 sname[64];
    u8 file[128];
    u32 cookie;
	// DHCP options
 } __packed;

enum eap_type {
    EAP_PACKET = 0,
    EAPOL_START,
    EAPOL_LOGOFF,
    EAPOL_KEY,
    EAPOL_ENCAP_ASF_ALERT
};

static const char *eap_types[] = {
    [EAP_PACKET]        = "EAP-Packet",
    [EAPOL_START]       = "EAPOL-Start",
    [EAPOL_LOGOFF]      = "EAPOL-Logoff",
    [EAPOL_KEY]     = "EAPOL-Key",
    [EAPOL_ENCAP_ASF_ALERT] = "EAPOL-Encap-ASF-Alert"
};

enum dhcp_type {
    DHCP_DISCOVER = 1,
    DHCP_OFFER,
    DHCP_REQUEST,
    DHCP_DECLINE,
    DHCP_ACK,
    DHCP_NAK,
    DHCP_RELEASE,
    DHCP_INFORM
};

static const char *dhcp_types[] = {
	[DHCP_DISCOVER]        = "DHCP-Discover",
    [DHCP_OFFER]       = "DHCP-Offer",
    [DHCP_REQUEST]     = "DHCP-Request",
    [DHCP_DECLINE]     = "DHCP-Decline",
    [DHCP_ACK]         = "DHCP-Ack",
    [DHCP_NAK]        = "DHCP-Nak",
    [DHCP_RELEASE]     = "DHCP-Release",
    [DHCP_INFORM]      = "DHCP-Inform"
};

enum e_log_event {
    ATBM_LOG_EVENT_AUTH_ALG_MISMATCH,
    ATBM_LOG_EVENT_AUTH_TRANSACTION_ERR,
    ATBM_LOG_EVENT_AUTH_DENIED,
    ATBM_LOG_EVENT_AUTH_SAE_FAIL,
    ATBM_LOG_EVENT_AUTH_SAE_DENIED,
    ATBM_LOG_EVENT_ASSOC_REJECT_TEMP,
    ATBM_LOG_EVENT_ASSOC_DENIED,
    ATBM_LOG_EVENT_INVALID_AID,
    ATBM_LOG_EVENT_NO_BASIC_RATES,
    ATBM_LOG_EVENT_INSERT_STA_FAILED,
    ATBM_LOG_EVENT_P2P_IE_MISSING,
    ATBM_LOG_EVENT_CHANNEL_CHANGE,
    ATBM_LOG_EVENT_SSID_CHANGE,
    ATBM_LOG_EVENT_RESUME_DISCONNECT,
    ATBM_LOG_EVENT_AUTH_TIMEOUT,
    ATBM_LOG_EVENT_ASSOC_TOO_LATE,
    ATBM_LOG_EVENT_AUTH_BSSID_MISMATCH,
    ATBM_LOG_EVENT_IFTYPE_NOT_SUPPORT,
    ATBM_LOG_EVENT_ASSOC_TIMEOUT,
    ATBM_LOG_EVENT_AUTH_OR_ASSOC_DISABLE,
    ATBM_LOG_EVENT_WEP_FAILED,
    ATBM_LOG_EVENT_STA_INACTIVITY,
    ATBM_LOG_EVENT_RADAR_DETECTED,
    ATBM_LOG_EVENT_CIPHER_TYPE_ERR,
    ATBM_LOG_EVENT_ERR_HDR,
    ATBM_LOG_EVENT_RX_H_8023,
    ATBM_LOG_EVENT_RX_ERR_DECRYPT,
    ATBM_LOG_EVENT_ERR_SKB_LEN,
    ATBM_LOG_EVENT_TX_FAILED,
    ATBM_LOG_EVENT_TX_PS,
    ATBM_LOG_EVENT_RX_FAILED,
    ATBM_LOG_EVENT_MAX,
};

#define IS_BOOTP_PORT(src_port,des_port) ((((src_port) == 67)&&((des_port) == 68)) || \
										   (((src_port) == 68)&&((des_port) == 67)))

#define MAX_LOG_LIST_NODE (32)
typedef struct wifi_log_cxt {
    struct list_head list;
    atomic_t node_cnt;
    struct atbm_work_struct work;
    spinlock_t lock;
}wifi_log_cxt_t;

typedef struct wifi_log_list_node {
    struct list_head list;
    size_t size;
    void *buf;
}wifi_log_list_node_t;

                                          
int chr_wifi_proc_init();
void chr_wifi_proc_deinit();
void chr_wifi_write_log(const char *fmt, ...);
//#define chr_wifi_write_log  printk
void atbm_wifi_log_mgmt_record(u8 vif_type, const u8 *mac, u8 fc, u8 action,
            u16 status, u16 reason);
void atbm_wifi_log_data_tx_record(struct sk_buff *skb);
void atbm_wifi_log_data_rx_record(struct sk_buff *skb);
void atbm_wifi_log_event_record(enum e_log_event type, const char *fmt, ...);
#endif