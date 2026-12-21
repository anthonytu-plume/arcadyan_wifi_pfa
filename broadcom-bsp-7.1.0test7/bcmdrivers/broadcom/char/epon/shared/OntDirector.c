/*
 *  Copyright 2011, Broadcom Corporation
 *
 * <:copyright-BRCM:2011:proprietary:epon
 *
 *    Copyright (c) 2011 Broadcom
 *    All Rights Reserved
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 */
//**************************************************************************
/*
File Name  : OntDirector.c
Description: Broadcom EPON  Interface Driver
This file mainly support the EPON stack manager interface for kernel space.
All the functions in this files are set to "EXPORT_SYMBOL". So other module only call the API in
this file to communicate with EPON stack.
*/
//**************************************************************************

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/types.h>
#include <linux/errno.h>
#include <linux/ctype.h>
#include <linux/string.h>
#include <linux/spinlock.h>
#include <linux/skbuff.h>
#include <linux/semaphore.h>
#include <linux/interrupt.h>
#include <linux/irqreturn.h>
#include <linux/irq.h>

#include "OntDirector.h"
#include "EponUser.h"
#include "bcm_OS_Deps.h"
#include <linux/bcm_log.h>
#include "PonConfigDb.h"
#include "Laser.h"
#ifdef EPON_NX25G_SUPPORT
#include "N25Mpcp.h"
#endif

#include <rdpa_api.h>
#include <rdpa_types.h>
#include <autogen/rdpa_ag_epon.h>

static DEFINE_SPINLOCK(ontmgr_spinlock);
static PonShaper LinkShaperIdx[TkOnuMaxBiDirLlids];
static OntShaper shaperprofile[EponUpstreamShaperCount];
static PonShaper globalShaperIndex = PonShaperBad;
extern U16 linkBcap[TkOnuMaxBiDirLlids][EponMaxPri];
static epon_mac_q_cfg_t queue_cfg_rec;
rdpa_epon_mode oam_mode = rdpa_epon_ctc;
extern bdmf_object_handle *rdpa_port_obj;

BOOL OntDirFecModeSet(LinkIndex link, BOOL rx, BOOL tx)
{
    BOOL retVal = TRUE;
    spin_lock_bh(&ontmgr_spinlock);
    if ((rx != FecRxLinkState(link)) || (tx != FecTxLinkState(link)))
    {
        PonMgrStopLinks(1UL << link);
        retVal = FecModeSet(link, rx, tx, 3);
        PonMgrStartLinks(1UL << link);
    }
    spin_unlock_bh(&ontmgr_spinlock);
    return retVal;
}

EXPORT_SYMBOL(OntDirFecModeSet);

////////////////////////////////////////////////////////////////////////////////
// extern
BOOL OntDirFecModeGet(LinkIndex link, BOOL *rx, BOOL *tx)
{
    BOOL retVal = TRUE;

    if ((!rx) || (!tx))
    {
        return FALSE;
    }
    spin_lock_bh(&ontmgr_spinlock);

    *rx = FecRxLinkState(link);
    *tx = FecTxLinkState(link);

    spin_unlock_bh(&ontmgr_spinlock);
    return retVal;
}

EXPORT_SYMBOL(OntDirFecModeGet);

////////////////////////////////////////////////////////////////////////////////
/// \brief Applies a new burst cap to a link on the fly
///
/// \param link     Link index for burst cap
/// \param bcap     New burst cap values in a array of 16 bytes values
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void OntDirBurstCapSet(LinkIndex link, const U16 *bcap)
{
    if (link >= TkOnuMaxBiDirLlids)
        return;

    spin_lock_bh(&ontmgr_spinlock);
    PonMgrStopLinks(1UL << link);
    PonMgrSetBurstCap(link, bcap);
    PonMgrStartLinks(1UL << link);
    spin_unlock_bh(&ontmgr_spinlock);
}

EXPORT_SYMBOL(OntDirBurstCapSet);

