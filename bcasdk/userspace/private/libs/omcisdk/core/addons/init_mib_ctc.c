/***********************************************************************
 *
 *  Copyright (c) 2019 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2019:proprietary:cxc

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
*      OMCI default MIB initialization functions for vendor specific MEs.
*
*****************************************************************************/

#ifdef DMP_X_CT_COM_OMCI_1

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "me_handlers.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */

static DefaultObjDef defaultObjs[] =
{
    {"OnuCapability", MDMOID_ONU_CAPABILITY, 1, 0},
    {"Loid", MDMOID_LOID, 1, 0},
};

static UINT32 defaultObjsSize = sizeof(defaultObjs) / sizeof(DefaultObjDef);


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  updateDefaultCtcObjects
*  PURPOSE:   Update created ME instances with the OmciSysConf information.
*  PARAMETERS:
*      sysCfgP - pointer to OmciSysConf.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet updateDefaultCtcObjects(OmciSysConf *sysCfgP)
{
    InstanceInfo ii;
    UBOOL8 found = FALSE;
    LoidObject *loidObjP = NULL;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    if ((found = mibWrapper_getObjByOidMeId(MDMOID_LOID, 0,
      (void**)&loidObjP, &ii)) != TRUE)
    {
        omciLog_error("Failed to get MDMOID_LOID, ret=%d", ret);
        return ret;
    }

    if (loidObjP->loid)
    {
        omciMem_free(loidObjP->loid);
    }
    loidObjP->loid = omciMem_strdup(sysCfgP->eqpt.logicalOnuId);

    mibWrapper_setAndFreeObj(&ii, loidObjP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  vdspApi_addDefaultMes
*  PURPOSE:   Add default ME instances to the OMCI MIB.
*  PARAMETERS:
*      sysCfgP - pointer to OmciSysConf.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet vdspApi_addDefaultMes(OmciSysConf *sysCfgP)
{
    DefaultObjDef *objDefP = NULL;
    UINT32 idx;
    CmsRet ret = CMSRET_SUCCESS;

    for (idx = 0; idx < defaultObjsSize; idx++)
    {
        objDefP = &defaultObjs[idx];
        if ((ret = mibInit_addDefaultGenObject(objDefP->objName, objDefP->oid,
         objDefP->meId, MIBACCESS_NOCALLBACK)) != CMSRET_SUCCESS)
        {
            omciLog_error("mibInit_addDefaultGenObject() failed, %s meId %d",
              objDefP->objName, objDefP->meId);
            break;
        }
    }

    updateDefaultCtcObjects(sysCfgP);

    return ret;
}

#endif /* DMP_X_CT_COM_OMCI_1 */
