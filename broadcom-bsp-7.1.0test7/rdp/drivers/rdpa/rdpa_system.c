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
* :>
*/


#include "bdmf_dev.h"
#include "rdpa_api.h"
#include "rdpa_int.h"
#include "rdpa_common.h"
#include "rdp_drv_qm.h"
#include "rdd_tcam_ic.h"
#if defined(CONFIG_RUNNER_CSO)
#include "rdd_cpu_rx_cso.h"
#endif
#if defined(BCM_PON_XRDP)
#include "rdd_init_pon_common.h"
#else
#include "rdd_init.h"
#endif

#include "rdd_common.h"
#include "rdp_version.h"
#include "rdpa_system_ex.h"
#include "rdpa_policer.h"
#include "rdpa_cpu_ex.h"
#ifdef XLIF_XRDP_BLOCK_READ
#include "xrdp_drv_xlif_xrdp0_ag.h"
#include "xrdp_drv_xlif_xrdp1_ag.h"
#if !defined(BCM68375) && !defined(BCM68565) && !defined(BCM68565B0)
#include "xrdp_drv_xlif_xrdp2_ag.h"
#endif /* #if !defined(BCM68375) && !defined(BCM68565) && !defined(BCM68565B0) */
#endif /* #ifdef XLIF_XRDP_BLOCK_READ */
#include "bcm_pkt_lengths.h"
#if (CHIP_VER == RDP_GEN_62) && defined(__KERNEL__) && \
    !defined(CONFIG_BCM_QEMU_SIM) && !defined(CONFIG_BRCM_QEMU)
#include "pmc/clk_rst.h"
#endif
#if !defined(BDMF_SYSTEM_SIM) && !defined(RDP_SIM)
#include <linux/cpumask.h>
#include <bcm_intr.h>
#endif

static unsigned int _get_rcs_version(char *ver);
static void _get_fw_version(system_drv_priv_t *system);

#if (CHIP_VER == RDP_GEN_62) && defined(__KERNEL__) && \
    !defined(CONFIG_BCM_QEMU_SIM) && !defined(CONFIG_BRCM_QEMU)
static int rdpa_xrdp_div_change_notify(struct notifier_block *nb, unsigned long action, void *data)
{
    system_power_mode_refresh();
    return NOTIFY_OK;
}
static struct notifier_block rdpa_xrdp_div_change_nb = {
    .notifier_call = rdpa_xrdp_div_change_notify,
};
#endif

struct bdmf_object *system_object;
int triple_tag_detect_ref_count = 0;
int num_wan = 0;
int num_lan = 0;

bdmf_object_handle ds_transparent_vlan_action;
bdmf_object_handle us_transparent_vlan_action;

/** This optional callback is called called at object init time
 *  before initial attributes are set.
 *  If function returns error code !=0, object creation is aborted
 */
extern int32_t rdpa_ic_gen_location_to_ic_table(int32_t location);
static int system_pre_init(struct bdmf_object *mo)
{
    int rc = 0;
    /* set object name */
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(mo);
    system_object = mo;

    system->sw_version.rdpa_version_major = RDP_VERSION_MAJOR;
    system->sw_version.rdpa_version_minor = RDP_VERSION_MINOR;
    system->sw_version.rdpa_version_branch = RDP_VERSION_BRANCH;
    system->sw_version.rdpa_version_sw_revision = _get_rcs_version(RDP_VERSION_SW);
    system->cfg.headroom_size = RDPA_DS_LITE_HEADROOM_SIZE;

    system->init_cfg.switching_mode = rdpa_switching_none;
    system->init_cfg.runner_ext_sw_cfg.enabled = 0;
    system->init_cfg.runner_ext_sw_cfg.emac_id = rdpa_emac_none;
    system->init_cfg.runner_ext_sw_cfg.type = rdpa_brcm_none;

    system->init_cfg.enabled_emac = 0;
#if defined(BCM6858)
    /* 6858 tables size are 1K (can't be changed)  */
    system->init_cfg.iptv_table_size = rdpa_table_1024_entries;
#else
    system->init_cfg.iptv_table_size = rdpa_table_256_entries;
#endif
    system->cfg.car_mode = 0;
    system->cfg.ic_dbg_stats = 0;
    system->cfg.force_dscp_to_pbit_us = 0;
    system->cfg.force_dscp_to_pbit_ds = 0;
    system->cfg.buffer_cong_mgmt = 0;
    system->cfg.fw_flush = 0;
    system->cfg.force_dscp_remark = 0;
    system->cfg.qos_mapping_mode  = rdpa_egress_pbit;
    system->cfg.disable_non_accel_sq = 0;

    system->cfg.def_max_pkt_size = BCM_MAX_PKT_LEN_MTU_BASED;
    system->cfg.inner_tpid = 0x8100;
    system->cfg.outer_tpid = 0x88a8;
    system->cfg.add_always_tpid = 0x0;
    system->cfg.options = 0;

    system->dp_bitmask[rdpa_dir_ds] = 0;
    system->dp_bitmask[rdpa_dir_us] = 0;

    system->high_prio_tc_thresh = rdpa_cpu_tc3;


    memset(system->tpids_detect, 0, sizeof(system->tpids_detect));

#if CHIP_VER >= RDP_GEN_60
    system->parser_cfg.dos_attack_detection = 1;
    system->dos_attack_cfg = 0;
#endif

    system->irq_alloc_bmap = 0;
    memset(system->rnr_irq, 0, sizeof(system->rnr_irq));

    rc = system_pre_init_ex(mo);

    return rc;
}

static unsigned int _get_rcs_version(char *ver)
{
    unsigned int v;

    if (sscanf(ver, "$Change: %u $", &v) != 1)
    {
        BDMF_TRACE_ERR("Failed to read rdpa_revison wrong src format %s\n", ver);
        v = 0;
    }
    return v;
}

extern char *rdpa_version_fw_0;
extern char *rdpa_version_fw_1;
extern char *rdpa_version_fw_2;
extern char *rdpa_version_fw_3;
extern char *rdpa_version_fw_4;
extern char *rdpa_version_fw_5;
extern char *rdpa_version_fw_6;
extern char *rdpa_version_fw_7;

#if defined BCM6858 || defined(BCM63146)
#define NUM_OF_IMAGES 5
#elif defined BCM6856 || defined(BCM6813)
#define NUM_OF_IMAGES 8
#elif defined BCM63158
#define NUM_OF_IMAGES 6
#elif defined(BCM6846)
#define NUM_OF_IMAGES 3
#else
#define NUM_OF_IMAGES 4
#endif



static void _get_fw_version(system_drv_priv_t *system)
{
    char *versions[8] = {
        rdpa_version_fw_0,
#if NUM_OF_IMAGES > 1
        rdpa_version_fw_1,
#if NUM_OF_IMAGES > 2
        rdpa_version_fw_2,
#if NUM_OF_IMAGES > 3
        rdpa_version_fw_3,
#if NUM_OF_IMAGES > 4
        rdpa_version_fw_4,
#if NUM_OF_IMAGES > 5
        rdpa_version_fw_5,
#if NUM_OF_IMAGES > 6
        rdpa_version_fw_6,
#if NUM_OF_IMAGES > 7
        rdpa_version_fw_7,
#endif /* NUM_OF_IMAGES>7 */
#endif /* NUM_OF_IMAGES>6 */
#endif /* NUM_OF_IMAGES>5 */
#endif /* NUM_OF_IMAGES>4 */
#endif /* NUM_OF_IMAGES>3 */
#endif /* NUM_OF_IMAGES>2 */
#endif /* NUM_OF_IMAGES>1 */

    };
    char *p;
    unsigned int i, v[8], ver = 0;

    p = system->sw_version.rdpa_version_firmware_revision;

    for (i = 0; i < NUM_OF_IMAGES; i++)
    {
        v[i] = _get_rcs_version(versions[i]);
        if (ver < v[i])
          ver = v[i];
    }

    system->sw_version.latest_fw_revision = ver;

    sprintf(p, "latest:[%u]||", ver);
    p += strlen(p);


    for (i = 0; i < NUM_OF_IMAGES; i++)
    {
        sprintf(p, "i%u:%u", i, v[i]);
        p += strlen(p);

        if (i < (NUM_OF_IMAGES - 1))
            strcat(p++, "|");
    }
}

static int system_post_init_tpid_detect_cfg(struct bdmf_object *mo)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_tpid_detect_cfg_t tpid_detect_cfg = {};
    uint8_t cntr;
    int rc = 0;

    for (cntr = rdpa_tpid_detect_0x8100; cntr < rdpa_tpid_detect__num_of; ++cntr)
    {
        if (((cntr == rdpa_tpid_detect_0x8100) && (memcmp(&system->tpids_detect[cntr], &tpid_detect_cfg,
            sizeof(rdpa_tpid_detect_cfg_t)) == 0)) ||
            ((cntr == rdpa_tpid_detect_0x88A8) && (memcmp(&system->tpids_detect[cntr], &tpid_detect_cfg,
            sizeof(rdpa_tpid_detect_cfg_t)) == 0)))
        {
            /* Set: Pre-Defined */
            tpid_detect_cfg.otag_en = 1;
            tpid_detect_cfg.itag_en = 1;
            tpid_detect_cfg.triple_en = 1;
        }
        else
        {
            /* Set: configuration from object data */
            tpid_detect_cfg.otag_en = system->tpids_detect[cntr].otag_en;
            tpid_detect_cfg.itag_en = system->tpids_detect[cntr].itag_en;
            tpid_detect_cfg.triple_en = system->tpids_detect[cntr].triple_en;
        }

        tpid_detect_cfg.val_udef = system->tpids_detect[cntr].val_udef;

        /* Configure the init configuration from object info */
        rc = rc ? rc : _tpid_detect_cfg(mo, cntr, &tpid_detect_cfg);

        /* Reset the temp configuration structure */
        memset(&tpid_detect_cfg, 0, sizeof(rdpa_tpid_detect_cfg_t));
    }

    return rc;
}

static int system_post_init_cpu_host_cfg(struct bdmf_object *mo)
{
    int rc = 0;
    
    /* TODO: should be removed to enet driver, JIRA SWBCACPE-64943 */
    BDMF_MATTR_ALLOC(cpu_attrs, rdpa_cpu_drv());
#if defined(RDP_SIM)
    BDMF_MATTR_ALLOC(cpu_attrs_cntrl, rdpa_cpu_drv());
    bdmf_object_handle cpu1;
#endif
    bdmf_object_handle cpu;
    rdpa_cpu_index_set(cpu_attrs, rdpa_cpu_host);
    rdpa_cpu_num_queues_set(cpu_attrs, RDPA_CPU_HOST_RSV_QUEUES);
    rc = bdmf_new_and_set(rdpa_cpu_drv(), mo, cpu_attrs, &cpu);
    BDMF_MATTR_FREE(cpu_attrs);
#if defined(RDP_SIM)
    rdpa_cpu_num_queues_set(cpu_attrs_cntrl, 2);
    rdpa_cpu_index_set(cpu_attrs_cntrl, rdpa_cpu_pon);
    rc = rc ? rc : bdmf_new_and_set(rdpa_cpu_drv(), mo, cpu_attrs_cntrl, &cpu1);
    BDMF_MATTR_FREE(cpu_attrs_cntrl);
#endif
    return rc;
}

/** This optional callback is called at object init time
 * after initial attributes are set.
 * Its work is:
 * - make sure that all necessary attributes are set and make sense
 * - allocate dynamic resources if any
 * - assign object name if not done in pre_init
 * - finalize object creation
 * If function returns error code !=0, object creation is aborted
 */
static int system_post_init(struct bdmf_object *mo)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(mo);
    int rc;

    /* set object name */
    snprintf(mo->name, sizeof(mo->name), "system");
    system_object = mo;

    _get_fw_version(system);

    rc = system_post_init_enumerate_emacs(mo);
    if (rc)
        BDMF_TRACE_RET_OBJ(rc, mo, "Failed to enumerate emacs\n");

#if defined(RDP_SIM) || defined(CONFIG_BRCM_QEMU) || defined(CONFIG_BRCM_IKOS)
#if defined(BCM6888) 
       /* enable ports: 0,1,2,3,4,5,AE,7,8,12,13,pon */
       system_data_path_init_set_port_profile(0,  1, PORT_1_GB);
       system_data_path_init_set_port_profile(1,  1, PORT_1_GB);
       system_data_path_init_set_port_profile(2,  1, PORT_1_GB);
       system_data_path_init_set_port_profile(3,  1, PORT_1_GB);
       system_data_path_init_set_port_profile(4,  1, PORT_1_GB);
       system_data_path_init_set_port_profile(5,  1, PORT_10_GB);
       system_data_path_init_set_port_profile(7,  1, PORT_5_GB);
       system_data_path_init_set_port_profile(8,  1, PORT_10_GB);
       system_data_path_init_set_port_profile(12,  1, PORT_2_5_GB);
       system_data_path_init_set_port_profile(13,  1, PORT_2_5_GB);
       system_data_path_init_set_port_profile(16,  1, PORT_10_GB);
#endif
#if defined(BCM68565B0)
       system_data_path_init_set_port_profile(0,  1, PORT_10_GB);
       system_data_path_init_set_port_profile(1,  1, PORT_2_5_GB);
       system_data_path_init_set_port_profile(2,  1, PORT_2_5_GB);
       system_data_path_init_set_port_profile(3,  1, PORT_10_GB);
       system_data_path_init_set_port_profile(4,  1, PORT_2_5_GB);
       system_data_path_init_set_port_profile(5,  1, PORT_2_5_GB);
       system_data_path_init_set_port_profile(6,  0, PORT_10_GB);
       system_data_path_init_set_port_profile(7,  1, PORT_10_GB);
#elif defined(BCM68375) || defined(BCM68565)
       /* enable ports: 0,1,2,3,4(AE),5,6,pon */
       system_data_path_init_set_port_profile(0,  1, PORT_10_GB);
       system_data_path_init_set_port_profile(1,  0, PORT_10_GB); /* AE port */
       system_data_path_init_set_port_profile(2,  1, PORT_10_GB);
       system_data_path_init_set_port_profile(3,  1, PORT_2_5_GB);
       system_data_path_init_set_port_profile(4,  1, PORT_2_5_GB);
       system_data_path_init_set_port_profile(5,  1, PORT_2_5_GB);
       system_data_path_init_set_port_profile(6,  1, PORT_2_5_GB);
       system_data_path_init_set_port_profile(7,  1, PORT_10_GB);

