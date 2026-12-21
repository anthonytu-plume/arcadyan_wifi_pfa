/****************************************************************************
*
*  <:copyright-BRCM:2016:proprietary:voice
*  
*     Copyright (c) 2016 Broadcom
*     All Rights Reserved
*  
*   This program is the proprietary software of Broadcom and/or its
*   licensors, and may only be used, duplicated, modified or distributed pursuant
*   to the terms and conditions of a separate, written license agreement executed
*   between you and Broadcom (an "Authorized License").  Except as set forth in
*   an Authorized License, Broadcom grants no license (express or implied), right
*   to use, or waiver of any kind with respect to the Software, and Broadcom
*   expressly reserves all rights in and to the Software and all intellectual
*   property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*   NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*   BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*  
*   Except as expressly set forth in the Authorized License,
*  
*   1. This program, including its structure, sequence and organization,
*      constitutes the valuable trade secrets of Broadcom, and you shall use
*      all reasonable efforts to protect the confidentiality thereof, and to
*      use this information only in connection with your use of Broadcom
*      integrated circuit products.
*  
*   2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*      AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*      WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*      RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*      ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*      FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*      COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*      TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*      PERFORMANCE OF THE SOFTWARE.
*  
*   3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*      ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*      INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*      WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*      IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*      OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*      SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*      SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*      LIMITED REMEDY.
*  :>
*
****************************************************************************/

/* --- Includes ---------------------------------------------------------- */
#include <stdio.h>
#include <pthread.h>
#include <time.h>
#include <string.h>

#include <endpoint_api.h>
#include <env.h>
#include <endpt.h>
#include <codec.h>
#include <boardhal.h>

#include <hapi.h>

#include <hdspRm.h>

#include <istw.h>
#include <vrgEndptCfg.h>
#include <vrgLog.h>


/* --- Constants and Types ----------------------------------------------- */
#define VHD_INVALID                 -1

#define istwLog(fmt, ...)        voiceLog(VOICE_MODULE_ISTW, VOICE_LOGLEVEL_ALWAYS,  __FUNCTION__, fmt, ##__VA_ARGS__)
#define istwLogEmerg(fmt, ...)   voiceLog(VOICE_MODULE_ISTW, VOICE_LOGLEVEL_EMERG,   __FUNCTION__, fmt, ##__VA_ARGS__)
#define istwLogCrit(fmt, ...)    voiceLog(VOICE_MODULE_ISTW, VOICE_LOGLEVEL_CRIT,    __FUNCTION__, fmt, ##__VA_ARGS__)
#define istwLogAlert(fmt, ...)   voiceLog(VOICE_MODULE_ISTW, VOICE_LOGLEVEL_ALERT,   __FUNCTION__, fmt, ##__VA_ARGS__)
#define istwLogErr(fmt, ...)     voiceLog(VOICE_MODULE_ISTW, VOICE_LOGLEVEL_ERROR,   __FUNCTION__, fmt, ##__VA_ARGS__)
#define istwLogWarning(fmt, ...) voiceLog(VOICE_MODULE_ISTW, VOICE_LOGLEVEL_WARNING, __FUNCTION__, fmt, ##__VA_ARGS__)
#define istwLogNotice(fmt, ...)  voiceLog(VOICE_MODULE_ISTW, VOICE_LOGLEVEL_NOTICE,  __FUNCTION__, fmt, ##__VA_ARGS__)
#define istwLogInfo(fmt, ...)    voiceLog(VOICE_MODULE_ISTW, VOICE_LOGLEVEL_INFO,    __FUNCTION__, fmt, ##__VA_ARGS__)
#define istwLogDebug(fmt, ...)   voiceLog(VOICE_MODULE_ISTW, VOICE_LOGLEVEL_DEBUG,   __FUNCTION__, fmt, ##__VA_ARGS__)

#define array_size(x)               sizeof(x)/sizeof((x)[0])

struct idle_state
{
   int             vhd;
   int             idle;

