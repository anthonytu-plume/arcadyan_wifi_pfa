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

#ifndef DRV_XPM_COMMON_H_INCLUDED
#define DRV_XPM_COMMON_H_INCLUDED

#ifdef __cplusplus
extern "C"
{
#endif

#include "rdp_subsystem_common.h"
#include "rdp_common.h"
#include "access_macros.h"

#ifndef RUNNER_MPM_SUPPORT
/* FPM */
#include "rdp_drv_fpm.h"

#define drv_xpm_free_buffer(_plen, _buffnum) \
        drv_fpm_free_buffer(_plen, _buffnum)
#define drv_xpm_free_buffer_list_link(_buffnum, _head_pp, _tail_pp) \
        drv_fpm_free_buffer_list_link(_buffnum, _head_pp, _tail_pp)
#define drv_xpm_free_buffer_list_flush(_head, _tail) \
        drv_fpm_free_buffer_list_flush(_head, _tail)
#define drv_xpm_check_xoff_plat(_num_of_token) \
        drv_fpm_check_xoff(_num_of_token)
#else
/* MPM */
#include "rdp_drv_mpm.h"

#define FPM_INTERRUPT_TIMER_DELAY           1000  /* msec, dummy for rdpa_system_ex */

#define drv_xpm_free_buffer(_plen, _buffnum) \
        drv_mpm_free_buffer(_plen, _buffnum)
#define drv_xpm_free_buffer_list_link(_buffnum, _head_pp, _tail_pp) \
        drv_mpm_free_buffer_list_link(_buffnum, _head_pp, _tail_pp)
#define drv_xpm_free_buffer_list_flush(_head, _tail) \
        drv_mpm_free_buffer_list_flush(_head, _tail)
#define drv_xpm_check_xoff_plat(_num_of_token) \
        drv_mpm_check_xoff(_num_of_token)
#endif

#if defined(__KERNEL__)
#define ATOMIC_LEVEL_ADD(a,b) atomic_add(a,b)
#define ATOMIC_LEVEL64_ADD(a,b) atomic64_add(a,b)
#define ATOMIC_LEVEL64_READ(a) ((uint64_t)atomic64_read(a));
#define ATOMIC_LEVEL64_SET(a,b)  atomic64_set(a, b);
#else
#define ATOMIC_LEVEL_ADD(a,b) (*(b) = *(b) + (a))
#define ATOMIC_LEVEL64_ADD(a,b) (*(b) = *(b) + (a))
#define ATOMIC_LEVEL64_READ(a) ((uint64_t)(*a));
#define ATOMIC_LEVEL64_SET(a,b)  (*(a) = b);
#endif
extern budget_mngr_t *bufmng_free_req_cnt;
#ifndef CONFIG_BCM_CACHE_COHERENCY
extern bdmf_fastlock budget_cntr_lock;
#endif

#if defined(CONFIG_CPU_RX_FROM_XPM) || defined(CONFIG_CPU_TX_FROM_XPM)
extern atomic64_t num_of_xpm_buffers_to_free;
extern bdmf_timer_t bufmng_release_timer;

#define XPM_NUM_RESET_LVL 64
#define XPM_TIMER_SET_VAL_MS 100
static inline void rdp_set_xpm_buffer_coalesing_timer(void)
{
    ATOMIC_LEVEL64_ADD(1, &num_of_xpm_buffers_to_free);
    bdmf_timer_start(&bufmng_release_timer, bdmf_ms_to_ticks(XPM_NUM_RESET_LVL));
}

static inline uint32_t rdp_if_wakeup_xpm_release_task(void)
{
    uint64_t result = ATOMIC_LEVEL64_READ(&num_of_xpm_buffers_to_free);

    return (result > XPM_NUM_RESET_LVL);
}

static inline void rdp_reset_xpm_buffer_coalesing_num(void)
{
    ATOMIC_LEVEL64_SET(&num_of_xpm_buffers_to_free, 0);
}
#endif

/* common definitions between FPM and MPM, keep them in FPM naming */
/* token size definitions */
#define FPM_BUF_SIZE_256                    256
#define FPM_BUF_SIZE_512                    512
#define FPM_BUF_SIZE_1K                     1024
#define FPM_BUF_SIZE_2K                     2048
#define FPM_BUF_SIZE_320                    320
#define FPM_BUF_SIZE_640                    640
#define FPM_BUF_SIZE_1280                   1280
#define FPM_BUF_SIZE_2560                   2560

#define FPM_BASIC_TOKEN_SIZE_256              FPM_BUF_SIZE_256
#define FPM_BASIC_TOKEN_SIZE_512              FPM_BUF_SIZE_512
#define FPM_BASIC_TOKEN_SIZE_1024             FPM_BUF_SIZE_1K
#define FPM_BASIC_TOKEN_SIZE_2048             FPM_BUF_SIZE_2K
#define FPM_BASIC_TOKEN_SIZE_320              FPM_BUF_SIZE_320
#define FPM_BASIC_TOKEN_SIZE_640              FPM_BUF_SIZE_640
#define FPM_BASIC_TOKEN_SIZE_1280             FPM_BUF_SIZE_1280
#define FPM_BASIC_TOKEN_SIZE_2560             FPM_BUF_SIZE_2560

#if (CHIP_VER < RDP_GEN_100)
#define FPM_BUF_SIZE_DEFAULT                FPM_BASIC_TOKEN_SIZE_512
#else
#define FPM_BUF_SIZE_DEFAULT                FPM_BASIC_TOKEN_SIZE_1024
#endif

#define RDD_BUF_SIZE_0                      BUF_256
#define RDD_BUF_SIZE_1                      BUF_512
#define RDD_BUF_SIZE_2                      BUF_1024
#define RDD_BUF_SIZE_3                      BUF_2048
#define RDD_BUF_SIZE_4                      BUF_320
#define RDD_BUF_SIZE_5                      BUF_640
#define RDD_BUF_SIZE_6                      BUF_1280
#define RDD_BUF_SIZE_7                      BUF_2560

#define RDD_BUF_SIZE_DEFAULT                RDD_BUF_SIZE_1

/* number of token definitions */
#if !defined(SUPPORTED_NUM_OF_FPM_TOKENS)

#if (CHIP_VER >= RDP_GEN_60)
#error "SUPPORTED_NUM_OF_FPM_TOKENS is not defined"
#endif

/* Unless explicitly specified in rdp_platform.h, assume max num of FPM tokens 64K */
#define FPM_POOL_ID_SHIFT                   (16)
/* All following definitions must be 100*k since they are percent-wise divided */
#define TOTAL_DYNAMIC_FPM                   61000 /* ( 2 (FPM per DQM) * ( 287 (no. of queues) + 16 (prefetch) ) +
                                                     ( 64K (maximal number of PDs in Queue) / (2K / 16) number of PDs in FPM) ) * 4(2K allocation )
                                                     = 4472 FPMs (basic size of 512). Worst case DQM FPM allocation.  */
