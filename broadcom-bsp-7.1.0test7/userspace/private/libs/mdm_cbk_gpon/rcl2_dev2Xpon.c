/***********************************************************************
 *
 *
<:copyright-BRCM:2023:proprietary:gpon

   Copyright (c) 2023 Broadcom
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

#ifdef DMP_DEVICE2_XPON_1

#include "mdm.h"
#include "cms_log.h"
#include "cms_msg.h"
#include "cms_mem.h"
#include "cms_mdm.h"
#include "cms_obj.h"
#include "cms_strconv.h"
#include "cms_hexbinary.h"
#include "rut_util.h"
#include "cms_psp.h"
#include "gponctl_api.h"
#include <wanconf_api.h>
#include "genutil_bcmstdlib_s.h"


typedef struct
{
    UINT8 ploamPwd[BCM_PLOAM_PASSWORD_SIZE_BYTES];
    UINT8 ploamPwdLen;
} XponTcAuthCfg;


static UBOOL8 isModuleLoaded(char *moduleNameP)
{
    FILE *fp;
    char moduleStatus[BUFLEN_256] = {0};
    char cmdLine[BUFLEN_128] = {0};
    UBOOL8 isLoaded = FALSE;

    snprintf(cmdLine, sizeof(cmdLine), "cat /proc/modules | grep \"^%s\"", moduleNameP);
    fp = popen(cmdLine, "r");
    if (!fp)
    {
        cmsLog_error("Failed to run: %s\n", cmdLine);
        return FALSE;
    }

    if (fgets(moduleStatus, sizeof(moduleStatus), fp))
    {
        isLoaded = (strlen(moduleStatus) > 0) ? TRUE : FALSE;
    }

    pclose(fp);

    return isLoaded;
}

#ifdef SUPPORT_SET_ONU_ENABLE

static UBOOL8 isScratchPadWanTypeXpon(void)
{
    if (wanconf_is_gpon_variant())
        return TRUE;

    return FALSE;
}

#endif /* SUPPORT_SET_ONU_ENABLE */

static UINT32 getPonMacInitState(void)
{
    char buf[SP_LINK_STATE_BUFFER_SIZE + 1] = {0};
    UINT32 initMacState;
    SINT32 rv = 0;

    /* Read initial state from Scratch-Pad. */
    rv = cmsPsp_get("linkState", buf, SP_LINK_STATE_BUFFER_SIZE);
    if (rv < 0)
    {
        cmsLog_error("Load initial state from SP failed."
          "Provided buffer was not big enough, number of bytes needed: %d).",
          rv);
    }
    else
    {
        cmsLog_debug("Load initial state from SP succeed, number of bytes "
          "read: %d).", rv);
    }

    /* In case this is the first board initialization - previous link state
     * is empty.
     */
    if (buf[0] == '\0')
    {
        (void)memcpy_s(&buf, sizeof(buf), "standby", strlen("standby"));
        (void)cmsPsp_set("linkState", &buf, SP_LINK_STATE_BUFFER_SIZE);
    }

    initMacState = memcmp(&buf, "stop   ", SP_LINK_STATE_BUFFER_SIZE) == 0 ?
      BCM_PLOAM_OSTATE_EMERGENCY_STOP_O7 : BCM_PLOAM_OSTATE_INITIAL_O1;

    return initMacState;
}

#ifdef SUPPORT_SET_ONU_ENABLE

/*
 * ONU.{i}.Enable = TRUE  -> start the entire PON component (including OMCI
 *   application, PON MAC driver, etc.).
 * ONU.{i}.Enable = FALSE -> stop the entire PON component.
 */
static void setOnuEnable(UBOOL8 enable)
{
    cmsLog_debug("enable=%d", enable);

    /*
     * The wanconf process execution may take several seconds or more.
     * Run it in background to avoid possible lock timeout.
     */
    if (enable == TRUE)
    {
        if ((isScratchPadWanTypeXpon() == TRUE) && (!isModuleLoaded("bcm_pondrv")))
        {
            rut_doSystemAction("setOnuEnable", "wanconf &");
        }
    }
    else
    {
        if (isModuleLoaded("bcm_pondrv"))
        {
            rut_doSystemAction("setOnuEnable", "wanconf -d &");
        }
    }
}

#endif /* SUPPORT_SET_ONU_ENABLE */

