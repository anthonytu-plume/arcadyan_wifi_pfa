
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

/*
*******************************************************************************
* File Name  : gdx_archer.h
*
* Description: Archer GDX HW Accelerator Backend
*
*              Selected by gdx_hw.c when GDX Hardware Acceleration is enabled
*              on a chip where Crossbow silicon is present but not running as
*              the Full Offload datapath (e.g. 6764): the accelerator actually
*              forwarding packets is Archer/SysPort, not Crossbow's FWQ/ACQ
*              hardware queues, so it gets its own backend instead of sharing
*              gdx_crossbow.h.
*
*              Only the GDX Rx direction is implemented:
*
*                1. Linux transmits a packet through a GDX Generic Device.
*                   gdx_hwacc_tx() hands it to the accelerator via the
*                   BCM_FUN_ID_HWACC_GDX_BIND contract (answered by
*                   archer_gdx_bind_hook() in
*                   bcmdrivers/broadcom/char/archer/impl1/archer_gdx.c).
*                2. Flow hit  -> Archer forwards it out an ordinary egress
*                   port and frees the packet itself.
*                3. Flow miss -> the packet is handed back to Linux
*                   through gdx_miss_packet_handler().
*
*              GDX Tx (an accelerated flow egressing to a Generic Device) is
*              not supported on Archer, so gdx_fwd_pkt_prep_cb /
*              gdx_hit_pkt_handler_cb / gdx_fwd_pkt_done_cb are deliberately
*              left NULL at bind time.
*
*******************************************************************************
*/

#ifndef __GDX_ARCHER__H__
#define __GDX_ARCHER__H__

/* Archer exposes a single logical GDX ingress (see ARCHER_GDX_INGRESS_PORT in
   archer_gdx.h), with no distinct per-queue HW accounting at this layer. */
#define GDX_NUM_QUEUES_PER_GDX_INST 1
#define GDX_NUM_QUEUE_SUPPORTED (GDX_NUM_QUEUES_PER_GDX_INST)

typedef struct {
    uint32_t initialized;
    uint32_t rx_skb_count_flow_miss;
    uint32_t rx_skb_count_acq_drop;
    uint32_t rx_skb_count_tx;
    uint32_t queue_mask;
    gdx_queue_stats_t queue_stats[GDX_NUM_QUEUES_PER_GDX_INST];
    HOOKP hwacc_send_func;
} gdx_archer_priv_info_t;

gdx_archer_priv_info_t gdx_hwacc_priv = {.initialized = 0};

#define GDX_GET_QUEUE_STAT(gid,qid,stat_name)    gdx_hwacc_priv.queue_stats[qid].stat_name
#define GDX_INCR_QUEUE_STATS(gid,qid,stat_name)  gdx_hwacc_priv.queue_stats[qid].stat_name++
#define GDX_GET_QUEUE_STATS_PTR(gid,qid)         &gdx_hwacc_priv.queue_stats[qid]
#define GDX_GET_QUEUE_MASK(gid)                  gdx_hwacc_priv.queue_mask

static inline void gdx_get_pkt_info_from_nbuff(pNBuff_t pNBuff, gdx_hwacc_rx_info_t *pinfo)
{
    struct sk_buff *skb;
    FkBuff_t *fkb;
    if (IS_SKBUFF_PTR(pNBuff))
    {
        skb = PNBUFF_2_SKBUFF(pNBuff);
        pinfo->data = skb->data;
        pinfo->size = skb->len;  /* Needs to check the length here */
        pinfo->rx_csum_verified = (skb->ip_summed == CHECKSUM_NONE)?0:1;
    }
    else
    {
        fkb = PNBUFF_2_FKBUFF(pNBuff);
        pinfo->data = fkb->data;
        pinfo->size = fkb->len;  /* Needs to check the length here */
        pinfo->rx_csum_verified = fkb->rx_csum_verified;
    }
}

/*
 *------------------------------------------------------------------------------
 * Function   : gdx_miss_packet_handler
 * Description: Published to Archer as gdx_miss_pkt_handler_cb. Called when a
 *              packet injected via gdx_hwacc_tx() did not match an
 *              accelerated flow, to loop it back up to Linux.
 *------------------------------------------------------------------------------
 */
