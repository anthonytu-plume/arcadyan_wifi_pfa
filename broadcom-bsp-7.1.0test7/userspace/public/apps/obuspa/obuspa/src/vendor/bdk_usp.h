/***********************************************************************
 *
 *
<:copyright-BRCM:2021:proprietary:standard

   Copyright (c) 2021 Broadcom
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
 * \file bdk_usp.h
 *
 */
#ifndef BDK_USP_H
#define BDK_USP_H


#include "stomp.h"
#include "usp_api.h"
#include "cms_obj.h"
#include "cms_msg.h"

//------------------------------------------------------------------------------
// API functions
CmsRet BDK_EXEC_Main(void *args);

int vendorGetGroupCb(int group_id, kv_vector_t *params);
int vendorSetGroupCb(int group_id, kv_vector_t *params, unsigned *types, int *failure_index); 
int vendorAddGroupCb(int group_id, char *path, int *instance);
int vendorDelGroupCb(int group_id, char *path);
int vendorRefreshInstancesCb(int group_id, char *path, int *expiry_period);
int vendorStartTrans(void);
int vendorCommitTrans(void);
int vendorAbortTrans(void);
int vendorForceSetParams(int group_id, kv_vector_t *params, unsigned *types, int *failure_index);
void vendorModifyFirmwareUpdated(bool *is_firmware_updated);

extern unsigned int mdmoid_certificate_cfg;
extern unsigned int mdmoid_dev2_bulk_data;
extern unsigned int mdmoid_dev2_bulk_data_profile_http;
extern unsigned int mdmoid_dev2_bulk_data_profile_mqtt;
extern unsigned int mdmoid_dev2_bulk_data_profile;
extern unsigned int mdmoid_uri_param;
extern unsigned int mdmoid_dev2_bulk_data_profile_param;
extern unsigned int mdmoid_dev2_bulk_data_profile_json_encoding;
extern unsigned int mdmoid_dev2_localagent_controller;
extern unsigned int mdmoid_dev2_localagent_controller_e2esession;
extern unsigned int mdmoid_dev2_localagent_controller_mtp;
extern unsigned int mdmoid_dev2_localagent_controller_mtp_stomp;
extern unsigned int mdmoid_dev2_localagent_controller_mtp_mqtt;
extern unsigned int mdmoid_dev2_localagent_mtp;
extern unsigned int mdmoid_dev2_stomp_connection;
extern unsigned int mdmoid_dev2_localagent_controller_mtp_websocket;
extern unsigned int mdmoid_dev2_localagent_controller_mtp_uds;
extern unsigned int mdmoid_dev2_device_info;
extern unsigned int mdmoid_dev2_mqtt_client;
extern unsigned int mdmoid_dev2_localagent_controllertrust;
extern unsigned int mdmoid_dev2_localagent_controllertrust_role;
extern unsigned int mdmoid_dev2_localagent_controllertrust_role_permission;
extern unsigned int mdmoid_dev2_localagent_controllertrust_credential;
extern unsigned int mdmoid_dev2_localagent_controllertrust_challenge;
extern unsigned int mdmoid_dev2_localagent;
extern unsigned int mdmoid_dev2_reboot_info;
extern unsigned int mdmoid_dev2_localagent_certificate;
extern unsigned int mdmoid_dev2_mqtt_client_subscription;
extern unsigned int mdmoid_dev2_mqtt_capabilities;
extern unsigned int mdmoid_dev2_localagent_mtp_websocket;
extern unsigned int mdmoid_dev2_localagent_mtp_stomp;
extern unsigned int mdmoid_dev2_localagent_mtp_mqtt;
extern unsigned int mdmoid_dev2_localagent_mtp_uds;
extern unsigned int mdmoid_dev2_localagent_request;
extern unsigned int mdmoid_dev2_localagent_subscription;
extern unsigned int mdmoid_dev2_localagent_controller_bootparameter;
extern unsigned int mdmoid_adsl_line_test;
extern unsigned int mdmoid_dev2_atm_dianostics_f5_loopback;
extern unsigned int mdmoid_dev2_firmware_image;
extern unsigned int mdmoid_dev2_ip_ping_diag;
extern unsigned int mdmoid_dev2_ip_diag_download;
extern unsigned int mdmoid_dev2_ip_diag_upload;
extern unsigned int mdmoid_dev2_ip_diag_trace_route;
extern unsigned int mdmoid_dev2_ip_diag_trace_route_route_hops;
extern unsigned int mdmoid_udp_echo_diag;
extern unsigned int mdmoid_dev2_ip_diag_server_selection;
extern unsigned int mdmoid_ip_cap;
extern unsigned int mdmoid_ip_cap_mod_res;
extern unsigned int mdmoid_ip_cap_inc_res;
extern unsigned int mdmoid_dev2_download_per_conn_result;
extern unsigned int mdmoid_dev2_upload_per_conn_result;
extern unsigned int mdmoid_du;
extern unsigned int mdmoid_eu;
extern unsigned int mdmoid_exec_env;
extern unsigned int mdmoid_ud_s;
extern unsigned int mdmoid_manifest;
extern unsigned int mdmoid_eu_cpu;
#ifdef DMP_DEVICE2_WIFIDATAELEMENTS_1
extern unsigned int mdmoid_dev2_wifi_ssid;
extern unsigned int mdmoid_dev2_data_elm_assoc_event_data;
extern unsigned int mdmoid_dev2_data_elm_disassoc_event_data;
#endif  /* DMP_DEVICE2_WIFIDATAELEMENTS_1 */

