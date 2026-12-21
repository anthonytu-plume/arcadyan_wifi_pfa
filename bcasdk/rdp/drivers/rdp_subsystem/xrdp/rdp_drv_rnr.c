/*
    <:copyright-BRCM:2015:DUAL/GPL:standard

       Copyright (c) 2015 Broadcom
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

#include "rdp_subsystem_common.h"
#include "rdp_drv_rnr.h"
#include "rdp_common.h"
#include "XRDP_AG.h"
#include "fw_binary_auto.h"
#include "rdd_runner_proj_defs.h"
#include "rdd_map_auto.h"
#include "data_path_init.h"

#include "rdp_drv_bkpt.h"

#include "rdd_data_structures_auto.h"
#if !defined(RDP_SIM)
#include "bcm_ubus4.h"
#endif
#include "rdd_defs.h"
#if CHIP_VER < RDP_GEN_62
#include "xrdp_drv_ubus_slv_ag.h"
#else
#include "xrdp_drv_ubus_resp_ag.h"
#endif
#if CHIP_VER >= RDP_GEN_50
extern int runner_core_size[NUM_OF_RUNNER_CORES];
#endif

#define RNR_NOP_OPCODE  0xFC000000

static int _num_of_cores = NUM_OF_RUNNER_CORES;

/* keep power save status when run profile */
bdmf_boolean g_old_auto_gate ;

uintptr_t rdp_runner_core_addr[NUM_OF_RUNNER_CORES];


int drv_rnr_get_inst_word_size(int core)
{
#if CHIP_VER < RDP_GEN_50
    return (RU_REG_RAM_CNT(RNR_INST, MEM_ENTRY) + 1);
#else
    return runner_core_size[core];
#endif

}


int drv_rnr_dma_cfg(rnr_dma_regs_cfg_t *rnr_dma_cfg)
{
    uint8_t rnr_idx;
    int rc = BDMF_ERR_OK;

    for (rnr_idx = 0; rnr_idx < _num_of_cores; rnr_idx++)
    {

#if CHIP_VER < RDP_GEN_60
        rc = ag_drv_rnr_regs_cfg_ddr_cfg_set(rnr_idx, rnr_dma_cfg->ddr.dma_base, rnr_dma_cfg->ddr.dma_buf_size, rnr_dma_cfg->ddr.dma_static_offset);
#else
        rc = ag_drv_rnr_regs_cfg_ddr_cfg_set(rnr_idx, rnr_dma_cfg->ddr.dma_base, rnr_dma_cfg->ddr.dma_buf_size, rnr_dma_cfg->ddr.dma_buf_size_mode, rnr_dma_cfg->ddr.dma_static_offset);
#endif
        /* each quad should go to a different UBUS slave in PSRAM */
#if defined(BCM6858)
        rc = rc ? rc : ag_drv_rnr_regs_cfg_psram_cfg_set(rnr_idx, (rnr_dma_cfg->psram.dma_base + (rnr_idx/4)), rnr_dma_cfg->psram.dma_buf_size, rnr_dma_cfg->psram.dma_static_offset);
#elif CHIP_VER >= RDP_GEN_60
        rc = rc ? rc : ag_drv_rnr_regs_cfg_psram_cfg_set(rnr_idx, rnr_dma_cfg->psram.dma_base, rnr_dma_cfg->psram.dma_buf_size, 0, rnr_dma_cfg->psram.dma_static_offset);
#else
        rc = rc ? rc : ag_drv_rnr_regs_cfg_psram_cfg_set(rnr_idx, rnr_dma_cfg->psram.dma_base, rnr_dma_cfg->psram.dma_buf_size, rnr_dma_cfg->psram.dma_static_offset);
#endif
	}
    return rc;
}

void drv_rnr_cores_addr_init(void)
{
    uint32_t i;

    for (i = 0; i < _num_of_cores; i++)
    {
        rdp_runner_core_addr[i] = RU_BLK_ADDR(RNR_MEM, i) + RU_REG_OFFSET(RNR_MEM, HIGH);
        ACCESS_LOG(ACCESS_LOG_OP_SET_CORE_ADDR, rdp_runner_core_addr[i], i, 0);
    }
}

#ifndef RDD_SHARED_DEBUG_BUFFER_PTR
#define RDD_SHARED_DEBUG_BUFFER_PTR(core_id) RDD_RUNNER_PROFILING_TRACE_BUFFER_PTR(core_id)
#define RDD_SHARED_DEBUG_BUFFER_ADDRESS_ARR  RDD_RUNNER_PROFILING_TRACE_BUFFER_ADDRESS_ARR
#define RDD_SHARED_DEBUG_BUFFER_SIZE         RDD_RUNNER_PROFILING_TRACE_BUFFER_SIZE
#endif

#ifndef RDD_RUNNER_PROFILING_TRACE_BUFFER_PTR
#define RDD_RUNNER_PROFILING_TRACE_BUFFER_PTR(core_id) RDD_SHARED_DEBUG_BUFFER_PTR(core_id)
#define RDD_RUNNER_PROFILING_TRACE_BUFFER_ADDRESS_ARR  RDD_SHARED_DEBUG_BUFFER_ADDRESS_ARR
#define RDD_RUNNER_PROFILING_TRACE_BUFFER_SIZE         RDD_SHARED_DEBUG_BUFFER_SIZE
#endif

inline void drv_rnr_profiling_clear_trace(uint8_t core_id)
{
    TRACE_EVENT_STRUCT *p = ((TRACE_EVENT_STRUCT *)RDD_SHARED_DEBUG_BUFFER_PTR(core_id));
    MEMSET(p, 0xFF, RDD_SHARED_DEBUG_BUFFER_SIZE * sizeof(TRACE_EVENT_STRUCT));
}

void drv_rnr_profiling_core_init(uint8_t core_id)
{
    uint16_t trace_base_addr;
    uint16_t trace_buff_len;

    rnr_regs_trace_config core_cfg = {0};
    core_cfg.trace_disable_idle_in = 0;
    core_cfg.idle_counter_source_sel = RNR_PROFILING_IDLE_CYCLES_COUNTER;
    ag_drv_rnr_regs_trace_config_set(core_id, &core_cfg);

    /* we need trace base address in bytes, rdd has it in 64-bit regs */
    trace_base_addr = RDD_SHARED_DEBUG_BUFFER_ADDRESS_ARR[core_id] >> 3;
    trace_buff_len = (RDD_SHARED_DEBUG_BUFFER_SIZE * sizeof(TRACE_EVENT_STRUCT)) >> 3;
    ag_drv_rnr_regs_cfg_profiling_cfg_0_set(core_id, trace_base_addr, (trace_base_addr + trace_buff_len - 1));
    drv_rnr_profiling_clear_trace(core_id);
}

void drv_rnr_quad_profiling_quad_init(rnr_quad_id_e quad_id)
{
    uint8_t core;
    rnr_quad_general_config_profiling_config quad_cfg = {0};

    quad_cfg.counter_lsb_sel = RNR_PROFILING_DEFAULT_COUNTER_LSB;
    ag_drv_rnr_quad_general_config_profiling_config_set(quad_id, &quad_cfg);
    for (core = quad_id * NUM_OF_CORES_IN_QUAD; core < (quad_id + 1) * NUM_OF_CORES_IN_QUAD; core++)
        drv_rnr_profiling_core_init(core);
}

void drv_rnr_mem_init(void)
{
    uint8_t rnr_idx;
    uint32_t mem_byte_num, mem_cntxt_byte_num;

    mem_byte_num = 2 * (RU_REG_RAM_CNT(RNR_MEM, HIGH) + 1) * sizeof(uint32_t);
    mem_cntxt_byte_num = (RU_REG_RAM_CNT(RNR_CNTXT, MEM_ENTRY) + 1) * sizeof(uint32_t);

    for (rnr_idx = 0; rnr_idx < _num_of_cores; rnr_idx++)
    {
        /* reset SRAM memory */
        MEMSET((uint32_t *)DEVICE_ADDRESS(RU_BLK_ADDR(RNR_MEM, rnr_idx) + RU_REG_OFFSET(RNR_MEM, HIGH)), 0, mem_byte_num);

        /* reset SRAM context memory */
        MEMSET((uint32_t *)DEVICE_ADDRESS(RU_BLK_ADDR(RNR_CNTXT, rnr_idx) + RU_REG_OFFSET(RNR_CNTXT, MEM_ENTRY)), 0, mem_cntxt_byte_num);
    }
}

#if ((CHIP_VER >= RDP_GEN_62) &&  (!defined (RDP_SIM)))
static int __drv_rnr_can_skip_instructions_load(uint32_t *cores_done_mask, uint32_t *slaves_for_this_core_mask,
    uint8_t rnr_idx)
{
    uint32_t _cores_done_mask = *cores_done_mask;
    uint32_t _slaves_for_this_core_mask = *slaves_for_this_core_mask;
    int i;

    /* per core check if need to do to other cores as well */
    if (_cores_done_mask & (1 << rnr_idx))
        return 1;

    _cores_done_mask += (1 << rnr_idx);
    _slaves_for_this_core_mask = 0;

    for (i = 0; i < _num_of_cores; i++)
    {
        if (((_cores_done_mask & (1 << i)) == 0) && (rdp_core_to_image_map[rnr_idx] == rdp_core_to_image_map[i]))
        {
            _slaves_for_this_core_mask += (1<<i);
        }
    }
    _cores_done_mask += _slaves_for_this_core_mask;

    if (_slaves_for_this_core_mask != 0)
    {
        ag_drv_rnr_quad_general_config_multi_psel_cfg_set(0, 1 << rnr_idx, _slaves_for_this_core_mask + (1 << rnr_idx));
    }

    *cores_done_mask = _cores_done_mask;
    *slaves_for_this_core_mask = _slaves_for_this_core_mask;

    return 0;
}
#endif

