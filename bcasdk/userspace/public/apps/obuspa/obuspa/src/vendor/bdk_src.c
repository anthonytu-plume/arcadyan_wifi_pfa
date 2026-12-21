/***********************************************************************
 *
 *
<:copyright-BRCM:2024:proprietary:standard

   Copyright (c) 2024 Broadcom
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
/**
 * \file bdk_src.c
 */

#include "cms_msg_usp.h"
#include "cms_util.h"

#include "common_defs.h"
#include "bdk_usp.h"
#include "vendor_op_diag.h"
#include "device.h"
#include "iso8601.h"
#include "kv_vector.h"
#include "usp_api.h"

unsigned int mdmoid_certificate_cfg = MDMOID_CERTIFICATE_CFG;
unsigned int mdmoid_dev2_bulk_data = MDMOID_DEV2_BULK_DATA;
unsigned int mdmoid_dev2_bulk_data_profile_http = MDMOID_DEV2_BULK_DATA_PROFILE_HTTP;
unsigned int mdmoid_dev2_bulk_data_profile_mqtt = MDMOID_DEV2_BULK_DATA_PROFILE_MQTT;
unsigned int mdmoid_dev2_bulk_data_profile = MDMOID_DEV2_BULK_DATA_PROFILE;
unsigned int mdmoid_uri_param = MDMOID_URI_PARAM;
unsigned int mdmoid_dev2_bulk_data_profile_param = MDMOID_DEV2_BULK_DATA_PROFILE_PARAM;
unsigned int mdmoid_dev2_bulk_data_profile_json_encoding = MDMOID_DEV2_BULK_DATA_PROFILE_JSON_ENCODING;
unsigned int mdmoid_dev2_localagent_controller = MDMOID_DEV2_LOCALAGENT_CONTROLLER;
unsigned int mdmoid_dev2_localagent_controller_e2esession = MDMOID_DEV2_LOCALAGENT_CONTROLLER_E2ESESSION;
unsigned int mdmoid_dev2_localagent_controller_mtp = MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP;
unsigned int mdmoid_dev2_localagent_controller_mtp_stomp = MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP_STOMP;
unsigned int mdmoid_dev2_localagent_controller_mtp_mqtt = MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP_MQTT;
unsigned int mdmoid_dev2_localagent_mtp = MDMOID_DEV2_LOCALAGENT_MTP;
unsigned int mdmoid_dev2_stomp_connection = MDMOID_DEV2_STOMP_CONNECTION;
unsigned int mdmoid_dev2_localagent_controller_mtp_websocket = MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP_WEBSOCKET;
unsigned int mdmoid_dev2_localagent_controller_mtp_uds = MDMOID_DEV2_LOCALAGENT_CONTROLLER_MTP_UDS;
unsigned int mdmoid_dev2_device_info = MDMOID_DEV2_DEVICE_INFO;
unsigned int mdmoid_dev2_mqtt_client = MDMOID_DEV2_MQTT_CLIENT;
unsigned int mdmoid_dev2_localagent_controllertrust = MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST;
unsigned int mdmoid_dev2_localagent_controllertrust_role = MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE;
unsigned int mdmoid_dev2_localagent_controllertrust_role_permission = MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_ROLE_PERMISSION;
unsigned int mdmoid_dev2_localagent_controllertrust_credential = MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_CREDENTIAL;
unsigned int mdmoid_dev2_localagent_controllertrust_challenge = MDMOID_DEV2_LOCALAGENT_CONTROLLERTRUST_CHALLENGE;
unsigned int mdmoid_dev2_localagent = MDMOID_DEV2_LOCALAGENT;
unsigned int mdmoid_dev2_reboot_info = MDMOID_DEV2_REBOOT_INFO;
unsigned int mdmoid_dev2_localagent_certificate = MDMOID_DEV2_LOCALAGENT_CERTIFICATE;
unsigned int mdmoid_dev2_mqtt_client_subscription = MDMOID_DEV2_MQTT_CLIENT_SUBSCRIPTION;
unsigned int mdmoid_dev2_mqtt_capabilities = MDMOID_DEV2_MQTT_CAPABILITIES;
unsigned int mdmoid_dev2_localagent_mtp_websocket = MDMOID_DEV2_LOCALAGENT_MTP_WEBSOCKET;
unsigned int mdmoid_dev2_localagent_mtp_stomp = MDMOID_DEV2_LOCALAGENT_MTP_STOMP;
unsigned int mdmoid_dev2_localagent_mtp_mqtt = MDMOID_DEV2_LOCALAGENT_MTP_MQTT;
unsigned int mdmoid_dev2_localagent_mtp_uds = MDMOID_DEV2_LOCALAGENT_MTP_UDS;
unsigned int mdmoid_dev2_localagent_request = MDMOID_DEV2_LOCALAGENT_REQUEST;
unsigned int mdmoid_dev2_localagent_subscription = MDMOID_DEV2_LOCALAGENT_SUBSCRIPTION;
unsigned int mdmoid_dev2_localagent_controller_bootparameter = MDMOID_DEV2_LOCALAGENT_CONTROLLER_BOOTPARAMETER;
unsigned int mdmoid_adsl_line_test = MDMOID_ADSL_LINE_TEST;
unsigned int mdmoid_dev2_atm_dianostics_f5_loopback = MDMOID_DEV2_ATM_DIAGNOSTICS_F5_LOOPBACK;
unsigned int mdmoid_dev2_firmware_image = MDMOID_DEV2_FIRMWARE_IMAGE;
unsigned int mdmoid_dev2_ip_ping_diag = MDMOID_DEV2_IP_PING_DIAG;
unsigned int mdmoid_dev2_ip_diag_download = MDMOID_DEV2_IP_DIAG_DOWNLOAD;
unsigned int mdmoid_dev2_ip_diag_upload = MDMOID_DEV2_IP_DIAG_UPLOAD;
unsigned int mdmoid_dev2_ip_diag_trace_route = MDMOID_DEV2_IP_DIAG_TRACE_ROUTE;
unsigned int mdmoid_dev2_ip_diag_trace_route_route_hops = MDMOID_DEV2_IP_DIAG_TRACE_ROUTE_ROUTE_HOPS;
unsigned int mdmoid_udp_echo_diag = MDMOID_UDP_ECHO_DIAG;
unsigned int mdmoid_dev2_ip_diag_server_selection = MDMOID_DEV2_IP_DIAG_SERVER_SELECTION;
unsigned int mdmoid_ip_cap = MDMOID_IP_CAP;
unsigned int mdmoid_ip_cap_mod_res = MDMOID_IP_CAP_MOD_RES;
unsigned int mdmoid_ip_cap_inc_res = MDMOID_IP_CAP_INC_RES;
unsigned int mdmoid_dev2_download_per_conn_result = MDMOID_DEV2_DOWNLOAD_PER_CONN_RESULT;
unsigned int mdmoid_dev2_upload_per_conn_result = MDMOID_DEV2_UPLOAD_PER_CONN_RESULT;
unsigned int mdmoid_du = MDMOID_DU;
unsigned int mdmoid_eu = MDMOID_EU;
unsigned int mdmoid_exec_env = MDMOID_EXEC_ENV;
unsigned int mdmoid_ud_s = MDMOID_UD_S;
unsigned int mdmoid_manifest = MDMOID_MANIFEST;
unsigned int mdmoid_eu_cpu = MDMOID_EU_CPU;
#ifdef DMP_DEVICE2_WIFIDATAELEMENTS_1
unsigned int mdmoid_dev2_wifi_ssid = MDMOID_DEV2_WIFI_SSID;
unsigned int mdmoid_dev2_data_elm_assoc_event_data = MDMOID_DEV2_DATA_ELM_ASSOC_EVENT_DATA;
unsigned int mdmoid_dev2_data_elm_disassoc_event_data = MDMOID_DEV2_DATA_ELM_DISASSOC_EVENT_DATA;
#endif  /* DMP_DEVICE2_WIFIDATAELEMENTS_1 */



