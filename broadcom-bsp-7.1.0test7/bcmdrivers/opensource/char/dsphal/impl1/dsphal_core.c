/****************************************************************************
 *
 * <:copyright-BRCM:2015:DUAL/GPL:voice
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

#include <linux/version.h>
#include <linux/kernel.h>
#include <linux/cdev.h>
#include <linux/circ_buf.h>
#include <linux/device.h>
#include <linux/dma-map-ops.h>
#include <linux/errno.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/poll.h>
#include <linux/sched.h>
#include <linux/semaphore.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/wait.h>
#include <linux/compat.h>
#include <linux/of_device.h>
#include <linux/regmap.h>
#include <linux/io.h>
#include <linux/of_address.h>
#include <linux/platform_device.h>

#include <dsphal_chip.h>
#include "board_dt.h"
#if !(defined(CONFIG_BRCM_SMC_BOOT))
#include "bcm_ubus4.h"
#endif

#if !(defined(CONFIG_BRCM_SMC_BOOT))
void pcm_set_endianness(void);
#endif

extern int bcm_spi_get_slaveid(int);
/****************************************************************************
* Local function declaration
****************************************************************************/
static int          dsphal_open(struct inode *inode, struct file *filp);
static int          dsphal_release(struct inode *inode, struct file *filp);
static long         dsphal_ioctl(struct file *filp, unsigned int cmd,
                                 unsigned long arg);
#ifdef CONFIG_COMPAT
static long         dsphal_compat_ioctl(struct file *filp, unsigned int cmd,
                                 unsigned long arg);
#endif
static loff_t       dsphal_llseek(struct file *filp, loff_t offset,
                                  int origin);
static ssize_t      dsphal_read(struct file *filp, char __user *buf,
                                size_t count, loff_t *f_pos);
static ssize_t      dsphal_write(struct file *filp, const char __user *buf,
                                 size_t count, loff_t *f_pos);
static unsigned int dsphal_poll(struct file *filp,
                                struct poll_table_struct *wait);

/****************************************************************************
* Variables and macros
****************************************************************************/
int               iudma_get_irq_number=0;
static   int      voice_card_init=0;
void __iomem      *apm_reg;
struct dhdev      dhdev;
unsigned int      loglevel;
VOICE_CARD_PARMS  vp;
struct dhchancfg  chan_cfg[VD_MAX_VOICE_CHAN];
atomic_t          open_cnt[DSPHAL_INTF_MAX];
unsigned int      num_ept;

unsigned int      dsp_rate;
volatile int      tick_enabled;
enum ticksource   tick_owner;
unsigned int      tick_rate;
wait_queue_head_t tick_q;
atomic_t          tick;

#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 4, 0)
DEFINE_SEMAPHORE(lock);
#else
DEFINE_SEMAPHORE(lock, 1);
#endif

static const struct file_operations dsphal_fops = {
   .owner          = THIS_MODULE,
   .llseek         = dsphal_llseek,
#ifdef CONFIG_COMPAT
   .compat_ioctl   = dsphal_compat_ioctl,
#endif
   .unlocked_ioctl = dsphal_ioctl,
   .open           = dsphal_open,
   .release        = dsphal_release,
   .read           = dsphal_read,
   .poll           = dsphal_poll,
   .write          = dsphal_write,
};

#define GET_U32_VAL(pdn, property, value)                    \
   do{                                                       \
      retVal = of_property_read_u32(pdn, property, value);   \
      if (retVal){                                           \
         DHLOG_ALERT("%d: %s is NULL\n", __LINE__, property);\
         goto voice_card_err;                                \
      }                                                      \
   } while(0)

#define GET_S32_VAL(pdn, property, value)                    \
   do{                                                       \
      retVal = of_property_read_s32(pdn, property, value);   \
      if (retVal){                                           \
         DHLOG_ALERT("%d: %s is NULL\n", __LINE__, property);\
         goto voice_card_err;                                \
      }                                                      \
   } while(0)

/****************************************************************************
* Function implementation
****************************************************************************/

