/* 
* <:copyright-BRCM:2007:proprietary:gpon
* 
*    Copyright (c) 2007 Broadcom 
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

#include <bcm_OS_Deps.h>
#include <linux/bcm_log.h>
#include "bcm_gponBasicDefs.h"
#include "bcm_omci.h"
#include "bcm_ploamPortCtrl.h"
#include "bcm_ploam.h"
#include "pon_sm_common.h"
#include "gpon_trx.h"
#include "bcm_gponGenl.h"

extern int rdpa_gpon_declare_and_register_to_bdmf(void);
extern void rdpa_gpon_bdmf_unregister(void);
extern void ponmac_drv_init(void);
extern void ponmac_drv_uninit(void);
extern int rdpa_gpon_init_stack(PON_MAC_MODE stack_mode);
extern void rdpa_gpon_exit_stack(void);
extern int rdpa_gpon_irq_disconnect(void);
extern int bcm_ploamPortCtrlRemoveOmciPort(void);
extern PON_SM_CALLBACK_FUNC pon_sm_cb;

union
{
    uint32_t flags;
    struct {
        uint32_t rdpa_gpon_declare_and_register_to_bdmf_done : 1;
        uint32_t rdpa_gpon_init_stack_done : 1;
        uint32_t ploam_create : 1;
        uint32_t trx_init : 1;
        uint32_t omci_create_done : 1;
        uint32_t gpon_genl_init : 1;
        uint32_t enable_interrupts : 1;
    };
} bcm_init_state = {};

void bcm_uninitDriver(void)
{
    int ret;

    BCM_LOG_DEBUG(BCM_LOG_ID_GPON, "GPON drivers uninitialization (0x%08x)", bcm_init_state.flags);
    if (bcm_init_state.enable_interrupts)
    {
        ret = pon_sm_cb.enable_interrupts(false, false);
        if (ret)
            BCM_LOG_ERROR(BCM_LOG_ID_GPON, "enable_interrupts(1, 1) failed: ret=%d", ret);
    }
    if (bcm_init_state.gpon_genl_init)
        gpon_genl_uninit();
    if (bcm_init_state.omci_create_done)
    {
        bcm_ploamPortCtrlRemoveOmciPort();
        bcm_omciDelete();
    }
    if (bcm_init_state.trx_init)
        trx_uninit();
    if (bcm_init_state.ploam_create)
        bcm_ploamDelete();
    if (bcm_init_state.rdpa_gpon_init_stack_done)
        rdpa_gpon_exit_stack();
    if (bcm_init_state.rdpa_gpon_declare_and_register_to_bdmf_done)
    {
        /*
        The interrupts are disconnected by the rdpa_gpon_exit_stack function.
        The BDMF driver is unregistered by the rdpa_gpon_bdmf_unregister function.rdpa_gpon_irq_disconnect()
        */
        rdpa_gpon_bdmf_unregister();
    }
    BCM_LOG_DEBUG(BCM_LOG_ID_GPON, "GPON drivers uninitialization done");
}

int bcm_initDriver(PON_MAC_MODE stack_mode)
{
    int ret;

    BCM_LOG_INFO(BCM_LOG_ID_GPON, "GPON drivers initialization");
    ret = rdpa_gpon_declare_and_register_to_bdmf();
    if (ret < 0) 
    {
        BCM_LOG_ERROR(BCM_LOG_ID_GPON, "GPON registration to BDMF failed: ret=%d", ret);
        goto error;
    }
    bcm_init_state.rdpa_gpon_declare_and_register_to_bdmf_done = 1;

    ret = rdpa_gpon_init_stack(stack_mode);
    if (ret < 0) 
    {
        BCM_LOG_ERROR(BCM_LOG_ID_GPON, "Init stack failed: ret=%d", ret);
        goto error;
    }
    bcm_init_state.rdpa_gpon_init_stack_done = 1;

    ret = bcm_ploamCreate();
    if (ret) 
    {
        BCM_LOG_ERROR(BCM_LOG_ID_GPON, "Ploam create failed.");
        goto error;
    }

    bcm_init_state.ploam_create = 1;
    /* relies on rdpa_gpon which is created in bcm_ploamCreate
       Beware not call trx api before this was called (i.e from stack init)!
    */
    if (trx_init())
    {
        BCM_LOG_ERROR(BCM_LOG_ID_GPON, "trx_init failed.");
        goto error;
    }

    bcm_init_state.trx_init = 1;
    ret = bcm_omciCreate();
    if (ret) 
    {
        BCM_LOG_ERROR(BCM_LOG_ID_GPON, "Omci create failed.");
        goto error;
    }

    bcm_init_state.omci_create_done = 1;

    /* Initialize ploam BEFORE registering genl family.
     * This ensures ploamUsrStatep->initialized is set before any genl
     * messages can be received, avoiding the BCM_ASSERT in ploam_do_genlCmd().
     */
    bcm_ploamInit(1);

    ret = gpon_genl_init();
    if (ret) 
    {
        BCM_LOG_ERROR(BCM_LOG_ID_GPON, "Gpon genl init failed.");
        goto error;
    }

    bcm_init_state.gpon_genl_init = 1;

    ret = pon_sm_cb.enable_interrupts(true, true);
    if (ret)
        BCM_LOG_ERROR(BCM_LOG_ID_GPON, "enable_interrupts(1, 1) failed: ret=%d", ret);

    bcm_init_state.enable_interrupts = 1;

    BCM_LOG_INFO(BCM_LOG_ID_GPON, "GPON drivers initialization done");

    return 0;
error:
    bcm_uninitDriver();
    return -1;
}

static int __init gponModuleCreate(void) 
{
    ponmac_drv_init();
    return 0;
}

static void __exit gponModuleDelete(void) 
{
    ponmac_drv_uninit();
}

MODULE_DESCRIPTION("Broadcom GPON Driver");
MODULE_LICENSE("Proprietary");
module_init(gponModuleCreate);
module_exit(gponModuleDelete);

