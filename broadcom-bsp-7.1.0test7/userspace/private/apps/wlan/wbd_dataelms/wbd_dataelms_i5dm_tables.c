/***********************************************************************
 *
 *  Copyright (c) 2023  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:standard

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
/* FILE-CSTYLED */

#include "wbd_dataelms_i5dm.h"
#include "ieee1905_socket.h"
#include "wbd.h"

#ifndef OFFSETOF
#define      OFFSETOF(type, member)  ((unsigned int) &((type *)0)->member)
#endif

retrieve_param_desc i5_param_retrieve_table[]=
{
//wfa-dataelements:Network

/* ======================================================================================================================= */
//Network.
     {"Network.ID"
        ,RETRIEVE_STR,      wbd_dataelms_i5dm_retrieve_constant, {HINT_CONSTANT_STR, .str = "testID"} }

    ,{"Network.TimeStamp"
        ,RETRIEVE_STR,      wbd_dataelms_i5dm_retrieve_curr_timestamp, {HINT_NONE} }

    ,{"Network.ControllerID"
        ,RETRIEVE_MACBYTE,  wbd_dataelms_i5dm_retrieve_controllerID, {HINT_NONE} }

    ,{"Network.MSCSDisallowedStaList"
        ,RETRIEVE_MACBYTE,      wbd_dataelms_i5dm_retrieve_maclist, {HINT_OFFSET,src_data_ptr:(uintptr_t)&i5_config,offset:OFFSETOF(i5_config_type,policyConfig.qosmgmt_config.mscs_disallowed_sta_list)} }

    ,{"Network.SCSDisallowedStaList"
        ,RETRIEVE_MACBYTE,      wbd_dataelms_i5dm_retrieve_maclist, {HINT_OFFSET,src_data_ptr:(uintptr_t)&i5_config,offset:OFFSETOF(i5_config_type,policyConfig.qosmgmt_config.scs_disallowed_sta_list)} }

    ,{"Network.ColocatedAgentID"
        ,RETRIEVE_MACBYTE,  wbd_dataelms_i5dm_retrieve_colocatedAgentID, {HINT_NONE} }
#if 0 // will be updated automatically
    ,{"Network.NumberOfDevices"
        ,RETRIEVE_UINT32,       wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_network_topology_type,DevicesNumberOfEntries)} }
#endif


/* ======================================================================================================================= */
//Network.NetworkSSIDList.
    ,{"Network.NetworkSSIDList.SSID"
        ,RETRIEVE_STR,      wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(ieee1905_client_bssinfo_type,ssid.SSID)} }

    ,{"Network.NetworkSSIDList.Band"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bss_band_list, {HINT_OFFSET,offset:OFFSETOF(ieee1905_client_bssinfo_type,band_flag)} }

    ,{"Network.NetworkSSIDList.Enable"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT_INV,offset:OFFSETOF(ieee1905_client_bssinfo_type,disabled),sz:sizeof(unsigned char),mask:(0x1)} }

    ,{"Network.NetworkSSIDList.AKMsAllowed"
        ,RETRIEVE_USHORT,    wbd_dataelms_i5dm_retrieve_bss_akm_list, {HINT_OFFSET,offset:OFFSETOF(ieee1905_client_bssinfo_type,AuthType)} }

    ,{"Network.NetworkSSIDList.SuiteSelector"
        ,RETRIEVE_STR,      wbd_dataelms_i5dm_retrieve_bss_akm_suite_selector, {HINT_OFFSET,offset:OFFSETOF(ieee1905_client_bssinfo_type,AuthType)} }

    ,{"Network.NetworkSSIDList.AdvertisementEnabled"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT_INV,offset:OFFSETOF(ieee1905_client_bssinfo_type,Closed),sz:sizeof(unsigned char),mask:(0x1)} }

    ,{"Network.NetworkSSIDList.HaulType"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bss_hual_type_list, {HINT_OFFSET,offset:OFFSETOF(ieee1905_client_bssinfo_type,map_flag)} }


/* ======================================================================================================================= */
//Network.DeviceList.
    ,{"Network.DeviceList.ID"
        ,RETRIEVE_MACBYTE,      wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_device_type,DeviceId)} }

    ,{"Network.DeviceList.MultiAPCapabilities"
        ,RETRIEVE_UCHAR,        wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_device_type,BasicCaps)} }

#if 0
    ,{"Network.DeviceList.CollectionInterval"
        ,RETRIEVE_UINT32,       wbd_dataelms_i5dm_retrieve,{HINT_NONE} }
#endif

#if 0 // will be updated automatically
    ,{"Network.DeviceList.NumberOfRadios"
        ,RETRIEVE_UINT32,       wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(i5_dm_device_type,InterfaceNumberOfEntries)} }
#endif
    ,{"Network.DeviceList.ReportUnsuccessfulAssociations"
        ,RETRIEVE_UCHAR,        wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,src_data_ptr:(uintptr_t)&i5_config,offset:OFFSETOF(i5_config_type,policyConfig.unsuccessful_assoc_config.report_flag)} }

    ,{"Network.DeviceList.MaxReportingRate"
        ,RETRIEVE_UINT32,       wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,src_data_ptr:(uintptr_t)&i5_config,offset:OFFSETOF(i5_config_type,policyConfig.unsuccessful_assoc_config.max_reporting_rate)} }

    ,{"Network.DeviceList.APMetricsReportingInterval"
        ,RETRIEVE_UCHAR,        wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,src_data_ptr:(uintptr_t)&i5_config,offset:OFFSETOF(i5_config_type,policyConfig.metricrpt_config.ap_rpt_intvl)} }

    ,{"Network.DeviceList.AssociatedSTAReportingInterval"
        ,RETRIEVE_INT32,        wbd_dataelms_i5dm_retrieve_constant, {HINT_CONSTANT_INT, .val = 0} }

    ,{"Network.DeviceList.Manufacturer"
        ,RETRIEVE_STR,          wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_device_type,dev_info.manufacturer)} }

    ,{"Network.DeviceList.SerialNumber"
        ,RETRIEVE_STR,          wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_device_type,dev_invt.dev_invt_sn)} }

    ,{"Network.DeviceList.ManufacturerModel"
         ,RETRIEVE_STR,         wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_device_type,dev_info.model_name)} }

    ,{"Network.DeviceList.SoftwareVersion"
         ,RETRIEVE_STR,         wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_device_type,dev_invt.dev_invt_sw)} }

    ,{"Network.DeviceList.ExecutionEnv"
         ,RETRIEVE_STR,         wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_device_type,dev_invt.dev_invt_os)} }

#if 0
    ,{"Network.DeviceList.DSCPMap"
        ,RETRIEVE_UINT32,       wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
#endif
    ,{"Network.DeviceList.MaxPrioritizationRules"
        ,RETRIEVE_UCHAR,       wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(i5_dm_device_type,p2ApCap.max_sp_rules)} }

    ,{"Network.DeviceList.PrioritizationSupport"
        ,RETRIEVE_UINT32,       wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_device_type,p2ApCap.flags),sz:sizeof(unsigned char),mask:I5_P2_AP_CAP_SERVICE_PRIO} }

    ,{"Network.DeviceList.MaxVIDs"
        ,RETRIEVE_UCHAR,        wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_device_type,p2ApCap.max_vids)} }

    ,{"Network.DeviceList.ReportIndependentScans"
        ,RETRIEVE_UCHAR,        wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,src_data_ptr:(uintptr_t)&i5_config,offset:OFFSETOF(i5_config_type,policyConfig.chscanrpt_config.chscan_rpt_policy_flag)} }

    ,{"Network.DeviceList.MaxUnsuccessfulAssociationReportingRate"
        ,RETRIEVE_UINT32,       wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,src_data_ptr:(uintptr_t)&i5_config,offset:OFFSETOF(i5_config_type,policyConfig.unsuccessful_assoc_config.max_reporting_rate)} }

