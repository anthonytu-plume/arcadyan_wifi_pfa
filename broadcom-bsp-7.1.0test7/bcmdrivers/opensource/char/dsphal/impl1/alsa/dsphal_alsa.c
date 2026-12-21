/****************************************************************************
 *
 * <:copyright-BRCM:2015:DUAL/GPL:standard
 *
 *    Copyright (c) 2015 Broadcom
 *    All Rights Reserved
 *
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 *
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 *
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 *
 * :>
 *
 ***************************************************************************/

#include <dsphal.h>

#include <linux/kthread.h>
#include <linux/kernel.h>
#include <linux/delay.h>
#include <linux/slab.h>
#include <linux/wait.h>
#include <linux/sched.h>
#include <linux/mutex.h>
#include <sound/pcm.h>

#include <dsphal_alsa.h>


#define PCM_MS_PER_TICK            10
#define PCM_FRAMESYNC_RATE         8000
#define NUM_BUF_PER_CHAN           2 /* double-buffer scheme */
#define PCM_BYTES_PER_SAMPLE       sizeof(uint16_t)
#define PCM_SAMPLES_PER_FRAME_WB   2
#define PCM_FRAMES_PER_MS          (PCM_FRAMESYNC_RATE/1000)
#define PCM_FRAMES_PER_TICK        (PCM_FRAMES_PER_MS * PCM_MS_PER_TICK)
#define PCM_FRAME_BUF_SIZE(size)   ((size + 7) & (~7)) /* must be multiple of 8 bytes */
#define PCM_BYTES_PER_MS           (PCM_BYTES_PER_SAMPLE*PCM_SAMPLES_PER_FRAME_WB*PCM_FRAMES_PER_MS)


/****************************************************************************
 * Local function declaration
 ****************************************************************************/
static int  alsa_init(void);
int         alsa_deinit(void);
static int  alsa_config_channel(struct dhchancfg *cfg);
static int  alsa_deconfig_channel(struct dhchancfg *cfg);
static int  alsa_open_channel(struct dhchancfg *cfg, int count);
static int  alsa_release_channel(struct dhchancfg *cfg, int count);
static void alsa_process_dsp_pcm( int direction, char *buf );

/****************************************************************************
 * Variables
 ****************************************************************************/

static VD_VOICE_DEVICE  virtual_dev = {
    .voiceDeviceType    = VD_EDECT1,     /* set virtual device as external dect */
    .audioInterfaceType = VD_VDTYPE_AUDIO,
    .spiCtrl.spiDevId   = -1,               /* no spi control */
    .requiresReset      = VD_RESET_NOT_REQUIRED, /* no reset */
    .channel[0].id      = 0,
    .channel[0].status  = VD_VC_ACTIVE,
    .channel[0].type    = VD_VCTYPE_AUDIO,
    .channel[0].sampleComp = VD_VC_COMP_LINEAR,
    .channel[0].sampleRate = VD_VC_16KHZ,
    .channel[1].id      = 1,
    .channel[1].status  = VD_VC_INACTIVE,
};

struct intf_hdlrs alsa_hdlr_table = {
    .init       = alsa_init,
    .deinit     = alsa_deinit,
    .config     = alsa_config_channel,
    .deconfig   = alsa_deconfig_channel,
    .open       = alsa_open_channel,
    .release    = alsa_release_channel,
};

volatile struct dh_alsa_chan_priv *alsa_cfg = NULL;
static unsigned int alsa_count = 0;
char   playback_buf[PCM_BYTES_PER_SAMPLE * PCM_SAMPLES_PER_FRAME_WB * PCM_FRAMES_PER_TICK+1];
char   capture_buf[PCM_BYTES_PER_SAMPLE * PCM_SAMPLES_PER_FRAME_WB * PCM_FRAMES_PER_TICK+1];
/****************************************************************************
 * Function implementation
 ****************************************************************************/
