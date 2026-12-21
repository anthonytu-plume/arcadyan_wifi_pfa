/*
* <:copyright-BRCM:2013-2015:proprietary:standard
*
*    Copyright (c) 2013-2015 Broadcom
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
 :>
*/

/*
 * rdpa_dhd_helper.c
 *
 *  DHD Helper driver
 */

#include "bdmf_dev.h"
#include "rdpa_api.h"
#include "rdpa_int.h"
#include "rdpa_common.h"
#include "rdd.h"
#include "rdd_dhd_helper.h"
#include "rdpa_platform.h"
#include "rdpa_dhd_helper_basic.h"
#include "rdpa_dhd_helper_ex.h"
#include "rdpa_rdd_inline.h"
#include "rdpa_cpu_ex.h"

bdmf_boolean tx_complete_host_send2dhd_flag = 0;

/* DHD Helper object */
bdmf_object_handle dhd_helper_obj[RDPA_MAX_DHD_OFFL_RADIOS];

bdmf_boolean llcsnap_enable[RDPA_MAX_DHD_OFFL_RADIOS];
void *dongle_wakeup_register[2];

/** This optional callback is called called at object init time
 *  before initial attributes are set.
 *  If function returns error code !=0, object creation is aborted
 */
static int dhd_helper_pre_init(struct bdmf_object *mo)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);

    memset(dhd_helper, 0, sizeof(dhd_helper_drv_priv_t));
    dhd_helper->cpu_data.cpu_port = rdpa_cpu_none;
    dhd_helper->cpu_data.exception_rxq = 0xff;

    return 0;
}



/** This optional callback is called at object init time
 * after initial attributes are set.
 * Its work is:
 * - make sure that all necessary attributes are set and make sense
 * - allocate dynamic resources if any
 * - assign object name if not done in pre_init
 * - finalise object creation
 * If function returns error code !=0, object creation is aborted
 */
static int dhd_helper_post_init(struct bdmf_object *mo)
{
    int rc;
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);

    if (dhd_helper->radio_idx < 0 || dhd_helper->radio_idx >= RDPA_MAX_DHD_OFFL_RADIOS)
        BDMF_TRACE_RET(BDMF_ERR_RANGE, "Radio index %ld is out of range\n", (long)dhd_helper->radio_idx);

    dhd_helper_obj[dhd_helper->radio_idx] = mo;
    llcsnap_enable[dhd_helper->radio_idx] = dhd_helper->init_cfg.add_llcsnap_header;
    flow_ring_format[dhd_helper->radio_idx] = dhd_helper->init_cfg.flow_ring_format & RDPA_DHD_FLOWRING_FORMAT_MASK;
    tx_cmpl_ext[dhd_helper->radio_idx] = (dhd_helper->init_cfg.flow_ring_format & RDPA_DHD_FLOWRING_FORMAT_EXT) ? 1 : 0;
    dongle_wakeup_register[0] = dhd_helper->init_cfg.dongle_wakeup_register_virt;
    dongle_wakeup_register[1] = dhd_helper->init_cfg.dongle_wakeup_register_2_virt;

    rc = dhd_helper_post_init_ex(mo);
    if (rc)
      return rc;

    /* set object name */
    snprintf(mo->name, sizeof(mo->name), "dhd_helper/radio_idx=%d", (int)dhd_helper->radio_idx);

    return 0;
}

static void dhd_helper_destroy(struct bdmf_object *mo)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_dhd_init_cfg_t cfg = {};
    
    if (dhd_helper->radio_idx < 0 || dhd_helper->radio_idx >= RDPA_MAX_DHD_OFFL_RADIOS)
    {
        return;
    }
    if (dhd_helper_obj[dhd_helper->radio_idx] != mo)
    {
        return;
    }

    dhd_helper_destroy_ex(mo);

    rdd_dhd_hlp_cfg(dhd_helper->radio_idx, &cfg, 0);
    dhd_helper_obj[dhd_helper->radio_idx] = NULL;
}


/** Send packet to dongle
 *
 * \param[in]   data        Packet data
 * \param[in]   length      Packet length
 * \param[in]   is_bpm      Additional TX post info
 * \return 0=OK or int error code\n
 */
int rdpa_dhd_helper_send_packet_to_dongle(void *data, uint32_t length, const rdpa_dhd_tx_post_info_t *info)
{
    return rdpa_dhd_helper_send_packet_to_dongle_ex(data, length, info);
}

#ifndef BDMF_DRIVER_GPL_LAYER
EXPORT_SYMBOL(rdpa_dhd_helper_send_packet_to_dongle);
#endif

/* "flush" attribute "write" callback */
static int dhd_helper_attr_flush_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    return dhd_helper_attr_flush_write_ex(mo, ad, index, val, size);
}

/* "update" attribute "write" callback */
static int dhd_helper_attr_update_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    return dhd_helper_attr_update_write_ex(mo, ad, index, val, size);
}


/* "flow_ring_enable" attribute "write" callback */
static int dhd_helper_attr_flow_ring_enable_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    uint32_t flow_ring_id = (uint32_t)index;

    if (flow_ring_id < 2)
        return BDMF_ERR_PARM;

    return dhd_helper_attr_flow_ring_enable_write_ex(mo, ad, index, val, size);
}

/* "rx_post_init" attribute "write" callback */
static int dhd_helper_attr_rx_post_init_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    return dhd_helper_attr_rx_post_init_write_ex(mo, ad, index, val, size);
}

/* "rx_post_uninit" attribute "write" callback */
static int dhd_helper_attr_rx_post_uninit_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    return dhd_helper_attr_rx_post_uninit_write_ex(mo, ad, index, val, size);
}

/* "rx_post_reinit" attribute "write" callback */
static int dhd_helper_attr_rx_post_reinit_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    return dhd_helper_attr_rx_post_reinit_write_ex(mo, ad, index, val, size);
}

/* "tx_complete_send2host" attribute "write" callback */
static int dhd_helper_tx_complete_host_send2dhd_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    return dhd_helper_tx_complete_host_send2dhd_write_ex(mo, ad, index, val, size);
}

/* "tx_complete_send2host" attribute "read" callback */
static int dhd_helper_tx_complete_host_send2dhd_read(struct bdmf_object *mo,
     struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    return dhd_helper_tx_complete_host_send2dhd_read_ex(mo, ad, index, val, size);
}

/* "dhd_helper_dhd_stat_read" attribute "read" callback */
static int dhd_helper_dhd_stat_read(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    return dhd_helper_dhd_stat_read_ex(mo, ad, index, val, size);
}