#ifdef DMP_DEVICE2_WIFIDATAELEMENTS_1
static void getBssidFromInterface(char *ifName, char *bssid, int bssidLen)
{
   UBOOL8 found = FALSE;
   Dev2WifiSsidObject *obj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

   while (found == FALSE &&
          cmsObj_getNextFlags_wrapper(mdmoid_dev2_wifi_ssid,
                                      &iidStack, OGF_NO_VALUE_UPDATE,
                                      (void **)&obj) == CMSRET_SUCCESS)
   {
      if (obj->BSSID != NULL &&
          cmsUtl_strcmp(obj->name, ifName) == 0)
      {
         found = TRUE;
         cmsUtl_strlcpy(bssid, obj->BSSID, bssidLen);
      }

      cmsObj_free((void **)&obj);
   }
}
#endif  /* DMP_DEVICE2_WIFIDATAELEMENTS_1 */

void processAPClientAssocEvent(CmsMsgHeader *msg)
{
#ifdef DMP_DEVICE2_WIFIDATAELEMENTS_1
   UBOOL8 found = FALSE;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   WiFiAPClientAssocEventMsgBody *body = (WiFiAPClientAssocEventMsgBody*)(msg+1);
   kv_vector_t event_params;

   KV_VECTOR_Init(&event_params);

   /* body->op = ACTIVE_ENTRY = 1 is defined in rut2_wifi.h */
   if (body->op == 1)
   {
      /* Device.WiFi.DataElements.AssociationEvent.AssociationEventData.{i}. */
      Dev2DataElmAssocEventDataObject *assocObj = NULL;

      found = FALSE;
      INIT_INSTANCE_ID_STACK(&iidStack);

      while (found == FALSE &&
             cmsObj_getNextFlags_wrapper(mdmoid_dev2_data_elm_assoc_event_data,
                                         &iidStack, OGF_NO_VALUE_UPDATE,
                                         (void **)&assocObj) == CMSRET_SUCCESS)
      {
         if (cmsUtl_strcmp(assocObj->MACAddress, body->macAddress) == 0)
         {
            found = TRUE;

            USP_ARG_Add(&event_params, "TimeStamp", assocObj->timeStamp);
            USP_ARG_Add(&event_params, "BSSID", assocObj->BSSID);
            USP_ARG_Add(&event_params, "MACAddress", assocObj->MACAddress);
            /* Currently, statusCode is always 0 in wldataeld */
            USP_ARG_AddUnsigned(&event_params, "StatusCode", assocObj->statusCode);
            USP_ARG_Add(&event_params, "HTCapabilities", assocObj->HTCapabilities);
            USP_ARG_Add(&event_params, "VHTCapabilities", assocObj->VHTCapabilities);
         }

         cmsObj_free((void **)&assocObj);
      }

      if (found == FALSE)
      {
         char bssid[BUFLEN_32] = {0};

         getBssidFromInterface(body->ifName, bssid, sizeof(bssid));

         /* these data have not been updated by data element daemon yet  */
         USP_ARG_Add(&event_params, "TimeStamp", UNKNOWN_TIME_STR);
         USP_ARG_Add(&event_params, "BSSID", bssid);
         USP_ARG_Add(&event_params, "MACAddress", body->macAddress);
         USP_ARG_AddUnsigned(&event_params, "StatusCode", 0);
         USP_ARG_Add(&event_params, "HTCapabilities", "");
         USP_ARG_Add(&event_params, "VHTCapabilities", "");
      }

      DEVICE_SUBSCRIPTION_ProcessAllEventCompleteSubscriptions
         ("Device.WiFi.DataElements.AssociationEvent.Associated!", &event_params, ALL_CONTROLLERS);
   }
   else
   {
      /* Device.WiFi.DataElements.DisassociationEvent.DisassociationEventData.{i}. */
      Dev2DataElmDisassocEventDataObject *disassocObj = NULL;

      found = FALSE;
      INIT_INSTANCE_ID_STACK(&iidStack);

      while (found == FALSE &&
             cmsObj_getNextFlags_wrapper(mdmoid_dev2_data_elm_disassoc_event_data,
                                         &iidStack, OGF_NO_VALUE_UPDATE,
                                         (void **)&disassocObj) == CMSRET_SUCCESS)
      {
         if (cmsUtl_strcmp(disassocObj->MACAddress, body->macAddress) == 0)
         {
            found = TRUE;

            USP_ARG_Add(&event_params, "TimeStamp", disassocObj->timeStamp);
            USP_ARG_Add(&event_params, "BSSID", disassocObj->BSSID);
            USP_ARG_Add(&event_params, "MACAddress", disassocObj->MACAddress);
            /* Currently, reasonCode is always 0 in wldataeld */
            USP_ARG_AddUnsigned(&event_params, "ReasonCode", disassocObj->reasonCode);
            USP_ARG_AddUnsigned(&event_params, "BytesSent", disassocObj->bytesSent);
            USP_ARG_AddUnsigned(&event_params, "BytesReceived", disassocObj->bytesReceived);
            USP_ARG_AddUnsigned(&event_params, "PacketsSent", disassocObj->packetsSent);
            USP_ARG_AddUnsigned(&event_params, "PacketsReceived", disassocObj->packetsReceived);
            USP_ARG_AddUnsigned(&event_params, "ErrorsSent", disassocObj->errorsSent);
            /* Currently, errorsReceived is always 0 in wldataeld */
            USP_ARG_AddUnsigned(&event_params, "ErrorsReceived", disassocObj->errorsReceived);
            USP_ARG_AddUnsigned(&event_params, "RetransCount", disassocObj->retransCount);
         }

         cmsObj_free((void **)&disassocObj);
      }

      if (found == FALSE)
      {
         char bssid[BUFLEN_32] = {0};

         getBssidFromInterface(body->ifName, bssid, sizeof(bssid));

         /* these data have not been updated by data element daemon yet  */
         USP_ARG_Add(&event_params, "TimeStamp", UNKNOWN_TIME_STR);
         USP_ARG_Add(&event_params, "BSSID", bssid);
         USP_ARG_Add(&event_params, "MACAddress", body->macAddress);
         USP_ARG_AddUnsigned(&event_params, "ReasonCode", 0);
         USP_ARG_AddUnsigned(&event_params, "BytesSent", 0);
         USP_ARG_AddUnsigned(&event_params, "BytesReceived", 0);
         USP_ARG_AddUnsigned(&event_params, "PacketsSent", 0);
         USP_ARG_AddUnsigned(&event_params, "PacketsReceived", 0);
         USP_ARG_AddUnsigned(&event_params, "ErrorsSent", 0);
         USP_ARG_AddUnsigned(&event_params, "ErrorsReceived", 0);
         USP_ARG_AddUnsigned(&event_params, "RetransCount", 0);
      }

      DEVICE_SUBSCRIPTION_ProcessAllEventCompleteSubscriptions
         ("Device.WiFi.DataElements.DisassociationEvent.Disassociated!", &event_params, ALL_CONTROLLERS);
   }

   KV_VECTOR_Destroy(&event_params);
#endif  /* DMP_DEVICE2_WIFIDATAELEMENTS_1 */
}

