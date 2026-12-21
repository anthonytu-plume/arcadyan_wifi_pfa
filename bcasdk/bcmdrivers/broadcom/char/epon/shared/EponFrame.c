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
// File Name  : epon_usr.c
// This file mainly used to manager the resource for epon stack.
/// 1)Create Global timer for ALL EPON stack polling hanlde.
/// 2)Create MPCP queue and kernel thread.
/// 3)Create OAM queue and tasklet.
/// 4)Register PON MAC reset call back.
/// 5)Create netlink interface for event transmit to user space.
/// 6)Implement the MPCP and OAM packets transmit function for each link.
// Description: Broadcom EPON  Interface Driver
//
//**************************************************************************
#include <linux/version.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/kthread.h>
#include <linux/spinlock.h>
#include <linux/interrupt.h>
#include <linux/ctype.h>
#include <linux/types.h>
#include <linux/errno.h>
#include <linux/unistd.h>
#include <linux/string.h>
#include <linux/timer.h>
#include <linux/jiffies.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/mm.h>
#include <linux/syscalls.h>
#include <linux/skbuff.h>
#include <linux/if_ether.h>
#include <asm/uaccess.h>
#include <net/sock.h>
#include <linux/netdevice.h>
#include <linux/etherdevice.h>
#include <linux/time.h>
#include <linux/rtc.h>

#include "Teknovus.h"
#include "bcm_OS_Deps.h"
#include <linux/bcm_log.h>
#include <rdpa_api.h>
#include <bdmf_dev.h>
#include "EponFrame.h"
#include "EponUser.h"
#include "EponTimer.h"
#include "Stream.h"
#include "OntmMpcp.h"
#ifdef EPON_NX25G_SUPPORT
#include "N25Mpcp.h"
#include "PonConfigDb.h"
#include "Laser.h"
#endif
#include "board.h"
#include "bcm_dgasp.h"
#include "OntDirector.h"
#include <linux/bcm_skb_defines.h>

typedef struct
{
    wait_queue_head_t MpcpWaitQueue;
    int rxMpcpDataAvl;
    struct task_struct *MpcpProcessTask;
} BCM_EponMpcpTaskState; // current epon stack resource

static BCM_EponMpcpTaskState rxMpcpThread;
#define MpcpProcessTask (rxMpcpThread.MpcpProcessTask)
#define MpcpRxFlag (rxMpcpThread.rxMpcpDataAvl)
#define MpcpWaitQueue (rxMpcpThread.MpcpWaitQueue)

static struct net_device *oam_dev = NULL;

#define MPCP_CPU_RX_QUEUE_SIZE 64
#define MPCP_PACKET_SIZE 128
#define OAM_CPU_RX_QUEUE_SIZE 64
#define DRV_OAM_RX_REC_NUM 30

static struct tasklet_struct rxOAMTasklet;

static BOOL mpcpSim = TRUE;
static U16 mpcpoamToken[Token_Num] = {MpcpOamTokenSize, MpcpOamTokenSize,
                                      MpcpOamTokenSize, MpcpOamTokenSize};

/* Socket buffer and buffer pointer for msg */
#define DYING_GASP_OAM_LEN 70
static struct sk_buff *dg_eponskbp = NULL;
static rdpa_cpu_tx_info_t dg_info = {};
OuiVendor gOuiType = OuiTeknovus;
extern rdpa_epon_mode oam_mode;
extern U64 BULK statsPon[EponLinkHwStatCount];
extern bdmf_object_handle *rdpa_port_obj;
extern void bcm_dev_put(void *dev);
Port protocolDest;

////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////
// Mpcp traffic frame handler
////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////
/// \notify the Mpcp process task..
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
BOOL EponMpcpNotify(U8 *data, U32 length)
{
    // No MPCP handle task. Directly return;
    if (MpcpProcessTask == NULL)
    {
        return FALSE;
    }

    mpcpSim = FALSE;
    MpcpRxFlag = 1;

    // only for MPCP simulation by shell.
    if (data)
    {
        mpcpSim = TRUE;
        memcpy(rxPktBuffer, data, length);
    }
    wake_up_interruptible(&MpcpWaitQueue);

    return TRUE;
}

////////////////////////////////////////////////////////////////////////////////
static int EponMpcpIsrHandle(int irq, void *priv)
{
    rdpa_cpu_int_disable(RDPA_CPU_PON, RDPA_MPCP_CPU_RX_QUEUE_ID);
    rdpa_cpu_int_clear(RDPA_CPU_PON, RDPA_MPCP_CPU_RX_QUEUE_ID);
    EponMpcpNotify(NULL, 0);
    return BDMF_IRQ_HANDLED;
}