#else /* SUPPORTED_NUM_OF_FPM_TOKENS */
#if (SUPPORTED_NUM_OF_FPM_TOKENS == CONST_INT_128K)
#if (CHIP_VER >= RDP_GEN_100)
#define FPM_POOL_ID_SHIFT                   (19)
#elif (CHIP_VER >= RDP_GEN_62)
#define FPM_POOL_ID_SHIFT                   (18)
#else
#define FPM_POOL_ID_SHIFT                   (17)
#endif
#define TOTAL_DYNAMIC_FPM                   120000
#elif (SUPPORTED_NUM_OF_FPM_TOKENS == CONST_INT_256K)
#if (CHIP_VER >= RDP_GEN_100)
#define FPM_POOL_ID_SHIFT                   (19)
#else
#define FPM_POOL_ID_SHIFT                   (18)
#endif
#define TOTAL_DYNAMIC_FPM                   250000
#elif (SUPPORTED_NUM_OF_FPM_TOKENS == CONST_INT_512K)
#if (CHIP_VER >= RDP_GEN_100)
#define FPM_POOL_ID_SHIFT                   (19)
#endif
#define TOTAL_DYNAMIC_FPM                   500000
#endif
#endif /* SUPPORTED_NUM_OF_FPM_TOKENS */

#define MAX_FPM_TOKENS_FOR_MBR              (4096)
#if (CHIP_VER >= RDP_GEN_100)
#if defined(FPM_POOL_ID_SHIFT)
#undef FPM_POOL_ID_SHIFT
#endif
#define FPM_POOL_ID_SHIFT (19)
#define TOTAL_FPM_TOKENS                    (SUPPORTED_NUM_OF_FPM_TOKENS)
#else
#define TOTAL_FPM_TOKENS                    (1 << FPM_POOL_ID_SHIFT)
#endif /* (CHIP_VER >= RDP_GEN_100) */
#define FPM_INDEX_MASK                      ((1 << FPM_POOL_ID_SHIFT) - 1)

/* common data structure */
typedef struct {
    void *virt_base;
    void *virt_end;
    uintptr_t phys_base;
    uint32_t buf_size;
    uint32_t inv_mant;
    uint8_t inv_exp;
    uint32_t num_of_token;
    uint32_t pool_memory_size;
    int pool_size[4];
} xpm_common_cfg_t;

