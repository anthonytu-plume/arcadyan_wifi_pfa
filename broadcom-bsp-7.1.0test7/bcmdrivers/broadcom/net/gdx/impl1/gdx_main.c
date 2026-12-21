/*
   <:copyright-BRCM:2021:DUAL/GPL:standard
   
      Copyright (c) 2021 Broadcom 
      All Rights Reserved
   
   Unless you and Broadcom execute a separate written software license
   agreement governing use of this software, this software is licensed
   to you under the terms of the GNU General Public License version 2
   (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
   with the following added to such license:
   
      As a special exception, the copyright holders of this software give
      you permission to link this software with independent modules, and
      to copy and distribute the resulting executable under terms of your
      choice, provided that you also meet, for each linked independent
      module, the terms and conditions of the license of that module.
      An independent module is a module which is not derived from this
      software.  The special exception does not apply to any modifications
      of the software.
   
   Not withstanding the above, under no circumstances may you combine
   this software in any way with any other Broadcom software provided
   under a license other than the GPL, without Broadcom's express prior
   written consent.
   
   :>
 */

/****************************************************************************/
/**                                                                        **/
/** Generic Device Accelerator (GDX) Driver                                **/
/**                                                                        **/
/** Title:                                                                 **/
/**                                                                        **/
/**   Generic device accelerator interface.                                **/
/**                                                                        **/
/** Abstract:                                                              **/
/**                                                                        **/
/**   GDX driver functions common to both hardware and software            **/
/**   acceleration                                                         **/
/**                                                                        **/
/** Allocated requirements:                                                **/
/**                                                                        **/
/** Allocated resources:                                                   **/
/**                                                                        **/
/**                                                                        **/
/**                                                                        **/
/****************************************************************************/

#include <linux/nbuff.h>
#include "linux/gbpm.h"
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/version.h>
#include "gdx.h"

extern int  gdx_priv_init(uint32_t page_size, uint32_t max_skb_frags,
                          const gdx_netdev_field_offset_t *nd_off);
extern void gdx_priv_uninit(void);

int (*gdx_hw_accel_loopbk_fn)(struct sk_buff *skb, bool l3_packet) = NULL;
int (*gdx_hw_accel_spdtest_tx_start_fn)(struct sk_buff *skb) = NULL;

int gdx_print_lvl = GDX_PRINT_LVL_ERROR;

/* GDX debug mask 
 * bit[0] - force nonlinear packets to the GDX 
 * bit[1] - force l3 packets to the GDX 
 * bit[24:16] - hdrlen in case of nonlinear packet, this hdrlen will be in
 * skb->data reset will be in frags */
int gdx_dbg_mask = 0;
int gdx_dbg_force_nonlinear_pkts = 0;
int gdx_dbg_nonlinear_hdrlen     = 0;
int gdx_dbg_force_l3_pkts        = 0;
int gdx_bulk_free_support        = 0;

/* /proc/gdx directory, owned here so it exists regardless of CONFIG_BCM_GDX_HW */
static struct proc_dir_entry *proc_gdx_dir;

extern int gdx_priv_proc_init(struct proc_dir_entry *parent_dir);
extern void gdx_priv_proc_uninit(struct proc_dir_entry *parent_dir);

#define GDX_DBG_FORCE_NONLINEAR_PKTS_MASK 0x0001
#define GDX_DBG_FORCE_L3_PKTS_MASK 0x0002
#define GDX_DBG_MASK_NONLINEAR_HDRLEN_OFFSET 16
#define GDX_DBG_MASK_NONLINEAR_HDRLEN_MASK   0xFF

static int gdx_dbg_mask_show(struct seq_file *s, void *v)
{
   seq_printf(s, "Force non-linear packets mask : 0x1\n");
   seq_printf(s, "Force layer 3 packets mask    : 0x2\n");
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4,19,0))
   seq_printf(s, "0x%08x\n", gdx_dbg_mask);
   return 0;
#else
   return seq_printf(s, "0x%08x\n", gdx_dbg_mask);
#endif
}

static int gdx_dbg_mask_open(struct inode *inode, struct file *file)
{
   return single_open(file, gdx_dbg_mask_show, NULL);
}