static BOOL EponMpcpReceive(void)
{
    rdpa_cpu_rx_info_t info = {};
    int rc = 0;
    EthernetFrame *ethHeader = NULL;
    U32 copyLen = 0;
#ifdef EPON_NX25G_SUPPORT
    LaserRate dnRate;
#endif
    // Get MPCP Packets from RDPA module.
    while (1)
    {

        rc = rdpa_cpu_packet_get(RDPA_CPU_PON, RDPA_MPCP_CPU_RX_QUEUE_ID, &info);
        if (rc)
            return TRUE;

        if (unlikely(info.size == 0 || info.size > BCM_MAX_PKT_LEN))
        {
            BCM_LOG_ERROR(BCM_LOG_ID_EPON, "Drop malformed MPCP packet with invalid size %u\n", info.size);
            bdmf_sysb_databuf_free((void *)info.data, 0);
            continue;
        }

#ifdef CONFIG_EPON_10G_SUPPORT
        // Not handle mpcp packet, unitl ppm calibration stable and los clear.
        if (PonMgrPpmCalStateGet() != PonMgrPpmCalStable || OnuOsAssertGet(OsAstAlmEponLos, 0) == TRUE)
        {
            bdmf_sysb_databuf_free((void *)info.data, 0);
            continue;
        }
#endif
        // need to check if it is MPCP packet.
        ethHeader = (EthernetFrame *)((U8 *)info.data + info.data_offset);
        if (is_link_local_ether_addr(ethHeader->da.u8))
        {
            statsPon[EponDnL2cpFramesRx]++;
            statsPon[EponDnL2cpOctetsRx] += info.size;
        }

        if (OntmMpcpPacketsCheck((U8 *)info.data + info.data_offset))
        {
            copyLen = (info.size > sizeof(rxPktBuffer)) ? sizeof(rxPktBuffer) : info.size;
            memcpy(rxPktBuffer, (U8 *)info.data + info.data_offset, copyLen);
#ifdef EPON_NX25G_SUPPORT
            dnRate = PonCfgDbGetDnRate();
            if (dnRate == LaserRate25G || dnRate == LaserRate50G)
            {
                N25MpcpProcessFrame(rxPktBuffer, copyLen);
            }
            else
#endif
            {
                HandleMpcp((U8 *)rxPktBuffer);
            }
        }
        bdmf_sysb_databuf_free((void *)info.data, 0);

        if (mpcpoamToken[Mpcp_Rx_Token])
        {
            mpcpoamToken[Mpcp_Rx_Token]--;
        }
        // No Token;
        if (mpcpoamToken[Mpcp_Rx_Token] == 0)
        {
            return FALSE;
        }
    }
}

////////////////////////////////////////////////////////////////////////////////
static int EponMpcpProcressHandle(void *arg)
{
#ifdef EPON_NX25G_SUPPORT
    LaserRate dnRate;
#endif

    while (1)
    {
        wait_event_interruptible(MpcpWaitQueue, MpcpRxFlag);
        if (kthread_should_stop())
        {
            break;
        }

        /*
         * No more packets.  Indicate we are done (rxDataAvl=0) and
         * re-enable interrupts go to top of  loop to wait for more work.
         */
        local_bh_disable();
        if (EponMpcpReceive() == TRUE)
        {
            MpcpRxFlag = 0;
            rdpa_cpu_int_enable(RDPA_CPU_PON, RDPA_MPCP_CPU_RX_QUEUE_ID);
        }
        local_bh_enable();

        // MPCP simulatation
        if (mpcpSim)
        {
#ifdef EPON_NX25G_SUPPORT
            dnRate = PonCfgDbGetDnRate();
            if (dnRate == LaserRate25G || dnRate == LaserRate50G)
            {
                N25MpcpProcessFrame((U8 *)rxPktBuffer, sizeof(rxPktBuffer));
            }
            else
#endif
            {
                HandleMpcp((U8 *)rxPktBuffer);
            }
        }
    }

    return 0;
}

////////////////////////////////////////////////////////////////////////////////
static bdmf_object_handle mpcp_obj = NULL;
static void *mpcp_kmem_context = NULL;

static void EponMpcpQueueOpen(void)
{
    int rc = 0;
    rdpa_cpu_rxq_cfg_t rxq_cfg;
    bdmf_object_handle system_obj = NULL;

    if (rdpa_system_get(&system_obj))
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "Failed to retrieve system object");
        goto unlock_exit;
    }

    if (rdpa_cpu_get(RDPA_CPU_PON, &mpcp_obj))
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "Mpcp_obj create failed");
        goto unlock_exit;
    }

    rc = rdpa_cpu_rxq_cfg_get(mpcp_obj, RDPA_MPCP_CPU_RX_QUEUE_ID, &rxq_cfg);
    if (rc < 0)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "rdpa_cpu_rxq_cfg_get  failed");
        goto unlock_exit;
    }

    rxq_cfg.size = MPCP_CPU_RX_QUEUE_SIZE;
    rxq_cfg.ring_prio = RING_HIGH_PRIO;

    rc = rdpa_cpu_cfg_rxq(mpcp_obj, RDPA_MPCP_CPU_RX_QUEUE_ID, &rxq_cfg,
                             EponMpcpIsrHandle, NULL, "epon_mpcp",
                             FALSE, NULL);
    if (rc)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "Failed to allocate interrupt / configure queue for MPCP");
        goto unlock_exit;
    }

    // map a trap reason from Runner to CPU. You would like to map only MPCP ethertype to this queue
    // since the MPCP Ethernet type is not preconfigured in the RDPA system, let's use a user defined Ethernet
    // type filter
    /* Map reason UDEF_2 to special TC, and TC to RDPA_MPCP_CPU_RX_QUEUE_ID.
       use allocated TC = RDPA_MPCP_CPU_RX_TC_ID */
    rc = rdpa_system_cpu_reason_to_tc_set(system_obj, rdpa_cpu_rx_reason_omci, RDPA_MPCP_CPU_RX_TC_ID);
    rc = rc ? rc : rdpa_cpu_tc_to_rxq_set(mpcp_obj, RDPA_MPCP_CPU_RX_TC_ID, RDPA_MPCP_CPU_RX_QUEUE_ID);
    if (rc < 0)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "Error (%d) configuraing TC to CPU reason and queue", rc);
        goto unlock_exit;
    }

    // create MPCP kernel therad
    MpcpProcessTask = kthread_create(EponMpcpProcressHandle, NULL, "EponMPCP");
    if (IS_ERR(MpcpProcessTask))
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "Mpcp Thread Creation failed");
        rc = PTR_ERR(MpcpProcessTask);
        goto unlock_exit;
    }
    wake_up_process(MpcpProcessTask);
    rdpa_cpu_int_clear(RDPA_CPU_PON, RDPA_MPCP_CPU_RX_QUEUE_ID);
    rdpa_cpu_int_enable(RDPA_CPU_PON, RDPA_MPCP_CPU_RX_QUEUE_ID);