/* "ssid_tx_dropped_packets" attribute "read" callback */
static int dhd_helper_ssid_tx_dropped_packets_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    dhd_helper_ssid_tx_dropped_packets_read_ex(mo, ad, index, val, size);

    return 0;
}

/* "int_connect" attribute "write" callback */
static int dhd_helper_int_connect_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    return dhd_helper_int_connect_write_ex(mo, ad, index, val, size);
}

/* "aggregation_timeout" attribute "read" callback */
static int dhd_helper_aggregation_timeout_read(struct bdmf_object *mo,
     struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    uint8_t *aggregation_timeout = (uint8_t *)val;

    return rdd_dhd_helper_aggregation_timeout_get(dhd_helper->radio_idx, (int)index, aggregation_timeout);
}

/* "aggregation_timeout" attribute "write" callback */
static int dhd_helper_aggregation_timeout_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    uint8_t aggregation_timeout = *(uint8_t *)val;

    return rdd_dhd_helper_aggregation_timeout_set(dhd_helper->radio_idx, (int)index, aggregation_timeout);
}

/* "aggregation_size" attribute "read" callback */
static int dhd_helper_aggregation_size_read(struct bdmf_object *mo,
     struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    uint8_t *aggregation_size = (uint8_t *)val;

    return rdd_dhd_helper_aggregation_size_get(dhd_helper->radio_idx, (int)index, aggregation_size);
}

/* "aggregation_size" attribute "write" callback */
static int dhd_helper_aggregation_size_write(struct bdmf_object *mo,
     struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    uint8_t aggregation_size = *(uint8_t *)val;

    return rdd_dhd_helper_aggregation_size_set(dhd_helper->radio_idx, (int)index, aggregation_size);
}

/* "aggregation_timer" attribute "read" callback */
static int dhd_helper_aggregation_timer_read(struct bdmf_object *mo,
     struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    uint8_t *aggregation_timer = (uint8_t *)val;

    return rdd_dhd_helper_aggregation_timeout_get(dhd_helper->radio_idx, 0, aggregation_timer);
}

/* "aggregation_timer" attribute "write" callback */
static int dhd_helper_aggregation_timer_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    uint8_t aggregation_timer = *(uint8_t *)val;
    int ret = 0, i;

    for (i = 0; i < RDPA_MAX_AC; i++)
        ret |= rdd_dhd_helper_aggregation_timeout_set(dhd_helper->radio_idx, i, aggregation_timer);
    return ret;
}

/* "int_coalescing_amount" attribute "read" callback */
static int dhd_helper_int_coalescing_amount_read(struct bdmf_object *mo,
     struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    uint8_t *coalescing_amount = (uint8_t *)val;

    return rdd_dhd_helper_int_coalescing_amount_get(dhd_helper->radio_idx, coalescing_amount);
}

/* "coalescing_amount" attribute "write" callback */
static int dhd_helper_int_coalescing_amount_write(struct bdmf_object *mo,
     struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    uint8_t int_coalescing_amount = *(uint8_t *)val;

    return rdd_dhd_helper_int_coalescing_amount_set(dhd_helper->radio_idx, int_coalescing_amount);
}

/* "int_coalescing_timeout" attribute "read" callback */
static int dhd_helper_int_coalescing_timeout_read(struct bdmf_object *mo,
     struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    uint8_t *int_coalescing_timeout = (uint8_t *)val;

    return rdd_dhd_helper_int_coalescing_timeout_get(dhd_helper->radio_idx, int_coalescing_timeout);
}

/* "int_coalescing_timeout" attribute "write" callback */
static int dhd_helper_int_coalescing_timeout_write(struct bdmf_object *mo,
     struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    uint8_t int_coalescing_timeout = *(uint8_t *)val;

    return rdd_dhd_helper_int_coalescing_timeout_set(dhd_helper->radio_idx, int_coalescing_timeout);
}

const bdmf_attr_enum_table_t rdpa_fr_format_enum_table =
{
    .type_name = "rdpa_fr_format", .help = "flow Ring Format",
    .values = {
        {"cwi32", FR_FORMAT_WI_CWI32},        /**< CWI32 format */
        {"hwspc", FR_FORMAT_WI_HWSPC},        /**< HWSPC format */
        {NULL, 0}
    }
};

