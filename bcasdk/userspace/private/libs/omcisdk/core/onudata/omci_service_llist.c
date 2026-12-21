/***********************************************************************
 *
 *  Copyright (c) 2010 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:omcid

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
*      Functions to maintain OMCI service rules (applicable to ONU/RG mode).
*
*****************************************************************************/

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "rut_mib_vlan.h"
#include "omci_service_llist.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

#ifdef OMCI_SERVICE_DUMP
void omci_service_dump(void);
#endif


/* ---- Private Variables ------------------------------------------------- */

static BCM_COMMON_DECLARE_LL(omciServiceLL);
static UINT32 omci_service_num = 0;


/* Local OMCI Service LList functions. */

/*****************************************************************************
*  FUNCTION:  freeOmciServiceEntry
*  PURPOSE:   Free up the given service entry memory.
*  PARAMETERS:
*      omciServiceEntry - pointer to the service entry.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void freeOmciServiceEntry(POMCI_SERVICE_ENTRY omciServiceEntry)
{
    omciDebugPrint(OMCI_DEBUG_MODULE_RULE,
      "===> freeOmciServiceEntry, gemPortIndex=%d, gemPortId=%d, pbits=%d, "
      "vlanId=%d, ifName=%s\n",
      omciServiceEntry->service.linkParams.gemPortIndex,
      omciServiceEntry->service.linkParams.portID,
      omciServiceEntry->service.serviceParams.pbits,
      omciServiceEntry->service.serviceParams.vlanId,
      omciServiceEntry->service.l2Ifname);

    omciMem_freeAndNullPtr(omciServiceEntry);
}

/*****************************************************************************
*  FUNCTION:  allocOmciServiceEntry
*  PURPOSE:   Allocate a service entry.
*  PARAMETERS:
*      pService - pointer to service message.
*  RETURNS:
*      POMCI_SERVICE_ENTRY.
*  NOTES:
*      None.
*****************************************************************************/
static POMCI_SERVICE_ENTRY allocOmciServiceEntry(
  const OmciServiceMsgBody *pService)
{
    POMCI_SERVICE_ENTRY omciServiceEntry = NULL;

    omciServiceEntry = omciMem_alloc(sizeof(OMCI_SERVICE_ENTRY));

    if (omciServiceEntry != NULL)
    {
        memcpy(&(omciServiceEntry->service), pService,
          sizeof(OmciServiceMsgBody));
    }

    return omciServiceEntry;
}

/*****************************************************************************
*  FUNCTION:  freeAllOmciServiceEntry
*  PURPOSE:   Free all service entries.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void freeAllOmciServiceEntry(void)
{
    POMCI_SERVICE_ENTRY omciServiceEntry = NULL;
    POMCI_SERVICE_ENTRY nextOmciServiceEntry = NULL;

    omciServiceEntry = BCM_COMMON_LL_GET_HEAD(omciServiceLL);

    while (omciServiceEntry)
    {
        nextOmciServiceEntry = BCM_COMMON_LL_GET_NEXT(omciServiceEntry);
        BCM_COMMON_LL_REMOVE(&omciServiceLL, omciServiceEntry);
        freeOmciServiceEntry(omciServiceEntry);
        omciServiceEntry = nextOmciServiceEntry;
    };

    BCM_COMMON_LL_INIT(&omciServiceLL);
}

/*****************************************************************************
*  FUNCTION:  findOmciServiceEntryExactMatch
*  PURPOSE:   Find a service entry that exactly matches the input.
*  PARAMETERS:
*      serviceBody - pointer to input service message.
*  RETURNS:
*      POMCI_SERVICE_ENTRY.
*  NOTES:
*      None.
*****************************************************************************/
static POMCI_SERVICE_ENTRY findOmciServiceEntryExactMatch(
  const OmciServiceMsgBody *serviceBody)
{
    POMCI_SERVICE_ENTRY searchEntry = BCM_COMMON_LL_GET_HEAD(omciServiceLL);

    while (searchEntry)
    {
        if (memcmp(&searchEntry->service, serviceBody,
          sizeof(OmciServiceMsgBody)) == 0)
        {
            omciDebugPrint(OMCI_DEBUG_MODULE_RULE,
              "===> Identical entry exists, "
              "gemPortIndex=%d, gemPortId=%d, serviceType=%d, "
              "pbits=%d, vlanId=%d, status=%d, ifName=%s\n",
              searchEntry->service.linkParams.gemPortIndex,
              searchEntry->service.linkParams.portID,
              searchEntry->service.linkParams.serviceType,
              searchEntry->service.serviceParams.pbits,
              searchEntry->service.serviceParams.vlanId,
              searchEntry->service.serviceParams.serviceStatus,
              searchEntry->service.l2Ifname);
            break;
        }
        searchEntry = BCM_COMMON_LL_GET_NEXT(searchEntry);
    }

    return searchEntry;
}

