/***********************************************************************
 *
 *  Copyright (c) 2007  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:standard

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
 *
 ************************************************************************/
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/stat.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <sys/ioctl.h>

#include "bpmctl_common.h"
#include "bpmctl_api.h"


/*
 *------------------------------------------------------------------------------
 * Function Name: bpmctl_open
 * Description  : Opens the BPM device.
 * Returns      : device handle if successsful or -1 if error
 *------------------------------------------------------------------------------
 */
static int bpmctl_open(void)
{
    int nFd = open( BPM_DRV_DEVICE_NAME, O_RDWR );
    if ( nFd == -1 )
    {
        fprintf( stderr, "open <%s> error no %d\n",
                 BPM_DRV_DEVICE_NAME, errno );
        return BPMCTL_ERROR;
    }
    return nFd;
} /* bpmctl_open */

/*
 *------------------------------------------------------------------------------
 * Function Name: bpmctl_ioctl
 * Description  : Ioctls into bpmache driver passing the IOCTL command, and the
 *                bpmache (arg1) and id (arg2) passed as a 16bit tuple.
 *                If arg1 == -1, then arg2 is passed directly.
 *                CAUTION: Display is done in kernel context.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
static int bpmctl_ioctl(bpmctl_ioctl_t ioctl_cmd, void *arg)
{
    int devFd, ret = BPMCTL_ERROR;

    if ( ( devFd = bpmctl_open() ) == BPMCTL_ERROR )
        return BPMCTL_ERROR;

    if ( (ret = ioctl( devFd, ioctl_cmd, (uintptr_t) arg )) == BPMCTL_ERROR )
        fprintf( stderr, "bpmctl_ioctl <%d> error\n", ioctl_cmd );

    close( devFd );
    return ret;
}

#define BPM_HW_POOL_STATS_GET(u32)       (pstatus->stats.hw_pool_stats.u32)
#define BPM_HW_POOL_WM_GET(u32)       (pstatus->stats.hw_pool_stats.wm.u32)
#define BPM_HW_POOL_CFG_GET(u32)         (pstatus->cfg.hw_pool_cfg.u32)

#if !defined(BPMCTL_HW_CACHE_SUPPORT)
void print_hw_pool_info(bpm_status_t *pstatus)
{
#if defined(BPMCTL_HW_STATS)
	printf("\n-------------------  BPM HW Pool config ----------------------\n");
	printf("bpm max buf count        = %u\n",BPM_HW_POOL_CFG_GET(bpm_max_buf_count));
	printf("buf max skb count        = %u\n",BPM_HW_POOL_CFG_GET(bpm_max_skb_count));
	printf("ebuf size                = %u\n",BPM_HW_POOL_CFG_GET(bpm_ebuf_size));
	printf("total ebufs              = %u\n",BPM_HW_POOL_CFG_GET(bpm_total_ebufs));
	printf("\n--------------------------------------------------------------\n");
	printf("\n-------------------  BPM HW Pool Status ----------------------\n");
	printf("hw buffer attach count   = %u\n",BPM_HW_POOL_STATS_GET(hwbuf_attach_cnt));
	printf("buf alloc count          = %u\n",BPM_HW_POOL_STATS_GET(buf_alloc_cnt));
	printf("buf free count           = %u\n",BPM_HW_POOL_STATS_GET(buf_free_cnt));
	printf("buf fail count           = %u\n",BPM_HW_POOL_STATS_GET(buf_fail_cnt));
	printf("mult buf alloc count     = %u\n",BPM_HW_POOL_STATS_GET(buf_mult_alloc_cnt));
	printf("mult buf free count      = %u\n",BPM_HW_POOL_STATS_GET(buf_mult_free_cnt));
	printf("buf avail count          = %u\n",BPM_HW_POOL_STATS_GET(buf_avail_cnt));
	printf("skb alloc count          = %u\n",BPM_HW_POOL_STATS_GET(skb_alloc_cnt));
	printf("skb free count           = %u\n",BPM_HW_POOL_STATS_GET(skb_free_cnt));
	printf("skb fail count           = %u\n",BPM_HW_POOL_STATS_GET(skb_fail_cnt));
	printf("mult skb alloc count     = %u\n",BPM_HW_POOL_STATS_GET(skb_mult_alloc_cnt));
	printf("skb fast free count      = %u\n",BPM_HW_POOL_STATS_GET(skb_fast_free_cnt));
	printf("mult free skb buf count  = %u\n",BPM_HW_POOL_STATS_GET(mult_free_skb_and_buf_cnt));
	printf("skb avail count          = %u\n",BPM_HW_POOL_STATS_GET(skb_avail_cnt));
	printf("max inuse skb wm         = %u\n",BPM_HW_POOL_STATS_GET(max_inuse_skb_wm));
	printf("max inuse buf wm         = %u\n",BPM_HW_POOL_STATS_GET(max_inuse_skb_wm));
#if defined(CC_DBG_BPMHW_STATS)
	printf("SKB alloc API call       = %u\n",BPM_HW_POOL_STATS_GET(skb_alloc_dbg));
	printf("mult SKB alloc API       = %u\n",BPM_HW_POOL_STATS_GET(skb_mult_alloc_dbg));
	printf("mult SKB alloc cum       = %u\n",BPM_HW_POOL_STATS_GET(skb_mult_alloc_tot));
	printf("SKB+data alloc API       = %u\n",BPM_HW_POOL_STATS_GET(skb_and_data_alloc_dbg));
	printf("SKB+data mult alloc API  = %u\n",BPM_HW_POOL_STATS_GET(skb_and_data_mult_alloc_dbg));
	printf("SKB+data mult alloc cum  = %u\n",BPM_HW_POOL_STATS_GET(skb_and_data_mult_alloc_tot));
#endif
	printf("\n--------------------------------------------------------------\n");
#else
	(void)pstatus;
#endif

}
#else
void print_hw_pool_info(bpm_status_t *pstatus)
{
#if defined(BPMCTL_HW_STATS)
    {
        printf("BCM_MAX_PKT_LEN                  =%u\n",BPM_HW_POOL_CFG_GET(bcm_max_pkt_len));
        printf("BPM_BUF_SIZE                     =%u\n",BPM_HW_POOL_CFG_GET(bpm_buf_size));
    }
    if (BPM_HW_POOL_CFG_GET(mode) == MODE_DYNAMIC) {
        printf("\n------------------ BPM HW Pool Config : Dynamic ----------------\n");
        printf("bpm_max_buf_count                = %u\n",BPM_HW_POOL_CFG_GET(bpm_max_buf_count));
        printf("bpm_initial_buf_count            = %u\n",BPM_HW_POOL_CFG_GET(bpm_initial_buf_count));
        printf("bpm_buf_avail_lower_th           = %u\n",BPM_HW_POOL_CFG_GET(bpm_buf_avail_lower_th));
        printf("bpm_buf_expand_step_size         = %u\n",BPM_HW_POOL_CFG_GET(bpm_buf_expand_step_size));
        printf("bpm_buf_shrink_step_size         = %u\n",BPM_HW_POOL_CFG_GET(bpm_buf_shrink_step_size));
        printf("bpm_buf_expn_pool_fast_shrink_th = %u\n",BPM_HW_POOL_CFG_GET(bpm_buf_expn_pool_fast_shrink_th));
        printf("bpm_max_skb_count                = %u\n",BPM_HW_POOL_CFG_GET(bpm_max_skb_count));
        printf("bpm_initial_skb_count            = %u\n",BPM_HW_POOL_CFG_GET(bpm_initial_skb_count));
        printf("bpm_skb_avail_lower_th           = %u\n",BPM_HW_POOL_CFG_GET(bpm_skb_avail_lower_th));
        printf("bpm_skb_expand_step_size         = %u\n",BPM_HW_POOL_CFG_GET(bpm_skb_expand_step_size));
        printf("bpm_skb_shrink_step_size         = %u\n",BPM_HW_POOL_CFG_GET(bpm_skb_shrink_step_size));
        printf("bpm_soak_timer_duration          = %u\n",BPM_HW_POOL_CFG_GET(bpm_soak_timer_duration));
        printf("\n");
    }
    else {
        printf("\n------------------- BPM HW Pool Config : Static -----------------\n");
        printf("Memory Percent              = %u\n",BPM_HW_POOL_CFG_GET(bpm_mem_max_prcnt));
        printf("bpm_max_buf_count           = %u\n",BPM_HW_POOL_CFG_GET(bpm_max_buf_count));
    }
    printf("\n----------------------- BPM HW Buffer Pool Status --------------------------\n");
    printf("base pool tot_buf       = %u\n", BPM_HW_POOL_STATS_GET(buf_top_idx));
    printf("cur                     = %u\n", BPM_HW_POOL_STATS_GET(buf_cur_idx));
    printf("exp pool tot_buf        = %u\n", BPM_HW_POOL_STATS_GET(exp_buf_top_idx));
    printf("exp pool cur            = %u\n", BPM_HW_POOL_STATS_GET(exp_buf_cur_idx));
    printf("avail                   = %u\n", BPM_HW_POOL_STATS_GET(buf_avail_cnt));
    printf("no_buf_err              = %u\n", BPM_HW_POOL_STATS_GET(buf_fail_cnt));
    printf("cum_alloc               = %u\n", BPM_HW_POOL_STATS_GET(buf_alloc_cnt));
    printf("cum_free                = %u\n", BPM_HW_POOL_STATS_GET(buf_free_cnt));
    printf("exp cum_alloc           = %u\n", BPM_HW_POOL_STATS_GET(exp_buf_alloc_cnt));
    printf("exp cum_free            = %u\n", BPM_HW_POOL_STATS_GET(exp_buf_free_cnt));
    printf("min_availability        = %u\n", BPM_HW_POOL_STATS_GET(min_avail_cnt));
    printf("max_inuse_watermark     = %u\n", BPM_HW_POOL_WM_GET(max_inuse_buf_wm));
    if (BPM_HW_POOL_CFG_GET(mode) == MODE_DYNAMIC) {
        printf("max_watermark           = %u\n", BPM_HW_POOL_WM_GET(max_buf_wm));
        printf("buf_expansion_count     = %u\n", BPM_HW_POOL_STATS_GET(buf_expand_cnt));
        printf("buf_shrink_count        = %u\n", BPM_HW_POOL_STATS_GET(buf_shrink_cnt));
        printf("buf_exp_fail_count      = %u\n", BPM_HW_POOL_STATS_GET(buf_exp_fail_cnt));
        printf("buf_inthr_alloc_count   = %u\n", BPM_HW_POOL_STATS_GET(buf_inthr_alloc_cnt));
        printf("skb_inthr_alloc_count   = %u\n", BPM_HW_POOL_STATS_GET(skb_inthr_alloc_cnt));
    }
#if defined(CC_DBG_BPMBUF_PRISTINE)
    printf("pristine_chk_fail_cnt   = %u\n", BPM_HW_POOL_STATS_GET(buf_pristine_chk_fail_cnt));
#endif

    printf("\n-------------------- BPM HW SKB Pool Status -----------------------\n");
    printf("skb_avail                       = %u\n", BPM_HW_POOL_STATS_GET(skb_avail));
    printf("skb_total                       = %u\n", BPM_HW_POOL_STATS_GET(skb_total));
    printf("skb_bound                       = %u\n", BPM_HW_POOL_STATS_GET(skb_bound));
    printf("min_skb_avail_cnt               = %u\n", BPM_HW_POOL_WM_GET(min_skb_avail_cnt));
    printf("max_skb_wm                      = %u\n", BPM_HW_POOL_WM_GET(max_skb_wm));
    printf("max_inuse_skb_wm                = %u\n", BPM_HW_POOL_WM_GET(max_inuse_skb_wm));
    printf("skb_alloc_cnt                   = %u\n", BPM_HW_POOL_STATS_GET(skb_alloc_cnt));
    printf("skb_mult_alloc_cnt              = %u\n", BPM_HW_POOL_STATS_GET(skb_mult_alloc_cnt));
    printf("skb_bpm_alloc_cnt               = %u\n", BPM_HW_POOL_STATS_GET(skb_bpm_alloc_cnt));
    printf("skb_free_cnt                    = %u\n", BPM_HW_POOL_STATS_GET(skb_free_cnt));
    printf("skb_fast_free_cnt               = %u\n", BPM_HW_POOL_STATS_GET(skb_fast_free_cnt));
    printf("skb_fail_cnt                    = %u\n", BPM_HW_POOL_STATS_GET(skb_fail_cnt));
    printf("skb_grow_cnt                    = %u\n", BPM_HW_POOL_STATS_GET(skb_grow_cnt));
    printf("skb_shrink_cnt                  = %u\n", BPM_HW_POOL_STATS_GET(skb_shrink_cnt));
#if defined(CC_BPM_SKB_POOL_DBG_STATS)
    printf("dbg_skb_hdr_reset_cnt           = %u\n", BPM_HW_POOL_STATS_GET(dbg_skb_hdr_reset_cnt));
    printf("dbg_shinfo_reset_cnt            = %u\n", BPM_HW_POOL_STATS_GET(dbg_shinfo_reset_cnt));
    printf("dbg_full_cache_inv_cnt          = %u\n", BPM_HW_POOL_STATS_GET(dbg_full_cache_inv_cnt));
    printf("dbg_part_cache_inv_cnt          = %u\n", BPM_HW_POOL_STATS_GET(dbg_part_cache_inv_cnt));
#endif /* CC_BPM_SKB_POOL_DBG_STATS */
    printf("skb_hwbuf_attach_cnt            = %u\n", BPM_HW_POOL_STATS_GET(skb_hwbuf_attach_cnt));
    printf("skb_hwbuf_free_cnt              = %u\n", BPM_HW_POOL_STATS_GET(skb_hwbuf_free_cnt));