/* deprecated */
//    ,{"Network.DeviceList.STASteeringDisallowed"
//        ,RETRIEVE_UINT32,       wbd_dataelms_i5dm_retrieve_staSteeringState, {HINT_NONE} }

    ,{"Network.DeviceList.STASteeringState"
        ,RETRIEVE_UINT32,       wbd_dataelms_i5dm_retrieve_staSteeringState, {HINT_NONE} }

    ,{"Network.DeviceList.CoordinatedCACAllowed"
        ,RETRIEVE_UINT32,       wbd_dataelms_i5dm_retrieve_coordinatedCACAllowed, {HINT_NONE} }

    ,{"Network.DeviceList.TrafficSeparationAllowed"
        ,RETRIEVE_UINT32,       wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,src_data_ptr:(uintptr_t)&i5_config,offset:OFFSETOF(i5_config_type,flags),sz:sizeof(unsigned int),mask:I5_CONFIG_FLAG_TS_SUPPORTED} }

    ,{"Network.DeviceList.ServicePrioritizationAllowed"
        ,RETRIEVE_UCHAR,       wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_device_type,p2ApCap.flags),sz:sizeof(unsigned char),mask:I5_P2_AP_CAP_SERVICE_PRIO} }

    ,{"Network.DeviceList.ControllerOperationMode"
        ,RETRIEVE_STR,       wbd_dataelms_i5dm_retrieve_controller_operation_mode, {HINT_OFFSET,offset:OFFSETOF(i5_dm_device_type,flags)} }

    ,{"Network.DeviceList.BackhaulMACAddress"
        ,RETRIEVE_MACBYTE,       wbd_dataelms_i5dm_retrieve_bSTA_peer_bssid, {HINT_NONE} }

    ,{"Network.DeviceList.BackhaulALID"
        ,RETRIEVE_MACBYTE,       wbd_dataelms_i5dm_retrieve_bSTA_peer_al_mac, {HINT_NONE} }

    ,{"Network.DeviceList.BackhaulDownMACAddress"
        ,RETRIEVE_MACBYTE,       wbd_dataelms_i5dm_retrieve_backhaul_down_mac, {HINT_NONE} }

    ,{"Network.DeviceList.BackhaulMediaType"
        ,RETRIEVE_STR,       wbd_dataelms_i5dm_retrieve_media_type, {HINT_NONE} }

	,{"Network.DeviceList.BackhaulPHYRate"
		,RETRIEVE_USHORT,		 wbd_dataelms_i5dm_retrieve_bSTA_phy_rate, {HINT_NONE} }

    ,{"Network.DeviceList.TrafficSeparationCapability"
        ,RETRIEVE_UCHAR,       wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_device_type,p2ApCap.flags),sz:sizeof(unsigned char),mask:I5_P2_AP_CAP_TS } }

    ,{"Network.DeviceList.EasyConnectCapability"
        ,RETRIEVE_UCHAR,       wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_device_type,p2ApCap.flags),sz:sizeof(unsigned char),mask:I5_P2_AP_CAP_DPP_ONBOARD  } }

    ,{"Network.DeviceList.LocalSteeringDisallowedSTAList"
        ,RETRIEVE_MACBYTE,      wbd_dataelms_i5dm_retrieve_maclist, {HINT_OFFSET,src_data_ptr:(uintptr_t)&i5_config,offset:OFFSETOF(i5_config_type,policyConfig.no_steer_sta_list)} }

    ,{"Network.DeviceList.BTMSteeringDisallowedSTAList"
        ,RETRIEVE_MACBYTE,      wbd_dataelms_i5dm_retrieve_maclist, {HINT_OFFSET,src_data_ptr:(uintptr_t)&i5_config,offset:OFFSETOF(i5_config_type,policyConfig.no_btm_steer_sta_list)} }

    ,{"Network.DeviceList.MaxNumMLDs"
        ,RETRIEVE_UCHAR,        wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_device_type,WiFi7AgentCaps.MaxNumMLDs)} }

    ,{"Network.DeviceList.APMLDMaxLinks"
        ,RETRIEVE_UCHAR,   wbd_dataelms_i5dm_retrieve_bit_val, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_device_type,WiFi7AgentCaps.MaxLinks),sz:sizeof(unsigned char)
                                                                ,mask:(IEEE1905_WiFi7_AP_MAX_LINKS_MASK),shift:IEEE1905_WiFi7_AP_MAX_LINKS_SHIFT} }
    ,{"Network.DeviceList.bSTAMLDMaxLinks"
        ,RETRIEVE_UCHAR,   wbd_dataelms_i5dm_retrieve_bit_val, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_device_type,WiFi7AgentCaps.MaxLinks),sz:sizeof(unsigned char)
                                                                ,mask:(IEEE1905_WiFi7_BSTA_MAX_LINKS_MASK),shift:IEEE1905_WiFi7_BSTA_MAX_LINKS_SHIFT} }
	/* DE3.0: TIDLinkMapping == TR181 2.17: TIDLinkMapCapability*/
    ,{"Network.DeviceList.TIDLinkMapping"
        ,RETRIEVE_UCHAR,   wbd_dataelms_i5dm_retrieve_bit_val, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_device_type,WiFi7AgentCaps.Caps),sz:sizeof(unsigned char)
                                                                ,mask:(0xc0),shift:0x6} }

#if 0
    ,{"Network.DeviceList.CountryCode"
        ,RETRIEVE_UINT32,       wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"Network.DeviceList.DFSEnable"
        ,RETRIEVE_UINT32,       wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
	,{"Network.DeviceList.TestCapabilities"
        ,RETRIEVE_UINT32,       wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
#endif


/* ======================================================================================================================= */
//Network.DeviceList.Default8021Q. 
    /* TR-181 DE defines this parameter, but WFA DE doesn't */
    ,{"Network.DeviceList.Default8021Q.Enable"
        ,RETRIEVE_UINT32,       wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,src_data_ptr:(uintptr_t)&i5_config,offset:OFFSETOF(i5_config_type,flags),sz:sizeof(unsigned int),mask:I5_CONFIG_FLAG_TS_ACTIVE} }

    ,{"Network.DeviceList.Default8021Q.PrimaryVID"
        ,RETRIEVE_USHORT,       wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,src_data_ptr:(uintptr_t)&i5_config,offset:OFFSETOF(i5_config_type, policyConfig.prim_vlan_id)} }

    ,{"Network.DeviceList.Default8021Q.DefaultPCP"
        ,RETRIEVE_UCHAR,        wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,src_data_ptr:(uintptr_t)&i5_config,offset:OFFSETOF(i5_config_type, policyConfig.default_pcp)} }


/* ======================================================================================================================= */
//Network.DeviceList.SSIDtoVIDMapping. (List)
    ,{"Network.DeviceList.SSIDtoVIDMapping.SSID"
        ,RETRIEVE_STR,      wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_SSIDtoVIDMapping_t,ssid.SSID)} }

    ,{"Network.DeviceList.SSIDtoVIDMapping.VID"
        ,RETRIEVE_USHORT,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_SSIDtoVIDMapping_t,vlan_id)} }


/* ======================================================================================================================= */
//Network.DeviceList.CACStatus.
    ,{"Network.DeviceList.CACStatus.TimeStamp"
        ,RETRIEVE_STR,      wbd_dataelms_i5dm_retrieve_curr_timestamp, {HINT_NONE} }


/* ======================================================================================================================= */
//Network.DeviceList.CACStatus.AvailableChannelList.
    ,{"Network.DeviceList.CACStatus.AvailableChannelList.OpClass"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(ieee1905_opclass_chan_info_t,opclass)} }

    ,{"Network.DeviceList.CACStatus.AvailableChannelList.Channel"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(ieee1905_opclass_chan_info_t,chan)} }

    ,{"Network.DeviceList.CACStatus.AvailableChannelList.Minutes"
        ,RETRIEVE_UINT16,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(ieee1905_opclass_chan_info_t,duration)} }


/* ======================================================================================================================= */
//Network.DeviceList.CACStatus.NonOccupancyChannelList.
    ,{"Network.DeviceList.CACStatus.NonOccupancyChannelList.OpClass"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(ieee1905_opclass_chan_info_t,opclass)} }

    ,{"Network.DeviceList.CACStatus.NonOccupancyChannelList.Channel"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(ieee1905_opclass_chan_info_t,chan)} }

    ,{"Network.DeviceList.CACStatus.NonOccupancyChannelList.Seconds"
        ,RETRIEVE_UINT16,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(ieee1905_opclass_chan_info_t,duration)} }


/* ======================================================================================================================= */
//Network.DeviceList.CACStatus.ActiveChannelList.
/* TODO: Currently the ongoing CAC channels it not stored at Controller.
  * These just are the placeholders for the parameters.
  */
#if 0
    ,{"Network.DeviceList.CACStatus.ActiveChannelList.OpClass"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_none, {HINT_NONE} }

    ,{"Network.DeviceList.CACStatus.ActiveChannelList.Channel"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_none, {HINT_NONE} }

    ,{"Network.DeviceList.CACStatus.ActiveChannelList.Countdown"
        ,RETRIEVE_UINT16,   wbd_dataelms_i5dm_retrieve_none, {HINT_NONE} }
#endif


/* ======================================================================================================================= */
//Network.DeviceList.IEEE1905Security.
    ,{"Network.DeviceList.IEEE1905Security.OnboardingProtocol"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_IEEE1905Sec_t,onboarding_proto)} }

    ,{"Network.DeviceList.IEEE1905Security.IntegrityAlgorithm"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_IEEE1905Sec_t,integrity_algo)} }

    ,{"Network.DeviceList.IEEE1905Security.EncryptionAlgorithm"
        ,RETRIEVE_UCHAR,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_IEEE1905Sec_t,encryption_algo)} }


/* ======================================================================================================================= */
//Network.DeviceList.bSTAMLD.
    ,{"Network.DeviceList.bSTAMLD.MLDMACAddress"
        ,RETRIEVE_MACBYTE,  wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_bstaMLD_info_t, mld_addr)} }

    ,{"Network.DeviceList.bSTAMLD.BSSID"
        ,RETRIEVE_MACBYTE,  wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_bstaMLD_info_t, bssid)} }

    ,{"Network.DeviceList.bSTAMLD.AffiliatedbSTAList"
        ,RETRIEVE_UCHAR,   wbd_dataelms_i5dm_retrieve_bstaMLD_afflist, {HINT_NONE} }

