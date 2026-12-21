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


#include "rdd_cpu_rx.h"
#include "rdp_drv_rnr.h"
#include "rdp_drv_proj_cntr.h"
#include "rdpa_cpu.h"
#include "data_path_init.h"
#include "XRDP_AG.h"

#ifndef RDP_SIM
#define FEED_RING_INTERRUPT_THRESHOLD    0x2000
#else
#define FEED_RING_INTERRUPT_THRESHOLD    0x200
#endif
#define RECYCLE_RING_INTERRUPT_THRESHOLD 256

/* Recycle Interrupt coalescing will be triggered every 
   (RECYCLE_RING_INTERRUPT_COALESCING_TIMER_DEFAULT_VALUE*RECYCLE_RING_INTERRUPT_COALESCING_FACTOR_DEFAULT_VALUE) us */
#define RECYCLE_RING_INTERRUPT_COALESCING_TIMER_DEFAULT_VALUE  500
#define RECYCLE_RING_INTERRUPT_COALESCING_FACTOR_DEFAULT_VALUE  5

extern uintptr_t xrdp_virt2phys(const ru_block_rec *ru_block, uint8_t addr_idx);

#if defined(CONFIG_RNR_RSS)
static void rdd_rss_init(void);
#endif

static uint32_t accumulative_cpu_rx_meter[RDPA_CPU_MAX_METERS] = {};

void rdd_cpu_rx_meter_clean_stat(bdmf_index index)
{
    accumulative_cpu_rx_meter[index] = 0;
}


void rdd_cpu_if_init(void)
{
    uint32_t hi, lo, core_index;

    uintptr_t addr = rdd_get_cpu_intc_addr(cpu_rx_runner_image);

    GET_ADDR_HIGH_LOW(hi, lo, addr);

    RDD_DDR_ADDRESS_HIGH_WRITE_G(hi, RDD_CPU_RX_INTERRUPT_ID_DDR_ADDR_ADDRESS_ARR, 0);
    RDD_DDR_ADDRESS_LOW_WRITE_G(lo, RDD_CPU_RX_INTERRUPT_ID_DDR_ADDR_ADDRESS_ARR, 0);

    RDD_DDR_ADDRESS_HIGH_WRITE_G(hi, RDD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_ADDRESS_ARR, 0);
    RDD_DDR_ADDRESS_LOW_WRITE_G(lo, RDD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_ADDRESS_ARR, 0);

#if !defined(CPU_METER_BY_POLICER)
    memset(&accumulative_cpu_rx_meter[0], 0, RDD_CPU_RX_METER_TABLE_SIZE * sizeof(uint32_t));
#endif

    for (core_index = 0; core_index < NUM_OF_RUNNER_CORES; core_index++)
    {
        if (RDD_CPU_RECYCLE_SRAM_PD_FIFO_ADDRESS_ARR[core_index] != INVALID_TABLE_ADDRESS)
        {
            RDD_BYTES_2_BITS_WRITE((uint16_t)(RDD_CPU_RECYCLE_SRAM_PD_FIFO_ADDRESS_ARR[core_index]),
                RDD_CPU_RECYCLE_NEXT_PTR_TABLE_PTR(core_index));
        }
    }

#if defined(CONFIG_BCM_RUNNER_FRAG_GATHER) && !defined(CONFIG_RUNNER_CPU_TX_FRAG_GATHER)
#error "FRAG GATHER not supported by runner"
#endif
    
#if defined(CONFIG_RUNNER_CPU_TX_FRAG_GATHER) && !defined(RDP_SIM)
#if (RUNNER_MAX_SG_DESC < (RDPA_CPU_TX_RING_HIGH_PRIO_SIZE + RDPA_CPU_TX_RING_LOW_PRIO_SIZE))
#error "WARNING: RUNNER_MAX_SG_DESC less than cpu_tx_ring high + low queue size"
#endif

    bdmf_sg_desc_pool_create(RUNNER_MAX_SG_DESC);
#endif    

#if defined(CONFIG_RNR_RSS)
    rdd_rss_init();
#endif
}

struct feed_reservation
{
    uint16_t control_traffic_rsv;
    uint16_t high_tc_except_rsv;
    uint16_t except_rsv;
};

#if defined(CONFIG_RNR_FEED_RING)
/* minimum reservation of feed ring buffers per TC for forward and exception packets 
   Reserve:
         5% - for control traffic (OAM/MPCP/PLOAM/OMCI)
        10% - for high TC exception traffic (TC >= TC_thr)
         5% - for all other exception traffic
*/
static void calc_feed_reservation(uint32_t number_of_entries, struct feed_reservation *rsv)
{
    rsv->control_traffic_rsv = (number_of_entries * 5) / 100;
    rsv->high_tc_except_rsv = (number_of_entries * 10) / 100;
    rsv->except_rsv = (number_of_entries * 5) / 100;        
}

