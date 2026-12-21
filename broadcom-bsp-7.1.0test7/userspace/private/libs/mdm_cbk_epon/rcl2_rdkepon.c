/***********************************************************************
 *
 *  Copyright (c) 2025  Broadcom Corporation
 *  All Rights Reserved
 *
 * <:label-BRCM:2025:proprietary:standard
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 ************************************************************************/

/*
 * rcl2_rdkepon.c
 *
 * RDK EPON Data Model RCL (Runtime Configuration Layer) Handler Functions
 *
 * This file implements the RCL callback functions for the RDK EPON data model
 * objects defined in cms-dm-rdk-epon.xml. These functions provide validation
 * and processing for EPON-related data model parameters.
 *
 * Data Model Hierarchy:
 *   InternetGatewayDevice.X_RDK_EPON.
 *   ├── Interface.{i}.           (EPON interface instances)
 *   ├── Stats.                   (Link statistics)
 *   ├── Transceiver.             (Optical transceiver stats)
 *   ├── LinkInfo.                (Operational configuration)
 *   ├── Status.                  (ONU status)
 *   ├── LLID.{i}.                (Logical Link IDs)
 *   ├── ManufacturerInfo.        (ONU manufacturer data)
 *   ├── OLT.                     (OLT information)
 *   ├── DPOE.                    (DPoE CPE table)
 *   │   └── CPE.{i}.             (CPE entries)
 *   └── Control.                 (Control operations)
 *
 * Note: These RCL functions perform parameter validation and change detection.
 *       Actual hardware interaction is handled by separate management daemons
 *       (e.g., epon_md) that read from the MDM and call EPON HAL APIs.
 *
 * Author: Generated for RDK EPON integration
 * Date: 2025
 */

#include "cms.h"
#include "cms_util.h"
#include "rcl.h"
#include "rut_util.h"
#include "eponctl_api.h"
#include "bcm_boardutils.h"


#ifdef DMP_X_RDK_EPON_1

/***************************************************************************
 * Function: updateLLIDCount
 * 
 * Description: Update the LLIDCount value in InternetGatewayDevice.X_RDK_EPON.LinkInfo.
 *              This function increments or decrements the LLIDCount based on the
 *              addOne parameter. The minimum value is 0.
 * 
 * Parameters:
 *   addOne - TRUE to increment LLIDCount by 1, FALSE to decrement by 1
 *
 * Returns: CmsRet - CMSRET_SUCCESS or error code
 ***************************************************************************/
static CmsRet updateLLIDCount(UBOOL8 addOne)
{
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    _RdkEponLinkInfoObject *obj = NULL;
    CmsRet ret = CMSRET_SUCCESS;
    UINT32 currentCount = 0;
    
    /* Get the LinkInfo object */
    ret = cmsObj_get(MDMOID_RDK_EPON_LINK_INFO, &iidStack, 0, (void **)&obj);
    if (ret != CMSRET_SUCCESS)
    {
        cmsLog_error("Failed to get LinkInfo object, ret=%d", ret);
        return ret;
    }
    
    /* Get current LLIDCount value */
    currentCount = obj->LLIDCount;
    
    /* Update the count based on addOne parameter */
    if (addOne)
    {
        /* Increment by 1 */
        obj->LLIDCount = currentCount + 1;
        cmsLog_notice("LLIDCount incremented: %u -> %u", currentCount, obj->LLIDCount);
    }
    else
    {
        /* Decrement by 1, but ensure minimum value is 0 */
        if (currentCount > 0)
        {
            obj->LLIDCount = currentCount - 1;
            cmsLog_notice("LLIDCount decremented: %u -> %u", currentCount, obj->LLIDCount);
        }
        else
        {
            cmsLog_debug("LLIDCount already at minimum (0), not decrementing");
            obj->LLIDCount = 0;
        }
    }
    
    /* Set the updated object back to MDM */
    ret = cmsObj_set(obj, &iidStack);
    cmsObj_free((void **)&obj);
    
    if (ret != CMSRET_SUCCESS)
    {
        cmsLog_error("Failed to set LLIDCount, ret=%d", ret);
        return ret;
    }
    
    cmsLog_debug("LLIDCount updated successfully to %u", 
                 addOne ? (currentCount + 1) : (currentCount > 0 ? currentCount - 1 : 0));
    
    return CMSRET_SUCCESS;
}

