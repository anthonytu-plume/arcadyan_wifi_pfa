/***********************************************************************
 *
 *  Copyright (c) 2023 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:omcid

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
*      OMCI MiddleWare implementation related to init, exit, MIB reset, etc..
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omciutl_cmn.h"
#include "omcimwll_util.h"
#include "omcimib_wrap.h"


/* ---- Private Constants and Types --------------------------------------- */

#define OMCI_CONF_SCHEMA_FILE_PATH \
  OMCI_CONF_SCHEMA_FILE_DIR OMCI_CONF_SCHEMA_FILE_NAME

#define SCHEMA_PATTERN "Me:Attr:Val"


/* ---- Macro API definitions --------------------------------------------- */

/* Actions before getting the OMCI configuration data. */
#define omciInitPreCfgData() \
do { \
    CmsRet rc = CMSRET_SUCCESS; \
    _owpal_init(); \
 \
    omciUtl_initMeInfoArrays(); \
 \
    /* Initialize OMCI MIB schema (not the MIB data content). */ \
    if ((rc = mibWrapper_initMib()) != CMSRET_SUCCESS) \
    { \
        omciLog_error("mibWrapper_initMib() failed, ret=%d", rc); \
    } \
} while (0)

/* Update the PM module about the VEIP interface status. */
#define setPmVeipCreatedFlag() \
do { \
    UINT16 oid; \
    UINT16 meId; \
 \
    if (mibUtil_getVirtIntfMeId(&oid, &meId) == CMSRET_SUCCESS) \
    { \
        pmapi_intf_setVeipCreatedFlag(oid, meId, TRUE); \
    } \
} while (0)

/* Refer to comments in mibUtil_setOmciMibResetState() */
#define setOmciMibResetState(_v) \
do { \
    OwPalUpdateSysParams palParams = {0}; \
 \
    mibUtil_setOmciMibResetState((_v)); \
    palParams.mibResetState = (_v); \
    (void)_owpal_updateSys(OWPAL_UPDTSYS_MIBRESETSTATE, NULL, &palParams); \
} while (0)


/* ---- Private Function Prototypes --------------------------------------- */

static BcmRet omciInitCfgData(void);
static BcmRet omciInitPostCfgData(void);
static BcmRet omciInitPostMibCreate(void);
static BcmRet omciInitAdjustOmciSchema(void);
static void updateOmciSchemaParamDefaultValue(char *meNameP,
  char *attrNameP, char *attrValP);


/* ---- Private Variables ------------------------------------------------- */