uint16_t total_feed_reservation(uint32_t number_of_entries)
{
    struct feed_reservation rsv;
    calc_feed_reservation(number_of_entries, &rsv);
    return rsv.control_traffic_rsv + rsv.high_tc_except_rsv + rsv.except_rsv;
}
#endif

int rdd_ring_init(uint32_t ring_id, uint8_t type, bdmf_phys_addr_t phys_ring_address, uint32_t number_of_entries,
    uint32_t size_of_entry, uint32_t irq, uint32_t write_idx_init_val, bdmf_phys_addr_t phys_ring_index_addr,
    uint8_t high_prio_tc_thr)
{
    uint32_t addr_lo, addr_hi;
    int rc = BDMF_ERR_OK;

    if ((type > CPU_IF_RDD_LAST) || (ring_id > RING_ID_LAST))
        return BDMF_ERR_PARM;

    RDD_BTRACE("ring_id = %d, phys_ring_address = 0x%lx, number_of_entries = %d, size_of_entry = %d, irq = %d, write_idx_init_val = %d (not in use, "
        "ring_id used instead)\n",
        ring_id, (uintptr_t)phys_ring_address, number_of_entries, size_of_entry, irq, write_idx_init_val);

    if (type == CPU_IF_RDD_DATA)
    {
        RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE_G(0, RDD_CPU_RING_DESCRIPTORS_TABLE_ADDRESS_ARR, ring_id);
        RDD_CPU_RING_DESCRIPTOR_WRITE_IDX_WRITE_G(0, RDD_CPU_RING_DESCRIPTORS_TABLE_ADDRESS_ARR, ring_id);
        RDD_CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_WRITE_G(size_of_entry, RDD_CPU_RING_DESCRIPTORS_TABLE_ADDRESS_ARR, ring_id);
        RDD_CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_WRITE_G((number_of_entries + 31) >> CPU_RING_SIZE_32_RESOLUTION, RDD_CPU_RING_DESCRIPTORS_TABLE_ADDRESS_ARR,
            ring_id);
        RDD_CPU_RING_DESCRIPTOR_INTERRUPT_ID_WRITE_G(irq, RDD_CPU_RING_DESCRIPTORS_TABLE_ADDRESS_ARR, ring_id);

        GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_ring_address);
        RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_LOW_WRITE_G(addr_lo, RDD_CPU_RING_DESCRIPTORS_TABLE_ADDRESS_ARR, ring_id);
        RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_WRITE_G(addr_hi, RDD_CPU_RING_DESCRIPTORS_TABLE_ADDRESS_ARR, ring_id);                
    }
    else if (type == CPU_IF_RDD_RECYCLE)
    {
        CPU_RING_DESCRIPTOR_STRUCT *entry = get_recycle_ring_entry(ring_id);
        CPU_RECYCLE_RING_INDEX_DDR_ADDR_TABLE_STRUCT *index_addr;
        uint8_t  recycle_rnr_idx = get_runner_idx(cpu_tx_runner_image);

        RDD_CPU_RING_DESCRIPTOR_WRITE_IDX_WRITE(0, entry);
        RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE(0, entry);

        /* XXX: change to size_of_entry when sw is fixed */
        RDD_CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_WRITE(8, entry);
        RDD_CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_WRITE((number_of_entries + 31) >> CPU_RING_SIZE_32_RESOLUTION, entry);
        RDD_CPU_RING_DESCRIPTOR_INTERRUPT_ID_WRITE(irq, entry);

        GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_ring_address);
        RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_LOW_WRITE(addr_lo, entry);
        RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_WRITE(addr_hi, entry);

        /* Update write index address */
        GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_ring_index_addr);
#if defined(CONFIG_RNR_FEED_RING)
        if (ring_id == FEED_RCYCLE_RING_ID)
            recycle_rnr_idx = get_runner_idx(cpu_rx_runner_image);
#endif
#if defined(CONFIG_CPU_TX_MCORE)
        if (ring_id == TX_RCYCLE_MCORE_RING_ID)
            recycle_rnr_idx = get_runner_idx(cpu_tx_mcore_runner_image);
#endif
        index_addr = RDD_CPU_RECYCLE_RING_INDEX_DDR_ADDR_TABLE_PTR(recycle_rnr_idx);
        RDD_DDR_ADDRESS_HIGH_WRITE(addr_hi, index_addr);
        RDD_DDR_ADDRESS_LOW_WRITE(addr_lo, index_addr);

        /* Update recycle coalescing thresholds. Same to all cores, can afford WRITE_G */
        RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY_MAX_SIZE_WRITE_G(RECYCLE_RING_INTERRUPT_THRESHOLD,
            RDD_CPU_RECYCLE_RING_INTERRUPT_COUNTER_TABLE_ADDRESS_ARR, 0);