/***************************************************************************
 * Function: rcl_rdkEponObject
 * 
 * Description: RCL handler for InternetGatewayDevice.X_RDK_EPON.
 *              Root object for all RDK EPON related objects.
 * 
 * Parameters:
 *   newObj    - Pointer to new object values
 *   currObj   - Pointer to current object values
 *   iidStack  - Instance ID stack
 *   errorParam - Error parameter name (output)
 *   errorCode - Error code (output)
 *
 * Returns: CmsRet - CMSRET_SUCCESS or error code
 ***************************************************************************/
CmsRet rcl_rdkEponObject(_RdkEponObject *newObj,
                         const _RdkEponObject *currObj,
                         const InstanceIdStack *iidStack,
                         char **errorParam,
                         CmsRet *errorCode)
{
    CmsRet ret = CMSRET_SUCCESS;

    cmsLog_debug("Entered: newObj=%p currObj=%p", newObj, currObj);

    /* Root object - container for all EPON sub-objects */
    /* No validation needed for root object */

    return ret;
}



/***************************************************************************
 * Function: rcl_rdkEponInterfaceObject
 * 
 * Description: RCL handler for InternetGatewayDevice.X_RDK_EPON.Interface.{i}.
 *              EPON interface object (dynamic instances, read-only parameters).
 * 
 * Note: Interface instances are created dynamically by the EPON management
 *       daemon based on OLT provisioning. This RCL function handles instance
 *       lifecycle and validates parameters.
 ***************************************************************************/
CmsRet rcl_rdkEponInterfaceObject(_RdkEponInterfaceObject *newObj,
                                  const _RdkEponInterfaceObject *currObj,
                                  const InstanceIdStack *iidStack,
                                  char **errorParam,
                                  CmsRet *errorCode)
{
    cmsLog_debug("Entered: newObj=%p currObj=%p", newObj, currObj);
    
    /* All parameters are read-only, so no validation needed for writes */
    
    /* Instance creation/deletion is handled by epon_md daemon */
    if (newObj != NULL && currObj == NULL)
    {
        cmsLog_notice("Interface instance created: Name=%s Status=%s",
                     newObj->name ? newObj->name : "",
                     newObj->status ? newObj->status : "");
    }
    else if (newObj == NULL && currObj != NULL)
    {
        cmsLog_notice("Interface instance deleted: Name=%s",
                     currObj->name ? currObj->name : "");
    }
    else if (newObj != NULL && currObj != NULL)
    {
        /* Instance modification - log status changes */
        if (newObj->status && currObj->status &&
            strcmp(newObj->status, currObj->status) != 0)
        {
            cmsLog_notice("Interface status changed: Name=%s %s -> %s",
                         newObj->name ? newObj->name : "",
                         currObj->status,
                         newObj->status);
        }
    }
    
    return CMSRET_SUCCESS;
}


/***************************************************************************
 * Function: rcl_rdkEponLinkStatsObject
 * 
 * Description: RCL handler for InternetGatewayDevice.X_RDK_EPON.LinkStats.
 *              EPON link statistics object (read-only).
 * 
 * Note: Statistics are populated by the EPON management daemon which reads
 *       from the HAL and updates the MDM. This RCL function validates the
 *       object but does not fetch data directly from hardware.
 ***************************************************************************/
CmsRet rcl_rdkEponLinkStatsObject(_RdkEponLinkStatsObject *newObj,
                                  const _RdkEponLinkStatsObject *currObj,
                                  const InstanceIdStack *iidStack,
                                  char **errorParam,
                                  CmsRet *errorCode)
{
    CmsRet ret = CMSRET_SUCCESS;

    cmsLog_debug("Entered: newObj=%p currObj=%p", newObj, currObj);

    /* Read-only statistics object */
    /* Validation: All parameters are read-only counters */
    /* Actual statistics are updated by epon_md daemon */

    return ret;
}


/***************************************************************************
 * Function: rcl_rdkEponTransceiverObject
 * 
 * Description: RCL handler for InternetGatewayDevice.X_RDK_EPON.Transceiver.
 *              Optical transceiver statistics object (read-only).
 * 
 * Note: Transceiver stats are populated by the EPON management daemon.
 ***************************************************************************/
CmsRet rcl_rdkEponTransceiverObject(_RdkEponTransceiverObject *newObj,
                                    const _RdkEponTransceiverObject *currObj,
                                    const InstanceIdStack *iidStack,
                                    char **errorParam,
                                    CmsRet *errorCode)
{
    CmsRet ret = CMSRET_SUCCESS;

    cmsLog_debug("Entered: newObj=%p currObj=%p", newObj, currObj);

    /* Read-only transceiver statistics object */
    /* Values are string representations of optical power levels, */
    /* temperature, voltage, and current measurements */

    return ret;
}