/* -1 is ungrouped */
/* We can treat all the BDK MDM as 1 group.  Or each BDK component is 1 group.
 * obuspa code sort all the parameters by groupId.  But BDK zbus will actually sort them all out
 * by component anyway.
 */
#define GROUP_ID_USP     0
#define GROUP_ID_MAX     1   /* must be less than MAX_VENDOR_PARAM_GROUPS defined in vendor_defs.h */

/* this will be replaced when all the USP data model is implemented; the script will generate more than STOMP connection for USP */
#define DEVICE_STOMP_CONN_ROOT "Device.STOMP.Connection"

int DEVICE_MTP_ConfigChange(const char *fullpath, int enable, int enableMDNS,
                            const char *protocol);
void uspAgent_syncAllMtpMdnsAdvertise_dev2(void);
int DEVICE_MTP_Stomp_ConfigChange(const char *fullpath, const char *ref,
                                  const char *dest, const char *serverDest,
                                  int isDelete, int activeStompMtp);
int DEVICE_MTP_Websocket_ConfigChange(const char *fullpath,
                                      int isDelete, int activeMtp);
int DEVICE_Controller_ConfigChange(const char *fullpath, int enable,
                                   bool onBoardingComplete,
                                   int interval, const char *notifTime,
                                   int isDelete);
int DEVICE_Controller_MTP_ConfigChange(const char *fullpath, int enable,
                                       const char *protocol, int isDelete);
int DEVICE_CTRUST_Perm_ConfigChange(int roleInstance, int permInstance,
                                    int enable, unsigned int order,
                                    char *targets, char *param, char *obj,
                                    char *instObj, char *event,
                                    int isDelete);
int DEVICE_CTRUST_Role_ConfigChange(int instance, int enable,
                                    const char *name,
                                    int isDelete);
int DEVICE_CTRUST_Challenge_ConfigChange(int instanceId, int isDelete);
int DEVICE_CTRUST_GetTrustedRoleInstance(int *instanceId);
int DEVICE_CTRUST_GetUntrustedRoleInstance(int *instanceId);
int DEVICE_STOMP_ConfigChange(const char *fullpath, int enable, int isDelete);
int DEVICE_SUBSCRIPTION_ConfigChange(int instance, int isDelete);
int DEVICE_SECURITY_AddCertFromFile(const char *fileName,
                                    const char *alias,
                                    int usage, int role);
