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


#include <sys/time.h>
#include <sys/sysinfo.h>

#include "bas_defines.h"
#include "bas_epon.h"
#include "epon_telemetry.h"
#include "sysutil_net.h"
#include "bcm_optrx.h"
#include "eponctl_api.h"


static char *rateTable[] = {
    "0G",
    "1G",
    "2G",
    "10G"
};


static U16 mapBasPhyStatsToStatsId[BAS_EPON_PHY_STATS_NUM] = 
{
    StatIdEponIfRxFecCorrBlocks,             //RX_10G_PHY_FEC_CORR_CNT
    StatIdTotalFramesRx,                     //RX_10G_PHY_TOTAL_FEC_CW
    StatIdEponIfRxFecUnCorrBlocks,           //RX_10G_PHY_UNCORR_FEC_CW
    StatIdEponIfRx64b66bErr,                 //RX_10G_PHY_64_66B_DEC_ERR
    StatIdEponIfRxFrms,                      //RX_10G_PHY_TOTAL_FRMS
    StatIdEponIfRxCwErr,                     //RX_10G_PHY_CW_ERR
    StatIdEponIfRxSecAbortFrames,            //RX_10G_PHY_SEC_ABT_FRMS
    StatIdFrameTooShort,                     //RX_10G_PHY_SHORT_FRMS
    StatIdCrc8Err,                           //RX_10G_PHY_CRC8_ERR
    StatIdBytesRx,                           //RX_10G_PHY_TOTAL_BYTES
    StatIdEponIfTxDataFrames,                //TX_10G_PHY_DATA_FRMS
    StatIdEponIfTxMpcpFrames,                //TX_10G_PHY_MPCP_FRMS
    StatIdEponIfTxOamFrames,                 //TX_10G_PHY_OAM_FRMS
    StatIdEponIfTxOverSizeFrames,            //TX_10G_PHY_OVERSIZE_FRMS
    StatIdEponIfRxGoodFrames,                //RX_1G_PHY_GOOD_FRMS
    StatIdFrameTooLong,                      //RX_1G_PHY_OVERSIZE_FRMS
    StatIdFrameTooShort,                     //RX_1G_PHY_SHORT_FRMS
    StatIdCrc8Err,                           //RX_1G_PHY_CRC8_FRMS
    StatIdEponIfRxFecFrames,                 //RX_1G_PHY_FEC_FRMS
    StatIdEponIfRxNonFecFrames,              //RX_1G_PHY_NONE_FEC_FRMS
    StatIdEponIfRxFecNoErrBlocks,            //RX_1G_PHY_FEC_NO_ERR_BLKS
    StatIdEponIfRxFecCorrBlocks,             //RX_1G_PHY_FEC_CORR_BLKS
    StatIdEponIfRxFecUnCorrBlocks,           //RX_1G_PHY_FEC_UNCORR_BLKS
    StatIdEponIfRxErroredFrames,             //RX_1G_PHY_ERR_FRMS
    StatIdEponIfRxFecBytes,                  //RX_1G_PHY_FEC_BYTES
    StatIdEponIfRxFecCorrBytes,              //RX_1G_PHY_FEC_CORR_BYTES
    StatIdBytesRx,                           //RX_1G_PHY_GOOD_BYTES
    StatIdLineCodeErr,                       //RX_1G_PHY_LINE_CODE_ERR
    StatIdEponIfTxFrames,                    //TX_1G_PHY_FRMS
    StatIdEponIfTxNonFecFrames,              //TX_1G_PHY_NONE_FEC_FRMS
    StatIdEponIfTxFecFrames,                 //TX_1G_PHY_FEC_FRMS
    StatIdEponIfTxMpcpFrames                 //TX_1G_PHY_REPORT_FRMS
};


