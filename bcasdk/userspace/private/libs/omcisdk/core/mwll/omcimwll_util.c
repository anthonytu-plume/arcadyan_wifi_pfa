/***********************************************************************
 *
 *  Copyright (c) 2022 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:omcid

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
*      OMCI MiddleWare implementation.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omcimwll_util.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  mwLL_getAniUniVifNames
*  PURPOSE:   Get interface names associated with an endpoint.
*  PARAMETERS:
*      endPtP - pointer to interface endpoint.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_getAniUniVifNames(OmciIfEndPt *endPtP,
  OmciAniUniVifNames *ctxP)
{
    OwPalResourceId rcId = {0};
    OwPalGetIfParams pgiParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    if (endPtP->niType == OMCI_OBJTYPE_UNI)
    {
        memcpy(&(rcId.phyPort), &(endPtP->phyPort),
          sizeof(OmciPhyInfo_t));
        memset(&pgiParams, 0x0, sizeof(pgiParams));
        pgiParams.brgId.id = endPtP->uniBrgId.id;
        snprintf(pgiParams.brgId.name, sizeof(pgiParams.brgId.name),
          "%s", endPtP->uniBrgId.name);
        ret = _owpal_getIf(OWPAL_GETIF_UNIVIFNAMES,
          &rcId, &pgiParams);
        if (ret == BCMRET_SUCCESS)
        {
            snprintf(ctxP->devNameP, ctxP->devNameLen, "%s",
              pgiParams.portIfNames.devInterface);
            snprintf(ctxP->vifNameP, ctxP->vifNameLen, "%s",
              pgiParams.portIfNames.vlanInterface);
        }
        else
        {
            omciLog_error("_owpal_getIf(UNIVIFNAMES) failed");
        }
    }
    else if (endPtP->niType == OMCI_OBJTYPE_ANI)
    {
        setGponRcId(rcId, endPtP->phyPort.phyId);
        memset(&pgiParams, 0x0, sizeof(pgiParams));
        ret = _owpal_getIf(OWPAL_GETIF_IFNAME, &rcId, &pgiParams);
        if (ret != BCMRET_SUCCESS)
        {
            omciDebugLogOnErr("_owpal_getIf(IFNAME) failed", ret);
        }
        else if (pgiParams.ifNameP != NULL)
        {
            snprintf(ctxP->devNameP, ctxP->devNameLen,
              "%s", pgiParams.ifNameP);
            /* Caller of GETIF_IFNAME needs to free ifNameP. */
            omciMem_freeAndNullPtr(pgiParams.ifNameP);
        }

        memset(&pgiParams, 0x0, sizeof(pgiParams));
        pgiParams.devId = endPtP->aniDevId;
        ret = _owpal_getIf(OWPAL_GETIF_VIFNAME, &rcId, &pgiParams);
        if (ret != BCMRET_SUCCESS)
        {
            omciDebugLogOnErr("_owpal_getIf(VIFNAME) failed", ret);
        }
        else if (pgiParams.ifNameP != NULL)
        {
            snprintf(ctxP->vifNameP, ctxP->vifNameLen,
              "%s", pgiParams.ifNameP);
            /* Caller of GETIF_VIFNAME needs to free ifNameP. */
            omciMem_freeAndNullPtr(pgiParams.ifNameP);
        }
    }
    else
    {
        omciLog_error("Invalid niType=%d", endPtP->niType);
        ret = BCMRET_INVALID_ARGUMENTS;
    }

    omciMwLLTrace("niType=%d, niPort(%d,%u), ret=%d\n",
      endPtP->niType, endPtP->phyPort.phyType,
      endPtP->phyPort.phyId, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_salUpdateEthUni
*  PURPOSE:   Populate EthUni configuration to OMCI SAL.
*  PARAMETERS:
*      objP - Pointer to the EthUni object, can be either
*             VirtualEthernetInterfacePointObject or PptpEthernetUniObject.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mwLL_salUpdateEthUni(void *objP)
{
    OwSalResourceId rcId = {0};
    OwSalUpdateParams salParams = {0};
    UINT8 *idNameP = NULL;
    UINT32 size = 0;

    if (objP == NULL)
    {
        /* Not a real issue in the SFU mode. */
        omciLog_debug("objP is NULL");
        return;
    }

    if (isUniVeip(OID(objP), MEID(objP)) != TRUE)
    {
        omciLog_debug("oidMeId(%u:%u) is not Veip", OID(objP), MEID(objP));
        return;
    }

    setOidMeIdKey(rcId.oidMeId, OID(objP), MEID(objP));
    if (OID(objP) == MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT)
    {
        VirtualEthernetInterfacePointObject *veipObjP =
          (VirtualEthernetInterfacePointObject*)objP;

        salParams.uniCfg.enable = (veipObjP->adminState ==
          ME_ADMIN_STATE_UNLOCKED) ? TRUE : FALSE;

        if ((omciUtl_hexStringToBinaryBuf(veipObjP->interDomainName,
          &idNameP, &size) == CMSRET_SUCCESS) && (size != 0))
        {
            /*
             * idNameP is a raw binary buffer of exactly "size" bytes with
             * no NUL terminator, but downstream consumers of
             * interdomainNameP (CMSMEM_REPLACE_STRING) treat it as a C
             * string. Terminate it in place, bounded by "size".
             */
            omciMem_binBufTerminate(idNameP, size);
            salParams.uniCfg.interdomainNameP = (char*)idNameP;
        }
        else
        {
            salParams.uniCfg.interdomainNameP = NULL;
        }
    }
    else
    {
        PptpEthernetUniObject *ethUniObjP =
          (PptpEthernetUniObject*)objP;

        salParams.uniCfg.enable = (ethUniObjP->adminState ==
          ME_ADMIN_STATE_UNLOCKED) ? TRUE : FALSE;
        salParams.uniCfg.interdomainNameP = NULL;
    }

    (void)_owsal_updateGen(OWSAL_UPDT_OMCICFG, &rcId, &salParams);

    omciMem_freeAndNullPtr(idNameP);

    omciMwLLTrace("oidMeId(%u,%u)\n", OID(objP), MEID(objP));
}

/*****************************************************************************
*  FUNCTION:  mwLL_doSystemAction
*  PURPOSE:   Execute a shell command.
*  PARAMETERS:
*      taskP - calling task name string.
*      cmdP - shell command string.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mwLL_doSystemAction(char *taskP, char *cmdP)
{
    OwSalActionParams actionParams = {0};

    actionParams.sysActionParams.taskP = taskP;
    actionParams.sysActionParams.cmdP = cmdP;
    actionParams.sysActionParams.timeoutFlag = FALSE;

    (void)_owsal_action(OWSAL_ACTION_SYSTEMACTION, &actionParams);
}

/*****************************************************************************
*  FUNCTION:  isEmpty
*  PURPOSE:   Check whether a string is empty or contains only whitespace.
*  PARAMETERS:
*      s - pointer to the string.
*  RETURNS:
*      TRUE if empty or contains only whitespace, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 isEmpty(const char *s)
{
    while (*s != '\0')
    {
        if (!isspace((unsigned char)*s))
        {
            return FALSE;
        }

        s++;
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  mwLL_execDebugCmds
*  PURPOSE:   Execute commands in a file for debugging/testing purposes.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mwLL_execDebugCmds(void)
{
    char *filePathP = OMCI_DBGCMD_FILE_NAME;
    static char cmdLine[BUFLEN_512] = {0};
    FILE *fp = NULL;

    fp = fopen(filePathP, "r");
    if (fp == NULL)
    {
        omciLog_debug("Can not open %s", filePathP);
        return;
    }

    while (fgets(cmdLine, BUFLEN_512, fp) != NULL)
    {
        if (isEmpty(cmdLine) != TRUE)
        {
            omciPrintf("command: %s\n", cmdLine);
            if (system(cmdLine) == -1)
            {
                omciLog_error("system(%s) failed", cmdLine);
            }
        }
    }

    fclose(fp);
}