/* DHD initial configuration */
struct bdmf_aggr_type dhd_init_config_type =
{
    .name = "dhd_init_config", .struct_name = "rdpa_dhd_init_cfg_t",
    .help = "Initial DHD Configuration, includes base addresses of FlowRings and RD/WR Indexes arrays in DDR",
    .size = sizeof(rdpa_dhd_init_cfg_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "rx_post_flow_ring_base_addr", .help = "Base address of RX Post FlowRing",
            .size = sizeof(void *), .type = bdmf_attr_pointer,
            .offset = offsetof(rdpa_dhd_init_cfg_t, rx_post_flow_ring_base_addr)
        },
        { .name = "rx_post_flow_ring_base_phys_addr", .help = "Base physical address of RX Post FlowRing",
            .size = sizeof(uint64_t), .type = bdmf_attr_number,
            .offset = offsetof(rdpa_dhd_init_cfg_t, rx_post_flow_ring_base_phys_addr)
        },
        { .name = "tx_post_flow_ring_base_addr",
            .help = "Base Address of first (Fake) TX Post FlowRing (all rings are from same size)",
            .size = sizeof(void *), .type = bdmf_attr_pointer,
            .offset = offsetof(rdpa_dhd_init_cfg_t, tx_post_flow_ring_base_addr)
        },
        { .name = "rx_complete_flow_ring_base_addr", .help = "Base address of RX Complete FlowRing",
            .size = sizeof(void *), .type = bdmf_attr_pointer,
            .offset = offsetof(rdpa_dhd_init_cfg_t, rx_complete_flow_ring_base_addr)
        },
        { .name = "rx_complete_flow_ring_base_phys_addr", .help = "Base physical address of RX Complete FlowRing",
            .size = sizeof(uint64_t), .type = bdmf_attr_number,
            .offset = offsetof(rdpa_dhd_init_cfg_t, rx_complete_flow_ring_base_phys_addr)
        },
        { .name = "tx_complete_flow_ring_base_addr", .help = "Base address of TX Complete FlowRing",
            .size = sizeof(void *), .type = bdmf_attr_pointer,
            .offset = offsetof(rdpa_dhd_init_cfg_t, tx_complete_flow_ring_base_addr)
        },
        { .name = "tx_complete_flow_ring_base_phys_addr", .help = "Base physical address of TX Complete FlowRing",
            .size = sizeof(uint64_t), .type = bdmf_attr_number,
            .offset = offsetof(rdpa_dhd_init_cfg_t, tx_complete_flow_ring_base_phys_addr)
        },
        { .name = "r2d_wr_arr_base_addr", .help = "Base address of Runner-to-Dongle Write indexes array",
            .size = sizeof(void *), .type = bdmf_attr_pointer,
            .offset = offsetof(rdpa_dhd_init_cfg_t, r2d_wr_arr_base_addr)
        },
        { .name = "d2r_rd_arr_base_addr", .help = "Base address of Dongle-to-Runner Read indexes array",
            .size = sizeof(void *), .type = bdmf_attr_pointer,
            .offset = offsetof(rdpa_dhd_init_cfg_t, d2r_rd_arr_base_addr)
        },
        { .name = "r2d_rd_arr_base_addr", .help = "Base address of Dongle-to-Runner Read indexes array",
            .size = sizeof(void *), .type = bdmf_attr_pointer,
            .offset = offsetof(rdpa_dhd_init_cfg_t, r2d_rd_arr_base_addr)
        },
        { .name = "d2r_wr_arr_base_addr", .help = "Base address of Dongle-to-Runner Write indexes array",
            .size = sizeof(void *), .type = bdmf_attr_pointer,
            .offset = offsetof(rdpa_dhd_init_cfg_t, d2r_wr_arr_base_addr)
        },
        { .name = "tx_post_mgmt_arr_base_addr", .help = "Base address of TX-Post FlowRings management array",
            .size = sizeof(void *), .type = bdmf_attr_pointer,
            .offset = offsetof(rdpa_dhd_init_cfg_t, tx_post_mgmt_arr_base_addr)
        },
        { .name = "doorbell_isr", .help = "Doorbell ISR",
            .size = sizeof(void *), .type = bdmf_attr_pointer,
            .offset = offsetof(rdpa_dhd_init_cfg_t, doorbell_isr)
        },
        { .name = "doorbell_ctx", .help = "Doorbell ISR private context",
            .size = sizeof(void *), .type = bdmf_attr_pointer,
            .offset = offsetof(rdpa_dhd_init_cfg_t, doorbell_ctx)
        },
        { .name = "dongle_wakeup_register", .help = "Runner-to-Dongle Wakeup Register phy address", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_init_cfg_t, dongle_wakeup_register)
        },
        { .name = "add_llcsnap_header", .help = "Add LLCSNAP header to packet", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_init_cfg_t, add_llcsnap_header)
        },
        { .name = "flow_ring_format", .help = "Flow Ring format", .size = sizeof(uint8_t),
            .type = bdmf_attr_enum, .offset = offsetof(rdpa_dhd_init_cfg_t, flow_ring_format),
            .ts.enum_table = &rdpa_fr_format_enum_table
        },
        { .name = "dongle_wakeup_register_2", .help = "Runner-to-Dongle Wakeup Register 2 phy address", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_init_cfg_t, dongle_wakeup_register_2)
        },
        { .name = "dongle_wakeup_hwa", .help = "Doorbell iDMA is active", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_init_cfg_t, dongle_wakeup_hwa)
        },
        { .name = "dongle_wakeup_register_virt", .help = "Runner-to-Dongle Wakeup Register virt address", .size = sizeof(void *),
            .type = bdmf_attr_pointer, .offset = offsetof(rdpa_dhd_init_cfg_t, dongle_wakeup_register_virt)
        },
        { .name = "dongle_wakeup_register_2_virt", .help = "Runner-to-Dongle Wakeup Register 2 virt address", .size = sizeof(void *),
            .type = bdmf_attr_pointer, .offset = offsetof(rdpa_dhd_init_cfg_t, dongle_wakeup_register_2_virt)
        },
        { .name = "hbqd_mode", .help = "Host Back Queue Depth enabled", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_init_cfg_t, hbqd_mode)
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(dhd_init_config_type);


/* DHD initial configuration */
struct bdmf_aggr_type dhd_pcap_config_type =
{
    .name = "dhd_pcap_config", .struct_name = "rdpa_dhd_pcap_cfg_t",
    .help = "PCAP DHD Configuration",
    .size = sizeof(rdpa_dhd_pcap_cfg_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "rx_copy_en", .help = "Global PCAP rx copy enable", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_pcap_cfg_t, rx_copy_en)
        },
        { .name = "tx_copy_en", .help = "Global PCAP tx copy enable", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_pcap_cfg_t, tx_copy_en)
        },
        { .name = "pcap_max_len", .help = "Maximum packet length to copy", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_pcap_cfg_t, pcap_max_len)
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(dhd_pcap_config_type);

/* "pcap_cfg" attribute "write" callback */
static int dhd_helper_pcap_cfg_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
#ifdef DHD_PCAP_SUPPORT
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_dhd_pcap_cfg_t *pcap_data = (rdpa_dhd_pcap_cfg_t *)val;

    if (!pcap_data)
    {
        dhd_helper->pcap_cfg.rx_copy_en = 0;
        dhd_helper->pcap_cfg.tx_copy_en = 0;
        dhd_helper->pcap_cfg.pcap_max_len = 0;
    }
    else
    {
        dhd_helper->pcap_cfg.rx_copy_en = pcap_data->rx_copy_en;
        dhd_helper->pcap_cfg.tx_copy_en = pcap_data->tx_copy_en;
        dhd_helper->pcap_cfg.pcap_max_len = pcap_data->pcap_max_len;
    }

    dhd_helper_pcap_cfg_write_ex(dhd_helper);

    return 0;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

/* DHD initial configuration */
struct bdmf_aggr_type dhd_aqm_config_type =
{
    .name = "dhd_aqm_config", .struct_name = "rdpa_dhd_aqm_cfg_t",
    .help = "AQM DHD Configuration",
    .size = sizeof(rdpa_dhd_aqm_cfg_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "aqm_enable", .help = "radio AQM enable", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_aqm_cfg_t, aqm_enable)
        },
        { .name = "update_period", .help = "update probability in ms", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_aqm_cfg_t, update_period)
        },
        { .name = "target_delay", .help = "target delay in 100us units", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_aqm_cfg_t, target_delay)
        },
        { .name = "alpha_coeff", .help = "alpha in Q8.8 format", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_aqm_cfg_t, alpha_coeff)
        },
        { .name = "beta_coeff", .help = "beta in Q8.8 format", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_aqm_cfg_t, beta_coeff)
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(dhd_aqm_config_type);