static char *basPhyStatsName[BAS_EPON_PHY_STATS_NUM] = 
{
    "rxPhyFecErrCorr",                       //RX_10G_PHY_FEC_CORR_CNT
    "rxPhyTotalFecCw",                       //RX_10G_PHY_TOTAL_FEC_CW
    "rxPhyUnCorrFecCw",                      //RX_10G_PHY_UNCORR_FEC_CW
    "rxPhy6466bDecErr",                      //RX_10G_PHY_64_66B_DEC_ERR
    "rxPhyTotalFrms",                        //RX_10G_PHY_TOTAL_FRMS
    "rxPhyCwErr",                            //RX_10G_PHY_CW_ERR
    "rxPhyAbortFrms",                        //RX_10G_PHY_SEC_ABT_FRMS
    "rxPhyShortFrms",                        //RX_10G_PHY_SHORT_FRMS
    "rxPhyCrc8Err",                          //RX_10G_PHY_CRC8_ERR
    "rxPhyTotalBytes",                       //RX_10G_PHY_TOTAL_BYTES
    "txPhyDataFrms",                         //TX_10G_PHY_DATA_FRMS
    "txPhyMpcpFrms",                         //TX_10G_PHY_MPCP_FRMS,              
    "txPhyOamFrms",                          //TX_10G_PHY_OAM_FRMS,               
    "txPhyOversizeFrms",                     //TX_10G_PHY_OVERSIZE_FRMS, 
    "rxPhyGoodFrms",                         //RX_1G_PHY_GOOD_FRMS,               
    "rxPhyOversizeFrms",                     //RX_1G_PHY_OVERSIZE_FRMS,           
    "rxPhyShortFrms",                        //RX_1G_PHY_SHORT_FRMS,              
    "rxPhyCrc8Err",                          //RX_1G_PHY_CRC8_FRMS,               
    "rxPhyFecFrms",                          //RX_1G_PHY_FEC_FRMS,                
    "rxPhyNonFecFrms",                       //RX_1G_PHY_NONE_FEC_FRMS,           
    "rxPhyFecNoErr",                         //RX_1G_PHY_FEC_NO_ERR_BLKS,
    "rxPhyFecCorrBlk",                       //RX_1G_PHY_FEC_CORR_BLKS,    
    "rxPhyFecUnCorrBlk",                     //RX_1G_PHY_FEC_UNCORR_BLKS,    
    "rxPhyErrFrms",                          //RX_1G_PHY_ERR_FRMS,            
    "rxPhyFecBytes",                         //RX_1G_PHY_FEC_BYTES,
    "rxPhyFecCorrBytes",                     //RX_1G_PHY_FEC_CORR_BYTES,
    "rxPhyGoodBytes",                        //RX_1G_PHY_GOOD_BYTES,
    "rxPhyLineCodeErr",                      //RX_1G_PHY_LINE_CODE_ERR,
    "txPhyFrms",                             //TX_1G_PHY_FRMS,              
    "txPhyNonFecFrms",                       //TX_1G_PHY_NONE_FEC_FRMS,       
    "txPhyFecFrms",                          //TX_1G_PHY_FEC_FRMS,            
    "txPhyReportFrms"                        //TX_1G_PHY_REPORT_FRMS,
};


static U16 mapBasPonStatsToStatsId[BAS_EPON_PON_STATS_NUM] = 
{
    StatIdTotalFramesRx,                     //RX_PON_TOTAL_FRMS,
    StatIdRxFramesDropped,                   //RX_PON_DROPPED_FRMS,
    StatIdUnicastFramesRx,                   //RX_PON_UCAST_FRMS,
    StatIdMcastFramesRx,                     //RX_PON_MCAST_FRMS,
    StatIdBcastFramesRx,                     //RX_PON_BCAST_FRMS,
    StatIdRx64Bytes,                         //RX_PON_64B_FRMS,
    StatIdRx65_127Bytes,                     //RX_PON_65_127B_FRMS,
    StatIdRx128_255Bytes,                    //RX_PON_128_255B_FRMS,
    StatIdRx256_511Bytes,                    //RX_PON_256_511B_FRMS,
    StatIdRx512_1023Bytes,                   //RX_PON_512_1023B_FRMS,
    StatIdRx1024_1518Bytes,                  //RX_PON_1024_1518B_FRMS,
    StatIdRx1519PlusBytes,                   //RX_PON_1519B_Plus_FRMS,
    StatIdFcsErr,                            //RX_PON_FCS_ERR,
    StatIdTotalFramesTx,                     //TX_PON_TOTAL_FRMS,
    StatIdTxFramesDropped,                   //TX_PON_DROPPED_FRMS,
    StatIdUnicastFramesTx,                   //TX_PON_UCAST_FRMS,
    StatIdMcastFramesTx,                     //TX_PON_MCAST_FRMS,
    StatIdBcastFramesTx,                     //TX_PON_BCAST_FRMS,
    StatIdTx64Bytes,                         //TX_PON_64B_FRMS,
    StatIdTx65_127Bytes,                     //TX_PON_65_127B_FRMS,
    StatIdTx128_255Bytes,                    //TX_PON_128_255B_FRMS,
    StatIdTx256_511Bytes,                    //TX_PON_256_511B_FRMS,
    StatIdTx512_1023Bytes,                   //TX_PON_512_1023B_FRMS,
    StatIdTx1024_1518Bytes,                  //TX_PON_1024_1518B_FRMS,
    StatIdTx1519PlusBytes,                   //TX_PON_1519B_Plus_FRMS,
};


