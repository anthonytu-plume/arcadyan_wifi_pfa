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
*    Filename: casCtlStateMachineCfg.h
*
****************************************************************************
*    Description:
*
*      Config values for CAS control state machine.
*
****************************************************************************/

#ifndef CAS_CTL_STATE_MACHINE_CFG_H
#define CAS_CTL_STATE_MACHINE_CFG_H

#ifdef __cplusplus
extern "C" {
#endif

#define CAS_STANBDY_THRESH    8000  /* Leave the CAS in low processing mode
                                    ** if no state change for 8s */

#define CAS_MONITOR_RATE      20    /* Run the CAS Monitor state machine every 64 ms */

/* FXS Ring Detect parameters */
#define FXS_RINGON           20     /* Ring may be noisy, so make this short */
#define FXS_RINGOFF         450     /* Just less than the 500ms delay for CLID,
                                    ** but long enough to skip some custom ring
                                    ** gaps */
#define FXS_CLIDRXEND      3500     /* 3.5 seconds from ring off to end of 
                                    ** CLIDRX interval */ 
#define FXS_RINGEND        6000     /* Six seconds without ring detected */

/* FXS Loop current detection parameters */
#define FXS_LOOPDEGLITCH    500     /* Time to allow loop current to settle */

#define FXO_RINGGLITCHREMOVE   100  /* Some SLICs cause an OFF HOOK glitch while ringing.
                                    ** These can be up to 100ms. Since we should connect
                                    ** if > 350ms, let's remove all glitches that are <200ms */

#ifdef __cplusplus
}
#endif

#endif   /* CAS_CTL_STATE_MACHINE_CFG_H */
