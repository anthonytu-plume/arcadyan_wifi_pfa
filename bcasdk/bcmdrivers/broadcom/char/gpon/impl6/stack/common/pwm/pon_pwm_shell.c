/*
* <:copyright-BRCM:2018:proprietary:gpon
* 
*    Copyright (c) 2018 Broadcom 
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

/*****************************************************************************/
/*                                                                           */
/* Include files                                                             */
/*                                                                           */
/*****************************************************************************/
#include <bdmf_dev.h>

#include "bdmf_shell.h"
#include "pon_sm_common.h"

#ifdef USE_BDMF_SHELL

static bdmfmon_handle_t pon_pwm_dir;

/******************************************************************************/
/*                                                                            */
/*  Static functions prototypes                                               */
/*                                                                            */
/******************************************************************************/

static int pwm_print_status_command(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{       
    api_pwm_print_status();
    return 0;
}
static int pwm_print_state_command(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    char state_str[256];
    bool is_ppwsm;

    if(PON_PWM_ERR_OK == api_pwm_read_state(state_str, sizeof(state_str), &is_ppwsm))
    {
        bdmf_session_print(session, "State:\t%s (%sabled)\n", state_str, is_ppwsm ? "en" : "dis");
    }
    return 0;
}

static int pwm_get_stack_mode_command(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    char stack_mode[256];
    api_pwm_read_stack(stack_mode, sizeof(stack_mode));
    bdmf_session_print(session, "Stack mode:\t(%s)\n", stack_mode);
    return 0;
}

static int pwm_pon_state_change_command(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    api_pwm_pon_state_change(parm[0].value.unumber-1, parm[1].value.unumber-1);

    return 0;
}

static int pwm_set_sm_wsleep_mode_command(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{       
    api_pwm_set_sm_wsleep_mode();

    return 0;
}

static int pwm_handle_sa_on_command(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{       
    api_pwm_handle_sa_on();

    return 0;
}

static int pwm_handle_sa_off_command(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{       
    api_pwm_handle_sa_off();

    return 0;
}

static int pwm_handle_fwi_command(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    api_pwm_handle_fwi(parm[0].value.unumber);

    return 0;
}

static int pwm_handle_lwi_command(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    api_pwm_handle_lwi();
    return 0;
}

static int pwm_handle_sfp_rx_command(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{

    api_pwm_handle_sfp_rx_enable(parm[0].value.unumber);
    return 0;
}

static int pwm_handle_sfp_tx_command(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    
    api_pwm_handle_sfp_tx_enable(parm[0].value.unumber);
    return 0;
}

static int pwm_handle_lsi_command(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{    
    api_pwm_handle_lsi();
    return 0;
}

static int pwm_handle_ldi_command(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{       
    api_pwm_handle_ldi();

    return 0;
}

static int pwm_handle_lpi_command(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{       
    api_pwm_handle_lpi();

    return 0;
}


void pon_pwm_initialize_shell(bdmfmon_handle_t driver_dir)
{
    pon_pwm_dir = bdmfmon_dir_add(driver_dir, "pon_pwm", "PON Power Management", NULL);
    if (!pon_pwm_dir)
    {
            bdmf_session_print(NULL, "Failed creating pon_pwm directory\n");
            return;
    }

    BDMFMON_MAKE_CMD_NOPARM(pon_pwm_dir, "status", "get status", pwm_print_status_command);
    BDMFMON_MAKE_CMD_NOPARM(pon_pwm_dir, "state", "get state", pwm_print_state_command);   

    BDMFMON_MAKE_CMD_NOPARM(pon_pwm_dir, "stack_mode", "get stack mode", pwm_get_stack_mode_command);   

    BDMFMON_MAKE_CMD(pon_pwm_dir, "psc", "PON State Change", pwm_pon_state_change_command,
        BDMFMON_MAKE_PARM_RANGE("old_state", "old_state", BDMFMON_PARM_HEX, 0, 1, 9),
        BDMFMON_MAKE_PARM_RANGE("new_state", "new_state", BDMFMON_PARM_HEX, 0, 1, 9));

    BDMFMON_MAKE_CMD_NOPARM(pon_pwm_dir, "swsleep", "Set WSleep mode", pwm_set_sm_wsleep_mode_command);

    BDMFMON_MAKE_CMD_NOPARM(pon_pwm_dir, "saon", "Set SA On", pwm_handle_sa_on_command);

    BDMFMON_MAKE_CMD_NOPARM(pon_pwm_dir, "saoff", "Set SA Off", pwm_handle_sa_off_command);

    BDMFMON_MAKE_CMD(pon_pwm_dir, "fwi", "FWI control", pwm_handle_fwi_command,
        BDMFMON_MAKE_PARM_ENUM("fwi", "fwi: [on | off]", bdmfmon_enum_bool_table, 0));

    BDMFMON_MAKE_CMD_NOPARM(pon_pwm_dir, "lwi", "Send LWI", pwm_handle_lwi_command);

    BDMFMON_MAKE_CMD(pon_pwm_dir, "sfp_rx", "SFP Rx control", pwm_handle_sfp_rx_command,
        BDMFMON_MAKE_PARM_ENUM("sfp_rx", "sfp_rx): [on | off]", bdmfmon_enum_bool_table, 0));
        
    BDMFMON_MAKE_CMD(pon_pwm_dir, "sfp_tx", "SFP Tx control", pwm_handle_sfp_tx_command,
        BDMFMON_MAKE_PARM_ENUM("sfp_tx", "sfp_tx: [on | off]", bdmfmon_enum_bool_table, 0));


    BDMFMON_MAKE_CMD_NOPARM(pon_pwm_dir, "lsi", "Send LSI", pwm_handle_lsi_command);

    BDMFMON_MAKE_CMD_NOPARM(pon_pwm_dir, "ldi", "Send LDI", pwm_handle_ldi_command);

    BDMFMON_MAKE_CMD_NOPARM(pon_pwm_dir, "lpi", "Send LPI", pwm_handle_lpi_command);

}

void pon_pwm_exit_shell()
{
    if (pon_pwm_dir)
    {
        bdmfmon_token_destroy(pon_pwm_dir);
        pon_pwm_dir = NULL;
    }
}

#endif



