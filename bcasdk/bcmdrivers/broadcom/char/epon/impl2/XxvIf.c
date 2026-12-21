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

/*
 * This file includes both XXV IF and XXV PCS0 module functions.
 */

#include "XxvIf.h"
#include "Laser.h"
#include "XxvEponMac.h"
#include "drv_xxv_onu_wan_pcs0_ag.h"
#include "drv_xxv_onu_wan_xxvif_ag.h"
#include "drv_xxv_onu_wan_mprs0_ag.h"
#include "drv_xxv_onu_array_ag.h"
#include "bcm_epon_common.h"

#define XxvIfDefSpCnt10g           0x0063
#define XxvIfDefSpCnt25g           0x001b
#define XxvPcs0DefRxDscramSeed0    0xd9fa76bb
#define XxvPcs0DefRxDscramSeed1    0x2919a3af
#define XxvPcs0DefMaxLdpcLatency   0x0521
#define XxvPcs0DefSyncCntSp1       0x0003
#define XxvPcs0DefSyncCntSp2       0x0001
#define XxvPcs0DefCmSyncPattern    0x0196
#define XxvPcs0DefCmHammingDist    0
#define XxvPcs0DefCmMatchTarget    0x02
#define XxvPcs0DefEbd              0xcacacaca
#define XxvPcs0DefEbdInv           0
#define XxvPcs0DefEbd9             1
#define XxvPcs0DefLdpcFrmHdr       0x0196
#define XxvPcs0DefOutLatency       0x80
#define XxvPcs0DefEbdCnt           0x0003
#define XxvPcs0DefSp3Cnt           0x0001
#define XxvIfDefXpnXmtOffset       0x0040
#define XxvIfDefTsFullUpdThr       0x0000
#define XxvIfDefTsUpdPer           0x00f0
#define XxvIfDefExtraIpg           0
#define XxvPcs0DefLaserOffDly      0x0411
#define XxvPcs0DefLaserOnDly       0x0411
#define XxvMprs0DefTxRdOffsetOnu   0x70
#define XxvMprs0DefTxRdOffset0     0x30
#define XxvMprs0DefMpcpRxAdj0      0x04

#define XxvIfLlidEn                0x00010000UL
#define XxvIfLlidCount             32

#define XxvIfEncryptZeroOverhead      0x00
#define XxvIfEncryptReserved          0x01
#define XxvIfEncrypt8021AE            0x02
#define XxvIfEncryptTripleChurn       0x03
#define XxvIfEncryptDisable           0x00
#define XxvIfEncryptRxEnable	      0x1
#define XxvIfEncryptTxEnable          (0x1<<9)
#define XxvIfEncryptKeyIdxShift	      8

typedef enum
{
    XxvIfDpRamSelRxKey = 0,
    XxvIfDpRamSelTxKey = 2,
    XxvIfDpRamSelRxIV = 4,
    XxvIfDpRamSelTxIV = 5
} XxvIfDpRamSel;

#define XxvIfDpRamRd 0
#define XxvIfDpRamWr 1

typedef bdmf_error_t (*xxvif_stat_cb)(uint32_t *stats);

static xxvif_stat_cb xxvif_stat_get[XxvIfStatCount] =
{
    ag_drv_wan_xxvif_pmc_frame_rx_cnt_get,
    ag_drv_wan_xxvif_pmc_byte_rx_cnt_get,
    ag_drv_wan_xxvif_pmc_crc8_err_rx_cnt_get,
    ag_drv_wan_xxvif_xpn_data_frm_cnt_get,
    ag_drv_wan_xxvif_xpn_data_byte_cnt_get,
    ag_drv_wan_xxvif_xpn_mpcp_frm_cnt_get,
    ag_drv_wan_xxvif_xpn_oam_frm_cnt_get,
    ag_drv_wan_xxvif_xpn_oam_byte_cnt_get,
    ag_drv_wan_xxvif_sec_abort_frm_cnt_get
};