static int gdx_miss_packet_handler(void *void_p)
{
    pNBuff_t pNBuff;
    int group_idx;
    int dev_idx;
    gdx_gendev_info_t *gendev_info_p;
    gdx_dev_group_t *dev_group_p;
    gdx_dev_stats_t *dev_stats_p;
    gdx_hwacc_rx_info_t info = {};
    struct sk_buff *skb = NULL;
    pNBuff = (pNBuff_t)void_p;
    /* Loopback packet, here pNBuff has to be SKB */
    GDX_ASSERT(IS_SKBUFF_PTR(pNBuff));
    gdx_get_pkt_info_from_nbuff(pNBuff, &info);
    skb = PNBUFF_2_SKBUFF(pNBuff);
    GDX_PRINT_DBG("dev<%s> skb<0x%px>", skb->dev->name, skb);
    /*Todo: Support for multiple GDX groups */
    dev_group_p = &gdx_dev_groups[0];
    dev_group_p->cpu_rxq_total_pkts++;
    spin_lock(&dev_group_p->group_lock);
    if (gdx_get_group_idx_and_dev_idx(skb->dev, &group_idx, &dev_idx) != GDX_SUCCESS)
    {
        dev_group_p->cpu_rxq_lpbk_no_dev++;
        GDX_PRINT_ERROR("no matching GDX intf skb<0x%px> dev<%s>", skb, skb->dev->name);
        goto drop_and_exit_miss_hdlr;
    }
    gendev_info_p = (gdx_gendev_info_pp[dev_idx]);
    if (gendev_info_p == NULL)
    {
        GDX_PRINT_INFO("GDX disabled on the target device\n");
        dev_group_p->cpu_rxq_lpbk_no_dev++;
        goto drop_and_exit_miss_hdlr;
    }
    dev_stats_p = &gendev_info_p->dev_stats;

    /* Mark the packet as exception packet */
    info.is_exception = 1;
    dev_group_p->cpu_rxq_valid_pkts++;
    dev_group_p->cpu_rxq_lpbk_pkts++;
    dev_stats_p->cpu_rxq_lpbk_pkts++;
    /* Packet is sent to linux for further processing */
    gdx_exception_packet_handle(skb, &info);
    spin_unlock(&dev_group_p->group_lock);
    return GDX_SUCCESS;
drop_and_exit_miss_hdlr:
    spin_unlock(&dev_group_p->group_lock);
    if (skb)
        dev_kfree_skb_thread(skb);
    return GDX_FAILURE;
}

/*
 *------------------------------------------------------------------------------
 * Function   : _gdx_hwacc_archer_tx
 * Description: Sends a packet transmitted by Linux through a GDX Generic
 *              Device to the accelerator (Archer socket) for classification.
 *------------------------------------------------------------------------------
 */
static inline int _gdx_hwacc_archer_tx(struct sk_buff *skb, bool l3_packet)
{
    int group_idx;
    int dev_idx;
    gdx_dev_group_t *dev_group_p;
    gdx_dev_stats_t *dev_stats_p;
    pNBuff_t pNBuff;
    if (skb == NULL)
    {
        GDX_PRINT_ERROR("NULL SKB pointer\n");
        return GDX_FAILURE;
    }
    if (unlikely(!gdx_is_dev_valid(skb->dev)))
    {
       GDX_PRINT_ERROR("Invalid dev\n");
       return GDX_FAILURE;
    }
    GDX_PRINT_DBG("dev<%s> skb<0x%px>", skb->dev->name, skb);
    if (gdx_get_group_idx_and_dev_idx(skb->dev, &group_idx, &dev_idx) != GDX_SUCCESS)
    {
        dev_group_p = &gdx_dev_groups[group_idx];
        dev_group_p->dev_rx_no_dev++;
        GDX_PRINT_ERROR("no matching GDX intf skb<0x%px> dev<%s>", skb, skb->dev->name);
        return GDX_FAILURE;
    }

    dev_group_p = &gdx_dev_groups[group_idx];
    dev_stats_p = &(gdx_gendev_info_pp[dev_idx]->dev_stats);
    pNBuff = SKBUFF_2_PNBUFF(skb);

    dev_group_p->dev_rx_total_pkts++;

    dev_stats_p->dev_rx_pkts++;
    GDX_PRINT_INFO("CPU_TX: l3_packet<%d>, dev<%s> skb<0x%px>",
                            l3_packet, skb->dev->name, skb);
    gdx_pkt_dump("gdx_archer_tx: ", pNBuff);
    if (gdx_hwacc_priv.hwacc_send_func(pNBuff))
    {
        /* packet dropped, no space in the Archer socket Tx queue
         * update drop stats here for this device
         * drop the packet */
        dev_group_p->dev_rx_error++;
        GDX_PRINT_DBG("CPU_TX: error");
        nbuff_free(pNBuff);
    }

    /* Packet taken by Archer for further processing
     * Update stats here */
    gdx_hwacc_priv.rx_skb_count_tx++;
    return GDX_SUCCESS;
}