int DEVICE_SECURITY_AddCertFromCommand(const char *alias, char *certificate);
int DEVICE_SECURITY_DeleteCertFromFile(const char *fileName);
int DEVICE_SECURITY_DeleteCertFromCommand(int instance,
                                          const char *issuer,
                                          const char *serialNumber);
int DEVICE_SECURITY_GetCertRoleFromEndpointID(const char *endpointID,
                                              char *rolePath,
                                              int rolePathLen);
int DEVICE_SECURITY_SetALPN(SSL_CTX *ssl_ctx, char *alpn);
const trust_store_t *DEVICE_SECURITY_GetAddedCertTrustStoreCb(int *num_trusted_certs);
int DEVICE_LOCAL_AGENT_SetRebootCause(const char *cause);
int DEVICE_AGENT_MTP_MQTT_ConfigChange
   (const char *fullpath, const char *reference,
    const char *responseTopicConfigured, const char *responseTopicDiscovered,
    unsigned int publishQoS, int isDelete, int activeMtp);
int DEVICE_CNTRL_MTP_MQTT_ConfigChange
   (const char *fullpath, const char *reference, const char *topic,
    int publishRetainResponse, int publishRetainNotify,
    int isDelete, int activeMtp);
int DEVICE_MQTT_CLIENT_ConfigChange(const char *fullpath, int enable, int isDelete);
int DEVICE_MQTT_SUBSCRIPTION_ConfigChange(const char *fullpath, int enable, int isDelete);

int DEVICE_BULKDATA_ConfigChange(unsigned int type, int instance, int isDelete);

int DEVICE_STOMP_SetDestinationFromServer(int instance, const char *subscribe_dest);

int DEVICE_CNTRL_MTP_Websocket_ConfigChange(const char *fullpath,
                          const char *host, const char *path, unsigned int port,
                          unsigned int encrypt, unsigned int interval,
                          unsigned int retryInterval, unsigned int retryMulti,
                          int isDelete, int activeMtp);

int DEVICE_UDS_ConfigChange(const char *fullpath, const char *path,
                            const char *mode, int isDelete);

int DEVICE_UDS_AuthConfigChange(const char *endpoint_id, const char *password,
                                 int enable, int isDelete);

int DEVICE_USPSERVICES_TrustConfigChange(unsigned int instance, int isDelete);

int sendDslDiagOutput_src(int type, int err, char *err_msg);

void processAPClientAssocEvent(CmsMsgHeader *msg);

CmsRet cmsObj_get_wrapper(MdmObjectId oid, const InstanceIdStack *iidStack,
                          UINT32 getFlags, void **mdmObj);
CmsRet cmsObj_getNext_wrapper(MdmObjectId oid, InstanceIdStack *iidStack,
                              void **mdmObj);
CmsRet cmsObj_getNextFlags_wrapper(MdmObjectId oid, InstanceIdStack *iidStack,
                                   UINT32 getFlags, void **mdmObj);
CmsRet cmsObj_getNextInSubTree_wrapper(MdmObjectId oid,
                                      const InstanceIdStack *parentIidStack,
                                      InstanceIdStack *iidStack, void **mdmObj);
CmsRet cmsObj_getNextInSubTreeFlags_wrapper(MdmObjectId oid,
                                          const InstanceIdStack *parentIidStack,
                                          InstanceIdStack *iidStack,
                                          UINT32 getFlags, void **mdmObj);
CmsRet cmsObj_getAncestor_wrapper(MdmObjectId ancestorOid,
                                  MdmObjectId decendentOid,
                                  InstanceIdStack *iidStack, void **mdmObj);
CmsRet cmsObj_getAncestorFlags_wrapper(MdmObjectId ancestorOid,
                                       MdmObjectId decendentOid,
                                       InstanceIdStack *iidStack,
                                       UINT32 getFlags, void **mdmObj);
#endif   /* BDK_USP.H */
