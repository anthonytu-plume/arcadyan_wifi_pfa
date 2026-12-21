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
 ***************************************************************************/

#include <linux/kernel.h>
#include <linux/bug.h>
#include <linux/cdev.h>
#include <linux/compat.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/kdev_t.h>
#include <linux/kfifo.h>
#include <linux/module.h>
#include <linux/poll.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/version.h>
#include <linux/workqueue.h>
#include <asm/uaccess.h>

#include <bcm_slicslac.h>
#include <slicslac_private.h>
#include <bcm_country.h>
#include <board.h>
#include <bcm_dgasp.h>

extern void bcm_spi_voice_reset_all_dev(int active);

#if defined(CONFIG_BCM_VOICE_PWRCTL)
extern void register_slic_shutdown_callback(int (*cb)(void));
#endif

/****************************************************************************
* Local macros & inlines
****************************************************************************/
#define get_user_arg(uarg, karg)                                      \
   do {                                                               \
      int ret;                                                        \
      if(!uarg) {                                                     \
         SSLOG_WARNING("%s: no argument passed\n", __FUNCTION__);     \
         return -EINVAL;                                              \
      }                                                               \
      ret = copy_from_user(&karg, (void*)uarg, sizeof(karg));         \
      if(ret != 0) {                                                  \
         SSLOG_ERR("%s: error copying arg to kernel (%d)\n",          \
                   __FUNCTION__, ret);                                \
         return -EFAULT;                                              \
      }                                                               \
   } while(0)

#define put_user_arg(uarg, karg)                                      \
   do {                                                               \
      int ret;                                                        \
      ret = copy_to_user((void*)uarg, &karg, sizeof(karg));           \
      if(ret != 0 ) {                                                 \
         SSLOG_ERR("%s: error copying arg to userspace (%d)\n",       \
                   __FUNCTION__, ret);                                \
         return -EFAULT;                                              \
      }                                                               \
   } while(0)

