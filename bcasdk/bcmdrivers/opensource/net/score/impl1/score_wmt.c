/*
    <:copyright-BRCM:2024:DUAL/GPL:standard

    Copyright (c) 2024 Broadcom
    All Rights Reserved

    Unless you and Broadcom execute a separate written software license
    agreement governing use of this software, this software is licensed
    to you under the terms of the GNU General Public License version 2
    (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
    with the following added to such license:

    As a special exception, the copyright holders of this software give
    you permission to link this software with independent modules, and
    to copy and distribute the resulting executable under terms of your
    choice, provided that you also meet, for each linked independent
    module, the terms and conditions of the license of that module.
    An independent module is a module which is not derived from this
    software.  The special exception does not apply to any modifications
    of the software.

    Not withstanding the above, under no circumstances may you combine
    this software in any way with any other Broadcom software provided
    under a license other than the GPL, without Broadcom's express prior
    written consent.

    :>
 */

/* Broadcom WMT module*/
#include <linux/types.h>
#include <linux/module.h>
#include <linux/version.h>
#include <linux/seq_file.h>
#include <linux/proc_fs.h>

#include "score_int.h"
#include <linux/bcm_log.h>
#include <linux/netdevice.h>
#include <linux/bcm_netdevice.h>
#include <linux/bcm_skb_defines.h>

static spinlock_t   score_wmt_db_lock;
#define SCORE_WMT_DB_LOCK()     spin_lock_bh(&score_wmt_db_lock);
#define SCORE_WMT_DB_UNLOCK()   spin_unlock_bh(&score_wmt_db_lock);

#define WMT_MAX_STREAMS     64

// each stream_key will map to one mac-tid pair, however multiple stream_keys can map to same mac-tid pair
// idx_next, idx_prev double linked list for easier updating stream stats when mac-tid stat is obtained from wl driver.
typedef struct {
    score_stream_key_t      stream_key;
    uint8_t                 dst_mac[6];
    uint8_t                 tid;
    uint8_t                 flags;
    uint8_t                 idx_next, idx_prev;
    void                    *tx_dev;
    wmt_mactid_stats_t      acc_stats;              // accumulated stats
} wmt_stream_mac_tid_t;

#define WMT_FLAG_VALID              (1<<0)
#define WMT_FLAG_ACC_STATS_VALID    (1<<1)
#define WMT_FLAG_DHD                (1<<2)
#define WMT_FLAG_PENDING_DELETE     (1<<3)
#define WMT_FLAG_RX                 (1<<4)

#define IS_STREAM_VALID(entry)              ((entry)->flags & WMT_FLAG_VALID)
#define IS_STREAM_ACC_STATS_VALID(entry)    ((entry)->flags & WMT_FLAG_ACC_STATS_VALID)
#define IS_STREAM_DHD(entry)                ((entry)->flags & WMT_FLAG_DHD)
#define IS_STREAM_PENDING_DELETE(entry)     ((entry)->flags & WMT_FLAG_PENDING_DELETE)
#define IS_STREAM_RX(entry)                 ((entry)->flags & WMT_FLAG_RX)

#define WMT_MAX_RADIOS      4

wmt_stream_mac_tid_t wmt_db[WMT_MAX_STREAMS];
int active_mactid_count;
int active_radio_mactid_count[WMT_MAX_RADIOS];
static char wmt_radio_names[WMT_MAX_RADIOS][IFNAMSIZ];
static void *wmt_radio_devs[WMT_MAX_RADIOS];
static DEFINE_SPINLOCK(wmt_radio_lock);
int wmt_wlan_version = WMT_VERSION;
static int wmt_version_checked = 0;

static wmt_param_bin_cfg_t cur_bin_cfgs = {
    .op = WMT_BIN_CFG_SET,
    .cfg = {
#define WMT_STAT(name, dir, str, ...) __VA_ARGS__,
    WMT_STAT_GLOBAL_TYPE_LIST
    WMT_STAT_LINK_TYPE_LIST
#undef WMT_STAT
    }
};

static wmt_stat_dir_t wmt_stat_global_dir[] = {
#define WMT_STAT(name, dir, str, ...) dir,
    WMT_STAT_GLOBAL_TYPE_LIST
#undef WMT_STAT
};

static wmt_stat_dir_t wmt_stat_link_dir[] = {
#define WMT_STAT(name, dir, str, ...) dir,
    WMT_STAT_LINK_TYPE_LIST
#undef WMT_STAT
};

#define WMT_IDX_INVALID     0xff

static int _wmt_db_add_mactid_ref(int cur_idx, uint8_t *mac, uint8_t pri)
{
    int idx;
    wmt_stream_mac_tid_t *cur = &wmt_db[cur_idx];
    
    cur->idx_next = cur->idx_prev = WMT_IDX_INVALID;
    for (idx=0; idx<WMT_MAX_STREAMS; idx++)
    {
        wmt_stream_mac_tid_t *head = &wmt_db[idx];
        if (IS_STREAM_VALID(head) && !IS_STREAM_PENDING_DELETE(head) &&
            (idx != cur_idx) && !memcmp(head->dst_mac, mac, 6) && (head->tid == pri))
        {
            if (wmt_wlan_version >= 2 && (IS_STREAM_RX(cur) != IS_STREAM_RX(head)))
                continue;

            // insert before list
            cur->idx_next = idx;
            cur->idx_prev = head->idx_prev;
            if (head->idx_prev != WMT_IDX_INVALID)
                wmt_db[head->idx_prev].idx_next = cur_idx;
            head->idx_prev = cur_idx;
            return idx;
        }
    }
    return SCORE_ERR_STREAM_CT_NOTFOUND;
}

static void _wmt_db_del_mactid_ref(int cur_idx)
{
    wmt_stream_mac_tid_t *cur = &wmt_db[cur_idx];
    if (cur->idx_next != WMT_IDX_INVALID)
        wmt_db[cur->idx_next].idx_prev = cur->idx_prev;
    if (cur->idx_prev != WMT_IDX_INVALID)
        wmt_db[cur->idx_prev].idx_next = cur->idx_next;
//    cur->idx_next = cur->idx_prev = WMT_IDX_INVALID;
}

