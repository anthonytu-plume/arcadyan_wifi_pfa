/*
* <:copyright-BRCM:2015:proprietary:standard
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
*/
#include "rdpa_api.h"
#include "rdpa_system_ex.h"
#include "data_path_init_common.h"

uintptr_t xrdp_virt2phys(const ru_block_rec *ru_block, uint8_t addr_idx);
void remap_ru_block_single_instance(ru_block_rec *ru_block, uintptr_t virt_base,  uint32_t phys_base);
void remap_ru_blocks(void);
int rdp_get_init_params(rdpa_system_init_cfg_t *system_init_cfg);
void rdpa_system_set_global_token_allocation_ug_on(uint8_t enable);
void rdpa_system_set_global_token_allocation(const rdpa_packet_buffer_cfg_t *pb_cfg);
int system_data_path_init(void);
int system_data_path_init_set_port_profile(bdmf_index index, bdmf_boolean port_enable, port_speed_e port_speed);
int system_data_path_init_fiber(rdpa_port_type port_type, rdpa_speed_type speed);
int system_data_path_init_dsl(void);
int system_data_path_init_gbe(rdpa_emac wan_emac);
int system_data_path_port_cfg_switch(m_port_cfg_t port_cfg);
rdpa_bpm_buffer_size_t rdpa_bpm_buffer_size_get(void);
#include "rdp_common.h"
#include "data_path_init.h"
#include "rdd_runner_defs_auto.h"
#include "rdd_platform.h"
#include "rdd_natc.h"
#include "rdp_drv_xpm.h"
#include "rdp_drv_qm.h"
#include "rdp_drv_natc.h"
#ifndef RDP_SIM
#include "ru_types.h"
#include "board.h"
#include "bcm_rsvmem.h"

#include "rdp_drv_rnr.h"
#include "bcm_OS_Deps.h"
#include <linux/of.h>
#include <linux/of_address.h>

#define BP_NO_EXT_SW 30

extern const ru_block_rec *RU_ALL_BLOCKS[];
extern unsigned long BBH_TX_ADDRS[];
extern unsigned long BBH_RX_ADDRS[];
extern unsigned long DQM_FPMINI_ADDRS[];
#if defined(CONFIG_BCM963158)
extern unsigned long XLIF_RX_IF_ADDRS[];
extern unsigned long XLIF_RX_FLOW_CONTROL_ADDRS[];
extern unsigned long XLIF_TX_IF_ADDRS[];
extern unsigned long XLIF_TX_FLOW_CONTROL_ADDRS[];
extern unsigned long DEBUG_BUS_ADDRS[];
extern unsigned long XLIF_EEE_ADDRS[];
extern unsigned long XLIF_Q_OFF_ADDRS[];
#endif

#if defined(RUNNER_MPM_SUPPORT)
#if !(IS_ENABLED(CONFIG_BCM_MPM))
#error "Linux MPM driver has to be enabled!"
#endif

#include "mpm.h"
#endif

#endif
#if defined(RDP_SIM) && (CHIP_VER >= RDP_GEN_100)
#include "sim_support.h"
#endif

dpi_params_t dpi_params = {};
bdmf_boolean data_path_started = 0;

uintptr_t xrdp_virt_base = 0;
uint32_t xrdp_phys_len;

#if (defined(RDP_SIM) || defined(CONFIG_BRCM_QEMU))
#if RU_INCLUDE_FIELD_DB && CHIP_VER >= RDP_GEN_62 && (defined(RDP_SIM) || defined(CONFIG_BCM_QEMU_SIM))
static void set_default_reg_values_field(const char *blockname, const char *regname, const ru_field_rec *field, unsigned long addr)
{
    volatile uint32_t val;
    if (field->defval == 0)
        return;

    BDMF_TRACE_DBG("set_default_reg_values_field : init field %s_%s_%s %lx @ %lx\n", blockname, regname, field->name, (long unsigned int)field->defval, addr);

    READ_32(addr, val);
    val = (val & ~field->mask[RU_CHIP_REV_IDX_GET()]) | (field->defval << field->shift[RU_CHIP_REV_IDX_GET()]);
    WRITE_32(addr, val);
}

static void set_default_reg_values_reg(const char *blockname, const ru_reg_rec *reg, unsigned long addr)
{
    int f;
    addr += reg->addr[RU_CHIP_REV_IDX_GET()];
    for (f = 0; f < reg->field_count; f++)
        set_default_reg_values_field(blockname, reg->name, reg->fields[f], addr);
}

static void set_default_reg_values_block(const ru_block_rec *block) 
{
    int i, r;
    for (i = 0; i < RU_BLK_P_CNT(block); i++)
    {
        unsigned long addr = RU_BLK_P_ADDR(block, i);
        for (r = 0; r < block->reg_count; r++)
        {
#if RU_INCLUDE_ACCESS
            if (block->regs[r]->access == ru_access_read)
                continue;
#endif

#ifndef RDP_SIM
            if (addr < xrdp_virt_base || addr >= (xrdp_virt_base+xrdp_phys_len)) 
            {
               /*printk("skipping %s_%s[%i]\n",block->name,block->regs[r]->name, i);*/
               continue;
            }
#endif

            set_default_reg_values_reg(block->name, block->regs[r], addr);
       }
    }
}

static void set_default_reg_values(void) 
{
    int bl_idx;
    for (bl_idx = 0; bl_idx < RU_BLOCK_COUNT; bl_idx++)
    {
         const ru_block_rec *block = RU_ALL_BLOCKS[bl_idx];
         set_default_reg_values_block(block);
    }
}
#else
static void set_default_reg_values(void) 
{
    drv_sbpm_default_val_init();
#if (CHIP_VER < RDP_GEN_100)
    /* reset value, mark all cores tasks status as free */
    MEMSET((uint8_t *)DEVICE_ADDRESS(RU_BLK_ADDR(DSPTCHR, 0) + RU_REG_OFFSET(DSPTCHR, LOAD_BALANCING_FREE_TASK_0_1)),
        0xFF, sizeof(uint32_t) * 8);
#endif
}
#endif
#endif

#if 0
#define PRINT_RUNNER_REGS
#endif
#ifdef PRINT_RUNNER_REGS
static void print_reg_values_field(const char *blockname, const char *regname, const ru_field_rec *field, unsigned long addr)
{
    volatile uint32_t val;
    READ_32(addr, val);
    if (val != 0)
    {
        val = (val & field->mask[RU_CHIP_REV_IDX_GET()]) >> field->shift[RU_CHIP_REV_IDX_GET()];
        bdmf_trace("%s_%s_%s %x @ %lx\n", blockname, regname, field->name, val, addr);
    }
}

static void print_reg_values_reg(const char *blockname, const ru_reg_rec *reg, unsigned long addr)
{
    int f;
    addr += reg->addr[RU_CHIP_REV_IDX_GET()];
    for (f = 0; f < reg->field_count; f++)
        print_reg_values_field(blockname, reg->name, reg->fields[f], addr);
}

static void print_reg_values_block(const ru_block_rec *block) 
{
    int i, r;
    if (RU_BLK_P_ADDR(block, 0) == DQM_FPMINI_ADDRS)
        return; /* skip */
    for (i = 0; i < RU_BLK_P_CNT(block); i++)
    {
        unsigned long addr = RU_BLK_P_ADDR(block, i);
        for (r = 0; r < block->reg_count; r++)
        {
#if RU_INCLUDE_ACCESS
            if (block->regs[r]->access == ru_access_write)
                continue;
#endif

            if (addr < xrdp_virt_base || addr >= (xrdp_virt_base+xrdp_phys_len))
            {
               /*printk("skipping %s_%s[%i] @%lx\n",block->name,block->regs[r]->name, i, addr);*/
               continue;
            }

            print_reg_values_reg(block->name, block->regs[r], addr);
       }
    }
}

static void print_reg_values(void) 
{
    int bl_idx;
    for (bl_idx = 0; bl_idx < RU_BLOCK_COUNT; bl_idx++)
    {
         const ru_block_rec *block = RU_ALL_BLOCKS[bl_idx];
         print_reg_values_block(block);
    }
}
#endif

#ifdef RDP_SIM
int rdp_get_init_params(rdpa_system_init_cfg_t *system_init_cfg)
{
    uint32_t fpm_ddr_segment_size = FPM_DDR_SEGMENT_SIZE;
#if (CHIP_VER >= RDP_GEN_100)
    if (sim_platform_using_emu())
        fpm_ddr_segment_size = EXTENDED_FPM_DDR_SEGMENT_SIZE;
#endif
    
    dpi_params.rdp_ddr_pkt_base_virt = bdmf_alloc_rsv(fpm_ddr_segment_size, &dpi_params.rdp_ddr_pkt_base_phys);
    dpi_params.rdp_ddr_rnr_tables_base_virt = bdmf_alloc_rsv(NATC_DDR_SEGMENT_SIZE, &dpi_params.rdp_ddr_rnr_tables_base_phys);
    dpi_params.rnr_tables_mem_size = NATC_DDR_SEGMENT_SIZE;

#if (CHIP_VER >= RDP_GEN_100)
    dpi_params.fpm_buf_size = FPM_BUF_SIZE_2K;
    dpi_params.fpm_pool_size_tokens_set = 0x01020408; /* 2K, 4K, 8K, 16K */
#else   
    dpi_params.fpm_buf_size = FPM_BUF_SIZE_DEFAULT;
    dpi_params.fpm_pool_size_tokens_set = 0x01020408;
#endif    
    
    return 0;
}
#else
extern uint32_t dt_g9991_phys_port_vec_get(void);
extern int dt_xfi_port_get(void);

#include "ru_remap.h"

extern unsigned long bcm_io_block_address[];
uintptr_t xrdp_phys_base = 0;