////////////////////////////////////////////////////////////////////////////////
/// \brief Get burst cap to a link on the fly
///
/// \param link     Link index for burst cap
/// \param bcap     New burst cap values in a array of 16 bytes values
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void OntDirBurstCapGet(LinkIndex link, U16 *bcap)
{
    spin_lock_bh(&ontmgr_spinlock);
    if (link >= TkOnuMaxBiDirLlids)
        memset(bcap, 0, PonMgrRptModeToPri(PonMgrReportModeGet()) * sizeof(U16));
    else
        memcpy(bcap, linkBcap[link], PonMgrRptModeToPri(PonMgrReportModeGet()) * sizeof(U16));
    spin_unlock_bh(&ontmgr_spinlock);
}

EXPORT_SYMBOL(OntDirBurstCapGet);

void OntDirLaserRxPowerSet(bdmf_boolean on)
{
    spin_lock_bh(&ontmgr_spinlock);

    if (on)
        PonMgrRxEnable();
    else
        PonMgrRxDisable();

    spin_unlock_bh(&ontmgr_spinlock);
}

EXPORT_SYMBOL(OntDirLaserRxPowerSet);

void OntDirLaserTxModeSet(rdpa_epon_laser_tx_mode mode)
{
    spin_lock_bh(&ontmgr_spinlock);
    PonMgrSetLaserStatus(mode);
    spin_unlock_bh(&ontmgr_spinlock);
}

EXPORT_SYMBOL(OntDirLaserTxModeSet);

////////////////////////////////////////////////////////////////////////////////
/// \brief Applies get Layser status configuration
///
/// \param dir          upstream/dnstream
/// \param mode     pon configure mode
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void OntDirLaserTxModeGet(rdpa_epon_laser_tx_mode *mode)
{
    spin_lock_bh(&ontmgr_spinlock);
    *mode = PonMgrGetLaserStatus();
    spin_unlock_bh(&ontmgr_spinlock);
}

EXPORT_SYMBOL(OntDirLaserTxModeGet);

void OntDirLaserRxPowerGet(bdmf_boolean *enable)
{
    spin_lock_bh(&ontmgr_spinlock);
    PonMgrLaserRxPowerGet(enable);
    spin_unlock_bh(&ontmgr_spinlock);
}

EXPORT_SYMBOL(OntDirLaserRxPowerGet);

void OntDirHoldoverSet(rdpa_epon_holdover_t *holdover)
{
    spin_lock_bh(&ontmgr_spinlock);
    HoldoverSetParams(holdover->time, (EponHoldoverFlags)holdover->flags);
    spin_unlock_bh(&ontmgr_spinlock);
}

EXPORT_SYMBOL(OntDirHoldoverSet);

////////////////////////////////////////////////////////////////////////////////
/// \brief get the oam queue index of the link
///
/// \param link     Link index to set
///
/// \return
/// the oam queue index
////////////////////////////////////////////////////////////////////////////////
// extern
U8 OntDirLinkOamQGet(LinkIndex link)
{
    U8 oamQ = PonMgrLinkOamQGet(link);
    return oamQ;
}

void OntDirHoldoverGet(rdpa_epon_holdover_t *holdover)
{
    spin_lock_bh(&ontmgr_spinlock);
    holdover->time = HoldoverGetTime();
    holdover->flags = (rdpa_epon_holdover_flags)HoldoverGetFlags();
    spin_unlock_bh(&ontmgr_spinlock);
}

EXPORT_SYMBOL(OntDirHoldoverGet);

////////////////////////////////////////////////////////////////////////////////
/// \brief Applies protect switch configuration
///
/// \param state         protect state
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL OntDirProtectSwitchSet(PsOnuState state)
{
    spin_lock_bh(&ontmgr_spinlock);
    PsSetState(state);
    spin_unlock_bh(&ontmgr_spinlock);
    return TRUE;
}

EXPORT_SYMBOL(OntDirProtectSwitchSet);

////////////////////////////////////////////////////////////////////////////////
/// \brief Get protect switch configuration
///
/// \param state         protect state
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL OntDirProtectSwitchGet(PsOnuState *state)
{
    spin_lock_bh(&ontmgr_spinlock);
    *state = PsGetState();
    spin_unlock_bh(&ontmgr_spinlock);
    return TRUE;
}

EXPORT_SYMBOL(OntDirProtectSwitchGet);

////////////////////////////////////////////////////////////////////////////////
/// \brief get link stats
///
/// \param link          link value
/// \param id            stats id
/// \param dptr        pointer to the stat value
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern

void OntDirMpcpStateGet(LinkIndex link, rdpa_epon_link_mpcp_state *state)
{
#ifdef EPON_NX25G_SUPPORT
    LaserRate dnRate;
#endif

    spin_lock_bh(&ontmgr_spinlock);

#ifdef EPON_NX25G_SUPPORT
    // Check downstream PON rate to determine which MPCP module to query
    dnRate = PonCfgDbGetDnRate();

    if (dnRate == LaserRate25G || dnRate == LaserRate50G)
    {
        *state = N25MpcpLinkStateGet(link);
    }
    else
#endif
    {
        // Use legacy 1G/10G MPCP for all other rates
        *state = OntmMpcpLinkStateGet(link);
    }

    spin_unlock_bh(&ontmgr_spinlock);
}

EXPORT_SYMBOL(OntDirMpcpStateGet);

////////////////////////////////////////////////////////////////////////////////
/// \brief Set New link numbers need to register.
///
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
int OntDirNewLinkNumSet(U8 newlinks)
{
    if (newlinks > TkOnuNumBiDirLlids)
        return -1;

    spin_lock_bh(&ontmgr_spinlock);
    OntmMpcpAdjustNumLinks(newlinks);
    spin_unlock_bh(&ontmgr_spinlock);

    return 0;
}

EXPORT_SYMBOL(OntDirNewLinkNumSet);

////////////////////////////////////////////////////////////////////////////////
/// \brief Get register link numbers.
///
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
int OntDirRegLinkNumGet(U8 *reglinks, U8 *onlinelinks)
{

    if (!reglinks || !onlinelinks)
        return -1;

    spin_lock_bh(&ontmgr_spinlock);
    *reglinks = OntmMpcpGetNumLinks();
    *onlinelinks = OntmMpcpLinksRegistered();
    spin_unlock_bh(&ontmgr_spinlock);

    return 0;
}

EXPORT_SYMBOL(OntDirRegLinkNumGet);

////////////////////////////////////////////////////////////////////////////////
/// \brief Set upstream global shaper for whole ONU
///
/// \param rate            rate to set
///
/// \return
/// True:success; False:fail
////////////////////////////////////////////////////////////////////////////////
// extern
int OntDirGlobalShaperSet(U32 rate)
{
    U32 l1Map = 0;

    l1Map = PonMgrDataQueueL1MapGet(LinkIndexAll);

    OntDirShaperDel(globalShaperIndex);
    return (OntDirShaperSet(l1Map, rate, OnuShaperDefBurstSize, &globalShaperIndex) ? 0 : -1);
}

EXPORT_SYMBOL(OntDirGlobalShaperSet);

////////////////////////////////////////////////////////////////////////////////
/// \brief Set upstream shaper for a link
///
/// \param rate            rate to set, kbps,
/// \param burst           kBytes
/// \return
/// True:success; False:fail
////////////////////////////////////////////////////////////////////////////////
// extern
int OntDirLinkShaperSet(LinkIndex link, U32 rate, PonMaxBurstSize burst)
{
    U32 l1Map = 0;
    int retVal = 0;
    PonShaper *shp = &LinkShaperIdx[link];
    U32 rateEpon, burstEpon;

    l1Map = PonMgrDataQueueL1MapGet(link);

    OntDirShaperDel(*shp);

    if ((rate != 0) || (burst != 0))
    {
        /* In EPON, rate unit is bps, burst unit is 256bytes */
        rateEpon = rate;
        burstEpon = burst / 8 / 256; /* bps -> 256bytes */
        retVal = OntDirShaperSet(l1Map, rateEpon, burstEpon, shp) ? 0 : (-1);
    }
    else
    {
        *shp = PonShaperBad;
    }

    return retVal;
}

EXPORT_SYMBOL(OntDirLinkShaperSet);