/* ======================================================================================================================= */
//Network.DeviceList.bSTAMLD.bSTAMLDConfig.
    ,{"Network.DeviceList.bSTAMLD.bSTAMLDConfig.EMLMREnabled"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(_bstaMLD_conf_t,mld_mode),sz:sizeof(unsigned char),mask:I5_MLD_MODE_EMLMR} }

    ,{"Network.DeviceList.bSTAMLD.bSTAMLDConfig.EMLSREnabled"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(_bstaMLD_conf_t,mld_mode),sz:sizeof(unsigned char),mask:I5_MLD_MODE_EMLSR} }
	
    ,{"Network.DeviceList.bSTAMLD.bSTAMLDConfig.STREnabled"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(_bstaMLD_conf_t,mld_mode),sz:sizeof(unsigned char),mask:I5_MLD_MODE_STR} }

    ,{"Network.DeviceList.bSTAMLD.bSTAMLDConfig.NSTREnabled"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(_bstaMLD_conf_t,mld_mode),sz:sizeof(unsigned char),mask:I5_MLD_MODE_NSTR} }

    ,{"Network.DeviceList.bSTAMLD.bSTAMLDConfig.TIDLinkMapNegotiation"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_constant, {HINT_CONSTANT_INT, .val = 0} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.
    ,{"Network.DeviceList.RadioList.ID"
        ,RETRIEVE_MACBYTE,  wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,InterfaceId)} }

    ,{"Network.DeviceList.RadioList.Enabled"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_radio_is_enabled, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,Status)} }

    ,{"Network.DeviceList.RadioList.Noise"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,ifrMetric.noise)} }

    ,{"Network.DeviceList.RadioList.Utilization"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,ifrMetric.chan_util)} }

    ,{"Network.DeviceList.RadioList.Transmit"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,ifrMetric.transmit)} }

    ,{"Network.DeviceList.RadioList.ReceiveSelf"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,ifrMetric.receive_self)} }

    ,{"Network.DeviceList.RadioList.ReceiveOther"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,ifrMetric.receive_other)} }

    ,{"Network.DeviceList.RadioList.TrafficSeparationCombinedFronthaul"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,flags),sz:sizeof(unsigned char),mask:I5_FLAG_IFR_TS_MIX_FH_P1BH_SUPPORTED} }

    ,{"Network.DeviceList.RadioList.TrafficSeparationCombinedBackhaul"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,flags),sz:sizeof(unsigned char),mask:I5_FLAG_IFR_TS_MIX_P1BH_P2BH_SUPPORTED} }

    ,{"Network.DeviceList.RadioList.SteeringPolicy"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_steeringConfig, {HINT_OFFSET,offset:OFFSETOF(ieee1905_bss_steer_config,policy)} }

    ,{"Network.DeviceList.RadioList.ChannelUtilizationThreshold"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_steeringConfig, {HINT_OFFSET,offset:OFFSETOF(ieee1905_bss_steer_config,bssload_thld)} }

    ,{"Network.DeviceList.RadioList.RCPISteeringThreshold"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_steeringConfig, {HINT_OFFSET,offset:OFFSETOF(ieee1905_bss_steer_config,rssi_thld)} }

    ,{"Network.DeviceList.RadioList.STAReportingRCPIThreshold"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_metricReportConfig, {HINT_OFFSET,offset:OFFSETOF(ieee1905_ifr_metricrpt,sta_mtrc_rssi_thld)} }

    ,{"Network.DeviceList.RadioList.STAReportingRCPIHysteresisMarginOverride"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_metricReportConfig, {HINT_OFFSET,offset:OFFSETOF(ieee1905_ifr_metricrpt,sta_mtrc_rssi_hyst)} }

    ,{"Network.DeviceList.RadioList.ChannelUtilizationReportingThreshold"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_metricReportConfig, {HINT_OFFSET,offset:OFFSETOF(ieee1905_ifr_metricrpt,ap_mtrc_chan_util)} }

    ,{"Network.DeviceList.RadioList.AssociatedSTATrafficStatsInclusionPolicy"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_metricReportConfig, {HINT_OFFSET_BIT,offset:OFFSETOF(ieee1905_ifr_metricrpt,sta_mtrc_policy_flag),sz:sizeof(unsigned char),mask:MAP_STA_MTRC_TRAFFIC_STAT } }

    ,{"Network.DeviceList.RadioList.AssociatedSTALinkMetricsInclusionPolicy"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_metricReportConfig, {HINT_OFFSET_BIT,offset:OFFSETOF(ieee1905_ifr_metricrpt,sta_mtrc_policy_flag),sz:sizeof(unsigned char),mask:MAP_STA_MTRC_LINK_MTRC  } }

    ,{"Network.DeviceList.RadioList.ChipsetVendor"
        ,RETRIEVE_STR,      wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,dev_invt_ifci)} }

    ,{"Network.DeviceList.RadioList.APMetricsWiFi6"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_metricReportConfig, {HINT_OFFSET_BIT,offset:OFFSETOF(ieee1905_ifr_metricrpt,sta_mtrc_policy_flag),sz:sizeof(unsigned char),mask:MAP_STA_MTRC_WIFI6_STA_STATUS  } }

    /* WFA DE defines this parameter, but TR-181 DE doesn't */
    ,{"Network.DeviceList.RadioList.TransmitPowerLimit"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,TxPowerLimit)} }

    ,{"Network.DeviceList.RadioList.NumberOfBSS"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,BSSNumberOfEntries)} }

#if 0 // will be updated automatically
    ,{"Network.DeviceList.RadioList.NumberOfCurrOpClass"
        ,RETRIEVE_MACBYTE,  wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,OFFSETOF(i5_dm_interface_type,InterfaceId)} }
    ,{"Network.DeviceList.RadioList.NumberOfUnassocSta"
        ,RETRIEVE_MACBYTE,  wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,OFFSETOF(i5_dm_interface_type,InterfaceId)} }
#endif


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.ScanResultList.
    ,{"Network.DeviceList.RadioList.ScanResultList.TimeStamp"
        ,RETRIEVE_STR,      wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_ScanResult_t,timestamp)} }
    ,{"Network.DeviceList.RadioList.ScanResultList.AggregateScanDuration"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_ScanResult_t,aggregate_scan_duration)} }
    ,{"Network.DeviceList.RadioList.ScanResultList.ScanType"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_ScanResult_t,scan_type)} }
    ,{"Network.DeviceList.RadioList.ScanResultList.NumberOfOpClassScans"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_ScanResult_t,num_of_opclass)} }

/* ======================================================================================================================= */
//Network.DeviceList.RadioList.ScanResultList.OpClassScanList.
    ,{"Network.DeviceList.RadioList.ScanResultList.OpClassScanList.OperatingClass"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_OpClassScan_t,opclass)} }
    ,{"Network.DeviceList.RadioList.ScanResultList.OpClassScanList.NumberOfChannelScans"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_OpClassScan_t,num_of_chan)} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.ScanResultList.OpClassScanList.ChannelScanList.
    ,{"Network.DeviceList.RadioList.ScanResultList.OpClassScanList.ChannelScanList.Channel"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(ieee1905_chscan_result_item,channel)} }     
    ,{"Network.DeviceList.RadioList.ScanResultList.OpClassScanList.ChannelScanList.TimeStamp"
        ,RETRIEVE_STR,      wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(ieee1905_chscan_result_item,timestamp)} }	 
    ,{"Network.DeviceList.RadioList.ScanResultList.OpClassScanList.ChannelScanList.Utilization"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(ieee1905_chscan_result_item,utilization)} } 	
    ,{"Network.DeviceList.RadioList.ScanResultList.OpClassScanList.ChannelScanList.Noise"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(ieee1905_chscan_result_item,noise)} }	 
    ,{"Network.DeviceList.RadioList.ScanResultList.OpClassScanList.ChannelScanList.ScanStatus"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(ieee1905_chscan_result_item,scan_status_code)} }	 
    ,{"Network.DeviceList.RadioList.ScanResultList.OpClassScanList.ChannelScanList.NumberOfNeighbors"
        ,RETRIEVE_USHORT,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(ieee1905_chscan_result_item,num_of_neighbors)} }  


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.ScanResultList.OpClassScanList.ChannelScanList.NeighborList.
    //Need modify WBD for retrieve
    ,{"Network.DeviceList.RadioList.ScanResultList.OpClassScanList.ChannelScanList.NeighborList.BSSID"
        ,RETRIEVE_MACBYTE,  wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(ieee1905_chscan_result_nbr_item,nbr_bssid)} }  
    ,{"Network.DeviceList.RadioList.ScanResultList.OpClassScanList.ChannelScanList.NeighborList.SSID"
        ,RETRIEVE_STR,      wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(ieee1905_chscan_result_nbr_item,nbr_ssid.SSID)} }  
    ,{"Network.DeviceList.RadioList.ScanResultList.OpClassScanList.ChannelScanList.NeighborList.SignalStrength"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(ieee1905_chscan_result_nbr_item,nbr_rcpi)} }  
    ,{"Network.DeviceList.RadioList.ScanResultList.OpClassScanList.ChannelScanList.NeighborList.ChannelBandwidth"
        ,RETRIEVE_STR,      wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(ieee1905_chscan_result_nbr_item,ch_bw)} }  
    ,{"Network.DeviceList.RadioList.ScanResultList.OpClassScanList.ChannelScanList.NeighborList.ChannelUtilization"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(ieee1905_chscan_result_nbr_item,channel_utilization)} }  
    ,{"Network.DeviceList.RadioList.ScanResultList.OpClassScanList.ChannelScanList.NeighborList.StationCount"
        ,RETRIEVE_USHORT,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(ieee1905_chscan_result_nbr_item,station_count)} }  
    ,{"Network.DeviceList.RadioList.ScanResultList.OpClassScanList.ChannelScanList.NeighborList.BSSLoadElementPresent"
		,RETRIEVE_UCHAR,	wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(ieee1905_chscan_result_nbr_item,chscan_result_nbr_flag),sz:sizeof(unsigned char),mask:MAP_CHSCAN_RES_NBR_BSSLOAD_PRESENT} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.BackhaulSta.
    ,{"Network.DeviceList.RadioList.BackhaulSta.MACAddress"
        ,RETRIEVE_MACBYTE,  wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,InterfaceId)} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.ScanCapability.

    ,{"Network.DeviceList.RadioList.ScanCapability.OnBootOnly"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.ChScanCaps.chscan_cap_flag),sz:sizeof(unsigned short),mask:MAP_CHSCAN_CAP_ONBOOT_ONLY} }

    ,{"Network.DeviceList.RadioList.ScanCapability.Impact"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_val, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.ChScanCaps.chscan_cap_flag),sz:sizeof(unsigned short)
                                                                ,mask:(~MAP_CHSCAN_CAP_SCAN_IMPACT_MASK),shift:MAP_CHSCAN_CAP_SCAN_IMPACT_SHIFT} }

     ,{"Network.DeviceList.RadioList.ScanCapability.MinimumInterval"
	    ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,ApCaps.ChScanCaps.min_scan_interval)} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.ScanCapability.OpClassList.
    ,{"Network.DeviceList.RadioList.ScanCapability.OpClassList.OpClass"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_OpClassCh_t,opclass)} }

    ,{"Network.DeviceList.RadioList.ScanCapability.OpClassList.ChannelList"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_channelList, {HINT_NONE} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.CACCapability. (List)
    ,{"Network.DeviceList.RadioList.CACCapability.Method"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_cac_types_t,method)} }

    ,{"Network.DeviceList.RadioList.CACCapability.NumberOfSeconds"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_cac_types_t,time)} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.CACCapability.OpClassList.
    ,{"Network.DeviceList.RadioList.CACCapability.OpClassList.OpClass"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_op_class_list_t,opclass)} }

    ,{"Network.DeviceList.RadioList.CACCapability.OpClassList.ChannelList"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_channelList, {HINT_NONE} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.Capabilities.

    ,{"Network.DeviceList.RadioList.Capabilities.HTCapabilities"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,ApCaps.HTCaps)} }

    ,{"Network.DeviceList.RadioList.Capabilities.VHTCapabilities"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_VHTCapabilities, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,ApCaps.VHTCaps)} }

    ,{"Network.DeviceList.RadioList.Capabilities.MSCSCapability"
		,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,flags),sz:sizeof(unsigned int),mask:I5_FLAG_IFR_SP_MSCS_SUPPORTED} }

	,{"Network.DeviceList.RadioList.Capabilities.SCSCapability"
		,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,flags),sz:sizeof(unsigned int),mask:I5_FLAG_IFR_SP_SCS_SUPPORTED} }

	,{"Network.DeviceList.RadioList.Capabilities.QoSMapCapability"
		,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,flags),sz:sizeof(unsigned int),mask:I5_FLAG_IFR_SP_QOS_MAP_SUPPORTED} }

	,{"Network.DeviceList.RadioList.Capabilities.DSCPPolicyCapability"
		,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,flags),sz:sizeof(unsigned int),mask:I5_FLAG_IFR_SP_DSCP_POL_SUPPORTED} }

	,{"Network.DeviceList.RadioList.Capabilities.SCSTrafficDescriptionCapability"
		,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,flags),sz:sizeof(unsigned int),mask:I5_FLAG_IFR_SP_SCSTD_SUPPORTED} }
