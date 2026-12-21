/*
  <:copyright-BRCM:2020:proprietary:standard

  Copyright (c) 2020 Broadcom 
  All Rights Reserved

  This program is the proprietary software of Broadcom and/or its
  licensors, and may only be used, duplicated, modified or distributed pursuant
  to the terms and conditions of a separate, written license agreement executed
  between you and Broadcom (an "Authorized License").  Except as set forth in
  an Authorized License, Broadcom grants no license (express or implied), right
  to use, or waiver of any kind with respect to the Software, and Broadcom
  expressly reserves all rights in and to the Software and all intellectual
  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

  Except as expressly set forth in the Authorized License,

  1. This program, including its structure, sequence and organization,
  constitutes the valuable trade secrets of Broadcom, and you shall use
  all reasonable efforts to protect the confidentiality thereof, and to
  use this information only in connection with your use of Broadcom
  integrated circuit products.

  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
  AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
  WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
  RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
  ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
  FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
  COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
  TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
  PERFORMANCE OF THE SOFTWARE.

  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
  ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
  INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
  WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
  IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
  OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
  SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
  SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
  LIMITED REMEDY.
  :> 
*/

/*
*******************************************************************************
*
* File Name  : mpm_driver.c
*
* Description: Broadcom Memory Pool Manager (MPM) Driver
*
*******************************************************************************
*/

#include <linux/module.h>
#include <linux/slab.h>
#include <linux/device.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/dma-mapping.h>
#include <linux/nbuff.h>
#include <linux/bcm_skb_defines.h>
#include <linux/version.h>
#include <linux/log2.h>

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4,20,0))
#include <linux/dma-map-ops.h>
#endif

#include "board.h"
#include "bcm_rsvmem.h"
#include "bcm_pkt_lengths.h"

#include "mpm_local.h"
#include "mpm.h"
#ifdef CONFIG_BCM_MPM_BIND_BPM
#include <linux/gbpm.h>
#endif

#ifdef CC_MPM_RUNNER
#define MPM_DQM_BUFFER_SIZE     2048
#endif

static const int mpm_ebuf_valid_multiples[] = {
#if (MPM_BUF_SIZE_IMPL == 1)
    MPM_BUF_SIZE_1, 
    MPM_BUF_SIZE_2,
    MPM_BUF_SIZE_3,
    MPM_BUF_SIZE_4,
    MPM_BUF_SIZE_5,
    MPM_BUF_SIZE_8,
    MPM_BUF_SIZE_10,
    MPM_BUF_SIZE_20,
    MPM_BUF_SIZE_40,
#elif (MPM_BUF_SIZE_IMPL == 2)
    MPM_BUF_SIZE_1,
    MPM_BUF_SIZE_2,
    MPM_BUF_SIZE_3,
    MPM_BUF_SIZE_4,
    MPM_BUF_SIZE_5,
    MPM_BUF_SIZE_6,
    MPM_BUF_SIZE_7,
    MPM_BUF_SIZE_8,
    MPM_BUF_SIZE_10,
    MPM_BUF_SIZE_20,
#endif
};

/*
 * Check at compile time that packet overhead fits platform limit.
 */
#if defined(CONFIG_BCM_MPM_MULTIPLE_POOL)
static_assert(BCM_PKTBUF_OVERHEAD <= MPM_MAX_PKT_OVERHEAD_SUPPORTED,
	      "BCM_PKTBUF_OVERHEAD exceeds MPM_MAX_PKT_OVERHEAD_SUPPORTED");
#endif

#if (CC_MPM_POOL_BUFFER_SIZE_IMPL == MPM_POOL_BUFFER_SIZE_SW_BPM_ONLY)
#if IS_ENABLED(CONFIG_BCM_CROSSBOW)
#define MPM_POOL_0_BUFFER_SIZE  BCM_PKTBUF_SIZE
#define MPM_POOL_1_BUFFER_SIZE  0
#define MPM_POOL_2_BUFFER_SIZE  0
#define MPM_POOL_3_BUFFER_SIZE  0
#else
#define MPM_POOL_0_BUFFER_SIZE  MPM_SKB_SIZE
#define MPM_POOL_1_BUFFER_SIZE  BCM_PKTBUF_SIZE
#define MPM_POOL_2_BUFFER_SIZE  0
#define MPM_POOL_3_BUFFER_SIZE  0
#endif
#else /* == MPM_POOL_BUFFER_SIZE_DYNAMIC */
#if defined(CC_MPM_DYNAMIC_POOL_GENERIC)
/*
 * Required buffer pool sizes: a prioritized list (bytes). Index 0 is highest
 * priority; later entries are lower priority. All entries are "desired" in that
 * we try to support them if we have pool slots; we are not required to support
 * every entry when we have only MPM_NBR_OF_POOLS (4) pools.
 *
 * How we derive the final 4-pool configuration from this list:
 * 1. Convert each required size to a token count (ceiling(size/ebuf_size)),
 *    then round up to the nearest valid ebuf multiple (see mpm_ebuf_valid_multiples).
 * 2. Remove duplicates by token count (first occurrence in list order is kept).
 * 3. Take the first MPM_NBR_OF_POOLS entries (top 4 by priority); this preserves
 *    the user's priority when there are more than 4 unique token sizes.
 * 4. Sort these entries in ascending order by token count (hardware expects
 *    pool sizes in ascending order).
 * 5. If we have fewer than 4 entries, add pools by repeatedly appending the
 *    next valid token count after the current maximum until we have 4 pools.
 * 6. The resulting 4 token counts are programmed into pool_size[0..3]. Optional
 *    pspctl overrides (Pool0EbufCount..Pool3EbufCount) can replace them if all
 *    four are set, valid, and in ascending order.
 */
#ifdef CC_MPM_RUNNER 
static const int buffer_pool_size_required[] = {
    BCM_ENET_MIN_PKT_LEN,                        /* Small packet size support */
    BCM_TYPICAL_PKT_SIZE_WITH_OVERHEAD,          /* Typical packet size with overhead */
    BCM_MAX_PKT_LEN,                              /* Maximum packet size */
    BCM_PKTBUF_SIZE,                              /* Maximum packet len with overhead (Jumbo frame) */
    BCM_1024_OVERHEAD_PKT_LEN,                    /* 1024 packet with overhead*/
    BCM_512_OVERHEAD_PKT_LEN,                     /* 512 packet with overhead */
};
#else /* CC_MPM_RUNNER */
static const int buffer_pool_size_required[] = {
    BCM_ENET_MIN_PKT_LEN_WITH_OVERHEAD,          /* Small packet size support with overhead */
    BCM_TYPICAL_PKT_SIZE_WITH_OVERHEAD,          /* Typical packet size with overhead */
    BCM_MAX_PKT_LEN,                              /* Maximum packet size */
    BCM_PKTBUF_SIZE,                              /* Maximum packet len with overhead (Jumbo frame) */
    BCM_1024_OVERHEAD_PKT_LEN,                    /* 1024 packet with overhead*/
    BCM_512_OVERHEAD_PKT_LEN,                     /* 512 packet with overhead */
};
#endif /* Non-runner platform */

typedef struct mpm_buffer_pool_size_token {
    uint32_t required_size;
    uint32_t buffer_size;
    uint32_t tokens_size;
} buffer_pool_size_token_t;
static buffer_pool_size_token_t *buffer_pool_size_token_ptr = NULL;
#endif /* CC_MPM_DYNAMIC_POOL_GENERIC */
/* pool#0 and pool#1 will be using 1 and 2 ebufs, so the sizes don't
 * matter.
 * Also, MPM_SKB_SIZE (skbuff size) will be covered by one of these pools
 */
#define MPM_POOL_0_BUFFER_SIZE  0
#define MPM_POOL_1_BUFFER_SIZE  0
#ifdef CC_MPM_RUNNER
/* pool#2 buffer size will be DQM buffer size used by XRDP->QM
 * pool#3 buffer size will be MAX MTU. TODO! once MPM buffer can be used
 * in XRDP->CPU_RX path directly, then we will change it to BCM_PKTBUF_SIZE.
 */