/* "aqm_cfg" attribute "write" callback */
static int dhd_helper_aqm_cfg_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
#ifdef XRDP_WLAN_AQM
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_dhd_aqm_cfg_t *aqm_data = (rdpa_dhd_aqm_cfg_t *)val;

    if (!aqm_data)
    {
        dhd_helper->aqm_cfg.aqm_enable = 0;
        dhd_helper->aqm_cfg.update_period = 0;
        dhd_helper->aqm_cfg.target_delay = 0;
        dhd_helper->aqm_cfg.alpha_coeff = 0;
        dhd_helper->aqm_cfg.beta_coeff = 0;
    }
    else
    {
        dhd_helper->aqm_cfg.aqm_enable = aqm_data->aqm_enable;
        dhd_helper->aqm_cfg.update_period = aqm_data->update_period;
        dhd_helper->aqm_cfg.target_delay = aqm_data->target_delay;
        dhd_helper->aqm_cfg.alpha_coeff = aqm_data->alpha_coeff;
        dhd_helper->aqm_cfg.beta_coeff = aqm_data->beta_coeff;
    }

    dhd_helper_aqm_cfg_write_ex(dhd_helper);

    return 0;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

/* "aqm_cfg" attribute "read" callback */
static int dhd_helper_aqm_cfg_read(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    return dhd_helper_aqm_cfg_read_ex(mo, ad, index, val, size);
}

/* DHD L4S DualQ configuration */
struct bdmf_aggr_type dhd_l4s_config_type =
{
    .name = "dhd_l4s_config", .struct_name = "rdpa_dhd_l4s_cfg_t",
    .help = "L4S DualQ DHD Configuration",
    .size = sizeof(rdpa_dhd_l4s_cfg_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "l4s_enable", .help = "radio L4S enable", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_l4s_cfg_t, l4s_enable)
        },
        { .name = "l4s_weight", .help = "WDRR L-Queue weight (default 90)", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_l4s_cfg_t, l4s_weight)
        },
        { .name = "classic_weight", .help = "WDRR C-Queue weight (default 10)", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_l4s_cfg_t, classic_weight)
        },
        { .name = "l_mark_threshold", .help = "L-LAQM mark threshold in pkts (default 64)", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_l4s_cfg_t, l_mark_threshold)
        },
        { .name = "coupling_factor", .help = "Phase 2 Mode D k factor (default 0)", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_l4s_cfg_t, coupling_factor)
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(dhd_l4s_config_type);

/* "l4s_cfg" attribute "write" callback */
static int dhd_helper_l4s_cfg_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
#ifdef XRDP_WLAN_L4S
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_dhd_l4s_cfg_t *l4s_data = (rdpa_dhd_l4s_cfg_t *)val;

    if (!l4s_data)
    {
        dhd_helper->l4s_cfg.l4s_enable = 0;
        dhd_helper->l4s_cfg.l4s_weight = 0;
        dhd_helper->l4s_cfg.classic_weight = 0;
        dhd_helper->l4s_cfg.l_mark_threshold = 0;
        dhd_helper->l4s_cfg.coupling_factor = 0;
    }
    else
    {
        dhd_helper->l4s_cfg.l4s_enable = l4s_data->l4s_enable;
        dhd_helper->l4s_cfg.l4s_weight = l4s_data->l4s_weight;
        dhd_helper->l4s_cfg.classic_weight = l4s_data->classic_weight;
        dhd_helper->l4s_cfg.l_mark_threshold = l4s_data->l_mark_threshold;
        dhd_helper->l4s_cfg.coupling_factor = l4s_data->coupling_factor;
    }

    dhd_helper_l4s_cfg_write_ex(dhd_helper);

    return 0;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

/* "l4s_cfg" attribute "read" callback */
static int dhd_helper_l4s_cfg_read(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    return dhd_helper_l4s_cfg_read_ex(mo, ad, index, val, size);
}

/* DHD CPU Data configuration */
struct bdmf_aggr_type dhd_cpu_data_type =
{
    .name = "dhd_cpu_data", .struct_name = "rdpa_dhd_cpu_data_t",
    .help = "Initial DHD Configuration, includes base addresses of FlowRings and RD/WR Indexes arrays in DDR",
    .size = sizeof(rdpa_dhd_cpu_data_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "cpu_port", .help = "CPU Port object index", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_cpu_data_t, cpu_port)
        },
        { .name = "exception_rxq", .help = "Exception RX queue index", .type = bdmf_attr_number,
            .size = sizeof(uint8_t),
            .offset = offsetof(rdpa_dhd_cpu_data_t, exception_rxq),
        },
        { .name = "set_exception_tc_to_rxq", .help = "Set exception TC to Rx queue", .type = bdmf_attr_boolean,
            .size = sizeof(bdmf_boolean),
            .offset = offsetof(rdpa_dhd_cpu_data_t, set_exception_tc_to_rxq),
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(dhd_cpu_data_type);

/* "cpu_data" attribute "write" callback */
static int dhd_helper_cpu_data_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_dhd_cpu_data_t *cpu_data = (rdpa_dhd_cpu_data_t *)val;
    uint8_t rdd_cpu_rxq, rdd_cpu_intr;

    if (!cpu_data)
    {
        dhd_helper->cpu_data.exception_rxq = (uint8_t)BDMF_INDEX_UNASSIGNED;
        rdd_cpu_rxq = (uint8_t)BDMF_INDEX_UNASSIGNED;
        rdd_cpu_intr = (uint8_t)BDMF_INDEX_UNASSIGNED;

        dhd_helper_cpu_exception_rxq_set_ex(dhd_helper, rdd_cpu_rxq, rdd_cpu_intr, 1);
        dhd_helper->cpu_data.cpu_port = rdpa_cpu_none;
    }
    else
    {
        bdmf_object_handle cpu_obj;
        int rc;

        dhd_helper->cpu_data.cpu_port = cpu_data->cpu_port;
        dhd_helper->cpu_data.exception_rxq = cpu_data->exception_rxq;
        rc = rdpa_cpu_get(cpu_data->cpu_port, &cpu_obj);
        if (rc)
            return rc;

        rdd_cpu_rxq = cpu_rdd_rxq_idx_get((cpu_drv_priv_t *)bdmf_obj_data(cpu_obj), cpu_data->exception_rxq);
        rdd_cpu_intr = cpu_rdd_intr_idx_get((cpu_drv_priv_t *)bdmf_obj_data(cpu_obj), cpu_data->exception_rxq);
        bdmf_put(cpu_obj);

        dhd_helper_cpu_exception_rxq_set_ex(dhd_helper, rdd_cpu_rxq, rdd_cpu_intr, cpu_data->set_exception_tc_to_rxq);
    }


    return 0;
}