static ssize_t gdx_dbg_mask_write(struct file *file, const char __user *buf, size_t len, loff_t *offset)
{
   unsigned int val = 0;
   ssize_t ret;

   ret = kstrtouint_from_user(buf, len, 16, &val);
   if(ret < 0)
      return ret;

   gdx_dbg_mask = val;
   gdx_dbg_force_nonlinear_pkts = gdx_dbg_mask & GDX_DBG_FORCE_NONLINEAR_PKTS_MASK;
   gdx_dbg_force_l3_pkts        = gdx_dbg_mask & GDX_DBG_FORCE_L3_PKTS_MASK;
   gdx_dbg_nonlinear_hdrlen     = ((gdx_dbg_mask >> GDX_DBG_MASK_NONLINEAR_HDRLEN_OFFSET) \
                                  & GDX_DBG_MASK_NONLINEAR_HDRLEN_MASK);

   GDX_PRINT_INFO("gdx_dbg_mask:%08x",gdx_dbg_mask);
   GDX_PRINT_INFO("gdx_dbg_force_nonlinear_pkts:%u",gdx_dbg_force_nonlinear_pkts);
   GDX_PRINT_INFO("gdx_dbg_force_l3_pkts:%u",gdx_dbg_force_l3_pkts);
   GDX_PRINT_INFO("gdx_dbg_nonlinear_hdrlen:%u",gdx_dbg_nonlinear_hdrlen);
   return len;
}

#if (LINUX_VERSION_CODE > KERNEL_VERSION(5,10,0))
static const struct proc_ops gdx_dbg_mask_proc_fops = {
   .proc_open    = gdx_dbg_mask_open,
   .proc_read    = seq_read,
   .proc_lseek   = seq_lseek,
   .proc_write   = gdx_dbg_mask_write,
   .proc_release = single_release
};
#else
static const struct file_operations gdx_dbg_mask_proc_fops = {
   .open         = gdx_dbg_mask_open,
   .read         = seq_read,
   .llseek       = seq_lseek,
   .write        = gdx_dbg_mask_write,
   .release      = single_release
};
#endif

/* Creates /proc/gdx and the entries that exist regardless of CONFIG_BCM_GDX_HW */
static int gdx_proc_init(void)
{
    if (!(proc_gdx_dir = proc_mkdir("gdx", NULL)))
        goto fail;

    if (!proc_create("dbg", 0644, proc_gdx_dir, &gdx_dbg_mask_proc_fops))
        goto fail;

    if (gdx_priv_proc_init(proc_gdx_dir))
        goto fail;

    return 0;

fail:
    GDX_PRINT_ERROR("Failed to create proc /gdx");
    remove_proc_entry("gdx", NULL);
    return (GDX_FAILURE);
}

static void gdx_proc_uninit(void)
{
    gdx_priv_proc_uninit(proc_gdx_dir);
    remove_proc_entry("dbg", proc_gdx_dir);
    remove_proc_entry("gdx", NULL);
}

int gdx_hw_init(struct proc_dir_entry *parent_dir);
int gdx_is_hw_frag_gather_supported(void);
int gdx_skb_offset_check(gdx_skb_field_offset_t *skb_field_offset_p);
long gdx_calc_fkb_to_pdata_offset(void);
void gdx_fkb_free_flush(int cnt, void **buf_arry);
void gdx_hw_uninit(struct proc_dir_entry *parent_dir);


/* Dummy mult free function to free fkb one by one */
static inline void gdx_free_mult_buf_dummy(int cnt, void **buf_arry)
{
    int idx;
    for (idx=0; idx < cnt; idx++)
    {
        /* coverity[offset_free] caller verifies the addresses in the array */
        fkb_free(BCM_PDATA_TO_PFKBUFF(buf_arry[idx]));
    }
}

void gdx_fkb_free_flush(int cnt, void **buf_arry)
{
    /* flush  any buffers in the array */
#if defined(CONFIG_BCM_RUNNER_FEED_RING_SUPPORT)
    /*In feed Ring platforms, these buffers needs to be recycled through it and
     * its recycle handler doesn't support bulk free */
    gdx_free_mult_buf_dummy(cnt, buf_arry);
#else
    gbpm_free_mult_buf(cnt, buf_arry);
#endif
}