extern xpm_common_cfg_t xpm_common_cfg;
extern ddr_token_info_t *ddr_token_info;
extern bdmf_phys_addr_t ddr_token_info_phy_addr;
extern void rdp_runner_cpu_task_wakeup(uint32_t runner_id, uint32_t task_id);

static inline int32_t drv_xpm_is_valid(void *virt_ptr)
{
    return ((uintptr_t)virt_ptr >= (uintptr_t)xpm_common_cfg.virt_base) && ((uintptr_t)virt_ptr <= (uintptr_t)xpm_common_cfg.virt_end);
}

/* common init/exit API for FPM and MPM driver to call */
void drv_xpm_common_init(void *virt_base, uintptr_t phys_base, uint32_t buf_size,
                         uint32_t num_of_token, uint32_t pool_memory_size);
void drv_xpm_common_exit(void);
int drv_xpm_common_update_pool_size(int *pool_size_array);
int drv_xpm_get_buf_size_by_pool(uint32_t pool_id);

static inline uint8_t drv_xpm_get_token_num_by_pool(uint8_t pool_id)
{
    return (uint8_t)xpm_common_cfg.pool_size[pool_id];
}

uint32_t drv_xpm_get_num_of_tokens(void);
uint32_t drv_xpm_get_num_of_dynamic_tokens(void);
void drv_xpm_get_rdp_fpm_resource(rdp_fpm_resources_t *resources);

/* buffer_id <-> virt/phys address translation APIs */
void *drv_xpm_buffer_id_to_virt(uint32_t xpm_bn);
uintptr_t drv_xpm_buffer_id_to_phys(uint32_t xpm_bn);
uint32_t drv_xpm_buffer_phys_to_id(uintptr_t phys_addr);

static inline int32_t drv_xpm_buffer_virt_to_id(void *virt_ptr)
{
    int32_t buffer_id;
    uint64_t temp_id;

    if ((!drv_xpm_is_valid(virt_ptr)))
        return -1;

    /* The maximum address is 512MB i.e. 29 bits and the mantissa is 32 bits so store in a 64 bits variable */
    temp_id = ((uintptr_t)virt_ptr - (uintptr_t)xpm_common_cfg.virt_base);
    buffer_id = (uint32_t)((temp_id * xpm_common_cfg.inv_mant) >> xpm_common_cfg.inv_exp);

    return buffer_id;
}

static inline int32_t drv_xpm_buffer_virt_to_id_ex(void *virt_ptr, void *data_ptr, int32_t *offset)
{
    int32_t buffer_id = drv_xpm_buffer_virt_to_id(virt_ptr);

    if ((buffer_id >= 0))
    {
        int32_t related_address = ((uintptr_t)data_ptr - (uintptr_t)xpm_common_cfg.virt_base);
        *offset = (related_address - (buffer_id * xpm_common_cfg.buf_size));
    }

    return buffer_id;
}

/* common external APIs */
bdmf_error_t drv_xpm_alloc_buffer(uint32_t packet_len, uint32_t *buff_num, uint8_t no_lock);
void drv_xpm_copy_from_host_buffer(void *data, uint32_t xpm_bn, uint32_t packet_len, uint16_t offset);

/* token info APIs */
/* return the token info in case of error returns NULL */
static inline ddr_token_info_t *drv_xpm_ddr_token_info_get(uint32_t token_id)
{
    if (unlikely(token_id >= xpm_common_cfg.num_of_token))
    {
        return NULL;
    }

    /* Use volatile to prevent compiler from caching pointer */
    {
        ddr_token_info_t *info = (ddr_token_info_t * volatile)&ddr_token_info[token_id];
        return info;
    }
}

static inline void drv_xpm_ddr_token_info_clear(uint32_t token_id)
{
    if (unlikely(token_id >= xpm_common_cfg.num_of_token))
        return;

    ddr_token_info[token_id].is_xpm_valid = 0;
    ddr_token_info[token_id].bufmng_cnt_id = BDMF_INDEX_UNASSIGNED;
    ddr_token_info[token_id].pool_id = BDMF_INDEX_UNASSIGNED;
    WMB();
}

void drv_xpm_ddr_token_info_set(uint32_t token_idx, ddr_token_info_t *info);