struct bdmf_aggr_type dhd_stat_data_type =
{
    .name = "dhd_stat_data", .struct_name = "rdpa_dhd_data_stat_t",
    .help = "DHD statistics per radio", .extra_flags = BDMF_ATTR_UNSIGNED,
    .size = sizeof(rdpa_dhd_data_stat_t),
    .extra_flags = BDMF_ATTR_UNSIGNED,
    .fields = (struct bdmf_attr[])
    {
        { .name = "dhd_rx_alloc_fail", .help = "DHD RX FPM allocation failure", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_rx_alloc_fail)
        },
        { .name = "dhd_tx_fpm_used", .help = "DHD TX FPM used", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_tx_fpm_used)
        },
        { .name = "dhd_rx_fpm_used", .help = "DHD RX FPM used", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_rx_fpm_used)
        },
        { .name = "dhd_tx_high_prio_fpm_used", .help = "DHD TX High Prio FPM used", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_tx_high_prio_fpm_used)
        },
        { .name = "dhd_tx_total_fpm_used", .help = "DHD TX total FPM used", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_tx_total_fpm_used)
        },
        { .name = "dhd_tx_fpm_drop", .help = "DHD TX FPM drop", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_tx_fpm_drop)
        },
        { .name = "dhd_tx_high_prio_fpm_drop", .help = "DHD TX high priority and mcast FPM drop", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_tx_high_prio_fpm_drop)
        },
        { .name = "dhd_tx_rdc_drop", .help = "DHD TX RDC drop", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_tx_rdc_drop)
        },
        { .name = "dhd_mcast_sbpm_drop", .help = "DHD MCAST SBPM drop", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_mcast_sbpm_drop)
        },
        { .name = "dhd_tx_fr_ac_bk_full", .help = "DHD TX feeder ring AC BK full", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_tx_fr_ac_bk_full)
        },
        { .name = "dhd_tx_fr_ac_be_full", .help = "DHD TX feeder ring AC BE full", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_tx_fr_ac_be_full)
        },
        { .name = "dhd_tx_fr_ac_vi_full", .help = "DHD TX feeder ring AC VI full", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_tx_fr_ac_vi_full)
        },
        { .name = "dhd_tx_fr_ac_vo_full", .help = "DHD TX feeder ring AC VO full", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_tx_fr_ac_vo_full)
        },
        { .name = "dhd_tx_fr_ac_bc_mc_full", .help = "DHD TX feeder ring AC BC/MC full", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_tx_fr_ac_bc_mc_full)
        },
        { .name = "dhd_tx_post_packets", .help = "DHD TX post packets",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_tx_post_packets)
        },
        { .name = "dhd_tx_complete_packets", .help = "DHD TX completed packets ",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_tx_complete_packets)
        },
        { .name = "dhd_rx_complete_packets", .help = "DHD RX completed packets",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_rx_complete_packets)
        },
        { .name = "dhd_tx_drop_packets", .help = "DHD TX total dropped packets",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_tx_drop_packets)
        },
        { .name = "dhd_tx_host_drop_packets", .help = "DHD TX host dropped packets",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_tx_host_drop_packets)
        },
        { .name = "dhd_bq_tx_drop_packets", .help = "DHD AQM dropped packets",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_bq_tx_drop_packets)
        },
        { .name = "dhd_fr_drop_packets", .help = "DHD FR dropped packets",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_fr_drop_packets)
        },
        { .name = "dhd_tx_cmpl_dummy_packets", .help = "DHD dummy TX completed packets",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_tx_cmpl_dummy_packets)
        },
        { .name = "dhd_tx_pcap_packets", .help = "DHD Tx PCAP packets",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_tx_pcap_packets)
        },
        { .name = "dhd_tx_pcap_drops", .help = "DHD Tx PCAP drops",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_tx_pcap_drops)
        },
        { .name = "dhd_rx_pcap_packets", .help = "DHD Rx PCAP packets",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_rx_pcap_packets)
        },
        { .name = "dhd_rx_pcap_drops", .help = "DHD Rx PCAP drops",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_dhd_data_stat_t, dhd_rx_pcap_drops)
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(dhd_stat_data_type);

/* FWSPC per-radio activation config */
struct bdmf_aggr_type dhd_fwspc_config_type =
{
    .name = "dhd_fwspc_config", .struct_name = "rdpa_fwspc_cfg_t",
    .help = "FWSPC activation config (writing it activates FWSPC for the radio)",
    .size = sizeof(rdpa_fwspc_cfg_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "int_id", .help = "wl-driver-allocated response interrupt id", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fwspc_cfg_t, int_id)
        },
        { .name = "ring_depth", .help = "SPC ring depth (power-of-2; 0=default)", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fwspc_cfg_t, ring_depth)
        },
        { .name = "etype0", .help = "ETYPE match 0", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fwspc_cfg_t, etype[0])
        },
        { .name = "etype1", .help = "ETYPE match 1", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fwspc_cfg_t, etype[1])
        },
        { .name = "etype2", .help = "ETYPE match 2", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fwspc_cfg_t, etype[2])
        },
        { .name = "etype3", .help = "ETYPE match 3", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fwspc_cfg_t, etype[3])
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(dhd_fwspc_config_type);