static char *basPonStatsName[BAS_EPON_PON_STATS_NUM] = 
{
    "rxPonTotalFrms",                        //RX_PON_TOTAL_FRMS,
    "rxPonDroppedFrms",                      //RX_PON_DROPPED_FRMS,
    "rxPonUcastFrms",                        //RX_PON_UCAST_FRMS,
    "rxPonMcastFrms",                        //RX_PON_MCAST_FRMS,
    "rxPonBcastFrms",                        //RX_PON_BCAST_FRMS,
    "rxPon64bFrms",                          //RX_PON_64B_FRMS,
    "rxPon65_127bFrms",                      //RX_PON_65_127B_FRMS,
    "rxPon128_255bFrms",                     //RX_PON_128_255B_FRMS,
    "rxPon256_511bFrms",                     //RX_PON_256_511B_FRMS,
    "rxPon512_1023bFrms",                    //RX_PON_512_1023B_FRMS,
    "rxPon1024_1518bFrms",                   //RX_PON_1024_1518B_FRMS,
    "rxPon1519bPlusFrms",                    //RX_PON_1519B_Plus_FRMS,
    "rxPonFcsErr",                           //RX_PON_FCS_ERR,
    "txPonTotalFrms",                        //TX_PON_TOTAL_FRMS,
    "txPonDroppedFrms",                      //TX_PON_DROPPED_FRMS,
    "txPonUcastFrms",                        //TX_PON_UCAST_FRMS,
    "txPonMcastFrms",                        //TX_PON_MCAST_FRMS,
    "txPonBcastFrms",                        //TX_PON_BCAST_FRMS,
    "txPon64bFrms",                          //TX_PON_64B_FRMS,
    "txPon65_127bFrms",                      //TX_PON_65_127B_FRMS,
    "txPon128_255bFrms",                     //TX_PON_128_255B_FRMS,
    "txPon256_511bFrms",                     //TX_PON_256_511B_FRMS,
    "txPon512_1023bFrms",                    //TX_PON_512_1023B_FRMS,
    "txPon1024_1518bFrms",                   //TX_PON_1024_1518B_FRMS,
    "txPon1519bPlusFrms"                     //TX_PON_1519B_Plus_FRMS,
};


static U16 mapBasLinkStatsToStatsId[BAS_EPON_LINK_STATS_NUM] = 
{
    StatIdTotalFramesRx,                     //RX_LINK_TOTAL_FRMS,
    StatIdRxFramesDropped,                   //RX_LINK_DROPPED_FRMS,
    StatIdUnicastFramesRx,                   //RX_LINK_UCAST_FRMS,
    StatIdMcastFramesRx,                     //RX_LINK_MCAST_FRMS,
    StatIdBcastFramesRx,                     //RX_LINK_BCAST_FRMS,
    StatIdMpcpRxGate,                        //RX_LINK_GATE_FRMS,
    StatIdRx64Bytes,                         //RX_LINK_64B_FRMS,
    StatIdRx65_127Bytes,                     //RX_LINK_65_127B_FRMS,
    StatIdRx128_255Bytes,                    //RX_LINK_128_255B_FRMS,
    StatIdRx256_511Bytes,                    //RX_LINK_256_511B_FRMS,
    StatIdRx512_1023Bytes,                   //RX_LINK_512_1023B_FRMS,
    StatIdRx1024_1518Bytes,                  //RX_LINK_1024_1518B_FRMS,
    StatIdRx1519PlusBytes,                   //RX_LINK_1519B_Plus_FRMS,
    StatIdTotalFramesTx,                     //TX_LINK_TOTAL_FRMS,
    StatIdTxFramesDropped,                   //TX_LINK_DROPPED_FRMS,
    StatIdUnicastFramesTx,                   //TX_LINK_UCAST_FRMS,
    StatIdMcastFramesTx,                     //TX_LINK_MCAST_FRMS,
    StatIdBcastFramesTx,                     //TX_LINK_BCAST_FRMS,
    StatIdMpcpTxReport,                      //TX_LINK_REPORT_FRMS,
    StatIdTx64Bytes,                         //TX_LINK_64B_FRMS,
    StatIdTx65_127Bytes,                     //TX_LINK_65_127B_FRMS,
    StatIdTx128_255Bytes,                    //TX_LINK_128_255B_FRMS,
    StatIdTx256_511Bytes,                    //TX_LINK_256_511B_FRMS,
    StatIdTx512_1023Bytes,                   //TX_LINK_512_1023B_FRMS,
    StatIdTx1024_1518Bytes,                  //TX_LINK_1024_1518B_FRMS,
    StatIdTx1519PlusBytes                    //TX_LINK_1519B_Plus_FRMS,
};

