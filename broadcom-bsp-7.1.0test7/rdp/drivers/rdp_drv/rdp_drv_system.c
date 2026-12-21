/*
* <:copyright-BRCM:2014:proprietary:standard
* 
*    Copyright (c) 2014 Broadcom 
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


#ifdef USE_BDMF_SHELL
#include "rdp_drv_shell.h"
#include "rdp_drv_system.h"
#include "rdp_drv_rnr.h"
#include "rdp_drv_sbpm.h"
#include "rdp_drv_xpm.h"
#include "rdp_drv_qm.h"
#include "rdp_drv_bbh_tx.h"
#include "rdp_drv_cnpl.h"
#include "rdd_common.h"
#if ((!defined(RDP_SIM)) && (CHIP_VER >= RDP_GEN_62))
extern int pmc_wan_interface_get_power_state(int interface);
#define WAN_INTF_MAIN 0
#endif

bdmfmon_handle_t drv_system_dir;

static int _rdp_drv_fw_error_check(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    const char *fw_error_codes_str[32] = {
        "write here error description err code #0",
        "gso csum offload error segment pd not abs #1",
        "gso csum offload error wrong sbpm number #2",
        "gso csum offload error pd packet length exceed #3",
        "cpu rx packet from abs or sbpm #4",
        "cpu rx packet offset bellow reserved #5",
        "gso s/g packet in DDR #6",
        "1588 packet in ABS #7",
        "#8", "#9", "#10", "#11", "#12", "#13", "#14", "#15",
        "#16", "#17", "#18", "#19", "#20", "#21", "#22", "#23",
        "#24", "#25", "#26", "#27", "#28", "#29", "#30", "#31"
    };
    uint32_t *entry;
    uint32_t error_vec, core_index, error_idx;

    for(core_index = 0; core_index < NUM_OF_RUNNER_CORES; core_index++)
    {
        entry = (uint32_t *)RDD_FW_ERROR_VECTOR_TABLE_PTR(core_index);
        error_vec = MGET_I_32(entry, 0);
        for (error_idx = FW_ERRORS_FIRST; error_idx <= FW_ERRORS_LAST; error_idx++)
        {
            if (error_vec & (1 << error_idx))
            {
                bdmf_session_print(session, "\nError:FW: error #%d core %d %s\n",
                    error_idx, core_index, fw_error_codes_str[error_idx]);     
            }
        }
    }

    return 0;
}

int rdp_drv_system_sanity(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    int rc;
    int i;
    bdmfmon_cmd_parm_t bbh_tx_parm[1];

    rc = drv_sbpm_cli_sanity_check(session, parm, n_parms);
    rc = rc ? rc : drv_rnr_cli_sanity_get(session, parm, n_parms);
    rc = rc ? rc : drv_qm_cli_sanity_check(session, parm, n_parms);
#ifndef RUNNER_MPM_SUPPORT
    rc = rc ? rc : drv_fpm_cli_sanity_check(session, parm, n_parms);
#endif
    
    for (i=0; i < BBH_TX_BLOCK_COUNT; i++)
    {
        bbh_tx_parm[0].value.unumber = i;
#if ((!defined(RDP_SIM)) && (CHIP_VER >= RDP_GEN_62) && (!defined(CONFIG_BRCM_QEMU)))
        if ((i != BBH_TX_ID_PON) || (pmc_wan_interface_get_power_state(WAN_INTF_MAIN) == 1))
#endif
            rc = rc ? rc : drv_bbh_tx_cli_sanity_get(session, bbh_tx_parm, 1);
    }

#if defined(RDP_UFC)
    rc = rc ? rc : rdd_check_c_stack(session, parm, n_parms);
#endif
    rc = rc ? rc : _rdp_drv_fw_error_check(session, parm, n_parms);

#if CHIP_VER >= RDP_GEN_60
    rc = rc ? rc : drv_cnpl_cli_bufmng_sanity_get(session, parm, n_parms);
#endif

    return rc;
}

static int _rdp_drv_system_profiling(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    return 0;
}

int drv_system_cli_init(bdmfmon_handle_t driver_dir)
{
    drv_system_dir = bdmfmon_dir_add(driver_dir, "system", "system profiling and sanity", NULL);

    BDMFMON_MAKE_CMD_NOPARM(drv_system_dir, "sanity", "system sanity validatioin",
        (bdmfmon_cmd_cb_t)rdp_drv_system_sanity);
    BDMFMON_MAKE_CMD_NOPARM(drv_system_dir, "profiling", "present system profiling info",
        (bdmfmon_cmd_cb_t )_rdp_drv_system_profiling);

    return 0;
}

void drv_system_cli_exit(void)
{
    if (drv_system_dir)
    {
        bdmfmon_token_destroy(drv_system_dir);
        drv_system_dir = NULL;
    }
}

#endif
