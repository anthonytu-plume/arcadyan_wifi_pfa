/****************************************************************************
 *
 * <:copyright-BRCM:2016:proprietary:voice
 * 
 *    Copyright (c) 2016 Broadcom 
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
#include <linux/module.h>
#include <linux/poll.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/sched.h>
#include <linux/proc_fs.h>

#include <bcm_slicslac.h>
#include <slicslac_private.h>

#include <linux/version.h>
#if LINUX_VERSION_CODE < KERNEL_VERSION(5,17,0)
#define pde_data PDE_DATA
#endif

#ifdef SLACVENDOR_CFG_ZARLINK
#include <vp_api.h>
#endif

/* ---- Types and constants ---------------------------------------------- */

/* ---- Macros ----------------------------------------------------------- */
#define ss_validate(ept_id, fun)                                      \
   if(!devices[endpoints[ept_id].device].cfg) {                       \
      SSLOG_WARNING("%s: No configuration for device %d, ept %ld\n",   \
                __FUNCTION__, endpoints[ept_id].device, ept_id);      \
      return -EINVAL;                                                 \
   }                                                                  \
   else if(!devices[endpoints[ept_id].device].initialized) {          \
      SSLOG_WARNING("%s: device %d, ept %ld is not yet initialized\n", \
                __FUNCTION__, endpoints[ept_id].device, ept_id);      \
      return -EINVAL;                                                 \
   }                                                                  \
   else if(!devices[endpoints[ept_id].device].cfg->funs->fun) {       \
      SSLOG_WARNING("%s: device %d, ept %ld has no dump function\n",   \
            __FUNCTION__, endpoints[ept_id].device, ept_id);          \
      return 0;                                                       \
   }
#define DEFINE_SIMPLE_STRING(__fops, __read, __write)       \
static const struct proc_ops __fops = {                     \
   .proc_read     = __read,                                 \
   .proc_write    = __write,                                \
};

#define DBPRINTF_SETUP() \
   char tmp[256];        \
   size_t size;          \
   ssize_t ret = 0;      \
   if(*f_pos) return 0

#define DBPRINTF_END()   \
   *f_pos += ret;        \
   return ret

