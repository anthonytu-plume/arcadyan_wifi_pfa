/*
   Copyright (c) 2026 Broadcom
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


#ifndef _XRDP_DRV_BBH_RX_COMMON_AG_H_
#define _XRDP_DRV_BBH_RX_COMMON_AG_H_

#include <ru.h>
#include <bdmf_interface.h>
#include <rdp_common.h>

#ifdef USE_BDMF_SHELL
#include <bdmf_shell.h>
#endif


/**********************************************************************************************************************
 * location: 
 *     The pattern is compared against the 32 first bytes of each packet. This field defines the start offset for
 *     matching (1-byte resolution) within these 32 bytes.
 *     Location max value is: 32 - (pattern size in bytes)
 * no_drop_en: 
 *     1 means this pattern match is used for not dropping high priority (if drop is enabled).
 *     0 means this pattern is not used for not dropping high priority (if drop is enabled).
 * viqclassen: 
 *     1 means this pattern match is used for VIQ classification.
 *     0 means this pattern is not used for VIQ classification.
 * viq: 
 *     VIQ (out of 32) " relevant only if NO_DROP = 0
 **********************************************************************************************************************/
bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg_set(uint8_t bbh_rx_common_id, uint8_t index, uint8_t location, bdmf_boolean no_drop_en, bdmf_boolean viqclassen, uint8_t viq);
bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg_get(uint8_t bbh_rx_common_id, uint8_t index, uint8_t *location, bdmf_boolean *no_drop_en, bdmf_boolean *viqclassen, uint8_t *viq);

/**********************************************************************************************************************
 * patterndata: 
 *     Pattern Data (reg index 0 refers to 32 LSBits)
 **********************************************************************************************************************/
bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b_set(uint8_t bbh_rx_common_id, uint8_t index, uint32_t patterndata);
bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b_get(uint8_t bbh_rx_common_id, uint8_t index, uint32_t *patterndata);

/**********************************************************************************************************************
 * patternmask: 
 *     Pattern mask. Reg index 0 refers to 32 LSBits
 **********************************************************************************************************************/
bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b_set(uint8_t bbh_rx_common_id, uint8_t index, uint32_t patternmask);
bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b_get(uint8_t bbh_rx_common_id, uint8_t index, uint32_t *patternmask);

/**********************************************************************************************************************
 * patterndata: 
 *     Pattern Data (reg index 0 refers to 32 LSBits)
 **********************************************************************************************************************/
bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b_set(uint8_t bbh_rx_common_id, uint8_t index, uint32_t patterndata);
bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b_get(uint8_t bbh_rx_common_id, uint8_t index, uint32_t *patterndata);

/**********************************************************************************************************************
 * patternmask: 
 *     Pattern mask. Reg index 0 refers to 32 LSBits
 **********************************************************************************************************************/
bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b_set(uint8_t bbh_rx_common_id, uint8_t index, uint32_t patternmask);
bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b_get(uint8_t bbh_rx_common_id, uint8_t index, uint32_t *patternmask);

/**********************************************************************************************************************
 * patternen4b: 
 *     Each of the global 4B patterns can be enables per port according to this vector (bit per pattern match).
 **********************************************************************************************************************/
bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b_set(uint8_t bbh_rx_common_id, uint8_t index, uint32_t patternen4b);
bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b_get(uint8_t bbh_rx_common_id, uint8_t index, uint32_t *patternen4b);

/**********************************************************************************************************************
 * patternen8b: 
 *     Each of the global 8B patterns can be enables per port according to this vector (bit per pattern match).
 **********************************************************************************************************************/
bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b_set(uint8_t bbh_rx_common_id, uint8_t index, uint16_t patternen8b);
bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b_get(uint8_t bbh_rx_common_id, uint8_t index, uint16_t *patternen8b);

#ifdef USE_BDMF_SHELL
enum
{
    cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg,
    cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b,
    cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b,
    cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b,
    cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b,
    cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b,
    cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b,
};

int bcm_bbh_rx_common_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms);
bdmfmon_handle_t ag_drv_bbh_rx_common_cli_init(bdmfmon_handle_t root_dir);

#endif
#endif