#if defined(RDP_SIM)

void drv_rnr_load_instructions(uint8_t rnr_idx, uint32_t first_instuct_idx, uint32_t num_of_instructs,
    uint32_t *instructs_arr)
{
    MWRITE_BLK_32_SWAP(
        DEVICE_ADDRESS(RU_BLK_ADDR(RNR_INST, rnr_idx) + RU_REG_OFFSET(RNR_INST, MEM_ENTRY)) +
            first_instuct_idx * sizeof(uint32_t),
        (uint8_t *)instructs_arr,
        num_of_instructs * sizeof(uint32_t));
}

#else /* !defined(RDP_SIM) */

void drv_rnr_load_instructions(uint8_t rnr_idx, uint32_t first_instuct_idx, uint32_t num_of_instructs,
    uint32_t *instructs_arr)
{
    uint32_t inst;

#if defined(CONFIG_BRCM_IKOS) || defined(CONFIG_BRCM_QEMU)
    uint8_t nops = 0;
#endif

#if defined(PHYS_ADDR_64BIT) && !defined(CONFIG_GPL_RDP_GEN)
#if defined(CONFIG_BRCM_IKOS) || defined(CONFIG_BRCM_QEMU)
    const uint64_t nop_inst = 0xFC000000FC000000ULL;
#endif
    for (inst = 0; inst < num_of_instructs; inst += 2)
    {
        uint64_t instruct = *(uint64_t*)&instructs_arr[inst];
        MWRITE_I_64(DEVICE_ADDRESS(RU_BLK_ADDR(RNR_INST, rnr_idx)), ((first_instuct_idx + inst) >> 1),
            instruct);

#if defined(CONFIG_BRCM_IKOS) || defined(CONFIG_BRCM_QEMU)
        if (instruct == nop_inst)
        {
            nops += 2;
            if (nops >= 26)
            {
                do  /* fast forward to first non-nop instruction */
                {
                    inst += 2;
                    if (inst >= num_of_instructs)
                        break;
                    instruct = *(uint64_t*)&instructs_arr[inst];
                }
                while (instruct == nop_inst);

                if (inst < num_of_instructs)
                    inst -= 2; /* reincremented in for loop */
            }
        }
        else
        {
            nops = 0;
        }
#endif
    }

#else /* !(defined(PHYS_ADDR_64BIT) && !defined(CONFIG_GPL_RDP_GEN)) */
#if defined(CONFIG_BRCM_IKOS)
    const uint32_t nop_inst = 0xFC000000;
#endif

#ifndef CONFIG_BRCM_QEMU
    if (first_instuct_idx == 0)
    {
        /* Pre-init instruction memory with NOPs */
        MEMSET_32(DEVICE_ADDRESS(RU_BLK_ADDR(RNR_INST, rnr_idx)), RNR_NOP_OPCODE, num_of_instructs);
    }
#endif

    for (inst = 0; inst < num_of_instructs; inst ++)
    {
        MWRITE_I_32(DEVICE_ADDRESS(RU_BLK_ADDR(RNR_INST, rnr_idx)), (first_instuct_idx + inst),
            instructs_arr[inst]);
#ifdef CONFIG_BRCM_IKOS
        if (instructs_arr[inst] == nop_inst)
        {
            nops = +1;
            if (nops > 10)
            {
                do
                {
                    inst++;
                    if (inst >= num_of_instructs)
                        break;
                } while (instructs_arr[inst] == nop_inst);

                if (inst < num_of_instructs)
                  inst--;
            }
        }
        else
        {
            nops = 0;
        }
#endif
    }
#endif
}

#endif /* !defined(RDP_SIM) */

void drv_rnr_load_microcode()
{
    uint8_t rnr_idx;
#if (CHIP_VER >= RDP_GEN_62) && !defined (RDP_SIM) && !defined(RDP_ARCH_QEMU_SIM)
    uint32_t cores_done_mask = 0;
    uint32_t slaves_for_this_core_mask = 0;
#endif

    for (rnr_idx = 0; rnr_idx < _num_of_cores; rnr_idx++)
    {
#if (CHIP_VER >= RDP_GEN_62) && !defined (RDP_SIM) && !defined(RDP_ARCH_QEMU_SIM)
        ag_drv_rnr_quad_general_config_multi_psel_cfg_set(0, 0, 0);

        if (__drv_rnr_can_skip_instructions_load(&cores_done_mask, &slaves_for_this_core_mask, rnr_idx))
        // this skip seems to be taken for rnr_idx == 7 and causes no transfer of runner code. -> Sim crashes on that.
            continue;
#endif

        drv_rnr_load_instructions(rnr_idx, 0, drv_rnr_get_inst_word_size(rnr_idx), fw_inst_binaries[rnr_idx]);
    }

#if (CHIP_VER >= RDP_GEN_62) && !defined (RDP_SIM) && !defined(RDP_ARCH_QEMU_SIM)
    ag_drv_rnr_quad_general_config_multi_psel_cfg_set(0, 0, 0);
#endif
}

void drv_rnr_set_sch_cfg(void)
{

    uint8_t i;

    /* for all processing cores use rr */
    for (i = 0; i < NUM_OF_RUNNER_CORES; ++i)
    {
        if (IS_PROCESSING_RUNNER_IMAGE(i))
            ag_drv_rnr_regs_cfg_sch_cfg_set(i, DRV_RNR_16RR);
    }

}

void memcpyl_prediction(void *__to, void *__from, unsigned int __n)
{
   uint8_t *src = (uint8_t *)__from;
    uint8_t *dst = (uint8_t *)__to;

    int i;
    for (i = 0; i < (__n / 2); i++, src += 2, dst += 4)
    {
        MWRITE_32(dst, (unsigned int)(*(volatile unsigned short *)src));
    }
}


void drv_rnr_load_prediction(void)
{
    uint8_t rnr_idx;
    uint32_t mem_pred_byte_num;
#if ((CHIP_VER >= RDP_GEN_62) &&  (!defined (RDP_SIM)))
    uint32_t cores_done_mask = 0;
    uint32_t slaves_for_this_core_mask = 0;
#endif

    for (rnr_idx = 0; rnr_idx < _num_of_cores; rnr_idx++)
    {
#if ((CHIP_VER >= RDP_GEN_62) &&  (!defined (RDP_SIM)))
        /* per core check if need to do to other cores as well */
        ag_drv_rnr_quad_general_config_multi_psel_cfg_set(0, 0, 0);

        if (__drv_rnr_can_skip_instructions_load(&cores_done_mask, &slaves_for_this_core_mask, rnr_idx))
            continue;
#endif

        mem_pred_byte_num = drv_rnr_get_inst_word_size(rnr_idx) / 8;
        memcpyl_prediction((void *)(DEVICE_ADDRESS(RU_BLK_ADDR(RNR_PRED, rnr_idx) + RU_REG_OFFSET(RNR_PRED, MEM_ENTRY))), fw_pred_binaries[rnr_idx], mem_pred_byte_num);
    }
#if ((CHIP_VER >= RDP_GEN_62) &&  (!defined (RDP_SIM)))
    ag_drv_rnr_quad_general_config_multi_psel_cfg_set(0, 0, 0);
#endif
}

void rdp_rnr_write_context(void *__to, void *__from, unsigned int __n)
{
    uint8_t *src = (uint8_t *)__from;
    uint8_t *dst = (uint8_t *)__to;
    int i, n = __n / 4;

    for (i = 0; i < n; i++, src += 4, dst += 4)
    {
/* In 63158, context memory has logical size 96x128 */
#if defined(BCM6858)
        if ((i & 0x3) == 3)
            continue;
#endif
#if  (defined(BCM6888) || defined(BCM6837) || defined(BCM68375) || defined(BCM68565) || defined(BCM68565B0) || defined(BCM4918)) && !defined (RDP_SIM)
        if (*(volatile unsigned int *)src != 0)
#endif
            MWRITE_32(dst, *(volatile unsigned int *)src);
    }
}

bdmf_error_t drv_rnr_quad_parser_da_filter_valid_cfg(rnr_quad_id_e quad_id, uint8_t filter_index, uint8_t enable)
{
    bdmf_error_t rc = 0, rc1;
    rnr_quad_da_filter_valid da_filter;

    if (filter_index >= DRV_PARSER_DA_FILTER_NUM)
    {
        bdmf_trace("Invalid filter index %d\n", filter_index);
        return BDMF_ERR_PARM;
    }
    rc1 = ag_drv_rnr_quad_da_filter_valid_get(quad_id, &da_filter);
    if (rc1)
        bdmf_trace("Failed to get da_filter valid bit\n");
    rc |= rc1;

    if (rc)
        return rc; /*to protect memory access in case da_filter not set*/

    *((uint8_t *)(&da_filter) + filter_index) = enable;

    rc1 = ag_drv_rnr_quad_da_filter_valid_set(quad_id, &da_filter);
    if (rc1)
        bdmf_trace("Failed to set da_filter valid bit\n");
    rc |= rc1;

    rc1 = ag_drv_rnr_quad_parser_core_configuration_da_filt_valid_cfg_1_get(quad_id, &da_filter);
    if (rc1)
        bdmf_trace("Failed to get da_filter valid bit\n");
    rc |= rc1;

    *((uint8_t *)(&da_filter) + filter_index) = enable;

    rc1 = ag_drv_rnr_quad_parser_core_configuration_da_filt_valid_cfg_1_set(quad_id, &da_filter);
    if (rc1)
        bdmf_trace("Failed to set da_filter valid bit\n");
    rc |= rc1;

    rc1 = ag_drv_rnr_quad_parser_core_configuration_da_filt_valid_cfg_2_get(quad_id, &da_filter);
    if (rc1)
        bdmf_trace("Failed to get da_filter valid bit\n");
    rc |= rc1;

    *((uint8_t *)(&da_filter) + filter_index) = enable;

    rc1 = ag_drv_rnr_quad_parser_core_configuration_da_filt_valid_cfg_2_set(quad_id, &da_filter);
    if (rc1)
        bdmf_trace("Failed to set da_filter valid bit\n");
    rc |= rc1;
    return rc;
}