/*****************************************************************************
*  FUNCTION:   dsphal_open
*
*  PURPOSE:    Handle the driver opening
*
*  PARAMETERS: inode - pointer to the kernel inode struct
*              filp  - pointer to the kernel file struct
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int dsphal_open(struct inode *inode, struct file *filp)
{
   struct dhpriv *priv;

   /* Allocate and initialize data for this user */
   priv = kzalloc( sizeof(*priv), GFP_KERNEL );
   filp->private_data = priv;
   if(!priv)
      return -ENOMEM;

   atomic_inc(&dhdev.open_count);
   return 0;
}

/*****************************************************************************
*  FUNCTION:   dsphal_release
*
*  PURPOSE:    Handle the driver releasal
*
*  PARAMETERS: inode - pointer to the kernel inode struct
*              filp  - pointer to the kernel file struct
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int dsphal_release(struct inode *inode, struct file *filp)
{
   struct dhpriv *priv = (struct dhpriv*) filp->private_data;

   /* If we have allocated private data, make sure to clean it up */
   if(priv)
   {
      /* Disable the channel */
      if(priv->chancfg) {
         dh_disable_channel(priv->chancfg->id);
         dh_intf_release_handler(priv->chancfg);
      }

      kfree(priv);
   }

   if(atomic_dec_return(&dhdev.open_count) == 0)
      tick_enabled = 0;
   return 0;
}

/*****************************************************************************
*  FUNCTION:   dsphal_ioctl
*
*  PURPOSE:    Handle the driver ioctl
*
*  PARAMETERS: filp  - pointer to the kernel file struct
*              cmd   - ioctl number
*              arg   - ioctl argument
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static long dsphal_ioctl(struct file *filp, unsigned int cmd,
                         unsigned long arg)
{
   long ret;
   int i;

   /* Try to find the appropriate ioctl handler */
   for(i = 0; ioctl_hdlr_table[i].cmd != DH_INVALID; i++)
   {
      if(ioctl_hdlr_table[i].cmd != cmd)
         continue;

      if(ioctl_hdlr_table[i].hdlr)
      {
         if(ioctl_hdlr_table[i].needs_lock)
         {
            if(down_interruptible(&lock))
               return -ERESTARTSYS;
         }

         ret = ioctl_hdlr_table[i].hdlr((struct dhpriv*)filp->private_data, arg);

         if(ioctl_hdlr_table[i].needs_lock)
            up(&lock);
         return ret;
      }

      DHLOG_WARNING("%s: No handler for ioctl (%u)\n", __func__, cmd);
      return 0;
   }

   DHLOG_ERR("%s: Invalid ioctl (%u)\n", __func__, cmd);
   return -EINVAL;
}

#ifdef CONFIG_COMPAT
/*****************************************************************************
*  FUNCTION:   dsphal_compat_ioctl
*
*  PURPOSE:    Handle the driver 32bit ioctl
*
*  PARAMETERS: filp  - pointer to the kernel file struct
*              cmd   - ioctl number
*              arg   - ioctl argument
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static long dsphal_compat_ioctl(struct file *filp, unsigned int cmd,
                                unsigned long arg)
{
   /* A place-holder for pointer conversion in case it is required */
   return dsphal_ioctl(filp, cmd, arg);
}
#endif

/*****************************************************************************
*  FUNCTION:   dsphal_llseek
*
*  PURPOSE:    Handle the driver llseek
*
*  PARAMETERS: filp   - pointer to the kernel file struct
*              offset
*              origin
*
*  RETURNS:    -ESPIPE - llseek is not supported
*
*****************************************************************************/
static loff_t dsphal_llseek(struct file *filp, loff_t offset, int origin)
{
   return -ESPIPE;
}