   int             forced_active;
   int             in_signalling;
   struct timespec time_last_evt;
};

#if BRCM_VOICE_LOW_POWER_IDLE
/* --- Function Declarations --------------------------------------------- */
static struct idle_state *istw_get_state(int vhd);
static int timediffms(struct timespec *tm);

/* --- Variables --------------------------------------------------------- */
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
struct idle_state idle_state[VOICE_MAX_CNX +
                             XCFG_VHD_NUM_LINE_VHDS +
                             XCFG_VHD_NUM_PSTN_VHDS + 2];
static int idle = 0;
#endif /* BRCM_VOICE_LOW_POWER_IDLE */

/*****************************************************************************
*  FUNCTION:   vrgEndptIstwInit
*
*  PURPOSE:    Initialize the Idle State Watchdog 
*
*  PARAMETERS: none
*
*  RETURNS:    none
*****************************************************************************/
void vrgEndptIstwInit(void)
{
#if BRCM_VOICE_LOW_POWER_IDLE
   int i;

   pthread_mutex_lock(&lock);

   memset(idle_state, 0, sizeof(idle_state));
   for(i = 0; i < array_size(idle_state); i++)
      idle_state[i].vhd = VHD_INVALID;

   pthread_mutex_unlock(&lock);
#endif
}

/*****************************************************************************
*  FUNCTION:   vrgEndptProcessIdle
*
*  PURPOSE:    Handle checking for idle status of the endpoint. If idle, put
*              endpoint into low power mode.
*
*  PARAMETERS: none
*
*  RETURNS:    none
*****************************************************************************/
void vrgEndptProcessIdle(void)
{
#if BRCM_VOICE_LOW_POWER_IDLE
   int i, active = 0;

   pthread_mutex_lock(&lock);
   if(idle)
      goto out;

   for(i = 0; i < array_size(idle_state); i++)
   {
      struct idle_state *st = &idle_state[i];
      if(st->vhd == VHD_INVALID || st->idle)
         continue;

      active = 1;
      if(!st->forced_active && !st->in_signalling &&
            timediffms(&st->time_last_evt) >= IDLE_TIMEOUT_MS)
      {
         istwLogInfo("%s: vhd 0x%x going idle\n", __func__, st->vhd);
         st->idle = 1;
#if 0
/* Disabling/Enabling VHD has the risk to cause one way delay built-up gradually.
 * As a workaround, don't call this function until a proper solution is available
 * to disable/enable a VHD.
 */
         pthread_mutex_unlock(&lock);
         hdspRmSetVhdProcessing(st->vhd, (HAPI_RM_DIRECTION_INGRESS | HAPI_RM_DIRECTION_EGRESS), 0);
         pthread_mutex_lock(&lock);
#endif
      }
   }

   /* Disable voice if everything is idle */
   if(!active)
   {
      istwLogNotice("%s: System going idle\n", __func__);
      idle = 1;
      pthread_mutex_unlock(&lock);
#ifndef BUILD_AVS_DEVICE_SDK
      /* ALSA driver rely on DSP tick to work, so turn on idle mode will kill ALSA driver */
      boardHalSetVoiceIdle(1);
#endif
      return;
   }

out:
   pthread_mutex_unlock(&lock);
#endif /* BRCM_VOICE_LOW_POWER_IDLE */
}