static bdmf_error_t _drv_rnr_quad_parser_da_filter_without_mask_set(rnr_quad_id_e quad_id,
    uint8_t filter_index, const uint8_t mac_address[PARSER_NUMBER_OF_BYTES_IN_MAC_ADDRESS])
{
    bdmf_error_t rc = BDMF_ERR_OK;
    rnr_quad_parser_da_filter mac_filter;

    /* no mask */
    mac_filter.da_filt_mask_msb = 0xffff;
    mac_filter.da_filt_mask_l = 0xffffffff;
    /* copy mac address */
    parser_mac_address_array_to_hw_format(mac_address, &mac_filter.da_filt_lsb, &mac_filter.da_filt_msb);

    /* We assumed here that DRV_PARSER_DA_FILTER_NUM=9 */
    switch (filter_index)
    {
    case 0:
        rc = ag_drv_rnr_quad_parser_da_filter_set(quad_id, &mac_filter);
        break;
    case 1:
        rc = ag_drv_rnr_quad_parser_da_filter1_set(quad_id, &mac_filter);
        break;
    case 2:
        rc = ag_drv_rnr_quad_parser_da_filter2_set(quad_id, mac_filter.da_filt_msb, mac_filter.da_filt_lsb);
        break;
    case 3:
        rc = ag_drv_rnr_quad_parser_da_filter3_set(quad_id, mac_filter.da_filt_msb, mac_filter.da_filt_lsb);
        break;
    case 4:
        rc = ag_drv_rnr_quad_parser_da_filter4_set(quad_id, mac_filter.da_filt_msb, mac_filter.da_filt_lsb);
        break;
    case 5:
        rc = ag_drv_rnr_quad_parser_da_filter5_set(quad_id, mac_filter.da_filt_msb, mac_filter.da_filt_lsb);
        break;
    case 6:
        rc = ag_drv_rnr_quad_parser_da_filter6_set(quad_id, mac_filter.da_filt_msb, mac_filter.da_filt_lsb);
        break;
    case 7:
        rc = ag_drv_rnr_quad_parser_da_filter7_set(quad_id, mac_filter.da_filt_msb, mac_filter.da_filt_lsb);
        break;
    case 8:
        rc = ag_drv_rnr_quad_parser_da_filter8_set(quad_id, mac_filter.da_filt_msb, mac_filter.da_filt_lsb);
        break;
    default:
    	bdmf_trace("switch Invalid filter index %d\n", filter_index);
    	rc = BDMF_ERR_PARM;
    }
    return rc;
}

typedef struct {
    uint8_t mac_address[PARSER_NUMBER_OF_BYTES_IN_MAC_ADDRESS];
    uint16_t num_of_users;
} drv_rnr_lan_mac_data_t;

bdmf_error_t drv_rnr_quad_parser_da_filter_without_mask_set(const uint8_t *mac_address, bdmf_boolean add)
{
    /* Masked MACs use indexes 0<->(DRV_PARSER_MASKED_DA_FILTER_NUM-1).
       Unmasked MACs use indexes DRV_PARSER_MASKED_DA_FILTER_NUM<->(DRV_PARSER_DA_FILTER_NUM-1) */
    static drv_rnr_lan_mac_data_t lan_mac_list[DRV_PARSER_DA_FILTER_NUM] = {};
    uint8_t quad_id, filter_index, i;
    bdmf_error_t rc = BDMF_ERR_OK;
    rnr_quad_da_filter_valid da_filt_valid;

    if (add)
    {
        /* find available HW filter index. All RNR_QUADs have the same configuration therefore read from quad 0 */
        ag_drv_rnr_quad_da_filter_valid_get(0, &da_filt_valid);

        /* Find an existing (with same mac address) or new location in lan_mac list */
        filter_index = DRV_PARSER_DA_FILTER_NUM;
        for (i = DRV_PARSER_MASKED_DA_FILTER_NUM; i < DRV_PARSER_DA_FILTER_NUM; i++)
        {
            /* If table index is not used by any bridge, save it as a potential space */
            if (!(*(((bdmf_boolean *)(&da_filt_valid.da_filt0_valid)) + i)))
            {
                lan_mac_list[i].num_of_users = 0; /* Here we deal with reset. If HW marks invalid, reset */
                filter_index = i;
            }

            /* If new MAC address match an existing address, use its index */
            if (!memcmp(lan_mac_list[i].mac_address, mac_address, PARSER_NUMBER_OF_BYTES_IN_MAC_ADDRESS))
            {
                filter_index = i;
                break;
            }
        }
        /* No place in list. Issue an error */
        if (filter_index == DRV_PARSER_DA_FILTER_NUM)
            return BDMF_ERR_NORES;

        /* Update driver and save MAC only if this is a new MAC */
        if (!lan_mac_list[filter_index].num_of_users)
        {
            for (quad_id = 0; !rc && quad_id < NUM_OF_RNR_QUAD; quad_id++)
            {
                rc = drv_rnr_quad_parser_da_filter_valid_cfg(quad_id, filter_index, 1);
                rc = rc ? rc : _drv_rnr_quad_parser_da_filter_without_mask_set(quad_id, filter_index, mac_address);
            }
            /* If anything has failed invalid relevant filters and return error */
            if (rc)
            {
                for (quad_id = 0; quad_id < NUM_OF_RNR_QUAD; quad_id++)
                    drv_rnr_quad_parser_da_filter_valid_cfg(quad_id, filter_index, 0);

                return rc;
            }
            memcpy(lan_mac_list[filter_index].mac_address, mac_address, PARSER_NUMBER_OF_BYTES_IN_MAC_ADDRESS);
        }

        lan_mac_list[filter_index].num_of_users++;
    }
    else
    {
        /* Find the relevant index in lan_mac list if */
        for (i = DRV_PARSER_MASKED_DA_FILTER_NUM; i < DRV_PARSER_DA_FILTER_NUM; i++)
        {
            /* If Bridge lan_mac address match an existing address, and there are bridges registered to it, delete it */
            if ((!memcmp(lan_mac_list[i].mac_address, mac_address, PARSER_NUMBER_OF_BYTES_IN_MAC_ADDRESS))
                && lan_mac_list[i].num_of_users)
            {
                lan_mac_list[i].num_of_users--;
                /* If no more bridges are registered on this lan mac, delete from parser */
                if (lan_mac_list[i].num_of_users == 0)
                {
                    for (quad_id = 0; !rc && quad_id < NUM_OF_RNR_QUAD; quad_id++)
                    {
                        rc = drv_rnr_quad_parser_da_filter_valid_cfg(quad_id, i, 0);
                    }
                }
                break;
            }
        }
        if (i == DRV_PARSER_DA_FILTER_NUM)
        {
            return BDMF_ERR_NORES;
        }
    }

    return rc;
}

bdmf_error_t drv_rnr_quad_parser_configure_outer_qtag(rnr_quad_id_e quad_id,
    drv_parser_qtag_profile_t profile, bdmf_boolean outer_en, rdpa_tpid_detect_t etype)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t qtag_nest_0 = 0, qtag_nest_1 = 0;
    uint16_t hard_nest = 0;

    if (profile == DRV_PARSER_QTAG_PROFILE_0)
    {
        rc =  ag_drv_rnr_quad_parser_hardcoded_ethtype_prof0_get(quad_id, (void *) &hard_nest);
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_prof0_get(quad_id, &qtag_nest_0, &qtag_nest_1);
    }
    else if (profile == DRV_PARSER_QTAG_PROFILE_1)
    {
        rc =  ag_drv_rnr_quad_parser_hardcoded_ethtype_prof1_get(quad_id, (void *) &hard_nest);
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_prof1_get(quad_id, &qtag_nest_0, &qtag_nest_1);
    }
    else if (profile == DRV_PARSER_QTAG_PROFILE_2)
    {
        rc =  ag_drv_rnr_quad_parser_hardcoded_ethtype_prof2_get(quad_id, (void *) &hard_nest);
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_prof2_get(quad_id, &qtag_nest_0, &qtag_nest_1);
    }

    if (etype == rdpa_tpid_detect_udef_1)
    {
        MS_SET_BIT_I(qtag_nest_0, DRV_PARSER_OUTER_QTAG_USER_OUTER_BIT, outer_en);
    }
    else if (etype == rdpa_tpid_detect_udef_2)
    {
        MS_SET_BIT_I(qtag_nest_1, DRV_PARSER_OUTER_QTAG_USER_OUTER_BIT, outer_en);
    }
    else if (etype == rdpa_tpid_detect_0x8100)
    {
        MS_SET_BIT_I(hard_nest, DRV_PARSER_OUTER_QTAG_8100_OUTER_BIT, outer_en);
    }
    else if (etype == rdpa_tpid_detect_0x88A8)
    {
        MS_SET_BIT_I(hard_nest, DRV_PARSER_OUTER_QTAG_88A8_OUTER_BIT, outer_en);
    }
    else if (etype == rdpa_tpid_detect_0x9100)
    {
        MS_SET_BIT_I(hard_nest, DRV_PARSER_OUTER_QTAG_9100_OUTER_BIT, outer_en);
    }
    else if (etype == rdpa_tpid_detect_0x9200)
    {
        MS_SET_BIT_I(hard_nest, DRV_PARSER_OUTER_QTAG_9200_OUTER_BIT, outer_en);
    }

    if (profile == DRV_PARSER_QTAG_PROFILE_0)
    {
#if CHIP_VER < RDP_GEN_60
        rc = rc ? rc : ag_drv_rnr_quad_parser_hardcoded_ethtype_prof0_set(quad_id, hard_nest);
#else
        rc = rc ? rc : ag_drv_rnr_quad_parser_hardcoded_ethtype_prof0_set(quad_id, (rnr_quad_parser_hardcoded_ethtype_prof0 *) &hard_nest);
#endif
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_prof0_set(quad_id, qtag_nest_0, qtag_nest_1);
    }
    else if (profile == DRV_PARSER_QTAG_PROFILE_1)
    {
#if CHIP_VER < RDP_GEN_60
        rc = rc ? rc : ag_drv_rnr_quad_parser_hardcoded_ethtype_prof1_set(quad_id, hard_nest);
#else
        rc = rc ? rc : ag_drv_rnr_quad_parser_hardcoded_ethtype_prof1_set(quad_id, (rnr_quad_parser_hardcoded_ethtype_prof0 *) &hard_nest);
#endif
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_prof1_set(quad_id, qtag_nest_0, qtag_nest_1);
    }
    else if (profile == DRV_PARSER_QTAG_PROFILE_2)
    {
#if CHIP_VER < RDP_GEN_60
        rc = rc ? rc : ag_drv_rnr_quad_parser_hardcoded_ethtype_prof2_set(quad_id, hard_nest);
#else
        rc = rc ? rc : ag_drv_rnr_quad_parser_hardcoded_ethtype_prof2_set(quad_id, (rnr_quad_parser_hardcoded_ethtype_prof0 *) &hard_nest);
#endif
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_prof2_set(quad_id, qtag_nest_0, qtag_nest_1);
    }
    return rc;
}