static char *basLinkStatsName[BAS_EPON_LINK_STATS_NUM] = 
{
    "rxTotalFrms",                           //RX_LINK_TOTAL_FRMS,
    "rxDroppedFrms",                         //RX_LINK_DROPPED_FRMS,
    "rxUcastFrms",                           //RX_LINK_UCAST_FRMS,
    "rxMcastFrms",                           //RX_LINK_MCAST_FRMS,
    "rxBcastFrms",                           //RX_LINK_BCAST_FRMS,
    "rxGateFrms",                            //RX_LINK_GATE_FRMS,
    "rx64bFrms",                             //RX_LINK_64B_FRMS,
    "rx65_127bFrms",                         //RX_LINK_65_127B_FRMS,
    "rx128_255bFrms",                        //RX_LINK_128_255B_FRMS,
    "rx256_511bFrms",                        //RX_LINK_256_511B_FRMS,
    "rx512_1023bFrms",                       //RX_LINK_512_1023B_FRMS,
    "rx1024_1518bFrms",                      //RX_LINK_1024_1518B_FRMS,
    "rx1519bPlusFrms",                       //RX_LINK_1519B_Plus_FRMS,
    "txTotalFrms",                           //TX_LINK_TOTAL_FRMS,
    "txDroppedFrms",                         //TX_LINK_DROPPED_FRMS,
    "txUcastFrms",                           //TX_LINK_UCAST_FRMS,
    "txMcastFrms",                           //TX_LINK_MCAST_FRMS,
    "txBcastFrms",                           //TX_LINK_BCAST_FRMS,
    "txReportFrms",                          //TX_LINK_REPORT_FRMS,
    "tx64bFrms",                             //TX_LINK_64B_FRMS,
    "tx65_127bFrms",                         //TX_LINK_65_127B_FRMS,
    "tx128_255bFrms",                        //TX_LINK_128_255B_FRMS,
    "tx256_511bFrms",                        //TX_LINK_256_511B_FRMS,
    "tx512_1023bFrms",                       //TX_LINK_512_1023B_FRMS,
    "tx1024_1518bFrms",                      //TX_LINK_1024_1518B_FRMS,
    "tx1519bPlusFrms"                        //TX_LINK_1519B_Plus_FRMS,
};


static int bas_epon_get_basic_status(BasEponStatus_t *eponStatus)
{
    EponCfgParam eponCfgValue;
    U8 upRate = 0;
    U8 dnRate = 0;
    U8 maxLinks = 0;
    U8 registeredLinks = 0;
    MacAddr onumMac;

    /* get dn and up rate */
    memset(&eponCfgValue, 0, sizeof(eponCfgValue));
    eponCfgValue.index = EponCfgItemPortUpRate;
    if (eponStack_CtlCfgEponCfg(EponGetOpe, &eponCfgValue) != 0)
    {
        BAS_LOG_ERROR(("Get epon up rate cfg failed!"));
        goto err_exit;
    }
    upRate = eponCfgValue.eponparm.upRate;

    memset(&eponCfgValue, 0, sizeof(eponCfgValue));
    eponCfgValue.index = EponCfgItemPortDnRate;
    if (eponStack_CtlCfgEponCfg(EponGetOpe, &eponCfgValue) != 0)
    {
        BAS_LOG_ERROR(("Get epon dn rate cfg failed!"));
        goto err_exit;
    }
    dnRate = eponCfgValue.eponparm.dnRate;

    snprintf(eponStatus->linkType, sizeof(eponStatus->linkType), "EPON_%s%s", rateTable[dnRate], rateTable[upRate]);

    /* get onu mac */
    memset(&eponCfgValue, 0, sizeof(eponCfgValue));
    memset(&onumMac, 0, sizeof(onumMac));

    eponCfgValue.index = EponCfgItemPonMac;
    if (eponStack_CtlCfgEponCfg(EponGetOpe, &eponCfgValue) != 0)
    {
        BAS_LOG_ERROR(("Get epon onu mac cfg failed!"));
        goto err_exit;
    }

    onumMac = eponCfgValue.eponparm.ponMac;
    snprintf(eponStatus->onuMac, sizeof(eponStatus->onuMac), 
        "%02x%02x%02x%02x%02x%02x", onumMac.mac[0], onumMac.mac[1], 
        onumMac.mac[2], onumMac.mac[3], onumMac.mac[4], onumMac.mac[5]);

    /* get oam mode */
    memset(&eponCfgValue, 0, sizeof(eponCfgValue));
    eponCfgValue.index = EponCfgItemOamSel;
    if (eponStack_CtlCfgEponCfg(EponGetOpe, &eponCfgValue) != 0)
    {
        BAS_LOG_ERROR(("Get epon oam sel cfg failed!"));
        goto err_exit;
    }
   
    if (eponCfgValue.eponparm.oamsel == OAM_DPOE_SUPPORT)
        snprintf(eponStatus->oamMode, sizeof(eponStatus->oamMode), "DPOE");
    else if (eponCfgValue.eponparm.oamsel == OAM_CTC_SUPPORT)
        snprintf(eponStatus->oamMode, sizeof(eponStatus->oamMode), "CTC");
    else if (eponCfgValue.eponparm.oamsel == OAM_CUC_SUPPORT)
        snprintf(eponStatus->oamMode, sizeof(eponStatus->oamMode), "CUC");
    else if (eponCfgValue.eponparm.oamsel == OAM_BCM_SUPPORT)
        snprintf(eponStatus->oamMode, sizeof(eponStatus->oamMode), "BCM");
    else
        snprintf(eponStatus->oamMode, sizeof(eponStatus->oamMode), "Unknown");

    /* get number of links */
    if (eponStack_CfgLinkNum(EponGetOpe, &maxLinks, &registeredLinks) != 0)
    {
        BAS_LOG_ERROR(("Get epon links failed!"));
        goto err_exit;
    }

    eponStatus->maxLinks = maxLinks;
    eponStatus->regLinks = registeredLinks;

    return 0;

err_exit:
    return -1;
}