/*****************************************************************************
*  FUNCTION:   dsphal_read
*
*  PURPOSE:    Handle the driver read
*
*  PARAMETERS: filp  - pointer to the drive file
*              buf   - userspace buffer
*              count - requested length to read
*              fpos  - file offset
*
*  RETURNS:    number of bytes read on success, error code otherwise
*
*****************************************************************************/
static ssize_t dsphal_read(struct file *filp, char __user *buf, size_t count,
                           loff_t *f_pos)
{
   struct dhpriv* priv = (struct dhpriv*)filp->private_data;
   struct med_buf *media;
   unsigned long head, tail;
   size_t size;
   int ret;
   unsigned long flags = 0;

   /* Validation checks */
   if(!priv || !priv->chancfg)
   {
      DHLOG_ERR("%s: read without channel configured\n", __func__);
      return -EINVAL;
   }
   if(!buf || !count)
   {
      DHLOG_ERR("%s: no buffer or invalid size\n", __func__);
      return -EINVAL;
   }

   media = &priv->chancfg->ing_buf;

   /* Return if the channel is not enabled */
   spin_lock_irqsave(&priv->chancfg->lock,flags);
   if(!priv->chancfg->enabled)
   {
      spin_unlock_irqrestore(&priv->chancfg->lock,flags);
      return 0;
   }
   spin_unlock_irqrestore(&priv->chancfg->lock,flags);

   /* Check if we need to wait for new data */
   tail = atomic_read(&media->tail);
   if(CIRC_CNT(atomic_read(&media->head), tail, media->size) == 0)
   {
#ifdef DSPHAL_BLOCKING_READ
      ret = wait_event_interruptible(priv->chancfg->queue,
            CIRC_CNT(atomic_read(&media->head), tail, media->size) > 0 ||
            !priv->chancfg->enabled);
      if(ret)
         return ret;
      /* If we were woken up because the channel was disabled, return 0 */
      if(!priv->chancfg->enabled)
         return 0;
#else
      return 0;
#endif
   }

   /* Read the head just once and calculate how much data we should copy */
   head = atomic_read(&media->head);
   size = CIRC_CNT(head, tail, media->size);
   size = min(size, count);
   /* Make sure size is even */
   size &= ~1;

   /* Copy buffer to userspace. If the buffer does not wrap, we can do 
    * the copy in one go. If the buffer does wrap, we need to do the copy
    * in two parts */
   if( tail + size < media->size )
      ret = copy_to_user(buf, &media->buf[tail], size);
   else
   {
      ret  = copy_to_user(buf, &media->buf[tail],
                          media->size - tail);
      ret += copy_to_user(&buf[media->size - tail], &media->buf[0],
                          size - (media->size - tail));
   }

   /* Update the tail */
   atomic_set(&media->tail, (tail + (size - ret)) & (media->size - 1));

   /* If there is still media in the buffer after copying, flush it */
   if(tail != atomic_read(&media->head))
   {
      atomic_set(&media->tail, head);
      media->watermark = 0;
   }

   if(ret)
      DHLOG_NOTICE("%s: Unable to copy data (%d)\n", __func__, ret);

   /* Return the number of bytes copied. In the case of no errors,
    * ret will be 0 */
   *f_pos += (size - ret);
   return size - ret;
}

/*****************************************************************************
*  FUNCTION:   dsphal_write
*
*  PURPOSE:    Handle the driver write
*
*  PARAMETERS: filp  - pointer to the drive file
*              buf   - userspace buffer
*              count - requested length to write
*              fpos  - file offset
*
*  RETURNS:    number of bytes written on success, error code otherwise
*
*****************************************************************************/
static ssize_t dsphal_write(struct file *filp, const char __user *buf,
                            size_t count, loff_t *f_pos)
{
   struct dhpriv* priv = (struct dhpriv*)filp->private_data;
   struct med_buf *media;
   unsigned long head, tail;
   size_t size;
   int ret;
   unsigned long flags = 0;

   /* Validation checks */
   if(!priv || !priv->chancfg)
   {
      DHLOG_ERR("%s: write without channel configured\n", __func__);
      return -EINVAL;
   }
   if(!buf || !count)
   {
      DHLOG_ERR("%s: no buffer or invalid size\n", __func__);
      return -EINVAL;
   }

   media = &priv->chancfg->eg_buf;

   /* Return if the channel is not enabled */
   spin_lock_irqsave(&priv->chancfg->lock,flags);
   if(!priv->chancfg->enabled)
   {
      spin_unlock_irqrestore(&priv->chancfg->lock,flags);
      return 0;
   }
   spin_unlock_irqrestore(&priv->chancfg->lock,flags);

   /* Read the tail just once and calculate how much data we should copy */
   head = atomic_read(&media->head);
   tail = atomic_read(&media->tail);
   size = CIRC_SPACE(head, tail, media->size);
   size = min(size, count);
   /* Make sure size is even */
   size &= ~1;

   /* Copy buffer from userspace. If the buffer does not wrap, we can do the
    * copy in one go. If the buffer does wrap, we need to do the copy in two
    * parts */
   if( head + size < media->size )
      ret  = copy_from_user(&media->buf[head], buf, size);
   else
   {
      ret  = copy_from_user(&media->buf[head], buf, media->size - head);
      ret += copy_from_user(&media->buf[0], buf + media->size - head,
                            size - (media->size - head));
   }

   /* Update the head */
   atomic_set(&media->head, (head + (size - ret)) & (media->size - 1));

   /* Try to write directly to an interface's buffer to minimize latency */
   if(priv->chancfg->direct_eg)
      priv->chancfg->direct_eg(priv->chancfg);

   if(ret)
      DHLOG_NOTICE("%s: Unable to copy data (%d)\n", __func__, ret);

   /* Return the number of bytes copied. In the case of no errors,
    * ret will be 0 */
   *f_pos += (size - ret);
   return size - ret;
}