/*
 * ANI.{i}.Enable = TRUE  -> start GPON driver.
 * ANI.{i}.Enable = FALSE -> stop GPON driver.
 */
static void setAniEnable(UBOOL8 enable, XponTcAuthCfg *authCfgP)
{
    SINT32 rv = 0;

    cmsLog_debug("enable=%d", enable);

    if (!isModuleLoaded("bcm_pondrv"))
    {
        cmsLog_debug("No action if GPON driver is not installed.");
        return;
    }

    if (enable == TRUE)
    {
        BCM_Ploam_StartInfo info;

        /* Get configured init state, and start xPON driver. */
        info.initOperState = getPonMacInitState();
        rv = gponCtl_startAdminState(&info);
        if (rv != 0)
        {
            cmsLog_error("Start GPON driver failed (%d)", rv);
        }
    }
    else
    {
        BCM_Ploam_StopInfo stopInfo;
        BCM_Ploam_SerialPasswdInfo passwordInfo;

        /* Stop xPON driver. */
        stopInfo.sendDyingGasp = 0;
        rv = gponCtl_stopAdminState(&stopInfo);
        if (rv != 0)
        {
            cmsLog_error("Stop GPON driver failed (%d)", rv);
        }

        if (authCfgP->ploamPwdLen != 0)
        {
            memset(&passwordInfo, 0, sizeof(passwordInfo));

            /* Read and keep the serial number. */
            rv = gponCtl_getSerialPasswd(&passwordInfo);
            if (rv == 0)
            {
                /* Clear the password field before memcpy. */
                memset(&(passwordInfo.password), 0, sizeof(passwordInfo.password));
                (void)memcpy_s(&(passwordInfo.password), sizeof(passwordInfo.password),
                  authCfgP->ploamPwd, authCfgP->ploamPwdLen);
            }

            rv = (rv != 0) ? rv : gponCtl_setSerialPasswd(&passwordInfo);
            if (rv != 0)
            {
                cmsLog_error("gponCtl_setSerialPasswd failed, rv=%d", rv);
            }
        }
    }
}

static CmsRet getOnuIidByAniIid(const InstanceIdStack *iidAniP, InstanceIdStack *iidOnuP)
{
    Dev2XponOnuObject *objP = NULL;
    InstanceIdStack iidOnu = *iidAniP;
    CmsRet ret = CMSRET_SUCCESS;

    ret = cmsObj_getAncestorFlags(MDMOID_DEV2_XPON_ONU, MDMOID_DEV2_XPON_ONU_ANI,
      &iidOnu, OGF_NO_VALUE_UPDATE, (void**)&objP);
    if (ret == CMSRET_SUCCESS)
    {
        (void)memcpy_s(iidOnuP, sizeof(InstanceIdStack),
          &iidOnu, sizeof(InstanceIdStack));
        cmsObj_free((void**)&objP);
    }
    else
    {
        cmsLog_error("cmsObj_getAncestorFlags(MDMOID_DEV2_XPON_ONU) failed, ret=%d", ret);
    }

    return ret;
}

static void updateXponEthUniStatus(const InstanceIdStack *iidOnuP)
{
    Dev2XponOnuEthUniObject *ethUniObjP = NULL;
    InstanceIdStack iidOnu = *iidOnuP;
    InstanceIdStack iidEthUni = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    /* Update Device.XPON.ONU.{i}.EthernetUNI.{i}.Status if EthernetUNI.{i} exists. */
    while (cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_XPON_ONU_ETH_UNI,
      &iidOnu, &iidEthUni, OGF_NO_VALUE_UPDATE, (void**)&ethUniObjP)
      == CMSRET_SUCCESS)
    {
        CMSMEM_REPLACE_STRING_FLAGS(ethUniObjP->status, MDMVS_DOWN, mdmLibCtx.allocFlags);
        if ((ret = cmsObj_setFlags(ethUniObjP, &iidEthUni, OSF_NO_RCL_CALLBACK))
          != CMSRET_SUCCESS)
        {
            cmsLog_error("cmsObj_setFlags(XPON_ONU_ETH_UNI) failed, ret=%d", ret);
        }

        cmsObj_free((void**)&ethUniObjP);
    }
}