#if 0 // will be updated automatically
    ,{"Network.DeviceList.RadioList.Capabilities.NumberOfOpClass"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
#endif


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.Capabilities.WiFi6APRole.
    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.HE160"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.Roleflag),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_160MHZ} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.HE8080"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.Roleflag),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_80P80MHZ} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.MCSNSS"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_WiFi6_MCSNSS, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps)} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.SUBeamformer"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.HESupportflag),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_SU_BEAMFMR} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.SUBeamformee"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.HESupportflag),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_SU_BEAMFME} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.MUBeamformer"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.HESupportflag),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_MU_BEAMFMR_STS} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.Beamformee80orLess"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.HESupportflag),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_BEAMFME_LT_80} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.BeamformeeAbove80"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.HESupportflag),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_BEAMFME_GT_80} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.ULMUMIMO"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.HESupportflag),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_UL_MUMIMO} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.ULOFDMA"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.HESupportflag),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_UL_OFDMA} }

    /* WFA DE defines this parameter, but TR-181 DE doesn't */
    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.DLOFDMA"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.HESupportflag),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_DL_OFDMA} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.MaxDLMUMIMO"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_val, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.MIMOMaxUserflag),sz:sizeof(unsigned char),mask:0xf0,shift:4} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.MaxULMUMIMO"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_val, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.MIMOMaxUserflag),sz:sizeof(unsigned char),mask:0x0f,shift:0} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.MaxDLOFDMA"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.DLOFDMATX)} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.MaxULOFDMA"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.ULOFDMARX)} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.RTS"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.Generalflags),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_RTS} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.MURTS"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.Generalflags),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_MU_RTS} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.MultiBSSID"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.Generalflags),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_MU_BSSID} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.MUEDCA"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.Generalflags),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_MU_EDCA} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.TWTRequestor"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.Generalflags),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_TWT_REQUESTER} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.TWTResponder"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.Generalflags),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_TWT_RESPONDER} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.SpatialReuse"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.Generalflags),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_SPATIAL_REUSE} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6APRole.AnticipatedChannelUsage"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.Generalflags),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_ACU} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.
    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.HE160"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.Roleflag),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_160MHZ} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.HE8080"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.Roleflag),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_80P80MHZ} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.MCSNSS"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_WiFi6_MCSNSS, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps)} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.SUBeamformer"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.HESupportflag),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_SU_BEAMFMR} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.SUBeamformee"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.HESupportflag),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_SU_BEAMFME} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.MUBeamformer"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.HESupportflag),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_MU_BEAMFMR_STS} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.Beamformee80orLess"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.HESupportflag),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_BEAMFME_LT_80} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.BeamformeeAbove80"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.HESupportflag),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_BEAMFME_GT_80} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.ULMUMIMO"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.HESupportflag),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_UL_MUMIMO} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.ULOFDMA"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.HESupportflag),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_UL_OFDMA} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.DLOFDMA"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.HESupportflag),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_DL_OFDMA} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.MaxDLMUMIMO"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_val, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.MIMOMaxUserflag),sz:sizeof(unsigned char),mask:0xf0,shift:4} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.MaxULMUMIMO"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_val, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.MIMOMaxUserflag),sz:sizeof(unsigned char),mask:0x0f,shift:0} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.MaxDLOFDMA"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.DLOFDMATX)} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.MaxULOFDMA"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.ULOFDMARX)} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.RTS"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.Generalflags),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_RTS} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.MURTS"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.Generalflags),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_MU_RTS} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.MultiBSSID"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.Generalflags),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_MU_BSSID} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.MUEDCA"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.Generalflags),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_MU_EDCA} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.TWTRequestor"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.Generalflags),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_TWT_REQUESTER} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.TWTResponder"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.Generalflags),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_TWT_RESPONDER} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.SpatialReuse"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.Generalflags),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_SPATIAL_REUSE} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.AnticipatedChannelUsage"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,ApCaps.WiFi6Caps.Generalflags),sz:sizeof(unsigned char),mask:IEEE1905_AP_WiFi6CAP_ACU} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.Capabilities.WiFi7APRole.
    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7APRole.EMLMRSupport"
        ,RETRIEVE_UCHAR,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,RadioMLDCaps.APMLDModeFlags),sz:sizeof(unsigned char),mask:I5_MLD_MODE_EMLMR} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7APRole.EMLSRSupport"
        ,RETRIEVE_UCHAR,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,RadioMLDCaps.APMLDModeFlags),sz:sizeof(unsigned char),mask:I5_MLD_MODE_EMLSR} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7APRole.STRSupport"
	    ,RETRIEVE_UCHAR,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,RadioMLDCaps.APMLDModeFlags),sz:sizeof(unsigned char),mask:I5_MLD_MODE_STR} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7APRole.NSTRSupport"
	    ,RETRIEVE_UCHAR,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,RadioMLDCaps.APMLDModeFlags),sz:sizeof(unsigned char),mask:I5_MLD_MODE_NSTR} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.Capabilities.WiFi7APRole.EMLMRFreqSeparation. (List)
    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7APRole.EMLMRFreqSeparation.RUID"
	    ,RETRIEVE_MACBYTE,	wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(mld_records_type,mac)} }
    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7APRole.EMLMRFreqSeparation.FreqSeparation"
	    ,RETRIEVE_UCHAR,	wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(mld_records_type,FreqSep)} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.Capabilities.WiFi7APRole.EMLSRFreqSeparation. (List)
    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7APRole.EMLSRFreqSeparation.RUID"
        ,RETRIEVE_MACBYTE,	wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(mld_records_type,mac)} }
    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7APRole.EMLSRFreqSeparation.FreqSeparation"
        ,RETRIEVE_UCHAR,	wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(mld_records_type,FreqSep)} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.Capabilities.WiFi7APRole.STRFreqSeparation. (List)
    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7APRole.STRFreqSeparation.RUID"
        ,RETRIEVE_MACBYTE,  wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(mld_records_type,mac)} }
    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7APRole.STRFreqSeparation.FreqSeparation"
	    ,RETRIEVE_UCHAR,	wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(mld_records_type,FreqSep)} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.Capabilities.WiFi7APRole.NSTRFreqSeparation. (List)
    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7APRole.NSTRFreqSeparation.RUID"
	    ,RETRIEVE_MACBYTE,	wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(mld_records_type,mac)} }
    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7APRole.NSTRFreqSeparation.FreqSeparation"
	    ,RETRIEVE_UCHAR,	wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(mld_records_type,FreqSep)} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.
    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.EMLMRSupport"
        ,RETRIEVE_UCHAR,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,RadioMLDCaps.bSTAMLDModeFlags),sz:sizeof(unsigned char),mask:I5_MLD_MODE_EMLMR} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.EMLSRSupport"
        ,RETRIEVE_UCHAR,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,RadioMLDCaps.bSTAMLDModeFlags),sz:sizeof(unsigned char),mask:I5_MLD_MODE_EMLSR} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.STRSupport"
	    ,RETRIEVE_UCHAR,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,RadioMLDCaps.bSTAMLDModeFlags),sz:sizeof(unsigned char),mask:I5_MLD_MODE_STR} }

    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.NSTRSupport"
	    ,RETRIEVE_UCHAR,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,RadioMLDCaps.bSTAMLDModeFlags),sz:sizeof(unsigned char),mask:I5_MLD_MODE_NSTR} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.EMLMRFreqSeparation. (List)
    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.STRFreqSeparation.RUID"
	    ,RETRIEVE_MACBYTE,	wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(mld_records_type,mac)} }
    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.STRFreqSeparation.FreqSeparation"
	    ,RETRIEVE_UCHAR,	wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(mld_records_type,FreqSep)} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.EMLSRFreqSeparation. (List)
    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.STRFreqSeparation.RUID"
	    ,RETRIEVE_MACBYTE,	wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(mld_records_type,mac)} }
    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.STRFreqSeparation.FreqSeparation"
	    ,RETRIEVE_UCHAR,	wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(mld_records_type,FreqSep)} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.STRFreqSeparation. (List)
    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.STRFreqSeparation.RUID"
        ,RETRIEVE_MACBYTE,  wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(mld_records_type,mac)} }
    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.STRFreqSeparation.FreqSeparation"
	    ,RETRIEVE_UCHAR,	wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(mld_records_type,FreqSep)} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.NSTRFreqSeparation. (List)
    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.STRFreqSeparation.RUID"
        ,RETRIEVE_MACBYTE,	wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(mld_records_type,mac)} }
    ,{"Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.STRFreqSeparation.FreqSeparation"
	    ,RETRIEVE_UCHAR,	wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(mld_records_type,FreqSep)} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.Capabilities.AKMFrontHaul.
    ,{"Network.DeviceList.RadioList.Capabilities.AKMFrontHaul.OUI"
        ,RETRIEVE_OUI,      wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_akm_suite_t,oui)} }

    ,{"Network.DeviceList.RadioList.Capabilities.AKMFrontHaul.Type"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_akm_suite_t,akm_suite_type)} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.Capabilities.AKMBackhaul.
    ,{"Network.DeviceList.RadioList.Capabilities.AKMBackhaul.OUI"
        ,RETRIEVE_OUI,      wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_akm_suite_t,oui)} }

    ,{"Network.DeviceList.RadioList.Capabilities.AKMBackhaul.Type"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_akm_suite_t,akm_suite_type)} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.Capabilities.OperatingClasses. (List)
     ,{"Network.DeviceList.RadioList.Capabilities.OperatingClasses.Class"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_OpClassCh_t,opclass)} }

    ,{"Network.DeviceList.RadioList.Capabilities.OperatingClasses.MaxTxPower"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_OpClassCh_t,tx_power_limit)} }

    ,{"Network.DeviceList.RadioList.Capabilities.OperatingClasses.NonOperable"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_channelList, {HINT_NONE} }

    ,{"Network.DeviceList.RadioList.Capabilities.OperatingClasses.NumberOfNonOperChan"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_OpClassCh_t,num_of_chan)} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.CurrentOperatingClasses. (List)

    ,{"Network.DeviceList.RadioList.CurrentOperatingClasses.Class"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,opClass)} }

    ,{"Network.DeviceList.RadioList.CurrentOperatingClasses.TxPower"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,TxPowerLimit)} }

    ,{"Network.DeviceList.RadioList.CurrentOperatingClasses.Channel"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_operatingChannel, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,chanspec)} }

    ,{"Network.DeviceList.RadioList.CurrentOperatingClasses.TimeStamp"
        ,RETRIEVE_STR,      wbd_dataelms_i5dm_retrieve_curr_timestamp, {HINT_NONE} }

    /* TR-181 DE defines this parameter, but WFA DE doesn't */
    ,{"Network.DeviceList.RadioList.CurrentOperatingClasses.TransmitPowerLimit"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_opclass_from_radioCaps, {HINT_NONE} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.DisAllowedOpClassChannels. (List)
#if 0
    ,{"Network.DeviceList.RadioList.DisAllowedOpClassChannels.Enable"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"Network.DeviceList.RadioList.DisAllowedOpClassChannels.OpClass"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"Network.DeviceList.RadioList.DisAllowedOpClassChannels.ChannelList"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
#endif


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.SpatialReuse.
#if 0 //BRCM smartmesh Not support yet
    ,{"Network.DeviceList.RadioList.SpatialReuse.PartialBSSColor"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"Network.DeviceList.RadioList.SpatialReuse.SpatialReuse.BSSColor"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"Network.DeviceList.RadioList.SpatialReuse.SpatialReuse.HESIGASpatialReuseValue15Allowed"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"Network.DeviceList.RadioList.SpatialReuse.SpatialReuse.SRGInformationValid"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"Network.DeviceList.RadioList.SpatialReuse.SpatialReuse.NonSRGOffsetValid"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"Network.DeviceList.RadioList.SpatialReuse.SpatialReuse.PSRDisallowed"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"Network.DeviceList.RadioList.SpatialReuse.SpatialReuse.NonSRGOBSSPDMaxOffset"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"Network.DeviceList.RadioList.SpatialReuse.SpatialReuse.SRGOBSSPDMinOffset"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"Network.DeviceList.RadioList.SpatialReuse.SpatialReuse.SRGOBSSPDMaxOffset"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"Network.DeviceList.RadioList.SpatialReuse.SpatialReuse.SRGBSSColorBitmap"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"Network.DeviceList.RadioList.SpatialReuse.SpatialReuse.SRGPartialBSSIDBitmap"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"Network.DeviceList.RadioList.SpatialReuse.SpatialReuse.NeighborBSSColorInUseBitmap"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
#endif


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.UnassociatedStaList.
    ,{"Network.DeviceList.RadioList.UnassociatedStaList.MACAddress"
        ,RETRIEVE_MACSTR,   wbd_dataelms_i5dm_retrieve_ether_addr, {HINT_OFFSET,offset:OFFSETOF(wbd_monitor_sta_item_t,sta_mac)} }

    ,{"Network.DeviceList.RadioList.UnassociatedStaList.SignalStrength"
        ,RETRIEVE_INT16,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(wbd_monitor_sta_item_t,rssi)} }

    ,{"Network.DeviceList.RadioList.UnassociatedStaList.OperatingClass"
        ,RETRIEVE_UCHAR,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(wbd_monitor_sta_item_t,regclass)} }

    ,{"Network.DeviceList.RadioList.UnassociatedStaList.Channel"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(wbd_monitor_sta_item_t,channel)} }


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.BSSList.
    ,{"Network.DeviceList.RadioList.BSSList.BSSID"
        ,RETRIEVE_MACBYTE,  wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,BSSID)} }

    ,{"Network.DeviceList.RadioList.BSSList.SSID"
        ,RETRIEVE_STR,      wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,ssid.SSID)} }

    ,{"Network.DeviceList.RadioList.BSSList.Enabled"
        ,RETRIEVE_BOOLEANSTR,   wbd_dataelms_i5dm_retrieve_constant, {HINT_CONSTANT_STR,.str = "true"} }

    /* TODO: not supported yet, but it's required by WFA DE JSON Schema. */
    ,{"Network.DeviceList.RadioList.BSSList.LastChange"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_none, {HINT_NONE} }

    ,{"Network.DeviceList.RadioList.BSSList.TimeStamp"
       ,RETRIEVE_STR,       wbd_dataelms_i5dm_retrieve_curr_timestamp, {HINT_NONE} }

    ,{"Network.DeviceList.RadioList.BSSList.UnicastBytesSent"
       ,RETRIEVE_UINT64,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.unicastBytesSent)} }

    ,{"Network.DeviceList.RadioList.BSSList.UnicastBytesReceived"
        ,RETRIEVE_UINT64,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.unicastBytesReceived)} }

    ,{"Network.DeviceList.RadioList.BSSList.MulticastBytesSent"
        ,RETRIEVE_UINT64,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.multicastBytesSent)} }

    ,{"Network.DeviceList.RadioList.BSSList.MulticastBytesReceived"
        ,RETRIEVE_UINT64,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.multicastBytesReceived)} }

    ,{"Network.DeviceList.RadioList.BSSList.BroadcastBytesSent"
        ,RETRIEVE_UINT64,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.broadcastBytesSent)} }

    ,{"Network.DeviceList.RadioList.BSSList.BroadcastBytesReceived"
        ,RETRIEVE_UINT64,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.broadcastBytesReceived)} }

    ,{"Network.DeviceList.RadioList.BSSList.ByteCounterUnits"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_byteCounterUnits, {HINT_OFFSET,offset:OFFSETOF(i5_dm_device_type,byte_cntr_unit)} }

    ,{"Network.DeviceList.RadioList.BSSList.Profile1bSTAsDisallowed"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_bss_type,mapFlags),sz:sizeof(unsigned char),mask:IEEE1905_MAP_FLAG_PROF1_DISALLOWED} }

    ,{"Network.DeviceList.RadioList.BSSList.Profile2bSTAsDisallowed"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_bss_type,mapFlags),sz:sizeof(unsigned char),mask:IEEE1905_MAP_FLAG_PROF2_DISALLOWED} }

    ,{"Network.DeviceList.RadioList.BSSList.AssociationAllowanceStatus"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,assoc_allowance_status)} }

    ,{"Network.DeviceList.RadioList.BSSList.EstServiceParametersBE"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_estServiceParameters, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.esp_ac_be),mask:IEEE1905_INCL_BIT_ESP_BE} }

    ,{"Network.DeviceList.RadioList.BSSList.EstServiceParametersBK"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_estServiceParameters, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.esp_ac_bk),mask:IEEE1905_INCL_BIT_ESP_BK} }

    ,{"Network.DeviceList.RadioList.BSSList.EstServiceParametersVI"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_estServiceParameters, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.esp_ac_vi),mask:IEEE1905_INCL_BIT_ESP_VI} }

    ,{"Network.DeviceList.RadioList.BSSList.EstServiceParametersVO"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_estServiceParameters, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.esp_ac_vo),mask:IEEE1905_INCL_BIT_ESP_VO} }

    ,{"Network.DeviceList.RadioList.BSSList.BackhaulUse"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_bss_type,mapFlags),sz:sizeof(unsigned char),mask:IEEE1905_MAP_FLAG_BACKHAUL} }

    ,{"Network.DeviceList.RadioList.BSSList.FronthaulUse"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_bss_type,mapFlags),sz:sizeof(unsigned char),mask:IEEE1905_MAP_FLAG_FRONTHAUL} }

    ,{"Network.DeviceList.RadioList.BSSList.R1disallowed"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_bss_type,mapFlags),sz:sizeof(unsigned char),mask:IEEE1905_MAP_FLAG_PROF1_DISALLOWED} }

    ,{"Network.DeviceList.RadioList.BSSList.R2disallowed"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_bss_type,mapFlags),sz:sizeof(unsigned char),mask:IEEE1905_MAP_FLAG_PROF2_DISALLOWED} }

    ,{"Network.DeviceList.RadioList.BSSList.MultiBSSID"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_bss_type,flags),sz:sizeof(unsigned char),mask:I5_BSS_FLAG_MBSSID_SET} }

    ,{"Network.DeviceList.RadioList.BSSList.TransmittedBSSID"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_bss_type,flags),sz:sizeof(unsigned char),mask:I5_BSS_FLAG_TRANSMITTED_BSS} }

    ,{"Network.DeviceList.RadioList.BSSList.FronthaulAKMsAllowed"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_fronthaulAKMsAllowed, {HINT_NONE} }

    ,{"Network.DeviceList.RadioList.BSSList.FronthaulSuiteSelector"
        ,RETRIEVE_STR,    wbd_dataelms_i5dm_retrieve_fronthaulSuiteSelector, {HINT_NONE} }

    ,{"Network.DeviceList.RadioList.BSSList.BackhaulAKMsAllowed"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_backhaulAKMsAllowed, {HINT_NONE} }

    ,{"Network.DeviceList.RadioList.BSSList.BackhaulSuiteSelector"
        ,RETRIEVE_STR,    wbd_dataelms_i5dm_retrieve_backhaulSuiteSelector, {HINT_NONE} }