unlock_exit:
    if (system_obj)
        bdmf_put(system_obj);
    return;
}

////////////////////////////////////////////////////////////////////////////////
static void EponMpcpPathInit(void)
{
    init_waitqueue_head(&MpcpWaitQueue);
    MpcpRxFlag = 0;
    MpcpProcessTask = NULL;

    EponMpcpQueueOpen();
    EponResourceCounterIncrease(DYEPON_COUNTER_MPCP_THREAD);
}

////////////////////////////////////////////////////////////////////////////////
static void EponMpcpQueueClose(void)
{
    if (mpcp_obj)
    {
        rdpa_cpu_rxq_cfg_t rxq_cfg = {};
        rxq_cfg.size = 0;
        rdpa_cpu_cfg_rxq(mpcp_obj, RDPA_MPCP_CPU_RX_QUEUE_ID, &rxq_cfg,
                            NULL, NULL, NULL, FALSE, NULL);
        kmem_cache_destroy(mpcp_kmem_context);
        bdmf_put(mpcp_obj);
        mpcp_obj = NULL;
    }
}

////////////////////////////////////////////////////////////////////////////////
static void EponMpcpPathExit(void)
{
    if (MpcpProcessTask != NULL)
    {
        MpcpRxFlag = 1;
        kthread_stop(MpcpProcessTask);
        MpcpProcessTask = NULL;
    }
    EponResourceCounterDecrease(DYEPON_COUNTER_MPCP_THREAD);
    EponMpcpQueueClose();
}

////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////
// OAM and Data traffic frame handler
////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////
static bdmf_object_handle oam_obj = NULL;

////////////////////////////////////////////////////////////////////////////////
/// SetReservedOamFlag:  set reserved flags for our external CPU mode
/// Reserved flags(upper 8 bits):
///  --------------------------------------------------------------------------
///  |      LLID          | ifType |direction|    Reserved (don't modify)     |
///  --------------------------------------------------------------------------
///         (7-4)           (3-2)      (1-0)
/// Parameters:
/// \param source   Link and Physical Interface on ONU
/// \param flags    Pointer to where the OAM flags should be stored
///
/// \return
///  new flags value
////////////////////////////////////////////////////////////////////////////////
static void EponOamSetFlag(Port port, U8 *data)
{
    EthernetFrame *ethHeader = (EthernetFrame *)data;
    OamMsg *msg = (OamMsg *)(ethHeader + 1);
    U8 reserved_flag = 0;
    U16 newFlags = EPON_NTOHS(msg->flags);

    reserved_flag = ((port.pift == PortIfPon) ? 
                     (OnuHostIfEpon << OamFlagSrcIfShift) : 
                     (OnuHostIfUni << OamFlagSrcIfShift)) |
                     (port.inst << OamFlagLinkShift);

    newFlags = ((newFlags & OamFlagMask) | (reserved_flag << OamReservedFlagShift));
    msg->flags = EPON_NTOHS(newFlags);
} // SetReservedOamFlag

////////////////////////////////////////////////////////////////////////////////
static void EponOamGetFlag(Port *port, U8 *data)
{
    EthernetFrame *ethHeader = (EthernetFrame *)data;
    OamMsg *msg = (OamMsg *)(ethHeader + 1);
    U16 flags = EPON_NTOHS(msg->flags);
    U8 reserved_flag = (U8)((flags & OamReservedFlagMask) >> OamReservedFlagShift);

    switch ((reserved_flag & OamFlagSrcIfMask) >> OamFlagSrcIfShift)
    {
    case OnuHostIfEpon:
        port->pift = PortIfPon;
        break;
    case OnuHostIfUni:
        port->pift = PortIfUni;
        break;
    default:
        port->pift = PortIfNone;
        break;
    }

    port->inst = ((reserved_flag & OamFlagLinkMask) >> OamFlagLinkShift);
} // SetReservedOamFlag

////////////////////////////////////////////////////////////////////////////////
/// \clear the reserved field in flag.
/// \The reserved field is filled with link information. So need to clear it.
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void EponOamClearLinkFlag(U8 *data)
{
    EthernetFrame *ethHeader = (EthernetFrame *)data;
    OamMsg *msg = (OamMsg *)(ethHeader + 1);
    U16 newFlags = EPON_NTOHS(msg->flags);

    newFlags &= (~OamReservedFlagMask);
    msg->flags = EPON_NTOHS(newFlags);
} // SetReservedOamFlag

