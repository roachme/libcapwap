#ifndef CAPWAP_CAPWAP_H
#define CAPWAP_CAPWAP_H

#include "buf.h"
#include "../../src/tlv.h"
#include "log.h"
#include "dtls.h"
#include "echo.h"
#include "data.h"
#include "packet.h"
#include "msgelem.h"
#include "keepalive.h"
#include "change_state.h"
#include "join_request.h"
#include "join_response.h"
#include "discovery_request.h"
#include "discovery_response.h"
#include "config_status_request.h"
#include "config_status_response.h"
#include "config_update.h"
#include "wtp_event.h"
#include "image_data.h"
#include "reset.h"
#include "data_transfer.h"
#include "clear_config.h"
#include "station_config.h"

#define CW_PACKET_SIZE          1400 /* Average capwap packet size */
#define CW_CTRL_UDP_PORT        5246 /* CAPWAP Control Plane Port */
#define CW_DATA_UDP_PORT        5247 /* CAPWAP Data Plane Port */


/* TODO: move it to packet.c module */
/*
#define CW_PKT_INIT() (cw_pkt_t) {  \
    .cw_cw_dhl_hdr = {},            \
    .cw_dhl_hdr = {},               \
    .cw_hdr = {},                   \
    .ctrl_hdr = {}                  \
}
*/

/* @roachme: compound literal by C99.  */
/* TODO: _flags: should be able to set multiple flags (T, K) via this API.  */
/* TODO: why hlen is 2 ?.. */
#define CW_HDR_INIT(_rid, _wbid, _flags) (cw_hdr_t) { \
    .preamble    = 0,                  \
    .hlen        = 2,                  \
    .rid         = (_rid),             \
    .wbid        = (_wbid),            \
    .flags       = (_flags),           \
    .frag_id     = 0,                  \
    .frag_offset = 0,                  \
}

#define CW_CTRL_INIT(_msg_type, _seq_num) (cw_ctrl_hdr_t){   \
    .msg_type     = (_msg_type),            \
    .seq_num      = (_seq_num),             \
    .msg_elem_len = 0,                      \
    .flags        = 0,                      \
}

/* @brief List of 5 bit WBID in CAPWAP Header */
typedef enum cw_wbid_type {
    CW_WBID_RESERVED1   = 0,
    CW_WBID_DOT11       = 1,
    CW_WBID_RESERVED2   = 2,
    CW_WBID_RFID        = 3,
} cw_wbid_type_t;

/* CAPWAP Protocol Timers (RFC 5415, Section 4.7) */
typedef enum cw_timers {
    CW_TIMER_CHANGE_STATE_PENDING = 25,       /* ChangeStatePendingTimer, default 25s */
    CW_TIMER_DATA_CHANNEL_DEAD_INTERVAL = 60, /* DataChannelDeadInterval, default 60s (range 2*KeepAlive..240) */
    CW_TIMER_DATA_CHANNEL_KEEPALIVE = 30,     /* DataChannelKeepAlive, default 30s */
    CW_TIMER_DATA_CHECK = 30,                 /* DataCheckTimer, default 30s */
    CW_TIMER_DISCOVERY_INTERVAL = 5,          /* DiscoveryInterval, default 5s */
    CW_TIMER_DTLS_SESSION_DELETE = 5,         /* DTLSSessionDelete, default 5s */
    CW_TIMER_ECHO_INTERVAL = 30,              /* EchoInterval, default 30s */
    CW_TIMER_IDLE_TIMEOUT = 300,              /* IdleTimeout, default 300s */
    CW_TIMER_IMAGE_DATA_START = 30,           /* ImageDataStartTimer, default 30s */
    CW_TIMER_MAX_DISCOVERY_INTERVAL = 20,     /* MaxDiscoveryInterval, default 20s (range 2..180) */
    CW_TIMER_REPORT_INTERVAL = 120,           /* ReportInterval, default 120s */
    CW_TIMER_RETRANSMIT_INTERVAL = 3,         /* RetransmitInterval, default 3s */
    CW_TIMER_SILENT_INTERVAL = 30,            /* SilentInterval, default 30s */
    CW_TIMER_STATISTICS_TIMER = 120,          /* StatisticsTimer, default 120s */
    CW_TIMER_WAIT_DTLS = 60,                  /* WaitDTLS, default 60s (must be > 30) */
    CW_TIMER_WAIT_JOIN = 60,                  /* WaitJoin, default 60s (must be > 20) */
} cw_timers_t;

