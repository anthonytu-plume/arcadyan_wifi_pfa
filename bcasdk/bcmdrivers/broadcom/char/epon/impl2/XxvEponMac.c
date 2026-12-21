/*
 *  Copyright 2026, Broadcom Corporation
 *
 * <:copyright-BRCM:2026:proprietary:standard
 *
 *    Copyright (c) 2026 Broadcom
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

//##############################################################################
// Local Type Definitions
//##############################################################################

#include <linux/spinlock.h>

#include "EponMac.h"
#include "bcm_epon_cfg.h"
#include "bcm_epon_common.h"
#include "drv_xxv_onu_xxv_onu_top_ag.h"
#include "drv_xxv_onu_xxv_epn_ag.h"
#ifdef CONFIG_EPON_CLOCK_TRANSPORT
#include "drv_clk_out_gpon_vpb_ag.h"
#endif
#include "XxvEponMac.h"

#define XxvEpnUpPktOverhead        16
#define XxvEpnIpgPreambleBytes     0x14
#define XxvEpnGntStartMargin       0x640
#define XxvEpnGntStartMargin2      0x64
#define XxvEpnQueueNum             32
#define XxvEpnNumL2Queues          32
#define XxvEpnLlidCount            32

static U32 xxvEpnShaperQueueInfo[XxvEpnUpstreamShaperCount] = {0};

static void XxvTopSetMode(LaserRate upRate)
{
    xxv_onu_top_xxv_onu_top_mode_ch0 mode;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_xxv_onu_top_xxv_onu_top_mode_ch0_get(&mode);
    mode.cfgenoltrxfrag0 = 0;
    mode.cfg_xxv_onu_enable0 = 1;
    mode.cfgenup25g0 = (upRate == LaserRate25G) ? 1 : 0;

    /* According to VLSI engineer:
     * This is an old LotusA0 control. Not sure if this is used anymore.
     * Be safe just set it here */
    mode.cfg_use_pcs_laser_en = 0x03;

    drv_error += ag_drv_xxv_onu_top_xxv_onu_top_mode_ch0_set(&mode);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Clear XXV Top reset
///
/// \param id  Reset element ID
/// \param en  clear or not
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvTopClearReset(U8 id, BOOL en)
{
    xxv_onu_top_xxv_onu_top_pbi_reset reset;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_xxv_onu_top_xxv_onu_top_pbi_reset_get(&reset);

    switch (id)
    {
    case XXV_TOP_PBI_RESET_TOD:
        reset.cfg_tod_rst_n = en;
        break;
    case XXV_TOP_PBI_RESET_PMC_RX0:
        reset.cfg_olt_pmcrx0_rst_n = en;
        break;
    case XXV_TOP_PBI_RESET_PMC_TX0:
        reset.cfg_olt_pmctx0_rst_n = en;
        break;
    case XXV_TOP_PBI_RESET_MPRS0:
        reset.cfg_xxv_mprs0_rst_n = en;
        break;
    case XXV_TOP_PBI_RESET_PCS0:
        reset.cfg_xxv_pcs0_rst_n = en;
        break;
    case XXV_TOP_PBI_RESET_XXV_IF:
        reset.cfg_xxvif_rst_n = en;
        break;
    case XXV_TOP_PBI_RESET_EPN:
        reset.cfg_xxv_epn_rst_n = en;
        break;
    case XXV_TOP_PBI_RESET_1G_PATH:
        reset.cfg_xxv_1g_path_rst_n = en;
        break;
    case XXV_TOP_PBI_RESET_TOP:
        reset.cfg_xxv_top_rst_n = en;
        break;
    default:
        break;
    }

    drv_error += ag_drv_xxv_onu_top_xxv_onu_top_pbi_reset_set(&reset);
} // XxvTopClearReset

static void XxvEpnDisableShaperL1(U32 l1map)
{
    U8 i;
    U32 shq;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    memset(xxvEpnShaperQueueInfo, 0, sizeof(xxvEpnShaperQueueInfo));
    for (i = 0; i < XxvEpnUpstreamShaperCount; i++)
    {
        shq = 0;
        XxvEpnGetShaperL1Map(i, &shq);
        if ((shq != 0) && ((shq & l1map) != 0))
        {
            xxvEpnShaperQueueInfo[i] = shq;
            drv_error += ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_que_en_set(i, 0);
        }
    }
} // XxvEpnDisableShaperL1

