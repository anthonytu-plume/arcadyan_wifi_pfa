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

#ifndef __DATAFILL_META_FIELD_NAMES_H__
#define __DATAFILL_META_FIELD_NAMES_H__

/************************
   "xdsl/" field names
 */
enum {
	TOPMETA_DFIDX_identification =0
	,TOPMETA_DFIDX_lines
	,TOPMETA_DFIDX_logs
    ,TOPMETA_DFIDX_bondingGroup
    ,TOPMETA_DFIDX_misc
	,TOPMETA_DFIDX_MAX
};
extern const char* top_jnames[];

/***********************
   "xdsl/logs/" field names
 */
enum {
    LOGS_DFIDX_name =0
    ,LOGS_DFIDX_time
    ,LOGS_DFIDX_size
    ,LOGS_DFIDX_dataB64
    ,LOGS_DFIDX_MAX
};
extern const char* logs_dfnames[];

/***********************
   "xdsl/misc/" field names
 */
enum {
    MISC_DFIDX_urlMLService =0
    ,MISC_DFIDX_urlRestMLService
    ,MISC_DFIDX_dbQueueSizeMLService
    ,MISC_DFIDX_MAX
};
extern const char* misc_dfnames[];

/***********************
   "xdsl/identification/" field names
 */
enum {
	IDENT_DFIDX_deviceType  =0
	,IDENT_DFIDX_fwInfo
	,IDENT_DFIDX_chipset
	,IDENT_DFIDX_board
	,IDENT_DFIDX_serialNumber
	,IDENT_DFIDX_numberOfLines
	,IDENT_DFIDX_firstLine
	,IDENT_DFIDX_numberOfBondingGroups
	,IDENT_DFIDX_vectoring
	,IDENT_DFIDX_MAX
};
extern const char* identification_dfnames[];

/***********************
   "xdsl/identification/fwVersion/" field names
 */
enum {
	FWINFO_DFIDX_phyVersion =0
	,FWINFO_DFIDX_drvVersion
	,FWINFO_DFIDX_MAX
};
extern const char* fwInfo_dfnames[];

/***********************
   "xdsl/bondingGroup/" field names
 */
enum {
    BGROUP_DFIDX_groupNumber =0
    ,BGROUP_DFIDX_linesInGroup
    ,BGROUP_DFIDX_lines
    ,BGROUP_DFIDX_aggrRateDs
    ,BGROUP_DFIDX_aggrRateUs
    ,BGROUP_DFIDX_MAX
};
extern const char* bondinggroup_dfnames[];

/***********************
   "xdsl/lines/" field names
 */
enum {
	LINES_DFIDX_lineNumber =0
	,LINES_DFIDX_lineState
	,LINES_DFIDX_framing
	,LINES_DFIDX_inventory
	,LINES_DFIDX_lineCounters
	,LINES_DFIDX_atmIndicators
	,LINES_DFIDX_atmCounters
	,LINES_DFIDX_failIndicators
	,LINES_DFIDX_intervalCounters
	,LINES_DFIDX_testParameters
	,LINES_DFIDX_afe
	,LINES_DFIDX_diagnostics
	,LINES_DFIDX_MAX
};
extern const char* lines_dfnames[];

/***********************
   "xdsl/lines/lineState/" field names
 */
enum {
	LINESTATE_DFIDX_state =0
	,LINESTATE_DFIDX_uptimeInSec
	,LINESTATE_DFIDX_operationMode
	,LINESTATE_DFIDX_profile
	,LINESTATE_DFIDX_annex
	,LINESTATE_DFIDX_linkPowerState
	,LINESTATE_DFIDX_actVectorMode
	,LINESTATE_DFIDX_tpsTcEncapsulation
	,LINESTATE_DFIDX_direction
	,LINESTATE_DFIDX_MAX
};
extern const char* lineState_dfnames[];

/***********************
   "xdsl/lines/testParameters/" field names
 */
enum {
	TESTPARAMETERS_DFIDX_bandSize =0
	,TESTPARAMETERS_DFIDX_band
	,TESTPARAMETERS_DFIDX_dir
	,TESTPARAMETERS_DFIDX_MAX
};
extern const char* testParameters_dfnames[];

/***********************
   "xdsl/lines/testParameters/dir/" field names
 */
enum {
	DIRDATA_DFIDX_us =0
	,DIRDATA_DFIDX_ds
	,DIRDATA_DFIDX_MAX
};
extern const char* dirData_dfnames[];

/***********************
   "xdsl/lines/testParameters/dir/[ds|us]/" field names
 */
enum {
	TESTPARAM_DFIDX_snr =0
    ,TESTPARAM_DFIDX_snrMin
    ,TESTPARAM_DFIDX_snrMax
	,TESTPARAM_DFIDX_snrm
    ,TESTPARAM_DFIDX_snrmMin
    ,TESTPARAM_DFIDX_snrmMax
	,TESTPARAM_DFIDX_bi
	,TESTPARAM_DFIDX_gi
	,TESTPARAM_DFIDX_qln
	,TESTPARAM_DFIDX_hlog
	,TESTPARAM_DFIDX_qlnCm
	,TESTPARAM_DFIDX_hlin
	,TESTPARAM_DFIDX_uer
	,TESTPARAM_DFIDX_uerCm
	,TESTPARAM_DFIDX_TclEst
	,TESTPARAM_DFIDX_lpSelt
	,TESTPARAM_DFIDX_inm
	,TESTPARAM_DFIDX_dta
	,TESTPARAM_DFIDX_MAX
};
extern const char* testParam_dfnames[];

enum {
	DIAGNOSTICS_DFIDX_plcDetected =0
	,DIAGNOSTICS_DFIDX_healthScore
	,DIAGNOSTICS_DFIDX_impairmentType
	,DIAGNOSTICS_DFIDX_rfiBands
	,DIAGNOSTICS_DFIDX_rfiPeaks
	,DIAGNOSTICS_DFIDX_mrefPsd
	,DIAGNOSTICS_DFIDX_chanDiscDsPsd
	,DIAGNOSTICS_DFIDX_g994RcvCLMsg
	,DIAGNOSTICS_DFIDX_agc
	,DIAGNOSTICS_DFIDX_msgRta
	,DIAGNOSTICS_DFIDX_MAX
};
extern const char* diagnostics_dfnames[];

#endif // #ifndef __DATAFILL_META_FIELD_NAMES_H__
