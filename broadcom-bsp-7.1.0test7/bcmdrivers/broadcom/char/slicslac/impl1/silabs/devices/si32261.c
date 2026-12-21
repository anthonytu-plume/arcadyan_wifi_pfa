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
 *
 *      This file contains functions related to the control of the
 *      SI32261 which consists of 2 FXS channels.
 *
 ****************************************************************************/

/* ---- Include Files ---------------------------------------- */
#include <slicslac_silabs.h>
#include <si3226x_constants.h>


static struct silabs_maps si3226x_maps = {
   .pcm_mode = {
      PCM_16LIN,    /* SI_PCM_LINEAR */
      PCM_16LIN_WB, /* SI_PCM_LINEAR_WB */
      PCM_8ULAW,    /* SI_PCM_ULAW */
      PCM_8ALAW,    /* SI_PCM_ALAW */
   },
};

/****************************************************************************
** FUNCTION:   slicSi32261Init
**
** PURPOSE:    Initialize and open the Si32261 device
**
** PARAMETERS: pDev         - pointer to the Si32261 SLIC info structure
**
** RETURNS:    0 on success, -1 otherwise
**
****************************************************************************/
int slicSi32261Init( struct si_slic_device_drv *pDev )
{
   switch( pDev->deviceProfile )
   {
      case SILABS_FLYBACK:          pDev->bomType = SI3226X_GEN_PARAM_FLYBACK;          break;
      case SILABS_FB_TSS:           pDev->bomType = SI3226X_GEN_PARAM_TSS;              break;
      case SILABS_PMOS_BUCK_BOOST:  pDev->bomType = SI3226X_GEN_PARAM_PMOS_BUCK_BOOST;  break;
      case SILABS_QCUK:             pDev->bomType = SI3226X_GEN_PARAM_QCUK;             break;
      case SILABS_LCQCUK:           pDev->bomType = SI3226X_GEN_PARAM_LCQCUK;           break;
      case SILABS_LCUB:             pDev->bomType = SI3226X_GEN_PARAM_LCUB;             break;

      default:
         SSLOG_ERR("%s: unknown BOM type!\n", __FUNCTION__);
         return -1;
   }

   /* Setup Configuration Structure */
   pDev->chipType = SI3226X_TYPE;
   pDev->maps     = &si3226x_maps;

   return 0;
}