/* alsa tick handler will run within ISR context */
int alsa_tick_handler(void)
{ 
    struct dhchancfg  *alsa_chan_cfg = NULL;

    if( alsa_cfg == NULL )
        return 0 ;

    alsa_chan_cfg = alsa_cfg->cfg;
    if(alsa_chan_cfg == NULL)
    {
        return 0;
    }

    if(!alsa_chan_cfg->configured)
        return 0;

    memset(capture_buf, 0, sizeof(capture_buf));
    memset(playback_buf, 0, sizeof(playback_buf));

    if(tick_enabled)
    {
        /* move egress samples from DSP to temp buffer */
        dh_copy_egress(alsa_chan_cfg, capture_buf, PCM_BYTES_PER_MS*dsp_rate);
    }

    alsa_process_dsp_pcm( SNDRV_PCM_STREAM_CAPTURE, capture_buf );

    alsa_process_dsp_pcm( SNDRV_PCM_STREAM_PLAYBACK, playback_buf );

    if(tick_enabled)
    {
        /* move playback samples to DSP buffer */
        dh_copy_ingress(alsa_chan_cfg, playback_buf, PCM_BYTES_PER_MS*dsp_rate);
    }

    return 0;  
}

/*****************************************************************************
 *  FUNCTION:   alsa_init
 *
 *  PURPOSE:    Handle initialization of ALSA loopback block
 *
 *  PARAMETERS: none
 *
 *  RETURNS:    0 on success, error otherwise
 *
 *****************************************************************************/
int alsa_init()
{
    return alsa_card_dummy_init();
}


/*****************************************************************************
 *  FUNCTION:   alsa_deinit
 *
 *  PURPOSE:    Handle deinitialization of ALSA loopback block
 *
 *  PARAMETERS: none
 *
 *  RETURNS:    0 on success, error otherwise
 *
 *****************************************************************************/
int alsa_deinit()
{
    alsa_card_dummy_exit();
    return 0;
}


/*****************************************************************************
 *  FUNCTION:   alsa_config_channel
 *
 *  PURPOSE:    Handle configuring the PCM channel prior to opening/releasing
 *
 *  PARAMETERS: cfg - channel configuration
 *
 *  RETURNS:    0 on success, error otherwise
 *
 *****************************************************************************/
int alsa_config_channel(struct dhchancfg *cfg)
{
    struct dh_alsa_chan_priv *priv;
    unsigned long flags;

    DHLOG_DEBUG("%s: channel %d\n", __func__, cfg->id);

    /* Setup the channel's private data */
    priv = kzalloc(sizeof(*priv), GFP_KERNEL);
    if(!priv)
        return -ENOMEM;

    spin_lock_init( &priv->lock);
    priv->playback_pcm = NULL;
    priv->capture_pcm = NULL;
    clear_bit( DH_ALSA_PLAYBACK_SHIFT, &priv->valid );
    clear_bit( DH_ALSA_CAPTURE_SHIFT, &priv->valid );

    priv->cfg = cfg;
    alsa_cfg  = priv;

    spin_lock_irqsave(&cfg->lock, flags);
    cfg->priv = priv;
    cfg->configured = 1;
    spin_unlock_irqrestore(&cfg->lock, flags);

    alsa_count++;

    return 0;
}


/*****************************************************************************
 *  FUNCTION:   alsa_deconfig_channel
 *
 *  PURPOSE:    Handle configuring the PCM channel prior to opening/releasing
 *
 *  PARAMETERS: cfg    - channel configuration
 *
 *  RETURNS:    0 on success, error otherwise
 *
 *****************************************************************************/