#define MPM_POOL_2_BUFFER_SIZE  MPM_DQM_BUFFER_SIZE
#define MPM_POOL_3_BUFFER_SIZE  BCM_MAX_PKT_LEN
#else
/* For Archer/other platform! The following sizes are used to distinguish
 * buffers for packets flow within the accelerator or toward the host
 * pool#2 buffer size will be MAX Packet length
 * pool#3 buffer size will be BCM_PKTBUF_SIZE */
#if defined(CONFIG_BCM_USER_DEFINED_DEFAULT_MTU) && defined(CONFIG_BCM_USER_DEFINED_DEFAULT_MTU_SIZE)
#define MPM_POOL_2_BUFFER_SIZE  CONFIG_BCM_USER_DEFINED_DEFAULT_MTU_SIZE
#else
#define MPM_POOL_2_BUFFER_SIZE  BCM_MAX_PKT_LEN
#endif
#define MPM_POOL_3_BUFFER_SIZE  BCM_PKTBUF_SIZE
#endif
#endif

#undef MPM_DECL
#define MPM_DECL(x) #x,

static const char *mpm_ioctl_cmd_name[] =
{
    MPM_DECL(MPM_IOC_STATUS)
    MPM_DECL(MPM_IOC_STATS)
    MPM_DECL(MPM_IOC_GET_STATS_COR)
    MPM_DECL(MPM_IOC_SET_STATS_COR)
    MPM_DECL(MPM_IOC_DEBUG)
    MPM_DECL(MPM_IOC_DUMP)
    MPM_DECL(MPM_IOC_UT)
    MPM_DECL(MPM_IOC_MAX)
};

typedef struct {
    mpm_config_t config;
    struct device *dummy_dev;
} mpm_driver_t;

static mpm_driver_t mpm_driver_g;

mpm_mem_map_t mpm_mem_map_g;
EXPORT_SYMBOL(mpm_mem_map_g);

static int mpm_pool_size_set(int pool_nbr, int buffer_size, int ebuf_size, int *alloc_buffer_size_p) __attribute__((unused));
static uint32_t mpm_ebuf_next_valid_tokens(uint32_t min_tokens) __attribute__((unused));

static inline int mpm_get_next_ebuf_size(int current_size)
{
#if defined(CONFIG_BCM96766) || defined(CONFIG_BCM96765) || defined(CONFIG_BCM96776) || defined(CONFIG_BCM96775)
    return current_size + 256;
#else
    return current_size * 2;
#endif
}

/* 256B ebufs make the largest pool (BCM_PKTBUF_SIZE) 12 tokens, which is rounded
 * up to 20, wasting memory and mismatching the BPM token count. */
#if defined(CONFIG_BCM96766) || defined(CONFIG_BCM96765) || defined(CONFIG_BCM96776) || defined(CONFIG_BCM96775)
#define MPM_EBUF_SIZE_MIN   512
#else
#define MPM_EBUF_SIZE_MIN   256
#endif

/*******************************************************************************
 *
 * Helper Functions
 *
 *******************************************************************************/

int mpm_driver_coherent_mem_alloc(mpm_mem_t *mem_p, int size, const char *name)
{
    mem_p->size = size + BCM_DCACHE_LINE_LEN;

    mem_p->host_unaligned_p = (volatile void *)
        dma_alloc_coherent(mpm_driver_g.dummy_dev, mem_p->size,
                           &mem_p->phys_unaligned_addr, GFP_KERNEL);

    if(!mem_p->host_unaligned_p)
    {
        __logError("Could not dma_alloc_coherent: size %d (%d)\n", size, mem_p->size);

        return -ENOMEM;
    }

    memset((void *)mem_p->host_unaligned_p, 0, mem_p->size);

    mem_p->host_p = (volatile void *)BCM_DCACHE_ALIGN((uintptr_t)(mem_p->host_unaligned_p));
    mem_p->phys_addr = BCM_DCACHE_ALIGN(mem_p->phys_unaligned_addr);

    bcm_print("%s: Host 0x%px (0x%px), Phys 0x%08x (0x%08x), Size %u (%u) bytes\n", name,
              mem_p->host_p, mem_p->host_unaligned_p,
              mem_p->phys_addr, mem_p->phys_unaligned_addr,
              size, mem_p->size);

    return 0;
}

void mpm_driver_coherent_mem_free(mpm_mem_t *mem_p)
{
    dma_free_coherent(mpm_driver_g.dummy_dev, mem_p->size,
                      (void *)mem_p->host_unaligned_p,
                      mem_p->phys_unaligned_addr);
}

static int mpm_dummy_device_alloc(void)
{
    if(mpm_driver_g.dummy_dev == NULL)
    {
        mpm_driver_g.dummy_dev = kzalloc(sizeof(struct device), GFP_KERNEL);

        if(mpm_driver_g.dummy_dev == NULL)
        {
            __logError("Could not allocate dummy_dev");

            return -1;
        }
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6, 15, 0))
#ifdef CONFIG_BCM_GLB_COHERENCY
        arch_setup_dma_ops(mpm_driver_g.dummy_dev, true);
#else
        arch_setup_dma_ops(mpm_driver_g.dummy_dev, false);
#endif
#else
#ifdef CONFIG_BCM_GLB_COHERENCY
        arch_setup_dma_ops(mpm_driver_g.dummy_dev, 0, 0, NULL, true);
#else
        arch_setup_dma_ops(mpm_driver_g.dummy_dev, 0, 0, NULL, false);
#endif
#endif
        /* according to spec, we should be able to do 40-bits */
        dma_coerce_mask_and_coherent(mpm_driver_g.dummy_dev, DMA_BIT_MASK(32));
    }

    return 0;
}

static void mpm_dummy_device_free(void)
{
    if(mpm_driver_g.dummy_dev)
    {
        kfree(mpm_driver_g.dummy_dev);
    }
}

int mpm_skb_size(void)
{
    return sizeof(struct sk_buff);
}

int mpm_skb_users_offset(void)
{
    return offsetof(struct sk_buff, users);
}

int mpm_skb_users_size(void)
{
    return MPM_MEMBER_SIZEOF(struct sk_buff, users);
}

int mpm_skb_next_offset(void)
{
    return offsetof(struct sk_buff, next);
}

int mpm_skb_prev_offset(void)
{
    return offsetof(struct sk_buff, prev);
}

int mpm_skb_head_offset(void)
{
    return offsetof(struct sk_buff, head);
}

int mpm_skb_data_offset(void)
{
    return offsetof(struct sk_buff, data);
}

int mpm_skb_tail_offset(void)
{
    return offsetof(struct sk_buff, tail);
}

int mpm_skb_end_offset(void)
{
    return offsetof(struct sk_buff, end);
}

int mpm_skb_data_size(void)
{
    return sizeof(sk_buff_data_t);
}

int mpm_bcm_pkt_fkb_offset(void)
{
    return BCM_PKT_FKB_OFFSET;
}

int mpm_bcm_pkt_headroom_offset(void)
{
    return BCM_PKT_HEADROOM_OFFSET;
}
EXPORT_SYMBOL(mpm_bcm_pkt_headroom_offset);

int mpm_bcm_pkt_headroom(void)
{
    return BCM_PKT_HEADROOM;
}
EXPORT_SYMBOL(mpm_bcm_pkt_headroom);

int mpm_bcm_pkt_pdata_offset(void)
{
    return BCM_PKT_PYLD_OFFSET;
}
EXPORT_SYMBOL(mpm_bcm_pkt_pdata_offset);

int mpm_bcm_max_pkt_len(void)
{
    return BCM_MAX_PKT_LEN;
}
EXPORT_SYMBOL(mpm_bcm_max_pkt_len);

int mpm_bcm_pkt_tailroom_offset(void)
{
    return BCM_PKT_TAILROOM_OFFSET;
}
EXPORT_SYMBOL(mpm_bcm_pkt_tailroom_offset);

int mpm_bcm_skb_tailroom(void)
{
    return BCM_SKB_TAILROOM;
}
EXPORT_SYMBOL(mpm_bcm_skb_tailroom);

