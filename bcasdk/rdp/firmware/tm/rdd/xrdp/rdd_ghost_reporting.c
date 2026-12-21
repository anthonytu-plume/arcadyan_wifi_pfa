/*
* <:copyright-BRCM:2014:proprietary:standard
* 
*    Copyright (c) 2014 Broadcom 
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
*/


#include "rdd_ghost_reporting.h"
#include "rdd_runner_proj_defs.h"
#include "rdp_drv_rnr.h"
#include "XRDP_AG.h"
#if (CHIP_VER >= RDP_GEN_100)
#include "rdp_drv_olt_cpe_compat.h"
#ifdef SIMULATION_BUILD
#include "sim_support.h"
#endif
#endif

#if (CHIP_VER < RDP_GEN_100) && defined(XRDP_PI2)
extern uint16_t rdd_get_bbh_queue_from_qm_queue(uint16_t qm_queue_index);
#endif

#if !(defined(EPON) || defined(CONFIG_GPON_UFC))
/* no PON MAC: there is no ghost / DBR reporting task and no REPORTING tables.
 * The API stays so that the common rdpa code links. */
bdmf_error_t rdd_ghost_reporting_timer_set(void)
{
    return BDMF_ERR_OK;
}

bdmf_error_t rdd_ghost_reporting_mapping_queue_to_wan_channel(uint8_t queue_id, uint8_t wan_channel, bdmf_boolean enable)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

void rdd_ghost_reporting_mac_type_init(uint8_t mac_type)
{
}

void rdd_ghost_reporting_set_disable(bdmf_boolean disable)
{
}

bdmf_error_t rdd_ghost_reporting_ctr_get(uint8_t wan_channel, uint32_t *report)
{
    return BDMF_ERR_NOT_SUPPORTED;
}
#else
bdmf_error_t rdd_ghost_reporting_timer_set(void)
{
    GHOST_REPORTING_GLOBAL_CFG_STRUCT *entry;
    bdmf_error_t rc = BDMF_ERR_OK;

    RDD_BTRACE("\n");

    entry = RDD_GHOST_REPORTING_GLOBAL_CFG_PTR(get_runner_idx(reporting_runner_image));

    RDD_GHOST_REPORTING_GLOBAL_CFG_ENTRY_TIMER_INTERVAL_WRITE(GHOST_REPORTING_TIMER_INTERVAL, entry);

    /* enable ghost reporting task */
    rdd_ghost_reporting_set_disable(0);

    /* Make sure the timer configured before the cpu weakeup */
    WMB();

#if (CHIP_VER >= RDP_GEN_100) && defined(SIMULATION_BUILD)
    uint8_t *wakeup_tasks = ((uint8_t *)GET_SHMEM_REGION("WAKEUP_TASKS"));
    if (wakeup_tasks)
        wakeup_tasks[(get_runner_idx(reporting_runner_image) * 16) + REPORTING_THREAD_NUMBER] = 1;
#endif

    rc = ag_drv_rnr_regs_cfg_cpu_wakeup_set(get_runner_idx(reporting_runner_image), REPORTING_THREAD_NUMBER);

    return rc;
}

bdmf_error_t rdd_ghost_reporting_mapping_queue_to_wan_channel(uint8_t queue_id, uint8_t wan_channel, bdmf_boolean enable)
{
    REPORTING_QUEUE_COUNTER_STRUCT *entry;
    uint16_t counter_ptr;
    BYTES_2_STRUCT *bit_vector_ptr;
    uint16_t queue_vector;

    RDD_BTRACE("queue_id = %d, wan_channel = %d\n", queue_id, wan_channel);

    if ((queue_id >= RDD_REPORTING_QUEUE_DESCRIPTOR_TABLE_SIZE) ||
        (wan_channel >= RDD_REPORTING_COUNTER_TABLE_SIZE))
    {
        return BDMF_ERR_PARM;
    }

    /* firmware will read 2 bytes at once, and check bitmask of these 16 bits. Because of endianess issue,
     * host side has to perform bitmask operation on 2 bytes value as well */
    bit_vector_ptr = (BYTES_2_STRUCT *)RDD_QUEUE_TO_REPORT_BIT_VECTOR_PTR(get_runner_idx(reporting_runner_image));
    bit_vector_ptr += queue_id >> 4;
    RDD_BYTES_2_BITS_READ(queue_vector, bit_vector_ptr);

#if defined(BCM_PON_XRDP)
    if ((wan_channel == BBH_QUEUE_WAN_1_ENTRY_ID) || !enable)
#else
    /* For DSL_XRDP, channel range has been checked. And wan_channel value has been
     * adjusted to 0 based. */
    if (!enable)
#endif
    {
        queue_vector &= ~(1 << (queue_id & 0xf));
        RDD_BYTES_2_BITS_WRITE(queue_vector, bit_vector_ptr);

        return BDMF_ERR_OK;
    }

    queue_vector |= 1 << (queue_id & 0xf);
    RDD_BYTES_2_BITS_WRITE(queue_vector, bit_vector_ptr);

    entry = ((REPORTING_QUEUE_COUNTER_STRUCT *)RDD_REPORTING_QUEUE_COUNTER_TABLE_PTR(get_runner_idx(reporting_runner_image))) + queue_id;
    counter_ptr = REPORTING_COUNTER_ADDRESS + (wan_channel * sizeof(BYTES_4_STRUCT));
    RDD_REPORTING_QUEUE_COUNTER_COUNTER_PTR_WRITE(counter_ptr, entry);

    return BDMF_ERR_OK;
}