static DEFINE_SPINLOCK(xxvIf_spinlock);

////////////////////////////////////////////////////////////////////////////////
/// \brief Waits for data port to be available
///
/// \param None
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void DpWait(void)
{
    bdmf_boolean dataportbusy = 1;
    uint8_t portselect = 0;
    uint8_t portopcode = 0;
    uint16_t portaddress = 0;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    do
    {
        drv_error += ag_drv_wan_xxvif_port_command_get(&dataportbusy, &portselect, &portopcode, &portaddress);
    } while (dataportbusy && (drv_error == BDMF_ERR_OK));

} // DpWait

////////////////////////////////////////////////////////////////////////////////
/// \brief Writes a value to the data port
///
/// Checks for data port busy, issues write command
///
/// \param ramSel   RAM to write
/// \param addr     Data port address to write
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void DpWrite(XxvIfDpRamSel ramSel, U16 addr)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;

    // wait for dp to be ready
    DpWait();
    drv_error = ag_drv_wan_xxvif_port_command_set(0, ramSel, XxvIfDpRamWr, addr);
    // wait again to be sure command had been taken
    DpWait();
} // DpWrite

/*////////////////////////////////////////////////////////////////////////////////
/// \brief Reads a value from the data port
///
/// Checks for data port busy, issues write command
///
/// \param ramSel   RAM to ream from
/// \param addr     Data port address to write
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static
void DpRead (XxvIfDpRamSel ramSel, U16 addr)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;

    // wait for dp to be ready
    DpWait();
    drv_error = ag_drv_wan_xxvif_port_command_set(0, ramSel, XxvIfDpRamRd, addr);
    // wait again for dp to be ready
    DpWait();
} // DpRead*/