int mpm_bcm_skb_sharedinfo(void)
{
    return BCM_SKB_SHAREDINFO;
}

int mpm_data_shinfo_offset(void)
{
    return BCM_SKB_END_OFFSET;
}
EXPORT_SYMBOL(mpm_data_shinfo_offset);

int mpm_data_shinfo_frags_offset(void)
{
    return MPM_DATA_SHINFO_OFFSET + offsetof(struct skb_shared_info, frags);
}

int mpm_data_shinfo_dataref_offset(void)
{
    return MPM_DATA_SHINFO_OFFSET + offsetof(struct skb_shared_info, dataref);
}

int mpm_data_shinfo_dataref_size(void)
{
    return MPM_MEMBER_SIZEOF(struct skb_shared_info, dataref);
}

int mpm_fkb_data_offset(void)
{
    return MPM_DATA_FKB_OFFSET + offsetof(struct fkbuff, data);
}

int mpm_fkb_next_offset(void)
{
    return MPM_DATA_FKB_OFFSET + offsetof(struct fkbuff, list);
}

int mpm_fkb_users_offset(void)
{
    return MPM_DATA_FKB_OFFSET + offsetof(struct fkbuff, users);
}

static DEFINE_SPINLOCK(mpm_lock_g);

void mpm_lock_irqsave(unsigned long *flags_p)
{
    unsigned long flags;
    spin_lock_irqsave(&mpm_lock_g, flags);
    *flags_p = flags;
}

void mpm_unlock_irqsave(unsigned long flags)
{
    spin_unlock_irqrestore(&mpm_lock_g, flags);
}


/*******************************************************************************
 *
 * System Info API
 *
 *******************************************************************************/
uint32_t  mpm_get_total_ebuf_cnt(void)
{
    return mpm_driver_g.config.ebuf_total_configured;
}
EXPORT_SYMBOL(mpm_get_total_ebuf_cnt);

int mpm_ebuf_info_get(int *ebuf_size, int *ebuf_total, int *pool_size_array)
{
    if (ebuf_size != NULL)
        *ebuf_size = mpm_driver_g.config.ebuf_size;

    if (ebuf_total != NULL)
        *ebuf_total = mpm_driver_g.config.ebuf_total;

    if (pool_size_array != NULL)
    {
        pool_size_array[0] = mpm_driver_g.config.pool_size[0];
        pool_size_array[1] = mpm_driver_g.config.pool_size[1];
        pool_size_array[2] = mpm_driver_g.config.pool_size[2];
        pool_size_array[3] = mpm_driver_g.config.pool_size[3];
    }

    return 0;
}
EXPORT_SYMBOL(mpm_ebuf_info_get);

uint32_t mpm_get_bcm_pkt_size_buf_pool_id(void)
{
    uint32_t pool_id = 0;
    pool_id = mpm_driver_g.config.data_pool_nbr;
    return pool_id;
}
EXPORT_SYMBOL(mpm_get_bcm_pkt_size_buf_pool_id);

bool mpm_is_multiple_bufpool_configured(void)
{
#if defined(CONFIG_BCM_MPM_MULTIPLE_POOL)
	return true;
#else
	return false;
#endif
}
EXPORT_SYMBOL(mpm_is_multiple_bufpool_configured);

/*******************************************************************************
 *
 * IOCTL
 *
 *******************************************************************************/

static long mpm_ioctl(struct file *filep, unsigned int command, unsigned long arg)
{
    mpm_ioctl_cmd_t cmd = (mpm_ioctl_cmd_t)command;
    int ret = 0;

    if(command < MPM_IOC_STATUS || command >= MPM_IOC_MAX)
    {
        __logError("Invalid Command [%u]", command);
        return -1;
    }

    __logDebug("cmd %s (%d), arg<0x%08lX>",
               mpm_ioctl_cmd_name[cmd - MPM_IOC_STATUS], cmd, arg);

    switch(cmd)
    {
        case MPM_IOC_STATUS:
            bcm_print("MPM Status:\n");
            break;

        case MPM_IOC_STATS:
            mpm_stats_dump();
            break;

        case MPM_IOC_GET_STATS_COR:
            ret = mpm_get_stats_cor();
            break;

        case MPM_IOC_SET_STATS_COR:
            mpm_set_stats_cor(arg);
            break;

        case MPM_IOC_DEBUG:
            bcmLog_setLogLevel(BCM_LOG_ID_MPM, arg);
            break;

        case MPM_IOC_DUMP:
            mpm_reg_dump();
            break;

        case MPM_IOC_UT:
            ret = mpm_ut_run(arg, (void *)mpm_driver_g.config.virt_base_addr,
                             mpm_driver_g.config.total_mem_size);
            break;

        default:
            __logError("Invalid Command [%u]", command);
            ret = -1;
    }

    return ret;
}

/*******************************************************************************
 *
 * Initialization
 *
 *******************************************************************************/

static int mpm_open(struct inode *inode, struct file *filp)
{
    __logDebug("MPM Open");

    return 0;
}

static struct file_operations mpm_fops =
{
    .unlocked_ioctl = mpm_ioctl,
#if defined(CONFIG_COMPAT)
    .compat_ioctl = mpm_ioctl,
#endif
    .open = mpm_open,
};

/*
 * Return 1 if tokens is in mpm_ebuf_valid_multiples[], 0 otherwise.
 */
static int mpm_ebuf_is_valid_multiple(uint32_t tokens)
{
    int i;

    for (i = 0; i < ARRAY_SIZE(mpm_ebuf_valid_multiples); i++) {
        if ((uint32_t)mpm_ebuf_valid_multiples[i] == tokens)
            return 1;
    }
    return 0;
}

/*
 * Return the next valid ebuf token count >= min_tokens from mpm_ebuf_valid_multiples[].
 */
static uint32_t mpm_ebuf_next_valid_tokens(uint32_t min_tokens)
{
    int i;

    for (i = 0; i < ARRAY_SIZE(mpm_ebuf_valid_multiples); i++) {
        if ((uint32_t)mpm_ebuf_valid_multiples[i] >= min_tokens)
            return (uint32_t)mpm_ebuf_valid_multiples[i];
    }
    return (uint32_t)mpm_ebuf_valid_multiples[ARRAY_SIZE(mpm_ebuf_valid_multiples) - 1];
}


/*
 * Read pspctl variable for the given pool index (e.g. MpmPool0 .. MpmPool3).
 * Same pattern as bpm_get_nvram_value in bpm_sw.c: kerSysScratchPadGet + kstrtouint.
 * Returns 0 if the variable is set and parsed to an unsigned value; non-zero otherwise.
 */
#if defined(CONFIG_BRCM_IKOS)
static int mpm_pool_pspctl_variable_get(int pool_index, unsigned int *value_p)
{
    return -1;
}
static int mpm_ebuf_pspctl_variable_get(unsigned int *value_p)
{
    return -1;
}
#else
static int mpm_pool_pspctl_variable_get(int pool_index, unsigned int *value_p)
{
    char key_name[16];
    char key_value[16];

    if (pool_index < 0 || pool_index >= MPM_NBR_OF_POOLS || !value_p)
        return -1;
    snprintf(key_name, sizeof(key_name), "Pool%dEbufCount", pool_index);
    if (kerSysScratchPadGet(key_name, key_value, sizeof(key_value)) <= 0)
        return -1;
    if (kstrtouint(key_value, 10, value_p) != 0)
        return -1;
    return 0;
}

static int mpm_ebuf_pspctl_variable_get(unsigned int *value_p)
{
    char key_value[16];
    char key_name[] = "MpmEbufSize";
    unsigned int value;

    if (kerSysScratchPadGet(key_name, key_value, sizeof(key_value)) <= 0)
        return -1;
    if (kstrtouint(key_value, 10, &value) != 0)
        return -1;

#if defined(CONFIG_BCM963146) || defined(CONFIG_BCM96813)
    if (!is_power_of_2(value)) {
        BCM_LOG_ERROR(BCM_LOG_ID_MPM, "Invalid MpmEbufSize %u: must be a power of 2", value);
        return -1;
    }
#elif IS_ENABLED(CONFIG_BCM_CROSSBOW) || defined(CONFIG_BCM968880)
    if (value == 0 || (value % 256) != 0) {
        BCM_LOG_ERROR(BCM_LOG_ID_MPM, "Invalid MpmEbufSize %u: must be a multiple of 256", value);
        return -1;
    }
#endif

    *value_p = value;
    return 0;
}
#endif