/* CAPWAP Protocol Variables (RFC 5415, Section 4.8) */
typedef enum cw_proto_vars {
    CW_PROTO_VAR_MAX_DISCOVERIES = 4,
    CW_PROTO_VAR_MAX_RETRANSMISSIONS = 5, /* MaxRetransmissions */
} cw_proto_vars_t;

/* AC capacity advertised in the AC Descriptor element. */
#define CW_AC_MAX_STATIONS  100   /* max wirelessly-associated client stations */
#define CW_AC_MAX_WTPS      32    /* max simultaneously active WTP sessions   */

/* CAPWAP protocol state machine (RFC 5415 Section 4.5). */
typedef enum capwap_state {
    CW_STATE_START = 0, /* pseudo-state before init.  */
    CW_STATE_IDLE,
    CW_STATE_DISCOVERY,
    CW_STATE_SULKING, /* (WTP only): penalty after repeated failures.  */
    CW_STATE_DTLS_SETUP,
    CW_STATE_AUTHORIZE,
    CW_STATE_DTLS_CONNECT,
    CW_STATE_JOIN,
    CW_STATE_IMAGE_DATA,
    CW_STATE_CONFIGURE,
    CW_STATE_DATA_CHECK,
    CW_STATE_RUN,
    CW_STATE_RESET,
    CW_STATE_DTLS_TEARDOWN,
    CW_STATE_DEAD, /* (AC only): end AC's per-WTP thread.  */
} capwap_state_t;

/* CAPWAP Control Messages (RFC 5415, Section 4.5.1.1 & RFC 5416, Section 5) */
typedef enum capwap_ctrl_msg {
    /* Discovery & Join Phase (RFC 5415, Sections 5 & 6) */
    CW_CTRL_MSG_DISCOVERY_REQ                   =  1, /* WTP -> AC: Broadcast/unicast search for available ACs */
    CW_CTRL_MSG_DISCOVERY_RES                   =  2, /* AC -> WTP: Advertises AC capabilities, load, and control IP */
    CW_CTRL_MSG_JOIN_REQ                        =  3, /* WTP -> AC: Requests to join AC over DTLS with WTP board/radio info */
    CW_CTRL_MSG_JOIN_RES                        =  4, /* AC -> WTP: Accepts/rejects join and provides AC descriptor/settings */

    /* Configuration Phase (RFC 5415, Sections 7 & 8.1) */
    CW_CTRL_MSG_CONFIGURATION_STATUS_REQ        =  5, /* WTP -> AC: Reports current WTP and radio operational configuration */
    CW_CTRL_MSG_CONFIGURATION_STATUS_RES        =  6, /* AC -> WTP: Pushes initial running config (timers, radios, policies) */
    CW_CTRL_MSG_CONFIGURATION_UPDATE_REQ        =  7, /* AC -> WTP: Modifies WTP or radio configuration dynamically during Run */
    CW_CTRL_MSG_CONFIGURATION_UPDATE_RES        =  8, /* WTP -> AC: Confirms dynamic configuration changes and result code */

    /* Runtime Events & Keep-Alive (RFC 5415, Sections 8.2–8.4) */
    CW_CTRL_MSG_WTP_EVENT_REQ                   =  9, /* WTP -> AC: Sends async events (Delete Station, stats, alarms) */
    CW_CTRL_MSG_WTP_EVENT_RES                   = 10, /* AC -> WTP: Acknowledges receipt of WTP Event Request */
    CW_CTRL_MSG_CHANGE_STATE_EVENT_REQ          = 11, /* WTP -> AC: Reports radio/WTP operational state transition (e.g. Run) */
    CW_CTRL_MSG_CHANGE_STATE_EVENT_RES          = 12, /* AC -> WTP: Acknowledges state transition event */
    CW_CTRL_MSG_ECHO_REQ                        = 13, /* WTP -> AC: Periodic control-channel heartbeat/keep-alive */
    CW_CTRL_MSG_ECHO_RES                        = 14, /* AC -> WTP: Heartbeat response confirming AC liveness */

    /* Firmware Management & Reset (RFC 5415, Sections 8.5 & 8.6) */
    CW_CTRL_MSG_IMAGE_DATA_REQ                  = 15, /* Bidirectional: Transfers firmware image chunks or initiates download */
    CW_CTRL_MSG_IMAGE_DATA_RES                  = 16, /* Bidirectional: Acknowledges firmware image chunk or initiation */
    CW_CTRL_MSG_RESET_REQ                       = 17, /* AC -> WTP: Commands WTP to reboot and optionally load new image */
    CW_CTRL_MSG_RESET_RES                       = 18, /* WTP -> AC: Confirms receipt of reset command before rebooting */

    /* Failover, Data Transfer & Factory Reset (RFC 5415, Sections 8.7–8.9) */
    CW_CTRL_MSG_PRIMARY_DISCOVERY_REQ           = 19, /* WTP -> AC: Probes primary AC while connected to a backup AC */
    CW_CTRL_MSG_PRIMARY_DISCOVERY_RES           = 20, /* AC -> WTP: Confirms primary AC availability for failback */
    CW_CTRL_MSG_DATA_TRANSFER_REQ               = 21, /* Bidirectional: Transfers crash dumps or diagnostic files */
    CW_CTRL_MSG_DATA_TRANSFER_RES               = 22, /* Bidirectional: Acknowledges diagnostic data transfer */
    CW_CTRL_MSG_CLEAR_CONFIGURATION_REQ         = 23, /* AC -> WTP: Resets WTP configuration back to factory defaults */
    CW_CTRL_MSG_CLEAR_CONFIGURATION_RES         = 24, /* WTP -> AC: Confirms factory configuration reset */

    /* Client Session Management (RFC 5415, Section 8.10) */
    CW_CTRL_MSG_STATION_CONFIGURATION_REQ       = 25, /* AC -> WTP: Adds or deletes a wireless client (STA) on the WTP */
    CW_CTRL_MSG_STATION_CONFIGURATION_RES       = 26, /* WTP -> AC: Confirms station addition or removal */

    /* IEEE 802.11 Binding Messages (RFC 5416, Section 5; IANA Enterprise 13277) */
    CW_CTRL_MSG_IEEE80211_WLAN_CONFIG_REQ       = 3398912, /* (13277 << 8) | 0 | AC -> WTP: Adds, updates, or deletes an 802.11 WLAN/SSID */
    CW_CTRL_MSG_IEEE80211_WLAN_CONFIG_RES       = 3398913, /* (13277 << 8) | 1 | WTP -> AC: Confirms WLAN change and returns assigned BSSID */
} capwap_ctrl_msg_t;