int bas_epon_get_transceiver_status(BasTrxStatus_t *trxStatus)
{
    OpticalTrxData trxData;
    TRX_INFOMATION trxStaticInfo;
    char *form_factor = "UNKNOWN";

    if (bcmOpTrx_getOpticalTrxStaticInfo(&trxStaticInfo) != BCMRET_SUCCESS)
    {
        BAS_LOG_ERROR(("Get TrxStaticInfo failed!"));
        return -1;
    }

    switch (trxStaticInfo.form_factor)
    {
        case TRX_SFF:
            form_factor = "SFF";
            break;
        case TRX_SFP:
            form_factor = "SFP";
            break;
        case TRX_XFP:
            form_factor = "XFP";
            break;
        default:
            break;
    }

    snprintf(trxStatus->type, sizeof(trxStatus->type), "%s", form_factor);
    snprintf(trxStatus->vn, sizeof(trxStatus->vn), "%s", trxStaticInfo.vendor_name);
    snprintf(trxStatus->pn, sizeof(trxStatus->pn), "%s", trxStaticInfo.vendor_pn);
    snprintf(trxStatus->rev, sizeof(trxStatus->rev), "%s", trxStaticInfo.vendor_rev);

    if (bcmOpTrx_getOpticalTrxInfo(&trxData) != BCMRET_SUCCESS)
    {
        BAS_LOG_ERROR(("Get TrxInfo failed!"));
        return -1;
    }

    trxStatus->temp = precisionLimit(((trxData.temperature >> 8) & 0xff) + (trxData.temperature & 0xff) / 256.0, 1);
    trxStatus->txPwr = precisionLimit(10 * log10(trxData.txPower / 10000.0), 3);
    LASER_POWER_PROTECT(trxStatus->txPwr);
    trxStatus->rxPwr = precisionLimit(10 * log10(trxData.rxPower / 10000.0), 3);
    LASER_POWER_PROTECT(trxStatus->rxPwr);
    trxStatus->voltage = precisionLimit(trxData.voltage / 10000.0, 1);
    trxStatus->bCurrent = precisionLimit((trxData.biasCurrent * 2) / 1000.0, 3);

    return 0;
}


static int bas_get_epon_all_link_status(BasAllLinkStatus_t *linkStatus, uint32_t maxLinks, uint32_t regLinks)
{
    int i;

    for (i = 0; i < maxLinks; i++)
    {
        U16 llid = 0;

        if (eponStack_CtlGetLLID(i ,&llid) != BCMRET_SUCCESS)
        {
            BAS_LOG_ERROR(("bas epon get llid failed!"));
            return -1;
        }

        snprintf(linkStatus->linkStatus[i].llid, sizeof(linkStatus->linkStatus[i].llid), "%04x", llid);
        /* To do: regState and provisionStatus */
        snprintf(linkStatus->linkStatus[i].regState, sizeof(linkStatus->linkStatus[i].regState), "-");
        snprintf(linkStatus->linkStatus[i].provisionStatus, sizeof(linkStatus->linkStatus[i].provisionStatus), "-");
    }

    return 0;
}