static int _wmt_db_find_mac_tid_idx(int exclude_idx, uint8_t pri, uint8_t *mac, uint8_t is_rx)
{
    int idx;
    for (idx=0; idx<WMT_MAX_STREAMS; idx++)
    {
        wmt_stream_mac_tid_t *cur = &wmt_db[idx];
        if (IS_STREAM_VALID(cur) && !IS_STREAM_PENDING_DELETE(cur) &&
            (idx != exclude_idx) && !memcmp(cur->dst_mac, mac, 6) && (cur->tid == pri))
        {
            if (wmt_wlan_version < 2 || (!!is_rx == !!IS_STREAM_RX(cur)))
                return idx;
        }
    }
    //__logDebug("mac-tid[%pM-%x] exclude %d idx=%d", mac, pri, exclude_idx, SCORE_ERR_STREAM_CT_NOTFOUND);
    return SCORE_ERR_INTERNAL;
}

static int _wmt_db_find_stream_idx(uint16_t streamkey)
{
    int idx;
    for (idx=0; idx<WMT_MAX_STREAMS; idx++)
        if ((wmt_db[idx].flags & WMT_FLAG_VALID) && (wmt_db[idx].stream_key.val == streamkey))
        {
            //__logDebug("streamkey=%x idx=%d", streamkey, idx);
            return idx;
        }
    //__logDebug("streamkey=%x idx=%d", streamkey, SCORE_ERR_STREAM_CT_NOTFOUND);
    return SCORE_ERR_INTERNAL;
}

static int _wmt_db_alloc_stream_idx(uint16_t streamkey)
{
    int idx;
    for (idx=0; idx<WMT_MAX_STREAMS; idx++)
        if ((wmt_db[idx].flags & WMT_FLAG_VALID) == 0)
        {
            //__logDebug("streamkey=%x idx=%d", streamkey, idx);
            return idx;
        }
    //__logDebug("streamkey=%x idx=%d", streamkey, SCORE_ERR_STREAM_ID_ALLOC_FAIL);
    return SCORE_ERR_INTERNAL;
}

static int _wmt_mac_tid_mon_op(uint8_t op, wmt_stream_mac_tid_t *entry);

static int _wmt_db_entry_add(int idx, uint16_t streamkey, uint8_t pri, uint8_t *mac, blog_score_flow_info_t *score_flow_info)
{
    wmt_stream_mac_tid_t *entry;
    entry = &wmt_db[idx];

    // validation for priority/tid
    if (pri >= 8)
    {
        __logError("wmt_db[%d] streamkey=%x mac[%pM] priority %d invalid", idx, streamkey, mac, pri);
        return SCORE_ERR_INTERNAL;
    }
    // validation
    if (IS_STREAM_VALID(entry)) 
    {
        if (entry->stream_key.val != streamkey)
        {
            __logError("wmt_db[%d] streamkey %x != %x", idx, entry->stream_key.val, streamkey);
            return SCORE_ERR_STREAM_ID_INVALID;
        }
        if (memcmp(entry->dst_mac, mac, 6))
        {
            __logError("wmt_db[%d] mac %pM != %pM", idx, entry->dst_mac, mac);
            return SCORE_ERR_INTERNAL;
        }
        if (entry->tid != pri)
        {
            __logError("wmt_db[%d] streamkey=%x mac[%pM] priority %d != %d", idx, streamkey, mac, entry->tid, pri);
            return SCORE_ERR_INTERNAL;
        }
    }
    else
    {
        void *wlan_dev = score_flow_info->rx_from_wlan_peer ? score_flow_info->rx_dev_p : score_flow_info->tx_dev;

        entry->stream_key.val = streamkey;
        memcpy(entry->dst_mac, mac, 6);
        entry->tid = pri;
        entry->flags |= WMT_FLAG_VALID;
        if (score_flow_info->rx_from_wlan_peer)
            entry->flags |= WMT_FLAG_RX;
        if (is_netdev_wlan_dhd((struct net_device *)wlan_dev))
            entry->flags |= WMT_FLAG_DHD;
        entry->tx_dev = wlan_dev;
        
        _wmt_db_add_mactid_ref(idx, mac, pri);

        __logDebug("streamkey=%x idx=%d flags=%x prev=%x next=%x", streamkey, idx, entry->flags, entry->idx_prev, entry->idx_next);

        if (_wmt_db_find_mac_tid_idx(idx, pri, mac, IS_STREAM_RX(entry)) < 0)  // 1st occurance of mac-tid do enable
            _wmt_mac_tid_mon_op(WMT_MON_ENABLE, entry);
    }

    return SCORE_ERR_OK;
}

static int _wmt_db_entry_del(int idx, uint16_t streamkey, uint8_t pri, uint8_t *mac)
{
    wmt_stream_mac_tid_t *entry;
    entry = &wmt_db[idx];

    // validation for priority/tid
    if (pri >= 8)
    {
        __logError("wmt_db[%d] streamkey=%x mac[%pM] priority %d invalid", idx, streamkey, mac, pri);
        return SCORE_ERR_INTERNAL;
    }
    // validation
    if (IS_STREAM_VALID(entry))
    {
        if (entry->stream_key.val != streamkey)
        {
            __logError("wmt_db[%d] streamkey %x != %x", idx, entry->stream_key.val, streamkey);
            return SCORE_ERR_STREAM_ID_INVALID;
        }
        if (memcmp(entry->dst_mac, mac, 6))
        {
            __logError("wmt_db[%d] mac %pM != %pM", idx, entry->dst_mac, mac);
            return SCORE_ERR_INTERNAL;
        }
        if (entry->tid != pri)
        {
            __logError("wmt_db[%d] streamkey=%x mac[%pM] priority %d != %d", idx, streamkey, mac, entry->tid, pri);
            return SCORE_ERR_INTERNAL;
        }

        _wmt_db_del_mactid_ref(idx);

        if (_wmt_db_find_mac_tid_idx(idx, pri, mac, IS_STREAM_RX(entry)) < 0)    // last occurance of mac-tid, do disable
        {
            _wmt_mac_tid_mon_op(WMT_MON_DISABLE, entry);
        }
        else
        {
            memset(entry, 0, sizeof(wmt_stream_mac_tid_t));
            entry->idx_next = WMT_IDX_INVALID;
            entry->idx_prev = WMT_IDX_INVALID;
        }
    }
    return SCORE_ERR_OK;
}

static void _wmt_db_add_stat_hist(wmt_stat_hist_t *sum, wmt_stat_hist_t *cur)
{
    int idx;

    // add histogram
    for (idx=0; idx<WMT_MAX_BINS; idx++)
        sum->hist.val[idx] += cur->hist.val[idx];

    // add stat
    sum->stat.reports_num += cur->stat.reports_num;
    if (sum->stat.max_value < cur->stat.max_value)
        sum->stat.max_value = cur->stat.max_value;
    if (sum->stat.min_value > cur->stat.min_value)
        sum->stat.min_value = cur->stat.min_value;
    sum->stat.acc_value += cur->stat.acc_value;
    sum->stat.acc_sq_value += cur->stat.acc_sq_value;
}

