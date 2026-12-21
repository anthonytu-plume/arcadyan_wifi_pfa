/*
* <:copyright-BRCM:2019:proprietary:epon
* 
*    Copyright (c) 2019 Broadcom 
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
* :> 
*/

#include "EponDevInfo.h"
#include "Oam.h"
#include "Teknovus.h"
#include "EponSdkMsg.h"
#include "TkOs.h"
#include "cms_util.h"
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include "cms_mdm.h"
#include "cms_core.h"
#include "cms_msg.h"
#include "cms_qos.h"
#include "cms_qdm.h"
#include "cms_eid.h"
#include "cms_image.h"
#include "cms_mem.h"
#include "cms_dal.h"
#endif

/** Increase the lock hold time warning threshold for link status change events.
 */
#define MSECS_IN_SEC 1000
#define EPONAPP_LOCK_TIMEOUT (15 * MSECS_IN_SEC)
#define EPON_LOCK_ZONE_ID (9)
#define OAM_CFG_WAIT_TIME 500 // 500 ms

//Local Object
int dmWrapperFillDevInfoFromLocalObj(EponDevInfo *devInfo);
int dmWrapperGetCucOnuCfgCnt(UINT32 *cucCfgCnt);
int dmWrapperSetCucOnuCfgCnt(UINT32 cucCfgCnt);
int dmWrapperGetCtcAuthInfo(OamCtcAuthLoid *loid, OamCtcAuthPwd *password);
int dmWrapperSaveImageCrcToMdm(U32 imageCrc);
int dmWrapperSaveImageCrcBeforeCommitToMdm(U32 imageCrcBeforeCommit);
int dmWrapperSaveDevInfoToMdm(EponDevInfo *pEponDevInfo);

//Remote Object
int dmWrapperFillDevInfoFromRemoteObj(EponDevInfo *devInfo);
int dmWrapperWanFilterEntryConfig(UINT32 val);
int dmWrapperGetQueueScheme(UINT32 *pOwner, UINT32 *pMap);

#ifdef DMP_TAENDPOINT_1
int dmWrapperGetVoiceCapMaxLineCount(UINT32 *maxLineCount);
int dmWrapperGetVoipPortAdminStatus(TkOnuEthPort port, UBOOL8 *isEnabled);
int dmWrapperSetVoipPortAdminStatus(TkOnuEthPort port, UBOOL8 isEnable);
#endif

int dmWrapperSetMcastFastLeaveAdminStatus(UBOOL8 igmpFastLeaveEnable);
int dmWrapperSetMcastMaxGroups(UINT32 igmpMaxGroups);
int dmWrapperSetMcastMaxGroupsPortList(char *tmpStr);
int dmWrapperSetSnoopingMcastInterfaces(const char *snoopingIfs, const char *srcIfs);
int dmWrapperSetTrafficManagement(int owner);

int msgWrapperGetWanIntfConfig(char *ifName, UBOOL8 *isBridge,
                               UBOOL8 *isIPv4EnabledCur,
                               UBOOL8 *isIPv6EnabledCur);

int msgWrapperSetWanIntfConfig(char *ifName, char *alias,
                               UBOOL8 *isBridge,
                               UBOOL8 *isIPv4Enabled,
                               UBOOL8 *isIPv6Enabled);

#if defined(DPOE_OAM_BUILD)
int msgWrapperSetEponAcsConfig(const char *acsURL, const char *provisioningCode,
                               U32 minWaitInterval, U32 intervalMultiplier);

#endif

int msgWrapperSetLoopDetect(int msgType, U32 port, U32 body);
int msgWrapperSendLinkStatusEvent(LinkIndex link, UBOOL8 inService,
                                  const char *addtionalData,
                                  U32 addtionalDataLen);
Bool msgWrapperIsInterfaceUp(Bool bridge, Bool emta, Bool epta);
int msgWrapperStartLoopDetect(void);
int msgWrapperReceiveAndProcessCmsMsgs(void);
int msgWrapperGetEventHandle(void *eventHandle);