////////////////////////////////////////////////////////////////////////////////
/// \brief Set Link Queue configuration
///
/// \param id            stats id
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL OntDirShaperSet(U32 shaperL1Map, PonShaperRate rate, PonMaxBurstSize size, PonShaper *shp)
{
    U8 i;
    BOOL retVal = FALSE;
    if (!shp)
    {
        return FALSE;
    }

    spin_lock_bh(&ontmgr_spinlock);
    for (i = 0; i < EponUpstreamShaperCount; ++i)
    {
        if ((shaperprofile[i].queueMap == shaperL1Map) &&
            (shaperprofile[i].rate == rate) &&
            (shaperprofile[i].burstSize == size))
        {
            *shp = i;
            spin_unlock_bh(&ontmgr_spinlock);
            return TRUE;
        }
    }

    *shp = PonMgrAddShaper(shaperL1Map, rate, size);
    if (*shp < EponUpstreamShaperCount)
    {
        shaperprofile[*shp].queueMap = shaperL1Map;
        shaperprofile[*shp].rate = rate;
        shaperprofile[*shp].burstSize = size;
        retVal = TRUE;
    }

    spin_unlock_bh(&ontmgr_spinlock);
    return retVal;
}

EXPORT_SYMBOL(OntDirShaperSet);

BOOL OntDirShaperDel(PonShaper shp)
{
    BOOL retVal = TRUE;

    spin_lock_bh(&ontmgr_spinlock);
    PonMgrDelChannelShaper(shp);
    if (shp < EponUpstreamShaperCount)
    {
        memset(&shaperprofile[shp], 0, sizeof(OntShaper));
    }
    spin_unlock_bh(&ontmgr_spinlock);

    return retVal;
}

EXPORT_SYMBOL(OntDirShaperDel);

BOOL OntDirShaperGet(PonShaper shp, U32 *shaperL1Map,
                     PonShaperRate *rate, PonMaxBurstSize *size)
{
    BOOL retVal = TRUE;

    spin_lock_bh(&ontmgr_spinlock);
    if (shp < EponUpstreamShaperCount)
    {
        *shaperL1Map = shaperprofile[shp].queueMap;
        *rate = shaperprofile[shp].rate;
        *size = shaperprofile[shp].burstSize;
    }
    spin_unlock_bh(&ontmgr_spinlock);

    return retVal;
}

EXPORT_SYMBOL(OntDirShaperGet);

int OntFlushLinkSet(LinkIndex link, BOOL enable)
{

    spin_lock_bh(&ontmgr_spinlock);
    if (enable)
        PonMgrFlushL1L2(link);
    spin_unlock_bh(&ontmgr_spinlock);

    return 0;
}

EXPORT_SYMBOL(OntFlushLinkSet);

BOOL ont_dir_queue_set(epon_mac_q_cfg_t *cfg)
{
    LinkMap oldStartedLinks = 0;
    BOOL retVal = TRUE;

    spin_lock_bh(&ontmgr_spinlock);

    oldStartedLinks = PonMgrStartedLinksGet();
    if (oldStartedLinks)
        PonMgrStopLinks(AllLinks);

    memcpy(&queue_cfg_rec, cfg, sizeof(epon_mac_q_cfg_t));

    PonMgrSetReporting(cfg->rpt_mode);

    pon_mgr_q_cfg_start();

    PonMgrLinkQueueConfig(cfg);

    PonMgrL2Cfg(cfg->link_num);

    oldStartedLinks &= ~(AllLinks << cfg->link_num);
    if (oldStartedLinks)
        PonMgrStartLinks(AllLinks & oldStartedLinks);

    spin_unlock_bh(&ontmgr_spinlock);

    return retVal;
}

EXPORT_SYMBOL(ont_dir_queue_set);

BOOL ont_dir_queue_get(epon_mac_q_cfg_t *cfg)
{
    spin_lock_bh(&ontmgr_spinlock);
    memcpy(cfg, &queue_cfg_rec, sizeof(epon_mac_q_cfg_t));
    spin_unlock_bh(&ontmgr_spinlock);
    return TRUE;
}

EXPORT_SYMBOL(ont_dir_queue_get);

////////////////////////////////////////////////////////////////////////////////
/// \brief Get LLID according to the link index.
///
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL OntDirLLIDGet(LinkIndex link, PhyLlid *llid)
{
    BOOL retVal = TRUE;

    if (!llid)
    {
        return FALSE;
    }
    spin_lock_bh(&ontmgr_spinlock);
    *llid = PonMgrGetPhyLlid(link);
    spin_unlock_bh(&ontmgr_spinlock);

    return retVal;
}

EXPORT_SYMBOL(OntDirLLIDGet);

