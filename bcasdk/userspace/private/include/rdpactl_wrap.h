/***********************************************************************
 *
 *  Copyright (c) 2018 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:standard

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
*      This file implements the BCM rdpactl utility wrapper functions
*      with uni port index (a.k.a oam index) as input.
*      The oam index represents the physical Ethernet UNI port numbering
*      order on the CPE device face plate, the numbering is used by the
*      management protocols such as OMCI, EPON OAM, etc. A dynamically
*      created virtual interface or an internal interface does not have
*      OAM index. Typically, the OAM index value is 0-based.
*
*      This file is also a place holder for certain Ethernet-like
*      configurations on a non-Ethernet WAN interface. Such WAN interface is
*      not a real physical Ethernet port, and may not have a directly
*      associated object in the management data model. One example is the
*      MAC address look up configuration on the RDPA wan0 port in the
*      GPON configuration. For those functions, WAN type is used as input.
*
*****************************************************************************/

#ifndef _RDPACTL_WRAP_H_
#define _RDPACTL_WRAP_H_

/* ---- Include Files ----------------------------------------------------- */

#include "rdpactl_api.h"
#include "ethswctl_api.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

/* #define CC_RDPACTL_DEBUG */

#if defined(CC_RDPACTL_DEBUG)
#define rdpaCtlTrace(fmt, arg...) \
  printf("[RDPACTL_WRAP] %s(): " fmt "\n", __FUNCTION__, ##arg)
#else
#define rdpaCtlTrace(fmt, arg...)
#endif

/* ---- Variable Externs -------------------------------------------------- */


/* ---- Inline functions -------------------------------------------------- */


#endif /* _RDPACTL_WRAP_H_ */
