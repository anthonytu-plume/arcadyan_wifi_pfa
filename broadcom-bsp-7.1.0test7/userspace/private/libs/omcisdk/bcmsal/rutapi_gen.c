/***********************************************************************
 *
 *  Copyright (c) 2024 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:omcid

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
 *
 ************************************************************************/

/*****************************************************************************
*    Description:
*
*      OMCI Wrapper (OW) System Configuration/Adaptation Layer (SAL)
*      implementation - generic functions that can work in CMS/BDK/BASESHELL.
*
*****************************************************************************/

#if defined(OMCISAL_GEN_1)

/* ---- Include Files ----------------------------------------------------- */

#include <pthread.h>
#include <fcntl.h>
#include "omcisdk_dts.h"
#include "owsvc_api.h"
#include "omcipm_drv_api.h"
#include "owrut_bcmapi.h"
#include "owrut_util.h"
#include "bcm_boarddriverctl.h"
#include "bcm_boardutils.h"

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include "rut_util.h"
#include "rut_iptables.h"   /* Header file for both iptables and nftables. */
#if defined(BRCM_CMS_BUILD)
#include "owrut_cmsapi.h"
#else /* BRCM_CMS_BUILD */
#include "owrut_bdkapi.h"
#endif /* BRCM_CMS_BUILD */
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  owapi_rut_initAppCfgData
*  PURPOSE:   Get OmciSysConf parameters used by OMCI handler.
*             Also perform SAL initialization.
*  PARAMETERS:
*      omciCfgDataP - pointer to OmciSysConf.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owapi_rut_initAppCfgData(OmciSysConf *omciCfgDataP __attribute__((unused)))
{
#if defined(OMCISAL_GPONDM_1)
    dmBCM_init(omciCfgDataP);
#endif /* OMCISAL_GPONDM_1 */

    /* Other misc. initializations. */
#if defined(OMCISAL_SWDL_1)
    swdl_initSwImgInfo();
#endif /* OMCISAL_SWDL_1 */

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#ifndef SUPPORT_NF_TABLES
    rutIpt_qosLoadModule();
#endif /* SUPPORT_NF_TABLES */
#endif /* SUPPORT_NF_TABLES */

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_tmctl_getQueueScheme
*  PURPOSE:   Get both TM queue owner and mapping scheme.
*  PARAMETERS:
*      owner - pointer to queue owner.
*      scheme - pointer to queue mapping scheme.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owapi_rut_tmctl_getQueueScheme(UINT32 *owner, UINT32 *scheme)
{
#if defined(BRCM_CMS_BUILD)
    return cms_getQueueScheme(owner, scheme);
#elif defined(BRCM_BDK_BUILD)
    return bdk_getQueueScheme(owner, scheme);
#else
    /* BASESHELL. */
    *owner = TMCTL_OWNER_BH;
    *scheme = OMCI_QID_PRIO_MAP_DFLT;
    return CMSRET_SUCCESS;
#endif /* BRCM_CMS_BUILD */
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_doSystemAction
*  PURPOSE:   Execute a shell command.
*  PARAMETERS:
*      task - calling task name string.
*      cmd - shell command string.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owapi_rut_doSystemAction(const char *task, char *cmd)
{
    owrut_doSystemAction(task, cmd);
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_doSystemActionWithTimeout
*  PURPOSE:   Execute a shell command. Limit waiting by predefined timeout.
*  PARAMETERS:
*      task - calling task name string.
*      cmd - shell command string.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owapi_rut_doSystemActionWithTimeout(
  const char *task __attribute__((unused)),
  char *cmd __attribute__((unused)))
{
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
    return rut_doSystemActionWithTimeout(task, cmd);
#else
    omciLog_notice("Not implemented");
    return CMSRET_SUCCESS;
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_reboot
*  PURPOSE:   Perform a reboot.
*  PARAMETERS:
*      rebootInfoP - reboot information.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owapi_rut_reboot(OmciRebootInfo *rebootInfoP)
{
    RebootReasonType rebootReason;

    if (rebootInfoP->slotId != 0)
    {
        return;
    }

    /* Format reboot reason. */
    switch (rebootInfoP->reason)
    {
        case REBOOT_REASON_REBOOT:
            rebootReason = REBOOT_REASON_MANAGEMENT_REBOOT;
            break;
        case REBOOT_REASON_ACTIMG:
            rebootReason = REBOOT_REASON_SOFTWARE_UPGRADE;
            break;
        default:
            omciLog_error("Unknown reboot reason(%d)\n", rebootInfoP->reason);
            rebootReason = REBOOT_REASON_NULL;
            break;
    }

    /* ONU reboot. */
    bcmUtl_loggedBusybox_reboot("omcid", rebootReason);
}

/*****************************************************************************
*  FUNCTION:  rut_sendMibResetToMcpd
*  PURPOSE:   Send OMCI MIB reset command to MCPD (multicast process).
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      mcpd does not support CMS_MSG_OMCI_MCPD_MIB_RESET anymore.
*      However, mcpd can receive a MCPD_CTL_CMD_OMCI_MIB_RESET via mcpctl,
*      but there is no response msg like in cmsMsg_sendAndGetReply().
*      The OLT normally expects an OMCI response within 1 second, so just
*      execute the "mcpctl mibreset" and return ASAP.
*****************************************************************************/
void rut_sendMibResetToMcpd(void)
{
    omciLog_notice("system(mcpctl mibreset)");
    salSystemAction("mcpctl mibreset");
    omciLog_notice("exit");
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_announceMibreset
*  PURPOSE:   Announce OMCI MIB reset to external modules.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owapi_rut_announceMibreset(void)
{
    CmsRet ret = CMSRET_SUCCESS;

#if defined(BRCM_CMS_BUILD) && defined(OMCISAL_VOICE_1)
    /* Notify the voice application. */
    ret = cms_sendMibResetToVoip();
#endif /* OMCISAL_VOICE_1 */

#if (defined(OMCISAL_MCAST_1) || defined (OMCISAL_MCAST_2))
    /* Notify MCPD. */
    rut_sendMibResetToMcpd();
#endif /* OMCISAL_MCAST_1 || OMCISAL_MCAST_2 */

#if defined(OMCISAL_GPONDM_1)
    /*
     * Bulk-delete all GEM port DB objects in one pass for better performance.
     * The per-GEM salUpdateGem(DELETE) calls are suppressed during MIB reset,
     * so this is the only cleanup point.
     *
     * A failure here is non-fatal: MIB reset proceeds and the OMCI MIB
     * objects are still deleted.
     */
    if (owapi_rut_deleteAllGemData() != CMSRET_SUCCESS)
    {
        omciLog_error("Failed to delete GEM DB entries during MIB reset");
    }
#endif /* OMCISAL_GPONDM_1 */

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_terminateProcess
*  PURPOSE:   Terminate a process.
*  PARAMETERS:
*      pid - PID of the process to be terminated.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owapi_rut_terminateProcess(SINT32 pid)
{
    CmsRet ret = CMSRET_SUCCESS;

    if (pid == CMS_INVALID_PID)
    {
        omciLog_error("Invalid pid %d", pid);
        return;
    }

    terminateApp("process", pid, ret);
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_getDnsStats
*  PURPOSE:   GET DNS related statistics.
*  PARAMETERS:
*      dnsStatsP - pointer to DNS statistics.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS owapi_rut_getDnsStats(BCM_OMCI_PM_IP_HOST_COUNTER *dnsStatsP)
{
    if (dnsStatsP == NULL)
    {
        omciLog_error("Invalid input, dnsStatsP is NULL");
        return OMCI_PM_STATUS_PARAMETER_ERROR;
    }

    /* Placeholder, add code here to collect the counters. */
    dnsStatsP->dnsErrors = 0;

    return OMCI_PM_STATUS_SUCCESS;
}

#endif /* OMCISAL_GEN_1 */