#define ss_validate_warn(ept_id, fun, warn)                           \
   if(ept_id >= VD_MAX_VOICE_CHAN) {                                  \
      SSLOG_ERR("%s: Invalid endpoint id %d\n", __FUNCTION__, ept_id);\
      return -EINVAL;                                                 \
   }                                                                  \
   else if(endpoints[ept_id].type == SLIC_TYPE_INVALID) {             \
      SSLOG_WARNING("%s: ept %d is not a SLIC\n", __FUNCTION__,       \
            ept_id);                                                  \
      return -EINVAL;                                                 \
   }                                                                  \
   else if(!devices[endpoints[ept_id].device].cfg) {                  \
      SSLOG_WARNING("%s: No configuration for device %d, ept %d\n",   \
                __FUNCTION__, endpoints[ept_id].device, ept_id);      \
      return -EINVAL;                                                 \
   }                                                                  \
   else if(!devices[endpoints[ept_id].device].initialized)      {     \
      SSLOG_WARNING("%s: device %d, ept %d is not yet initialized\n", \
                __FUNCTION__, endpoints[ept_id].device, ept_id);      \
      return -EINVAL;                                                 \
   }                                                                  \
   else if(!devices[endpoints[ept_id].device].cfg->funs->fun) {       \
      if(warn)                                                        \
         SSLOG_WARNING("%s: function '%s' unsupported on ept %d\n",   \
                       __FUNCTION__, #fun, ept_id);                   \
      return 0;                                                       \
   }

#define ss_validate(ept_id, fun)   ss_validate_warn(ept_id, fun, 0)

#define ss_iohdlr_str(x, y, z)     { x, #x, y, z }


/****************************************************************************
* Local function declaration
****************************************************************************/
static int          slicslac_open(struct inode *inode, struct file *filp);
static int          slicslac_release(struct inode *inode, struct file *filp);
static long         slicslac_ioctl(struct file *filp, unsigned int cmd, unsigned long arg);
#ifdef CONFIG_COMPAT
static long         slicslac_compat_ioctl(struct file *filp, unsigned int cmd, unsigned long arg);
#endif
static loff_t       slicslac_llseek(struct file *filp, loff_t offset, int origin);
static ssize_t      slicslac_read(struct file *filp, char __user *buf, size_t count, loff_t *f_pos);
static unsigned int slicslac_poll(struct file *filp, struct poll_table_struct *wait);

/* Command handlers */
static int ss_cmd_init(unsigned long arg);
static int ss_cmd_deinit(unsigned long arg);
static int ss_cmd_getinitstatus(unsigned long arg);
static int ss_cmd_setloglevel(unsigned long arg);
static int ss_cmd_modecontrol(unsigned long arg);
static int ss_cmd_ledcontrol(unsigned long arg);
static int ss_cmd_phrevcontrol(unsigned long arg);
static int ss_cmd_isoffhook(unsigned long arg);
static int ss_cmd_setringparms(unsigned long arg);
static int ss_cmd_getringparms(unsigned long arg);
static int ss_cmd_setboostedloopcurrent(unsigned long arg);
static int ss_cmd_setfastslicmode(unsigned long arg);
static int ss_cmd_setpowersource(unsigned long arg);
static int ss_cmd_getdlp(unsigned long arg);
static int ss_cmd_getelp(unsigned long arg);
static int ss_cmd_getloopcurrent(unsigned long arg);
static int ss_cmd_getovercurrentstatus(unsigned long arg);
static int ss_cmd_processevents(unsigned long arg);
static int ss_cmd_getslicparms(unsigned long arg);
static int ss_cmd_isringactive(unsigned long arg);
static int ss_cmd_setslicenable(unsigned long arg);
static int ss_cmd_line_test(unsigned long arg);
static int ss_cmd_test_load(unsigned long arg);
static int ss_cmd_set_vdc(unsigned long arg);

/* Helper functions */
static void ss_line_test_work(struct work_struct *work);
static void slicslac_dying_gasp(void *context, int event);

extern void voice_pstn_relay_set(int enable);

/****************************************************************************
* Variables
****************************************************************************/
unsigned int loglevel;
struct slic_device devices[VD_MAX_VOICE_DEVICES];
struct slic_endpoint endpoints[VD_MAX_VOICE_CHAN];
unsigned int num_devs = 0;
unsigned int num_epts = 0;
unsigned int device_ids[VD_MAX];
struct ssdev_t
{
   struct cdev ss_cdev; /* slicslac driver char dev struct */
   atomic_t open_cnt;   /* count of times driver is opened */

   /* Message FIFO */
   atomic_t msg_cnt;           /* number of waiting msgs */
   DECLARE_KFIFO(msg_fifo, struct ssevt, SSDEV_KFIFO_SIZE); /* msg list fifo */
   wait_queue_head_t msg_q;    /* wait queue for blocking reads */

   /* Data for handling ioctls */
   unsigned int initialized;   /* has init been called */
   struct semaphore io_sem;
};

VOICE_CARD_PARMS voiceParms;
static struct ssdev_t ssdev;

struct test_t
{
   struct semaphore test_sem;
   unsigned int     ept_id;
   unsigned int     test_id; /* enum ss_line_test_id */
};

DECLARE_WORK(test_work, ss_line_test_work);
static struct test_t test;

static const struct file_operations slicslac_fops = {
   .owner          = THIS_MODULE,
   .llseek         = slicslac_llseek,
   .unlocked_ioctl = slicslac_ioctl,
#ifdef CONFIG_COMPAT
   .compat_ioctl   = slicslac_compat_ioctl,
#endif
   .open           = slicslac_open,
   .release        = slicslac_release,
   .read           = slicslac_read,
   .poll           = slicslac_poll,
};

typedef struct ioctl_hdlr
{
   unsigned int cmd;
   char         *name;
   int          needs_lock;
   int          (*hdlr)(unsigned long arg);
} ioctl_hdlr_t;

static const ioctl_hdlr_t ioctl_hdlrs[] = {
   ss_iohdlr_str(SS_CMD_INIT,                  1, ss_cmd_init),
   ss_iohdlr_str(SS_CMD_DEINIT,                1, ss_cmd_deinit),
   ss_iohdlr_str(SS_CMD_GETINITSTATUS,         1, ss_cmd_getinitstatus),
   ss_iohdlr_str(SS_CMD_SETLOGLEVEL,           0, ss_cmd_setloglevel),
   ss_iohdlr_str(SS_CMD_GETDLP,                1, ss_cmd_getdlp),
   ss_iohdlr_str(SS_CMD_GETELP,                1, ss_cmd_getelp),
   ss_iohdlr_str(SS_CMD_GETLOOPCURRENT,        1, ss_cmd_getloopcurrent),
   ss_iohdlr_str(SS_CMD_GETOVERCURRENTSTATUS,  1, ss_cmd_getovercurrentstatus),
   ss_iohdlr_str(SS_CMD_GETRINGPARMS,          1, ss_cmd_getringparms),
   ss_iohdlr_str(SS_CMD_GETSLICPARMS,          1, ss_cmd_getslicparms),
   ss_iohdlr_str(SS_CMD_ISOFFHOOK,             1, ss_cmd_isoffhook),
   ss_iohdlr_str(SS_CMD_ISRINGACTIVE,          1, ss_cmd_isringactive),
   ss_iohdlr_str(SS_CMD_LEDCONTROL,            1, ss_cmd_ledcontrol),
   ss_iohdlr_str(SS_CMD_MODECONTROL,           1, ss_cmd_modecontrol),
   ss_iohdlr_str(SS_CMD_PHREVCONTROL,          1, ss_cmd_phrevcontrol),
   ss_iohdlr_str(SS_CMD_PROCESSEVENTS,         1, ss_cmd_processevents),
   ss_iohdlr_str(SS_CMD_SETBOOSTEDLOOPCURRENT, 1, ss_cmd_setboostedloopcurrent),
   ss_iohdlr_str(SS_CMD_SETFASTSLICMODE,       1, ss_cmd_setfastslicmode),
   ss_iohdlr_str(SS_CMD_SETPOWERSOURCE,        1, ss_cmd_setpowersource),
   ss_iohdlr_str(SS_CMD_SETRINGPARMS,          1, ss_cmd_setringparms),
   ss_iohdlr_str(SS_CMD_SETSLICENABLE,         1, ss_cmd_setslicenable),
   ss_iohdlr_str(SS_CMD_LINE_TEST,             1, ss_cmd_line_test),
   ss_iohdlr_str(SS_CMD_TEST_LOAD,             1, ss_cmd_test_load),
   ss_iohdlr_str(SS_CMD_SET_VDC,               1, ss_cmd_set_vdc),
};

static const struct ssdev_cfg slic_cfgs[] = {
   /* Boardparms ID               Name     #FXS #FXO  SLIC functions */
#if SLACVENDOR_CFG_SILABS
   { VD_SILABS_3050,         "Si3050",    0,   1,  &ss_silabs_funs },
   { VD_SILABS_32176,        "Si32176",   1,   0,  &ss_silabs_funs },
   { VD_SILABS_32172_ISI,    "Si32172",   1,   0,  &ss_silabs_funs },
   { VD_SILABS_32173_ISI,    "Si32173",   1,   0,  &ss_silabs_funs },
   { VD_SILABS_32178,        "Si32178",   1,   1,  &ss_silabs_funs },
   { VD_SILABS_3226,         "Si3226",    2,   0,  &ss_silabs_funs },
   { VD_SILABS_32261,        "Si32261",   2,   0,  &ss_silabs_funs },
   { VD_SILABS_32267,        "Si32267",   2,   0,  &ss_silabs_funs },
   { VD_SILABS_32182_ISI,    "Si32182",   1,   0,  &ss_silabs_funs },
   { VD_SILABS_32184,        "Si32184",   1,   0,  &ss_silabs_funs },
   { VD_SILABS_32280_ISI,    "Si32280",   2,   0,  &ss_silabs_funs },
   { VD_SILABS_32281_ISI,    "Si32281",   2,   0,  &ss_silabs_funs },
   { VD_SILABS_32282,        "Si32282",   2,   0,  &ss_silabs_funs },
   { VD_SILABS_32284_ISI,    "Si32284",   2,   0,  &ss_silabs_funs },
   { VD_SILABS_32286,        "Si32286",   2,   0,  &ss_silabs_funs },
   { VD_SILABS_32192_ISI,    "Si32192",   1,   0,  &ss_silabs_funs },
   { VD_SILABS_32291_ISI,    "Si32291",   2,   0,  &ss_silabs_funs },
   { VD_SILABS_32293,        "Si32293",   2,   0,  &ss_silabs_funs },
   { VD_SILABS_32295_ISI,    "Si32295",   2,   0,  &ss_silabs_funs },
   { VD_SILABS_32297,        "Si32297",   2,   0,  &ss_silabs_funs },
#endif
#if SLACVENDOR_CFG_ZARLINK
   { VD_ZARLINK_88010,       "Le88010",   0,   1,  &ss_zarlink_funs },
   { VD_ZARLINK_88221,       "Le88221",   0,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_88264,       "Le88264",   2,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_88266,       "Le88266",   2,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_88276,       "Le88276",   2,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_88506,       "Le88506",   2,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_88536,       "Le88536",   2,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_88601,       "Le88601",   2,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_88701,       "Le88701",   2,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_88702_ZSI,   "Le88702",   2,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_88801,       "Le88801",   2,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_89010,       "Le89010",   0,   1,  &ss_zarlink_funs },
   { VD_ZARLINK_89116,       "Le89116",   1,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_89136,       "Le89136",   1,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_89316,       "Le89316",   1,   1,  &ss_zarlink_funs },
   { VD_ZARLINK_89336,       "Le89336",   1,   1,  &ss_zarlink_funs },
   { VD_ZARLINK_9641_ZSI,    "Le9641",    1,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_9642_ZSI,    "Le9642",    2,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_9642_ZSI_IB, "Le9642",    2,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_9652_ZSI_IB, "Le9652",    2,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_9643_ZSI_IB, "Le9643",    1,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_9653_IB,     "Le9653",    1,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_9661,        "Le9661",    1,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_9662,        "Le9662",    2,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_9672_ZSI,    "Le9672",    2,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_9622_IB,     "Le9622",    2,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_9632_IB,     "Le9632",    2,   0,  &ss_zarlink_funs },
   { VD_ZARLINK_9632_FB,     "Le9632",    2,   0,  &ss_zarlink_funs },
#endif
};


/****************************************************************************
* Function implementation
****************************************************************************/

/*****************************************************************************
*  FUNCTION:   ss_send_evt
*
*  PURPOSE:    Queue a message for the controlling application
*
*  PARAMETERS: msgid - message id
*              size  - extra data size
*              data  - extra data to be sent. Note that the caller is
*                      responsible focurrentr freeing this memory.
*
*  RETURNS:    Nothing.
*
*****************************************************************************/
void ss_send_evt(enum ssevtid msgid, unsigned int size, void* data)
{
   struct ssevt msg;

   /* Check if there is enough space */
   if( atomic_read(&ssdev.msg_cnt) >= SSDEV_KFIFO_SIZE )
   {
      SSLOG_ERR("%s: no space in queue, drop message.\n", __FUNCTION__);
      return;
   }

   /* Create and queue the message */
   msg.id   = msgid;
   msg.size = size;
   if(size)
   {
      msg.data = kmalloc(size, GFP_KERNEL);
      memcpy(msg.data, data, size);
   }
   kfifo_in(&ssdev.msg_fifo, &msg, 1);

   /* Notify the application */
   atomic_inc(&ssdev.msg_cnt);
   if( atomic_read(&ssdev.open_cnt) > 0 )
      wake_up_interruptible(&ssdev.msg_q);
}


/*****************************************************************************
*  FUNCTION:   slicslac_ioctl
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
static long slicslac_ioctl(struct file *filp, unsigned int cmd,
                           unsigned long arg)
{
   int ret = -EINVAL;
   int i;

   i = ss_map_index(cmd, ioctl_hdlrs, cmd);
   if(i < 0)
   {
      SSLOG_ERR("%s: Invalid ioctl %u\n", __FUNCTION__, cmd);
      goto out;
   }

   if(ioctl_hdlrs[i].needs_lock)
   {
      /* Take driver semaphore */
      ret = down_interruptible(&ssdev.io_sem);
      if(ret)
      {
         SSLOG_DEBUG("%s: interrupted.\n", __FUNCTION__);
         goto out;
      }
   }

   ret = ioctl_hdlrs[i].hdlr(arg);

   if(ioctl_hdlrs[i].needs_lock)
      up(&ssdev.io_sem);