/* CAPWAP Protocol Message Elements (RFC 5415, Section 4.6) */
typedef enum cw_msg_elem {
    CW_MSG_ELEM_AC_DESCRIPTOR                   = 1,
    CW_MSG_ELEM_AC_IPV4_LIST                    = 2,
    CW_MSG_ELEM_AC_IPV6_LIST                    = 3,
    CW_MSG_ELEM_AC_NAME                         = 4,
    CW_MSG_ELEM_NAME_PRIO                       = 5,
    CW_MSG_ELEM_TIMESTAMP                       = 6,
    CW_MSG_ELEM_MAC_ACL                         = 7,
    CW_MSG_ELEM_STATION                         = 8,
    CW_MSG_ELEM_RESERVED1                       = 9,
    CW_MSG_ELEM_CTRL_IPV4_ADDR                  = 10,
    CW_MSG_ELEM_CTRL_IPV6_ADDR                  = 11,
    CW_MSG_ELEM_CAPWAP_TIMERS                   = 12,
    CW_MSG_ELEM_TX_DATA                         = 13,
    CW_MSG_ELEM_TX_MODE                         = 14,
    CW_MSG_ELEM_DECRYPT_ERR_REPORT              = 15,
    CW_MSG_ELEM_DECRYPT_ERR_REPORT_PERIOD       = 16,
    CW_MSG_ELEM_DEL_MAC_ACL_ENTRY               = 17,
    CW_MSG_ELEM_DEL_STA                         = 18,
    CW_MSG_ELEM_RESERVED2                       = 19,
    CW_MSG_ELEM_DISC_TYPE                       = 20,
    CW_MSG_ELEM_DUP_IPV4_ADDR                   = 21,
    CW_MSG_ELEM_DUP_IPV6_ADDR                   = 22,
    CW_MSG_ELEM_IDLE_TIMEOUT                    = 23,
    CW_MSG_ELEM_IMAGE_DATA                      = 24,
    CW_MSG_ELEM_IMAGE_ID                        = 25,
    CW_MSG_ELEM_IMAGE_INFO                      = 26,
    CW_MSG_ELEM_INIT_DOWNLOAD                   = 27,
    CW_MSG_ELEM_LOCATION_DATA                   = 28,
    CW_MSG_ELEM_MAX_MSG_LENGTH                  = 29,
    CW_MSG_ELEM_CAPWAP_LOCAL_IPV4_ADDR          = 30,
    CW_MSG_ELEM_RADIO_ADMIN_STATE               = 31,
    CW_MSG_ELEM_RADIO_OPER_STATE                = 32,
    CW_MSG_ELEM_RESULT_CODE                     = 33,
    CW_MSG_ELEM_RETURNED_MSG_ELEM               = 34,
    CW_MSG_ELEM_SESSION_ID                      = 35,
    CW_MSG_ELEM_STATISTICS_TIMER                = 36,
    CW_MSG_ELEM_VENDOR_SPECIFIC                 = 37,
    CW_MSG_ELEM_WTP_BOARD_DATA                  = 38,
    CW_MSG_ELEM_WTP_DESCRIPTOR                  = 39,
    CW_MSG_ELEM_WTP_FALLBACK                    = 40,
    CW_MSG_ELEM_WTP_FRAME_TUNNEL_MODE           = 41,
    CW_MSG_ELEM_RESERVED3                       = 42,
    CW_MSG_ELEM_RESERVED4                       = 43,
    CW_MSG_ELEM_WTP_MAC_TYPE                    = 44,
    CW_MSG_ELEM_WTP_NAME                        = 45,
    CW_MSG_ELEM_RESERVED5                       = 46,
    CW_MSG_ELEM_WTP_RADIO_STATISTICS            = 47,
    CW_MSG_ELEM_WTP_REBOOT_STATISTICS           = 48,
    CW_MSG_ELEM_WTP_STATIC_IP_ADDR              = 49,
    CW_MSG_ELEM_CAPWAP_LOCAL_IPV6_ADDR          = 50,
    CW_MSG_ELEM_CAPWAP_TRANSPORT_PROTOCOL       = 51,
    CW_MSG_ELEM_MTU_DISCOVERY_PADDING           = 52,
    CW_MSG_ELEM_ECN_SUPPORT                     = 53,

    /* IEEE 802.11 binding message elements (1024+) */
    CW_MSG_ELEM_IEEE80211_ADD_WLAN              = 1024,
    CW_MSG_ELEM_IEEE80211_ANTENNA               = 1025,
    CW_MSG_ELEM_IEEE80211_ASSIGNED_WTP_BSSID    = 1026,
    CW_MSG_ELEM_IEEE80211_DELETE_WLAN           = 1027,
    CW_MSG_ELEM_IEEE80211_DIRECT_SEQ_CTRL       = 1028,
    CW_MSG_ELEM_IEEE80211_INFO_ELEM             = 1029,
    CW_MSG_ELEM_IEEE80211_MAC_OPERATION         = 1030,
    CW_MSG_ELEM_IEEE80211_MIC_COUNTERMEASURES   = 1031,
    CW_MSG_ELEM_IEEE80211_MULTI_DOMAIN_CAP      = 1032,
    CW_MSG_ELEM_IEEE80211_OFDM_CTRL             = 1033,
    CW_MSG_ELEM_IEEE80211_RATE_SET              = 1034,
    CW_MSG_ELEM_IEEE80211_RSNA_ERR_REPORT       = 1035,
    CW_MSG_ELEM_IEEE80211_STATION               = 1036,
    CW_MSG_ELEM_IEEE80211_STATION_QOS_PROFILE   = 1037,
    CW_MSG_ELEM_IEEE80211_STATION_SESSION_KEY   = 1038,
    CW_MSG_ELEM_IEEE80211_STATISTICS            = 1039,
    CW_MSG_ELEM_IEEE80211_SUPPORTED_RATES       = 1040,
    CW_MSG_ELEM_IEEE80211_TX_POWER              = 1041,
    CW_MSG_ELEM_IEEE80211_TX_POWER_LEVEL        = 1042,
    CW_MSG_ELEM_IEEE80211_UPDATE_STATION_QOS    = 1043,
    CW_MSG_ELEM_IEEE80211_UPDATE_WLAN           = 1044,
    CW_MSG_ELEM_IEEE80211_WTP_QOS               = 1045,
    CW_MSG_ELEM_IEEE80211_WTP_RADIO_CONFIG      = 1046,
    CW_MSG_ELEM_IEEE80211_WTP_RADIO_FAIL_ALARM  = 1047,
    CW_MSG_ELEM_IEEE80211_WTP_RADIO_INFO        = 1048,
} cw_msg_elem_t;

#endif
