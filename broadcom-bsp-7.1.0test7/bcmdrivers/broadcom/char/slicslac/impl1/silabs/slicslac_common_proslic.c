/*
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
 ****************************************************************************
 * Implementation of ProSLIC API for Silabs slics.
 ****************************************************************************/

#include <bcm_slicslac.h>
#include <slicslac_silabs.h>
#include <slicslac_private.h>

static void siReadRtpStatus( unsigned int ept_id );
static void siWaitLineSettle( struct si_channel_info* pDev );

/* ----- Local variables ------------------------------------------------- */
static struct si_mode_state_map slic_mode_map[] = {
   { SLIC_MODE_LCFO,     LF_OPEN,        "disconnect"                    },
   { SLIC_MODE_STANDBY,  LF_FWD_ACTIVE,  "standby"                       },
   { SLIC_MODE_OHT,      LF_FWD_OHT,     "onhook CID"                    },
   { SLIC_MODE_OHTR,     LF_REV_OHT,     "onhook CID (reverse polarity)" },
   { SLIC_MODE_RING,     LF_RINGING,     "ringing"                       },
   { SLIC_MODE_LCF,      LF_FWD_ACTIVE,  "talk"                          },
   { SLIC_MODE_RLCF,     LF_REV_ACTIVE,  "talk (reverse polarity)"       },
};

static struct si_mode_state_map daa_mode_map[] = {
   { DAA_MODE_ONHOOK,      VDAA_ONHOOK,          "onhook"             },
   { DAA_MODE_ONHOOK_DATA, VDAA_ONHOOK_MONITOR,  "onhook CID receive" },
   { DAA_MODE_OFFHOOK,     VDAA_OFFHOOK,         "offhook"            },
};



/*****************************************************************************
 *
 * FUNCTION:   siCommonModeControl
 *
 * PURPOSE:    Implementation of mode control API for common ProSlic slics
 *
 * PARAMETERS: ept_id  - id of endpoint
 *             mode    - mode to switch into
 *
 * RETURNS:    Nothing.
 *
 *****************************************************************************/
void siCommonModeControl(unsigned int ept_id, unsigned int mode)
{
   int i;

   if(endpoints[ept_id].type == SLIC_TYPE_FXS)
   {
      struct si_channel_info *pDev = &devices[endpoints[ept_id].device].dev.si.slicChannel[endpoints[ept_id].channel];
      
      if( pDev->previousSlicMode == mode )
      {
         return;
      }
      
      i = ss_map_index(mode, slic_mode_map, ss_mode);
      if(i >= 0)
      {
         SSLOG_INFO("%s: ept %d, SLIC entering mode '%s'\n", __FUNCTION__, ept_id, slic_mode_map[i].name);
         mutex_lock( &pDev->silabsEquCriMutex );
         /*poll and wait until change mode command is allowed or timeout*/
         siWaitLineSettle( pDev );
         /* Special case for SLIC_MODE_RING */
         if(mode == SLIC_MODE_RING)
         {
            if( !pDev->ringBurstBlockFlag )
            {
              ProSLIC_RingStart(pDev->pProSlicChan);
              pDev->previousSlicMode = mode;
            }
         }
         else if( mode == SLIC_MODE_RLCF || mode == SLIC_MODE_OHTR )
         {
            if( !ProSLIC_SetLinefeedStatus(pDev->pProSlicChan, slic_mode_map[i].line_state) )
            {
               /* The SLIC is in pharse reversal state */
               pDev->phaseReversalActive = true;
               pDev->previousSlicMode = mode;
            }
         }
         else
         {
            if( !ProSLIC_SetLinefeedStatus(pDev->pProSlicChan, slic_mode_map[i].line_state) )
            {
               /* The SLIC is not in pharse reversal state */
               pDev->phaseReversalActive = false;
               pDev->previousSlicMode = mode;
            }
         }
         mutex_unlock( &pDev->silabsEquCriMutex );
         return;
      }
      SSLOG_ERR("%s: ept %d, SLIC invalid requested mode '%d'\n", __FUNCTION__, ept_id, mode);
   }
   else if(endpoints[ept_id].type == SLIC_TYPE_DAA)
   {
      struct si_channel_info *pDev = &devices[endpoints[ept_id].device].dev.si.daaChannel[endpoints[ept_id].channel];

      i = ss_map_index(mode, daa_mode_map, ss_mode);
      if(i >= 0)
      {
         SSLOG_INFO("%s: ept %d, DAA entering mode '%s'\n", __FUNCTION__, ept_id, daa_mode_map[i].name);
         Vdaa_SetHookStatus(pDev->pProSlicChan, daa_mode_map[i].line_state);
         return;
      }

      SSLOG_ERR("%s: ept %d, DAA invalid requested mode '%d'\n", __FUNCTION__, ept_id, mode);
   }
}


