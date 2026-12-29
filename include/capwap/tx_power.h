#ifndef CAPWAP_TX_POWER_H
#define CAPWAP_TX_POWER_H

#include <stdint.h>

#include "buf.h"

/* Upper bound on power levels carried in one TX Power Level element. */
#define CW_TX_POWER_LEVELS_MAX 32

/* IEEE 802.11 Transmit Power (Type 1041, RFC 5416 §4.6.19): the radio's
 * current transmit power in dBm. */
typedef struct cw_80211_tx_power {
    uint8_t  radio_id;
    uint16_t tx_power;
} cw_80211_tx_power_t;

/* IEEE 802.11 Transmit Power Level (Type 1042, RFC 5416 §4.6.20): the list
 * of power levels the radio supports, indexed from 0. */
typedef struct cw_80211_tx_power_level {
    uint8_t  radio_id;
    uint16_t num_levels;
    uint16_t power_level[CW_TX_POWER_LEVELS_MAX];
} cw_80211_tx_power_level_t;

int cw_80211_tx_power_put(cw_buf_t *buf, const cw_80211_tx_power_t *tp);
int cw_80211_tx_power_get(cw_buf_t *buf, cw_80211_tx_power_t *tp);

int cw_80211_tx_power_level_put(cw_buf_t *buf, const cw_80211_tx_power_level_t *tpl);
int cw_80211_tx_power_level_get(cw_buf_t *buf, cw_80211_tx_power_level_t *tpl);

#endif /* CAPWAP_TX_POWER_H */
