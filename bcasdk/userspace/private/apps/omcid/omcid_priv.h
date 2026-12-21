/***********************************************************************
 *
 *  Copyright (c) 2015 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2015:proprietary:omcid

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
*      OMCID local header file.
*
*****************************************************************************/

#ifndef OMCID_PRIV_H
#define OMCID_PRIV_H

/* ---- Include Files ----------------------------------------------------- */

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include "cms_msg.h"
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */

#include "owsvc_api.h"
#include "omcid.h"
#include "omcid_capture.h"
#include "omcid_helper.h"
#include "omcid_msg.h"
#include "omcid_pm.h"
#include "omcid_swdl.h"
#include "omcid_mibhelper.h"
#include "omcid_msghelper.h"
#include "omcid_debug.h"
#include "omcid_pm_timer.h"
#include "omcid_ipc_priv.h"
#include "omcipm_ipc_priv.h"


/* ---- Constants and Types ----------------------------------------------- */

/* Input to the ONU model path handling state machine. */
typedef enum
{
    OMCISM_INPUT_CSD = 0, /* Create/Set/Delete OMCI command. */
    OMCISM_INPUT_TIMER,
    OMCISM_INPUT_MIBRESET
} OmciStateInput;

typedef struct
{
    CmsEntityId entityId;
    SINT32 shmId;
    UBOOL8 isDistributedMdm;
    UBOOL8 useConfiguredLogLevel;
} OmciCmsBdKContext;


/* ---- Macro API definitions --------------------------------------------- */

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#define omciLog_setLevel(level) \
{ \
    bcmuLog_setLevel((UINT32)level); \
    cmsLog_setLevel((CmsLogLevel)level); \
}

#define omciLog_setHdrMask(hdrMask) \
{ \
    bcmuLog_setHdrMask(hdrMask); \
    cmsLog_setHeaderMask(hdrMask); \
}

#define omciLog_setDest(dest) \
{ \
    bcmuLog_setDestMask(cmsLog_dest_to_mask(dest)); \
    cmsLog_setDestination((CmsLogDestination)dest); \
}
#else /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */
#define omciLog_setLevel(level) bcmuLog_setLevel((UINT32)level)
#define omciLog_setHdrMask(hdrMask) bcmuLog_setHdrMask(hdrMask)
#define omciLog_setDestMask(destMask) bcmuLog_setDestMask(destMask)
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */

#define omciLog_getLevel   bcmuLog_getLevel
#define omciLog_getHdrMask bcmuLog_getHdrMask


/* ---- Variable Externs -------------------------------------------------- */

extern void *msgHandle;
extern void *tmrHandle;
extern void *pmTmrHandle;

extern OmciCaptureReplay_t OmciCapture;


/* ---- Function Prototypes ----------------------------------------------- */

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
int omcid_cmsmsgHandler(void);
void omcid_sendPostMdmCmsMsg(void);
CmsRet omcid_initCmsBdk(OmciCmsBdKContext *cxtP);
void omcid_cleanupCmsBdk(void);
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */
void omcid_scheduleHandleModelPath(OmciStateInput input);
#if defined(ENABLE_OMCI_MIB_PERSIST)
void omcid_schedulePersistSave(void);
#endif /* ENABLE_OMCI_MIB_PERSIST */
void omcid_setLogLevel(UINT8 logLevel);
UBOOL8 omcid_isExitInProgress(void);


#endif /* OMCID_PRIV_H */