uintptr_t xrdp_virt2phys(const ru_block_rec *ru_block, uint8_t addr_idx)
{
    return RU_BLK_P_ADDR(ru_block, addr_idx) - (xrdp_virt_base - xrdp_phys_base);
}

void remap_ru_block_single_instance(ru_block_rec *ru_block, uintptr_t virt_base,  uint32_t phys_base)
{
    uintptr_t ptr;
    uint32_t addr_itr;
    ptr = virt_base - phys_base;

    for (addr_itr = 0; addr_itr < RU_BLK_P_CNT(ru_block); addr_itr++)
    {
        RU_BLK_P_ADDR(ru_block, addr_itr) += ptr;
    }
}

void remap_ru_blocks(void)
{
#if defined(CONFIG_BCM96858) || defined(CONFIG_BCM963158) || defined(CONFIG_BCM96888) || defined(CONFIG_BCM96837) || \
    defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0) || defined(CONFIG_BCM968880)
    bbh_id_e bbh_idx;
    uintptr_t wan_bbh_virt_base;
    uintptr_t wan_bbh_phys_base;
    uint32_t wan_bbh_len;
#endif

    int i;

#ifdef CONFIG_BCM963158
    uintptr_t xlif_virt_base;
    uintptr_t xlif_phys_base;
    uint32_t xlif_len;
#endif
    
    if (scan_reg_by_compatible("brcm,rdpa", &xrdp_phys_base, &xrdp_phys_len, 0))
    {
        bdmf_trace("%s: Failed to find reg in device tree", __FUNCTION__);
        return;
    }
    xrdp_virt_base = (uintptr_t)bdmf_ioremap((uint32_t)xrdp_phys_base, xrdp_phys_len);
    bdmf_trace("XRDP virt address : 0x%px\n", (void *)xrdp_virt_base);

#if defined(CONFIG_BCM96858) || defined(CONFIG_BCM963158) || defined(CONFIG_BCM96888) || defined(CONFIG_BCM96837) || \
    defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0) || defined(CONFIG_BCM968880)
    if (scan_reg_by_compatible("brcm,rdpa", &wan_bbh_phys_base, &wan_bbh_len, 1))
    {
        bdmf_trace("%s: Failed to find reg in device tree", __FUNCTION__);
        return;
    }
    wan_bbh_virt_base = (uintptr_t)bdmf_ioremap(wan_bbh_phys_base, wan_bbh_len);
#endif
   
#ifdef CONFIG_BCM963158

    if (scan_reg_by_compatible("brcm,rdpa", &xlif_phys_base, &xlif_len, 2))
    {
        bdmf_trace("%s: Failed to find reg in device tree", __FUNCTION__);
        return;
    }

    xlif_virt_base = (uintptr_t)bdmf_ioremap(xlif_phys_base, xlif_len);
#endif

    for (i = 0; RU_ALL_BLOCKS[i]; i++)
    {
#if defined(CONFIG_BCM963158)
        /* Skip the WAN blocks */
        if (RU_ALL_BLOCKS[i]->addr == BBH_TX_ADDRS                ||
            RU_ALL_BLOCKS[i]->addr == BBH_RX_ADDRS                ||
            RU_ALL_BLOCKS[i]->addr == XLIF_RX_IF_ADDRS            ||
            RU_ALL_BLOCKS[i]->addr == XLIF_RX_FLOW_CONTROL_ADDRS  ||
            RU_ALL_BLOCKS[i]->addr == XLIF_TX_IF_ADDRS            ||
            RU_ALL_BLOCKS[i]->addr == XLIF_TX_FLOW_CONTROL_ADDRS  ||
            RU_ALL_BLOCKS[i]->addr == DEBUG_BUS_ADDRS             ||
            RU_ALL_BLOCKS[i]->addr == XLIF_EEE_ADDRS              ||
            RU_ALL_BLOCKS[i]->addr == XLIF_Q_OFF_ADDRS)
            continue;
#endif
#if defined(CONFIG_BCM96858) || defined(CONFIG_BCM96888) || defined(CONFIG_BCM96837) || \
    defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0) || \
    defined(CONFIG_BCM968880)
        /* Skip the WAN blocks */
        if (RU_BLK_P_ADDR(RU_ALL_BLOCKS[i], 0) == BBH_TX_ADDRS[0] || 
            RU_BLK_P_ADDR(RU_ALL_BLOCKS[i], 0) == BBH_RX_ADDRS[0])
            continue;
#endif
        
        remap_ru_block_single_instance((ru_block_rec *)RU_ALL_BLOCKS[i], xrdp_virt_base, xrdp_phys_base);
    }
#ifdef CONFIG_BCM96858
    /* go over BBH Tx and BBH Rx and map only XRDP instances */
    for (bbh_idx = BBH_ID_FIRST; bbh_idx < BBH_ID_PON; bbh_idx++)
    {
        BBH_RX_ADDRS[bbh_idx] += xrdp_virt_base - xrdp_phys_base;
        BBH_TX_ADDRS[bbh_idx] += xrdp_virt_base - xrdp_phys_base;
    }
    /* remap BBHWAN */
    BBH_RX_ADDRS[BBH_ID_PON] += wan_bbh_virt_base - wan_bbh_phys_base;
    BBH_TX_ADDRS[BBH_ID_PON] += wan_bbh_virt_base - wan_bbh_phys_base;
#endif
#ifdef CONFIG_BCM963158
    /* go over BBH Tx and BBH Rx and map only XRDP instances */
    for (bbh_idx = BBH_ID_0; bbh_idx <= BBH_ID_2; bbh_idx++)
    {
        BBH_RX_ADDRS[bbh_idx] += xrdp_virt_base - xrdp_phys_base; 
    }
    BBH_TX_ADDRS[BBH_TX_ID_0] += xrdp_virt_base - xrdp_phys_base; 

    /* remap BBHWAN */
    for (bbh_idx = BBH_ID_PON; bbh_idx <= BBH_ID_DSL; bbh_idx++)
    {
        BBH_RX_ADDRS[bbh_idx] += wan_bbh_virt_base - wan_bbh_phys_base;
    }
    for (bbh_idx = BBH_TX_ID_PON; bbh_idx <= BBH_TX_ID_DSL; bbh_idx++)
    {
        BBH_TX_ADDRS[bbh_idx] += wan_bbh_virt_base - wan_bbh_phys_base;
    }

    {
        xlif_id_e xlif_idx;
        /* Map XLIF */
        for (xlif_idx = XLIF_ID_CHANNEL_FIRST; xlif_idx < XLIF_ID_CHANNEL_NUM; xlif_idx++)
        {
            XLIF_RX_IF_ADDRS[xlif_idx]            += xlif_virt_base - xlif_phys_base;
            XLIF_RX_FLOW_CONTROL_ADDRS[xlif_idx]  += xlif_virt_base - xlif_phys_base;
            XLIF_TX_IF_ADDRS[xlif_idx]            += xlif_virt_base - xlif_phys_base;
            XLIF_TX_FLOW_CONTROL_ADDRS[xlif_idx]  += xlif_virt_base - xlif_phys_base;
            DEBUG_BUS_ADDRS[xlif_idx]             += xlif_virt_base - xlif_phys_base;
            XLIF_EEE_ADDRS[xlif_idx]              += xlif_virt_base - xlif_phys_base;
            XLIF_Q_OFF_ADDRS[xlif_idx]            += xlif_virt_base - xlif_phys_base;
        }
    }
#endif

#if defined(CONFIG_BCM96888) || defined(CONFIG_BCM96837) || defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0) || defined(CONFIG_BCM968880)
    for (bbh_idx = BBH_ID_0; bbh_idx < BBH_ID_PON; bbh_idx++)
    {
        BBH_RX_ADDRS[bbh_idx] += xrdp_virt_base - xrdp_phys_base; 
    }
#if defined(CONFIG_BCM968565B0)
    for (bbh_idx = BBH_ID_QM_COPY; bbh_idx <= BBH_TX_ID_LAN0; bbh_idx++)
#else
    for (bbh_idx = BBH_ID_QM_COPY; bbh_idx <= BBH_TX_ID_LAN2; bbh_idx++)
#endif
    {
        BBH_TX_ADDRS[bbh_idx] += xrdp_virt_base - xrdp_phys_base;
    }
    
    /* remap BBHWAN */
    BBH_RX_ADDRS[BBH_ID_PON] += wan_bbh_virt_base - wan_bbh_phys_base;
    BBH_TX_ADDRS[BBH_TX_ID_PON] += wan_bbh_virt_base - wan_bbh_phys_base;

#endif
}

#if !defined(FALSE)
#define FALSE (0)
#endif
#if !defined(TRUE)
#define TRUE (1)
#endif

#if (!defined(RUNNER_MPM_SUPPORT))

#if !defined(TOTAL_FPM_TOKENS)
#error "TOTAL_FPM_TOKENS is not defined"
#endif

/* FPM memory size enumeration is used as index for the fpm_cfg_table and fpm_cfg_jumbo_table */
typedef enum {
    FPM_16MB = 0,
    FPM_32MB,
    FPM_64MB,
    FPM_80MB,
    FPM_128MB,
    FPM_160MB,
    FPM_256MB,
    FPM_320MB,
    FPM_512MB,
    /* last one is error */
    FPM_ERROR,
} fpm_mem_size_t;

typedef struct {
    const uint32_t buf_size;
    const int pool_size_3;    /* x1 */
    const int pool_size_2;    /* x2 */
    const int pool_size_1;    /* Kona: x3,x4,x5,x6.   The rest of the platforms: x4,x5,x6,x8 */
    const int pool_size_0;    /* Kona: x6,x8,x10,x20. The rest of the platforms: x6,x7,x8,x20 */
    const int reduce_tokens;
    const int fpm_status;     /* 0 - valid, non zero - warn/fail */
    const char *msg;
} fpm_cfg_t;