/*
 * If a pspctl variable is set for a pool (MpmPool0..MpmPool3) and the value is a valid
 * ebuf multiple, override mpm_driver_g.config.pool_size[] and alloc_buffer_size[] for that pool.
 * All four override values must be present and in ascending order, otherwise the override values are not applied.
 */
static void mpm_pool_check_for_overrides(int *alloc_buffer_size, int ebuf_size)
{
    int i;
    unsigned int value;
    int override_values[MPM_NBR_OF_POOLS] = {0, 0, 0, 0};

    /* Require all four pspctl variables to be set and valid */
    for (i = 0; i < MPM_NBR_OF_POOLS; i++) {
        if (mpm_pool_pspctl_variable_get(i, &value) != 0) {
            BCM_LOG_INFO(BCM_LOG_ID_MPM, "Failed to get pspctl variable for pool[%d]", i);
            return;
        }
        if (!mpm_ebuf_is_valid_multiple(value)) {
            BCM_LOG_ERROR(BCM_LOG_ID_MPM, "Invalid ebuf multiple for pool[%d]", i);
            return;
        }
        override_values[i] = value;
    }

    /* Require override values to be in ascending order */
    for (i = 0; i < MPM_NBR_OF_POOLS - 1; i++) {
        if (override_values[i] > override_values[i + 1]) {
            BCM_LOG_ERROR(BCM_LOG_ID_MPM, "Override values are not in ascending order");
            return;
        }
    }

    for (i = 0; i < MPM_NBR_OF_POOLS; i++) {
        mpm_driver_g.config.pool_size[i] = override_values[i];
        if (alloc_buffer_size && ebuf_size > 0)
            alloc_buffer_size[i] = override_values[i] * ebuf_size;
        BCM_LOG_NOTICE(BCM_LOG_ID_MPM, "pool[%d] override from pspctl = %u", i, override_values[i]);
    }
}

#if (CC_MPM_POOL_BUFFER_SIZE_IMPL == MPM_POOL_BUFFER_SIZE_RUNNER_DEFAULT)
static int mpm_pool_size_set(int pool_nbr, int buffer_size, int ebuf_size, int *alloc_buffer_size_p)
{
    int alloc_pool_size;
    int pool_size;

    switch(pool_nbr)
    {
        case 0:
            alloc_pool_size = 1;
            pool_size = MPM_BUF_SIZE_1;
            break;

        case 1:
            alloc_pool_size = 2;
            pool_size = MPM_BUF_SIZE_2;
            break;

        case 2:
            alloc_pool_size = 4;
            pool_size = MPM_BUF_SIZE_4;
            break;

        case 3:
            alloc_pool_size = 8;
            pool_size = MPM_BUF_SIZE_8;
            break;

        default:
            BCM_ASSERT(0);
    }

    *alloc_buffer_size_p = ebuf_size * alloc_pool_size;

    bcm_print("Pool[%d]: alloc %d EBUFs (%d bytes)\n",
              pool_nbr, alloc_pool_size, *alloc_buffer_size_p);

    return pool_size;
}

static int mpm_ebuf_size_by_wastage(int ebuf_size)
{
    int largest_buf_size, token_req;
    int best_ebuf_size = ebuf_size;

    if (MPM_POOL_2_BUFFER_SIZE > MPM_POOL_3_BUFFER_SIZE)
        largest_buf_size = MPM_POOL_2_BUFFER_SIZE;
    else
        largest_buf_size = MPM_POOL_3_BUFFER_SIZE;

    token_req = largest_buf_size / ebuf_size;
    /* roundup */
    if (largest_buf_size % ebuf_size)
        token_req++;

    while ((token_req > 8) && (best_ebuf_size < 2048)) {
        best_ebuf_size = mpm_get_next_ebuf_size(best_ebuf_size);
        token_req = largest_buf_size / best_ebuf_size;
        if (largest_buf_size % best_ebuf_size)
            token_req++;
    }

    if (ebuf_size != best_ebuf_size)
        bcm_print("ebuf_size is adjusted to %d based on possible buffer sizes\n",
                  ebuf_size);

    return best_ebuf_size;
}
#elif (CC_MPM_POOL_BUFFER_SIZE_IMPL == MPM_POOL_BUFFER_SIZE_DYNAMIC)
/* for dynamic pool size, pool#0 => 1 ebuf, pool#1 => 2 ebufs,
 * pool#2 and pool#3 will be based on the sizes provided/defined earlier.
 */

 #if defined(CC_MPM_DYNAMIC_POOL_GENERIC) && (CC_MPM_POOL_BUFFER_SIZE_IMPL == MPM_POOL_BUFFER_SIZE_DYNAMIC)
static int mpm_calculate_tokens_required(int ebuf_size)
{
    int i;
    /* Allocate memory for the buffer_pool_size_token_ptr array*/
    BCM_LOG_DEBUG(BCM_LOG_ID_MPM,"MPM: Allocating memory for buffer_pool_size_token_ptr array\n");
    BCM_LOG_DEBUG(BCM_LOG_ID_MPM,"BCM_PKTBUF_OVERHEAD = %d", BCM_PKTBUF_OVERHEAD);
    BCM_LOG_DEBUG(BCM_LOG_ID_MPM,"BCM_ENET_MIN_PKT_LEN = %d", BCM_ENET_MIN_PKT_LEN);
    BCM_LOG_DEBUG(BCM_LOG_ID_MPM,"BCM_TYPICAL_PKT_SIZE = %d", BCM_TYPICAL_PKT_SIZE);
    BCM_LOG_DEBUG(BCM_LOG_ID_MPM,"BCM_MAX_PKT_LEN = %d", BCM_MAX_PKT_LEN);
    BCM_LOG_DEBUG(BCM_LOG_ID_MPM,"BCM_PKTBUF_SIZE = %d", BCM_PKTBUF_SIZE);
    BCM_LOG_DEBUG(BCM_LOG_ID_MPM,"BCM_1024_OVERHEAD_PKT_LEN = %d", BCM_1024_OVERHEAD_PKT_LEN);
    BCM_LOG_DEBUG(BCM_LOG_ID_MPM,"BCM_512_OVERHEAD_PKT_LEN = %d", BCM_512_OVERHEAD_PKT_LEN);
    BCM_LOG_DEBUG(BCM_LOG_ID_MPM,"ARRAY_SIZE(buffer_pool_size_required) = %d", ARRAY_SIZE(buffer_pool_size_required));
    /* Allocate at least MPM_NBR_OF_POOLS slots so adjust_pools can fill to 4 when required list has fewer entries. */
    buffer_pool_size_token_ptr = kzalloc((sizeof(buffer_pool_size_token_t) * (max(ARRAY_SIZE(buffer_pool_size_required), MPM_NBR_OF_POOLS))), GFP_KERNEL);
    if (buffer_pool_size_token_ptr == NULL) {
        BCM_LOG_ERROR(BCM_LOG_ID_MPM,"Failed to allocate memory for buffer_pool_size_token_ptr");
        return -1;
    }
    /* Calculate the tokens required for each buffer pool size required*/
    for (i = 0; i < ARRAY_SIZE(buffer_pool_size_required); i++) {
        buffer_pool_size_token_ptr[i].tokens_size = buffer_pool_size_required[i] / ebuf_size;
        if (buffer_pool_size_required[i] % ebuf_size)
            buffer_pool_size_token_ptr[i].tokens_size++;
        if (!mpm_ebuf_is_valid_multiple(buffer_pool_size_token_ptr[i].tokens_size))
            buffer_pool_size_token_ptr[i].tokens_size = mpm_ebuf_next_valid_tokens(buffer_pool_size_token_ptr[i].tokens_size);
        buffer_pool_size_token_ptr[i].required_size = buffer_pool_size_required[i];
        buffer_pool_size_token_ptr[i].buffer_size = buffer_pool_size_token_ptr[i].tokens_size * ebuf_size;
        BCM_LOG_NOTICE(BCM_LOG_ID_MPM,"buffer_pool_size_token_ptr[%d].required_size = %d, buffer_size = %d, tokens_size = %d", i, 
            buffer_pool_size_token_ptr[i].required_size, 
            buffer_pool_size_token_ptr[i].buffer_size, 
            buffer_pool_size_token_ptr[i].tokens_size);
    }
    return 0;
}

