/***********************************************************************
 *
 *  Copyright (c) 2018 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:omcid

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
*      OMCI PM lib schema definitions.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include <stddef.h>
#include "omcipm_schema.h"
#include "owsvc_api.h"
#include "omci_pm_defs.h"
#include "omci_objectid.h"
#include "omcipm_drv_api.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */

/* FEC counter schema. */
BCM_OMCI_PM_SCHEMA omciPmFecSchema[] =
{
  #define X(T, A, R, M) \
   {#M, sizeof(T), offsetof(BCM_OMCI_PM_FEC_COUNTER, M), A, R},
  PM_FEC
  #undef X
};

/* EFEC counter schema. */
BCM_OMCI_PM_SCHEMA omciPmEFecSchema[] =
{
  #define X(T, A, R, M) \
   {#M, sizeof(T), offsetof(BCM_OMCI_PM_EFEC_COUNTER, M), A, R},
  PM_EFEC
  #undef X
};

/* XGTC counter schema. */
BCM_OMCI_PM_SCHEMA omciPmXgtcSchema[] =
{
  #define X(T, A, R, M) \
    {#M, sizeof(T), offsetof(BCM_OMCI_PM_XGTC_COUNTER, M), A, R},
  PM_XGTC
  #undef X
};

/* ETC counter schema. */
BCM_OMCI_PM_SCHEMA omciPmETcSchema[] =
{
  #define X(T, A, R, M) \
    {#M, sizeof(T), offsetof(BCM_OMCI_PM_ETC_COUNTER, M), A, R},
  PM_ETC
  #undef X
};

/* XG DS mgmt schema. */
BCM_OMCI_PM_SCHEMA omciPmXgDsMgmtSchema[] =
{
  #define X(T, A, R, M) \
    {#M, sizeof(T), offsetof(BCM_OMCI_PM_XG_DSMGMT_COUNTER, M), A, R},
  PM_XG_DSMGMT
  #undef X
};

/* XG US mgmt schema. */
BCM_OMCI_PM_SCHEMA omciPmXgUsMgmtSchema[] =
{
  #define X(T, A, R, M) \
    {#M, sizeof(T), offsetof(BCM_OMCI_PM_XG_USMGMT_COUNTER, M), A, R},
  PM_XG_USMGMT
  #undef X
};

/* ETH frame EXT PM schema. */
BCM_OMCI_PM_SCHEMA omciPmEthExtPmSchema[] =
{
  #define X(T, A, R, M) \
    {#M, sizeof(T), offsetof(BCM_OMCI_PM_EXTPM_COUNTER, M), A, R},
  PM_ETHFRAME_EXTPM
  #undef X
};

/* ETH frame EXT PM 64bit schema. */
BCM_OMCI_PM_SCHEMA omciPmEthExtPm64Schema[] =
{
  #define X(T, A, R, M) \
    {#M, sizeof(T), offsetof(BCM_OMCI_PM_EXTPM_COUNTER64, M), A, R},
  PM_ETHFRAME_EXTPM64
  #undef X
};

/* Energy consumption counter schema. */
BCM_OMCI_PM_SCHEMA omciPmEnergySchema[] =
{
  #define X(T, A, R, M) \
    {#M, sizeof(T), offsetof(BCM_OMCI_PM_ENERGY_COUNTER, M), A, R},
  PM_ENERGY
  #undef X
};

/* Array index is BCM_OMCI_PM_CLASS_ID. */
UINT32 omciPmStatSize[] =
{
    0, /* GEM */
    sizeof(omciPmFecSchema)/sizeof(BCM_OMCI_PM_SCHEMA),
    0, /* ENET */
    0, /* ENET2 */
    0, /* ENET3 */
    0, /* ENETDN */
    0, /* ENETUP */
    0, /* MOCA_ENET */
    0, /* MOCA_INTF */
    0, /* GAL_ENET */
    0, /* BRIDGE */
    0, /* BRIDGE_PORT */
    0, /* RTP */
    0, /* IPHOST */
    sizeof(omciPmXgtcSchema)/sizeof(BCM_OMCI_PM_SCHEMA),
    sizeof(omciPmXgDsMgmtSchema)/sizeof(BCM_OMCI_PM_SCHEMA),
    sizeof(omciPmXgUsMgmtSchema)/sizeof(BCM_OMCI_PM_SCHEMA),
    sizeof(omciPmEFecSchema)/sizeof(BCM_OMCI_PM_SCHEMA),
    sizeof(omciPmETcSchema)/sizeof(BCM_OMCI_PM_SCHEMA),
    sizeof(omciPmEthExtPmSchema)/sizeof(BCM_OMCI_PM_SCHEMA),
    sizeof(omciPmEthExtPm64Schema)/sizeof(BCM_OMCI_PM_SCHEMA),
    sizeof(omciPmEnergySchema)/sizeof(BCM_OMCI_PM_SCHEMA),
};

/* Array index is BCM_OMCI_PM_CLASS_ID. */
void *omciPmSchema[] =
{
    NULL, /* GEM */
    &omciPmFecSchema,
    NULL, /* ENET */
    NULL, /* ENET2 */
    NULL, /* ENET3 */
    NULL, /* ENETDN */
    NULL, /* ENETUP */
    NULL, /* MOCA_ENET */
    NULL, /* MOCA_INTF */
    NULL, /* GAL_ENET */
    NULL, /* BRIDGE */
    NULL, /* BRIDGE_PORT */
    NULL, /* RTP */
    NULL, /* IPHOST */
    &omciPmXgtcSchema,
    &omciPmXgDsMgmtSchema,
    &omciPmXgUsMgmtSchema,
    &omciPmEFecSchema,
    &omciPmETcSchema,
    &omciPmEthExtPmSchema,
    &omciPmEthExtPm64Schema,
    &omciPmEnergySchema
};


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  omci_pm_oidToPmClass
*  PURPOSE:   Map OID to OMCI PM class ID.
*  PARAMETERS:
*      meOid - ME oid.
*  RETURNS:
*      PM class ID.
*  NOTES:
*      None.
*****************************************************************************/
UINT16 omci_pm_oidToPmClass(UINT16 meOid)
{
    UINT16 pmClass = BCM_OMCI_PM_CLASS_MAX;

    switch (meOid)
    {
        case MDMOID_GEM_PORT_PM_HISTORY_DATA:
        case MDMOID_GEM_PORT_PM_HISTORY_DATA9844:
            pmClass = BCM_OMCI_PM_CLASS_GEM_PORT;
            break;
        case MDMOID_FEC_PM_HISTORY_DATA:
            pmClass = BCM_OMCI_PM_CLASS_FEC;
            break;
        case MDMOID_ENHANCED_FEC_PM_HD:
            pmClass = BCM_OMCI_PM_CLASS_EFEC;
            break;
        case MDMOID_X_GPON_TC_PM_HISTORY_DATA:
            pmClass = BCM_OMCI_PM_CLASS_XGTC;
            break;
        case MDMOID_ENHANCED_TC_PM_HD:
            pmClass = BCM_OMCI_PM_CLASS_ETC;
            break;
        case MDMOID_X_GPON_DS_MGMT_PM_HISTORY_DATA:
            pmClass = BCM_OMCI_PM_CLASS_XGDS;
            break;
        case MDMOID_X_GPON_US_MGMT_PM_HISTORY_DATA:
            pmClass = BCM_OMCI_PM_CLASS_XGUS;
            break;
        case MDMOID_ETHERNET_PM_HISTORY_DATA:
            pmClass = BCM_OMCI_PM_CLASS_ENET;
            break;
        case MDMOID_ETHERNET_PM_HISTORY_DATA2:
            pmClass = BCM_OMCI_PM_CLASS_ENET2;
            break;
        case MDMOID_ETHERNET_PM_HISTORY_DATA3:
            pmClass = BCM_OMCI_PM_CLASS_ENET3;
            break;
        case MDMOID_DOWNSTREAM_ETHERNET_FRAME_PM_HISTORY_DATA:
            pmClass = BCM_OMCI_PM_CLASS_ENETDN;
            break;
        case MDMOID_UPSTREAM_ETHERNET_FRAME_PM_HISTORY_DATA:
            pmClass = BCM_OMCI_PM_CLASS_ENETUP;
            break;
        case MDMOID_MOCA_ETHERNET_PM_HISTORY_DATA:
            pmClass = BCM_OMCI_PM_CLASS_MOCA_ENET;
            break;
        case MDMOID_MOCA_INTERFACE_PM_HISTORY_DATA:
            pmClass = BCM_OMCI_PM_CLASS_MOCA_INTF;
            break;
        case MDMOID_GAL_ETHERNET_PM_HISTORY_DATA:
            pmClass = BCM_OMCI_PM_CLASS_GAL_ENET;
            break;
        case MDMOID_RTP_PM_HISTORY_DATA:
            pmClass = BCM_OMCI_PM_CLASS_RTP;
            break;
        case MDMOID_IP_HOST_PM_HISTORY_DATA:
            pmClass = BCM_OMCI_PM_CLASS_IPHOST;
            break;
        case MDMOID_MAC_BRIDGE_PM_HISTORY_DATA:
            pmClass = BCM_OMCI_PM_CLASS_BRIDGE;
            break;
        case MDMOID_MAC_BRIDGE_PORT_PM_HISTORY_DATA:
            pmClass = BCM_OMCI_PM_CLASS_BRIDGE_PORT;
            break;
        case MDMOID_ETHERNET_FRAME_EXTENDED_PM:
            pmClass = BCM_OMCI_PM_CLASS_ETHEXTPM;
            break;
        case MDMOID_ETHERNET_FRAME_EXTENDED_PM64_BIT:
            pmClass = BCM_OMCI_PM_CLASS_ETHEXTPM64;
            break;
        case MDMOID_ENERGY_CONSUMPTION_PM_HISTORY_DATA:
            pmClass = BCM_OMCI_PM_CLASS_ENERGY;
            break;
        default:
            omciLog_error("meOid=%d does not have a PM class", meOid);
            break;
    }

    return pmClass;
}
