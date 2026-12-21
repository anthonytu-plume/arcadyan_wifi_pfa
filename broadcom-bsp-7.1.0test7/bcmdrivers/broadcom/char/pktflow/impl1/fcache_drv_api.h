#ifndef __FCACHE_DRV_API_H__
#define __FCACHE_DRV_API_H__
/*
<:copyright-BRCM:2025:proprietary:standard

   Copyright (c) 2025 Broadcom 
   All Rights Reserved

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
*/
/*
 *******************************************************************************
 * File Name  : fcache_drv_api.h
 *
 * Description: This file contains the functions exported by fcachedrv to fcache
 *******************************************************************************
 */

void *fc_kmalloc(size_t size, unsigned int flags);
void fc_kfree(const void *p);
void *fc_vmalloc(size_t size);
void fc_vfree(const void *p);
void fc_blog_lock(void);
void fc_blog_unlock(void);
void fc_bh_disable(void);
void fc_bh_enable(void);
struct sk_buff *fc_skb_clone(struct sk_buff *skb, unsigned int flags);
struct sk_buff *fc_skb_unshare(struct sk_buff *skb, unsigned int flags);
struct sk_buff *fc_xlate_fkb_to_skb(struct fkbuff *fkb_p,
                                                uint8_t *dirty_p);
void fc_skb_trim(struct sk_buff *skb, unsigned int len);
void fc_skb_frag_xmit4(struct sk_buff *origskb, Blog_t *blog_p,
                              void *ipp, void *args);
void fc_skb_frag_xmit6(struct sk_buff *origskb, Blog_t *blog_p,
                              void *ipp, void *args);

void fc_queue_skb(Blog_t *blog_p,
                         struct sk_buff *skb_p,
                         FcacheMcastXmitInfo_t *info,
                         BlogFcArgs_t *args);
void fc_queue_fkb(Blog_t *blog_p,
                         FkBuff_t *fkb_p,
                         FcacheMcastXmitInfo_t *info,
                         BlogFcArgs_t *args);
void fc_mc_queue_free(FcacheMcastXmitInfo_t *list, uint16_t mc_cnt);
void fc_mc_xmit(FcacheMcastXmitInfo_t *list, uint16_t mc_cnt);
void fc_fill_svc_q_info_from_blog(FkBuff_t *fkb_p, Blog_t *blog_p);
int fc_isRootDevLagMaster(void *dev);
int fc_isDevBonded(void *dev);
int fc_getDevPathSlaveInfo(void *dev, void **master_dev);
int fc_isDevInSlavePath(uint16_t devid, uint16_t *bond_devid);
int fc_isDevTeam(void *dev);
int fc_isIcmpV6Supported(uint8_t icmpv6_type, Blog_t *blog_p);
int fc_get_num_slices(void);
void *fc_dev_get_by_index(int ifindex);
void bcm_dev_put(void *dev);
int fc_blog_check_netdevs(Blog_t *blog_p);
int fc_atomic_read(void *v);
uint32_t fcachedrv_iqos_prio(Blog_t *blog_p);
uint32_t fc_get_hw_accel(void);
int fc_get_hw_accel_avail(void);
uint32_t fc_get_use_tx_thread(void);
uint32_t fc_get_tx_thread_idelay(void);
int fc_hwf(void *arg1, void *arg2, void *arg3);
int fcachedrv_notify_evt_enqueue(blog_notify_evt_type_t evt_type,
        void *nwe_p, unsigned long param1, unsigned long param2,
        blog_notify_async_cb_fn_t notify_cb_fn, void *notify_cb_data_p);
int fc_check_update_chksum(void *ptr);
bool fcachedrv_match_sharedinfo_count(Blog_t *blog_p);

#endif /* __FCACHE_DRV_API_H__ */