/*****************************************************************************
*  FUNCTION:   dsphal_poll
*
*  PURPOSE:    Handle the driver poll
*
*  PARAMETERS: filp - pointer to the driver file
*              wait - pointer to poll_table_struct
*
*  RETURNS:    mask of availability of read/write
*
*****************************************************************************/
static unsigned int dsphal_poll(struct file *filp,
                                struct poll_table_struct *wait)
{
   struct dhpriv* priv = (struct dhpriv*)filp->private_data;
   unsigned int mask = 0;
   unsigned long flags = 0;

   if(!priv || !priv->chancfg)
   {
      DHLOG_ERR("%s: poll without channel configured\n", __func__);
      return -EINVAL;
   }

   /* Return if the channel is not enabled */
   spin_lock_irqsave(&priv->chancfg->lock, flags);
   if(!priv->chancfg->enabled)
   {
      spin_unlock_irqrestore(&priv->chancfg->lock, flags);
      return mask;
   }
   spin_unlock_irqrestore(&priv->chancfg->lock, flags);

   poll_wait(filp, &priv->chancfg->queue, wait);
   if(CIRC_CNT(atomic_read(&priv->chancfg->ing_buf.head),
               atomic_read(&priv->chancfg->ing_buf.tail),
               priv->chancfg->eg_buf.size) > 0)
      mask |= POLLIN | POLLRDNORM;

   if(CIRC_SPACE(atomic_read(&priv->chancfg->eg_buf.head),
                 atomic_read(&priv->chancfg->eg_buf.tail),
                 priv->chancfg->ing_buf.size) > 0)
      mask |= POLLOUT;

   return mask;
}

static struct of_device_id const bcm_pcm_match[] = {
  { .compatible = "brcm,bcm63xx-apm-pcm" },
  {}
};
MODULE_DEVICE_TABLE(of, bcm_pcm_match);

static int bcm_pcm_probe(struct platform_device *pdev)
{
   int ret = 0;
   struct resource *reg_base;

   if (!of_match_device(bcm_pcm_match, &pdev->dev))
   {
      DHLOG_ALERT("%s bcm_pcm dev: Failed to match.\n", __func__);
      return -ENODEV;
   }
   iudma_get_irq_number = platform_get_irq(pdev, 0);
   if (iudma_get_irq_number < 0)
   {
      DHLOG_ALERT("%s Failed to get iudma_get_irq_number.\n", __func__);
      return -ENXIO;
   }
   
   reg_base = platform_get_resource(pdev, IORESOURCE_MEM, 0);
   if (!reg_base) 
   {
      DHLOG_ALERT("%s Unable to get register resource.\n", __func__);
   	return -ENODEV;
   }
   apm_reg = devm_ioremap_resource(&pdev->dev, reg_base);
   if (IS_ERR_OR_NULL(apm_reg))
   {
      DHLOG_ALERT("%s Failed to map the pcm resource.\n", __func__);
      return -ENXIO;
   }

   return ret;
}

