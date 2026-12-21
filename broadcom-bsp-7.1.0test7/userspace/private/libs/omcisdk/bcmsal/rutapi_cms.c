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
*      OMCI Wrapper (OW) System Configuration/Adaptation Layer (SAL)
*      implementation - CMS-specific functions.
*
*****************************************************************************/

#if defined(BRCM_CMS_BUILD)

/* ---- Include Files ----------------------------------------------------- */

#include <pthread.h>
#include <fcntl.h>

#include "owsvc_api.h"
#include "owrut_proc.h"
#include "owrut_cmsdefs.h"
#include "owrut_bcmapi.h"
#include "owrut_cmsapi.h"
#include "owrut_l3.h"
#include "omcicfg_defs.h"
#include "bcm_fsutils.h"

/* CMS-specific header files. */
#include "cms_core.h"
#include "rut_tmctl_wrap.h"
#include "rut_util.h"
#include "rut_omci.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  cms_getQueueScheme
*  PURPOSE:   Get both TM queue owner and mapping scheme.
*  PARAMETERS:
*      owner - pointer to queue owner.
*      scheme - pointer to queue mapping scheme.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet cms_getQueueScheme(UINT32 *owner, UINT32 *scheme)
{
    return rut_tmctl_getQueueScheme(owner, scheme);
}

/*****************************************************************************
*  FUNCTION:  cms_sendOmciServiceInfoMsg
*  PURPOSE:   Notify external Gateway module about the GPON WAN service update.
*  PARAMETERS:
*      pService - pointer to OmciServiceMsgBody.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void cms_sendOmciServiceInfoMsg(const OmciServiceMsgBody *pService)
{
    UINT32 msgDataLen = sizeof(OmciServiceMsgBody);
    char buf[sizeof(CmsMsgHeader) + sizeof(OmciServiceMsgBody)] = {0};
    CmsMsgHeader *msg = (CmsMsgHeader*)buf;
    OmciServiceMsgBody *info =
      (OmciServiceMsgBody*)&(buf[sizeof(CmsMsgHeader)]);
    CmsRet ret = CMSRET_SUCCESS;

    msg->type = CMS_MSG_OMCI_GPON_WAN_SERVICE_STATUS_CHANGE;
    msg->src = getCmsEid();
    msg->dst = EID_SSK;
    msg->flags_response = 0;
    msg->dataLength = msgDataLen;

    /* Copy service info to message body. */
    memcpy(info, pService, msgDataLen);

    omciLog_debug("===> sendServiceInfoMsg, gemPortIndex=%d, "
      "pbits=%d, vlanId=%d, ifName=%s, serviceType=%d, serviceStatus=%d\n",
      info->linkParams.gemPortIndex, info->serviceParams.pbits,
      info->serviceParams.vlanId, info->l2Ifname,
      info->linkParams.serviceType, info->serviceParams.serviceStatus);

#ifdef GPONRG_OMCI_STATICIF_ENABLED
    /*
     * When STATICIF is enabled, CMS_MSG_OMCI_GPON_WAN_SERVICE_STATUS_CHANGE
     * is an event. OMCI does not need to wait for a reply.
     */
    msg->flags_event = 1;
    msg->flags_request = 0;
    if ((ret = cmsMsg_send(getCmsMsgHandle(), msg))
      != CMSRET_SUCCESS)
#else
    msg->flags_event = 0;
    msg->flags_request = 1;
    if ((ret = cmsMsg_sendAndGetReply(getCmsMsgHandle(), msg))
      != CMSRET_SUCCESS)