////////////////////////////////////////////////////////////////////////////////
/// \brief Get link index according to LLID value
///
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL OntDirLinkIndexGet(PhyLlid llid, LinkIndex *linkIndex)
{
    BOOL retVal = TRUE;
    LinkIndex i;
    PhyLlid llid_loop;

    if (!linkIndex)
    {
        return FALSE;
    }

    *linkIndex = InvalidMcastIdx;
    for (i = 0; i < TkOnuNumTotalLlids; i++)
    {
        OntDirLLIDGet(i, &llid_loop);
        if (llid_loop == llid)
        {
            *linkIndex = i;
            break;
        }
    }
    if (InvalidMcastIdx == *linkIndex)
        retVal = FALSE;

    return retVal;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Set L1 queue byte limit.
///
///
/// \return
/// True:success; False:fail
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL OntDirL1ByteLimitSet(U8 queue, U8 limit)
{
    BOOL retVal;

    spin_lock_bh(&ontmgr_spinlock);
    retVal = PonMgrL1ByteLimitSet(queue, limit);
    spin_unlock_bh(&ontmgr_spinlock);

    return retVal;
}

EXPORT_SYMBOL(OntDirL1ByteLimitSet);

////////////////////////////////////////////////////////////////////////////////
/// \brief Get L1 queue byte limit.
///
///
/// \return
/// True:success; False:fail
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL OntDirL1ByteLimitGet(U8 queue, U8 *limit)
{
    BOOL retVal;
    spin_lock_bh(&ontmgr_spinlock);
    retVal = PonMgrL1ByteLimitGet(queue, limit);
    spin_unlock_bh(&ontmgr_spinlock);
    return retVal;
}

EXPORT_SYMBOL(OntDirL1ByteLimitGet);

////////////////////////////////////////////////////////////////////////////////
/// \brief Reset EPON MAC .
///
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void OntDirEponReset(void)
{
    EponMapInit();
    EponTopInit();
    DelayMs(10);
    EponMacInit();
}
EXPORT_SYMBOL(OntDirEponReset);

////////////////////////////////////////////////////////////////////////////////
/// \brief Get link loopback state.
///
///
/// \return
/// T/F
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL OntDirEponLinkLoopbackGet(LinkIndex link, U8 *loopback)
{
    rdpa_port_loopback_t loopback_cfg;
    BOOL ret = TRUE;
    U16 flow_id = link;

    memset(&loopback_cfg, 0, sizeof(loopback_cfg));

    if (rdpa_port_loopback_get(*rdpa_port_obj, &loopback_cfg) != 0)
    {
        ret = FALSE;
    }
    else if (loopback_cfg.type != rdpa_loopback_type_fw)
    {
        *loopback = 0;
    }
    else if (loopback_cfg.wan_flow != flow_id)
    {
        *loopback = 0;
    }
    else
    {
        *loopback = 1;
    }

    return ret;
}

EXPORT_SYMBOL(OntDirEponLinkLoopbackGet);

////////////////////////////////////////////////////////////////////////////////
/// \brief Set link loopback state.
///
///
/// \return
/// T/F
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL OntDirEponLinkLoopbackSet(LinkIndex link, U8 loopback)
{
    rdpa_port_loopback_t loopback_cfg;
    BOOL ret = TRUE;

    memset(&loopback_cfg, 0, sizeof(loopback_cfg));

    if (loopback != 0)
        loopback_cfg.type = rdpa_loopback_type_fw;

    loopback_cfg.op = rdpa_loopback_op_remote;
    loopback_cfg.wan_flow = link;
    loopback_cfg.queue = 0;
    loopback_cfg.ic_idx = 0;

    ret = (rdpa_port_loopback_set(*rdpa_port_obj, &loopback_cfg) == 0);

    return ret;
}

EXPORT_SYMBOL(OntDirEponLinkLoopbackSet);

void OntDirInit(void)
{
    int rc = 0;
    epon_mac_q_cfg_t cfg;
    bdmf_object_handle epon_obj = NULL;
    int i = 0;

    memset(&cfg, 0, sizeof(cfg));
    memset(&queue_cfg_rec, 0, sizeof(queue_cfg_rec));
    memset(LinkShaperIdx, PonShaperBad, sizeof(LinkShaperIdx));

    if ((rc = rdpa_epon_get(&epon_obj)))
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "rdpa_epon_get failed, rc(%d) \n", rc);
    }
    else
    {
        rdpa_epon_mode epon_mode;
        if ((rc = rdpa_epon_mode_get(epon_obj, &epon_mode)))
            BCM_LOG_ERROR(BCM_LOG_ID_EPON, "rdpa_epon_mode_get failed, rc(%d) \n", rc);
        else
            oam_mode = epon_mode;

        bdmf_put(epon_obj);
    }

    PonMgrEponMacQueueConfigInit(&cfg);
    ont_dir_queue_set(&cfg);

    for (i = 0; i < SLlidTotalQNum; i++)
    {
        OntDirL1ByteLimitSet(i, DefaultL1ByteLimit);
    }

