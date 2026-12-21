/***********************************************************************
 *
 *  Copyright (c) 2016 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2016:proprietary:omcid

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
*      OMCI resource data functions related to service.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "owsvc_api.h"
#include "common_ellist.h"
#include "omci_objectid.h"
#include "omci_dm_res.h"
#include "omci_dm_local.h"
#include "omciutl_cmn.h"
#include "omcicust_defs.h"


/* ---- Private Constants and Types --------------------------------------- */

typedef struct
{
    /* OMCI data service provisioning status on veip. */
    UBOOL8 veipOperStatusUp;
    UBOOL8 veipOperStatusToPublish;
    /* Multicast control (IGMP/MLD) needs re-configuration. */
    UBOOL8 mcastCtrlUpdated;
} OmciDmProvInfo;


/* ---- Macro API definitions --------------------------------------------- */

#define getVeipOperStatus() \
  (omciDmProvInfo.veipOperStatusUp)
#define setVeipOperStatus(_v) \
  (omciDmProvInfo.veipOperStatusUp = (_v))
#define getVeipOperStatusToPublishFlag() \
  (omciDmProvInfo.veipOperStatusToPublish)
#define setVeipOperStatusToPublishFlag(_v) \
  (omciDmProvInfo.veipOperStatusToPublish = (_v))
#define getMcastCtrlUpdatedFlag() \
  (omciDmProvInfo.mcastCtrlUpdated)
#define setMcastCtrlUpdatedFlag(_v) \
  (omciDmProvInfo.mcastCtrlUpdated = (_v))


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */

static OmciDmProvInfo omciDmProvInfo = {FALSE, FALSE, FALSE};

static OMCI_INSIGHT_PROBE_CALLBACK omciInsightProbeCbFunc = NULL;


/* ---- Functions --------------------------------------------------------- */


UBOOL8 omciDm_getVeipOperStatusToPublishFlag(UBOOL8 *statusP)
{
    *statusP = getVeipOperStatus();
    return getVeipOperStatusToPublishFlag();
}

void omciDm_setVeipOperStatusToPublishFlag(UBOOL8 flag)
{
    setVeipOperStatusToPublishFlag(flag);
}

void omciDm_setVeipOperStatus(UBOOL8 mode)
{
    if (getVeipOperStatus() != mode)
    {
        setVeipOperStatusToPublishFlag(TRUE);
    }

    setVeipOperStatus(mode);
}

void omciDm_setMcastCtrlUpdateFlag(UBOOL8 flag)
{
    setMcastCtrlUpdatedFlag(flag);
}

UBOOL8 omciDm_getMcastCtrlUpdateFlag(void)
{
    return getMcastCtrlUpdatedFlag();
}

void omciDm_dumpOmciProvInfo(void)
{
    dmPrintf("-----------------------------------------------------\n");
    dmPrintf("OMCI provisioning status:\n\n");
    dmPrintf("veipOperStatusUp        : %d\n", getVeipOperStatus());
    dmPrintf("veipOperStatusToPublish : %d\n", getVeipOperStatusToPublishFlag());
    dmPrintf("mcastCtrlUpdated        : %d\n", getMcastCtrlUpdatedFlag());

    dmPrintf("\n");
}

void omciDm_registerInsightProbeCb(OMCI_INSIGHT_PROBE_CALLBACK cbFuncP)
{
    omciInsightProbeCbFunc = cbFuncP;
}

OMCI_INSIGHT_PROBE_CALLBACK getOmciInsightProbeCbFunc(void)
{
    return omciInsightProbeCbFunc;
}
