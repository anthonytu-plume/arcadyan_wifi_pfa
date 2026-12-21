/***********************************************************************
 *
 *  Copyright (c) 2018 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:omcid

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
*      OMCI PM lib synchronization functions.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omci_pm_priv.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define omci_pm_getListPtr()    &adminStateLL;


/* ---- Private Function Prototypes --------------------------------------- */

static void omci_adminstate_dump(OMCIPM_ADMIN_ENTRY *entryP);


/* ---- Private Variables ------------------------------------------------- */

/*
 * Administrative state list. The PM lib maintains its copy of resource
 * admin state to minimize the run-time look up on the OMCI MIB.
 */
static BCM_COMMON_DECLARE_LL(adminStateLL);


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  omci_pm_admin_get
*  PURPOSE:   Get admin state of the given OMCI object.
*  PARAMETERS:
*      oid - oid.
*      meId - ME id.
*  RETURNS:
*      Admin state.
*  NOTES:
*      None.
*****************************************************************************/
UINT8 omci_pm_admin_get(UINT16 oid, UINT16 meId)
{
    OMCIPM_ADMIN_ENTRY *entryP = omci_pm_admin_find(oid, meId);

    if (entryP != NULL)
    {
        return entryP->adminState;
    }

    return ME_ADMIN_STATE_UNLOCKED;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_admin_find
*  PURPOSE:   Find whether a given PM admin entry exists.
*  PARAMETERS:
*      oid - oid.
*      meId - ME id.
*  RETURNS:
*      Pointer to the entry.
*  NOTES:
*      None.
*****************************************************************************/
POMCIPM_ADMIN_ENTRY omci_pm_admin_find(UINT16 oid, UINT16 meId)
{
    OMCIPM_ADMIN_ENTRY *entryP = BCM_COMMON_LL_GET_HEAD(adminStateLL);

    while (entryP != NULL)
    {
        if ((entryP->oid == oid) && (entryP->meId == meId))
        {
            break;
        }

        entryP = BCM_COMMON_LL_GET_NEXT(entryP);
    }

    return entryP;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_admin_create
*  PURPOSE:   Create PM admin state entry.
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*      adminState - administrative state.
*  RETURNS:
*      OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS omci_pm_admin_create(UINT16 oid, UINT16 meId,
  UINT8 adminState)
{
    OMCIPM_ADMIN_ENTRY *entryP = NULL;

    entryP = omci_pm_admin_find(oid, meId);
    if (entryP != NULL)
    {
        entryP->adminState = adminState;
        return OMCI_PM_STATUS_SUCCESS;
    }

    entryP = (OMCIPM_ADMIN_ENTRY*)omciMem_alloc(sizeof(OMCIPM_ADMIN_ENTRY));
    if (entryP != NULL)
    {
        entryP->oid = oid;
        entryP->meId = meId;
        entryP->adminState = adminState;
        BCM_COMMON_LL_APPEND(&adminStateLL, entryP);
    }
    else
    {
        omciLog_error("omciMem_alloc() failed");
        return OMCI_PM_STATUS_ERROR;
    }

    return OMCI_PM_STATUS_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_admin_set
*  PURPOSE:   Set PM admin state.
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*      adminState - administrative state.
*  RETURNS:
*      OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS omci_pm_admin_set(UINT16 oid, UINT16 meId,
  UINT8 adminState)
{
    OMCIPM_ADMIN_ENTRY *entryP = NULL;

    entryP = omci_pm_admin_find(oid, meId);
    if (entryP != NULL)
    {
        entryP->adminState = adminState;
    }
    else
    {
        omciLog_debug("omci_pm_admin_find() failed, oidMeId(%u,%u)",
          oid, meId);
        return OMCI_PM_STATUS_ERROR;
    }

    return OMCI_PM_STATUS_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_admin_releaseall
*  PURPOSE:   Release all pm admin state entries.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_admin_releaseall(void)
{
    OMCIPM_ADMIN_ENTRY *entryP = NULL;
    OMCIPM_ADMIN_ENTRY *nextP = NULL;

    entryP = BCM_COMMON_LL_GET_HEAD(adminStateLL);

    while (entryP != NULL)
    {
        nextP = BCM_COMMON_LL_GET_NEXT(entryP);
        BCM_COMMON_LL_REMOVE(&adminStateLL, entryP);
        omciMem_freeAndNullPtr(entryP);
        entryP = nextP;
    }

    BCM_COMMON_LL_INIT(&adminStateLL);
}

/*****************************************************************************
*  FUNCTION:  omci_adminstate_dump
*  PURPOSE:   Dump the given admin state record.
*  PARAMETERS:
*      thresholdEntryPtr - pointer to the threshold record.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omci_adminstate_dump(OMCIPM_ADMIN_ENTRY *entryP)
{
    pmPrintf("\n");
    pmPrintf("  Ptr: %p, oidMeId: (%4d, %5d), state: (%s)\n",
      entryP, entryP->oid, entryP->meId,
      (entryP->adminState == 0)? "unlock" : "lock");
}

/*****************************************************************************
*  FUNCTION:  omci_pm_admin_dumpAll
*  PURPOSE:   Dump all admin state records.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_admin_dumpAll(void)
{
    OMCIPM_ADMIN_ENTRY *entryP = NULL;

    pmPrintf("\n-----------------------------------------------------\n");
    pmPrintf("PM admin state: \n");

    entryP = BCM_COMMON_LL_GET_HEAD(adminStateLL);

    while (entryP != NULL)
    {
        omci_adminstate_dump(entryP);

        entryP = BCM_COMMON_LL_GET_NEXT(entryP);
    }

    pmPrintf("-----------------------------------------------------\n");
}
