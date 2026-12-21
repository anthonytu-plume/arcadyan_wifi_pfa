/*****************************************************************************
 *
 *  Copyright (c) 2025  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2025:proprietary:standard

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
*********************************************************************/

#ifndef __EPON_TELEMETRY_H__
#define __EPON_TELEMETRY_H__


#include <unistd.h>
#include "bcm_epon_common.h"


#define BAS_MAX_LINK_NUM 16

typedef enum
    {
    OAM_BCM_SUPPORT   = 1<<OuiTeknovus,
    OAM_CTC_SUPPORT   = 1<<OuiCtc,
    OAM_NTT_SUPPORT   = 1<<OuiNtt,
    OAM_DASAN_SUPPORT = 1<<OuiDasan,
    OAM_DPOE_SUPPORT  = 1<<OuiDpoe,
    OAM_KT_SUPPORT    = 1<<OuiKt,
    OAM_PMC_SUPPORT   = 1<<OuiPmc,
    OAM_CUC_SUPPORT   = 1<<OuiCuc,
    OAM_MAX_SUPPORT   = 1<<OuiOamEnd
    }vendorOamMask;

typedef enum
    {
    LaserRateOff,
    LaserRate1G,
    LaserRate2G,
    LaserRate10G
    } LaserRate;

typedef struct BasEponStatus_s
{
    char     linkType[16];
    char     onuMac[16];
    char     oamMode[8];
    uint32_t maxLinks;
    uint32_t regLinks;
} BasEponStatus_t;

typedef struct BasTrxStatus_s
{
    char   type[10];
    char   vn[18];      /* vendorName */
    char   pn[18];      /* partNumber  */
    char   rev[6];      /* vendorRevision */
    double temp;        /* temperature, celsius */
    double txPwr;       /* dBm */
    double rxPwr;       /* dBm */
    double voltage;     /* V */
    double bCurrent;    /* mA */
} BasTrxStatus_t;

typedef struct BasPerLinkStatus_s
{
    char llid[8];
    char regState[32];
    char provisionStatus[32];
} BasPerLinkStatus_t;

typedef struct BasAllLinkStatus_s
{
    BasPerLinkStatus_t linkStatus[BAS_MAX_LINK_NUM];
} BasAllLinkStatus_t;


typedef enum
{
    RX_10G_PHY_FEC_CORR_CNT = 0,       //xpcs40 XPCSRX_FEC_CORRECT_CNT
    RX_10G_PHY_TOTAL_FEC_CW,           //xpcs32 XPCSRX_FEC_CW_TOT_CNT
    RX_10G_PHY_UNCORR_FEC_CW,          //xpcs32 XPCSRX_FEC_CW_FAIL_CNT
    RX_10G_PHY_64_66B_DEC_ERR,         //xpcs32 XPCSRX_64B66B_FAIL_CNT
    RX_10G_PHY_TOTAL_FRMS,             //xif XIF_PMC_FRAME_RX_CNT
    RX_10G_PHY_CW_ERR,                 //xif XIF_PMC_CW_ERR_RX_CNT
    RX_10G_PHY_SEC_ABT_FRMS,           //xif XIF_SEC_ABORT_FRM_CNT
    RX_10G_PHY_SHORT_FRMS,             //xif XIF_PMC_RUNT_RX_CNT 
    RX_10G_PHY_CRC8_ERR,               //xif XIF_PMC_CRC8_ERR_RX_CNT 
    RX_10G_PHY_TOTAL_BYTES,            //xif XIF_XIF_PMC_BYTE_RX_CNT 
    TX_10G_PHY_DATA_FRMS,              //xif XIF_XPN_DATA_FRM_CNT
    TX_10G_PHY_MPCP_FRMS,              //xif XIF_XPN_MPCP_FRM_CNT
    TX_10G_PHY_OAM_FRMS,               //xif XIF_XPN_OAM_FRM_CNT
    TX_10G_PHY_OVERSIZE_FRMS,          //xif XIF_XPN_OVERSIZE_FRM_CNT
    RX_1G_PHY_GOOD_FRMS,               //lif LIF_RX_AGG_GOOD_FRM
    RX_1G_PHY_OVERSIZE_FRMS,           //lif LIF_RX_AGG_OVERSZ_FRM
    RX_1G_PHY_SHORT_FRMS,              //lif LIF_RX_AGG_UNDERSZ_FRM
    RX_1G_PHY_CRC8_FRMS,               //lif LIF_RX_AGG_CRC8_FRM
    RX_1G_PHY_FEC_FRMS,                //lif LIF_RX_AGG_FEC_FRM
    RX_1G_PHY_NONE_FEC_FRMS,           //lif LIF_RX_AGG_NONFEC_GOOD_FRM
    RX_1G_PHY_FEC_NO_ERR_BLKS,         //lif LIF_RX_AGG_NO_ERR_BLKS
    RX_1G_PHY_FEC_CORR_BLKS,           //lif LIF_RX_AGG_COR_BLKS
    RX_1G_PHY_FEC_UNCORR_BLKS,         //lif LIF_RX_AGG_UNCOR_BLKS
    RX_1G_PHY_ERR_FRMS,                //lif LIF_RX_AGG_ERR_FRM
    RX_1G_PHY_FEC_BYTES,               //lif LIF_RX_AGG_FEC_BYTE
    RX_1G_PHY_FEC_CORR_BYTES,          //lif LIF_RX_AGG_ERR_BYTES
    RX_1G_PHY_GOOD_BYTES,              //lif LIF_RX_AGG_GOOD_BYTE
    RX_1G_PHY_LINE_CODE_ERR,           //lif LIF_RX_LINE_CODE_ERR_CNT
    TX_1G_PHY_FRMS,                    //lif LIF_TX_PKT_CNT
    TX_1G_PHY_NONE_FEC_FRMS,           //lif LIF_TX_NON_FEC_PKT_CNT
    TX_1G_PHY_FEC_FRMS,                //lif LIF_TX_FEC_PKT_CNT
    TX_1G_PHY_REPORT_FRMS,             //lif LIF_TX_MPCP_PKT_CNT
    BAS_EPON_PHY_STATS_NUM
} BasEponPhyStats_e;