#endif
#if defined(BCM6837) 
       /* enable ports accorsing to HGU1 profile: 0,1,2,3 5,6,7,8, 12, 13(pon) */
       system_data_path_init_set_port_profile(0,  1, PORT_1_GB);
       system_data_path_init_set_port_profile(1,  1, PORT_1_GB);
       system_data_path_init_set_port_profile(2,  1, PORT_1_GB);
       system_data_path_init_set_port_profile(3,  1, PORT_1_GB);
       system_data_path_init_set_port_profile(5,  1, PORT_2_5_GB);
       system_data_path_init_set_port_profile(6,  1, PORT_2_5_GB);
       system_data_path_init_set_port_profile(7,  1, PORT_2_5_GB);
       system_data_path_init_set_port_profile(8,  1, PORT_2_5_GB);
       system_data_path_init_set_port_profile(12, 1, PORT_2_5_GB);
       system_data_path_init_set_port_profile(13, 1, PORT_10_GB);
#endif
#if defined(BCM4918)
       /* enable ports: 0,1,2,3,4,5 */
       system_data_path_init_set_port_profile(0,  1, PORT_10_GB);
       system_data_path_init_set_port_profile(1,  1, PORT_2_5_GB);
       system_data_path_init_set_port_profile(2,  1, PORT_10_GB);
       system_data_path_init_set_port_profile(3,  1, PORT_2_5_GB);
       system_data_path_init_set_port_profile(4,  1, PORT_10_GB);
       system_data_path_init_set_port_profile(5,  1, PORT_10_GB);
#endif
#endif

    rc = system_data_path_init();
    if (rc)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_INTERNAL, mo, "Failed system data path init rc=%d\n", rc);

    rc = rdpa_cpu_mgmt_rings_init();
    if (rc < 0)
        BDMF_TRACE_RET_OBJ(rc, mo, "Failed to initialize CPU management rings\n");

    rc = system_post_init_cpu_host_cfg(mo);
    if (rc < 0)
        BDMF_TRACE_RET_OBJ(rc, mo, "Failed to create cpu object\n");

    rc = system_post_init_ex(mo);

    if (rc < 0)
        BDMF_TRACE_RET_OBJ(rc, mo, "system_post_init_ex failed\n");

    rc = system_post_init_tpid_detect_cfg(mo);

    if (rc < 0)
        BDMF_TRACE_RET_OBJ(rc, mo, "Failed to configure TPID detect\n");

    rc = system_attr_cfg_write_ex(mo, NULL, 0, &system->cfg, sizeof(system->cfg));
    if (rc)
        BDMF_TRACE_RET_OBJ(rc, mo, "Failed to set platform-specific run-time configuration\n");

    rc = runner_enable();
    if (rc)
        BDMF_TRACE_RET_OBJ(rc, mo, "Failed start runner\n");

    /* prepare bit masks for future use in FW bit count algorithm */
    RDD_BYTES_4_BITS_WRITE_G(0x55555555, RDD_BITS_CALC_MASKS_TABLE_ADDRESS_ARR, 0);
    RDD_BYTES_4_BITS_WRITE_G(0x33333333, RDD_BITS_CALC_MASKS_TABLE_ADDRESS_ARR, 1);
    RDD_BYTES_4_BITS_WRITE_G(0x0F0F0F0F, RDD_BITS_CALC_MASKS_TABLE_ADDRESS_ARR, 2);
    RDD_BYTES_4_BITS_WRITE_G(0x0000003F, RDD_BITS_CALC_MASKS_TABLE_ADDRESS_ARR, 3);

    return 0;
}

static void system_pre_destroy(struct bdmf_object *mo)
{
    rdpa_tpid_detect_cfg_t tpid_detect_cfg = {};
    uint8_t cntr;
    int rc;

    if (mo->state != bdmf_state_active)
        return;

    /* TPID Detect: Disable all */
    for (cntr = rdpa_tpid_detect_0x8100; cntr < rdpa_tpid_detect__num_of; ++cntr)
    {
        rc = _tpid_detect_cfg(mo, cntr, &tpid_detect_cfg);
        if (rc)
            break;
    }
    rdd_exit();
    rdpa_cpu_mgmt_rings_uninit();
}

static void system_destroy(struct bdmf_object *mo)
{
    system_destroy_ex(mo);
    system_object = NULL;
}

/*
 * system attribute access
 */

/* us qos scheduling method  */
const bdmf_attr_enum_table_t rdpa_vlan_switching_enum_table =
{
    .type_name = "rdpa_vlan_switching",
    .values = {
        {"vlan_aware", rdpa_vlan_aware_switching},
        {"mac_based", rdpa_mac_based_switching},
        {"none", rdpa_switching_none},
        {NULL, 0}
    }
};

/* iptv table size enum values */
const bdmf_attr_enum_table_t rdpa_iptv_table_size_enum_table =
{
    .type_name = "rdpa_iptv_table_size", .help = "IPTV table size modes",
    .values = {
        {"256", rdpa_table_256_entries},
        {"1024", rdpa_table_1024_entries},
        {NULL, 0}
    }
};

/* egress_tm drop counter type */
const bdmf_attr_enum_table_t rdpa_drop_counter_enum_table =
{
    .type_name = "drop_counter_type", .help = "EGRESS_TM drop counter types",
    .values = {
        {"drop", rdpa_drop_counter_packet},
        {"watermark", rdpa_counter_watermark},
        {"color", rdpa_drop_counter_color},
        {NULL, 0}
    }
};

const bdmf_attr_enum_table_t rdpa_runner_ext_sw_type_table =
{
    .type_name = "rdpa_runner_ext_sw_type",
    .values = {
        {"type0", rdpa_brcm_hdr_opcode_0},
        {"type1", rdpa_brcm_hdr_opcode_1},
        {"none", rdpa_brcm_none},
        {NULL, 0}
    }
};

static const bdmf_attr_enum_table_t rdpa_tpid_detect_enum_table =
{
    .type_name = "rdpa_tpid_detect_t", .help = "TPID Detect",
    .values = {
        {"0x8100", rdpa_tpid_detect_0x8100},
        {"0x88A8", rdpa_tpid_detect_0x88A8},
        {"0x9100", rdpa_tpid_detect_0x9100},
        {"0x9200", rdpa_tpid_detect_0x9200},
        {"udef_1", rdpa_tpid_detect_udef_1},
        {"udef_2", rdpa_tpid_detect_udef_2},
        {NULL, 0}
    }
};

/** Select ingress or egress packet based mapping for downstream (default is egress). */
static const bdmf_attr_enum_table_t rdpa_qos_mapping_mode_enum_table =
{
    .type_name = "rdpa_qos_mapping_mode_t", .help = "Select ingress or egress packet based mapping for downstream.",
    .values = {
        {"egress_pbit", rdpa_egress_pbit},
        {"ingress_pbit", rdpa_ingress_pbit},
        {NULL, 0}
    }
};

/*  system aggregate type */
struct bdmf_aggr_type system_ruuner_ext_sw_type =
{
    .name = "runner_ext_sw_cfg", .struct_name = "rdpa_runner_ext_sw_cfg_t",
    .help = "Runner external switch configuration",
    .size = sizeof(rdpa_runner_ext_sw_cfg_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "enabled", .help = "Is external switch exist",
            .type = bdmf_attr_boolean,
            .size = sizeof(bdmf_boolean), .offset = offsetof(rdpa_runner_ext_sw_cfg_t, enabled)
        },
        { .name = "emac_id", .help = "Physical connected emac",
            .type = bdmf_attr_enum, .ts.enum_table = &rdpa_emac_enum_table,
            .size = sizeof(rdpa_emac), .offset = offsetof(rdpa_runner_ext_sw_cfg_t, emac_id)
        },
        { .name = "type", .help = "External switch type",
            .type = bdmf_attr_enum, .ts.enum_table = &rdpa_runner_ext_sw_type_table,
            .size = sizeof(rdpa_ext_sw_type), .offset = offsetof(rdpa_runner_ext_sw_cfg_t, type)
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(system_ruuner_ext_sw_type);

struct bdmf_aggr_type system_init_config_type =
{
    .name = "system_init_config", .struct_name = "rdpa_system_init_cfg_t",
    .help = "Initial System Configuration",
    .size = sizeof(rdpa_system_init_cfg_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "enabled_emac", .help = "Enabled emacs bitmask", .size = sizeof(int),
            .type = bdmf_attr_enum_mask, .ts.enum_table = &rdpa_emac_enum_table,
            .offset = offsetof(rdpa_system_init_cfg_t, enabled_emac)
        },
        { .name = "switching_mode", .help = "System vlan switching mode",
            .flags = BDMF_ATTR_DEPRECATED,
            .type = bdmf_attr_enum, .ts.enum_table = &rdpa_vlan_switching_enum_table,
            .offset = offsetof(rdpa_system_init_cfg_t, switching_mode)
        },
        { .name = "runner_ext_sw", .help = "Runner external switch configuration",
            .size = sizeof(rdpa_runner_ext_sw_cfg_t),
            .type = bdmf_attr_aggregate, .ts.aggr_type_name = "runner_ext_sw_cfg",
            .offset = offsetof(rdpa_system_init_cfg_t, runner_ext_sw_cfg)
        },
        { .name = "us_ddr_queue_enable", .help = "WAN TX queues DDR offload enable",
            .type = bdmf_attr_boolean,
            .offset = offsetof(rdpa_system_init_cfg_t, us_ddr_queue_enable)
        },
        { .name = "iptv_table_size", .help = "IPTV table size (256 entries / 1024 entries)",
            .type = bdmf_attr_enum, .ts.enum_table = &rdpa_iptv_table_size_enum_table,
            .offset = offsetof(rdpa_system_init_cfg_t, iptv_table_size)
        },
        { .name = "dhd_offload_bitmask", .help = "DHD offload configuration", .type = bdmf_attr_number,
            .size = sizeof(uint32_t), .offset = offsetof(rdpa_system_init_cfg_t, dhd_offload_bitmask),
            .flags = BDMF_ATTR_HEX_FORMAT | BDMF_ATTR_UNSIGNED
        },
        { .name = "number_of_natc_tables", .help = "Defines the number of enabled NATC table",
          .type = bdmf_attr_number, .size = sizeof(uint16_t),
          .offset = offsetof(rdpa_system_init_cfg_t, number_of_natc_tables)
        },
        { .name = "reserved_bufmem_size", .help = "Defines the total memory reserved for BUFMEM",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_system_init_cfg_t, reserved_bufmem_size)
        },
        { .name = "used_bufmem_size", .help = "Defines the total memory used for BUFMEM",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_system_init_cfg_t, used_bufmem_size)
        },
        { .name = "reserved_rnrmem_size", .help = "Defines the total memory reserved for RNRMEM",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_system_init_cfg_t, reserved_rnrmem_size)
        },
        { .name = "used_rnrmem_size", .help = "Defines the total memory used for RNRMEM",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_system_init_cfg_t, used_rnrmem_size)
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(system_init_config_type);

