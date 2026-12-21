/***********************************************************************
 *
 *  Copyright (c) 2021 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2021:proprietary:omcid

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
*      Header file for OMCISDK Wrapper APIs.
*
*      The Broadcom OMCISDK includes a platform-independent OMCISDK Core,
*      and the integrations with the CPE environment where OMCISDK runs.
*      OMCISDK defines the following OMCI Wrapper APIs.
*
*      - OMCISDK API: the north-bound API for the omcid application to
*        access the OMCISDK services.
*      - MIB database API: an east/west-bound API for the OMCI database
*        implementation.
*      - Device Configuration/Platform Adaptation Layer (PAL) API: the
*        south-bound API for the device configuration. The PAL API
*        implementation is integrated with Broadcom Control Utilities (such
*        as GPONCtl, TMCtl) and Linux utilities (such as brctl, ifconfig).
*      - System Configuration API: an east/west-bound API (south-bound to
*        certain extent) for OMCI to interact or configure other "intelligent"
*        software components (such as Gateway, Voice) in the CPE, it also
*        exposes the GPON data model.
*        This API is also known as OW RUT API in OMCISDK. Broadcom customers
*        who wish to use their own Gateway or Voice stack will need to
*        implement and integrate the OW SAL API.

*      The OMCISDK Core uses MIB database API, PAL API, and OW SAL API. It
*      exposes its services via the OMCI SDK API. Refer to each API header
*      file for additional details.
*
*****************************************************************************/

#ifndef _OMCIWRAP_API_H
#define _OMCIWRAP_API_H

/* ---- Include Files ----------------------------------------------------- */

/* MIB database API. */
#include "omcimib_wrap.h"

/* Device Configuration/Platform Adaptation Layer (PAL) API. */
#include "omcipal_api.h"

/* System Configuration (Gateway, Voice, etc.) API. */
#include "owrut_api.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _OMCIWRAP_API_H */
