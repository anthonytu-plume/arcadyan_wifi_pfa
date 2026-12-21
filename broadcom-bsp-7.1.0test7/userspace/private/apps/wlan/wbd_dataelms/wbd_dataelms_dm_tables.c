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
#include "wbd_dataelms_dm_tables.h"

/* fullpath must end with dot */
const char *const WDE_OBJ_FULLPATH[WDE_OID_MAX+1] =
{
	[WDE_OID_NETWORK]                   = "Network.",

	[WDE_OID_PREF_BACKHAUL]             = "Network.PreferredBackhaul.",
	[WDE_OID_STABLK]                    = "Network.STABlock.",
	[WDE_OID_STABLK_SCHED]              = "Network.STABlock.Schedule.",
	
	[WDE_OID_DEVICE]                    = "Network.DeviceList.",
	[WDE_OID_RADIO]                     = "Network.DeviceList.RadioList.",
	[WDE_OID_BSS]                       = "Network.DeviceList.RadioList.BSSList.",

	[WDE_OID_BSS_MUCONF]                = "Network.DeviceList.RadioList.BSSList.MUConfig.",
	[WDE_OID_BSS_MUSTAT]                = "Network.DeviceList.RadioList.BSSList.MUStats.",

	[WDE_OID_BSS_THPUT_RES]             = "Network.DeviceList.RadioList.BSSList.ThroughputTestResult.",
	[WDE_OID_BSS_LAT_RES]               = "Network.DeviceList.RadioList.BSSList.LatencyTestResult.",

	[WDE_OID_STA]                       = "Network.DeviceList.RadioList.BSSList.STAList.",
	[WDE_OID_STA_WIFI6CAP]              = "Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.",
	[WDE_OID_SCAN_CAP]                  = "Network.DeviceList.RadioList.ScanCapability.",
	[WDE_OID_SCAN_CAP_OP_CLASS_CH]      = "Network.DeviceList.RadioList.ScanCapability.OpClassList.",
	[WDE_OID_RADIO_CAP]                 = "Network.DeviceList.RadioList.Capabilities.",
	[WDE_OID_CAP_WIFI6APROLE]           = "Network.DeviceList.RadioList.Capabilities.WiFi6APRole.",

	[WDE_OID_CAP_WIFI7APROLE]           = "Network.DeviceList.RadioList.Capabilities.WiFi7APRole.",
	[WDE_OID_CAP_WIFI7APROLE_EMLMR_FS]  = "Network.DeviceList.RadioList.Capabilities.WiFi7APRole.EMLMRFreqSeparation.",
	[WDE_OID_CAP_WIFI7APROLE_EMLSR_FS]  = "Network.DeviceList.RadioList.Capabilities.WiFi7APRole.EMLSRFreqSeparation.",
	[WDE_OID_CAP_WIFI7APROLE_STR_FS]    = "Network.DeviceList.RadioList.Capabilities.WiFi7APRole.STRFreqSeparation.",
	[WDE_OID_CAP_WIFI7APROLE_NSTR_FS]   = "Network.DeviceList.RadioList.Capabilities.WiFi7APRole.NSTRFreqSeparation.",
	
	[WDE_OID_CAP_WIFI6bSTAROLE]         = "Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.",

	[WDE_OID_CAP_WIFI7bSTAROLE]         = "Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.",
	[WDE_OID_CAP_WIFI7bSTAROLE_EMLMR_FS]= "Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.EMLMRFreqSeparation.",
	[WDE_OID_CAP_WIFI7bSTAROLE_EMLSR_FS]= "Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.EMLSRFreqSeparation.",
	[WDE_OID_CAP_WIFI7bSTAROLE_STR_FS]  = "Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.STRFreqSeparation.",
	[WDE_OID_CAP_WIFI7bSTAROLE_NSTR_FS] = "Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.NSTRFreqSeparation.",
	
	[WDE_OID_AKM_FRONTHAUL]             = "Network.DeviceList.RadioList.Capabilities.AKMFrontHaul.",
	[WDE_OID_AKM_BACKHAUL]              = "Network.DeviceList.RadioList.Capabilities.AKMBackhaul.",
	[WDE_OID_CAC_CAP]                   = "Network.DeviceList.RadioList.CACCapability.",
	[WDE_OID_CAC_CAP_OP_CLASS_CH]       = "Network.DeviceList.RadioList.CACCapability.OpClassList.",
	[WDE_OID_DEF_8021Q]                 = "Network.DeviceList.Default8021Q.",
	[WDE_OID_SSID_VID_MAP]              = "Network.DeviceList.SSIDtoVIDMapping.",
	[WDE_OID_CAC_STATUS]                = "Network.DeviceList.CACStatus.",
	[WDE_OID_CAC_STATUS_AVAIL_CH]       = "Network.DeviceList.CACStatus.AvailableChannelList.",
	[WDE_OID_CAC_STATUS_NON_OCCUPY_CH]  = "Network.DeviceList.CACStatus.NonOccupancyChannelList.",
	[WDE_OID_CAC_STATUS_ACTIVE_CH]      = "Network.DeviceList.CACStatus.ActiveChannelList.",
	[WDE_OID_CURR_OP_CLASS_PROFILE]     = "Network.DeviceList.RadioList.CurrentOperatingClasses.",
	[WDE_OID_CAPABLE_OP_CLASS_PROFILE]  = "Network.DeviceList.RadioList.Capabilities.OperatingClasses.",
	[WDE_OID_NETWORK_SSID]              = "Network.NetworkSSIDList.",
	[WDE_OID_BACKHAUL_STA]              = "Network.DeviceList.RadioList.BackhaulSta.",
	[WDE_OID_TID_QUEUE]                 = "Network.DeviceList.RadioList.BSSList.STAList.TIDQueueSizes.",
	[WDE_OID_SCAN_RESULT]               = "Network.DeviceList.RadioList.ScanResultList.",
	[WDE_OID_SCAN_RESULT_OP_CLASS]      = "Network.DeviceList.RadioList.ScanResultList.OpClassScanList.",
	[WDE_OID_SCAN_RESULT_CH]            = "Network.DeviceList.RadioList.ScanResultList.OpClassScanList.ChannelScanList.",
	[WDE_OID_SCAN_RESULT_NEIGHBOR]      = "Network.DeviceList.RadioList.ScanResultList.OpClassScanList.ChannelScanList.NeighborList.",
	[WDE_OID_UNASSOC_STA]               = "Network.DeviceList.RadioList.UnassociatedStaList.",
	[WDE_OID_IEEE1905_SECURITY]         = "Network.DeviceList.IEEE1905Security.",

	[WDE_OID_WPS]                       = "Network.DeviceList.WPS.",
	[WDE_OID_APMLD]                     = "Network.DeviceList.APMLD.",
	[WDE_OID_APMLD_CONF]                = "Network.DeviceList.APMLD.APMLDConfig.",
	[WDE_OID_APMLD_TIDMAP]              = "Network.DeviceList.APMLD.TIDLinkMap.",
	[WDE_OID_APMLD_AFFAP]               = "Network.DeviceList.APMLD.AffiliatedAP.",
	
	[WDE_OID_STAMLD]                    = "Network.DeviceList.APMLD.STAMLD.",
	[WDE_OID_STAMLD_WIFI7CAP]           = "Network.DeviceList.APMLD.STAMLD.WiFi7Capabilities.",
	[WDE_OID_STAMLD_CONF]               = "Network.DeviceList.APMLD.STAMLD.STAMLDConfig.",
	[WDE_OID_STAMLD_TIDMAP]             = "Network.DeviceList.APMLD.STAMLD.STATIDLinkMap.",
	[WDE_OID_STAMLD_AFFSTA]             = "Network.DeviceList.APMLD.STAMLD.AffiliatedSTA.",
	[WDE_OID_bSTAMLD]                   = "Network.DeviceList.bSTAMLD.",
	[WDE_OID_bSTAMLD_CONF]              = "Network.DeviceList.bSTAMLD.bSTAMLDConfig.",

	[WDE_OID_MULTIAP_DEVICE]            = "Network.DeviceList.MultiAPDevice.",
	[WDE_OID_MULTIAP_DEV_BH]            = "Network.DeviceList.MultiAPDevice.Backhaul.",
	[WDE_OID_MULTIAP_DEV_BH_CUR_OPCLASS]= "Network.DeviceList.MultiAPDevice.Backhaul.CurrentOperatingClassProfile.",
	[WDE_OID_MULTIAP_DEV_BH_STATS]      = "Network.DeviceList.MultiAPDevice.Backhaul.Stats.",
	
	[WDE_OID_MAX]                       = "WDE_OBJ_STR_MAX",
};