bdmf_error_t drv_rnr_quad_parser_configure_inner_qtag(rnr_quad_id_e quad_id,
    drv_parser_qtag_profile_t profile, bdmf_boolean inner_en, rdpa_tpid_detect_t etype)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t qtag_nest_0 = 0, qtag_nest_1 = 0;
    uint16_t hard_nest = 0;

    if (profile == DRV_PARSER_QTAG_PROFILE_0)
    {
        rc =  ag_drv_rnr_quad_parser_hardcoded_ethtype_prof0_get(quad_id, (void *) &hard_nest);
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_prof0_get(quad_id, &qtag_nest_0, &qtag_nest_1);
    }
    else if (profile == DRV_PARSER_QTAG_PROFILE_1)
    {
        rc =  ag_drv_rnr_quad_parser_hardcoded_ethtype_prof1_get(quad_id, (void *) &hard_nest);
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_prof1_get(quad_id, &qtag_nest_0, &qtag_nest_1);
    }
    else if (profile == DRV_PARSER_QTAG_PROFILE_2)
    {
        rc =  ag_drv_rnr_quad_parser_hardcoded_ethtype_prof2_get(quad_id, (void *) &hard_nest);
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_prof2_get(quad_id, &qtag_nest_0, &qtag_nest_1);
    }

    if (etype == rdpa_tpid_detect_udef_1)
    {
        MS_SET_BIT_I(qtag_nest_0, DRV_PARSER_OUTER_QTAG_USER_INNER_BIT, inner_en);
    }
    else if (etype == rdpa_tpid_detect_udef_2)
    {
        MS_SET_BIT_I(qtag_nest_1, DRV_PARSER_OUTER_QTAG_USER_INNER_BIT, inner_en);
    }
    else if (etype == rdpa_tpid_detect_0x8100)
    {
        MS_SET_BIT_I(hard_nest, DRV_PARSER_OUTER_QTAG_8100_INNER_BIT, inner_en);
    }
    else if (etype == rdpa_tpid_detect_0x88A8)
    {
        MS_SET_BIT_I(hard_nest, DRV_PARSER_OUTER_QTAG_88A8_INNER_BIT, inner_en);
    }
    else if (etype == rdpa_tpid_detect_0x9100)
    {
        MS_SET_BIT_I(hard_nest, DRV_PARSER_OUTER_QTAG_9100_INNER_BIT, inner_en);
    }
    else if (etype == rdpa_tpid_detect_0x9200)
    {
        MS_SET_BIT_I(hard_nest, DRV_PARSER_OUTER_QTAG_9200_INNER_BIT, inner_en);
    }

    if (profile == DRV_PARSER_QTAG_PROFILE_0)
    {
#if CHIP_VER < RDP_GEN_60
        rc = rc ? rc : ag_drv_rnr_quad_parser_hardcoded_ethtype_prof0_set(quad_id, hard_nest);
#else
        rc = rc ? rc : ag_drv_rnr_quad_parser_hardcoded_ethtype_prof0_set(quad_id, (rnr_quad_parser_hardcoded_ethtype_prof0 *) &hard_nest);
#endif
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_prof0_set(quad_id, qtag_nest_0, qtag_nest_1);
    }
    else if (profile == DRV_PARSER_QTAG_PROFILE_1)
    {
#if CHIP_VER < RDP_GEN_60
        rc = rc ? rc : ag_drv_rnr_quad_parser_hardcoded_ethtype_prof1_set(quad_id, hard_nest);
#else
        rc = rc ? rc : ag_drv_rnr_quad_parser_hardcoded_ethtype_prof1_set(quad_id, (rnr_quad_parser_hardcoded_ethtype_prof0 *) &hard_nest);
#endif
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_prof1_set(quad_id, qtag_nest_0, qtag_nest_1);
    }
    else if (profile == DRV_PARSER_QTAG_PROFILE_2)
    {
#if CHIP_VER < RDP_GEN_60
        rc = rc ? rc : ag_drv_rnr_quad_parser_hardcoded_ethtype_prof2_set(quad_id, hard_nest);
#else
        rc = rc ? rc : ag_drv_rnr_quad_parser_hardcoded_ethtype_prof2_set(quad_id, (rnr_quad_parser_hardcoded_ethtype_prof0 *) &hard_nest);
#endif
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_prof2_set(quad_id, qtag_nest_0, qtag_nest_1);
    }
    return rc;
}

bdmf_error_t drv_rnr_quad_parser_configure_3rd_qtag(rnr_quad_id_e quad_id,
    drv_parser_qtag_profile_t profile, bdmf_boolean inner_en, rdpa_tpid_detect_t etype)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t qtag_nest_0 = 0, qtag_nest_1 = 0;
    uint16_t hard_nest = 0;

    if (profile == DRV_PARSER_QTAG_PROFILE_0)
    {
        rc =  ag_drv_rnr_quad_parser_hardcoded_ethtype_prof0_get(quad_id, (void *) &hard_nest);
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_prof0_get(quad_id, &qtag_nest_0, &qtag_nest_1);
    }
    else if (profile == DRV_PARSER_QTAG_PROFILE_1)
    {
        rc =  ag_drv_rnr_quad_parser_hardcoded_ethtype_prof1_get(quad_id, (void *) &hard_nest);
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_prof1_get(quad_id, &qtag_nest_0, &qtag_nest_1);
    }
    else if (profile == DRV_PARSER_QTAG_PROFILE_2)
    {
        rc =  ag_drv_rnr_quad_parser_hardcoded_ethtype_prof2_get(quad_id, (void *) &hard_nest);
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_prof2_get(quad_id, &qtag_nest_0, &qtag_nest_1);
    }

    if (etype == rdpa_tpid_detect_udef_1)
    {
        MS_SET_BIT_I(qtag_nest_0, DRV_PARSER_OUTER_QTAG_USER_3RD_BIT, inner_en);
    }
    else if (etype == rdpa_tpid_detect_udef_2)
    {
        MS_SET_BIT_I(qtag_nest_1, DRV_PARSER_OUTER_QTAG_USER_3RD_BIT, inner_en);
    }
    else if (etype == rdpa_tpid_detect_0x8100)
    {
        MS_SET_BIT_I(hard_nest, DRV_PARSER_OUTER_QTAG_8100_3RD_BIT, inner_en);
    }
    else if (etype == rdpa_tpid_detect_0x88A8)
    {
        MS_SET_BIT_I(hard_nest, DRV_PARSER_OUTER_QTAG_88A8_3RD_BIT, inner_en);
    }
    else if (etype == rdpa_tpid_detect_0x9100)
    {
        MS_SET_BIT_I(hard_nest, DRV_PARSER_OUTER_QTAG_9100_3RD_BIT, inner_en);
    }
    else if (etype == rdpa_tpid_detect_0x9200)
    {
        MS_SET_BIT_I(hard_nest, DRV_PARSER_OUTER_QTAG_9200_3RD_BIT, inner_en);
    }

    if (profile == DRV_PARSER_QTAG_PROFILE_0)
    {
#if CHIP_VER < RDP_GEN_60
        rc = rc ? rc : ag_drv_rnr_quad_parser_hardcoded_ethtype_prof0_set(quad_id, hard_nest);
#else
        rc = rc ? rc : ag_drv_rnr_quad_parser_hardcoded_ethtype_prof0_set(quad_id, (rnr_quad_parser_hardcoded_ethtype_prof0 *) &hard_nest);
#endif
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_prof0_set(quad_id, qtag_nest_0, qtag_nest_1);
    }
    else if (profile == DRV_PARSER_QTAG_PROFILE_1)
    {
#if CHIP_VER < RDP_GEN_60
        rc = rc ? rc : ag_drv_rnr_quad_parser_hardcoded_ethtype_prof1_set(quad_id, hard_nest);
#else
        rc = rc ? rc : ag_drv_rnr_quad_parser_hardcoded_ethtype_prof1_set(quad_id, (rnr_quad_parser_hardcoded_ethtype_prof0 *) &hard_nest);
#endif
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_prof1_set(quad_id, qtag_nest_0, qtag_nest_1);
    }
    else if (profile == DRV_PARSER_QTAG_PROFILE_2)
    {
#if CHIP_VER < RDP_GEN_60
        rc = rc ? rc : ag_drv_rnr_quad_parser_hardcoded_ethtype_prof2_set(quad_id, hard_nest);
#else
        rc = rc ? rc : ag_drv_rnr_quad_parser_hardcoded_ethtype_prof2_set(quad_id, (rnr_quad_parser_hardcoded_ethtype_prof0 *) &hard_nest);
#endif
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_prof2_set(quad_id, qtag_nest_0, qtag_nest_1);
    }
    return rc;
}