/*****************************************************************************
*  FUNCTION:  findNextOmciServiceEntry
*  PURPOSE:   Return service entry that has parameters matched with the
*             given parameters. If startEntry is NULL then search from
*             beginning, otherwise search from startEntry + 1.
*  PARAMETERS:
*      pbits - pbit value.
*      vlanId - VLAN id.
*      ifName - VLAN interface name.
*      startEntry - starting entry.
*  RETURNS:
*      POMCI_SERVICE_ENTRY.
*  NOTES:
*      None.
*****************************************************************************/
static POMCI_SERVICE_ENTRY findNextOmciServiceEntry(const SINT32 pbits,
  const SINT32 vlanId, const char *ifName,
  const POMCI_SERVICE_ENTRY startEntry)
{
    POMCI_SERVICE_ENTRY omciServiceEntry = NULL;
    UBOOL8 found = FALSE;
    SINT32 entryVlanId;
    SINT32 entryPbits;

    if ((ifName == NULL) || (strlen(ifName) == 0))
    {
        omciLog_error("Invalid ifName");
        return NULL;
    }

    if (startEntry != NULL)
    {
        /* Move pointer to start entry + 1. */
        omciServiceEntry = BCM_COMMON_LL_GET_NEXT(startEntry);
    }
    else
    {
        /* Move pointer to head. */
        omciServiceEntry = BCM_COMMON_LL_GET_HEAD(omciServiceLL);
    }

    while (omciServiceEntry)
    {
        entryVlanId = omciServiceEntry->service.serviceParams.vlanId;
        entryPbits = omciServiceEntry->service.serviceParams.pbits;

        if ((pbits == OMCI_FILTER_DONT_CARE && vlanId == OMCI_FILTER_DONT_CARE) ||
          (entryVlanId == OMCI_FILTER_DONT_CARE && entryPbits == OMCI_FILTER_DONT_CARE))
        {
            found = (strcmp(omciServiceEntry->service.l2Ifname, ifName) == 0);
        }
        else if ((pbits == OMCI_FILTER_DONT_CARE) || (entryPbits == OMCI_FILTER_DONT_CARE))
        {
            found = ((omciServiceEntry->service.serviceParams.vlanId == vlanId) &&
              (strcmp(omciServiceEntry->service.l2Ifname, ifName) == 0));
        }
        else if ((vlanId == OMCI_FILTER_DONT_CARE) || (entryVlanId == OMCI_FILTER_DONT_CARE))
        {
            found = ((omciServiceEntry->service.serviceParams.pbits == pbits) &&
              (strcmp(omciServiceEntry->service.l2Ifname, ifName) == 0));
        }
        else
        {
            found = ((omciServiceEntry->service.serviceParams.pbits == pbits) &&
              (omciServiceEntry->service.serviceParams.vlanId == vlanId) &&
              (strcmp(omciServiceEntry->service.l2Ifname, ifName) == 0));
        }

        if (found == TRUE)
        {
/*
omciDebugPrint(OMCI_DEBUG_MODULE_RULE,
               "===> findNextOmciServiceEntry, pbits=%d, vlanId=%d, ifName=%s is FOUND\n",
               omciServiceEntry->service.pbits, omciServiceEntry->service.vlanId, ifName);
*/
            break;
        }
        omciServiceEntry = BCM_COMMON_LL_GET_NEXT(omciServiceEntry);
    }

    return omciServiceEntry;
}

/*****************************************************************************
*  FUNCTION:  findOmciServiceEntry
*  PURPOSE:    Find a service entry that matches the input.
*  PARAMETERS:
*      pbits - pbit value.
*      vlanId - VLAN id.
*      ifName - VLAN interface name.
*  RETURNS:
*      POMCI_SERVICE_ENTRY.
*  NOTES:
*      None.
*****************************************************************************/
static POMCI_SERVICE_ENTRY findOmciServiceEntry(const SINT32 pbits,
  const SINT32 vlanId, const char *ifName)
{
    return findNextOmciServiceEntry(pbits, vlanId, ifName, NULL);
}