////////////////////////////////////////////////////////////////////////////////
/// \Use the EAP version to store the link, for we support EAP version 3 only in EPON.
/// bit[4:7] = version, bit[0:3] as version.
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////

static void EapolSetLinkNum(U8 *data, U8 vlanNum, U8 link)
{
    data[14 + (U8)(vlanNum * 4)] |= (link << 4);
}

////////////////////////////////////////////////////////////////////////////////
/// \Use the EAP version to store the link, for we support EAP version 3 only in EPON.
/// bit[4:7] = version, bit[0:3] as version.
///
/// \return
/// link number
////////////////////////////////////////////////////////////////////////////////
static U8 EapolGetAndClearLinkNum(U8 *data, U8 vlanNum)
{
    LinkIndex index = (data[14 + (U8)(vlanNum * 4)] >> 4) & 0xF;
    EapolSetLinkNum(data, vlanNum, 0);
    return index;
}
////////////////////////////////////////////////////////////////////////////////
int EponUsrLinkSend(U8 link, U8 *pbuf, U32 size, BOOL skb)
{
    rdpa_cpu_tx_info_t info = {};
    int rc;
    BOOL link_local;
    U8 *daPtr = NULL;
    info.method = rdpa_cpu_tx_port;
    info.port_obj = *rdpa_port_obj;
    info.cpu_port = rdpa_cpu_host;
    info.x.wan.queue_id = RDPA_EPON_CONTROL_QUEUE_ID;
    info.x.wan.flow = link;
    info.data_size = size;

    if (PonMgrLos())
    {
        eponUsrDebug(DebugEponUsr, ("Pon Los should Not send packet to link:%d\n", link));

        if (skb)
            bdmf_sysb_free((bdmf_sysb)pbuf);

        return -1;
    }

    if (skb)
    {
        daPtr = PNBUFF_2_SKBUFF(pbuf)->data;
        link_local = is_link_local_ether_addr(daPtr);
        rc = rdpa_cpu_send_sysb((bdmf_sysb *)pbuf, &info);
    }
    else
    {
        daPtr = pbuf;
        link_local = is_link_local_ether_addr(daPtr);
        rc = rdpa_cpu_send_raw(pbuf, size, &info);
    }

    if (!rc && link_local)
    {
        statsPon[EponUpL2cpFramesTx]++;
        statsPon[EponUpL2cpOctetsTx] += size;
    }

    // printk("EponUsrLinkSend %s on link %d rc: %d\n", skb?"skb":"raw", link, rc);
    return rc;
}

////////////////////////////////////////////////////////////////////////////////
int EponUsrLinkSend2(U8 link, U16 qid, U8 *pbuf, U32 size, BOOL skb)
{
    rdpa_cpu_tx_info_t info = {};
    int rc;
    U8 *daPtr = NULL;
    info.method = rdpa_cpu_tx_port;
    info.port_obj = *rdpa_port_obj;
    info.cpu_port = rdpa_cpu_host;
    info.x.wan.queue_id = qid;
    info.x.wan.flow = link;
    info.data_size = size;

    if (skb)
    {
        rc = rdpa_cpu_send_sysb((bdmf_sysb *)pbuf, &info);
        daPtr = PNBUFF_2_SKBUFF(pbuf)->data;
    }
    else
    {
        rc = rdpa_cpu_send_raw(pbuf, size, &info);
        daPtr = pbuf;
    }

    if (is_link_local_ether_addr(daPtr))
    {
        statsPon[EponUpL2cpFramesTx]++;
        statsPon[EponUpL2cpOctetsTx] += size;
    }

    return rc;
}

////////////////////////////////////////////////////////////////////////////////
static BOOL OamSlowProtocolPacketsCheck(U8 *data)
{
    return (OntmOamPacketsCheck(data) &&
            ((data[14] == OamSlowProtocolSubtype) ||
             (data[14] == Oam8021asProtocolSubtype)));
}

////////////////////////////////////////////////////////////////////////////////
static BOOL EapolPacketsCheck(U8 *data, U8 *vlanNum)
{
    EthernetFrame *ethHeader;
    *vlanNum = 0;
    while (*vlanNum <= EPON_MAX_VLAN_TAGS)
    {
        ethHeader = (EthernetFrame *)(data + (*vlanNum) * 4);
        if ((htons(ethHeader->type) == 0x8100) || (htons(ethHeader->type) == 0x88a8))
        {
            (*vlanNum)++;
        }
        else if (htons(ethHeader->type) == 0x888e)
        {
            return TRUE;
        }
        else
        {
            return FALSE;
        }
    }
    return FALSE;
}

static BOOL OamInfoPacketsCheck(U8 *data)
{
    EthernetFrame *ethHeader = (EthernetFrame *)data;
    OamMsg *msg = (OamMsg *)(ethHeader + 1);
    return (msg->opcode == OamOpcodeInfo);
}

static void EponBcmOamQueueEmptyCheck(LinkIndex link)
{
    U16 oamQueueIndex = OntDirLinkOamQGet(link);

    if (PonMgrReportModeGet() == RptModeFrameAligned)
    {
        if (!EponL1QueueEmptyCheck(oamQueueIndex))
        {
            PonMgrResetLinkUpPath(1UL << link);
        }
    }
}

////////////////////////////////////////////////////////////////////////////////
void EponUsrPacketsSend(Port port, U16 size, U8 *pbuf)
{
    U32 length = size;
    switch (port.pift)
    {
    case PortIfPon:
        EponUsrLinkSend(port.inst, pbuf, length, FALSE);
        break;
    default:
        break;
    }
}