static struct platform_driver bcm_pcm_driver = {
   .driver = {
      .name = "brcm,bcm63xx-apm-pcm",
      .of_match_table = bcm_pcm_match,
   },
   .probe = bcm_pcm_probe,
};

static struct of_device_id const voice_card_id_table[] = {
	{.compatible = "brcm,voice-card" },
   { }
};
MODULE_DEVICE_TABLE(of, voice_card_id_table);

static int voice_card_probe(struct platform_device *pdev)
{
   int retVal, rst_pin, gId, i, j;
   char *board_id;
   struct device_node *psub_dn, *pdn, *pchan_n;
   unsigned int pcmRxChanMask = 0, pcmTxChanMask = 0;
   VD_VOICE_DEVICE *vd;

   retVal = 0;
   pdn = pdev->dev.of_node;
   if (!pdn)
   {
      retVal = -ENODEV;
      goto voice_card_err;
   }
   
   /* Wipe the returned voice devices */
   for(i = 0; i < VD_MAX_VOICE_DEVICES; i++)
   {
      vp.voiceDevice[i].voiceDeviceType = VD_NONE;
      for(j = 0; j < VD_MAX_CHANNELS_PER_DEVICE; j++)
       vp.voiceDevice[i].channel[j].status = VD_NONE;
   }
   GET_S32_VAL(pdn, "dev_profile", &vp.deviceProfile);

   board_id = (char *)of_get_property(pdn, "board_id", NULL);
   memcpy(vp.szBoardId, board_id, strlen(board_id) < VD_BOARD_ID_LEN ? strlen(board_id) : (VD_BOARD_ID_LEN-1));

   GET_U32_VAL(pdn, "flags", &vp.flags);

   /* Fill up vp, VD_VOICE_DEVICE */
   for_each_child_of_node(pdn, psub_dn)
   {
      int spi_ss_bx;
      unsigned int dev_id;
      if (!psub_dn)
      {
         DHLOG_ALERT("%d: Creating a device without channel is not allowed.\n", __LINE__);
         return VD_CHANNELS_NOT_DEFINED;
      }
      GET_U32_VAL(psub_dn, "reg", &dev_id);
      if (dev_id >= VD_MAX_VOICE_DEVICES)
      {
         DHLOG_ALERT("%d: device id exceeds max allowed devices\n", __LINE__);
         return VD_MAX_ITEM_EXCEEDED;
      }
      vd  = &vp.voiceDevice[dev_id];

      GET_S32_VAL(psub_dn, "dev_type", &vd->voiceDeviceType);
      if(vd->voiceDeviceType == VD_NONE)
         continue;

      GET_S32_VAL(psub_dn, "audio_type", &vd->audioInterfaceType );

      GET_S32_VAL(psub_dn, "spi_ss_bx", &spi_ss_bx );
      /* Handle the ZSI/ISI devices */
      if(spi_ss_bx == VD_SPI_SS_NOT_REQUIRED)
      {
         /* Current device _IS_ a ZSI/ISI device. */
         vd->spiCtrl.spiDevId = bcm_spi_get_slaveid(VD_SPI_SS_ZSI_ISI);
         if(vd->spiCtrl.spiDevId == VD_NOT_DEFINED)
         {
            DHLOG_ALERT("%d: ZSI/ISI is requested but it is not defined.\n", __LINE__);
            /* Failure - Tried to use a ZSI/ISI chip on a board which does not support it*/
            return VD_NO_ZSI_ON_BOARD_ERR;
         }
         /* Assign SPI associated index on header */
         vd->spiCtrl.spiIndex = 0;
      }
      else
      {
         /* Assign system SPI device ID */
         vd->spiCtrl.spiDevId = bcm_spi_get_slaveid(spi_ss_bx);
         if(vd->spiCtrl.spiDevId == VD_NOT_DEFINED)
         {
            /* Failure - Tried to use a ZSI/ISI chip on a board which does not support it*/
            return VD_VALUE_NOT_DEFINED;
         }
         /* Assign SPI associated index on header */
         vd->spiCtrl.spiIndex = spi_ss_bx;
      }
      
      if (of_property_read_s32(psub_dn, "rst_pin", &rst_pin))
      {
         vd->requiresReset = 0;
      }
      else
      {
         vd->requiresReset = (rst_pin == VD_RESET_NOT_REQUIRED)? 0 : 1;
      }
      /* Iterate through channels */
      for_each_child_of_node(psub_dn, pchan_n)
      {
          int numBytes;
          unsigned int chan_id;
          VD_VOICE_CHANNEL *pCh;

          GET_U32_VAL(pchan_n, "reg", &chan_id );
          if (chan_id >= VD_MAX_CHANNELS_PER_DEVICE)
          {
             DHLOG_ALERT("%d: chan id exceeds max allowed channels\n", __LINE__);
             return VD_MAX_ITEM_EXCEEDED;
          }
          pCh = &vd->channel[chan_id];
          pCh->status = !of_device_is_available(pchan_n);
          if (pCh->status) 
             continue;

          GET_S32_VAL(pchan_n, "chan_type", &pCh->type );
          switch(pCh->type)
          {
             case VD_VCTYPE_SLIC:
                vp.numFxsLines++;
                break;
             case VD_VCTYPE_DAA:
                vp.numFxoLines++;
                break;
             case VD_VCTYPE_DECT:
                vp.numDectLines++;
                break;
             default:
                DHLOG_ALERT("chan_type=%d, id=%d is not defined!\n", pCh->type, chan_id);
                return VD_VALUE_NOT_DEFINED;
                break;
          }

          GET_U32_VAL(pchan_n, "sample_comp", &pCh->sampleComp);
          GET_U32_VAL(pchan_n, "sample_rate", &pCh->sampleRate);

          /* Make sure all the timeslots start uninitialized */
          for(i = 0; i < 4; i++)
          {
             pCh->cfg.pcm.ts.rxTimeslot[i] = VD_NONE;
             pCh->cfg.pcm.ts.txTimeslot[i] = VD_NONE;
          }
          
          /* length can be 8, 16, or 32 bits so take three cases in to account. */
          if (of_property_read_u32_array(pchan_n, "ts_tx_cfg", &pCh->cfg.pcm.ts.txTimeslot[0], 4) && 
              of_property_read_u32_array(pchan_n, "ts_tx_cfg", &pCh->cfg.pcm.ts.txTimeslot[0], 2) &&
              of_property_read_u32(pchan_n, "ts_tx_cfg", &pCh->cfg.pcm.ts.txTimeslot[0]))
             {
                DHLOG_NOTICE("%d: txTimeslot2 could not be set\n", __LINE__);
             }
          if (of_property_read_u32_array(pchan_n, "ts_rx_cfg", &pCh->cfg.pcm.ts.rxTimeslot[0], 4) &&
              of_property_read_u32_array(pchan_n, "ts_rx_cfg", &pCh->cfg.pcm.ts.rxTimeslot[0], 2) &&
              of_property_read_u32(pchan_n, "ts_rx_cfg", &pCh->cfg.pcm.ts.rxTimeslot[0]))
             {
                   DHLOG_NOTICE("%d: rxTimeslot2 could not be set\n", __LINE__);
             }
          numBytes = VD_PCM_TS_COUNT(pCh->sampleComp, pCh->sampleRate);
          /* Set the channel configuration, as required */
          switch(vd->audioInterfaceType)
          {
             case VD_VDTYPE_PCM:
                for(i = 0; i < numBytes; i++)
                {
                   if( pcmRxChanMask & (1 << pCh->cfg.pcm.ts.rxTimeslot[i]) )
                   {
                      DHLOG_NOTICE("%s: RX timeslot %d (%d) is already used\n", __FUNCTION__, i, pCh->cfg.pcm.ts.rxTimeslot[i] );
                   }

                   if( pcmTxChanMask & (1 << pCh->cfg.pcm.ts.txTimeslot[i]) )
                   {
                      DHLOG_NOTICE("%s: TX timeslot %d (%d) is already used\n", __FUNCTION__, i, pCh->cfg.pcm.ts.txTimeslot[i] );
                   }
                   pcmRxChanMask |= 1 <<pCh->cfg.pcm.ts.rxTimeslot[i];
                   pcmTxChanMask |= 1 <<pCh->cfg.pcm.ts.txTimeslot[i];
               }
                break;
    
             default:
                break;
          }
      }

      vp.dectUartControl.dectUartGpioTx = VD_NOT_DEFINED;
      vp.dectUartControl.dectUartGpioRx = VD_NOT_DEFINED;

      /* This prevents the total number of channels from being greater than 8 */
#ifdef CONFIG_BCM_DSP_16FXS_SUPPORT
      if(vp.numFxsLines + vp.numFxoLines + vp.numDectLines > 16)
#else
      if(vp.numFxsLines + vp.numFxoLines + vp.numDectLines >  8)
#endif
      {
         DHLOG_ALERT("%d: %d exceeds max allowed voice channels\n", __LINE__,(vp.numFxsLines + vp.numFxoLines + vp.numDectLines));
         return VD_MAX_CHANNELS_EXCEEDED;
      }
   }

   for (i=0, gId=0; i < VD_MAX_VOICE_DEVICES; i++)
   {
      for (j=0; j < VD_MAX_CHANNELS_PER_DEVICE; j++)
      {
         if (vp.voiceDevice[i].channel[j].status == VD_VC_ACTIVE)
         {
            vp.voiceDevice[i].channel[j].id = gId++; 
         }
          else if (vp.voiceDevice[i].channel[j].status == VD_VC_INACTIVE)
          {
             vp.voiceDevice[i].channel[j].id = VD_NONE;
          }
          else if (vp.voiceDevice[i].channel[j].status == VD_VC_NONE)
          {
              vp.voiceDevice[i].channel[j].id = VD_NONE;
          }
      }
   }

   voice_card_init=1;
voice_card_err:
   return retVal;
}