/* FWSPC per-radio statistics */
struct bdmf_aggr_type dhd_fwspc_stat_type =
{
    .name = "dhd_fwspc_stat", .struct_name = "rdpa_fwspc_stat_t",
    .help = "FWSPC statistics",
    .size = sizeof(rdpa_fwspc_stat_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "in_pdu", .help = "3a PDUs produced", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fwspc_stat_t, in_pdu) },
        { .name = "in_sdu", .help = "3a SDUs produced", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fwspc_stat_t, in_sdu) },
        { .name = "in_octet", .help = "3a octets", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fwspc_stat_t, in_octet) },
        { .name = "out_pdu", .help = "4b/2b PDUs consumed", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fwspc_stat_t, out_pdu) },
        { .name = "out_sdu", .help = "4b/2b SDUs consumed", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fwspc_stat_t, out_sdu) },
        { .name = "in_ring_full", .help = "in-req ring-full drops", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fwspc_stat_t, in_ring_full) },
        { .name = "out_ring_full", .help = "out-req ring-full drops", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fwspc_stat_t, out_ring_full) },
        { .name = "in_blocked", .help = "in-req blocked by fwspc_debug_mode validation", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fwspc_stat_t, in_blocked) },
        { .name = "out_blocked", .help = "out-req blocked by fwspc_debug_mode validation", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fwspc_stat_t, out_blocked) },
        { .name = "err_cnf_full", .help = "any cnf ring full (response throttled)", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fwspc_stat_t, err_cnf_full) },
        { .name = "frag_ovfl", .help = "3a: >8 frags in a PDU", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fwspc_stat_t, frag_ovfl) },
        { .name = "err_link_null", .help = "4b/2b: LDR link ptr 0 while still inside pdu_count", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fwspc_stat_t, err_link_null) },
        { .name = "next_nonzero", .help = "4b/2b: FTE next ptr nonzero", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fwspc_stat_t, next_nonzero) },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(dhd_fwspc_stat_type);

/* "fwspc_cfg" attribute "write" callback - activation step (opt-in per radio). */
static int dhd_helper_fwspc_cfg_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
#ifdef FWSPC_SUPPORT
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    const rdpa_fwspc_cfg_t *cfg = (const rdpa_fwspc_cfg_t *)val;

    dhd_helper->fwspc_cfg = *cfg;
    if (dhd_helper->fwspc_cfg.ring_depth == 0)
        dhd_helper->fwspc_cfg.ring_depth = RDPA_FWSPC_RING_DEPTH_DEFAULT;

    return dhd_helper_fwspc_cfg_write_ex(mo);
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif /* FWSPC_SUPPORT */
}

/* "fwspc_stat" attribute "read" callback */
static int dhd_helper_fwspc_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
#ifdef FWSPC_SUPPORT
    return dhd_helper_fwspc_stat_read_ex(mo, (rdpa_fwspc_stat_t *)val);
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif /* FWSPC_SUPPORT */
}

/* "fwspc_debug_mode" attribute "write" callback  */
static int dhd_helper_fwspc_debug_mode_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
#ifdef FWSPC_SUPPORT
    return dhd_helper_fwspc_debug_mode_write_ex(mo, *(const bdmf_boolean *)val);
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif /* FWSPC_SUPPORT */
}

/* Object attribute descriptors */
static struct bdmf_attr dhd_helper_attrs[] =
{
    { .name = "radio_idx", .help = "Radio Index", .size = sizeof(bdmf_index),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG | BDMF_ATTR_KEY,
        .type = bdmf_attr_number, .offset = offsetof(dhd_helper_drv_priv_t, radio_idx),
        .max_val = RDPA_MAX_DHD_OFFL_RADIOS - 1, .min_val = 0
    },
    { .name = "init_cfg", .help = "Initial DHD Configuration", .offset = offsetof(dhd_helper_drv_priv_t, init_cfg),
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "dhd_init_config",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG | BDMF_ATTR_MANDATORY,
    },
    { .name = "flush", .help = "Flush FlowRing", .size = sizeof(uint32_t),
        .flags = BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG | BDMF_ATTR_NOLOCK,
        .min_val = (DHD_RX_COMPLETE_RING_NUMBER + 1),
        .type = bdmf_attr_number, .write = dhd_helper_attr_flush_write
    },
    { .name = "flow_ring_enable", .help = "Enable/Disable FlowRing", .type = bdmf_attr_boolean,
        .array_size = RDPA_DHD_HELPER_NUM_OF_FLOW_RINGS,
        .flags = BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG | BDMF_ATTR_NOLOCK,
        .write = dhd_helper_attr_flow_ring_enable_write
    },
    { .name = "rx_post_init", .help = "RX Post init: allocate and push RX Post descriptors to Dongle",
        .size = sizeof(bdmf_boolean), .flags = BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG | BDMF_ATTR_NO_VALUE,
        .type = bdmf_attr_boolean, .write = dhd_helper_attr_rx_post_init_write
    },
    { .name = "ssid_tx_dropped_packets", .help = "SSID Dropped Packets",
        .type = bdmf_attr_number, .size = sizeof(uint32_t), .array_size = 16,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_NOLOCK | BDMF_ATTR_STAT,
        .read = dhd_helper_ssid_tx_dropped_packets_read
    },
    { .name = "aggregation_size", .help = "Number of packets to be aggregated on host side per AC",
        .type = bdmf_attr_number, .size = sizeof(uint8_t), .array_size = RDPA_MAX_AC,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = dhd_helper_aggregation_size_read, .write = dhd_helper_aggregation_size_write
    },
    { .name = "aggregation_timeout", .help = "Aggregation expiration timeout on host side per AC",
        .type = bdmf_attr_number, .size = sizeof(uint8_t), .array_size = RDPA_MAX_AC,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = dhd_helper_aggregation_timeout_read, .write = dhd_helper_aggregation_timeout_write
    },
    { .name = "aggregation_timer", .help = "Global Aggregation expiration timer on host (old implementation, keeping it for backward compatibility)",
        .type = bdmf_attr_number, .size = sizeof(uint8_t),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = dhd_helper_aggregation_timer_read, .write = dhd_helper_aggregation_timer_write
    },
    { .name = "int_connect", .help = "Connect interrupts",
        .type = bdmf_attr_boolean,
        .flags = BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG | BDMF_ATTR_NOLOCK,
        .write = dhd_helper_int_connect_write
    },
    { .name = "rx_post_uninit", .help = "RX Post uninit: free the buffers allocated in RX Post descriptors to Dongle",
        .size = sizeof(bdmf_boolean), .flags = BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG | BDMF_ATTR_NO_VALUE,
        .type = bdmf_attr_boolean, .write = dhd_helper_attr_rx_post_uninit_write,
    },
    { .name = "tx_complete_send2host", .help = "Global flag: Tx Complete HOST_BUFFER type send to DHD (0 - don't send, 1 - send)",
        .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = dhd_helper_tx_complete_host_send2dhd_read, .write = dhd_helper_tx_complete_host_send2dhd_write,
    },
    { .name = "cpu_data", .help = "DHD CPU Resources data",
        .offset = offsetof(dhd_helper_drv_priv_t, cpu_data),
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "dhd_cpu_data",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG | BDMF_ATTR_NO_NULLCHECK,
        .write = dhd_helper_cpu_data_write,
    },
    { .name = "dhd_stat", .help = "DHD statistics data per radio",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "dhd_stat_data",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_NOLOCK | BDMF_ATTR_STAT | BDMF_ATTR_NO_AUTO_GEN | BDMF_ATTR_WRITE,
        .read = dhd_helper_dhd_stat_read, .write = dhd_helper_dhd_stat_write_ex,
    },
    { .name = "rx_post_reinit", .help = "RX Post reinit: Refill RX Post ring",
        .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_NO_VALUE | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .write = dhd_helper_attr_rx_post_reinit_write,
    },
    { .name = "int_coalescing_amount", .help = "Amount of interrupt to coalesce (0 - disable)",
        .type = bdmf_attr_number, .size = sizeof(uint8_t), .min_val = 0, .max_val = 255,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_UNSIGNED | BDMF_ATTR_CONFIG,
        .read = dhd_helper_int_coalescing_amount_read, .write = dhd_helper_int_coalescing_amount_write,
    },
    { .name = "int_coalescing_timeout", .help = "Coalescing timeout in msec",
        .type = bdmf_attr_number, .size = sizeof(uint8_t), .min_val = 0, .max_val = 255,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_UNSIGNED | BDMF_ATTR_CONFIG,
        .read = dhd_helper_int_coalescing_timeout_read, .write = dhd_helper_int_coalescing_timeout_write,
    },
    { .name = "flow_ring_update", .help = "Update FlowRing", .size = sizeof(uint32_t),
        .flags = BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG | BDMF_ATTR_NOLOCK,
        .type = bdmf_attr_number, .write = dhd_helper_attr_update_write
    },
    { .name = "pcap_cfg", .help = "PCAP DHD Configuration", .offset = offsetof(dhd_helper_drv_priv_t, pcap_cfg),
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "dhd_pcap_config",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .write = dhd_helper_pcap_cfg_write,
    },
    { .name = "aqm_cfg", .help = "AQM DHD Configuration", .offset = offsetof(dhd_helper_drv_priv_t, aqm_cfg),
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "dhd_aqm_config",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = dhd_helper_aqm_cfg_read, .write = dhd_helper_aqm_cfg_write,
    },
    { .name = "l4s_cfg", .help = "L4S DualQ DHD Configuration", .offset = offsetof(dhd_helper_drv_priv_t, l4s_cfg),
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "dhd_l4s_config",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = dhd_helper_l4s_cfg_read, .write = dhd_helper_l4s_cfg_write,
    },
    { .name = "fwspc_active", .help = "FWSPC activation status for this radio (read-only)",
        .offset = offsetof(dhd_helper_drv_priv_t, fwspc_active),
        .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_READ,
    },
    { .name = "fwspc_debug_mode", .help = "Validate every FWSPC IN/OUT req and the WKBs it "
        "references before sending to the Runner; block and count on failure ",
        .offset = offsetof(dhd_helper_drv_priv_t, fwspc_debug_mode),
        .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .write = dhd_helper_fwspc_debug_mode_write,
    },
    { .name = "fwspc_cfg", .help = "FWSPC activation config (opt-in; write activates FWSPC for this radio)",
        .offset = offsetof(dhd_helper_drv_priv_t, fwspc_cfg),
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "dhd_fwspc_config",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .write = dhd_helper_fwspc_cfg_write,
    },
    { .name = "fwspc_stat", .help = "FWSPC statistics", .type = bdmf_attr_aggregate,
        .ts.aggr_type_name = "dhd_fwspc_stat",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_NOLOCK | BDMF_ATTR_STAT,
        .read = dhd_helper_fwspc_stat_read,
    },
    BDMF_ATTR_LAST
};