/*
 *------------------------------------------------------------------------------
 * Function   : _gdx_hwacc_archer_init
 * Description: Binds to the Archer socket via BCM_FUN_ID_HWACC_GDX_BIND,
 *              answered by archer_gdx_bind_hook(). Only the miss/loopback
 *              handler is published: Archer does not support the GDX Tx
 *              (forward) direction, so gdx_fwd_pkt_prep_cb /
 *              gdx_hit_pkt_handler_cb / gdx_fwd_pkt_done_cb are left NULL.
 *------------------------------------------------------------------------------
 */
static int _gdx_hwacc_archer_init(int group_idx, const char *gdx_dev_name)
{
    gdx_acc_bind_arg_t bind_arg;
    int qidx;
    int ret = GDX_FAILURE;
    bcmFun_t *gdx_hwacc_bind_func = bcmFun_get(BCM_FUN_ID_HWACC_GDX_BIND);
    gdx_dev_group_t *dev_group_p = &gdx_dev_groups[group_idx];

    if (group_idx > GDX_MAX_DEV_GROUPS)
    {
        GDX_PRINT_ERROR("Invalid group_idx:%d\n",group_idx);
        return GDX_FAILURE;
    }

    if (!gdx_hwacc_priv.initialized)
    {
        spin_lock_init(&dev_group_p->group_lock);
        if (gdx_hwacc_bind_func)
        {
            memset(&bind_arg, 0, sizeof(bind_arg));
            bind_arg.gdx_miss_pkt_handler_cb = gdx_miss_packet_handler;
            bind_arg.gdx_acc_send_pkt = NULL;
            bind_arg.initialized      = 0;
            ret = gdx_hwacc_bind_func(&bind_arg);
        }
        if ((ret != GDX_SUCCESS) || (bind_arg.initialized == 0))
        {
            GDX_PRINT_ERROR("Failed to attach to GDX Archer socket ", group_idx);
            return GDX_FAILURE;
        }
        else
        {
            gdx_hwacc_priv.hwacc_send_func = bind_arg.gdx_acc_send_pkt;
            for (qidx = 0; qidx < GDX_NUM_QUEUES_PER_GDX_INST; qidx++)
                gdx_hwacc_priv.queue_mask   |= (1 << qidx);
        }
        gdx_hwacc_priv.initialized = 1;
    }

    GDX_PRINT_INFO("Done connecting GDX with Archer");
    return GDX_SUCCESS;
}

static void _gdx_hwacc_archer_uninit(int group_idx)
{
    gdx_acc_bind_arg_t bind_arg;
    int ret = GDX_FAILURE;
    bcmFun_t *gdx_hwacc_unbind_func = bcmFun_get(BCM_FUN_ID_HWACC_GDX_UNBIND);

    if (gdx_hwacc_unbind_func)
    {
        memset(&bind_arg, 0, sizeof(bind_arg));
        ret = gdx_hwacc_unbind_func(&bind_arg);
        gdx_hwacc_priv.hwacc_send_func = bind_arg.gdx_acc_send_pkt;
        gdx_hwacc_priv.queue_mask      = 0;
    }

    if (ret)
        GDX_PRINT_ERROR("Error detaching from socket(Invalid socket)");

}

/* ****** Mandatory Functions - Continued *******
 * These are the functions that a hardware accelerator MUST
 * define in order to integrate with GDX*/