/***************************************************************************
 * Function: rcl_rdkEponLinkInfoObject
 * 
 * Description: RCL handler for InternetGatewayDevice.X_RDK_EPON.LinkInfo.
 *              Operational configuration information (read-only).
 * 
 * Note: Link info is populated by the EPON management daemon.
 ***************************************************************************/
CmsRet rcl_rdkEponLinkInfoObject(_RdkEponLinkInfoObject *newObj,
                                 const _RdkEponLinkInfoObject *currObj,
                                 const InstanceIdStack *iidStack,
                                 char **errorParam,
                                 CmsRet *errorCode)
{
    CmsRet ret = CMSRET_SUCCESS;

    cmsLog_debug("Entered: newObj=%p currObj=%p", newObj, currObj);

    /* Read-only link information object */
    /* Contains operational mode and encryption mode */

    return ret;
}

/***************************************************************************
 * Function: rcl_rdkEponLlidObject
 * 
 * Description: RCL handler for InternetGatewayDevice.X_RDK_EPON.LLID.{i}.
 *              Logical Link Identifier information (read-only).
 * 
 * Note: LLID instances are created and populated by the EPON management daemon
 *       based on the actual LLIDs registered with the OLT.
 ***************************************************************************/
CmsRet rcl_rdkEponLlidObject(_RdkEponLlidObject *newObj,
                             const _RdkEponLlidObject *currObj,
                             const InstanceIdStack *iidStack,
                             char **errorParam,
                             CmsRet *errorCode)
{
    CmsRet ret = CMSRET_SUCCESS;

    cmsLog_debug("Entered: newObj=%p currObj=%p", newObj, currObj);

    /* Read-only LLID information object */
    /* Multi-instance object - one instance per registered LLID */
    /* Contains LLID value, mode, state, forwarding state, encryption, and MAC */
    if (ADD_NEW(newObj, currObj))
    {
        updateLLIDCount(TRUE);
    }
    else if (DELETE_EXISTING(newObj, currObj))
    {
        updateLLIDCount(FALSE);
    }

    return ret;
}


/***************************************************************************
 * Function: rcl_rdkEponManufacturerInfoObject
 * 
 * Description: RCL handler for InternetGatewayDevice.X_RDK_EPON.ManufacturerInfo.
 *              ONU manufacturer information (read-only).
 * 
 * Note: Manufacturer info is populated by the EPON management daemon.
 ***************************************************************************/
CmsRet rcl_rdkEponManufacturerInfoObject(_RdkEponManufacturerInfoObject *newObj,
                                         const _RdkEponManufacturerInfoObject *currObj,
                                         const InstanceIdStack *iidStack,
                                         char **errorParam,
                                         CmsRet *errorCode)
{
    CmsRet ret = CMSRET_SUCCESS;

    cmsLog_debug("Entered: newObj=%p currObj=%p", newObj, currObj);

    /* Read-only manufacturer information object */
    /* Contains manufacturer name, model, versions, serial number, and OUI */

    return ret;
}


/***************************************************************************
 * Function: rcl_rdkEponOLTObject
 * 
 * Description: RCL handler for InternetGatewayDevice.X_RDK_EPON.OLT.
 *              OLT information learned via MPCP and OAM (read-only).
 * 
 * Note: OLT info is populated by the EPON management daemon.
 ***************************************************************************/
CmsRet rcl_rdkEponOLTObject(_RdkEponOLTObject *newObj,
                            const _RdkEponOLTObject *currObj,
                            const InstanceIdStack *iidStack,
                            char **errorParam,
                            CmsRet *errorCode)
{
    CmsRet ret = CMSRET_SUCCESS;

    cmsLog_debug("Entered: newObj=%p currObj=%p", newObj, currObj);

    /* Read-only OLT information object */
    /* Contains OLT MAC address and vendor OUI */

    return ret;
}


/***************************************************************************
 * Function: rcl_rdkEponDPoEObject
 * 
 * Description: RCL handler for InternetGatewayDevice.X_RDK_EPON.DPOE.
 *              DPoE CPE MAC table information (read-only).
 * 
 * Note: DPoE CPE table info is populated by the EPON management daemon.
 ***************************************************************************/
CmsRet rcl_rdkEponDPoEObject(_RdkEponDPoEObject *newObj,
                             const _RdkEponDPoEObject *currObj,
                             const InstanceIdStack *iidStack,
                             char **errorParam,
                             CmsRet *errorCode)
{
    CmsRet ret = CMSRET_SUCCESS;

    cmsLog_debug("Entered: newObj=%p currObj=%p", newObj, currObj);

    /* Read-only DPoE CPE table summary object */
    /* Contains max, static, and dynamic CPE counts */

    return ret;
}


