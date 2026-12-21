/***************************************************************************
*
* <:copyright-BRCM:2015:proprietary:voice
* 
*    Copyright (c) 2015 Broadcom 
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
****************************************************************************/

/* ---- Include Files ---------------------------------------------------- */

#include <boardhal.h>
#include <vrgLog.h>

/* ---- Defines ---------------------------------------------------------- */
/* ---- Public Variables ------------------------------------------------- */
/* ---- Private Constants and Types -------------------------------------- */
/* ---- Private Function Prototypes -------------------------------------- */
/* ---- Functions -------------------------------------------------------- */

/****************************************************************************
** FUNCTION:   boardHalInit
**
** PURPOSE:    Initialize the HAL.
**
** PARAMETERS: country - country profile to initialize
**
** RETURNS:    0 on success, otherwise error code.
**
****************************************************************************/
int boardHalInit(VRG_COUNTRY country)
{
   if(boardHalEventInit())
      return -1;
   if(boardHalDspHalInit())
      return -2;
   if(boardHalDspInit())
      return -3;
   if(boardHalSsInit(country))
      return -4;
   if(boardHalCapInit())
      return -5;

   bhLogNotice("%s: Initialization complete\n", __func__);
   return 0;
}


/****************************************************************************
** FUNCTION:   boardHalDeinit
**
** PURPOSE:    Uninitialize the HAL. Reset any local storage and
**             free all resources.
**
** PARAMETERS: none
**
** RETURNS:    0 on success, otherwise error code.
**             This function should only return an error under catastrophic
**             circumstances. i.e. Something that cannot be fixed by
**             re-invoking the module initialization function.
**
****************************************************************************/
int boardHalDeinit(void)
{
   /* deinit on the reverse order of initialization */
   boardHalCapDeinit();
   boardHalSsDeinit();
   boardHalDspDeinit();
   boardHalDspHalDeinit();
   boardHalEventDeinit();

   bhLogNotice("%s: De-initialization complete\n", __func__);
   return 0;
}

/****************************************************************************
** FUNCTION:   boardHalIsrEnable
**
** PURPOSE:    Turn on the DSP ISR
**
** PARAMETERS: none
**
** RETURNS:    none
**
****************************************************************************/
void boardHalIsrEnable(void)
{
   bhLogErr("%s: not supported.\n", __func__);
}

/****************************************************************************
** FUNCTION:   boardHalIsrDisable
**
** PURPOSE:    Turn off the DSP ISR
**
** PARAMETERS: none
**
** RETURNS:    none
**
****************************************************************************/
void boardHalIsrDisable(void)
{
   bhLogErr("%s: not supported.\n", __func__);
}

/****************************************************************************
** FUNCTION:   boardHalIntCountGet
**
** PURPOSE:    Retrieves the ISR counter
**
** PARAMETERS: none
**
** RETURNS:    none
**
****************************************************************************/
int boardHalIntCountGet(void)
{
   bhLogErr("%s: not supported.\n", __func__);
   return 0;
}

