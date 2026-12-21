/******************************************************************************
*
* <:copyright-BRCM:2019:proprietary:sip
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
*
*******************************************************************************
*
*    Filename: voiceAnnounce.h
*
*******************************************************************************
*    Description:
*
*      Voice announcements implementation
*
******************************************************************************/

#ifndef VOICEANNOUNCE_H
#define VOICEANNOUNCE_H

/* The index of the voice announcement to use for each announcement reason
 * in the announce map.
 */
typedef enum ANNCERN_INFO
{
   ANNCERSN_DISABLED = 0,
   ANNCERSN_DISCONNECTED,
   ANNCERSN_NOT_OPERATIONAL,
   ANNCERSN_ACLOSS,
   ANNCERSN_LOWBATT,
   ANNCERSN_BADBATT,
   ANNCERSN_BATTOVERTEMP,
   ANNCERSN_UNPROVISIONED,

   ANNCERSN_GLOBAL = 0xFACE,

} ANNCERN_INFO;

/* Define the bits of the AnnouncementCtrl MIB */
#define ANNCECTRL_ONRFLOSS             0
#define ANNCECTRL_ONENDPTDISABLED      1
#define ANNCECTRL_ONENDPTDISCONNECTED  2
#define ANNCECTRL_ONACLOSS             3
#define ANNCECTRL_ONLOWBATT            4
#define ANNCECTRL_ONBADBATT            5
#define ANNCECTRL_ONBATTOVERTEMP       6

/*****************************************************************
**  FUNCTION:       voiceAnnounceMapInit
**
**  PURPOSE:        Clears and initializes the voice announcement map.
**
**  PARAMETERS:     none.
**
**  RETURNS:        none.
**
*******************************************************************/
void voiceAnnounceMapInit(void);

/*****************************************************************
**  FUNCTION:       voiceAnnounceCheck
**
**  PURPOSE:        Triggers an attempt (if voice announcement parameters
**                  are valid) to download a voice announcement via
**                  TFTP.
**
**  PARAMETERS:     uTerminal - Physical terminal ID (pUsr->uPhys) from
**                              call manager
**                  uLine     - Line ID (pCctkAccntTemp->uHdl) from
**                              call manager
**
**  RETURNS:        BOS_TRUE if voice announcement was enabled
**                  BOS_FALSE otherwise.
**
*******************************************************************/
BOS_BOOL voiceAnnounceCheck( BOS_UINT32 uTerminal, BOS_UINT32 uLine );

/*****************************************************************
**  FUNCTION:       voiceAnnounceTftpUpdate
**
**  PURPOSE:        Triggers an attempt (if voice announcement parameters
**                  are valid) to download a voice announcement via
**                  TFTP.
**
**  PARAMETERS:     bSetFromCfg - BOS_TRUE if triggered from SNMP
**                                config file.
**                              - BOS_FALSE if not.
**
**  RETURNS:        none.
**
*******************************************************************/
void voiceAnnounceTftpUpdate( BOS_BOOL bSetFromCfg );

#endif