static void updateXponAniTcActStatus(const InstanceIdStack *iidAniP)
{
    Dev2XponOnuAniTcActivationObject *tcActObjP = NULL;
    InstanceIdStack iidTcAct = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    /* Update Device.XPON.ONU.{i}.ANI.{i}.TC.ONUActivation.ONUState. */
    if (cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_XPON_ONU_ANI_TC_ACTIVATION,
      iidAniP, &iidTcAct, OGF_NO_VALUE_UPDATE, (void**)&tcActObjP)
      == CMSRET_SUCCESS)
    {
        CMSMEM_REPLACE_STRING_FLAGS(tcActObjP->ONUState, "O1", mdmLibCtx.allocFlags);

        if ((ret = cmsObj_setFlags(tcActObjP, &iidTcAct, OSF_NO_RCL_CALLBACK))
          != CMSRET_SUCCESS)
        {
            cmsLog_error("cmsObj_setFlags(XPON_ONU_ANI_TC_ACTIVATION) failed, "
              "ret=%d", ret);
        }

        cmsObj_free((void**)&tcActObjP);
    }
    else
    {
        cmsLog_error("cmsObj_getNextInSubTreeFlags(XPON_ONU_ANI_TC_ACTIVATION) "
          "failed, ret=%d", ret);
    }
}

/* Update XPON ANI object status when ONU is disabled. */
static void updateXponAniStatusOnOnuDisable(const InstanceIdStack *iidOnuP)
{
    Dev2XponOnuAniObject *aniObjP = NULL;
    InstanceIdStack iidAni = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    while ((ret = cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_XPON_ONU_ANI, iidOnuP,
      &iidAni, OGF_NO_VALUE_UPDATE, (void**)&aniObjP)) == CMSRET_SUCCESS)
    {
        /* Update X_BROADCOM_COM_LastChange only if the status is changed. */
        if (cmsUtl_strcmp(aniObjP->status, MDMVS_DOWN))
        {
            aniObjP->X_BROADCOM_COM_LastChange = cmsTms_getSeconds();
            CMSMEM_REPLACE_STRING_FLAGS(aniObjP->status, MDMVS_DOWN,
              mdmLibCtx.allocFlags);

            if ((ret = cmsObj_setFlags(aniObjP, &iidAni, OSF_NO_RCL_CALLBACK))
              != CMSRET_SUCCESS)
            {
                cmsLog_error("cmsObj_setFlags(MDMOID_DEV2_XPON_ONU_ANI) failed, "
                  "ret=%d", ret);
            }
        }

        cmsObj_free((void**)&aniObjP);

        updateXponAniTcActStatus(&iidAni);
    }
}

/*
 * Get TC layer authentication configuration. For simplification,
 * assume there is only one Device.XPON.ONU.{i}.ANI.{i}.TC.Authentication
 * instance.
 */
static CmsRet getAniTcAuthCfg(XponTcAuthCfg *authCfgP)
{
    InstanceIdStack iidTcAuth = EMPTY_INSTANCE_ID_STACK;
    Dev2XponOnuAniTcAuthenticationObject *tcAuthObjP = NULL;
    CmsRet ret = CMSRET_SUCCESS;
    UINT8 *pwdP = NULL;
    UINT32 size;

    memset(authCfgP, 0x0, sizeof(XponTcAuthCfg));

    if ((ret = cmsObj_getNextFlags(MDMOID_DEV2_XPON_ONU_ANI_TC_AUTHENTICATION,
      &iidTcAuth, OGF_NO_VALUE_UPDATE, (void**)&tcAuthObjP))
      == CMSRET_SUCCESS)
    {
        if ((tcAuthObjP->password != NULL) &&
          (strlen(tcAuthObjP->password) != 0))
        {
            if (tcAuthObjP->hexadecimalPassword == TRUE)
            {
                if ((cmsUtl_hexStringToBinaryBuf(tcAuthObjP->password,
                  &pwdP, &size) == CMSRET_SUCCESS))
                {
                    if (size <= BCM_PLOAM_PASSWORD_SIZE_BYTES)
                    {
                        authCfgP->ploamPwdLen = (UINT8)size;
                        (void)memcpy_s(authCfgP->ploamPwd,
                          sizeof(authCfgP->ploamPwd),
                          pwdP, size);
                    }
                    else
                    {
                        cmsLog_error("Invalid password length, password=%s, "
                          "len=%u, max=%u when hexadecimalPassword is TRUE",
                          tcAuthObjP->password, size,
                          BCM_PLOAM_PASSWORD_SIZE_BYTES);
                        ret = CMSRET_INVALID_PARAM_VALUE;
                    }
                }
                else
                {
                    cmsLog_error("cmsUtl_hexStringToBinaryBuf() failed, "
                      "password=%s", tcAuthObjP->password);
                }
                CMSMEM_FREE_BUF_AND_NULL_PTR(pwdP);
            }
            else
            {
                if (strlen(tcAuthObjP->password) <= BCM_PLOAM_PASSWORD_SIZE_BYTES)
                {
                    authCfgP->ploamPwdLen = strlen(tcAuthObjP->password);
                    (void)memcpy_s(&(authCfgP->ploamPwd),
                      sizeof(authCfgP->ploamPwd),
                      tcAuthObjP->password, authCfgP->ploamPwdLen);
                }
                else
                {
                    cmsLog_error("Invalid password length, password=%s, len=%u, "
                      "max=%u when hexadecimalPassword is FALSE",
                      tcAuthObjP->password, (UINT32)strlen(tcAuthObjP->password),
                      BCM_PLOAM_PASSWORD_SIZE_BYTES);
                    ret = CMSRET_INVALID_PARAM_VALUE;
                }
            }
        }
        cmsObj_free((void**)&tcAuthObjP);
    }
    else
    {
        cmsLog_error("cmsObj_getNextFlags("
          "MDMOID_DEV2_XPON_ONU_ANI_TC_AUTHENTICATION) "
          "failed, ret=%d", ret);
    }

    return ret;
}