static int dhd_helper_drv_init(struct bdmf_type *drv);
static void dhd_helper_drv_exit(struct bdmf_type *drv);

struct bdmf_type dhd_helper_drv = {
    .name = "dhd_helper",
    .parent = "system",
    .description = "DHD Helper channel bundle",
    .drv_init = dhd_helper_drv_init,
    .drv_exit = dhd_helper_drv_exit,
    .pre_init = dhd_helper_pre_init,
    .post_init = dhd_helper_post_init,
    .destroy = dhd_helper_destroy,
    .extra_size = sizeof(dhd_helper_drv_priv_t),
    .aattr = dhd_helper_attrs,
    .max_objs = RDPA_MAX_DHD_OFFL_RADIOS,
    .flags = BDMF_DRV_FLAG_NOLOCK_ON_CREATE,
};
DECLARE_BDMF_TYPE(rdpa_dhd_helper, dhd_helper_drv);

extern void (*f_rdpa_dhd_helper_complete_wakeup)(uint32_t radio_idx, bdmf_boolean is_tx_complete);
extern int (*f_rdpa_dhd_helper_send_packet_to_dongle)(void *data, uint32_t length, const rdpa_dhd_tx_post_info_t *info);
extern void (*f_rdpa_dhd_helper_doorbell_interrupt_clear)(uint32_t radio_idx);
extern void (*f_rdpa_dhd_helper_wakeup_information_get)(rdpa_dhd_wakeup_info_t *wakeup_info);
extern int (*f_rdpa_dhd_helper_dhd_complete_ring_create)(uint32_t radio_idx, uint32_t ring_size);
extern int (*f_rdpa_dhd_helper_dhd_complete_ring_destroy)(uint32_t radio_idx, uint32_t ring_size);
extern int (*f_rdpa_dhd_helper_dhd_complete_message_get)(rdpa_dhd_complete_data_t *dhd_complete_info);
extern int (*f_rdpa_dhd_helper_dhd_pcap_packet_get)(rdpa_dhd_pcap_data_t *dhd_pcap_info);
extern int (*f_rdpa_fwspc_in_req_send)(uint32_t radio_idx, const rdpa_fwspc_msg_t *msg);
extern int (*f_rdpa_fwspc_out_req_send)(uint32_t radio_idx, const rdpa_fwspc_msg_t *msg);
extern int (*f_rdpa_fwspc_in_cnf_get)(uint32_t radio_idx, rdpa_fwspc_msg_t *msg);
extern int (*f_rdpa_fwspc_out_cnf_get)(uint32_t radio_idx, rdpa_fwspc_msg_t *msg);