#if 0 // will be updated automatically
    ,{"Network.DeviceList.RadioList.BSSList.NumberOfSTA"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,ClientsNumberOfEntries)} }
#endif


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.BSSList.QMDescriptor.
#if 0 //BRCM smartmesh Not support yet
	/* WFA DE defines this parameter, but TR-181 DE doesn't */
	 ,{"Network.DeviceList.RadioList.BSSList.QMDescriptor.BSSID"
			 ,RETRIEVE_MAX				,retrieve_ptr_assign, {HINT_NONE} }
     ,{"Network.DeviceList.RadioList.BSSList.QMDescriptor.ClientMac"
		,RETRIEVE_MAX			   ,retrieve_ptr_assign, {HINT_NONE} }
     ,{"Network.DeviceList.RadioList.BSSList.QMDescriptor.DescriptorElement"
		,RETRIEVE_MAX			   ,retrieve_ptr_assign, {HINT_NONE} }
#endif


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.BSSList.STAList.
    ,{"Network.DeviceList.RadioList.BSSList.STAList.MACAddress"
        ,RETRIEVE_MACBYTE,  wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,mac)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.TimeStamp"
        ,RETRIEVE_STR,      wbd_dataelms_i5dm_retrieve_curr_timestamp, {HINT_NONE} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.HTCapabilities"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_sta_HTCapabilities, {HINT_NONE} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.VHTCapabilities"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_sta_VHTCapabilities, {HINT_NONE} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.ClientCapabilities"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_clientCapabilities, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,assoc_frame)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.LastDataDownlinkRate"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,link_metric.last_data_downlink_rate)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.LastDataUplinkRate"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,link_metric.last_data_uplink_rate)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.UtilizationReceive"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,link_metric.utilization_recv)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.UtilizationTransmit"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,link_metric.utilization_tx)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.EstMACDataRateDownlink"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,link_metric.downlink_rate)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.EstMACDataRateUplink"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,link_metric.uplink_rate)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.SignalStrength"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,link_metric.rcpi)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.LastConnectTime"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_sta_lastConnectTime, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,assoc_tm)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.BytesSent"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,traffic_stats.bytes_sent)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.BytesReceived"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,traffic_stats.bytes_recv)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.PacketsSent"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,traffic_stats.packets_sent)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.PacketsReceived"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,traffic_stats.packets_recv)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.ErrorsSent"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,traffic_stats.tx_packet_err)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.ErrorsReceived"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,traffic_stats.rx_packet_err)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.RetransCount"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,traffic_stats.retransmission_count)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.MeasurementReport"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_measurementReport, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,mac)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.NumberOfMeasureReports"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_numberOfMeasureReports, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,mac)} }

