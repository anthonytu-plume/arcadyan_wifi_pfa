/*
 * <:copyright-BRCM:2015:proprietary:gpon
 * 
 *    Copyright (c) 2015 Broadcom 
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
#include "bdmf_dev.h"
#include "rdpa_gpon.h"
#include "rogue_drv.h"
#include "gpon_logger.h"
#include "ngpon_general.h"

ROGUE_ONU_DETECT_CALLBACK_FUNC gl_rogue_onu_detect_cb = {NULL, NULL, NULL} ;
static const PON_TX_ROGUE_ONU_PARAMETERS hw_rogue_param_disabled = {
    .rogue_onu_level_clear = 1,
    .rogue_onu_diff_clear = 1,
    .source_select = 0,
    .rogue_onu_level_threshold = NGPON_ROGUE_LEVEL_TIME_WINDOW,
    .rogue_onu_diff_threshold = NGPON_ROGUE_DIFF_TIME_WINDOW,
};

static int cfg_rogue_hw_enable(const rdpa_rogue_onu_t *cfg)
{
    PON_TX_ROGUE_ONU_PARAMETERS hw_rogue_param = {};
    int rogue_onu_diff  = (cfg->mode == rdpa_rogue_tx_monitor_mode);
    int rogue_onu_level = (cfg->mode == rdpa_rogue_tx_fault_mode);
    int rc = 0;

    if (cfg->enable)
    {
        rc = (*gl_rogue_onu_detect_cb.get_rogue_onu_detection_params)(&hw_rogue_param);
        if (rc)
            return rc;

        hw_rogue_param.source_select = 0 ;

        switch (cfg->mode)
        {
        case rdpa_rogue_tx_monitor_mode:
            /* update the clock cycle */
            hw_rogue_param.rogue_onu_diff_threshold = cfg->clock_cycle;

            /*clear the diff counter*/
            hw_rogue_param.rogue_onu_diff_clear = 0;
            break;

        case rdpa_rogue_tx_fault_mode:
            /* update the clock cycle */
            hw_rogue_param.rogue_onu_level_threshold = cfg->clock_cycle ;

            /*clear the level counter*/
            hw_rogue_param.rogue_onu_level_clear = 0 ;
            break;

        default:
            p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "unknown mode=%d", cfg->mode);
            break;
        }

        /* store params in SOC registers before checking if trx present and supports, for the future.
           interrupts will only be unmasked if/when transceiver and board support tx_sd */
        if ((rc = (*gl_rogue_onu_detect_cb.set_rogue_onu_detection_params)(&hw_rogue_param)))
        {
            p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "set_rogue_onu_detection_params() failed, rc=%d", rc);
            return rc;
        }


        /* Check if trx present and Rogue pin is configured in DT/cage and trx supports tx_sd before enabling interrupt */
        if (!trx_cage_has_txsd())
        {
            p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "board/cage does NOT support tx_sd.");
            return PON_ERROR_DRIVER_ERROR;
        }
        else
            p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "board/cage supports tx_sd.");

        if (!trx_module_has_txsd())
        {
            p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "transceiver does NOT support tx_sd.  rc=%d", rc);
            return PON_ERROR_DRIVER_ERROR;
        }
        else
            p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "transceiver supports tx_sd.");

        bdmf_lock();
        /* Clear rogue status bit*/
        rc = (*gl_rogue_onu_detect_cb.cfg_rogue_onu_interrupts)(ROGUE_ONU_TX_INT_CLEAR, rogue_onu_diff, rogue_onu_level);
        if (!rc)
            rc = (*gl_rogue_onu_detect_cb.cfg_rogue_onu_interrupts)(ROGUE_ONU_TX_INT_UNMASK, rogue_onu_diff, rogue_onu_level);
    }
    else
    {
        bdmf_lock();

        /*mask onu diff/rogue level interrupt*/
        rc = (*gl_rogue_onu_detect_cb.cfg_rogue_onu_interrupts)(ROGUE_ONU_TX_INT_MASK, rogue_onu_diff, rogue_onu_level);
        if (!rc)
            rc = (*gl_rogue_onu_detect_cb.set_rogue_onu_detection_params)(&hw_rogue_param_disabled);
    }

    bdmf_unlock();
    return rc;
}

/* Generic rogue onu configuration func */
int rogue_onu_detect_cfg(const rdpa_rogue_onu_t *cfg)
{
    p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "cfg_rogue_hw_enable returned %d\n", cfg_rogue_hw_enable((rdpa_rogue_onu_t *)cfg));
    return 0;
}

int rogue_onu_detect_mask_ints(void)
{
    return (*gl_rogue_onu_detect_cb.cfg_rogue_onu_interrupts)(ROGUE_ONU_TX_INT_MASK, TRUE, TRUE);
}