struct bdmf_aggr_type system_qm_config_type =
{
    .name = "system_qm_config", .struct_name = "rdpa_qm_cfg_t",
    .help = "Initial Queue Configuration",
    .size = sizeof(rdpa_qm_cfg_t),
    .fields = (struct bdmf_attr[]) {
#if (CHIP_VER < RDP_GEN_100)
        { .name = "number_of_ds_queues", .help = "Defines the number of egress queues in DS",
            .type = bdmf_attr_number, .size = sizeof(uint16_t),
            .min_val = 0,
            .offset = offsetof(rdpa_qm_cfg_t, number_of_ds_queues)
        },
#endif
        { .name = "number_of_us_queues", .help = "Defines the number of egress queues in US",
            .type = bdmf_attr_number, .size = sizeof(uint16_t),
            .min_val = 0,
            .offset = offsetof(rdpa_qm_cfg_t, number_of_us_queues)
        },
        { .name = "number_of_service_queues", .help = "Defines the number of service queues in DS",
            .type = bdmf_attr_number, .size = sizeof(uint16_t),
            .min_val = 0,
            .offset = offsetof(rdpa_qm_cfg_t, number_of_service_queues)
        },
#if (CHIP_VER < RDP_GEN_100)
        { .name = "number_of_queue_tm_core_0", .help = "Number of queues assigned to TM Core#0",
            .type = bdmf_attr_number, .size = sizeof(uint16_t), .flags = BDMF_ATTR_READ,
            .offset = offsetof(rdpa_qm_cfg_t, number_of_queue_tm_core_0)
        },
        { .name = "number_of_queue_tm_core_1", .help = "Number of queues assigned to TM Core#1",
            .type = bdmf_attr_number, .size = sizeof(uint16_t), .flags = BDMF_ATTR_READ,
            .offset = offsetof(rdpa_qm_cfg_t, number_of_queue_tm_core_1)
        },
#endif
        { .name = "max_dynamic_queues_num", .help = "Maximal dynamic queues number",
            .type = bdmf_attr_number, .size = sizeof(uint16_t), .flags = BDMF_ATTR_READ,
            .offset = offsetof(rdpa_qm_cfg_t, max_dynamic_queues_num)
        },
#if (CHIP_VER >= RDP_GEN_100)
        { .name = "max_queues_eth0", .help = "Max DS queue count for eth0",
            .type = bdmf_attr_number, .size = sizeof(uint16_t),
            .offset = offsetof(rdpa_qm_cfg_t, max_lan_queues[0])
        },
        { .name = "max_queues_eth1", .help = "Max DS queue count for eth1",
            .type = bdmf_attr_number, .size = sizeof(uint16_t),
            .offset = offsetof(rdpa_qm_cfg_t, max_lan_queues[1])
        },
        { .name = "max_queues_eth2", .help = "Max DS queue count for eth2",
            .type = bdmf_attr_number, .size = sizeof(uint16_t),
            .offset = offsetof(rdpa_qm_cfg_t, max_lan_queues[2])
        },
        { .name = "max_queues_eth3", .help = "Max DS queue count for eth3",
            .type = bdmf_attr_number, .size = sizeof(uint16_t),
            .offset = offsetof(rdpa_qm_cfg_t, max_lan_queues[3])
        },
        { .name = "max_queues_eth4", .help = "Max DS queue count for eth4",
            .type = bdmf_attr_number, .size = sizeof(uint16_t),
            .offset = offsetof(rdpa_qm_cfg_t, max_lan_queues[4])
        },
        { .name = "max_queues_eth5", .help = "Max DS queue count for eth5",
            .type = bdmf_attr_number, .size = sizeof(uint16_t),
            .offset = offsetof(rdpa_qm_cfg_t, max_lan_queues[5])
        },
        { .name = "max_queues_eth6", .help = "Max DS queue count for eth6",
            .type = bdmf_attr_number, .size = sizeof(uint16_t),
            .offset = offsetof(rdpa_qm_cfg_t, max_lan_queues[6])
        },
#endif
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(system_qm_config_type);

struct bdmf_aggr_type system_natc_tbl_config_type =
{
    .name = "system_natc_tbl_config", .struct_name = "rdpa_natc_tbl_cfg_t",
    .help = "NATC Table Configuration",
    .size = sizeof(rdpa_natc_tbl_cfg_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "table_name", .help = "The use of table",
          .type = bdmf_attr_enum, .size = sizeof(rdpa_natc_table_name_t),
          .ts.enum_table = &rdpa_natc_table_name_enum_table,
          .offset = offsetof(rdpa_natc_tbl_cfg_t, table_name)
        },
        { .name = "number_of_entries", .help = "The number of entries",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .min_val = 0,
          .offset = offsetof(rdpa_natc_tbl_cfg_t, number_of_entries)
        },
        { .name = "key_size", .help = "The size of key",
          .type = bdmf_attr_number, .size = sizeof(uint16_t),
          .min_val = 0,
          .offset = offsetof(rdpa_natc_tbl_cfg_t, key_size)
        },
        { .name = "result_size", .help = "The size of result",
          .type = bdmf_attr_number, .size = sizeof(uint16_t),
          .min_val = 0,
          .offset = offsetof(rdpa_natc_tbl_cfg_t, result_size)
        },
        { .name = "size_of_table", .help = "The size of table in byte",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .min_val = 0,
          .offset = offsetof(rdpa_natc_tbl_cfg_t, size_of_table)
        },
        { .name = "memory_shared", .help = "Memory shared between different tables",
          .type = bdmf_attr_enum_mask, .size = sizeof(uint32_t),
          .ts.enum_table = &rdpa_natc_memory_shared_enum_table,
          .offset = offsetof(rdpa_natc_tbl_cfg_t, memory_shared_mask)
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(system_natc_tbl_config_type);

struct bdmf_aggr_type system_ug_alloc_cfg_type =
{
    .name = "system_ug_alloc_cfg", .struct_name = "rdpa_user_group_alloc_cfg_t",
    .help = "User group allocation",
    .size = sizeof(rdpa_user_group_alloc_cfg_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "ds_packet_buffer_alloc", .help = "Defines the max percent of packet buffers assigned to DS",
            .type = bdmf_attr_number, .size = sizeof(uint8_t),
            .min_val = 0, .max_val = 100,
            .offset = offsetof(rdpa_user_group_alloc_cfg_t, ds_packet_buffer_alloc)
        },
        { .name = "us_packet_buffer_alloc", .help = "Defines the max percent of packet buffers assigned to US",
            .type = bdmf_attr_number, .size = sizeof(uint8_t),
            .min_val = 0, .max_val = 100,
            .offset = offsetof(rdpa_user_group_alloc_cfg_t, us_packet_buffer_alloc)
        },
#if !defined(BUFMNG_HW_RUNNER_SUPPORT)
        { .name = "wlan_packet_buffer_alloc", .help = "Defines the max percent of packet buffers assigned to WLAN",
#else
        { .name = "wlan_cpu_packet_buffer_alloc", .help = "Defines the max percent of packet buffers assigned to WLAN and CPU",
#endif
            .type = bdmf_attr_number, .size = sizeof(uint8_t),
            .min_val = 0, .max_val = 100,
            .offset = offsetof(rdpa_user_group_alloc_cfg_t, wlan_cpu_packet_buffer_alloc)
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(system_ug_alloc_cfg_type);


struct bdmf_aggr_type system_ug_rsv_thresh =
{
    .name = "system_ug_rsv_thresh", .struct_name = "rdpa_rsv_thresholds_cfg_t",
    .help = "User Group Packet buffers reservation thresholds",
    .size = sizeof(rdpa_rsv_thresholds_cfg_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "high_prio_buf_threshold", .help = "Defines packet buffer percent for high priority packets",
            .type = bdmf_attr_number, .size = sizeof(uint8_t),
            .min_val = 0, .max_val = 100,
            .offset = offsetof(rdpa_rsv_thresholds_cfg_t, high_prio_buf_threshold)
        },
        { .name = "min_buf_rsv_threshold", .help = "Defines percent of packet buffers reserved for UG congestion",
            .type = bdmf_attr_number, .size = sizeof(uint8_t),
            .min_val = 0, .max_val = 100,
            .offset = offsetof(rdpa_rsv_thresholds_cfg_t, min_buf_rsv_threshold)
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(system_ug_rsv_thresh);


struct bdmf_aggr_type system_wlan_rsv_thresh =
{
    .name = "system_wlan_rsv_thresh", .struct_name = "rdpa_wlan_buffer_rsv_cfg_t",
    .help = "WLAN Packet buffers reservation thresholds",
    .size = sizeof(rdpa_wlan_buffer_rsv_cfg_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "high_prio_buf_threshold", .help = "Defines reservation percent for high priority packets",
            .type = bdmf_attr_number, .size = sizeof(uint8_t),
            .min_val = 0, .max_val = 100,
            .offset = offsetof(rdpa_wlan_buffer_rsv_cfg_t, high_prio_buf_threshold)
        },
        { .name = "excl_prio_buf_threshold", .help = "Defines reservation percent for exclusive priority packets",
            .type = bdmf_attr_number, .size = sizeof(uint8_t),
            .min_val = 0, .max_val = 100,
            .offset = offsetof(rdpa_wlan_buffer_rsv_cfg_t, excl_prio_buf_threshold)
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(system_wlan_rsv_thresh);

struct bdmf_aggr_type system_group_rsv_thresh =
{
    .name = "system_group_rsv_thresh", .struct_name = "rdpa_group_rsv_thresholds_cfg_t",
    .help = "Buffer manager group buffers reservation thresholds",
    .size = sizeof(rdpa_group_rsv_thresholds_cfg_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "wlan_group_rsv_threshold", .help = "Defines reservation percent for wlan packets",
            .type = bdmf_attr_number, .size = sizeof(uint8_t),
            .min_val = 0, .max_val = 100,
            .offset = offsetof(rdpa_group_rsv_thresholds_cfg_t, wlan_group_rsv_threshold)
        },
#if defined(BUFMNG_HW_QM_SUPPORT)
        { .name = "wired_group_rsv_threshold", .help = "Defines reservation percent for wired ports packets",
            .type = bdmf_attr_number, .size = sizeof(uint8_t),
            .min_val = 0, .max_val = 100,
            .offset = offsetof(rdpa_group_rsv_thresholds_cfg_t, wired_group_rsv_threshold)
        },
        { .name = "BE1_group_rsv_threshold", .help = "Defines reservation percent for BE US packets",
            .type = bdmf_attr_number, .size = sizeof(uint8_t),
            .min_val = 0, .max_val = 100,
            .offset = offsetof(rdpa_group_rsv_thresholds_cfg_t, BE1_group_rsv_threshold)
        },
        { .name = "BE2_group_rsv_threshold", .help = "Defines reservation percent for BE DS packets",
            .type = bdmf_attr_number, .size = sizeof(uint8_t),
            .min_val = 0, .max_val = 100,
            .offset = offsetof(rdpa_group_rsv_thresholds_cfg_t, BE2_group_rsv_threshold)
        },
#endif
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(system_group_rsv_thresh);


struct bdmf_aggr_type system_group_max_thresh =
{
    .name = "system_group_max_thresh", .struct_name = "rdpa_group_max_thresholds_cfg_t",
    .help = "Buffer manager group buffers reservation thresholds",
    .size = sizeof(rdpa_group_max_thresholds_cfg_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "wlan_group_max_threshold", .help = "Defines maximum percent for wlan packets",
            .type = bdmf_attr_number, .size = sizeof(uint8_t),
            .min_val = 0, .max_val = 100,
            .offset = offsetof(rdpa_group_max_thresholds_cfg_t, wlan_group_max_threshold)
        },
#if defined(BUFMNG_HW_QM_SUPPORT)
        { .name = "wired_group_max_threshold", .help = "Defines maximum percent for wired ports packets",
            .type = bdmf_attr_number, .size = sizeof(uint8_t),
            .min_val = 0, .max_val = 100,
            .offset = offsetof(rdpa_group_max_thresholds_cfg_t, wired_group_max_threshold)
        },
        { .name = "BE1_group_max_threshold", .help = "Defines maximum percent for BE US packets",
            .type = bdmf_attr_number, .size = sizeof(uint8_t),
            .min_val = 0, .max_val = 100,
            .offset = offsetof(rdpa_group_max_thresholds_cfg_t, BE1_group_max_threshold)
        },
        { .name = "BE2_group_max_threshold", .help = "Defines maximum percent for BE DS packets",
            .type = bdmf_attr_number, .size = sizeof(uint8_t),
            .min_val = 0, .max_val = 100,
            .offset = offsetof(rdpa_group_max_thresholds_cfg_t, BE2_group_max_threshold)
        },
#endif
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(system_group_max_thresh);


struct bdmf_aggr_type system_packet_buffer_config_type =
{
    .name = "system_packet_buffer_cfg", .struct_name = "rdpa_packet_buffer_cfg_t",
    .help = "Packet buffers configuration",
    .size = sizeof(rdpa_packet_buffer_cfg_t),
    .fields = (struct bdmf_attr[]) {
#if !defined(BUFMNG_HW_RUNNER_SUPPORT)
        { .name = "ug_allocation", .help = "User Group allocation",
          .offset = offsetof(rdpa_packet_buffer_cfg_t, ug_allocation),
          .type = bdmf_attr_aggregate, .ts.aggr_type_name = "system_ug_alloc_cfg",
        },
        { .name = "ds_rsv_thrs", .help = "DS User Group reservation thresholds",
          .offset = offsetof(rdpa_packet_buffer_cfg_t, ds_prio_rsv_thrs),
          .type = bdmf_attr_aggregate, .ts.aggr_type_name = "system_ug_rsv_thresh",
        },
        { .name = "us_rsv_thrs", .help = "US User Group reservation thresholds",
          .offset = offsetof(rdpa_packet_buffer_cfg_t, us_prio_rsv_thrs),
          .type = bdmf_attr_aggregate, .ts.aggr_type_name = "system_ug_rsv_thresh",
        },
        { .name = "wlan_rsv_thrs", .help = "WLAN User Group reservation thresholds",
          .offset = offsetof(rdpa_packet_buffer_cfg_t, wlan_prio_rsv_thrs),
          .type = bdmf_attr_aggregate, .ts.aggr_type_name = "system_wlan_rsv_thresh",
        },
#elif !defined(BUFMNG_HW_QM_SUPPORT)
        { .name = "ug_allocation", .help = "User Group allocation",
          .offset = offsetof(rdpa_packet_buffer_cfg_t, ug_allocation),
          .type = bdmf_attr_aggregate, .ts.aggr_type_name = "system_ug_alloc_cfg",
        },
        { .name = "ds_rsv_thrs", .help = "DS User Group reservation thresholds",
          .offset = offsetof(rdpa_packet_buffer_cfg_t, ds_prio_rsv_thrs),
          .type = bdmf_attr_aggregate, .ts.aggr_type_name = "system_ug_rsv_thresh",
        },
        { .name = "us_rsv_thrs", .help = "US User Group reservation thresholds",
          .offset = offsetof(rdpa_packet_buffer_cfg_t, us_prio_rsv_thrs),
          .type = bdmf_attr_aggregate, .ts.aggr_type_name = "system_ug_rsv_thresh",
        },
        { .name = "group_rsv_thrs", .help = "Buffer Management Group reservation thresholds",
          .offset = offsetof(rdpa_packet_buffer_cfg_t, bufmng_rsv_thrs),
          .type = bdmf_attr_aggregate, .ts.aggr_type_name = "system_group_rsv_thresh",
        },
        { .name = "group_max_thrs", .help = "Buffer Management Group maximum thresholds",
          .offset = offsetof(rdpa_packet_buffer_cfg_t, bufmng_max_thrs),
          .type = bdmf_attr_aggregate, .ts.aggr_type_name = "system_group_max_thresh",
        },
#else /* QM hw bufffer management suport */
        { .name = "group_rsv_thrs", .help = "Buffer Management Group reservation thresholds",
          .offset = offsetof(rdpa_packet_buffer_cfg_t, bufmng_rsv_thrs),
          .type = bdmf_attr_aggregate, .ts.aggr_type_name = "system_group_rsv_thresh",
        },
        { .name = "group_max_thrs", .help = "Buffer Management Group maximum thresholds",
          .offset = offsetof(rdpa_packet_buffer_cfg_t, bufmng_max_thrs),
          .type = bdmf_attr_aggregate, .ts.aggr_type_name = "system_group_max_thresh",
        },
#endif
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(system_packet_buffer_config_type);

struct bdmf_aggr_type system_tpid_detect_cfg_type =
{
    .name = "system_tpid_detect_cfg", .struct_name = "rdpa_tpid_detect_cfg_t",
    .help = "TPID Detect",
    .size = sizeof(rdpa_tpid_detect_cfg_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "val_udef", .help = "Value, User-Defined",
            .type = bdmf_attr_number,
            .size = sizeof(uint16_t), .offset = offsetof(rdpa_tpid_detect_cfg_t, val_udef),
            .flags = BDMF_ATTR_HEX_FORMAT | BDMF_ATTR_UNSIGNED
        },
        { .name = "otag_enabled", .help = "Outer tag, Enabled flag",
            .type = bdmf_attr_boolean,
            .size = sizeof(bdmf_boolean), .offset = offsetof(rdpa_tpid_detect_cfg_t, otag_en)
        },
        { .name = "itag_enabled", .help = "Inner tag, Enabled flag",
            .type = bdmf_attr_boolean,
            .size = sizeof(bdmf_boolean), .offset = offsetof(rdpa_tpid_detect_cfg_t, itag_en)
        },
        { .name = "triple_enabled", .help = "Triple tag (most inner), Enabled flag",
            .type = bdmf_attr_boolean,
            .size = sizeof(bdmf_boolean), .offset = offsetof(rdpa_tpid_detect_cfg_t, triple_en)
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(system_tpid_detect_cfg_type);

struct bdmf_aggr_type system_counter_cfg_type =
 {
     .name = "system_counter_cfg", .struct_name = "rdpa_counter_cfg_t",
     .help = "Counter configuration",
     .size = sizeof(rdpa_counter_cfg_t),
     .fields = (struct bdmf_attr[]) {
         { .name = "shared_counters", .help = "Read total shared counters in system",
             .type = bdmf_attr_number,
             .size = sizeof(uint32_t), .offset = offsetof(rdpa_counter_cfg_t, shared_counters),
         },
         BDMF_ATTR_LAST
     },
 };
DECLARE_BDMF_AGGREGATE_TYPE(system_counter_cfg_type);

struct bdmf_aggr_type system_config_type =
{
    .name = "system_config", .struct_name = "rdpa_system_cfg_t",
    .help = "System Configuration that can be changed in run-time",
    .size = sizeof(rdpa_system_cfg_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "car_mode", .help = "Is CAR mode enabled",
            .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean), .offset = offsetof(rdpa_system_cfg_t, car_mode)
        },
        { .name = "headroom_size", .help = "Headroom size ", .size = sizeof(int),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_cfg_t, headroom_size)
        },
        { .name = "def_max_pkt_size", .help = "Default maximal packet size",
            .type = bdmf_attr_number, .size = sizeof(int), .offset = offsetof(rdpa_system_cfg_t, def_max_pkt_size),
        },
        { .name = "inner_tpid", .help = "Inner TPID", .type = bdmf_attr_number,
            .size = sizeof(uint16_t), .offset = offsetof(rdpa_system_cfg_t, inner_tpid),
            .flags = BDMF_ATTR_HEX_FORMAT | BDMF_ATTR_UNSIGNED
        },
        { .name = "outer_tpid", .help = "Outer TPID", .type = bdmf_attr_number,
            .size = sizeof(uint16_t), .offset = offsetof(rdpa_system_cfg_t, outer_tpid),
            .flags = BDMF_ATTR_HEX_FORMAT | BDMF_ATTR_UNSIGNED
        },
        { .name = "add_always_tpid", .help = "Always TPID", .type = bdmf_attr_number,
            .size = sizeof(uint16_t), .offset = offsetof(rdpa_system_cfg_t, add_always_tpid),
            .flags = BDMF_ATTR_HEX_FORMAT | BDMF_ATTR_UNSIGNED
        },
        { .name = "ic_dbg_stats", .help = "Enable Ingress class debug statistics",
            .flags = BDMF_ATTR_DEPRECATED,
            .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean), .offset = offsetof(rdpa_system_cfg_t, ic_dbg_stats)
        },
        { .name = "force_dscp_to_pbit_us", .help = "Force DSCP to Pbit mapping for upstream",
            .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
            .offset = offsetof(rdpa_system_cfg_t, force_dscp_to_pbit_us)
        },
        { .name = "force_dscp_to_pbit_ds", .help = "Force DSCP to Pbit mapping for downstream",
            .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
            .offset = offsetof(rdpa_system_cfg_t, force_dscp_to_pbit_ds)
        },
        { .name = "qos_mapping_mode", .help = "Select ingress or egress packet based mapping for downstream",
            .type = bdmf_attr_enum, .ts.enum_table = &rdpa_qos_mapping_mode_enum_table, .size = sizeof(rdpa_qos_mapping_mode_t),
            .offset = offsetof(rdpa_system_cfg_t, qos_mapping_mode)
        },
        { .name = "options", .help = "reserved", .type = bdmf_attr_number,
            .size = sizeof(uint32_t), .offset = offsetof(rdpa_system_cfg_t, options),
            .flags = BDMF_ATTR_HEX_FORMAT | BDMF_ATTR_UNSIGNED
        },
        { .name = "drop_counter", .help = "EGRESS_TM drop counter type ( drop / color / watermark)",
            .type = bdmf_attr_enum, .ts.enum_table = &rdpa_drop_counter_enum_table,
            .offset = offsetof(rdpa_system_cfg_t, counter_type)
        },
        { .name = "dynamic_buffer_management_mode", .help = "Enable/Disable dynamic buffer congestion management_mode",
            .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean), .offset = offsetof(rdpa_system_cfg_t, buffer_cong_mgmt)
        },
        { .name = "flush_stale_packets_mode", .help = "Enable/Disable flushing of stale packets",
            .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean), .offset = offsetof(rdpa_system_cfg_t, fw_flush)
        },
        { .name = "force_dscp_remark", .help = "Force DSCP remark",
            .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
            .offset = offsetof(rdpa_system_cfg_t, force_dscp_remark)
        },
#if defined(RDP_UFC)
        { .name = "disable_no_accel_sq", .help = "Disable service queues for non-accelerated packets",
            .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
            .offset = offsetof(rdpa_system_cfg_t, disable_non_accel_sq)
        },
        { .name = "mcast_rdc_max_in_flight", .help = "Multicast rate/depth control max in-flight threshold",
            .type = bdmf_attr_number, .size = sizeof(uint16_t),
            .offset = offsetof(rdpa_system_cfg_t, mcast_rdc_max_in_flight),
            .flags = BDMF_ATTR_UNSIGNED
        },
#endif
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(system_config_type);

/* Channel selector string to internal value */
static int system_fw_ver_val_to_s(struct bdmf_object *mo,
    struct bdmf_attr *ad, const void *val, char *sbuf, uint32_t size)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(system_object);

    sprintf(sbuf, "%s", system->sw_version.rdpa_version_firmware_revision);
    return 0;
}

struct bdmf_aggr_type system_sw_version =
{
    .name = "sw_version", .struct_name = "rdpa_sw_version_t",
    .help = "SW Version",
    .size = sizeof(rdpa_sw_version_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "rdpa_version_major", .help = "Version's major", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_sw_version_t, rdpa_version_major), .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "rdpa_version_minor", .help = "Version's minor", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_sw_version_t, rdpa_version_minor), .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "rdpa_version_branch", .help = "Version's branch", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_sw_version_t, rdpa_version_branch), .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "rdpa_version_sw_revision", .help = "RDD version", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_sw_version_t, rdpa_version_sw_revision), .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "rdpa_version_firmware_revision", .help = "FW version", .size = sizeof(RDPA_FW_VER_LEN),
            .type = bdmf_attr_string, .offset = offsetof(rdpa_sw_version_t, rdpa_version_firmware_revision),
            .val_to_s = system_fw_ver_val_to_s
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(system_sw_version);

/* System drop statistics */
struct bdmf_aggr_type system_stat_type =
{
    .name = "system_stat", .struct_name = "rdpa_system_stat_t",
    .help = "System Drop Statistics",
    .size = sizeof(rdpa_system_stat_t),
    .extra_flags = BDMF_ATTR_UNSIGNED,
    .fields = (struct bdmf_attr[])
    {
        { .name = "us", .help = "US drop statistics", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "system_us_stat", .offset = offsetof(rdpa_system_stat_t, us)
        },
        { .name = "ds", .help = "DS drop statistics", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "system_ds_stat", .offset = offsetof(rdpa_system_stat_t, ds)
        },
        { .name = "common", .help = "Common drop statistics", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "system_common_stat", .offset = offsetof(rdpa_system_stat_t, common)
        },
#if defined(RDP_PARSER_DOS_ATTACK_DETECT_ENABLE)
        { .name = "dos_attack", .help = "Dos Attack drop statistics", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "system_dos_attack_stat", .offset = offsetof(rdpa_system_stat_t, dos_attack)
        },
#endif

        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(system_stat_type);

/* System debug statistics */
struct bdmf_aggr_type debug_stat_type =
{
    .name = "debug_stat", .struct_name = "rdpa_debug_stat_t",
    .help = "System debug Statistics", .extra_flags = BDMF_ATTR_UNSIGNED,
    .size = sizeof(rdpa_debug_stat_t),
    .extra_flags = BDMF_ATTR_UNSIGNED,
    .fields = (struct bdmf_attr[])
    {
        { .name = "tm_pd_not_valid", .help = "TM PD not valid", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, tm_pd_not_valid_id)
        },
        { .name = "epon_tm_pd_not_valid", .help = "Epon TM PD not valid", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, epon_tm_pd_not_valid_id)
        },
        { .name = "sbpm_lib_disp_cong_drop", .help = "SBPM LIB Dispatcher Congestion", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, sbpm_lib_disp_cong)
        },
        { .name = "bridge_flooding", .help = "Bridge flooding", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, bridge_flooding)
        },
        { .name = "ingress_congestion_low_lan", .help = "ingress congestion Pause frame requests",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, ingress_congestion_low_lan)
        },
#if defined(RDP_UFC)
        { .name = "ingress_congestion_low_wan", .help = "ingress congestion on wan",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, ingress_congestion_low_wan)
        },
        { .name = "pon_drop_prevented", .help = "tx head of line drop prevented",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, pon_drop_prevented)
        },
        { .name = "parser_exception_path", .help = "packet pass PARSER_EXCEPTION_PATH",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, parser_exception_path)
        },
        { .name = "vport_exception_path", .help = "packet pass VPORT_EXCEPTION_PATH",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, vport_exception_path)
        },
        { .name = "is_hw_cso_and_sq", .help = "Illegal is_hw_cso configuration",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, is_hw_cso_and_sq)
        },
#else
        { .name = "pon_drop_prevented", .help = "tx head of line drop prevented",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, pon_drop_prevented)
        },
#endif
#ifdef DEBUG_PD
        { .name = "debug_pd_err_ddr_bit", .help = "debug_pd_err_ddr_bit",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, debug_pd_err_ddr_bit)
        },
        { .name = "debug_pd_err_abs_ploam_agg_bit", .help = "debug_pd_err_abs_ploam_agg_bit",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, debug_pd_err_abs_ploam_agg_bit)
        },