static struct platform_driver voice_card_driver = {
    .driver = {
        .owner = THIS_MODULE,
        .name = "voice-card",
        .of_match_table = of_match_ptr(voice_card_id_table),
    },
    
    .probe = voice_card_probe,
};

/*****************************************************************************
*  FUNCTION:   pcm_set_endianness
*
*  PURPOSE:    Configure the UBUS endianness to PCM
*
*  PARAMETERS: none
*
*  RETURNS:    none
*
*****************************************************************************/
#if !(defined(CONFIG_BRCM_SMC_BOOT))
void pcm_set_endianness(void)
{
#if defined(UBUS_PORT_ID_PER)
   ubus_master_decode_cfg_set_ctrl_cd(UBUS_PORT_ID_PER, 5);
#endif
}
#endif

/*****************************************************************************
*  FUNCTION:   dsphal_init
*
*  PURPOSE:    Handle the module initialization.
*
*  PARAMETERS: none
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int __init dsphal_init(void)
{
   int dev, chan, ret;
   dev_t chrdevno = 0;
   dev_t devno;
   apm_reg=0;
   loglevel = 8;
   DHLOG_NOTICE("%s: Starting DSPHAL driver.\n", __func__);

   ret = platform_driver_register(&voice_card_driver);
   if(ret || !voice_card_init)
   {
      DHLOG_ALERT("%s: voice_card_driver initialization failed.\n", __func__);
      goto out;
   }
   DHLOG_NOTICE("%s: voice_card_driver initialization succedded.\n", __func__);

#ifdef CONFIG_BCM_DSP_ALSA_BRIDGE
   /* insert virtual device in boardparms table */
   ret = dh_add_boardparm_channel(); 
   if(ret) 
   {
      goto out;
   }