/* converts mac address from array to the format used by HW */
void parser_mac_address_array_to_hw_format(const uint8_t mac_address[PARSER_NUMBER_OF_BYTES_IN_MAC_ADDRESS],
    uint32_t *address_4_ls_bytes, uint16_t *addres_2_ms_bytes)
{
    *address_4_ls_bytes = (mac_address[2] << 24) |
                          (mac_address[3] << 16) |
                          (mac_address[4] << 8) |
                          (mac_address[5]);

    *addres_2_ms_bytes =  (mac_address[0] << 8) |
                          (mac_address[1]);
}


/* converts mac address from the format used by HW to array */
void parser_mac_address_hw_format_to_array(uint32_t address_4_ls_bytes,
    uint16_t addres_2_ms_bytes, uint8_t mac_address[PARSER_NUMBER_OF_BYTES_IN_MAC_ADDRESS])
{
    int byte_index;

    /* handle 4 LS bytes */
    for (byte_index = PARSER_NUMBER_OF_BYTES_IN_MAC_ADDRESS - 1; byte_index > 1; --byte_index)
    {
        /* take the LS-byte only */
        mac_address[byte_index] = address_4_ls_bytes & 0xFF;
        /* one byte right shift */
        address_4_ls_bytes >>= 8;
    }

    /* handle 2 MS bytes */
    for (byte_index = 1; byte_index >= 0; --byte_index)
    {
        /* take the LS-byte only */
        mac_address[byte_index] = addres_2_ms_bytes & 0xFF;
        /* one byte right shift */
        addres_2_ms_bytes >>= 8;
    }
}

bdmf_error_t drv_rnr_quad_parser_pure_ack_set(rnr_quad_id_e quad_id, uint32_t enable)
{
    int rc = BDMF_ERR_OK;

#if (CHIP_VER >= RDP_GEN_60)
    rnr_quad_parser_core_configuration_key_cfg parser_key_cfg = {};

    rc = ag_drv_rnr_quad_parser_core_configuration_key_cfg_get(quad_id, &parser_key_cfg);
    parser_key_cfg.l3_tcp_pure_ack_mask = enable;
    parser_key_cfg.tcp_pure_ack_mask = enable;
    rc = rc ? rc : ag_drv_rnr_quad_parser_core_configuration_key_cfg_set(quad_id, &parser_key_cfg);
#endif

    return rc;
}

bdmf_error_t drv_rnr_quad_parser_prop_cfg (rnr_quad_id_e quad_id)
{
    int rc = BDMF_ERR_OK;
    rnr_quad_parser_core_configuration_prop_tag_cfg prop_cfg = {};

    prop_cfg.size_profile_0     = PROP_TAG_SIZE_0;
    prop_cfg.size_profile_1     = PROP_TAG_SIZE_0;
    prop_cfg.size_profile_2     = PROP_TAG_SIZE_4;
    prop_cfg.pre_da_dprofile_0  = 0;
    prop_cfg.pre_da_dprofile_1  = 0;
    prop_cfg.pre_da_dprofile_2  = 0;

    rc = ag_drv_rnr_quad_parser_core_configuration_prop_tag_cfg_set(quad_id, &prop_cfg);

    return rc;
}

#if !defined(RDP_SIM)
/* use this function to map XRDP ubus to the coherency window *
 * although it is not described in the RDB, the window registers start at offset 0x10
 * each window is 3 words
 */
int  drv_rnr_quad_ubus_decode_wnd_cfg(uint32_t win, uint32_t phys_addr, uint32_t size_power_of_2, int port_id, uint32_t cache_bit_en)
{
    int quad;
    uint32_t reg_val;
    uint32_t reg_idx = (win * 3) + 0x4;

    if ((win > 3) || (size_power_of_2 > 31))
        return -1;

    for (quad = 0; quad < NUM_OF_RNR_QUAD; quad++)
    {
        reg_val = (phys_addr>>8);
        ag_drv_rnr_quad_ubus_decode_cfg_ddr_ubus_decode_set(quad, reg_idx, reg_val);

        /* write remap address */
        ag_drv_rnr_quad_ubus_decode_cfg_ddr_ubus_decode_set(quad, reg_idx + 1, reg_val);

        /*write attributes, if going to bridge, update cache */
         if( (port_id == UBUS_PORT_ID_BIU) && (cache_bit_en))
            reg_val = (DECODE_CFG_CACHE_BITS | DECODE_CFG_ENABLE_ADDR_ONLY | (size_power_of_2 << DECODE_CFG_SIZE_SHIFT) | port_id) ;
        else
            reg_val = (DECODE_CFG_ENABLE_ADDR_ONLY | (size_power_of_2 << DECODE_CFG_SIZE_SHIFT) | port_id) ;
        ag_drv_rnr_quad_ubus_decode_cfg_ddr_ubus_decode_set(quad, reg_idx + 2, reg_val);
    }

    return 0;
}

#endif

int drv_rnr_config_clock_autogate(bdmf_boolean auto_gate, uint8_t timer_val)
{

     rnr_quad_general_config_powersave_config rnr_ctrl;
     uint8_t block_id = 0;

     for (block_id = 0; block_id < RU_BLK_CNT(RNR_QUAD); block_id++) {
         ag_drv_rnr_quad_general_config_powersave_config_get(block_id, &rnr_ctrl);
         rnr_ctrl.enable_powersave_core_0 = auto_gate ? 1 : 0;
         rnr_ctrl.enable_powersave_core_1 = auto_gate ? 1 : 0;
         rnr_ctrl.enable_powersave_core_2 = auto_gate ? 1 : 0;
#if !defined(BCM6846)
         rnr_ctrl.enable_powersave_core_3 = auto_gate ? 1 : 0;
#ifndef BCM6858
         rnr_ctrl.enable_powersave_core_4 = auto_gate ? 1 : 0;
         rnr_ctrl.enable_powersave_core_5 = auto_gate ? 1 : 0;
#endif
#if defined(BCM6813)
         rnr_ctrl.enable_powersave_core_6 = auto_gate ? 1 : 0;
#endif
#if defined(BCM6813)
         rnr_ctrl.enable_powersave_core_7 = auto_gate ? 1 : 0;
#endif
#if defined(BCM6888)
         rnr_ctrl.enable_powersave_core_8 = auto_gate ? 1 : 0;
         rnr_ctrl.enable_powersave_core_9 = auto_gate ? 1 : 0;
         rnr_ctrl.enable_powersave_core_10 = auto_gate ? 1 : 0;
         rnr_ctrl.enable_powersave_core_11 = auto_gate ? 1 : 0;
         rnr_ctrl.enable_powersave_core_12 = auto_gate ? 1 : 0;
         rnr_ctrl.enable_powersave_core_13 = auto_gate ? 1 : 0;
#endif
#endif /* !defined(BCM6846) */
         rnr_ctrl.time_counter = timer_val;
         ag_drv_rnr_quad_general_config_powersave_config_set(block_id, &rnr_ctrl);
     }

     return 0;
}

/* used for cases we need temporary auto_gate off,
 * it get old configuration and change to new one
 * has assamption all cores has same parameters
 */
int drv_rnr_config_set_get_autogate(bdmf_boolean new_auto_gate, bdmf_boolean *old_auto_gate)
{
	rnr_quad_general_config_powersave_config rnr_ctrl;
	ag_drv_rnr_quad_general_config_powersave_config_get(0, &rnr_ctrl);
	if (old_auto_gate)
	{
		*old_auto_gate = rnr_ctrl.enable_powersave_core_0;
	}
	return drv_rnr_config_clock_autogate(new_auto_gate, rnr_ctrl.time_counter);
}


#ifdef USE_BDMF_SHELL

static bdmfmon_handle_t rnr_dir;

#if CHIP_VER >= RDP_GEN_60
int drv_rnr_cli_set_parser_dos_attack(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    int rc = BDMF_ERR_OK;
    uint8_t i;

    /* configure runner quads */
    for (i = 0; !rc && i < NUM_OF_RNR_QUAD; i++)
    {
        rc = ag_drv_rnr_quad_parser_core_configuration_dos_attack_set(i, parm[0].value.unumber);
    }

    return rc;
}
#endif