#if !defined(RDP_UFC)        
        RDD_CPU_INTERRUPT_COALESCING_ENTRY_TIMER_PERIOD_WRITE_G(RECYCLE_RING_INTERRUPT_COALESCING_TIMER_DEFAULT_VALUE,
            RDD_CPU_RECYCLE_INTERRUPT_COALESCING_TABLE_ADDRESS_ARR, 0);
        RDD_CPU_INTERRUPT_COALESCING_ENTRY_RECYCLE_TIMER_FACTOR_WRITE_G(RECYCLE_RING_INTERRUPT_COALESCING_FACTOR_DEFAULT_VALUE,
            RDD_CPU_RECYCLE_INTERRUPT_COALESCING_TABLE_ADDRESS_ARR, 0);       

        WMB();
        /* After running slow-path performance tests decided not to do coalescing when recycling buffers from feed. Even
         * if will open it in future, in current implementation same coalescing task serves both data and recycle
         * queues, and for RX it is opened as part of data queues configuration. Should reconsider to use different
         * coalescing tasks data and recycle queues */
        if (ring_id == TX_RCYCLE_RING_ID)
        {
            rc = ag_drv_rnr_regs_cfg_cpu_wakeup_set(get_runner_idx(cpu_tx_runner_image),
                RECYCLE_INTERRUPT_COALESCING_THREAD_NUMBER);
        }
#else
        {            
            GENERAL_TIMER_ENTRY_STRUCT *timer_addr;
            uint16_t action_vector;
            uint8_t  recycle_timer_task_id = CPU_TX_TIMER_TASK;

#if defined(CONFIG_CPU_TX_MCORE)
            if (ring_id == TX_RCYCLE_MCORE_RING_ID)
                recycle_timer_task_id = CPU_TX_MCORE_TIMER_TASK;
#endif

            /* add recycle coalescing task to general timer */
            /* After running slow-path performance tests decided not to do coalescing when recycling buffers from feed.  */
            timer_addr = ((GENERAL_TIMER_ENTRY_STRUCT *)(RDD_GENERAL_TIMER_PTR(recycle_rnr_idx)) + TIMER_ACTION_RECYCLE_COALESCING);

            RDD_GENERAL_TIMER_ENTRY_TIMEOUT_WRITE(
                (RECYCLE_RING_INTERRUPT_COALESCING_TIMER_DEFAULT_VALUE*RECYCLE_RING_INTERRUPT_COALESCING_FACTOR_DEFAULT_VALUE)/GENERAL_TIMER_PERIODICITY, timer_addr);
            RDD_GENERAL_TIMER_ENTRY_COUNTER_WRITE(0, timer_addr);

            RDD_BYTES_2_BITS_READ(action_vector, RDD_GENERAL_TIMER_ACTION_VEC_PTR(recycle_rnr_idx));
            RDD_BYTES_2_BITS_WRITE(action_vector | (1 << TIMER_ACTION_RECYCLE_COALESCING), RDD_GENERAL_TIMER_ACTION_VEC_PTR(recycle_rnr_idx));

            WMB();            
            rc = ag_drv_rnr_regs_cfg_cpu_wakeup_set(recycle_rnr_idx, recycle_timer_task_id);            
        }
#endif
    }