        { .name = "debug_pd_err_sop_bit", .help = "debug_pd_err_sop_bit",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, debug_pd_err_sop_bit)
        },
        { .name = "debug_pd_err_buff_num", .help = "debug_pd_err_buff_num",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, debug_pd_err_buff_num)
        },
        { .name = "debug_pd_err_buff_link_list", .help = "debug_pd_err_buff_link_list",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, debug_pd_err_buff_link_list)
        },
        { .name = "debug_pd_err_buff_num_0", .help = "debug_pd_err_buff_num_0",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, debug_pd_err_buff_num_0)
        },
        { .name = "debug_direct_pd_err_ddr_bit", .help = "debug_direct_pd_err_ddr_bit",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, debug_direct_pd_err_ddr_bit)
        },
        { .name = "debug_direct_pd_err_abs_agg_bit", .help = "debug_direct_pd_err_abs_agg_bit",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, debug_direct_pd_err_abs_agg_bit)
        },
        { .name = "debug_direct_pd_err_sop_bit", .help = "debug_direct_pd_err_sop_bit",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, debug_direct_pd_err_sop_bit)
        },
        { .name = "debug_direct_pd_err_buff_num", .help = "debug_direct_pd_err_buff_num",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, debug_direct_pd_err_buff_num)
        },
        { .name = "debug_direct_pd_err_buff_link_list", .help = "debug_direct_pd_err_buff_link_list",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, debug_direct_pd_err_buff_link_list)
        },
        { .name = "debug_direct_pd_err_buff_num_0", .help = "debug_direct_pd_err_buff_num_0",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, debug_direct_pd_err_buff_num_0)
        },
#endif 
#if defined(CONFIG_RUNNER_CSO)
        { .name = "cso_good_csum_packets", .help = "CSO good checksum packets", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, cso_good_csum_packets)
        },
        { .name = "cso_no_support_packets", .help = "CSO unsupported packets", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, cso_no_support_packets)
        },
        { .name = "cso_bad_ipv4_hdr_csum_packets", .help = "CSO bad IPv4 header checksum packets",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, cso_bad_ipv4_hdr_csum_packets)
        },
        { .name = "cso_bad_tcp_udp_csum_packets", .help = "CSO bad TCP/UDP checksum packets",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, cso_bad_tcp_udp_csum_packets)
        },
#if defined(CONFIG_RUNNER_FWD_FLOW_CSO) || (CHIP_VER >= RDP_GEN_100)
        { .name = "cso_forward_packets", .help = "CSO forwarded-flow packets", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, cso_forward_packets)
        },
        { .name = "cso_forward_ver_error", .help = "CSO forwarded-flow verification errors",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, cso_forward_ver_error)
        },
#endif
#if (CHIP_VER >= RDP_GEN_100)
        { .name = "cso_total_task_packets", .help = "CSO task packets", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, cso_total_task_packets)
        },
#elif defined(CONFIG_RUNNER_CSUM_HW_OFFLOAD)
        { .name = "cso_invalid_offload_result", .help = "CSO invalid hardware offload results",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, cso_invalid_offload_result)
        },
        { .name = "cso_offload_req_id_mismatch", .help = "CSO hardware offload request ID mismatches",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, cso_offload_req_id_mismatch)
        },
        { .name = "cso_wakeup_reenable", .help = "CSO hardware offload wakeup reenables", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_debug_stat_t, cso_wakeup_reenable)
        },
#endif
#endif
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(debug_stat_type);

