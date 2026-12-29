#include <string.h>

#include "tlv.h"
#include "../include/capwap/buf.h"
#include "../include/capwap/capwap.h"
#include "../include/capwap/tx_power.h"

/* TX Power (1041): Radio ID (1 octet) + Current TX Power (2 octets). */
int cw_80211_tx_power_put(cw_buf_t *buf, const cw_80211_tx_power_t *tp)
{
    /* TODO: there should be 1 byte reserved. Do i need to take it into account
     * when set values?  */
    uint8_t tmp[3];
    cw_buf_t sub;

    if (!buf || !tp)
        return -1;

    cw_buf_init(&sub, tmp, sizeof(tmp));
    if (cw_buf_put8(&sub, tp->radio_id) < 0)
        return -1;
    if (cw_buf_put16(&sub, tp->tx_power) < 0)
        return -1;

    return cw_tlv_put_bytes(buf, CW_MSG_ELEM_IEEE80211_TX_POWER,
                            (uint16_t)sub.offset, sub.data);
}

int cw_80211_tx_power_get(cw_buf_t *buf, cw_80211_tx_power_t *tp)
{
    uint16_t type, len;

    if (!buf || !tp)
        return -1;
    if (cw_tlv_peek(buf, &type, &len) < 0)
        return -1;
    if (type != CW_MSG_ELEM_IEEE80211_TX_POWER || len != 3)
        return -1;

    buf->offset += 4;
    if (cw_buf_get8(buf, &tp->radio_id) < 0)
        return -1;
    if (cw_buf_get16(buf, &tp->tx_power) < 0)
        return -1;

    return 0;
}

/* TX Power Level (1042): Radio ID (1 octet) + Num Levels (2 octets) +
 * Power Level (2 octets) for each level. */
int cw_80211_tx_power_level_put(cw_buf_t *buf, const cw_80211_tx_power_level_t *tpl)
{
    uint8_t tmp[3 + 2 * CW_TX_POWER_LEVELS_MAX];
    cw_buf_t sub;
    uint16_t i;

    if (!buf || !tpl)
        return -1;
    if (tpl->num_levels == 0 || tpl->num_levels > CW_TX_POWER_LEVELS_MAX)
        return -1;

    cw_buf_init(&sub, tmp, sizeof(tmp));
    if (cw_buf_put8(&sub, tpl->radio_id) < 0)
        return -1;
    if (cw_buf_put16(&sub, tpl->num_levels) < 0)
        return -1;
    for (i = 0; i < tpl->num_levels; i++)
        if (cw_buf_put16(&sub, tpl->power_level[i]) < 0)
            return -1;

    return cw_tlv_put_bytes(buf, CW_MSG_ELEM_IEEE80211_TX_POWER_LEVEL,
                            (uint16_t)sub.offset, sub.data);
}

int cw_80211_tx_power_level_get(cw_buf_t *buf, cw_80211_tx_power_level_t *tpl)
{
    uint16_t type, len, i;

    if (!buf || !tpl)
        return -1;
    if (cw_tlv_peek(buf, &type, &len) < 0)
        return -1;
    if (type != CW_MSG_ELEM_IEEE80211_TX_POWER_LEVEL || len < 3 || (len - 3) % 2 != 0)
        return -1;

    buf->offset += 4;
    if (cw_buf_get8(buf, &tpl->radio_id) < 0)
        return -1;
    if (cw_buf_get16(buf, &tpl->num_levels) < 0)
        return -1;
    if (tpl->num_levels == 0 || tpl->num_levels > CW_TX_POWER_LEVELS_MAX)
        return -1;
    if ((size_t)len != 3 + 2 * (size_t)tpl->num_levels)
        return -1;

    for (i = 0; i < tpl->num_levels; i++)
        if (cw_buf_get16(buf, &tpl->power_level[i]) < 0)
            return -1;

    return 0;
}
