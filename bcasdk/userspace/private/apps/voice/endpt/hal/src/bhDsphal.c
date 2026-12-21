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

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <sched.h>
#include <bcm_dsphal.h>
#include <vd_voice.h>

#include <bosSleep.h>

#include <env.h>
#include <endpoint_api.h>
#include <boardhal.h>
#include <voiceCfg.h>
#include <vrgLog.h>

/* ---- Private Constants and Types -------------------------------------- */
#define DSPHAL_DRIVER_PATH      "/dev/" DSPHAL_DEV_NAME
#define DSPBUF_SIZE             XCFG_CFG_FRAME_SYNC_SAMPLES * sizeof(short)
#define DSPBUF_SIZE_WB          DSPBUF_SIZE * 2

#define array_size(x)       sizeof(x)/sizeof(x[0])
#define RET_ON_ERR(arg)     do {                                       \
      status = arg;                                                    \
      if(status) {                                                     \
         bhLogInfo("%s [%d]: Error - %s\n", __func__, __LINE__,        \
                   strerror(errno));                                   \
         goto err_cleanup_chans;                                       \
      }                                                                \
   } while (0)

#ifdef EGRESS_1KHZ_TONE
static const short onekhz_tone[] = {
   0x0000, 0x3e94, 0x5880, 0x3e94, 0x0000, 0xc16c, 0xa780, 0xc16c
};
# define EGRESS_DEBUG(eg_buf)                                          \
   do {                                                                \
     int j;                                                            \
     short *buf = (short*)eg_buf;                                      \
     for(j = 0; j * 2 < media_chan[i].buffer_size; j++)                \
        buf[j] = onekhz_tone[j & 0x7];                                 \
   } while(0)
#else
# define EGRESS_DEBUG(eg_buf)
#endif /* EGRESS_1KHZ_TONE */

#define IS_DSPHAL_INITIALIZED(x)                                       \
   do {                                                                \
       pthread_mutex_lock(&initDeinitLock);                            \
       if (dsphal_fp ==-1){                                            \
          pthread_mutex_unlock(&initDeinitLock);                       \
          bhLogInfo("%s: dsphal is not initialized yet.", __func__);   \
          return x;                                                    \
       }                                                               \
       pthread_mutex_unlock(&initDeinitLock);                          \
   } while(0)

struct media_chan
{
   pthread_mutex_t       lock;        /* lock for accessing data in this struct */
   int                   fp;          /* file pointer to opened driver instance */
   int                   vhdhdl;      /* LDX VHD associated with this channel */
   struct dsphal_chancfg cfg;         /* DSPHAL channel config data */
   int                   buffer_size; /* Audio buffer size */

};

/* ---- Public Variables ------------------------------------------------- */
VOICE_CARD_PARMS vp;
/* ---- Private Variables ------------------------------------------------ */
static int                dsphal_fp = -1;
static struct media_chan  media_chan[VOICE_MAX_PHYS_ENDPT];
static int                num_chans;

/* The purpose of this mutex is to ensure that initialization phase and
 * deinitialization phase do not occur at the same time.
 */
static pthread_mutex_t    initDeinitLock = PTHREAD_MUTEX_INITIALIZER;

static char               eg_buf[DSPBUF_SIZE_WB];
static char               ing_buf[DSPBUF_SIZE_WB];

/* ---- Private Function Prototypes -------------------------------------- */
extern void halShimIngress(void*, unsigned int);
extern void halShimEgress(void*, unsigned int);
extern int halShimCfgDevice( unsigned int handle, unsigned int enable, unsigned int wideband );
extern void dspcap_egress(unsigned int line, char *buf, int size);
extern void dspcap_ingress(unsigned int line, char *buf, int size);

void __attribute__((weak)) g168_rout(int line, short *buf, int size) { }
void __attribute__((weak)) g168_rin(int line, short *buf, int size) { }
void __attribute__((weak)) g168_sout(int line, short *buf, int size) { }
void __attribute__((weak)) g168_sin(int line, short *buf, int size) { }


