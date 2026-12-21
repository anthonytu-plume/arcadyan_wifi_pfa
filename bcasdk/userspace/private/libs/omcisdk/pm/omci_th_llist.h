/***********************************************************************
 *
 *  Copyright (c) 2014 Broadcom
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
*      OMCI PM lib threshold linked list functions.
*
*****************************************************************************/

#ifndef _OMCI_TH_LLIST_H_
#define _OMCI_TH_LLIST_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omcipm_drv_api.h"
#include "omci_pm_defs.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define omci_threntry32_get(obj_ID) \
  (BCM_OMCIPM_THRESHOLD_ENTRY*)omci_threshold_get( \
  MDMOID_THRESHOLD_DATA1, obj_ID)
#define omci_threntry64_get(obj_ID) \
  (BCM_OMCIPM_THRESHOLD_ENTRY64*)omci_threshold_get( \
  MDMOID_THRESHOLD_DATA64_BIT, obj_ID)
#define isPmEntryThr64Bit(pmEntryType) \
  (((pmEntryType == MDMOID_ENHANCED_FEC_PM_HD) || \
  (pmEntryType == MDMOID_ENHANCED_TC_PM_HD) || \
  (pmEntryType == MDMOID_ETHERNET_FRAME_EXTENDED_PM64_BIT)) ? \
  TRUE : FALSE)
#define omci_threntry_get(is64BitThr, thrObjId) \
  (is64BitThr == TRUE) ? \
  (void*)omci_threntry64_get(thrObjId) : (void*)omci_threntry32_get(thrObjId)


/* ---- Function Prototypes ----------------------------------------------- */

BCM_OMCI_PM_STATUS omci_threshold_create(UINT16 obj_Type, UINT16 obj_ID,
  const void *pData);
BCM_OMCI_PM_STATUS omci_threshold_delete(UINT16 obj_Type, UINT16 obj_ID);
OMCIPM_THRENTRY_HDR* omci_threshold_get(UINT16 obj_Type, UINT16 obj_ID);
void omci_threshold_getObject(UINT16 obj_Type, UINT16 obj_Id, void *pData,
  UINT16 *pDataLen);
BCM_OMCI_PM_STATUS omci_threshold_set(UINT16 obj_Type, UINT16 obj_ID,
  const void *pData);
void omci_threshold_dumpAll(void);


#endif /* _OMCI_TH_LLIST_H_ */
