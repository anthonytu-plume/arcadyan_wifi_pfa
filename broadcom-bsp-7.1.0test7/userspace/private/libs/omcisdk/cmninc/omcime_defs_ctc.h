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
*      OMCI header file for ME definitions.
*
*****************************************************************************/

#ifndef _OMCI_DEFS_CTC_H_
#define _OMCI_DEFS_CTC_H_

#ifdef DMP_X_CT_COM_OMCI_1

/* ---- Include Files ----------------------------------------------------- */

#include "omcime_types.h"
#include "omcime_ctc_auto.h"


/* ---- Constants and Types ----------------------------------------------- */

#define OMCI_ME_INFO_VENDOR             OMCI_ME_INFO_CTC_AUTO
#define OMCI_TABLE_ATTR_INFO_VENDOR     OMCI_TABLE_ATTR_INFO_CTC_AUTO
#define OMCI_ME_GROUP_VENDOR            OMCI_ME_GROUP_CTC_AUTO

#define OMCI_TABLE_ATTR_OPCODE_INFO_VENDOR                                    \
  /* Multicast ACL tables: Control field in first byte, bits 7-6. */          \
  {                                                                           \
      .tableAttrOid = MDMOID_EXTENDED_DYNAMIC_ACCESS_CONTROL_LIST_TABLE,      \
      .byteOffset = 0,                                                        \
      .bitShift = 6,                                                          \
      .opcodeMask = 0xC0,                                                     \
  },                                                                          \
  {                                                                           \
      .tableAttrOid = MDMOID_EXTENDED_STATIC_ACCESS_CONTROL_LIST_TABLE,       \
      .byteOffset = 0,                                                        \
      .bitShift = 6,                                                          \
      .opcodeMask = 0xC0,                                                     \
  },                                                                          \


/* ---- Macro API definitions --------------------------------------------- */


#endif /* DMP_X_CT_COM_OMCI_1 */

#endif /* _OMCI_DEFS_CTC_H_ */