/* ---- Functions -------------------------------------------------------- */
/****************************************************************************
** FUNCTION:      boardHalDspHalInit
**
** PURPOSE:       Initialization of the DSP HAL driver.
**
** PARAMETERS:    None.
**
** RETURNS:       0 on success, -1 on failure.
**
****************************************************************************/
int boardHalDspHalInit(void)
{
   int ret = -1;
   int i;

   bhLogInfo("%s: Starting...\n", __func__);

   /* Lock Dsp Hal init phase */
   pthread_mutex_lock(&initDeinitLock);
   
   /* Open the DSPHAL driver */
   if(dsphal_fp > 0)
   {
      pthread_mutex_unlock(&initDeinitLock);
      return 0;
   }
   dsphal_fp = open(DSPHAL_DRIVER_PATH, O_RDWR);
   if(dsphal_fp < 0)
   {
      bhLogErr("%s: unable to open driver - %d\n", __func__, dsphal_fp);
      goto out;
   }

   if(ioctl(dsphal_fp, DSPHAL_CMD_GETVDCPARAMS, &vp))
   {
      bhLogErr("%s: error during getting voice daughter card parameter - %s\n", __func__, strerror(errno));
      goto err_close_fp;
   }

   /* Setup the DSP tick rate */
   if(ioctl(dsphal_fp, DSPHAL_CMD_SETDSPRATE, XCFG_CFG_FRAME_SYNC_SAMPLES / 8))
   {
      bhLogErr("%s: unable to set DSP rate\n", __func__);
      goto err_close_fp;
   }

   /* Retrieve the number of channels */
   num_chans = ioctl(dsphal_fp, DSPHAL_CMD_GETNUMEPT);
   bhLogDebug("%s: Configuring %d endpoints\n", __func__, num_chans);

   memset(media_chan, 0, sizeof(media_chan));
   for(i = 0; i < num_chans; i++)
   {
      /* Setup the media structures */
      if(pthread_mutex_init(&media_chan[i].lock, NULL))
      {
         bhLogErr("%s: unable to allocate lock for channel %d\n", __func__, i);
         goto err_cleanup_chans;
      }

      /* Open channel */
      media_chan[i].fp = open(DSPHAL_DRIVER_PATH, O_RDWR);
      if(media_chan[i].fp < 0)
      {
         bhLogErr("%s: unable to open driver for channel %d\n", __func__, i);
         goto err_cleanup_chans;
      }

      /* Retrieve channel config */
      media_chan[i].cfg.id = i;
      if(ioctl(media_chan[i].fp, DSPHAL_CMD_GETCHANCFG, &media_chan[i].cfg))
      {
         bhLogErr("%s: unable to get media cfg for channel %d\n", __func__, i);
         goto err_cleanup_chans;
      }

      if(media_chan[i].cfg.rate == DSPHAL_RATE_16KHZ)
         media_chan[i].buffer_size = DSPBUF_SIZE_WB;
      else
         media_chan[i].buffer_size = DSPBUF_SIZE;

      /* Initialize channel */
      if(ioctl(media_chan[i].fp, DSPHAL_CMD_INIT, i))
      {
         bhLogErr("%s: unable to initialize channel %d\n", __func__, i);
         goto err_cleanup_chans;
      }

      /* Setup the channel in the DSP */
      if(halShimCfgDevice(i, 1, (media_chan[i].cfg.rate == DSPHAL_RATE_16KHZ)))
      {
         bhLogErr("%s: Unable to initialize halshim for channel %d\n", __func__, i);
         goto err_cleanup_chans;
      }
   }

   /* Start the DSP ticks on the driver */
   if(ioctl(dsphal_fp, DSPHAL_CMD_SETTICKENABLE, 1))
      bhLogErr("%s: Unable to enable DSP tick!\n", __func__);
   
   if(ioctl(dsphal_fp, DSPHAL_CMD_SETVOICEIDLE, 0))
      bhLogErr("%s: Unable to set voice to  non-idle!\n", __func__);

   /* Init phase complete, release lock */
   pthread_mutex_unlock(&initDeinitLock);

   bhLogInfo("%s: Finished\n", __func__);
   return 0;

err_cleanup_chans:
   for(i--; i >= 0; i--)
   {
      if(media_chan[i].fp > 0)
         close(media_chan[i].fp);
      halShimCfgDevice(i, 0, 0);

      pthread_mutex_destroy(&media_chan[i].lock);
   }
err_close_fp:
   close(dsphal_fp);
out:
   dsphal_fp = -1;
   pthread_mutex_unlock(&initDeinitLock);
   bhLogErr("%s: Failed\n", __func__);
   return ret;
}