static int _wmt_db_add_entry_stat(wmt_stream_mac_tid_t *entry, wmt_param_mon_ops_t *result)
{
    int link_idx, stype_idx;
    wmt_stat_dir_t stream_dir = IS_STREAM_RX(entry) ? WMT_DIR_RX : WMT_DIR_TX;

    if (!(entry->flags & WMT_FLAG_ACC_STATS_VALID))
    {
        memset(&entry->acc_stats, 0, sizeof(wmt_mactid_stats_t));
        entry->acc_stats.version = result->mactid_stats.version ? result->mactid_stats.version : WMT_VERSION;
        entry->acc_stats.link_cnt = result->mactid_stats.link_cnt;
        if (entry->acc_stats.link_cnt > WLAN_MLO_LINK_MAX)
        {
            __logError("Error: per channel cnt %d > %d\n", entry->acc_stats.link_cnt, WLAN_MLO_LINK_MAX);
            entry->acc_stats.link_cnt = WLAN_MLO_LINK_MAX;
        }
        for (link_idx = 0; link_idx < entry->acc_stats.link_cnt; link_idx++)
        {
            entry->acc_stats.link_stats[link_idx].chanspec = result->mactid_stats.link_stats[link_idx].chanspec;
            entry->acc_stats.link_stats[link_idx].link_id = result->mactid_stats.link_stats[link_idx].link_id;
        }
        entry->flags |= WMT_FLAG_ACC_STATS_VALID;
    }

    if (stream_dir == WMT_DIR_RX || wmt_wlan_version < 2)
        entry->acc_stats.global_stats.timestamp = result->mactid_stats.global_stats.timestamp;
    for (stype_idx = 0; stype_idx < WMT_STAT_GLOBAL_TYPE_MAX; stype_idx++)
    {
        if (wmt_stat_global_dir[stype_idx] == stream_dir)
        {
            _wmt_db_add_stat_hist(&(entry->acc_stats.global_stats.wmt_stat_hist[stype_idx]), 
                                  &(result->mactid_stats.global_stats.wmt_stat_hist[stype_idx]));
        }
    }

    for (link_idx = 0; link_idx < entry->acc_stats.link_cnt; link_idx++)
    {
        if (stream_dir == WMT_DIR_TX || wmt_wlan_version < 2)
            entry->acc_stats.link_stats[link_idx].timestamp = result->mactid_stats.link_stats[link_idx].timestamp;
        for (stype_idx = 0; stype_idx < WMT_STAT_LINK_TYPE_MAX; stype_idx++)
        {
            if (wmt_stat_link_dir[stype_idx] == stream_dir)
            {
                _wmt_db_add_stat_hist(&(entry->acc_stats.link_stats[link_idx].wmt_stat_hist[stype_idx]), 
                                      &(result->mactid_stats.link_stats[link_idx].wmt_stat_hist[stype_idx]));
            }
        }
    }

    return SCORE_ERR_OK;
}

static uint8_t _wmt_get_driver_tid(wmt_stream_mac_tid_t *entry)
{
    if (wmt_wlan_version >= 2)
    {
        if (IS_STREAM_RX(entry))
            return WMT_TID_PACK(WMT_TID_INVALID, entry->tid);
        else
            return WMT_TID_PACK(entry->tid, WMT_TID_INVALID);
    }
    return entry->tid;
}

/* return idx of wmt_db being updated, otherwise  negative error code */
static int _wmt_db_refresh_stats(wmt_param_mon_ops_t *mactid_result)
{
    int idx;
    wmt_stream_mac_tid_t *entry, *next, *prev;
    uint8_t search_tid = mactid_result->tid;
    uint8_t is_rx = 0;
    int count;

    if (wmt_wlan_version >= 2)
    {
        search_tid = WMT_TID_GET_TX(mactid_result->tid);
        if (search_tid == WMT_TID_INVALID)
        {
            search_tid = WMT_TID_GET_RX(mactid_result->tid);
            is_rx = 1;
        }
    }

    if (0 > (idx = _wmt_db_find_mac_tid_idx(-1, search_tid, mactid_result->mac, is_rx)))
        return idx;

    entry = &wmt_db[idx];

    _wmt_db_add_entry_stat(entry, mactid_result);

    for (prev = entry, count = 0; prev->idx_prev != WMT_IDX_INVALID && count < WMT_MAX_STREAMS; count++)
    {
        if (prev->idx_prev >= WMT_MAX_STREAMS)
            break;  /* Bounds check to prevent array overflow */
        prev = &wmt_db[prev->idx_prev];
        _wmt_db_add_entry_stat(prev, mactid_result);
    }

    for (next = entry, count = 0; next->idx_next != WMT_IDX_INVALID && count < WMT_MAX_STREAMS; count++)
    {
        if (next->idx_next >= WMT_MAX_STREAMS)
            break;  /* Bounds check to prevent array overflow */    
        next = &wmt_db[next->idx_next];
        _wmt_db_add_entry_stat(next, mactid_result);
    }

    return idx;
}

static void _wmt_query_wlan_version(void *tx_dev, uint8_t is_dhd)
{
    bcmFun_t *wl_wmt_mactid_op;
    wmt_param_mon_ops_t mactid_op;
    int rc;
    int checked;

    SCORE_WMT_DB_LOCK();
    checked = wmt_version_checked;
    SCORE_WMT_DB_UNLOCK();
    if (checked)
        return;

    wl_wmt_mactid_op = bcmFun_get(is_dhd ? BCM_FUN_ID_WMT_SCORE_DHD_MONITOR_OPS : BCM_FUN_ID_WMT_SCORE_NIC_MONITOR_OPS);
    if (!wl_wmt_mactid_op)
    {
        /* Fallback check for the other callback if not registered */
        wl_wmt_mactid_op = bcmFun_get(is_dhd ? BCM_FUN_ID_WMT_SCORE_NIC_MONITOR_OPS : BCM_FUN_ID_WMT_SCORE_DHD_MONITOR_OPS);
        if (!wl_wmt_mactid_op)
            return;
    }

    memset(&mactid_op, 0, sizeof(mactid_op));
    mactid_op.op = WMT_MON_GET_VER;
    mactid_op.tx_dev = tx_dev;
    /* version seeded 0: a legacy driver that ignores the op leaves it 0 => v1 */
    mactid_op.mactid_stats.version = 0;

    rc = wl_wmt_mactid_op(&mactid_op);   /* driver call outside db lock */

    SCORE_WMT_DB_LOCK();
    if (!wmt_version_checked)
    {
        wmt_wlan_version = (rc != 0 || !mactid_op.mactid_stats.version) ? 1 : mactid_op.mactid_stats.version;
        wmt_version_checked = 1;
        __logNotice("%s: WMT_MON_GET_VER rc=%d, set wmt_wlan_version=%d",
                    __FUNCTION__, rc, wmt_wlan_version);
    }
    SCORE_WMT_DB_UNLOCK();
}