int alsa_deconfig_channel(struct dhchancfg *cfg)
{
    struct dh_alsa_chan_priv *priv = NULL;
    unsigned long flags;

    DHLOG_DEBUG("%s: channel %d\n", __func__, cfg->id);

    alsa_count--;

    if(!alsa_count)
        goto free_chan_data;

free_chan_data:
    /* Free any private channel data */
    spin_lock_irqsave(&cfg->lock, flags);

    priv = (struct dh_alsa_chan_priv *)cfg->priv;
    cfg->configured = 0;
    cfg->priv = NULL;

    spin_unlock_irqrestore(&cfg->lock, flags);

    alsa_cfg = NULL;
    if(priv)
    {
        kfree(priv);
    }

    return 0;
}


/*****************************************************************************
 *  FUNCTION:   alsa_open_channel
 *
 *  PURPOSE:    Handle opening the ALSA loopback channel
 *
 *  PARAMETERS: cfg    - channel configuration
 *              count  - number of active channels (after adding current)
 *
 *  RETURNS:    0 on success, error otherwise
 *
 *****************************************************************************/
int alsa_open_channel(struct dhchancfg *cfg, int count)
{
    struct dh_alsa_chan_priv *priv = cfg->priv;
    (void)cfg;
    (void)count;

    DHLOG_DEBUG("%s: channel %d\n", __func__, cfg->id);

    set_bit( DH_ALSA_IN_SHIFT, &priv->valid );
    set_bit( DH_ALSA_EG_SHIFT, &priv->valid );
    /* mark the loopback cable as source and sink are ready on dsphal side */

    return 0;
}


/*****************************************************************************
 *  FUNCTION:   alsa_release_channel
 *
 *  PURPOSE:    Handle releasing the given ALSA loopback channel
 *
 *  PARAMETERS: cfg    - channel configuration
 *              count  - number of active channels (after removing current)
 *
 *  RETURNS:    0 on success, error otherwise
 *
 *****************************************************************************/
int alsa_release_channel(struct dhchancfg *cfg, int count)
{
    struct dh_alsa_chan_priv *priv = cfg->priv;
    (void)cfg;
    (void)count;

    DHLOG_DEBUG("%s: channel %d\n", __func__, cfg->id);

    /* mark the loopback cable as source and sink are disabled on dsphal side */
    clear_bit( DH_ALSA_IN_SHIFT, &priv->valid );
    clear_bit( DH_ALSA_EG_SHIFT, &priv->valid );

    return 0;
}

/*****************************************************************************
 *  FUNCTION:   dh_add_boardparm_channel
 *
 *  PURPOSE:    Added virtual device and channel in boardparm table for alsa dev
 *              which read by dsphal core
 *
 *  PARAMETERS: vp - voice board parmaeter table, global variable
 *              define in dsphal_core.c
 *
 *  RETURNS:    0 on success, error otherwise
 *
 *****************************************************************************/
int dh_add_boardparm_channel(void)
{
    int  i, j, id = -1;
    VD_VOICE_DEVICE *vd = NULL;

    /* find empty device */
    for( i = 0; i < VD_MAX_VOICE_DEVICES; i++ )
    {
        if( vp.voiceDevice[i].voiceDeviceType == VD_NONE ){
            vd = &(vp.voiceDevice[i]);
            break;
        }
    }

    /* find max channel id */
    for( i = 0; i < VD_MAX_VOICE_DEVICES; i++ )
    {
        if( vp.voiceDevice[i].voiceDeviceType != VD_NONE ){
            for( j = 0; j < VD_MAX_CHANNELS_PER_DEVICE; j++ )
            {
                if(vp.voiceDevice[i].channel[j].status == VD_VC_ACTIVE)
                    id = vp.voiceDevice[i].channel[j].id;
            }

        }
    }

    /* create new virtual device */
    if( vd ){
        id++;
        virtual_dev.channel[0].id = id;
        /* copy final device configuration to boardparm */
        memcpy(vd, (const void*)&virtual_dev, sizeof(virtual_dev));

        DHLOG_NOTICE("%s: create virtual device at %d, channel id %d.\n", __func__, i, id);
    }
    else{
        DHLOG_ALERT("%s: error creating virtual device\n", __func__);
        return -EINVAL;
    }

    return 0;
}