int drv_rnr_cli_config_trace(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint8_t core_id = (uint8_t)parm[0].value.unumber;
    rnr_regs_trace_config trace_cfg = {0};

#if defined(XRDP) && !defined(CONFIG_CRDP) && defined(TM_C_CODE)
    /* Check if target core is active with AQM (PI2/LAQM) stats which share this buffer */
    {
        extern void *get_pi2_stats_table_p(int tm_identity);
        int tm_id;
        for (tm_id = 0; tm_id < TM_NUM_OF_IDENTITY; tm_id++)
        {
            void *pi2_ptr = get_pi2_stats_table_p(tm_id);
            if (pi2_ptr && (uint8_t *)pi2_ptr == (uint8_t *)RDD_SHARED_DEBUG_BUFFER_PTR(core_id))
            {
                bdmf_session_print(session, "Warning: Core %d is active with AQM (PI2/LAQM) stats. "
                    "Running tracer on this core will overwrite AQM stats.\n", core_id);
                break;
            }
        }
    }
#endif

    ag_drv_rnr_regs_trace_config_get(core_id, &trace_cfg);
    trace_cfg.trace_disable_wakeup_log = parm[1].value.unumber;
    trace_cfg.trace_mode = parm[2].value.unumber;
    trace_cfg.trace_task = parm[3].value.unumber;

#if CHIP_VER >= RDP_GEN_50
    trace_cfg.counters_selected_task_mode = parm[2].value.unumber;
    trace_cfg.counters_task = parm[3].value.unumber;

    trace_cfg.pc_start = parm[5].value.unumber;
#if (CHIP_VER < RDP_GEN_61)
    trace_cfg.pc_stop = parm[6].value.unumber;
    trace_cfg.en_prof_on_selected_pc = parm[4].value.unumber;
#else
    /* PC profiling is not supported yet - work only in general mode */
    trace_cfg.tracer_enable = 1;
    if (parm[4].value.unumber == 0)
    {
        /*general mode */
        trace_cfg.pc_stop_or_cycle_count = parm[6].value.unumber;
	    trace_cfg.profiling_window_mode = 0;
        trace_cfg.single_mode_start_option = 0;
    }
    else
    {
        trace_cfg.pc_stop_or_cycle_count = parm[6].value.unumber;
        trace_cfg.profiling_window_mode = 1;
        trace_cfg.single_mode_start_option = 0;
        if (parm[4].value.unumber == 1)
        {
            /* PC start and pc end mode */
            trace_cfg.single_mode_stop_option = 0;
        }
        else
        {
            /* PC start and number of cycles to end mode */
            trace_cfg.single_mode_stop_option = 3;
        }
    }

#endif
#endif

    ag_drv_rnr_regs_trace_config_set(parm[0].value.unumber, &trace_cfg);
    return 0;
}

static int drv_rnr_cli_get_core_stats(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmfmon_cmd_parm_t cmd_parm[2];
    bdmf_error_t rc;

    cmd_parm[1] = parm[0];
    cmd_parm[0].value.unumber = cli_rnr_regs_reset_trace_fifo;

    bdmf_session_print(session, "\nProfiling status:\n");
    rc = bcm_rnr_regs_cli_get(session, cmd_parm, 1);

    cmd_parm[0].value.unumber = cli_rnr_regs_cfg_pc_sts;
    bdmf_session_print(session, "\nCurrent PC:\n");
    rc = rc ? rc : bcm_rnr_regs_cli_get(session, cmd_parm, 1);
    return rc;
}

int drv_rnr_cli_config_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint8_t rnr_id = parm[0].value.unumber;

    static uint32_t cli_rnr_cfg[] = {cli_rnr_regs_rnr_freq, cli_rnr_regs_cfg_ddr_cfg, cli_rnr_regs_cfg_psram_cfg,
        cli_rnr_regs_cfg_sch_cfg};

    bdmf_session_print(session, "RNR %d configuration:\n\r", rnr_id);
    bdmf_session_print(session, "=====================\n\r");

    HAL_CLI_IDX_PRINT_LIST(session, rnr_regs, cli_rnr_cfg, rnr_id);

    return 0;
}

int drv_quad_cli_config_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint8_t quad_idx = parm[0].value.unumber;

    static uint32_t cli_quad_cfg[] = {cli_rnr_quad_general_config_psram0_base, cli_rnr_quad_general_config_psram1_base,
        cli_rnr_quad_general_config_psram2_base, cli_rnr_quad_general_config_psram3_base, cli_rnr_quad_general_config_ddr0_base,
        cli_rnr_quad_general_config_ddr1_base, cli_rnr_quad_general_config_psram0_mask, cli_rnr_quad_general_config_psram1_mask,
        cli_rnr_quad_general_config_psram2_mask, cli_rnr_quad_general_config_psram3_mask,cli_rnr_quad_general_config_ddr0_mask,
        cli_rnr_quad_general_config_ddr1_mask, cli_rnr_quad_general_config_powersave_config,
        cli_rnr_quad_general_config_powersave_status};

    bdmf_session_print(session, "Quad %d configuration:\n\r", quad_idx);
    bdmf_session_print(session, "======================\n\r");

    HAL_CLI_IDX_PRINT_LIST(session, rnr_quad, cli_quad_cfg, quad_idx);

    return 0;
}

int drv_parser_cli_config_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint8_t quad_idx = parm[0].value.unumber;
    static uint32_t cli_quad_parser_cfg[] = {
#if CHIP_VER < RDP_GEN_60
        cli_rnr_quad_parser_vid0, cli_rnr_quad_parser_vid1, cli_rnr_quad_parser_vid2,
        cli_rnr_quad_parser_vid3, cli_rnr_quad_parser_vid4, cli_rnr_quad_parser_vid5, cli_rnr_quad_parser_vid6,
        cli_rnr_quad_parser_vid7, cli_rnr_quad_parser_ip0, cli_rnr_quad_parser_ip1,
        cli_rnr_quad_exception_bits,cli_rnr_quad_tcp_flags, cli_rnr_quad_parser_ip_protocol0,
        cli_rnr_quad_parser_ip_protocol1, cli_rnr_quad_parser_ip_protocol2, cli_rnr_quad_parser_ip_protocol3,
        cli_rnr_quad_parser_da_filter, cli_rnr_quad_parser_da_filter1, cli_rnr_quad_parser_da_filter2,
        cli_rnr_quad_parser_da_filter3, cli_rnr_quad_parser_da_filter4, cli_rnr_quad_parser_da_filter5,
        cli_rnr_quad_parser_da_filter6, cli_rnr_quad_parser_da_filter7, cli_rnr_quad_parser_da_filter8,
        cli_rnr_quad_profile_us, cli_rnr_quad_parser_snap_conf, cli_rnr_quad_parser_ipv6_filter
#else
        cli_rnr_quad_parser_vid0,
        cli_rnr_quad_parser_vid1,
        cli_rnr_quad_parser_vid2,
        cli_rnr_quad_parser_vid3,
        cli_rnr_quad_parser_vid4,
        cli_rnr_quad_parser_vid5,
        cli_rnr_quad_parser_vid6,
        cli_rnr_quad_parser_vid7,
        cli_rnr_quad_parser_ip0,
        cli_rnr_quad_parser_ip1,
        cli_rnr_quad_parser_hardcoded_ethtype_prof0,
        cli_rnr_quad_parser_hardcoded_ethtype_prof1,
        cli_rnr_quad_parser_hardcoded_ethtype_prof2,
        cli_rnr_quad_parser_qtag_nest_prof0,
        cli_rnr_quad_parser_qtag_nest_prof1,
        cli_rnr_quad_parser_qtag_nest_prof2,
        cli_rnr_quad_parser_qtag_nest_max_vlans,
        cli_rnr_quad_parser_ip_protocol0,
        cli_rnr_quad_parser_ip_protocol1,
        cli_rnr_quad_parser_ip_protocol2,
        cli_rnr_quad_parser_ip_protocol3,
        cli_rnr_quad_parser_da_filter,
        cli_rnr_quad_parser_da_filter1,
        cli_rnr_quad_parser_da_filter2,
        cli_rnr_quad_parser_da_filter3,
        cli_rnr_quad_parser_da_filter4,
        cli_rnr_quad_parser_da_filter5,
        cli_rnr_quad_parser_da_filter6,
        cli_rnr_quad_parser_da_filter7,
        cli_rnr_quad_parser_da_filter8,
        cli_rnr_quad_da_filter_valid,
        cli_rnr_quad_exception_bits,
        cli_rnr_quad_tcp_flags,
        cli_rnr_quad_profile_us,
        cli_rnr_quad_disable_l2tp_source_port,
        cli_rnr_quad_parser_snap_conf,
        cli_rnr_quad_parser_ipv6_filter,
        cli_rnr_quad_parser_core_configuration_eng,
        cli_rnr_quad_parser_core_configuration_ppp_ip_prot_code,
        cli_rnr_quad_parser_core_configuration_qtag_ethtype,
        cli_rnr_quad_parser_core_configuration_user_ethtype_0_1,
        cli_rnr_quad_parser_core_configuration_user_ethtype_2_3,
        cli_rnr_quad_parser_core_configuration_user_ethtype_config,
        cli_rnr_quad_parser_core_configuration_da_filt_valid_cfg_1,
        cli_rnr_quad_parser_core_configuration_da_filt_valid_cfg_2,
        cli_rnr_quad_parser_core_configuration_gre_protocol_cfg,
        cli_rnr_quad_parser_core_configuration_prop_tag_cfg,
        cli_rnr_quad_parser_core_configuration_dos_attack,
        cli_rnr_quad_parser_core_configuration_icmp_max_size,
        cli_rnr_quad_parser_core_configuration_key_cfg,
#endif
    };

    bdmf_session_print(session, "Parser Quad %d configuration:\n\r", quad_idx);
    bdmf_session_print(session, "=============================\n\r");

    HAL_CLI_IDX_PRINT_LIST(session, rnr_quad, cli_quad_parser_cfg, quad_idx);

    return 0;
}

int drv_rnr_cli_sanity_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t rnr_id;
    bdmf_error_t rc = BDMF_ERR_OK;
    bdmf_boolean dma_illegal_status;
    rnr_regs_cfg_int_ctrl cfg_int_ctrl;