CmsRet rcl_dev2XponObject( _Dev2XponObject *newObj __attribute__((unused)),
                const _Dev2XponObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2XponOnuObject( _Dev2XponOnuObject *newObj __attribute__((unused)),
                const _Dev2XponOnuObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    /*
     * Support enabling or disabling the ONU. It may be useful for a multi-WAN
     * type CPE (such as PON + 5G, PON + DSL). One possible use case is a
     * WAN Manager service managing multiple WAN links may set ONU.{i}.Enable.
     *
     * Due to some integration issue with prpl (will be addressed), currently
     * SUPPORT_SET_ONU_ENABLE is not defined, setting ONU.{i}.Enable and
     * setting ANI.{i}.Enable have the same outcome.
     */

#ifdef SUPPORT_SET_ONU_ENABLE
    if (ENABLE_EXISTING(newObj, currObj))
    {
        setOnuEnable(TRUE);
    }
    else if (DISABLE_EXISTING(newObj, currObj))
    {
        setOnuEnable(FALSE);
    }
#else /* SUPPORT_SET_ONU_ENABLE */
    if (ENABLE_EXISTING(newObj, currObj))
    {
        setAniEnable(TRUE, NULL);
    }
    else if (DISABLE_EXISTING(newObj, currObj))
    {
        InstanceIdStack iidOnu = *iidStack;
        XponTcAuthCfg authCfg;

        if (getAniTcAuthCfg(&authCfg) == CMSRET_SUCCESS)
        {
            setAniEnable(FALSE, &authCfg);
        }

        updateXponAniStatusOnOnuDisable(&iidOnu);
        updateXponEthUniStatus(&iidOnu);
    }
#endif /* SUPPORT_SET_ONU_ENABLE */

    return CMSRET_SUCCESS;
}

CmsRet rcl_dev2XponOnuSoftwareObject( _Dev2XponOnuSoftwareObject *newObj __attribute__((unused)),
                const _Dev2XponOnuSoftwareObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2XponOnuEthUniObject( _Dev2XponOnuEthUniObject *newObj __attribute__((unused)),
                const _Dev2XponOnuEthUniObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2XponOnuEthUniStatsObject( _Dev2XponOnuEthUniStatsObject *newObj __attribute__((unused)),
                const _Dev2XponOnuEthUniStatsObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2XponOnuAniObject( _Dev2XponOnuAniObject *newObj,
                const _Dev2XponOnuAniObject *currObj,
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
    /*
     * Support enabling or disabling the PON interface. It may be useful for
     * a multi-WAN type CPE, or an ONU with two or more PON MACs. One possible
     * use case is a WAN Manager service managing multiple WAN links may set
     * ANI.{i}.Enable.
     */

    if (ENABLE_EXISTING(newObj, currObj))
    {
        setAniEnable(TRUE, NULL);
    }
    else if (DISABLE_EXISTING(newObj, currObj))
    {
        InstanceIdStack iidOnu = EMPTY_INSTANCE_ID_STACK;
        InstanceIdStack iidAni = *iidStack;
        XponTcAuthCfg authCfg;

        if (getAniTcAuthCfg(&authCfg) == CMSRET_SUCCESS)
        {
            setAniEnable(FALSE, &authCfg);
        }

        /* Update X_BROADCOM_COM_LastChange only if the status is changed. */
        if (cmsUtl_strcmp(newObj->status, MDMVS_DOWN))
        {
            newObj->X_BROADCOM_COM_LastChange = cmsTms_getSeconds();
            CMSMEM_REPLACE_STRING_FLAGS(newObj->status, MDMVS_DOWN, mdmLibCtx.allocFlags);
        }

        /*
         * Update XPON ANI ONUState. Note omcid/omcisdk also updates ONUState
         * when the PON MAC driver reports link status change. Updating ONUState
         * here is for certain scenarios where the PON MAC driver does not report
         * link status change when disabling the ANI.
         */
        updateXponAniTcActStatus(&iidAni);

        if (getOnuIidByAniIid(&iidAni, &iidOnu) == CMSRET_SUCCESS)
        {
	    updateXponEthUniStatus(&iidOnu);
        }
    }

    return CMSRET_SUCCESS;
}

CmsRet rcl_dev2XponOnuAniStatsObject( _Dev2XponOnuAniStatsObject *newObj __attribute__((unused)),
                const _Dev2XponOnuAniStatsObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2XponOnuAniTcObject( _Dev2XponOnuAniTcObject *newObj __attribute__((unused)),
                const _Dev2XponOnuAniTcObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2XponOnuAniTcActivationObject( _Dev2XponOnuAniTcActivationObject *newObj __attribute__((unused)),
                const _Dev2XponOnuAniTcActivationObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2XponOnuAniTcAuthenticationObject( _Dev2XponOnuAniTcAuthenticationObject *newObj __attribute__((unused)),
                const _Dev2XponOnuAniTcAuthenticationObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2XponOnuAniTcPmObject( _Dev2XponOnuAniTcPmObject *newObj __attribute__((unused)),
                const _Dev2XponOnuAniTcPmObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2XponOnuAniTcPmPhyObject( _Dev2XponOnuAniTcPmPhyObject *newObj __attribute__((unused)),
                const _Dev2XponOnuAniTcPmPhyObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2XponOnuAniTcPmGemObject( _Dev2XponOnuAniTcPmGemObject *newObj __attribute__((unused)),
                const _Dev2XponOnuAniTcPmGemObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2XponOnuAniTcPmPloamObject( _Dev2XponOnuAniTcPmPloamObject *newObj __attribute__((unused)),
                const _Dev2XponOnuAniTcPmPloamObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2XponOnuAniTcPmOmciObject( _Dev2XponOnuAniTcPmOmciObject *newObj __attribute__((unused)),
                const _Dev2XponOnuAniTcPmOmciObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2XponOnuAniTcGemObject( _Dev2XponOnuAniTcGemObject *newObj __attribute__((unused)),
                const _Dev2XponOnuAniTcGemObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2XponOnuAniTcGemPortObject( _Dev2XponOnuAniTcGemPortObject *newObj __attribute__((unused)),
                const _Dev2XponOnuAniTcGemPortObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2XponOnuAniTcGemPortPmObject( _Dev2XponOnuAniTcGemPortPmObject *newObj __attribute__((unused)),
                const _Dev2XponOnuAniTcGemPortPmObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2XponOnuAniTcPerfThreshObject( _Dev2XponOnuAniTcPerfThreshObject *newObj __attribute__((unused)),
                const _Dev2XponOnuAniTcPerfThreshObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2XponOnuAniTcAlarmsObject( _Dev2XponOnuAniTcAlarmsObject *newObj __attribute__((unused)),
                const _Dev2XponOnuAniTcAlarmsObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}

CmsRet rcl_dev2XponOnuAniTransceiverObject( _Dev2XponOnuAniTransceiverObject *newObj __attribute__((unused)),
                const _Dev2XponOnuAniTransceiverObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}


#endif  /* DMP_DEVICE2_XPON_1 */