#if defined(CONFIG_RNR_FEED_RING)
    else if (type == CPU_IF_RDD_FEED)
    {
        struct feed_reservation rsv;
        int i, exception;

        RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE_G(0, RDD_CPU_FEED_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, 0);
        RDD_CPU_RING_DESCRIPTOR_WRITE_IDX_WRITE_G(write_idx_init_val, RDD_CPU_FEED_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, 0);
        RDD_CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_WRITE_G(size_of_entry, RDD_CPU_FEED_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, 0);
        RDD_CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_WRITE_G((number_of_entries + 31) >> CPU_RING_SIZE_64_RESOLUTION,
        RDD_CPU_FEED_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, 0);
        RDD_CPU_RING_DESCRIPTOR_INTERRUPT_ID_WRITE_G(irq, RDD_CPU_FEED_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, 0);

        GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_ring_address);
        RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_LOW_WRITE_G(addr_lo, RDD_CPU_FEED_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, 0);
        RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_WRITE_G(addr_hi, RDD_CPU_FEED_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, 0);
        
        /* Update read index address */
        GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_ring_index_addr);
        RDD_DDR_ADDRESS_HIGH_WRITE_G(addr_hi, RDD_CPU_FEED_RING_INDEX_DDR_ADDR_TABLE_ADDRESS_ARR, 0);
        RDD_DDR_ADDRESS_LOW_WRITE_G(addr_lo, RDD_CPU_FEED_RING_INDEX_DDR_ADDR_TABLE_ADDRESS_ARR, 0);
        
        calc_feed_reservation(number_of_entries, &rsv);
        for (exception = 0; exception < 2; exception++)
        {
          for (i = 0; i < RDPA_CPU_TC_NUM; i++)
          {             
             /* highest TC = TC7 --- high_prio_tc_thr */
             if ((i >= high_prio_tc_thr) && (exception))
             {
                RDD_BYTES_2_BITS_WRITE_G(rsv.control_traffic_rsv, RDD_CPU_FEED_RING_RSV_TABLE_ADDRESS_ARR, (i + exception*RDPA_CPU_TC_NUM));
             }
             else if (exception)
             {
                RDD_BYTES_2_BITS_WRITE_G(rsv.control_traffic_rsv+rsv.high_tc_except_rsv, RDD_CPU_FEED_RING_RSV_TABLE_ADDRESS_ARR, (i + exception*RDPA_CPU_TC_NUM));
             }             
             else
             {
                RDD_BYTES_2_BITS_WRITE_G(rsv.control_traffic_rsv+rsv.high_tc_except_rsv+rsv.except_rsv, RDD_CPU_FEED_RING_RSV_TABLE_ADDRESS_ARR, (i + exception*RDPA_CPU_TC_NUM));
             }
          }
        }
    }
#endif
#if defined(CONFIG_CPU_TX_MCORE)
    else if (ring_id == TX_MCORE_RING_ID)
    {
        RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE_G(0, RDD_CPU_TX_MCORE_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, 0);
        RDD_CPU_RING_DESCRIPTOR_WRITE_IDX_WRITE_G(0, RDD_CPU_TX_MCORE_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, 0);
        RDD_CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_WRITE_G(size_of_entry, RDD_CPU_TX_MCORE_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, 0);
        /* we add 31 to get number of entries in modulo 32 */
        RDD_CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_WRITE_G((number_of_entries + 31) >> CPU_RING_SIZE_32_RESOLUTION, RDD_CPU_TX_MCORE_RING_DESCRIPTOR_TABLE_ADDRESS_ARR,
            0);
        RDD_CPU_RING_DESCRIPTOR_INTERRUPT_ID_WRITE_G(0, RDD_CPU_TX_MCORE_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, 0);

        GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_ring_address);
        RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_LOW_WRITE_G(addr_lo, RDD_CPU_TX_MCORE_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, 0);
        RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_WRITE_G(addr_hi, RDD_CPU_TX_MCORE_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, 0);
    }    
#endif
    else if (type == CPU_IF_RDD_CPU_TX)
    {
        int ring_indx;
        uint32_t *table_address;

        ring_indx = ring_id == TX_HIGH_PRIO_RING_ID ? 0 : 1; 
        table_address = RDD_CPU_TX_RING_DESCRIPTOR_TABLE_ADDRESS_ARR;

        RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE_G(0, table_address, ring_indx);
        RDD_CPU_RING_DESCRIPTOR_WRITE_IDX_WRITE_G(0, table_address, ring_indx);
        RDD_CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_WRITE_G(size_of_entry, table_address, ring_indx);
        /* we add 31 to get number of entries in modulo 32 */
        RDD_CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_WRITE_G((number_of_entries + 31) >> CPU_RING_SIZE_32_RESOLUTION, table_address,
            ring_indx);
        RDD_CPU_RING_DESCRIPTOR_INTERRUPT_ID_WRITE_G(0, table_address, ring_indx);

        GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_ring_address);
        RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_LOW_WRITE_G(addr_lo, table_address, ring_indx);
        RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_WRITE_G(addr_hi, table_address, ring_indx);
    }

    return rc;
}

void rdd_cpu_tc_to_rqx_init(uint8_t def_rxq_idx)
{
    int i;

    RDD_BTRACE("def_rxq_idx = %d\n", def_rxq_idx);

    for (i = 0; i < RDD_CPU_REASON_TO_TC_SIZE; i++)
    {
        GROUP_MWRITE_8(RDD_TC_TO_CPU_RXQ_ADDRESS_ARR, i, def_rxq_idx);
    }
    for (i = 0; i < RDD_EXC_TC_TO_CPU_RXQ_SIZE; i++)
    {
        GROUP_MWRITE_8(RDD_EXC_TC_TO_CPU_RXQ_ADDRESS_ARR, i, (uint8_t)BDMF_INDEX_UNASSIGNED);
    }
}

