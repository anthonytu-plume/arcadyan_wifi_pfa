/***********************************************************************
<:copyright-BRCM:2020:proprietary:voice

   Copyright (c) 2020 Broadcom 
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
************************************************************************/

#include <stdio.h>   /* for NULL */
#include "ucimdm_mapping.h"

/*************************************************
 * uci voice configuration file 
 *************************************************
 * config global
 * option  bound_interface 'lan'
 * option  ip_family    'ipv4'
 * option  local        'US'
 * option  digitmap     '[1-9]xxx|xx+*|xx+#|00x.T|011x.T|x+T'
 *
 * config service
 * option  sip_domain      ''
 * option  sip_port        '5060'
 * option  sip_transport   'udp'
 * option  sip_registrar   ''
 * option  sip_registrar_port      '5060'
 * option  sip_proxy               ''
 * option  sip_proxy_port          '5060'
 * option  sip_outbound_proxy      ''
 * option  sip_outbound_port       '5060'
 * option  sip_register_expire     '3600'
 * option  sip_register_interval   '20'
 * option  sip_timer_b     '32000'
 * option  sip_timer_f     '32000' 
 * option  dtmf_relay      'inband'
 * option  vad             'on'
 * option  ptime           '20'
 * list    codec           'g711a'
 * list    codec           'g729a'
 * list    codec           'g726_16'
 * list    codec           'g726_24'
 *
 * config account
 * option  active_status  'disable' 
 * option  extension      '1001'
 * option  display_name   '1001'
 * option  auth_id        '1001'
 * option  auth_passwd    ''
 *
 * config account
 * option  active_status  'enable' 
 * option  extension      '2001'
 * option  display_name   '2001'
 * option  auth_id        '2001'
 * option  auth_passwd    ''
 *
 ***************************************************/

int uci_generic_string_cvt( int idx, const char *vin, char *vout);
int uci_codeclist_cvt(int idx, const char* value_in, char* value_out);
int uci_ipfamily_cvt( int idx, const char *vin, char *vout);
int uci_dtmf_relay_cvt( int idx, const char *vin, char *vout);
int uci_generic_status_cvt(int idx, const char *vin, char *vout);

int mdm_generic_string_cvt( int idx, const char *vin, char *vout);
int mdm_codec_name_cvt(int idx, const char* value_in, char* value_out);
int mdm_codeclist_cvt(int idx, const char* value_in, char* value_out);
int mdm_ptime_cvt( int idx, const char *vin, char *vout);
int mdm_ipfamily_cvt( int idx, const char *vin, char *vout);
int mdm_dtmf_relay_cvt( int idx, const char *vin, char *vout);
int mdm_active_status_cvt(int idx, const char *vin, char *vout);
int mdm_vad_cvt(int idx, const char *vin, char *vout);