void EponUsrPacketsSend2(Port port, U16 qid, U16 size, U8 *pbuf)
{
    U32 length = size;
    switch (port.pift)
    {
    case PortIfPon:
        EponUsrLinkSend2(port.inst, qid, pbuf, length, FALSE);
        break;
    default:
        break;
    }
}

////////////////////////////////////////////////////////////////////////////////
/// \notify the Oam process task..
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
void EponOamNotify(void)
{
    if (rxOAMTasklet.func != NULL)
        tasklet_schedule(&rxOAMTasklet);
}

typedef struct
{
    struct timespec64 oamDrvRxTime;
    U32 link;
} BCM_EponDrvOamRxRec;

BCM_EponDrvOamRxRec oamRxTime[DRV_OAM_RX_REC_NUM] = {};

static void saveOamRec(U32 link)
{
    static int cunt = 0;

    if (cunt >= DRV_OAM_RX_REC_NUM)
        cunt = 0;

    ktime_get_real_ts64(&oamRxTime[cunt].oamDrvRxTime);
    oamRxTime[cunt].link = link;

    cunt++;
    return;
}

void ShowOamRxRec(void)
{
    int i;
    struct tm tm;

    for (i = 0; i < DRV_OAM_RX_REC_NUM; i++)
    {
        if (oamRxTime[i].oamDrvRxTime.tv_sec == 0)
            continue;
        time64_to_tm(oamRxTime[i].oamDrvRxTime.tv_sec, 0, &tm);
        printk("Recored[%d] = link %d: %02d-%02d %02d:%02d:%02d %ld\n",
               i, oamRxTime[i].link, tm.tm_mon+1, tm.tm_mday,
               tm.tm_hour,tm.tm_min,tm.tm_sec, tm.tm_year+1900);
    }
}

static int EponOamHandle(rdpa_cpu_rx_info_t *info)
{
    struct sk_buff *skb_p;
    int len;
    struct net_device_stats *vstats;
    U8 *dataBuf;

    if (unlikely(info->size == 0 || info->size > BCM_MAX_PKT_LEN))
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "Drop malformed OAM packet with invalid size %u\n", info->size);
        bdmf_sysb_databuf_free((void *)info->data, 0);
        return -1;
    }

    /*allocate SKB*/
    skb_p = skb_header_alloc();
    if (!skb_p)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "SKB Allocation failure");
        bdmf_sysb_databuf_free((void *)info->data, 0);
        return -1;
    }

    /* initialize the skb */
    skb_headerinit((BCM_PKT_HEADROOM + info->data_offset),
#if defined(CC_VARIABLE_LENGTH_PKTBUF)
                   SKB_DATA_ALIGN(info->size + BCM_SKB_TAILROOM),
#else
                   BCM_MAX_PKT_LEN,
#endif
                   skb_p, (uint8_t *)(info->data) + info->data_offset, g_bdmf_sysb_recycle_key, 0, NULL);

    skb_trim(skb_p, info->size);
    skb_p->recycle_flags &= SKB_NO_RECYCLE; /* no skb recycle,just do data recyle */

    dataBuf = (U8 *)bdmf_sysb_data((bdmf_sysb)skb_p);
    len = bdmf_sysb_length((bdmf_sysb)skb_p);
    skb_bcmmark_set_port(skb_p, info->reason_data);

    DumpData(DebugEponUsr, "EponOamTaskletHandle", dataBuf, len);

    if (oam_dev != NULL)
    {
        vstats = &(oam_dev->stats);

        if (OamSlowProtocolPacketsCheck(dataBuf))
        {
            if (OntmOamPacketsCheck(dataBuf))
            {
                Port port;
                port.inst = info->reason_data;
                port.pift = PortIfPon;

                EponOamSetFlag(port, dataBuf);
                saveOamRec(info->reason_data);
                SaveOltOamMacAddr(&((EthernetFrame *)dataBuf)->sa);
            }

            vstats->rx_packets++;
            vstats->rx_bytes += len;

            skb_p->protocol = eth_type_trans(skb_p, oam_dev);
            skb_p->dev = oam_dev;

            netif_receive_skb(skb_p);
        }
        else // not oam packets directly drop.
        {
            vstats->rx_dropped++;

            if (is_link_local_ether_addr(((EthernetFrame *)dataBuf)->da.u8))
            {
                statsPon[EponDnL2cpFramesDiscarded]++;
                statsPon[EponDnL2cpOctetsDiscarded] += len;
            }

            bdmf_sysb_free((bdmf_sysb)skb_p); // release SKB.
        }
    }

    if (mpcpoamToken[Oam_Rx_Token])
    {
        mpcpoamToken[Oam_Rx_Token]--;
    }

    // No Token;
    if (mpcpoamToken[Oam_Rx_Token] == 0)
    {
        return -1;
    }

    return 0;
}

