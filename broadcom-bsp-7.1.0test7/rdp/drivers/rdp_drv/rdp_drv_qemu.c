/*
<:copyright-BRCM:2020:proprietary:standard

   Copyright (c) 2020 Broadcom
   All Rights Reserved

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
*/


#if defined(USE_BDMF_SHELL) && defined(CONFIG_BRCM_QEMU)
#include "rdp_drv_shell.h"
#include "rdp_drv_qemu.h"
#include "rdp_drv_rnr.h"
#include "rdp_drv_sbpm.h"
#include "rdp_drv_xpm.h"
#include "rdp_drv_qm.h"
#include "rdp_drv_bbh_tx.h"

bdmfmon_handle_t drv_qemu_dir;

extern volatile uint32_t * dpi_psimtime;
extern volatile uint32_t * dpi_trigger;

static int _rdp_drv_qemu_qemu_send_data(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_session_print(session, "Signalling emulator to start sending packet data at simtime = %d\n", *dpi_psimtime);
    *dpi_trigger = 0x18675309;
    return 0;
}

static int _rdp_drv_qemu_qemu_send_data_waves(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_session_print(session, "Signalling emulator to start sending packet data and save waves at simtime = %d\n", *dpi_psimtime);
    *dpi_trigger = 0x98675309;
    return 0;
}


static int _rdp_drv_qemu_qemu_dump_waves(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_session_print(session, "Signalling emulator to save waves at simtime = %d\n", *dpi_psimtime);
    *dpi_trigger = 0x88675309;
    while (*dpi_trigger)
    { 
        // Wait for value to be reset to 0
    }

    return 0;
}


int drv_qemu_cli_init(bdmfmon_handle_t driver_dir)
{
    drv_qemu_dir = bdmfmon_dir_add(driver_dir, "qemu", "QEMU emulation specific", NULL);

    BDMFMON_MAKE_CMD_NOPARM(drv_qemu_dir, "qdata", "signal emulation to start data",
        (bdmfmon_cmd_cb_t )_rdp_drv_qemu_qemu_send_data);
    BDMFMON_MAKE_CMD_NOPARM(drv_qemu_dir, "qdataw", "signal emulation to start data and save waveforms for rtl debug",
        (bdmfmon_cmd_cb_t )_rdp_drv_qemu_qemu_send_data_waves);
    BDMFMON_MAKE_CMD_NOPARM(drv_qemu_dir, "dumpw", "signal emulation to save waveforms for rtl debug",
        (bdmfmon_cmd_cb_t )_rdp_drv_qemu_qemu_dump_waves);

    return 0;
}

void drv_qemu_cli_exit(void)
{
    if (drv_qemu_dir)
    {
        bdmfmon_token_destroy(drv_qemu_dir);
        drv_qemu_dir = NULL;
    }
}

#endif
