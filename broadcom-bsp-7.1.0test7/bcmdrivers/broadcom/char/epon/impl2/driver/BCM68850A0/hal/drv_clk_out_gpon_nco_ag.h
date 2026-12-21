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

#ifndef _DRV_CLK_OUT_GPON_NCO_AG_H_
#define _DRV_CLK_OUT_GPON_NCO_AG_H_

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
    bdmf_boolean cfgengpiodebnc;
    bdmf_boolean cfgbypass;
    uint8_t cfgsrcout;
    uint8_t cfgsrcin;
    bdmf_boolean cfgncoclr;
} gpon_nco_addr_gpon_nco_cfg;

typedef struct
{
    bdmf_boolean intnoswitchsync;
    bdmf_boolean intnoaesync;
    bdmf_boolean intnogpiopps;
    bdmf_boolean intnoncosync;
    bdmf_boolean intnodslpps;
    bdmf_boolean intnogponpps;
} gpon_nco_addr_gpon_nco_int;

typedef struct
{
    bdmf_boolean intnoswitchppsmask;
    bdmf_boolean intnoaeppsmask;
    bdmf_boolean intnogpioppsmask;
    bdmf_boolean intnoncosyncmask;
    bdmf_boolean intnodslppsmask;
    bdmf_boolean intnogponppsmask;
} gpon_nco_addr_gpon_nco_msk;

bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_cfg_set(const gpon_nco_addr_gpon_nco_cfg *addr_gpon_nco_cfg);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_cfg_get(gpon_nco_addr_gpon_nco_cfg *addr_gpon_nco_cfg);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_int_set(const gpon_nco_addr_gpon_nco_int *addr_gpon_nco_int);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_int_get(gpon_nco_addr_gpon_nco_int *addr_gpon_nco_int);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_msk_set(const gpon_nco_addr_gpon_nco_msk *addr_gpon_nco_msk);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_msk_get(gpon_nco_addr_gpon_nco_msk *addr_gpon_nco_msk);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_1pps_period_set(uint32_t cfg1ppsperiod);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_1pps_period_get(uint32_t *cfg1ppsperiod);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_8khz_period_set(uint32_t cfg8khzperiod);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_8khz_period_get(uint32_t *cfg8khzperiod);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_center_frequency_set(uint32_t cfgncodefault);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_center_frequency_get(uint32_t *cfgncodefault);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_int_gain_set(uint16_t cfgncogain);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_int_gain_get(uint16_t *cfgncogain);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_pro_gain_set(uint16_t cfgncopropgain);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_pro_gain_get(uint16_t *cfgncopropgain);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_cnt_get(uint32_t *ncocnt);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_1pps_half_set(uint32_t cfg1ppshalfperiod);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_1pps_half_get(uint32_t *cfg1ppshalfperiod);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_8khz_half_set(uint32_t cfg8khzhalfperiod);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_8khz_half_get(uint32_t *cfg8khzhalfperiod);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_period_cnt_get(uint32_t *periodcnt);
bdmf_error_t ag_drv_gpon_nco_addr_gpon_nco_phs_err_cnt_get(uint16_t *ncophserr);

#ifdef USE_BDMF_SHELL
bdmfmon_handle_t ag_drv_gpon_nco_cli_init(bdmfmon_handle_t driver_dir);
#endif


#endif