/*****************************************************************************
 *
 * FUNCTION:   siCommonPhaseReversalControl
 *
 * PURPOSE:    Implementation of phase reversal API for common ProSlic slics
 *
 * PARAMETERS: ept_id  - id of endpoint
 *             value   - reversal control
 *
 * RETURNS:    Nothing.
 *
 *****************************************************************************/
void siCommonPhaseReversalControl(unsigned int ept_id, unsigned int value)
{
   if(endpoints[ept_id].type == SLIC_TYPE_FXS)
   {
      struct si_channel_info *pDev = &devices[endpoints[ept_id].device].dev.si.slicChannel[endpoints[ept_id].channel];
      mutex_lock( &pDev->silabsPolRevMutex );
      ProSLIC_PolRev(pDev->pProSlicChan, 0, value);
      if( value == POLREV_STOP || value == POLREV_START )
      {
        pDev->phaseReversalActive = value == POLREV_START ? true : false ;
      }
      mutex_unlock( &pDev->silabsPolRevMutex );
   }
}


/*****************************************************************************
 *
 * FUNCTION:   siCommonIsOffhook
 *
 * PURPOSE:    Implementation of is offhook API for common ProSlic slics
 *
 * PARAMETERS: ept_id  - id of endpoint
 *
 * RETURNS:    TRUE or FALSE
 *
 *****************************************************************************/
int siCommonIsOffhook(unsigned int ept_id)
{
   if(endpoints[ept_id].type == SLIC_TYPE_FXS)
   {
      struct si_channel_info *pDev = &devices[endpoints[ept_id].device].dev.si.slicChannel[endpoints[ept_id].channel];
      uInt8 hookStatus;

      /* use this polling mechanism to poll rtp bit on SLAC*/
      siReadRtpStatus( ept_id );
   
      ProSLIC_ReadHookStatus(pDev->pProSlicChan, &hookStatus);
      if ( hookStatus == PROSLIC_ONHOOK )
      {
        pDev->lastOffhookStatus = false;
        return FALSE;
      }
      else
      {
        if( !pDev->lastOffhookStatus )
        {
         pDev->ringBurstBlockFlag = true;
         mutex_lock( &pDev->silabsPolRevMutex );
         /* if it is ring state, stop ringing, set to LCF/RLCF mode. otherwise, let the CAS decide which mode it should be in. */
         if( pDev->previousSlicMode == SLIC_MODE_RING ) 
         {
            siCommonModeControl( ept_id, pDev->phaseReversalActive == false ? SLIC_MODE_LCF : SLIC_MODE_RLCF );
         }
         mutex_unlock( &pDev->silabsPolRevMutex );
         mod_timer( &pDev->ringtripTimer,jiffies + SILABS_RINGBLOCK_DELAY );
         pDev->lastOffhookStatus = true;
        }
        return TRUE;
      }
   }
   else if(endpoints[ept_id].type == SLIC_TYPE_DAA)
   {
      struct si_channel_info *pDev = &devices[endpoints[ept_id].device].dev.si.daaChannel[endpoints[ept_id].channel];

      return (Vdaa_GetHookStatus(pDev->pProSlicChan) == VDAA_OFFHOOK);
   }

   return FALSE;
}


/*****************************************************************************
 *
 * FUNCTION:   siCommonIsRingActive
 *
 * PURPOSE:    Implementation of is ring active API for common ProSlic slics
 *
 * PARAMETERS: ept_id  - id of endpoint
 *
 * RETURNS:    TRUE or FALSE
 *
 *****************************************************************************/
int siCommonIsRingActive(unsigned int ept_id)
{
   if(endpoints[ept_id].type == SLIC_TYPE_DAA)
   {
      struct si_channel_info *pDev = &devices[endpoints[ept_id].device].dev.si.daaChannel[endpoints[ept_id].channel];
      vdaaRingDetectStatusType ringStatus;

      /* Using 2nd ring detection method, we need to monitor rdt, rdtp, rdtn  */
      /* Note: When using ring validation enabled mode, rdt is no longer a one-shot timer */
      Vdaa_ReadRingDetectStatus(pDev->pProSlicChan, &ringStatus);

      if(ringStatus.ringDetected && (ringStatus.ringDetectedPos || ringStatus.ringDetectedNeg))
      {
         return TRUE;
      }
   }
   return FALSE;
}


