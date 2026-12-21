/******************************************************************************
 * Copyright (C) 2025 Broadcom. The term "Broadcom" refers to Broadcom Inc. and/or its subsidiaries.
 *
 * <:label-BRCM:2025:DUAL/GPL:standard
 * 
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 * 
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 * 
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 * 
 * :>
 *
 * Manually modified based from 68375
 *
 *******************************************************************************/

#ifndef BCHP_ETH_PHY_TOP_REG_H__
#define BCHP_ETH_PHY_TOP_REG_H__

/***************************************************************************
 *ETH_PHY_TOP_REG
 ***************************************************************************/
#define ETH_PHY_TOP_MACSEC_CNTRL        0x8a2a9f00 /* [RW][32] MACSEC Control Register */
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL 0x8a2a9f04 /* [RW][32] MACSEC Remote Loopback Control Register */
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_SVTAG 0x8a2a9f08 /* [RW][32] MACSEC Remote Loopback SVTAG Register */

#define ETH_PHY_TOP_MACSEC_CNTRL_WIDTH             32 /* [RW][32] MACSEC Control Register */
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_WIDTH    32 /* [RW][32] MACSEC Remote Loopback Control Register */
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_SVTAG_WIDTH    32 /* [RW][32] MACSEC Remote Loopback SVTAG Register */

/***************************************************************************
 *MACSEC_CNTRL - MACSEC Control Register
 ***************************************************************************/
#define ETH_PHY_TOP_MACSEC_CNTRL_NUM_FLDS          6
#define fl0_to_ms_ep_port_mode_fld                          5
#define fl0_to_ms_pkt_type_fld                              4
#define fl0_to_ms_port_mode_fld                             3 
#define ingress_bypass_en_fld                               2 
#define egress_bypass_en_fld                                1 
#define true_ieee_std_802pt1ae_authentication_enable_fld    0 

/* ETH_PHY_TOP_REG :: MACSEC_CNTRL :: reserved0 [31:13] */
#define ETH_PHY_TOP_MACSEC_CNTRL_reserved0_MASK           0xffffe000u
#define ETH_PHY_TOP_MACSEC_CNTRL_reserved0_SHIFT          13

/* ETH_PHY_TOP_REG :: MACSEC_CNTRL :: fl0_to_ms_ep_port_mode [12:09] */
#define ETH_PHY_TOP_MACSEC_CNTRL_fl0_to_ms_ep_port_mode_MASK 0x00001e00u
#define ETH_PHY_TOP_MACSEC_CNTRL_fl0_to_ms_ep_port_mode_SHIFT 9
#define ETH_PHY_TOP_MACSEC_CNTRL_fl0_to_ms_ep_port_mode_DEFAULT 0x00000000

/* ETH_PHY_TOP_REG :: MACSEC_CNTRL :: fl0_to_ms_pkt_type [08:07] */
#define ETH_PHY_TOP_MACSEC_CNTRL_fl0_to_ms_pkt_type_MASK  0x00000180u
#define ETH_PHY_TOP_MACSEC_CNTRL_fl0_to_ms_pkt_type_SHIFT 7
#define ETH_PHY_TOP_MACSEC_CNTRL_fl0_to_ms_pkt_type_DEFAULT 0x00000000

/* ETH_PHY_TOP_REG :: MACSEC_CNTRL :: fl0_to_ms_port_mode [06:03] */
#define ETH_PHY_TOP_MACSEC_CNTRL_fl0_to_ms_port_mode_MASK 0x00000078u
#define ETH_PHY_TOP_MACSEC_CNTRL_fl0_to_ms_port_mode_SHIFT 3
#define ETH_PHY_TOP_MACSEC_CNTRL_fl0_to_ms_port_mode_DEFAULT 0x00000000

/* ETH_PHY_TOP_REG :: MACSEC_CNTRL :: ingress_bypass_en [02:02] */
#define ETH_PHY_TOP_MACSEC_CNTRL_ingress_bypass_en_MASK   0x00000004u
#define ETH_PHY_TOP_MACSEC_CNTRL_ingress_bypass_en_SHIFT  2
#define ETH_PHY_TOP_MACSEC_CNTRL_ingress_bypass_en_DEFAULT 0x00000000

/* ETH_PHY_TOP_REG :: MACSEC_CNTRL :: egress_bypass_en [01:01] */
#define ETH_PHY_TOP_MACSEC_CNTRL_egress_bypass_en_MASK    0x00000002u
#define ETH_PHY_TOP_MACSEC_CNTRL_egress_bypass_en_SHIFT   1
#define ETH_PHY_TOP_MACSEC_CNTRL_egress_bypass_en_DEFAULT 0x00000000

/* ETH_PHY_TOP_REG :: MACSEC_CNTRL :: true_ieee_std_802pt1ae_authentication_enable [00:00] */
#define ETH_PHY_TOP_MACSEC_CNTRL_true_ieee_std_802pt1ae_authentication_enable_MASK 0x00000001u
#define ETH_PHY_TOP_MACSEC_CNTRL_true_ieee_std_802pt1ae_authentication_enable_SHIFT 0
#define ETH_PHY_TOP_MACSEC_CNTRL_true_ieee_std_802pt1ae_authentication_enable_DEFAULT 0x00000000