int bas_epon_get_phy_stats(BasEponPhyStats_t *stats, LaserRate dnRate, LaserRate upRate)
{
    int i = 0;
    StatsCntOne phyStats[BAS_EPON_PHY_STATS_NUM];

    memset(phyStats,0,sizeof(phyStats));
    for (i = 0; i < BAS_EPON_PHY_STATS_NUM; i++)
    {
        phyStats[i].statsId = mapBasPhyStatsToStatsId[i];
    }

    if (dnRate == LaserRate10G)
    {
#ifdef CONFIG_EPON_10G_SUPPORT
        U8 xpcs32DnStatsNum = RX_10G_PHY_64_66B_DEC_ERR - RX_10G_PHY_TOTAL_FEC_CW + 1;
        U8 xifDnStatsNum = RX_10G_PHY_TOTAL_BYTES - RX_10G_PHY_TOTAL_FRMS + 1;

        if (eponStack_CtlXpcs40StatsGet(&phyStats[RX_10G_PHY_FEC_CORR_CNT], 1) != 0)
        {
            BAS_LOG_ERROR(("Get epon xpcs40 dn stats failed!"));
            goto err_exit;
        }
#endif
        stats->basPhyStats[RX_10G_PHY_FEC_CORR_CNT] = phyStats[RX_10G_PHY_FEC_CORR_CNT].statsVal;

#ifdef CONFIG_EPON_10G_SUPPORT
        if (eponStack_CtlXpcs32StatsGet(&phyStats[RX_10G_PHY_TOTAL_FEC_CW], xpcs32DnStatsNum) != 0)
        {
            BAS_LOG_ERROR(("Get epon xpcs32 dn stats failed!"));
            goto err_exit;
        }
#endif
        for (i = RX_10G_PHY_TOTAL_FEC_CW; i <= RX_10G_PHY_64_66B_DEC_ERR; i++)
        {
            stats->basPhyStats[i] = phyStats[i].statsVal;
        }

#ifdef CONFIG_EPON_10G_SUPPORT
        if (eponStack_CtlXifStatsGet(&phyStats[RX_10G_PHY_TOTAL_FRMS], xifDnStatsNum) != 0)
        {
            BAS_LOG_ERROR(("Get epon xif dn stats failed!"));
            goto err_exit;
        }
#endif
        for (i = RX_10G_PHY_TOTAL_FRMS; i <= RX_10G_PHY_TOTAL_BYTES; i++)
        {
            stats->basPhyStats[i] = phyStats[i].statsVal;
        }
    }
    else if(dnRate == LaserRate1G || dnRate == LaserRate2G)
    {
        U8 lifDnStatsNum = RX_1G_PHY_LINE_CODE_ERR - RX_1G_PHY_GOOD_FRMS + 1;

        if (eponStack_CtlLifStatsGet(&phyStats[RX_1G_PHY_GOOD_FRMS], lifDnStatsNum) != 0)
        {
            BAS_LOG_ERROR(("Get epon lif dn stats failed!"));
            goto err_exit;
        }

        for (i = RX_1G_PHY_GOOD_FRMS; i <= RX_1G_PHY_LINE_CODE_ERR; i++)
        {
            stats->basPhyStats[i] = phyStats[i].statsVal;
        }
    }
    else
    {
    }


    if (upRate == LaserRate10G)
    {
#ifdef CONFIG_EPON_10G_SUPPORT
        U8 xifUpStatsNum = TX_10G_PHY_OVERSIZE_FRMS - TX_10G_PHY_DATA_FRMS + 1;

        if (eponStack_CtlXifStatsGet(&phyStats[TX_10G_PHY_DATA_FRMS], xifUpStatsNum) != 0)
        {
            BAS_LOG_ERROR(("Get epon xif up stats failed!"));
            goto err_exit;
        }
#endif
        for (i = TX_10G_PHY_DATA_FRMS; i <= TX_10G_PHY_OVERSIZE_FRMS; i++)
        {
            stats->basPhyStats[i] = phyStats[i].statsVal;
        }
    }
    else if(upRate == LaserRate1G || upRate == LaserRate2G)
    {
        U8 lifUpStatsNum = TX_1G_PHY_REPORT_FRMS - TX_1G_PHY_FRMS + 1;

        if (eponStack_CtlLifStatsGet(&phyStats[TX_1G_PHY_FRMS], lifUpStatsNum) != 0)
        {
            BAS_LOG_ERROR(("Get epon lif up stats failed!"));
            goto err_exit;
        }

        for (i = TX_1G_PHY_FRMS; i <= TX_1G_PHY_REPORT_FRMS; i++)
        {
            stats->basPhyStats[i] = phyStats[i].statsVal;
        }
    }
    else
    {
    }

    return 0;

err_exit:
    return -1;

}


int bas_epon_get_pon_stats(BasEponPonStats_t *stats)
{
    int i = 0;
    StatsCntOne ponStat[BAS_EPON_PON_STATS_NUM];

    memset(ponStat,0,sizeof(ponStat));

    for (i = 0; i < BAS_EPON_PON_STATS_NUM; i++)
    {
        ponStat[i].statsId = mapBasPonStatsToStatsId[i];
    }

    if (eponStack_CtlPonStatsGet(ponStat, BAS_EPON_PON_STATS_NUM) != 0)
    {
        BAS_LOG_ERROR(("Get epon pon stats failed!"));
        goto err_exit;
    }

    for (i = 0; i < BAS_EPON_PON_STATS_NUM; i++)
    {
        stats->basPonStats[i] = ponStat[i].statsVal;
    }

    return 0;

err_exit:
    return -1;

}


static int bas_epon_get_link_stats(BasEponLinkStats_t *stats, U8 links)
{
    int i = 0;
    int linkIndex = 0;
    StatsCntOne linkStat[BAS_EPON_LINK_STATS_NUM];

    for (linkIndex = 0; linkIndex < links; linkIndex++)
    {
        memset(linkStat,0,sizeof(linkStat));

        for (i = 0; i < BAS_EPON_LINK_STATS_NUM; i++)
        {
            linkStat[i].statsId = mapBasLinkStatsToStatsId[i];
        }

        if (eponStack_CtlLinkStatsGet(linkIndex, linkStat, BAS_EPON_LINK_STATS_NUM) != 0)
        {
            BAS_LOG_ERROR(("Get epon link-%u stats failed!", linkIndex));
            goto err_exit;
        }

        for (i = 0; i < BAS_EPON_LINK_STATS_NUM; i++)
        {
             stats->basLinkStats[linkIndex][i] = linkStat[i].statsVal;
        }
    }

    return 0;

err_exit:
    return -1;

}