////////////////////////////////////////////////////////////////////////////////
/// \brief Get XXV PCS0 RX interrupt status
///
/// \param rx_int_stat     RX interrupt status
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvPcsRxInrpStatGet(wan_pcs0_xxv_pcs_rx_int *rx_int_stat)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    drv_error += ag_drv_wan_pcs0_xxv_pcs_rx_int_get(rx_int_stat);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Get XXV PCS0 TX interrupt status
///
/// \param tx_int_stat     TX interrupt status
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvPcsTxInrpStatusGet(wan_pcs0_xxv_pcs_tx_interupt *tx_int_stat)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    drv_error += ag_drv_wan_pcs0_xxv_pcs_tx_interupt_get(tx_int_stat);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief  Does the XXV PCS0 have code word lock?
///
/// \return
/// TRUE if XXV PCS0 has code word lock, FALSE otherwise
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL XxvPcsLocked(void)
{
    BOOL lock;
    wan_pcs0_xxv_pcs_rx_int rx_int;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    // clear the loss interrupt before reading
    memset((void *)&rx_int, 0, sizeof(wan_pcs0_xxv_pcs_rx_int));
    rx_int.int_frmr_lock_cm = 1;
    drv_error += ag_drv_wan_pcs0_xxv_pcs_rx_int_set(&rx_int);
#if defined(CONFIG_BCM968850)
    mdelay(1);
#endif
    drv_error += ag_drv_wan_pcs0_xxv_pcs_rx_int_get(&rx_int);

    // we are locked if the lock interrupt has triggered or not
    lock = rx_int.int_frmr_lock_cm ? TRUE : FALSE;

    // clear the Lock interrupt after reading to prepare for next check
    if (lock)
    {
        memset((void *)&rx_int, 0, sizeof(wan_pcs0_xxv_pcs_rx_int));
        rx_int.int_frmr_lock_cm = 1;
        drv_error += ag_drv_wan_pcs0_xxv_pcs_rx_int_set(&rx_int);
    }

    return lock;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief  Disable XXV PCS0 RX framer
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvPcsRxDisable(void)
{
    bdmf_boolean cfgCmPersistFailDis;
    bdmf_boolean cfgRx10gLoopbackMode;
    bdmf_boolean cfgRxUseCmFramer;
    bdmf_boolean cfgRxDiffDec;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_wan_pcs0_xxv_pcs_rx_common_frmr_ctrl_get(&cfgCmPersistFailDis, &cfgRx10gLoopbackMode,
                                                                 &cfgRxUseCmFramer, &cfgRxDiffDec);
    cfgRxUseCmFramer = 0;
    drv_error += ag_drv_wan_pcs0_xxv_pcs_rx_common_frmr_ctrl_set(cfgCmPersistFailDis, cfgRx10gLoopbackMode,
                                                                 cfgRxUseCmFramer, cfgRxDiffDec);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief  Enable XXV PCS0 RX framer
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvPcsRxEnable(void)
{
    bdmf_boolean cfgCmPersistFailDis;
    bdmf_boolean cfgRx10gLoopbackMode;
    bdmf_boolean cfgRxUseCmFramer;
    bdmf_boolean cfgRxDiffDec;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_wan_pcs0_xxv_pcs_rx_common_frmr_ctrl_get(&cfgCmPersistFailDis, &cfgRx10gLoopbackMode,
                                                                 &cfgRxUseCmFramer, &cfgRxDiffDec);
    cfgRxUseCmFramer = 1;
    drv_error += ag_drv_wan_pcs0_xxv_pcs_rx_common_frmr_ctrl_set(cfgCmPersistFailDis, cfgRx10gLoopbackMode,
                                                                 cfgRxUseCmFramer, cfgRxDiffDec);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Reads XXV IF statistic
///
/// \param statistic to read
///
/// \return
/// statistic value
////////////////////////////////////////////////////////////////////////////////
// extern
U32 XxvIfReadStat(XxvIfStatId statId)
{
    U32 stats = 0;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    if (statId < XxvIfStatCount)
    {
        drv_error = xxvif_stat_get[statId](&stats);
    }

    return stats;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief  Set/Clear encryption for a given link/key
///
/// \param mode security decrytion mode
/// \param direction direction of interest
/// \param link link of interest
/// \param keyIdx index of the key
/// \param key pointer to the key to set or NULL if encryption is disabled
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvIfKeySet (EncryptMode mode,
                  Direction direction,
                  LinkIndex link,
                  U8 keyIdx,
                  U32 const BULK *key,
                  const U32 BULK* sci,
                  U8 tci,
                  U32 pn)
{
    // Translation table
    wan_xxvif_ctl ctl;
    bdmf_error_t drv_error = BDMF_ERR_OK;
    U8 modeE2ITab[EncryptModeMax] = {XxvIfEncryptDisable,      // EncryptModeDisable
                                     XxvIfEncryptZeroOverhead, // EncryptModeAes
                                     XxvIfEncryptZeroOverhead, // EncryptModeZoh
                                     XxvIfEncryptTripleChurn,  // EncryptModeTripleChurn
                                     XxvIfEncrypt8021AE};      // EncryptMode8021AE
    U8 xxvIfMode = modeE2ITab[mode];

    spin_lock_bh(&xxvIf_spinlock);

    // If mode is set to disable, we clear the entry in the table
    if (mode == EncryptModeDisable)
    {
        drv_error += ag_drv_wan_xxvif_port_data_set(7, 0);
    }
    else
    {
        memset((void *)&ctl, 0, sizeof(wan_xxvif_ctl));
        drv_error += ag_drv_wan_xxvif_ctl_get(&ctl);

        // Set (or re-set) the global encryption scheme
        if (direction == Upstream)
        {
            ctl.txencrypten = 1;
            ctl.txencryptmode = xxvIfMode;
        }
        else
        {
            ctl.rxencrypten = 1;
            ctl.rxencryptmode = xxvIfMode;
        }
        drv_error += ag_drv_wan_xxvif_ctl_set(&ctl);

        if (mode == EncryptModeTripleChurn)
        {
            drv_error += ag_drv_wan_xxvif_port_data_set(0, key[0]);
            drv_error += ag_drv_wan_xxvif_port_data_set(1, key[1]);
            drv_error += ag_drv_wan_xxvif_port_data_set(2, key[2]);
            drv_error +=
                ag_drv_wan_xxvif_port_data_set(7, XxvIfEncryptRxEnable | (keyIdx << XxvIfEncryptKeyIdxShift));
        }
        else
        {
            U32 port7Input = 0;
            // load key words in reverse order
            /* support 128 bits now, extend it to 256 bits ? */
            drv_error += ag_drv_wan_xxvif_port_data_set(0, key[3]);
            drv_error += ag_drv_wan_xxvif_port_data_set(1, key[2]);
            drv_error += ag_drv_wan_xxvif_port_data_set(2, key[1]);
            drv_error += ag_drv_wan_xxvif_port_data_set(3, key[0]);

            if ((mode == EncryptModeZoh) || (mode == EncryptMode8021AE))
            {
                // load SCI words in reverse order
                drv_error += ag_drv_wan_xxvif_port_data_set(4, sci[1]);
                drv_error += ag_drv_wan_xxvif_port_data_set(5, sci[0]);
            }

            if (direction == Upstream)
            {
                port7Input |= ((mode == EncryptMode8021AE) ? tci : 0) | XxvIfEncryptTxEnable |
                              (keyIdx << XxvIfEncryptKeyIdxShift);
            }
            else
            {
                port7Input = XxvIfEncryptRxEnable;
            }

            drv_error += ag_drv_wan_xxvif_port_data_set(7, port7Input);
        }
    }

    // Send the command to data port
    if (direction == Upstream)
    {
        DpWrite(XxvIfDpRamSelTxKey, link);
    }
    else
    {
        DpWrite(XxvIfDpRamSelRxKey, (link << 1) + keyIdx);
    }

    spin_unlock_bh(&xxvIf_spinlock);
} // XxvIfKeySet

////////////////////////////////////////////////////////////////////////////////
/// \brief Get the current security enable status for link
///
/// This function gets the security enable status for link
///
/// \param  None
///
/// \return
/// the current security encrypt enable status
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL XxvIfEncryptEnGet(LinkIndex link, Direction dir)
{
    bdmf_boolean enEncrypt;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    if (dir == Dnstream)
    {
        drv_error += ag_drv_wan_xxvif_secrx_encrypt_get(link, &enEncrypt);
    }
    else
    {
        drv_error += ag_drv_wan_xxvif_sectx_encrypt_get(link, &enEncrypt);
    }

    return enEncrypt;
} // XxvIfEncryptEnGet

////////////////////////////////////////////////////////////////////////////////
/// \brief Get the current security key for a link
///
/// This function gets the active key for a given link.  It is used to detect a
/// key switch over.
///
/// \param  link Link index to check
///
/// \return
/// Active security key index
////////////////////////////////////////////////////////////////////////////////
// extern
BOOL XxvIfKeyInUse(LinkIndex link, Direction dir)
{
    bdmf_boolean keyStat;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    if (dir == Upstream)
    {
        drv_error += ag_drv_wan_xxvif_sectx_keynum_get(link, &keyStat);
    }
    else
    {
        drv_error += ag_drv_wan_xxvif_secrx_keynum_get(link, &keyStat);
    }

    return keyStat;
} // XxvIfKeyInUse

////////////////////////////////////////////////////////////////////////////////
/// XxvIfEncryptUpDisable - Disable upstream encryption global configuration
///
// Parameters:
/// \none
///
/// \return
/// none
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvIfEncryptUpDisable(void)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    wan_xxvif_ctl ctl;

    memset((void *)&ctl, 0, sizeof(wan_xxvif_ctl));
    drv_error += ag_drv_wan_xxvif_ctl_get(&ctl);
    ctl.txencrypten = 0;
    ctl.txencryptmode = XxvIfEncryptDisable;
    drv_error += ag_drv_wan_xxvif_ctl_set(&ctl);
} // XxvIfEncryptUpDisable

////////////////////////////////////////////////////////////////////////////////
/// \brief Delete physical LLID value associated with a link
///
/// Logical links are numbered from 0; the packet preamble has a 16-bit
///
/// \param link     Logical link number
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvIfDeleteLink(LinkIndex link)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_wan_xxvif_llid_set(link, 0);
} // XxvIfDeleteLink

////////////////////////////////////////////////////////////////////////////////
/// \brief sets physical LLID value associated with a link
///
/// Logical links are numbered from 0; the packet preamble has a 16-bit
/// LLID value within it that is not necessarily the same.
///
/// \param link     Logical link number
/// \param phy      Physical LLID value for this link
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvIfCreateLink(LinkIndex link, PhyLlid phy)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    U32 cfgonullid = (U32)phy | XxvIfLlidEn;

    drv_error += ag_drv_wan_xxvif_llid_set(link, cfgonullid);
} // XxvIfCreateLink

////////////////////////////////////////////////////////////////////////////////
/// \brief Return a PhyLlid associated to a link index
///
/// \param link     Logical link number
///
/// \return Physical Llid
////////////////////////////////////////////////////////////////////////////////
// extern
PhyLlid XxvIfGetPhyLlid(LinkIndex link)
{
    MultiByte32 val;
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_wan_xxvif_llid_get(link, &val.u32);

    return (PhyLlid)(val.words.lsw.u16);
} // XxvIfGetPhyLlid

////////////////////////////////////////////////////////////////////////////////
/// \brief  Return a link index associated to a phy llid
///
/// \param phy     Phy LLID
///
/// \return Link index
////////////////////////////////////////////////////////////////////////////////
// extern
LinkIndex XxvIfPhyLlidToIndex(PhyLlid phy)
{
    LinkIndex result = 0;

    while ((result < XxvIfLlidCount) && (XxvIfGetPhyLlid(result) != phy))
    {
        ++result;
    }

    return result;
} // XxvIfPhyLlidToIndex

////////////////////////////////////////////////////////////////////////////////
/// \brief Get XXV IF interrupt status
///
/// \param int_status     Interrupt status
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvIfInrpStatusGet(wan_xxvif_int_status *int_status)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_wan_xxvif_int_status_get(int_status);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Set XXV IF interrupt mask
///
/// \param int_mask     Interrupt mask
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvIfInrpMaskSet(const wan_xxvif_int_mask *int_mask)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;

    drv_error += ag_drv_wan_xxvif_int_mask_set(int_mask);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Set XXV IF Transport time
///
/// \param time Transport time
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvIfTransportTimeSet(U32 time)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    drv_error += ag_drv_wan_xxvif_transport_time_set(time);
} // XxvIfTransportTimeSet