static int wmt_cfg_add(uint16_t streamkey, int dcp, blog_score_flow_info_t *score_flow_info)
{
    int idx, rc = SCORE_ERR_OK;
    uint8_t priority;
    uint8_t *mac;
    void *tx_dev;
    uint8_t is_dhd;

    priority = score_flow_info->queue_id;
    mac = score_flow_info->wlan_peer_mac.u8;

    __logNotice("stream=%x dcp=%d mac/%stid=[%pM/%d]", streamkey, dcp, 
                score_flow_info->rx_from_wlan_peer ? "rx" : "tx", mac, priority);

    tx_dev = score_flow_info->rx_from_wlan_peer ? score_flow_info->rx_dev_p : score_flow_info->tx_dev;
    is_dhd = is_netdev_wlan_dhd((struct net_device *)tx_dev);

    _wmt_query_wlan_version(tx_dev, is_dhd);

    /* legacy (v1) wlan driver has no rx-tid support, do not monitor rx flows */
    if (score_flow_info->rx_from_wlan_peer && wmt_wlan_version < 2)
        return SCORE_ERR_OK;

    SCORE_WMT_DB_LOCK();

    if ((idx = _wmt_db_find_stream_idx(streamkey)) < 0)
        if ((idx = _wmt_db_alloc_stream_idx(streamkey)) < 0)
        {
            SCORE_WMT_DB_UNLOCK();
            return idx;
        }

    rc = _wmt_db_entry_add(idx, streamkey, priority, mac, score_flow_info);

    SCORE_WMT_DB_UNLOCK();

    return rc;
}

static int wmt_cfg_del(uint16_t streamkey, int dcp, blog_score_flow_info_t *score_flow_info)
{
    int idx, rc = SCORE_ERR_OK;
    uint8_t priority;
    uint8_t *mac;

    priority = score_flow_info->queue_id;
    mac = score_flow_info->wlan_peer_mac.u8;

    __logNotice("stream=%x dcp=%d mac/%stid=[%pM/%d]", streamkey, dcp,
                score_flow_info->rx_from_wlan_peer ? "rx" : "tx", mac, priority);

    /* rx flows are never added with a v1 wlan driver */
    if (score_flow_info->rx_from_wlan_peer && wmt_wlan_version < 2)
        return SCORE_ERR_OK;

    SCORE_WMT_DB_LOCK();

    if ((idx = _wmt_db_find_stream_idx(streamkey)) < 0)
    {
        SCORE_WMT_DB_UNLOCK();
        return idx;
    }

    rc = _wmt_db_entry_del(idx, streamkey, priority, mac);

    SCORE_WMT_DB_UNLOCK();

    return rc;
}

int score_hw_wmt_cfg(uint16_t streamkey, uint16_t dcp_add_bmap, uint16_t dcp_del_bmap, blog_score_flow_info_t *score_flow_info)
{
    int i, rc = SCORE_ERR_OK;

    /* In case of flow deletion during boot process, score_flow_info might be NULL */
    if (!score_flow_info)
        return 0;

    // dest is not wlan, no need to check further for wmt
    if (!score_flow_info->has_wlan_peer)
    {
        return 0;
    }
        
    if (dcp_del_bmap)
    {
        /* first delete all to free resources */
        for (i = 0; i < SCORE_MAX_DCP_NUM; i++)
        {
            if (IS_BIT_ON(dcp_del_bmap, i))
            {
                if (dcp_db[i].info.dcp_type == DCP_TYPE_WMT)
                    rc = wmt_cfg_del(streamkey, i, score_flow_info);
            }
        }
    }

    if (dcp_add_bmap)
    {
        for (i = 0; i < SCORE_MAX_DCP_NUM; i++)
        {
            if (IS_BIT_ON(dcp_add_bmap, i))
            {
                if (dcp_db[i].info.dcp_type == DCP_TYPE_WMT)
                    rc = wmt_cfg_add(streamkey, i, score_flow_info);
            }
        }
    }

    return rc;
}

int wmt_get_map(score_wmt_map_t *wmt_map)
{
    int idx;
    
    SCORE_WMT_DB_LOCK();
    
    if ((idx = _wmt_db_find_stream_idx(wmt_map->stream_key.val)) < 0)
    {
        SCORE_WMT_DB_UNLOCK();
        return idx;
    }

    memcpy(wmt_map->dst_mac, wmt_db[idx].dst_mac, 6);
    wmt_map->tid = wmt_db[idx].tid;

    SCORE_WMT_DB_UNLOCK();

    return SCORE_ERR_OK;
}

static int _wmt_get_radio_idx(void *tx_dev)
{
    struct net_device *dev = (struct net_device *)tx_dev;
    char radio_name[IFNAMSIZ];
    char *dot;
    int i, ret = 0;

    if (!dev)
        return 0;

    /* Extract base radio name (e.g. wl0.1 -> wl0, dhd0.2 -> dhd0) */
    strscpy(radio_name, dev->name, sizeof(radio_name));
    dot = strchr(radio_name, '.');
    if (dot)
        *dot = '\0';

    /* registry may be reached with or without the db lock held; this lock is innermost */
    spin_lock_bh(&wmt_radio_lock);

    /* Check if already registered by pointer or base radio name */
    for (i = 0; i < WMT_MAX_RADIOS; i++)
    {
        if (wmt_radio_devs[i] == tx_dev)
            goto out;
        if (wmt_radio_names[i][0] != '\0' && strncmp(wmt_radio_names[i], radio_name, IFNAMSIZ) == 0)
        {
            if (!dot && wmt_radio_devs[i] != tx_dev)
                wmt_radio_devs[i] = tx_dev;
            goto out;
        }
    }

    /* Register new radio in the first available slot */
    for (i = 0; i < WMT_MAX_RADIOS; i++)
    {
        if (wmt_radio_names[i][0] == '\0')
        {
            strscpy(wmt_radio_names[i], radio_name, IFNAMSIZ);
            wmt_radio_devs[i] = tx_dev;
            __logNotice("_wmt_get_radio_idx: registered radio %d: %s (dev=%s)",
                        i, wmt_radio_names[i], dev->name);
            goto out;
        }
    }

    __logError("Exceeded WMT_MAX_RADIOS (%d) for radio %s (dev=%s), defaulting to 0",
               WMT_MAX_RADIOS, radio_name, dev->name);
    i = 0;

out:
    ret = i;
    spin_unlock_bh(&wmt_radio_lock);
    return ret;
}

