/*
   Copyright (c) 2026 Broadcom Corporation
   All Rights Reserved

    <:label-BRCM:2026:DUAL/GPL:standard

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

#ifndef _DRV_XXV_ONU_WAN_XXVIF_AG_H_
#define _DRV_XXV_ONU_WAN_XXVIF_AG_H_

#include "access_macros.h"
#if !defined(_CFE_)
#include "bdmf_interface.h"
#else
#include "bdmf_data_types.h"
#include "bdmf_errno.h"
#endif
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif
typedef struct
{
    bdmf_boolean rxencrypten;
    bdmf_boolean cfgdisrxdasaencrpt;
    uint8_t rxencryptmode;
    bdmf_boolean txencrypten;
    bdmf_boolean cfgdistxdasaencrpt;
    uint8_t txencryptmode;
    bdmf_boolean cfgencrc8bitflip;
    bdmf_boolean cfgllidmodemsk;
    bdmf_boolean cfgxpnbadcrc32;
    bdmf_boolean cfgdisdiscinfo;
    bdmf_boolean cfgtxfcs2bmode;
    bdmf_boolean cfgpmctxencrc8bad;
    bdmf_boolean cfgenp2p;
    bdmf_boolean cfgllidpromiscuousmode;
    bdmf_boolean cfgenponpreamble;
    bdmf_boolean cfgpmcrxencrc8chk;
    bdmf_boolean cfgentx1588;
    bdmf_boolean cfgfecen;
    bdmf_boolean cfgdistxmanageencrpt;
    bdmf_boolean cfgentxfcsappend;
    bdmf_boolean cfgenup10gshortipg;
    bdmf_boolean xxvifnotrdy;
    bdmf_boolean xxvifdtportrstn;
    bdmf_boolean xpntxrstn;
    bdmf_boolean pmctxrstn;
    bdmf_boolean sectxrstn;
    bdmf_boolean cfgdistxoamencrpt;
    bdmf_boolean cfgdistxmpcpencrpt;
    bdmf_boolean pmcrxrstn;
    bdmf_boolean secrxrstn;
} wan_xxvif_ctl;

typedef struct
{
    bdmf_boolean txkey_err_ev_int;
    bdmf_boolean rxkey_err_ev_3_int;
    bdmf_boolean rxkey_err_ev_2_int;
    bdmf_boolean rxkey_err_ev_1_int;
    bdmf_boolean rxkey_err_ev_0_int;
    bdmf_boolean onestepdetctwtfrag;
    bdmf_boolean ts1588pktabort;
    bdmf_boolean ts1588twostepff;
    bdmf_boolean dataexceedenvsize;
    bdmf_boolean secrxrplyprtctabrtint;
    bdmf_boolean sectxpktnummaxint;
    bdmf_boolean tsfullupdint;
    bdmf_boolean negtimeint;
    bdmf_boolean pmctsjttrint;
    bdmf_boolean secrxoutffovrflwint;
} wan_xxvif_int_status;

typedef struct
{
    bdmf_boolean msk_txkey_err_ev_3_int;
    bdmf_boolean msk_rxkey_err_ev_3_int;
    bdmf_boolean msk_rxkey_err_ev_2_int;
    bdmf_boolean msk_rxkey_err_ev_1_int;
    bdmf_boolean msk_rxkey_err_ev_0_int;
    bdmf_boolean onestepdetctwtfragmsk;
    bdmf_boolean ts1588pktabortmsk;
    bdmf_boolean ts1588twostepffmsk;
    bdmf_boolean mskdataexceedenvsize;
    bdmf_boolean msksecrxreplayprotctabort;
    bdmf_boolean mskpktnumthreshint;
    bdmf_boolean msktsfullupdint;
    bdmf_boolean msknegtimeint;
    bdmf_boolean mskpmctsjttrint;
    bdmf_boolean msksecrxoutffint;
} wan_xxvif_int_mask;

typedef struct
{
    bdmf_boolean cfg_macsec_xpn_tx;
    bdmf_boolean cfg_macsec_xpn_rx;
    bdmf_boolean cfgenaes_256_tx;
    bdmf_boolean cfgenaes_256_rx;
    bdmf_boolean cfgdisp2pdnindexmap;
    bdmf_boolean cfgdisp2pupindexmap;
    bdmf_boolean cfgdismpcpmux4encrptmpcp;
    bdmf_boolean cfgkeynum_4_an_3;
    bdmf_boolean cfgkeynum_4_an_2;
    bdmf_boolean cfgkeynum_4_an_1;
    bdmf_boolean cfgkeynum_4_an_0;
    bdmf_boolean cfgenzeroohmpcpcorrect;
    bdmf_boolean cfgsecrxenshortlen;
    bdmf_boolean cfgensectxfakeaes;
    bdmf_boolean cfgensecrxfakeaes;
    bdmf_boolean cfgsecrxenpktnumrlovr;
    bdmf_boolean cfgsectxenpktnumrlovr;
    bdmf_boolean cfgenaereplayprct;
} wan_xxvif_sec_ctl;

bdmf_error_t ag_drv_wan_xxvif_ctl_set(const wan_xxvif_ctl *ctl);
bdmf_error_t ag_drv_wan_xxvif_ctl_get(wan_xxvif_ctl *ctl);
bdmf_error_t ag_drv_wan_xxvif_int_status_set(const wan_xxvif_int_status *int_status);
bdmf_error_t ag_drv_wan_xxvif_int_status_get(wan_xxvif_int_status *int_status);
bdmf_error_t ag_drv_wan_xxvif_int_mask_set(const wan_xxvif_int_mask *int_mask);
bdmf_error_t ag_drv_wan_xxvif_int_mask_get(wan_xxvif_int_mask *int_mask);
bdmf_error_t ag_drv_wan_xxvif_port_command_set(bdmf_boolean dataportbusy, uint8_t portselect, uint8_t portopcode, uint16_t portaddress);
bdmf_error_t ag_drv_wan_xxvif_port_command_get(bdmf_boolean *dataportbusy, uint8_t *portselect, uint8_t *portopcode, uint16_t *portaddress);
bdmf_error_t ag_drv_wan_xxvif_port_data_0_set(uint32_t portdata0);
bdmf_error_t ag_drv_wan_xxvif_port_data_0_get(uint32_t *portdata0);
bdmf_error_t ag_drv_wan_xxvif_port_data_1_set(uint32_t portdata1);
bdmf_error_t ag_drv_wan_xxvif_port_data_1_get(uint32_t *portdata1);
bdmf_error_t ag_drv_wan_xxvif_port_data_2_set(uint32_t portdata2);
bdmf_error_t ag_drv_wan_xxvif_port_data_2_get(uint32_t *portdata2);
bdmf_error_t ag_drv_wan_xxvif_port_data_3_set(uint32_t portdata3);
bdmf_error_t ag_drv_wan_xxvif_port_data_3_get(uint32_t *portdata3);
bdmf_error_t ag_drv_wan_xxvif_port_data_4_set(uint32_t portdata4);
bdmf_error_t ag_drv_wan_xxvif_port_data_4_get(uint32_t *portdata4);
bdmf_error_t ag_drv_wan_xxvif_port_data_5_set(uint32_t portdata5);
bdmf_error_t ag_drv_wan_xxvif_port_data_5_get(uint32_t *portdata5);
bdmf_error_t ag_drv_wan_xxvif_port_data_6_set(uint32_t portdata6);
bdmf_error_t ag_drv_wan_xxvif_port_data_6_get(uint32_t *portdata6);
bdmf_error_t ag_drv_wan_xxvif_port_data_7_set(uint32_t portdata7);
bdmf_error_t ag_drv_wan_xxvif_port_data_7_get(uint32_t *portdata7);
bdmf_error_t ag_drv_wan_xxvif_macsec_set(uint16_t cfgmacsecethertype);
bdmf_error_t ag_drv_wan_xxvif_macsec_get(uint16_t *cfgmacsecethertype);
bdmf_error_t ag_drv_wan_xxvif_xpn_xmt_offset_set(bdmf_boolean cfgendefcnt, uint16_t cfgxpnxmtoffset);
bdmf_error_t ag_drv_wan_xxvif_xpn_xmt_offset_get(bdmf_boolean *cfgendefcnt, uint16_t *cfgxpnxmtoffset);
bdmf_error_t ag_drv_wan_xxvif_xpn_timestamp_offset_set(uint32_t cfgxpnmpcptsoffset);
bdmf_error_t ag_drv_wan_xxvif_xpn_timestamp_offset_get(uint32_t *cfgxpnmpcptsoffset);
bdmf_error_t ag_drv_wan_xxvif_ts_jitter_thresh_set(uint32_t cfgtsjttrthresh);
bdmf_error_t ag_drv_wan_xxvif_ts_jitter_thresh_get(uint32_t *cfgtsjttrthresh);
bdmf_error_t ag_drv_wan_xxvif_ts_update_set(uint16_t cfgtsfullupdthr, uint8_t cfgtsupdper);
bdmf_error_t ag_drv_wan_xxvif_ts_update_get(uint16_t *cfgtsfullupdthr, uint8_t *cfgtsupdper);
bdmf_error_t ag_drv_wan_xxvif_discover_info_set(uint16_t cfgdiscinfofld);
bdmf_error_t ag_drv_wan_xxvif_discover_info_get(uint16_t *cfgdiscinfofld);
bdmf_error_t ag_drv_wan_xxvif_secrx_keynum_get(uint8_t link_idx, bdmf_boolean *keyStatRx);
bdmf_error_t ag_drv_wan_xxvif_secrx_encrypt_get(uint8_t link_idx, bdmf_boolean *enEncryptRx);
bdmf_error_t ag_drv_wan_xxvif_pmc_frame_rx_cnt_get(uint32_t *pmcrxframecnt);
bdmf_error_t ag_drv_wan_xxvif_pmc_byte_rx_cnt_get(uint32_t *pmcrxbytecnt);
bdmf_error_t ag_drv_wan_xxvif_pmc_crc8_err_rx_cnt_get(uint32_t *pmcrxcrc8errcnt);
bdmf_error_t ag_drv_wan_xxvif_xpn_data_frm_cnt_get(uint32_t *xpndtframecnt);
bdmf_error_t ag_drv_wan_xxvif_xpn_data_byte_cnt_get(uint32_t *xpndtbytecnt);
bdmf_error_t ag_drv_wan_xxvif_xpn_mpcp_frm_cnt_get(uint32_t *xpnmpcpframecnt);
bdmf_error_t ag_drv_wan_xxvif_xpn_oam_frm_cnt_get(uint32_t *xpnoamframecnt);
bdmf_error_t ag_drv_wan_xxvif_xpn_oam_byte_cnt_get(uint32_t *xpnoambytecnt);
bdmf_error_t ag_drv_wan_xxvif_sec_abort_frm_cnt_get(uint32_t *secrxabortfrmcnt);
bdmf_error_t ag_drv_wan_xxvif_llid_set(uint8_t llid_idx, uint32_t cfgonullid0);
bdmf_error_t ag_drv_wan_xxvif_llid_get(uint8_t llid_idx, uint32_t *cfgonullid0);
bdmf_error_t ag_drv_wan_xxvif_transport_time_set(uint32_t cftransporttime);
bdmf_error_t ag_drv_wan_xxvif_transport_time_get(uint32_t *cftransporttime);
bdmf_error_t ag_drv_wan_xxvif_mpcp_time_get(uint32_t *curmpcpts);
bdmf_error_t ag_drv_wan_xxvif_pmctx_ctl_set(bdmf_boolean cfgennowaitmpcpupd, bdmf_boolean cfgenidledscrd, bdmf_boolean cfgengtxmttime);
bdmf_error_t ag_drv_wan_xxvif_pmctx_ctl_get(bdmf_boolean *cfgennowaitmpcpupd, bdmf_boolean *cfgenidledscrd, bdmf_boolean *cfgengtxmttime);
bdmf_error_t ag_drv_wan_xxvif_sec_ctl_set(const wan_xxvif_sec_ctl *sec_ctl);
bdmf_error_t ag_drv_wan_xxvif_sec_ctl_get(wan_xxvif_sec_ctl *sec_ctl);
bdmf_error_t ag_drv_wan_xxvif_ae_pktnum_window_set(uint32_t cfgaepktnumwnd);
bdmf_error_t ag_drv_wan_xxvif_ae_pktnum_window_get(uint32_t *cfgaepktnumwnd);
bdmf_error_t ag_drv_wan_xxvif_ae_pktnum_thresh_set(uint32_t cfgpktnummaxthresh);
bdmf_error_t ag_drv_wan_xxvif_ae_pktnum_thresh_get(uint32_t *cfgpktnummaxthresh);
bdmf_error_t ag_drv_wan_xxvif_sectx_keynum_get(uint8_t link_idx, bdmf_boolean *keyNumTx);
bdmf_error_t ag_drv_wan_xxvif_sectx_encrypt_get(uint8_t link_idx, bdmf_boolean *enEncryptTx);
bdmf_error_t ag_drv_wan_xxvif_ae_pktnum_stat_get(uint8_t *sectxindxwtpktnummax, uint8_t *secrxindxwtpktnumabort);
bdmf_error_t ag_drv_wan_xxvif_burst_prelaunch_offset_set(uint32_t cfgburstprelaunchoffset);
bdmf_error_t ag_drv_wan_xxvif_burst_prelaunch_offset_get(uint32_t *cfgburstprelaunchoffset);
bdmf_error_t ag_drv_wan_xxvif_vlan_type_set(uint16_t cfgvlantype);
bdmf_error_t ag_drv_wan_xxvif_vlan_type_get(uint16_t *cfgvlantype);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_en_set(uint32_t cfgp2pscien);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_en_get(uint32_t *cfgp2pscien);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_0_set(uint32_t cfgp2psci_lo_0);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_0_get(uint32_t *cfgp2psci_lo_0);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_0_set(uint32_t cfgp2psci_hi_0);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_0_get(uint32_t *cfgp2psci_hi_0);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_1_set(uint32_t cfgp2psci_lo_1);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_1_get(uint32_t *cfgp2psci_lo_1);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_1_set(uint32_t cfgp2psci_hi_1);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_1_get(uint32_t *cfgp2psci_hi_1);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_2_set(uint32_t cfgp2psci_lo_2);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_2_get(uint32_t *cfgp2psci_lo_2);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_2_set(uint32_t cfgp2psci_hi_2);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_2_get(uint32_t *cfgp2psci_hi_2);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_3_set(uint32_t cfgp2psci_lo_3);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_3_get(uint32_t *cfgp2psci_lo_3);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_3_set(uint32_t cfgp2psci_hi_3);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_3_get(uint32_t *cfgp2psci_hi_3);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_4_set(uint32_t cfgp2psci_lo_4);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_4_get(uint32_t *cfgp2psci_lo_4);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_4_set(uint32_t cfgp2psci_hi_4);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_4_get(uint32_t *cfgp2psci_hi_4);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_5_set(uint32_t cfgp2psci_lo_5);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_5_get(uint32_t *cfgp2psci_lo_5);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_5_set(uint32_t cfgp2psci_hi_5);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_5_get(uint32_t *cfgp2psci_hi_5);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_6_set(uint32_t cfgp2psci_lo_6);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_6_get(uint32_t *cfgp2psci_lo_6);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_6_set(uint32_t cfgp2psci_hi_6);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_6_get(uint32_t *cfgp2psci_hi_6);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_7_set(uint32_t cfgp2psci_lo_7);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_7_get(uint32_t *cfgp2psci_lo_7);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_7_set(uint32_t cfgp2psci_hi_7);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_7_get(uint32_t *cfgp2psci_hi_7);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_8_set(uint32_t cfgp2psci_lo_8);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_8_get(uint32_t *cfgp2psci_lo_8);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_8_set(uint32_t cfgp2psci_hi_8);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_8_get(uint32_t *cfgp2psci_hi_8);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_9_set(uint32_t cfgp2psci_lo_9);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_9_get(uint32_t *cfgp2psci_lo_9);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_9_set(uint32_t cfgp2psci_hi_9);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_9_get(uint32_t *cfgp2psci_hi_9);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_10_set(uint32_t cfgp2psci_lo_10);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_10_get(uint32_t *cfgp2psci_lo_10);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_10_set(uint32_t cfgp2psci_hi_10);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_10_get(uint32_t *cfgp2psci_hi_10);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_11_set(uint32_t cfgp2psci_lo_11);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_11_get(uint32_t *cfgp2psci_lo_11);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_11_set(uint32_t cfgp2psci_hi_11);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_11_get(uint32_t *cfgp2psci_hi_11);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_12_set(uint32_t cfgp2psci_lo_12);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_12_get(uint32_t *cfgp2psci_lo_12);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_12_set(uint32_t cfgp2psci_hi_12);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_12_get(uint32_t *cfgp2psci_hi_12);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_13_set(uint32_t cfgp2psci_lo_13);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_13_get(uint32_t *cfgp2psci_lo_13);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_13_set(uint32_t cfgp2psci_hi_13);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_13_get(uint32_t *cfgp2psci_hi_13);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_14_set(uint32_t cfgp2psci_lo_14);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_14_get(uint32_t *cfgp2psci_lo_14);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_14_set(uint32_t cfgp2psci_hi_14);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_14_get(uint32_t *cfgp2psci_hi_14);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_15_set(uint32_t cfgp2psci_lo_15);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_15_get(uint32_t *cfgp2psci_lo_15);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_15_set(uint32_t cfgp2psci_hi_15);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_15_get(uint32_t *cfgp2psci_hi_15);
bdmf_error_t ag_drv_wan_xxvif_secrx_keynum_1_get(uint8_t link_idx, bdmf_boolean *keyStatRx_Hi);
bdmf_error_t ag_drv_wan_xxvif_up_1588_ts_offset_lo_set(uint32_t cfgup1588tsoffset_lo);
bdmf_error_t ag_drv_wan_xxvif_up_1588_ts_offset_lo_get(uint32_t *cfgup1588tsoffset_lo);
bdmf_error_t ag_drv_wan_xxvif_up_1588_ts_offset_hi_set(uint8_t cfgcmhoffset, uint16_t cfgup1588tsoffset_hi);
bdmf_error_t ag_drv_wan_xxvif_up_1588_ts_offset_hi_get(uint8_t *cfgcmhoffset, uint16_t *cfgup1588tsoffset_hi);
bdmf_error_t ag_drv_wan_xxvif_up_1588_two_step_ts_ctl_set(bdmf_boolean twostepffrd, uint8_t twostepffentries);
bdmf_error_t ag_drv_wan_xxvif_up_1588_two_step_ts_ctl_get(bdmf_boolean *twostepffrd, uint8_t *twostepffentries);
bdmf_error_t ag_drv_wan_xxvif_up_1588_two_step_ts_value_lo_get(uint32_t *twosteptimestamp_lo);
bdmf_error_t ag_drv_wan_xxvif_up_1588_two_step_ts_value_hi_get(uint16_t *twosteptimestamp_hi);
bdmf_error_t ag_drv_wan_xxvif_tx_sp_set(uint16_t cfgspcnt);
bdmf_error_t ag_drv_wan_xxvif_tx_sp_get(uint16_t *cfgspcnt);
bdmf_error_t ag_drv_wan_xxvif_extra_ipg_set(uint8_t cfgextraipg);
bdmf_error_t ag_drv_wan_xxvif_extra_ipg_get(uint8_t *cfgextraipg);
bdmf_error_t ag_drv_wan_xxvif_mpcp_sync_threshold_set(uint32_t cfgmpcpsyncthresh);
bdmf_error_t ag_drv_wan_xxvif_mpcp_sync_threshold_get(uint32_t *cfgmpcpsyncthresh);
bdmf_error_t ag_drv_wan_xxvif_sec_sci_lo_set(uint32_t cfg_sci_lo);
bdmf_error_t ag_drv_wan_xxvif_sec_sci_lo_get(uint32_t *cfg_sci_lo);
bdmf_error_t ag_drv_wan_xxvif_sec_sci_hi_set(uint16_t cfg_sci_hi);
bdmf_error_t ag_drv_wan_xxvif_sec_sci_hi_get(uint16_t *cfg_sci_hi);
bdmf_error_t ag_drv_wan_xxvif_zero_overhead_range_override_set(bdmf_boolean cfg_en_zoh_rng_override, uint32_t cfg_zoh_rng_override);
bdmf_error_t ag_drv_wan_xxvif_zero_overhead_range_override_get(bdmf_boolean *cfg_en_zoh_rng_override, uint32_t *cfg_zoh_rng_override);
bdmf_error_t ag_drv_wan_xxvif_discovery_range_get(uint32_t *onu_range);
bdmf_error_t ag_drv_wan_xxvif_vlan_type_1_set(uint16_t cfgvlantype_1);
bdmf_error_t ag_drv_wan_xxvif_vlan_type_1_get(uint16_t *cfgvlantype_1);
bdmf_error_t ag_drv_wan_xxvif_manage_pkt_type_set(uint16_t cfgtxmanagetype);
bdmf_error_t ag_drv_wan_xxvif_manage_pkt_type_get(uint16_t *cfgtxmanagetype);
bdmf_error_t ag_drv_wan_xxvif_plid_set(uint16_t cfg_plid);
bdmf_error_t ag_drv_wan_xxvif_plid_get(uint16_t *cfg_plid);
bdmf_error_t ag_drv_wan_xxvif_xpn_mof_cnt_get(uint16_t *xpnmofframecnt);
bdmf_error_t ag_drv_wan_xxvif_port_data_8_set(uint32_t portdata8);
bdmf_error_t ag_drv_wan_xxvif_port_data_8_get(uint32_t *portdata8);
bdmf_error_t ag_drv_wan_xxvif_port_data_9_set(uint32_t portdata9);
bdmf_error_t ag_drv_wan_xxvif_port_data_9_get(uint32_t *portdata9);
bdmf_error_t ag_drv_wan_xxvif_port_data_10_set(uint32_t portdata10);
bdmf_error_t ag_drv_wan_xxvif_port_data_10_get(uint32_t *portdata10);
bdmf_error_t ag_drv_wan_xxvif_sec_tx_ssci_set(uint32_t cfg_macsec_xpn_tx_ssci);
bdmf_error_t ag_drv_wan_xxvif_sec_tx_ssci_get(uint32_t *cfg_macsec_xpn_tx_ssci);
bdmf_error_t ag_drv_wan_xxvif_sec_tx_salt_0_set(uint32_t cfg_macsec_xpn_tx_salt_0);
bdmf_error_t ag_drv_wan_xxvif_sec_tx_salt_0_get(uint32_t *cfg_macsec_xpn_tx_salt_0);
bdmf_error_t ag_drv_wan_xxvif_sec_tx_salt_1_set(uint32_t cfg_macsec_xpn_tx_salt_1);
bdmf_error_t ag_drv_wan_xxvif_sec_tx_salt_1_get(uint32_t *cfg_macsec_xpn_tx_salt_1);
bdmf_error_t ag_drv_wan_xxvif_sec_tx_salt_2_set(uint32_t cfg_macsec_xpn_tx_salt_2);
bdmf_error_t ag_drv_wan_xxvif_sec_tx_salt_2_get(uint32_t *cfg_macsec_xpn_tx_salt_2);
bdmf_error_t ag_drv_wan_xxvif_sec_rx_ssci_set(uint32_t cfg_macsec_xpn_rx_ssci);
bdmf_error_t ag_drv_wan_xxvif_sec_rx_ssci_get(uint32_t *cfg_macsec_xpn_rx_ssci);
bdmf_error_t ag_drv_wan_xxvif_sec_rx_salt_0_set(uint32_t cfg_macsec_xpn_rx_salt_0);
bdmf_error_t ag_drv_wan_xxvif_sec_rx_salt_0_get(uint32_t *cfg_macsec_xpn_rx_salt_0);
bdmf_error_t ag_drv_wan_xxvif_sec_rx_salt_1_set(uint32_t cfg_macsec_xpn_rx_salt_1);
bdmf_error_t ag_drv_wan_xxvif_sec_rx_salt_1_get(uint32_t *cfg_macsec_xpn_rx_salt_1);
bdmf_error_t ag_drv_wan_xxvif_sec_rx_salt_2_set(uint32_t cfg_macsec_xpn_rx_salt_2);
bdmf_error_t ag_drv_wan_xxvif_sec_rx_salt_2_get(uint32_t *cfg_macsec_xpn_rx_salt_2);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_16_set(uint32_t cfgp2psci_lo_16);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_16_get(uint32_t *cfgp2psci_lo_16);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_16_set(uint32_t cfgp2psci_hi_16);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_16_get(uint32_t *cfgp2psci_hi_16);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_17_set(uint32_t cfgp2psci_lo_17);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_17_get(uint32_t *cfgp2psci_lo_17);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_17_set(uint32_t cfgp2psci_hi_17);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_17_get(uint32_t *cfgp2psci_hi_17);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_18_set(uint32_t cfgp2psci_lo_18);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_18_get(uint32_t *cfgp2psci_lo_18);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_18_set(uint32_t cfgp2psci_hi_18);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_18_get(uint32_t *cfgp2psci_hi_18);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_19_set(uint32_t cfgp2psci_lo_19);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_19_get(uint32_t *cfgp2psci_lo_19);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_19_set(uint32_t cfgp2psci_hi_19);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_19_get(uint32_t *cfgp2psci_hi_19);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_20_set(uint32_t cfgp2psci_lo_20);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_20_get(uint32_t *cfgp2psci_lo_20);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_20_set(uint32_t cfgp2psci_hi_20);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_20_get(uint32_t *cfgp2psci_hi_20);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_21_set(uint32_t cfgp2psci_lo_21);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_21_get(uint32_t *cfgp2psci_lo_21);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_21_set(uint32_t cfgp2psci_hi_21);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_21_get(uint32_t *cfgp2psci_hi_21);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_22_set(uint32_t cfgp2psci_lo_22);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_22_get(uint32_t *cfgp2psci_lo_22);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_22_set(uint32_t cfgp2psci_hi_22);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_22_get(uint32_t *cfgp2psci_hi_22);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_23_set(uint32_t cfgp2psci_lo_23);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_23_get(uint32_t *cfgp2psci_lo_23);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_23_set(uint32_t cfgp2psci_hi_23);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_23_get(uint32_t *cfgp2psci_hi_23);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_24_set(uint32_t cfgp2psci_lo_24);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_24_get(uint32_t *cfgp2psci_lo_24);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_24_set(uint32_t cfgp2psci_hi_24);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_24_get(uint32_t *cfgp2psci_hi_24);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_25_set(uint32_t cfgp2psci_lo_25);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_25_get(uint32_t *cfgp2psci_lo_25);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_25_set(uint32_t cfgp2psci_hi_25);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_25_get(uint32_t *cfgp2psci_hi_25);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_26_set(uint32_t cfgp2psci_lo_26);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_26_get(uint32_t *cfgp2psci_lo_26);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_26_set(uint32_t cfgp2psci_hi_26);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_26_get(uint32_t *cfgp2psci_hi_26);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_27_set(uint32_t cfgp2psci_lo_27);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_27_get(uint32_t *cfgp2psci_lo_27);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_27_set(uint32_t cfgp2psci_hi_27);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_27_get(uint32_t *cfgp2psci_hi_27);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_28_set(uint32_t cfgp2psci_lo_28);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_28_get(uint32_t *cfgp2psci_lo_28);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_28_set(uint32_t cfgp2psci_hi_28);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_28_get(uint32_t *cfgp2psci_hi_28);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_29_set(uint32_t cfgp2psci_lo_29);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_29_get(uint32_t *cfgp2psci_lo_29);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_29_set(uint32_t cfgp2psci_hi_29);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_29_get(uint32_t *cfgp2psci_hi_29);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_30_set(uint32_t cfgp2psci_lo_30);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_30_get(uint32_t *cfgp2psci_lo_30);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_30_set(uint32_t cfgp2psci_hi_30);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_30_get(uint32_t *cfgp2psci_hi_30);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_31_set(uint32_t cfgp2psci_lo_31);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_31_get(uint32_t *cfgp2psci_lo_31);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_31_set(uint32_t cfgp2psci_hi_31);
bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_31_get(uint32_t *cfgp2psci_hi_31);

#ifdef USE_BDMF_SHELL
bdmfmon_handle_t ag_drv_wan_xxvif_cli_init(bdmfmon_handle_t driver_dir);
#endif


#endif