void rdd_ghost_reporting_mac_type_init(uint8_t mac_type)
{
    GHOST_REPORTING_GLOBAL_CFG_STRUCT *entry;

    RDD_BTRACE("mac_type = %d\n", mac_type);

    entry = RDD_GHOST_REPORTING_GLOBAL_CFG_PTR(get_runner_idx(reporting_runner_image));
#if (CHIP_VER >= RDP_GEN_60) 
    RDD_GHOST_REPORTING_GLOBAL_CFG_ENTRY_MAC_TYPE_WRITE(mac_type, entry);
#else
    int gr_mac_type = (mac_type == MAC_TYPE_XEPON_AE) ? (MAC_TYPE_XEPON) : (mac_type);
    RDD_GHOST_REPORTING_GLOBAL_CFG_ENTRY_ACTIVE_ETHERNET_WRITE(mac_type == MAC_TYPE_XEPON_AE, entry);
    RDD_GHOST_REPORTING_GLOBAL_CFG_ENTRY_MAC_TYPE_WRITE(gr_mac_type, entry);
#endif
}

void rdd_ghost_reporting_last_queue_init(uint8_t last_queue)
{
    GHOST_REPORTING_GLOBAL_CFG_STRUCT *entry;

    RDD_BTRACE("last_queue = %d\n", last_queue);

    entry = RDD_GHOST_REPORTING_GLOBAL_CFG_PTR(get_runner_idx(reporting_runner_image));
    RDD_GHOST_REPORTING_GLOBAL_CFG_ENTRY_LAST_QUEUE_WRITE(last_queue, entry);
}

void rdd_ghost_reporting_set_disable(bdmf_boolean disable)
{
    GHOST_REPORTING_GLOBAL_CFG_STRUCT *entry;

    RDD_BTRACE("disable = %d\n", disable);

    entry = RDD_GHOST_REPORTING_GLOBAL_CFG_PTR(get_runner_idx(reporting_runner_image));
    RDD_GHOST_REPORTING_GLOBAL_CFG_ENTRY_DISABLE_WRITE(disable, entry);
}

/* RDD debug function */
bdmf_error_t rdd_ghost_reporting_ctr_get(uint8_t wan_channel, uint32_t *report)
{
    BYTES_4_STRUCT *entry;

    RDD_BTRACE("wan_channel = %d, report = %px\n", wan_channel, report);

    if ((wan_channel >= RDD_REPORTING_COUNTER_TABLE_SIZE) ||
        (report == NULL))
    {
        return BDMF_ERR_PARM;
    }

    entry = (BYTES_4_STRUCT *)RDD_REPORTING_COUNTER_TABLE_PTR(get_runner_idx(reporting_runner_image)) + wan_channel;
    RDD_BYTES_4_BITS_READ(*report, entry);

    return BDMF_ERR_OK;
}

#if (CHIP_VER < RDP_GEN_100) && defined(XRDP_PI2)
void pi2_pon_stash_flush(uint16_t queue_index, uint16_t stash_index)
{
    CHANNEL_STASH_LEFTOVER_ENTRY_STRUCT *stash_leftover_entry;
    uint32_t channel_index, qm_queue_index;
    uint32_t stash_value;

    /* Wait at least one ghost report cycle to avoid race with FW */
    bdmf_usleep(2 * GHOST_REPORTING_TIMER_INTERVAL_IN_USEC);

    /* Check if there are queue bytes to flush */
    /* Note: In 68375 xEPON the stash will always be 0, since negative ghost reports are supported */
    RDD_BYTES_4_BITS_READ(stash_value, (((BYTES_4_STRUCT *)RDD_PON_TM_STASH_TABLE_PTR(get_runner_idx(us_tm_runner_image))) + stash_index));
    if (stash_value == 0)
    {
        /* All is good - nothing to flush */
        return;
    }

    /* Clear the queue stash and set the channel stash */
    RDD_BYTES_4_BITS_WRITE(0, (((BYTES_4_STRUCT *)RDD_PON_TM_STASH_TABLE_PTR(get_runner_idx(us_tm_runner_image))) + stash_index));
    qm_queue_index = queue_index; /* In US queue_index == qm_queue_index */
    channel_index = rdd_get_bbh_queue_from_qm_queue(qm_queue_index);
    stash_leftover_entry = (CHANNEL_STASH_LEFTOVER_ENTRY_STRUCT *)RDD_CHANNEL_STASH_LEFTOVER_TABLE_PTR(get_runner_idx(us_tm_runner_image));
    RDD_CHANNEL_STASH_LEFTOVER_ENTRY_CHANNEL_INDEX_WRITE(channel_index, stash_leftover_entry);

    /* Writing a non-zero channel leftover value triggers the mechanism so do it last and more than one ghost report cycles */
    RDD_CHANNEL_STASH_LEFTOVER_ENTRY_LEFTOVER_WRITE(stash_value, stash_leftover_entry);

    /* Sanity check*/
    bdmf_usleep(2 * GHOST_REPORTING_TIMER_INTERVAL_IN_USEC);
    RDD_CHANNEL_STASH_LEFTOVER_ENTRY_LEFTOVER_READ(stash_value, stash_leftover_entry);
    if (stash_value != 0)
    {
        /* This is a bug */
        BDMF_TRACE_ERR("%d unaccounted bytes on channel %d\n", stash_value, channel_index);
    }
}
#endif
#endif /* no PON MAC */