#if defined(CC_DBG_BPMSKB_PRISTINE)
    printf("pristine_chk_fail_cnt           = %u\n", BPM_HW_POOL_STATS_GET(skb_pristine_chk_fail_cnt));
#endif
    printf("\n-------------------------------------------------------------\n");
#else
	(void)pstatus;
#endif
}
#endif

#define BPM_SW_POOL_STATS_GET(u32)       (pstatus->stats.sw_pool_stats.u32)
#define BPM_SW_POOL_WM_GET(u32)       (pstatus->stats.sw_pool_stats.wm.u32)
#define BPM_SW_POOL_CFG_GET(u32)         (pstatus->cfg.sw_pool_cfg.u32)
void print_sw_pool_info(bpm_status_t *pstatus)
{
#if defined(BPMCTL_SW_STATS)
    {
        printf("BCM_MAX_PKT_LEN                  =%u\n",BPM_SW_POOL_CFG_GET(bcm_max_pkt_len));
        printf("BPM_BUF_SIZE                     =%u\n",BPM_SW_POOL_CFG_GET(bpm_buf_size));
    }
    if (BPM_SW_POOL_CFG_GET(mode) == MODE_DYNAMIC) {
        printf("\n------------------ BPM SW Pool Config : Dynamic ----------------\n");
        printf("bpm_max_buf_count                = %u\n",BPM_SW_POOL_CFG_GET(bpm_max_buf_count));
        printf("bpm_initial_buf_count            = %u\n",BPM_SW_POOL_CFG_GET(bpm_initial_buf_count));
        printf("bpm_buf_avail_lower_th           = %u\n",BPM_SW_POOL_CFG_GET(bpm_buf_avail_lower_th));
        printf("bpm_buf_expand_step_size         = %u\n",BPM_SW_POOL_CFG_GET(bpm_buf_expand_step_size));
        printf("bpm_buf_shrink_step_size         = %u\n",BPM_SW_POOL_CFG_GET(bpm_buf_shrink_step_size));
        printf("bpm_buf_expn_pool_fast_shrink_th = %u\n",BPM_SW_POOL_CFG_GET(bpm_buf_expn_pool_fast_shrink_th));
        printf("bpm_max_skb_count                = %u\n",BPM_SW_POOL_CFG_GET(bpm_max_skb_count));
        printf("bpm_initial_skb_count            = %u\n",BPM_SW_POOL_CFG_GET(bpm_initial_skb_count));
        printf("bpm_skb_avail_lower_th           = %u\n",BPM_SW_POOL_CFG_GET(bpm_skb_avail_lower_th));
        printf("bpm_skb_expand_step_size         = %u\n",BPM_SW_POOL_CFG_GET(bpm_skb_expand_step_size));
        printf("bpm_skb_shrink_step_size         = %u\n",BPM_SW_POOL_CFG_GET(bpm_skb_shrink_step_size));
        printf("bpm_soak_timer_duration          = %u\n",BPM_SW_POOL_CFG_GET(bpm_soak_timer_duration));
        printf("\n");
    }
    else {
        printf("\n------------------- BPM SW Pool Config : Static -----------------\n");
        printf("Memory Percent              = %u\n",BPM_SW_POOL_CFG_GET(bpm_mem_max_prcnt));
        printf("bpm_max_buf_count           = %u\n",BPM_SW_POOL_CFG_GET(bpm_max_buf_count));
    }
    printf("\n----------------------- BPM SW Buffer Pool Status --------------------------\n");
    printf("base pool tot_buf       = %u\n", BPM_SW_POOL_STATS_GET(buf_top_idx));
    printf("cur                     = %u\n", BPM_SW_POOL_STATS_GET(buf_cur_idx));
    printf("exp pool tot_buf        = %u\n", BPM_SW_POOL_STATS_GET(exp_buf_top_idx));
    printf("exp pool cur            = %u\n", BPM_SW_POOL_STATS_GET(exp_buf_cur_idx));
    printf("avail                   = %u\n", BPM_SW_POOL_STATS_GET(buf_avail_cnt));
    printf("no_buf_err              = %u\n", BPM_SW_POOL_STATS_GET(buf_fail_cnt));
    printf("cum_alloc               = %u\n", BPM_SW_POOL_STATS_GET(buf_alloc_cnt));
    printf("cum_free                = %u\n", BPM_SW_POOL_STATS_GET(buf_free_cnt));
    printf("exp cum_alloc           = %u\n", BPM_SW_POOL_STATS_GET(exp_buf_alloc_cnt));
    printf("exp cum_free            = %u\n", BPM_SW_POOL_STATS_GET(exp_buf_free_cnt));
    printf("min_availability        = %u\n", BPM_SW_POOL_STATS_GET(min_avail_cnt));
    printf("max_inuse_watermark     = %u\n", BPM_SW_POOL_WM_GET(max_inuse_buf_wm));
    if (BPM_SW_POOL_CFG_GET(mode) == MODE_DYNAMIC) {
        printf("max_watermark           = %u\n", BPM_SW_POOL_WM_GET(max_buf_wm));
        printf("buf_expansion_count     = %u\n", BPM_SW_POOL_STATS_GET(buf_expand_cnt));
        printf("buf_shrink_count        = %u\n", BPM_SW_POOL_STATS_GET(buf_shrink_cnt));
        printf("buf_exp_fail_count      = %u\n", BPM_SW_POOL_STATS_GET(buf_exp_fail_cnt));
        printf("buf_inthr_alloc_count   = %u\n", BPM_SW_POOL_STATS_GET(buf_inthr_alloc_cnt));
        printf("skb_inthr_alloc_count   = %u\n", BPM_SW_POOL_STATS_GET(skb_inthr_alloc_cnt));
    }
#if defined(CC_DBG_BPMBUF_PRISTINE)
    printf("pristine_chk_fail_cnt   = %u\n", BPM_SW_POOL_STATS_GET(buf_pristine_chk_fail_cnt));
#endif

    printf("\n-------------------- BPM SW SKB Pool Status -----------------------\n");
    printf("skb_avail                       = %u\n", BPM_SW_POOL_STATS_GET(skb_avail));
    printf("skb_total                       = %u\n", BPM_SW_POOL_STATS_GET(skb_total));
    printf("skb_bound                       = %u\n", BPM_SW_POOL_STATS_GET(skb_bound));
    printf("min_skb_avail_cnt               = %u\n", BPM_SW_POOL_WM_GET(min_skb_avail_cnt));
    printf("max_skb_wm                      = %u\n", BPM_SW_POOL_WM_GET(max_skb_wm));
    printf("max_inuse_skb_wm                = %u\n", BPM_SW_POOL_WM_GET(max_inuse_skb_wm));
    printf("skb_alloc_cnt                   = %u\n", BPM_SW_POOL_STATS_GET(skb_alloc_cnt));
    printf("skb_mult_alloc_cnt              = %u\n", BPM_SW_POOL_STATS_GET(skb_mult_alloc_cnt));
    printf("skb_bpm_alloc_cnt               = %u\n", BPM_SW_POOL_STATS_GET(skb_bpm_alloc_cnt));
    printf("skb_free_cnt                    = %u\n", BPM_SW_POOL_STATS_GET(skb_free_cnt));
    printf("skb_fast_free_cnt               = %u\n", BPM_SW_POOL_STATS_GET(skb_fast_free_cnt));
    printf("skb_fail_cnt                    = %u\n", BPM_SW_POOL_STATS_GET(skb_fail_cnt));
    printf("skb_grow_cnt                    = %u\n", BPM_SW_POOL_STATS_GET(skb_grow_cnt));
    printf("skb_shrink_cnt                  = %u\n", BPM_SW_POOL_STATS_GET(skb_shrink_cnt));
#if defined(CC_BPM_SKB_POOL_DBG_STATS)
    printf("dbg_skb_hdr_reset_cnt           = %u\n", BPM_SW_POOL_STATS_GET(dbg_skb_hdr_reset_cnt));
    printf("dbg_shinfo_reset_cnt            = %u\n", BPM_SW_POOL_STATS_GET(dbg_shinfo_reset_cnt));
    printf("dbg_full_cache_inv_cnt          = %u\n", BPM_SW_POOL_STATS_GET(dbg_full_cache_inv_cnt));
    printf("dbg_part_cache_inv_cnt          = %u\n", BPM_SW_POOL_STATS_GET(dbg_part_cache_inv_cnt));
#endif /* CC_BPM_SKB_POOL_DBG_STATS */
    printf("skb_hwbuf_attach_cnt            = %u\n", BPM_SW_POOL_STATS_GET(skb_hwbuf_attach_cnt));
    printf("skb_hwbuf_free_cnt              = %u\n", BPM_SW_POOL_STATS_GET(skb_hwbuf_free_cnt));
#if defined(CC_DBG_BPMSKB_PRISTINE)
    printf("pristine_chk_fail_cnt           = %u\n", BPM_SW_POOL_STATS_GET(skb_pristine_chk_fail_cnt));
#endif
    printf("\n-------------------------------------------------------------\n");
#else
	(void)pstatus;
#endif
}