#if 0
    ,{"Network.DeviceList.RadioList.BSSList.STAList.IPV4Address"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"Network.DeviceList.RadioList.BSSList.STAList.IPV6Address"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"Network.DeviceList.RadioList.BSSList.STAList.Hostname"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"Network.DeviceList.RadioList.BSSList.STAList.CellularDataPreference"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"Network.DeviceList.RadioList.BSSList.STAList.ReAssociationDelay"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
#endif


/* ======================================================================================================================= */
//Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.
    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.HE160"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, he160)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.HE8080"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, he8080)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.MCSNSS"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_wifi6_mcsnss_asframe, {HINT_NONE} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.SUBeamformer"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, su_beamformer)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.SUBeamformee"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, su_beamformee)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.MUBeamformer"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, mu_beamformer)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.Beamformee80orLess"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, beamformee_80orless)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.BeamformeeAbove80"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, beamformee_above80)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.ULMUMIMO"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, ul_mu_mimo)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.ULOFDMA"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, ul_ofdma)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.DLOFDMA"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, dl_ofdma)} }

#if 0
    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.MaxDLMUMIMO"
        ,RETRIEVE_UINT32,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, max_dl_mumimo)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.MaxULMUMIMO"
        ,RETRIEVE_UINT32,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, max_ul_mumimo)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.MaxDLOFDMA"
        ,RETRIEVE_UINT32,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, max_dl_ofdma)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.MaxULOFDMA"
        ,RETRIEVE_UINT32,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, max_ul_ofdma)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.RTS"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, rts)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.MURTS"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, mu_rts)} }
#endif

    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.MultiBSSID"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, multi_bssid)} }

#if 0
    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.MUEDCA"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, mu_edca)} }

#endif

    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.TWTRequestor"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, twt_requestor)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.TWTResponder"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, twt_responder)} }

#if 0
    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.SpatialReuse"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, spatial_reuse)} }

    ,{"Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.AnticipatedChannelUsage"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve,{HINT_OFFSET,offset:OFFSETOF(_WiFi6Cap_t, anticipated_channel_usage)} }
#endif

/* ======================================================================================================================= */
//Network.DeviceList.RadioList.BSSList.STAList.TIDQueueSizes. (List)
     ,{"Network.DeviceList.RadioList.BSSList.STAList.TIDQueueSizes.TID"
         ,RETRIEVE_UCHAR     ,wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_TIDtoQSizeMapping_t,tid)} }
     ,{"Network.DeviceList.RadioList.BSSList.STAList.TIDQueueSizes.Size"
         ,RETRIEVE_UCHAR     ,wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_TIDtoQSizeMapping_t,queue_size)} }


/* ======================================================================================================================= */
//Network.DeviceList.MultiAPDevice.
     ,{"Network.DeviceList.MultiAPDevice.LastContactTime"
         ,RETRIEVE_STR       ,wbd_dataelms_i5dm_retrieve_timestamp, {HINT_OFFSET,offset:OFFSETOF(i5_dm_device_type,active_time)} }
     ,{"Network.DeviceList.MultiAPDevice.EasyMeshControllerOperationMode"
         ,RETRIEVE_STR       ,wbd_dataelms_i5dm_retrieve_controller_operation_mode, {HINT_OFFSET,offset:OFFSETOF(i5_dm_device_type,flags)} }
     ,{"Network.DeviceList.MultiAPDevice.EasyMeshAgentOperationMode"
         ,RETRIEVE_STR       ,wbd_dataelms_i5dm_retrieve_agent_operation_mode, {HINT_OFFSET,offset:OFFSETOF(i5_dm_device_type,flags)} }

/* ======================================================================================================================= */
//Network.DeviceList.MultiAPDevice.Backhaul 
    ,{"Network.DeviceList.MultiAPDevice.Backhaul.LinkType"
        ,RETRIEVE_STR,  wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_MultiAPBackhaul_t,linktype)} }
    ,{"Network.DeviceList.MultiAPDevice.Backhaul.BackhaulMACAddress"
        ,RETRIEVE_MACBYTE,  wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_MultiAPBackhaul_t,peer_addr)} }
    ,{"Network.DeviceList.MultiAPDevice.Backhaul.BackhaulDeviceID"
        ,RETRIEVE_MACBYTE,  wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_MultiAPBackhaul_t,peer_devid)} }
    ,{"Network.DeviceList.MultiAPDevice.Backhaul.MACAddress"
        ,RETRIEVE_MACBYTE,  wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_MultiAPBackhaul_t,local_addr)} }
	
#if 0 // will be updated automatically
    ,{"Network.DeviceList.MultiAPDevice.Backhaul.CurrentOperatingClassProfileNumberOfEntries"
        ,RETRIEVE_UINT32,  wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(_MultiAPBackhaul_t,num_opclass)} }
#endif