void rdd_cpu_vport_cpu_obj_init(uint8_t def_cpu_obj_idx)
{
    int i;

    RDD_BTRACE("def_cpu_obj_idx = %d\n", def_cpu_obj_idx);

    for (i = 0; i < RDD_VPORT_TO_CPU_OBJ_SIZE; i++)
        GROUP_MWRITE_8(RDD_VPORT_TO_CPU_OBJ_ADDRESS_ARR, i, def_cpu_obj_idx);
}

void rdd_cpu_rx_meters_init(void)
{
    int i;


    RDD_BTRACE("\n");
    /* Reason to meters configuration */
    for (i = 0; i < RDD_CPU_REASON_TO_METER_TABLE_SIZE; i++)
    {
        RDD_BYTE_1_BITS_WRITE_G(CPU_RX_METER_DISABLE, RDD_CPU_REASON_TO_METER_TABLE_ADDRESS_ARR, i);
    }

    for (i = 0; i < RDD_CPU_REASON_AND_VPORT_TO_METER_TABLE_SIZE; i++)
        RDD_BYTE_1_BITS_WRITE_G(CPU_RX_METER_DISABLE, RDD_CPU_REASON_AND_VPORT_TO_METER_TABLE_ADDRESS_ARR, i);
#if defined(CPU_METER_BY_POLICER)
    /* Meter to policer configuration */
    for (i = 0; i < RDD_CPU_METER_TO_POLICER_TABLE_SIZE; i++)
    {
        RDD_BYTES_2_BITS_WRITE_G(-1, RDD_CPU_METER_TO_POLICER_TABLE_ADDRESS_ARR, i);
    }
#endif
}

int rdd_cpu_rx_interrupt_coalescing_config(uint32_t ring_id, uint32_t timeout_us, uint32_t max_packet_count)
{
    int rc = BDMF_ERR_OK;
    static bdmf_boolean int_coalescing_init;

    if (ring_id > DATA_RING_ID_LAST)
        return BDMF_ERR_PARM;

    RDD_BTRACE("ring_id = %d\n", ring_id);

    RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY_MAX_SIZE_WRITE_G(max_packet_count, RDD_CPU_RING_INTERRUPT_COUNTER_TABLE_ADDRESS_ARR, ring_id);
    RDD_CPU_RING_INTERRUPT_COUNTER_ENTRY_COUNTER_WRITE_G(0, RDD_CPU_RING_INTERRUPT_COUNTER_TABLE_ADDRESS_ARR, ring_id);

#if !defined(RDP_UFC)
    RDD_CPU_INTERRUPT_COALESCING_ENTRY_TIMER_PERIOD_WRITE_G(timeout_us, RDD_CPU_INTERRUPT_COALESCING_TABLE_ADDRESS_ARR, 0);
    if (!int_coalescing_init)
    {
        /* Make sure the timer configured before the cpu weakeup */
        WMB();
        rc = ag_drv_rnr_regs_cfg_cpu_wakeup_set(get_runner_idx(cpu_rx_runner_image), INTERRUPT_COALESCING_THREAD_NUMBER);
        int_coalescing_init = 1;
    }
#else
    {
        /* add task to general timer */
        GENERAL_TIMER_ENTRY_STRUCT *timer_addr;
        uint32_t coalescing_timeout;
        uint16_t action_vector;

        timer_addr = ((GENERAL_TIMER_ENTRY_STRUCT *)(RDD_GENERAL_TIMER_PTR(get_runner_idx(cpu_rx_runner_image))) + TIMER_ACTION_CPU_RX_COALESCING);
        
        /* timer runs with GENERAL_TIMER_PERIODICITY usec resolution */
        coalescing_timeout = timeout_us/GENERAL_TIMER_PERIODICITY;
        if (coalescing_timeout == 0)
            coalescing_timeout = 1;
        RDD_GENERAL_TIMER_ENTRY_TIMEOUT_WRITE(coalescing_timeout, timer_addr);        

        if (!int_coalescing_init)
        {
            RDD_BYTES_2_BITS_READ(action_vector, RDD_GENERAL_TIMER_ACTION_VEC_PTR(get_runner_idx(cpu_rx_runner_image)));
            action_vector =  action_vector | (1 << TIMER_ACTION_CPU_RX_COALESCING);

            RDD_BYTES_2_BITS_WRITE(action_vector, RDD_GENERAL_TIMER_ACTION_VEC_PTR(get_runner_idx(cpu_rx_runner_image)));
            WMB();
            rc = ag_drv_rnr_regs_cfg_cpu_wakeup_set(get_runner_idx(cpu_rx_runner_image), CPU_RX_TIMER_TASK);
            int_coalescing_init = 1;
        }
    }
#endif
    return rc;
}
#if !defined(CPU_METER_BY_POLICER)
int rdd_cpu_rx_meter_drop_counter_get(int cpu_meter, uint32_t *drop_counter)
{
    uint64_t rx_cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};
    uint32_t counter_id;
    int rc;

    RDD_BTRACE("cpu_meter = %d, drop_counter = %px\n", cpu_meter, drop_counter);
    if ((unsigned int)cpu_meter >= RDPA_CPU_MAX_METERS)
        return BDMF_ERR_PARM;

    counter_id = cpu_meter;


    rc = drv_cntr_counter_read(CNTR_GROUP_CPU_RX_METER_DROP, counter_id, rx_cntr_arr);
    if (rc)
    {
        *drop_counter = accumulative_cpu_rx_meter[counter_id]; /*return previous good value*/
        RDD_BTRACE("Could not read CPU Meter %d drop counter, err: %d\n", cpu_meter, rc);
        return BDMF_ERR_INTERNAL;
    }
    if (drv_cntr_get_cntr_non_accumulative())
        accumulative_cpu_rx_meter[counter_id] = 0;

    accumulative_cpu_rx_meter[counter_id] += (uint32_t)rx_cntr_arr[0];
    *drop_counter = accumulative_cpu_rx_meter[counter_id];

    return 0;
}