#define FPM_OK (0)
#define FPM_ERR (1)

#define FPM_EXACT (0)
#define FPM_REDUCE (1)

#define FPM_CFG_TO_POOL_SET(cfg) (cfg.pool_size_3 << 24 | cfg.pool_size_2 << 16 | cfg.pool_size_1 << 8 | cfg.pool_size_0)

#define FPM_MSG_MIN_SIZE_32MB    "unsupported FPM pool size, set 32MB or more"
#define FPM_MSG_MIN_SIZE_64MB    "unsupported FPM pool size, set 64MB or more"
#define FPM_MSG_MIN_SIZE_256MB   "unsupported FPM pool size, set 256MB or more"
#define FPM_MSG_MAX_SIZE_128MB   "unsupported FPM pool size, set 128MB or less"
#define FPM_MSG_MAX_SIZE_256MB   "unsupported FPM pool size, set 256MB or less"
#define FPM_MSG_BAD_CONFIG       "unsupported FPM configuration"

/* ************************************* *
 * FPM configurations for non-jumbo mode *
 * ************************************* */
 /* Note that only specific pool sizes are supported for each platform. */
#if (CHIP_VER < RDP_GEN_60)
fpm_cfg_t fpm_cfg_table[] = {
    /* TOTAL_FPM_TOKENS==CONST_INT_64K */
    /* FPM_16MB  */ {FPM_BUF_SIZE_256, 1, 2, 4, 8, FALSE, FPM_OK,  ""},
    /* FPM_32MB  */ {FPM_BUF_SIZE_512, 1, 2, 4, 8, FALSE, FPM_OK,  ""},
    /* FPM_64MB  */ {FPM_BUF_SIZE_1K,  1, 2, 4, 8, FALSE, FPM_OK,  ""},
    /* FPM_80MB  */ {0,                0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_128MB */ {FPM_BUF_SIZE_2K,  1, 2, 4, 8, FALSE, FPM_OK,  ""},
    /* FPM_160MB */ {0,                0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_256MB */ {FPM_BUF_SIZE_2K,  1, 2, 4, 8, FALSE, FPM_ERR, FPM_MSG_MAX_SIZE_128MB},
    /* FPM_320MB */ {0,                0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_512MB */ {0,                1, 2, 4, 8, FALSE, FPM_ERR, FPM_MSG_MAX_SIZE_128MB},
};
#elif (CHIP_VER == RDP_GEN_61)
fpm_cfg_t fpm_cfg_table[] = {
    /* TOTAL_FPM_TOKENS==CONST_INT_128K */
    /* FPM_16MB  */ {0,                0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_MIN_SIZE_32MB},
    /* FPM_32MB  */ {FPM_BUF_SIZE_512, 1, 2, 4, 8, TRUE,  FPM_OK,  ""},
    /* FPM_64MB  */ {FPM_BUF_SIZE_512, 1, 2, 4, 8, FALSE, FPM_OK,  ""},
    /* FPM_80MB  */ {0,                0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_128MB */ {FPM_BUF_SIZE_1K,  1, 2, 4, 8, FALSE, FPM_OK,  ""},
    /* FPM_160MB */ {0,                0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_256MB */ {FPM_BUF_SIZE_2K,  1, 2, 4, 8, FALSE, FPM_OK,  ""},
    /* FPM_320MB */ {0,                0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_512MB */ {0,                1, 2, 4, 8, FALSE, FPM_ERR, FPM_MSG_MAX_SIZE_256MB},
};
#elif (CHIP_VER >= RDP_GEN_62) && (CHIP_VER < RDP_GEN_100)
fpm_cfg_t fpm_cfg_table[] = {
    /* TOTAL_FPM_TOKENS==CONST_INT_256K */
    /* FPM_16MB  */ {0,                 0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_MIN_SIZE_64MB},
    /* FPM_32MB  */ {0,                 0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_MIN_SIZE_64MB},
    /* FPM_64MB  */ {FPM_BUF_SIZE_512,  1, 2, 4, 6, TRUE,  FPM_OK,  ""},
    /* FPM_80MB  */ {FPM_BUF_SIZE_640,  1, 2, 4, 6, TRUE,  FPM_OK,  ""},
    /* FPM_128MB */ {FPM_BUF_SIZE_512,  1, 2, 4, 6, FALSE, FPM_OK,  ""},
    /* FPM_160MB */ {FPM_BUF_SIZE_640,  1, 2, 4, 6, FALSE, FPM_OK,  ""},
#if defined(BCM6888) || defined(BCM6837) || defined(BCM68375) || defined(BCM4918) || defined(CONFIG_BCM968565)
    /* Legacy platforms, up until and including 68565 A0 */
    /* FPM_256MB */ {FPM_BUF_SIZE_1K,   1, 2, 4, 6, FALSE, FPM_OK,  ""},
    /* FPM_320MB */ {FPM_BUF_SIZE_1280, 1, 2, 4, 6, FALSE, FPM_OK,  ""},
    /* FPM_512MB */ {FPM_BUF_SIZE_2K,   1, 2, 4, 6, FALSE, FPM_OK,  ""},
#else
    /* 68565 B0 and newer platforms */
    /* FPM_256MB */ {FPM_BUF_SIZE_1K,   1, 2, 3, 6, FALSE, FPM_OK,  ""},
    /* FPM_320MB */ {FPM_BUF_SIZE_1280, 1, 2, 3, 6, FALSE, FPM_OK,  ""},
    /* FPM_512MB */ {FPM_BUF_SIZE_2K,   1, 2, 3, 6, FALSE, FPM_OK,  ""},
#endif
};
#elif (CHIP_VER >= RDP_GEN_100)
/* Until CRDP-262 is resolved only the only support set is: 1,2,4,8 */
fpm_cfg_t fpm_cfg_table[] = {
    /* TOTAL_FPM_TOKENS==CONST_INT_256K */
    /* FPM_16MB  */ {0,                 0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_MIN_SIZE_256MB},
    /* FPM_32MB  */ {0,                 0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_MIN_SIZE_256MB},
    /* FPM_64MB  */ {0,                 0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_MIN_SIZE_256MB},
    /* FPM_80MB  */ {0,                 0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_MIN_SIZE_256MB},
    /* FPM_128MB */ {0,                 0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_MIN_SIZE_256MB},
    /* FPM_160MB */ {0,                 0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_MIN_SIZE_256MB},
    /* FPM_256MB */ {FPM_BUF_SIZE_1K,   1, 2, 4, 8, TRUE,  FPM_OK,  ""},
    /* FPM_320MB */ {0,                 0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_512MB */ {FPM_BUF_SIZE_1K,   1, 2, 4, 8, FALSE, FPM_OK,  ""},
};
#else
#error "Unsupported FPM configuration"
#endif

/* ********************************* *
 * FPM Configurations for jumbo mode *
 * ********************************* */
 /* Note that only specific pool sizes are supported for each platform. */
#if (CHIP_VER < RDP_GEN_60)
fpm_cfg_t fpm_cfg_jumbo_table[] = {
    /* TOTAL_FPM_TOKENS==CONST_INT_64K */
    /* FPM_16MB  */ {0,                 0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_MIN_SIZE_32MB},
    /* FPM_32MB  */ {FPM_BUF_SIZE_2K,   1, 2, 4, 8, TRUE,  FPM_OK,  ""},
    /* FPM_64MB  */ {FPM_BUF_SIZE_2K,   1, 2, 4, 8, TRUE,  FPM_OK,  ""},
    /* FPM_80MB  */ {0,                 0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_128MB */ {FPM_BUF_SIZE_2K,   1, 2, 4, 8, FALSE, FPM_OK,  ""},
    /* FPM_160MB */ {0,                 0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_256MB */ {FPM_BUF_SIZE_2K,   1, 2, 4, 8, FALSE, FPM_ERR, FPM_MSG_MAX_SIZE_128MB},
    /* FPM_320MB */ {FPM_BUF_SIZE_2K,   0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_512MB */ {FPM_BUF_SIZE_2K,   1, 2, 4, 8, FALSE, FPM_ERR, FPM_MSG_MAX_SIZE_128MB},
};
#elif ((BCM_MAX_PKT_LEN_MTU_BASED > CONST_INT_2K) && (CHIP_VER == RDP_GEN_61))
fpm_cfg_t fpm_cfg_jumbo_table[] = {
    /* TOTAL_FPM_TOKENS==CONST_INT_128K */
    /* FPM_16MB  */ {0,                 0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_MIN_SIZE_64MB},
    /* FPM_32MB  */ {0,                 0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_MIN_SIZE_64MB},
    /* FPM_64MB  */ {FPM_BUF_SIZE_2K,   1, 2, 4, 8, TRUE,  FPM_OK,  ""},
    /* FPM_80MB  */ {0,                 0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_128MB */ {FPM_BUF_SIZE_2K,   1, 2, 4, 8, TRUE,  FPM_OK,  ""},
    /* FPM_160MB */ {0,                 0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_256MB */ {FPM_BUF_SIZE_2K,   1, 2, 4, 8, FALSE, FPM_OK, ""},
    /* FPM_320MB */ {0,                 0, 0, 0, 0, FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_512MB */ {0,                 1, 2, 4, 8, FALSE, FPM_ERR, FPM_MSG_MAX_SIZE_256MB},
};
#elif ((BCM_MAX_PKT_LEN_MTU_BASED > CONST_INT_2K) && (CHIP_VER >= RDP_GEN_62) && (CHIP_VER < RDP_GEN_100))
fpm_cfg_t fpm_cfg_jumbo_table[] = {
    /* TOTAL_FPM_TOKENS==CONST_INT_256K */
    /* FPM_16MB  */ {0,                 0, 0, 0, 0,  FALSE, FPM_ERR, FPM_MSG_MIN_SIZE_64MB},
    /* FPM_32MB  */ {0,                 0, 0, 0, 0,  FALSE, FPM_ERR, FPM_MSG_MIN_SIZE_64MB},
#if defined(BCM6888) || defined(BCM6837) || defined(BCM68375) || defined(BCM4918) || defined(CONFIG_BCM968565)
    /* Legacy platforms, up until and including 68565 A0 */
    /* FPM_64MB  */ {FPM_BUF_SIZE_512,  1, 2, 8, 20, TRUE,  FPM_OK,  ""},
    /* FPM_80MB  */ {FPM_BUF_SIZE_640,  1, 2, 8, 20, TRUE,  FPM_OK,  ""},
    /* FPM_128MB */ {FPM_BUF_SIZE_512,  1, 2, 8, 20, FALSE, FPM_OK,  ""},
    /* FPM_160MB */ {FPM_BUF_SIZE_640,  1, 2, 6, 20, FALSE, FPM_OK,  ""},
    /* FPM_256MB */ {FPM_BUF_SIZE_1K,   1, 2, 4, 20, FALSE, FPM_OK,  ""},
    /* FPM_320MB */ {FPM_BUF_SIZE_1280, 1, 2, 4, 8,  FALSE, FPM_OK,  ""},
    /* FPM_512MB */ {FPM_BUF_SIZE_2K,   1, 2, 4, 6,  FALSE, FPM_OK,  ""},
#else
    /* 68565 B0 and newer platforms */
    /* FPM_64MB  */ {FPM_BUF_SIZE_512,  1, 2, 6, 20, TRUE,  FPM_OK,  ""},
    /* FPM_80MB  */ {FPM_BUF_SIZE_640,  1, 2, 6, 20, TRUE,  FPM_OK,  ""},
    /* FPM_128MB */ {FPM_BUF_SIZE_512,  1, 2, 6, 20, FALSE, FPM_OK,  ""},
    /* FPM_160MB */ {FPM_BUF_SIZE_640,  1, 2, 6, 20, FALSE, FPM_OK,  ""},
    /* FPM_256MB */ {FPM_BUF_SIZE_1K,   1, 2, 4, 10, FALSE, FPM_OK,  ""},
    /* FPM_320MB */ {FPM_BUF_SIZE_1280, 1, 2, 4, 8,  FALSE, FPM_OK,  ""},
    /* FPM_512MB */ {FPM_BUF_SIZE_2K,   1, 2, 4, 6,  FALSE, FPM_OK,  ""},
#endif
};
#elif (CHIP_VER >= RDP_GEN_100)
/* Until CRDP-262 is resolved only the only support set is: 1,2,4,8 */
/* Since FPM→FPM_POOL_0→CFG1→ENABLE_JUMBO_SUPPORT isn't working x20 isn't supported */
fpm_cfg_t fpm_cfg_jumbo_table[] = {
    /* TOTAL_FPM_TOKENS==CONST_INT_256K */
    /* FPM_16MB  */ {0,                 0, 0, 0, 0,  FALSE, FPM_ERR, FPM_MSG_MIN_SIZE_256MB},
    /* FPM_32MB  */ {0,                 0, 0, 0, 0,  FALSE, FPM_ERR, FPM_MSG_MIN_SIZE_256MB},
    /* FPM_64MB  */ {0,                 0, 0, 0, 0,  FALSE, FPM_ERR, FPM_MSG_MIN_SIZE_256MB},
    /* FPM_80MB  */ {0,                 0, 0, 0, 0,  FALSE, FPM_ERR, FPM_MSG_MIN_SIZE_256MB},
    /* FPM_128MB */ {0,                 0, 0, 0, 0,  FALSE, FPM_ERR, FPM_MSG_MIN_SIZE_256MB},
    /* FPM_160MB */ {0,                 0, 0, 0, 0,  FALSE, FPM_ERR, FPM_MSG_MIN_SIZE_256MB},
    /* FPM_256MB */ {FPM_BUF_SIZE_2K,   1, 2, 4, 8,  TRUE,  FPM_OK,  ""},
    /* FPM_320MB */ {0,                 0, 0, 0, 0,  FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_512MB */ {FPM_BUF_SIZE_2K,   1, 2, 4, 8,  TRUE,  FPM_OK,  ""},
};
#else
fpm_cfg_t fpm_cfg_jumbo_table[] = {
    /* FPM_16MB  */ {0,                 0, 0, 0, 0,  FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_32MB  */ {0,                 0, 0, 0, 0,  FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_64MB  */ {0,                 0, 0, 0, 0,  FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_80MB  */ {0,                 0, 0, 0, 0,  FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_128MB */ {0,                 0, 0, 0, 0,  FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_160MB */ {0,                 0, 0, 0, 0,  FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_256MB */ {0,                 0, 0, 0, 0,  FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_320MB */ {0,                 0, 0, 0, 0,  FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
    /* FPM_512MB */ {0,                 0, 0, 0, 0,  FALSE, FPM_ERR, FPM_MSG_BAD_CONFIG},
};
#endif

static fpm_mem_size_t _get_fpm_mem_size_enum(uint32_t fpm_pool_memory_size)
{
    switch (fpm_pool_memory_size)
    {
        case CONST_INT_16M:
            return FPM_16MB;
            break;
        case CONST_INT_32M:
            return FPM_32MB;
            break;
        case CONST_INT_64M:
            return FPM_64MB;
            break;
        case CONST_INT_80M:
            return FPM_80MB;
            break;
        case CONST_INT_128M:
            return FPM_128MB;
            break;
        case CONST_INT_160M:
            return FPM_160MB;
            break;
        case CONST_INT_256M:
            return FPM_256MB;
            break;
        case CONST_INT_320M:
            return FPM_320MB;
            break;
        case CONST_INT_512M:
            return FPM_512MB;
            break;
        default:
            return FPM_ERROR;
    }
}
#endif /* ((CHIP_VER < RDP_GEN_100) && !defined(RUNNER_MPM_SUPPORT)) */

static int select_fpm_buf_size(dpi_params_t *dpi_params_ptr, uint32_t fpm_pool_memory_size)
{
#if !defined(RUNNER_MPM_SUPPORT)

    fpm_mem_size_t fpm_ix = _get_fpm_mem_size_enum(fpm_pool_memory_size);
    int b_use_jumbo_table = FALSE;
    fpm_cfg_t *p_fpm_cfg_table;

#if ((CHIP_VER < RDP_GEN_60 || !defined(CPU_RX_FROM_XFPM)) &&  BCM_MAX_PKT_LEN_MTU_BASED <= CONST_INT_2K)
    b_use_jumbo_table = FALSE;
#elif ((CHIP_VER >= RDP_GEN_60 && defined(CPU_RX_FROM_XFPM)))
    if (BCM_PKTBUF_SIZE <= CONST_INT_4K)
    {
        b_use_jumbo_table = FALSE;
    }
    else
    {
        b_use_jumbo_table = TRUE;
    }
#else
    b_use_jumbo_table = TRUE;
#endif

    /* Print information that affects the FPM configuration */
    BDMF_TRACE_NOTE("FPM jumbo %d based on: BCM_MAX_PKT_LEN_MTU_BASED %u, BCM_PKTBUF_SIZE %lu, CHIP_VER %d, TOTAL_FPM_TOKENS %d\n",
                    b_use_jumbo_table, BCM_MAX_PKT_LEN_MTU_BASED, BCM_PKTBUF_SIZE, CHIP_VER, TOTAL_FPM_TOKENS);

    if (fpm_ix == FPM_ERROR)
    {
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "ERROR: Invalid FPM configuration. fpm_ix %d, fpm_pool_memory_size %d\n", fpm_ix, fpm_pool_memory_size);
    }

    p_fpm_cfg_table = b_use_jumbo_table ? fpm_cfg_jumbo_table : fpm_cfg_table;

    if (p_fpm_cfg_table[fpm_ix].fpm_status)
    {
        /* Error or warning */
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Message for fpm_ix %d: %s\n", fpm_ix, p_fpm_cfg_table[fpm_ix].msg);
    }

    dpi_params_ptr->fpm_buf_size = p_fpm_cfg_table[fpm_ix].buf_size;
#if !defined(CONFIG_CRDP)
    dpi_params_ptr->fpm_buf_size_mode = (fpm_ix == FPM_160MB || fpm_ix == FPM_320MB) ? 1 : 0;
#endif
    dpi_params_ptr->fpm_pool_size_tokens_set = FPM_CFG_TO_POOL_SET(p_fpm_cfg_table[fpm_ix]);
    dpi_params_ptr->fpm_pool_memory_size = fpm_pool_memory_size;

    /* Print FPM configuration details */
#if !defined(CONFIG_CRDP)
    BDMF_TRACE_NOTE("FPM configuration: memory size 0x%x, buffer size mode %d, buffer_size %d, pool_size 0x%08x, reduce_tokens %d, fpm_ix %d\n",
        dpi_params_ptr->fpm_pool_memory_size, dpi_params_ptr->fpm_buf_size_mode, dpi_params_ptr->fpm_buf_size,
        dpi_params_ptr->fpm_pool_size_tokens_set, p_fpm_cfg_table[fpm_ix].reduce_tokens, fpm_ix);
#else
    BDMF_TRACE_NOTE("FPM configuration: memory size 0x%x, buffer_size %d, pool_size 0x%08x, reduce_tokens %d, fpm_ix %d\n",
        dpi_params_ptr->fpm_pool_memory_size, dpi_params_ptr->fpm_buf_size,
        dpi_params_ptr->fpm_pool_size_tokens_set, p_fpm_cfg_table[fpm_ix].reduce_tokens, fpm_ix);
#endif

    if (fpm_pool_memory_size < dpi_params_ptr->fpm_buf_size * TOTAL_FPM_TOKENS)
    {
        if (p_fpm_cfg_table[fpm_ix].reduce_tokens)
        {
            BDMF_TRACE_NOTE("The hardware is capable of supporting up to %d fpm tokens of %d bytes and utilizing more fpm memory than "
                            "%d bytes currently avalible. Current configuration will not utilize all the tokens.\n",
                TOTAL_FPM_TOKENS, dpi_params_ptr->fpm_buf_size, fpm_pool_memory_size);
        }
        else
        {
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "ERROR: TOTAL_FPM_TOKENS x%X of %d bytes exceeds available fpm memory pool of %d bytes."
                                              "That is unexpected\n",
                TOTAL_FPM_TOKENS, dpi_params_ptr->fpm_buf_size, fpm_pool_memory_size);
        }
    }

#else /* RUNNER_MPM_SUPPORT */
    int rc, token_size, token_total, pool_size[4];

    rc = mpm_ebuf_info_get(&token_size, &token_total, pool_size);
    if (rc)
        return rc;

    dpi_params_ptr->fpm_buf_size = token_size;
    dpi_params_ptr->fpm_pool_memory_size = token_size * token_total;

    /* the largest buffer size should be using MPM pool#3 */
    if ((token_size * pool_size[3]) < BCM_MAX_PKT_LEN_MTU_BASED)
        BDMF_TRACE_RET(BDMF_ERR_NORES, "Max token size too small for MTU size\n");
#endif

    return 0;
}

#if defined(BCM_DSL_XRDP)
extern uint32_t dt_ports_speed_get(struct device_node *port_handle);

static port_speed_e speed_to_port_speed_e(uint32_t speed)
{
    switch (speed)
    {
    case 1000:
        return PORT_1_GB;
    case 2500:
        return PORT_2_5_GB;
    case 5000:
        return PORT_5_GB;
    case 10000:
        return PORT_10_GB;
    case 25000:
        return PORT_25_GB;
    case 50000:
        return PORT_50_GB;
    default:
        break;
    }

    return PORT_SPEED_UNKNOWN;
}
#elif (defined(BCM6888) || defined(BCM6837) || defined(BCM68375) || defined(BCM68565) || \
       defined(BCM68565B0) || defined(BCM6885) || defined(BCM33943)) && \
      (!defined(CONFIG_BCM_QEMU_SIM) && !defined(CONFIG_BRCM_QEMU))
extern uint32_t dt_ports_speed_get(uint32_t *ports_speeds);

static port_speed_e speed_to_port_speed_e(uint32_t speed)
{
    switch (speed)
    {
    case 1000:
        return PORT_1_GB;
    case 2500:
        return PORT_2_5_GB;
    case 5000:
        return PORT_5_GB;
    case 10000:
        return PORT_10_GB;
    case 25000:
        return PORT_25_GB;
    case 50000:
        return PORT_50_GB;

    default:
        break;
    }

    return 0;
}
#endif

#if (CHIP_VER >= RDP_GEN_100) && !defined(RDP_SIM)
static void rdpa_parse_lan_max_queues(char *buf, uint16_t *lan_queues, rdpa_qm_cfg_t *qm_cfg)
{
    /* LanMaxQueues format: "32,32,32,32" — max DS queue count per LAN port, index 0 = eth0, index 1 = eth1, etc.
     * Mapping from index to eth is resolved at lookup time via the port name */
    int port = 0;
    char *p = buf;
    while (*p && port < PROJ_DEFS_NUMBER_OF_EMACS)
    {
        uint16_t val = 0;
        while (*p >= '0' && *p <= '9')
            val = (uint16_t)(val * 10 + (*p++ - '0'));
        lan_queues[port] = val;
        if (port < (int)rdpa_emac__num_of)
            qm_cfg->max_lan_queues[port] = val;
        port++;
        if (*p == ',')
            p++;
    }
}
#endif

#if defined(BCM_DSL_XRDP)
static int rdpa_get_init_system_dt_params(rdpa_system_init_cfg_t  *init_cfg, uint32_t *emac_map, int *ext_sw_pid, uint32_t *ports_speeds)
{
    int rc = 0;
#if defined(CONFIG_BRCM_QEMU) || defined(CONFIG_BRCM_IKOS)
    *emac_map = 0xF;
#else
    struct device_node *np, *child, *child_p;
    const unsigned int *port_reg;
    uint32_t port_index;

    np = of_find_compatible_node(NULL, NULL, "brcm,enet");
    if (!np)
        return -1;

    for_each_available_child_of_node(np, child)
    {
        for_each_available_child_of_node(child, child_p)
        {
            port_reg = of_get_property(child_p, "reg", NULL);
            if (!port_reg)
                continue;

            port_index = be32_to_cpup(port_reg);
#if defined(BCM4918)
            /* 4918 XPORT setting skips #5, so XPORT#6 is BBH_RX#5 */
            if (port_index == 6)
                port_index = 5;
#endif

            if (of_property_read_bool(child_p, "management"))
                continue;

            if (strstr((char *)of_node_full_name(child_p), "fiber"))
                continue;

            *emac_map |= 1 << port_index;
            if (of_parse_phandle(child_p, "link", 0))
                *ext_sw_pid = port_index;
#if !defined(CONFIG_BCM_QEMU_SIM) &&  !defined(CONFIG_BRCM_QEMU) && !defined(CONFIG_BRCM_IKOS)
            ports_speeds[port_index] = dt_ports_speed_get(child_p);
#endif
        }
    }

    of_node_put(np);

#if defined(BCM6813)
    for_each_compatible_node(np, NULL, "brcm,bcaphy")
    {
        const char *m_type_str = of_get_property(np, "usxgmii-m-type", NULL);

        if (!m_type_str)
            continue;

        if (!strcasecmp(m_type_str, "10G-SXGMII"))
            init_cfg->usxgmiim_port_cfg = rdpa_usxgmiim_1_port;
        else if (!strcasecmp(m_type_str, "10G-DXGMII"))
            init_cfg->usxgmiim_port_cfg = rdpa_usxgmiim_2_port;
        else if (!strcasecmp(m_type_str, "10G-QXGMII"))
            init_cfg->usxgmiim_port_cfg = rdpa_usxgmiim_4_port;
        else if (!strcasecmp(m_type_str, "5G-SXGMII"))
            init_cfg->usxgmiim_port_cfg = rdpa_usxgmiim_1_port;
        else if (!strcasecmp(m_type_str, "5G-DXGMII"))
            init_cfg->usxgmiim_port_cfg = rdpa_usxgmiim_2_port;
        else if (!strcasecmp(m_type_str, "2.5G-SXGMII"))
            init_cfg->usxgmiim_port_cfg = rdpa_usxgmiim_1_port;
        break;
    }
#endif /* 6813 */
#endif

    BDMF_TRACE_INFO("system_dt_params: *emac_map=%x *ext_sw_pid=%d usxgmiim_cnt=%d\n", *emac_map, *ext_sw_pid, init_cfg->usxgmiim_port_cfg);
    return rc;
}

#if defined(TM_CORE_LOAD_BALANCING)
#ifndef CONFIG_BRCM_QEMU
static uint32_t two_digit_atoi(char *digits)
{
    if (digits[0] >= '0' && digits[0] <= '9')
    {
        if (digits[1] >= '0' && digits[1] <= '9')
            return (digits[0] - '0') * 10 + (digits[1] - '0');
        else
            return digits[0] - '0';
    }
    return 100; /* out of range */
}
#endif

static void rdpa_get_init_system_tm_core_port_map(rdpa_tm_core_emac_map *tm_core_emac_map_p,
    char *ports_tm_0_p, char *ports_tm_1_p)
{
#ifndef CONFIG_BRCM_QEMU
    uint32_t enabled_map_copy = tm_core_emac_map_p->enabled_map;
    uint32_t ports_mapped = 0;
    uint32_t port_index;
    uint8_t *p;
    int i, j;

    for (i = 0; i < 2; i++)
    {
        /* PSP PortsTm0 and PortsTm1 format example: P0,P1,P10 */
        p = (i == 0) ? ports_tm_0_p : ports_tm_1_p;
        while (*p)
        {
            while (*p != 'P' && *p != 'p' && *p != '\0')
                p++;
            if (*p == 'P' || *p == 'p')
            {
                p++;
                port_index = two_digit_atoi(p);

                /* the user configured port number must be less than the maximum port number,
                 * exist in the device tree port configuration and must have not already
                 * been configured */
                if ((port_index < TM_CORE_EMAC_MAP_MAX_PORTS) &&
                     ((1 << port_index) & tm_core_emac_map_p->enabled_map) &&
                    !((1 << port_index) & ports_mapped))
                {
                    if (i == 1)
                       tm_core_emac_map_p->core_map |= (1 << port_index);
                    else
                       tm_core_emac_map_p->core_map &= ~(1 << port_index);

                    enabled_map_copy &= ~(1 << port_index);
                    ports_mapped |= (1 << port_index);
                }
                else
                {
                    BDMF_TRACE_INFO("RUNNER TM PORT MAPPING: Error in TmPorts%cs string, Valid ports are: ", (i == 0) ? 'D' : 'U');
                    for (j = 0; j < TM_CORE_EMAC_MAP_MAX_PORTS; j++)
                    {
                        if ((1 << j) & tm_core_emac_map_p->enabled_map)
                            BDMF_TRACE_INFO("P%d ", j);
                    }
                    BDMF_TRACE_INFO("RUNNER TM PORT MAPPING: switching to automatic port mapping\n");
                    tm_core_emac_map_p->core_map = 0;
                    return;
                }
            }
            else /* end of string */
                break;
        }
    }

    if (enabled_map_copy)
    {
        BDMF_TRACE_INFO("RUNNER TM PORT MAPPING: Error, these ports are not assigned in PortsTm0 or PortsTm1: ");
        for (i = 0; i < TM_CORE_EMAC_MAP_MAX_PORTS; i++)
        {
            if ((1 << i) & enabled_map_copy)
                BDMF_TRACE_INFO("P%d ", i);
        }
        BDMF_TRACE_INFO("RUNNER TM PORT MAPPING: switching to automatic port mapping\n");
        tm_core_emac_map_p->core_map = 0;
        return;
    }

    BDMF_TRACE_INFO("RUNNER TM PORT MAPPING: Using TM port mapping from PortsTm0:\n");
    for (i = 0; i < TM_CORE_EMAC_MAP_MAX_PORTS; i++)
    {
        if (((1 << i) & tm_core_emac_map_p->enabled_map) && !((1 << i) & tm_core_emac_map_p->core_map))
            BDMF_TRACE_INFO("P%d ", i);
    }

    BDMF_TRACE_INFO("RUNNER TM PORT MAPPING: Using TM port mapping from PortsTm1:\n");
    for (i = 0; i < TM_CORE_EMAC_MAP_MAX_PORTS; i++)
    {
        if (((1 << i) & tm_core_emac_map_p->enabled_map) && ((1 << i) & tm_core_emac_map_p->core_map))
            BDMF_TRACE_INFO("P%d ", i);
    }
    
    tm_core_emac_map_p->tm_core_port_map_enable = 1;

#endif
}
#endif /* TM_CORE_LOAD_BALANCING */
#endif /* BCM_DSL_XRDP */


int rdp_get_init_params(rdpa_system_init_cfg_t *system_init_cfg)
{
    uint32_t fpm_pool_memory_size;
    int rc = 0;

    /* fetch the reserved-memory from device tree */
    if (BcmMemReserveGetByName(FPMPOOL_BASE_ADDR_STR, &dpi_params.rdp_ddr_pkt_base_virt, &dpi_params.rdp_ddr_pkt_base_phys, &fpm_pool_memory_size))
    {
        BDMF_TRACE_RET(BDMF_ERR_NOMEM, "Failed to get fpm_pool base address");
    }

    if (BcmMemReserveGetByName(RNRTBLS_BASE_ADDR_STR, &dpi_params.rdp_ddr_rnr_tables_base_virt, &dpi_params.rdp_ddr_rnr_tables_base_phys, &dpi_params.rnr_tables_mem_size))
    {
        BDMF_TRACE_RET(BDMF_ERR_NOMEM, "Failed to get runner_tables base address");
    }

#if IS_ENABLED(CONFIG_BCM_HW_FIREWALL)
    if (BcmMemReserveGetByName(DDOSTBLS_BASE_ADDR_STR, &dpi_params.rdp_ddr_ddos_tables_base_virt, &dpi_params.rdp_ddr_ddos_tables_base_phys, &dpi_params.ddos_tables_mem_size))
    {
        BDMF_TRACE_RET(BDMF_ERR_NOMEM, "Failed to get runner_tables base address");
    }
#endif

    /* remap all RU blocks to virtual space */
    remap_ru_blocks();

    rc = select_fpm_buf_size(&dpi_params, fpm_pool_memory_size);

    if (rc)
    {
        BDMF_TRACE_RET(BDMF_ERR_NODEV, "Failed to calculate fpm_buf_size %d\n", rc);
    }

    system_init_cfg->reserved_bufmem_size = fpm_pool_memory_size;
    system_init_cfg->used_bufmem_size = dpi_params.fpm_pool_memory_size;
    system_init_cfg->reserved_rnrmem_size = dpi_params.rnr_tables_mem_size;

#if defined(BCM_DSL_XRDP) 
    {
        uint32_t emac_map = 0;
        int ext_sw_pid = BP_NO_EXT_SW;
        uint32_t port_speeds[BBH_ID_NUM] = {};
        int i;

        rc = rdpa_get_init_system_dt_params(system_init_cfg, &emac_map, &ext_sw_pid, port_speeds);
        if (rc)
        {
            BDMF_TRACE_RET(BDMF_ERR_NODEV, "Failed to get sys_dt_params %d\n", rc);
        }

        system_init_cfg->enabled_emac = emac_map;
        system_init_cfg->runner_ext_sw_cfg.emac_id = (ext_sw_pid == BP_NO_EXT_SW) ? rdpa_emac_none : (rdpa_emac)ext_sw_pid;
        system_init_cfg->runner_ext_sw_cfg.enabled = (ext_sw_pid == BP_NO_EXT_SW) ? 0 : 1;

        for (i = 0; i < BBH_ID_NUM; i++)
        {
            dpi_params.port_profiles[i].port_speed = speed_to_port_speed_e(port_speeds[i]);
        }
    }
#elif (defined(BCM6888) || defined(BCM6837) || defined(BCM68375) || defined(BCM68565) || \
       defined(BCM68565B0) || defined(BCM6885) || defined(BCM33943)) && \
      !defined(CONFIG_BCM_QEMU_SIM) && !defined(CONFIG_BRCM_QEMU)
    {
        int i;
#if defined(BCM6885) || defined(BCM33943) || defined(BCM68565B0)
        uint32_t port_speeds[PORT_REG_NUM] = {};
#else
        uint32_t port_speeds[BBH_ID_NUM] = {};
#endif

        /* get port profile */
        dt_ports_speed_get(port_speeds);

#if defined(BCM6885) || defined(BCM33943)
        {
            for (i = 0; i < PORT_REG_NUM; i++)
            {
                dpi_params.port_profiles[i].port_enable = port_speeds[i] ? 1 : 0;
                dpi_params.port_profiles[i].port_speed = speed_to_port_speed_e(port_speeds[i]);
            }
        }
#elif defined(BCM68565B0)
        {
            for (i = 0; i < PORT_REG_NUM; i++)
            {
                uint8_t hw_idx = port_reg_to_lan_index(i);
                dpi_params.port_profiles[hw_idx].port_enable = port_speeds[i] ? 1 : 0;
                dpi_params.port_profiles[hw_idx].port_speed = speed_to_port_speed_e(port_speeds[i]);
            }
        }
#else
        for (i = 0; i < BBH_ID_NUM; i++)
        {
            dpi_params.port_profiles[i].port_enable = port_speeds[i] ? 1 : 0;
            dpi_params.port_profiles[i].port_speed = speed_to_port_speed_e(port_speeds[i]);
        }
#endif
    }
#endif

    return rc;
}
#endif

void rdpa_system_set_global_token_allocation_ug_on(uint8_t enable)
{
    dpi_params.fpm_token_allocation_user_mode = enable;
}

void rdpa_system_set_global_token_allocation(const rdpa_packet_buffer_cfg_t *pb_cfg)
{
    uint32_t total_dynamic_fpm_tokens = drv_xpm_get_num_of_dynamic_tokens();

#if !defined(BUFMNG_HW_RUNNER_SUPPORT)
    dpi_params.fpm_tokens_allocation.us_total_fpm_tokens = (total_dynamic_fpm_tokens * pb_cfg->ug_allocation.us_packet_buffer_alloc)/100;
    dpi_params.fpm_tokens_allocation.us_high_prio_rsv_percent = pb_cfg->us_prio_rsv_thrs.high_prio_buf_threshold;
    dpi_params.fpm_tokens_allocation.us_excl_prio_rsv_percent = pb_cfg->us_prio_rsv_thrs.min_buf_rsv_threshold;
    dpi_params.fpm_tokens_allocation.ds_total_fpm_tokens = (total_dynamic_fpm_tokens * pb_cfg->ug_allocation.ds_packet_buffer_alloc)/100;
    dpi_params.fpm_tokens_allocation.ds_high_prio_rsv_percent = pb_cfg->ds_prio_rsv_thrs.high_prio_buf_threshold;
    dpi_params.fpm_tokens_allocation.ds_excl_prio_rsv_percent = pb_cfg->ds_prio_rsv_thrs.min_buf_rsv_threshold;
    dpi_params.fpm_tokens_allocation.cpu_wlan_total_fpm_tokens = (total_dynamic_fpm_tokens * pb_cfg->ug_allocation.wlan_cpu_packet_buffer_alloc)/100;
    dpi_params.fpm_tokens_allocation.cpu_wlan_high_prio_rsv_percent = pb_cfg->wlan_prio_rsv_thrs.high_prio_buf_threshold;
    dpi_params.fpm_tokens_allocation.cpu_wlan_excl_prio_rsv_percent = pb_cfg->wlan_prio_rsv_thrs.excl_prio_buf_threshold;
#elif !defined(BUFMNG_HW_QM_SUPPORT)  /* runner only hw buffer management suport */
    dpi_params.fpm_tokens_allocation.us_total_fpm_tokens = (total_dynamic_fpm_tokens * pb_cfg->ug_allocation.us_packet_buffer_alloc)/100;
    dpi_params.fpm_tokens_allocation.us_high_prio_rsv_percent = pb_cfg->us_prio_rsv_thrs.high_prio_buf_threshold;
    dpi_params.fpm_tokens_allocation.us_excl_prio_rsv_percent = pb_cfg->us_prio_rsv_thrs.min_buf_rsv_threshold;
    dpi_params.fpm_tokens_allocation.ds_total_fpm_tokens = (total_dynamic_fpm_tokens * pb_cfg->ug_allocation.ds_packet_buffer_alloc)/100;
    dpi_params.fpm_tokens_allocation.ds_high_prio_rsv_percent = pb_cfg->ds_prio_rsv_thrs.high_prio_buf_threshold;
    dpi_params.fpm_tokens_allocation.ds_excl_prio_rsv_percent = pb_cfg->ds_prio_rsv_thrs.min_buf_rsv_threshold;
    dpi_params.fpm_tokens_allocation.cpu_wlan_total_fpm_tokens = (total_dynamic_fpm_tokens * pb_cfg->ug_allocation.wlan_cpu_packet_buffer_alloc)/100;
    dpi_params.bufmng_group_allocation.wlan_rsv_fpm_tokens = (total_dynamic_fpm_tokens * pb_cfg->bufmng_rsv_thrs.wlan_group_rsv_threshold)/100;
    dpi_params.bufmng_group_allocation.wlan_max_fpm_tokens = (total_dynamic_fpm_tokens * pb_cfg->bufmng_max_thrs.wlan_group_max_threshold)/100;
#else /* QM hw bufffer management suport */
    dpi_params.bufmng_group_allocation.wlan_rsv_fpm_tokens = (total_dynamic_fpm_tokens * pb_cfg->bufmng_rsv_thrs.wlan_group_rsv_threshold)/100;
    dpi_params.bufmng_group_allocation.wlan_max_fpm_tokens = (total_dynamic_fpm_tokens * pb_cfg->bufmng_max_thrs.wlan_group_max_threshold)/100;
    dpi_params.bufmng_group_allocation.be1_rsv_fpm_tokens = (total_dynamic_fpm_tokens * pb_cfg->bufmng_rsv_thrs.BE1_group_rsv_threshold)/100;
    dpi_params.bufmng_group_allocation.be1_max_fpm_tokens = (total_dynamic_fpm_tokens * pb_cfg->bufmng_max_thrs.BE1_group_max_threshold)/100;
    dpi_params.bufmng_group_allocation.be2_rsv_fpm_tokens = (total_dynamic_fpm_tokens * pb_cfg->bufmng_rsv_thrs.BE2_group_rsv_threshold)/100;
    dpi_params.bufmng_group_allocation.be2_max_fpm_tokens = (total_dynamic_fpm_tokens * pb_cfg->bufmng_max_thrs.BE2_group_max_threshold)/100;
    dpi_params.bufmng_group_allocation.phy_rsv_fpm_tokens = (total_dynamic_fpm_tokens * pb_cfg->bufmng_rsv_thrs.wired_group_rsv_threshold)/100;
    dpi_params.bufmng_group_allocation.phy_max_fpm_tokens = (total_dynamic_fpm_tokens * pb_cfg->bufmng_max_thrs.wired_group_max_threshold)/100;
#endif
}

#if !defined(BUFMNG_HW_QM_SUPPORT)
void rdpa_system_group_allocation_defaults_set(uint8_t us, uint8_t ds, uint8_t wlan)
{
    rdpa_packet_buffer_cfg_t *packet_buffer_cfg = _rdpa_system_packet_buffer_cfg_get();

    packet_buffer_cfg->ug_allocation.us_packet_buffer_alloc = us;
    packet_buffer_cfg->ug_allocation.ds_packet_buffer_alloc = ds;
    packet_buffer_cfg->ug_allocation.wlan_cpu_packet_buffer_alloc = wlan;
    rdpa_system_set_global_token_allocation(packet_buffer_cfg);
}
#endif

#if defined(BUFMNG_HW_RUNNER_SUPPORT)
void rdpa_system_bufmng_allocation_defaults_set(void)
{
    rdpa_packet_buffer_cfg_t *packet_buffer_cfg = _rdpa_system_packet_buffer_cfg_get();
#if !defined(CONFIG_CPU_RX_FROM_XPM)
        /* reserve only for DHD radios */
    if (dpi_params.num_of_dhd_radios)
#else
        /* reserve for NIC/DHD radios */
    if (dpi_params.num_of_wlan_ports)
#endif
    {
        packet_buffer_cfg->bufmng_rsv_thrs.wlan_group_rsv_threshold = WLAN_GROUP_RSV_TOKENS_PERCENTAGE;
        packet_buffer_cfg->bufmng_max_thrs.wlan_group_max_threshold = WLAN_GROUP_MAX_TOKENS_PERCENTAGE;
    }
    else
    {
        packet_buffer_cfg->bufmng_rsv_thrs.wlan_group_rsv_threshold = 0;
        packet_buffer_cfg->bufmng_max_thrs.wlan_group_max_threshold = 0;
    }
#if defined(BUFMNG_HW_QM_SUPPORT)
    {
        packet_buffer_cfg->bufmng_rsv_thrs.BE1_group_rsv_threshold = BE1_GROUP_RSV_TOKENS_PERCENTAGE;
        packet_buffer_cfg->bufmng_max_thrs.BE1_group_max_threshold = BE1_GROUP_MAX_TOKENS_PERCENTAGE;
        packet_buffer_cfg->bufmng_rsv_thrs.BE2_group_rsv_threshold = BE2_GROUP_RSV_TOKENS_PERCENTAGE;
        packet_buffer_cfg->bufmng_max_thrs.BE2_group_max_threshold = BE2_GROUP_MAX_TOKENS_PERCENTAGE;
        packet_buffer_cfg->bufmng_rsv_thrs.wired_group_rsv_threshold = WIRED_GROUP_RSV_TOKENS_PERCENTAGE;
        packet_buffer_cfg->bufmng_max_thrs.wired_group_max_threshold = WIRED_GROUP_MAX_TOKENS_PERCENTAGE;
    }
#endif

    rdpa_system_set_global_token_allocation(packet_buffer_cfg);
}
#endif

int system_data_path_init(void)
{
    const rdpa_system_init_cfg_t *system_init = _rdpa_system_init_cfg_get();
    const rdpa_system_cfg_t *system_cfg = _rdpa_system_cfg_get();
    const rdpa_qm_cfg_t *qm_cfg = _rdpa_system_qm_cfg_get();
    rdpa_packet_buffer_cfg_t *packet_buffer_cfg = _rdpa_system_packet_buffer_cfg_get();
    rdpa_natc_tbl_cfg_t *natc_tbl_cfg = _rdpa_system_natc_tbl_cfg_get();
    natc_config_t natc_cfg;
    int tbl_idx, num_natc_tbl = 0;
    int rc;
    uint32_t used_table_names;
    int natc_id;

    rc = rdp_get_init_params((rdpa_system_init_cfg_t *)system_init);
    if (rc)
    {
        BDMF_TRACE_RET(rc, "Failed to rdp_get_init_params");
    }


#if (defined(RDP_SIM) || defined(CONFIG_BRCM_QEMU))
#if defined(RDP_SIM) && (CHIP_VER >= RDP_GEN_100)
    if (!sim_platform_using_emu())
#endif
        set_default_reg_values();
#endif

#if defined(CONFIG_BRCM_QEMU)
    dpi_params.bbh_id_gbe_wan = rdpa_emac3;
#endif
    dpi_params.max_pkt_size = system_cfg->def_max_pkt_size;
    dpi_params.headroom_size = system_cfg->headroom_size;
    dpi_params.bcmsw_tag = (bcm_tag_t)system_init->runner_ext_sw_cfg.type;
    dpi_params.number_of_ds_queues = qm_cfg->number_of_ds_queues;
    dpi_params.number_of_us_queues = qm_cfg->number_of_us_queues;
    dpi_params.number_of_service_queues = qm_cfg->number_of_service_queues;
#if (CHIP_VER >= RDP_GEN_100)
    dpi_params.number_of_cpu_rx_gsu_queues = qm_cfg->number_of_cpu_rx_gsu_queues;
    dpi_params.number_of_lan_port = PROJ_DEFS_NUMBER_OF_EMACS;
    {
        int qi, n = MIN((int)rdpa_emac__num_of, PROJ_DEFS_NUMBER_OF_EMACS);
        for (qi = 0; qi < n; qi++)
            dpi_params.max_lan_queues[qi] = qm_cfg->max_lan_queues[qi];
        for (; qi < PROJ_DEFS_NUMBER_OF_EMACS; qi++)
            dpi_params.max_lan_queues[qi] = 0;
    }
#endif
    dpi_params.active_pon_ports_count = 0;
#if !defined(BCM_DSL_XRDP)
    if (system_init->iptv_table_size == rdpa_table_1024_entries)
    {
#if defined(BCM6846)
        dpi_params.iptv_table_size =  hash_max_512_entries_per_engine;
        dpi_params.arl_table_size =  hash_max_256_entries_per_engine; 
#elif defined(BCM6858)
        dpi_params.iptv_table_size =  hash_max_256_entries_per_engine;
        dpi_params.arl_table_size =  hash_max_256_entries_per_engine;
#else /* BCM6856 */
        dpi_params.iptv_table_size =  hash_max_256_entries_per_engine;
        dpi_params.arl_table_size =  hash_max_128_entries_per_engine; 
#endif
    }
    else /* iptv_table_size = rdpa_table_256_entries */
    {
#if defined(BCM6846)
        dpi_params.iptv_table_size =  hash_max_128_entries_per_engine;
        dpi_params.arl_table_size =  hash_max_512_entries_per_engine; 
#elif defined(BCM6858)  /* 1K for each table */
        dpi_params.iptv_table_size =  hash_max_256_entries_per_engine;
        dpi_params.arl_table_size =  hash_max_256_entries_per_engine;
#else /* BCM6856 */
        dpi_params.iptv_table_size =  hash_max_64_entries_per_engine;
        dpi_params.arl_table_size =  hash_max_256_entries_per_engine; 
#endif
    }
#else /* 63158 */
    /* TODO: Understand the logic about Hash Engine usage; For now fix at 256 */
    dpi_params.iptv_table_size =  hash_max_256_entries_per_engine;
#endif

#ifndef RDP_SIM
#if defined(BCM6858)
    /* TODO 6888 - can have multiple xfi ports */
    dpi_params.xfi_port = dt_xfi_port_get();
#endif 

#endif    

#ifndef RDP_SIM
    dpi_params.dhd_offload_bitmask = system_init->dhd_offload_bitmask;
#else
    /* for RDP_SIM default offload - all radios enabled */
    dpi_params.dhd_offload_bitmask = 0xff;

#if (CHIP_VER >= RDP_GEN_100)
    if (sim_platform_using_emu())
        /* for EMU UT fpm_pool_memory_size = 256M */
        dpi_params.fpm_pool_memory_size = EXTENDED_FPM_DDR_SEGMENT_SIZE; 
    else
#endif
        dpi_params.fpm_pool_memory_size = FPM_DDR_SEGMENT_SIZE; /* for UT fpm_pool_memory_size = 128M */

#endif
#if defined(BCM6813)
    dpi_params.bbh_tx_port_cfg = system_init->usxgmiim_port_cfg;
#endif
    /* Set dpi_param.emac bit map based on dt scan result */
    dpi_params.tm_core_emac_map.enabled_map = system_init->enabled_emac;
#if defined(TM_CORE_LOAD_BALANCING) && !defined(RDP_SIM)
    {
        /* Check PSP command PortsTm core assignment */
        rdpa_tm_core_emac_map *tm_core_emac_map = &dpi_params.tm_core_emac_map;
        char ports_tm_0[48] = {};
        char ports_tm_1[48] = {};

        if (kerSysScratchPadGet(RUNNER_PORTS_TM_0, ports_tm_0, sizeof(ports_tm_0)) > 0 &&
            kerSysScratchPadGet(RUNNER_PORTS_TM_1, ports_tm_1, sizeof(ports_tm_1)) > 0)
        {
            rdpa_get_init_system_tm_core_port_map(tm_core_emac_map, ports_tm_0, ports_tm_1);
        }
    }
#endif
#if (CHIP_VER >= RDP_GEN_100) && !defined(RDP_SIM)
    {
        /* Check LanMaxQueues for per-port DS queue */
        char lan_max_queues_buf[48] = {};
        if (kerSysScratchPadGet(RDPA_LAN_MAX_QUEUES_PSP_KEY, lan_max_queues_buf,
                                sizeof(lan_max_queues_buf)) > 0)
        {
            rdpa_parse_lan_max_queues(lan_max_queues_buf, dpi_params.max_lan_queues,
                                     (rdpa_qm_cfg_t *)qm_cfg);
        }
    }
#endif

    rc = data_path_init(&dpi_params);
    if (rc)
        BDMF_TRACE_RET(-1, "Failed to data path init\n");
    rdpa_system_set_global_token_allocation(packet_buffer_cfg);
    drv_xpm_bufmng_db_reset();

#ifdef TM_CORE_LOAD_BALANCING
    /* number of queues are updated in data_path_init */
    ((rdpa_qm_cfg_t *)qm_cfg)->number_of_queue_tm_core_0 = dpi_params.number_of_ds_queues;
    ((rdpa_qm_cfg_t *)qm_cfg)->number_of_queue_tm_core_1 = dpi_params.number_of_us_queues;
    ((rdpa_qm_cfg_t *)qm_cfg)->number_of_service_queues = dpi_params.number_of_service_queues;
#endif
#if (CHIP_VER >= RDP_GEN_100)
    {
        /* Reflect final per-port queue allocation back into qm_cfg */
        int qi, n = MIN((int)rdpa_emac__num_of, PROJ_DEFS_NUMBER_OF_EMACS);
        bcmos_bool any_nonzero = BCMOS_FALSE;
        for (qi = 0; qi < n; qi++)
        {
            ((rdpa_qm_cfg_t *)qm_cfg)->max_lan_queues[qi] = dpi_params.max_lan_queues[qi];
            if (dpi_params.max_lan_queues[qi])
                any_nonzero = BCMOS_TRUE;
        }
        if (!any_nonzero && dpi_params.number_of_lan_port)
        {
            uint16_t default_per_port = dpi_params.number_of_ds_queues / dpi_params.number_of_lan_port;
            for (qi = 0; qi < n; qi++)
                ((rdpa_qm_cfg_t *)qm_cfg)->max_lan_queues[qi] = default_per_port;
        }
    }
#endif

    ((rdpa_system_init_cfg_t *)system_init)->used_rnrmem_size = dpi_params.rnr_tables_mem_used;

    used_table_names = 0;
    for (tbl_idx = 0; tbl_idx < RDD_NATC_NUM_TABLES; tbl_idx++)
    {
        natc_tbl_cfg[tbl_idx].number_of_entries = 0;
        natc_tbl_cfg[tbl_idx].table_name = rdpa_natc_table_name_invalid;
    }

    for (natc_id = 0; natc_id < NUM_OF_NATC_ENGINES; natc_id++)
    {
        if (drv_natc_cfg_get(natc_id, &natc_cfg))
            continue;
        for (tbl_idx = 0; tbl_idx < RDD_NATC_NUM_TABLES; tbl_idx++)
        {
            /* next part is to read each table only once, not matter if it defined only in natc0 or natc1*/
            if (used_table_names & (1 << natc_cfg.tbl_cfg[tbl_idx].table_name))
                continue; /* skip already had it*/
            else
                used_table_names |= (1 << natc_cfg.tbl_cfg[tbl_idx].table_name);

            if (natc_cfg.tbl_en_mask & (0x1 << tbl_idx))
            {
                num_natc_tbl++;
                natc_tbl_cfg[tbl_idx].table_name = natc_cfg.tbl_cfg[tbl_idx].table_name;
                natc_tbl_cfg[tbl_idx].number_of_entries = natc_cfg.tbl_cfg[tbl_idx].tbl_entry_num;
                natc_tbl_cfg[tbl_idx].key_size = natc_cfg.tbl_cfg[tbl_idx].key_len;
                natc_tbl_cfg[tbl_idx].result_size = natc_cfg.tbl_cfg[tbl_idx].res_len;
                natc_tbl_cfg[tbl_idx].size_of_table = natc_cfg.tbl_cfg[tbl_idx].key_tbl_size +
                                                    natc_cfg.tbl_cfg[tbl_idx].res_tbl_size;
                natc_tbl_cfg[tbl_idx].memory_shared_mask = natc_cfg.tbl_cfg[tbl_idx].memory_shared_mask;
            }
        }
    }

    ((rdpa_system_init_cfg_t *)system_init)->number_of_natc_tables = num_natc_tbl;

#ifndef RDP_SIM
    /*increase UBUS credits for QUAD0 towards MEMC where all CPU Rx/Tx processing is done*/
#if (CHIP_VER < RDP_GEN_100) /* CRDP-TODO */ && !defined(BCM4918)
    ag_drv_rnr_quad_ext_flowctrl_config_token_val_set(0, UBUS_PORT_ID_MEMC, 8);
#endif
/* XXX: need to implement 6836 */
#endif

#ifdef PRINT_RUNNER_REGS
    print_reg_values();
#endif

    return 0;
}

int system_data_path_init_set_port_profile(bdmf_index index, bdmf_boolean port_enable, port_speed_e port_speed)
{
    dpi_params.port_profiles[index].port_enable = port_enable;
    dpi_params.port_profiles[index].port_speed = port_speed;
    return 0;
}

int system_data_path_init_fiber(rdpa_port_type port_type, rdpa_speed_type speed)
{
#if defined(BCM_DSL_XRDP)
    const rdpa_qm_cfg_t *qm_cfg = _rdpa_system_qm_cfg_get();
#endif

    switch (port_type)
    {
    case rdpa_port_gpon:
        data_path_init_fiber(MAC_TYPE_GPON, speed);
        break;
    case rdpa_port_epon:
        data_path_init_fiber(MAC_TYPE_EPON, speed);
        break;
    case rdpa_port_xgpon:
        data_path_init_fiber(MAC_TYPE_XGPON, speed);
        break;
#if (CHIP_VER < RDP_GEN_100) 
    case rdpa_port_xepon:
        data_path_init_fiber(MAC_TYPE_XEPON, speed);
        break;
    case rdpa_port_epon_ae:
#if (CHIP_VER < RDP_GEN_60) 
        data_path_init_fiber(MAC_TYPE_XEPON_AE, speed);
#else
        data_path_init_fiber(MAC_TYPE_XEPON, speed);
#endif
        break;

#else

    case rdpa_port_xepon:
        data_path_init_fiber(MAC_TYPE_XEPON, speed);
        break;

    case rdpa_port_emac_ae:
        data_path_init_fiber(MAC_TYPE_AE, speed);
        break;

    case rdpa_port_gspon:
        data_path_init_fiber(MAC_TYPE_GSPON, speed);
    break;

    case rdpa_port_hsp:
        data_path_init_fiber(MAC_TYPE_HSP, speed);
    break;

    case rdpa_port_gepon:
        data_path_init_fiber(MAC_TYPE_GEPON, speed);
    break;
#endif     
   
    default:
        bdmf_trace("RDPA wan type is not supported");
        return -1;
    }

#if defined(BCM_DSL_XRDP)
    /* number of US queues could be updated again in data_path_init_fiber */
    ((rdpa_qm_cfg_t *)qm_cfg)->number_of_queue_tm_core_1 = dpi_params.number_of_us_queues;
#endif

    return 0;
}

#if defined(BCM_DSL_XRDP)
int system_data_path_init_dsl(void)
{
    return data_path_init_dsl(MAC_TYPE_DSL); 
}
#endif

int system_data_path_init_gbe(rdpa_emac wan_emac)
{
    return data_path_init_gbe(wan_emac); 
}

int system_data_path_port_cfg_switch(m_port_cfg_t port_cfg)
{
#if (CHIP_VER < RDP_GEN_100)
#if CHIP_VER >= RDP_GEN_62
    return data_path_port_cfg_switch(port_cfg);
#endif
#endif
    return 0;
}

rdpa_bpm_buffer_size_t rdpa_bpm_buffer_size_get(void)
{
    return dpi_params.fpm_buf_size;
}