static void XxvEpnEnableShaperL1(U32 l1map)
{
    U8 i;

    for (i = 0; i < XxvEpnUpstreamShaperCount; i++)
    {
        if ((xxvEpnShaperQueueInfo[i] != 0) && ((xxvEpnShaperQueueInfo[i] & l1map) != 0))
        {
            XxvEpnSetShaperL1Map(i, xxvEpnShaperQueueInfo[i]);
            xxvEpnShaperQueueInfo[i] = 0;
        }
    }
} // XxvEpnEnableShaperL1

////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnClearShaperConfig(EponShpElement shpr)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    uint32_t cfgshprate;
    uint8_t cfgshpbstsize;
    uint32_t cfgshpen = 0;
    // before clear the rate & shpbstsize, must disable the shp for all associated queues.
    drv_error += ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_que_en_set(shpr, cfgshpen);
    drv_error += ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_config_get((uint8_t)shpr, &cfgshprate, &cfgshpbstsize);
    cfgshprate = 0;
    cfgshpbstsize = 0;
    drv_error += ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_config_set((uint8_t)shpr, cfgshprate, cfgshpbstsize);
} // XxvEpnClearShaperConfig

////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnSetShaperRate(EponShpElement shpr, EponShaperRate shaperRate)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    uint32_t cfgshprate;
    uint8_t cfgshpbstsize;

    drv_error += ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_config_get((uint8_t)shpr, &cfgshprate, &cfgshpbstsize);
    cfgshprate = shaperRate;
    drv_error += ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_config_set((uint8_t)shpr, cfgshprate, cfgshpbstsize);
} // XxvEpnSetShaperRate

////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnSetShaperMbs(EponShpElement shpr, EponMaxBurstSize mbs)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    uint32_t cfgshprate;
    uint8_t cfgshpbstsize;
    drv_error += ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_config_get((uint8_t)shpr, &cfgshprate, &cfgshpbstsize);
    cfgshpbstsize = mbs;
    drv_error += ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_config_set((uint8_t)shpr, cfgshprate, cfgshpbstsize);
} // XxvEpnSetShaperMbs

////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnSetShaperL1Map(EponShpElement shpr, U32 map)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_que_en_set(shpr, map);
} // XxvEpnSetShaperL1Map

////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnGetShaperL1Map(EponShpElement shpr, U32 *map)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_que_en_get(shpr, map);
} // XxvEpnGetShaperL1Map

////////////////////////////////////////////////////////////////////////////////
/// \brief Flush the Grant FIFO for some links
///
///
/// \param linkMap  Map of links to flush grant FIFO
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEponFlushL2Fifo(U32 l2map, U32 l1map)
{
    U8 i;
    U16 cnt = 0;
    bdmf_error_t drv_error = BDMF_ERR_OK;
    bdmf_boolean cfgflushl2sen;
    bdmf_boolean flushl2sdone;
    uint8_t cfgflushl2ssel;

    XxvEpnDisableShaperL1(l1map);

    for (i = 0; i < XxvEpnQueueNum; i++)
    {
        if (TestBitsSet(l2map, (1 << i)))
        {
            cnt = 0;

            drv_error += ag_drv_xxv_epn_xxv_epn_l2s_flush_config_set(TRUE, 0, i);

            do
            {
                drv_error += ag_drv_xxv_epn_xxv_epn_l2s_flush_config_get(&cfgflushl2sen,
                                                                         &flushl2sdone,
                                                                         &cfgflushl2ssel);

                if (cnt > 1000)
                {
                    printk("xxv epn flush not done \n");
                    break;
                }

                cnt++;
                DelayUs(50);
            } while (flushl2sdone == FALSE);

            cnt = 0;

            drv_error += ag_drv_xxv_epn_xxv_epn_l2s_flush_config_set(FALSE, 0, i);

            do
            {
                drv_error += ag_drv_xxv_epn_xxv_epn_l2s_flush_config_get(&cfgflushl2sen,
                                                                         &flushl2sdone,
                                                                         &cfgflushl2ssel);
                if (cnt > 10)
                {
                    printk("xxv epn flush not recover \n");
                    break;
                }

                cnt++;
            } while (flushl2sdone == TRUE);
        }
    }

    XxvEpnEnableShaperL1(l1map);
} // XxvEponFlushL2Fifo