////////////////////////////////////////////////////////////////////////////////
/// \brief Get XXV IF MPCP time
///
/// \return MPCP time
////////////////////////////////////////////////////////////////////////////////
// extern
U32 XxvIfMpcpTimeGet(void)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    U32 curmpcpts;

    drv_error += ag_drv_wan_xxvif_mpcp_time_get(&curmpcpts);
    return curmpcpts;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief  Plid used to consctruct SCI for encryption
///
/// \param  llid              PLID value
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvIfPlidSciSet(PhyLlid llid)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    drv_error += ag_drv_wan_xxvif_plid_set(llid);
}

////////////////////////////////////////////////////////////////////////////////
/// \brief  Initialize XXV IF and XXV PCS0 module
///
/// \param  upRate              Upstream laser rate
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
// extern
void XxvIfInit(LaserRate upRate)
{
    bdmf_error_t drv_error = BDMF_ERR_OK;
    int check_loop_cnt = 0;
    wan_xxvif_ctl xxvIfCtl = {0};
    wan_xxvif_sec_ctl xxvIfSecCtl = {0};
    wan_pcs0_xxv_pcs_tx_ctl xxvPcs0TxCtl;
    wan_pcs0_xxv_pcs_rx_bm_frmr_ctrl xxvPcs0RxBmFrmrCtrl;
    bdmf_boolean cfgLegacySob;
    uint16_t cfgOutLatency;
    uint16_t cfgInLatency;
    uint16_t cfgspcnt;
    bdmf_boolean xxvPcs0RxCommonRstn;
    bdmf_boolean xxvPcs0TxRstn;
    bdmf_boolean xxvPcs0RxAeRstn;
    bdmf_boolean xxvPcs0RxRstn;
    wan_mprs0_xxv_mprs_control xxvMprsControl = {0};
    wan_mprs0_xxv_mprs_rx_fifo_ctl xxvMprsRxFifoCtl = {0};

    XxvTopClearReset(XXV_TOP_PBI_RESET_PCS0, TRUE);
    XxvTopClearReset(XXV_TOP_PBI_RESET_MPRS0, TRUE);
    XxvTopClearReset(XXV_TOP_PBI_RESET_XXV_IF, TRUE);
    mdelay(20);

    /* bring all parts of xxv pcs0 into reset */
    drv_error += ag_drv_wan_pcs0_xxv_pcs_soft_reset_set(FALSE, FALSE, FALSE, FALSE);

    /* set xxv mprs */
    xxvMprsControl.cfgencrc8bitflip = TRUE;
    xxvMprsControl.cfg_en_fec_onu = TRUE;
    xxvMprsControl.cfg_en_fec_0 = TRUE;
    xxvMprsControl.xxv_mprs_ram_rst_n = TRUE;
    xxvMprsControl.xxv_mprs_rx_rst_n_onu = TRUE;
    xxvMprsControl.xxv_mprs_tx_rst_n_onu = TRUE;
    drv_error += ag_drv_wan_mprs0_xxv_mprs_control_set(&xxvMprsControl);

    do
    {
        mdelay(10);
        drv_error += ag_drv_wan_mprs0_xxv_mprs_control_get(&xxvMprsControl);
        check_loop_cnt++;
    } while ((check_loop_cnt < 100) && (xxvMprsControl.xxv_not_ready == 1));

    if (xxvMprsControl.xxv_not_ready == 1)
    {
        printk("xxv mprs ram not ready yet after %d times check \n", check_loop_cnt);
    }

    drv_error += ag_drv_wan_mprs0_xxv_mprs_tx_fifo_ctl_set(XxvMprs0DefTxRdOffsetOnu, XxvMprs0DefTxRdOffset0);
    /* question: do we need to bypass mprs onu also */
    xxvMprsRxFifoCtl.cfg_mprs_rx_bypass_0 = TRUE;
    xxvMprsRxFifoCtl.cfg_mpcp_rx_adj_0 = XxvMprs0DefMpcpRxAdj0;
    drv_error += ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_set(&xxvMprsRxFifoCtl);

    /* set xxv if */
    cfgspcnt = (upRate == LaserRate10G) ? XxvIfDefSpCnt10g : XxvIfDefSpCnt25g;
    drv_error += ag_drv_wan_xxvif_tx_sp_set(cfgspcnt);

    /*bring ram of xxv if out of reset*/
    check_loop_cnt = 0;
    xxvIfCtl.cfgencrc8bitflip = TRUE;
    xxvIfCtl.cfgtxfcs2bmode = TRUE;
    xxvIfCtl.cfgenponpreamble = TRUE;
    xxvIfCtl.cfgfecen = TRUE;
    xxvIfCtl.xxvifdtportrstn = TRUE;
    drv_error += ag_drv_wan_xxvif_ctl_set(&xxvIfCtl);

    do
    {
        mdelay(10);
        drv_error += ag_drv_wan_xxvif_ctl_get(&xxvIfCtl);
        check_loop_cnt++;
    } while ((check_loop_cnt < 100) && (xxvIfCtl.xxvifnotrdy == 1));

    if (xxvIfCtl.xxvifnotrdy == 1)
    {
        printk("xxvif ram not ready yet after %d times check \n", check_loop_cnt);
    }

    drv_error += ag_drv_wan_xxvif_xpn_xmt_offset_set(TRUE, XxvIfDefXpnXmtOffset);
    drv_error += ag_drv_wan_xxvif_ts_update_set(XxvIfDefTsFullUpdThr, XxvIfDefTsUpdPer);
    drv_error += ag_drv_wan_xxvif_pmctx_ctl_set(FALSE, FALSE, FALSE);
    drv_error += ag_drv_wan_xxvif_extra_ipg_set(XxvIfDefExtraIpg);

    xxvIfSecCtl.cfgenzeroohmpcpcorrect = TRUE;
    xxvIfSecCtl.cfgsecrxenshortlen = TRUE;
    xxvIfSecCtl.cfgenaereplayprct = TRUE;
    drv_error += ag_drv_wan_xxvif_sec_ctl_set(&xxvIfSecCtl);

    /* bring rx part of xxv if out of reset */
    drv_error += ag_drv_wan_xxvif_ctl_get(&xxvIfCtl);
    xxvIfCtl.pmcrxrstn = TRUE;
    xxvIfCtl.secrxrstn = TRUE;
    drv_error += ag_drv_wan_xxvif_ctl_set(&xxvIfCtl);

    /* set xxv pcs0 rx */
    drv_error += ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_0_set(XxvPcs0DefRxDscramSeed0);
    drv_error += ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_1_set(XxvPcs0DefRxDscramSeed1);
    drv_error += ag_drv_wan_pcs0_xxv_pcs_rx_cwb_ctrl_set(XxvPcs0DefMaxLdpcLatency);
    drv_error += ag_drv_wan_pcs0_xxv_pcs_rx_xcode_ctrl_set(FALSE);
    drv_error += ag_drv_wan_pcs0_xxv_pcs_rx_cm_frmr_ctrl_set(FALSE, 
        XxvPcs0DefCmSyncPattern, XxvPcs0DefCmHammingDist, XxvPcs0DefCmMatchTarget);

    xxvPcs0RxBmFrmrCtrl.cfg_bm_sbd_codeword_window = 0;
    xxvPcs0RxBmFrmrCtrl.cfg_bm_sbd_codeword_window_en = FALSE;
    xxvPcs0RxBmFrmrCtrl.cfg_bm_force_lock = FALSE;
    xxvPcs0RxBmFrmrCtrl.cfg_bm_force_unlock = FALSE;
    xxvPcs0RxBmFrmrCtrl.cfg_bm_ebd_hamming_dist = 0x0a;
    xxvPcs0RxBmFrmrCtrl.cfg_bm_sbd_hamming_dist = 0x3c;
    drv_error += ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_ctrl_set(&xxvPcs0RxBmFrmrCtrl);

    /* bring rx part of xxv pcs0 out of reset */
    drv_error += ag_drv_wan_pcs0_xxv_pcs_soft_reset_get(&xxvPcs0RxCommonRstn, &xxvPcs0TxRstn,
                                                        &xxvPcs0RxAeRstn, &xxvPcs0RxRstn);
    xxvPcs0RxCommonRstn = TRUE;
    xxvPcs0RxRstn = TRUE;
    drv_error += ag_drv_wan_pcs0_xxv_pcs_soft_reset_set(xxvPcs0RxCommonRstn, xxvPcs0TxRstn,
                                                        xxvPcs0RxAeRstn, xxvPcs0RxRstn);

    /* set xxv pcs0 tx */
    drv_error += ag_drv_wan_pcs0_xxv_pcs_tx_sync_cnt_set(XxvPcs0DefSyncCntSp2, XxvPcs0DefSyncCntSp1);

    drv_error += ag_drv_wan_pcs0_xxv_pcs_tx_ebd_1_set(XxvPcs0DefEbd);
    drv_error += ag_drv_wan_pcs0_xxv_pcs_tx_ebd_2_set(XxvPcs0DefEbd);
    drv_error += ag_drv_wan_pcs0_xxv_pcs_tx_ebd_3_set(XxvPcs0DefEbd);
    drv_error += ag_drv_wan_pcs0_xxv_pcs_tx_ebd_4_set(XxvPcs0DefEbd);
    drv_error += ag_drv_wan_pcs0_xxv_pcs_tx_ebd_5_set(XxvPcs0DefEbd);
    drv_error += ag_drv_wan_pcs0_xxv_pcs_tx_ebd_6_set(XxvPcs0DefEbd);
    drv_error += ag_drv_wan_pcs0_xxv_pcs_tx_ebd_7_set(XxvPcs0DefEbd);
    drv_error += ag_drv_wan_pcs0_xxv_pcs_tx_ebd_8_set(XxvPcs0DefEbd);
    drv_error += ag_drv_wan_pcs0_xxv_pcs_tx_ebd_9_set(XxvPcs0DefEbdInv, XxvPcs0DefEbd9);

    drv_error += ag_drv_wan_pcs0_xxv_pcs_tx_frame_set(FALSE, XxvPcs0DefLdpcFrmHdr);

    drv_error += ag_drv_wan_pcs0_xxv_pcs_tx_ctl_get(&xxvPcs0TxCtl);
    xxvPcs0TxCtl.cfgcl49orderdis = TRUE;
    xxvPcs0TxCtl.cfgldpcoutendianflip = TRUE;
    xxvPcs0TxCtl.cfgldpcinendianflip = TRUE;
    xxvPcs0TxCtl.cfg10gup = (upRate == LaserRate10G) ? TRUE : FALSE;
    drv_error += ag_drv_wan_pcs0_xxv_pcs_tx_ctl_set(&xxvPcs0TxCtl);

    drv_error += ag_drv_wan_pcs0_xxv_pcs_tx_ctl_2_get(&cfgLegacySob, &cfgOutLatency, &cfgInLatency);
    cfgOutLatency = XxvPcs0DefOutLatency;
    drv_error += ag_drv_wan_pcs0_xxv_pcs_tx_ctl_2_set(cfgLegacySob, cfgOutLatency, cfgInLatency);

    drv_error += ag_drv_wan_pcs0_xxv_pcs_tx_bd_cnt_set(XxvPcs0DefEbdCnt, XxvPcs0DefSp3Cnt);
    drv_error += ag_drv_wan_pcs0_xxv_pcs_tx_laser_delay_set(XxvPcs0DefLaserOffDly, XxvPcs0DefLaserOnDly);

    /* bring tx part of xxv pcs0 out of reset */
    drv_error += ag_drv_wan_pcs0_xxv_pcs_soft_reset_get(&xxvPcs0RxCommonRstn, &xxvPcs0TxRstn,
                                                        &xxvPcs0RxAeRstn, &xxvPcs0RxRstn);
    xxvPcs0TxRstn = TRUE;
    drv_error += ag_drv_wan_pcs0_xxv_pcs_soft_reset_set(xxvPcs0RxCommonRstn, xxvPcs0TxRstn,
                                                        xxvPcs0RxAeRstn, xxvPcs0RxRstn);

    /* bring tx part of xxv mprs out of reset */
    drv_error += ag_drv_wan_mprs0_xxv_mprs_control_get(&xxvMprsControl);
    xxvMprsControl.xxv_mprs_tx_rst_n_0 = TRUE;
    drv_error += ag_drv_wan_mprs0_xxv_mprs_control_set(&xxvMprsControl);

    /* bring tx part of xxv if out of reset */
    drv_error += ag_drv_wan_xxvif_ctl_get(&xxvIfCtl);
    xxvIfCtl.xpntxrstn = TRUE;
    xxvIfCtl.pmctxrstn = TRUE;
    xxvIfCtl.sectxrstn = TRUE;
    drv_error += ag_drv_wan_xxvif_ctl_set(&xxvIfCtl);
}
// End of XxvIf.c