/***************************************************************************
 *MACSEC_RMT_LPBK_CNTRL - MACSEC Remote Loopback Control Register
 ***************************************************************************/
/* ETH_PHY_TOP_REG :: MACSEC_RMT_LPBK_CNTRL :: reserved0 [31:13] */
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_reserved0_MASK  0xffffe000u
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_reserved0_SHIFT 13

/* ETH_PHY_TOP_REG :: MACSEC_RMT_LPBK_CNTRL :: copy_svtag [12:12] */
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_copy_svtag_MASK 0x00001000u
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_copy_svtag_SHIFT 12
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_copy_svtag_DEFAULT 0x00000000

/* ETH_PHY_TOP_REG :: MACSEC_RMT_LPBK_CNTRL :: modify_svtag [11:11] */
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_modify_svtag_MASK 0x00000800u
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_modify_svtag_SHIFT 11
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_modify_svtag_DEFAULT 0x00000000

/* ETH_PHY_TOP_REG :: MACSEC_RMT_LPBK_CNTRL :: read_threshold [10:08] */
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_read_threshold_MASK 0x00000700u
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_read_threshold_SHIFT 8
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_read_threshold_DEFAULT 0x00000002

/* ETH_PHY_TOP_REG :: MACSEC_RMT_LPBK_CNTRL :: tx_port_id [07:06] */
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_tx_port_id_MASK 0x000000c0u
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_tx_port_id_SHIFT 6
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_tx_port_id_DEFAULT 0x00000000

/* ETH_PHY_TOP_REG :: MACSEC_RMT_LPBK_CNTRL :: tx_port_sel [05:05] */
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_tx_port_sel_MASK 0x00000020u
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_tx_port_sel_SHIFT 5
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_tx_port_sel_DEFAULT 0x00000000

/* ETH_PHY_TOP_REG :: MACSEC_RMT_LPBK_CNTRL :: rxerr_en [04:04] */
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_rxerr_en_MASK   0x00000010u
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_rxerr_en_SHIFT  4
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_rxerr_en_DEFAULT 0x00000000

/* ETH_PHY_TOP_REG :: MACSEC_RMT_LPBK_CNTRL :: tx_crc_err [03:03] */
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_tx_crc_err_MASK 0x00000008u
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_tx_crc_err_SHIFT 3
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_tx_crc_err_DEFAULT 0x00000000

/* ETH_PHY_TOP_REG :: MACSEC_RMT_LPBK_CNTRL :: tx_crc_mode [02:01] */
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_tx_crc_mode_MASK 0x00000006u
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_tx_crc_mode_SHIFT 1
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_tx_crc_mode_DEFAULT 0x00000001

/* ETH_PHY_TOP_REG :: MACSEC_RMT_LPBK_CNTRL :: rmt_loopback_en [00:00] */
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_rmt_loopback_en_MASK 0x00000001u
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_rmt_loopback_en_SHIFT 0
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_CNTRL_rmt_loopback_en_DEFAULT 0x00000000

/***************************************************************************
 *MACSEC_RMT_LPBK_SVTAG - MACSEC Remote Loopback SVTAG Register
 ***************************************************************************/
/* ETH_PHY_TOP_REG :: MACSEC_RMT_LPBK_SVTAG :: svtag_signature [31:24] */
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_SVTAG_svtag_signature_MASK 0xff000000u
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_SVTAG_svtag_signature_SHIFT 24
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_SVTAG_svtag_signature_DEFAULT 0x00000000

/* ETH_PHY_TOP_REG :: MACSEC_RMT_LPBK_SVTAG :: offset_addr [23:16] */
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_SVTAG_offset_addr_MASK 0x00ff0000u
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_SVTAG_offset_addr_SHIFT 16
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_SVTAG_offset_addr_DEFAULT 0x00000000

/* ETH_PHY_TOP_REG :: MACSEC_RMT_LPBK_SVTAG :: unsued1 [15:12] */
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_SVTAG_unsued1_MASK    0x0000f000u
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_SVTAG_unsued1_SHIFT   12
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_SVTAG_unsued1_DEFAULT 0x00000000

/* ETH_PHY_TOP_REG :: MACSEC_RMT_LPBK_SVTAG :: pkt_type [11:10] */
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_SVTAG_pkt_type_MASK   0x00000c00u
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_SVTAG_pkt_type_SHIFT  10
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_SVTAG_pkt_type_DEFAULT 0x00000000

/* ETH_PHY_TOP_REG :: MACSEC_RMT_LPBK_SVTAG :: unused0 [09:08] */
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_SVTAG_unused0_MASK    0x00000300u
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_SVTAG_unused0_SHIFT   8
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_SVTAG_unused0_DEFAULT 0x00000000

/* ETH_PHY_TOP_REG :: MACSEC_RMT_LPBK_SVTAG :: sc [07:00] */
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_SVTAG_sc_MASK         0x000000ffu
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_SVTAG_sc_SHIFT        0
#define ETH_PHY_TOP_MACSEC_RMT_LPBK_SVTAG_sc_DEFAULT      0x00000000


#endif /* #ifndef BCHP_ETH_PHY_TOP_REG_H__ */

/* End of File */
