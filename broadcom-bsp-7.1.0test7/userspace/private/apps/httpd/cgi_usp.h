/*
* <:copyright-BRCM:2021:proprietary:standard
* 
*    Copyright (c) 2021 Broadcom 
*    All Rights Reserved
* 
*  This program is the proprietary software of Broadcom and/or its
*  licensors, and may only be used, duplicated, modified or distributed pursuant
*  to the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied), right
*  to use, or waiver of any kind with respect to the Software, and Broadcom
*  expressly reserves all rights in and to the Software and all intellectual
*  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
* 
*  Except as expressly set forth in the Authorized License,
* 
*  1. This program, including its structure, sequence and organization,
*     constitutes the valuable trade secrets of Broadcom, and you shall use
*     all reasonable efforts to protect the confidentiality thereof, and to
*     use this information only in connection with your use of Broadcom
*     integrated circuit products.
* 
*  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*     PERFORMANCE OF THE SOFTWARE.
* 
*  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*     LIMITED REMEDY.
:>
*/

#ifndef __CGI_USP_H__
#define __CGI_USP_H__

#include <stdio.h>

#include "os_defs.h"

#include "cms_errorcodes.h"

#ifdef DMP_DEVICE2_LOCALAGENT_1 

/* These functions are associated with variables that are defined
 * in WebVarTable in cgi_main.c to support ejGetOther function.
 */

/* cgiGetUspAgentInfo function is associated with uspGetAgentInfo variable
 * in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetUspAgentInfo(int argc, char **argv, char *varValue);

/* cgiGetAgentMtpTable function is associated with uspGetAgentMtpTable
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetAgentMtpTable(int argc, char **argv, char *varValue);

/* cgiGetCntrlTable function is associated with uspGetCntrlTable
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetCntrlTable(int argc, char **argv, char *varValue);

/* cgiGetCntrlMtpTable function is associated with uspGetCntrlMtpTable
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetCntrlMtpTable(int argc, char **argv, char *varValue);

/* cgiGetCntrlAliasList function is associated with uspGetCntrlAliasList 
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetCntrlAliasList(int argc, char **argv, char *varValue);

/* cgiGetStompConnFullPathList function is associated with uspGetStompConnFullPathList 
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetStompConnFullPathList(int argc, char **argv, char *varValue);

/* cgiGetUdsTable function is associated with uspGetUdsTable 
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetUdsTable(int argc, char **argv, char *varValue);

/* cgiGetUSPServiceTable function is associated with uspGetUSPServiceTable 
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetUSPServiceTable(int argc, char **argv, char *varValue);

/* cgiGetUdsRefFullPathList function is associated with uspGetUdsRefFullPathList 
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetUdsRefFullPathList(int argc, char **argv, char *varValue);

/* cgiGetUspSrvRefFullPathList function is associated with uspGetUspSrvRefFullPathList 
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetUspSrvRefFullPathList(int argc, char **argv, char *varValue);

/* cgiAgentMtpConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiAgentMtpConfig(void);

/* cgiAgentMtpRemove is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiAgentMtpRemove(void);

/* cgiCntrlConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCntrlConfig(void);

/* cgiCntrlRemove is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCntrlRemove(void);

/* cgiCntrlMtpConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCntrlMtpConfig(void);

/* cgiCntrlMtpRemove is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCntrlMtpRemove(void);

#ifdef DMP_DEVICE2_STOMPCONN_1

/* cgiGetStompTable function is associated with uspGetStompTable variable
 * in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetStompTable(int argc, char **argv, char *varValue);

/* cgiStompConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiStompConfig(void);

/* cgiStompRemove is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiStompRemove(void);

#endif   /* DMP_DEVICE2_STOMPCONN_1 */

#ifdef DMP_DEVICE2_SUBSCRIPTIONS_1

/* cgiGetSubscriptionTable function is associated with uspGetSubscriptionTable
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetSubscriptionTable(int argc, char **argv, char *varValue);

/* cgiSubscriptionConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiSubscriptionConfig(void);

/* cgiSubscriptionRemove is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiSubscriptionRemove(void);

#endif   /* DMP_DEVICE2_SUBSCRIPTIONS_1 */

#ifdef DMP_DEVICE2_CONTROLLERTRUST_1

/* cgiGetCntrlTrust function is associated with uspGetCntrlTrust variable
 * in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetCntrlTrust(int argc, char **argv, char *varValue);

/* cgiCntrlTrustConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCntrlTrustConfig(void);

/* cgiGetCTRoleTable function is associated with uspGetCTRoleTable
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetCTRoleTable(int argc, char **argv, char *varValue);

/* cgiCTRoleConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCTRoleConfig(void);

/* cgiCTRoleRemove is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCTRoleRemove(void);

/* cgiGetRoleAliasList function is associated with uspGetRoleAliasList 
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetRoleAliasList(int argc, char **argv, char *varValue);

/* cgiGetRoleNameList function is associated with uspGetRoleNameList 
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetRoleNameList(int argc, char **argv, char *varValue);

/* cgiGetCTRPermissionTable function is associated with
 * uspGetCTRPermissionTable variable in WebVarTable[] in cgi_main.c
 * return rows of controller MTP in table
 */
void cgiGetCTRPermissionTable(int argc, char **argv, char *varValue);

/* cgiCTRPermissionConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCTRPermissionConfig(void);

/* cgiCTRPermissionRemove is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCTRPermissionRemove(void);

#ifdef DMP_DEVICE2_CHALLENGE_1

/* cgiGetCTChallengeTable function is associated with uspGetCTChallengeTable
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetCTChallengeTable(int argc, char **argv, char *varValue);

/* cgiCTChallengeConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCTChallengeConfig(void);

/* cgiCTChallengeRemove is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiCTChallengeRemove(void);

#endif   /* DMP_DEVICE2_CHALLENGE_1 */

#endif   /* DMP_DEVICE2_CONTROLLERTRUST_1 */

#endif   /* DMP_DEVICE2_LOCALAGENT_1 */

#endif   /* __CGI_USP_H__ */