int epon_status_telemetry_get_data(BAS_ObjectHandle status)
{
    int i = 0;
    int rc = 0;
    BasEponStatus_t      eponBasicStatus;
    BasTrxStatus_t       trxStatus;
    BasAllLinkStatus_t   allLinkStatus;
    BAS_ArrayHandle      arrayLink        = NULL;
    BAS_ObjectHandle     objectLlid      = NULL;

    memset(&eponBasicStatus, 0, sizeof(eponBasicStatus));
    rc = bas_epon_get_basic_status(&eponBasicStatus);
    CHECK_ERROR_GOTO("Unable to get epon basic status", rc, skipEponBasicStatus);
    BAS_Object_AddString(status, "linkType", eponBasicStatus.linkType);
    BAS_Object_AddString(status, "onuMac", eponBasicStatus.onuMac);
    BAS_Object_AddString(status, "oamMode", eponBasicStatus.oamMode);
    BAS_Object_AddUint32(status, "maxLinks", eponBasicStatus.maxLinks);
    BAS_Object_AddUint32(status, "regLinks", eponBasicStatus.regLinks);

skipEponBasicStatus:

    memset(&trxStatus, 0, sizeof(trxStatus));
    rc = bas_epon_get_transceiver_status(&trxStatus);
    CHECK_ERROR_GOTO("Unable to get transceiver status", rc, skipTrxStatus);
    BAS_Object_AddString(status, "type", trxStatus.type );
    BAS_Object_AddString(status, "vendorName", trxStatus.vn );
    BAS_Object_AddString(status, "partNumber", trxStatus.pn );
    BAS_Object_AddString(status, "vendorRev", trxStatus.rev );
    BAS_Object_AddDouble(status, "temperatureCelsius", trxStatus.temp );
    BAS_Object_AddDouble(status, "txPowerdBm", trxStatus.txPwr );
    BAS_Object_AddDouble(status, "rxPowerdBm", trxStatus.rxPwr );
    BAS_Object_AddDouble(status, "voltageV", trxStatus.voltage );
    BAS_Object_AddDouble(status, "biasCurrentmA", trxStatus.bCurrent );

skipTrxStatus:

    memset(&allLinkStatus, 0, sizeof(allLinkStatus));
    rc = bas_get_epon_all_link_status(&allLinkStatus, eponBasicStatus.maxLinks, eponBasicStatus.regLinks);
    CHECK_ERROR_GOTO("Unable to get link status", rc, skipLinkStatus);

    arrayLink = BAS_Object_AddArray( status, "llidStatus" );
    CHECK_PTR_GOTO( arrayLink, skipLinkStatus );

    for (i = 0; i < eponBasicStatus.maxLinks; i++)
    {
        objectLlid = BAS_Array_AddObject(arrayLink);
        if (objectLlid == NULL)
        {
            continue;
        }

        BAS_Object_AddString(objectLlid, "llid", allLinkStatus.linkStatus[i].llid);
        BAS_Object_AddString(objectLlid, "registerStatus", allLinkStatus.linkStatus[i].regState);
        BAS_Object_AddString(objectLlid, "provisionStatus", allLinkStatus.linkStatus[i].provisionStatus);
    }

skipLinkStatus:

    return(rc);
}