int rdd_cpu_rx_meter_config(int cpu_meter, uint32_t average_rate, uint32_t burst_size)
{
    uint16_t allocated_budget, budget_residue, low_pps_limit;
    uint32_t *addr_arr;
    uint32_t not_used;
    RDD_BTRACE("cpu_meter = %d, average_rate = %d, burst_size = %d\n",
        cpu_meter, average_rate, burst_size);

    if ((unsigned)cpu_meter >= RDD_CPU_RX_METER_TABLE_SIZE)
        return BDMF_ERR_PARM;

    addr_arr = RDD_CPU_RX_METER_TABLE_ADDRESS_ARR;
    low_pps_limit = (uint16_t)rdd_period_to_low_pps_limit(CPU_RX_METER_TIMER_PERIOD);

    /* remove residue from budget calcution to avoid rounding problem */
    allocated_budget = (uint16_t)rdd_rate_to_alloc_unit(average_rate - (average_rate % low_pps_limit), CPU_RX_METER_TIMER_PERIOD, &not_used);

    /* assuming that we will add resuede budget each one of 10 cycle   */
    /* for example:                                                    */
    /* SIR = 140 pps                                                   */
    /* allocated_budget = 1 (will be addeded to total budget 100 times in one sec)*/
    /* budget_residue = 4   (will be addeded to total budget 10  times in one sec)*/
    /* In FW task:                                                */
    /* cycle 1 10msec) total_budget += (allocated_budget + budget_residue)  */
    /* cycle 2 20msec) total_budget += allocated_budget                      */
    /* cycle 3 20msec) total_budget += allocated_budget                      */
    /* cycle 10 100msec) total_budget += allocated_budget                              */
    /* cycle 11 110 msec) total_budget += (allocated_budget + fragmented_budget)        */
    /* etc                                                               */

    budget_residue = (average_rate % low_pps_limit) / (low_pps_limit/RDPA_CPU_METER_MIN_SR); 
    
    if (burst_size < allocated_budget + budget_residue)
        burst_size = allocated_budget + budget_residue;

    RDD_CPU_RX_METER_ENTRY_CURRENT_CYCLE_WRITE_G(0, addr_arr, cpu_meter);
    RDD_CPU_RX_METER_ENTRY_BUDGET_RESIDUE_WRITE_G((uint8_t)budget_residue, addr_arr, cpu_meter);
    RDD_CPU_RX_METER_ENTRY_CURRENT_BUDGET_WRITE_G(allocated_budget, addr_arr, cpu_meter);
    RDD_CPU_RX_METER_ENTRY_BUDGET_LIMIT_WRITE_G(burst_size, addr_arr, cpu_meter);
    RDD_CPU_RX_METER_ENTRY_ALLOCATED_BUDGET_WRITE_G(allocated_budget, addr_arr, cpu_meter);

#if defined(RDP_UFC)
    {
        /* add task to general timer */
        GENERAL_TIMER_ENTRY_STRUCT *timer_addr;
        uint16_t action_vector;

        timer_addr = ((GENERAL_TIMER_ENTRY_STRUCT *)(RDD_GENERAL_TIMER_PTR(get_runner_idx(cpu_rx_runner_image))) + TIMER_ACTION_RX_METER_BUDGET_ALLOC);

        /* timer runs with 100 usec resolution */
        RDD_GENERAL_TIMER_ENTRY_TIMEOUT_WRITE(CPU_RX_METER_TIMER_PERIOD/GENERAL_TIMER_PERIODICITY, timer_addr);
        RDD_GENERAL_TIMER_ENTRY_COUNTER_WRITE(0, timer_addr);
        RDD_BYTES_2_BITS_READ(action_vector, RDD_GENERAL_TIMER_ACTION_VEC_PTR(get_runner_idx(cpu_rx_runner_image)));
        RDD_BYTES_2_BITS_WRITE(action_vector | (1 << TIMER_ACTION_RX_METER_BUDGET_ALLOC), RDD_GENERAL_TIMER_ACTION_VEC_PTR(get_runner_idx(cpu_rx_runner_image)));
    }
#endif   

    return 0;
}
#endif /* CPU_METER_BY_POLICER */