#if CHIP_VER >= RDP_GEN_50 && (CHIP_VER != RDP_GEN_61)
    bdmf_boolean prediction_overrun_status;
#endif

    for (rnr_id = 0; rnr_id < _num_of_cores; rnr_id++)
    {
        rc = ag_drv_rnr_regs_dma_illegal_get(rnr_id, &dma_illegal_status);

        /* will ignore this meanwhile due to small prediction memory update FIFO size 4 */
        /* will recheck again in the future products where FIFO size will increased to 8 */
#if CHIP_VER >= RDP_GEN_50 && (CHIP_VER != RDP_GEN_61)
        rc = rc ? rc : ag_drv_rnr_regs_prediction_overrun_get(rnr_id, &prediction_overrun_status);
#endif

        rc = rc ? rc :ag_drv_rnr_regs_cfg_int_ctrl_get(rnr_id, &cfg_int_ctrl);

        if (!rc)
        {
            if (dma_illegal_status)
            {
                bdmf_session_print(session, "\nError:RNR: core %d dma_illegal_status happened\n\r", rnr_id);
                LOG_EVENT(system_set, 0, ev_dma_illegal_status, rnr_id, dma_illegal_status);
            }
#if CHIP_VER >= RDP_GEN_50 && (CHIP_VER != RDP_GEN_61)
            if (prediction_overrun_status)
            {
                 bdmf_session_print(session, "\nWarning:RNR: core %d prediction_overrun happened\n\r", rnr_id);
                 LOG_EVENT(system_set, 0, ev_prediction_overrun, rnr_id, prediction_overrun_status);
            }
#endif
#ifndef DCL_SUPPORT
/* TODO - wait for tools suport to be able update prediction with static prediction*/
            if (cfg_int_ctrl.fit_fail_sts)
            {
                bdmf_session_print(session, "\nError:RNR: core %d fit_fail_sts happened\n\r", rnr_id);
                LOG_EVENT(system_set, 0, ev_fit_fail_sts, rnr_id, cfg_int_ctrl.fit_fail_sts);
            }
#endif
        }
    }
    return 0;
}

void drv_rnr_cli_init(bdmfmon_handle_t driver_dir)
{
    rnr_dir = ag_drv_rnr_regs_cli_init(driver_dir);
    ag_drv_rnr_quad_cli_init(rnr_dir);

    rdp_drv_bkpt_cli_init(rnr_dir);
    BDMFMON_MAKE_CMD(rnr_dir, "ct", "config tracer per core", (bdmfmon_cmd_cb_t)drv_rnr_cli_config_trace,
        BDMFMON_MAKE_PARM_ENUM("rnr_id", "rnr_id", rnr_id_enum_table, 0),
        BDMFMON_MAKE_PARM_RANGE("disable_wakeup_log", "do not log scheduler events", BDMFMON_PARM_UNUMBER, 0, 0, 1),
        BDMFMON_MAKE_PARM_RANGE("trace_mode", "0: all tasks, 1: single task mode", BDMFMON_PARM_UNUMBER, 0, 0, 1),
        BDMFMON_MAKE_PARM_RANGE_DEFVAL("task_id", "task_id for single task mode", BDMFMON_PARM_UNUMBER, 0, 0, 15, 0),
#if CHIP_VER >= RDP_GEN_50
		 BDMFMON_MAKE_PARM_RANGE("pc_mode", "0: No active, 1: pc start and pc end, 2:pc start and numbers of cycles to end", BDMFMON_PARM_UNUMBER, 0, 0, 2),
		 BDMFMON_MAKE_PARM_RANGE("start_pc", "start pc to record ", BDMFMON_PARM_UNUMBER, 0, 0, 0x0fffffff),
		 BDMFMON_MAKE_PARM_RANGE("end_pc_or_num_of_cycles", "last pc or number of cycles", BDMFMON_PARM_UNUMBER, 0, 0, 0x0fffffff),
#endif
        BDMFMON_PARM_LIST_TERMINATOR);

    BDMFMON_MAKE_CMD(rnr_dir, "sts", "get core profiling status and counters", (bdmfmon_cmd_cb_t)drv_rnr_cli_get_core_stats,
        BDMFMON_MAKE_PARM_ENUM("rnr_id", "rnr_id", rnr_id_enum_table, 0),
        BDMFMON_PARM_LIST_TERMINATOR);

    BDMFMON_MAKE_CMD(rnr_dir, "grc", "get rnr configuration", (bdmfmon_cmd_cb_t)drv_rnr_cli_config_get,
        BDMFMON_MAKE_PARM_ENUM("rnr_id", "rnr_id", rnr_id_enum_table, 0));
    BDMFMON_MAKE_CMD(rnr_dir, "gqc", "get quad configuration", drv_quad_cli_config_get,
        BDMFMON_MAKE_PARM_ENUM("quad_id", "quad_id", quad_idx_enum_table, 0));
    BDMFMON_MAKE_CMD(rnr_dir, "gpg", "get parser configuration", drv_parser_cli_config_get,
        BDMFMON_MAKE_PARM_ENUM("quad_id", "quad_id", quad_idx_enum_table, 0));
#if CHIP_VER >= RDP_GEN_60
    BDMFMON_MAKE_CMD(rnr_dir, "sda", "set dos attack parser configuration", drv_rnr_cli_set_parser_dos_attack,
        BDMFMON_MAKE_PARM_RANGE("reasons", "bitmask of reasons", BDMFMON_PARM_NUMBER, 0, 0, 0x7fff));
#endif
    BDMFMON_MAKE_CMD_NOPARM(rnr_dir, "cs", "check sanity registers", drv_rnr_cli_sanity_get);
}

void drv_rnr_cli_exit(bdmfmon_handle_t driver_dir)
{
    if (rnr_dir)
    {
        bdmfmon_token_destroy(rnr_dir);
        rnr_dir = NULL;
    }
}

/******************************************************************************/
/*                                                                            */
/* Driver shell functions                                                     */
/*                                                                            */
/******************************************************************************/
/*
    cfg_get
    ag:
        pf_cfg_get (0_31 & group0_1)
        error_pm_counters
        pm_counters
*/

#endif /* USE_BDMF_SHELL */

void drv_rnr_num_of_cores_set(int num_of_cores)
{
    _num_of_cores = num_of_cores;
}

int xrdp_rnr_profiling_set_config(struct xrdp_rnr_profiling_cfg *cfg)
{
    int quad, core, rc = BDMF_ERR_OK;
    rnr_quad_general_config_profiling_config quad_cfg = {};

#if CHIP_VER >= RDP_GEN_50
    rc = drv_rnr_config_set_get_autogate(0, &g_old_auto_gate);
    if (rc)
        return rc;
#endif

    /* reset profiling by passing profiling_start = 0 and counter_enable = 0 to vpb_bridge */
    rc = ag_drv_ubus_slv_profiling_cycle_num_set(cfg->num_cycles);
    rc = rc ? rc : ag_drv_ubus_slv_profiling_cfg_set(0, 0, 0, 0);
    if (rc)
        return rc;

    for (quad = 0; (quad < NUM_OF_RNR_QUAD) && (!rc); quad++)
    {
        rc = ag_drv_rnr_quad_general_config_profiling_config_get(quad, &quad_cfg);
        if (rc)
            return rc;
        for (core = quad * NUM_OF_CORES_IN_QUAD; core < (quad + 1) * NUM_OF_CORES_IN_QUAD; core++)
        {
            /* clear trace-fifo-overrun bit and clear trace fifo in general - workaround */
            rc = rc ? rc : ag_drv_rnr_regs_reset_trace_fifo_set(core, 1);
            rc = rc ? rc : ag_drv_rnr_regs_clear_trace_fifo_overrun_set(core, 1);
            rc = rc ? rc : ag_drv_rnr_regs_reset_trace_fifo_set(core, 0);
            rc = rc ? rc : ag_drv_rnr_regs_clear_trace_fifo_overrun_set(core, 0);

            /* clear trace buffer contents (fill trace buffer with 0xFF) */
            drv_rnr_profiling_clear_trace(core);
        }
            /* enable/disable trace collection for this core according to quad parameter */
#if defined(BCM6858)
        quad_cfg.enable_trace_core_0 = cfg->enable_quads[quad];
        quad_cfg.enable_trace_core_1 = cfg->enable_quads[quad];
        quad_cfg.enable_trace_core_2 = cfg->enable_quads[quad];
        quad_cfg.enable_trace_core_3 = cfg->enable_quads[quad];
#else
        quad_cfg.enable_trace_core_0 = 1;
        quad_cfg.enable_trace_core_1 = 1;
        quad_cfg.enable_trace_core_2 = 1;
        quad_cfg.enable_trace_core_3 = 1;
        quad_cfg.enable_trace_core_4 = 1;
#if !defined(BCM63146)
        quad_cfg.enable_trace_core_5 = 1;
#endif
#if defined(BCM6837)
        quad_cfg.enable_trace_core_6 = 1;
#elif defined(BCM6813)
        quad_cfg.enable_trace_core_6 = 1;
        quad_cfg.enable_trace_core_7 = 1;
#elif defined(BCM68565) || defined(BCM68565B0)
        quad_cfg.enable_trace_core_6 = 1;
        quad_cfg.enable_trace_core_7 = 1;
        quad_cfg.enable_trace_core_8 = 1;
        quad_cfg.enable_trace_core_9 = 1;
#elif defined(BCM6888) || defined(BCM68375) || defined(BCM4918)
        quad_cfg.enable_trace_core_6 = 1;
        quad_cfg.enable_trace_core_7 = 1;
        quad_cfg.enable_trace_core_8 = 1;
        quad_cfg.enable_trace_core_9 = 1;
        quad_cfg.enable_trace_core_10 = 1;
        quad_cfg.enable_trace_core_11 = 1;
        quad_cfg.enable_trace_core_12 = 1;
        quad_cfg.enable_trace_core_13 = 1;
#endif
#endif
        rc = rc ? rc : ag_drv_rnr_quad_general_config_profiling_config_set(quad, &quad_cfg);
    }
    /* manual mode need to get higher then 0 in num of cycles) */
    if (cfg->manual_stop_mode)
        cfg->num_cycles = 1;
    rc = rc ? rc : ag_drv_ubus_slv_profiling_cycle_num_set(cfg->num_cycles);
    rc = rc ? rc : ag_drv_ubus_slv_profiling_cfg_set(1, 1, cfg->manual_stop_mode, 0);

    return rc;
}
EXPORT_SYMBOL(xrdp_rnr_profiling_set_config);