#define DBPRINTF(fmt, ...)                                    \
   do {                                                       \
      size_t uncopied = 0;                                    \
      size = scnprintf(tmp, sizeof(tmp), fmt, ##__VA_ARGS__); \
      uncopied = copy_to_user(&buf[ret], tmp, size);          \
      ret += (size - uncopied);                               \
   } while(0)

#define VENDOR_API_VERSION "version"
#define BOARD_INFO_IDS     "boardinfo"

#ifdef CONFIG_PROC_FS
/* ---- Local variables -------------------------------------------------- */
static struct proc_dir_entry *debug_dir;
static int    ss_debug_get_vendor_id(void);
extern void   print_device_info(SiVoiceChanType_ptr chanPtr);

/* ---- Function implementation ------------------------------------------ */

/* for board ID & daughtcard ID */
static ssize_t ss_debug_boardInfo_read(struct file *filp, char __user *buf,
                                     size_t count, loff_t *f_pos)
{
   VOICE_CARD_PARMS* vp;
   DBPRINTF_SETUP();
   vp = ss_get_board_parms();
   DBPRINTF("DaughterCardName=%s\n",vp->szBoardId);
   DBPRINTF_END();
   return 0;
}

static ssize_t ss_debug_boardInfo_write(struct file *file,
                                      const char __user *user_buf,
                                      size_t count, loff_t *ppos)
{
   return -EINVAL;
}

DEFINE_SIMPLE_STRING(ss_debug_boardInfo_fops, ss_debug_boardInfo_read,
                     ss_debug_boardInfo_write);

/* for API version of 2 vendors */                     
static ssize_t ss_debug_version_read(struct file *filp, char __user *buf,
                                     size_t count, loff_t *f_pos)
{
#ifdef SLACVENDOR_CFG_SILABS
   if( ss_debug_get_vendor_id() == VD_VOICE_SILABS)
   {
      extern const char *SiVoiceAPIVersion;
      SS_DEBUG_PRINT("ProSLIC version:\t%s\n", SiVoiceAPIVersion);
   }
#endif
#ifdef SLACVENDOR_CFG_ZARLINK
   /* See VpPrintVpApiVersion() in vp_debug.c */
   if( ss_debug_get_vendor_id() == VD_VOICE_ZARLINK)
   {
      SS_DEBUG_PRINT("VP-API version:\t%d.%d.%d.%d\n",
         VP_API_VERSION_MAJOR_NUM, VP_API_VERSION_MINOR_NUM,
         VP_API_VERSION_MINI_NUM,  VP_API_VERSION_PATCH_NUM);
   }
#endif
   return 0;
}
static ssize_t ss_debug_version_write(struct file *file,
                                      const char __user *user_buf,
                                      size_t count, loff_t *ppos)
{
   return -EINVAL;
}
DEFINE_SIMPLE_STRING(ss_debug_version_fops, ss_debug_version_read,
                     ss_debug_version_write);
                     
/* Functions relating to dumping of ram or registers */
static int ss_debug_open(struct inode *inode, struct file *filp)
{
   filp->private_data = inode->i_private;
   return 0;
}
static int ss_debug_release(struct inode *inode, struct file *filp)
{
   return 0;
}
static loff_t ss_debug_llseek(struct file *filp, loff_t offset, int origin)
{
   return -ESPIPE;
}

static ssize_t ss_debug_dump_reg(struct file *filp, char __user *buf,
                                 size_t count, loff_t *f_pos)
{
   unsigned long ept_id =(unsigned long) pde_data(file_inode(filp));
   ss_validate(ept_id,dump_reg);
		
   devices[endpoints[ept_id].device].cfg->funs->dump_reg(ept_id);

   return 0;
}

static ssize_t ss_debug_readwrite_reg(struct file *filp,
                                  const char __user *user_buf,
                                  size_t count, loff_t *ppos)
{
	 unsigned int ret;
   unsigned char bufferPtr[DEBUG_STR_LEN];
   unsigned long ept_id =(unsigned long) pde_data(file_inode(filp));
   
   ss_validate(ept_id,readwrite_reg);
   
   if( count >= sizeof(bufferPtr) )
   {
   	  SS_DEBUG_PRINT("%s: Error,command too long(>%d). \n", __FUNCTION__, (int)sizeof(bufferPtr));
   	  return -EINVAL;
   }
   memset(bufferPtr, 0, sizeof(bufferPtr));
   ret = copy_from_user( bufferPtr, user_buf, count );
   if (ret)
      return ret;
   
   devices[endpoints[ept_id].device].cfg->funs->readwrite_reg(ept_id, bufferPtr);

   return count;
}

static const struct proc_ops debug_register_fops = {
   .proc_lseek    = ss_debug_llseek,
   .proc_open     = ss_debug_open,
   .proc_release  = ss_debug_release,
   .proc_read     = ss_debug_dump_reg,
   .proc_write    = ss_debug_readwrite_reg,
};

static ssize_t ss_debug_dump_ram(struct file *filp, char __user *buf,
                                 size_t count, loff_t *f_pos)
{
   unsigned long ept_id =(unsigned long) pde_data(file_inode(filp));
   ss_validate(ept_id,dump_ram);
   devices[endpoints[ept_id].device].cfg->funs->dump_ram(ept_id);
   return 0;
}

static ssize_t ss_debug_readwrite_ram(struct file *filp,
                                  const char __user *user_buf,
                                  size_t count, loff_t *ppos)
{
   unsigned long ept_id =(unsigned long) pde_data(file_inode(filp));
   unsigned int ret;
   unsigned char bufferPtr[DEBUG_STR_LEN];
   
   ss_validate(ept_id,readwrite_ram);
   
   if( count >= sizeof(bufferPtr) )
   {
   	  SS_DEBUG_PRINT("%s: Error:command too long(>%d). \n", __FUNCTION__, (int)sizeof(bufferPtr));
   	  return -EINVAL;
   }
   memset(bufferPtr, 0, sizeof(bufferPtr));
   ret = copy_from_user( bufferPtr, user_buf, count );
   if (ret)
      return ret;
   
   devices[endpoints[ept_id].device].cfg->funs->readwrite_ram(ept_id, bufferPtr);

   return count;
}

static const struct proc_ops debug_ram_fops = {
   .proc_lseek    = ss_debug_llseek,
   .proc_open     = ss_debug_open,
   .proc_release  = ss_debug_release,
   .proc_read     = ss_debug_dump_ram,
   .proc_write    = ss_debug_readwrite_ram,
};

/* for ringing available lines*/
static ssize_t ss_debug_ring_read(struct file *filp,
                                  char __user *user_buf,
                                  size_t count, loff_t *ppos)
{
   unsigned long ept_id =(unsigned long) pde_data(file_inode(filp));
   SS_DEBUG_PRINT("Use: echo \"1\">ring%lu to start ringing on line%lu. \"0\" to stop ringing \n",ept_id, ept_id );
	return 0;
}
static ssize_t ss_debug_ring_write(struct file *filp,
                                  const char __user *user_buf,
                                  size_t count, loff_t *ppos)
{
   unsigned long ept_id =(unsigned long) pde_data(file_inode(filp));
   unsigned int ret;
   unsigned char bufferPtr[DEBUG_STR_LEN];
   
   ss_validate(ept_id,line_ring);

   if( count >= sizeof(bufferPtr) )
   {
   	  SS_DEBUG_PRINT("%s: Error:command too long(>%d). \n", __FUNCTION__, (int)sizeof(bufferPtr));
   	  return -EINVAL;
   }
   memset(bufferPtr, 0, sizeof(bufferPtr));
   ret = copy_from_user( bufferPtr, user_buf, count );
   if (ret)
      return ret;
   
   devices[endpoints[ept_id].device].cfg->funs->line_ring(ept_id,bufferPtr);

   return count;
}

static const struct proc_ops debug_ring_fops = {
   .proc_lseek    = ss_debug_llseek,
   .proc_open     = ss_debug_open,
   .proc_release  = ss_debug_release,
   .proc_read     = ss_debug_ring_read,
   .proc_write    = ss_debug_ring_write,
};

void ss_debug_init_devices(void)
{
   int i;
   char debug_name[50];
   struct proc_dir_entry *proc_entry;
   
   for(i = 0; i < num_epts; i++)
   {
      if(endpoints[i].type == SLIC_TYPE_INVALID)
         continue;

      sprintf(debug_name, "reg%d", i);
	  /* debug_register_fops uses struct proc_ops in 5.15 Kernel*/
      proc_entry = (struct proc_dir_entry*) proc_create_data(debug_name, S_IRUSR | S_IWUSR, debug_dir, &debug_register_fops, (void *)(long)i);
      if( !proc_entry )
      {
         return;
      }
      endpoints[i].debugEntry[SLIC_DEBUG_ENTRY_REG] = proc_entry;
      
      if( ss_debug_get_vendor_id() == VD_VOICE_SILABS )
      {      
         /* Create RAM and Reg entries */
         sprintf(debug_name, "ram%d", i);
         proc_entry = proc_create_data(debug_name, S_IRUSR | S_IWUSR, debug_dir, &debug_ram_fops, (void *)(long)i);
         if( proc_entry == NULL)
         {
         	 return;
         }
         endpoints[i].debugEntry[SLIC_DEBUG_ENTRY_RAM] = proc_entry;
      }
      
      if(endpoints[i].type == SLIC_TYPE_FXS)
      {
         sprintf(debug_name, "ring%d", i);
         proc_entry = (struct proc_dir_entry*) proc_create_data(debug_name, S_IRUSR | S_IWUSR, debug_dir, &debug_ring_fops, (void *)(long)i);
         if( proc_entry == NULL)
         {
           return;
         }
         endpoints[i].debugEntry[SLIC_DEBUG_ENTRY_RING] = proc_entry;
      }
   }
}

void ss_debug_init(void)
{
   debug_dir = proc_mkdir("slicslac", NULL);                      
   proc_create(VENDOR_API_VERSION, S_IRUGO, debug_dir, &ss_debug_version_fops);
   proc_create(BOARD_INFO_IDS, S_IRUGO, debug_dir, &ss_debug_boardInfo_fops);
}

void ss_debug_deinit_devices(void)
{
   int i;
   for(i = 0; i < num_epts; i++)
   {
   	  if( endpoints[i].debugEntry[SLIC_DEBUG_ENTRY_RAM] )
   		   proc_remove( endpoints[i].debugEntry[SLIC_DEBUG_ENTRY_RAM]);
   	  if( endpoints[i].debugEntry[SLIC_DEBUG_ENTRY_REG] )
   		   proc_remove( endpoints[i].debugEntry[SLIC_DEBUG_ENTRY_REG]);
   	  if( endpoints[i].debugEntry[SLIC_DEBUG_ENTRY_RING] )
   		   proc_remove( endpoints[i].debugEntry[SLIC_DEBUG_ENTRY_RING]);
   }
   SS_DEBUG_PRINT("Slicslac debug: all line entries deleted.\n");
}

void ss_debug_deinit(void)
{
   remove_proc_entry(VENDOR_API_VERSION,debug_dir);
   remove_proc_entry(BOARD_INFO_IDS,debug_dir);
   remove_proc_entry("slicslac", NULL );
   SS_DEBUG_PRINT("Slicslac debug proc entries deleted.\n");
}

/* get slicslac vendor ID, all lines are same vendor */
static int ss_debug_get_vendor_id(void)
{
	return devices[0].vendorId;
}
	
#else

void ss_debug_init(void) { }
void ss_debug_deinit(void) { }

#endif /* CONFIG_DEBUG_FS */