/*static
BOOL XxvEpnCheckL2Empty(U32 l2map)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    bdmf_boolean empty = 1;
    uint32_t l2squeempty = 0;

    drv_error += ag_drv_xxv_epn_xxv_epn_tx_l2s_que_empty_get(&l2squeempty);
    empty =  ((l2map & l2squeempty) == l2map)? TRUE : FALSE;

    return empty;
}*/

////////////////////////////////////////////////////////////////////////////////
/// \brief Put XXV EPN L1 queues into reset
///
/// \param l1Map  Bitmap of L1 queues
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnSetL1Reset(L1Map l1Map)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    uint32_t cfgl1sclracum = 0;

    drv_error += ag_drv_xxv_epn_xxv_epn_reset_l1_accumulator_get(&cfgl1sclracum);
    cfgl1sclracum |= l1Map;
    drv_error += ag_drv_xxv_epn_xxv_epn_reset_l1_accumulator_set(cfgl1sclracum);
} // XxvEpnSetL1Reset

////////////////////////////////////////////////////////////////////////////////
/// \brief Bring L1 queues out of reset
///
/// \param l1Map  Bitmap of L1 queues
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnClearL1Reset(L1Map l1Map)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    uint32_t cfgl1sclracum = 0;

    drv_error += ag_drv_xxv_epn_xxv_epn_reset_l1_accumulator_get(&cfgl1sclracum);
    cfgl1sclracum &= (~l1Map);
    drv_error += ag_drv_xxv_epn_xxv_epn_reset_l1_accumulator_set(cfgl1sclracum);
} // XxvEpnClearL1Reset

////////////////////////////////////////////////////////////////////////////////
/// \brief Put XXV EPN L2 queues into reset
///
/// \param l2Map  Bitmap of L2 queues
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnSetL2Reset(L2Map l2Map)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    uint32_t cfgl2sclrque = 0;
    drv_error += ag_drv_xxv_epn_xxv_epn_reset_l2_rpt_fifo_get(&cfgl2sclrque);
    cfgl2sclrque |= l2Map;
    drv_error += ag_drv_xxv_epn_xxv_epn_reset_l2_rpt_fifo_set(cfgl2sclrque);
} // XxvEpnSetL2Reset

////////////////////////////////////////////////////////////////////////////////
/// \brief Bring XXV EPN L2 queues out of reset
///
/// \param l2Map  Bitmap of L2 queues
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnClearL2Reset(L2Map l2Map)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    uint32_t cfgl2sclrque = 0;

    drv_error += ag_drv_xxv_epn_xxv_epn_reset_l2_rpt_fifo_get(&cfgl2sclrque);
    cfgl2sclrque &= (~l2Map);
    drv_error += ag_drv_xxv_epn_xxv_epn_reset_l2_rpt_fifo_set(cfgl2sclrque);
} // XxvEpnClearL2Reset

////////////////////////////////////////////////////////////////////////////////
/// \brief Drop unmapped link
///
/// \param flag  Drop or not
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnDropUnmapLink(BOOL flag)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    bdmf_boolean cfgDnsChronoGrantFifoEn;
    bdmf_boolean cfgDnsDropUnmappedLlid;
    bdmf_boolean cfgDnsDropScb;
    bdmf_boolean cfgDnsDisable;

    drv_error += ag_drv_xxv_epn_xxv_epn_dns_config_get(&cfgDnsChronoGrantFifoEn, &cfgDnsDropUnmappedLlid,
                                                       &cfgDnsDropScb, &cfgDnsDisable);
    cfgDnsDropUnmappedLlid = flag;
    drv_error += ag_drv_xxv_epn_xxv_epn_dns_config_set(cfgDnsChronoGrantFifoEn, cfgDnsDropUnmappedLlid,
                                                       cfgDnsDropScb, cfgDnsDisable);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief provision L2 Event Queue
