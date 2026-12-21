/***********************************************************************
 *
 *  Copyright (c) 2020 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:epon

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
*      DPOE data model implementation.
*
*****************************************************************************/

#if !defined(DpoeDm_h)
#define DpoeDm_h

/* ---- Include Files ----------------------------------------------------- */
#include "cms_retcodes.h"
#include "EponDevInfo.h"
#include "OamDpoeMgmt.h"

/*****************************************************************************
*  FUNCTION:  dmAddon_initDataModel
*  PURPOSE:   Collect the data from drivers and initialize the EPON data model.
*  PARAMETERS:
*      devInfo - pointer to EponDevInfo.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_initDataModel(EponDevInfo *devInfo);

/*****************************************************************************
*  FUNCTION:  dmDpoe_LinkDbUpdate
*  PURPOSE:   Update dynamic data model entry.
*  PARAMETERS:
*      linkNum - link number.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_LinkDbUpdate(UINT8 linkNum);

/*****************************************************************************
*  FUNCTION:  dmDpoe_OamResetCountUpdate
*  PURPOSE:   Update Reset Count, each call add 1.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_OamResetCountUpdate(void);

/*****************************************************************************
*  FUNCTION:  dmDpoe_DynLearnTableSizeUpdate
*  PURPOSE:   Update dynamic mac learning Max Table Size.
*  PARAMETERS:
*      tableSize - table size.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_DynLearnMaxTableSizeUpdate(U16 tableSize);

/*****************************************************************************
*  FUNCTION:  dmDpoe_DynLearnAggregateLimitUpdate
*  PURPOSE:   Update dynamic mac learning Table Aggregate Limit.
*  PARAMETERS:
*      aggregateLimit - max aggregate num.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_DynLearnAggregateLimitUpdate(U16 aggregateLimit);

/*****************************************************************************
*  FUNCTION:  dmDpoe_OnuRebootReadyUpdate
*  PURPOSE:   Update Onu Reboot Ready Status .
*  PARAMETERS:
*      isReady - is Ready or not.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_OnuRebootReadyUpdate(UBOOL8 isReady);

/*****************************************************************************
*  FUNCTION:  dmDpoe_OnuS1InterfaceNameUpdate
*  PURPOSE:   Update S1 Interface Name
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_OnuS1InterfaceNameUpdate(void);

/*****************************************************************************
*  FUNCTION:  dmDpoe_UpdateOamRate
*  PURPOSE:   Update OAM rate objects.
*  PARAMETERS:
*      maxRate - Maximum OAM Frame Rate.
*      minRate - Minimum OAM Frame Rate.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_UpdateOamRate(UINT8 maxRate, UINT8 minRate);

/*****************************************************************************
*  FUNCTION:  dmDpoe_UpdateDpoePacketBufferCaps
*  PURPOSE:   Update packet buffer caps object.
*  PARAMETERS:
*      link   - Link ID
*      enable - Enable or Disable
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_UpdateDpoePacketBufferCaps(OamDpoePacketBuffer *buf);

/*****************************************************************************
*  FUNCTION:  dmDpoe_UpdateMaxLogicalLinks
*  PURPOSE:   Update max logic links object.
*  PARAMETERS:
*      biDir  - Bidirection Link Nums
*      dnOnly - Downstream Link Nums
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_UpdateMaxLogicalLinks(UINT8 biDir, UINT8 dnOnly);

/*****************************************************************************
*  FUNCTION:  dmDpoe_UpdateLlidForwardingState
*  PURPOSE:   Update llid forwarding state objects.
*  PARAMETERS:
*      link   - Link ID
*      enable - Enable or Disable
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_UpdateLlidForwardingState(UINT8 linkId, UINT8 enable);

#endif