int epon_stats_telemetry_get_data(BAS_ObjectHandle stats)
{
    int i               = 0;
    int rc              = 0;
    int link            = 0;
    U8 upRate           = 0;
    U8 dnRate           = 0;
    U8  maxLinks        = 0;
    U8  registeredLinks = 0;
    U16 phyllid         = 0;
    char                 llidStr[8];
    char                 linkSpeed[8];
    EponCfgParam         eponCfgValue;
    initData_t           initEponData;
    BasTrxStatus_t       trxStatus;
    BasEponPhyStats_t    phyStats;
    BasEponPonStats_t    ponStats;
    BasEponLinkStats_t   linkStats;
    BAS_ArrayHandle      arrayLink       = NULL;
    BAS_ObjectHandle     objectLlid      = NULL;

    /* initData */
    memset(&initEponData, 0, sizeof(initEponData));
    rc = epon_get_initData(&initEponData);
    (rc != 0) ? rc = TELEMETRY_RET_WARNING : rc; /* just warning */
    CHECK_ERROR_GOTO("Unable to get epon initData", rc, skipEponInitData);
    BAS_Object_AddDouble(stats, "initTrxRxPowerdBm", initEponData.optTrx_rxPwr);

skipEponInitData:

    memset(&trxStatus, 0, sizeof(trxStatus));
    rc = bas_epon_get_transceiver_status(&trxStatus);
    CHECK_ERROR_GOTO("Unable to get stats transceiver status", rc, skipStatsTrxStatus);
    BAS_Object_AddDouble(stats, "temperatureCelsius", trxStatus.temp );
    BAS_Object_AddDouble(stats, "txPowerdBm", trxStatus.txPwr );
    BAS_Object_AddDouble(stats, "rxPowerdBm", trxStatus.rxPwr );
    BAS_Object_AddDouble(stats, "voltageV", trxStatus.voltage );
    BAS_Object_AddDouble(stats, "biasCurrentmA", trxStatus.bCurrent );

skipStatsTrxStatus:

    memset(&eponCfgValue, 0, sizeof(eponCfgValue));
    eponCfgValue.index = EponCfgItemPortUpRate;
    if (eponStack_CtlCfgEponCfg(EponGetOpe, &eponCfgValue) != 0)
    {
        BAS_LOG_ERROR(("Get epon up rate cfg failed!"));
        goto skipEponPhyStats;
    }
    upRate = eponCfgValue.eponparm.upRate;

    memset(&eponCfgValue, 0, sizeof(eponCfgValue));
    eponCfgValue.index = EponCfgItemPortDnRate;
    if (eponStack_CtlCfgEponCfg(EponGetOpe, &eponCfgValue) != 0)
    {
        BAS_LOG_ERROR(("Get epon dn rate cfg failed!"));
        goto skipEponPhyStats;
    }
    dnRate = eponCfgValue.eponparm.dnRate;

    memset(&linkSpeed, 0, sizeof(linkSpeed));
    snprintf(linkSpeed, sizeof(linkSpeed), "%s_%s", rateTable[dnRate], rateTable[upRate]);
    BAS_Object_AddString(stats, "linkSpeed", linkSpeed);

    memset(&phyStats, 0, sizeof(phyStats));
    rc = bas_epon_get_phy_stats(&phyStats, dnRate, upRate);
    CHECK_ERROR_GOTO("Unable to get epon phy stats", rc, skipEponPhyStats);

    if (dnRate == LaserRate10G)
    {
        for (i = RX_10G_PHY_FEC_CORR_CNT; i <= RX_10G_PHY_TOTAL_BYTES; i++)
        {
            BAS_Object_AddUint64(stats, basPhyStatsName[i], phyStats.basPhyStats[i]);
        }
        
    }
    else if(dnRate == LaserRate1G || dnRate == LaserRate2G)
    {
        for (i = RX_1G_PHY_GOOD_FRMS; i <= RX_1G_PHY_LINE_CODE_ERR; i++)
        {
            BAS_Object_AddUint64(stats, basPhyStatsName[i], phyStats.basPhyStats[i]);
        }
    }
    else
    {
    }

    if (upRate == LaserRate10G)
    {
        for (i = TX_10G_PHY_DATA_FRMS; i <= TX_10G_PHY_OVERSIZE_FRMS; i++)
        {
            BAS_Object_AddUint64(stats, basPhyStatsName[i], phyStats.basPhyStats[i]);
        }
        
    }
    else if(upRate == LaserRate1G || upRate == LaserRate2G)
    {
        for (i = TX_1G_PHY_FRMS; i <= TX_1G_PHY_REPORT_FRMS; i++)
        {
            BAS_Object_AddUint64(stats, basPhyStatsName[i], phyStats.basPhyStats[i]);
        }
    }
    else
    {
    }

skipEponPhyStats:
    memset(&ponStats, 0, sizeof(ponStats));
    rc = bas_epon_get_pon_stats(&ponStats);
    CHECK_ERROR_GOTO("Unable to get epon pon stats", rc, skipEponPonStats);

    for (i = RX_PON_TOTAL_FRMS; i < BAS_EPON_PON_STATS_NUM; i++)
    {
        BAS_Object_AddUint64(stats, basPonStatsName[i], ponStats.basPonStats[i]);
    }

skipEponPonStats:
    rc = eponStack_CfgLinkNum(EponGetOpe, &maxLinks, &registeredLinks);
    CHECK_ERROR_GOTO("Unable to get epon links", rc, skipEponLinkStats);

    memset(&linkStats, 0, sizeof(linkStats));

    arrayLink = BAS_Object_AddArray( stats, "llidInstances" );
    CHECK_PTR_GOTO( arrayLink, skipEponLinkStats );

    rc = bas_epon_get_link_stats(&linkStats, maxLinks);
    CHECK_ERROR_GOTO("Unable to get epon link stats", rc, skipEponLinkStats);

    for (link = 0; link < maxLinks; link++)
    {
        objectLlid = BAS_Array_AddObject(arrayLink);
        if (objectLlid == NULL)
        {
            continue;
        }

        if (eponStack_CtlGetLLID(link ,&phyllid) != BCMRET_SUCCESS)
        {
            BAS_LOG_ERROR(("bas epon get llid failed!"));
            continue;
        }

        memset(llidStr, 0, sizeof(llidStr));
        snprintf(llidStr, sizeof(llidStr), "%04x", phyllid);
        BAS_Object_AddString(objectLlid, "llid", llidStr);

        for (i = RX_LINK_TOTAL_FRMS; i < BAS_EPON_LINK_STATS_NUM; i++)
        {
            BAS_Object_AddUint64(objectLlid, basLinkStatsName[i], linkStats.basLinkStats[link][i]);
        }
    }
    
skipEponLinkStats:

    return(rc);
}