static int _wmt_bin_cfg_set(uint8_t is_dhd, void *tx_dev)
{
    bcmFun_t *wl_wmt_bin_cfg = bcmFun_get(is_dhd ? BCM_FUN_ID_WMT_SCORE_DHD_BIN_CFG : BCM_FUN_ID_WMT_SCORE_NIC_BIN_CFG);
    wmt_param_bin_cfg_t bin_cfgs;
    struct net_device *dev = (struct net_device *)tx_dev;
    int rc;

    if (!wl_wmt_bin_cfg)
    {
        __logError("BCM_FUN_ID_WMT_SCORE_%s_BIN_CFG is not registered", is_dhd ? "DHD" : "NIC");
        return SCORE_ERR_WMT_NO_CB_FUNC;
    }

    bin_cfgs = cur_bin_cfgs;
    bin_cfgs.tx_dev = tx_dev;
    
    __logDebug("_wmt_bin_cfg_set: passing bin cfg to dev=%s (radio=%d, %s)",
               dev ? dev->name : "null", _wmt_get_radio_idx(tx_dev), is_dhd ? "DHD" : "NIC");

    if((rc = wl_wmt_bin_cfg(&bin_cfgs)))
    {
        __logError("_wmt_bin_cfg_set() set rc=%d", rc);
        return SCORE_ERR_INTERNAL;
    }

    return SCORE_ERR_OK;
}

int wmt_bin_cfg(wmt_param_bin_cfg_t *bin_cfg)
{
    if (bin_cfg->op == WMT_BIN_CFG_SET)
        memcpy(cur_bin_cfgs.cfg, bin_cfg->cfg, sizeof(cur_bin_cfgs.cfg));
    else
        memcpy(bin_cfg->cfg, cur_bin_cfgs.cfg, sizeof(cur_bin_cfgs.cfg));

    return 0;
}

int wmt_get_mactid_result(wmt_param_mon_ops_t *mactid_result)
{
    bcmFun_t *wl_wmt_mactid_result;
    int idx, rc;
    uint8_t is_dhd;
    uint8_t search_tid = mactid_result->tid;
    uint8_t is_rx = 0;

    if (wmt_wlan_version >= 2)
    {
        search_tid = WMT_TID_GET_TX(mactid_result->tid);
        if (search_tid == WMT_TID_INVALID)
        {
            search_tid = WMT_TID_GET_RX(mactid_result->tid);
            is_rx = 1;
        }
    }

    SCORE_WMT_DB_LOCK();

    if (0 > (idx = _wmt_db_find_mac_tid_idx(-1, search_tid, mactid_result->mac, is_rx)))
    {
        SCORE_WMT_DB_UNLOCK();
        return idx;
    }

    is_dhd = IS_STREAM_DHD(&wmt_db[idx]);
    wl_wmt_mactid_result = bcmFun_get(is_dhd ? BCM_FUN_ID_WMT_SCORE_DHD_MONITOR_OPS : BCM_FUN_ID_WMT_SCORE_NIC_MONITOR_OPS);

    if (!wl_wmt_mactid_result)
    {
        __logError("BCM_FUN_ID_WMT_SCORE_%s_MONITOR_OPS is not registered", is_dhd ? "DHD" : "NIC");
        SCORE_WMT_DB_UNLOCK();
        return SCORE_ERR_WMT_NO_CB_FUNC;
    }

    if (is_dhd)
    {
        __logError("for DHD %s() is not supported due to async result fetch", __FUNCTION__);
        SCORE_WMT_DB_UNLOCK();
        return SCORE_ERR_WMT_INVALID_OP;
    }

    mactid_result->op = WMT_MON_GET_STATS;
    mactid_result->tid = _wmt_get_driver_tid(&wmt_db[idx]);
    mactid_result->tx_dev = wmt_db[idx].tx_dev;
    mactid_result->mactid_stats.version = WMT_VERSION;

    SCORE_WMT_DB_UNLOCK();

    if ((rc = wl_wmt_mactid_result(mactid_result)))
    {
        __logError("wl_wmt_mactid_result([%pM-%d]) rc=%d", mactid_result->mac, mactid_result->tid, rc);
        return SCORE_ERR_INTERNAL;
    }

    SCORE_WMT_DB_LOCK();
    // refresh db stat
    _wmt_db_refresh_stats(mactid_result);
    SCORE_WMT_DB_UNLOCK();

    return SCORE_ERR_OK;
}

#include <linux/kthread.h>
#include <linux/list.h>
#include <linux/slab.h>
#include <linux/completion.h>
#include <linux/kref.h>

static struct task_struct *score_wmt_dhd_thread;

#define WMT_DHD_STATS_TIMEOUT_MS    100

struct wmt_dhd_wait {
    struct completion done;
    struct kref refcnt;
};

static void wmt_dhd_wait_release(struct kref *kref)
{
    kfree(container_of(kref, struct wmt_dhd_wait, refcnt));
}

/* Event queue for DHD thread */
typedef struct wmt_dhd_event {
    struct list_head list;
    wmt_mon_op_t op;
    int idx;
    struct wmt_dhd_wait *wait;
    int rc;                     /* return code from DHD op */
} wmt_dhd_event_t;

static LIST_HEAD(wmt_dhd_event_queue);
static spinlock_t wmt_dhd_event_lock;

static int wmt_dhd_enqueue_event(wmt_mon_op_t op, int idx,
                                 struct wmt_dhd_wait *wait)
{
    wmt_dhd_event_t *event;
    unsigned long flags;

    event = kmalloc(sizeof(wmt_dhd_event_t), GFP_ATOMIC);
    if (!event)
    {
        __logError("Failed to allocate event for idx=%d op=%d", idx, op);
        return -ENOMEM;
    }

    event->op = op;
    event->idx = idx;
    event->wait = wait;
    event->rc = 0;

    spin_lock_irqsave(&wmt_dhd_event_lock, flags);
    list_add_tail(&event->list, &wmt_dhd_event_queue);
    spin_unlock_irqrestore(&wmt_dhd_event_lock, flags);

    if (score_wmt_dhd_thread)
        wake_up_process(score_wmt_dhd_thread);

    return 0;
}