static void alsa_process_dsp_pcm( int direction, char *buf )
{
    struct alsa_dsp_pcm *dpcm = NULL; 
    struct snd_pcm_runtime *runtime;
    struct snd_pcm_substream *substream;
    char *src = NULL;
    char *dst = NULL;
    unsigned int src_off = 0;
    unsigned int dst_off = 0;
    unsigned int src_size = 0;
    unsigned int dst_size = 0;
    int elapsed = 0;
    unsigned long flags;
    unsigned long delta, bytes;

    /* aquire the dh_alsa_chan_priv lock to prevent dpcm structure
     * been released during process.
     */
    spin_lock_irqsave(&alsa_cfg->lock, flags);
    if( test_bit(DH_ALSA_PLAYBACK_SHIFT, (void *)&alsa_cfg->valid) != 0 && 
            direction == SNDRV_PCM_STREAM_PLAYBACK )
    {
        dpcm = alsa_cfg->playback_pcm;
    }
    else if( test_bit(DH_ALSA_CAPTURE_SHIFT, (void *)&alsa_cfg->valid) != 0 && 
            direction == SNDRV_PCM_STREAM_CAPTURE )
    {
        dpcm = alsa_cfg->capture_pcm;
    }
    else /* both direction disabled */
    {
        /* release dh_alsa_chan_cfg lock */
        spin_unlock_irqrestore(&alsa_cfg->lock, flags);
        return;
    }

    /* get substream, runtime structure */
    substream = dpcm->substream;
    runtime = substream->runtime;

    /* hardcode samples size as 5ms 16kHz 16 bit sample */
    bytes = PCM_BYTES_PER_MS * dsp_rate;
    delta = bytes_to_frames(runtime, bytes) * HZ;

    /* aquire the pcm lock */
    spin_lock(&dpcm->lock);

    if( direction == SNDRV_PCM_STREAM_PLAYBACK )
    {
        /* copy from ALSA to DSP */
        src = runtime->dma_area;
        src_off = frames_to_bytes(runtime, dpcm->frac_pos/HZ);
        src_size = frames_to_bytes( runtime, dpcm->frac_buffer_size/HZ);
        dst = buf;
        dst_off = 0;
        dst_size = bytes;
    }
    else
    {
        /* copy from DSP to ALSA */
        src = buf;
        src_off = 0;
        src_size = bytes;
        dst = runtime->dma_area;
        dst_off = frames_to_bytes(runtime, dpcm->frac_pos/HZ);
        dst_size = frames_to_bytes( runtime, dpcm->frac_buffer_size/HZ);
    }

    /* copy samples from src to dst */
    for (;;) {
        unsigned int size = bytes;

        if (src_off + size > src_size )
            size = src_size - src_off;

        if (dst_off + size > dst_size )
            size = dst_size - dst_off;

        memcpy(dst + dst_off, src + src_off, size);
        bytes -= size;

        if (!bytes)
            break;

        src_off = (src_off + size) % src_size;
        dst_off = (dst_off + size) % dst_size;
    }

    /* update ALSA side buffer pointer */
    dpcm->frac_pos += delta;
    while (dpcm->frac_pos >= dpcm->frac_buffer_size)
        dpcm->frac_pos -= dpcm->frac_buffer_size;

    while (dpcm->frac_period_rest <= delta) {
        elapsed++;
        dpcm->frac_period_rest += dpcm->frac_period_size;
    }
    dpcm->frac_period_rest -= delta;

    /* release pcm lock */
    spin_unlock(&dpcm->lock);

    /* release dh_alsa_chan_cfg lock */
    spin_unlock_irqrestore(&alsa_cfg->lock, flags);

    if( elapsed ){
        snd_pcm_period_elapsed(substream);
    }
}