/*****************************************************************************
 *
 * FUNCTION:   siCommonGetLoopCurrent
 *
 * PURPOSE:    Implementation of get loop current API for common ProSlic slics
 *
 * PARAMETERS: ept_id  - id of endpoint
 *
 * RETURNS:    ss_daa_loop type
 *
 *****************************************************************************/
enum ss_daa_loop siCommonGetLoopCurrent(unsigned int ept_id)
{
   enum ss_daa_loop ret = DAA_LOOP_OPEN;

   if(endpoints[ept_id].type == SLIC_TYPE_DAA)
   {
      struct si_channel_info *pDev = &devices[endpoints[ept_id].device].dev.si.daaChannel[endpoints[ept_id].channel];
      char                 vloop;
      short int            iloop;
      int                  vdaaRet;

      vdaaRet = Vdaa_ReadLinefeedStatus(pDev->pProSlicChan, &vloop, &iloop );

      if((iloop * SIDAA_LCS_SCALE_DEN) < (SIDAAOFFHLCMIN * SIDAA_LCS_SCALE_NUM))
      {
         ret = DAA_LOOP_OPEN;
      }
      else if(vdaaRet == RC_VDAA_ILOOP_OVLD)
      {
         /* loop current > 127 mA--overload may exist */
         SSLOG_WARNING("%s: DAA loop current > 127 mA -- overload may exist\n", __FUNCTION__);
      }
   }

   return ret;
}

/*
*****************************************************************************
** FUNCTION:   siWaitLineSettle
**
** PURPOSE:    wait until send mode change allowed
**
** PARAMETERS: pDev  - pointer to channel info.
**
** RETURNS:    none
**
*****************************************************************************
*/
static void siWaitLineSettle( struct si_channel_info* pDev)
{
   int LfRegId,iCnt;
   unsigned int Linefeed;

   LfRegId = ProSLIC_GetLfRegId(pDev->pProSlicChan);
   if( LfRegId >= 0 )
   {
     Linefeed = ProSLIC_ReadReg( pDev->pProSlicChan,(uInt8)LfRegId );  /* Get LINEFEED */
     iCnt=0;
     /* wait to send command until LINEFEED reg bits [2:0]==[6:4] or timeout*/
     while(( Linefeed & LF_MASK ) != ( (Linefeed >> LFS_BIT_OFFSET) & LF_MASK ))
     {
        msleep(5);
        Linefeed = ProSLIC_ReadReg( pDev->pProSlicChan,(uInt8)LfRegId );
        if( ++iCnt > 21 ) /* 105ms time out, 20HZ ring needs max 100ms to settle */
        {
          break;    
        }
     };
   }
   else
   {
      SSLOG_ERR("%s [%d]: LineFeed Reg ID(%d) is invalid!\n", __FUNCTION__, __LINE__,LfRegId);
   }
}

/*
*****************************************************************************
** FUNCTION:   siReadRtpStatus
**
** PURPOSE:    This function gets RTP bit, and take action once RTP bit set
**
** PARAMETERS: pDrv  - pointer to the SLIC driver device structure
**
** RETURNS:    none
**
*****************************************************************************
*/
static void siReadRtpStatus( unsigned int ept_id)
{
   unsigned char rtpDetected;
   struct si_channel_info *pDev = &devices[endpoints[ept_id].device].dev.si.slicChannel[endpoints[ept_id].channel];
   if( pDev->ringBurstBlockFlag )
   {
     return;
   }

   rtpDetected = PROSLIC_LCRRTP_CLEAR;
   if( ProSLIC_ReadRTPStatus(pDev->pProSlicChan,&rtpDetected) == RC_COMPLETE_NO_ERR && rtpDetected == PROSLIC_LCRRTP_SET ) /* Get RTP bit status */
   {
       pDev->ringBurstBlockFlag = true;
       mutex_lock( &pDev->silabsPolRevMutex );
       /* set to LCF/RLCF mode */
       siCommonModeControl( ept_id, pDev->phaseReversalActive == false ? SLIC_MODE_LCF : SLIC_MODE_RLCF );
       mutex_unlock( &pDev->silabsPolRevMutex );
       mod_timer(&pDev->ringtripTimer,jiffies + SILABS_RINGBLOCK_DELAY);
       if( ProSLIC_ClearRTPStatus ( pDev->pProSlicChan ) == RC_IGNORE ) /* clear RTP bit */
       {
          SSLOG_ERR("%s [%d]:Clear_RTP_ERR: Clear RTP bit fails!\n", __FUNCTION__, __LINE__);
       }
   }
}

int __weak siCommonLineTest(unsigned int ept_id, unsigned int test_id, void *data)
{
   SSLOG_WARNING("%s: not implemented\n", __FUNCTION__);
   return 0;
}