static wmt_dhd_event_t* wmt_dhd_dequeue_event(void)
{
    wmt_dhd_event_t *event = NULL;
    unsigned long flags;

    spin_lock_irqsave(&wmt_dhd_event_lock, flags);
    if (!list_empty(&wmt_dhd_event_queue))
    {
        event = list_first_entry(&wmt_dhd_event_queue, wmt_dhd_event_t, list);
        list_del(&event->list);
    }
    spin_unlock_irqrestore(&wmt_dhd_event_lock, flags);

    return event;
}

int wmt_get_streamkey_result(score_wmt_result_t *streamkey_result)
{
    bcmFun_t *wl_wmt_mactid_result;
    wmt_param_mon_ops_t mactid_result;
    int idx, rc;
    uint8_t is_dhd;

    SCORE_WMT_DB_LOCK();

    if ((idx = _wmt_db_find_stream_idx(streamkey_result->stream_key.val)) < 0)
    {
        SCORE_WMT_DB_UNLOCK();
        return idx;
    }

    is_dhd = IS_STREAM_DHD(&wmt_db[idx]);
    wl_wmt_mactid_result = bcmFun_get(is_dhd ? BCM_FUN_ID_WMT_SCORE_DHD_MONITOR_OPS : BCM_FUN_ID_WMT_SCORE_NIC_MONITOR_OPS);

    if (!wl_wmt_mactid_result)
    {
        __logError("BCM_FUN_ID_WMT_SCORE_%s_MONITOR_OPS is not registered", is_dhd ? "DHD" : "NIC");
        SCORE_WMT_DB_UNLOCK();
        return SCORE_ERR_WMT_NO_CB_FUNC;
    }

    if (is_dhd)
    {
        /* For DHD, the wl iovar may sleep, so we cannot call it directly
         * under spinlock. Enqueue a request to the DHD kthread and block
         * until it completes. The caller (ioctl path) must NOT hold
         * SCORE_DRV_LOCK so that we can sleep here.
         */
        struct wmt_dhd_wait *wait = kmalloc(sizeof(*wait), GFP_ATOMIC);

        if (!wait)
        {
            SCORE_WMT_DB_UNLOCK();
            return SCORE_ERR_INTERNAL;
        }

        init_completion(&wait->done);
        kref_init(&wait->refcnt);  /* ref #1: ours */
        kref_get(&wait->refcnt);   /* ref #2: the queued event's */

        rc = wmt_dhd_enqueue_event(WMT_MON_GET_STATS, idx, wait);

        SCORE_WMT_DB_UNLOCK();

        if (rc)
        {
            /* unlock twice (ours & queued event's) */
            kref_put(&wait->refcnt, wmt_dhd_wait_release);
            kref_put(&wait->refcnt, wmt_dhd_wait_release);
            return SCORE_ERR_INTERNAL;
        }

        if (!wait_for_completion_timeout(&wait->done,
                                         msecs_to_jiffies(WMT_DHD_STATS_TIMEOUT_MS)))
        {
            __logError("DHD stats request timed out for stream %d",
                       streamkey_result->stream_key.val);
            kref_put(&wait->refcnt, wmt_dhd_wait_release);
            return SCORE_ERR_INTERNAL;
        }

        kref_put(&wait->refcnt, wmt_dhd_wait_release);

        /* Re-acquire lock and re-lookup; entry may have moved */
        SCORE_WMT_DB_LOCK();
        idx = _wmt_db_find_stream_idx(streamkey_result->stream_key.val);
        if (idx < 0)
        {
            SCORE_WMT_DB_UNLOCK();
            return idx;
        }
    }
    else
    {
        memset(&mactid_result, 0, sizeof(mactid_result));
        mactid_result.op = WMT_MON_GET_STATS;
        mactid_result.tid = _wmt_get_driver_tid(&wmt_db[idx]);
        memcpy(mactid_result.mac, wmt_db[idx].dst_mac, 6);
        mactid_result.tx_dev = wmt_db[idx].tx_dev;
        mactid_result.mactid_stats.version = WMT_VERSION;

        SCORE_WMT_DB_UNLOCK();

        if ((rc = wl_wmt_mactid_result(&mactid_result)))
        {
            __logError("wl_wmt_mactid_result([%pM-%d]) rc=%d", mactid_result.mac, mactid_result.tid, rc);
            return SCORE_ERR_INTERNAL;
        }

        SCORE_WMT_DB_LOCK();
        // refresh db stat
        if (_wmt_db_refresh_stats(&mactid_result) < 0)
        {
            SCORE_WMT_DB_UNLOCK();
            return SCORE_ERR_INTERNAL;
        }
    }

    // copy accumulated stats
    streamkey_result->tid = wmt_db[idx].tid;
    memcpy(streamkey_result->mac, wmt_db[idx].dst_mac, 6);
    streamkey_result->data_valid = IS_STREAM_ACC_STATS_VALID(&wmt_db[idx]) ? 1 : 0;
    if (streamkey_result->data_valid)
    {
        streamkey_result->data = wmt_db[idx].acc_stats;
        if (streamkey_result->reset_on_read)
        {
            wmt_db[idx].flags &= ~WMT_FLAG_ACC_STATS_VALID;
            memset(&wmt_db[idx].acc_stats, 0, sizeof(wmt_mactid_stats_t));
        }
    }
    else
    {
        memset(&(streamkey_result->data), 0, sizeof(wmt_mactid_stats_t));
    }

    SCORE_WMT_DB_UNLOCK();

    return SCORE_ERR_OK;
}