void rdpa_dhd_helper_complete_wakeup(uint32_t radio_idx, bdmf_boolean is_tx_complete)
{
    rdd_dhd_helper_wakeup(radio_idx, is_tx_complete);
}

/* get wakeup information to propagate it dongle ( used for dingle to wake up runner directly */
void rdpa_dhd_helper_wakeup_information_get(rdpa_dhd_wakeup_info_t *wakeup_info)
{
    rdpa_dhd_helper_wakeup_information_get_ex(wakeup_info);
}

/* creates DHD Tx complete Ring with given size */
int rdpa_dhd_helper_dhd_complete_ring_create(uint32_t ring_idx, uint32_t ring_size)
{
    return rdpa_dhd_helper_dhd_complete_ring_create_ex(ring_idx, ring_size);
}

/* destroys DHD Tx complete Ring with given size */
int rdpa_dhd_helper_dhd_complete_ring_destroy(uint32_t ring_idx, uint32_t ring_size)
{
    return rdpa_dhd_helper_dhd_complete_ring_destroy_ex(ring_idx, ring_size);
}

/* gets next entry from DHD Tx complete Ring  */
int rdpa_dhd_helper_dhd_complete_message_get(rdpa_dhd_complete_data_t *dhd_complete_info)
{
    return rdpa_dhd_helper_dhd_complete_message_get_ex(dhd_complete_info);
}

/* gets next entry from DHD PCAP Tx/Rx Rings  */
int rdpa_dhd_helper_dhd_pcap_packet_get(rdpa_dhd_pcap_data_t *dhd_pcap_info)
{
    return rdpa_dhd_helper_dhd_pcap_packet_get_ex(dhd_pcap_info);
}

/* FWSPC datapath (GPL, hot path). SPC_IN = TxPost/3a (in-req/in-cnf rings);
 * SPC_OUT = cple 4b+2b (out-req/out-cnf rings).  */
int rdpa_fwspc_in_req_send(uint32_t radio_idx, const rdpa_fwspc_msg_t *msg)
{
#ifdef FWSPC_SUPPORT
    return rdpa_fwspc_in_req_send_ex(radio_idx, msg);
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

int rdpa_fwspc_out_req_send(uint32_t radio_idx, const rdpa_fwspc_msg_t *msg)
{
#ifdef FWSPC_SUPPORT
    return rdpa_fwspc_out_req_send_ex(radio_idx, msg);
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

int rdpa_fwspc_in_cnf_get(uint32_t radio_idx, rdpa_fwspc_msg_t *msg)
{
#ifdef FWSPC_SUPPORT
    return rdpa_fwspc_in_cnf_get_ex(radio_idx, msg);
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

int rdpa_fwspc_out_cnf_get(uint32_t radio_idx, rdpa_fwspc_msg_t *msg)
{
#ifdef FWSPC_SUPPORT
    return rdpa_fwspc_out_cnf_get_ex(radio_idx, msg);
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

void rdpa_dhd_helper_doorbell_interrupt_clear(uint32_t radio_idx)
{
    rdpa_dhd_helper_doorbell_interrupt_clear_ex(radio_idx);
}

/* Init/exit module. Cater for GPL layer */
static int dhd_helper_drv_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_dhd_helper_drv = rdpa_dhd_helper_drv;
    f_rdpa_dhd_helper_get = rdpa_dhd_helper_get;
    f_rdpa_dhd_helper_complete_wakeup = rdpa_dhd_helper_complete_wakeup;
    f_rdpa_dhd_helper_send_packet_to_dongle = rdpa_dhd_helper_send_packet_to_dongle;
    f_rdpa_dhd_helper_doorbell_interrupt_clear = rdpa_dhd_helper_doorbell_interrupt_clear;
    f_rdpa_dhd_helper_wakeup_information_get = rdpa_dhd_helper_wakeup_information_get;
    f_rdpa_dhd_helper_dhd_complete_ring_create = rdpa_dhd_helper_dhd_complete_ring_create;
    f_rdpa_dhd_helper_dhd_complete_ring_destroy = rdpa_dhd_helper_dhd_complete_ring_destroy;
    f_rdpa_dhd_helper_dhd_complete_message_get = rdpa_dhd_helper_dhd_complete_message_get;
    f_rdpa_dhd_helper_dhd_pcap_packet_get = rdpa_dhd_helper_dhd_pcap_packet_get;
    f_rdpa_fwspc_in_req_send = rdpa_fwspc_in_req_send;
    f_rdpa_fwspc_out_req_send = rdpa_fwspc_out_req_send;
    f_rdpa_fwspc_in_cnf_get = rdpa_fwspc_in_cnf_get;
    f_rdpa_fwspc_out_cnf_get = rdpa_fwspc_out_cnf_get;
#endif
    return 0;
}

static void dhd_helper_drv_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_dhd_helper_drv = NULL;
    f_rdpa_dhd_helper_get = NULL;
    f_rdpa_dhd_helper_complete_wakeup = NULL;
    f_rdpa_dhd_helper_send_packet_to_dongle = NULL;
    f_rdpa_dhd_helper_doorbell_interrupt_clear = NULL;
    f_rdpa_dhd_helper_wakeup_information_get = NULL;
    f_rdpa_dhd_helper_dhd_complete_ring_create = NULL;
    f_rdpa_dhd_helper_dhd_complete_ring_destroy = NULL;
    f_rdpa_dhd_helper_dhd_complete_message_get = NULL;
    f_rdpa_dhd_helper_dhd_pcap_packet_get = NULL;
    f_rdpa_fwspc_in_req_send = NULL;
    f_rdpa_fwspc_out_req_send = NULL;
    f_rdpa_fwspc_in_cnf_get = NULL;
    f_rdpa_fwspc_out_cnf_get = NULL;
#endif
}

/*
 * RDPA-Internal interface
 */

/***************************************************************************
 * Functions declared in auto-generated header
 **************************************************************************/
/** Get DHD helper object
 * \param[in] radio_idx_    Object key
 * \param[out] dhd_helper_obj    Object handle
 * \return    0=OK or error <0
 */
int rdpa_dhd_helper_get(bdmf_number radio_idx_, bdmf_object_handle *_obj_)
{
    if (!dhd_helper_obj[radio_idx_] || dhd_helper_obj[radio_idx_]->state == bdmf_state_deleted)
        return BDMF_ERR_NOENT;
    bdmf_get(dhd_helper_obj[radio_idx_]);
    *_obj_ = dhd_helper_obj[radio_idx_];
    return 0;
}