#ifdef CONFIG_EPON_10G_SUPPORT
    // 10G FEC enable by default
    for (i = 0; i < TkOnuFirstRxOnlyLlid; i++)
    {
        PonMgrSetDefaultFec(i, FecApp10G);
    }
#endif
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Get default link state
///
///
/// \return  TRUE/FALSE
///
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL OntDirDefLinkState(U32 link)
{
    BOOL ret = TRUE;
    switch (oam_mode)
    {
    case rdpa_epon_dpoe:
        break;
    case rdpa_epon_ctc:
        /* fall through */
    case rdpa_epon_bcm:
        /* fall through */
    case rdpa_epon_ctc_dyn:
        /* fall through */
    case rdpa_epon_cuc:
        /* fall through */
    case rdpa_epon_cuc_dyn:
        /* fall through */
    default:
        break;
    }

    return ret;
}

EXPORT_SYMBOL(OntDirDefLinkState);

#ifdef EPON_NX25G_SUPPORT
////////////////////////////////////////////////////////////////////////////////
/// \brief Set 25G/50G EPON link configuration
///
/// \param index Link index (0=PLID, 1=MLID, 2-31=ULIDs)
/// \param llid Link ID value
/// \param type Link type (PLID/MLID/ULID)
/// \param state Link state (inactive/registering/in_service/active)
///
/// \return 0 on success, -1 on error
///
////////////////////////////////////////////////////////////////////////////////
int OntDirN25LinkSet(LinkIndex index, uint16_t llid,
                     rdpa_epon_n25g_link_type type,
                     rdpa_epon_n25g_link_state state)
{
    /* TODO: Implement hardware-specific link configuration */

    /* Example implementation:
     * 1. Validate parameters
     * 2. Configure hardware registers for PLID/MLID/ULID
     * 3. Update internal state
     * 4. For ULID: associate with appropriate channels
     */

    BCM_LOG_INFO(BCM_LOG_ID_EPON, "N25LinkSet: index=%d, llid=0x%x, type=%d, state=%d\n",
                 index, llid, type, state);

    /* Placeholder implementation */
    switch (type)
    {
    case rdpa_epon_n25g_link_type_plid:
        /* Set PLID in hardware */
        break;

    case rdpa_epon_n25g_link_type_mlid:
        /* Set MLID in hardware */
        break;

    case rdpa_epon_n25g_link_type_ulid:
        /* Configure ULID in hardware */
        /* Map to available channels */
        break;

    default:
        return -1;
    }

    return 0;
}

EXPORT_SYMBOL(OntDirN25LinkSet);

////////////////////////////////////////////////////////////////////////////////
/// \brief Get 25G/50G EPON link configuration
///
/// \param index Link index
/// \param llid Output: Link ID value
/// \param type Output: Link type
/// \param state Output: Link state
///
/// \return 0 on success, -1 on error
///
////////////////////////////////////////////////////////////////////////////////
int OntDirN25LinkGet(LinkIndex index, uint16_t *llid,
                     rdpa_epon_n25g_link_type *type,
                     rdpa_epon_n25g_link_state *state)
{
    /* TODO: Implement hardware-specific link status retrieval */

    /* Example implementation:
     * 1. Read hardware registers
     * 2. Determine link type from index or configuration
     * 3. Read MPCP state from hardware
     * 4. Return current values
     */

    /* Placeholder implementation */
    if (index == 0)
    {
        *type = rdpa_epon_n25g_link_type_plid;
        *state = rdpa_epon_n25g_link_state_in_service;
        /* Read PLID from hardware */
        *llid = 0x1234; /* Example */
    }
    else if (index == 1)
    {
        *type = rdpa_epon_n25g_link_type_mlid;
        *state = rdpa_epon_n25g_link_state_in_service;
        /* Read MLID from hardware */
        *llid = 0x1235; /* Example */
    }
    else
    {
        *type = rdpa_epon_n25g_link_type_ulid;
        /* Read ULID state from hardware */
        *state = rdpa_epon_n25g_link_state_inactive;
        *llid = 0;
    }

    return 0;
}