////////////////////////////////////////////////////////////////////////////////
static void EponOamTaskletHandle(unsigned long data)
{
    rdpa_cpu_rx_info_t info = {};
    int rc = 0;
    EthernetFrame *ethHeader = NULL;
    /* clear the interrupt here */
    rdpa_cpu_int_clear(RDPA_CPU_PON, RDPA_OAM_CPU_RX_QUEUE_ID);
    while (1)
    {
        rc = rdpa_cpu_packet_get(RDPA_CPU_PON, RDPA_OAM_CPU_RX_QUEUE_ID, &info);
        if (rc)
            break;

        ethHeader = (EthernetFrame *)((U8 *)info.data + info.data_offset);
        if (is_link_local_ether_addr(ethHeader->da.u8))
        {
            statsPon[EponDnL2cpFramesRx]++;
            statsPon[EponDnL2cpOctetsRx] += info.size;
        }

        rc = EponOamHandle(&info);
        if (rc)
            break;
    }
    // Check Token.
    if (mpcpoamToken[Oam_Rx_Token] > 0)
    {
        rdpa_cpu_int_enable(RDPA_CPU_PON, RDPA_OAM_CPU_RX_QUEUE_ID);
    }
}

////////////////////////////////////////////////////////////////////////////////
static int EponOamIsrHandle(int irq, void *priv)
{
    rdpa_cpu_int_disable(RDPA_CPU_PON, RDPA_OAM_CPU_RX_QUEUE_ID);
    tasklet_schedule(&rxOAMTasklet);
    return BDMF_IRQ_HANDLED;
}

////////////////////////////////////////////////////////////////////////////////
static void EponOamQueueOpen(void)
{
    int rc;
    rdpa_cpu_rxq_cfg_t rxq_cfg;
    bdmf_object_handle system_obj = NULL;

    if (rdpa_system_get(&system_obj))
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "Failed to retrieve system object");
        goto unlock_exit;
    }

    if (rdpa_cpu_get(RDPA_CPU_PON, &oam_obj))
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "oam_obj create failed");
        goto unlock_exit;
    }

    rc = rdpa_cpu_rxq_cfg_get(oam_obj, RDPA_OAM_CPU_RX_QUEUE_ID, &rxq_cfg);
    if (rc < 0)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "rdpa_cpu_rxq_cfg_get failed");
        goto unlock_exit;
    }

    rxq_cfg.size = OAM_CPU_RX_QUEUE_SIZE;
    rxq_cfg.ring_prio = RING_HIGH_PRIO;

    rc = rdpa_cpu_cfg_rxq(oam_obj, RDPA_OAM_CPU_RX_QUEUE_ID, &rxq_cfg,
                             EponOamIsrHandle, NULL, "epon_oam",
                             FALSE, NULL);
    if (rc)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "Failed to allocate interrupt / configure queue for OAM");
        goto unlock_exit;
    }

    // map a trap reason from Runner to CPU. You would like to map only MPCP ethertype to this queue
    // since the MPCP Ethernet type is not preconfigured in the RDPA system, let's use a user defined Ethernet
    // type filter

    /* Map reason UDEF_1 to special TC, and TC to RDPA_OAM_CPU_RX_QUEUE_ID.
       use allocated TC = RDPA_OAM_CPU_RX_TC_ID */
    rc = rdpa_system_cpu_reason_to_tc_set(system_obj, rdpa_cpu_rx_reason_oam, RDPA_OAM_CPU_RX_TC_ID);
    rc = rc ? rc : rdpa_cpu_tc_to_rxq_set(oam_obj, RDPA_OAM_CPU_RX_TC_ID, RDPA_OAM_CPU_RX_QUEUE_ID);
    if (rc < 0)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "Error (%d) configuraing TC to CPU reason and queue", rc);
        goto unlock_exit;
    }

    rdpa_cpu_int_clear(RDPA_CPU_PON, RDPA_OAM_CPU_RX_QUEUE_ID);
    rdpa_cpu_int_enable(RDPA_CPU_PON, RDPA_OAM_CPU_RX_QUEUE_ID);

    BCM_LOG_INFO(BCM_LOG_ID_EPON, "EPON OAM data path open");

unlock_exit:
    if (system_obj)
        bdmf_put(system_obj);
    return;
}

/* --------------------------------------------------------------------------
-------------------------------------------------------------------------- */
static int OamEnetOpen(struct net_device *dev)
{
    netif_carrier_on(dev);
    netif_start_queue(dev);

    return 0;
}

static int OamEnetClose(struct net_device *dev)
{
    netif_stop_queue(dev);
    netif_carrier_off(dev);

    return 0;
}

static int OamEnetXmit(struct sk_buff *skb, struct net_device *dev)
{
    U8 *data;
    bdmf_sysb sysb;
    Port port;
    U8 vlanNum;
    int rc = -1;
    struct net_device_stats *vstats = &(dev->stats);

    sysb = (bdmf_sysb)skb;
    data = (U8 *)bdmf_sysb_data(sysb);

    DumpData(DebugEponUsr, "EponUsrOamSend", data, bdmf_sysb_length(sysb));

    if (OntmOamPacketsCheck(data))
    {
        EponOamGetFlag(&port, data);
        if ((port.pift == PortIfPon) && 
            (OntmMpcpLinkStateGet(port.inst) == rdpa_epon_link_in_service))
        {
            if (OamInfoPacketsCheck(data))
            {
                EponBcmOamQueueEmptyCheck(port.inst);
            }

            EponOamClearLinkFlag(data);
            rc = EponUsrLinkSend(port.inst, (U8 *)skb, bdmf_sysb_length(sysb), TRUE);
        }
        else
        {
            goto free_exit;
        }
    }
    else if (EapolPacketsCheck(data, &vlanNum))
    {
        LinkIndex index = 0;

        index = EapolGetAndClearLinkNum(data, vlanNum);
        rc = EponUsrLinkSend(index, (U8 *)skb, bdmf_sysb_length(sysb), TRUE);
    }
    else
    {
        goto free_exit;
    }

    if (rc == 0)
    { // tranmission done
        vstats->tx_packets++;
        vstats->tx_bytes += bdmf_sysb_length(sysb);
    }
    else
    {
        vstats->tx_errors++;
    }

    return rc;

free_exit:
    bdmf_sysb_free(sysb);
    vstats->tx_dropped++;

    return rc;
}