///
/// See description to the function this one is calling and apply it to L1
///
/// \param  l2            Indicates the l2 queue we are talking about (0 based)
/// \param  sizeInFrames  Max number of frames in the queue
/// \param  startAddress  What is the current end address in the table
///
/// \return
/// next available address that can be used as start address for next l1
////////////////////////////////////////////////////////////////////////////////
// extern
U16 XxvEpnSetL2EventQueue(L2Index l2, U32 sizeInFrames, U16 startAddress)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    U16 endAddress = startAddress;

    // The granularity of the register is 4 frames, hence the shift operation.
    // Note that start and end are included
    if (sizeInFrames != 0)
    {
        endAddress += (U16)(sizeInFrames >> 2);
        drv_error += ag_drv_xxv_epn_xxv_epn_ups_l2s_que_config_set(l2, endAddress, startAddress);
        endAddress++; // next available address is one after this end
    }
    else
    {
        drv_error += ag_drv_xxv_epn_xxv_epn_ups_l2s_que_config_set(l2, 0, 0);
    }

    return endAddress;
} // XxvEpnSetL2EventQueue

////////////////////////////////////////////////////////////////////////////////
/// \brief  Returns source MAC address for report
///
/// \param mac      Pointer to return MAC addr to get
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEponGetReportSaMac(MacAddr *mac)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    uint32_t macLo32;
    U16 macHi16;

    drv_error += ag_drv_xxv_epn_xxv_epn_rpt_sa_lo_get(&macLo32);
    drv_error += ag_drv_xxv_epn_xxv_epn_rpt_sa_hi_get(&macHi16);
    mac->lowHi.hi = EPON_HTONS(macHi16);
    mac->lowHi.low = EPON_HTONL(macLo32);
} // XxvEponGetReportSaMac

////////////////////////////////////////////////////////////////////////////////
/// \brief  Sets source MAC address for report
///
/// \param mac      Pointer to MAC addr to set
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEponSetReportSaMac(const MacAddr *mac)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    uint32_t macLo32 = EPON_NTOHL(mac->lowHi.low);
    U16 macHi16 = EPON_NTOHS(mac->lowHi.hi);

    drv_error += ag_drv_xxv_epn_xxv_epn_rpt_sa_lo_set(macLo32);
    drv_error += ag_drv_xxv_epn_xxv_epn_rpt_sa_hi_set(macHi16);
} // XxvEponSetReportSaMac

////////////////////////////////////////////////////////////////////////////////
/// \brief  Returns destination MAC address for report
///
/// \param mac      Pointer to return MAC addr to get
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEponGetReportDaMac(MacAddr *mac)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    uint32_t macLo32;
    U16 macHi16;

    drv_error += ag_drv_xxv_epn_xxv_epn_rpt_da_lo_get(&macLo32);
    drv_error += ag_drv_xxv_epn_xxv_epn_rpt_da_hi_get(&macHi16);
    mac->lowHi.hi = EPON_HTONS(macHi16);
    mac->lowHi.low = EPON_HTONL(macLo32);
} // XxvEponGetReportDaMac

////////////////////////////////////////////////////////////////////////////////
/// \brief  Sets destination MAC address for report
///
/// \param mac      Pointer to MAC addr to set
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEponSetReportDaMac(const MacAddr *mac)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    uint32_t macLo32 = EPON_NTOHL(mac->lowHi.low);
    U16 macHi16 = EPON_NTOHS(mac->lowHi.hi);

    drv_error += ag_drv_xxv_epn_xxv_epn_rpt_da_lo_set(macLo32);
    drv_error += ag_drv_xxv_epn_xxv_epn_rpt_da_hi_set(macHi16);
} // XxvEponSetReportDaMac

////////////////////////////////////////////////////////////////////////////////
/// \brief Enable gates to go to processor for some given links
///
/// \param  linkMap Map of link index for which we want to allow gates
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnAllowGates(LinkMap linkMap)
{
    uint32_t cfgpassmpcp = 0;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_xxv_epn_xxv_epn_pass_gates_get(&cfgpassmpcp);
    cfgpassmpcp |= linkMap;
    drv_error += ag_drv_xxv_epn_xxv_epn_pass_gates_set(cfgpassmpcp);
} // XxvEpnAllowGates