/* System debug statistics */
struct bdmf_aggr_type natc_cntr_type =
{
    .name = "natc_cntr", .struct_name = "rdpa_natc_cntr_t",
    .help = "NAT Cache table counters",
    .size = sizeof(rdpa_natc_cntr_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "cache_hit_count", .help = "Cache hit count", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_natc_cntr_t, cache_hit_count)
        },
        { .name = "cache_miss_count", .help = "Cache miss count", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_natc_cntr_t, cache_miss_count)
        },
        { .name = "ddr_request_count", .help = "DDR request count", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_natc_cntr_t, ddr_request_count)
        },
        { .name = "ddr_evict_count", .help = "DDR evict count", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_natc_cntr_t, ddr_evict_count)
        },
        { .name = "ddr_block_count", .help = "DDR block count", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_natc_cntr_t, ddr_block_count)
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(natc_cntr_type);

struct bdmf_aggr_type system_resources_type =
{
    .name = "system_resources", .struct_name = "rdpa_system_resources_t",
    .help = "Initial system resources",
    .size = sizeof(rdpa_system_resources_t),
    .fields = (struct bdmf_attr[]) {
#if defined(CONFIG_BCM_PON) || defined(BCM_PON_XRDP)
        { .name = "num_mac_entries", .help = "Number of mac table entries", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_resources_t, num_mac_entries)
        },
#endif
#if defined(CONFIG_BCM_PON) || defined(BCM_PON_XRDP) || defined(BCM63158) || defined(BCM6813)
        { .name = "num_iptv_entries", .help = "Number of iptv table entries", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_resources_t, num_iptv_entries)
        },
        { .name = "num_tconts", .help = "Number of tconts", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_resources_t, num_tcont)
        },
        { .name = "num_llids", .help = "Number of llids", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_resources_t, num_llid)
        },
        { .name = "num_ds_gems", .help = "Number of gems", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_resources_t, num_ds_gems)
        },
        { .name = "num_us_gems", .help = "Number of gems", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_resources_t, num_us_gems)
        },
        { .name = "fpm_token_size", .help = "fpm token size", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_resources_t, fpm_token_size)
        },
        { .name = "num_dscp_to_pbit_tables", .help = "Number of dscp to pbit tables", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_resources_t, num_dscp2pbit_tables)
        },
#endif
        { .name = "num_policers", .help = "Number of policers", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_system_resources_t, num_policers)
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(system_resources_type);

struct bdmf_aggr_type parser_config_type =
{
    .name = "parser_config", .struct_name = "rdpa_parser_cfg_t",
    .help = "Parser Configuration",
    .size = sizeof(rdpa_parser_cfg_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "dos_attack_detection", .help = " Is DOS ATTACK detection enabled",
            .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean), .offset = offsetof(rdpa_parser_cfg_t, dos_attack_detection)
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(parser_config_type);

struct bdmf_aggr_type fll_stat_type =
{
    .name = "fll_stat", .struct_name = "rdpa_fll_stat_t",
    .help = "FLL Stat",
    .size = sizeof(rdpa_fll_stat_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "ingress_drops", .help = "Ingress Resources Congestion", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fll_stat_t, ingress_drops)
        },
        { .name = "bfout", .help = "Bfout", .size = sizeof(uint32_t), 
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fll_stat_t, bfout)
        },
        { .name = "buffavail", .help = "Available Buffers", .size = sizeof(uint32_t), 
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fll_stat_t, buffavail)
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(fll_stat_type);

struct bdmf_aggr_type xlif_rx_if_oflw_stat_type =
{
    .name = "xlif_rx_if_oflw_stat", .struct_name = "rdpa_xlif_rx_if_oflw_stat_t",
    .help = "XLIF[0-2] RX IF Channels [0-3] Overflow Stat",
    .size = sizeof(rdpa_xlif_rx_if_oflw_stat_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "flags", .help = "XLIF RX IF overflow flags", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_xlif_rx_if_oflw_stat_t, flags)
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(xlif_rx_if_oflw_stat_type);

/*
 * system attribute access
 */

/* "cfg" attribute "write" callback */
static int system_attr_cfg_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_system_cfg_t *cfg = (rdpa_system_cfg_t *)val;
    int rc;

    if (mo->state != bdmf_state_active)
        goto exit;

    rc = system_attr_cfg_write_ex(mo, ad, index, val, size);
    if (rc)
        return rc;

exit:
    /* Save configuration */
    system->cfg = *cfg;
    return 0;
}

/* "qm_cfg" attribute "write" callback */
static int system_attr_qm_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_qm_cfg_t *qm_cfg = (rdpa_qm_cfg_t *)val;

    if (mo->state == bdmf_state_active)
        return BDMF_ERR_NOT_SUPPORTED;

#if (CHIP_VER >= RDP_GEN_100)
    {
        uint16_t number_of_ds_queues = 0;
        uint16_t number_of_gsu_queues;
        int qi;

        for (qi = 0; qi < rdpa_emac__num_of; qi++)
            number_of_ds_queues += qm_cfg->max_lan_queues[qi];

        number_of_gsu_queues = number_of_ds_queues + qm_cfg->number_of_us_queues + qm_cfg->number_of_cpu_rx_gsu_queues + qm_cfg->number_of_service_queues;

        if ((number_of_ds_queues                 > QM_QUEUE_DS_MAX_QUANTITY)         ||
            (qm_cfg->number_of_us_queues         > QM_QUEUE_US_MAX_QUANTITY)         ||
            (qm_cfg->number_of_cpu_rx_gsu_queues > QM_QUEUE_CPU_RX_GSU_MAX_QUANTITY) ||
            (qm_cfg->number_of_service_queues    > QM_QUEUE_SERVICE_Q_MAX_QUANTITY)  ||
            (number_of_gsu_queues                > QM_QUEUE_MAX_GSU_QUANTITY)
           )
        {
            BDMF_TRACE_ERR("Illegal queue numbers: #q[ds:us:cpu_rx:sq] = [ %3d %3d %3d %3d ] <> [ %3d %3d %3d %3d ] max - #q_tot = %3d <> %3d max\n",
                number_of_ds_queues, qm_cfg->number_of_us_queues, qm_cfg->number_of_cpu_rx_gsu_queues, qm_cfg->number_of_service_queues,
                QM_QUEUE_DS_MAX_QUANTITY, QM_QUEUE_US_MAX_QUANTITY, QM_QUEUE_CPU_RX_GSU_MAX_QUANTITY, QM_QUEUE_SERVICE_Q_MAX_QUANTITY,
                number_of_gsu_queues, QM_QUEUE_MAX_GSU_QUANTITY);
            return 0;
        }
    }
#endif

    {
        /* Validate queue nums not exit the maximum allowed */
        uint16_t requested_queue_number;
        uint16_t max_dynamic_queue_number = drv_qm_get_max_dynamic_queue_number();

        qm_cfg->max_dynamic_queues_num = max_dynamic_queue_number;

#if (CHIP_VER >= RDP_GEN_100)
        {
            int qi;
            requested_queue_number = qm_cfg->number_of_us_queues + qm_cfg->number_of_service_queues;
            for (qi = 0; qi < rdpa_emac__num_of; qi++)
                requested_queue_number += qm_cfg->max_lan_queues[qi];
        }
#else
        requested_queue_number = qm_cfg->number_of_ds_queues + qm_cfg->number_of_us_queues + qm_cfg->number_of_service_queues;
#endif
        if (requested_queue_number > max_dynamic_queue_number)
        {
            BDMF_TRACE_ERR("Illegal queue numbers: total requested %d > max %d, request will be ignored\n",
                requested_queue_number, max_dynamic_queue_number);
            return 0;
        }
#if (CHIP_VER < RDP_GEN_100)
        if ((qm_cfg->number_of_ds_queues > PROJ_DEFS_MAX_NUMBER_OF_QUEUES_IN_DS) || (qm_cfg->number_of_us_queues > PROJ_DEFS_MAX_NUMBER_OF_QUEUES_IN_US) ||
           (qm_cfg->number_of_service_queues > QM_QUEUE_SERVICE_Q_MAX_QUANTITY))
        {
            BDMF_TRACE_ERR("Illegal queue numbers us %d (max %d), ds %d (max %d), service_q %d (max %d), request will be ignored\n",
                qm_cfg->number_of_us_queues, PROJ_DEFS_MAX_NUMBER_OF_QUEUES_IN_US,
                qm_cfg->number_of_ds_queues, PROJ_DEFS_MAX_NUMBER_OF_QUEUES_IN_DS,
                qm_cfg->number_of_service_queues, QM_QUEUE_SERVICE_Q_MAX_QUANTITY);
            return 0;
        }
        qm_cfg->number_of_queue_tm_core_0 = qm_cfg->number_of_ds_queues;
        qm_cfg->number_of_queue_tm_core_1 = qm_cfg->number_of_us_queues;
#endif
    }

    /* Save configuration */
    system->qm_cfg = *qm_cfg;
    return 0;
}

/* "natc_tbl_cfg" attribute read callback */
static int system_attr_natc_tbl_cfg_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_natc_tbl_cfg_t *natc_tbl_cfg = (rdpa_natc_tbl_cfg_t *)val;

    if (system->natc_tbl_cfg[index].number_of_entries == 0)
        return BDMF_ERR_NOENT;

    *natc_tbl_cfg = system->natc_tbl_cfg[index];

    return 0;
}

/* "packet_buffer_cfg" attribute "write" callback */
static int system_attr_packet_buffer_cfg_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_packet_buffer_cfg_t *pb_cfg = (rdpa_packet_buffer_cfg_t *)val;
    int rc = 0;
    uint8_t user_mode = 0;

#if (CHIP_VER < RDP_GEN_62)  /* runner only hw buffer management suport */
    uint32_t us_alloc = 0, ds_alloc = 0, wlan_cpu_alloc = 0;

    us_alloc = pb_cfg->ug_allocation.us_packet_buffer_alloc;
    ds_alloc = pb_cfg->ug_allocation.ds_packet_buffer_alloc;
    wlan_cpu_alloc = pb_cfg->ug_allocation.wlan_cpu_packet_buffer_alloc;

    user_mode = us_alloc || ds_alloc || wlan_cpu_alloc;

    /* If attribute was not set correctly (100%) or initialized (all zeros)*/
    if (user_mode & (us_alloc + ds_alloc + wlan_cpu_alloc > 100))
    {
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Illegal Packet buffer allocation. allocations exceed 100 percent "
            "US=%d%% DS=%d%% WLAN/CPU=%d%%\n", us_alloc, ds_alloc, wlan_cpu_alloc);
    }
#else
    user_mode = 1;
#endif

    /* if packet buffer is really set, move to user mode */
    rdpa_system_set_global_token_allocation_ug_on(user_mode);

    if (mo->state == bdmf_state_active)
    {
        rc = _packet_buffer_cfg(pb_cfg);
        if (rc)
            BDMF_TRACE_RET_OBJ(rc, mo, "Error configuring packet buffer allocation\n");
    }
    /* Save configuration */
    system->packet_buffer_cfg = *pb_cfg;
    return 0;
}

static int system_attr_resources_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
                                              uint32_t size)
{
    rdpa_system_resources_t *sys_res = (rdpa_system_resources_t *)val;
    return _rdpa_system_resources_get(sys_res);
}

static int system_attr_tpid_detect_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_tpid_detect_cfg_t *tpid_detect = (rdpa_tpid_detect_cfg_t *)val;

    if (!system->tpids_detect[index].otag_en && !system->tpids_detect[index].itag_en &&
        !system->tpids_detect[index].triple_en)
        return BDMF_ERR_NOENT;

    *tpid_detect = system->tpids_detect[index];

    return 0;
}

static int system_attr_tpid_detect_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_tpid_detect_t tpid_detect = (rdpa_tpid_detect_t) index;
    rdpa_tpid_detect_cfg_t *tpid_detect_cfg = (rdpa_tpid_detect_cfg_t *)val;
    int rc = 0;

    if (mo->state == bdmf_state_active)
    {
        rc = _tpid_detect_cfg(mo, tpid_detect, tpid_detect_cfg);
        if (rc)
            BDMF_TRACE_RET_OBJ(BDMF_ERR_INTERNAL, mo, "Error configuring tpid detection\n");
    }

    /* Update the attr in object */
    system->tpids_detect[index] = *tpid_detect_cfg;

    return rc;
}

/*
 * drop_precedence attribute access
 */
/** "drop_precedence" attribute's "write" callback */
int system_attr_dp_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_boolean drop = *(bdmf_boolean *)val;
    rdpa_dp_key_t *key = (rdpa_dp_key_t *)index;
    uint16_t dp_table = system->dp_bitmask[key->dir];
    uint16_t pbit_dei;

    pbit_dei = ((key->pbit << 1) | key->dei);

    if (drop)
        dp_table |= 1 << pbit_dei;
    else
        dp_table &= ~(1 << pbit_dei);

    if (mo->state == bdmf_state_active)
        rdd_drop_precedence_cfg(key->dir, dp_table);

    system->dp_bitmask[key->dir] = dp_table;

    return 0;
}

int system_attr_dp_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_boolean *drop = (bdmf_boolean *)val;
    rdpa_dp_key_t *key = (rdpa_dp_key_t *)index;
    uint16_t pbit_dei;

    pbit_dei = (key->pbit << 1) | key->dei;
    *drop = system->dp_bitmask[key->dir] & (1 << pbit_dei) ? 1 : 0;
    if (!*drop)
        return BDMF_ERR_NOENT;

    return 0;
}

int system_attr_dp_get_next(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index)
{
    rdpa_dp_key_t *entry = (rdpa_dp_key_t *)index;

    if (*index == BDMF_INDEX_UNASSIGNED)
    {
        entry->dir = rdpa_dir_ds;
        entry->dei = 0;
        entry->pbit = 0;
        return 0;
    }

    if (entry->pbit == 7 && entry->dei == 1)
    {
        if (entry->dir == rdpa_dir_us)
            return BDMF_ERR_NO_MORE;

        entry->dir = rdpa_dir_us;
        entry->dei = 0;
        entry->pbit = 0;
        return 0;
    }

    if (entry->dei == 0)
    {
        entry->dei = 1;
    }
    else
    {
        entry->dei = 0;
        entry->pbit++;
    }

    return 0;
}