EXPORT_SYMBOL(OntDirN25LinkGet);

////////////////////////////////////////////////////////////////////////////////
/// \brief Set 25G/50G EPON channel configuration
///
/// \param channel_cfg Channel configuration (UC0, UC1, DC0, DC1)
///
/// \return 0 on success, -1 on error
///
////////////////////////////////////////////////////////////////////////////////
int OntDirN25ChannelCfgSet(rdpa_epon_n25g_channel_config_t *channel_cfg)
{
    /* TODO: Implement channel enable/disable */

    /* Example implementation:
     * 1. Configure hardware registers for each channel
     * 2. Send CCP_REQUEST messages if needed
     * 3. Update channel state
     */

    BCM_LOG_INFO(BCM_LOG_ID_EPON, "N25ChannelCfg: uc0=%d, uc1=%d, dc0=%d, dc1=%d\n",
                                  channel_cfg->uc0_enabled, channel_cfg->uc1_enabled,
                                  channel_cfg->dc0_enabled, channel_cfg->dc1_enabled);

    /* Configure channels in hardware */
    /* ... */

    return 0;
}

EXPORT_SYMBOL(OntDirN25ChannelCfgSet);

////////////////////////////////////////////////////////////////////////////////
/// \brief Get 25G/50G EPON channel configuration
///
/// \param channel_cfg Output: Channel configuration
///
/// \return 0 on success, -1 on error
///
////////////////////////////////////////////////////////////////////////////////
int OntDirN25ChannelCfgGet(rdpa_epon_n25g_channel_config_t *channel_cfg)
{
    /* TODO: Read channel status from hardware */

    /* Example: Read from hardware registers or internal state */
    channel_cfg->uc0_enabled = TRUE;
    channel_cfg->uc1_enabled = TRUE;
    channel_cfg->dc0_enabled = TRUE;
    channel_cfg->dc1_enabled = FALSE;

    return 0;
}

EXPORT_SYMBOL(OntDirN25ChannelCfgGet);

////////////////////////////////////////////////////////////////////////////////
/// \brief Set 25G/50G EPON sync pattern configuration
///
/// \param sync_pattern Sync pattern configuration (SP1, SP2, SP3)
///
/// \return 0 on success, -1 on error
///
////////////////////////////////////////////////////////////////////////////////
int OntDirN25SyncPatternSet(rdpa_epon_n25g_sync_pattern_t *sync_pattern)
{
    /* TODO: Implement sync pattern configuration */

    /* Example implementation:
     * 1. Validate sync pattern lengths per IEEE 802.3ca
     * 2. Configure hardware registers
     * 3. Update SYNC_PATTERN message generation
     */

    BCM_LOG_INFO(BCM_LOG_ID_EPON, "N25SyncPattern: sp1=%u, sp2=%u, sp3=%u, sync_time=%u\n",
                                  sync_pattern->sp1_length, sync_pattern->sp2_length,
                                  sync_pattern->sp3_length, sync_pattern->sync_time);

    /* Configure sync pattern in hardware */
    /* ... */

    return 0;
}

EXPORT_SYMBOL(OntDirN25SyncPatternSet);

////////////////////////////////////////////////////////////////////////////////
/// \brief Get 25G/50G EPON sync pattern configuration
///
/// \param sync_pattern Output: Sync pattern configuration
///
/// \return 0 on success, -1 on error
///
////////////////////////////////////////////////////////////////////////////////
int OntDirN25SyncPatternGet(rdpa_epon_n25g_sync_pattern_t *sync_pattern)
{
    /* TODO: Read sync pattern from hardware or internal state */

    /* Example: Read current configuration */
    sync_pattern->sp1_length = 128;
    sync_pattern->sp2_length = 256;
    sync_pattern->sp3_length = 512;
    sync_pattern->sync_time = 0;

    return 0;
}

EXPORT_SYMBOL(OntDirN25SyncPatternGet);

#endif /* EPON_NX25G_SUPPORT */

// OnuDirector.c