UciMdmParamMapping uci_mdmparam_mapping_table[] =
{
        /* global configuration */
        {
          {"voice.@global[%d].bound_interface",	         0,   NULL},
          {"Device.Services.VoiceService.{i}.X_BROADCOM_COM_BoundIfName",  0,  1, NULL},
        },
        {
          {"voice.@global[%d].ip_family",	         0,   uci_ipfamily_cvt},
          {"Device.Services.VoiceService.{i}.X_BROADCOM_COM_IpAddressFamily",  0,  1, mdm_ipfamily_cvt},
        },
        {
          {"voice.@global[%d].locale",	         0,   NULL},
          {"Device.Services.VoiceService.{i}.POTS.Region",  0, 1,  NULL},
        },
        {
          {"voice.@global[%d].dialplan",	         0,   uci_generic_string_cvt},
          {"Device.Services.VoiceService.{i}.CallControl.X_BROADCOM_COM_DialPlan",  0, 1,  NULL},
        },
        /* sip server configuration */
        {
          {"voice.@service[%d].sip_domain",	         0,   uci_generic_string_cvt},
          {"Device.Services.VoiceService.{i}.SIP.Network.{i}.ServerDomain",  0, 1,  NULL},
        },
        {
          {"voice.@service[%d].sip_registrar",	         0,   uci_generic_string_cvt},
          {"Device.Services.VoiceService.{i}.SIP.Network.{i}.RegistrarServer",  0, 1,  NULL},
        },
        {
          {"voice.@service[%d].sip_proxy",	         0,   uci_generic_string_cvt},
          {"Device.Services.VoiceService.{i}.SIP.Network.{i}.ProxyServer",  0,  1, NULL},
        },
        {
          {"voice.@service[%d].sip_outbound_proxy",	         0,   uci_generic_string_cvt},
          {"Device.Services.VoiceService.{i}.SIP.Network.{i}.OutboundProxy",  0,  1, NULL},
        },
        {
          {"voice.@service[%d].sip_registrar_port",	         0,   NULL},
          {"Device.Services.VoiceService.{i}.SIP.Network.{i}.RegistrarServerPort",  0, 1,  NULL},
        },
        {
          {"voice.@service[%d].sip_proxy_port",	         0,   NULL},
          {"Device.Services.VoiceService.{i}.SIP.Network.{i}.ProxyServerPort",  0,  1, NULL},
        },
        {
          {"voice.@service[%d].sip_outbound_port",	         0,   NULL},
          {"Device.Services.VoiceService.{i}.SIP.Network.{i}.OutboundProxyPort",  0,  1, NULL},
        },
        {
          {"voice.@service[%d].sip_register_expire",	         0,   NULL},
          {"Device.Services.VoiceService.{i}.SIP.Network.{i}.RegisterExpires",  0,  1, NULL},
        },
        {
          {"voice.@service[%d].sip_register_interval",	         0,   NULL},
          {"Device.Services.VoiceService.{i}.SIP.Network.{i}.RegisterRetryInterval",  0, 1,  NULL},
        },
        {
          {"voice.@service[%d].sip_timer_b",	         0,   NULL},
          {"Device.Services.VoiceService.{i}.SIP.Network.{i}.TimerB",  0,  1, NULL},
        },
        {
          {"voice.@service[%d].sip_timer_f",	         0,   NULL},
          {"Device.Services.VoiceService.{i}.SIP.Network.{i}.TimerF",  0,  1, NULL},
        },
        {
          {"voice.@service[%d].vad",	         1,   uci_generic_status_cvt},
          {"Device.Services.VoiceService.{i}.CodecProfile.{i}.SilenceSuppression",  1,  1, mdm_vad_cvt},
        },
        {
          {"voice.@service[%d].ptime",	         1,   uci_generic_string_cvt},
          {"Device.Services.VoiceService.{i}.CodecProfile.{i}.PacketizationPeriod",  1,  1, mdm_ptime_cvt},
        },
        {
          {"voice.@service[%d].codec",	         0,   uci_codeclist_cvt},
          {"Device.Services.VoiceService.{i}.SIP.Network.{i}.CodecList",  0,  1, mdm_codeclist_cvt},
        },
        {
          {"voice.@service[%d].dtmf_relay",	      1,   uci_dtmf_relay_cvt},
          {"Device.Services.VoiceService.{i}.CodecProfile.{i}.DTMFMethod",  1,  1, mdm_dtmf_relay_cvt},
        },
        /* sip client configuration */
        {
          {"voice.@account[%d].active_status",	    0,   uci_generic_status_cvt},
          {"Device.Services.VoiceService.{i}.SIP.Client.{i}.Enable",  0,  1, mdm_active_status_cvt},
        },
        {
          {"voice.@account[%d].extension",	         0,   uci_generic_string_cvt},
          {"Device.Services.VoiceService.{i}.SIP.Client.{i}.RegisterURI",  0, 1,  NULL},
        },
        {
          {"voice.@account[%d].auth_id",	         0,   uci_generic_string_cvt},
          {"Device.Services.VoiceService.{i}.SIP.Client.{i}.AuthUserName",  0,  1, NULL},
        },
        {
          {"voice.@account[%d].auth_passwd",	         0,   uci_generic_string_cvt},
          {"Device.Services.VoiceService.{i}.SIP.Client.{i}.AuthPassword",  0,  1, NULL},
        },
        {
          {"voice.@account[%d].display_name",	         0,   uci_generic_string_cvt},
          {"Device.Services.VoiceService.{i}.SIP.Client.{i}.X_BROADCOM_COM_DisplayName",  0, 1,  NULL},
        },
        /* for internal use only, no external uci mapping */

        /* codec profile link for sip.network.codeclist to codec object
         * linking table 
         */
        {
          {NULL,	         0,   NULL},
          {"Device.Services.VoiceService.{i}.CodecProfile.{i}.Codec",  0,  0, NULL},
        },
        {
          {NULL,	         0,   NULL},
          {"Device.Services.VoiceService.{i}.Capabilities.Codec.{i}.Codec",  0, 0,  mdm_codec_name_cvt},
        },
};

const unsigned int uci_mdmparam_mapping_table_size = sizeof(uci_mdmparam_mapping_table) / sizeof(UciMdmParamMapping);