/****************************************************************************
** FUNCTION:      boardHalDspHalDeinit
**
** PURPOSE:       Deinitialize the DSP HAL driver.
**
** PARAMETERS:    None.
**
** RETURNS:       Nothing.
**
****************************************************************************/
void boardHalDspHalDeinit(void)
{
   int i;
   IS_DSPHAL_INITIALIZED();
   /* Lock deinitialization phase */
   pthread_mutex_lock(&initDeinitLock);

   for(i = 0; i < array_size(media_chan); i++)
   {
      pthread_mutex_lock(&media_chan[i].lock);

      if(media_chan[i].fp > 0)
         close(media_chan[i].fp);
      halShimCfgDevice(i, 0, 0);

      pthread_mutex_unlock(&media_chan[i].lock);
      pthread_mutex_destroy(&media_chan[i].lock);
   }

   close(dsphal_fp);
   dsphal_fp = -1;

   /* Deinitialization complete, unlock */
   pthread_mutex_unlock(&initDeinitLock);
}


/****************************************************************************
** FUNCTION:      boardHalDspHalWaitTick
**
** PURPOSE:       Wait for the DSPHAL driver to signal a 'tick' to trigger the
**                DSP.
**
** PARAMETERS:    None.
**
** RETURNS:       0 on success, non-zero otherwise
**
****************************************************************************/
int boardHalDspHalWaitTick(void)
{
   IS_DSPHAL_INITIALIZED(1);

   return ioctl(dsphal_fp, DSPHAL_CMD_WAITTICK);
}


/****************************************************************************
** FUNCTION:      boardHalGetNumEndpoints
**
** PURPOSE:       Retrieve the number of endpoints configured in the system
**
** PARAMETERS:    None.
**
** RETURNS:       Number of endpoints
**
****************************************************************************/
int boardHalGetNumEndpoints(void)
{
   int ret = 0;
   int fp = open(DSPHAL_DRIVER_PATH, O_RDWR);
   if ( fp >= 0 )
   {
      ret = ioctl(fp, DSPHAL_CMD_GETNUMEPT);
      close(fp);
   }
   return ret;
}


/****************************************************************************
** FUNCTION:      boardHalGetNumTypeEndpoints
**
** PURPOSE:       Retrieve the number of a specific kind of endpoint
**
** PARAMETERS:    type - type of endpoint
**
** RETURNS:       Number of endpoints
**
****************************************************************************/
int boardHalGetNumTypeEndpoints(enum dh_type type)
{
   int i, epts, ret = 0;
   int fp = open(DSPHAL_DRIVER_PATH, O_RDWR);
   if (fp < 0)
   {
      bhLogErr("%s: error opening %s - %s\n",
         __func__, DSPHAL_DRIVER_PATH, strerror(errno));
   }
   else
   {
      epts = ioctl(fp, DSPHAL_CMD_GETNUMEPT);
      for(i = 0; i < epts; i++)
      {
         struct dsphal_chancfg chan;
         chan.id = i;
         ioctl(fp, DSPHAL_CMD_GETCHANCFG, &chan);
         if(chan.type == type)
            ret++;
      }
      close(fp);
   }
   return ret;
}


/****************************************************************************
** FUNCTION:      boardHalIsType
**
** PURPOSE:       Check whether the given endpoint is of the type specified
**
** PARAMETERS:    ept  - endpoint id
**                type - type of endpoint
**
** RETURNS:       Number of endpoints
**
****************************************************************************/
int boardHalIsType(int ept, enum dh_type type)
{
   int ret;

   if(ept < 0 || ept >= num_chans || media_chan[ept].fp <= 0)
      return 0;

   pthread_mutex_lock(&media_chan[ept].lock);

   ret = (media_chan[ept].cfg.type == type);

   pthread_mutex_unlock(&media_chan[ept].lock);
   return ret;
}


/****************************************************************************
** FUNCTION:      boardHalSetClearChannel
**
** PURPOSE:       Sets the clear-channel mode for the given endpoint
**
** PARAMETERS:    ept     - endpoint id
**                enabled - 1 to enable, 0 to disable
**
** RETURNS:       Nothing.
**
****************************************************************************/
void boardHalSetClearChannel(int ept, int enabled)
{
   struct dsphal_cmdenable arg;

   arg.id     = ept;
   arg.enable = enabled;

   int ret = ioctl(dsphal_fp, DSPHAL_CMD_SETCLEARCHAN, &arg);
   if (ret < 0)
   {
      bhLogErr("%s: error during ioctl - %s\n", __func__, strerror(errno));
   }
}