int bcm_bpmctl_get_stats_cor( void )
{
	int err = 0;
	bpmctl_data_t ifdata;
	bpmctl_data_t *bpm = &ifdata;
	bpmctl_cor_t stats_cor;
	memset(&stats_cor, 0, sizeof(bpmctl_cor_t));
	bpm->ioctl_data = &stats_cor;
	bpm->subsys = BPMCTL_SUBSYS_STATUS;
	bpm->op = BPMCTL_OP_GET_COR;
	err = bpmctl_ioctl(BPMCTL_IOCTL_SYS, (void *) bpm);
    if (err == BPMCTL_ERROR)
        fprintf(stderr, "ioctl command return error %d!\n", err);
    else {
#if defined(BPMCTL_HW_STATS)
		printf("HW pool stats COR:%d\n",stats_cor.hw_pool_stat_cor);
#endif
#if defined(BPMCTL_SW_STATS)
		printf("SW pool stats COR:%d\n",stats_cor.sw_pool_stat_cor);
#endif
	}
    return err;
}

int bcm_bpmctl_set_stats_cor( int enable )
{
	int err = 0;
	bpmctl_data_t ifdata;
	bpmctl_data_t *bpm = &ifdata;
	bpmctl_cor_t stats_cor;
	bpm->ioctl_data = &stats_cor;
	bpm->subsys = BPMCTL_SUBSYS_STATUS;
	bpm->op = BPMCTL_OP_SET_COR;
	stats_cor.hw_pool_stat_cor = enable;
	stats_cor.sw_pool_stat_cor = enable;
	err = bpmctl_ioctl(BPMCTL_IOCTL_SYS, (void *) bpm);
    if (err == BPMCTL_ERROR)
        fprintf(stderr, "ioctl command return error %d!\n", err);
    else {
#if defined(BPMCTL_HW_STATS)
		printf("HW pool stats COR set to :%d\n",stats_cor.hw_pool_stat_cor);
#endif
#if defined(BPMCTL_SW_STATS)
		printf("SW pool stats COR set to :%d\n",stats_cor.sw_pool_stat_cor);
#endif
	}
    return err;
}

