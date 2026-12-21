/***********************************************************************
 *
 *  Copyright (c) 2014 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2014:proprietary:omcid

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
*      OMCI PM lib API implementation.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omci_pm_priv.h"
#include "omci_pm_api.h"
#include "omci_ipc.h"


/* ---- Private Constants and Types --------------------------------------- */

#define OMCIPM_MUTEX_LOCK_MAX 3

typedef struct
{
    UBOOL8 initialized;
    pthread_t self;
    int count;
    pthread_mutex_t m;
#ifdef OMCI_PROFILING_ENABLE
    CmsTimestamp lockTms;
    CmsTimestamp unlockTms;
#endif /* OMCI_PROFILING_ENABLE */
} omciPmDataMutex_t;


/* ---- Macro API definitions --------------------------------------------- */

#define pmlock      pmdata_lock
#define pmunlock    pmdata_unlock
#define pm_assert(expr) \
  pm_assertFunc(__FILE__, __LINE__, #expr, (expr))
#define pm_freeArcDelPendingArray(ap) omciMem_free(ap)
#define pm_freeMibUpdtEthUniPendingArray(ap) omciMem_free(ap)


/* ---- Private Function Prototypes --------------------------------------- */

static void pmdata_lock_init(void);
static void pmdata_lock(void);
#ifdef OMCI_PROFILING_ENABLE
#define pmdata_unlock() pmdata_unlock_trace(__FUNCTION__)
static void pmdata_unlock_trace(const char *funcName);
#else
static void pmdata_unlock(void);
#endif /* OMCI_PROFILING_ENABLE */
static void pm_assertFunc(const char *filename, UINT32 lineNumber,
  const char *exprString, SINT32 expr);
static void pmdata_lckcheck(const char *funcName, UBOOL8 locked);

static void pm_getObject(UINT16 oid, UINT16 meId, UBOOL8 currentFlag,
  void **ppData, UINT16 *pDataLen);
static CmsRet pm_updateOmciObjStatus(void *objP);
static UINT16 pm_findPhysicalPortFromMacBp(UINT16 meId, UINT8 *tpTypeP);
static UINT16 pm_getPhyPort(UINT16 oid, UINT16 meId);

/* ARC related functions. */
static UBOOL8 pm_setArcByOidMeId(UINT16 oid, UINT16 meId, UBOOL8 arcMode);
static void pm_getArcDelPendingArray(UINT32 *numP, BCM_OMCIPM_OBJ **arrayPP);
static void pm_procArcDelPendingArray(UINT32 num, BCM_OMCIPM_OBJ *arrayP) ;

/* ANI/GEM related functions. */
static void pm_procMibUpdtAniGParams(AniGOpticalParms_t *aniGParamsP);
static UINT16 pm_findGemPortIdx(UINT16 oid, UINT16 meId);
static CmsRet pm_setGemEncryptionState(UINT32 portId, UINT32 state);
static void pm_handleEncryptStateChange(void);

/* UNI related functions. */
static UBOOL8 pm_getEnetMeInfo(UINT32 portIndex, UINT16 *oidP,
  UINT16 *meIdP, UBOOL8 *virtualP);
static CmsRet pm_getExtPmPhyPortInfo(UINT8 *control, UINT16 *portIdxP,
  UINT8 *tpTypeP);
static void pm_getMibUpdtEthUniPendingArray(UINT32 *numP,
  BCM_OMCIPM_LINE_SENSE_REC **arrayPP);
static void pm_procMibUpdtEthUniPendingArray(UINT32 num,
  BCM_OMCIPM_LINE_SENSE_REC *arrayP);


/* ---- Private Variables ------------------------------------------------- */

OmciPmInitCtrl omciPmInitCtrl;
static OmciPmRuntimeData omciPmRuntimeData;

/* PM data lock. */
static omciPmDataMutex_t OmciPmDataMutex;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  pm_assertFunc
*  PURPOSE:   Assert function.
*  PARAMETERS:
*      filename - file name of assertion location.
*      lineNumber - line number of assertion location.
*      exprString - expression string.
*      expr - expression.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_assertFunc(const char *filename, UINT32 lineNumber,
  const char *exprString, SINT32 expr)
{
    pid_t pid;
    int rc;

    if (expr == 0)
    {
        omciLog_error("Assertion \"%s\" failed at %s:%d",
          exprString, filename, lineNumber);

        pid = getpid();
        if ((rc = kill(pid, SIGABRT)) < 0)
        {
            omciLog_error("invalid pid(%d)", pid);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  pmdata_lock_init
*  PURPOSE:   Init the pmdata mutex.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pmdata_lock_init(void)
{
    pthread_mutexattr_t attr;

    OmciPmDataMutex.count = 0;

    pthread_mutexattr_init(&attr);
    pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&OmciPmDataMutex.m, &attr);
    OmciPmDataMutex.initialized = 1;
}

/*****************************************************************************
*  FUNCTION:  pmdata_lock
*  PURPOSE:   Lock the pmdata mutex.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pmdata_lock(void)
{
    pthread_mutex_lock(&OmciPmDataMutex.m);
    OmciPmDataMutex.self = pthread_self();
    OmciPmDataMutex.count++;
#ifdef OMCI_PROFILING_ENABLE
    omciTms_get(&OmciPmDataMutex.lockTms);
#endif /* OMCI_PROFILING_ENABLE */
    pm_assert(OmciPmDataMutex.count <= OMCIPM_MUTEX_LOCK_MAX);

    /* coverity[missing_unlock] */
}

/*****************************************************************************
*  FUNCTION:  pmdata_unlock
*  PURPOSE:   Unlock the pmdata mutex.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
#ifdef OMCI_PROFILING_ENABLE
static void pmdata_unlock_trace(const char *funcName)
#else /* OMCI_PROFILING_ENABLE */
static void pmdata_unlock(void)
#endif /* OMCI_PROFILING_ENABLE */
{
#ifdef OMCI_PROFILING_ENABLE
    UINT32 deltaMs = 0;

    omciTms_get(&OmciPmDataMutex.unlockTms);
    deltaMs = omciTms_deltaInMilliSeconds(&OmciPmDataMutex.unlockTms,
      &OmciPmDataMutex.lockTms);
    if (deltaMs >= OMCIPM_MUTEX_TIMER_MAX)
    {
        omciPrintf("[OMCIPROF] %s: long pmdata lock time %d ms\n",
          funcName, deltaMs);
    }
#endif /* OMCI_PROFILING_ENABLE */

    /* coverity[missing_lock] */
    pm_assert(OmciPmDataMutex.self == pthread_self());
    OmciPmDataMutex.count--;
    pm_assert(OmciPmDataMutex.count >= 0);
    if (OmciPmDataMutex.count == 0)
    {
        OmciPmDataMutex.self = 0;
    }
    pthread_mutex_unlock(&OmciPmDataMutex.m);
}

/*****************************************************************************
*  FUNCTION:  pmdata_lckcheck
*  PURPOSE:   Verify the caller has the lock.
*  PARAMETERS:
*      funcName - function name.
*      locked - expected result: locked or unlocked.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pmdata_lckcheck(const char *funcName, UBOOL8 locked)
{
    if ((locked == TRUE) && ((OmciPmDataMutex.count == 0) ||
      (OmciPmDataMutex.self != pthread_self())))
    {
        omciLog_error("pmdata lock required for %s\n", funcName);
    }
    else if ((locked == FALSE) && ((OmciPmDataMutex.count > 0) &&
      (OmciPmDataMutex.self == pthread_self())))
    {
        omciLog_error("pmdata lock unexpected for %s, count=%u\n",
          funcName, OmciPmDataMutex.count);
    }
}

/*****************************************************************************
*  FUNCTION:  pm_getObject
*  PURPOSE:   Get a PM object.
*  PARAMETERS:
*      oid - PM object oid.
*      meId - PM object ME id.
*      currentFlag - "Get current" flag.
*      ppData - pointer to retrieved data.
*      pDataLen - PM data len.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_getObject(UINT16 oid, UINT16 meId, UBOOL8 currentFlag,
  void **ppData, UINT16 *pDataLen)
{
    *pDataLen = omci_pm_getObjTypeCounterBufSize(oid);
    if (*pDataLen == 0)
    {
        omciLog_error("Unknown oid:%d", oid);
        *ppData = NULL;
        return;
    }

    *ppData = omci_pm_get(oid, meId, currentFlag);
    if (*ppData == NULL)
    {
        omciLog_error("omci_pm_get() failed, type:%d, id:%d, flag:%d",
          oid, meId, currentFlag);
    }
}

/*****************************************************************************
*  FUNCTION:  pm_getArcDelPendingArray
*  PURPOSE:   ARC related operations.
*  PARAMETERS:
*      numP - pointer to the number of entries in the ARC pending array.
*      arrayPP - pointer to the ARC pending array.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_getArcDelPendingArray(UINT32 *numP, BCM_OMCIPM_OBJ **arrayPP)
{
    BCM_OMCIPM_OBJ *ap = NULL;

    *numP = omci_arc_poll();
    if (*numP > 0)
    {
        ap = (BCM_OMCIPM_OBJ*)omciMem_alloc(
          sizeof(BCM_OMCIPM_OBJ) * (*numP));
        if (ap != NULL)
        {
            omci_arc_getDelPendingArray(*numP, ap);
            *arrayPP = ap;
        }
        else
        {
            omciLog_error("omciMem_alloc() failed");
        }
    }
}

/*****************************************************************************
*  FUNCTION:  pm_procArcDelPendingArray
*  PURPOSE:   ARC related operations.
*  PARAMETERS:
*      num - number of entries in the ARC pending array.
*      arrayP - ARC pending array.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_procArcDelPendingArray(UINT32 num, BCM_OMCIPM_OBJ *arrayP)
{
    BCM_OMCIPM_OBJ *objEntryP = NULL;
    UINT16 objectType;
    UINT16 objectID;
    UINT32 idx;

    objEntryP = arrayP;
    for (idx = 0; idx < num; idx++, objEntryP++)
    {
        objectType = objEntryP->objectType;
        objectID = objEntryP->objectID;

        if (pm_setArcByOidMeId(objectType, objectID, FALSE) == TRUE)
        {
            /* Remove ARC entry. */
            pmlock();
            (void)omci_arc_delete(objectType, objectID);
            pmunlock();

            /* Send AVC to OLT to signal ARC disable. */
            omci_pm_sendAvc(objectType, objectID,
              1, "Arc", ARC_DISABLE_STR);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  pm_getMibUpdtEthUniPendingArray
*  PURPOSE:   ETH UNI status related operations.
*  PARAMETERS:
*      numP - pointer to the number of entries in the UNI status pending array.
*      arrayPP - pointer to the UNI status pending array.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_getMibUpdtEthUniPendingArray(UINT32 *numP,
  BCM_OMCIPM_LINE_SENSE_REC **arrayPP)
{
    BCM_OMCIPM_LINE_SENSE_REC *arrayP = NULL;

    *numP = omci_alarm_poll_enet();
    if (*numP > 0)
    {
        arrayP = (BCM_OMCIPM_LINE_SENSE_REC*)omciMem_alloc(
          sizeof(BCM_OMCIPM_LINE_SENSE_REC) * (*numP));
        if (arrayP != NULL)
        {
            omci_alarm_getEnetUpdtPendingArray(*numP, arrayP);
            *arrayPP = arrayP;
        }
        else
        {
            omciLog_error("omciMem_alloc() failed");
        }
    }
}

/*****************************************************************************
*  FUNCTION:  pm_procMibUpdtEthUniPendingArray
*  PURPOSE:   ETH UNI status related operations.
*  PARAMETERS:
*      num - number of entries in the UNI status pending array.
*      arrayP - UNI status pending array.
*  RETURNS:
*      None.
*  NOTES:
*      Refer to Clause 9.5.1 for sensed type valid values in AVC and notes.
*****************************************************************************/
static void pm_procMibUpdtEthUniPendingArray(UINT32 num,
  BCM_OMCIPM_LINE_SENSE_REC *arrayP)
{
    BCM_OMCIPM_LINE_SENSE_REC *objEntryP = NULL;
    UINT32 idx;

    objEntryP = arrayP;
    for (idx = 0; idx < num; idx++, objEntryP++)
    {
        PptpEthernetUniObject obj = {0};
        char valBuf[BUFLEN_16] = {0};

        obj._oid = MDMOID_PPTP_ETHERNET_UNI;
        obj.managedEntityId = objEntryP->objectID;
        obj.operState = (objEntryP->linkState == 0) ? ME_OPER_STATE_DISABLED :
          ME_OPER_STATE_ENABLED;
        obj.configInd = objEntryP->lineSpeed | objEntryP->lineDuplex;

        if (pm_updateOmciObjStatus(&obj) != CMSRET_SUCCESS)
        {
            omciLog_error("pm_updateOmciObjStatus() (%d, %d) failed",
              MDMOID_PPTP_ETHERNET_UNI, obj.managedEntityId);
        }

        if ((objEntryP->initFlag == TRUE) && (objEntryP->lineSpeed != 0))
        {
            snprintf(valBuf, sizeof(valBuf), "%u", objEntryP->lineSpeed);
            omci_pm_sendAvc(
              MDMOID_PPTP_ETHERNET_UNI, objEntryP->objectID,
              1, "SensedType", valBuf);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  pm_handleEncryptStateChange
*  PURPOSE:   GEM port encryption related operations.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_handleEncryptStateChange(void)
{
    BCM_PloamGemEncryptUpd encryptStateUpd = {0};
    int i;
    CmsRet ret = CMSRET_SUCCESS;
    int result = 0;

    result = omci_alarm_getEncryptStateUpdateWrap(&encryptStateUpd);
    if (result == 0)
    {
        for (i = 0; i < encryptStateUpd.numOfEntries; i++)
        {
            omciLog_debug(" gemPortId = %d encrypted = %d\n",
              encryptStateUpd.encryptState[i].gemPortId,
              encryptStateUpd.encryptState[i].encrypted);
            ret = pm_setGemEncryptionState(
              encryptStateUpd.encryptState[i].gemPortId,
              encryptStateUpd.encryptState[i].encrypted);

            /*
             * In G.984 G-PON, the ONU may receive Encrypted_Port-ID PLOAM
             * messages either before or after it receives the OMCI messages
             * that create the GEM ports. In the first case, the GEM port ME
             * instances do not exist in the OMCI MIB yet, the above function
             * will return OBJECT_NOT_FOUND, but it is not a real error.
             * Later when the GEM port ME instances are created at the
             * OMCI level, the OMCI stack will obtain the GEM port encryption
             * state from the GPON driver, and reflect the value in the GEM
             * port ME instances.
             */
            if ((ret != CMSRET_SUCCESS) && (ret != CMSRET_OBJECT_NOT_FOUND))
            {
                omciLog_error("pm_setGemEncryptionState failed, "
                  "numOfEntries=%u, i=%d, gemPortId=%u, encrypted=%d, ret=%d",
                  encryptStateUpd.numOfEntries, i,
                  encryptStateUpd.encryptState[i].gemPortId,
                  encryptStateUpd.encryptState[i].encrypted,
                  ret);
            }
        }
    }
    else
    {
         omciLog_error("getEncryptStateUpdate failed, ret = %d",
           result);
    }
}

/*****************************************************************************
*  FUNCTION:  pm_setArcByOidMeId
*  PURPOSE:   Find the given object and set ARC value.
*  PARAMETERS:
*      oid - object oid.
*      meId - object ME id.
*      arcMode - enable/disable.
*  RETURNS:
*      TRUE if found and set, FALSE otherwise.
*  NOTES:
*      pm_setArcByOidMeId() accesses OMCI MIB. Make sure the PM data lock
*      is unlocked to avoid the situation of acquiring both PM data and
*      OMCI MIB locks (potential deadlock if the acquiring order by others
*      is different).
*****************************************************************************/
static UBOOL8 pm_setArcByOidMeId(UINT16 oid, UINT16 meId, UBOOL8 arcMode)
{
    UBOOL8 found = FALSE;

    pmdata_lckcheck(__FUNCTION__, 0);

    if (omciPmInitCtrl.setArcByOidMeIdCb != NULL)
    {
        omciLog_notice("setArcByOidMeId(%u,%u)", oid, meId);
        found = omciPmInitCtrl.setArcByOidMeIdCb(oid, meId, arcMode);
    }

    return found;
}

/*****************************************************************************
*  FUNCTION:  pm_setGemEncryptionState
*  PURPOSE:   Set GEM port encryption state.
*  PARAMETERS:
*      portId - GEM port ID.
*      state - GEM port encryption state (1-encrypted, 0-not encrypted).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      setGemEncryptionState() accesses OMCI MIB. Make sure the PM data lock
*      is unlocked to avoid the situation of acquiring both PM data and
*      OMCI MIB locks (potential deadlock if the acquiring order by others
*      is different).
*****************************************************************************/
static CmsRet pm_setGemEncryptionState(UINT32 portId, UINT32 state)
{
    CmsRet ret = CMSRET_SUCCESS;

    pmdata_lckcheck(__FUNCTION__, 0);

    if (omciPmInitCtrl.setGemEncryptionStateCb != NULL)
    {
        omciLog_notice("setGemEncryptionState(%d, %d)", portId, state);
        ret = omciPmInitCtrl.setGemEncryptionStateCb(portId, state);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  pm_updateOmciObjStatus
*  PURPOSE:   Update OMCI object read-only status attributes.
*  PARAMETERS:
*  RETURNS:
*      objP - Pointer to the object status.
*  NOTES:
*      pm_updateOmciObjStatus() accesses OMCI MIB. Make sure the PM data lock
*      is unlocked to avoid the situation of acquiring both PM data and
*      OMCI MIB locks (potential deadlock if the acquiring order by others
*      is different).
*****************************************************************************/
static CmsRet pm_updateOmciObjStatus(void *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    pmdata_lckcheck(__FUNCTION__, 0);

    if (omciPmInitCtrl.updateOmciObjStatusCb != NULL)
    {
        omciLog_notice("updateOmciObjStatusCb(%p)", objP);
        ret = omciPmInitCtrl.updateOmciObjStatusCb(objP);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  pm_getEnetMeInfo
*  PURPOSE:   Get ETH port ME id based on given port index.
*  PARAMETERS:
*      portIdx - port index (0-based).
*      oidP - pointer to oid.
*      meIdP - pointer to ME id.
*      isVirtualP - whether this port is represented by a "virtual" port.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 pm_getEnetMeInfo(UINT32 portIdx, UINT16 *oidP,
  UINT16 *meIdP, UBOOL8 *isVirtualP)
{
    UBOOL8 found = FALSE;
    OmciInvEthPortInfo *portInfoP = NULL;

    if ((portIdx >= omciPmInitCtrl.onuInvData.ethUniNumHw) ||
      (portIdx >= OMCI_PHY_ETH_PORT_MAX))
    {
        omciLog_error("Invalid portIdx=%d, hw=%d, max=%d",
          portIdx, omciPmInitCtrl.onuInvData.ethUniNumHw,
          OMCI_PHY_ETH_PORT_MAX);
        return found;
    }

    portInfoP = &omciPmInitCtrl.onuInvData.ethPortInfo[portIdx];
    if (portInfoP->portType != OMCI_ETH_PORT_TYPE_NONE)
    {
        found = TRUE;
        *oidP = portInfoP->oid;
        *meIdP = portInfoP->meId;
        *isVirtualP = (portInfoP->portType == OMCI_ETH_PORT_TYPE_RG) ?
          TRUE : FALSE;
    }

    return found;
}

/*****************************************************************************
*  FUNCTION:  pm_findGemPortIdx
*  PURPOSE:   Get GEM port index from the given ME type and id.
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*  RETURNS:
*      GEM port index.
*  NOTES:
*      None.
*****************************************************************************/
static UINT16 pm_findGemPortIdx(UINT16 oid, UINT16 meId)
{
    CmsRet ret = CMSRET_SUCCESS;
    UINT32 gemPortIndex = INVALID_PHY_PORT;

    ret = omci_pm_getPhyPortIndexFromMeId(oid, meId, &gemPortIndex, NULL);

    return ((ret == CMSRET_SUCCESS) ? (UINT16)gemPortIndex : INVALID_PHY_PORT);
}

/*****************************************************************************
*  FUNCTION:  pm_getExtPmPhyPortInfo
*  PURPOSE:   Get the associated physical port info.
*  PARAMETERS:
*      control - pointer to EXT PM control block.
*      portIdxP - pointer to physical port index.
*      tpTypeP - pointer to MAC bridge port TP type.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet pm_getExtPmPhyPortInfo(UINT8 *control, UINT16 *portIdxP,
  UINT8 *tpTypeP)
{
    UINT16 parentMeClass = getExtPmParentMeClass(control);
    UINT16 parentMeInst = getExtPmParentMeInst(control);
    CmsRet ret = CMSRET_SUCCESS;

    switch (parentMeClass)
    {
        case 47: /* MAC bridge port configuration data */
            *portIdxP = pm_findPhysicalPortFromMacBp(parentMeInst, tpTypeP);
            break;
        case 11: /* Physical path termination point Ethernet UNI */
            *portIdxP = omci_pm_findEnetPort(parentMeInst);
            *tpTypeP = OMCI_BP_TP_PPTP_ETH;
            break;
        case 266: /* GEM interworking termination point */
            *portIdxP = pm_findGemPortIdx(MDMOID_GEM_INTERWORKING_TP,
              parentMeInst);
            *tpTypeP = OMCI_BP_TP_GEM_INTERWORKING;
            break;
        case 281: /* Multicast GEM interworking termination point */
            *portIdxP = pm_findGemPortIdx(
              MDMOID_MULTICAST_GEM_INTERWORKING_TP, parentMeInst);
            *tpTypeP = OMCI_BP_TP_MCAST_GEM_INTERWORKING;
            break;
        case 329: /* Virtual Ethernet interface point */
            *portIdxP = PORT_VEIP;
            *tpTypeP = OMCI_BP_TP_VEIP;
            break;
        case 162: /* Physical path termination point MoCA UNI */
            *tpTypeP = OMCI_BP_TP_PPTP_MOCA;
            break;
        default:
            ret = CMSRET_INVALID_ARGUMENTS;
            omciLog_error("Invalid parent ME class (%d, %d)",
              parentMeClass, parentMeInst);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  pm_findPhysicalPortFromMacBp
*  PURPOSE:   Get physical port index from the given MAC bridge port ME id.
*  PARAMETERS:
*      meId - ME id.
*      tpTypeP - TP type.
*  RETURNS:
*      Physical port index (a GEM port index or UNI port index).
*  NOTES:
*      None.
*****************************************************************************/
static UINT16 pm_findPhysicalPortFromMacBp(UINT16 meId, UINT8 *tpTypeP)
{
    CmsRet ret = CMSRET_SUCCESS;
    UINT32 phyPortIndex = INVALID_PHY_PORT;

    ret = omci_pm_getPhyPortIndexFromMeId(MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA,
      meId, &phyPortIndex, tpTypeP);

    return ((ret == CMSRET_SUCCESS) ? (UINT16)phyPortIndex : INVALID_PHY_PORT);
}

/*****************************************************************************
*  FUNCTION:  pm_getPhyPort
*  PURPOSE:   Get the associated physical port info.
*  PARAMETERS:
*      oid - PM object oid.
*      meId - PM object ME id.
*  RETURNS:
*      Physical port index or INVALID_PHY_PORT.
*  NOTES:
*      None.
*****************************************************************************/
static UINT16 pm_getPhyPort(UINT16 oid, UINT16 meId)
{
    UINT8 tpType = 0;
    UINT16 portIdx = INVALID_PHY_PORT;

    if ((oid == MDMOID_ETHERNET_PM_HISTORY_DATA) ||
      (oid == MDMOID_ETHERNET_PM_HISTORY_DATA2) ||
      (oid == MDMOID_ETHERNET_PM_HISTORY_DATA3))
    {
        portIdx = omci_pm_findEnetPort(meId);
    }
    else if ((oid == MDMOID_DOWNSTREAM_ETHERNET_FRAME_PM_HISTORY_DATA) ||
      (oid == MDMOID_UPSTREAM_ETHERNET_FRAME_PM_HISTORY_DATA))
    {
        portIdx = pm_findPhysicalPortFromMacBp(meId, &tpType);
    }
    else if ((oid == MDMOID_GEM_PORT_PM_HISTORY_DATA) ||
#ifdef ENABLE_ME_GEM_PMHD_9844
      (oid == MDMOID_GEM_PORT_PM_HISTORY_DATA9844) ||
#endif /* ENABLE_ME_GEM_PMHD_9844 */
      (oid == MDMOID_GAL_ETHERNET_PM_HISTORY_DATA))
    {
        portIdx = pm_findGemPortIdx(MDMOID_GEM_PORT_NETWORK_CTP,
          meId);
    }
#ifdef DMP_X_ITU_ORG_VOICE_1
    else if (oid == MDMOID_RTP_PM_HISTORY_DATA)
    {
        portIdx = omci_pm_findVoipPort(meId);
    }
#endif /* DMP_X_ITU_ORG_VOICE_1 */

    return portIdx;
}

/*****************************************************************************
*  FUNCTION:  pm_procMibUpdtAniGParams
*  PURPOSE:   Update ANI-G ME attributes in the OMCI MIB.
*  PARAMETERS:
*      aniGParamsP - pointer to parameters related to ANI-G ME.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_procMibUpdtAniGParams(AniGOpticalParms_t *aniGParamsP)
{
    AniGObject obj = {0};

    obj._oid = MDMOID_ANI_G;
    obj.managedEntityId = omci_pm_getAniGMeId();
    obj.opticalSignalLevel = aniGParamsP->rxPower;
    obj.txOpticalLevel = aniGParamsP->txPower;

    if (pm_updateOmciObjStatus(&obj) != CMSRET_SUCCESS)
    {
        omciLog_error("pm_updateOmciObjStatus() oidMeId(%u,%u) failed",
          obj._oid, obj.managedEntityId);
    }
}

/*****************************************************************************
*  FUNCTION:  omci_pm_sendAlarm
*  PURPOSE:   Send OMCI alarm message using the callback function.
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*      alarmBitmap - alarm bitmap array.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_sendAlarm(UINT16 oid, UINT16 meId, UINT8 alarmBitmap[])
{
    if (omciPmInitCtrl.sendOmciAlarmCb != NULL)
    {
        omciPmInitCtrl.sendOmciAlarmCb(oid, meId, alarmBitmap);
    }
}

/*****************************************************************************
*  FUNCTION:  omci_pm_sendAvc
*  PURPOSE:   Send OMCI AVC message using the callback function.
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*      attrNum - number of attributes.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_sendAvc(UINT16 oid, UINT16 meId, UINT8 attrNum, ...)
{
    va_list args;

    pmdata_lckcheck(__FUNCTION__, 0);

    if (omciPmInitCtrl.sendOmciAvcCb != NULL)
    {
        va_start(args, attrNum);
        omciPmInitCtrl.sendOmciAvcCb(oid, meId, attrNum, args);
        va_end(args);
    }
}

/*****************************************************************************
*  FUNCTION:  omci_pm_sendTestResult
*  PURPOSE:   Send OMCI Test Result message using the callback function.
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*      tcId - OMCI transaction Id that identifies a test operation.
*      type - test result type.
*      testResultP - pointer to the test result.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_sendTestResult(UINT16 oid, UINT16 meId, UINT16 tcId,
  OmciTestResultType type, void *testResultP)
{
    if (omciPmInitCtrl.sendOmciTestResultCb != NULL)
    {
        omciPmInitCtrl.sendOmciTestResultCb(oid, meId, tcId, type, testResultP);
    }
}

/*****************************************************************************
*  FUNCTION:  omci_pm_sendIpcMsg
*  PURPOSE:   Send an IPC message using the callback function.
*  PARAMETERS:
*      msgId - IPC message id.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_sendIpcMsg(UINT32 msgId)
{
    if (omciPmInitCtrl.sendSimpleIpcCb != NULL)
    {
        omciLog_notice("omci_pm_sendIpcMsg(), id %d", msgId);
        omciPmInitCtrl.sendSimpleIpcCb(msgId);
    }
}

/*****************************************************************************
*  FUNCTION:  omci_pm_getOmciObj
*  PURPOSE:   Get an OMCI object of the given oid and meId.
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*      objPP - Pointer to the OMCI object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      omci_pm_getOmciObj() accesses OMCI MIB. Make sure the PM data lock
*      is unlocked to avoid the situation of acquiring both PM data and
*      OMCI MIB locks (potential deadlock if the acquiring order by others
*      is different).
*****************************************************************************/
CmsRet omci_pm_getOmciObj(UINT16 oid, UINT16 meId, void **objPP)
{
    CmsRet ret = CMSRET_SUCCESS;

    pmdata_lckcheck(__FUNCTION__, 0);

    if (omciPmInitCtrl.getOmciObjCb != NULL)
    {
        omciLog_notice("getOmciObj(%d, %d, %p)", oid, meId, objPP);
        ret = omciPmInitCtrl.getOmciObjCb(oid, meId, objPP);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_getPhyPortIndexFromMeId
*  PURPOSE:   Get physical port index from the given ME type and id.
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*      portIdxP - pointer to physical port index.
*      tpTypeP - TP type if the ME instance is a MAC bridge port.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet omci_pm_getPhyPortIndexFromMeId(UINT16 oid, UINT16 meId,
  UINT32 *portIdxP, UINT8 *tpTypeP)
{
    CmsRet ret = CMSRET_SUCCESS;

    if (omciPmInitCtrl.getPhyPortIndexFromMeIdCb != NULL)
    {
        omciLog_notice("getPhyPortIndexFromMeId(%d, %d, %p, %p)",
          oid, meId, portIdxP, tpTypeP);
        ret = omciPmInitCtrl.getPhyPortIndexFromMeIdCb(oid, meId,
          portIdxP, tpTypeP);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("getPhyPortIndexFromMeId(%d, %d) failed, ret=%d",
              oid, meId, ret);
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_getVoipPptpMeIds
*  PURPOSE:   Get POTS port ME id based on given port index.
*  PARAMETERS:
*      portIdx - port index.
*  RETURNS:
*      ME id.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omci_pm_getVoipPptpMeIds(UINT32 portIdx)
{
    UINT32 objId = INVALID_OBJ_ID;
    OmciInvPotsPortInfo *portInfoP = NULL;

    if ((portIdx >= omciPmInitCtrl.onuInvData.potsUniNumHw) ||
      (portIdx >= OMCI_PHY_POTS_PORT_MAX))
    {
        omciLog_error("Invalid portIdx=%d, hw=%d, max=%d",
          portIdx, omciPmInitCtrl.onuInvData.potsUniNumHw,
          OMCI_PHY_POTS_PORT_MAX);
        return objId;
    }

    portInfoP = &omciPmInitCtrl.onuInvData.potsPortInfo[portIdx];

    if (portInfoP->exist != FALSE)
    {
        objId = portInfoP->meId;
    }

    return objId;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_findVoipPort
*  PURPOSE:   Get port index from the given ME id.
*  PARAMETERS:
*      meId - ME id.
*  RETURNS:
*      Port index.
*  NOTES:
*      None.
*****************************************************************************/
UINT16 omci_pm_findVoipPort(UINT16 meId)
{
    UINT16 portIdx = VOIP_PORT_MAX;
    OmciInvPotsPortInfo *portInfoP = NULL;

    portInfoP = &omciPmInitCtrl.onuInvData.potsPortInfo[0];

    for (portIdx = 0; portIdx < omciPmInitCtrl.onuInvData.potsUniNumHw;
      portIdx++)
    {
        if ((portInfoP->meId == meId) &&
          (portInfoP->oid == MDMOID_PPTP_POTS_UNI))
        {
            return portIdx;
        }
        portInfoP++;
    }

    omciLog_error("POTS UNI ME id %d does not have matching port index", meId);

    return INVALID_PHY_PORT;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_getEthLanNum
*  PURPOSE:   Get total number of ETH ports.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Number of ETH ports.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omci_pm_getEthLanNum(void)
{
    return (omciPmInitCtrl.onuInvData.ethUniNumHw);
}

/*****************************************************************************
*  FUNCTION:  omci_pm_getAniGMeId
*  PURPOSE:   Get ANI-G ME id.
*  PARAMETERS:
*      None.
*  RETURNS:
*      ME id.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omci_pm_getAniGMeId(void)
{
    return (omciPmInitCtrl.onuInvData.aniPortInfo[0].meId);
}

/*****************************************************************************
*  FUNCTION:  omci_pm_getPhyPortIndexFromMeId
*  PURPOSE:   Get physical port index from the given ME type and id.
*  PARAMETERS:
*      meId - ME id.
*  RETURNS:
*      Port index.
*  NOTES:
*      None.
*****************************************************************************/
UINT16 omci_pm_findEnetPort(UINT16 meId)
{
    UINT16 portIdx = 0;
    UINT16 veipPptpUniMeId;
    OmciInvEthPortInfo *portInfoP = NULL;

    /* "PPTP_ETH_UNI as VEIP" case. */
    veipPptpUniMeId = omciPmInitCtrl.onuInvData.veipPptpUniMeId;
    if ((veipPptpUniMeId != INVALID_MEID) && (veipPptpUniMeId == meId))
    {
        return PORT_VEIP;
    }

    /* "Normal" PPTP ETH UNI case. */
    portInfoP = &omciPmInitCtrl.onuInvData.ethPortInfo[0];

    for (portIdx = 0; portIdx < omciPmInitCtrl.onuInvData.ethUniNumHw;
      portIdx++)
    {
        if ((portInfoP->meId == meId) &&
          (portInfoP->oid == MDMOID_PPTP_ETHERNET_UNI) &&
          (portInfoP->portType != OMCI_ETH_PORT_TYPE_RG))
        {
            return portIdx;
        }
        portInfoP++;
    }

    omciLog_error("ETH UNI ME id %d does not have matching port index", meId);

    return INVALID_PHY_PORT;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_getPptpUniIfName
*  PURPOSE:   Get ETH port interface name by OAM port index.
*  PARAMETERS:
*      portIndex - Ethernet port index.
*      ifName - pointer to the interface name string.
*      ifNameLen - size of ifName.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_getPptpUniIfName(UINT32 portIndex, char *ifName,
  UINT32 ifNameLen)
{
    if ((portIndex >= omciPmInitCtrl.onuInvData.ethUniNumHw) ||
      (portIndex >= OMCI_PHY_ETH_PORT_MAX))
    {
        omciLog_error("Invalid portIdx=%d, hw=%d, max=%d",
          portIndex, omciPmInitCtrl.onuInvData.ethUniNumHw,
          OMCI_PHY_ETH_PORT_MAX);
        return;
    }

    memset(ifName, 0, ifNameLen);
    snprintf(ifName, ifNameLen, "%s",
      omciPmInitCtrl.onuInvData.ethPortInfo[portIndex].ifName);
}

/*****************************************************************************
*  FUNCTION:  omci_pm_getOmciMaeEnetPortMeId
*  PURPOSE:   Check whether the ETH port index is OMCI-managed and
*             administrative enabled (MAE), and find the ME id.
*  PARAMETERS:
*      portIndex - Ethernet port index.
*      pptpMeIdP - pointer to PPTP ETH UNI ME id.
*  RETURNS:
*      TRUE if OMCI-managed and administrative enabled, FALSE otherwise.
*  NOTES:
*      Will return FALSE on a "PPTP_ETH_UNI as VEIP" port.
*****************************************************************************/
UBOOL8 omci_pm_getOmciMaeEnetPortMeId(UINT32 portIndex, UINT32 *pptpMeIdP)
{
    UINT16 oid;
    UINT16 meId;
    UBOOL8 isVirtual = FALSE;
    UBOOL8 found = FALSE;

    found = pm_getEnetMeInfo(portIndex, &oid, &meId, &isVirtual);
    if ((found == TRUE) && (isVirtual == FALSE))
    {
        if (pptpMeIdP != NULL)
        {
            *pptpMeIdP = meId;
        }
        if (omci_pm_isAdminStateEnabled(oid, meId) == TRUE)
        {
            return TRUE;
        }
    }

    return FALSE;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_isEnetPortVeipMae
*  PURPOSE:   Check whether the ETH port index belongs to a VEIP interface
*             and admin state is unlocked.
*  PARAMETERS:
*      portIndex - Ethernet port index.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omci_pm_isEnetPortVeipMae(UINT32 portIndex)
{
    UINT16 oid;
    UINT16 meId;
    UBOOL8 isVirtual = FALSE;
    UBOOL8 found = FALSE;

    found = pm_getEnetMeInfo(portIndex, &oid, &meId, &isVirtual);
    if ((found == TRUE) && (isVirtual == TRUE))
    {
        if (omci_pm_isAdminStateEnabled(oid, meId) == TRUE)
        {
            return TRUE;
        }
    }

    return FALSE;
}

/*****************************************************************************
*  FUNCTION:  omci_pm_getVeipCreatedFlag
*  PURPOSE:   Get the veip interface created flag in omciPmInitCtrl.
*  PARAMETERS:
*      portIndex - VEIP port index.
*  RETURNS:
*      createdFlag.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omci_pm_getVeipCreatedFlag(UINT32 portIndex __attribute__((unused)))
{
    return omciPmRuntimeData.veipData.created;
}

/*****************************************************************************
*  FUNCTION:  pmapi_intf_setVeipCreatedFlag
*  PURPOSE:   Set the veip interface created flag.
*  PARAMETERS:
*      oid - VEIP oid.
*      meId - VEIP ME id.
*      createdFlag - whether the VEIP interface is created at device/Linux level.
*  RETURNS:
*      None.
*  NOTES:
*      No need to obtain the lock.
*****************************************************************************/
void pmapi_intf_setVeipCreatedFlag(UINT16 oid __attribute__((unused)),
  UINT16 meId __attribute__((unused)), UBOOL8 createdFlag)
{
    omciPmRuntimeData.veipData.created = createdFlag;
}

/*****************************************************************************
*  FUNCTION:  pmapi_init
*  PURPOSE:   Initialize PM lib.
*  PARAMETERS:
*      initCtrlP - pointer to PM init control data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_init(OmciPmInitCtrl *initCtrlP)
{
    pmdata_lock_init();

    memcpy(&omciPmInitCtrl, initCtrlP, sizeof(OmciPmInitCtrl));
}

/*****************************************************************************
*  FUNCTION:  pmapi_release
*  PURPOSE:   Release PM records. This function is called upon PM thread
*             exit or OMCI MIB reset.
*  PARAMETERS:
*      mibReset - TRUE: MIB reset, FALSE: PM thread exit.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_release(UBOOL8 mibReset)
{
    pmlock();

    /* Release all BCM_OMCIPM_ENTRY records (if any). */
    omci_pm_releaseAll();

    /* Release all threshold records (if any). */
    omci_threshold_releaseAll();

    /* Release all frozen and Non TCA alarm records (if any). */
    omci_alarm_releaseAll(mibReset);

    /* Release all test records. */
    omci_test_releaseAll();

    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_statusToCmsRet
*  PURPOSE:   Convert pmStatus to CmsRet return code.
*  PARAMETERS:
*      pmStatus - PM status value.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet pmapi_statusToCmsRet(BCM_OMCI_PM_STATUS pmStatus)
{
    CmsRet ret = CMSRET_SUCCESS;

    switch (pmStatus)
    {
        case OMCI_PM_STATUS_SUCCESS:
            ret = CMSRET_SUCCESS;
            break;
        case OMCI_PM_STATUS_INVALID_ARGUMENTS:
            ret = CMSRET_INVALID_ARGUMENTS;
            break;
        case OMCI_PM_STATUS_PARAMETER_ERROR:
            ret = CMSRET_INVALID_PARAM_VALUE;
            break;
        case OMCI_PM_STATUS_NOT_FOUND:
            ret = CMSRET_OBJECT_NOT_FOUND;
            break;
        case OMCI_PM_STATUS_INIT_FAILED:
        case OMCI_PM_STATUS_ERROR:
        case OMCI_PM_STATUS_LOAD_ERROR:
        case OMCI_PM_STATUS_STATE_ERROR:
        case OMCI_PM_STATUS_ALLOC_ERROR:
        case OMCI_PM_STATUS_RESOURCE_ERROR:
        case OMCI_PM_STATUS_IN_USE:
        case OMCI_PM_STATUS_NOT_SUPPORTED:
        case OMCI_PM_STATUS_NOT_REGISTERED:
        case OMCI_PM_STATUS_TIMEOUT:
            ret = CMSRET_INTERNAL_ERROR;
            break;
        default:
            omciLog_error("pmStatus is out of range, pmStatus=%u",
              pmStatus);
            ret = CMSRET_INVALID_ARGUMENTS;
            break;
    }

    omciLog_debug("pmStatus=%u, ret=%d", pmStatus, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  pmapi_debugDumpInfo
*  PURPOSE:   PM debug function to dump internal data.
*  PARAMETERS:
*      flag - input flag.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_debugDumpInfo(UINT32 flag)
{
    pmlock();

    if ((flag == OMCI_DUMP_PM_THR) || (flag == OMCI_DUMP_PM_ALL))
    {
        omci_threshold_dumpAll();
    }

    if ((flag == OMCI_DUMP_PM_ALARM) || (flag == OMCI_DUMP_PM_ALL))
    {
        omci_alarm_dumpAll();
    }

    if ((flag == OMCI_DUMP_PM_ADMIN) || (flag == OMCI_DUMP_PM_ALL))
    {
        omci_pm_admin_dumpAll();
    }

    if ((flag == OMCI_DUMP_PM_COUNTER) || (flag == OMCI_DUMP_PM_ALL))
    {
        omci_pm_counter_dumpAll();
    }

    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_pm_createObject
*  PURPOSE:   Create a PM object.
*  PARAMETERS:
*      oid - PM object oid.
*      meId - PM object ME id.
*      port_ID - physical port ID of the driver.
*      thrId - threshold ME id (32bit or 64bit).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet pmapi_pm_createObject(UINT16 oid, UINT16 meId, UINT16 port_ID,
  UINT16 thrId)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;
    CmsRet ret = CMSRET_INVALID_ARGUMENTS;
    UINT16 portIdxUpdt = pm_getPhyPort(oid, meId);

    pmlock();

    /* Switch on OMCI PM object identifier. */
    switch (oid)
    {
        case MDMOID_ETHERNET_PM_HISTORY_DATA:
        case MDMOID_ETHERNET_PM_HISTORY_DATA2:
        case MDMOID_ETHERNET_PM_HISTORY_DATA3:
        case MDMOID_DOWNSTREAM_ETHERNET_FRAME_PM_HISTORY_DATA:
        case MDMOID_UPSTREAM_ETHERNET_FRAME_PM_HISTORY_DATA:
            /* Create PM object. */
            pmRet = omci_pm_create(oid, meId, portIdxUpdt, thrId);
            break;
        case MDMOID_GAL_ETHERNET_PM_HISTORY_DATA:
            if (portIdxUpdt < GPON_PORT_MAX)
            {
                /* Create PM object. */
                pmRet = omci_pm_create(oid, meId, portIdxUpdt, thrId);
            }
            else
            {
                /* Log error. */
                pmRet = OMCI_PM_STATUS_PARAMETER_ERROR;
                omciLog_error("MDMOID_GAL_ETHERNET_PM_HISTORY_DATA "
                  "invalid port: %d", portIdxUpdt);
            }
            break;
        case MDMOID_MOCA_ETHERNET_PM_HISTORY_DATA:
            if (port_ID < MOCA_PORT_MAX)
            {
                /* Create PM object. */
                pmRet = omci_pm_create(oid, meId, port_ID, thrId);
            }
            else
            {
                /* Log error. */
                omciLog_error("MDMOID_MOCA_ETHERNET_PM_HISTORY_DATA "
                  "invalid port: %d", port_ID);
            }
            break;
        case MDMOID_MOCA_INTERFACE_PM_HISTORY_DATA:
            if (port_ID < MOCA_PORT_MAX)
            {
                /* Create PM object. */
                pmRet = omci_pm_create(oid, meId, port_ID, thrId);
            }
            else
            {
                /* Log error. */
                omciLog_error("MDMOID_MOCA_INTERFACE_PM_HISTORY_DATA "
                  "invalid port: %d", port_ID);
            }
            break;
        case MDMOID_GEM_PORT_PM_HISTORY_DATA:
#ifdef ENABLE_ME_GEM_PMHD_9844
        case MDMOID_GEM_PORT_PM_HISTORY_DATA9844:
#endif /* ENABLE_ME_GEM_PMHD_9844 */
            if (portIdxUpdt < GPON_PORT_MAX)
            {
                /* Create PM object. */
                pmRet = omci_pm_create(oid, meId, portIdxUpdt, thrId);
            }
            else
            {
                /* Log error. */
                omciLog_error("MDMOID_GEM_PORT_PM_HISTORY_DATA "
                  "invalid port: %d", portIdxUpdt);
            }
            break;
        case MDMOID_FEC_PM_HISTORY_DATA:
        case MDMOID_X_GPON_TC_PM_HISTORY_DATA:
        case MDMOID_X_GPON_DS_MGMT_PM_HISTORY_DATA:
        case MDMOID_X_GPON_US_MGMT_PM_HISTORY_DATA:
        case MDMOID_ENHANCED_FEC_PM_HD:
        case MDMOID_ENHANCED_TC_PM_HD:
        case MDMOID_ENERGY_CONSUMPTION_PM_HISTORY_DATA:
            pmRet = omci_pm_create(oid, meId, port_ID, thrId);
            break;
        case MDMOID_RTP_PM_HISTORY_DATA:
            pmRet = omci_pm_create(oid, meId, portIdxUpdt, thrId);
            break;
        case MDMOID_IP_HOST_PM_HISTORY_DATA:
            pmRet = omci_pm_create(oid, meId, port_ID, thrId);
            break;
        case MDMOID_MAC_BRIDGE_PM_HISTORY_DATA:
            pmRet = omci_pm_create(oid, meId, port_ID, thrId);
            break;
        case MDMOID_MAC_BRIDGE_PORT_PM_HISTORY_DATA:
            pmRet = omci_pm_create(oid, meId, port_ID, thrId);
            break;
        default:
            /* Log error. */
            pmRet = OMCI_PM_STATUS_NOT_SUPPORTED;
            omciLog_error("Unknown oid:%d", oid);
            break;
    }

    pmunlock();

    ret = pmapi_statusToCmsRet(pmRet);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  pmapi_pm_deleteObject
*  PURPOSE:   Delete a PM object.
*  PARAMETERS:
*      oid - PM object oid.
*      meId - PM object ME id.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_pm_deleteObject(UINT16 oid, UINT16 meId)
{
    pmlock();

    switch (oid)
    {
        case MDMOID_ETHERNET_PM_HISTORY_DATA:
        case MDMOID_ETHERNET_PM_HISTORY_DATA2:
        case MDMOID_ETHERNET_PM_HISTORY_DATA3:
        case MDMOID_DOWNSTREAM_ETHERNET_FRAME_PM_HISTORY_DATA:
        case MDMOID_UPSTREAM_ETHERNET_FRAME_PM_HISTORY_DATA:
        case MDMOID_FEC_PM_HISTORY_DATA:
        case MDMOID_X_GPON_TC_PM_HISTORY_DATA:
        case MDMOID_X_GPON_DS_MGMT_PM_HISTORY_DATA:
        case MDMOID_X_GPON_US_MGMT_PM_HISTORY_DATA:
        case MDMOID_ENHANCED_FEC_PM_HD:
        case MDMOID_ENHANCED_TC_PM_HD:
        case MDMOID_GEM_PORT_PM_HISTORY_DATA:
#ifdef ENABLE_ME_GEM_PMHD_9844
        case MDMOID_GEM_PORT_PM_HISTORY_DATA9844:
#endif /* ENABLE_ME_GEM_PMHD_9844 */
        case MDMOID_MOCA_ETHERNET_PM_HISTORY_DATA:
        case MDMOID_MOCA_INTERFACE_PM_HISTORY_DATA:
        case MDMOID_GAL_ETHERNET_PM_HISTORY_DATA:
        case MDMOID_RTP_PM_HISTORY_DATA:
        case MDMOID_IP_HOST_PM_HISTORY_DATA:
        case MDMOID_MAC_BRIDGE_PM_HISTORY_DATA:
        case MDMOID_MAC_BRIDGE_PORT_PM_HISTORY_DATA:
        case MDMOID_ETHERNET_FRAME_EXTENDED_PM:
        case MDMOID_ETHERNET_FRAME_EXTENDED_PM64_BIT:
        case MDMOID_ENERGY_CONSUMPTION_PM_HISTORY_DATA:
            (void)omci_pm_delete(oid, meId);
            break;
        default:
            /* Log error. */
            omciLog_error("Unknown oid:%d", oid);
            break;
    }

    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_pm_getObject
*  PURPOSE:   Get a PM object.
*  PARAMETERS:
*      oid - PM object oid.
*      meId - PM object ME id.
*      ppData - pointer to retrieved data.
*      pDataLen - PM data len.
*  RETURNS:
*      None.
*  NOTES:
*      User must free the returned object.
*****************************************************************************/
void pmapi_pm_getObject(UINT16 oid, UINT16 meId, void **ppData,
  UINT16 *pDataLen)
{
    UINT16 objLen = 0;
    void *dataP = NULL;
    void *copyP = NULL;

    pmlock();

    pm_getObject(oid, meId, FALSE, &dataP, &objLen);
    if ((objLen != 0) && (dataP != NULL))
    {
        copyP = omciMem_alloc(objLen);
        if (copyP != NULL)
        {
            memcpy(copyP, dataP, objLen);
            *ppData = copyP;
            *pDataLen = objLen;
        }
        else
        {
            omciLog_error("omciMem_alloc(%d) failed", objLen);
            *ppData = NULL;
            *pDataLen = 0;
        }
    }

    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_pm_getCurrentObject
*  PURPOSE:   Get a PM object current data.
*  PARAMETERS:
*      oid - PM object oid.
*      meId - PM object ME id.
*      ppData - pointer to retrieved data.
*      pDataLen - PM data len.
*  RETURNS:
*      None.
*  NOTES:
*      User must free the returned object.
*****************************************************************************/
void pmapi_pm_getCurrentObject(UINT16 oid, UINT16 meId, void **ppData,
  UINT16 *pDataLen)
{
    UINT16 objLen = 0;
    void *dataP = NULL;
    void *copyP = NULL;

    pmlock();

    pm_getObject(oid, meId, TRUE, &dataP, &objLen);
    if ((objLen != 0) && (dataP != NULL))
    {
        copyP = omciMem_alloc(objLen);
        if (copyP != NULL)
        {
            memcpy(copyP, dataP, objLen);
            *ppData = copyP;
            *pDataLen = objLen;
        }
        else
        {
            omciLog_error("omciMem_alloc(%d) failed", objLen);
            *ppData = NULL;
            *pDataLen = 0;
        }
    }

    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_pm_setObject
*  PURPOSE:   Set a PM object.
*  PARAMETERS:
*      oid - PM object oid.
*      meId - PM object ME id.
*      thrId - threshold id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_pm_setObject(UINT16 oid, UINT16 meId, UINT16 thrId)
{
    pmlock();

    switch (oid)
    {
        case MDMOID_ETHERNET_PM_HISTORY_DATA:
        case MDMOID_ETHERNET_PM_HISTORY_DATA2:
        case MDMOID_ETHERNET_PM_HISTORY_DATA3:
        case MDMOID_DOWNSTREAM_ETHERNET_FRAME_PM_HISTORY_DATA:
        case MDMOID_UPSTREAM_ETHERNET_FRAME_PM_HISTORY_DATA:
        case MDMOID_FEC_PM_HISTORY_DATA:
        case MDMOID_X_GPON_TC_PM_HISTORY_DATA:
        case MDMOID_X_GPON_DS_MGMT_PM_HISTORY_DATA:
        case MDMOID_X_GPON_US_MGMT_PM_HISTORY_DATA:
        case MDMOID_ENHANCED_FEC_PM_HD:
        case MDMOID_ENHANCED_TC_PM_HD:
        case MDMOID_GEM_PORT_PM_HISTORY_DATA:
#ifdef ENABLE_ME_GEM_PMHD_9844
        case MDMOID_GEM_PORT_PM_HISTORY_DATA9844:
#endif /* ENABLE_ME_GEM_PMHD_9844 */
        case MDMOID_MOCA_ETHERNET_PM_HISTORY_DATA:
        case MDMOID_MOCA_INTERFACE_PM_HISTORY_DATA:
        case MDMOID_GAL_ETHERNET_PM_HISTORY_DATA:
        case MDMOID_RTP_PM_HISTORY_DATA:
        case MDMOID_IP_HOST_PM_HISTORY_DATA:
        case MDMOID_MAC_BRIDGE_PM_HISTORY_DATA:
        case MDMOID_MAC_BRIDGE_PORT_PM_HISTORY_DATA:
        case MDMOID_ENERGY_CONSUMPTION_PM_HISTORY_DATA:
            (void)omci_pm_set(oid, meId, thrId);
            break;
        default:
            /* Log error. */
            omciLog_error("Unknown oid:%d", oid);
            break;
    }

    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_th_createObject
*  PURPOSE:   Create a threshold object.
*  PARAMETERS:
*      oid - threshold object oid.
*      meId - threshold object ME id.
*      pData - threshold data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_th_createObject(UINT16 oid, UINT16 meId, const void *pData)
{
    pmlock();

    switch (oid)
    {
        case MDMOID_THRESHOLD_DATA1:
        case MDMOID_THRESHOLD_DATA2:
        case MDMOID_THRESHOLD_DATA64_BIT:
            (void)omci_threshold_create(oid, meId, pData);
            break;
        default:
            /* Log error. */
            omciLog_error("Unknown threshold oid:%d", oid);
            break;
    }

    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_th_deleteObject
*  PURPOSE:   Delete a threshold object.
*  PARAMETERS:
*      oid - threshold object oid.
*      meId - threshold object ME id.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_th_deleteObject( UINT16 oid, UINT16 meId)
{
    pmlock();

    switch (oid)
    {
        case MDMOID_THRESHOLD_DATA1:
        case MDMOID_THRESHOLD_DATA2:
        case MDMOID_THRESHOLD_DATA64_BIT:
            (void)omci_threshold_delete(oid, meId);
            break;
        default:
            /* Log error. */
            omciLog_error("Unknown threshold oid: %d", oid);
            break;
    }

    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_th_setObject
*  PURPOSE:   Set a threshold object.
*  PARAMETERS:
*      oid - threshold object oid.
*      meId - threshold object ME id.
*      pData - pointer to set data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_th_setObject(UINT16 oid, UINT16 meId, const void *pData)
{
    pmlock();

    switch (oid)
    {
        case MDMOID_THRESHOLD_DATA1:
        case MDMOID_THRESHOLD_DATA2:
        case MDMOID_THRESHOLD_DATA64_BIT:
            (void)omci_threshold_set(oid, meId, pData);
            break;
        default:
            /* Log error. */
            omciLog_error("Unknown threshold oid:%d", oid);
            break;
    }

    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_th_isObjectExisted
*  PURPOSE:   Check whether a threshold object exists.
*  PARAMETERS:
*      oid - PM object oid.
*      meId - PM object ME id.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 pmapi_th_isObjectExisted(UINT16 oid, UINT16 meId)
{
    UBOOL8 ret = FALSE;

    pmlock();
    ret = omci_th_isObjectExisted(oid, meId);
    pmunlock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  pmapi_extPm_createObject
*  PURPOSE:   Create an EXT PM object.
*  PARAMETERS:
*      oid - PM object oid.
*      meId - PM object ME id.
*      control - control block.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet pmapi_extPm_createObject(UINT16 oid, UINT16 meId, UINT8 *control)
{
    UINT16 portIdx = INVALID_PHY_PORT;
    UINT8 tpType = 0; /* undefined tpType. */
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;
    CmsRet ret = CMSRET_INVALID_ARGUMENTS;

    ret = pm_getExtPmPhyPortInfo(control, &portIdx, &tpType);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("pm_getExtPmPhyPortInfo(%d, %d) failed, ret=%d",
          oid, meId, ret);
        /*
         * Continue to create the EXT PM object, as the OLT may update
         * the control block later.
         */
    }

    pmlock();

    /* Switch on OMCI PM object identifier. */
    switch (oid)
    {
        case MDMOID_ETHERNET_FRAME_EXTENDED_PM:
        case MDMOID_ETHERNET_FRAME_EXTENDED_PM64_BIT:
            pmRet = omci_extPm_create(oid, meId, control, portIdx, tpType);
            break;
        default:
            /* Log error. */
            pmRet = OMCI_PM_STATUS_NOT_SUPPORTED;
            omciLog_error("Unknown oid:%d", oid);
            break;
    }

    pmunlock();

    ret = pmapi_statusToCmsRet(pmRet);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  pmapi_extPm_setObject
*  PURPOSE:   Set an EXT PM object.
*  PARAMETERS:
*      oid - PM object oid.
*      meId - PM object ME id.
*      control - control block.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_extPm_setObject(UINT16 oid, UINT16 meId, UINT8 *control)
{
    UINT16 portIdx = INVALID_PHY_PORT;
    UINT8 tpType = 0;
    CmsRet ret = CMSRET_INVALID_ARGUMENTS;

    ret = pm_getExtPmPhyPortInfo(control, &portIdx, &tpType);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("pm_getExtPmPhyPortInfo(%d, %d) failed, ret=%d",
          oid, meId, ret);
        /* Continue to update the EXT PM object. */
    }

    pmlock();

    switch (oid)
    {
        case MDMOID_ETHERNET_FRAME_EXTENDED_PM:
        case MDMOID_ETHERNET_FRAME_EXTENDED_PM64_BIT:
            (void)omci_extPm_set(oid, meId, control, portIdx, tpType);
            break;
        default:
            /* Log error. */
            omciLog_error("Unknown oid:%d", oid);
            break;
    }

    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_arc_poll
*  PURPOSE:   Traverse the ARC list.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_arc_poll(void)
{
    UINT32 num = 0;
    BCM_OMCIPM_OBJ *objArrayP = NULL;

    pmlock();
    pm_getArcDelPendingArray(&num, &objArrayP);
    pmunlock();

    if (objArrayP == NULL)
    {
        return;
    }

    pm_procArcDelPendingArray(num, objArrayP);

    pm_freeArcDelPendingArray(objArrayP);
}

/*****************************************************************************
*  FUNCTION:  pmapi_alarm_poll_enet
*  PURPOSE:   Poll ETH port status.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_alarm_poll_enet(void)
{
    UINT32 num = 0;
    BCM_OMCIPM_LINE_SENSE_REC *objArrayP = NULL;

    pmlock();
    pm_getMibUpdtEthUniPendingArray(&num, &objArrayP);
    pmunlock();

    if (objArrayP == NULL)
    {
        return;
    }

    /* Update the OMCI MIB. */
    pm_procMibUpdtEthUniPendingArray(num, objArrayP);

    pm_freeMibUpdtEthUniPendingArray(objArrayP);
}

/*****************************************************************************
*  FUNCTION:  pmapi_alarm_poll_gpon
*  PURPOSE:   Poll GPON events.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*****************************************************************************/
void pmapi_alarm_poll_gpon(void)
{
    UINT32 eventBitmap;

    pmlock();
    eventBitmap = omci_alarm_poll_gpon();
    pmunlock();

    if (eventBitmap & BCM_PLOAM_EVENT_ENCR_STATE_CHANGED)
    {
        /* Update the OMCI MIB. */
        pm_handleEncryptStateChange();
    }
    if (eventBitmap & BCM_PLOAM_EVENT_REBOOT)
    {
        omci_pm_sendIpcMsg(OMCI_IPC_REBOOT_PLOAM);
    }
}

/*****************************************************************************
*  FUNCTION:  pmapi_pm_proc15Min
*  PURPOSE:   15-min interval handler.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*****************************************************************************/
void pmapi_pm_proc15Min(void)
{
    pmlock();

    /* Signal currently processing the 15-minute interval boundary. */
    omci_pm_setIntervalFlag(TRUE);

    /*
     * Poll all hardware/driver counters and finalize end-of-interval stats
     * into the CURRENT interval buffer.
     */
    omci_pm_pollByObjectType(PM_OBJTYPE_ANY);

    /* Reset the interval end flag back to normal sampling mode. */
    omci_pm_setIntervalFlag(FALSE);

    /* Advance the interval counter to the next 15-min bucket. */
    omci_pm_increaseIntervalCounter();

    /* Initialize/reset the stat buffers for the NEW interval. */
    omci_pm_initStatBuffers(omci_pm_getIntervalCounter(), FALSE);

    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_pm_syncTime
*  PURPOSE:   Synchronize time command handling. All counters of all PM MEs
*             are cleared to 0 and restarted. The interval end time value
*             of the PM MEs is set to 0.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_pm_syncTime(void)
{
    pmlock();

    omci_pm_resetIntervalCounter();
    omci_pm_initStatBuffers(0, TRUE);
    omci_pm_initStatBuffers(1, TRUE);

    /* Poll immediately to establish the baseline counters. */
    omci_pm_pollByObjectType(PM_OBJTYPE_ANY);

    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_releaseAll
*  PURPOSE:   Release all pm entries.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_pm_releaseAll(void)
{
    pmlock();
    omci_pm_releaseAll();
    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_threshold_releaseAll
*  PURPOSE:   Release all threshold records.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_threshold_releaseAll(void)
{
    pmlock();
    omci_threshold_releaseAll();
    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_pm_admin_create
*  PURPOSE:   Create PM admin state entry.
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*      adminState - administrative state.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet pmapi_pm_admin_create(UINT16 oid, UINT16 meId,
  UINT8 adminState)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;

    pmlock();
    pmRet = omci_pm_admin_create(oid, meId, adminState);
    pmunlock();

    return pmapi_statusToCmsRet(pmRet);
}

/*****************************************************************************
*  FUNCTION:  pmapi_pm_admin_set
*  PURPOSE:   Set PM admin state.
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*      adminState - administrative state.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet pmapi_pm_admin_set(UINT16 oid, UINT16 meId, UINT8 adminState)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;

    pmlock();
    pmRet = omci_pm_admin_set(oid, meId, adminState);
    pmunlock();

    return pmapi_statusToCmsRet(pmRet);
}

/*****************************************************************************
*  FUNCTION:  pmapi_pm_admin_releaseall
*  PURPOSE:   Release all pm admin state entries.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_pm_admin_releaseall(void)
{
    pmlock();
    omci_pm_admin_releaseall();
    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_pm_pollByObjectType
*  PURPOSE:   Poll the counters.
*  PARAMETERS:
*      objType - object type.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_pm_pollByObjectType(UINT16 objType)
{
    pmlock();
    omci_pm_pollByObjectType(objType);
    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_pm_increaseIntervalCounter
*  PURPOSE:   Increase the interval counter.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_pm_increaseIntervalCounter(void)
{
    pmlock();
    omci_pm_increaseIntervalCounter();
    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_pm_resetIntervalCounter
*  PURPOSE:   Reset the interval counter.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_pm_resetIntervalCounter(void)
{
    pmlock();
    omci_pm_resetIntervalCounter();
    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_pm_getIntervalCounter
*  PURPOSE:   Get the interval counter.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Counter.
*  NOTES:
*      None.
*****************************************************************************/
UINT8 pmapi_pm_getIntervalCounter(void)
{
    UINT8 counter;

    pmlock();
    counter = omci_pm_getIntervalCounter();
    pmunlock();

    return counter;
}

/*****************************************************************************
*  FUNCTION:  pmapi_setIntervalFlag
*  PURPOSE:   Set interval end flag.
*  PARAMETERS:
*      intervalEndFlag - flag.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_pm_setIntervalFlag(UBOOL8 intervalEndFlag)
{
    pmlock();
    omci_pm_setIntervalFlag(intervalEndFlag);
    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_pm_getIntervalFlag
*  PURPOSE:   Get interval flag.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Interval flag.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 pmapi_pm_getIntervalFlag(void)
{
    UBOOL8 flag;

    pmlock();
    flag = omci_pm_getIntervalFlag();
    pmunlock();

    return flag;
}

/*****************************************************************************
*  FUNCTION:  pmapi_alarm_getFrozenAll
*  PURPOSE:   Get a snapshot of current alarms.
*  PARAMETERS:
*      arcFlag - 0: get all alarms regardless of ARC status; 1: get all
*        alarms not currently under ARC.
*  RETURNS:
*      Total number of alarms.
*  NOTES:
*      Freeze current alarms, count alarm entries (depending on ARC flag)
*      and lock alarm state.
*****************************************************************************/
UINT16 pmapi_alarm_getFrozenAll(UINT8 arcFlag)
{
    UINT16 alarmNum;

    pmlock();
    alarmNum = omci_alarm_getFrozenAll(arcFlag);
    pmunlock();

    return alarmNum;
}

/*****************************************************************************
*  FUNCTION:  pmapi_alarm_getFrozen
*  PURPOSE:   Get snapshot alarm entry based on sequence number.
*  PARAMETERS:
*      alarmIndex - alarm sequence number.
*  RETURNS:
*      Pointer to alarm entry.
*  NOTES:
*      User must free the returned entry.
*****************************************************************************/
BCM_OMCIPM_ALARM_ENTRY* pmapi_alarm_getFrozen(UINT16 alarmIndex)
{
    BCM_OMCIPM_ALARM_ENTRY *entryP = NULL;
    BCM_OMCIPM_ALARM_ENTRY *copyP = NULL;
    UINT32 entrySize = sizeof(BCM_OMCIPM_ALARM_ENTRY);

    pmlock();
    entryP = omci_alarm_getFrozen(alarmIndex);

    if (entryP != NULL)
    {
        copyP = omciMem_alloc(entrySize);
        if (copyP != NULL)
        {
            memcpy(copyP, entryP, entrySize);
        }
        else
        {
            omciLog_error("omciMem_alloc(%d) failed", entrySize);
        }
    }

    pmunlock();

    return copyP;
}

/*****************************************************************************
*  FUNCTION:  pmapi_alarm_releaseAll
*  PURPOSE:   Release all alarm records.
*  PARAMETERS:
*      mibReset - TRUE: MIB reset, FALSE: PM thread exit.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_alarm_releaseAll(UBOOL8 mibReset)
{
    pmlock();
    omci_alarm_releaseAll(mibReset);
    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_alarm_init
*  PURPOSE:   Initialize alarm module.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet pmapi_alarm_init(void)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_ERROR;

    pmlock();
    pmRet = omci_alarm_init();
    pmunlock();

    return pmapi_statusToCmsRet(pmRet);
}

/*****************************************************************************
*  FUNCTION:  pmapi_alarm_clear
*  PURPOSE:   Clear the given alarm id.
*  PARAMETERS:
*      alarmSoakId - alarm id.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_alarm_clear(UINT16 alarmSoakId)
{
    pmlock();
    omci_alarm_clear(alarmSoakId);
    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_alarm_poll_optical_signals
*  PURPOSE:   Poll optical transceiver parameters and soak the alarm.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_alarm_poll_optical_signals(void)
{
    AniGOpticalParms_t aniGParams = {0};

    pmlock();
    omci_alarm_poll_optical_signals(&aniGParams);
    pmunlock();

    /* Update ANI-G ME in the OMCI MIB. */
    if (aniGParams.updtPending == TRUE)
    {
        pm_procMibUpdtAniGParams(&aniGParams);
    }
}

/*****************************************************************************
*  FUNCTION:  pmapi_getEnetStatus
*  PURPOSE:   Get ETH UNI link status.
*  PARAMETERS:
*      portIndex - Ethernet port index.
*      omciSpeedP - pointer to speed in OMCI format.
*      omciDuplexP - pointer to duplex in OMCI format.
*  RETURNS:
*      Link state.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 pmapi_getEnetStatus(UINT32 portIndex, UINT8 *omciSpeedP,
  UINT8 *omciDuplexP)
{
    UINT32 linkState;

    pmlock();
    linkState = omci_alarm_getEnetStatus(portIndex, omciSpeedP, omciDuplexP);
    pmunlock();

    return linkState;
}

/*****************************************************************************
*  FUNCTION:  pmapi_test_iphost_ping
*  PURPOSE:   Start a test.
*  PARAMETERS:
*      tcId - OMCI message tcId.
*      meOid - ME oid.
*      meInst - ME instance.
*      reqDataP - pointer to test request data.
*  RETURNS:
*      omciMsgResult.
*  NOTES:
*      PM_TODO: support IPv6.
*****************************************************************************/
UINT8 pmapi_test_iphost_ping(UINT16 tcId, UINT16 meOid, UINT16 meInst,
  OmciIcmpTestReqData *reqDataP)
{
    UINT8 ret = OMCI_MSG_RESULT_SUCCESS;

    pmlock();
    ret = omci_test_iphost_ping(tcId, meOid, meInst, reqDataP);
    pmunlock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  pmapi_test_iphost_ping_result
*  PURPOSE:   Handler when receiving a test result.
*  PARAMETERS:
*      msgPtr - pointer to a result message.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_test_iphost_ping_result(OmciPingDataMsgBody *msgPtr)
{
    pmlock();
    omci_test_iphost_ping_result(msgPtr);
    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_test_iphost_trace_route
*  PURPOSE:   Start a test.
*  PARAMETERS:
*      tcId - OMCI message tcId.
*      meOid - ME oid.
*      meInst - ME instance.
*      testType - test type.
*      ipAddr - pointer to IP address.
*  RETURNS:
*      omciMsgResult.
*  NOTES:
*      None.
*****************************************************************************/
UINT8 pmapi_test_iphost_trace_route(UINT16 tcId, UINT16 meOid,
  UINT16 meInst, UINT8 testType, char *srcIPStrP, UINT8 *ipAddr)
{
    UINT8 ret = OMCI_MSG_RESULT_SUCCESS;

    pmlock();
    ret = omci_test_iphost_trace_route(tcId, meOid, meInst, testType,
      srcIPStrP, ipAddr);
    pmunlock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  pmapi_test_iphost_trace_route_result
*  PURPOSE:   Handler when receiving a test result.
*  PARAMETERS:
*      msgPtr - pointer to a result message.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_test_iphost_trace_route_result(OmciTracertDataMsgBody *msgPtr)
{
    pmlock();
    omci_test_iphost_trace_route_result(msgPtr);
    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_test_aniG
*  PURPOSE:   Start a test.
*  PARAMETERS:
*      tcId - OMCI message tcId.
*      meOid - ME oid.
*      meInst - ME instance.
*  RETURNS:
*      omciMsgResult.
*  NOTES:
*      None.
*****************************************************************************/
UINT8 pmapi_test_aniG(UINT16 tcId, UINT16 meOid, UINT16 meInst)
{
    UINT8 ret = OMCI_MSG_RESULT_SUCCESS;

    pmlock();
    ret = omci_test_aniG(tcId, meOid, meInst);
    pmunlock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  pmapi_poll_test
*  PURPOSE:   Scan the linked list for timed out entries.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_poll_test(void)
{
    pmlock();
    omci_poll_test();
    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_test_releaseAll
*  PURPOSE:   Release all test entries.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_test_releaseAll(void)
{
    pmlock();
    omci_test_releaseAll();
    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_pm_findEntryById
*  PURPOSE:   Find whether a given pm entry exists.
*  PARAMETERS:
*      oid - object oid.
*      meId - object ME id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet pmapi_pm_findEntryById(UINT16 oid, UINT16 meId)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_ERROR;

    pmlock();
    pmRet = omci_pm_findEntryById(oid, meId);
    pmunlock();

    return pmapi_statusToCmsRet(pmRet);
}

/*****************************************************************************
*  FUNCTION:  pmapi_arc_create
*  PURPOSE:   Create an ARC entry.
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet pmapi_arc_create(UINT16 oid, UINT16 meId)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_ERROR;

    pmlock();
    pmRet = omci_arc_create(oid, meId);
    pmunlock();

    return pmapi_statusToCmsRet(pmRet);
}

/*****************************************************************************
*  FUNCTION:  pmapi_arc_delete
*  PURPOSE:   Delete an ARC entry.
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet pmapi_arc_delete(UINT16 oid, UINT16 meId)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_ERROR;

    pmlock();
    pmRet = omci_arc_delete(oid, meId);
    pmunlock();

    return pmapi_statusToCmsRet(pmRet);
}

/*****************************************************************************
*  FUNCTION:  pmapi_arc_get
*  PURPOSE:   Get an ARC entry.
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*  RETURNS:
*      Return valid entry if ARC object found, NULL if not.
*  NOTES:
*      User must free the returned object.
*****************************************************************************/
BCM_OMCIPM_ARC_ENTRY* pmapi_arc_get(UINT16 oid, UINT16 meId)
{
    BCM_OMCIPM_ARC_ENTRY *entryP = NULL;
    BCM_OMCIPM_ARC_ENTRY *copyP = NULL;
    UINT32 entrySize = sizeof(BCM_OMCIPM_ARC_ENTRY);

    pmlock();
    entryP = omci_arc_get(oid, meId);
    if (entryP != NULL)
    {
        copyP = omciMem_alloc(entrySize);
        if (copyP != NULL)
        {
            memcpy(copyP, entryP, entrySize);
        }
        else
        {
            omciLog_error("omciMem_alloc(%d) failed", entrySize);
        }
    }

    pmunlock();

    return copyP;
}

/*****************************************************************************
*  FUNCTION:  pmapi_arc_set
*  PURPOSE:   Set ARC entry interval.
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*      arc_Interval - arc interval.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet pmapi_arc_set(UINT16 oid, UINT16 meId, UINT16 arc_Interval)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_ERROR;

    pmlock();
    pmRet = omci_arc_set(oid, meId, arc_Interval);
    pmunlock();

    return pmapi_statusToCmsRet(pmRet);
}

/*****************************************************************************
*  FUNCTION:  pmapi_arc_exist
*  PURPOSE:   Check whether an ARC entry exists.
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*  RETURNS:
*      Return TRUE if ARC entry exists and alarm suppressed, FALSE if not.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 pmapi_arc_exist(UINT16 oid, UINT16 meId)
{
    UBOOL8 result = FALSE;

    pmlock();
    result = omci_arc_exist(oid, meId);
    pmunlock();

    return result;
}

/*****************************************************************************
*  FUNCTION:  pmapi_arc_releaseAll
*  PURPOSE:   Release all ARC entries.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_arc_releaseAll(void)
{
    pmlock();
    omci_arc_releaseAll();
    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_mcast_poll
*  PURPOSE:   Poll multicast counter from driver.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void pmapi_mcast_poll(void)
{
    pmlock();
    omci_pm_mcast_poll();
    pmunlock();
}

/*****************************************************************************
*  FUNCTION:  pmapi_mcast_get
*  PURPOSE:   Get multicast counter.
*  PARAMETERS:
*      phyId - PPTP UNI type.
*      portId - UNI port OAM index.
*      pCounter - counter data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet pmapi_mcast_get(UINT16 phyId, UINT16 portId, UINT32 *pCounter)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;

    pmlock();
    pmRet = omci_pm_mcast_get(phyId, portId, pCounter);
    pmunlock();

    return pmapi_statusToCmsRet(pmRet);
}