/* Global OMCI Service LList functions. */

/*****************************************************************************
*  FUNCTION:  omci_service_create
*  PURPOSE:   Create service entry.
*  PARAMETERS:
*      pService - pointer to the service message.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet omci_service_create(const OmciServiceMsgBody *pService)
{
    CmsRet ret = CMSRET_SUCCESS;
    POMCI_SERVICE_ENTRY omciServiceEntry = NULL;
    POMCI_SERVICE_ENTRY searchEntry = NULL;

    if (pService == NULL)
    {
        omciLog_error("pService is NULL");
        return CMSRET_INVALID_ARGUMENTS;
    }

    searchEntry = findOmciServiceEntryExactMatch(pService);
    if (searchEntry != NULL)
    {
        omciLog_notice("Identical entry exists, pbits=%d, vlanId=%d, ifName=%s",
          pService->serviceParams.pbits,
          pService->serviceParams.vlanId,
          pService->l2Ifname);
#ifdef OMCI_SERVICE_DUMP
        omci_service_dump();
#endif
        return ret;
    }

    omciServiceEntry = allocOmciServiceEntry(pService);

    /* Allocate a new OMCI Service entry. */

    if (omciServiceEntry != NULL)
    {
        omciLog_notice("Create OMCI Service Entry for pbits=%d, vlanId=%d, "
          "ifName=%s",
          pService->serviceParams.pbits, pService->serviceParams.vlanId,
          pService->l2Ifname);
        BCM_COMMON_LL_APPEND(&omciServiceLL, omciServiceEntry);
        omci_service_num++;
    }
    else
    {
        omciLog_error("Could not allocate OMCI Service Entry memory for "
          "pbits=%d, vlanId=%d, ifName=%s",
          pService->serviceParams.pbits, pService->serviceParams.vlanId,
          pService->l2Ifname);
        ret = CMSRET_RESOURCE_EXCEEDED;
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_RULE,
      "===> omci_service_create, gemPortIndex=%d, gemPortId=%d, pbits=%d, "
      "vlanId=%d, ifName=%s, ret=%d\n",
      pService->linkParams.gemPortIndex, pService->linkParams.portID,
      pService->serviceParams.pbits, pService->serviceParams.vlanId,
      pService->l2Ifname, ret);

#ifdef OMCI_SERVICE_DUMP
    omci_service_dump();