int bcm_bpmctl_dump_status( int reset )
{
    int err = 0;
    bpmctl_data_t ifdata;
    bpmctl_data_t *bpm = &ifdata;
    bpm->ioctl_data = (void *)calloc(1, sizeof(bpm_status_t));

    if (bpm->ioctl_data == NULL)
    {
        fprintf(stderr, "Failed to allocate memory for status information \n");
        goto out;
    }
    bpm->subsys = BPMCTL_SUBSYS_STATUS;
    if ( reset )
        bpm->op = BPMCTL_OP_RESET;
    else
        bpm->op = BPMCTL_OP_DUMP;
    err = bpmctl_ioctl(BPMCTL_IOCTL_SYS, (void *) bpm);
    if (err == BPMCTL_ERROR)
        fprintf(stderr, "ioctl command return error %d!\n", err);
    else {
        /* Print configuration information */
        print_hw_pool_info((bpm_status_t *)bpm->ioctl_data);
        print_sw_pool_info((bpm_status_t *)bpm->ioctl_data);
    }
    free(bpm->ioctl_data);

out:
    return err;
}

int bcm_bpmctl_drop_dyn_buffers( void )
{
    int err = 0;
    bpmctl_data_t ifdata;
    bpmctl_data_t *bpm = &ifdata;

    bpm->subsys = BPMCTL_SUBSYS_BUFFERS;
    bpm->op = BPMCTL_OP_DROP_DYNBUF;
    if ((err = bpmctl_ioctl(BPMCTL_IOCTL_SYS, (void *) bpm))) {
        if (err == BPMCTL_ERROR)
            fprintf(stderr, "ioctl command return error %d!\n", err);
    }
    return err;
}