Writeback_entry writeback_table[]=
{
//2_17 checked
//Network.
    { WDE_OID_NETWORK, {WDE_TYPE_STRING, "ID"},
                        JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_NETWORK, {WDE_TYPE_DATE_TIME, "TimeStamp"},
                         JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_NETWORK, {WDE_TYPE_STRING, "ControllerID"},
                         JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_NETWORK, {WDE_TYPE_UNSIGNED_INTEGER, "NumberOfDevices"},
                         JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_NETWORK, {WDE_TYPE_LIST, "MSCSDisallowedStaList"},
                         JSON_TYPE_STR_ARRAY, SOURCE_WFA, NULL }

    ,{ WDE_OID_NETWORK, {WDE_TYPE_LIST, "SCSDisallowedStaList"},
                         JSON_TYPE_STR_ARRAY, SOURCE_WFA, NULL }

    ,{ WDE_OID_NETWORK, {WDE_TYPE_MAC_ADDR, "ColocatedAgentID"},
                         JSON_TYPE_STRING, SOURCE_WFA, NULL }


#if 0
SSIDNumberOfEntries
STABlockNumberOfEntries
PreferredBackhaulsNumberOfEntries
#endif

//2_17 checked
//Network.PreferredBackhaul
    ,{ WDE_OID_PREF_BACKHAUL, {WDE_TYPE_MAC_ADDR, "BackhaulMACAddress"},
                         JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_PREF_BACKHAUL, {WDE_TYPE_MAC_ADDR, "BackhaulStaMACAddress"},
                         JSON_TYPE_STRING, SOURCE_WFA, NULL }

//2_17 checked
//Network.STABlock.
    ,{ WDE_OID_STABLK, {WDE_TYPE_STRING, "BlockedSTA"},
                         JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_STABLK, {WDE_TYPE_STRING, "BSSID"},
                         JSON_TYPE_STRING, SOURCE_WFA, NULL }

//2_17 checked
//Network.STABlock.Schedule.
    ,{ WDE_OID_STABLK_SCHED, {WDE_TYPE_STRING, "Alias"},
                         JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_STABLK_SCHED, {WDE_TYPE_STRING, "Day"},
                         JSON_TYPE_STR_ARRAY, SOURCE_WFA, NULL }

    ,{ WDE_OID_STABLK_SCHED, {WDE_TYPE_STRING, "StartTime"},
                         JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_STABLK_SCHED, {WDE_TYPE_STRING, "Duration"},
                         JSON_TYPE_INTEGER, SOURCE_WFA, NULL }


#if 0
//2_17 non-fit
//Network.MultiAPSteeringSummaryStats.
NoCandidateAPFailures
BlacklistAttempts
BlacklistSuccesses
BlacklistFailures
BTMAttempts
BTMSuccesses
BTMFailures
BTMQueryResponses
#endif

//2_17 non-fit
//Network.NetworkSSIDList.
    ,{ WDE_OID_NETWORK_SSID, {WDE_TYPE_STRING, "SSID"},
                              JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_NETWORK_SSID, {WDE_TYPE_LIST, "Band"},
                              JSON_TYPE_STR_ARRAY, SOURCE_WFA, NULL }

    ,{ WDE_OID_NETWORK_SSID, {WDE_TYPE_BOOLEAN, "Enable"},
                              JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_NETWORK_SSID, {WDE_TYPE_LIST,  "AKMsAllowed"},
                              JSON_TYPE_STR_ARRAY, SOURCE_WFA, NULL }

    ,{ WDE_OID_NETWORK_SSID, {WDE_TYPE_STRING,  "SuiteSelector"},
                              JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_NETWORK_SSID, {WDE_TYPE_BOOLEAN, "AdvertisementEnabled"},
                              JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_NETWORK_SSID, {WDE_TYPE_STRING, "MFPConfig"},
                              JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_NETWORK_SSID, {WDE_TYPE_MAC_ADDR, "MobilityDomain"},
                              JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_NETWORK_SSID, {WDE_TYPE_LIST, "HaulType"},
                              JSON_TYPE_STR_ARRAY, SOURCE_WFA, NULL }

#if 0
SuiteSelector
#endif

//2_17 non-fit
//Network.DeviceList.
    ,{ WDE_OID_DEVICE, {WDE_TYPE_MAC_ADDR, "ID"},
                        JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_BASE64, "MultiAPCapabilities"},
                        JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_UNSIGNED_INTEGER, "NumberOfRadios"},
                        JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_BOOLEAN, "ReportUnsuccessfulAssociations"},
                        JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_UNSIGNED_INTEGER, "MaxReportingRate"},
                        JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_UNSIGNED_INTEGER, "APMetricsReportingInterval"},
                        JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_UNSIGNED_INTEGER, "AssociatedSTAReportingInterval"},
                        JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_STRING, "Manufacturer"},
                        JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_STRING, "SerialNumber"},
                        JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_STRING, "ManufacturerModel"},
                        JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_STRING, "SoftwareVersion"},
                        JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_STRING, "ExecutionEnv"},
                        JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_UNSIGNED_INTEGER, "MaxPrioritizationRules"},
                        JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_BOOLEAN, "PrioritizationSupport"},
                        JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_UNSIGNED_INTEGER, "MaxVIDs"},
                        JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_LIST, "LocalSteeringDisallowedSTAList"},
                        JSON_TYPE_STR_ARRAY, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_LIST, "BTMSteeringDisallowedSTAList"},
                        JSON_TYPE_STR_ARRAY, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_BOOLEAN, "ReportIndependentScans"},
                        JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_UNSIGNED_INTEGER, "MaxUnsuccessfulAssociationReportingRate"},
                        JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

// deprecated
//    ,{ WDE_OID_DEVICE, {WDE_TYPE_BOOLEAN, "STASteeringDisallowed"},
//                        JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_BOOLEAN, "STASteeringState"},
                        JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_BOOLEAN, "CoordinatedCACAllowed"},
                        JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_BOOLEAN, "TrafficSeparationAllowed"},
                        JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_BOOLEAN, "ServicePrioritizationAllowed"},
                        JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_STRING, "ControllerOperationMode"},
                        JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_MAC_ADDR,"BackhaulMACAddress"},
                        JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_MAC_ADDR,"BackhaulALID"},
                        JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_LIST,"BackhaulDownMACAddress"},
                        JSON_TYPE_STR_ARRAY, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_STRING,  "BackhaulMediaType"},
                        JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_UNSIGNED_INTEGER,  "BackhaulPHYRate"},
                        JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_BOOLEAN, "TrafficSeparationCapability"},
					    JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_BOOLEAN, "EasyConnectCapability"},
					    JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_UNSIGNED_INTEGER, "MaxNumMLDs"},
                        JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_UNSIGNED_INTEGER, "APMLDMaxLinks"},
                        JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_UNSIGNED_INTEGER, "bSTAMLDMaxLinks"},
					    JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEVICE, {WDE_TYPE_UNSIGNED_INTEGER, "TIDLinkMapping"},
					    JSON_TYPE_STRING, SOURCE_WFA, NULL }

#if 0
TestCapabilities
#endif

//2_17 checked
//Network.DeviceList.Default8021Q. 
    ,{ WDE_OID_DEF_8021Q, {WDE_TYPE_BOOLEAN, "Enable"},
                           JSON_TYPE_BOOLEAN, SOURCE_TR181, NULL }

    ,{ WDE_OID_DEF_8021Q, {WDE_TYPE_UNSIGNED_INTEGER, "PrimaryVID"},
                           JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_DEF_8021Q, {WDE_TYPE_UNSIGNED_INTEGER, "DefaultPCP"},
                           JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

//2_17 non-fit
//Network.DeviceList.SSIDtoVIDMapping.
    ,{ WDE_OID_SSID_VID_MAP, {WDE_TYPE_STRING, "SSID"},
                           JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_SSID_VID_MAP, {WDE_TYPE_UNSIGNED_INTEGER, "VID"},
                           JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.CACStatus.
    ,{ WDE_OID_CAC_STATUS, {WDE_TYPE_DATE_TIME, "TimeStamp"},
                            JSON_TYPE_STRING, SOURCE_WFA, NULL }
//2_17 checked
//Network.DeviceList.CACStatus.AvailableChannelList.
    ,{ WDE_OID_CAC_STATUS_AVAIL_CH, {WDE_TYPE_UNSIGNED_INTEGER, "OpClass"},
                                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAC_STATUS_AVAIL_CH, {WDE_TYPE_UNSIGNED_INTEGER, "Channel"},
                                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAC_STATUS_AVAIL_CH, {WDE_TYPE_UNSIGNED_INTEGER, "Minutes"},
                                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }
//2_17 checked
//Network.DeviceList.CACStatus.NonOccupancyChannelList.
    ,{ WDE_OID_CAC_STATUS_NON_OCCUPY_CH, {WDE_TYPE_UNSIGNED_INTEGER, "OpClass"},
                                          JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAC_STATUS_NON_OCCUPY_CH, {WDE_TYPE_UNSIGNED_INTEGER, "Channel"},
                                          JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAC_STATUS_NON_OCCUPY_CH, {WDE_TYPE_UNSIGNED_INTEGER, "Seconds"},
                                          JSON_TYPE_INTEGER, SOURCE_WFA, NULL }
//2_17 checked
//Network.DeviceList.CACStatus.ActiveChannelList.
    ,{ WDE_OID_CAC_STATUS_ACTIVE_CH, {WDE_TYPE_UNSIGNED_INTEGER, "OpClass"},
                                      JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAC_STATUS_ACTIVE_CH, {WDE_TYPE_UNSIGNED_INTEGER, "Channel"},
                                      JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAC_STATUS_ACTIVE_CH, {WDE_TYPE_UNSIGNED_INTEGER, "Countdown"},
                                      JSON_TYPE_INTEGER, SOURCE_WFA, NULL }
//2_17 checked
//Network.DeviceList.RadioList.
    ,{ WDE_OID_RADIO, {WDE_TYPE_BASE64, "ID"},
                       JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO, {WDE_TYPE_BOOLEAN, "Enabled"},
                       JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO, {WDE_TYPE_UNSIGNED_INTEGER, "Noise"},
                       JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO, {WDE_TYPE_UNSIGNED_INTEGER, "Utilization"},
                       JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO, {WDE_TYPE_UNSIGNED_INTEGER, "Transmit"},
                       JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO, {WDE_TYPE_UNSIGNED_INTEGER, "ReceiveSelf"},
                       JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO, {WDE_TYPE_UNSIGNED_INTEGER, "ReceiveOther"},
                       JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO, {WDE_TYPE_BOOLEAN, "TrafficSeparationCombinedFronthaul"},
                       JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO, {WDE_TYPE_BOOLEAN, "TrafficSeparationCombinedBackhaul"},
                       JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO, {WDE_TYPE_UNSIGNED_INTEGER, "SteeringPolicy"},
                       JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO, {WDE_TYPE_UNSIGNED_INTEGER, "ChannelUtilizationThreshold"},
                       JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO, {WDE_TYPE_UNSIGNED_INTEGER, "RCPISteeringThreshold"},
                       JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO, {WDE_TYPE_UNSIGNED_INTEGER, "STAReportingRCPIThreshold"},
                       JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO, {WDE_TYPE_UNSIGNED_INTEGER, "STAReportingRCPIHysteresisMarginOverride"},
                       JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO, {WDE_TYPE_UNSIGNED_INTEGER, "ChannelUtilizationReportingThreshold"},
                       JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO, {WDE_TYPE_BOOLEAN, "AssociatedSTATrafficStatsInclusionPolicy"},
                        JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO, {WDE_TYPE_BOOLEAN, "AssociatedSTALinkMetricsInclusionPolicy"},
                       JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO, {WDE_TYPE_STRING, "ChipsetVendor"},
                       JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO, {WDE_TYPE_UNSIGNED_INTEGER, "NumberOfBSS"},
                       JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO, {WDE_TYPE_BOOLEAN, "APMetricsWiFi6"},
                       JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO, {WDE_TYPE_UNSIGNED_INTEGER, "TransmitPowerLimit"},
                       JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.RadioList.Capabilities.
    ,{ WDE_OID_RADIO_CAP, {WDE_TYPE_BASE64, "HTCapabilities"},
                           JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO_CAP, {WDE_TYPE_BASE64, "VHTCapabilities"},
                           JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO_CAP, {WDE_TYPE_BOOLEAN, "MSCSCapability"},
                           JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO_CAP, {WDE_TYPE_BOOLEAN, "SCSCapability"},
                           JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO_CAP, {WDE_TYPE_BOOLEAN, "QoSMapCapability"},
                           JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO_CAP, {WDE_TYPE_BOOLEAN, "DSCPPolicyCapability"},
                           JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_RADIO_CAP, {WDE_TYPE_BOOLEAN, "SCSTrafficDescriptionCapability"},
                           JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.RadioList.Capabilities.WiFi6APRole.
    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_BOOLEAN, "HE160"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_BOOLEAN, "HE8080"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_BASE64, "MCSNSS"},
                                 JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_BOOLEAN, "SUBeamformer"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_BOOLEAN, "SUBeamformee"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_BOOLEAN, "MUBeamformer"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_BOOLEAN, "Beamformee80orLess"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_BOOLEAN, "BeamformeeAbove80"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_BOOLEAN, "ULMUMIMO"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_BOOLEAN, "ULOFDMA"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_BOOLEAN, "DLOFDMA"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_UNSIGNED_INTEGER, "MaxDLMUMIMO"},
                                 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_UNSIGNED_INTEGER, "MaxULMUMIMO"},
                                 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_UNSIGNED_INTEGER, "MaxDLOFDMA"},
                                 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_UNSIGNED_INTEGER, "MaxULOFDMA"},
                                 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_BOOLEAN, "RTS"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_BOOLEAN, "MURTS"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_BOOLEAN, "MultiBSSID"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_BOOLEAN, "MUEDCA"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_BOOLEAN, "TWTRequestor"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_BOOLEAN, "TWTResponder"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_BOOLEAN, "SpatialReuse"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6APROLE, {WDE_TYPE_BOOLEAN, "AnticipatedChannelUsage"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }
//2_17 checked
//Network.DeviceList.RadioList.Capabilities.WiFi7APRole.
    ,{ WDE_OID_CAP_WIFI7APROLE, {WDE_TYPE_BOOLEAN, "EMLMRSupport"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI7APROLE, {WDE_TYPE_BOOLEAN, "EMLSRSupport"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI7APROLE, {WDE_TYPE_BOOLEAN, "STRSupport"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI7APROLE, {WDE_TYPE_BOOLEAN, "NSTRSupport"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI7APROLE, {WDE_TYPE_BOOLEAN, "TIDLinkMapNegotiation"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.RadioList.Capabilities.WiFi7APRole.EMLMRFreqSeparation.
    ,{ WDE_OID_CAP_WIFI7APROLE_EMLMR_FS, {WDE_TYPE_BASE64, "RUID"},
                                          JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI7APROLE_EMLMR_FS, {WDE_TYPE_UNSIGNED_INTEGER, "FreqSeparation"},
                                          JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.RadioList.Capabilities.WiFi7APRole.EMLSRFreqSeparation.
    ,{ WDE_OID_CAP_WIFI7APROLE_EMLSR_FS, {WDE_TYPE_BASE64, "RUID"},
                                          JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI7APROLE_EMLSR_FS, {WDE_TYPE_UNSIGNED_INTEGER, "FreqSeparation"},
                                          JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.RadioList.Capabilities.WiFi7APRole.STRFreqSeparation.
    ,{ WDE_OID_CAP_WIFI7APROLE_STR_FS, {WDE_TYPE_BASE64, "RUID"},
                                        JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI7APROLE_STR_FS, {WDE_TYPE_UNSIGNED_INTEGER, "FreqSeparation"},
                                        JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.RadioList.Capabilities.WiFi7APRole.NSTRFreqSeparation.
    ,{ WDE_OID_CAP_WIFI7APROLE_NSTR_FS, {WDE_TYPE_BASE64, "RUID"},
                                         JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI7APROLE_NSTR_FS, {WDE_TYPE_UNSIGNED_INTEGER, "FreqSeparation"},
                                         JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.RadioList.Capabilities.WiFi6bSTARole.
    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_BOOLEAN, "HE160"},
                                   JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_BOOLEAN, "HE8080"},
                                   JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_BASE64, "MCSNSS"},
                                   JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_BOOLEAN, "SUBeamformer"},
                                   JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_BOOLEAN, "SUBeamformee"},
                                   JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_BOOLEAN, "MUBeamformer"},
                                   JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_BOOLEAN, "Beamformee80orLess"},
                                   JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_BOOLEAN, "BeamformeeAbove80"},
                                   JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_BOOLEAN, "ULMUMIMO"},
                                   JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_BOOLEAN, "ULOFDMA"},
                                   JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_BOOLEAN, "DLOFDMA"},
                                   JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_UNSIGNED_INTEGER, "MaxDLMUMIMO"},
                                   JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_UNSIGNED_INTEGER, "MaxULMUMIMO"},
                                   JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_UNSIGNED_INTEGER, "MaxDLOFDMA"},
                                   JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_UNSIGNED_INTEGER, "MaxULOFDMA"},
                                   JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_BOOLEAN, "RTS"},
                                   JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_BOOLEAN, "MURTS"},
                                   JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_BOOLEAN, "MultiBSSID"},
                                   JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_BOOLEAN, "MUEDCA"},
                                   JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_BOOLEAN, "TWTRequestor"},
                                   JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_BOOLEAN, "TWTResponder"},
                                   JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_BOOLEAN, "SpatialReuse"},
                                   JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI6bSTAROLE, {WDE_TYPE_BOOLEAN, "AnticipatedChannelUsage"},
                                   JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }
//2_17 checked
//Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.
    ,{ WDE_OID_CAP_WIFI7bSTAROLE, {WDE_TYPE_BOOLEAN, "EMLMRSupport"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI7bSTAROLE, {WDE_TYPE_BOOLEAN, "EMLSRSupport"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI7bSTAROLE, {WDE_TYPE_BOOLEAN, "STRSupport"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI7bSTAROLE, {WDE_TYPE_BOOLEAN, "NSTRSupport"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI7bSTAROLE, {WDE_TYPE_BOOLEAN, "TIDLinkMapNegotiation"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.EMLMRFreqSeparation.
    ,{ WDE_OID_CAP_WIFI7bSTAROLE_EMLMR_FS, {WDE_TYPE_BASE64, "RUID"},
                                            JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI7bSTAROLE_EMLMR_FS, {WDE_TYPE_UNSIGNED_INTEGER, "FreqSeparation"},
                                            JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.EMLSRFreqSeparation.
    ,{ WDE_OID_CAP_WIFI7bSTAROLE_EMLSR_FS, {WDE_TYPE_BASE64, "RUID"},
                                            JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI7bSTAROLE_EMLSR_FS, {WDE_TYPE_UNSIGNED_INTEGER, "FreqSeparation"},
                                            JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.STRFreqSeparation.
    ,{ WDE_OID_CAP_WIFI7bSTAROLE_STR_FS, {WDE_TYPE_BASE64, "RUID"},
                                          JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI7bSTAROLE_STR_FS, {WDE_TYPE_UNSIGNED_INTEGER, "FreqSeparation"},
                                          JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.RadioList.Capabilities.WiFi7bSTARole.NSTRFreqSeparation.
    ,{ WDE_OID_CAP_WIFI7bSTAROLE_NSTR_FS, {WDE_TYPE_BASE64, "RUID"},
                                           JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAP_WIFI7bSTAROLE_NSTR_FS, {WDE_TYPE_UNSIGNED_INTEGER, "FreqSeparation"},
                                           JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.RadioList.Capabilities.AKMFrontHaul.
    ,{ WDE_OID_AKM_FRONTHAUL, {WDE_TYPE_BASE64, "OUI"},
                               JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_AKM_FRONTHAUL, {WDE_TYPE_UNSIGNED_INTEGER, "Type"},
                               JSON_TYPE_INTEGER, SOURCE_WFA, NULL }
//2_17 checked
//Network.DeviceList.RadioList.Capabilities.AKMBackhaul.
    ,{ WDE_OID_AKM_BACKHAUL, {WDE_TYPE_BASE64, "OUI"},
                              JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_AKM_BACKHAUL, {WDE_TYPE_UNSIGNED_INTEGER, "Type"},
                              JSON_TYPE_INTEGER, SOURCE_WFA, NULL }
//2_17 checked
//Network.DeviceList.RadioList.Capabilities.OperatingClasses.
    ,{ WDE_OID_CAPABLE_OP_CLASS_PROFILE, {WDE_TYPE_UNSIGNED_INTEGER, "Class"},
                                          JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAPABLE_OP_CLASS_PROFILE, {WDE_TYPE_UNSIGNED_INTEGER, "MaxTxPower"},
                                          JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAPABLE_OP_CLASS_PROFILE, {WDE_TYPE_LIST, "NonOperable"},
                                          JSON_TYPE_INT_ARRAY, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAPABLE_OP_CLASS_PROFILE, {WDE_TYPE_UNSIGNED_INTEGER, "NumberOfNonOperChan"},
                                          JSON_TYPE_INTEGER, SOURCE_WFA, NULL }
	
//2_17 checked
//Network.DeviceList.RadioList.CACCapability.
    ,{ WDE_OID_CAC_CAP, {WDE_TYPE_UNSIGNED_INTEGER, "Method"},
                         JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAC_CAP, {WDE_TYPE_UNSIGNED_INTEGER, "NumberOfSeconds"},
                         JSON_TYPE_INTEGER, SOURCE_WFA, NULL }
//2_17 checked
//Network.DeviceList.RadioList.CACCapability.OpClassList.
    ,{ WDE_OID_CAC_CAP_OP_CLASS_CH, {WDE_TYPE_UNSIGNED_INTEGER, "OpClass"},
                                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_CAC_CAP_OP_CLASS_CH, {WDE_TYPE_LIST, "ChannelList"},
                                     JSON_TYPE_INT_ARRAY, SOURCE_WFA, NULL }
//2_17 checked
//Network.DeviceList.RadioList.ScanCapability.
    ,{ WDE_OID_SCAN_CAP, {WDE_TYPE_BOOLEAN, "OnBootOnly"},
                          JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_SCAN_CAP, {WDE_TYPE_UNSIGNED_INTEGER, "Impact"},
                          JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_SCAN_CAP, {WDE_TYPE_UNSIGNED_INTEGER, "MinimumInterval"},
                          JSON_TYPE_INTEGER, SOURCE_WFA, NULL }
//2_17 checked
//Network.DeviceList.RadioList.ScanCapability.OpClassList.
    ,{ WDE_OID_SCAN_CAP_OP_CLASS_CH, {WDE_TYPE_UNSIGNED_INTEGER, "OpClass"},
                                      JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_SCAN_CAP_OP_CLASS_CH, {WDE_TYPE_LIST, "ChannelList"},
                                      JSON_TYPE_INT_ARRAY, SOURCE_WFA, NULL }
//2_17 checked
//Network.DeviceList.RadioList.CurrentOperatingClasses.
    ,{ WDE_OID_CURR_OP_CLASS_PROFILE, {WDE_TYPE_UNSIGNED_INTEGER, "Class"},
                                       JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_CURR_OP_CLASS_PROFILE, {WDE_TYPE_UNSIGNED_INTEGER, "TxPower"},
                                       JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_CURR_OP_CLASS_PROFILE, {WDE_TYPE_UNSIGNED_INTEGER, "Channel"},
                                       JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_CURR_OP_CLASS_PROFILE, {WDE_TYPE_DATE_TIME, "TimeStamp"},
                                       JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_CURR_OP_CLASS_PROFILE, {WDE_TYPE_UNSIGNED_INTEGER, "TransmitPowerLimit"},
                                       JSON_TYPE_INTEGER, SOURCE_TR181, NULL }
//2_17 checked
//Network.DeviceList.RadioList.BackhaulSta.
    ,{ WDE_OID_BACKHAUL_STA, {WDE_TYPE_MAC_ADDR, "MACAddress"},
                              JSON_TYPE_STRING, SOURCE_WFA, NULL }
//2_17 checked
//Network.DeviceList.RadioList.ScanResultList.
    ,{ WDE_OID_SCAN_RESULT, {WDE_TYPE_DATE_TIME, "TimeStamp"},
                             JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_SCAN_RESULT, {WDE_TYPE_UNSIGNED_INTEGER, "AggregateScanDuration"},
                             JSON_TYPE_INTEGER, SOURCE_TR181, NULL }

    ,{ WDE_OID_SCAN_RESULT, {WDE_TYPE_BOOLEAN, "ScanType"},
                             WDE_TYPE_BOOLEAN, SOURCE_TR181, NULL }

    ,{ WDE_OID_SCAN_RESULT, {WDE_TYPE_UNSIGNED_INTEGER, "NumberOfOpClassScans"},
                             JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.RadioList.ScanResultList.OpClassScan.
    ,{ WDE_OID_SCAN_RESULT_OP_CLASS, {WDE_TYPE_UNSIGNED_INTEGER, "OperatingClass"},
                                      JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_SCAN_RESULT_OP_CLASS, {WDE_TYPE_UNSIGNED_INTEGER, "NumberOfChannelScans"},
                                      JSON_TYPE_INTEGER, SOURCE_WFA, NULL }
//2_17 checked
//Network.DeviceList.RadioList.ScanResultList.OpClassScan.ChannelScan
    ,{ WDE_OID_SCAN_RESULT_CH, {WDE_TYPE_UNSIGNED_INTEGER, "Channel"},
                                JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_SCAN_RESULT_CH, {WDE_TYPE_DATE_TIME, "TimeStamp"},
                                JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_SCAN_RESULT_CH, {WDE_TYPE_UNSIGNED_INTEGER, "Utilization"},
                                JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_SCAN_RESULT_CH, {WDE_TYPE_UNSIGNED_INTEGER, "Noise"},
                                JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_SCAN_RESULT_CH, {WDE_TYPE_UNSIGNED_INTEGER, "ScanStatus"},
                                JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_SCAN_RESULT_CH, {WDE_TYPE_INTEGER, "NumberOfNeighbors"},
                                JSON_TYPE_INTEGER, SOURCE_WFA, NULL }
//2_17 checked
//Network.DeviceList.RadioList.ScanResultList.OpClassScan.ChannelScan.NeighborBSS
    ,{ WDE_OID_SCAN_RESULT_NEIGHBOR, {WDE_TYPE_MAC_ADDR, "BSSID"},
                                      JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_SCAN_RESULT_NEIGHBOR, {WDE_TYPE_STRING, "SSID"},
                                      JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_SCAN_RESULT_NEIGHBOR, {WDE_TYPE_UNSIGNED_INTEGER, "SignalStrength"},
                                      JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_SCAN_RESULT_NEIGHBOR, {JSON_TYPE_STRING, "ChannelBandwidth"},
                                      JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_SCAN_RESULT_NEIGHBOR, {WDE_TYPE_UNSIGNED_INTEGER, "ChannelUtilization"},
                                      JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_SCAN_RESULT_NEIGHBOR, {WDE_TYPE_UNSIGNED_INTEGER, "StationCount"},
                                      JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_SCAN_RESULT_NEIGHBOR, {WDE_TYPE_MAC_ADDR, "MLDMACAddress"},
                                      JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_SCAN_RESULT_NEIGHBOR, {WDE_TYPE_MAC_ADDR, "ReportingBSSID"},
                                      JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_SCAN_RESULT_NEIGHBOR, {WDE_TYPE_BOOLEAN, "MultiBSSID"},
                                      JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_SCAN_RESULT_NEIGHBOR, {WDE_TYPE_BOOLEAN, "BSSLoadElementPresent"},
                                      JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_SCAN_RESULT_NEIGHBOR, {WDE_TYPE_UNSIGNED_INTEGER, "BSSColor"},
                                      JSON_TYPE_INTEGER, SOURCE_WFA, NULL }
//2_17 checked
//Network.DeviceList.RadioList.UnassociatedStaList.
    ,{ WDE_OID_UNASSOC_STA, {WDE_TYPE_STRING, "MACAddress"},
                             JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_UNASSOC_STA, {WDE_TYPE_UNSIGNED_INTEGER, "SignalStrength"},
                             JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_UNASSOC_STA, {WDE_TYPE_UNSIGNED_INTEGER, "OperatingClass"},
                             JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_UNASSOC_STA, {WDE_TYPE_UNSIGNED_INTEGER, "Channel"},
                             JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.IEEE1905Security.
    ,{ WDE_OID_IEEE1905_SECURITY, {WDE_TYPE_UNSIGNED_INTEGER, "OnboardingProtocol"},
                                   JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_IEEE1905_SECURITY, {WDE_TYPE_UNSIGNED_INTEGER, "IntegrityAlgorithm"},
                                   JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_IEEE1905_SECURITY, {WDE_TYPE_UNSIGNED_INTEGER, "EncryptionAlgorithm"},
                                   JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.WPS.
    ,{ WDE_OID_WPS, {WDE_TYPE_BOOLEAN, "Enabled"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_WPS, {WDE_TYPE_STRING, "Status"},
                         JSON_TYPE_STRING, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.APMLD.
    ,{ WDE_OID_APMLD, {WDE_TYPE_MAC_ADDR, "MLDMACAddress"},
    				 JSON_TYPE_STRING, SOURCE_WFA, NULL }
//2_17 checked
//Network.DeviceList.APMLD.APMLDConfig.
    ,{ WDE_OID_APMLD_CONF, {WDE_TYPE_BOOLEAN, "EMLMREnabled"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_CONF, {WDE_TYPE_BOOLEAN, "EMLSREnabled"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_CONF, {WDE_TYPE_BOOLEAN, "STREnabled"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_CONF, {WDE_TYPE_BOOLEAN, "NSTREnabled"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_CONF, {WDE_TYPE_BOOLEAN, "TIDLinkMapNegotiation"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }
//2_17 checked
//Network.DeviceList.APMLD.TIDLinkMap.
    ,{ WDE_OID_APMLD_TIDMAP, {WDE_TYPE_UNSIGNED_INTEGER, "TID"},
                             JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_TIDMAP, {WDE_TYPE_UNSIGNED_INTEGER, "LinkID"},
                             JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_TIDMAP, {WDE_TYPE_MAC_ADDR, "BSSID"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_TIDMAP, {WDE_TYPE_STRING, "Direction"},
                         JSON_TYPE_STRING, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.APMLD.AffiliatedAP.
    ,{ WDE_OID_APMLD_AFFAP, {WDE_TYPE_MAC_ADDR, "BSSID"},
                             JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_AFFAP, {WDE_TYPE_UNSIGNED_INTEGER, "LinkID"},
                             JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_AFFAP, {WDE_TYPE_STRING, "RUID"},
                             JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_AFFAP, {WDE_TYPE_UNSIGNED_INTEGER, "DisabledSubChannels"},
                             JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_AFFAP, {WDE_TYPE_UNSIGNED_INTEGER, "PacketsSent"},
                             JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_AFFAP, {WDE_TYPE_UNSIGNED_INTEGER, "PacketsReceived"},
                             JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_AFFAP, {WDE_TYPE_UNSIGNED_INTEGER, "UnicastBytesSent"},
                             JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_AFFAP, {WDE_TYPE_UNSIGNED_INTEGER, "UnicastBytesReceived"},
                             JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_AFFAP, {WDE_TYPE_UNSIGNED_INTEGER, "ErrorsSent"},
                             JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_AFFAP, {WDE_TYPE_UNSIGNED_INTEGER, "MulticastBytesSent"},
                             JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_AFFAP, {WDE_TYPE_UNSIGNED_INTEGER, "MulticastBytesReceived"},
                             JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_AFFAP, {WDE_TYPE_UNSIGNED_INTEGER, "BroadcastBytesSent"},
                             JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_AFFAP, {WDE_TYPE_UNSIGNED_INTEGER, "BroadcastBytesReceived"},
                             JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_AFFAP, {WDE_TYPE_BASE64, "EstServiceParametersBE"},
                             JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_AFFAP, {WDE_TYPE_BASE64, "EstServiceParametersBK"},
                             JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_AFFAP, {WDE_TYPE_BASE64, "EstServiceParametersVI"},
                             JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_APMLD_AFFAP, {WDE_TYPE_BASE64, "EstServiceParametersVO"},
                             JSON_TYPE_STRING, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.APMLD.STAMLD.
    ,{ WDE_OID_STAMLD, {WDE_TYPE_MAC_ADDR, "MLDMACAddress"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD, {WDE_TYPE_STRING, "Hostname"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD, {WDE_TYPE_STRING, "IPV4Address"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD, {WDE_TYPE_STRING, "IPV6Address"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD, {WDE_TYPE_BOOLEAN, "IsbSTA"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }
	
    ,{ WDE_OID_STAMLD, {WDE_TYPE_UNSIGNED_INTEGER, "LastConnectTime"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD, {WDE_TYPE_UNSIGNED_INTEGER, "BytesSent"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD, {WDE_TYPE_UNSIGNED_INTEGER, "BytesReceived"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD, {WDE_TYPE_UNSIGNED_INTEGER, "PacketsSent"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD, {WDE_TYPE_UNSIGNED_INTEGER, "PacketsReceived"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD, {WDE_TYPE_UNSIGNED_INTEGER, "ErrorsSent"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD, {WDE_TYPE_UNSIGNED_INTEGER, "ErrorsReceived"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD, {WDE_TYPE_UNSIGNED_INTEGER, "RetransCount"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

#if 0
    ,{ WDE_OID_STAMLD, {WDE_TYPE_UNSIGNED_INTEGER, "STATIDLinkMapNumberOfEntries"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD, {WDE_TYPE_UNSIGNED_INTEGER, "AffiliatedSTANumberOfEntries"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }
#endif

//2_17 checked
//Network.DeviceList.APMLD.STAMLD.WiFi7Capabilities.
    ,{ WDE_OID_STAMLD_WIFI7CAP, {WDE_TYPE_BOOLEAN, "EMLMRSupport"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_WIFI7CAP, {WDE_TYPE_BOOLEAN, "EMLSRSupport"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_WIFI7CAP, {WDE_TYPE_BOOLEAN, "STRSupport"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_WIFI7CAP, {WDE_TYPE_BOOLEAN, "NSTRSupport"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_WIFI7CAP, {WDE_TYPE_BOOLEAN, "TIDLinkMapNegotiation"},
                                 JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.APMLD.STAMLD.STAMLDConfig.
    ,{ WDE_OID_STAMLD_CONF, {WDE_TYPE_BOOLEAN, "EMLMREnabled"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_CONF, {WDE_TYPE_BOOLEAN, "EMLSREnabled"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_CONF, {WDE_TYPE_BOOLEAN, "STREnabled"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_CONF, {WDE_TYPE_BOOLEAN, "NSTREnabled"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_CONF, {WDE_TYPE_BOOLEAN, "TIDLinkMapNegotiation"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.APMLD.STAMLD.STATIDLinkMap.
    ,{ WDE_OID_STAMLD_TIDMAP, {WDE_TYPE_UNSIGNED_INTEGER, "TID"},
                             JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_TIDMAP, {WDE_TYPE_UNSIGNED_INTEGER, "LinkID"},
                             JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_TIDMAP, {WDE_TYPE_MAC_ADDR, "BSSID"},
                             JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_TIDMAP, {WDE_TYPE_STRING, "Direction"},
                             JSON_TYPE_STRING, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.APMLD.STAMLD.AffiliatedSTA.
    ,{ WDE_OID_STAMLD_AFFSTA, {WDE_TYPE_MAC_ADDR, "MACAddress"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_AFFSTA, {WDE_TYPE_MAC_ADDR, "BSSID"},
                             JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_AFFSTA, {WDE_TYPE_UNSIGNED_INTEGER, "BytesSent"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_AFFSTA, {WDE_TYPE_UNSIGNED_INTEGER, "BytesReceived"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_AFFSTA, {WDE_TYPE_UNSIGNED_INTEGER, "PacketsSent"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_AFFSTA, {WDE_TYPE_UNSIGNED_INTEGER, "PacketsReceived"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_AFFSTA, {WDE_TYPE_UNSIGNED_INTEGER, "ErrorsSent"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_AFFSTA, {WDE_TYPE_UNSIGNED_INTEGER, "SignalStrength"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_AFFSTA, {WDE_TYPE_UNSIGNED_INTEGER, "EstMACDataRateDownlink"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_AFFSTA, {WDE_TYPE_UNSIGNED_INTEGER, "EstMACDataRateUplink"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_AFFSTA, {WDE_TYPE_UNSIGNED_INTEGER, "LastDataDownlinkRate"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_AFFSTA, {WDE_TYPE_UNSIGNED_INTEGER, "LastDataUplinkRate"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_AFFSTA, {WDE_TYPE_UNSIGNED_INTEGER, "UtilizationReceive"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STAMLD_AFFSTA, {WDE_TYPE_UNSIGNED_INTEGER, "UtilizationTransmit"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.bSTAMLD.
    ,{ WDE_OID_bSTAMLD, {WDE_TYPE_MAC_ADDR, "MLDMACAddress"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_bSTAMLD, {WDE_TYPE_MAC_ADDR, "BSSID"},
                             JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_bSTAMLD, {WDE_TYPE_LIST, "AffiliatedbSTAList"},
                             JSON_TYPE_STR_ARRAY, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.bSTAMLD.bSTAMLDConfig.
    ,{ WDE_OID_bSTAMLD_CONF, {WDE_TYPE_BOOLEAN, "EMLMREnabled"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_bSTAMLD_CONF, {WDE_TYPE_BOOLEAN, "EMLSREnabled"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_bSTAMLD_CONF, {WDE_TYPE_BOOLEAN, "STREnabled"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_bSTAMLD_CONF, {WDE_TYPE_BOOLEAN, "NSTREnabled"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_bSTAMLD_CONF, {WDE_TYPE_BOOLEAN, "TIDLinkMapNegotiation"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

//2_17 non-fit
//Network.DeviceList.RadioList.BSSList.
    ,{ WDE_OID_BSS, {WDE_TYPE_MAC_ADDR, "BSSID"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_STRING, "SSID"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_BOOLEAN, "Enabled"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_UNSIGNED_INTEGER, "LastChange"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_DATE_TIME, "TimeStamp"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_UNSIGNED_INTEGER, "UnicastBytesSent"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_UNSIGNED_INTEGER, "UnicastBytesReceived"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_UNSIGNED_INTEGER, "MulticastBytesSent"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_UNSIGNED_INTEGER, "MulticastBytesReceived"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_UNSIGNED_INTEGER, "BroadcastBytesSent"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_UNSIGNED_INTEGER, "BroadcastBytesReceived"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_UNSIGNED_INTEGER, "ByteCounterUnits"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_BOOLEAN, "Profile1bSTAsDisallowed"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_BOOLEAN, "Profile2bSTAsDisallowed"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_UNSIGNED_INTEGER, "AssociationAllowanceStatus"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_BASE64, "EstServiceParametersBE"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_BASE64, "EstServiceParametersBK"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_BASE64, "EstServiceParametersVI"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_BASE64, "EstServiceParametersVO"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_BOOLEAN, "BackhaulUse"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_BOOLEAN, "FronthaulUse"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_BOOLEAN, "R1disallowed"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_BOOLEAN, "R2disallowed"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_BOOLEAN, "MultiBSSID"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_BOOLEAN, "TransmittedBSSID"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_LIST, "FronthaulAKMsAllowed"},
                     JSON_TYPE_STR_ARRAY, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_STRING, "FronthaulSuiteSelector"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_LIST, "BackhaulAKMsAllowed"},
                     JSON_TYPE_STR_ARRAY, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS, {WDE_TYPE_STRING, "BackhaulSuiteSelector"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

#if 0
BackhaulSuiteSelector
BasicDataTransmitRates
STANumberOfEntries
QMDescriptorNumberOfEntries
#endif
//2_17 checked
//Network.DeviceList.RadioList.BSSList.MUConfig.
    ,{ WDE_OID_BSS_MUCONF, {WDE_TYPE_BOOLEAN, "DLMUMIMOEnable"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUCONF, {WDE_TYPE_BOOLEAN, "DLOFDMAEnable"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUCONF, {WDE_TYPE_BOOLEAN, "ULMUMIMOEnable"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUCONF, {WDE_TYPE_BOOLEAN, "ULOFDMAEnable"},
                     JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }
//2_17 checked
//Network.DeviceList.RadioList.BSSList.MUStats.
    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "DLTotalPPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "DLHEPPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "DLMUPPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "DLOFDMAPPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }


    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "DLMUMIMOPPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "DLOFDMAMUMIMOPPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }


    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "ULTotalPPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "ULHEPPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "ULMUPPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }


    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "ULOFDMAPPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }


    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "ULMUMIMOPPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "ULOFDMAMUMIMOPPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "DLRU26PPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "DLRU52PPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "DLRU106PPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "DLRU242PPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "DLRU484PPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "DLRU996PPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "DLRU1992PPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "ULRU26PPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "ULRU52PPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "ULRU106PPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "ULRU242PPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "ULRU484PPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "ULRU996PPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_MUSTAT, {WDE_TYPE_UNSIGNED_INTEGER, "ULRU1992PPDUCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.RadioList.BSSList.ThroughputTestResult.
    ,{ WDE_OID_BSS_THPUT_RES, {WDE_TYPE_DATE_TIME, "TimeStamp"},
    				 JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_THPUT_RES, {WDE_TYPE_MAC_ADDR, "ClientMac"},
    				 JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_THPUT_RES, {WDE_TYPE_UNSIGNED_INTEGER, "VID"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_THPUT_RES, {WDE_TYPE_UNSIGNED_INTEGER, "WMMUP"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_THPUT_RES, {WDE_TYPE_UNSIGNED_INTEGER, "TestDuration"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_THPUT_RES, {WDE_TYPE_UNSIGNED_INTEGER, "TestLayer"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_THPUT_RES, {WDE_TYPE_STRING, "TestAlgorithm"},
    				 JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_THPUT_RES, {WDE_TYPE_UNSIGNED_INTEGER, "DownlinkSpeed"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_THPUT_RES, {WDE_TYPE_UNSIGNED_INTEGER, "UplinkSpeed"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.RadioList.BSSList.LatencyTestResult.
    ,{ WDE_OID_BSS_LAT_RES, {WDE_TYPE_DATE_TIME, "TimeStamp"},
    				 JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_LAT_RES, {WDE_TYPE_MAC_ADDR, "ClientMac"},
    				 JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_LAT_RES, {WDE_TYPE_UNSIGNED_INTEGER, "VID"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_LAT_RES, {WDE_TYPE_UNSIGNED_INTEGER, "WMMUP"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_LAT_RES, {WDE_TYPE_UNSIGNED_INTEGER, "DataBlockSize"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_LAT_RES, {WDE_TYPE_UNSIGNED_INTEGER, "TestLayer"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_LAT_RES, {WDE_TYPE_STRING, "TestAlgorithm"},
    				 JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_LAT_RES, {WDE_TYPE_UNSIGNED_INTEGER, "SuccessCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_LAT_RES, {WDE_TYPE_UNSIGNED_INTEGER, "LostCount"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_LAT_RES, {WDE_TYPE_UNSIGNED_INTEGER, "AverageResponseTime"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_LAT_RES, {WDE_TYPE_UNSIGNED_INTEGER, "MinimumResponseTime"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_BSS_LAT_RES, {WDE_TYPE_UNSIGNED_INTEGER, "MaximumResponseTime"},
    				 JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.RadioList.BSSList.STAList.
    ,{ WDE_OID_STA, {WDE_TYPE_MAC_ADDR, "MACAddress"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_DATE_TIME, "TimeStamp"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_BASE64, "ClientCapabilities"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }
	
    ,{ WDE_OID_STA, {WDE_TYPE_BASE64, "HTCapabilities"},
                           JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_BASE64, "VHTCapabilities"},
                           JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_UNSIGNED_INTEGER, "LastDataDownlinkRate"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_UNSIGNED_INTEGER, "LastDataUplinkRate"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_UNSIGNED_INTEGER, "UtilizationReceive"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_UNSIGNED_INTEGER, "UtilizationTransmit"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_UNSIGNED_INTEGER, "EstMACDataRateDownlink"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_UNSIGNED_INTEGER, "EstMACDataRateUplink"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_UNSIGNED_INTEGER, "SignalStrength"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_UNSIGNED_INTEGER, "LastConnectTime"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_UNSIGNED_INTEGER, "BytesSent"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_UNSIGNED_INTEGER, "BytesReceived"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_UNSIGNED_INTEGER, "PacketsSent"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_UNSIGNED_INTEGER, "PacketsReceived"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_UNSIGNED_INTEGER, "ErrorsSent"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_UNSIGNED_INTEGER, "ErrorsReceived"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_UNSIGNED_INTEGER, "RetransCount"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_LIST, "MeasurementReport"},
                     JSON_TYPE_STR_ARRAY, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_UNSIGNED_INTEGER, "NumberOfMeasureReports"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_STRING, "IPV4Address"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_STRING, "IPV6Address"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_STRING, "Hostname"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_STRING, "CellularDataPreference"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_UNSIGNED_INTEGER, "ReAssociationDelay"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_STRING, "SleepMode"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_STRING, "SecurityAssociation"},
                     JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA, {WDE_TYPE_UNSIGNED_INTEGER, "TIDQueueSizesNumberOfEntries"},
                     JSON_TYPE_INTEGER, SOURCE_WFA, NULL }
//2_17 checked
//Network.DeviceList.RadioList.BSSList.STAList.TIDQueueSizes.
    ,{ WDE_OID_TID_QUEUE, {WDE_TYPE_UNSIGNED_INTEGER, "TID"},
                           JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_TID_QUEUE, {WDE_TYPE_UNSIGNED_INTEGER, "Size"},
                           JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

//Network.DeviceList.RadioList.BSSList.STAList.WiFi6Capabilities.
    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_BOOLEAN, "HE160"},
                              JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_BOOLEAN, "HE8080"},
                              JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_BASE64, "MCSNSS"},
                              JSON_TYPE_STRING, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_BOOLEAN, "SUBeamformer"},
                              JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_BOOLEAN, "SUBeamformee"},
                              JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_BOOLEAN, "MUBeamformer"},
                              JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_BOOLEAN, "Beamformee80orLess"},
                              JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_BOOLEAN, "BeamformeeAbove80"},
                              JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_BOOLEAN, "ULMUMIMO"},
                              JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_BOOLEAN, "ULOFDMA"},
                              JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_BOOLEAN, "DLOFDMA"},
                              JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_UNSIGNED_INTEGER, "MaxDLMUMIMO"},
                              JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_UNSIGNED_INTEGER, "MaxULMUMIMO"},
                              JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_UNSIGNED_INTEGER, "MaxDLOFDMA"},
                              JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_UNSIGNED_INTEGER, "MaxULOFDMA"},
                              JSON_TYPE_INTEGER, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_BOOLEAN, "RTS"},
                              JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_BOOLEAN, "MURTS"},
                              JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_BOOLEAN, "MultiBSSID"},
                              JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_BOOLEAN, "MUEDCA"},
                              JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_BOOLEAN, "TWTRequestor"},
                              JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_BOOLEAN, "TWTResponder"},
                              JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_BOOLEAN, "SpatialReuse"},
                              JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

    ,{ WDE_OID_STA_WIFI6CAP, {WDE_TYPE_BOOLEAN, "AnticipatedChannelUsage"},
                              JSON_TYPE_BOOLEAN, SOURCE_WFA, NULL }

//2_17 checked
//Network.DeviceList.MultiAPDevice. 
    ,{ WDE_OID_MULTIAP_DEVICE, {WDE_TYPE_DATE_TIME, "LastContactTime"},
                                JSON_TYPE_STRING, SOURCE_TR181, NULL }

    ,{ WDE_OID_MULTIAP_DEVICE, {WDE_TYPE_STRING, "EasyMeshControllerOperationMode"},
                                JSON_TYPE_STRING, SOURCE_TR181, NULL }

    ,{ WDE_OID_MULTIAP_DEVICE, {WDE_TYPE_STRING, "EasyMeshAgentOperationMode"},
                                JSON_TYPE_STRING, SOURCE_TR181, NULL }

//Network.DeviceList.MultiAPDevice.Backhaul 
    ,{ WDE_OID_MULTIAP_DEV_BH, {WDE_TYPE_STRING, "LinkType"},
                     JSON_TYPE_STRING, SOURCE_TR181, NULL }

    ,{ WDE_OID_MULTIAP_DEV_BH, {WDE_TYPE_MAC_ADDR, "BackhaulMACAddress"},
                     JSON_TYPE_STRING, SOURCE_TR181, NULL }

    ,{ WDE_OID_MULTIAP_DEV_BH, {WDE_TYPE_MAC_ADDR, "BackhaulDeviceID"},
                     JSON_TYPE_STRING, SOURCE_TR181, NULL }

    ,{ WDE_OID_MULTIAP_DEV_BH, {WDE_TYPE_MAC_ADDR, "MACAddress"},
                     JSON_TYPE_STRING, SOURCE_TR181, NULL }

    ,{ WDE_OID_MULTIAP_DEV_BH, {WDE_TYPE_UNSIGNED_INTEGER, "CurrentOperatingClassProfileNumberOfEntries"},
                     JSON_TYPE_INTEGER, SOURCE_TR181, NULL }

//Network.DeviceList.MultiAPDevice.Backhaul.CurrentOperatingClassProfile.{i}.
    ,{ WDE_OID_MULTIAP_DEV_BH_CUR_OPCLASS, {WDE_TYPE_UNSIGNED_INTEGER, "Class"},
                     JSON_TYPE_INTEGER, SOURCE_TR181, NULL }

    ,{ WDE_OID_MULTIAP_DEV_BH_CUR_OPCLASS, {WDE_TYPE_UNSIGNED_INTEGER, "TxPower"},
                     JSON_TYPE_INTEGER, SOURCE_TR181, NULL }

    ,{ WDE_OID_MULTIAP_DEV_BH_CUR_OPCLASS, {WDE_TYPE_UNSIGNED_INTEGER, "Channel"},
                     JSON_TYPE_INTEGER, SOURCE_TR181, NULL }

    ,{ WDE_OID_MULTIAP_DEV_BH_CUR_OPCLASS, {WDE_TYPE_DATE_TIME, "TimeStamp"},
                     JSON_TYPE_STRING, SOURCE_TR181, NULL }

//Network.DeviceList.MultiAPDevice.Backhaul.Stats
    ,{ WDE_OID_MULTIAP_DEV_BH_STATS, {WDE_TYPE_UNSIGNED_INTEGER, "BytesSent"},
                     JSON_TYPE_INTEGER, SOURCE_TR181, NULL }

    ,{ WDE_OID_MULTIAP_DEV_BH_STATS, {WDE_TYPE_UNSIGNED_INTEGER, "BytesReceived"},
                     JSON_TYPE_INTEGER, SOURCE_TR181, NULL }

    ,{ WDE_OID_MULTIAP_DEV_BH_STATS, {WDE_TYPE_UNSIGNED_INTEGER, "PacketsSent"},
                     JSON_TYPE_INTEGER, SOURCE_TR181, NULL }

    ,{ WDE_OID_MULTIAP_DEV_BH_STATS, {WDE_TYPE_UNSIGNED_INTEGER, "PacketsReceived"},
                     JSON_TYPE_INTEGER, SOURCE_TR181, NULL }

    ,{ WDE_OID_MULTIAP_DEV_BH_STATS, {WDE_TYPE_UNSIGNED_INTEGER, "ErrorsSent"},
                     JSON_TYPE_INTEGER, SOURCE_TR181, NULL }

    ,{ WDE_OID_MULTIAP_DEV_BH_STATS, {WDE_TYPE_UNSIGNED_INTEGER, "ErrorsReceived"},
                     JSON_TYPE_INTEGER, SOURCE_TR181, NULL }

    ,{ WDE_OID_MULTIAP_DEV_BH_STATS, {WDE_TYPE_UNSIGNED_INTEGER, "LinkUtilization"},
                     JSON_TYPE_INTEGER, SOURCE_TR181, NULL }

    ,{ WDE_OID_MULTIAP_DEV_BH_STATS, {WDE_TYPE_UNSIGNED_INTEGER, "SignalStrength"},
                     JSON_TYPE_INTEGER, SOURCE_TR181, NULL }

    ,{ WDE_OID_MULTIAP_DEV_BH_STATS, {WDE_TYPE_UNSIGNED_INTEGER, "LastDataDownlinkRate"},
                     JSON_TYPE_INTEGER, SOURCE_TR181, NULL }

    ,{ WDE_OID_MULTIAP_DEV_BH_STATS, {WDE_TYPE_UNSIGNED_INTEGER, "LastDataUplinkRate"},
                     JSON_TYPE_INTEGER, SOURCE_TR181, NULL }

    ,{ WDE_OID_MULTIAP_DEV_BH_STATS, {WDE_TYPE_DATE_TIME, "TimeStamp"},
                     JSON_TYPE_STRING, SOURCE_TR181, NULL }

//Last
    ,{ WDE_OID_MAX, {WDE_TYPE_MAX, NULL},
                     JSON_TYPE_MAX, SOURCE_WFA, NULL }
};

/* the ordering of below entries should be the same as the WDE_ObjectID enumeration */
obj_desc* wde_objptr_table[WDE_OID_MAX+1] = {NULL};

obj_desc wde_obj_table[WDE_OID_MAX+1] =
{// <flag>              <parent OID>            <OID>                               <name>                          <numOfEntries_name>
     { FLAG_OBJ_SINGLE, -1,                     WDE_OID_NETWORK,                    "wfa-dataelements:Network",     SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_NETWORK,        WDE_OID_DEVICE,                     "DeviceList",                   SOURCE_WFA, "NumberOfDevices"}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_DEVICE,         WDE_OID_RADIO,                      "RadioList",                    SOURCE_WFA, "NumberOfRadios"}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_RADIO,          WDE_OID_BSS,                        "BSSList",                      SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_BSS,            WDE_OID_STA,                        "STAList",                      SOURCE_WFA, "NumberOfSTA"}
    ,{ FLAG_OBJ_SINGLE, WDE_OID_RADIO,          WDE_OID_SCAN_CAP,                   "ScanCapability",               SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_SCAN_CAP,       WDE_OID_SCAN_CAP_OP_CLASS_CH,       "OpClassList",                  SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_SINGLE, WDE_OID_RADIO,          WDE_OID_RADIO_CAP,                  "Capabilities",                 SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_SINGLE, WDE_OID_RADIO_CAP,      WDE_OID_CAP_WIFI6APROLE,            "WiFi6APRole",                  SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_SINGLE, WDE_OID_RADIO_CAP,      WDE_OID_CAP_WIFI6bSTAROLE,          "WiFi6bSTARole",                SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_RADIO_CAP,      WDE_OID_AKM_FRONTHAUL,              "AKMFrontHaul",                 SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_RADIO_CAP,      WDE_OID_AKM_BACKHAUL,               "AKMBackhaul",                  SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_RADIO,          WDE_OID_CAC_CAP,                    "CACCapability",                SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_CAC_CAP,        WDE_OID_CAC_CAP_OP_CLASS_CH,        "OpClassList",                  SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_SINGLE, WDE_OID_DEVICE,         WDE_OID_DEF_8021Q,                  "Default8021Q",                 SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_DEVICE,         WDE_OID_SSID_VID_MAP,               "SSIDtoVIDMapping",             SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_SINGLE, WDE_OID_DEVICE,         WDE_OID_CAC_STATUS,                 "CACStatus",                    SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_CAC_STATUS,     WDE_OID_CAC_STATUS_AVAIL_CH,        "AvailableChannelList",         SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_CAC_STATUS,     WDE_OID_CAC_STATUS_NON_OCCUPY_CH,   "NonOccupancyChannelList",      SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_CAC_STATUS,     WDE_OID_CAC_STATUS_ACTIVE_CH,       "ActiveChannelList",            SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_RADIO,          WDE_OID_CURR_OP_CLASS_PROFILE,      "CurrentOperatingClasses",      SOURCE_WFA, "NumberOfCurrOpClass"}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_RADIO_CAP,      WDE_OID_CAPABLE_OP_CLASS_PROFILE,   "OperatingClasses",             SOURCE_WFA, "NumberOfOpClass"}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_NETWORK,        WDE_OID_NETWORK_SSID,               "NetworkSSIDList",              SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_SINGLE, WDE_OID_RADIO,          WDE_OID_BACKHAUL_STA,               "BackhaulSta",                  SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_STA,            WDE_OID_TID_QUEUE,                  "TIDQueueSizes",                SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_SINGLE, WDE_OID_STA,            WDE_OID_STA_WIFI6CAP,               "WiFi6Capabilities",            SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_SINGLE, WDE_OID_RADIO,          WDE_OID_SCAN_RESULT,                "ScanResultList",               SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_SCAN_RESULT,    WDE_OID_SCAN_RESULT_OP_CLASS,       "OpClassScanList",              SOURCE_WFA, "NumberOfOpClassScans"}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_SCAN_RESULT_OP_CLASS,   WDE_OID_SCAN_RESULT_CH,     "ChannelScanList",              SOURCE_WFA, "NumberOfChannelScans"}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_SCAN_RESULT_CH,         WDE_OID_SCAN_RESULT_NEIGHBOR,   "NeighborList",             SOURCE_WFA, "NumberOfNeighbors"}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_RADIO,          WDE_OID_UNASSOC_STA,                "UnassociatedStaList",          SOURCE_WFA, "NumberOfUnassocSta"}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_DEVICE,         WDE_OID_IEEE1905_SECURITY,          "IEEE1905Security",             SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_SINGLE, WDE_OID_DEVICE,         WDE_OID_WPS,                        "WPS",                          SOURCE_WFA, NULL}

    ,{ FLAG_OBJ_ARRAY,  WDE_OID_NETWORK,        WDE_OID_PREF_BACKHAUL,              "PreferredBackhauls",           SOURCE_WFA, NULL}	
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_NETWORK,        WDE_OID_STABLK,                     "STABlock",                     SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_STABLK,         WDE_OID_STABLK_SCHED,               "Schedule",                     SOURCE_WFA, NULL}

    ,{ FLAG_OBJ_SINGLE, WDE_OID_RADIO_CAP,      WDE_OID_CAP_WIFI7APROLE,            "WiFi7APRole",                  SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_CAP_WIFI7APROLE,WDE_OID_CAP_WIFI7APROLE_EMLMR_FS,   "EMLMRFreqSeparation",          SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_CAP_WIFI7APROLE,WDE_OID_CAP_WIFI7APROLE_EMLSR_FS,   "EMLSRFreqSeparation",          SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_CAP_WIFI7APROLE,WDE_OID_CAP_WIFI7APROLE_STR_FS,     "STRFreqSeparation",            SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_CAP_WIFI7APROLE,WDE_OID_CAP_WIFI7APROLE_NSTR_FS,    "NSTRFreqSeparation",           SOURCE_WFA, NULL}

    ,{ FLAG_OBJ_SINGLE, WDE_OID_RADIO_CAP,      WDE_OID_CAP_WIFI7bSTAROLE,           "WiFi7bSTARole",               SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_CAP_WIFI7bSTAROLE,WDE_OID_CAP_WIFI7bSTAROLE_EMLMR_FS,"EMLMRFreqSeparation",         SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_CAP_WIFI7bSTAROLE,WDE_OID_CAP_WIFI7bSTAROLE_EMLSR_FS,"EMLSRFreqSeparation",         SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_CAP_WIFI7bSTAROLE,WDE_OID_CAP_WIFI7bSTAROLE_STR_FS,  "STRFreqSeparation",           SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,  WDE_OID_CAP_WIFI7bSTAROLE,WDE_OID_CAP_WIFI7bSTAROLE_NSTR_FS, "NSTRFreqSeparation",          SOURCE_WFA, NULL}

    ,{ FLAG_OBJ_SINGLE,  WDE_OID_BSS,           WDE_OID_BSS_MUCONF,                 "MUConfig",                     SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_SINGLE,  WDE_OID_BSS,           WDE_OID_BSS_MUSTAT,                 "MUStats",                      SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_SINGLE,  WDE_OID_BSS,           WDE_OID_BSS_THPUT_RES,              "ThroughputTestResult",         SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_SINGLE,  WDE_OID_BSS,           WDE_OID_BSS_LAT_RES,                "LatencyTestResult",            SOURCE_WFA, NULL}

    ,{ FLAG_OBJ_ARRAY,   WDE_OID_DEVICE,        WDE_OID_APMLD,                      "APMLD",                        SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_SINGLE,  WDE_OID_APMLD,         WDE_OID_APMLD_CONF,                 "APMLDConfig",                  SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,   WDE_OID_APMLD,         WDE_OID_APMLD_TIDMAP,               "TIDLinkMap",                   SOURCE_WFA, NULL}	
    ,{ FLAG_OBJ_ARRAY,   WDE_OID_APMLD,         WDE_OID_APMLD_AFFAP,                "AffiliatedAP",                 SOURCE_WFA, NULL}

    ,{ FLAG_OBJ_ARRAY,   WDE_OID_APMLD,         WDE_OID_STAMLD,                     "STAMLD",                       SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_SINGLE,  WDE_OID_STAMLD,        WDE_OID_STAMLD_CONF,                "STAMLDConfig",                 SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_SINGLE,  WDE_OID_STAMLD,        WDE_OID_STAMLD_WIFI7CAP,            "WiFi7Capabilities",            SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_ARRAY,   WDE_OID_STAMLD,        WDE_OID_STAMLD_TIDMAP,              "STATIDLinkMap",                SOURCE_WFA, NULL}	
    ,{ FLAG_OBJ_ARRAY,   WDE_OID_STAMLD,        WDE_OID_STAMLD_AFFSTA,              "AffiliatedSTA",                SOURCE_WFA, NULL}	

    ,{ FLAG_OBJ_SINGLE,  WDE_OID_DEVICE,        WDE_OID_bSTAMLD,                    "bSTAMLD",                      SOURCE_WFA, NULL}
    ,{ FLAG_OBJ_SINGLE,  WDE_OID_DEVICE,        WDE_OID_bSTAMLD_CONF,               "bSTAMLDConfig",                SOURCE_WFA, NULL}

    ,{ FLAG_OBJ_SINGLE,  WDE_OID_DEVICE,        WDE_OID_MULTIAP_DEVICE,             "MultiAPDevice",                SOURCE_TR181, NULL} 
    ,{ FLAG_OBJ_SINGLE,  WDE_OID_MULTIAP_DEVICE, WDE_OID_MULTIAP_DEV_BH,            "Backhaul",                     SOURCE_TR181, NULL} 
    ,{ FLAG_OBJ_SINGLE,  WDE_OID_MULTIAP_DEV_BH, WDE_OID_MULTIAP_DEV_BH_STATS,      "Stats",                        SOURCE_TR181, NULL} 
    ,{ FLAG_OBJ_ARRAY,   WDE_OID_MULTIAP_DEV_BH, WDE_OID_MULTIAP_DEV_BH_CUR_OPCLASS,"CurrentOperatingClassProfile", SOURCE_TR181, "CurrentOperatingClassProfileNumberOfEntries"}

    ,{ -1,               WDE_OID_MAX,           WDE_OID_MAX,                        "",                             0, NULL}
};

/* This is a table that describes the mapping of I5 instances and WDE objects.
  * We update the DM by each type and follow the top-down sequence to create JSON object for the corresponding WDE objects.
  * (It implies that a WDE object has to come after its parent object)
  */
i5Inst_wdeObj_entry i5Inst_wdeObj_map_table[] =
{
//
     { INSTANCE_NETWORK,    WDE_OID_NETWORK,                NULL }
    ,{ INSTANCE_NETWORK,    WDE_OID_NETWORK_SSID,           wbd_dataelms_i5dm_traverse_client_bssinfo_list }
//
    ,{ INSTANCE_DEVICE,     WDE_OID_DEVICE,                 NULL }
    ,{ INSTANCE_DEVICE,     WDE_OID_DEF_8021Q,              NULL }
    ,{ INSTANCE_DEVICE,     WDE_OID_SSID_VID_MAP,           wbd_dataelms_i5dm_traverse_ts_policy_list }
    ,{ INSTANCE_DEVICE,     WDE_OID_CAC_STATUS,             NULL }
    ,{ INSTANCE_DEVICE,     WDE_OID_CAC_STATUS_AVAIL_CH,    wbd_dataelms_i5dm_traverse_cac_active_info }
    ,{ INSTANCE_DEVICE,     WDE_OID_CAC_STATUS_NON_OCCUPY_CH,   wbd_dataelms_i5dm_traverse_cac_inactive_info }
    ,{ INSTANCE_DEVICE,     WDE_OID_CAC_STATUS_ACTIVE_CH,   wbd_dataelms_i5dm_traverse_cac_ongoing_info }
    ,{ INSTANCE_DEVICE,     WDE_OID_IEEE1905_SECURITY,      wbd_dataelms_i5dm_traverse_ieee1905_sec_info }
    ,{ INSTANCE_DEVICE,     WDE_OID_MULTIAP_DEVICE,         NULL }

#if 1
    ,{ INSTANCE_DEVICE,     WDE_OID_MULTIAP_DEV_BH,         wbd_dataelms_i5dm_traverse_multiap_backhaul }
//    ,{ INSTANCE_DEVICE,     WDE_OID_MULTIAP_DEV_BH_CUR_OPCLASS,         NULL }
//    ,{ INSTANCE_DEVICE,     WDE_OID_MULTIAP_DEV_BH_STATS,         NULL }
#endif
	
    ,{ INSTANCE_DEVICE,     WDE_OID_bSTAMLD,                wbd_dataelms_i5dm_traverse_bstamld }
#if 0 // Not supported yet
    ,{ INSTANCE_DEVICE,     WDE_OID_WPS,                    NULL }
    ,{ INSTANCE_DEVICE,     WDE_OID_PREF_BACKHAUL,          NULL }
    ,{ INSTANCE_DEVICE,     WDE_OID_STABLK,                 NULL }
    ,{ INSTANCE_DEVICE,     WDE_OID_STABLK_SCHED,           NULL }
#endif
//
    ,{ INSTANCE_INTERFACE,  WDE_OID_RADIO,                  NULL }
    ,{ INSTANCE_INTERFACE,  WDE_OID_SCAN_CAP,               NULL }
    ,{ INSTANCE_INTERFACE,  WDE_OID_SCAN_CAP_OP_CLASS_CH,   wbd_dataelms_i5dm_traverse_ch_scan_caps }
    ,{ INSTANCE_INTERFACE,  WDE_OID_RADIO_CAP,              NULL }
    ,{ INSTANCE_INTERFACE,  WDE_OID_CAP_WIFI6APROLE,        NULL }
    ,{ INSTANCE_INTERFACE,  WDE_OID_CAP_WIFI6bSTAROLE,      NULL }
    ,{ INSTANCE_INTERFACE,  WDE_OID_AKM_FRONTHAUL,          wbd_dataelms_i5dm_traverse_fh_akm_suites }
    ,{ INSTANCE_INTERFACE,  WDE_OID_AKM_BACKHAUL,           wbd_dataelms_i5dm_traverse_bh_akm_suites }
    ,{ INSTANCE_INTERFACE,  WDE_OID_CAC_CAP,                wbd_dataelms_i5dm_traverse_cac_cap }
    //,{ INSTANCE_INTERFACE,    WDE_OID_CAC_CAP_OP_CLASS_CH, NULL }
    ,{ INSTANCE_INTERFACE,  WDE_OID_CAPABLE_OP_CLASS_PROFILE,   wbd_dataelms_i5dm_traverse_radioCaps }
    ,{ INSTANCE_INTERFACE,  WDE_OID_CURR_OP_CLASS_PROFILE,  NULL }
    ,{ INSTANCE_INTERFACE,  WDE_OID_BACKHAUL_STA,           wbd_dataelms_i5dm_traverse_bSTA_mac }
    ,{ INSTANCE_INTERFACE,  WDE_OID_SCAN_RESULT,            wbd_dataelms_i5dm_traverse_scan_result }
    //,{ INSTANCE_INTERFACE,    WDE_OID_SCAN_RESULT_OP_CLASS,   NULL }
    //,{ INSTANCE_INTERFACE,    WDE_OID_SCAN_RESULT_CH,         NULL }
    //,{ INSTANCE_INTERFACE,    WDE_OID_SCAN_RESULT_NEIGHBOR,   NULL }
    ,{ INSTANCE_INTERFACE,  WDE_OID_UNASSOC_STA,            wbd_dataelms_i5dm_traverse_monitorlist }

    ,{ INSTANCE_INTERFACE,  WDE_OID_CAP_WIFI7APROLE,           NULL }
    ,{ INSTANCE_INTERFACE,  WDE_OID_CAP_WIFI7APROLE_EMLMR_FS,  wbd_dataelms_i5dm_traverse_freq_sepa_list }
    ,{ INSTANCE_INTERFACE,  WDE_OID_CAP_WIFI7APROLE_EMLSR_FS,  wbd_dataelms_i5dm_traverse_freq_sepa_list }
    ,{ INSTANCE_INTERFACE,  WDE_OID_CAP_WIFI7APROLE_STR_FS,    wbd_dataelms_i5dm_traverse_freq_sepa_list }
    ,{ INSTANCE_INTERFACE,  WDE_OID_CAP_WIFI7APROLE_NSTR_FS,   wbd_dataelms_i5dm_traverse_freq_sepa_list }
    ,{ INSTANCE_INTERFACE,  WDE_OID_CAP_WIFI7bSTAROLE,         NULL }
    ,{ INSTANCE_INTERFACE,  WDE_OID_CAP_WIFI7bSTAROLE_EMLMR_FS,wbd_dataelms_i5dm_traverse_freq_sepa_list }
    ,{ INSTANCE_INTERFACE,  WDE_OID_CAP_WIFI7bSTAROLE_EMLSR_FS,wbd_dataelms_i5dm_traverse_freq_sepa_list }
    ,{ INSTANCE_INTERFACE,  WDE_OID_CAP_WIFI7bSTAROLE_STR_FS,  wbd_dataelms_i5dm_traverse_freq_sepa_list }
    ,{ INSTANCE_INTERFACE,  WDE_OID_CAP_WIFI7bSTAROLE_NSTR_FS, wbd_dataelms_i5dm_traverse_freq_sepa_list }
//
    ,{ INSTANCE_BSS,        WDE_OID_BSS,                    NULL }
    ,{ INSTANCE_BSS,		WDE_OID_APMLD,					wbd_dataelms_i5dm_traverse_APMLD }
#if 0 // Not supported yet
    ,{ INSTANCE_BSS,        WDE_OID_BSS_MUCONF,             NULL }
    ,{ INSTANCE_BSS,        WDE_OID_BSS_MUSTAT,             NULL }	
    ,{ INSTANCE_BSS,        WDE_OID_BSS_THPUT_RES,          NULL }	
    ,{ INSTANCE_BSS,        WDE_OID_BSS_LAT_RES,            NULL }		
#endif
//
    ,{ INSTANCE_STATION,    WDE_OID_STA,                    NULL }
    ,{ INSTANCE_STATION,    WDE_OID_STA_WIFI6CAP,           wbd_dataelms_i5dm_traverse_sta_wifi6cap }
    ,{ INSTANCE_STATION,    WDE_OID_TID_QUEUE,              wbd_dataelms_i5dm_traverse_wifi6_sta_status }
    ,{ INSTANCE_STATION,    WDE_OID_STAMLD,                 wbd_dataelms_i5dm_traverse_STAMLD }	

    ,{ INSTANCE_TYPE_MAX,   WDE_OID_MAX,                    NULL }
};