static const struct net_device_ops oam_netdev_ops = {
    .ndo_open = OamEnetOpen,
    .ndo_stop = OamEnetClose,
    .ndo_start_xmit = (HardStartXmitFuncP)OamEnetXmit,
    .ndo_set_mac_address = eth_mac_addr,
};

static void EponCreateOamVport(void)
{
    struct net_device *dev;
    U8 macAddr[ETH_ALEN];

    /* Verify that no interface exists with this name */
    dev = dev_get_by_name(&init_net, EPON_OAM_IF_NAME);
    if (dev != NULL)
    {
        bcm_dev_put(dev);
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "The given interface %s already exists", EPON_OAM_IF_NAME);
        return;
    }

    /* Allocate the dev */
    if ((dev = alloc_etherdev(0)) == NULL)
    {
        return;
    }

#if defined(CONFIG_BCM_KF_NETDEV_EXT)
    /* Mark device as BCM */
    netdev_bcm_dev_set(dev);
#endif
    /* Assign name to the i/f */
    strcpy(dev->name, EPON_OAM_IF_NAME);
    dev_alloc_name(dev, dev->name);

    dev->netdev_ops = &oam_netdev_ops;

    /* The unregister_netdevice will call the destructor
       through netdev_run_todo */
    dev->priv_destructor = free_netdev; /* TBD set bool needs_free_netdev ??? */

    /* Note: Calling from ioctl, so don't use register_netdev
       which takes rtnl_lock */
    register_netdev(dev);

    kerSysGetMacAddress(macAddr, 0);
    dev_addr_set(dev, macAddr);

    oam_dev = dev;
}

static void EponDeleteOamVport(void)
{
    struct net_device *dev = oam_dev;

    if (oam_dev == NULL)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "No %s device", EPON_OAM_IF_NAME);
        return;
    }

    /* */
    synchronize_net();

    /* Delete the given epon virtual interfaces. No need to call free_netdev
       after this as dev->destructor is set to free_netdev */
    unregister_netdev(dev);
    oam_dev = NULL;
}

////////////////////////////////////////////////////////////////////////////////
static void EponOamPathInit(void)
{
    // init tasklet
    tasklet_init(&rxOAMTasklet, (void *)EponOamTaskletHandle, 0);
    EponResourceCounterIncrease(DYEPON_COUNTER_OAM_TASKLET);
    EponOamQueueOpen();
    EponCreateOamVport();
}

////////////////////////////////////////////////////////////////////////////////
static void EponOamQueueClose(void)
{
    if (oam_obj)
    {
        rdpa_cpu_rxq_cfg_t rxq_cfg = {};
        rxq_cfg.size = 0;
        rdpa_cpu_cfg_rxq(oam_obj, RDPA_OAM_CPU_RX_QUEUE_ID, &rxq_cfg,
                            NULL, NULL, NULL, FALSE, NULL);
        bdmf_put(oam_obj);
        oam_obj = NULL;
    }
}

////////////////////////////////////////////////////////////////////////////////
static void EponOamPathExit(void)
{
    tasklet_kill(&rxOAMTasklet);
    EponResourceCounterDecrease(DYEPON_COUNTER_OAM_TASKLET);
    EponOamQueueClose();
    EponDeleteOamVport();
}

static void EponFrameTokenTimer(EponTimerModuleId moduleId)
{
    BOOL tokenZero = FALSE;
    if (mpcpoamToken[Mpcp_Rx_Token] < (MpcpOamTokenSize - MpcpOamToKenRate))
    {
        tokenZero = (mpcpoamToken[Mpcp_Rx_Token] > 0) ? FALSE : TRUE;
        mpcpoamToken[Mpcp_Rx_Token] += MpcpOamToKenRate;
        if (tokenZero)
        {
            // Wakeup MPCP task again.
            EponMpcpNotify(NULL, 0);
        }
    }

    if (mpcpoamToken[Oam_Rx_Token] < (MpcpOamTokenSize - MpcpOamToKenRate))
    {
        tokenZero = (mpcpoamToken[Oam_Rx_Token] > 0) ? FALSE : TRUE;
        mpcpoamToken[Oam_Rx_Token] += MpcpOamToKenRate;
        if (tokenZero)
        {
            EponOamNotify();
        }
    }
} // OntmMpcpTimeOutTimer

void EponFrameTaskTimerReg(void)
{
    EponUsrModuleTimerRegister(EPON_TIMER_TO1, MpcpOamTokenTimer, EponFrameTokenTimer);
}