////////////////////////////////////////////////////////////////////////////////
/// \brief Disable gates to go to processor for some given links
///
/// \param  linkMap Map of link index for which we want to disallow gates
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnDisallowGates(LinkMap linkMap)
{
    uint32_t cfgpassmpcp = 0;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_xxv_epn_xxv_epn_pass_gates_get(&cfgpassmpcp);
    cfgpassmpcp &= (~linkMap);
    drv_error += ag_drv_xxv_epn_xxv_epn_pass_gates_set(cfgpassmpcp);
} // XxvEpnDisallowGates

////////////////////////////////////////////////////////////////////////////////
/// \brief config upstrem PLID
///
/// \param  plid PLID value
/// \param  mpcpUpdateEn mpcp update enable or disable
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnConfigUpstreamPlid(PhyLlid plid, BOOL mpcpUpdateEn)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_xxv_epn_xxv_epn_ups_plid_value_set(mpcpUpdateEn, plid);
} // XxvEpnConfigUpstreamPlid

////////////////////////////////////////////////////////////////////////////////
/// \brief config upstrem MLID
///
/// \param  mlid MLID value
/// \param  mpcpUpdateEn mpcp update enable or disable
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnConfigUpstreamMlid(PhyLlid mlid, BOOL mpcpUpdateEn)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_xxv_epn_xxv_epn_ups_mlid_value_set(mpcpUpdateEn, mlid);
} // XxvEpnConfigUpstreamMlid

////////////////////////////////////////////////////////////////////////////////
/// \brief config broadcast LLID
///
/// \param  llid LLID value
/// \param  mpcpUpdateEn mpcp update enable or disable
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnConfigBroadcastLlid(PhyLlid llid, BOOL mpcpUpdateEn)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_xxv_epn_xxv_epn_broadcast_llid_value_set(mpcpUpdateEn, llid);
} // XxvEpnConfigBroadcastLlid

////////////////////////////////////////////////////////////////////////////////
/// \brief config broadcast MLID
///
/// \param  mlid MLID value
/// \param  mpcpUpdateEn mpcp update enable or disable
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnConfigBroadcastMlid(PhyLlid mlid, BOOL mpcpUpdateEn)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_xxv_epn_xxv_epn_broadcast_mlid_value_set(mpcpUpdateEn, mlid);
} // XxvEpnConfigBroadcastMlid

////////////////////////////////////////////////////////////////////////////////
/// \brief config broadcast PLID
///
/// \param  plid PLID value
/// \param  mpcpUpdateEn mpcp update enable or disable
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnConfigBroadcastPlid(PhyLlid plid, BOOL mpcpUpdateEn)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_xxv_epn_xxv_epn_broadcast_plid_value_set(mpcpUpdateEn, plid);
} // XxvEpnConfigBroadcastPlid

////////////////////////////////////////////////////////////////////////////////
/// \brief config Downstream LLID
///
/// \param  index LLID index
/// \param  llid LLID value
/// \param  grantEn grant enable or disable
/// \param  fcsCheckDisable fcs check disable or enable
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnConfigDnsLlid(uint8_t index, PhyLlid llid, BOOL grantEn, BOOL fcsCheckDisable)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_xxv_epn_xxv_epn_dns_llid_value_set(index, llid);
    drv_error += ag_drv_xxv_epn_xxv_epn_dns_config_llid_set(index, grantEn, fcsCheckDisable);
} // XxvEpnConfiDnsLlid

////////////////////////////////////////////////////////////////////////////////
/// \brief Set the link index for discovery use
///
/// \param link  Link index
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnSetDiscoveryLink(LinkIndex link)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_xxv_epn_xxv_epn_discovery_queue_set(link);
} // XxvEpnSetDiscoveryLink