/* ======================================================================================================================= */
//Network.DeviceList.MultiAPDevice.Backhaul.CurrentOperatingClassProfile.{i}.
    ,{"Network.DeviceList.MultiAPDevice.Backhaul.CurrentOperatingClassProfile.Class"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,opClass)} }
    ,{"Network.DeviceList.MultiAPDevice.Backhaul.CurrentOperatingClassProfile.TxPower"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,TxPowerLimit)} }
    ,{"Network.DeviceList.MultiAPDevice.Backhaul.CurrentOperatingClassProfile.Channel"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_operatingChannel, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,chanspec)} }
    ,{"Network.DeviceList.MultiAPDevice.Backhaul.CurrentOperatingClassProfile.TimeStamp"
        ,RETRIEVE_STR,      wbd_dataelms_i5dm_retrieve_curr_timestamp, {HINT_NONE} }

/* ======================================================================================================================= */
//Network.DeviceList.MultiAPDevice.Backhaul.Stats
    ,{"Network.DeviceList.MultiAPDevice.Backhaul.Stats.BytesSent"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,traffic_stats.bytes_sent)} }
    ,{"Network.DeviceList.MultiAPDevice.Backhaul.Stats.BytesReceived"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,traffic_stats.bytes_recv)} }
    ,{"Network.DeviceList.MultiAPDevice.Backhaul.Stats.PacketsSent"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,traffic_stats.packets_sent)} }
    ,{"Network.DeviceList.MultiAPDevice.Backhaul.Stats.PacketsReceived"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,traffic_stats.packets_recv)} }
    ,{"Network.DeviceList.MultiAPDevice.Backhaul.Stats.ErrorsSent"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,traffic_stats.tx_packet_err)} }
    ,{"Network.DeviceList.MultiAPDevice.Backhaul.Stats.ErrorsReceived"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,traffic_stats.rx_packet_err)} }
	
#if 0 //not support yet
    ,{"Network.DeviceList.MultiAPDevice.Backhaul.Stats.LinkUtilization"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
//        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_inst_type, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,link_metric.utilization_recv),inst_type:INSTANCE_STATION} }
//        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_inst_type, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,link_metric.utilization_tx),inst_type:INSTANCE_STATION} }
#endif
	
    ,{"Network.DeviceList.MultiAPDevice.Backhaul.Stats.SignalStrength"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,link_metric.rcpi)} }
    ,{"Network.DeviceList.MultiAPDevice.Backhaul.Stats.LastDataDownlinkRate"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,link_metric.last_data_downlink_rate)} }
    ,{"Network.DeviceList.MultiAPDevice.Backhaul.Stats.LastDataUplinkRate"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,link_metric.last_data_uplink_rate)} }
    ,{"Network.DeviceList.MultiAPDevice.Backhaul.Stats.TimeStamp"
        ,RETRIEVE_STR,      wbd_dataelms_i5dm_retrieve_curr_timestamp, {HINT_NONE} }


//wfa-dataelements:AssociationEvent (notification)

/* ======================================================================================================================= */
//AssociationEvent.AssocData.
#if 0
    ,{"AssociationEvent.AssocData.BSSID"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.MACAddress"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.StatusCode"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.HTCapabilities"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.VHTCapabilities"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
#endif


/* ======================================================================================================================= */
//AssociationEvent.AssocData.WiFi6Capabilities.
#if 0
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.HE160"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.HE8080"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.MCSNSS"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.SUBeamformer"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.SUBeamformee"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.MUBeamformer"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.Beamformee80orLess"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.BeamformeeAbove80"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.ULMUMIMO"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.ULOFDMA"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.DLOFDMA"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.MaxDLMUMIMO"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.MaxULMUMIMO"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.MaxDLOFDMA"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.MaxULOFDMA"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.RTS"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.MURTS"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.MultiBSSID"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.MUEDCA"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.TWTRequestor"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.TWTResponder"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.SpatialReuse"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"AssociationEvent.AssocData.WiFi6Capabilities.AnticipatedChannelUsage"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
#endif


//wfa-dataelements:DisassociationEvent (notification)

/* ======================================================================================================================= */
//DisassociationEvent.DisassocData.
#if 0
    ,{"DisassociationEvent.DisassocData.BSSID"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"DisassociationEvent.DisassocData.MACAddress"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"DisassociationEvent.DisassocData.ReasonCode"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"DisassociationEvent.DisassocData.BytesSent"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"DisassociationEvent.DisassocData.BytesReceived"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"DisassociationEvent.DisassocData.PacketsSent"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"DisassociationEvent.DisassocData.PacketsReceived"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"DisassociationEvent.DisassocData.ErrorsSent"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"DisassociationEvent.DisassocData.ErrorsReceived"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
    ,{"DisassociationEvent.DisassocData.RetransCount"
        ,RETRIEVE_MAX,  wbd_dataelms_i5dm_retrieve, {HINT_NONE} }
#endif

/* ======================================================================================================================= */
//Network.DeviceList.APMLD.APMLD.
    ,{"Network.DeviceList.APMLD.MLDMACAddress"
        ,RETRIEVE_MACBYTE,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,mld_addr)} }

// Both EHTOp and affiliated_metric are not supported by 23.1 releases.
// Use EHTOP define to decide inclusion of both EHTOp and AffliatedAP elements
#if defined(I5_EHT_OP_FLAG_OP_INFO_VALID)
/* ======================================================================================================================= */
//Network.DeviceList.APMLD.AffiliatedAP.
    ,{"Network.DeviceList.APMLD.AffiliatedAP.BSSID"
        ,RETRIEVE_MACBYTE,  wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,BSSID)} }	
    ,{"Network.DeviceList.APMLD.AffiliatedAP.LinkID"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_inst_type, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,link_id),inst_type:INSTANCE_INTERFACE} }		
    ,{"Network.DeviceList.APMLD.AffiliatedAP.LinkID"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_inst_type, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,link_id),inst_type:INSTANCE_INTERFACE} }		
    ,{"Network.DeviceList.APMLD.AffiliatedAP.RUID"
        ,RETRIEVE_MACBYTE,wbd_dataelms_i5dm_retrieve_inst_type, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,InterfaceId),inst_type:INSTANCE_INTERFACE} }
    ,{"Network.DeviceList.APMLD.AffiliatedAP.DisabledSubChannels"
        ,RETRIEVE_UINT16,  wbd_dataelms_i5dm_retrieve_inst_type, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,ApCaps.EHTOp.dissubchans)} }	
    ,{"Network.DeviceList.APMLD.AffiliatedAP.PacketsSent"
       ,RETRIEVE_UINT64,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.affiliated_metric.packetsSent)} }
    ,{"Network.DeviceList.APMLD.AffiliatedAP.PacketsReceived"
       ,RETRIEVE_UINT64,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.affiliated_metric.packetsSent)} }
    ,{"Network.DeviceList.APMLD.AffiliatedAP.UnicastBytesSent"
       ,RETRIEVE_UINT64,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.affiliated_metric.unicastBytesSent)} }	
    ,{"Network.DeviceList.APMLD.AffiliatedAP.UnicastBytesReceived"
       ,RETRIEVE_UINT64,    wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.affiliated_metric.unicastBytesReceived)} }	
    ,{"Network.DeviceList.APMLD.AffiliatedAP.ErrorsSent"
        ,RETRIEVE_UINT64,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.affiliated_metric.packetSentErrors)} }
    ,{"Network.DeviceList.APMLD.AffiliatedAP.MulticastBytesSent"
        ,RETRIEVE_UINT64,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.affiliated_metric.multicastBytesSent)} }
    ,{"Network.DeviceList.APMLD.AffiliatedAP.MulticastBytesReceived"
        ,RETRIEVE_UINT64,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.affiliated_metric.multicastBytesReceived)} }	
    ,{"Network.DeviceList.APMLD.AffiliatedAP.BroadcastBytesSent"
        ,RETRIEVE_UINT64,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.affiliated_metric.broadcastBytesSent)} }	
    ,{"Network.DeviceList.APMLD.AffiliatedAP.BroadcastBytesReceived"
        ,RETRIEVE_UINT64,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.affiliated_metric.multicastBytesReceived)} }
    ,{"Network.DeviceList.APMLD.AffiliatedAP.EstServiceParametersBE"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_estServiceParameters, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.esp_ac_be),mask:IEEE1905_INCL_BIT_ESP_BE} }	
    ,{"Network.DeviceList.APMLD.AffiliatedAP.EstServiceParametersBK"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_estServiceParameters, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.esp_ac_bk),mask:IEEE1905_INCL_BIT_ESP_BK} }	
    ,{"Network.DeviceList.APMLD.AffiliatedAP.EstServiceParametersVI"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_estServiceParameters, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.esp_ac_vi),mask:IEEE1905_INCL_BIT_ESP_VI} }	
    ,{"Network.DeviceList.APMLD.AffiliatedAP.EstServiceParametersVO"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_estServiceParameters, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,APMetric.esp_ac_vo),mask:IEEE1905_INCL_BIT_ESP_VO} }	
#endif /* I5_EHT_OP_FLAG_OP_INFO_VALID */

/* ======================================================================================================================= */
//Network.DeviceList.APMLD.APMLDConfig
    ,{"Network.DeviceList.APMLD.APMLDConfig.EMLMREnabled"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_bit_is_set_inst_type, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,RadioMLDCaps.APMLDModeFlags),sz:sizeof(unsigned char),mask:I5_MLD_MODE_EMLMR,inst_type:INSTANCE_INTERFACE } }
    ,{"Network.DeviceList.APMLD.APMLDConfig.EMLSREnabled"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_bit_is_set_inst_type, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,RadioMLDCaps.APMLDModeFlags),sz:sizeof(unsigned char),mask:I5_MLD_MODE_EMLSR,inst_type:INSTANCE_INTERFACE } }
    ,{"Network.DeviceList.APMLD.APMLDConfig.STREnabled"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_bit_is_set_inst_type, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,RadioMLDCaps.APMLDModeFlags),sz:sizeof(unsigned char),mask:I5_MLD_MODE_STR,inst_type:INSTANCE_INTERFACE } }
    ,{"Network.DeviceList.APMLD.APMLDConfig.NSTREnabled"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_bit_is_set_inst_type, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_interface_type,RadioMLDCaps.APMLDModeFlags),sz:sizeof(unsigned char),mask:I5_MLD_MODE_NSTR,inst_type:INSTANCE_INTERFACE } }
    ,{"Network.DeviceList.APMLD.APMLDConfig.TIDLinkMapNegotiation"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_constant, {HINT_CONSTANT_INT, .val = 0} }