int sendDslDiagOutput_src(int type __attribute__((unused)),
                          int err __attribute__((unused)),
                          char *err_msg __attribute__((unused)))
{
#if defined (DMP_DEVICE2_ATMLOOPBACK_1) || (DMP_DEVICE2_DSLDIAGNOSTICS_1)
   return sendDslDiagOutput(type, err, err_msg);
#else
   return USP_ERR_INTERNAL_ERROR;
#endif
}

CmsRet cmsObj_get_wrapper(MdmObjectId oid, const InstanceIdStack *iidStack,
                          UINT32 getFlags, void **mdmObj)
{
   return cmsObj_get(oid, iidStack, getFlags, mdmObj);
}

CmsRet cmsObj_getNext_wrapper(MdmObjectId oid, InstanceIdStack *iidStack,
                              void **mdmObj)
{
   return cmsObj_getNext(oid, iidStack, mdmObj);
}

CmsRet cmsObj_getNextFlags_wrapper(MdmObjectId oid, InstanceIdStack *iidStack,
                                   UINT32 getFlags, void **mdmObj)
{
   return cmsObj_getNextFlags(oid, iidStack, getFlags, mdmObj);
}

CmsRet cmsObj_getNextInSubTree_wrapper(MdmObjectId oid,
                                      const InstanceIdStack *parentIidStack,
                                      InstanceIdStack *iidStack, void **mdmObj)
{
   return cmsObj_getNextInSubTree(oid, parentIidStack, iidStack, mdmObj);
}

CmsRet cmsObj_getNextInSubTreeFlags_wrapper(MdmObjectId oid,
                                          const InstanceIdStack *parentIidStack,
                                          InstanceIdStack *iidStack,
                                          UINT32 getFlags, void **mdmObj)
{
   return cmsObj_getNextInSubTreeFlags(oid, parentIidStack, iidStack, getFlags,
                                       mdmObj);
}

CmsRet cmsObj_getAncestor_wrapper(MdmObjectId ancestorOid,
                                  MdmObjectId decendentOid,
                                  InstanceIdStack *iidStack, void **mdmObj)
{
   return cmsObj_getAncestor(ancestorOid, decendentOid, iidStack, mdmObj);
}

CmsRet cmsObj_getAncestorFlags_wrapper(MdmObjectId ancestorOid,
                                       MdmObjectId decendentOid,
                                       InstanceIdStack *iidStack,
                                       UINT32 getFlags, void **mdmObj)
{
   return cmsObj_getAncestorFlags(ancestorOid, decendentOid, iidStack,
                                  getFlags, mdmObj);
}

