/***********************************************************************
 *
 *
<:copyright-BRCM:2025:proprietary:standard

   Copyright (c) 2025 Broadcom
   All Rights Reserved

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
 *
 ************************************************************************/


#ifndef __BCM_MTA_HAL_H__
#define __BCM_MTA_HAL_H__

/*!\file bcm_mta_hal.h
 * \brief Header file is for Broadcom specific definitions required to
 *        support the mta_hal API in libbcm_voice_hal.so.  Broadcom voice
 *        code should not reference the mta_hal.h directly since it is
 *        defined and maintained by RDK.
 *
 */

/*****************************************************************************
** FUNCTION:   BCMMTAHAL_CB_LINE_REG_STATUS_CHANGE
**
** PURPOSE:    Call back to indicate a change in the line registration status.
**
** PARAMETERS: None
**
** RETURNS:    None
**
** NOTES:      This function must not suspend and must not invoke any blocking
*              system calls.
**
*****************************************************************************/
typedef void (*BCMMTAHAL_CB_LINE_REG_STATUS_CHANGE) (void);

/*****************************************************************************
** FUNCTION:   bcm_mta_hal_LineRegisterStatus_callback_register
**
** PURPOSE:    Register callback to indicate when a line registration status
**             has changed.
**
** PARAMETERS: callback_proc - Callback pointer
**
** RETURNS:    1 if successful, 0 otherwise
**
** NOTES:      None
**
*****************************************************************************/
uint8_t bcm_mta_hal_LineRegisterStatus_callback_register(
          BCMMTAHAL_CB_LINE_REG_STATUS_CHANGE callback_proc);

#endif /* __BCM_MTA_HAL_H__ */