/*
 * Eliminate duplicate buffer_size entries and compact the array so there are
 * no holes (no zero-sized entries in the middle). Duplicates are removed;
 * the first occurrence is kept. Returns the new count of valid entries.
 * nr_entries: number of elements in buffer_pool_size_token_ptr.
 */
static int mpm_eliminate_duplicates(buffer_pool_size_token_t *buffer_pool_size_token_ptr,
        int nr_entries)
{
    int i, j, k;

    /* Mark duplicates based on tokens_size by zeroing buffer_size (and tokens_size and required_size) of later entries */
    for (i = 0; i < nr_entries; i++) {
        if (buffer_pool_size_token_ptr[i].buffer_size == 0)
            continue;
        for (j = i + 1; j < nr_entries; j++) {
            if (buffer_pool_size_token_ptr[j].buffer_size != 0 &&
                    buffer_pool_size_token_ptr[i].tokens_size == buffer_pool_size_token_ptr[j].tokens_size) {
                buffer_pool_size_token_ptr[j].buffer_size = 0;
                buffer_pool_size_token_ptr[j].tokens_size = 0;
                buffer_pool_size_token_ptr[j].required_size = 0;
            }
        }
    }

    /* Compact: move all non-zero entries to the front, no holes */
    for (i = 0, k = 0; i < nr_entries; i++) {
        if (buffer_pool_size_token_ptr[i].buffer_size != 0) {
            if (k != i) {
                buffer_pool_size_token_ptr[k].buffer_size = buffer_pool_size_token_ptr[i].buffer_size;
                buffer_pool_size_token_ptr[k].tokens_size = buffer_pool_size_token_ptr[i].tokens_size;
                buffer_pool_size_token_ptr[k].required_size = buffer_pool_size_token_ptr[i].required_size;
            }
            k++;
        }
    }
    return k;
}

static int mpm_order_tokens_ascending(buffer_pool_size_token_t *buffer_pool_size_token_ptr, int nr_entries)
{
    int i, j;
    for (i = 0; i < nr_entries; i++) {
        for (j = i + 1; j < nr_entries; j++) {
            if (buffer_pool_size_token_ptr[i].tokens_size > buffer_pool_size_token_ptr[j].tokens_size) {
                buffer_pool_size_token_t temp = buffer_pool_size_token_ptr[i];
                buffer_pool_size_token_ptr[i] = buffer_pool_size_token_ptr[j];
                buffer_pool_size_token_ptr[j] = temp;
            }
        }
    }
    return 0;
}

/*
 * If num_entries < MPM_NBR_OF_POOLS, add pools by repeatedly appending the
 * next valid ebuf token count after the current max, until we have
 * MPM_NBR_OF_POOLS entries or no further valid multiple exists. Caller must
 * pass array already sorted by tokens_size ascending so the last entry is
 * the current max.
 */
static int mpm_adjust_pools(buffer_pool_size_token_t *buffer_pool_size_token_ptr,
        int *nr_entries, int max_entries, int ebuf_size)
{
    int n = *nr_entries;
    uint32_t new_tokens;
    uint32_t new_buffer_size;

    if (ebuf_size <= 0)
        return 0;

    while (n < MPM_NBR_OF_POOLS && n < max_entries) {
        if (n == 0)
            break;

        new_tokens = mpm_ebuf_next_valid_tokens(buffer_pool_size_token_ptr[n - 1].tokens_size + 1);
        if (!mpm_ebuf_is_valid_multiple(new_tokens)) {
            BCM_LOG_ERROR(BCM_LOG_ID_MPM, "Invalid ebuf tokens: %u", new_tokens);
            break;
        }
        new_buffer_size = new_tokens * ebuf_size;
        buffer_pool_size_token_ptr[n].buffer_size = new_buffer_size;
        buffer_pool_size_token_ptr[n].tokens_size = new_tokens;
        buffer_pool_size_token_ptr[n].required_size = buffer_pool_size_token_ptr[n].buffer_size;
        n++;
    }

    *nr_entries = n;
    return 0;
}
#endif /* CC_MPM_DYNAMIC_POOL_GENERIC */
static int mpm_pool_size_set(int pool_nbr, int buffer_size, int ebuf_size, int *alloc_buffer_size_p)
{
    int alloc_pool_size, pool_size;
    int dqm_pool_size, pktbuf_pool_size, alloc_pool2_size, alloc_pool3_size;



    switch (pool_nbr) {
    case 0:
        alloc_pool_size = 1;
        pool_size = MPM_BUF_SIZE_1;
        break;

    case 1:
        alloc_pool_size = 2;
        pool_size = MPM_BUF_SIZE_2;
        break;

    case 2:
    case 3:
        dqm_pool_size = MPM_POOL_2_BUFFER_SIZE / ebuf_size;
        if (MPM_POOL_2_BUFFER_SIZE % ebuf_size)
            dqm_pool_size++;
        pktbuf_pool_size = MPM_POOL_3_BUFFER_SIZE / ebuf_size;
        if (MPM_POOL_3_BUFFER_SIZE % ebuf_size)
            pktbuf_pool_size++;

        bcm_print("adjust pool2/3 for buffer size of %d and %d\n",
                  MPM_POOL_2_BUFFER_SIZE, MPM_POOL_3_BUFFER_SIZE);

        if (dqm_pool_size < pktbuf_pool_size) {
            alloc_pool2_size = dqm_pool_size;
            alloc_pool3_size = pktbuf_pool_size;
        } else if (dqm_pool_size > pktbuf_pool_size) {
            alloc_pool2_size = pktbuf_pool_size;
            alloc_pool3_size = dqm_pool_size;
        } else { /* if (dqm_pool_size == pktbuf_pool_size) */
            alloc_pool2_size = dqm_pool_size - 1;
            alloc_pool3_size = dqm_pool_size;
        }

        /* making sure that pool3_size > pool2_size > pool1_size(2) */
#if (MPM_BUF_SIZE_IMPL == 1)
        /* the largest pool_size supported by pool#2 will be 20 ebufs,
         * such that pool#3 can be configured for 40 ebufs.
         * Also, if pool2 and pool3 end up having the same pool_size,
         * we downgrade pool2 to the previous one.
         */
        if (alloc_pool2_size <= 2) /* pool1_size = 2 */
            alloc_pool2_size = 3;
        /* special case where pool#2 and #3 are both 8 ebufs, so pool#2 becomes 5 ebufs */
        else if ((alloc_pool2_size > 5) && (alloc_pool3_size <= 8))
            alloc_pool2_size = 5;
        else if ((alloc_pool2_size > 5) && (alloc_pool2_size <= 8))
            alloc_pool2_size = 8;
        /* special case where pool#2 and #3 are both 10 ebufs, so pool#2 becomes 8 ebufs */
        else if ((alloc_pool2_size > 8) && (alloc_pool3_size <= 10))
            alloc_pool2_size = 8;
        else if ((alloc_pool2_size > 8) && (alloc_pool2_size <= 10))
            alloc_pool2_size = 10;
        /* special case where pool#2 and #3 are both 20 ebufs, so pool#2 becomes 10 ebufs */
        else if ((alloc_pool2_size > 10) && (alloc_pool3_size <= 20))
            alloc_pool2_size = 10;
        else if (alloc_pool2_size > 10)
            alloc_pool2_size = 20;
#else /* if (MPM_BUF_SIZE_IMPL == 2) */
        /* the largest pool_size supported by pool#2 will be 10 ebufs,
         * such that pool#3 can be configured for 20 ebufs.
         * Also, if pool2 and pool3 end up having the same pool_size,
         * we downgrade pool2 to the previous one.
         */
        if (alloc_pool2_size <= 2) /* pool1_size = 2 */
            alloc_pool2_size = 3;
        /* special case where pool#2 and #3 are both 10 ebufs, so pool#2 becomes 8 ebufs */
        else if ((alloc_pool2_size > 8) && (alloc_pool3_size <= 10))
            alloc_pool2_size = 8;
        else if (alloc_pool2_size > 8)
            alloc_pool2_size = 10;
#endif

        if (alloc_pool3_size <= alloc_pool2_size)
            alloc_pool3_size = alloc_pool2_size + 1;

#if (MPM_BUF_SIZE_IMPL == 1)
        if ((alloc_pool3_size > 5) && (alloc_pool3_size <= 8))
            alloc_pool3_size = 8;
        else if ((alloc_pool3_size > 8) && (alloc_pool3_size <= 10))
            alloc_pool3_size = 10;
        else if ((alloc_pool3_size > 10) && (alloc_pool3_size <= 20))
            alloc_pool3_size = 20;
        else if (alloc_pool3_size <= 40)
            alloc_pool3_size = 40;
        else if (alloc_pool3_size > 40) {
            __logError("Pool[3]: Insufficient ebuf_size %d, would require %d ebufs",
                       ebuf_size, alloc_pool3_size);
            return -1;
        }
#else /* if (MPM_BUF_SIZE_IMPL == 2) */
        if ((alloc_pool3_size > 8) && (alloc_pool3_size <= 10))
            alloc_pool3_size = 10;
        else if ((alloc_pool3_size > 10) && (alloc_pool3_size <= 20))
            alloc_pool3_size = 20;
        else if (alloc_pool3_size > 20) {
            __logError("Pool[3]: Insufficient ebuf_size %d, would require %d ebufs",
                       ebuf_size, alloc_pool3_size);
            return -1;
        }
#endif

        if (pool_nbr == 2)
            alloc_pool_size = alloc_pool2_size;
        else /* if (pool_nbr == 3) */
            alloc_pool_size = alloc_pool3_size;

#if (MPM_BUF_SIZE_IMPL == 1)
        if (alloc_pool_size <= MPM_BUF_SIZE_5)
            pool_size = alloc_pool_size;
        else if (alloc_pool_size == 8)
            pool_size = MPM_BUF_SIZE_8;
        else if (alloc_pool_size == 10)
            pool_size = MPM_BUF_SIZE_10;
        else if (alloc_pool_size == 20)
            pool_size = MPM_BUF_SIZE_20;
        else if (alloc_pool_size == 40)
            pool_size = MPM_BUF_SIZE_40;
        else {
            __logError("Pool[%d]: incorrect pool_size (%d) computed",
                       pool_nbr, alloc_pool_size);
            return -1;
        }
#else /* if (MPM_BUF_SIZE_IMPL == 2) */
        /* for IMPL#2, pool_size (for register configuration) matches
         * with alloc_pool_size
         */
        pool_size = alloc_pool_size;
#endif
        break;

    default:
        BCM_ASSERT(0);
    }

    *alloc_buffer_size_p = ebuf_size * alloc_pool_size;

    bcm_print("Pool[%d]: alloc %d EBUFs (%d bytes)\n",
              pool_nbr, alloc_pool_size, *alloc_buffer_size_p);

    return pool_size;
}