#endif
   ret = platform_driver_register(&bcm_pcm_driver);
   if(ret)
   {
      DHLOG_ALERT("%s: bcm_pcm_driver initialization failed.\n", __func__);
      goto out;
   }
   DHLOG_NOTICE("%s: bcm_pcm_driver initialization succedded.\n", __func__);

   /* Make sure apm_reg is not null */
   ASSERT(apm_reg);
   /* Initialize the device variables */
   memset(&chan_cfg, 0, sizeof(chan_cfg));
   for(chan = 0; chan < ARRAY_SIZE(chan_cfg); chan++)
   {
      init_waitqueue_head( &chan_cfg[chan].queue );
      spin_lock_init( &chan_cfg[chan].lock );
   }
   for(dev = 0; dev < ARRAY_SIZE(open_cnt); dev++)
      atomic_set(&open_cnt[dev], 0);
   dh_debug_init();

   /* Initialize the DSP tick owner */
   init_waitqueue_head(&tick_q);
   atomic_set(&tick, 0);
   dsp_rate = 0;
   tick_owner = DH_TICK_SOURCE_NONE;
   tick_rate  = 0;
   tick_enabled = 0;

   /* create the character device */
   ret = alloc_chrdev_region(&chrdevno, 0, 1, DSPHAL_DEV_NAME);
   if (ret < 0) 
   {
      DHLOG_ALERT("%s:alloc_chrdev_region() failed\n", __func__);
      ret = -ENODEV;
      goto out;
   }
   dhdev.major = MAJOR(chrdevno);
   devno = MKDEV(dhdev.major, 0);

   cdev_init(&dhdev.dh_cdev, &dsphal_fops);
   cdev_add(&dhdev.dh_cdev, devno, 1);

   /* create device class and device name */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6,4,0)
   dhdev.class = class_create(DSPHAL_DEV_NAME);