/* dp_key aggregate type */
struct bdmf_aggr_type dp_key_type =
{
    .name = "dp_key", .struct_name = "rdpa_dp_key_t",
    .help = "Drop precedence pbit/dei per direction value ",
    .size = sizeof(rdpa_dp_key_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "dir", .help = "Traffic Direction",
            .type = bdmf_attr_enum, .ts.enum_table = &rdpa_traffic_dir_enum_table,
            .size = sizeof(rdpa_traffic_dir), .offset = offsetof(rdpa_dp_key_t, dir)
        },
        { .name = "pbit", .help = "Pbit value",
            .type = bdmf_attr_number, .min_val = 0, .max_val = 7,
            .offset = offsetof(rdpa_dp_key_t , pbit), .size = sizeof(rdpa_pbit),
        },
        { .name = "dei", .help = "Dei value",
            .type = bdmf_attr_number, .min_val = 0, .max_val = 1,
            .offset = offsetof(rdpa_dp_key_t , dei), .size = sizeof(uint8_t),
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(dp_key_type);

/* 'system_tod' aggregate type */
struct bdmf_aggr_type system_tod_type =
{
    .name = "system_tod",
    .struct_name = "rdpa_system_tod_t",
    .help = "Time Of Day",
    .size = sizeof(rdpa_system_tod_t),
    .fields = (struct bdmf_attr[])
    {
        {
            .name = "tod_sec_ms", .help = "TOD: Seconds, MS bits", .type = bdmf_attr_number,
            .size = sizeof(uint16_t), .flags = BDMF_ATTR_UNSIGNED,
            .offset = offsetof(rdpa_system_tod_t, sec_ms)
        },
        {
            .name = "tod_sec_ls", .help = "TOD: Seconds, LS bits", .type = bdmf_attr_number,
            .size = sizeof(uint32_t), .flags = BDMF_ATTR_UNSIGNED,
            .offset = offsetof(rdpa_system_tod_t, sec_ls)
        },
        {
            .name = "tod_nsec", .help = "TOD: Nanoseconds", .type = bdmf_attr_number,
            .size = sizeof(uint32_t), .flags = BDMF_ATTR_UNSIGNED,
            .offset = offsetof(rdpa_system_tod_t, nsec)
        },
        {
            .name = "ts48_nsec", .help = "Timestamp: Nanoseconds", .type = bdmf_attr_number,
            .size = sizeof(uint64_t), .flags = BDMF_ATTR_UNSIGNED,
            .offset = offsetof(rdpa_system_tod_t, ts48_nsec)
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(system_tod_type);

static int system_attr_ipv4_host_address_table_delete(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index)
{
#if defined(CONFIG_RUNNER_CSO)
    int res;
    bdmf_ipv4 ipv4_address;
    uint16_t ref_count;

    /* Decrement reference count at index if not zero. */
    res = rdd_ipv4_host_address_table_get(index, &ipv4_address, &ref_count);
    if (res)
    {
        return res;
    }

    if (ref_count > 0)
    {
        if (--ref_count == 0)
            ipv4_address = 0;

        rdd_ipv4_host_address_table_set(index, ipv4_address, ref_count);
        return 0;
    }
    else
    {
        return BDMF_ERR_NOENT;
    }
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

/* "ipv4_host_table" attribute read callback */
static int system_attr_ipv4_host_address_table_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
                                              uint32_t size)
{
#if defined(CONFIG_RUNNER_CSO)
    int res;
    bdmf_ipv4 *ipv4_host_address = (bdmf_ipv4 *)val;
    uint16_t ref_count = 0;

    /*Read and return entry at index if reference count greater than zero*/
    res = rdd_ipv4_host_address_table_get(index, ipv4_host_address, &ref_count);
    if (res)
         return res;

    return (ref_count > 0) ? 0 : BDMF_ERR_NOENT;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

/* "ipv4_host_table" attribute find callback */
static int system_attr_ipv4_host_address_table_find(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index,
                                              void *val, uint32_t size)
{
#if defined(CONFIG_RUNNER_CSO)
    bdmf_ipv4 *ipv4_host_address = (bdmf_ipv4 *)val;
    uint32_t ii;

    /*Search for entry with matching address and greater than zero reference count*/
    for (ii = 0; ii < CPU_DEFS_IPV4_HOST_TBL_SIZE; ++ii)
    {
        bdmf_ipv4 test_val;
        uint16_t ref_count;
        int res = rdd_ipv4_host_address_table_get(ii, &test_val, &ref_count);
        assert(!res);

        if ((test_val == *ipv4_host_address) && (ref_count > 0))
        {
            /*Entry found. Set the index to return */
            *index = ii;
            return 0;
        }
    }

    /*Not found*/
    return BDMF_ERR_NOENT;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

/* "ipv4_host_table" attribute add callback */
static int system_attr_ipv4_host_address_table_add(struct bdmf_object *mo, struct bdmf_attr *ad,
                                             bdmf_index *index, const void *val, uint32_t size)
{
#if defined(CONFIG_RUNNER_CSO)
    bdmf_ipv4 *ipv4_host_address = (bdmf_ipv4 *)val;
    uint32_t ii;
    bdmf_ipv4 dummy_int;
    uint16_t ref_count;
    int res;

    /*Search for entry. Bump reference count if found.*/
    if (!system_attr_ipv4_host_address_table_find(mo, ad, index, (void *)val, size))
    {
        res = rdd_ipv4_host_address_table_get(*index, &dummy_int, &ref_count);
        assert(!res);
        rdd_ipv4_host_address_table_set(*index, *ipv4_host_address, ++ref_count);
        return 0;
    }

    /*Find a free entry. Reference count 0 means entry is free.*/
    for (ii = 0; ii < CPU_DEFS_IPV4_HOST_TBL_SIZE; ++ii)
    {
        res = rdd_ipv4_host_address_table_get(ii, &dummy_int, &ref_count);
        assert(!res);

        if (ref_count == 0)
        {
            /*Free entry found. Use it*/
            rdd_ipv4_host_address_table_set(ii, *ipv4_host_address, 1 /*reference count*/);
            /* set the index to return */
            *index = ii;
            return 0;
        }
    }

    /*No free entries available*/
#if defined(CONFIG_RUNNER_CSO_BY_HASH)
    return BDMF_ERR_NORES;
#else
    *index = BDMF_INDEX_UNASSIGNED;
    /* Suppress bdmf err print */
    return 0;
#endif
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}


/* "ipv6_host_table" attribute delete callback */
static int system_attr_ipv6_host_address_table_delete(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index)
{
#if defined(CONFIG_RUNNER_CSO)
    int res;
    bdmf_ipv6_t ipv6_host_address;
    uint16_t ref_count;

    /* Decrement reference count at index if not zero. */
    res = rdd_ipv6_host_address_table_get(index, &ipv6_host_address, &ref_count);
    if (res)
       return res;

    if (ref_count > 0)
    {
        if (--ref_count == 0)
           memset(&ipv6_host_address, 0x0, sizeof(bdmf_ipv6_t));

        rdd_ipv6_host_address_table_set(index, &ipv6_host_address, ref_count);
        return 0;
    }
    else
    {
        return BDMF_ERR_NOENT;
    }
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

/* "ipv6_host_table" attribute read callback */
static int system_attr_ipv6_host_address_table_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
                                              uint32_t size)
{
#if defined(CONFIG_RUNNER_CSO)
    int res;
    bdmf_ipv6_t *ipv6_host_address = (bdmf_ipv6_t *)val;
    uint16_t ref_count;

    /*Read and return entry at index if reference count greater than zero*/
    res = rdd_ipv6_host_address_table_get(index, ipv6_host_address, &ref_count);
    if (res)
        return res;

    return (ref_count > 0) ? 0 : BDMF_ERR_NOENT;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

/* "ipv6_host_table" attribute find callback */
static int system_attr_ipv6_host_address_table_find(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index,
                                              void *val, uint32_t size)
{
#if defined(CONFIG_RUNNER_CSO)
    bdmf_ipv6_t *ipv6_host_address = (bdmf_ipv6_t *)val;
    uint32_t ii;

    /*Search for entry with matching address and greater than zero reference count*/
    for (ii = 0; ii < CPU_DEFS_IPV6_HOST_TBL_SIZE; ++ii)
    {
        bdmf_ipv6_t test_val;
        uint16_t ref_count;
        int res = rdd_ipv6_host_address_table_get(ii, &test_val, &ref_count);
        assert(!res);

        if ((!memcmp(&test_val, ipv6_host_address, sizeof(bdmf_ipv6_t))) && (ref_count > 0))
        {
            /*Entry found. Set the index to return */
            *index = ii;

            return 0;
        }
    }

    /*Not found*/
    return BDMF_ERR_NOENT;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

/* "ipv6_host_table" attribute add callback */
static int system_attr_ipv6_host_address_table_add(struct bdmf_object *mo, struct bdmf_attr *ad,
                                             bdmf_index *index, const void *val, uint32_t size)
{
#if defined(CONFIG_RUNNER_CSO)
    bdmf_ipv6_t *ipv6_host_address = (bdmf_ipv6_t *)val;
    uint32_t ii;
    bdmf_ipv6_t dummy_int;
    uint16_t ref_count;
    int res;

    /*Search for entry. Bump reference count if found.*/
    if (!system_attr_ipv6_host_address_table_find(mo, ad, index, (void *)val, size))
    {
        res = rdd_ipv6_host_address_table_get(*index, &dummy_int, &ref_count);
        assert(!res);
        rdd_ipv6_host_address_table_set(*index, ipv6_host_address, ++ref_count);
        return 0;
    }

    /*Find a free entry. Reference count 0 means entry is free.*/
    for (ii = 0; ii < CPU_DEFS_IPV6_HOST_TBL_SIZE; ++ii)
    {
        res = rdd_ipv6_host_address_table_get(ii, &dummy_int, &ref_count);
        assert(!res);

        if (ref_count == 0)
        {
            /*Free entry found. Use it*/
            rdd_ipv6_host_address_table_set(ii, ipv6_host_address, 1 /*reference count*/);
            /* set the index to return */
            *index = ii;
            return 0;
        }
    }

    /*No free entries available*/
#if defined(CONFIG_RUNNER_CSO_BY_HASH)
    return BDMF_ERR_NORES;
#else
    *index = BDMF_INDEX_UNASSIGNED;
    /* Suppress bdmf err print */
    return 0;
#endif
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}


/* Channel selector string to internal value */
static int system_fpm_pool_cfg_val_to_s(struct bdmf_object *mo,
    struct bdmf_attr *ad, const void *val, char *sbuf, uint32_t size)
{
    uint32_t fpm_pool = *(uint32_t *)val;

    sprintf(sbuf, "[3]:x%d [2]:x%d [1]:x%d [0]:x%d", (fpm_pool >> 24) & 0xff, (fpm_pool >> 16) & 0xff, (fpm_pool >> 8) & 0xff, fpm_pool & 0xff);
    return 0;
}



/* "host_mac_table" attribute delete callback */
static int system_host_mac_address_table_delete(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index)
{
    return system_host_mac_address_table_delete_ex(index);
}

/* "host_mac_table" attribute read callback */
static int system_host_mac_address_table_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
                                              uint32_t size)
{
    return system_host_mac_address_table_read_ex(index, val, size);
}

static int system_attr_ic_all_fields_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    int rc;

    int32_t tbl_id = rdpa_ic_gen_location_to_ic_table((int32_t)index);
    
    rc = rdd_tcam_get_all_fields(tbl_id, val);

    return rc;
}

/* "host_mac_table" attribute find callback */
static int system_host_mac_address_table_find(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index,
                                              void *val, uint32_t size)
{
    return system_host_mac_address_table_find_ex(index, val, size);
}

/* "host_mac_table" attribute add callback */
static int system_host_mac_address_table_add(struct bdmf_object *mo, struct bdmf_attr *ad,
                                             bdmf_index *index, const void *val, uint32_t size)
{
    return system_host_mac_address_table_add_ex(index, val, size);
}

/* "host_mac_table" attribute get_next callback */
int system_host_mac_address_table_get_next(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index)
{
    return system_host_mac_address_table_get_next_ex(index);
}

int system_attr_fll_count_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
    dsptchr_fll_entry fll_entry;
    bdmf_error_t rc = ag_drv_dsptchr_fll_entry_get(
#if (CHIP_VER >= RDP_GEN_100)
        0,
#endif /* #if (CHIP_VER >= RDP_GEN_100) */
        &fll_entry);
    if (BDMF_ERR_OK == rc)
    {
        *(uint32_t *)val = fll_entry.count;
    }
    return rc;
}

int system_attr_flldes_buffavail_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
    return ag_drv_dsptchr_flldes_bufavail_get(
#if (CHIP_VER >= RDP_GEN_100)
        0,
#endif /* #if (CHIP_VER >= RDP_GEN_100) */
        (uint32_t *)val);
}

int system_attr_fll_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, 
    void *val, uint32_t size)
{
    uint32_t bfout;
    bdmf_error_t rc = system_attr_fll_count_read(mo, ad, index, (void *)&bfout, sizeof(bfout));

    if (BDMF_ERR_OK == rc)
    {
        uint32_t buffavail;

        rc = system_attr_flldes_buffavail_read(mo, ad, index, (void *)&buffavail, sizeof(buffavail));
        if (BDMF_ERR_OK == rc)
        {
            rdpa_system_stat_t rdpa_system_stat;

            rc = system_attr_ingress_drop_read((void *)&rdpa_system_stat, sizeof(rdpa_system_stat));
            if (BDMF_ERR_OK == rc)
            {
                rdpa_fll_stat_t *rdpa_fll = (rdpa_fll_stat_t *)val;

                rdpa_fll->bfout = bfout;
                rdpa_fll->buffavail = buffavail;
                rdpa_fll->ingress_drops = rdpa_system_stat.common.ingress_resources_congestion;
            }
        }
    }
    return rc;
}
/**
 * Read XLIF_ALL channel ALL XLIF_RX_IF overflow bitflags into \a val. 
 * Bit xrdp_id * BBH_CHANNELS_COUNT + 0 is for xrdp_id's channel 0, 
 * bit xrdp_id * BBH_CHANNELS_COUNT + 1 is for xrdp_id's channel 1, etc.
 * When XLIF_XRDP_BLOCK_READ: BCM68375 and BCM68565 use ag_drv_xlif_xrdp[0-1]_...; other platforms
 * (e.g. BCM6837, BCM6888) use ag_drv_xlif_xrdp[0-2]_... where present; each for channels [0-3].
 * Otherwise: \a val is 0 and returns BDMF_ERR_NOT_SUPPORTED.
 */
static bdmf_error_t xlif_all_ch_all_rx_if_oflw_flags_get(uint32_t *val)
{
    bdmf_error_t rc = BDMF_ERR_OK;
#ifdef XLIF_XRDP_BLOCK_READ
#define BBH_CHANNELS_COUNT 4
    typedef bdmf_error_t (*xlf_rdp_channel_rx_if_oflw_flag_get_fp)(uint8_t channel_id, bdmf_boolean *oflw);
    uint8_t xrdp_id, channel_id;
    bdmf_boolean oflw;
    xlf_rdp_channel_rx_if_oflw_flag_get_fp xlf_rdp_channel_rx_if_oflw_flag_get_array[] =
    {
        ag_drv_xlif_xrdp0_channel_xlif_rx_if_oflw_flag_get,
        ag_drv_xlif_xrdp1_channel_xlif_rx_if_oflw_flag_get,
#if !defined(BCM68375) && !defined(BCM68565) && !defined(BCM68565B0)
        ag_drv_xlif_xrdp2_channel_xlif_rx_if_oflw_flag_get,
#endif /* #if !defined(BCM68375) && !defined(BCM68565) && !defined(BCM68565B0) */
        NULL,
    };

    *val = 0;

    for (xrdp_id = 0; (BDMF_ERR_OK == rc) && (NULL != xlf_rdp_channel_rx_if_oflw_flag_get_array[xrdp_id]); xrdp_id++)
    {
        for (channel_id = 0; (BDMF_ERR_OK == rc) && (channel_id < BBH_CHANNELS_COUNT); channel_id++)
        {
            oflw = 0;
            rc = xlf_rdp_channel_rx_if_oflw_flag_get_array[xrdp_id](channel_id, &oflw);
            if (BDMF_ERR_OK == rc)
            {
                *val |= (((uint32_t)(oflw ? 0x01 : 0x00)) << (xrdp_id * BBH_CHANNELS_COUNT + channel_id));
            }
        }
    }
#else /* XLIF_XRDP_BLOCK_READ */
    *val = 0;
    rc = BDMF_ERR_NOT_SUPPORTED;
#endif /* !XLIF_XRDP_BLOCK_READ */
    return rc;
}

int system_attr_xlif_rx_if_oflw_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, 
    void *val, uint32_t size)
{
    return xlif_all_ch_all_rx_if_oflw_flags_get(&((rdpa_xlif_rx_if_oflw_stat_t *)val)->flags);
}

struct bdmf_aggr_type fpm_resources_type =
{
    .name = "fpm_resources", .struct_name = "rdp_fpm_resources_t",
    .help = "FPM resources",
    .size = sizeof(rdp_fpm_resources_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "fpm_pool_memory_size", .help = "FPM pool memory size", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdp_fpm_resources_t, fpm_pool_memory_size)
        },
        { .name = "fpm_buf_size", .help = "FPM buffer (token) size", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdp_fpm_resources_t, fpm_buf_size)
        },
        { .name = "hardware_supported_total_fpm_tokens", .help = "Total number of FPM tokens supported by the hardware", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdp_fpm_resources_t, hardware_supported_total_fpm_tokens)
        },
        { .name = "configured_total_fpm_tokens", .help = "Total number of FPM tokens available to the system", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdp_fpm_resources_t, configured_total_fpm_tokens)
        },
        { .name = "fpm_pool_configuration", .help = "FPM pools multipliers", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdp_fpm_resources_t, fpm_pool_configuration),
            .val_to_s = system_fpm_pool_cfg_val_to_s
        },
        /* max_agg_bytes isn't an FPM resource but it is used along with the FPM resources to understand the memory and token utilization */
        { .name = "max_agg_bytes", .help = "QM max bytes per aggregated PD", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdp_fpm_resources_t, max_agg_bytes)
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(fpm_resources_type);