typedef struct BasEponPhyStats_s {
    uint64_t basPhyStats[BAS_EPON_PHY_STATS_NUM];
}BasEponPhyStats_t;


typedef enum
{
    RX_PON_TOTAL_FRMS = 0,
    RX_PON_DROPPED_FRMS,
    RX_PON_UCAST_FRMS,
    RX_PON_MCAST_FRMS,
    RX_PON_BCAST_FRMS,
    RX_PON_64B_FRMS,
    RX_PON_65_127B_FRMS,
    RX_PON_128_255B_FRMS,
    RX_PON_256_511B_FRMS,
    RX_PON_512_1023B_FRMS,
    RX_PON_1024_1518B_FRMS,
    RX_PON_1519B_Plus_FRMS,
    RX_PON_FCS_ERR,
    TX_PON_TOTAL_FRMS,
    TX_PON_DROPPED_FRMS,
    TX_PON_UCAST_FRMS,
    TX_PON_MCAST_FRMS,
    TX_PON_BCAST_FRMS,
    TX_PON_64B_FRMS,
    TX_PON_65_127B_FRMS,
    TX_PON_128_255B_FRMS,
    TX_PON_256_511B_FRMS,
    TX_PON_512_1023B_FRMS,
    TX_PON_1024_1518B_FRMS,
    TX_PON_1519B_Plus_FRMS,
    BAS_EPON_PON_STATS_NUM
} BasEponPonStats_e;


typedef struct BasEponPonStats_s {
    uint64_t basPonStats[BAS_EPON_PON_STATS_NUM];
}BasEponPonStats_t;


typedef enum
{
    RX_LINK_TOTAL_FRMS = 0,
    RX_LINK_DROPPED_FRMS,
    RX_LINK_UCAST_FRMS,
    RX_LINK_MCAST_FRMS,
    RX_LINK_BCAST_FRMS,
    RX_LINK_GATE_FRMS,
    RX_LINK_64B_FRMS,
    RX_LINK_65_127B_FRMS,
    RX_LINK_128_255B_FRMS,
    RX_LINK_256_511B_FRMS,
    RX_LINK_512_1023B_FRMS,
    RX_LINK_1024_1518B_FRMS,
    RX_LINK_1519B_Plus_FRMS,
    TX_LINK_TOTAL_FRMS,
    TX_LINK_DROPPED_FRMS,
    TX_LINK_UCAST_FRMS,
    TX_LINK_MCAST_FRMS,
    TX_LINK_BCAST_FRMS,
    TX_LINK_REPORT_FRMS,
    TX_LINK_64B_FRMS,
    TX_LINK_65_127B_FRMS,
    TX_LINK_128_255B_FRMS,
    TX_LINK_256_511B_FRMS,
    TX_LINK_512_1023B_FRMS,
    TX_LINK_1024_1518B_FRMS,
    TX_LINK_1519B_Plus_FRMS,
    BAS_EPON_LINK_STATS_NUM
} BasEponLinkStats_e;


typedef struct BasEponLinkStats_s {
    uint64_t basLinkStats[BAS_MAX_LINK_NUM][BAS_EPON_LINK_STATS_NUM];
}BasEponLinkStats_t;


int bas_epon_get_phy_stats(BasEponPhyStats_t *stats, LaserRate dnRate, LaserRate upRate);
int bas_epon_get_pon_stats(BasEponPonStats_t *stats);
int bas_epon_get_transceiver_status(BasTrxStatus_t *trxStatus);
int epon_status_telemetry_get_data(BAS_ObjectHandle status);
int epon_stats_telemetry_get_data(BAS_ObjectHandle stats);

#endif /* ifndef __EPON_TELEMETRY_H__ */