int rdd_cpu_rx_queue_discard_get(uint32_t ring_id, uint16_t *num_of_packets)
{
#ifndef RDP_SIM
    CPU_RING_DESCRIPTOR_STRUCT *entry;
#endif

    if (ring_id > RING_ID_LAST)
        return BDMF_ERR_PARM;

#ifndef RDP_SIM
    entry = ((CPU_RING_DESCRIPTOR_STRUCT *)RDD_CPU_RING_DESCRIPTORS_TABLE_PTR(get_runner_idx(cpu_rx_runner_image))) + ring_id;
    RDD_CPU_RING_DESCRIPTOR_DROP_COUNTER_READ(*num_of_packets, entry);
    RDD_CPU_RING_DESCRIPTOR_DROP_COUNTER_WRITE_G(0, RDD_CPU_RING_DESCRIPTORS_TABLE_ADDRESS_ARR, ring_id);
#else
#if defined(CONFIG_RNR_FEED_RING)
    RDD_CPU_RING_DESCRIPTOR_DROP_COUNTER_READ_G(*num_of_packets, RDD_CPU_FEED_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, ring_id);
#endif
    RDD_CPU_RING_DESCRIPTOR_DROP_COUNTER_WRITE_G(0, RDD_CPU_RING_DESCRIPTORS_TABLE_ADDRESS_ARR, ring_id);
#endif

    return BDMF_ERR_OK;
}

void rdd_cpu_tc_to_rxq_set(rdpa_cpu_port port, uint8_t tc, uint8_t rxq)
{
    RDD_BTRACE("cpu port = %d, tc = %d, queue = %d\n", (int)port, tc, rxq);
    if (port >= rdpa_cpu_port__num_of)
    {
        BDMF_TRACE_ERR("invalid cpu port request %d\n", (int32_t)port);
        BUG();
    }
    if (tc >= rdpa_cpu_tc__num_of)
    {
        BDMF_TRACE_ERR("invalid tc request %d\n", tc);
        BUG();
    }
    GROUP_MWRITE_8(RDD_TC_TO_CPU_RXQ_ADDRESS_ARR, (port * RDPA_CPU_TC_NUM) + tc, rxq);
}

void rdd_cpu_exc_tc_to_rxq_set(rdpa_cpu_port port, uint8_t tc, uint8_t rxq)
{
    RDD_BTRACE("cpu port = %d, tc = %d, queue = %d\n", (int)port, tc, rxq);
    if (port >= rdpa_cpu_port__num_of)
    {
        BDMF_TRACE_ERR("invalid cpu port request %d\n", (int32_t)port);
        BUG();
    }
    if (tc >= rdpa_cpu_tc__num_of)
    {
        BDMF_TRACE_ERR("invalid tc request %d\n", tc);
        BUG();
    }
    GROUP_MWRITE_8(RDD_EXC_TC_TO_CPU_RXQ_ADDRESS_ARR, (port * RDPA_CPU_TC_NUM) + tc, rxq);
}


void rdd_cpu_vport_cpu_obj_set(rdd_vport_id_t vport, uint8_t cpu_obj_idx)
{
    RDD_BTRACE("vport = %d, cpu_obj_idx = %d\n", (int)vport, cpu_obj_idx);
    GROUP_MWRITE_8(RDD_VPORT_TO_CPU_OBJ_ADDRESS_ARR, vport, cpu_obj_idx);
}