static void EponDyingGaspHandler(void *context, int event)
{
    BOOL rc;

    if (event != DGASP_EVT_SENDMSG)
        return;

    /* send alarm OAM to OLT directly */
    if (dg_eponskbp == NULL)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "No DG skb to send");
        return;
    }

    /* Copy src MAC from dev into dying gasp packet */
    memcpy(dg_eponskbp->data + ETH_ALEN, PonCfgDbGetBaseMacAddr(), ETH_ALEN);

    /* Transmit dying gasp packet */
    rc = rdpa_cpu_send_sysb((bdmf_sysb *)dg_eponskbp, &dg_info);
    BCM_LOG_INFO(BCM_LOG_ID_EPON, "EponTrafficSend dyinggasp %s", !rc ? "Done" : "Failed");

    dg_eponskbp = NULL;

    /* notify the userspack OAM stack, then OAM stack do further action */
    OsAstMsgQSet(OsAstAppBase, 0, 0);
}

// Dpoe has its own Dying gasp frame
// Tek and Ctc use Tek frame

static void EponDyingGaspPayLoad(OuiVendor OuiType)
{
    unsigned char dg_Tek_eponOam_frame[DYING_GASP_OAM_LEN ] =
    {
        0x88, 0x09, 0x3, 0x0, 0x52, 0x01, 0x0, 0xc, 
        0xFE, 0x0E, 0x0, 0x0D, 0xB6, 0x41, 0x1
    };
    
    unsigned char dg_Dpoe_eponOam_frame[DYING_GASP_OAM_LEN ] =
    {
        0x88, 0x09, 0x03, 0x0, 0x52, 0x01, 0x0, 0x01, 
        0xFE, 0x0B, 0x0, 0x10, 0x0, 0x41, 0x01, 0x0, 0x02
    };

    // fill with payload
    if (OuiType == OuiDpoe)
        memcpy(&(dg_eponskbp->data[12]), dg_Dpoe_eponOam_frame, (DYING_GASP_OAM_LEN - 12));
    else
        memcpy(&(dg_eponskbp->data[12]), dg_Tek_eponOam_frame, (DYING_GASP_OAM_LEN - 12));
}

static void EponDyingGaspAlloc(void)
{
    /* Set up dying gasp buffer from packet transmit when we power down */
    if (dg_eponskbp == NULL)
    { // make sure the skb doesn't exist before allocation
        dg_eponskbp = alloc_skb(DYING_GASP_OAM_LEN, GFP_KERNEL);
    }

    if (dg_eponskbp)
    {
        if (oam_dev == NULL)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_EPON, "Can't find oam net device");
            /* free the skb */
            bdmf_sysb_free((bdmf_sysb)dg_eponskbp);
            dg_eponskbp = NULL;
            return;
        }

        dg_eponskbp->dev = oam_dev;
        memset(dg_eponskbp->data, 0, DYING_GASP_OAM_LEN);
        dg_eponskbp->len = DYING_GASP_OAM_LEN;

        // fill with DA MAC
        dg_eponskbp->data[0] = 0x01;
        dg_eponskbp->data[1] = 0x80;
        dg_eponskbp->data[2] = 0xC2;
        dg_eponskbp->data[3] = 0x0;
        dg_eponskbp->data[4] = 0x0;
        dg_eponskbp->data[5] = 0x02;

        // fill with SA MAC
        memcpy(&(dg_eponskbp->data[6]), (U8 *)PonCfgDbGetBaseMacAddr(), sizeof(MacAddr));

        EponDyingGaspPayLoad(gOuiType);
    }
}

static OuiVendor EponDyingGaspOuiTran(U8 oamSel)
{
    U8 i;

    // dpoe has different header
    if (oamSel & (0x1 << OuiDpoe))
        return OuiDpoe;

    for (i = 0; i < OuiCuc; i++)
    {
        if (oamSel & (0x1 << i))
            return i;
    }

    return OuiCtc;
}

void EponDyingGaspOamOui(U8 oamSel)
{
    OuiVendor outType = EponDyingGaspOuiTran(oamSel);
    if (gOuiType == outType)
    { // same return
        return;
    }

    gOuiType = outType;
    EponDyingGaspPayLoad(gOuiType);
}

OuiVendor EponGetRunningOamOuiType(void)
{
    return gOuiType;
}

void EponDyingGaspIfInfo(void)
{
    dg_info.method = rdpa_cpu_tx_port;
    dg_info.port_obj = *rdpa_port_obj;
    dg_info.cpu_port = rdpa_cpu_host;
    dg_info.x.wan.flow = 0; /* DyingGasp is sent at base link (0) */
    dg_info.x.wan.queue_id = RDPA_EPON_CONTROL_QUEUE_ID;
    dg_info.bits.no_lock = 1;
}

static void EponDyingGaspInit(void)
{
    EponDyingGaspAlloc();
    kerSysRegisterDyingGaspHandlerV2("epon", &EponDyingGaspHandler, NULL);
    EponResourceCounterIncrease(DYEPON_COUNTER_EPON_DYINGGASP);
}

static void EponDyingGaspExit(void)
{
    kerSysDeregisterDyingGaspHandler("epon");
    EponResourceCounterDecrease(DYEPON_COUNTER_EPON_DYINGGASP);
}

void EponFrameTaskInit(void)
{
    protocolDest.pift = PortIfPon;
    protocolDest.inst = 0;

    EponMpcpPathInit();
    EponOamPathInit();

    // init dying gasp handler
    EponDyingGaspInit();

    EponFrameTaskTimerReg();
}

void EponFrameTaskExit(void)
{
    EponMpcpPathExit();
    EponOamPathExit();

    EponDyingGaspExit();
}

// end of EponFrame.c