#else
   dhdev.class = class_create(THIS_MODULE, DSPHAL_DEV_NAME);
#endif
   if(!dhdev.class)
   {
      DHLOG_ALERT("%s: error creating device class\n", __func__);
      goto err_cdev_cleanup;
   }
   dhdev.device = device_create(dhdev.class, NULL, devno,
                                NULL, DSPHAL_DEV_NAME);
   if(!dhdev.device)
   {
      DHLOG_ALERT("%s: error creating device\n", __func__);
      goto err_class_cleanup;
   }

   atomic_set(&dhdev.open_count, 0);

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6, 8, 0))
   arch_setup_dma_ops(dhdev.device, false);
#else
   arch_setup_dma_ops(dhdev.device, 0, 0, NULL, false);
#endif

   if (dma_coerce_mask_and_coherent(dhdev.device, DMA_BIT_MASK(DMA_COHERENT_BITS))) {
      DHLOG_ALERT("%s: error creating device mask\n", __func__);
      goto err_class_cleanup;
   }

   num_ept = vp.numFxsLines + vp.numFxoLines + vp.numDectLines;

   for(dev = 0; dev < VD_MAX_VOICE_DEVICES; dev++)
   {
      if(vp.voiceDevice[dev].voiceDeviceType == VD_NONE)
         break;

      for(chan = 0; chan < VD_MAX_CHANNELS_PER_DEVICE; chan++)
         dh_map_channel(dev, chan);
   }
#if !(defined(CONFIG_BRCM_SMC_BOOT))
   pcm_set_endianness();
#endif

   return 0;

err_class_cleanup:
   class_destroy(dhdev.class);
err_cdev_cleanup:
   cdev_del(&dhdev.dh_cdev);
   dh_deinit_interfaces();
out:
   return ret;
}

/*****************************************************************************
*  FUNCTION:   dsphal_deinit
*
*  PURPOSE:    Handle the module deinitialization.
*
*  PARAMETERS: none
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static void __exit dsphal_deinit(void)
{
   int i;
   DHLOG_ERR("%s: Cleaning up DSPHAL driver...\n", __func__);

   /* Disable all active channels and cleanup */
   for(i = 0; i < ARRAY_SIZE(chan_cfg); i++)
   {
      dh_unmap_channel(i);
   }

   dh_debug_deinit();

   platform_driver_unregister(&voice_card_driver);
   platform_driver_unregister(&bcm_pcm_driver);
   /* Make sure the timer is unregistered */
   dh_unreg_tick_source(DH_TICK_SOURCE_TIMER);

   /* destroy the device and device class */
   device_destroy(dhdev.class, MKDEV(dhdev.major, 0));
   class_destroy(dhdev.class);

   /* delete the character device */
   cdev_del(&dhdev.dh_cdev);

   DHLOG_ERR("%s: DSPHAL driver unloaded.\n", __func__);
}

module_init(dsphal_init);
module_exit(dsphal_deinit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Broadcom");
MODULE_DESCRIPTION("BRCM VoIP DSPHAL driver");