#endif

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omci_service_delete
*  PURPOSE:   Delete service entry for the given input.
*  PARAMETERS:
*      pbits - pbit value.
*      vlanId - VLAN id.
*      ifName - VLAN interface name.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet omci_service_delete(const SINT32 pbits, const SINT32 vlanId,
  const char *ifName)
{
    CmsRet ret = CMSRET_SUCCESS;
    POMCI_SERVICE_ENTRY omciServiceEntry = findOmciServiceEntry(pbits,
      vlanId, ifName);

    if (omciServiceEntry != NULL)
    {
        omciLog_notice("Freeing OMCI Service Entry for pbits=%d, vlanId=%d, "
          "ifName=%s",
          pbits, vlanId, ifName);
        BCM_COMMON_LL_REMOVE(&omciServiceLL, omciServiceEntry);
        freeOmciServiceEntry(omciServiceEntry);
        omci_service_num--;
    }
    else
    {
        omciLog_notice("Could not find OMCI Service Entry for pbits=%d, "
          "vlanId=%d, ifName=%s",
          pbits, vlanId, ifName);
        ret = CMSRET_OBJECT_NOT_FOUND;
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_RULE,
      "===> omci_service_delete, pbits=%d, vlanId=%d, ifName=%s, ret=%d\n",
      pbits, vlanId, ifName, ret);

#ifdef OMCI_SERVICE_DUMP
    omci_service_dump();
#endif

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omci_service_get
*  PURPOSE:   Find service entry for the given input.
*  PARAMETERS:
*      pbits - pbit value.
*      vlanId - VLAN id.
*      ifName - VLAN interface name.
*  RETURNS:
*      POMCI_SERVICE_ENTRY.
*  NOTES:
*      None.
*****************************************************************************/
POMCI_SERVICE_ENTRY omci_service_get(const SINT32 pbits, const SINT32 vlanId,
  const char *ifName)
{
#ifdef OMCI_DEBUG_SUPPORT
    CmsRet ret = CMSRET_SUCCESS;
#endif
    POMCI_SERVICE_ENTRY omciServiceEntry = findOmciServiceEntry(pbits,
      vlanId, ifName);

    if (omciServiceEntry == NULL)
    {
        omciLog_notice("Could not find OMCI Service Entry for pbits=%d, "
          "vlanId=%d, ifName=%s",
          pbits, vlanId, ifName);
#ifdef OMCI_DEBUG_SUPPORT
        ret = CMSRET_OBJECT_NOT_FOUND;
#endif
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_RULE,
      "===> omci_service_get, pbits=%d, vlanId=%d, ifName=%s, ret=%d\n",
      pbits, vlanId, ifName, ret);

    return omciServiceEntry;
}

/*****************************************************************************
*  FUNCTION:  omci_service_getNext
*  PURPOSE:   Return service entry that has parameters matched with the
*             given parameters. If startEntry is NULL then search from
*             beginning, otherwise search from startEntry + 1.
*  PARAMETERS:
*      pbits - pbit value.
*      vlanId - VLAN id.
*      ifName - VLAN interface name.
*      startEntry - starting entry.
*  RETURNS:
*      POMCI_SERVICE_ENTRY.
*  NOTES:
*      None.
*****************************************************************************/
POMCI_SERVICE_ENTRY omci_service_getNext(const SINT32 pbits,
  const SINT32 vlanId, const char *ifName,
  const POMCI_SERVICE_ENTRY startEntry)
{
#ifdef OMCI_DEBUG_SUPPORT
    CmsRet ret = CMSRET_SUCCESS;
#endif
    POMCI_SERVICE_ENTRY omciServiceEntry = findNextOmciServiceEntry(pbits,
      vlanId, ifName, startEntry);

    if (omciServiceEntry == NULL)
    {
        omciLog_notice("Could not find OMCI Service Entry for pbits=%d, "
          "vlanId=%d, ifName=%s",
          pbits, vlanId, ifName);
#ifdef OMCI_DEBUG_SUPPORT
        ret = CMSRET_OBJECT_NOT_FOUND;
#endif
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_RULE,
      "===> omci_service_getNext, pbits=%d, vlanId=%d, ifName=%s, ret=%d\n",
      pbits, vlanId, ifName, ret);

    return omciServiceEntry;
}

/*****************************************************************************
*  FUNCTION:  omci_service_exist
*  PURPOSE:   Check the existence of service entry for the given input.
*  PARAMETERS:
*      pbits - pbit value.
*      vlanId - VLAN id.
*      ifName - VLAN interface name.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omci_service_exist(const SINT32 pbits, const SINT32 vlanId,
  const char *ifName)
{
    UBOOL8 found = FALSE;

    if ((ifName == NULL) || (strlen(ifName) == 0))
    {
        omciLog_error("Invalid ifName");
        return FALSE;
    }

    if (findOmciServiceEntry(pbits, vlanId, ifName) != NULL)
    {
        found = TRUE;
    }

    return found;
}

/*****************************************************************************
*  FUNCTION:  omci_service_init
*  PURPOSE:   Initialize OMCI service rule link list.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_service_init(void)
{
    BCM_COMMON_LL_INIT(&omciServiceLL);
    omci_service_num = 0;
}

/*****************************************************************************
*  FUNCTION:  omci_service_exit
*  PURPOSE:   Free all service entries.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_service_exit(void)
{
    /* Free all OMCI flows memory. */
    freeAllOmciServiceEntry();
    omci_service_num = 0;
}