/* Config data for OMCI PAL initialization. */
static OwPalSysInitCfg palSysInitCfg;
static OmicMwInitCfg mwInitCfg;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  omciInitPostCfgData
*  PURPOSE:   Initialization after OMCISDK gets the OMCI config setting.
*  PARAMETERS:
*      None.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet omciInitPostCfgData(void)
{
    OnuInvData onuInvData = {0};
    OmciMibUtilInitCfg mibUtilInitCfg =
      {.getVifNamesCb = (OMCI_GET_VIFNAMES_CALLBACK)mwLL_getAniUniVifNames};
    BcmRet ret = BCMRET_SUCCESS;

    /* Initialize OMCI resource data. */
    mibUtil_init(&mibUtilInitCfg);

    /* Initialize ONU inventory data. */
    omciInv_initOnuInvData();

    /*
     * Re-initialize PAL with the inventory data. Do it after
     * omciInv_initOnuInvData() and before mibInit_createDefaultMib().
     */
    omciInv_getOnuInvData(&onuInvData);
    palSysInitCfg.ethUniNumHw = onuInvData.ethUniNumHw;
    memcpy(&palSysInitCfg.ethPortInfo, &onuInvData.ethPortInfo,
      sizeof(onuInvData.ethPortInfo));
    _owpal_reinit(&palSysInitCfg);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciInitPostMibCreate
*  PURPOSE:   Initialization after the default OMCI MIB is created.
*  PARAMETERS:
*      None.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet omciInitPostMibCreate(void)
{
    omciDebug_t omciDebug = {0};
    BcmRet ret = BCMRET_SUCCESS;

    /* Create and start Remote Debug thread. */
    (void)mwLL_initRemoteDebugCb();

#if DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
    mwLL_initRg();
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

    omciDebug.flags.all = omciCfg_getOmciDebugInfo();

    if (omciDebug.flags.bits.file == OMCID_DEBUG_ON)
    {
        ret = (BcmRet)omciUtl_openDebugFile();
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciInitCfgData
*  PURPOSE:   Initialize omciSysConfP, which is used for OMCI
*             stack init setting and default MIB.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet omciInitCfgData(void)
{
    OmciObjKey objKey;
    OmciOnuInitSysCfgContext ctx = {.omciConfPP = &omciSysConfP};
    BcmRet ret = BCMRET_SUCCESS;

    /*
     * Retrieve the system config data (both omciSysConf and miscSysCfg),
     * then initialize the data for creating the default OMCI MIB.
     */

    setOidMeIdKey(objKey, MDMOID_ONU_G, 0);

    ret = mwLL_getOnuInitSysCfg(&objKey, &ctx);

    gotoOutOnCondLogErr((ret != BCMRET_SUCCESS), "init failed", out1);

    mibInit_initCfgData(&(ctx.miscSysCfg));

    /* Initialize palSysInitCfg. */
    memset(&palSysInitCfg, 0x0, sizeof(palSysInitCfg));

    palSysInitCfg.brgFwdMask = ctx.miscSysCfg.brgFwdMask;

    palSysInitCfg.qosTmOwner = ctx.miscSysCfg.qosTmOwner;
    palSysInitCfg.qosQueueMap = ctx.miscSysCfg.qidPrioMapScheme;
    omciPrintf("GetQueueScheme: tmOwner=%u, queueMap=%u\n",
      palSysInitCfg.qosTmOwner, palSysInitCfg.qosQueueMap);

    palSysInitCfg.numberOfDSQueuesPerUni = omciCfg_getOmciDsQueueNumPerUni();
    palSysInitCfg.mcastHostCtrlMode = omciCfg_getMcastHostCtrlMode();
    memcpy(&(palSysInitCfg.xponCfg), &(ctx.miscSysCfg.xponCfg),
      sizeof(ctx.miscSysCfg.xponCfg));
    snprintf(palSysInitCfg.lanBrgName, sizeof(palSysInitCfg.lanBrgName),
      "%s", omciCfg_getDefaultLanBrgName());
    palSysInitCfg.extractPathFlows = mwInitCfg.extractPathFlows;
    palSysInitCfg.systemActionCb = mwLL_doSystemAction;
    palSysInitCfg.traceCb = omciTrace;

out1:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_preinit
*  PURPOSE:   Initialize OMCI mwLL.
*  PARAMETERS:
*      initCfgP - pointer to init configuration.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_preinit(OmicMwInitCfg *initCfgP)
{
    memcpy(&mwInitCfg, initCfgP, sizeof(OmicMwInitCfg));
    omciInitPreCfgData();

    omciMwLLTrace("\n");

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mwLL_init
*  PURPOSE:   Initialize OMCI mwLL.
*  PARAMETERS:
*      initPhase - initialization phase.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_init(OmciMwInitPhase initPhase)
{
    BcmRet ret = BCMRET_SUCCESS;

    if (initPhase == MW_INIT_PHASE_1)
    {
        ret = omciInitCfgData();
        ret = (ret != BCMRET_SUCCESS) ? ret : omciInitPostCfgData();
        ret = (ret != BCMRET_SUCCESS) ? ret : omciInitAdjustOmciSchema();
    }
    else if (initPhase == MW_INIT_PHASE_2)
    {
        ret = omciInitPostMibCreate();
    }
    else
    {
        omciLog_error("Invalid phase %u", initPhase);
    }

    omciMwLLTrace("initPhase=%d\n", initPhase);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_start
*  PURPOSE:   Actions to start OMCISDK.
*  PARAMETERS:
*      None.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_start(void)
{
    omciMwLLTrace("\n");

    _owpal_start();

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mwLL_exit
*  PURPOSE:   Terminate OMCI SDK. Release allocated resources.
*  PARAMETERS:
*      None.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      TODO: clean up configurations by mwLL_initRg().
*****************************************************************************/
BcmRet mwLL_exit(void)
{
    omciMwLLTrace("\n");

    _owpal_exit();

    (void)_owsal_exit();

    omciUtl_closeDebugFile();

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mwLL_updateRunTimeCfgData
*  PURPOSE:   Some sysCfg parameters (such as software image info in OMCI SAL)
*             may get updated during runtime by OMCI SWDL without ONU reboot,
*             therefore need to re-fetch the information when creating the
*             default MIB.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mwLL_updateRunTimeCfgData(void)
{
    OmciInitSysCfg sysCfg = {0};

    mwLL_getOnuRunTimeSysCfg(&sysCfg);
    mibInit_updateRunTimeCfgData(&sysCfg);
}

/*****************************************************************************
*  FUNCTION:  udateOmciSchemaParamDefaultValue
*  PURPOSE:   Update default attribute value in the OMCI schema.
*  PARAMETERS:
*      meNameP - pointer to ME name.
*      attrNameP - attribute name.
*      attrValP - attribute value in string format.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateOmciSchemaParamDefaultValue(char *meNameP,
  char *attrNameP, char *attrValP)
{
    SINT32 meClass;
    omciMeInfo_t *meInfoP = NULL;

    if ((meClass = omciUtl_getOmciMeClassByName(meNameP)) < 0)
    {
        omciLog_error("Invalid OMCI ME class %s", meNameP);
        return;
    }

    meInfoP = omciUtl_getOmciMeInfo(meClass);
    if (meInfoP == NULL)
    {
        omciLog_error("getOmciMeInfo() failed, meClass=%d", meClass);
        return;
    }

    if (omciUtl_setOmciSchemaParamDefaultValue(meInfoP->mdmOid,
      attrNameP, attrValP) != BCMRET_SUCCESS)
    {
        omciLog_error("setOmciSchemaParamDefaultValue() failed, "
          "meNameP=%s, attrNameP=%s, attrValP=%s",
          meNameP, attrNameP, attrValP);
    }
}

/*****************************************************************************
*  FUNCTION:  omciInitAdjustOmciSchema
*  PURPOSE:   Read customizable attribute values from OMCI_CONF_SCHEMA_FILE_PATH
*             and update the OMCI schema. This can be useful in an OMCI IOP
*             when a certain OLT vendor implementation expects particular
*             attribute values of MEs reported in the default ONU OMCI MIB.
*             This function can be used to update the corresponding attribute
*             values at run-time, without rebuilding the ONU image.
*  PARAMETERS:
*      None.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      Format examples (hexBinary type attributes are defined in hexstring):
*        Me:Attr:Val=OnuG:VendorId:4252434D
*        Me:Attr:Val=SoftwareImage:Version:42434D53444B20362E312E31
*        Me:Attr:Val=PptpEthernetUni:MaxFrameSize:2000
*****************************************************************************/
static BcmRet omciInitAdjustOmciSchema(void)
{
    FILE *fileP = NULL;
    char line[BUFLEN_512] = {0};
    char *bufP = NULL;
    int paramNum = 0;
    char meName[BUFLEN_64] = {0};
    char attrName[BUFLEN_64] = {0};
    char attrVal[BUFLEN_128] = {0};
    BcmRet ret = BCMRET_SUCCESS;

    fileP = fopen(OMCI_CONF_SCHEMA_FILE_PATH, "r");
    if (fileP == NULL)
    {
        /* Not an error if OMCI_CONF_SCHEMA_FILE_PATH not exist. */
        omciLog_notice("Failed to open %s", OMCI_CONF_SCHEMA_FILE_PATH);
        return ret;
    }

    while (fgets(line, BUFLEN_512, fileP))
    {
        bufP = line;
        if (*bufP == '#')
        {
            /* The line is commented out, continue. */
            continue;
        }

        if (strstr(bufP, SCHEMA_PATTERN))
        {
            /* Read strings with ':' as delimiters. */
            paramNum = sscanf(bufP, SCHEMA_PATTERN "= %63[^:]:%63[^:]:%127s",
              meName, attrName, attrVal);
            /* Silently continue if bufP content is not expected. */
            if ((paramNum == 3) && (strlen(meName) != 0) &&
              (strlen(attrName) != 0) && (strlen(attrVal) != 0))
            {
                updateOmciSchemaParamDefaultValue(meName,
                  attrName, attrVal);
            }
        }
    }

    fclose(fileP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_mibreset
*  PURPOSE:   OMCI MIB reset actions.
*  PARAMETERS:
*      None.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      Most lower layer resources associated with the OMCI MIB are freed up
*      or re-initialized by the ME Delete callback handlers triggered by
*      deleteOmciMib() below. mwLL_mibreset() also performs operations that
*      are not covered by deleteOmciMib(), and operations that may require
*      particular orders.
*****************************************************************************/
BcmRet mwLL_mibreset(void)
{
    setOmciMibResetState(TRUE);

    /* Delete all created VLAN rules and interfaces. */
    mwLL_deleteAllRules();

    /* Delete the OMCI MIB. */
    if (mwInitCfg.deleteOmciMib != NULL)
    {
        mwInitCfg.deleteOmciMib();
    }

    /*
     * [MIB_RESET_PERF] Drain batched 'ip link del gpon0.X' commands
     * accumulated during deleteOmciMib() ANI teardowns.
     */
    mwLL_flushDeferredCmds();

    setOmciMibResetState(FALSE);

    mwLL_updateRunTimeCfgData();

    mwLL_reloadMcastCtrl();

    /*
     * In most cases, platform resources are removed/restored when the
     * OMCI MIB is deleted and re-created. Handle exceptions here.
     */
    _owpal_reset();

    omciMwLLTrace("\n");

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mwLL_populateDfltMibData
*  PURPOSE:   Populate default OMCI MIB data to OMCI SAL.
*  PARAMETERS:
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_populateDfltMibData(OmciDfltMibDataContext *ctxP)
{
    OwSalResourceId rcId = {0};
    OwSalUpdateParams salParams = {0};
    UINT32 idx;

    if ((ctxP == NULL) || (ctxP->aniGObjP == NULL) ||
      (ctxP->onuGObjP == NULL) || (ctxP->onu2GObjP == NULL))
    {
        omciLog_error("Invalid input");
        return BCMRET_INVALID_ARGUMENTS;
    }

    setOidMeIdKey(rcId.oidMeId, OID(ctxP->aniGObjP),
      MEID(ctxP->aniGObjP));
    salParams.aniCfg.sfThr = ctxP->aniGObjP->sfThr;
    salParams.aniCfg.sdThr = ctxP->aniGObjP->sdThr;
    (void)_owsal_updateGen(OWSAL_UPDT_OMCICFG, &rcId, &salParams);

    mwLL_salUpdateEthUni(ctxP->ethUniObjP);

    setOidMeIdKey(rcId.oidMeId, OID(ctxP->onuGObjP),
      MEID(ctxP->onuGObjP));
    salParams.dfltMib.onuVersion = ctxP->onuGObjP->version;
    salParams.dfltMib.onuVendorId = ctxP->onuGObjP->vendorId;
    salParams.dfltMib.onuSn = ctxP->onuGObjP->serialNumber;
    salParams.dfltMib.onuEquipmentId = ctxP->onu2GObjP->equipmentId;
    (void)_owsal_updateGen(OWSAL_UPDT_DFLTMIB, &rcId, &salParams);

    for (idx = 0; idx < OMCI_SW_IMAGE_NUM_MAX; idx++)
    {
        UINT8 *versionP = NULL;
        UINT32 size = 0;

        if (ctxP->swImgObjP[idx] == NULL)
        {
            continue;
        }

        memset(salParams.swImgInfo.imgVersion, 0x0,
          sizeof(salParams.swImgInfo.imgVersion));
        if ((omciUtl_hexStringToBinaryBuf(ctxP->swImgObjP[idx]->version,
          &versionP, &size) == CMSRET_SUCCESS) && (size != 0))
        {
            /*
             * versionP is a raw binary buffer of exactly "size" bytes with
             * no NUL terminator, so a plain "%s" can read past its end.
             * The "%.*s" precision bounds the source read to "size" bytes;
             * snprintf()'s own destination size still applies on top of
             * that.
             */
            snprintf(salParams.swImgInfo.imgVersion,
              sizeof(salParams.swImgInfo.imgVersion),
              "%.*s", (int)size, (char*)versionP);
        }

        omciMem_freeAndNullPtr(versionP);

        setOidMeIdKey(rcId.oidMeId, OID(ctxP->swImgObjP[idx]),
          MEID(ctxP->swImgObjP[idx]));
        salParams.swImgInfo.isCommitted = ctxP->swImgObjP[idx]->isCommitted;
        salParams.swImgInfo.isActive = ctxP->swImgObjP[idx]->isActive;
        salParams.swImgInfo.isValid = ctxP->swImgObjP[idx]->isValid;
        (void)_owsal_updateGen(OWSAL_UPDT_OMCICFG, &rcId, &salParams);
    }

    return BCMRET_SUCCESS;
}
