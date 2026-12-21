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

#ifndef __CGI_USP_MQTT_H__
#define __CGI_USP_MQTT_H__

#include <stdio.h>

#include "os_defs.h"

#include "cms_errorcodes.h"

#ifdef DMP_DEVICE2_MQTTCLIENTBASE_1 

/* These functions are associated with variables that are defined
 * in WebVarTable in cgi_main.c to support ejGetOther function.
 */

/* cgiGetMqttClientAliasList function is associated with uspGetMqttClientAliasList 
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 * return MQTT client aliases in combo listbox
 */
void cgiGetMqttClientAliasList(int argc, char **argv, char *varValue);

/* cgiGetMqttClientNameList function is associated with uspGetMqttClientNameList 
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 * return MQTT client aliases in combo listbox
 */
void cgiGetMqttClientNameList(int argc, char **argv, char *varValue);

/* cgiGetMqttClientFullPathList function is associated with
 * uspGetMqttClientFullPathList variable in WebVarTable[]
 * in cgi_main.c for *.cgi file, return MQTT client aliases in combo listbox
 */
void cgiGetMqttClientFullPathList(int argc, char **argv, char *varValue);

/* cgiGetMqttCapabilities function is associated with uspGetMqttCapabilities
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetMqttCapabilities(int argc, char **argv, char *varValue);

/* cgiGetMqttClientTable function is associated with uspGetMqttClientTable
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetMqttClientTable(int argc, char **argv, char *varValue);

/* cgiMqttClientConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiMqttClientConfig(void);

/* cgiMqttClientRemove is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiMqttClientRemove(void);

#ifdef DMP_DEVICE2_MQTTCLIENTSUBSCRIBE_1

/* cgiGetMqttClientSubsTable function is associated with uspGetMqttClntSubsTable
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
void cgiGetMqttClientSubsTable(int argc, char **argv, char *varValue);

/* cgiMqttClientSubsConfig is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiMqttClientSubsConfig(void);

/* cgiMqttClientSubsRemove is called by do_cgi() in cgi_main.c after
 * uspAction and uspInfo in glbWebVar are set with new values */
CmsRet cgiMqttClientSubsRemove(void);

/* cgiGetMqttClientStatsTable function is associated with uspGetMqttClientStatsTable
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 */
//void cgiGetMqttClientStatsTable(int argc, char **argv, char *varValue);

#endif   /* DMP_DEVICE2_MQTTCLIENTSUBSCRIBE_1 */


#endif   /* DMP_DEVICE2_MQTTCLIENTBASE_1 */

#endif   /* __CGI_USP_MQTT_H__ */