#if !defined(CONFIG_BCM_GDX_HW)
/* GDX HW Acceleration not supported. Declare dummy functions */
int gdx_hw_init(struct proc_dir_entry *parent_dir)
{
    return 0;
}

void gdx_hw_uninit(struct proc_dir_entry *parent_dir)
{
    return;
}
#else
extern int  gdx_hw_init(struct proc_dir_entry *parent_dir);
extern void gdx_hw_uninit(struct proc_dir_entry *parent_dir);
#endif

/*
 * Check if frag gather is supported in hardware accelerator 
 * for the input device.
 */
int gdx_is_hw_frag_gather_supported(void)
{
#if defined(CONFIG_BCM_RUNNER_FRAG_GATHER)
    return 1;
#endif
    return 0;
}

/*
 * Check if there is any difference in the skb offset between gdx
 * binary and the opensource. Helps detect any mismatch when patches 
 * are provided to customers. 
 * Note: The fields that are checked here are the ones that are 
 * accessed by the GDX binary.
 */
int gdx_skb_offset_check(gdx_skb_field_offset_t *skb_field_offset_p)
{
    /* Compare the skb field offsets between the
       opensource and GDX binary */
    GDX_CHECK_SKB_OFFSET_RET(skb_field_offset_p, data);
    GDX_CHECK_SKB_OFFSET_RET(skb_field_offset_p, __pkt_type_offset);
    GDX_CHECK_SKB_OFFSET_RET(skb_field_offset_p, protocol);
    GDX_CHECK_SKB_OFFSET_RET(skb_field_offset_p, head);
    GDX_CHECK_SKB_OFFSET_RET(skb_field_offset_p, transport_header);
    GDX_CHECK_SKB_OFFSET_RET(skb_field_offset_p, network_header);
    GDX_CHECK_SKB_OFFSET_RET(skb_field_offset_p, dev);
    GDX_CHECK_SKB_OFFSET_RET(skb_field_offset_p, bcm_ext);
    GDX_CHECK_SKBEXT_OFFSET_RET(skb_field_offset_p, flags);
    GDX_CHECK_SKB_OFFSET_RET(skb_field_offset_p, truesize);
    return 0;
}

/* calculates offset of pdata from fkb*/
long gdx_calc_fkb_to_pdata_offset(void)
{
    return (long)BCM_PFKBUFF_TO_PDATA(0);
}
/*
 * GDX driver initialization function
 */
static int gdx_init(void)
{
    /* Computed and pass the net_device field offsets.  */
    gdx_netdev_field_offset_t nd_off = {
        .type          = BCM_NETDEVOFFSETOF(type),
        .netdev_ops    = BCM_NETDEVOFFSETOF(netdev_ops),
        .ifindex       = BCM_NETDEVOFFSETOF(ifindex),
        .name          = BCM_NETDEVOFFSETOF(name),
        .bcm_nd_ext    = BCM_NETDEVOFFSETOF(bcm_nd_ext),
        .iff_flags     = BCM_NETDEV_EXTOFFSETOF(iff_flags),
        .dev_xmit_args = BCM_NETDEV_EXTOFFSETOF(dev_xmit_args),
    };

    /* First do the private initialization and check whether the skb and
       netdev offsets are ok before proceeding with other initialization */
    if (gdx_priv_init(PAGE_SIZE, MAX_SKB_FRAGS, &nd_off) != 0)
    {
        GDX_PRINT_ERROR("gdx_priv_init failure");
        return GDX_FAILURE;
    }

    if (gdx_proc_init() != 0)
    {
        GDX_PRINT_ERROR("gdx_proc_init failure");
        return GDX_FAILURE;
    }

    if (gdx_hw_init(proc_gdx_dir) != 0)
    {
        GDX_PRINT_ERROR("gdx_hw_init failure");
        return GDX_FAILURE;
    }

    return 0;
}

/*
 * GDX driver uninitialization function
 */
static void gdx_uninit(void)
{
    gdx_hw_uninit(proc_gdx_dir);

    gdx_proc_uninit();

    gdx_priv_uninit();
}

MODULE_DESCRIPTION("Generic Device Accelerator (GDX) Driver");
MODULE_AUTHOR("Broadcom");
MODULE_LICENSE("Proprietary");

module_init(gdx_init);
module_exit(gdx_uninit);
