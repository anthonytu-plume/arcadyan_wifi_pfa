/***********************************************************************
 *
 *  Copyright (c) 2017 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:omcid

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
*      Header file for OMCI CRUD handlers and internal utility functions.
*
*****************************************************************************/

#ifndef _MEHANDLERS_H_
#define _MEHANDLERS_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omci_objutil.h"

/* Basic data structures. */
#include "bcm_common_llist.h"
#include "common_ellist.h"

/* OMCI wrapper API. */
#include "omciwrap_api.h"
#include "omciobj_ops.h"

/* OMCI setting info. */
#include "omci_cfg_lkup.h"

/* MIB initialization. */
#include "omci_mib_init.h"

/* Data model. */
#include "omci_dm_defs.h"
#include "omci_dm_res.h"
#include "omci_dm_util.h"
#include "omci_service_llist.h"

/* OMCI common utility APIs. */
#include "omciutl_cmn.h"

/* CRUD handler APIs. */
#include "omci_crud_api.h"

/* Run-time MIB access. */
#include "rut_mib_cfg.h"
#include "rut_mib_lkup.h"
#include "rut_mib_l2svc.h"
#include "rut_mib_flow.h"
#include "rut_mib_ethflow.h"
#include "rut_mib_mcast.h"
#include "rut_mib_misc.h"
#include "rut_mib_tbl.h"
#include "rut_mib_vlan.h"

/* MiddleWare. */
#include "omcimw_defs.h"
#include "omcimwhl_api.h"
#include "omcimwll_api.h"

/* MiddleWare utilities. */
#include "rut_gpon_proc.h"
#include "rut_gpon_cmn.h"
#include "rut_gpon_tm.h"
#include "rut_gpon_l3.h"
#include "rut_gpon_mcast.h"
#include "rut_gpon_model.h"
#include "rut_gpon_voice.h"

/* Vendor specific extensions. */
#ifdef DMP_X_VDSP_OMCI_1
#include "omcivdsp_api.h"
#endif /* DMP_X_VDSP_OMCI_1 */


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _MEHANDLERS_H_ */