static int score_wmt_dhd_func(void *thread_data)
{
    while (!kthread_should_stop())
    {
        wmt_dhd_event_t *event;
        
        /* Process all pending events */
        while ((event = wmt_dhd_dequeue_event()) != NULL)
        {
            int idx = event->idx;
            wmt_mon_op_t op = event->op;
            struct wmt_dhd_wait *wait = event->wait;
            wmt_stream_mac_tid_t *entry;
            bcmFun_t *wl_wmt_mactid_op;
            wmt_param_mon_ops_t mactid_op;
            int rc;
            int radio_idx = 0;
            int is_first_radio_mon = 0;

            kfree(event);  /* Free event early */

            SCORE_WMT_DB_LOCK();
            
            /* Validate index and entry */
            if (idx < 0 || idx >= WMT_MAX_STREAMS)
            {
                __logError("Invalid idx=%d", idx);
                goto unlock_and_next_event;
            }

            entry = &wmt_db[idx];
            if (!IS_STREAM_VALID(entry))
                goto unlock_and_next_event;

            /* Copy data under lock */
            memset(&mactid_op, 0, sizeof(mactid_op));
            mactid_op.op = op;
            mactid_op.tid = _wmt_get_driver_tid(entry);
            memcpy(mactid_op.mac, entry->dst_mac, 6);
            mactid_op.tx_dev = entry->tx_dev;
            if (op == WMT_MON_GET_STATS)
                mactid_op.mactid_stats.version = WMT_VERSION;

            radio_idx = _wmt_get_radio_idx(entry->tx_dev);
            is_first_radio_mon = (op == WMT_MON_ENABLE) && (active_radio_mactid_count[radio_idx] == 0);

            SCORE_WMT_DB_UNLOCK();

            /* Call driver function outside lock */
            if (is_first_radio_mon)
                _wmt_bin_cfg_set(1 /*is_dhd*/, mactid_op.tx_dev);

            wl_wmt_mactid_op = bcmFun_get(BCM_FUN_ID_WMT_SCORE_DHD_MONITOR_OPS);
            if (!wl_wmt_mactid_op)
                goto next_event;

            if ((rc = wl_wmt_mactid_op(&mactid_op)))
            {
                __logError("wl_wmt_mactid_op([%pM-%d]) op=%d rc=%d dhd", 
                           mactid_op.mac, mactid_op.tid, mactid_op.op, rc);
                goto next_event;
            }

            /* Update state under lock */
            SCORE_WMT_DB_LOCK();
            entry = &wmt_db[idx];

            /* Re-validate entry after re-acquiring lock - it may have been deleted */
            if (!IS_STREAM_VALID(entry))
            {
                __logDebug("Entry idx=%d became invalid while processing op=%d", idx, op);
                goto unlock_and_next_event;
            }

            /* Additional validation: check if mac/tid still match */
            if (_wmt_get_driver_tid(entry) != mactid_op.tid || memcmp(entry->dst_mac, mactid_op.mac, 6) != 0 ||
                entry->tx_dev != mactid_op.tx_dev)
            {
                __logDebug("Entry idx=%d changed (tid %d->%d) while processing op=%d",
                           idx, mactid_op.tid, _wmt_get_driver_tid(entry), op);
                goto unlock_and_next_event;
            }

            /* Recompute radio_idx under lock; the earlier value was read in a previous locked section */
            radio_idx = _wmt_get_radio_idx(entry->tx_dev);

            if (op == WMT_MON_ENABLE)
            {
                active_mactid_count++;
                active_radio_mactid_count[radio_idx]++;
                __logDebug("wl_wmt_mactid_op([%pM-%d] radio=%d) monitor start active_cnt=%d radio_cnt=%d", 
                           mactid_op.mac, mactid_op.tid, radio_idx, active_mactid_count, active_radio_mactid_count[radio_idx]);
            }
            else if (op == WMT_MON_DISABLE)
            {
                active_mactid_count--;
                if (active_radio_mactid_count[radio_idx] > 0)
                    active_radio_mactid_count[radio_idx]--;
                memset(entry, 0, sizeof(wmt_stream_mac_tid_t));
                entry->idx_next = WMT_IDX_INVALID;
                entry->idx_prev = WMT_IDX_INVALID;
                __logDebug("wl_wmt_mactid_op([%pM-%d] radio=%d) monitor stop active_cnt=%d radio_cnt=%d", 
                           mactid_op.mac, mactid_op.tid, radio_idx, active_mactid_count, active_radio_mactid_count[radio_idx]);
            }
            else if (op == WMT_MON_GET_STATS)
            {
                _wmt_db_refresh_stats(&mactid_op);
                __logDebug("wl_wmt_mactid_op([%pM-%d] radio=%d) monitor get_stats active_cnt=%d radio_cnt=%d", 
                           mactid_op.mac, mactid_op.tid, radio_idx, active_mactid_count, active_radio_mactid_count[radio_idx]);
            }

unlock_and_next_event:
            SCORE_WMT_DB_UNLOCK();

next_event:
            if (wait)
            {
                complete(&wait->done);
                kref_put(&wait->refcnt, wmt_dhd_wait_release);
            }
        }

        set_current_state(TASK_INTERRUPTIBLE);
        schedule();
    }
    return 0;
}

static int _wmt_mac_tid_mon_op(uint8_t op, wmt_stream_mac_tid_t *entry)
{
    int is_dhd = IS_STREAM_DHD(entry);
    bcmFun_t *wl_wmt_mactid_op = bcmFun_get(is_dhd ? BCM_FUN_ID_WMT_SCORE_DHD_MONITOR_OPS : BCM_FUN_ID_WMT_SCORE_NIC_MONITOR_OPS);
    wmt_param_mon_ops_t mactid_op;
    int rc, idx;
    int radio_idx = _wmt_get_radio_idx(entry->tx_dev);

    if (!wl_wmt_mactid_op)
    {
        __logError("BCM_FUN_ID_WMT_SCORE_%s_MONITOR_OPS is not registered", is_dhd ? "DHD" : "NIC");
        return SCORE_ERR_WMT_NO_CB_FUNC;
    }

    if (is_dhd)
    {
        /* Calculate index from entry pointer */
        idx = entry - wmt_db;

        if (op == WMT_MON_DISABLE)
            entry->flags |= WMT_FLAG_PENDING_DELETE;

        /* Enqueue event */
        wmt_dhd_enqueue_event(op, idx, NULL);
        return SCORE_ERR_OK;
    }
    if ((op == WMT_MON_ENABLE) && (active_radio_mactid_count[radio_idx] == 0))
        _wmt_bin_cfg_set(0 /*is_dhd*/, entry->tx_dev);

    memset(&mactid_op, 0, sizeof(mactid_op));
    mactid_op.op = op;
    mactid_op.tid = _wmt_get_driver_tid(entry);
    memcpy(mactid_op.mac, entry->dst_mac, 6);
    mactid_op.tx_dev = entry->tx_dev;

    if ((rc = wl_wmt_mactid_op(&mactid_op)))
    {
        __logError("wl_wmt_mactid_op([%pM-%d]) op=%d rc=%d", mactid_op.mac, mactid_op.tid, mactid_op.op, rc);
        return SCORE_ERR_INTERNAL;
    }

    if (op == WMT_MON_ENABLE)
    {
        active_mactid_count++;
        active_radio_mactid_count[radio_idx]++;
    }
    else
    {
        active_mactid_count--;
        if (active_radio_mactid_count[radio_idx] > 0)
            active_radio_mactid_count[radio_idx]--;
        memset(entry, 0, sizeof(wmt_stream_mac_tid_t));
        entry->idx_next = WMT_IDX_INVALID;
        entry->idx_prev = WMT_IDX_INVALID;
    }

    __logDebug("wl_wmt_mactid_op([%pM-%d] radio=%d) monitor %s active_cnt=%d radio_cnt=%d",
               mactid_op.mac, mactid_op.tid, radio_idx,
               (mactid_op.op == WMT_MON_ENABLE) ? "start" : "stop",
               active_mactid_count, active_radio_mactid_count[radio_idx]);
    return SCORE_ERR_OK;
}