int bcm_bpmctl_dump_thresh( void )
{
    int err = 0;
    bpmctl_data_t ifdata;
    bpmctl_data_t *bpm = &ifdata;

    bpm->subsys = BPMCTL_SUBSYS_THRESH;
    bpm->op = BPMCTL_OP_DUMP;
    if ((err = bpmctl_ioctl(BPMCTL_IOCTL_SYS, (void *) bpm))) {
        if (err == BPMCTL_ERROR)
            fprintf(stderr, "ioctl command return error %d!\n", err);
        goto out;
    }

out:
    return err;
}


int bcm_bpmctl_dump_buffers( void )
{
    int err = 0;
    bpmctl_data_t ifdata;
    bpmctl_data_t *bpm = &ifdata;

    bpm->subsys = BPMCTL_SUBSYS_BUFFERS;
    bpm->op = BPMCTL_OP_DUMP;
    if ((err = bpmctl_ioctl(BPMCTL_IOCTL_SYS, (void *) bpm))) {
        if (err == BPMCTL_ERROR)
            fprintf(stderr, "ioctl command return error %d!\n", err);
        goto out;
    }

out:
    return err;
}


#if defined(BPM_TRACK)
int bcm_bpmctl_track( bpmctl_track_t * trk )
{
    int err = 0;
    bpmctl_data_t ifdata;
    bpmctl_data_t *bpm = &ifdata;

    bpm->subsys = BPMCTL_SUBSYS_TRACK;
    bpm->op = BPMCTL_OP_DUMP;
    memcpy(&bpm->track, trk, sizeof(bpmctl_track_t));
    if ((err = bpmctl_ioctl(BPMCTL_IOCTL_SYS, (void *) bpm))) {
        if (err == BPMCTL_ERROR)
            fprintf(stderr, "ioctl command return error %d!\n", err);
        goto out;
    }

out:
    return err;
}
#endif

int bcm_bpmctl_dump_skbuffs( void )
{
    int err = 0;
    bpmctl_data_t ifdata;
    bpmctl_data_t *bpm = &ifdata;

    bpm->subsys = BPMCTL_SUBSYS_SKBUFFS;
    bpm->op = BPMCTL_OP_DUMP;
    if ((err = bpmctl_ioctl(BPMCTL_IOCTL_SYS, (void *) bpm))) {
        if (err == BPMCTL_ERROR)
            fprintf(stderr, "ioctl command return error %d!\n", err);
        goto out;
    }

out:
    return err;
}

int bcm_bpmctl_run_ut( bpmctl_ut_t *ut )
{
    int err = 0;
    bpmctl_data_t ifdata;
    bpmctl_data_t *bpm = &ifdata;

    bpm->subsys = BPMCTL_SUBSYS_UT;
    bpm->op = BPMCTL_OP_DUMP;
    memcpy(&bpm->ut, ut, sizeof(bpmctl_ut_t));
    if ((err = bpmctl_ioctl(BPMCTL_IOCTL_SYS, (void *) bpm))) {
        if (err == BPMCTL_ERROR)
            fprintf(stderr, "ioctl command return error %d!\n", err);
        goto out;
    }

out:
    return err;
}