/*****************************************************************************
*  FUNCTION:   istwEvent
*
*  PURPOSE:    Process external events for items that need to wakeup the
*              endpoint.
*
*  PARAMETERS: vhd - VHD for which this event occurs
*              evt - ISTW event (defined in vrgEndptPrivate.h)
*              val - whether or not this event should keep the vhd alive
*
*  RETURNS:    none
*****************************************************************************/
void istwEvent(int vhd, enum ISTW_EVENT evt, int val)
{
#if BRCM_VOICE_LOW_POWER_IDLE
   struct idle_state *state;
   int old_state_idle = 0;

   pthread_mutex_lock(&lock);

   state = istw_get_state(vhd);
   if(!state)
   {
      pthread_mutex_unlock(&lock);
      return;
   }

   /* Update state type first */
   old_state_idle = state->idle;
   state->idle    = 0;
   if(evt == ISTW_FORCED_ACTIVE)
      state->forced_active = val;
   else if(evt == ISTW_SIGNALLING)
      state->in_signalling = val;

   /* Save timestamp of last activity if we are not forced active */
   if(!state->forced_active && !state->in_signalling)
      clock_gettime(CLOCK_MONOTONIC, &state->time_last_evt);

   /* Re-enable voice upon reception of any event */
   if(idle)
   {
      istwLogNotice("%s: System going active\n", __func__);
      idle = 0;
      pthread_mutex_unlock(&lock);
      boardHalSetVoiceIdle(0);
      pthread_mutex_lock(&lock);
   }

   pthread_mutex_unlock(&lock);

   if(old_state_idle)
   {
      istwLogInfo("%s: vhd 0x%x going active\n", __func__, vhd);
#if 0
/* Disabling/Enabling VHD has the risk to cause one way delay built-up gradually.
 * As a workaround, don't call this function until a proper solution is available
 * to disable/enable a VHD.
 */
      if(vhd != VHD_GLOBAL_ID)
         hdspRmSetVhdProcessing(vhd, (HAPI_RM_DIRECTION_INGRESS | HAPI_RM_DIRECTION_EGRESS), 1);
#endif
   }
#endif /* BRCM_VOICE_LOW_POWER_IDLE */
}


/*****************************************************************************
*  FUNCTION:   istwPrintState
*
*  PURPOSE:    Show the internal idle state table
*
*  PARAMETERS: none
*
*  RETURNS:    none
*****************************************************************************/
void istwPrintState(void)
{
#if BRCM_VOICE_LOW_POWER_IDLE
   int i, j = 0;
   struct idle_state list[array_size(idle_state)] = { 0 };

   pthread_mutex_lock(&lock);
   for(i = 0; i < array_size(idle_state); i++)
   {
      if(idle_state[i].vhd != VHD_INVALID)
      {
         list[j] = idle_state[i];
         j++;
      }
   }
   pthread_mutex_unlock(&lock);

   istwLog("|    VHD     | Idle | For | Sig |\n");
   istwLog("|============|======|=====|=====|\n");
   for(i = 0; i < j; i++)
      istwLog("| 0x%-8x |  %-1d   |  %-1d  |  %-1d  |\n", list[i].vhd,
              list[i].idle, list[i].forced_active, list[i].in_signalling);
   istwLog("\n");
   istwLog("  Total count: %d VHDs tracked\n\n", j);
#endif
}

#if BRCM_VOICE_LOW_POWER_IDLE
static struct idle_state *istw_get_state(int vhd)
{
   int i;

   /* Ignore tracking the resource manager */
   if((vhd & 0xff) == HAPIRESMAN || (vhd & 0xff) == HAPI_HOST_RESMAN)
      return NULL;

   /* If we have an entry already, return it.
    * If we don't have an entry, create one */
   for(i = 0; i < array_size(idle_state); i++)
   {
      if(idle_state[i].vhd == vhd)
         return &idle_state[i];
   }
   for(i = 0; i < array_size(idle_state); i++)
   {
      if(idle_state[i].vhd == VHD_INVALID)
      {
         idle_state[i].vhd = vhd;
         return &idle_state[i];
      }
   }

   return NULL;
}

static int timediffms(struct timespec *tm)
{
   struct timespec cur;
   unsigned int msec;

   clock_gettime(CLOCK_MONOTONIC, &cur);

   msec =  (cur.tv_sec - tm->tv_sec) * 1000;
   msec += (cur.tv_nsec - tm->tv_nsec) / 1000000;

   return msec;
}
#endif /* BRCM_VOICE_LOW_POWER_IDLE */