static int mpm_ebuf_size_by_wastage(int ebuf_size)
{
    int largest_buf_size, token_req;
    int best_ebuf_size = ebuf_size;

    if (best_ebuf_size < MPM_EBUF_SIZE_MIN)
        best_ebuf_size = MPM_EBUF_SIZE_MIN;

    if (MPM_POOL_2_BUFFER_SIZE > MPM_POOL_3_BUFFER_SIZE)
        largest_buf_size = MPM_POOL_2_BUFFER_SIZE;
    else
        largest_buf_size = MPM_POOL_3_BUFFER_SIZE;

#if defined(CC_MPM_DYNAMIC_POOL_GENERIC)
    /* So that jumbo (BCM_PKTBUF_SIZE) and all required sizes fit within MPM_MAX_EBUF_NUM tokens */
    {
        int i;
        for (i = 0; i < ARRAY_SIZE(buffer_pool_size_required); i++) {
            if (buffer_pool_size_required[i] > largest_buf_size)
                largest_buf_size = buffer_pool_size_required[i];
        }
    }
#endif /* CC_MPM_DYNAMIC_POOL_GENERIC */

    token_req = largest_buf_size / ebuf_size;
    /* roundup */
    if (largest_buf_size % ebuf_size)
        token_req++;

    while ((token_req > MPM_MAX_EBUF_NUM) && (best_ebuf_size < 2048)) {
        best_ebuf_size = mpm_get_next_ebuf_size(best_ebuf_size);
        token_req = largest_buf_size / best_ebuf_size;
        if (largest_buf_size % best_ebuf_size)
            token_req++;
    }

    if (ebuf_size != best_ebuf_size)
        bcm_print("ebuf_size is adjusted to %d based on possible buffer sizes\n",
                  best_ebuf_size);

    return best_ebuf_size;
}
#else /* if (CC_MPM_POOL_BUFFER_SIZE_IMPL == MPM_POOL_BUFFER_SIZE_SW_BPM_ONLY) */
static int mpm_pool_size_set(int pool_nbr, int buffer_size, int ebuf_size, int *alloc_buffer_size_p)
{
    int min_pool_size;

    if(!buffer_size)
    {
        bcm_print("Pool[%d]: Disabled\n", pool_nbr);

        *alloc_buffer_size_p = -1;

        return MPM_BUF_SIZE_DISABLED;
    }

    min_pool_size = buffer_size / ebuf_size;
    if(buffer_size % ebuf_size)
    {
        // roundup
        min_pool_size++;
    }

    bcm_print("Pool[%d]: buffer_size %d bytes, min %d, ", pool_nbr, buffer_size, min_pool_size);

#if (MPM_BUF_SIZE_IMPL == 1)
    if(min_pool_size <= 5)
    {
        *alloc_buffer_size_p = ebuf_size * min_pool_size;

        bcm_print("alloc %d EBUFs (%d bytes)\n", min_pool_size, *alloc_buffer_size_p);

        return min_pool_size;
    }
    else if(min_pool_size <= 8)
    {
        *alloc_buffer_size_p = ebuf_size * 8;

        bcm_print("alloc 8 EBUFs (%d bytes)\n", *alloc_buffer_size_p);

        return MPM_BUF_SIZE_8;
    }
    else if(min_pool_size <= 10)
    {
        *alloc_buffer_size_p = ebuf_size * 10;

        bcm_print("alloc 10 EBUFs (%d bytes)\n", *alloc_buffer_size_p);

        return MPM_BUF_SIZE_10;
    }
    else if(min_pool_size <= 20)
    {
        *alloc_buffer_size_p = ebuf_size * 20;

        bcm_print("alloc 20 EBUFs (%d bytes)\n", *alloc_buffer_size_p);

        return MPM_BUF_SIZE_20;
    }
    else if(min_pool_size <= 40)
    {
        *alloc_buffer_size_p = ebuf_size * 40;

        bcm_print("alloc 40 EBUFs (%d bytes)\n", *alloc_buffer_size_p);

        return MPM_BUF_SIZE_40;
    }
#else /* if (MPM_BUF_SIZE_IMPL == 2) */
    if(min_pool_size <= 8)
    {
        *alloc_buffer_size_p = ebuf_size * min_pool_size;

        bcm_print("alloc %d EBUFs (%d bytes)\n", min_pool_size, *alloc_buffer_size_p);

        return min_pool_size;
    }
    else if(min_pool_size <= 10)
    {
        *alloc_buffer_size_p = ebuf_size * 10;

        bcm_print("alloc 10 EBUFs (%d bytes)\n", *alloc_buffer_size_p);

        return MPM_BUF_SIZE_10;
    }
    else if(min_pool_size <= 20)
    {
        *alloc_buffer_size_p = ebuf_size * 20;

        bcm_print("alloc 20 EBUFs (%d bytes)\n", *alloc_buffer_size_p);

        return MPM_BUF_SIZE_20;
    }
#endif

    __logError("Pool[%d]: Invalid buffer_size %d, ebuf_size %d", pool_nbr, buffer_size, ebuf_size);

    return -1;
}