/****************************************************************************
** FUNCTION:      boardHalChannelSetEnable
**
** PURPOSE:       Enable audio processing on the given channel
**
** PARAMETERS:    ept     - endpoint id
**
** RETURNS:       Nothing.
**
****************************************************************************/
void boardHalChannelSetEnable(int ept, int enable)
{
   struct dsphal_cmdenable arg;

   arg.id     = ept;
   arg.enable = enable;

   bhLogInfo("%s: %sabling ept %d\n", __func__, enable ? "En" : "Dis", ept);
   int ret = ioctl(dsphal_fp, DSPHAL_CMD_ENABLE, &arg);
   if (ret < 0)
   {
      bhLogErr("%s: error during ioctl - %s\n", __func__, strerror(errno));
   }
}

/****************************************************************************
** FUNCTION:      boardHalDsphalSetLogLevel
**
** PURPOSE:       Set the logging level for the DSPHAL module
**
** PARAMETERS:    level - log level (from 0 to 7)
**
** RETURNS:       Nothing.
**
****************************************************************************/
void boardHalDsphalSetLogLevel(int level)
{
   int fp = open(DSPHAL_DRIVER_PATH, O_RDWR);
   if (fp < 0)
   {
      bhLogErr("%s: error opening %s - %s\n",
         __func__, DSPHAL_DRIVER_PATH, strerror(errno));
   }
   else
   {
      if(ioctl(fp, DSPHAL_CMD_SETLOGLEVEL, level) < 0)
      {
         bhLogErr("%s: error during ioctl - %s\n", __func__, strerror(errno));
      }
      close(fp);
   }
}

/****************************************************************************
** FUNCTION:   boardHalSetVoiceIdle
**
** PURPOSE:    Tells the drivers whether voice is idle or not
**
** PARAMETERS: idle - 1 if idle, 0 if active
**
** RETURNS:    Nothing
**
****************************************************************************/
void boardHalSetVoiceIdle(int idle)
{
   int fp = open(DSPHAL_DRIVER_PATH, O_RDWR);
   if (fp < 0)
   {
      bhLogErr("%s: error opening %s - %s\n",
         __func__, DSPHAL_DRIVER_PATH, strerror(errno));
   }
   else
   {
      if(ioctl(fp, DSPHAL_CMD_SETVOICEIDLE, idle) < 0)
      {
         bhLogErr("%s: error during ioctl - %s\n", __func__, strerror(errno));
      }
      close(fp);
   }
}

/****************************************************************************
** FUNCTION:   boardHalChannelGetRate
**
** PURPOSE:    Returns the sample rate, in KHz, of the specified channel
**
** PARAMETERS: ept  - endpoint id
**
** RETURNS:    rate, in KHz.
**
****************************************************************************/
int boardHalGetChannelRate(int ept)
{
   int ret;

   if(ept < 0 || ept >= num_chans || media_chan[ept].fp <= 0)
      return 0;

   pthread_mutex_lock(&media_chan[ept].lock);

   ret = (media_chan[ept].cfg.rate == DSPHAL_RATE_16KHZ) ? 16 : 8;

   pthread_mutex_unlock(&media_chan[ept].lock);
   return ret;
}

/* This function is called when we invoke the DSP to process any ingress
 * buffers/audio queues */
void lhapiProcessIngress(void)
{
   int i;
   IS_DSPHAL_INITIALIZED();
   for(i = 0; i < num_chans; i++)
   {
      memset(ing_buf, 0, sizeof(ing_buf));

      /* Read directly from the driver */
      pthread_mutex_lock(&media_chan[i].lock);
      if (read(media_chan[i].fp, &ing_buf[0], media_chan[i].buffer_size) < 0)
      {
         bhLogErr("%s: error during read - %s\n", __func__, strerror(errno));
      }
      pthread_mutex_unlock(&media_chan[i].lock);

      g168_sin(i, (short *)ing_buf, media_chan[i].buffer_size);
      dspcap_ingress(i, &ing_buf[0], media_chan[i].buffer_size);
      halShimIngress(&ing_buf[0], i);
   }
}

/* This function is called when we invoke the DSP to process any egress
 * buffers/audio queues */
void lhapiProcessEgress(void)
{
   int i;
   for(i = 0; i < num_chans; i++)
   {
      /* Write directly to the driver */
      halShimEgress(&eg_buf[0], i);
      EGRESS_DEBUG(eg_buf);
      dspcap_egress(i, &eg_buf[0], media_chan[i].buffer_size);
      g168_rout(i, (short *)eg_buf, media_chan[i].buffer_size);

      pthread_mutex_lock(&media_chan[i].lock);
      write(media_chan[i].fp, &eg_buf[0], media_chan[i].buffer_size);
      pthread_mutex_unlock(&media_chan[i].lock);
   }
}