out:
   return (long) ret;
}

#ifdef CONFIG_COMPAT
/*****************************************************************************
*  FUNCTION:   slicslac_compat_ioctl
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
static long slicslac_compat_ioctl(struct file *filp, unsigned int cmd,
                                  unsigned long arg)
{
   /* A place-holder for pointer conversion in case it is required */
   return slicslac_ioctl(filp, cmd, arg);
}
#endif

/*****************************************************************************
*  FUNCTION:   ss_cmd_init
*
*  PURPOSE:    Initialization ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_init(unsigned long arg)
{
   VRG_COUNTRY country = arg;
   VOICE_CARD_PARMS* vp = ss_get_board_parms();
   int deviceId, i, ret = -EINVAL;

   if(ssdev.initialized)
   {
      SSLOG_WARNING("%s: already initialized\n", __FUNCTION__);
      return 0;
   }

   /* Sanity check on arguments */
   if( country >= VRG_COUNTRY_MAX )
   {
      SSLOG_ERR("%s: Invalid country id %d\n", __FUNCTION__,
            country);
      return -EINVAL;
   }

   /* Initialize the slic devices table */
   memset(&devices, 0, sizeof(devices));
   memset(&endpoints, 0, sizeof(endpoints));
   num_devs = 0;
   num_epts = 0;
   memset(&device_ids, 0, sizeof(device_ids));

   /* Iterate through the device table in boardParams and fetch the parameters
    * needed for voice device (e.g. SLIC) initialization. */
   for(deviceId = 0; deviceId < VD_MAX_VOICE_DEVICES &&
         vp->voiceDevice[deviceId].voiceDeviceType != VD_NONE;
         deviceId++)
   {
      num_devs++;
      devices[deviceId].locale     = country;
      devices[deviceId].vendorId   = vp->voiceDevice[deviceId].voiceDeviceType > VD_SILABS_MAXID ? VD_VOICE_ZARLINK : VD_VOICE_SILABS;

      /* Find the number of channels to initialize on the device */
      i = ss_map_index(vp->voiceDevice[deviceId].voiceDeviceType, slic_cfgs, type);
      if(i >= 0)
      {
         devices[deviceId].cfg = &slic_cfgs[i];
         if(devices[deviceId].cfg->funs->init)
         {
            ret = devices[deviceId].cfg->funs->init(deviceId, country, vp);
            if(ret)
               goto err_cleanup_devices;
         }
      }
      else
      {
         devices[deviceId].cfg = NULL;
         /* This is not a SLIC device */
         for(i = 0; i < VD_MAX_CHANNELS_PER_DEVICE; i++)
         {
            /* For each active channel, increment the number of endpoints */
            if(vp->voiceDevice[deviceId].channel[i].status == VD_VC_ACTIVE)
            {
               if(num_epts >= VD_MAX_VOICE_CHAN)
               {
                  SSLOG_ERR("%s: endpoint count exceeds VD_MAX_VOICE_CHAN\n", __FUNCTION__);
                  ret = -EINVAL;
                  goto err_cleanup_devices;
               }
               endpoints[num_epts].device = deviceId;
               endpoints[num_epts].type = SLIC_TYPE_INVALID;
               num_epts++;
            }
         }
         continue;
      }
   }

   /* Enable the failover relays */
   voice_pstn_relay_set(1);

   kerSysRegisterDyingGaspHandlerV2("slicslac", &slicslac_dying_gasp, NULL);