static inline int mpm_mem_wastage(int pool_nbr, int buffer_size, int ebuf_size)
{
    if(buffer_size)
    {
        int alloc_buffer_size;

        mpm_pool_size_set(pool_nbr, buffer_size, ebuf_size, &alloc_buffer_size);

        return (alloc_buffer_size - buffer_size);
    }
    else
    {
        return 0;
    }
}

static int mpm_ebuf_size_by_wastage(int ebuf_size)
{
    int best_ebuf_size = ebuf_size;
    int min_wastage = INT_MAX;

    while(ebuf_size <= 2048)
    {
        int wastage = 0;

        wastage += mpm_mem_wastage(0, MPM_POOL_0_BUFFER_SIZE, ebuf_size);
        wastage += mpm_mem_wastage(1, MPM_POOL_1_BUFFER_SIZE, ebuf_size);
        wastage += mpm_mem_wastage(2, MPM_POOL_2_BUFFER_SIZE, ebuf_size);
        wastage += mpm_mem_wastage(3, MPM_POOL_3_BUFFER_SIZE, ebuf_size);

        if(wastage < min_wastage)
        {
            min_wastage = wastage;

            best_ebuf_size = ebuf_size;
        }

        bcm_print("====> ebuf_size %d: wastage %d\n", ebuf_size, wastage);

        ebuf_size = mpm_get_next_ebuf_size(ebuf_size);
    }

    return best_ebuf_size;
}
#endif

static int mpm_pool_nbr_set(int *alloc_buffer_size_p, int buffer_size)
{
    int pool_index;

    for(pool_index=0; pool_index<MPM_NBR_OF_POOLS; ++pool_index)
    {
        if(alloc_buffer_size_p[pool_index] >= buffer_size)
        {
            return pool_index;
        }
    }

    __logError("Invalid buffer_size %d", buffer_size);

#if (CC_MPM_POOL_BUFFER_SIZE_IMPL == MPM_POOL_BUFFER_SIZE_DYNAMIC)
    /* force return pool#3 in case DYNAMIC pool size is enabled if
     * the requested buffer_size is larger than the biggest pool.
     */
    return 3;
#else
    return -1;
#endif
}

static int mpm_memory_init(void)
{
    void *virt_base;
    phys_addr_t phys_base;
    unsigned int total_mem_size;
    int alloc_buffer_size[MPM_NBR_OF_POOLS];
    int ebuf_size;
    int ebuf_total;
    int ret;
    int num_entries;
    int num_pools;
    uint32_t ebuf_nvram = 0;

    ret = BcmMemReserveGetByName(BUFMEM_BASE_ADDR_STR, &virt_base, &phys_base, &total_mem_size);
    if(ret)
    {
        __logError("Could not BcmMemReserveGetByName");

        return ret;
    }

    mpm_mem_map_g.virt_base = (uintptr_t)(virt_base);
    mpm_mem_map_g.virt_end = (uintptr_t)(virt_base) + total_mem_size - 1;
    mpm_mem_map_g.phys_base = (uintptr_t)(phys_base);

    ebuf_size = 256;
    while (ebuf_size <= 2048) {
        ebuf_total = total_mem_size / ebuf_size;
        if (ebuf_total <= MPM_EBUF_TOTAL_MAX) {
            break;
        }
        if (ebuf_size == 2048) {
            ebuf_total = MPM_EBUF_TOTAL_MAX;
            break;
        }
        ebuf_size = mpm_get_next_ebuf_size(ebuf_size);
    }

    // At this point we have the smallest possible ebuf_size, evaluate memory wastage
    ebuf_size = mpm_ebuf_size_by_wastage(ebuf_size);
    /* Force ebuf_size from the nvram variable. Keep in mind for crossbow
     * platforms ebuf size has to be multiple of 256 and on old runner
     * platforms it has to be power of 2 like 256, 512, 1024, 2048 */
    if (!mpm_ebuf_pspctl_variable_get(&ebuf_nvram)) {
        bcm_print(CLRr "Overriding calculated ebuf size from %d to %d\n" CLRnorm,ebuf_size, ebuf_nvram);
        ebuf_size = (int)ebuf_nvram;
    }
    ebuf_total = total_mem_size / ebuf_size;

    /* by default we will have num_entries set to 4, so we will have 4 pools */
    num_entries = MPM_NBR_OF_POOLS;
    bcm_print("MPM: virt_base = 0x%px, phys_base = %pa, total_mem_size = %u\n",
              virt_base, &phys_base, total_mem_size);

    bcm_print("MPM: ebuf_size = %u, ebuf_total = %u/%u\n", ebuf_size, ebuf_total, MPM_EBUF_TOTAL_MAX);

    mpm_driver_g.config.phys_base_addr = (uintptr_t)phys_base;
    mpm_driver_g.config.virt_base_addr = (uintptr_t)virt_base;
    mpm_driver_g.config.total_mem_size = total_mem_size;
    mpm_driver_g.config.ebuf_size = ebuf_size;
    mpm_driver_g.config.ebuf_total = ebuf_total;
#if defined(CC_MPM_DYNAMIC_POOL_GENERIC) && (CC_MPM_POOL_BUFFER_SIZE_IMPL == MPM_POOL_BUFFER_SIZE_DYNAMIC)
    /* Determine the tokens/ebufs required for each buffer pool size required*/
    mpm_calculate_tokens_required(ebuf_size);
    if (buffer_pool_size_token_ptr != NULL) {
        /* Eliminate the duplicates from the calculated ebufs/tokens for desired sizes*/
        num_entries = mpm_eliminate_duplicates(buffer_pool_size_token_ptr, ARRAY_SIZE(buffer_pool_size_required));
        BCM_LOG_NOTICE(BCM_LOG_ID_MPM,"MPM: num_entries = %d", num_entries);
        /* Take only the top 4 entries from the buffer_pool_size_token_ptr array as it is the priority list of buffer sizes*/
        num_entries = min(num_entries, MPM_NBR_OF_POOLS);
        /* Sort ascending before adjust: fallback uses ptr[n-1].tokens_size to add "max+1";
         * if unsorted, max is not last and we may not add a 4th pool (e.g. (1,3,2) -> next 3 already supported). */
        mpm_order_tokens_ascending(buffer_pool_size_token_ptr, num_entries);
        /* Adjust the buffer pool sizes to the nearest valid multiple of ebuf_size*/
        mpm_adjust_pools(buffer_pool_size_token_ptr, &num_entries,
                         (int)max(ARRAY_SIZE(buffer_pool_size_required), MPM_NBR_OF_POOLS), ebuf_size);
        BCM_LOG_NOTICE(BCM_LOG_ID_MPM,"MPM: adjusted num_entries = %d", num_entries);
        /* Assign the first 4 ebufs/tokens to pool#0..pool#3; only use ptr[i] when i < num_entries. */
        for (num_pools = 0; num_pools < MPM_NBR_OF_POOLS; num_pools++) {
            if (num_pools < num_entries) {
                mpm_driver_g.config.pool_size[num_pools] = buffer_pool_size_token_ptr[num_pools].tokens_size;
                alloc_buffer_size[num_pools] = buffer_pool_size_token_ptr[num_pools].tokens_size * ebuf_size;
            } else {
                mpm_driver_g.config.pool_size[num_pools] = 0;
                alloc_buffer_size[num_pools] = 0;
            }
        }
    }
    else 
    {
        BCM_LOG_ERROR(BCM_LOG_ID_MPM,"Failed to calculate tokens required for each buffer pool size required");
        return -1;
    }
#else
    mpm_driver_g.config.pool_size[0] = mpm_pool_size_set(0, MPM_POOL_0_BUFFER_SIZE,
                                                         ebuf_size, &alloc_buffer_size[0]);
    mpm_driver_g.config.pool_size[1] = mpm_pool_size_set(1, MPM_POOL_1_BUFFER_SIZE,
                                                         ebuf_size, &alloc_buffer_size[1]);
    mpm_driver_g.config.pool_size[2] = mpm_pool_size_set(2, MPM_POOL_2_BUFFER_SIZE,
                                                         ebuf_size, &alloc_buffer_size[2]);
    mpm_driver_g.config.pool_size[3] = mpm_pool_size_set(3, MPM_POOL_3_BUFFER_SIZE,
                                                         ebuf_size, &alloc_buffer_size[3]);
#endif
    /* If buffer pool override from pspctl (MpmPool0..MpmPool3) is set and valid, use it. */
    mpm_pool_check_for_overrides(alloc_buffer_size, ebuf_size);
    /* Print the pool sizes and its buffer size */
    for (num_pools = 0; num_pools < MPM_NBR_OF_POOLS; num_pools++) {
        BCM_LOG_NOTICE(BCM_LOG_ID_MPM,"MPM Pool %d: size = %d, buffer size = %d", num_pools, mpm_driver_g.config.pool_size[num_pools], alloc_buffer_size[num_pools]);
    }

    mpm_driver_g.config.fixed_overhead = BCM_PKTBUF_OVERHEAD;
    mpm_driver_g.config.skb_pool_nbr = mpm_pool_nbr_set(alloc_buffer_size, MPM_SKB_SIZE);
    mpm_driver_g.config.data_pool_nbr = mpm_pool_nbr_set(alloc_buffer_size, BCM_PKTBUF_SIZE);
#if defined(CC_MPM_RUNNER)
    mpm_driver_g.config.dqm_pool_nbr = mpm_pool_nbr_set(alloc_buffer_size, MPM_DQM_BUFFER_SIZE);
    if (mpm_driver_g.config.data_pool_nbr == -1)
        mpm_driver_g.config.data_pool_nbr = mpm_driver_g.config.dqm_pool_nbr;

    bcm_print("MPM Pool Numbers: SKB = %d, Data = %d, DQM = %d\n",
              mpm_driver_g.config.skb_pool_nbr, mpm_driver_g.config.data_pool_nbr,
              mpm_driver_g.config.dqm_pool_nbr);
#else
    bcm_print("MPM Pool Numbers: SKB = %d, Data = %d\n",
              mpm_driver_g.config.skb_pool_nbr, mpm_driver_g.config.data_pool_nbr);
#endif

    if (mpm_driver_g.config.data_pool_nbr >= 0 && mpm_driver_g.config.data_pool_nbr < MPM_NBR_OF_POOLS) {
        if (alloc_buffer_size[mpm_driver_g.config.data_pool_nbr] < BCM_PKTBUF_SIZE) {
            BCM_LOG_ERROR(BCM_LOG_ID_MPM, "Data pool size %d is less than BCM_PKTBUF_SIZE %d",
                          alloc_buffer_size[mpm_driver_g.config.data_pool_nbr], BCM_PKTBUF_SIZE);
            return -EINVAL;
        }
    } else {
        BCM_LOG_ERROR(BCM_LOG_ID_MPM, "Data pool number is invalid %d", mpm_driver_g.config.data_pool_nbr);
        return -EINVAL;
    }
    return 0;
}