////////////////////////////////////////////////////////////////////////////////
/// \brief enable or disable the data path for the given link
///
/// \param link  Link index
/// \param enable  Enable or disable
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnUpsLlidDataPathSet(LinkIndex link, BOOL enable)
{
    bdmf_boolean cfgUpsAesMode0;
    bdmf_boolean cfgUpsAesEn0;
    bdmf_boolean cfgUpsIcfEn0;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_xxv_epn_xxv_epn_ups_config_llid_get(link, &cfgUpsAesMode0, &cfgUpsAesEn0, &cfgUpsIcfEn0);
    cfgUpsIcfEn0 = enable;
    drv_error += ag_drv_xxv_epn_xxv_epn_ups_config_llid_set(link, cfgUpsAesMode0, cfgUpsAesEn0, cfgUpsIcfEn0);
} // XxvEpnUpsLlidDataPathSet

////////////////////////////////////////////////////////////////////////////////
/// \brief Set the RSSI value for discovery
///
/// \param value  RSSI value
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnDiscoveryRssiSet(U16 value)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_xxv_epn_xxv_epn_discovery_rssi_value_set(value);
} // XxvEpnDiscoveryRssiSet

////////////////////////////////////////////////////////////////////////////////
/// \brief Set the discovery size
///
/// \param value  Discovery offset
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnDiscoveryOffsetSet(U32 value)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    drv_error += ag_drv_xxv_epn_xxv_epn_discovery_offset_set(value);
} // XxvEpnDiscoveryOffsetSet

////////////////////////////////////////////////////////////////////////////////
/// \brief Initialize XXV EPN
///
/// \param upRate  Upstream rate
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEpnInit(LaserRate upRate)
{
    U8 i;
    MacAddr baseEponMac;
    bdmf_error_t drv_error = BDMF_ERR_OK;
    xxv_epn_xxv_epn_config xxvEpnConfig = {0};

    XxvTopClearReset(XXV_TOP_PBI_RESET_EPN, TRUE);
    mdelay(20);

    memcpy(&baseEponMac, PonCfgDbGetBaseMacAddr(), sizeof(baseEponMac));
    XxvEponSetReportSaMac(&baseEponMac);

    for (i = 0; i < XxvEpnLlidCount; i++)
    {
        drv_error += ag_drv_xxv_epn_xxv_epn_queue_llid_map_set(i, i);
    }

    drv_error += ag_drv_xxv_epn_xxv_epn_cfg_upstream_per_packet_overhead_set(XxvEpnUpPktOverhead);

    if (upRate == LaserRate25G)
    {
        xxvEpnConfig.cfg_discovery_25g_ups_en = TRUE;
    }
    else
    {
        xxvEpnConfig.cfg_discovery_10g_ups_en = TRUE;
    }

    xxvEpnConfig.cfggntreduction = 1;
    xxvEpnConfig.modipgpreamblebytes = XxvEpnIpgPreambleBytes;
    xxvEpnConfig.cfg_disable_local_mpcp_time_check = TRUE;
    /* Question: disable upstream traffic here first and enable later? */
    xxvEpnConfig.cfgutxen = TRUE;
    xxvEpnConfig.cfg_dns_iwf_en = TRUE;

    drv_error += ag_drv_xxv_epn_xxv_epn_config_set(&xxvEpnConfig);

    /* Question: disable downstream traffic here first and enable later? */
    drv_error += ag_drv_xxv_epn_xxv_epn_dns_config_set(TRUE, FALSE, FALSE, FALSE);

    drv_error += ag_drv_xxv_epn_xxv_epn_gnt_start_margin_set(XxvEpnGntStartMargin2, XxvEpnGntStartMargin);

    XxvEpnSetL1Reset(XxvEpnAllL1Qs);
    XxvEpnSetL2Reset(XxvEpnAllL2Qs);

    XxvEpnDropUnmapLink(TRUE);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Initialize XXV Top
///
/// \param
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvEponTopInit(void)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    LaserRate upRate = PonCfgDbGetUpRate();
    xxv_onu_top_xxv_onu_top_pbi_int interrupt = {1, 1, 1, 1, 1, 1};

    XxvTopSetMode(upRate);
    drv_error += ag_drv_xxv_onu_top_xxv_onu_top_pbi_int_set(&interrupt);
#ifdef CONFIG_EPON_CLOCK_TRANSPORT
    XxvTopClearReset(XXV_TOP_PBI_RESET_TOD, TRUE);
    drv_error += ag_drv_gpon_vpb_addr_vpb_reset_set(FALSE, FALSE);
#endif
}

// End of XxvEponMac.c