/*****************************************************************************
*  FUNCTION:  omci_service_delete_by_gemPort
*  PURPOSE:   Delete service rules for a given GEM port.
*  PARAMETERS:
*      gemPort - GEM port id.
*      cbFuncP - callback function.
*  RETURNS:
*      NUmber of deleted rules.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omci_service_delete_by_gemPort(UINT32 gemPort,
  OMCI_SERVICE_DELETE_CALLBACK cbFuncP)
{
    POMCI_SERVICE_ENTRY omciServiceEntry =
      BCM_COMMON_LL_GET_HEAD(omciServiceLL);
    POMCI_SERVICE_ENTRY tmpEntry = NULL;
    UINT32 count = 0;

    while (omciServiceEntry)
    {
        if (omciServiceEntry->service.linkParams.portID == gemPort)
        {
            omciDebugPrint(OMCI_DEBUG_MODULE_RULE,
              "\n===> omci_service_delete_by_gemPort: "
              "gemIdx[%d], gemPort[%d], pbits[%d], vlanId[%d]\n\n",
              omciServiceEntry->service.linkParams.gemPortIndex,
              omciServiceEntry->service.linkParams.portID,
              omciServiceEntry->service.serviceParams.pbits,
              omciServiceEntry->service.serviceParams.vlanId);

            omciServiceEntry->service.serviceParams.serviceStatus = FALSE;
            tmpEntry = omciServiceEntry;
            omciServiceEntry = BCM_COMMON_LL_GET_NEXT(omciServiceEntry);

            if (cbFuncP != NULL)
            {
                cbFuncP(&tmpEntry->service, 0);
            }

            /* Free the found omciServiceEntry */
            BCM_COMMON_LL_REMOVE(&omciServiceLL, tmpEntry);
            freeOmciServiceEntry(tmpEntry);
            count++;
        }
        else
        {
            omciServiceEntry = BCM_COMMON_LL_GET_NEXT(omciServiceEntry);
        }
    }

    omci_service_num -= count;
    omciDebugPrint(OMCI_DEBUG_MODULE_RULE,
      "===> omci_service_delete_by_gemPort, gemPort=%d, count=%d, left=%d\n",
      gemPort, count, omci_service_num_get());

    return count;
}

/*****************************************************************************
*  FUNCTION:  omci_service_num_get
*  PURPOSE:   Get number of service rules.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Number of service rules.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omci_service_num_get(void)
{
    return omci_service_num;
}

/*****************************************************************************
*  FUNCTION:  omci_service_print_summary
*  PURPOSE:   Print all OMCI service rules.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_service_print_summary(void)
{
    POMCI_SERVICE_ENTRY searchEntry = BCM_COMMON_LL_GET_HEAD(omciServiceLL);
    UINT32 i = 0;

    if (searchEntry == NULL)
    {
        return;
    }

    omciPrintf("-----------------------------------------------------\n");
    omciPrintf("OMCI ONU-RG service list:\n\n");
    omciPrintf("   # Ifname       Status GemIdx  PortID  SvcType VID  PBIT\n");
    omciPrintf("---- ------------ ------ ------- ------- ------- ---- ----\n");

    while (searchEntry)
    {
        i++;
        omciPrintf("%-4d %-12s %6d %7d %7d %7d %4d %4d\n",
          i, searchEntry->service.l2Ifname,
          searchEntry->service.serviceParams.serviceStatus,
          searchEntry->service.linkParams.gemPortIndex,
          searchEntry->service.linkParams.portID,
          searchEntry->service.linkParams.serviceType,
          searchEntry->service.serviceParams.vlanId,
          searchEntry->service.serviceParams.pbits);
        searchEntry = BCM_COMMON_LL_GET_NEXT(searchEntry);
    };
    omciPrintf("---- ------------ ------ ------- ------- ------- ---- ----\n");
}

/*****************************************************************************
*  FUNCTION:  omci_service_dump
*  PURPOSE:   Dump all OMCI service rules.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
#ifdef OMCI_SERVICE_DUMP
void omci_service_dump(void)
{
    UINT32 totalNum = 0;
    POMCI_SERVICE_ENTRY searchEntry = BCM_COMMON_LL_GET_HEAD(omciServiceLL);

    while (searchEntry)
    {
        omciDebugPrint(OMCI_DEBUG_MODULE_RULE,
          "===> omci_service_dump, gemPortIndex=%d, gemPortId=%d, "
          "serviceType=%d, pbits=%d, vlanId=%d, status=%d, ifName=%s\n",
          searchEntry->service.linkParams.gemPortIndex,
          searchEntry->service.linkParams.portID,
          searchEntry->service.linkParams.serviceType,
          searchEntry->service.serviceParams.pbits,
          searchEntry->service.serviceParams.vlanId,
          searchEntry->service.serviceParams.serviceStatus,
          searchEntry->service.l2Ifname);
        totalNum++;
        searchEntry = BCM_COMMON_LL_GET_NEXT(searchEntry);
    };

    omciDebugPrint(OMCI_DEBUG_MODULE_RULE,
      "===> omci_service_dump, total num=%d\n", totalNum);
}
#endif /* OMCI_SERVICE_DUMP */

#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