#ifdef CONFIG_BCM_MPM_BIND_BPM
static struct gbpm_hw_buffer_mngr mpm_hw_buffer_mngr = {
    .name = "MPM",
    .pool_init = mpm_bpm_hw_pool_init,
    .pool_exit = mpm_bpm_hw_pool_exit,
};
#endif

static int mpm_resource_register(void)
{
    struct device_node *np = of_find_compatible_node(NULL, NULL, "brcm,mpm");
    const __be32 *mpm_addr;

    if (!np)
    {
        __logError("%s:bcm_mpm dev: Failed to match.\n", __func__);
        return -ENODEV;
    }

    mpm_addr = of_get_address(np, 0, NULL, NULL);
    if (!mpm_addr)
        return -ENODEV;

    mpm_driver_g.config.reg_phys_base = (uintptr_t)of_translate_address(np, mpm_addr);
    if (mpm_driver_g.config.reg_phys_base == OF_BAD_ADDR) {
        __logError("%s:bcm_mpm dev: Failed to get resource.\n", __func__);
        of_node_put(np);
        return -ENODEV;
    }

    mpm_driver_g.config.reg_virt_base = of_iomap(np, 0);
    if (IS_ERR(mpm_driver_g.config.reg_virt_base)) {
        __logError("%s:Failed to map the MPM resource.\n", __func__);
        of_node_put(np);
        return -ENXIO;
    }

    of_node_put(np);
    bcm_print("MPM Registers are mapped to 0x%px (Phys@0x%x)\n",
              (void *)mpm_driver_g.config.reg_virt_base,
              mpm_driver_g.config.reg_phys_base);
    return 0;
}

static int __init mpm_construct(void)
{
    int ret;

    bcm_print(CLRcb "Broadcom MPM Driver Initializing" CLRnl);

    bcmLog_setLogLevel(BCM_LOG_ID_MPM, BCM_LOG_LEVEL_NOTICE);

    memset(&mpm_driver_g, 0, sizeof(mpm_driver_t));

    ret = mpm_memory_init();
    if(ret)
    {
        return ret;
    }

    ret = mpm_resource_register();

    if (ret) {
        __logError("%s:MPM resource registration failed!\n", __func__);
        return ret;
    }

    ret = mpm_dummy_device_alloc();
    if(ret)
    {
        return ret;
    }

    ret = mpm_init(&mpm_driver_g.config);
    if(ret)
    {
        mpm_dummy_device_free();

        return ret;
    }

    ret = register_chrdev(MPM_DRV_MAJOR, MPM_DRV_NAME, &mpm_fops);
    if(ret)
    {
        __logError("Unable to get major number <%d>", MPM_DRV_MAJOR);

        return ret;
    }

    bcm_print(CLRcb MPM_MODNAME " Char Driver " MPM_VER_STR " Registered <%d>" CLRnl, MPM_DRV_MAJOR);

#ifdef CONFIG_BCM_MPM_BIND_BPM
    ret = gbpm_register_hw_buffer_manager(&mpm_hw_buffer_mngr);
    if (ret)
    {
        __logError("Unable to register to BPM");
        return ret;
    }
#endif

    return 0;
}

static void __exit mpm_destruct(void)
{
    unregister_chrdev(MPM_DRV_MAJOR, MPM_DRV_NAME);

    mpm_dummy_device_free();
}

/* MPM Configuration Compile-Time Validation */

/**
 * @brief Validate MPM configuration at compile time
 * These checks will generate compile-time errors if the configuration is invalid.
 */

/* Check 1: MPM Runner requires Multiple Pool configuration */
#if !defined(CONFIG_BCM_MPM_MULTIPLE_POOL) && defined(CC_MPM_RUNNER)
#error "MPM: MPM should be enabled with Multiple pool when CC_MPM_RUNNER is defined"
#endif

/* Check 2: Multiple Pool mode is incompatible with SW BPM only buffer size implementation */
#if defined(CONFIG_BCM_MPM_MULTIPLE_POOL) && (CC_MPM_POOL_BUFFER_SIZE_IMPL == MPM_POOL_BUFFER_SIZE_SW_BPM_ONLY)
#error "MPM: With multiple pool enabled, Buffer size impl cannot be SW BPM only"
#endif

/**
 * @brief Check if MPM is configured for multiple pool mode
 * @return 1 if multiple pool mode is enabled, 0 if single pool mode
 */
int mpm_is_multiple_pool_mode(void)
{
#if defined(CONFIG_BCM_MPM_MULTIPLE_POOL)
    return 1;
#else
    return 0;
#endif
}


module_init(mpm_construct);
module_exit(mpm_destruct);

MODULE_DESCRIPTION(MPM_MODNAME);
MODULE_VERSION(MPM_VERSION);
MODULE_LICENSE("Proprietary");
