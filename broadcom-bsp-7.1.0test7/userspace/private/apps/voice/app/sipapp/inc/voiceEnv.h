/****************************************************************************
*
* <:copyright-BRCM:2000:proprietary:sip
* 
*    Copyright (c) 2000 Broadcom 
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
****************************************************************************
*    Filename: voiceEnv.h
*    Creation Date: 2000 14 June 2000 (v0.00)
*    VSS Info:
*        $Revision: 8 $
*        $Date: 5/10/01 11:28a $
*
****************************************************************************
*    Description:
*
*      This file contains the include files required by all voice main source files.
*
****************************************************************************/

#ifndef _VOICE_ENV_H_
#define _VOICE_ENV_H_

/* Linux */
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/types.h>
#include <sys/wait.h>

/* Signal Handler */
#include <signalHandler.h>

/* CMS Include */
#include <cms.h>
#include <cms_util.h>
#include <cms_core.h>
#include <cms_msg.h>
#include <cms_log.h>
#include <dal_voice.h>

/* VOICE CMS lock */
#include <cmslock.h>

/* BOS Includes */
#include <bosInit.h>
#include <bosTask.h>
#include <bosSleep.h>
#include <bosError.h>

/* Userspace Endpoint API */
#include <endpoint_api.h>

/* RTP module */
#include <rtp.h>
#include <net.h>

/* ENDPT Related */
#include "endptProv.h"
#include "endptCmd.h"

/* Voice App Includes */
#include <voiceLog.h>
#include <voiceCfg.h>

/* NTR include */
#ifdef BRCM_NTR_SUPPORT  /* This symbol is loaded from voice/makefile */
#include <ntrSync.h>
#endif /* BRCM_NTR_SUPPORT */

#ifdef BRCM_PROFILER_ENABLED
#include "profiler_tool.h"
#endif /* BRCM_PROFILER_ENABLED */

/* Voice announcements library */
#include "vasapi.h"


#endif /* #ifndef _VOICE_ENV_H_ */