int xrdp_rnr_profiling_stop_manual_mode(void)
{
    return ag_drv_ubus_slv_profiling_cfg_set(1, 1, 0, 1);
}
EXPORT_SYMBOL(xrdp_rnr_profiling_stop_manual_mode);

int xrdp_rnr_profiling_get_result(struct xrdp_rnr_profiling_res *res)
{
    int core, rc = BDMF_ERR_OK;
    bdmf_boolean profiling_on = 0;
    uint32_t num_cycles;

    /* verify that profiling is not running right now */
#ifdef RDP_SIM
    num_cycles = 0xFFFFFFFF;
#else
    rc = ag_drv_ubus_slv_profiling_status_get(&profiling_on, &num_cycles);
    if (rc)
        return rc;
#endif

    res->profiling_on = profiling_on;
    if (!profiling_on && num_cycles)
    {
#if CHIP_VER >= RDP_GEN_50
        rc = drv_rnr_config_set_get_autogate(g_old_auto_gate, NULL);
#endif

        res->total_cnt = (uint32_t)(num_cycles * RNR_FREQ_IN_MHZ / UBUS_SLV_FREQ_IN_MHZ);
        for (core = 0; core < NUM_OF_RUNNER_CORES; core += (NUM_OF_RUNNER_CORES / NUM_OF_RNR_WITH_PROFILING))
        {
#ifndef BCM6858
            rc = rc ? rc : ag_drv_rnr_regs_rnr_core_cntrs_get(core, &res->cntrs[core]);
#else
            ag_drv_rnr_regs_cfg_idle_cnt1_get(core, &res->idle_cnts[core]);
#endif
        }
    }

    return rc;
}
EXPORT_SYMBOL(xrdp_rnr_profiling_get_result);


/* Data path init helpers */
int drv_rnr_frequency_set(uint16_t freq)
{
    uint8_t rnr_idx;
    int rc = BDMF_ERR_OK;

    for (rnr_idx = 0; rnr_idx <= RNR_LAST; rnr_idx++)
    {
        rc = ag_drv_rnr_regs_rnr_freq_set(rnr_idx, (freq-1));
        if (rc)
            return rc;
    }
    
    return rc;
}

#if CHIP_VER < RDP_GEN_60
int parser_init(int has_prop_tag)
{
    int rc = BDMF_ERR_OK;
    uint8_t i;

    /* configure runner quads */
    for (i = 0; !rc && i < NUM_OF_RNR_QUAD; i++)
    {
        /* parser configuration */
        rc = ag_drv_rnr_quad_tcp_flags_set(i, PARSER_TCP_CTL_FLAGS);
        if (has_prop_tag)
            rc = rc ? rc : ag_drv_rnr_quad_profile_us_set(i, (PARSER_PROFILE_US | PARSER_PROFILE_US_PROP_TAG));
        else
            rc = rc ? rc : ag_drv_rnr_quad_profile_us_set(i, PARSER_PROFILE_US);

        rc = rc ? rc : ag_drv_rnr_quad_exception_bits_set(i, PARSER_EXCP_STATUS_BITS);
        rc = rc ? rc : ag_drv_rnr_quad_parser_core_configuration_ppp_ip_prot_code_set(i,
            PARSER_PPP_PROTOCOL_CODE_0_IPV4, PARSER_PPP_PROTOCOL_CODE_1_IPV6);
        rc = rc ? rc : ag_drv_rnr_quad_parser_core_configuration_eng_set(i, PARSER_AH_DETECTION);
        if (has_prop_tag)
            rc = rc ? rc : drv_rnr_quad_parser_prop_cfg(i);
        else
            rc = rc ? rc : ag_drv_rnr_quad_parser_ip_protocol3_set(i, PARSER_IP_PROTOCOL_IPIP);
    }

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize parser driver\n");

    return rc;
} 
#else
int parser_init(int has_prop_tag)
{

    int rc = BDMF_ERR_OK;
    uint8_t i;
    rnr_quad_parser_core_configuration_key_cfg parser_key_cfg = {};
    rnr_quad_parser_snap_conf parser_snap_cfg = {};
    rnr_quad_parser_ipv6_filter parser_ipv6_filter_cfg = {};

    bdmf_trace("%s  %d\n", __FUNCTION__, __LINE__);
    /* configure runner quads */
    for (i = 0; !rc && i < NUM_OF_RNR_QUAD; i++)
    {
        /* parser configuration */
        rc = ag_drv_rnr_quad_tcp_flags_set(i, PARSER_TCP_CTL_FLAGS);
        if (has_prop_tag)
            rc = rc ? rc : ag_drv_rnr_quad_profile_us_set(i, (PARSER_PROFILE_US | PARSER_PROFILE_US_PROP_TAG));
        else
            rc = rc ? rc : ag_drv_rnr_quad_profile_us_set(i, PARSER_PROFILE_US);
        rc = rc ? rc : ag_drv_rnr_quad_exception_bits_set(i, PARSER_EXCP_STATUS_BITS);
        rc = rc ? rc : ag_drv_rnr_quad_parser_core_configuration_ppp_ip_prot_code_set(i,
            PARSER_PPP_PROTOCOL_CODE_0_IPV4, PARSER_PPP_PROTOCOL_CODE_1_IPV6);
        rc = rc ? rc : ag_drv_rnr_quad_parser_core_configuration_eng_set(i, PARSER_ENG_CFG_DEFAULT);
        rc = rc ? rc : ag_drv_rnr_quad_parser_core_configuration_dos_attack_set(i, PARSER_DOS_REASON_MASK_BITS);
        rc = rc ? rc : ag_drv_rnr_quad_parser_core_configuration_icmp_max_size_set(i, PARSER_MAX_ICMPV4_SIZE, PARSER_MAX_ICMPV6_SIZE);
        if (has_prop_tag)
            rc = rc ? rc : drv_rnr_quad_parser_prop_cfg(i);

        parser_ipv6_filter_cfg.hop_by_hop_match = 1;
        parser_ipv6_filter_cfg.routing_eh = 1;
        parser_ipv6_filter_cfg.dest_opt_eh = 1;
        parser_ipv6_filter_cfg.ah_match = 1;
        rc = rc ? rc : ag_drv_rnr_quad_parser_ipv6_filter_set(i, &parser_ipv6_filter_cfg);

        /* parse key default configuration */
        /* l2/l3 tos mask on/allowed, l2_smac inclusive, dei inclusive, allow 2 vlan in crc, l2/l3 tcp_pure_ack on */
#ifdef CONFIG_RUNNER_FPI
        /* FPI ignores ECN which are bit[1:0] */
        parser_key_cfg.l2_tos_mask = 0xfc;
        parser_key_cfg.l3_tos_mask = 0xfc;
        parser_key_cfg.max_num_of_vlans_in_crc = 0;
#else
        parser_key_cfg.l2_tos_mask = 0xff;
        parser_key_cfg.l3_tos_mask = 0xff;
        parser_key_cfg.max_num_of_vlans_in_crc = 2;
#endif
        parser_key_cfg.l2_exclude_smac = 0;
        parser_key_cfg.incude_dei_in_vlans_crc = 1;
        parser_key_cfg.l3_tcp_pure_ack_mask = 1;
        parser_key_cfg.tcp_pure_ack_mask = 1;
        rc = rc ? rc : ag_drv_rnr_quad_parser_core_configuration_key_cfg_set(i, &parser_key_cfg);

        /* vlan configuration, turn on all 3 tpid */
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_prof0_set(i, 0x7, 0x7);
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_prof1_set(i, 0x7, 0x7);
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_prof2_set(i, 0x7, 0x7);
        /* max number of vlan = 7 */
        rc = rc ? rc : ag_drv_rnr_quad_parser_qtag_nest_max_vlans_set(i, 0x7, 7);

        /* LLC/SNAP configuration */
        parser_snap_cfg.en_rfc1042 = 1;
        parser_snap_cfg.en_8021q   = 1;
        rc = rc ? rc : ag_drv_rnr_quad_parser_snap_conf_set(i, &parser_snap_cfg);
    }

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize parser driver\n");

    return rc;
}

#endif

#if CHIP_VER >= RDP_GEN_60
uint16_t get_dynamic_code_start_address(void)
{
#if CHIP_VER < RDP_GEN_62
    return image_0_dynamic_code_section;
#else
    return image_0_dyn_code_func;
#endif
}

uint16_t get_dynamic_code_end_address(void)
{
#if CHIP_VER < RDP_GEN_62
    /* in old GEN dynamic part is in the midle, so calculate*/
    return (image_0_dynamic_code_section +  (8 * (image_0_dynamic_code_section_proc1 - image_0_dynamic_code_section_proc0)));
#else
    return 0x1FFF; /* last address, dynamic code is at the end*/
#endif
}

#endif /*CHIP_VER >= RDP_GEN_60*/