static inline int gdx_hwacc_flush_queues(int group_idx)
{
   /* Fixme: Need to implement flushing of the Archer socket Tx queue */
   return GDX_SUCCESS;
}

static inline int gdx_hwacc_proc_init(struct proc_dir_entry *parent_dir)
{
   /* Fixme: Need to implement displaying any debug stats here */
   return GDX_SUCCESS;
}

static inline void gdx_hwacc_proc_uninit(struct proc_dir_entry *dir)
{

}

/****************************************************************************/
/** Name: gdx_hwacc_dev_group_init                                         **/
/**                                                                        **/
/** Description: Hwaccelerator specific device group initialization        **/
/**                                                                        **/
/** Input: dev_group_p - device group pointer                              **/
/**        gdx_dev_name - GDX device name                                  **/
/**                                                                        **/
/** Output: GDX_SUCCESS - if flushing and freeing was done                 **/
/**         GDX_FAILURE - if there was some issue in flushing and freeing  **/
/****************************************************************************/
static inline int gdx_hwacc_dev_group_init(gdx_dev_group_t *dev_group_p,
                                           const char *gdx_dev_name)
{
    int rc;
    int group_idx = dev_group_p->group_idx;

    if ((rc = _gdx_hwacc_archer_init(group_idx, gdx_dev_name)) != GDX_SUCCESS)
        return rc;


    GDX_PRINT("\033[1m\033[34m GDX: group_idx %d"
            " configured GDX<-->Archer",
            group_idx);

    return GDX_SUCCESS;

}

/****************************************************************************/
/** Name: gdx_hwacc_dev_group_uninit                                       **/
/**                                                                        **/
/** Description: Hwaccelerator specific device group uninitialization      **/
/**                                                                        **/
/** Input: dev_group_p - device group pointer                              **/
/**                                                                        **/
/** Output: None                                                           **/
/****************************************************************************/
static inline void gdx_hwacc_dev_group_uninit(gdx_dev_group_t *dev_group_p)
{
    _gdx_hwacc_archer_uninit(dev_group_p->group_idx);
}

/****************************************************************************/
/** Name: gdx_hwacc_tx                                                     **/
/**                                                                        **/
/** Description: This is the hook to be called by Linux when sending to    **/
/**              Archer                                                    **/
/**                                                                        **/
/** Input: skb - skb to be transmitted                                     **/
/**              l3_packet - flag that indicates if it is a l3 packet      **/
/**                                                                        **/
/** Output:                                                                **/
/****************************************************************************/
static int gdx_hwacc_tx(struct sk_buff *skb, bool l3_packet)
{
    gdx_pkt_dump("gdx_accelerator_tx: ", SKBUFF_2_PNBUFF(skb));
    return _gdx_hwacc_archer_tx(skb, l3_packet);
}

/****************************************************************************/
/** Name: gdx_hwacc_bind                                                   **/
/**                                                                        **/
/** Description: Bind any hardware accelerator specific callbacks          **/
/**                                                                        **/
/** Input: None                                                            **/
/**                                                                        **/
/** Output: None                                                           **/
/****************************************************************************/
static inline void gdx_hwacc_bind(void)
{

}

/****************************************************************************/
/** Name: gdx_hwacc_unbind                                                 **/
/**                                                                        **/
/** Description: Unbind any hardware accelerator specific callbacks        **/
/**                                                                        **/
/** Input: None                                                            **/
/**                                                                        **/
/** Output: None                                                           **/
/****************************************************************************/
static inline void gdx_hwacc_unbind(void)
{

}

/****************************************************************************/
/** Name: gdx_hwacc_recycle                                                **/
/**                                                                        **/
/** Description: Recycle the nbuff                                         **/
/**                                                                        **/
/** Input: nbuff_p - Data buffer                                           **/
/**        context - unused,for future use                                 **/
/**        flags   - indicates what to recyle                              **/
/**                                                                        **/
/** Output: None                                                           **/
/****************************************************************************/
static inline void gdx_hwacc_recycle(void *nbuff_p, unsigned long context, uint32_t flags)
{
    nbuff_free(nbuff_p);
}

/* ******Mandatory Functions - END*******/

#endif /* __GDX_ARCHER__H__ */