#if defined(CONFIG_BCM_VOICE_PWRCTL)
   register_slic_shutdown_callback(slicslac_shutdown_devices);
#endif

   ss_debug_init_devices();

   ssdev.initialized = 1;
   return 0;

err_cleanup_devices:
   ssdev.initialized = 1;
   ss_cmd_deinit(0);
   return ret;
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_deinit
*
*  PURPOSE:    Deinitialization ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_deinit(unsigned long arg)
{
   (void)arg;

   if(!ssdev.initialized)
      return 0;

   /* Disable the failover relays */
   voice_pstn_relay_set(0);

   kerSysDeregisterDyingGaspHandler("slicslac");

   ss_debug_deinit_devices();

   /* Iterate backwards through the device table in boardParams and fetch the
    * parameters needed for voice device (e.g. SLIC) deinitialization. */
   for(; num_devs > 0; num_devs--)
   {
      unsigned int deviceId = num_devs - 1;

      if(devices[deviceId].cfg)
      {
         if(devices[deviceId].cfg->funs->deinit)
            devices[deviceId].cfg->funs->deinit(deviceId);
         else
            SSLOG_WARNING("%s: device %d has no deinit function.\n",
                  __FUNCTION__, deviceId);
      }
      else
         SSLOG_WARNING("%s: Voice device %d has non-slic device type\n",
               __FUNCTION__, deviceId);

      devices[deviceId].cfg = NULL;
   }

   num_devs = 0;
   ssdev.initialized = 0;
   return 0;
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_getinitstatus
*
*  PURPOSE:    Get init status ioctl handler
*
*  PARAMETERS: arg - unused
*
*  RETURNS:    1 if SS_CMD_INIT has been called (and not since deinitialized),
*              0 otherwise
*
*****************************************************************************/
static int ss_cmd_getinitstatus(unsigned long arg)
{
   (void)arg;
   return ssdev.initialized;
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_setloglevel
*
*  PURPOSE:    Log level ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_setloglevel(unsigned long arg)
{
   loglevel = (unsigned int)arg;
   return 0;
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_getdlp
*
*  PURPOSE:    GetDLP ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_getdlp(unsigned long arg)
{
   SSARG_SLICSLACGAINS args;
   get_user_arg(arg, args);
   ss_validate(args.ept_id, get_dlp);

   args.dlp = devices[endpoints[args.ept_id].device].cfg->funs->get_dlp(args.ept_id);
   put_user_arg(arg, args);
   return 0;
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_getelp
*
*  PURPOSE:    GetELP ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_getelp(unsigned long arg)
{
   SSARG_SLICSLACGAINS args;
   get_user_arg(arg, args);
   ss_validate(args.ept_id, get_elp);

   args.elp = devices[endpoints[args.ept_id].device].cfg->funs->get_elp(args.ept_id);
   put_user_arg(arg, args);
   return 0;
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_getloopcurrent
*
*  PURPOSE:    Loop current ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_getloopcurrent(unsigned long arg)
{
   unsigned int ept_id = arg;
   ss_validate(ept_id, get_loop_current);

   return devices[endpoints[ept_id].device].cfg->funs->
      get_loop_current(ept_id);
}


/*****************************************************************************
*  FUNCTION:   ss_cmd_getovercurrentstatus
*
*  PURPOSE:    Over-current status ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_getovercurrentstatus(unsigned long arg)
{
   unsigned int ept_id = arg;
   ss_validate(ept_id, get_over_current_status);

   return devices[endpoints[ept_id].device].cfg->funs->
      get_over_current_status(ept_id);
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_getringparms
*
*  PURPOSE:    Get ring parms ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_getringparms(unsigned long arg)
{
   int ret;
   SSARG_RINGPARMS args;

   get_user_arg(arg, args);
   ss_validate(args.ept_id, get_ring_parms);

   ret = devices[endpoints[args.ept_id].device].cfg->funs->
      get_ring_parms(args.ept_id, &args.frequency, &args.waveshape,
            &args.voltage, &args.offset, &args.offset_cal);

   put_user_arg(arg, args);
   return ret;
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_getslicparms
*
*  PURPOSE:    Get slic parms ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_getslicparms(unsigned long arg)
{
   int ret;
   SSARG_SLICPARMS args;

   get_user_arg(arg, args);
   ss_validate(args.ept_id, get_slic_parms);

   ret = devices[endpoints[args.ept_id].device].cfg->funs->
      get_slic_parms(args.ept_id, &args.phase_reversal, &args.loop_current,
         (enum ss_slic_power_source*) &args.power_source,
         (enum ss_slic_mode*) &args.slic_mode);

   put_user_arg(arg, args);
   return ret;
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_isoffhook
*
*  PURPOSE:    Is offhook ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_isoffhook(unsigned long arg)
{
   unsigned int ept_id = arg;
   ss_validate(ept_id, is_offhook);

   return devices[endpoints[ept_id].device].cfg->funs->
      is_offhook(ept_id);
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_isringactive
*
*  PURPOSE:    Is ring active ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_isringactive(unsigned long arg)
{
   unsigned int ept_id = arg;
   ss_validate(ept_id, is_ring_active);

   return devices[endpoints[ept_id].device].cfg->funs->
      is_ring_active(ept_id);
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_ledcontrol
*
*  PURPOSE:    LED control ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_ledcontrol(unsigned long arg)
{
   SSARG_LEDCONTROL args;

   get_user_arg(arg, args);
   ss_validate(args.ept_id, led_control);

   return devices[endpoints[args.ept_id].device].cfg->funs->
      led_control(args.ept_id, args.value);
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_modecontrol
*
*  PURPOSE:    Mode control ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_modecontrol(unsigned long arg)
{
   SSARG_MODECONTROL args;

   get_user_arg(arg, args);
   ss_validate(args.ept_id, mode_control);

   return devices[endpoints[args.ept_id].device].cfg->funs->
      mode_control(args.ept_id, args.mode);
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_phrevcontrol
*
*  PURPOSE:    Phase reversal ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_phrevcontrol(unsigned long arg)
{
   SSARG_PHREVCONTROL args;

   get_user_arg(arg, args);
   ss_validate(args.ept_id, phase_reversal_control);

   return devices[endpoints[args.ept_id].device].cfg->funs->
      phase_reversal_control(args.ept_id, args.value);
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_test_load
*
*  PURPOSE:    test load ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 
*
*****************************************************************************/
static int ss_cmd_test_load(unsigned long arg)
{
   SSARG_TEST_LOAD args;

   get_user_arg(arg, args);
   ss_validate(args.ept_id, set_test_load);
   
   devices[endpoints[args.ept_id].device].cfg->funs->set_test_load(args.ept_id, args.enable);

   return 0;
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_set_vdc
*
*  PURPOSE:    to set the voice device data in the driver
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_set_vdc(unsigned long arg)
{
   get_user_arg(arg, voiceParms);
   return 0;
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_processevents
*
*  PURPOSE:    Process SLIC events ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_processevents(unsigned long arg)
{
   unsigned int ept_id = arg;
   ss_validate(ept_id, process_events);

   return devices[endpoints[ept_id].device].cfg->funs->
      process_events(ept_id);
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_setboostedloopcurrent
*
*  PURPOSE:    Set boosted loop current ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_setboostedloopcurrent(unsigned long arg)
{
   SSARG_SETBOOSTEDLOOPCURRENT args;

   get_user_arg(arg, args);
   ss_validate(args.ept_id, set_boosted_loop_current);

   return devices[endpoints[args.ept_id].device].cfg->funs->
      set_boosted_loop_current(args.ept_id, args.value);
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_setfastslicmode
*
*  PURPOSE:    Set fast slic mode ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_setfastslicmode(unsigned long arg)
{
   SSARG_SETBOOSTEDLOOPCURRENT args;

   get_user_arg(arg, args);
   if(args.ept_id >= VD_MAX_VOICE_CHAN ||
         endpoints[args.ept_id].type == SLIC_TYPE_INVALID)
   {
      SSLOG_ERR("%s: Invalid endpoint id %d\n", __FUNCTION__,
             args.ept_id);
      return -EINVAL;
   }

   endpoints[args.ept_id].fastslic = args.value;
   return 0;
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_setpowersource
*
*  PURPOSE:    Set power source ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_setpowersource(unsigned long arg)
{
   SSARG_SETPOWERSOURCE args;

   get_user_arg(arg, args);
   ss_validate(args.ept_id, set_power_source);

   return devices[endpoints[args.ept_id].device].cfg->funs->
      set_power_source(args.ept_id, args.source);
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_setringparms
*
*  PURPOSE:    Set ring parameters ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_setringparms(unsigned long arg)
{
   SSARG_RINGPARMS args;

   get_user_arg(arg, args);
   ss_validate(args.ept_id, set_ring_parms);

   return devices[endpoints[args.ept_id].device].cfg->funs->
      set_ring_parms(args.ept_id, args.frequency, args.waveshape,
            args.voltage, args.offset, args.offset_cal);
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_setslicparms
*
*  PURPOSE:    Set SLIC parameters ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_setslicenable(unsigned long arg)
{
   SSARG_SETSLICENABLE args;

   get_user_arg(arg, args);
   ss_validate(args.ept_id, set_slic_enable);

   return devices[endpoints[args.ept_id].device].cfg->funs->
      set_slic_enable(args.ept_id, args.value);
}

/*****************************************************************************
*  FUNCTION:   ss_cmd_line_test
*
*  PURPOSE:    Line test ioctl handler
*
*  PARAMETERS: arg - argument passed from userspace
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int ss_cmd_line_test(unsigned long arg)
{
   SSARG_LINE_TEST args;
   unsigned int ret = -EINVAL;

   get_user_arg(arg, args);
   ss_validate_warn(args.ept_id, line_test, 1);

   ret = down_interruptible(&test.test_sem);
   if(ret)
   {
      SSLOG_DEBUG("%s: interrupted.\n", __FUNCTION__);
      goto out;
   }

   test.ept_id  = args.ept_id;
   test.test_id = args.test_id;
   ret = schedule_work(&test_work);
   /* Block until the test completes so SS_CMD_DEINIT cannot free channels under
    * us. test_sem is released by ss_line_test_work() as its last step. (Not
    * using flush_work(): it is GPL-only and this module is not GPL.) */
   down(&test.test_sem);
   up(&test.test_sem);

out:
   return ret;
}

/*****************************************************************************
*  FUNCTION:   ss_line_test_work
*
*  PURPOSE:    Runs the line test in the context of the workqueue thread
*
*  PARAMETERS: work - pointer to work struct
*
*  RETURNS:    nothing
*
*****************************************************************************/
static void ss_line_test_work(struct work_struct *work)
{
   struct ss_lt_result res;

   res.ept_id  = test.ept_id;
   res.test_id = test.test_id;
   res.ret     = devices[endpoints[test.ept_id].device].cfg->funs->
      line_test(res.ept_id, res.test_id, &res.data);
   if(res.ret)
      SSLOG_WARNING("%s: test %d, ept %d returned %d\n", __FUNCTION__,
                    test.test_id, test.ept_id, res.ret);

   /* Notify the application of the results */
   ss_send_evt(SS_EVT_LINE_TEST_RESULTS, sizeof(res), &res);

   up(&test.test_sem);
}


/*****************************************************************************
*  FUNCTION:   slicslac_dying_gasp
*
*  PURPOSE:    Dying gasp handler for SLIC/SLAC
*
*  PARAMETERS: arg - unused
*
*  RETURNS:    Nothing
*
*****************************************************************************/
static void slicslac_dying_gasp(void *context, int event)
{
   if(event != DGASP_EVT_PWRDOWN)
      return;

   /* Set our printk level to 0 to stop everything from printing */
   loglevel = 0;

   /* Disable failover relays, then reset all the SLICs to power them off */
   voice_pstn_relay_set(0);
   bcm_spi_voice_reset_all_dev(1);/* set all slac reset to low*/
}


/*****************************************************************************
*  FUNCTION:   slicslac_open
*
*  PURPOSE:    Handle the driver opening
*
*  PARAMETERS: inode - pointer to the kernel inode struct
*              filp  - pointer to the kernel file struct
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int slicslac_open(struct inode *inode, struct file *filp)
{
   atomic_inc(&ssdev.open_cnt);
   return (0);
}


/*****************************************************************************
*  FUNCTION:   slicslac_release
*
*  PURPOSE:    Handle the driver releasal
*
*  PARAMETERS: inode - pointer to the kernel inode struct
*              filp  - pointer to the kernel file struct
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int slicslac_release(struct inode *inode, struct file *filp)
{
   /* Ensure the device is deinitialized if everyone closes it */
   if(atomic_dec_return(&ssdev.open_cnt) == 0)
      ss_cmd_deinit(0);

   return (0);
}


/*****************************************************************************
*  FUNCTION:   slicslac_llseek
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
static loff_t slicslac_llseek(struct file *filp, loff_t offset, int origin)
{
   return -ESPIPE;
}


/*****************************************************************************
*  FUNCTION:   slicslac_read
*
*  PURPOSE:    Handle the driver read
*
*  PARAMETERS: filp  - pointer to the drive file
*              buf   - userspace buffer
*              size  - length to read
*              fpos  - file offset
*
*  RETURNS:    number of bytes read on success, error code otherwise
*
*****************************************************************************/
static ssize_t slicslac_read(struct file *filp, char __user *buf, size_t size,
      loff_t *fpos)
{
   int          ret, length;
   struct ssevt msg;

   /* Check if the kfifo has any data available */
   if( atomic_read(&ssdev.msg_cnt) == 0 )
   {
      /* If there is no data yet, wait until there is some */
      ret = wait_event_interruptible(ssdev.msg_q,
            (atomic_read(&ssdev.msg_cnt) > 0));
      if(ret != 0)
         return ret;
   }

   /* If we have a message, pass it to userspace */
   ret = kfifo_out(&ssdev.msg_fifo, &msg, 1);
   if(!ret)
   {
      SSLOG_ERR("%s: Invalid message in kfifo!\n", __FUNCTION__);
      goto read_err;
   }
   length = sizeof(msg) - sizeof(msg.data);
   if(size < length + msg.size)
   {
      SSLOG_WARNING("%s: not enough space to pass message\n", __FUNCTION__);
      goto read_free_msgdata;
   }
   ret = copy_to_user(buf, &msg, length);
   if(ret)
   {
      SSLOG_ERR("%s: Unable to copy msg to userspace: %d\n",
            __FUNCTION__, ret);
      goto read_free_msgdata;
   }
   ret = copy_to_user(&buf[length], msg.data, msg.size);
   if(ret)
   {
      SSLOG_ERR("%s: Unable to copy data to userspace: %d\n",
            __FUNCTION__, ret);
      goto read_free_msgdata;
   }

   if(msg.size)
      kfree(msg.data);

   /* Decrement the FIFO message count, move the fpos forward and return the
    * number of read bytes. */
   atomic_dec(&ssdev.msg_cnt);
   *fpos += sizeof(msg.id) + sizeof(msg.size) + msg.size;
   return (sizeof(msg.id) + sizeof(msg.size) + msg.size);

read_free_msgdata:
   if(msg.size)
      kfree(msg.data);
read_err:
   return -EINVAL;
}


/*****************************************************************************
*  FUNCTION:   slicslac_poll
*
*  PURPOSE:    Handle the driver poll
*
*  PARAMETERS: filp - pointer to the driver file
*              wait - pointer to poll_table_struct
*
*  RETURNS:    mask of availability of read/write
*
*****************************************************************************/
static unsigned int slicslac_poll(struct file *filp,
      struct poll_table_struct *wait)
{
   unsigned int mask = 0;

   poll_wait(filp, &ssdev.msg_q, wait);
   if(!kfifo_is_empty(&ssdev.msg_fifo))
      mask |= POLLIN | POLLRDNORM;

   return mask;
}


/*****************************************************************************
*  FUNCTION:   slicslac_init
*
*  PURPOSE:    Handle the module initialization.
*
*  PARAMETERS: none
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int __init slicslac_init(void)
{
   int ret = -EINVAL;
   loglevel = 8;
   SSLOG_NOTICE("%s: Starting SLIC/SLAC driver.\n", __FUNCTION__);

   /* Initialize boardparms */
   if(!ss_get_board_parms())
      goto err;

   /* Initialize the device variables */
   atomic_set(&ssdev.open_cnt, 0);
   atomic_set(&ssdev.msg_cnt, 0);
   INIT_KFIFO(ssdev.msg_fifo);
   sema_init(&ssdev.io_sem, 1);
   init_waitqueue_head(&ssdev.msg_q);
   sema_init(&test.test_sem, 1);
   ssdev.initialized = 0;

   /* create the character device */
   cdev_init(&ssdev.ss_cdev, &slicslac_fops);
   ret = cdev_add(&ssdev.ss_cdev, MKDEV(SSDEV_MAJOR, SSDEV_MINOR), 1);
   if(ret)
   {
      SSLOG_CRIT("%s: Error adding char device: %d\n", __FUNCTION__, ret);
      goto err;
   }

   /* initialize debug data */
   ss_debug_init();
   
   /* Initialize system services for SLIC drivers */
#if SLACVENDOR_CFG_ZARLINK
   VpSysServiceInit();
#endif
   return 0;

err:
   return ret;
}


/*****************************************************************************
*  FUNCTION:   slicslac_cleanup
*
*  PURPOSE:    Handle the module deinitialization.
*
*  PARAMETERS: none
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static void __exit slicslac_deinit(void)
{
   SSLOG_NOTICE("%s: Cleaning up SLIC/SLAC driver...\n", __FUNCTION__);

   /* Make sure to wait for any pending workqueue items */
   down(&test.test_sem);

   /* deinitialize debug data */
   ss_debug_deinit();

   /* delete the character device */
   cdev_del(&ssdev.ss_cdev);

   SSLOG_NOTICE("%s: SLIC/SLAC driver unloaded OK.\n", __FUNCTION__);
}

/*****************************************************************************
*  FUNCTION:   ss_get_board_parms
*
*  PURPOSE:    return a pointer to voice daughter card parameters
*
*  PARAMETERS: none
*
*  RETURNS:    boardparameter 
*
*****************************************************************************/
VOICE_CARD_PARMS* ss_get_board_parms(void)
{
   return &voiceParms;
}

/*****************************************************************************
*  FUNCTION:   slicslac_shutdown_devices
*
*  PURPOSE:    safely shut down slics directly if needed
*
*  PARAMETERS: none
*
*  RETURNS:    0 on success, error code otherwise 
*
*****************************************************************************/
int slicslac_shutdown_devices(void)
{
    unsigned int deviceId;
    int ret = SS_STATUS_SUCCESS;

    if (num_devs >= VD_MAX_VOICE_DEVICES) 
    {
        SSLOG_WARNING("%s: Wrong SLIC device number (%d)\n", __func__, num_devs);
        return SS_STATUS_INVALID_ARG;
    }

    for(deviceId = 0; deviceId < num_devs; deviceId++)
    {
        /* Non-SLIC devices have no cfg. Skip. */
        if (!devices[deviceId].cfg)
            continue;

        if (devices[deviceId].cfg->funs->shutdown_device(deviceId))
        {
            SSLOG_ERR("%s: Shut down device%u failed(%d).\n", __func__, deviceId,ret);
            ret = SS_STATUS_FAILURE;
        }
    }
    return ret;
}
EXPORT_SYMBOL(slicslac_shutdown_devices);

module_init(slicslac_init);
module_exit(slicslac_deinit);

MODULE_LICENSE("Proprietary");
MODULE_AUTHOR("Broadcom");
MODULE_DESCRIPTION("BRCM VoIP SLIC/SLAC driver");

