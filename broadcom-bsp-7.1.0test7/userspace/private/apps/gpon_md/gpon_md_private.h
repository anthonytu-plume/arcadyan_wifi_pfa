/***********************************************************************
 *
 *
<:copyright-BRCM:2019:proprietary:gpon

   Copyright (c) 2019 Broadcom
   All Rights Reserved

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

#ifndef __GPON_MD_PRIVATE_H__
#define __GPON_MD_PRIVATE_H__

/*!\file gpon_md_private.h
 * \brief Private/internal header file for gpon_md.
 *
 */

#include "bcm_retcodes.h"
#include "bdk.h"
#include "bcm_zbus_intf.h"

#define MDMFP_DEV_OMCI_MCAST_CFG "Device.X_BROADCOM_COM_OMCI.RunTimeData.Multicast."

typedef struct
{
    UINT8 igmpAdmission;
    UINT8 joinForceForward;
    char igmpMcastIfNames[BUFLEN_128];
    char mcastBridgeIfNames[BUFLEN_128];
} GponMcastParams;


extern SINT32 shmId;

BcmRet zbus_in_wanConf(const char *cmd, const char *arg);

/* Add gpon specific method(s) to the builder. */
void bus_addCustomMethod(ZbusMethodInfo *customMethodP);

/* Send out reloadMcastCtrl command in a bus independent way. */
void zbus_out_reloadMcastCtrl(const char *destCompName, const char *cmd, GponMcastParams *mcastDataP);

/** Send out reloadMcastCtrl command on the Bus.
 *  This function should only be used by zbus_out_reloadMcastCtrl.
 */
void bus_out_reloadMcastCtrl(const ZbusAddr *dest, const char *cmd, GponMcastParams *mcastDataP);


#endif /* __GPON_MD_PRIVATE_H__ */