/* threshold APIs */
/* If extending beyond GEN6.1 then add support for FPM_BASIC_TOKEN_SIZE_2048/2560 for drv_xpm_xoff_thld() */
#if (CHIP_VER >= RDP_GEN_60) && (CHIP_VER <= RDP_GEN_61)
/* XOFF threshold calculation is based on the sum of the following 4 reservations:
 * MAX_TX_QUEUES__NUM_OF (in 63146, it is 128 queues; in 6813, it is 160 queues)
 * 1. MAX_TX_QUEUES__NUM_OF x 2K bytes.  // all queue prefetch upon power up
 * 2. MAX_TX_QUEUES__NUM_OF x 2K bytes.  // assume all queues are active for additional prefetch
 * 3. (128K - XOFF) * 16 bytes  = simplify => 128K / 128 * 2K bytes = 1K * 2K Bytes.
 *                            // PDs required when all tokens are used as buffer
 * 4. 960 QM Prefetch buffers
 * => 2K bytes is converted to number of tokens, so for 320 bytes token size,
 *    it requires 8 tokens for 2K Bytes.  4 tokens for 640 bytes token size, etc.
 * real simplified calculation => (MAX_TX_QUEUES__NUM_OF + MAX_TX_QUEUES__NUM_OF + 1K) * token_for_2K + 960 */
static inline uint16_t drv_xpm_xoff_thld(int token_size)
{
    int token_used = FPM_BASIC_TOKEN_SIZE_2048 / token_size;
    return (((MAX_TX_QUEUES__NUM_OF + MAX_TX_QUEUES__NUM_OF + (SUPPORTED_NUM_OF_FPM_TOKENS >> 7)) * token_used) + 960);
}

/* xon threshold is (1 + 1/8) xoff threshold */
static inline uint16_t drv_xpm_xon_thld(int token_size)
{
    uint16_t xoff_thld = drv_xpm_xoff_thld(token_size);
    return (xoff_thld + (xoff_thld >> 3));
}
#endif

int drv_xpm_check_threshold(uint32_t packet_len, int prio);

/* buffer usage/management APIs */
void drv_xpm_bufmng_db_reset(void);

#if defined(CONFIG_CPU_RX_FROM_XPM) || defined(CONFIG_CPU_TX_FROM_XPM)
static inline void drv_xpm_bufmng_update_cpu_free_cnt(int32_t bufmng_cnt_id, uint32_t pool_id)
{
    uint64_t num_of_tokens_64;

    BUG_ON(bufmng_cnt_id >= FPM_MAX_NUM_OF_CPU_BUFMGT_GROUPS);

#ifdef CONFIG_BCM_CACHE_COHERENCY
    num_of_tokens_64 = (uint64_t)drv_xpm_get_token_num_by_pool(pool_id);

    /* Perform atomic operation on kernel buffer (normal cacheable memory) */
    ATOMIC_LEVEL64_ADD(num_of_tokens_64, &bufmng_free_req_cnt[bufmng_cnt_id]);
    WMB();
#else
    bdmf_fastlock_lock(&budget_cntr_lock);
    num_of_tokens_64 = (uint64_t)drv_xpm_get_token_num_by_pool(pool_id);
    bufmng_free_req_cnt[bufmng_cnt_id] += num_of_tokens_64;
    bdmf_fastlock_unlock(&budget_cntr_lock);
#endif
    if (rdp_if_wakeup_xpm_release_task())
    {
        rdp_reset_xpm_buffer_coalesing_num();
        rdp_runner_cpu_task_wakeup(get_runner_idx(CPU_RINGS_FPM_REFILL_CORE_NUMBER), CPU_FPM_BUFMNG_RELEASE_TASK);
    }
    else
    {
        rdp_set_xpm_buffer_coalesing_timer();
    }
    /* otherwise remaining buffer number will be updated in the recycle task */
}

static inline void drv_xpm_bufmng_update_cpu_free_cnt_fast(uint32_t token_id)
{
    ddr_token_info_t *info;
    uint64_t num_of_tokens_64;

    info = drv_xpm_ddr_token_info_get(token_id);
    if (!info || info->bufmng_cnt_id == BDMF_INDEX_UNASSIGNED)
        return;

    BUG_ON(info->bufmng_cnt_id >= FPM_MAX_NUM_OF_CPU_BUFMGT_GROUPS);

#ifdef CONFIG_BCM_CACHE_COHERENCY
    num_of_tokens_64 = (uint64_t)drv_xpm_get_token_num_by_pool(info->pool_id);
    /* Perform atomic operation on kernel buffer (normal cacheable memory) */
    ATOMIC_LEVEL64_ADD(num_of_tokens_64, (atomic64_t *)&bufmng_free_req_cnt[info->bufmng_cnt_id]);
    WMB();
#else
    bdmf_fastlock_lock(&budget_cntr_lock);
    num_of_tokens_64 = (uint64_t)drv_xpm_get_token_num_by_pool(info->pool_id);
    bufmng_free_req_cnt[info->bufmng_cnt_id] += num_of_tokens_64;
    bdmf_fastlock_unlock(&budget_cntr_lock);
#endif
}

/* debug APIs */
void drv_xpm_print_packet_from_token_idx(bdmf_session_handle session, uint32_t token_idx, uint32_t offset);
#endif

#ifdef __cplusplus
}
#endif

#endif
