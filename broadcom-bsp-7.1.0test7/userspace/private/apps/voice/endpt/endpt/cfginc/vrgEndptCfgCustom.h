/***************************************************************************
*
* <:copyright-BRCM:2013:proprietary:voice 
* 
*    Copyright (c) 2013 Broadcom 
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
*
*    Filename: vrgEndptCfgCustom.h
*
****************************************************************************
*    Description:
*
*     Overrides default build options in vrgCfg.h
*
****************************************************************************/


#ifndef VRG_ENDPT_CFG_CUSTOM_H
#define VRG_ENDPT_CFG_CUSTOM_H

#include <voiceCfg.h>

/* Maximum number of DSPs */
#define VRG_GLOBAL_CFG_MAX_NUM_DSP           1

/* Number of VRG endpoints */
#define VRG_ENDPT_CFG_NUM_ENDPT              VOICE_MAX_PHYS_ENDPT


/* Number of VRG connections */
#define VRG_ENDPT_CFG_NUM_CNX                VOICE_MAX_CNX


/* Number of "lite" VRG connections. Lite-connections do not support advanced
 * voice codecs. They are G.711-only connections. */
#ifdef BRCM_COMPLEX_CONFERENCING
# define VRG_ENDPT_CFG_NUM_LITE_CNX       0
#else
# define VRG_ENDPT_CFG_NUM_LITE_CNX       XCFG_VHD_NUM_CONF_VHDS
#endif


/* VRG task priority. */
#define VRG_ENDPT_CFG_DISP_TASK_PRIORITY     BOS_CFG_TASK_HIGH_VAL


#define VRG_ENDPT_CFG_ENDPT_CMTD_SUPPORT     0
#if (NUM_FXO_CHANNELS==1)
#define VRG_ENDPT_CFG_PSTN_SUPPORT           1
#else
#define VRG_ENDPT_CFG_PSTN_SUPPORT           0
#endif
#define HDSP_CFG_CLIDRX                      1

#define VRG_PSTN_TEST    0


/* Enabled flexible conferencing. */
#define FLEXIBLE_CONFERENCING_SUPPORTED      1

/* Enabled packetization time check in endpoint driver */
#define VRG_ENDPT_PACKET_TIME_CHECK          1

/* disable faxr debug info output */
#define VRG_ENDPT_CFG_FAXR_DEBUG_INFO        0

/* Egress packets coming from the network are looped back in the DSP 
** and sent back to the network as ingress packets */
#define VRG_ENDPT_CFG_EGRESSPACKET_LOOPBACK  0

#if (DECT_TEST==1)
#define VRG_ENDPT_CFG_DECTTEST_SUPPORT       1
#else
#define VRG_ENDPT_CFG_DECTTEST_SUPPORT       0
#endif

#endif   /* VRG_ENDPT_CFG_CUSTOM_H */