struct bdmf_aggr_type ports_profile_type =
{
    .name = "ports_profile", .struct_name = "ports_profile_t",
    .help = "Ports profiles",
    .size = sizeof(ports_profile_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "port_enable", .help = "is this port enable", .size = sizeof(uint32_t),
            .type = bdmf_attr_boolean, .offset = offsetof(ports_profile_t, port_enable)
        },
        { .name = "port_speed", .help = "port speed", .size = sizeof(port_speed_e),
            .type = bdmf_attr_enum, .offset = offsetof(ports_profile_t, port_speed), .ts.enum_table = &port_speed_enum_table
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(ports_profile_type);

struct bdmf_aggr_type rnr_irq_type =
{
    .name = "rnr_irq", .struct_name = "rdpa_rnr_irq_t",
    .help = "Runner interrupt info",
    .fields = (struct bdmf_attr[]) {
        { .name = "irq_num", .help = "Linux IRQ number",
          .type = bdmf_attr_number, .size = sizeof(int),
          .offset = offsetof(rdpa_rnr_irq_t, irq_num)
        },
        { .name = "isr", .help = "ISR function pointer",
          .type = bdmf_attr_pointer, .size = sizeof(void *),
          .offset = offsetof(rdpa_rnr_irq_t, isr)
        },
        { .name = "priv", .help = "ISR private data",
          .type = bdmf_attr_pointer, .size = sizeof(void *),
          .offset = offsetof(rdpa_rnr_irq_t, priv)
        },
        { .name = "name", .help = "IRQ base name (prefixed with rnr_ at registration)",
          .type = bdmf_attr_string, .size = sizeof(((rdpa_rnr_irq_t *)0)->name),
          .offset = offsetof(rdpa_rnr_irq_t, name)
        },
        { .name = "affinity", .help = "CPU affinity mask",
          .type = bdmf_attr_number, .size = sizeof(long unsigned int),
          .flags = BDMF_ATTR_UNSIGNED,
          .offset = offsetof(rdpa_rnr_irq_t, affinity)
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(rnr_irq_type);

/* "rnr_irq" attribute add callback — allocate the next free Runner interrupt ID */
static int system_attr_rnr_irq_add(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index *index, const void *val, uint32_t size)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t avail = ~system->irq_alloc_bmap;
    int id;

    if (!avail)
        return BDMF_ERR_NORES;

    id = __builtin_ctz(avail);
    system->irq_alloc_bmap |= (1u << id);
    system->rnr_irq[id].isr = NULL;
    system->rnr_irq[id].priv = NULL;
    system->rnr_irq[id].affinity = 0;
    *index = (bdmf_index)id;
    return 0;
}

/* "rnr_irq" attribute delete callback — free a previously allocated Runner interrupt ID */
static int system_attr_rnr_irq_del(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(mo);

    if ((unsigned)index >= RDPA_CPU_IRQ_NUM_OF)
        return BDMF_ERR_RANGE;
    if (!(system->irq_alloc_bmap & (1u << index)))
        return BDMF_ERR_NOENT;

#if !defined(BDMF_SYSTEM_SIM) && !defined(RDP_SIM)
    if (system->rnr_irq[index].isr)
    {
        int irq_num = rdpa_irq_get_byname_index(IRQ_NAME_QUEUE, (int)index);
        bcm_hal_map_interrupt_free(system->rnr_irq[index].priv, (unsigned int)irq_num);
    }
#else
    if (system->rnr_irq[index].isr)
        bdmf_int_disconnect((int)index, system->rnr_irq[index].priv);
#endif
    system->irq_alloc_bmap &= ~(1u << index);
    system->rnr_irq[index].isr  = NULL;
    system->rnr_irq[index].priv = NULL;
    system->rnr_irq[index].affinity = 0;
    return 0;
}

/* "rnr_irq" attribute read callback — return the full rnr_irq info for an allocated slot */
static int system_attr_rnr_irq_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_rnr_irq_t *info = val;

    if ((unsigned)index >= RDPA_CPU_IRQ_NUM_OF)
        return BDMF_ERR_RANGE;
    if (!(system->irq_alloc_bmap & (1u << index)))
        return BDMF_ERR_NOENT;

#if !defined(BDMF_SYSTEM_SIM) && !defined(RDP_SIM)
    info->irq_num = rdpa_irq_get_byname_index(IRQ_NAME_QUEUE, (int)index);
#else
    info->irq_num = (int)index;
#endif
    info->isr  = system->rnr_irq[index].isr;
    info->priv = system->rnr_irq[index].priv;
    info->affinity = system->rnr_irq[index].affinity;
    bdmf_strscpy(info->name, system->rnr_irq[index].name, sizeof(info->name));
    return 0;
}

/* "rnr_irq" attribute write callback — register the ISR with the kernel and store state */
static int system_attr_rnr_irq_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(mo);
    const rdpa_rnr_irq_t *info = val;

    if ((unsigned)index >= RDPA_CPU_IRQ_NUM_OF)
        return BDMF_ERR_RANGE;
    if (!(system->irq_alloc_bmap & (1u << index)))
        return BDMF_ERR_NOENT;

    char final_name[16];

    if (info->name[0] == '@')
        snprintf(final_name, sizeof(final_name), "%s", info->name + 1);
    else
        snprintf(final_name, sizeof(final_name), "rnr_%s", info->name);

    if (info->isr)
    {
        int irq_num = rdpa_irq_get_byname_index(IRQ_NAME_QUEUE, (int)index);
        int rc;
#if !defined(BDMF_SYSTEM_SIM) && !defined(RDP_SIM)
        rc = (int)bcm_hal_map_interrupt((FN_HANDLER)info->isr, final_name,
                                     info->priv, (unsigned int)irq_num);
#else
        rc = bdmf_int_connect(irq_num, 0, BDMF_IRQF_DISABLED, info->isr, final_name, info->priv);
#endif
        if (rc)
            return BDMF_ERR_INTERNAL;

#if !defined(BDMF_SYSTEM_SIM) && !defined(RDP_SIM)
        {
            unsigned long affinity_mask = info->affinity ? info->affinity : system->rnr_irq[index].affinity;
            if (affinity_mask && irq_num > 0)
            {
                struct cpumask cpus_mask;
                unsigned long cpu_num;

                cpumask_clear(&cpus_mask);
                for_each_set_bit(cpu_num, &affinity_mask, BITS_PER_LONG)
                    cpumask_set_cpu(cpu_num, &cpus_mask);
                BcmHalSetIrqAffinity(irq_num, &cpus_mask);
            }
        }
#endif
    }
    system->rnr_irq[index].isr  = info->isr;
    system->rnr_irq[index].priv = info->priv;
    system->rnr_irq[index].affinity = info->affinity;
    bdmf_strscpy(system->rnr_irq[index].name, final_name, sizeof(system->rnr_irq[index].name));
    return 0;
}

/* Object attribute descriptors */
static struct bdmf_attr system_attrs[] =
{
    { .name = "init_cfg", .help = "Initial System Configuration", .offset = offsetof(system_drv_priv_t, init_cfg),
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "system_init_config",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG | BDMF_ATTR_MANDATORY
    },
    { .name = "cfg", .help = "System Configuration that can be changed in run-time",
        .offset = offsetof(system_drv_priv_t, cfg),
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "system_config",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .write = system_attr_cfg_write
    },
    { .name = "sw_version", .help = "Software version",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "sw_version",
        .offset = offsetof(system_drv_priv_t, sw_version), .flags = BDMF_ATTR_READ
    },
    { .name = "clock_gate", .help = "Enable/Disable clock auto-gating feature",
        .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE,
        .read = system_attr_clock_gate_read,
        .write = system_attr_clock_gate_write
    },
    { .name = "stat", .help = "Drop statistics",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "system_stat",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_STAT  | BDMF_ATTR_WRITE,
        .read = system_attr_stat_read, .write = system_attr_stat_write_ex
    },
    { .name = "dbg_stat", .help = "RDPA debug statuses",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "debug_stat",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_STAT | BDMF_ATTR_NO_AUTO_GEN | BDMF_ATTR_WRITE,
        .read = system_attr_debug_stat_read, .write = system_attr_debug_stat_write_ex
    },
    { .name = "drop_precedence", .help = "Drop precedence flow entry",
        .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
        .array_size = 32, .index_type = bdmf_attr_aggregate, .index_ts.aggr_type_name = "dp_key",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .offset = offsetof(system_drv_priv_t, dp_bitmask),
        .write = system_attr_dp_write,
        .read = system_attr_dp_read,
        .get_next = system_attr_dp_get_next,
    },
    { .name = "tpid_detect", .help = "TPID Detect",
        .array_size = rdpa_tpid_detect__num_of,
        .index_type = bdmf_attr_enum, .index_ts.enum_table = &rdpa_tpid_detect_enum_table,
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "system_tpid_detect_cfg",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .offset = offsetof(system_drv_priv_t, tpids_detect),
        .write = system_attr_tpid_detect_write, .read = system_attr_tpid_detect_read,
    },
    { .name = "tod", .help = "Time Of Day",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "system_tod",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_CONFIG,
        .read = system_attr_tod_read
    },
    { .name = "cpu_reason_to_tc", .help = "CPU Reason to TC global configuration",
        .array_size = rdpa_cpu_reason__num_of,
        .index_type = bdmf_attr_enum, .index_ts.enum_table = &rdpa_cpu_reason_enum_table,
        .type = bdmf_attr_number, .size = sizeof(uint8_t),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .write = system_attr_cpu_reason_to_tc_write_ex, .read = system_attr_cpu_reason_to_tc_read_ex,
    },
    { .name = "ipv4_host_address_table", .help = "IPv4 Host Address Table Entry",
        .array_size = RDPA_SYSTEM_IPV4_HOST_ADDRESS_TABLE_SIZE,
        .type = bdmf_attr_ipv4_addr, .size = sizeof(bdmf_ipv4),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .add = system_attr_ipv4_host_address_table_add,
        .del = system_attr_ipv4_host_address_table_delete,
        .read = system_attr_ipv4_host_address_table_read,
        .find = system_attr_ipv4_host_address_table_find,
    },
    { .name = "ipv6_host_address_table", .help = "IPv6 Host Address Table Entry",
        .array_size = RDPA_SYSTEM_IPV6_HOST_ADDRESS_TABLE_SIZE,
        .type = bdmf_attr_ipv6_addr, .size = sizeof(bdmf_ipv6_t),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .add = system_attr_ipv6_host_address_table_add,
        .del = system_attr_ipv6_host_address_table_delete,
        .read = system_attr_ipv6_host_address_table_read,
        .find = system_attr_ipv6_host_address_table_find,
    },
    { .name = "qm_cfg", .help = "Configuration for dynamic Queue allocation", .offset = offsetof(system_drv_priv_t, qm_cfg),
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "system_qm_config",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG,
        .write = system_attr_qm_write
    },
    { .name = "natc_tbl_cfg", .help = "Configuration for NATC Tables",
        .offset = offsetof(system_drv_priv_t, natc_tbl_cfg),
        .array_size = RDD_NATC_NUM_TABLES, .index_type = bdmf_attr_number,
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "system_natc_tbl_config",
        .flags = BDMF_ATTR_READ,
        .read = system_attr_natc_tbl_cfg_read,
    },
    { .name = "port_tm_map", .help = "Port to TM Core mapping",
        .array_size = RDPA_SYSTEM_PORT_TM_MAP_TABLE_SIZE,
        .type = bdmf_attr_enum_mask, .ts.enum_table = &rdpa_tm_map_port_enum_table,
        .size = sizeof(uint32_t), .flags = BDMF_ATTR_READ | BDMF_ATTR_NO_AUTO_GEN,
        .read = system_attr_port_tm_core_map_read_ex,
    },
    { .name = "packet_buffer_cfg", .help = "FPM packet buffer configuration for User Groups", .offset = offsetof(system_drv_priv_t, packet_buffer_cfg),
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "system_packet_buffer_cfg",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .write = system_attr_packet_buffer_cfg_write
    },
    {.name = "high_prio_tc_threshold", .help = "TC threshold for high priority traffic (TC7 - highest TC)",
        .type = bdmf_attr_enum,
        .ts.enum_table = &rdpa_tc_enum_table, .size = sizeof(uint8_t),
        .offset = offsetof(system_drv_priv_t , high_prio_tc_thresh),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG,
    },
    { .name = "counter_cfg", .help = "Define the counter configuration and get available counters",
            .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "system_counter_cfg",
            .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG,
            .offset = offsetof(system_drv_priv_t, counter_cfg),
            .write = system_counter_cfg_write_ex,
    },
    {.name = "fpm_isr_delay_timer_period", .help = "FPM ISR delay timer period (msec)",
        .type = bdmf_attr_number, .size = sizeof(uint32_t),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = system_attr_fpm_isr_delay_timer_read_ex,
        .write = system_attr_fpm_isr_delay_timer_write_ex,
    },
    {.name = "natc_counter", .help = "NAT Cache counters",
        .array_size = RDPA_SYSTEM_NATC_TABLES_NUM,
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "natc_cntr",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = system_attr_natc_counter_read_ex, .write = system_attr_natc_counter_write_ex
    },
    {.name = "ih_cong_threshold", .help = "IH Buffer threshold for congestion state (congested when IH buffer is below the configured value)",
        .type = bdmf_attr_number, .size = sizeof(uint8_t),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = system_attr_ih_cong_threshold_read_ex,
        .write = system_attr_ih_cong_threshold_write_ex,
    },
    {.name = "ingress_congestion_ctrl", .help = "Enable/Disable ingress congestion control",
        .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE,
        .read = system_attr_ing_cong_ctrl_read_ex,
        .write = system_attr_ing_cong_ctrl_write_ex,
    },
    { .name = "parser_cfg", .help = "Parser Configuration",
        .offset = offsetof(system_drv_priv_t, parser_cfg),
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "parser_config",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .write = system_attr_parser_cfg_write_ex,
    },
    { .name = "dos_attack_reason", .help = "Vector of DOS attack reasons",
        .size = sizeof(uint16_t),
        .offset = offsetof(system_drv_priv_t, dos_attack_cfg),
        .type = bdmf_attr_enum_mask, .ts.enum_table = &rdpa_dos_attack_reason_enum_table,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .write = system_attr_dos_attack_cfg_write_ex,
    },
    {.name = "system_resources", .help = "Return system resources",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "system_resources",
        .size = sizeof(rdpa_system_resources_t),
        .flags = BDMF_ATTR_READ,
        .read = system_attr_resources_read,
    },
    {.name = "fpm_resources", .help = "FPM resources",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "fpm_resources",
        .size = sizeof(rdp_fpm_resources_t),
        .flags = BDMF_ATTR_READ,
        .read = system_attr_fpm_resources_read_ex,
    },
    { .name = "host_mac_address_table", .help = "Host MAC Address Table Entry",
        .type = bdmf_attr_ether_addr, .size = sizeof(bdmf_mac_t),
        .array_size = RDPA_SYSTEM_HOST_MAC_ADDRESS_TABLE_SIZE,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .add = system_host_mac_address_table_add, .del = system_host_mac_address_table_delete,
        .read = system_host_mac_address_table_read,
        .find = system_host_mac_address_table_find,
        .get_next = system_host_mac_address_table_get_next
    },
    {.name = "fll_count", .help = "Read counter",
        .type = bdmf_attr_number, .size = sizeof(uint32_t),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_NOLOCK,
        .read = system_attr_fll_count_read, 
    },
    {.name = "flldes_buffavail", .help = "Read ingress available buffs",
        .type = bdmf_attr_number, .size = sizeof(uint32_t),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_NOLOCK,
        .read = system_attr_flldes_buffavail_read, 
    },
    {.name = "fll_stat", .help = "Read ingress stats",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "fll_stat",
        .size = sizeof(rdpa_fll_stat_t),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_NOLOCK,
        .read = system_attr_fll_stat_read,
    },
    {.name = "xlif_rx_if_oflw_stat", .help = "Read XLIF RX IF Overflow stats",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "xlif_rx_if_oflw_stat",
        .size = sizeof(rdpa_xlif_rx_if_oflw_stat_t),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_NOLOCK,
        .read = system_attr_xlif_rx_if_oflw_stat_read,
    },
    {   .name = "power_mode", .help = "set HW frequency according to SMC configuration",
        .type = bdmf_attr_boolean,
        .flags = BDMF_ATTR_WRITE | BDMF_ATTR_NOLOCK,
        .write = system_attr_power_mode_write
    },
    { .name = "ingress_class_all_tbl_fields", .help = "Ingress Class all tables fields",
        .type = bdmf_attr_number,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_NOLOCK |  BDMF_ATTR_NO_RANGE_CHECK,
        .array_size =  (TCAM_IC_MODULE_LAST + 1),
        .size = sizeof(uint64_t), 
        .read = system_attr_ic_all_fields_read
    },
    { .name = "rnr_irq",
      .help = "Runner interrupt ID allocator (add=alloc, del=free, read/write=irq info+ISR)",
      .type = bdmf_attr_aggregate, .ts.aggr_type_name = "rnr_irq",
      .array_size = RDPA_CPU_IRQ_NUM_OF,
      .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG | BDMF_ATTR_NOLOCK,
      .add   = system_attr_rnr_irq_add,
      .del   = system_attr_rnr_irq_del,
      .read  = system_attr_rnr_irq_read,
      .write = system_attr_rnr_irq_write,
    },
 BDMF_ATTR_LAST
};

static int system_drv_init(struct bdmf_type *drv);
static void system_drv_exit(struct bdmf_type *drv);

struct bdmf_type system_drv =
{
    .name = "system",
    .description = "RDPA system",
    .drv_init = system_drv_init,
    .drv_exit = system_drv_exit,
    .pre_init = system_pre_init,
    .post_init = system_post_init,
    .pre_destroy = system_pre_destroy,
    .destroy = system_destroy,
    .extra_size = sizeof(system_drv_priv_t),
    .aattr = system_attrs,
    .max_objs = 1,
    .flags = BDMF_DRV_FLAG_ROOT | BDMF_DRV_FLAG_NOLOCK_ON_CREATE,
};
DECLARE_BDMF_TYPE(rdpa_system, system_drv);

/* Init/exit module. Cater for GPL layer */
static int system_drv_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_system_drv = rdpa_system_drv;
    f_rdpa_system_get = rdpa_system_get;
#endif

    system_drv_init_ex();
#if (CHIP_VER == RDP_GEN_62) && defined(__KERNEL__) && \
    !defined(CONFIG_BCM_QEMU_SIM) && !defined(CONFIG_BRCM_QEMU)
    xrdp_div_change_notifier_register(&rdpa_xrdp_div_change_nb);
#endif
    return 0;
}

static void system_drv_exit(struct bdmf_type *drv)
{
#if (CHIP_VER == RDP_GEN_62) && defined(__KERNEL__) && \
    !defined(CONFIG_BCM_QEMU_SIM) && !defined(CONFIG_BRCM_QEMU)
    xrdp_div_change_notifier_unregister(&rdpa_xrdp_div_change_nb);
#endif
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_system_drv = NULL;
    f_rdpa_system_get = NULL;
#endif
}

/** Get system object by key
 * \param[out] system_obj     Object handle
 * \return  0=OK or error <0
 */
int rdpa_system_get(bdmf_object_handle *system_obj)
{
    if (system_object)
    {
        bdmf_get(system_object);
        *system_obj = system_object;
        return 0;
    }
    return BDMF_ERR_NOENT;
}

/*************************************************************************
 * Functions in use by other drivers internally
 ************************************************************************/

bdmf_boolean rdpa_is_car_mode(void)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(system_object);
    rdpa_system_cfg_t *cfg = &(system->cfg);
    return cfg->car_mode;
}

