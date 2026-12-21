/*****************************************************************************
 *
 *  Copyright (c) 2022  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard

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
*********************************************************************/

#include "datafill_meta_field_names.h"

const char* top_jnames[TOPMETA_DFIDX_MAX] = {
	"identification"
	,"lines"
	,"logs"
    ,"bondingGroup"
    ,"misc"
};

const char* logs_dfnames[] = {
    "name"
    ,"time"
    ,"size"
    ,"dataB64"
};

const char* misc_dfnames[] = {
    "urlMLService"
    ,"urlRestMLService"
    ,"dbQueueSizeMLService"
};

const char* identification_dfnames[IDENT_DFIDX_MAX] = {
		"deviceType"
		,"fwVersion"
		,"chipset"
		,"board"
		,"serialNumber"
		,"numberOfLines"
		,"firstLine"
		,"numberOfBondingGroups"
		,"vectoring"
};

const char* fwInfo_dfnames[FWINFO_DFIDX_MAX] = {
	"phy"
	,"drv"
};

const char* bondinggroup_dfnames[BGROUP_DFIDX_MAX] = {
    "groupNumber"
    ,"linesInGroup"
    ,"lines"
    ,"aggrRateDs"
    ,"aggrRateUs"
};

const char* lines_dfnames[LINES_DFIDX_MAX] = {
	"number"
	,"lineState"
	,"framing"
	,"inventory"
	,"lineCounters"
	,"atmIndicators"
	,"atmCounters"
	,"failIndicators"
	,"intervalCounters"
	,"testParameters"
	,"afe"
	,"diagnostics"
};

const char* lineState_dfnames[LINESTATE_DFIDX_MAX] = {
	"state"
	,"uptimeInSec"
	,"operationMode"
	,"profile"
	,"annex"
	,"linkPowerState"
	,"actVectorMode"
	,"tpsTcEncapsulation"
	,"direction"
};

const char* testParameters_dfnames[TESTPARAMETERS_DFIDX_MAX] = {
	"bandSize"
	,"band"
	,"dir"
};

const char* dirData_dfnames[DIRDATA_DFIDX_MAX] = {
	"us"
	,"ds"
};

const char* testParam_dfnames[TESTPARAM_DFIDX_MAX] = {
	"snr"
    ,"snrMin"
    ,"snrMax"
	,"snrm"
    ,"snrmMin"
    ,"snrmMax"
	,"bi"
	,"gi"
	,"qln"
	,"hlog"
	,"qlnCm"
	,"hlin"
	,"uer"
	,"uerCm"
	,"tclEstimate"
	,"lpSeltResults"
	,"inm"
	,"dta"
};

const char* diagnostics_dfnames[DIAGNOSTICS_DFIDX_MAX] = {
	"plcDetected"
	,"healthScore"
	,"impairmentType"
	,"rfiBands"
	,"rfiPeaks"
	,"mrefPsd"
	,"chanDiscDsPsd"
	,"g994RcvCLMsg"
	,"agc"
	,"msgRta"
};