void wmt_init(void)
{
    active_mactid_count = 0;
    memset(active_radio_mactid_count, 0, sizeof(active_radio_mactid_count));
    memset(wmt_radio_names, 0, sizeof(wmt_radio_names));
    memset(wmt_radio_devs, 0, sizeof(wmt_radio_devs));
    wmt_wlan_version = WMT_VERSION;
    wmt_version_checked = 0;

    spin_lock_init(&score_wmt_db_lock);
    spin_lock_init(&wmt_dhd_event_lock);

    score_wmt_dhd_thread = kthread_run(score_wmt_dhd_func, NULL, "score_wmt_dhd");
    if (IS_ERR(score_wmt_dhd_thread)) {
        __logError("Failed to create score_wmt_dhd thread");
        score_wmt_dhd_thread = NULL;
        return;
    }

}

void wmt_uninit(void)
{
    wmt_dhd_event_t *event, *tmp;
    unsigned long flags;

    if (score_wmt_dhd_thread)
        kthread_stop(score_wmt_dhd_thread);

    /* Clean up event queue */
    spin_lock_irqsave(&wmt_dhd_event_lock, flags);
    list_for_each_entry_safe(event, tmp, &wmt_dhd_event_queue, list)
    {
        list_del(&event->list);
        kfree(event);
    }
    spin_unlock_irqrestore(&wmt_dhd_event_lock, flags);

    if (active_mactid_count > 0)
    {
        int idx;

        SCORE_WMT_DB_LOCK();
        for (idx=0; (idx < WMT_MAX_STREAMS) && active_mactid_count; idx++)
        {
            wmt_stream_mac_tid_t *entry = &wmt_db[idx];
            if (IS_STREAM_VALID(entry))
            {
                _wmt_db_del_mactid_ref(idx);

                if (_wmt_db_find_mac_tid_idx(idx, entry->tid, entry->dst_mac, IS_STREAM_RX(entry)) < 0)    // last occurance of mac-tid, do disable
                {
                    _wmt_mac_tid_mon_op(WMT_MON_DISABLE, entry);
                }
                else
                {
                    memset(entry, 0, sizeof(wmt_stream_mac_tid_t));
                    entry->idx_next = WMT_IDX_INVALID;
                    entry->idx_prev = WMT_IDX_INVALID;
                }
            }
        }
        SCORE_WMT_DB_UNLOCK();
    }

    active_mactid_count = 0;
    memset(active_radio_mactid_count, 0, sizeof(active_radio_mactid_count));
    memset(wmt_radio_names, 0, sizeof(wmt_radio_names));
    memset(wmt_radio_devs, 0, sizeof(wmt_radio_devs));
    wmt_wlan_version = WMT_VERSION;
    wmt_version_checked = 0;
}

/* Generate the string array using WMT_STAT-macro from bcm_score_defs.h */
char *wmt_stat_type_str[] = {
#define WMT_STAT(name, dir, str, ...) str,
    WMT_STAT_GLOBAL_TYPE_LIST
    WMT_STAT_LINK_TYPE_LIST
#undef WMT_STAT
};

int score_wmt_cfg_show(struct seq_file *sf, void *v)
{
    int idx;
    {
        bcm_seq_printf(sf, "\nSCORE WMT active monitors\n");
        bcm_seq_printf(sf, "= i:stream === mac-tid ======= nxt prv flag dir == dev =======\n");

        SCORE_WMT_DB_LOCK();
        for (idx=0; idx<WMT_MAX_STREAMS; idx++)
        {
            wmt_stream_mac_tid_t *cur;
            struct net_device *dev;
            if (!(wmt_db[idx].flags & WMT_FLAG_VALID))
                continue;
            cur = &wmt_db[idx];
            dev = (struct net_device *)cur->tx_dev;
            bcm_seq_printf(sf, " %2d: %04x [%pM-%d]", idx, cur->stream_key.val, cur->dst_mac, cur->tid);
            if (cur->idx_next == WMT_IDX_INVALID)
                bcm_seq_printf(sf, "   ");
            else                
                bcm_seq_printf(sf, " %2d", cur->idx_next);
            if (cur->idx_prev == WMT_IDX_INVALID)
                bcm_seq_printf(sf, "   ");
            else                
                bcm_seq_printf(sf, " %2d", cur->idx_prev);
            bcm_seq_printf(sf, "   %2x   %s  %s\n", cur->flags, IS_STREAM_RX(cur) ? "RX" : "TX",
                           dev ? dev->name : "-");
        }
        bcm_seq_printf(sf, "\n    %d active mac-tid monitoring (", active_mactid_count);
        for (idx = 0; idx < WMT_MAX_RADIOS; idx++)
        {
            if (wmt_radio_names[idx][0] != '\0')
                bcm_seq_printf(sf, "r%d[%s]:%d ", idx, wmt_radio_names[idx], active_radio_mactid_count[idx]);
            else
                bcm_seq_printf(sf, "r%d:%d ", idx, active_radio_mactid_count[idx]);
        }
        bcm_seq_printf(sf, ") [wlan_version=%d]\n", wmt_wlan_version);
        SCORE_WMT_DB_UNLOCK();
    }
    {
        wmt_param_bin_cfg_t bin_cfg;
        int bin;

        bcm_seq_printf(sf, "\n\nSCORE WMT bins configurations\n");
        bcm_seq_printf(sf, "== stat_type ========= bin_limits==========\n");

        bin_cfg.op = WMT_BIN_CFG_GET;
        if (wmt_bin_cfg(&bin_cfg) < 0)
        {
            bcm_seq_printf(sf, "wl bin_cfg callback not registered!!\n");
            return 0;
        }

        for (idx = 0; idx < WMT_STAT_TYPE_MAX; idx++)
        {
            bcm_seq_printf(sf, "%s (%d):[ ", wmt_stat_type_str[idx], idx);
            for (bin = 0; bin < bin_cfg.cfg[idx].bin_count-1; bin++)
                bcm_seq_printf(sf, "%u ", bin_cfg.cfg[idx].bin_threshold[bin]);
            bcm_seq_printf(sf, "]\n");
        }
 
        bcm_seq_printf(sf, "\n");
    }
 
    return 0;
}

