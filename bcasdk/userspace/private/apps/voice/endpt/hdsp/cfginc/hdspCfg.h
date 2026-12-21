/***************************************************************************
*    <:copyright-BRCM:2000:proprietary:voice
*    
*       Copyright (c) 2000 Broadcom 
*       All Rights Reserved
*    
*     This program is the proprietary software of Broadcom and/or its
*     licensors, and may only be used, duplicated, modified or distributed pursuant
*     to the terms and conditions of a separate, written license agreement executed
*     between you and Broadcom (an "Authorized License").  Except as set forth in
*     an Authorized License, Broadcom grants no license (express or implied), right
*     to use, or waiver of any kind with respect to the Software, and Broadcom
*     expressly reserves all rights in and to the Software and all intellectual
*     property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*     NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*     BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*    
*     Except as expressly set forth in the Authorized License,
*    
*     1. This program, including its structure, sequence and organization,
*        constitutes the valuable trade secrets of Broadcom, and you shall use
*        all reasonable efforts to protect the confidentiality thereof, and to
*        use this information only in connection with your use of Broadcom
*        integrated circuit products.
*    
*     2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*        AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*        WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*        RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*        ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*        FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*        COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*        TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*        PERFORMANCE OF THE SOFTWARE.
*    
*     3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*        ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*        INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*        WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*        IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*        OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*        SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*        SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*        LIMITED REMEDY.
*    :>
****************************************************************************
*
*    Filename: hdspCfg.h
*
****************************************************************************
*    Description:
*
*     HDSP default build options.  To override defaults in
*     hdspCfg.h make a file called hdspCfgCustom.h in your build
*     directory.
*
****************************************************************************/

#ifndef HDSP_CFG_H
#define HDSP_CFG_H

#include <hdspCfgCustom.h>


/*
*****************************************************************************
** CONSTANT DECLARATIONS
*****************************************************************************
*/


/* Which tone pattern type should be used */
#ifndef HDSP_CFG_TONEPROV_IETF_SIG_MIB
#define HDSP_CFG_TONEPROV_IETF_SIG_MIB   0
#endif

/* Call Monitoring Tone Detection Service - disabled by default. */
#ifndef HDSP_CFG_CMTD_ENABLED
#define HDSP_CFG_CMTD_ENABLED          0
#endif

/* Debug support - enabled by default
** When enabled, HDSP will utilize the platform specific Debug Module
** to retrieve debug information from the DSP upon failure conditions:
** command failures/timeouts, etc. */
#ifndef HDSP_CFG_DEBUG_SUPPORT
#define HDSP_CFG_DEBUG_SUPPORT         1
#endif

/* Software HPF - disabled by default */
#ifndef HDSP_CFG_USE_SF_HPF
#define HDSP_CFG_USE_SF_HPF            0
#endif

/* Use float numbers for ICP calculation */
#ifndef HDSP_CFG_ICP_USE_FLOATS
#define HDSP_CFG_ICP_USE_FLOATS        1
#endif

/* DSP Error recovery mechanism */
#ifndef HDSP_ERR_RECOVERY_MECHANISM
#define HDSP_ERR_RECOVERY_MECHANISM    1
#endif

/* Maximum number of running errors per VHD.  Running errors are decremented
** upon subsequent successful commands */
#ifndef HDSP_ERR_RECOVERY_MAX_VHD_ERR_COUNT
#define HDSP_ERR_RECOVERY_MAX_VHD_ERR_COUNT           5
#endif

/* Maximum number of total errors per VHD */
#ifndef HDSP_ERR_RECOVERY_MAX_VHD_TOTAL_ERR_COUNT
#define HDSP_ERR_RECOVERY_MAX_VHD_TOTAL_ERR_COUNT     10
#endif

/* Maximum number of running errors for the overall device.  Running errors
** are decremented upon subsequent successful commands */
#ifndef HDSP_ERR_RECOVERY_MAX_DEVICE_ERR_COUNT
#define HDSP_ERR_RECOVERY_MAX_DEVICE_ERR_COUNT        10
#endif

/* Maximum number of total errors for the overall device */
#ifndef HDSP_ERR_RECOVERY_MAX_DEVICE_TOTAL_ERR_COUNT
#define HDSP_ERR_RECOVERY_MAX_DEVICE_TOTAL_ERR_COUNT  20
#endif

#endif  /* HDSP_CFG_H  */
