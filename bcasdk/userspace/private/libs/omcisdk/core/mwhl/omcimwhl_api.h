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
*      OMCI MiddleWare Higher Layer API (MWHL) header file.
*
*      An OMCI MWHL API is invoked by an OMCI CRUD handler. The OMCI MWHL
*      collects and builds the context (related objects, etc.) required for
*      applying OMCI object/attribute operations to the underlying resources,
*      then invokes OMCI MWLL APIs that execute the actions.
*      One example is configuring a HW queue may require the context of
*      several objects (T-CONT, GEM, Traffic Descriptor, Traffic Scheduler,
*      etc.). Another example is configuring a flow may require the context
*      of objects defined in the L2-OCM model.
*
*      The API format is:
*
*            mwHL_{Obj}_{Action}(iObjInfoP);
*
*      Notes:
*      - MWHL is about data, and MWLL is about actions. The MWLL API and
*        above are all-OMCI and platform-independent.
*      - In some occasional cases, an OMCI Create/Delete/Set handler or
*        a MWHL API may update the OMCI MIB itself. Search "OMCI MIB update"
*        for those cases. Note this is different from the cases of updating
*        the internal meta data (quite common in MWHL), or updating the
*        external TR-181 GPON data model (implemented in SAL).
*
*      - A mwHL API is skipped in case no additional context is needed.
*
*      - APIs in this file are organized according to G.988 Clause 9.
*
*****************************************************************************/

#ifndef _OMCIMWHL_API_H
#define _OMCIMWHL_API_H


/* ---- Include Files ----------------------------------------------------- */

#include "omcimw_defs.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

/* Equipment. */

BcmRet mwHL_onuGObj_set(OmciMwObjInfo *iObjInfoP);
BcmRet mwHL_circuitPackObj_set(OmciMwObjInfo *iObjInfoP);

/* ANI. */

BcmRet mwHL_tContObj_set(OmciMwObjInfo *iObjInfoP);

BcmRet mwHL_gemPortNetworkCtpObj_create(OmciMwObjInfo *iObjInfoP);
BcmRet mwHL_gemPortNetworkCtpObj_set(OmciMwObjInfo *iObjInfoP);
BcmRet mwHL_gemPortNetworkCtpObj_delete(OmciMwObjInfo *iObjInfoP);

/* L2 Data. */

BcmRet mwHL_macBridgeServiceProfileObj_create(OmciMwObjInfo *iObjInfoP);
BcmRet mwHL_macBridgeServiceProfileObj_set(OmciMwObjInfo *iObjInfoP);
BcmRet mwHL_macBridgeServiceProfileObj_delete(OmciMwObjInfo *iObjInfoP);
BcmRet mwHL_macBridgePortConfigDataObj_create(OmciMwObjInfo *iObjInfoP);
BcmRet mwHL_macBridgePortConfigDataObj_set(OmciMwObjInfo *iObjInfoP);
BcmRet mwHL_macBridgePortConfigDataObj_delete(OmciMwObjInfo *iObjInfoP);

BcmRet mwHL_multicastOperationsProfileObj_updateEntry(
  OmciMwObjInfo *iObjInfoP, OmciMwTableObjInfo *iEntryInfoP);

/* L3 Data. */

BcmRet mwHL_ipHostConfigDataObj_set(OmciMwObjInfo *iObjInfoP);
BcmRet mwHL_ipHostConfigDataObj_delete(OmciMwObjInfo *iObjInfoP);

BcmRet mwHL_ipv6HostConfigDataObj_set(OmciMwObjInfo *iObjInfoP);
BcmRet mwHL_ipv6HostConfigDataObj_delete(OmciMwObjInfo *iObjInfoP);

BcmRet mwHL_tcpUdpConfigDataObj_create(OmciMwObjInfo *iObjInfoP);
BcmRet mwHL_tcpUdpConfigDataObj_set(OmciMwObjInfo *iObjInfoP);
BcmRet mwHL_tcpUdpConfigDataObj_delete(OmciMwObjInfo *iObjInfoP);

/* Ethernet. */

BcmRet mwHL_pptpEthernetUniObj_set(OmciMwObjInfo *iObjInfoP);

/* General. */

BcmRet mwHL_uniGObj_set(OmciMwObjInfo *iObjInfoP);

/* Misc. service. */

BcmRet mwHL_escObj_set(OmciMwObjInfo *iObjInfoP);


#endif /* _OMCIMWHL_API_H */
