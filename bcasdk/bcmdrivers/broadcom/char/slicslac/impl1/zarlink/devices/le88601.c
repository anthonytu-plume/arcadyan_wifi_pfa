/****************************************************************************
 * <:copyright-BRCM:2014:proprietary:voice
 * 
 *    Copyright (c) 2014 Broadcom 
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
 ****************************************************************************
 *    Description: 
 *      This is the Legerity Le88601 - Single Channel Digital SLIC Device
 *      driver implementation.
 ****************************************************************************/

/* ---- Include Files ---------------------------------------- */
#include <slicslac_zarlink.h>

/****************************************************************************
** FUNCTION:   slicZl88601Init
**
** PURPOSE:    Initialize and open the Zarlink 88601 device (FXSx2)
**
** PARAMETERS: pDev           -  SLIC(FXS) configuration structure
**
** RETURNS:    0 on success, -1 otherwise
**
****************************************************************************/
int slicZl88601Init(struct slic_device_drv *pDev)
{
   SSLOG_INFO("%s: Starting device and line initialization...\n", __FUNCTION__);

   if(pDev->deviceProfile == ZARLINK_FLYBACK)
   {
      pDev->pDevProfile = ZLR88621L_ZL880_ABS100V_DEVICE;
   }
   else if(pDev->deviceProfile == ZARLINK_MASTERSLAVE_IB)
   {
   	  /* Check for deviceId '0' master or '1'... Slave power configuration */
   	  switch( pDev->deviceId )
      {
         case 0:  pDev->pDevProfile = DEV_ML_IB_Master_PROFILE_80V_SS;              break;
         case 1:  pDev->pDevProfile = DEV_ML_IB_Slave_PROFILE_80V;                  break;
         case 2:  pDev->pDevProfile = DEV_ML_IB_Slave_PROFILE_80V;                  break;
         case 3:  pDev->pDevProfile = DEV_ML_IB_Slave_PROFILE_80V;                  break;
         default: SSLOG_ERR("%s: exceeds max device of Le88601!\n", __FUNCTION__);  return -1;
      }
      SSLOG_INFO("%s: Configured for LE88601 %s(%d)\n", __FUNCTION__ , pDev->deviceId == 0 ? "Master" : "Slave",pDev->deviceId );
   }
   else
   {
      SSLOG_ERR("%s: ZL88601 Device profile not supported!\n", __FUNCTION__);
      return -1;
   }

   /* Setup Configuration Structure */
   pDev->deviceType                 = VP_DEV_886_SERIES;
   pDev->slicChannel[0].fxsTermType = VP_TERM_FXS_LOW_PWR;
   pDev->slicChannel[1].fxsTermType = VP_TERM_FXS_LOW_PWR;
   pDev->daaChannel[0].fxoTermType  = 0;
   pDev->pDcProfile                 = DC_FXS_ZL880_ABS100V_DEF;
   pDev->pRingProfile               = RING_ZL880_ABS100V_DEF;

   return 0;
}