/***************************************************************************
 * Function: rcl_rdkEponDPoECPEObject
 * 
 * Description: RCL handler for InternetGatewayDevice.X_RDK_EPON.DPOE.CPE.{i}.
 *              Individual CPE MAC entry (read-only).
 * 
 * Note: CPE instances are created and populated by the EPON management daemon
 *       based on the CPE devices learned by the ONU.
 ***************************************************************************/
CmsRet rcl_rdkEponDPoECPEObject(_RdkEponDPoECPEObject *newObj,
                                const _RdkEponDPoECPEObject *currObj,
                                const InstanceIdStack *iidStack,
                                char **errorParam,
                                CmsRet *errorCode)
{
    CmsRet ret = CMSRET_SUCCESS;

    cmsLog_debug("Entered: newObj=%p currObj=%p", newObj, currObj);

    /* Read-only CPE entry object */
    /* Multi-instance object - one instance per CPE device */
    /* Contains CPE MAC address, type (Static/Dynamic), and age time */

    return ret;
}


/***************************************************************************
 * Function: rcl_rdkEponControlObject
 * 
 * Description: RCL handler for InternetGatewayDevice.X_RDK_EPON.Control.
 *              Control operations: clear stats, reset ONU, factory reset,
 *              and OAM log mask configuration.
 * 
 * Note: This is a read-write object. When control parameters are changed,
 *       the EPON management daemon detects the changes and executes the
 *       corresponding HAL operations.
 ***************************************************************************/
CmsRet rcl_rdkEponControlObject(_RdkEponControlObject *newObj,
                                const _RdkEponControlObject *currObj,
                                const InstanceIdStack *iidStack,
                                char **errorParam,
                                CmsRet *errorCode)
{
    CmsRet ret = CMSRET_SUCCESS;
    int link = 0;

    cmsLog_debug("Entered: newObj=%p currObj=%p", newObj, currObj);

    if (newObj != NULL && currObj != NULL)
    {
        /* Detect control parameter changes */
        
        /* ClearStats: When set to TRUE, triggers statistics clearing */
        if ((newObj->clearStats && !currObj->clearStats) && (newObj->clearStats))
        {
            cmsLog_notice("ClearStats requested - epon_md will execute epon_hal_clear_stats()");
            /* The epon_md daemon will detect this change and call the HAL */

            if (eponStack_CtlPonStatsClear()<0)
            {
                cmsLog_error("clear epon stats fail\n");
            }

            for (link = 0; link < TkOnuMaxBiDirLlids; link++)
            {
                if(eponStack_CtlLinkStatsClear(link) < 0)
                {
                    cmsLog_error("clear link %d statistic fail\n", link);
                }
            }

            newObj->clearStats = FALSE;
        }

        /* ResetONU: When set to TRUE, triggers ONU reset */
        if (newObj->resetONU && !currObj->resetONU)
        {
            cmsLog_notice("ResetONU requested - initiate the registration process with the OLT");
            if (eponStack_CtlEponReInitLink(0) < 0) //reinit base link
            {
                cmsLog_error("Epon ReInit fail\n");
            }
        }

        /* OAMLogMask: Configuration parameter for OAM logging */
        if (newObj->OAMLogMask != currObj->OAMLogMask)
        {
            cmsLog_notice("OAMLogMask changed to 0x%08x - epon_md will execute epon_hal_set_oam_log_mask()", 
                         newObj->OAMLogMask);
            /* The epon_md daemon will detect this change and call the HAL */
        }
    }

    return ret;
}


/***************************************************************************
 * Function: rcl_rdkEponAlarmsObject
 * 
 * Description: RCL handler for InternetGatewayDevice.X_RDK_EPON.Alarms.
 *              Placeholder for future alarm handling functionality.
 * 
 * Note: This object is defined in rcl.h but may not be in the current
 *       data model XML. Implementation provided for completeness.
 ***************************************************************************/
CmsRet rcl_rdkEponAlarmsObject(_RdkEponAlarmsObject *newObj,
                               const _RdkEponAlarmsObject *currObj,
                               const InstanceIdStack *iidStack,
                               char **errorParam,
                               CmsRet *errorCode)
{
    CmsRet ret = CMSRET_SUCCESS;

    cmsLog_debug("Entered: newObj=%p currObj=%p", newObj, currObj);

    /* Placeholder for alarm handling */
    /* Future implementation may handle alarm status and notifications */

    return ret;
}


#endif /* DMP_X_RDK_EPON_1 */