bdmf_boolean rdpa_ic_dbg_stats_enabled(void)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(system_object);
    rdpa_system_cfg_t *cfg = &(system->cfg);
    return cfg->ic_dbg_stats;
}

bdmf_boolean rdpa_is_gpon_or_xgpon_mode(void)
{
    rdpa_port_type wan_type = rdpa_vport_to_port_type(RDD_WAN0_VPORT);

    return wan_type == rdpa_port_gpon || wan_type == rdpa_port_xgpon || wan_type == rdpa_port_hsp;
}

bdmf_boolean rdpa_is_epon_or_xepon_mode(void)
{
    bdmf_object_handle epon_obj = rdpa_port_epon_object_get();
    return (epon_obj != NULL);
}

bdmf_boolean rdpa_is_ext_switch_mode(rdpa_port_type type)
{
    const rdpa_system_init_cfg_t *init_cfg = _rdpa_system_init_cfg_get();

    return (type == rdpa_port_sf2_emac) && init_cfg->runner_ext_sw_cfg.enabled &&
        (init_cfg->runner_ext_sw_cfg.type == rdpa_brcm_hdr_opcode_0 ||
            init_cfg->runner_ext_sw_cfg.type == rdpa_brcm_hdr_opcode_1);
}

bdmf_boolean is_triple_tag_detect(void)
{
    return (bdmf_boolean)triple_tag_detect_ref_count;
}

int _rdpa_system_num_wan_get(void)
{
    return num_wan;
}

int _rdpa_system_num_lan_get(void)
{
    return num_lan;
}

int _rdpa_system_resources_get(rdpa_system_resources_t *sys_res)
{
#if defined(BCM6846) || defined(BCM6856)
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(system_object);
#endif

    if (sys_res == NULL)
        return BDMF_ERR_NOMEM;

#if defined(CONFIG_BCM_PON) || defined(BCM_PON_XRDP) || defined(BCM63158) || defined(BCM6813)
    sys_res->num_iptv_entries = RDPA_MAX_IPTV_CHANNELS;
    sys_res->num_tcont = RDPA_MAX_TCONT;
    sys_res->num_llid = RDPA_EPON_MAX_LLID;
    sys_res->num_ds_gems = RDPA_MAX_GEM_FLOW;
    sys_res->num_us_gems = RDPA_MAX_GEM_FLOW;
    sys_res->fpm_token_size = (uint32_t)rdpa_bpm_buffer_size_get();
#if !defined(RDP_UFC) && !defined(BCM63158) && !defined(BCM6813)
    sys_res->num_dscp2pbit_tables = (uint8_t)RDD_DSCP_TO_PBITS_MAP_TABLE_SIZE;
#endif

#if defined(BCM6846) || defined(BCM6856)
    if (system->init_cfg.iptv_table_size == rdpa_table_256_entries)
    {
        sys_res->num_iptv_entries = NUM_TABLE_ENTRIES_256;
        sys_res->num_mac_entries = NUM_TABLE_ENTRIES_1024;
    }
    else
    {
        sys_res->num_iptv_entries = NUM_TABLE_ENTRIES_1024;
        sys_res->num_mac_entries = NUM_TABLE_ENTRIES_512;
    }
#endif /* #if defined(BCM6856) || defined(BCM6846) */
#endif /* defined(CONFIG_BCM_PON)|| defined(BCM_PON_XRDP) || defined(BCM63158) || defined(BCM6813)*/

    sys_res->num_policers = RDPA_TM_MAX_POLICER;

    return BDMF_ERR_OK;
}

const rdpa_system_init_cfg_t *_rdpa_system_init_cfg_get(void)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(system_object);

#if defined(BCM6858)
    system->init_cfg.iptv_table_size = rdpa_table_1024_entries;
#endif
    return &system->init_cfg;
}

const rdpa_qm_cfg_t *_rdpa_system_qm_cfg_get(void)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(system_object);

    return &system->qm_cfg;
}

const rdpa_sw_version_t *_rdpa_system_sw_version_get(void)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(system_object);

    return &system->sw_version;
}

rdpa_natc_tbl_cfg_t *_rdpa_system_natc_tbl_cfg_get(void)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(system_object);

    return system->natc_tbl_cfg;
}

rdpa_packet_buffer_cfg_t *_rdpa_system_packet_buffer_cfg_get(void)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(system_object);

    return &system->packet_buffer_cfg;
}

const rdpa_counter_cfg_t *_rdpa_system_counter_cfg_get(void)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(system_object);
    return &system->counter_cfg;
}

rdpa_cpu_tc _rdpa_system_high_prio_tc_thr_get(void)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(system_object);

    return system->high_prio_tc_thresh;
}

const rdpa_system_cfg_t *_rdpa_system_cfg_get(void)
{
    system_drv_priv_t *system = (system_drv_priv_t *)bdmf_obj_data(system_object);

    return &system->cfg;
}

bdmf_object_handle _rdpa_system_get(void)
{
    return system_object;
}