/* ======================================================================================================================= */
//Network.DeviceList.APMLD.STAMLD
    ,{"Network.DeviceList.APMLD.STAMLD.MLDMACAddress"
        ,RETRIEVE_MACBYTE,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,sta_mld)} }

#if 0 //Not Support yet
Network.DeviceList.APMLD.STAMLD.Hostname
Network.DeviceList.APMLD.STAMLD.IPV4Address
Network.DeviceList.APMLD.STAMLD.IPV6Address
#endif

    ,{"Network.DeviceList.APMLD.STAMLD.IsbSTA"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_bit_is_set, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_dm_clients_type,flags),sz:sizeof(unsigned char),mask:I5_CLIENT_FLAG_BSTA } }
    ,{"Network.DeviceList.APMLD.STAMLD.LastConnectTime"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_sta_lastConnectTime, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,assoc_tm)} }
    ,{"Network.DeviceList.APMLD.STAMLD.BytesSent"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,traffic_stats.bytes_sent)} }
    ,{"Network.DeviceList.APMLD.STAMLD.BytesReceived"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,traffic_stats.bytes_recv)} }
    ,{"Network.DeviceList.APMLD.STAMLD.PacketsSent"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,traffic_stats.packets_sent)} }
    ,{"Network.DeviceList.APMLD.STAMLD.PacketsReceived"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,traffic_stats.packets_recv)} }
    ,{"Network.DeviceList.APMLD.STAMLD.ErrorsSent"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,traffic_stats.tx_packet_err)} }
    ,{"Network.DeviceList.APMLD.STAMLD.ErrorsReceived"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,traffic_stats.rx_packet_err)} }
    ,{"Network.DeviceList.APMLD.STAMLD.RetransCount"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,traffic_stats.retransmission_count)} }

/* ======================================================================================================================= */
//Network.DeviceList.APMLD.STAMLD.WiFi7Capabilities.
    ,{"Network.DeviceList.APMLD.STAMLD.WiFi7Capabilities.EMLMRSupport"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_sta_mldconf_bit, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_sta_mld_conf_t,mld_mode),sz:sizeof(unsigned char),mask:I5_MLD_MODE_EMLMR} }
    ,{"Network.DeviceList.APMLD.STAMLD.WiFi7Capabilities.EMLSRSupport"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_sta_mldconf_bit, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_sta_mld_conf_t,mld_mode),sz:sizeof(unsigned char),mask:I5_MLD_MODE_EMLSR} }
    ,{"Network.DeviceList.APMLD.STAMLD.WiFi7Capabilities.STRSupport"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_sta_mldconf_bit, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_sta_mld_conf_t,mld_mode),sz:sizeof(unsigned char),mask:I5_MLD_MODE_STR } }
    ,{"Network.DeviceList.APMLD.STAMLD.WiFi7Capabilities.NSTRSupport"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_sta_mldconf_bit, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_sta_mld_conf_t,mld_mode),sz:sizeof(unsigned char),mask:I5_MLD_MODE_NSTR } }
    ,{"Network.DeviceList.APMLD.STAMLD.WiFi7Capabilities.TIDLinkMapNegotiation"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_constant, {HINT_CONSTANT_INT, .val = 0} }


/* ======================================================================================================================= */
//Network.DeviceList.APMLD.STAMLD.STAMLDConfig.
    ,{"Network.DeviceList.APMLD.STAMLD.STAMLDConfig.EMLMREnabled"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_sta_mldconf_bit, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_sta_mld_conf_t,mld_mode),sz:sizeof(unsigned char),mask:I5_MLD_MODE_EMLMR} }
    ,{"Network.DeviceList.APMLD.STAMLD.STAMLDConfig.EMLSREnabled"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_sta_mldconf_bit, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_sta_mld_conf_t,mld_mode),sz:sizeof(unsigned char),mask:I5_MLD_MODE_EMLSR} }	
    ,{"Network.DeviceList.APMLD.STAMLD.STAMLDConfig.STREnabled"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_sta_mldconf_bit, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_sta_mld_conf_t,mld_mode),sz:sizeof(unsigned char),mask:I5_MLD_MODE_STR} }	
    ,{"Network.DeviceList.APMLD.STAMLD.STAMLDConfig.NSTREnabled"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_sta_mldconf_bit, {HINT_OFFSET_BIT,offset:OFFSETOF(i5_sta_mld_conf_t,mld_mode),sz:sizeof(unsigned char),mask:I5_MLD_MODE_NSTR} }
    ,{"Network.DeviceList.APMLD.STAMLD.STAMLDConfig.TIDLinkMapNegotiation"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_constant, {HINT_CONSTANT_INT, .val = 0} }


/* ======================================================================================================================= */
//Network.DeviceList.APMLD.STAMLD.STATIDLinkMap.
#if 0 //WBD Not yet implemented
    ,{"Network.DeviceList.APMLD.STAMLD.STATIDLinkMap.BSSID"
        ,RETRIEVE_MACBYTE,  wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_dm_bss_type,BSSID)} }	
    ,{"Network.DeviceList.APMLD.STAMLD.STATIDLinkMap.LinkID"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_inst_type, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,link_id),inst_type:INSTANCE_INTERFACE} }		
    ,{"Network.DeviceList.APMLD.STAMLD.STATIDLinkMap.TID"
        ,RETRIEVE_UCHAR,  wbd_dataelms_i5dm_retrieve_inst_type, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,link_id),inst_type:INSTANCE_INTERFACE} }		
    ,{"Network.DeviceList.APMLD.STAMLD.STATIDLinkMap.Direction"
        ,RETRIEVE_MACBYTE,wbd_dataelms_i5dm_retrieve_inst_type, {HINT_OFFSET,offset:OFFSETOF(i5_dm_interface_type,InterfaceId),inst_type:INSTANCE_INTERFACE} }
#endif

/* ======================================================================================================================= */
//Network.DeviceList.APMLD.STAMLD.AffiliatedSTA.
    ,{"Network.DeviceList.APMLD.STAMLD.AffiliatedSTA.MACAddress"
        ,RETRIEVE_MACBYTE,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_sta_mld_affiliated_sta_conf_t,sta_mac)} }
    ,{"Network.DeviceList.APMLD.STAMLD.AffiliatedSTA.BSSID"
        ,RETRIEVE_MACBYTE,  wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_sta_mld_affiliated_sta_conf_t,bssid)} }	
    ,{"Network.DeviceList.APMLD.STAMLD.AffiliatedSTA.BytesSent"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_sta_mld_affiliated_sta_conf_t,affiliated_metric.bytes_sent)} }
    ,{"Network.DeviceList.APMLD.STAMLD.AffiliatedSTA.BytesReceived"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_sta_mld_affiliated_sta_conf_t,affiliated_metric.bytes_recv)} }
    ,{"Network.DeviceList.APMLD.STAMLD.AffiliatedSTA.PacketsSent"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_sta_mld_affiliated_sta_conf_t,affiliated_metric.packets_sent)} }
    ,{"Network.DeviceList.APMLD.STAMLD.AffiliatedSTA.PacketsReceived"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_sta_mld_affiliated_sta_conf_t,affiliated_metric.packets_recv)} }
    ,{"Network.DeviceList.APMLD.STAMLD.AffiliatedSTA.ErrorsSent"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve, {HINT_OFFSET,offset:OFFSETOF(i5_sta_mld_affiliated_sta_conf_t,affiliated_metric.tx_packet_err)} }
    //TODO: data from parent's i5_sta stats as affSTA's stats , shall read from individial asta stat when i5 ready. 
    ,{"Network.DeviceList.APMLD.STAMLD.AffiliatedSTA.SignalStrength"
        ,RETRIEVE_UCHAR,    wbd_dataelms_i5dm_retrieve_affsta_rcpi, {HINT_NONE} }
    ,{"Network.DeviceList.APMLD.STAMLD.AffiliatedSTA.LastDataDownlinkRate"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_inst_type, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,link_metric.last_data_downlink_rate),inst_type:INSTANCE_STATION} }
    ,{"Network.DeviceList.APMLD.STAMLD.AffiliatedSTA.LastDataUplinkRate"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_inst_type, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,link_metric.last_data_uplink_rate),inst_type:INSTANCE_STATION} }
    ,{"Network.DeviceList.APMLD.STAMLD.AffiliatedSTA.EstMACDataRateDownlink"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_inst_type, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,link_metric.downlink_rate),inst_type:INSTANCE_STATION} }
    ,{"Network.DeviceList.APMLD.STAMLD.AffiliatedSTA.EstMACDataRateUplink"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_inst_type, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,link_metric.uplink_rate),inst_type:INSTANCE_STATION} }
    ,{"Network.DeviceList.APMLD.STAMLD.AffiliatedSTA.UtilizationReceive"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_inst_type, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,link_metric.utilization_recv),inst_type:INSTANCE_STATION} }
    ,{"Network.DeviceList.APMLD.STAMLD.AffiliatedSTA.UtilizationTransmit"
        ,RETRIEVE_UINT32,   wbd_dataelms_i5dm_retrieve_inst_type, {HINT_OFFSET,offset:OFFSETOF(i5_dm_clients_type,link_metric.utilization_tx),inst_type:INSTANCE_STATION} }

    ,{NULL} //Last Item
};