#endif
    {
        if (bcmUtl_isShutdownInProgress())
        {
            /* The system is shutting down, quietly exit. */
            omciLog_notice("shutdown_in_progress, exit");
        }
        else
        {
            omciLog_error("Send CMS_MSG_OMCI_GPON_WAN_SERVICE_STATUS_CHANGE "
              "failed, ret=%d", ret);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  cms_sendMibResetToVoip
*  PURPOSE:   Send OMCI MIB reset command to Voice process.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet cms_sendMibResetToVoip(void)
{
#if defined(BRCM_VOICE_SUPPORT)
    _VoiceMsgReqObject *pObj = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    /* Reset IIDstack */
    INIT_INSTANCE_ID_STACK(&iidStack);

    omciCmsAcquireLockRetOnErr();

    cmsObj_getNextFlags(MDMOID_VOICE_MSG_REQ, &iidStack, OGF_NO_VALUE_UPDATE,
      (void**)&pObj);

    if (pObj)
    {
        pObj->X_BROADCOM_COM_OmciMibReset = TRUE;
        if ((ret = cmsObj_set(pObj, &iidStack)) != CMSRET_SUCCESS)
        {
            omciLog_error("Can't set voice object, ret = %d\n", ret);
        }

        /* Free object */
        cmsObj_free((void**)&pObj);
    }

    omciCmsReleaseLock();

    return ret;

#else /* BRCM_VOICE_SUPPORT */

    omciLog_notice("Got OMCI MIB reset while Voice support is disabled");

    return CMSRET_SUCCESS;

#endif /* BRCM_VOICE_SUPPORT */
}

/*****************************************************************************
*  FUNCTION:  cms_configDnsServers
*  PURPOSE:   Configure DNS servers.
*  PARAMETERS:
*      dns1 - address of the primary DNS server.
*      dns1 - address of the secondary DNS server.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void cms_configDnsServers(UINT32 dns1, UINT32 dns2)
{
    char dns1Addr[SYSUTL_IPV4_ADDR_LEN] = {0};
    char dns2Addr[SYSUTL_IPV4_ADDR_LEN] = {0};

    if (dns1 != 0)
    {
        ipv4NtoA(dns1, dns1Addr, sizeof(dns1Addr));
    }

    if (dns2 != 0)
    {
        ipv4NtoA(dns2, dns2Addr, sizeof(dns2Addr));
    }

    cms_configDnsServerObj(dns1Addr, dns2Addr);
    l3_refreshDnsServers(dns1Addr, dns2Addr, NULL);
}

/*****************************************************************************
*  FUNCTION:  cms_configDnsServerObj
*  PURPOSE:   Configure DNS servers in the data model.
*  PARAMETERS:
*      dns1 - address of the primary DNS server.
*      dns1 - address of the secondary DNS server.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet cms_configDnsServerObj(const char *dns1, const char *dns2)
{
    char dnsServers[BUFLEN_1024] = {0};
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    NetworkConfigObject *networkCfg = NULL;
    CmsRet ret = CMSRET_INVALID_ARGUMENTS;

    if ((dns1 == NULL) || (dns2 == NULL))
    {
        omciLog_error("NULL pointer");
        return ret;
    }

    if ((*dns1 == '\0') && (*dns2 == '\0'))
    {
        omciLog_error("Both params strings are empty");
        return ret;
    }

    omciCmsAcquireLockRetOnErr();

    snprintf(dnsServers, sizeof(dnsServers), "%s,%s", dns1, dns2);

    if ((ret = cmsObj_get(MDMOID_NETWORK_CONFIG, &iidStack, 0,
      (void**)&networkCfg)) == CMSRET_SUCCESS)
    {
        CMSMEM_FREE_BUF_AND_NULL_PTR(networkCfg->DNSIfName);
        CMSMEM_REPLACE_STRING_FLAGS(networkCfg->DNSServers, dnsServers, 0);

        if ((ret = cmsObj_set(networkCfg, &iidStack)) != CMSRET_SUCCESS)
        {
            omciLog_error("Could not set NETWORK_CONFIG, ret=%d", ret);
        }
        else
        {
            omciLog_debug("Dns set OK: dnsServers=%s", dnsServers);
        }

        cmsObj_free((void**)&networkCfg);
    }
    else
    {
        omciLog_error("Could not get NETWORK_CONFIG, ret=%d", ret);
    }

    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  cms_updateAcsCfg
*  PURPOSE:   Update ACS configuration.
*  PARAMETERS:
*      omciOid - IP_HOST_CONFIG_DATA or IPV6_HOST_CONFIG_DATA.
*      ipHostMeId - related ME id.
*      acs - ACS network address defined in TR-69 management server ME.
*      username - username defined in an Authentication Security Method ME.
*      password - password defined in an Authentication Security Method ME.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet cms_updateAcsCfg(UINT32 omciOid __attribute__((unused)),
  UINT32 ipHostMeId, char *acs, UINT8 *username, UINT8 *password)
{
    UBOOL8 foundBcmIpHost = FALSE;
#ifdef DMP_X_BROADCOM_COM_IPV6_1
    BcmOmciRtdIpv6HostConfigDataExtObject *bcmIpv6Host = NULL;
#endif
    BcmOmciRtdIpHostConfigDataExtObject *bcmIpHost = NULL;
    InstanceIdStack iidBcmIpHost = EMPTY_INSTANCE_ID_STACK;
    InstanceIdStack iidManServer = EMPTY_INSTANCE_ID_STACK;
    ManagementServerObject *acsCfg = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    omciCmsAcquireLockRetOnErr();

#ifdef DMP_X_BROADCOM_COM_IPV6_1
    /* Get bound interface name. */
    while (!foundBcmIpHost &&
      cmsObj_getNextFlags(MDMOID_BCM_OMCI_RTD_IPV6_HOST_CONFIG_DATA_EXT,
      &iidBcmIpHost, OGF_NO_VALUE_UPDATE, (void**)&bcmIpv6Host)
      == CMSRET_SUCCESS)
    {
        foundBcmIpHost = (bcmIpv6Host->managedEntityId == ipHostMeId);
        /* Update tr069 settings. */
        if (foundBcmIpHost)
        {
            if (cmsObj_get(MDMOID_MANAGEMENT_SERVER,
              &iidManServer, 0, (void*)&acsCfg) == CMSRET_SUCCESS)
            {
                CMSMEM_REPLACE_STRING_FLAGS(acsCfg->X_BROADCOM_COM_BoundIfName,
                  bcmIpv6Host->interfaceName, 0);
                CMSMEM_REPLACE_STRING_FLAGS(acsCfg->URL, acs, 0);
                CMSMEM_REPLACE_STRING_FLAGS(acsCfg->username,
                  (const char*)username, 0);
                CMSMEM_REPLACE_STRING_FLAGS(acsCfg->password,
                  (const char*)password, 0);
                ret = cmsObj_set(acsCfg, &iidManServer);
                if (ret != CMSRET_SUCCESS)
                {
                    omciLog_error("Could not set MANAGEMENT_SERVER, ret=%d", ret);
                }
                cmsObj_free((void**)&acsCfg);
            }
        }
        cmsObj_free((void**)&bcmIpv6Host);
    }
    INIT_INSTANCE_ID_STACK(&iidBcmIpHost);
#endif /* DMP_X_BROADCOM_COM_IPV6_1 */

    /* Get bound interface name. */
    while (!foundBcmIpHost &&
      cmsObj_getNextFlags(MDMOID_BCM_OMCI_RTD_IP_HOST_CONFIG_DATA_EXT,
      &iidBcmIpHost, OGF_NO_VALUE_UPDATE, (void**)&bcmIpHost) == CMSRET_SUCCESS)
    {
        foundBcmIpHost = (bcmIpHost->managedEntityId == ipHostMeId);
        /* Update tr069 settings. */
        if (foundBcmIpHost)
        {
             if (cmsObj_get(MDMOID_MANAGEMENT_SERVER,
               &iidManServer, 0, (void*)&acsCfg) == CMSRET_SUCCESS)
             {
                CMSMEM_REPLACE_STRING_FLAGS(acsCfg->X_BROADCOM_COM_BoundIfName,
                  bcmIpHost->interfaceName, 0);
                CMSMEM_REPLACE_STRING_FLAGS(acsCfg->URL, acs, 0);
                CMSMEM_REPLACE_STRING_FLAGS(acsCfg->username,
                  (const char*)username, 0);
                CMSMEM_REPLACE_STRING_FLAGS(acsCfg->password,
                  (const char*)password, 0);
                ret = cmsObj_set(acsCfg, &iidManServer);
                if (ret != CMSRET_SUCCESS)
                {
                    omciLog_error("Could not set MANAGEMENT_SERVER, ret=%d", ret);
                }
                cmsObj_free((void**)&acsCfg);
            }
        }
        cmsObj_free((void**)&bcmIpHost);
    }

    if (!foundBcmIpHost)
    {
        ret = CMSRET_OBJECT_NOT_FOUND;
        omciLog_error("No matching IP host found for ipHostMeId=%u", ipHostMeId);
    }

    omciCmsReleaseLock();
    return ret;
}

/*****************************************************************************
*  FUNCTION:  cms_resetAcsConfig
*  PURPOSE:   Reset ACS configuration based on the IP host interface name.
*  PARAMETERS:
*      ipHostIfNameP - IP host interface name.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void cms_resetAcsConfig(char *ipHostIfNameP)
{
    ManagementServerObject *acsCfg = NULL;
    InstanceIdStack iidManServer = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    if ((ret = omciCmsAcquireLock()) != CMSRET_SUCCESS)
    {
        omciLog_error("failed to get lock, ret=%d", ret);
        return;
    }

    if (cmsObj_get(MDMOID_MANAGEMENT_SERVER,
      &iidManServer, 0, (void*)&acsCfg) == CMSRET_SUCCESS)
    {
        if (cmsUtl_strcmp(acsCfg->X_BROADCOM_COM_BoundIfName, ipHostIfNameP) == 0)
        {
            CMSMEM_REPLACE_STRING_FLAGS(acsCfg->X_BROADCOM_COM_BoundIfName,
              "Any_WAN", 0);
            CMSMEM_FREE_BUF_AND_NULL_PTR(acsCfg->URL);
            CMSMEM_REPLACE_STRING_FLAGS(acsCfg->username, "admin", 0);
            CMSMEM_REPLACE_STRING_FLAGS(acsCfg->password, "admin", 0);
            CMSMEM_FREE_BUF_AND_NULL_PTR(acsCfg->connectionRequestURL);
            ret = cmsObj_set(acsCfg, &iidManServer);
            if (ret != CMSRET_SUCCESS)
            {
                omciLog_error("Could not reset MANAGEMENT_SERVER, ret=%d", ret);
            }
        }
        cmsObj_free((void**)&acsCfg);
    }

    omciCmsReleaseLock();
}

/*****************************************************************************
*  FUNCTION:  cms_notifyL3InterfaceStatus
*  PURPOSE:   Send a notification message to SMD about an OMCI-managed
*             interface (such as IP host).
*  PARAMETERS:
*      ifNameP - interface associated with the message.
*      isLinkUp - interface up/down status.
*      isIpv4 - TRUE: ipv4, FALSE: ipv6.
*      cfgP - pointer to additional configuration data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void cms_notifyL3InterfaceStatus(char *ifNameP, UBOOL8 isLinkUp,
  UBOOL8 isIpv4 __attribute__((unused)), void *cfgP __attribute__((unused)))
{
    CmsMsgHeader *msgHdr = NULL;
    char *dataPtr = NULL;
    UINT32 dataLen = 0;
    CmsRet ret = CMSRET_SUCCESS;

    if (ifNameP != NULL)
    {
        dataLen = strlen(ifNameP) + 1;
        omciLog_debug("ifNameP=%s", ifNameP);
    }

    msgHdr = (CmsMsgHeader*)cmsMem_alloc(sizeof(CmsMsgHeader) + dataLen,
      ALLOC_ZEROIZE);
    if (msgHdr == NULL)
    {
        omciLog_error("cmsMem_alloc() failed, dataLen=%u", dataLen);
        return;
    }

    msgHdr->src = EID_OMCID;
    msgHdr->dst = EID_SMD;
    msgHdr->type = isLinkUp ? CMS_MSG_WAN_CONNECTION_UP :
      CMS_MSG_WAN_CONNECTION_DOWN;
    msgHdr->flags_event = 1;
    msgHdr->dataLength = dataLen;

    if (ifNameP != NULL)
    {
        dataPtr = (char*)(msgHdr + 1);
        (void)cmsUtl_strlcpy(dataPtr, ifNameP, dataLen);
    }

    if ((ret = cmsMsg_send(getCmsMsgHandle(), msgHdr)) != CMSRET_SUCCESS)
    {
        if (bcmUtl_isShutdownInProgress())
        {
            /* The system is shutting down, quietly exit. */
            omciLog_notice("shutdown_in_progress, exit");
        }
        else
        {
            omciLog_error("Failed to send event msg 0x%x to smd, ret=%d",
              msgHdr->type, ret);
        }
    }

    cmsMem_free(msgHdr);
}

#endif /* BRCM_CMS_BUILD */