int rdd_cpu_reason_per_port_set(rdpa_port_meter_t meter_type, rdd_cpu_rx_meter meter, rdd_vport_id_t vport)
{
    int reason_offset = 0;

    switch (meter_type)
    {
    case rdpa_port_meter_mcast:
        reason_offset = 0;
        break;
    case rdpa_port_meter_bcast:
        reason_offset = PROJ_DEFS_NUMBER_OF_VPORTS;
        break;
    case rdpa_port_meter_unknown_da:
#if !defined(RDP_UFC)
        reason_offset = (PROJ_DEFS_NUMBER_OF_VPORTS) * 2;
#else
        BDMF_TRACE_ERR("rdpa_port_meter_unknown_da meter is not supported/n");
        return BDMF_ERR_NOT_SUPPORTED;
#endif
        break;
    default:
        return BDMF_ERR_NOT_SUPPORTED;
    }

    RDD_BYTE_1_BITS_WRITE_G(meter, RDD_CPU_REASON_AND_VPORT_TO_METER_TABLE_ADDRESS_ARR, reason_offset + vport);

    return BDMF_ERR_OK;
}

#if defined(CPU_METER_BY_POLICER)
void rdd_cpu_meter_to_policer(uint32_t meter, int32_t policer_idx)
{
    if (meter < RDD_CPU_METER_TO_POLICER_TABLE_SIZE)
        RDD_BYTES_2_BITS_WRITE_G(policer_idx, RDD_CPU_METER_TO_POLICER_TABLE_ADDRESS_ARR, meter);
}
#endif

int rdd_cpu_reason_to_cpu_rx_meter(rdpa_cpu_reason reason, rdd_cpu_rx_meter meter)
{
    RDD_BTRACE("reason = %d, meter = %d\n", (int)reason, meter);
    
    RDD_BYTE_1_BITS_WRITE_G((int8_t)meter, RDD_CPU_REASON_TO_METER_TABLE_ADDRESS_ARR, reason);

    return 0;
}

#if defined(CONFIG_RNR_RSS)
#include "rdd_ag_processing.h"

#define RDD_RSS_INDIRECTION_ENTRIES (sizeof(RSS_INDIRECTION_TABLE_STRUCT) * 8 / RDD_RSS_MAX_CPUS_BITS)
static void rdd_rss_init(void)
{
    int i;

    RDD_BTRACE("RSS init: clearing indirection table and config\n");

    for (i = 0; i < sizeof(RSS_INDIRECTION_TABLE_STRUCT); i++)
        GROUP_MWRITE_8(RDD_RSS_INDIRECTION_TABLE_ADDRESS_ARR, i, 0xff);

    for (i = 0; i < RDD_VPORT_CFG_TABLE_SIZE; i++)
        rdd_ag_processing_vport_cfg_table_rss_enable_set(i, 0);

#if defined(CONFIG_BCM_RSS)
    rdd_rss_default_cpu_set(0);
#endif
}

#if defined(CONFIG_BCM_RSS)
void rdd_rss_indirection_table_set(uint8_t index, uint8_t cpu_id)
{
    /* INDIRECTION_TABLE implemented as array of values of bitsize RDD_RSS_MAX_CPUS_BITS */
    uint8_t val, offset, byte_index;

    if (cpu_id >= RDD_RSS_MAX_CPUS)
        return;
    if (index >= RDD_RSS_INDIRECTION_ENTRIES)
        return;

    RDD_BTRACE("RSS indir[%d] = ring %d\n", index, cpu_id);

    byte_index = (index * RDD_RSS_MAX_CPUS_BITS) / 8;
    offset     = (index * RDD_RSS_MAX_CPUS_BITS) % 8;

    GROUP_MREAD_8(RDD_RSS_INDIRECTION_TABLE_ADDRESS_ARR, byte_index, val);

    val &= ~((RDD_RSS_MAX_CPUS - 1) << offset);
    val |= cpu_id << offset;

    GROUP_MWRITE_8(RDD_RSS_INDIRECTION_TABLE_ADDRESS_ARR, byte_index, val);
}

uint8_t rdd_rss_indirection_table_get(uint8_t index)
{
    uint8_t val, offset, byte_index;

    if (index >= RDD_RSS_INDIRECTION_ENTRIES)
        return 0xff;

    byte_index = (index * RDD_RSS_MAX_CPUS_BITS) / 8;
    offset     = (index * RDD_RSS_MAX_CPUS_BITS) % 8;

    GROUP_MREAD_8(RDD_RSS_INDIRECTION_TABLE_ADDRESS_ARR, byte_index, val);

    return (val >> offset) & (RDD_RSS_MAX_CPUS - 1);
}

void rdd_rss_default_cpu_set(uint8_t cpu_idx)
{
    /* not supported for now */
    RDD_BTRACE("RSS default_cpu = %d => ignored => 0\n", cpu_idx);
}

uint8_t rdd_rss_default_cpu_get(void)
{
    return 0;
}

#endif
#endif
