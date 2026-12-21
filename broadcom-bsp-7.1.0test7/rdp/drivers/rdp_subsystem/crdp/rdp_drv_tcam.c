/*
    <:copyright-BRCM:2025:DUAL/GPL:standard
    
       Copyright (c) 2025 Broadcom 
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
/*
  rdp_drv_tcam.c
*/

#include "rdp_drv_tcam.h"
#ifdef SIMULATION_BUILD
#include "sim_support.h"
#endif

#ifdef CONFIG_BCM_QEMU_SIM
#define SIMULATION_BUILD
#endif

#ifndef RDP_TCAM_API_HAS_TCAM_PARAMETER
#define RDP_TCAM_DEFAULT_TCAM_ID_IF_NEEDED          rdp_tcam_id tcam_id = RDP_TCAM_ID_0;
#define RDP_TCAM_PASS_TCAM_ID_PARAMETER_IF_NEEDED
#else
#define RDP_TCAM_DEFAULT_TCAM_ID_IF_NEEDED
#define RDP_TCAM_PASS_TCAM_ID_PARAMETER_IF_NEEDED   tcam_id, 
#endif
#define TCAM_KEY_BUILDER_8BIT_FIELDS_NUM    4
#define TCAM_KEY_BUILDER_16BIT_FIELDS_NUM   6
#define TCAM_MAX_KEY_SEGS_IN_A_ROW          (RDP_TCAM_MAX_KEY_SIZE / 128)

static bcmcli_entry *debug_tcam_cli_dir;               /* Pointer to CLI command directory */
BCM_LOG_ID_DECLARE(, tcam_log_id);
BCM_LOG_LEVEL_DECLARE_INIT(, tcam_log_level, DEV_LOG_LEVEL_INFO);

/* TCAM table parameters */
typedef struct 
{
    rdp_tcam_profile profile;       /* Profile id */
    uint32_t max_entries;           /* Pre-configured max size. Can be 0 */
    uint32_t size;                  /* Current size in entries */
    uint32_t num_entries;           /* Number of entries in the table */
    uint32_t priority_count[RDP_TCAM_MAX_PRIORITIES]; /* Per-priority entry count */
    rdp_tcam_key_size key_size;     /* Key size (bits) */
    rdp_tcam_context_size ctx_size; /* Context size (bits) */
    uint32_t key_seg_mask;          /* Key segments allocated for the table */
    uint32_t ctx_seg_mask;          /* Context segments allocated for the table */
    uint32_t ctx_offset;            /* Context offset in the result */
    uint8_t sp_id;                  /* SP id assigned to the table */
#if RDP_TCAM_VERSION > 1
    /* Key map used to build table key from the master key and vice versa.
       The array is indexed by table key byte, counting from left to right.
       Each entry is a byte offset in the master key, counting from left to right */
    uint8_t key_offsets[RDP_TCAM_MAX_KEY_SIZE_BYTES];
#define TCAM_MASTER_KEY_OFFSET_UNMAPPED     0xff
    /* 16 and 8 bit key builder register values contain master key offsets from right-to-left */
    uint8_t key_builder_16bit_fields[TCAM_KEY_BUILDER_16BIT_FIELDS_NUM*TCAM_MAX_KEY_SEGS_IN_A_ROW];
    uint8_t key_builder_8bit_fields[TCAM_KEY_BUILDER_8BIT_FIELDS_NUM*TCAM_MAX_KEY_SEGS_IN_A_ROW];
#endif
} tcam_table;

/* Current TCAM table size in entries. Tables can grow and shrink */
static tcam_table tcam_tables[RDP_TCAM__NUM_OF][RDP_TCAM_TABLE_ID__NUM_OF];

#define TCAM_LOG_DEBUG(_fmt, _args...)  TCAM_LOG(DEBUG, _fmt, ## _args)
#define TCAM_LOG_INFO(_fmt, _args...)   TCAM_LOG(INFO, _fmt, ## _args)
#define TCAM_LOG_ERROR(_fmt, _args...)  TCAM_LOG(ERROR, _fmt, ## _args)

#define TCAM_LOG_DEBUG_OR_ERROR(_err, _fmt, _args...) \
    do { \
        if (_err) { \
            TCAM_LOG(ERROR, _fmt, ## _args);\
        } \
        else { \
            TCAM_LOG(DEBUG, _fmt, ## _args);\
        } \
    } while(0)

#define TCAM_LOG_INFO_OR_ERROR(_err, _fmt, _args...) \
    do { \
        if (_err) { \
            TCAM_LOG(ERROR, _fmt, ## _args);\
        } \
        else { \
            TCAM_LOG(INFO, _fmt, ## _args);\
        } \
    } while(0)

#if RDP_TCAM_VERSION == 1

#define TCAM_ENTRY_VALID    1

/** TCAM commands */
typedef enum
{
    TCAM_CMD_READ       = 0,
    TCAM_CMD_WRITE      = 1,
    TCAM_CMD_COMPARE    = 2,
    TCAM_CMD_INVALIDATE = 3,
} tcam_cmd;

/* Max number of TCAM entries */
static uint32_t tcam_max_entries[RDP_TCAM__NUM_OF];
/* Key and context sizes */
static rdp_tcam_context_size tcam_context_size[RDP_TCAM__NUM_OF];
static rdp_tcam_key_size tcam_key_size[RDP_TCAM__NUM_OF];

/* Per-priority entry count */
static uint32_t tcam_priority_count[RDP_TCAM__NUM_OF][RDP_TCAM_MAX_PRIORITIES];

#else
/* TCAM with multi-search support */

#define TCAM_ENTRY_VALID    3

/** TCAM commands */
typedef enum
{
    TCAM_CMD_READ       = 0,
    TCAM_CMD_WRITE      = 1,
    TCAM_CMD_CTX_READ   = 2,
    TCAM_CMD_CTX_WRITE  = 3,
    TCAM_CMD_SEARCH     = 4,
} tcam_cmd;

typedef enum
{
    TCAM_KEY_BUILDER_FIELD_TYPE_16BIT,
    TCAM_KEY_BUILDER_FIELD_TYPE_8BIT
} tcam_key_builder_field_type;

/* Number of entries in key memory segment */
static uint32_t tcam_key_seg_entries[RDP_TCAM__NUM_OF][RDP_TCAM_KEY_MEM_SEGS];

#endif

/* Keys and context shadow.
   The arrays are allocated dynamically at init time or 
   mapped to the relevant shared memory segments when running simulation 
*/
static rdp_tcam_key_mask *tcam_key_shadow[RDP_TCAM__NUM_OF];
static rdp_tcam_context *tcam_ctx_shadow[RDP_TCAM__NUM_OF];

/* key0, key1 address type
   key0 = key & mask
   key1 = key & ~mask
*/
typedef enum
{
    RDP_TCAM_ADDRESS_KEY0       = 0,
    RDP_TCAM_ADDRESS_KEY1       = 1,
} rdp_tcam_key_index;

/*
 * Internal helpers
 */
static void _drv_tcam_wait_operation_done(rdp_tcam_id tcam_id);
static void _drv_tcam_shift_down(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, uint32_t insert_index);
static void _drv_tcam_shift_up(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, uint32_t delete_index);
static void _drv_tcam_invalidate(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, uint32_t entry);
static void _drv_tcam_key_read(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, uint32_t entry,
    rdp_tcam_key_index key_index, bcmos_bool *is_valid, uint8_t key[]);
static void _drv_tcam_key_write(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, uint32_t entry,
    rdp_tcam_key_index key_index, uint8_t key[]);
static void _drv_tcam_key_mask_to_key0_key1(const rdp_tcam_key *key, const rdp_tcam_key *mask,
    rdp_tcam_key *key0, rdp_tcam_key *key1);
static void _drv_tcam_context_read(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, uint32_t entry, rdp_tcam_context *context);
static void _drv_tcam_context_write(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, uint32_t entry, const rdp_tcam_context *context);
static bcmos_errno _drv_tcam_rule_find_by_key_mask(
    rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, const rdp_tcam_key *key,
    const rdp_tcam_key *mask, uint16_t *rule_index);
static uint32_t _drv_tcam_u8_to_u32(const uint8_t b[]);
static void _drv_tcam_u32_to_u8(uint32_t w, uint8_t b[]);
#if RDP_TCAM_VERSION > 1
static void _drv_tcam_key_mask_build(tcam_table *table, const rdp_tcam_key *master_key,
    const rdp_tcam_key *master_mask, rdp_tcam_key *table_key, rdp_tcam_key *table_mask);
#endif
#ifdef SIMULATION_BUILD
static void tcam_sim_execute(rdp_tcam_id tcam_id);
#endif

static void _drv_tcam_exit(void)
{
    int tcam_id;
#ifdef RDP_TCAM_FEATURE_KEYS_IN_SHMEM
    if (sim_platform_shmem_created())
        return;
#endif
    for (tcam_id = 0; tcam_id < RDP_TCAM__NUM_OF; tcam_id++)
    {
        if (tcam_key_shadow[tcam_id])
        {
            bcmos_free(tcam_key_shadow[tcam_id]);
            tcam_key_shadow[tcam_id] = NULL;
        }
        if (tcam_ctx_shadow[tcam_id])
        {
            bcmos_free(tcam_ctx_shadow[tcam_id]);
            tcam_ctx_shadow[tcam_id] = NULL;
        }
    }
}

static inline tcam_table *_drv_tcam_table(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id)
{
    if (tcam_id >= RDP_TCAM__NUM_OF || table_id >= RDP_TCAM_TABLE_ID__NUM_OF)
        return NULL;
    return &tcam_tables[tcam_id][table_id];
}

static void _drv_tcam_hal_op_set(rdp_tcam_id tcam_id, tcam_cmd op)
{
    TCAM_LOG_DEBUG("hal_tcam_op_set(%u, %u)\n", tcam_id, op);
    hal_tcam_op_set(tcam_id, op);
}

/* Words in TCAM key area are counted from right to left.
 * This driver counts words from left to right.
 * Account for this here
 */
static inline bcmos_errno _drv_tcam_key_in_set(rdp_tcam_id tcam_id, uint8_t word_idx, uint32_t value)
{
    bcmos_errno rc;
    int reg = RDP_TCAM_KEY_SEG_WIDTH_WORDS - 1 - word_idx;
    rc = hal_tcam_key_in_set(tcam_id, reg, value);
    TCAM_LOG_DEBUG("hal_tcam_key_in_set(%u, %u, 0x%08x)->'%s'\n", tcam_id, reg, value, bcmos_strerror(rc));
    return rc;
}

#if RDP_TCAM_VERSION > 1
static void _drv_tcam_hal_invalidate_all(rdp_tcam_id tcam_id)
{
    int i, j;
    TCAM_LOG_INFO("drv_tcam_init: TCAM%d: Invalidating lanes..\n", tcam_id);
    hal_tcam_valid_in_set(tcam_id, 0);
    for (i = 0; i < RDP_TCAM_KEY_SEG_WIDTH_WORDS; i++)
        _drv_tcam_key_in_set(tcam_id, i, 0);
    for (i = 0; i < RDP_TCAM_KEY_MEM_SEGS; i++)
    {
        TCAM_LOG_INFO("drv_tcam_init: TCAM%d: Activating segment %d\n", tcam_id, i);
        for (j = 0; j < RDP_TCAM_KEY_ENTRIES_IN_MEM_SEG; j++)
        {
            uint32_t addr = (j << 1); /* LS bit is KEY0/KEY1 */
            hal_tcam_mem_indirect_addr_set(tcam_id, addr, i);
            _drv_tcam_hal_op_set(tcam_id, 1);
        }
    }
    TCAM_LOG_INFO("drv_tcam_init: TCAM%d: All lanes invalidated\n", tcam_id);
}
#endif

bcmos_errno drv_tcam_init(void)
{
    int tcam_id;

    BCM_LOG_REGISTER("tcam", DEV_LOG_LEVEL_INFO, tcam_log_id);
    TCAM_LOG_INFO("drv_tcam_init: TCAM block address: 0x%lx\n", (unsigned long)RU_BLK_ADDR(TCAM, 0));
    for (tcam_id = 0; tcam_id < RDP_TCAM__NUM_OF; tcam_id++)
    {
#if RDP_TCAM_VERSION > 1
        int i;
#endif
#ifdef RDP_TCAM_FEATURE_KEYS_IN_SHMEM
        if (sim_platform_shmem_created())
        {
            tcam_key_shadow[tcam_id] = GET_SHMEM_REGION_INDEXED("TCAM_KEYS", tcam_id);
            if (tcam_key_shadow[tcam_id] == NULL)
            {
                TCAM_LOG_ERROR("%s: TCAM%d: can't find SHMEM region TCAM_KEYS\n", __FUNCTION__, tcam_id);
                return BCM_ERR_INTERNAL;
            }
#if RDP_TCAM_VERSION > 1
            tcam_ctx_shadow[tcam_id] = GET_SHMEM_REGION_INDEXED("TCAM_CONTEXTS", tcam_id);
            if (tcam_ctx_shadow[tcam_id] == NULL)
            {
                TCAM_LOG_ERROR("%s: TCAM%d: can't find SHMEM region TCAM_CONTEXTS\n", __FUNCTION__, tcam_id);
                return BCM_ERR_INTERNAL;
            }
#endif
        }
#endif
        if (tcam_key_shadow[tcam_id] == NULL)
        {
            tcam_key_shadow[tcam_id] = bcmos_calloc(sizeof(rdp_tcam_key_mask) * RDP_TCAM_MAX_TABLE_SIZE);
        }
        if (tcam_ctx_shadow[tcam_id] == NULL)
        {
            tcam_ctx_shadow[tcam_id] = bcmos_calloc(sizeof(rdp_tcam_context) * RDP_TCAM_MAX_TABLE_SIZE);
        }
        if (tcam_key_shadow[tcam_id] == NULL || tcam_ctx_shadow[tcam_id] == NULL)
        {
            _drv_tcam_exit();
            return BCM_ERR_NOMEM;
        }
        /* Activate all TCAM lines */
#if RDP_TCAM_VERSION > 1
        hal_tcam_cfg_blksel_set(tcam_id, 0, 0xffffffff);
        hal_tcam_cfg_blksel_set(tcam_id, 1, 0xffffffff);
        for (i = 0; i < RDP_TCAM_CTX_MEM_SEGS * RDP_TCAM_KEY_SEG_WIDTH / 32; i++)
            hal_tcam_cfg_dinm_set(tcam_id, i, 0xffffffff);
        _drv_tcam_hal_invalidate_all(tcam_id);
#endif
    }

    return BCM_ERR_OK;
}

/* key size in bits */
static inline uint32_t _drv_tcam_key_size(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id)
{
#if RDP_TCAM_VERSION == 1
    return tcam_key_size[tcam_id];
#else
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    return table ? table->key_size : 0;
#endif
}

/* key size in bytes */
static inline uint32_t _drv_tcam_key_size_bytes(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id)
{
    return _drv_tcam_key_size(tcam_id, table_id) / 8;
}

/* key size in words */
static inline uint32_t _drv_tcam_key_size_words(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id)
{
    return _drv_tcam_key_size(tcam_id, table_id) / 32;
}

/* Context size in bits */
static inline uint32_t _drv_tcam_ctx_size(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id)
{
#if RDP_TCAM_VERSION == 1
    return tcam_context_size[tcam_id];
#else
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    return table ? table->ctx_size : 0;
#endif
}

/* Get total number of TCAM entries across all tables */
static inline uint32_t _drv_tcam_entries(rdp_tcam_id tcam_id)
{
    uint32_t entries = 0;
    int i;
    for (i = 0; i < RDP_TCAM_TABLE_ID__NUM_OF; i++)
    {
        tcam_table *table = _drv_tcam_table(tcam_id, i);
        if (table)
            entries += table->num_entries;
    }
    return entries;
}

/* Number of entries in a TCAM table */
static inline uint32_t _drv_tcam_table_entries(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id)
{
#if RDP_TCAM_VERSION == 1
    return _drv_tcam_entries(tcam_id);
#else
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    return table ? table->num_entries : 0;
#endif
}

/* 
 * Priority handling 
 */
static inline uint32_t _drv_tcam_priority_count(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, uint32_t priority)
{
#if RDP_TCAM_VERSION == 1
    return tcam_priority_count[tcam_id][priority];
#else
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    return table ? table->priority_count[priority] : 0;
#endif
}

static inline void _drv_tcam_priority_count_inc(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, uint32_t priority)
{
#if RDP_TCAM_VERSION == 1
    ++tcam_priority_count[tcam_id][priority];
#else
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    if (table)
        ++table->priority_count[priority];
#endif
}

static inline void _drv_tcam_priority_count_dec(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, uint32_t priority)
{
#if RDP_TCAM_VERSION == 1
    --tcam_priority_count[tcam_id][priority];
#else
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    if (table)
        --table->priority_count[priority];
#endif
}

/*
 * TCAM V2 specific functions
 */
#if RDP_TCAM_VERSION > 1

/* TCAM table profile */
static inline rdp_tcam_profile _drv_tcam_table_profile(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id)
{
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    return table ? table->profile : RDP_TCAM_PROFILE__NUM_OF;
}

/* TCAM table SP id */
static inline rdp_tcam_profile _drv_tcam_table_sp_id(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id)
{
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    return table ? table->sp_id : RDP_TCAM_SEARCHES;
}

/*
 * Convenience macros for HAL access
 */

/* Assign strict priority ID to TCAM table */
static void _drv_tcam_table_assign_sp_id(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, rdp_tcam_profile profile)
{
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    int num_tables_in_profile = 0;
    int i;

    BUG_ON(table == NULL);
    for (i = 0; i < RDP_TCAM_TABLE_ID__NUM_OF; i++)
    {
        if (i == table_id ||
            !_drv_tcam_key_size(tcam_id, i) ||
            _drv_tcam_table_profile(tcam_id, i) != profile)
            continue;
        ++num_tables_in_profile;
    }
    table->sp_id = RDP_TCAM_SEARCHES - num_tables_in_profile - 1;
}

/* Calculate used key segments mask for the entire TCAM */
static uint32_t _drv_tcam_key_mem_mask(rdp_tcam_id tcam_id)
{
    uint32_t mask = 0;
    int i;
    for (i = 0; i < RDP_TCAM_TABLE_ID__NUM_OF; i++)
    {
        tcam_table *table = _drv_tcam_table(tcam_id, i);
        if (table)
            mask |= table->key_seg_mask;
    }
    return mask;
}

/*
 * CONCAT_MASK
 */
/* Add new segment group to concat mask */
static bcmos_errno _drv_tcam_hal_add_to_concat(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, int num_segs, int new_seg)
{
    rdp_tcam_profile profile = _drv_tcam_table_profile(tcam_id, table_id);
    uint16_t concat = 0;
    uint16_t seg_concat_mask = (num_segs == 2) ? 0x01 : num_segs == 3 ? 0x011 : 0x0111;
    bcmos_errno err;

    hal_tcam_profiles_tcam_concat_get(tcam_id, profile, &concat);
    concat |= (seg_concat_mask << new_seg);
    err = hal_tcam_profiles_tcam_concat_set(tcam_id, profile, concat);
    TCAM_LOG_DEBUG("hal_tcam_profiles_tcam_concat_set(%u, %u, 0x%04x)->'%s'\n",
        tcam_id, profile, concat, bcmos_strerror(err));
    return err;
}

/* Remove segment group from concat mask */
static bcmos_errno _drv_tcam_hal_remove_from_concat(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, int num_segs, int seg)
{
    rdp_tcam_profile profile = _drv_tcam_table_profile(tcam_id, table_id);
    uint16_t concat = 0;
    uint16_t seg_concat_mask = (num_segs == 2) ? 0x01 : num_segs == 3 ? 0x011 : 0x0111;
    bcmos_errno err;

    hal_tcam_profiles_tcam_concat_get(tcam_id, profile, &concat);
    concat &= ~(seg_concat_mask << seg);
    err = hal_tcam_profiles_tcam_concat_set(tcam_id, profile, concat);
    TCAM_LOG_DEBUG("hal_tcam_profiles_tcam_concat_set(%u, %u, 0x%04x)->'%s'\n",
        tcam_id, profile, concat, bcmos_strerror(err));
    return err;
}

/*
 * SP_ID
 */

/* Attach new context segment to the SP */
static bcmos_errno _drv_tcam_hal_cntxin_sp_id_set(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, int new_seg)
{
    rdp_tcam_profile profile = _drv_tcam_table_profile(tcam_id, table_id);
    uint8_t sp_id = _drv_tcam_table_sp_id(tcam_id, table_id);
    int reg = new_seg / 8; /* 4 bits per segment, 8 segments per register */
    int shift = (new_seg % 8) * 4;
    uint32_t spid_reg = 0;
    bcmos_errno err;

    if (!reg)
    {
        hal_tcam_profiles_cntxin_sp_id_0_get(tcam_id, profile, &spid_reg);
        spid_reg &= ~(0xf << shift);
        spid_reg |= (sp_id << shift);
        err = hal_tcam_profiles_cntxin_sp_id_0_set(tcam_id, profile, spid_reg);
    }
    else
    {
        hal_tcam_profiles_cntxin_sp_id_1_get(tcam_id, profile, &spid_reg);
        spid_reg &= ~(0xf << shift);
        spid_reg |= (sp_id << shift);
        err = hal_tcam_profiles_cntxin_sp_id_1_set(tcam_id, profile, spid_reg);
    }
    TCAM_LOG_DEBUG("hal_tcam_profiles_cntxin_sp_id_%d_set(%u, %u, 0x%08x)->'%s'\n",
        reg, tcam_id, profile, spid_reg, bcmos_strerror(err));

    return err;
}

/* Detach context segment from the SP */
static bcmos_errno _drv_tcam_hal_cntxin_sp_id_clr(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, int seg)
{
    rdp_tcam_profile profile = _drv_tcam_table_profile(tcam_id, table_id);
    uint8_t sp_id = _drv_tcam_table_sp_id(tcam_id, table_id);
    int reg = seg / 8; /* 4 bits per segment, 8 segments per register */
    int shift = (seg % 8) * 4;
    uint32_t spid_reg = 0;
    bcmos_errno err;

    if (!reg)
    {
        hal_tcam_profiles_cntxin_sp_id_0_get(tcam_id, profile, &spid_reg);
        spid_reg &= ~(sp_id << shift);
        err = hal_tcam_profiles_cntxin_sp_id_0_set(tcam_id, profile, spid_reg);
    }
    else
    {
        hal_tcam_profiles_cntxin_sp_id_1_get(tcam_id, profile, &spid_reg);
        spid_reg &= ~(sp_id << shift);
        err = hal_tcam_profiles_cntxin_sp_id_1_set(tcam_id, profile, spid_reg);
    }
    TCAM_LOG_DEBUG("hal_tcam_profiles_cntxin_sp_id_%d_set(%u, %u, 0x%08x)->'%s'\n",
        reg, tcam_id, profile, spid_reg, bcmos_strerror(err));

    return err;
}

/*
 * SP_MASK
 */
#define HAL_TCAM_SP_MASK_SET(_tcam, _prof, _reg, _shift, _val) \
    hal_tcam_profiles_sp_mask_get(_reg, _tcam, _prof, &_val), \
    _val |= (1 << (_shift)), \
    hal_tcam_profiles_sp_mask_set(_reg, _tcam, _prof, _val)

#define HAL_TCAM_SP_MASK_CLR(_tcam, _prof, _reg, _shift, _val) \
    hal_tcam_profiles_sp_mask_get(_reg, _tcam, _prof, &_val), \
    _val &= ~(1 << (_shift)), \
    hal_tcam_profiles_sp_mask_set(_reg, _tcam, _prof, _val)

/* Add new segment group to per-table SP mask */
static bcmos_errno _drv_tcam_hal_sp_mask_set(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, int new_seg)
{
    rdp_tcam_profile profile = _drv_tcam_table_profile(tcam_id, table_id);
    uint8_t sp_id = _drv_tcam_table_sp_id(tcam_id, table_id);
    int num_sp_ids_in_reg = 32 / RDP_TCAM_KEY_MEM_SEGS;
    int reg = sp_id / num_sp_ids_in_reg;
    int shift = (sp_id % num_sp_ids_in_reg) * RDP_TCAM_KEY_MEM_SEGS;
    uint32_t mask_reg = 0;
    bcmos_errno err;

    switch(reg)
    {
        case 0:
            err = HAL_TCAM_SP_MASK_SET(tcam_id, profile, 0, new_seg + shift, mask_reg);
            break;
        case 1:
            err = HAL_TCAM_SP_MASK_SET(tcam_id, profile, 1, new_seg + shift, mask_reg);
            break;
        case 2:
            err = HAL_TCAM_SP_MASK_SET(tcam_id, profile, 2, new_seg + shift, mask_reg);
            break;
        case 3:
            err = HAL_TCAM_SP_MASK_SET(tcam_id, profile, 3, new_seg + shift, mask_reg);
            break;
        default:
            TCAM_LOG_ERROR("TCAM sp_mask register index %d is insane\n", reg);
            BUG();
            err = BCM_ERR_INTERNAL;
    }
    TCAM_LOG_DEBUG("hal_tcam_profiles_sp_mask_%d_set(%u, %u, 0x%08x)->'%s'\n",
        reg, tcam_id, profile, mask_reg, bcmos_strerror(err));

    return err;
}

/* Remove segment segment group from per-table SP mask */
static bcmos_errno _drv_tcam_hal_sp_mask_clr(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, int seg)
{
    rdp_tcam_profile profile = _drv_tcam_table_profile(tcam_id, table_id);
    uint8_t sp_id = _drv_tcam_table_sp_id(tcam_id, table_id);
    int num_sp_ids_in_reg = 32 / RDP_TCAM_KEY_MEM_SEGS;
    int reg = sp_id / num_sp_ids_in_reg;
    int shift = (sp_id % num_sp_ids_in_reg) * RDP_TCAM_KEY_MEM_SEGS;
    uint32_t mask_reg = 0;
    bcmos_errno err;

    switch(reg)
    {
        case 0:
            err = HAL_TCAM_SP_MASK_CLR(tcam_id, profile, 0, seg + shift, mask_reg);
            break;
        case 1:
            err = HAL_TCAM_SP_MASK_CLR(tcam_id, profile, 1, seg + shift, mask_reg);
            break;
        case 2:
            err = HAL_TCAM_SP_MASK_CLR(tcam_id, profile, 2, seg + shift, mask_reg);
            break;
        case 3:
            err = HAL_TCAM_SP_MASK_CLR(tcam_id, profile, 3, seg + shift, mask_reg);
            break;
        default:
            TCAM_LOG_ERROR("TCAM sp_mask register index %d is insane\n", reg);
            BUG();
            err = BCM_ERR_INTERNAL;
    }
    TCAM_LOG_DEBUG("hal_tcam_profiles_sp_mask_%d_set(%u, %u, 0x%08x)->'%s'\n",
        reg, tcam_id, profile, mask_reg, bcmos_strerror(err));

    return err;
}

/*
 * RSLT_MUX
 *
 * Note that currently we identify RSLT_MUX block associated with 
 * the search by SP_ID. It works if context size doesn't exceed 64 bits. The logic will need to be
 * modified to support bigger contexts.
 */

#define HAL_TCAM_RSLT_MUX_SET(_tcam, _prof, _reg, _shift, _val) \
    hal_tcam_profiles_rslt_mux_get(_reg, _tcam, _prof, &_val), \
    _val |= (1 << (_shift)), \
    hal_tcam_profiles_rslt_mux_set(_reg, _tcam, _prof, _val)

#define HAL_TCAM_RSLT_MUX_CLR(_tcam, _prof, _reg, _shift, _val) \
    hal_tcam_profiles_rslt_mux_get(_reg, _tcam, _prof, &_val), \
    _val &= ~(1 << (_shift)), \
    hal_tcam_profiles_rslt_mux_set(_reg, _tcam, _prof, _val)

/* Add new context segment to the result mux. */
static bcmos_errno _drv_tcam_hal_cr_rslt_mux_mask_set(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, int new_seg)
{
    rdp_tcam_profile profile = _drv_tcam_table_profile(tcam_id, table_id);
    uint8_t sp_id = _drv_tcam_table_sp_id(tcam_id, table_id);
    int num_sp_ids_in_reg = 32 / RDP_TCAM_CTX_MEM_SEGS;
    int reg = sp_id / num_sp_ids_in_reg;
    int shift = (sp_id % num_sp_ids_in_reg) * RDP_TCAM_CTX_MEM_SEGS;
    uint32_t mask_reg = 0;
    bcmos_errno err = 0;

    switch(reg)
    {
        case 0:
            err = HAL_TCAM_RSLT_MUX_SET(tcam_id, profile, 0, new_seg + shift, mask_reg);
            break;
        case 1:
            err = HAL_TCAM_RSLT_MUX_SET(tcam_id, profile, 1, new_seg + shift, mask_reg);
            break;
        case 2:
            err = HAL_TCAM_RSLT_MUX_SET(tcam_id, profile, 2, new_seg + shift, mask_reg);
            break;
        case 3:
            err = HAL_TCAM_RSLT_MUX_SET(tcam_id, profile, 3, new_seg + shift, mask_reg);
            break;
        default:
            TCAM_LOG_ERROR("TCAM sp_mask register index %d is insane\n", reg);
            BUG();
            err = BCM_ERR_INTERNAL;
    }
    TCAM_LOG_DEBUG("hal_tcam_profiles_rslt_mux_%d_set(%u, %u, 0x%08x)->'%s'\n",
        reg, tcam_id, profile, mask_reg, bcmos_strerror(err));

    return err;
}

/* Clear context segment from the result mux */
static bcmos_errno _drv_tcam_hal_cr_rslt_mux_mask_clr(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, int seg)
{
    rdp_tcam_profile profile = _drv_tcam_table_profile(tcam_id, table_id);
    uint8_t sp_id = _drv_tcam_table_sp_id(tcam_id, table_id);
    int num_sp_ids_in_reg = 32 / RDP_TCAM_CTX_MEM_SEGS;
    int reg = sp_id / num_sp_ids_in_reg;
    int shift = (sp_id % num_sp_ids_in_reg) * RDP_TCAM_CTX_MEM_SEGS;
    uint32_t mask_reg = 0;
    bcmos_errno err;

    switch(reg)
    {
        case 0:
            err = HAL_TCAM_RSLT_MUX_CLR(tcam_id, profile, 0, seg + shift, mask_reg);
            break;
        case 1:
            err = HAL_TCAM_RSLT_MUX_CLR(tcam_id, profile, 1, seg + shift, mask_reg);
            break;
        case 2:
            err = HAL_TCAM_RSLT_MUX_CLR(tcam_id, profile, 2, seg + shift, mask_reg);
            break;
        case 3:
            err = HAL_TCAM_RSLT_MUX_CLR(tcam_id, profile, 3, seg + shift, mask_reg);
            break;
        default:
            TCAM_LOG_ERROR("TCAM sp_mask register index %d is insane\n", reg);
            BUG();
            err = BCM_ERR_INTERNAL;
    }
    TCAM_LOG_DEBUG("hal_tcam_profiles_rslt_mux_%d_set(%u, %u, 0x%08x)->'%s'\n",
        reg, tcam_id, profile, mask_reg, bcmos_strerror(err));

    return err;
}

/*
 * CNTXIN_MASK
 */

/* Set cntxin_mask */
static bcmos_errno _drv_tcam_hal_cntxin_mask_set(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, int ctx_seg, int seg)
{
    rdp_tcam_profile profile = _drv_tcam_table_profile(tcam_id, table_id);
    int num_units_in_reg = 32 / RDP_TCAM_CTX_MEM_SEGS;
    int reg = ctx_seg / num_units_in_reg;
    int shift = (ctx_seg % num_units_in_reg) * RDP_TCAM_CTX_MEM_SEGS;
    uint32_t mask_reg = 0;
    bcmos_errno err;

    err = hal_tcam_profiles_cntxin_mask_get(tcam_id, profile, reg, &mask_reg);
    mask_reg |= (1 << (seg + shift));
    err = err ? err : hal_tcam_profiles_cntxin_mask_set(tcam_id, profile, reg, mask_reg);

    TCAM_LOG_DEBUG_OR_ERROR(err, "hal_tcam_profiles_cntxin_mask_set(%u, %u, %u, 0x%08x)->'%s'\n",
        tcam_id, profile, reg, mask_reg, bcmos_strerror(err));

    return err;
}

/* Clear cntxin_mask */
static bcmos_errno _drv_tcam_hal_cntxin_mask_clr(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, int ctx_seg, int seg)
{
    rdp_tcam_profile profile = _drv_tcam_table_profile(tcam_id, table_id);
    int num_units_in_reg = 32 / RDP_TCAM_CTX_MEM_SEGS;
    int reg = ctx_seg / num_units_in_reg;
    int shift = (ctx_seg % num_units_in_reg) * RDP_TCAM_CTX_MEM_SEGS;
    uint32_t mask_reg = 0;
    bcmos_errno err;

    err = hal_tcam_profiles_cntxin_mask_get(tcam_id, profile, reg, &mask_reg);
    mask_reg &= ~(1 << (seg + shift));
    err = err ? err : hal_tcam_profiles_cntxin_mask_set(tcam_id, profile, reg, mask_reg);

    TCAM_LOG_DEBUG_OR_ERROR(err, "hal_tcam_profiles_cntxin_mask_set(%u, %u, %u, 0x%08x)->'%s'\n",
        tcam_id, profile, reg, mask_reg, bcmos_strerror(err));

    return err;
}

/* Configure result builder. 
   Note that currently we identify RSLT_MUX block associated with 
   the search by SP_ID. It works if context size doesn't exceed 64 bits. The logic will need to be
   modified to support bigger contexts.
*/
static bcmos_errno _drv_tcam_hal_cr_rslt_map_set(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id)
{
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    rdp_tcam_profile profile = _drv_tcam_table_profile(tcam_id, table_id);
    uint8_t ctx_size_bytes = table->ctx_size / 8;
    uint8_t rslt_mux_block = _drv_tcam_table_sp_id(tcam_id, table_id);
    uint8_t rslt_mux_start_offset = rslt_mux_block * 8; /* Each RSLT_MUX block is 8 bytes */
    uint8_t rslt_offset = (RDP_TCAM_RESULT_SIZE_BYTES - table->ctx_offset - 1) - (ctx_size_bytes - 1);
    int i;
    bcmos_errno err = BCM_ERR_OK;

    /* We populate result from left to right using context offsets specified at table creation time */
    for (i = 0; i < ctx_size_bytes; i++)
    {
        uint8_t offset = rslt_offset + i;
        int reg = offset / 4; /* Each result builder register maps 4 bytes */
        int shift = (offset % 4) * 8;
        uint32_t reg_value = 0;

        err = err ? err : hal_tcam_profiles_rslt_builder_get(tcam_id, profile, reg, &reg_value);
        reg_value &= ~(0xff << shift);
        reg_value |= ((rslt_mux_start_offset + i) << shift);
        err = err ? err : hal_tcam_profiles_rslt_builder_set(tcam_id, profile, reg, reg_value);

        TCAM_LOG_DEBUG_OR_ERROR(err, "hal_tcam_profiles_rslt_builder_set(%u, %u, %u, 0x%08x)->'%s'\n",
            tcam_id, profile, reg, reg_value, bcmos_strerror(err));
    }
    return err;
}

/* Configure key builder */
static bcmos_errno _drv_tcam_hal_key_builder_set(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, 
    tcam_key_builder_field_type field_type, int seg, int field_idx, uint8_t master_key_offset)
{
    rdp_tcam_profile profile = _drv_tcam_table_profile(tcam_id, table_id);
    int seg_field_idx = (field_type == TCAM_KEY_BUILDER_FIELD_TYPE_8BIT) ? field_idx : TCAM_KEY_BUILDER_8BIT_FIELDS_NUM + field_idx;
    int abs_field_idx = seg * (TCAM_KEY_BUILDER_8BIT_FIELDS_NUM + TCAM_KEY_BUILDER_16BIT_FIELDS_NUM) + seg_field_idx;
    int reg = abs_field_idx / sizeof(uint32_t);
    int field_shift = seg_field_idx * 8;
    int reg_start_shift = seg%2 * 16;
    uint32_t reg_value = 0;
    bcmos_errno err;

    /* Some registers are shared between segments */
    field_shift = (reg_start_shift + field_shift) % 32;
    if (field_type == TCAM_KEY_BUILDER_FIELD_TYPE_16BIT)
        master_key_offset /= 2;

    err = hal_tcam_profiles_key_builder_offsets_get(tcam_id, profile, reg, &reg_value);
    reg_value &= ~(0xff << field_shift);
    reg_value |= master_key_offset << field_shift;
    err = err ? err : hal_tcam_profiles_key_builder_offsets_set(tcam_id, profile, reg, reg_value);
    TCAM_LOG_DEBUG_OR_ERROR(err, "hal_tcam_profiles_key_builder_offsets_set(%u, %u, %u, 0x%08x)->'%s'\n",
        tcam_id, profile, reg, reg_value, bcmos_strerror(err));

    return err;
}

static bcmos_errno _drv_tcam_add_to_key_builder(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, int num_segs, int rightmost_seg)
{
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    bcmos_errno err = BCM_ERR_OK;
    int i;

    for (i = 0; i < num_segs && err == BCM_ERR_OK; i++)
    {
        int seg = rightmost_seg + i;
        int j;
        /* 1 byte fields first */
        for (j = 0; j < TCAM_KEY_BUILDER_8BIT_FIELDS_NUM; j++)
        {
            uint8_t master_key_offset = table->key_builder_8bit_fields[i * TCAM_KEY_BUILDER_8BIT_FIELDS_NUM + j];
            err = _drv_tcam_hal_key_builder_set(tcam_id, table_id, TCAM_KEY_BUILDER_FIELD_TYPE_8BIT, seg, j, master_key_offset);
        }
        /* 2 byte fields */
        for (j = 0; j < TCAM_KEY_BUILDER_16BIT_FIELDS_NUM; j++)
        {
            /* master_key_offset is from left to right, it needs to be converted to right-to-left. +1 below is
               to account for 2 byte fragment size */
            uint8_t master_key_offset = table->key_builder_16bit_fields[i * TCAM_KEY_BUILDER_16BIT_FIELDS_NUM + j];
            err = _drv_tcam_hal_key_builder_set(tcam_id, table_id, TCAM_KEY_BUILDER_FIELD_TYPE_16BIT, seg, j, master_key_offset);
        }
    }

    return err;
}

static bcmos_errno _drv_tcam_remove_from_key_builder(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, int num_segs, int rightmost_seg)
{
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    bcmos_errno err = BCM_ERR_OK;
    int i;

    for (i = 0; i < num_segs && err == BCM_ERR_OK; i++)
    {
        int seg = rightmost_seg + i;
        int j;
        /* 1 byte fields first */
        for (j = 0; j < TCAM_KEY_BUILDER_8BIT_FIELDS_NUM; j++)
        {
            uint8_t master_key_offset = table->key_builder_8bit_fields[i * TCAM_KEY_BUILDER_8BIT_FIELDS_NUM + j];
            err = _drv_tcam_hal_key_builder_set(tcam_id, table_id, TCAM_KEY_BUILDER_FIELD_TYPE_8BIT, seg, j, master_key_offset);
        }
        /* 2 byte fields */
        for (j = 0; j < TCAM_KEY_BUILDER_16BIT_FIELDS_NUM; j++)
        {
            /* master_key_offset is from left to right, it needs to be converted to right-to-left. +1 below is
               to account for 2 byte fragment size */
            uint8_t master_key_offset = table->key_builder_16bit_fields[i * TCAM_KEY_BUILDER_16BIT_FIELDS_NUM + j];
            err = _drv_tcam_hal_key_builder_set(tcam_id, table_id, TCAM_KEY_BUILDER_FIELD_TYPE_16BIT, seg, j, master_key_offset);
        }
    }

    return err;
}

/* Expand table by 1 or multiple key mem segments, as per key width */
static bcmos_errno _drv_tcam_table_grow(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id)
{
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    uint32_t num_segs = _drv_tcam_key_size(tcam_id, table_id) / RDP_TCAM_KEY_SEG_WIDTH;
    int step = num_segs > 2 ? 4 : num_segs > 1 ? 2 : 1;
    uint32_t key_alloc_mask = num_segs == 1 ? 1 : num_segs == 2 ? 0x3 : num_segs == 3 ? 0xe : 0xf;
    uint32_t tcam_mask = _drv_tcam_key_mem_mask(tcam_id);
    int new_seg;
    int ctx_seg;
    bcmos_errno err;

    /* segments are counted from the last --> 0 for configuration.
       new_seg is the seg number that yields the final result */
    for (new_seg = RDP_TCAM_KEY_MEM_SEGS - step; new_seg >= 0; new_seg -= step)
    {
        if (!(tcam_mask & (key_alloc_mask << new_seg)))
            break;
    }
    if (new_seg < 0)
        return BCM_ERR_OVERFLOW;

    table->key_seg_mask |= (key_alloc_mask << new_seg);

    /* For now we support context sizes up to 64 bits. That means that 1 context memory segment
       should be allocated per new key segment group. */
    ctx_seg = new_seg + num_segs - 1;
    table->ctx_seg_mask |= (1 << ctx_seg);

    /* 
     * Now configure the registers.
     * Note that dynamic re-configuration extension is possible because the new table extension
     * doesn't contain any valid entries and won't produce any hits.
     */

    /* 1. cr_rslt_map */
    err = _drv_tcam_hal_cr_rslt_map_set(tcam_id, table_id);

    /* 2. cr_rslt_mux_mask */
    err = err ? err : _drv_tcam_hal_cr_rslt_mux_mask_set(tcam_id, table_id, ctx_seg);

    /* 3. cntxin_spid */
    err = err ? err : _drv_tcam_hal_cntxin_sp_id_set(tcam_id, table_id, ctx_seg);

    /* 4. cr_sp_mask: */
    err = err ? err : _drv_tcam_hal_sp_mask_set(tcam_id, table_id, new_seg);

    /* 5. cr_concat_mask: add group of segments to the concat vector if num_segs > 1 (key is wider than 128 bits) */
    if (num_segs > 1)
    {
        err = err ? err : _drv_tcam_hal_add_to_concat(tcam_id, table_id, num_segs, new_seg);
    }

    /* 6. cntxin_mask: */
    err = err ? err : _drv_tcam_hal_cntxin_mask_set(tcam_id, table_id, ctx_seg, new_seg);

    /* 7. key builder */
    err = err ? err : _drv_tcam_add_to_key_builder(tcam_id, table_id, num_segs, new_seg);
    
    if (err)
        return err;

    table->size += RDP_TCAM_KEY_ENTRIES_IN_MEM_SEG;

    return BCM_ERR_OK;
}

static bcmos_errno _drv_tcam_table_shrink(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id)
{
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    uint32_t num_segs = _drv_tcam_key_size(tcam_id, table_id) / RDP_TCAM_KEY_SEG_WIDTH;
    int step = num_segs > 2 ? 4 : num_segs > 1 ? 2 : 1;
    uint32_t key_alloc_mask = num_segs == 1 ? 1 : num_segs == 2 ? 0x3 : num_segs == 3 ? 0xe : 0xf;
    uint32_t table_mask = table->key_seg_mask;
    int seg;
    int ctx_seg;
    bcmos_errno err = BCM_ERR_OK;

    /* segments are counted from the last --> 0 for configuration.
       new_seg is the seg number that yields the final result */
    for (seg = 0; seg < RDP_TCAM_KEY_MEM_SEGS; seg += step)
    {
        if (((table_mask >> seg) & 0xf) ==  key_alloc_mask)
            break;
    }
    if (seg >= RDP_TCAM_KEY_MEM_SEGS)
    {
        TCAM_LOG_ERROR("%s#%d: internal error. can't find key segment group to free\n", __FUNCTION__, __LINE__);
        return BCM_ERR_INTERNAL;
    }

    table->key_seg_mask &= ~(key_alloc_mask << seg);

    /* For now we support context sizes up to 64 bits. That means that 1 context memory segment
       should be allocated per new key segment group. */
    ctx_seg = seg + num_segs - 1;
    table->ctx_seg_mask &= ~(1 << ctx_seg);

    /* 
     * Now configure the registers.
     * Note that dynamic re-configuration is possible because the segments being
     * removed don't contain any valid entries.
     */

    /* 1. cr_concat_mask: add group of segments to the concat vector if num_segs > 1 (key is wider than 128 bits) */
    if (num_segs > 1)
    {
        err = _drv_tcam_hal_remove_from_concat(tcam_id, table_id, num_segs, seg);
    }

    /* 2. cr_sp_mask: */
    err = err ? err : _drv_tcam_hal_sp_mask_clr(tcam_id, table_id, seg);

    /* 3. cntxin_mask: */
    err = err ? err : _drv_tcam_hal_cntxin_mask_clr(tcam_id, table_id, ctx_seg, seg);

    /* 4. cntxin_spid */
    err = err ? err : _drv_tcam_hal_cntxin_sp_id_clr(tcam_id, table_id, ctx_seg);

    /* 5. cr_rslt_mux_mask */
    err = err ? err : _drv_tcam_hal_cr_rslt_mux_mask_clr(tcam_id, table_id, ctx_seg);

    /* 6. key builder */
    err = err ? err : _drv_tcam_remove_from_key_builder(tcam_id, table_id, num_segs, seg);

    if (err != BCM_ERR_OK)
        return err;


    table->size -= RDP_TCAM_KEY_ENTRIES_IN_MEM_SEG;

    return BCM_ERR_OK;
}

static bcmos_errno _drv_tcam_key_occupied_bytes(uint16_t num_key_fields,  const rdp_tcam_key_field *key_fields, uint32_t *occupied_bytes)
{
    int i;
    bcmos_errno err = BCM_ERR_OK;

    for (i = 0; i < num_key_fields; i++)
    {
        const rdp_tcam_key_field *field = &key_fields[i];
        int n;
        if ((field->start_nibble + field->num_nibbles - 1) / 2 >= RDP_TCAM_MASTER_KEY_SIZE_BYTES)
        {
            TCAM_LOG(ERROR, "Key field %d is insane, overflows the master key. sn=%u nn=%u\n", 
                i, field->start_nibble, field->num_nibbles);
            break;
        }
        for (n = 0; n < field->num_nibbles; n++)
        {
            int byte = (field->start_nibble + n) / 2;
            int mask_word = byte / 32;
            int mask_bit = 32 - byte % 32 - 1;
            occupied_bytes[mask_word] |= (1 << mask_bit);
        }
    }

    return err;
}

static bcmos_errno _drv_tcam_key_builder_prepare(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id,
    uint16_t num_key_fields,  const rdp_tcam_key_field *key_fields)
{
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    uint32_t occupied_bytes[RDP_TCAM_MASTER_KEY_SIZE_BYTES / 32]; /* bit per byte */
    int i;
    int key_segs_in_a_row = table->key_size / 128;
    int key_size_bytes = table->key_size / 8;
    int max_pair_regs, max_byte_regs;
    int num_pair_regs, num_byte_regs;
    int result_key_offset;
    int pass;
    bcmos_errno err;

    /* 1. Create a mask in 512 bit master key indicating which bytes contain data.
          Note that the mask is populated from left-to-right */
    memset(occupied_bytes, 0, sizeof(occupied_bytes));
    err = _drv_tcam_key_occupied_bytes(num_key_fields, key_fields, occupied_bytes);
    if (err != BCM_ERR_OK)
        goto err_ret;

    memset(table->key_builder_8bit_fields, TCAM_MASTER_KEY_OFFSET_UNMAPPED, sizeof(table->key_builder_8bit_fields));
    memset(table->key_builder_16bit_fields, TCAM_MASTER_KEY_OFFSET_UNMAPPED, sizeof(table->key_builder_16bit_fields));
    memset(table->key_offsets, TCAM_MASTER_KEY_OFFSET_UNMAPPED, sizeof(table->key_offsets));

    /* 2. Go over the "occupied bytes" bitmap and look for occupied pairs.
          Go over 2 byte register twice, first pick well aligned pairs, 
          and then byte fields untill all 2 byte registers are used */
    num_pair_regs = 0;
    max_pair_regs = TCAM_KEY_BUILDER_16BIT_FIELDS_NUM * key_segs_in_a_row;
    result_key_offset = 0;

    for (pass = 0; pass < 2 && num_pair_regs < max_pair_regs; pass++)
    {
        for (i = 0; i < BCM_SIZEOFARRAY(occupied_bytes) * 32; i += 2)
        {
            int mask_word = i / 32;
            int mask_bit = 32 - i % 32 - 2;
            int pair_mask = (occupied_bytes[mask_word] >> mask_bit) & 0x3;
            if (pair_mask == 0x3 || (pair_mask && pass))
            {
                /* Store key builder programming. 'i' is offset from the left of the master key,
                translate it to the offset from the right */
                table->key_builder_16bit_fields[max_pair_regs - num_pair_regs - 1] = RDP_TCAM_MASTER_KEY_SIZE_BYTES - i - 2;

                ++num_pair_regs;
                result_key_offset += 2;
                occupied_bytes[mask_word] &= ~(0x3 << mask_bit);
                if (num_pair_regs >= max_pair_regs)
                {
                    break;
                }
            }
        }
    }
    
    /* 3. Go over the remaining occupied bytes */
    num_byte_regs = 0;
    max_byte_regs = TCAM_KEY_BUILDER_8BIT_FIELDS_NUM * key_segs_in_a_row;
    for (i = 0; i < BCM_SIZEOFARRAY(occupied_bytes) * 32; i++)
    {
        int mask_word = i / 32;
        int mask_bit = 32 - i % 32 - 1;
        int bit_mask = (occupied_bytes[mask_word] >> mask_bit) & 0x1;
        if (bit_mask)
        {
            if (num_byte_regs >= max_byte_regs)
            {
                TCAM_LOG(ERROR, "TCAM table %d:%d out of key builder registers\n", tcam_id, table_id);
                err = BCM_ERR_OVERFLOW;
                goto err_ret;
            }

            /* Store key builder programming. 'i' is offset from the left of the master key,
               translate it to the offset from the right */
            table->key_builder_8bit_fields[max_byte_regs - num_byte_regs - 1] = RDP_TCAM_MASTER_KEY_SIZE_BYTES - i - 1;

            ++num_byte_regs;
            ++result_key_offset;
            occupied_bytes[mask_word] &= ~(0x1 << mask_bit);
        }
    }

    /* Paranoya check */
    if (result_key_offset > key_size_bytes)
    {
        TCAM_LOG(ERROR, "TCAM table %d:%d key overflow\n", tcam_id, table_id);
        err = BCM_ERR_OVERFLOW;
        goto err_ret;
    }

    /* Populate "key_offsets" map (table's key offset --> master key offset).
       Per-table key builder registers contain right-to-left offsets, but key_offsets
       array is populated by left-to-right offsets (byte array offsets).
       key_offsets array must be populated staring from the right because that's how
       key builder registers are applied in the TCAM h/w */
    result_key_offset = key_size_bytes;
    for (i = 0; i < key_segs_in_a_row; i++)
    {
        int j;

        for (j = 0; j < TCAM_KEY_BUILDER_8BIT_FIELDS_NUM; j++)
        {
            int master_key_offset = table->key_builder_8bit_fields[i * TCAM_KEY_BUILDER_8BIT_FIELDS_NUM + j];
            if (master_key_offset == TCAM_MASTER_KEY_OFFSET_UNMAPPED)
            {
                master_key_offset = 0;
                table->key_builder_8bit_fields[i * TCAM_KEY_BUILDER_8BIT_FIELDS_NUM + j] = master_key_offset;
            }
            table->key_offsets[--result_key_offset] = RDP_TCAM_MASTER_KEY_SIZE_BYTES - master_key_offset - 1;
        }

        for (j = 0; j < TCAM_KEY_BUILDER_16BIT_FIELDS_NUM; j++)
        {
            int master_key_offset = table->key_builder_16bit_fields[i * TCAM_KEY_BUILDER_16BIT_FIELDS_NUM + j];
            if (master_key_offset == TCAM_MASTER_KEY_OFFSET_UNMAPPED)
            {
                master_key_offset = 0;
                table->key_builder_16bit_fields[i * TCAM_KEY_BUILDER_16BIT_FIELDS_NUM + j] = master_key_offset;
            }
            if (master_key_offset % 0x1 || master_key_offset > RDP_TCAM_MASTER_KEY_SIZE_BYTES - 2)
            {
                TCAM_LOG(ERROR, "TCAM table %d:%d master key offset 2 byte field is not aligned\n", tcam_id, table_id);
                err = BCM_ERR_OVERFLOW;
                goto err_ret;
            }
            if (result_key_offset < 2)
            {
                TCAM_LOG(ERROR, "TCAM table %d:%d key overflow\n", tcam_id, table_id);
                err = BCM_ERR_OVERFLOW;
                goto err_ret;
            }
            table->key_offsets[--result_key_offset] = RDP_TCAM_MASTER_KEY_SIZE_BYTES - master_key_offset - 1;
            table->key_offsets[--result_key_offset] = RDP_TCAM_MASTER_KEY_SIZE_BYTES - master_key_offset - 2;
        }
    }
    if (result_key_offset)
    {
        TCAM_LOG(ERROR, "TCAM table %d:%d: result_key_offset=%u\n", tcam_id, table_id, result_key_offset);
        err = BCM_ERR_OVERFLOW;
        goto err_ret;
    }

    return BCM_ERR_OK;

err_ret:
    return err;
}

#endif

#if RDP_TCAM_VERSION > 1
/* Get number of 1 in a mask */
static uint32_t _drv_tcam_num_active_bits(uint32_t mask)
{
    uint32_t num_bits = 0;
    int i;
    while ((i = ffs(mask)))
    {
        ++num_bits;
        mask &= ~(1 << (i - 1));
    }
    return num_bits;
}
#endif

/* Get max number of entries that can fit in the allocated segments in the table */
static uint32_t _drv_tcam_table_max_entries(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id)
{
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    if (!table || !table->key_size)
        return 0;
    if (table->max_entries)
        return table->max_entries;
#if RDP_TCAM_VERSION == 1
    return tcam_max_entries[tcam_id];
#else
    {
    /* Number of segments already allocated to the table + number of free segments in the TCAM */
    uint32_t num_table_segs = _drv_tcam_num_active_bits(table->key_seg_mask);
    return num_table_segs / (table->key_size / RDP_TCAM_KEY_SEG_WIDTH) * RDP_TCAM_KEY_ENTRIES_IN_MEM_SEG;
    }
#endif
}

/* Check if TCAM table is full. Attempt to grow the table if full and resizing possible.
   Returns TRUE if table is not full (possibly after resizing)
   Returns FALSE if the table is full and was impossible to recize
*/
static bcmos_errno _drv_tcam_table_grow_if_full(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id)
{
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    /* Make sure that pre-configured max size is not exceeded */
    if (table->max_entries && 
        table->num_entries >= table->max_entries)
    {
        return BCM_ERR_OVERFLOW;       /* Table reached its configured max size */
    }
#if RDP_TCAM_VERSION == 1
    return _drv_tcam_entries(tcam_id) < tcam_max_entries[tcam_id] ? BCM_ERR_OK : BCM_ERR_OVERFLOW;
#else
    if (table->size > table->num_entries)
        return BCM_ERR_OK;
    return _drv_tcam_table_grow(tcam_id, table_id);
#endif
}

static inline bcmos_errno _drv_tcam_result_get(rdp_tcam_id tcam_id, bcmos_bool *is_valid, uint16_t *rule_index)
{
#if RDP_TCAM_VERSION == 1
    return hal_tcam_result_get(tcam_id, is_valid, rule_index);
#else
    return BCM_ERR_NOT_SUPPORTED; /* TODO */
#endif
}

/* Convert key entry address in TCAM table to absolute address in TCAM (across all key segments) */
static inline uint32_t _drv_tcam_key_entry_table_to_abs(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, uint16_t entry, uint16_t offset)
{
    uint32_t abs_entry;
#if RDP_TCAM_VERSION == 1
    abs_entry = offset ? entry + RDP_TCAM_TABLE_SIZE_256 : entry;
#else
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    int num_segs_in_a_row = _drv_tcam_key_size(tcam_id, table_id) / RDP_TCAM_KEY_SEG_WIDTH;
    int step = num_segs_in_a_row > 2 ? 4 : num_segs_in_a_row > 1 ? 2 : 1;
    uint32_t seg_group_mask = num_segs_in_a_row == 1 ? 1 : num_segs_in_a_row == 2 ? 0x3 : num_segs_in_a_row == 3 ? 0xe : 0xf;
    int seg_group = entry / RDP_TCAM_KEY_ENTRIES_IN_MEM_SEG;
    int seg_in_group = offset / RDP_TCAM_KEY_SEG_WIDTH;
    int s;
    for (s = RDP_TCAM_KEY_MEM_SEGS - step; s >= 0; s -= step)
    {
        if ((table->key_seg_mask & (seg_group_mask << s)) == (seg_group_mask << s))
        {
            if (!seg_group)
                break;
            --seg_group;
        }
    }
    if (s < 0)
    {
        TCAM_LOG_ERROR("tcam:%d table%d: can't map entry %u\n", tcam_id, table_id, entry);
        return 0;
    }
    /* s is the rightmost segment in the key group. Calculate the correct segment in the group by offset */
    s = (s + num_segs_in_a_row - 1) - seg_in_group;
    entry = entry % RDP_TCAM_KEY_ENTRIES_IN_MEM_SEG;
    abs_entry = s * RDP_TCAM_KEY_ENTRIES_IN_MEM_SEG + entry;
#endif
    return abs_entry;
}

/* Convert context entry address in TCAM table to absolute address in TCAM (across all context segments) */
static inline uint32_t _drv_tcam_ctx_entry_table_to_abs(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, uint16_t entry, uint16_t offset)
{
    uint32_t abs_entry;
#if RDP_TCAM_VERSION == 1
    abs_entry = entry;
#else
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    int seg_group = entry / RDP_TCAM_CTX64_ENTRIES_IN_MEM_SEG;
    int s;
    /* Contexts longer than 64 bits are not supported */
    if (offset >= 8)
    {
        TCAM_LOG_ERROR("tcam:%d table%d: offset %u is > 8 - not supported\n", tcam_id, table_id, offset);
        return 0;
    }
    for (s = RDP_TCAM_CTX_MEM_SEGS - 1; s >= 0; --s)
    {
        if ((table->ctx_seg_mask & (1 << s)) != 0)
        {
            if (!seg_group)
                break;
            --seg_group;
        }
    }
    if (s < 0)
    {
        TCAM_LOG_ERROR("tcam:%d table%d: can't map context entry %u\n", tcam_id, table_id, entry);
        return 0;
    }
    /* s is the rightmost segment in the key group. Calculate the correct segment in the group by offset */
    entry = entry % RDP_TCAM_CTX64_ENTRIES_IN_MEM_SEG;
    abs_entry = s * RDP_TCAM_CTX64_ENTRIES_IN_MEM_SEG + entry;
#endif
    return abs_entry;
}

static inline bcmos_errno _drv_tcam_key_addr_set(rdp_tcam_id tcam_id, rdp_tcam_key_index key_ind, uint16_t abs_entry)
{
    return hal_tcam_key_addr_set(tcam_id, key_ind, abs_entry);
}

/* read TCAM context associated with table entry */
static void _drv_tcam_context_read(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, uint32_t entry, rdp_tcam_context *context)
{
    uint32_t ctx_size_words = _drv_tcam_ctx_size(tcam_id, table_id) / 32;
    uint32_t abs_entry;
    int i;

    /* Read from the shadow, don't access slow TCAM memory */
    memset(context, 0, sizeof(*context));
    for (i = 0; i < ctx_size_words; i++)
    {
        abs_entry = _drv_tcam_ctx_entry_table_to_abs(tcam_id, table_id, entry, i);
        context->word[i] = tcam_ctx_shadow[tcam_id][abs_entry].word[i];
    }
}

/* This function must be called starting from the max word_idx down to 0 */
static bcmos_errno _drv_tcam_hal_context_write(rdp_tcam_id tcam_id, uint32_t abs_entry, uint32_t word_idx, uint32_t word)
{
#if RDP_TCAM_VERSION == 1
    uint32_t ctx_index = abs_entry * RDP_TCAM_CONTEXT_SIZE_WORDS; /* Each table entry corresponds to 2/4 context entries (64/128 bit in total) */

    if (ctx_index > TCAM_CONTEXT_RAM_CONTEXT_REG_RAM_CNT)
    {
        hal_tcam_tcam_debug_bus_select_set(tcam_id, 1);
        ctx_index -= (TCAM_CONTEXT_RAM_CONTEXT_REG_RAM_CNT + 1);
    }
    else
    {
        hal_tcam_tcam_debug_bus_select_set(tcam_id, 0);
    }
    return hal_tcam_context_set(tcam_id, ctx_index + word_idx, word);
#else
    hal_tcam_context_set(tcam_id, word_idx, word);
    TCAM_LOG_DEBUG("hal_tcam_tcam_mem_indirect_data_in_set(%u, %u, 0x%08x)\n", tcam_id, word_idx, word);
    if (!word_idx)
    {
        uint8_t mem_id = abs_entry / RDP_TCAM_CTX64_ENTRIES_IN_MEM_SEG;
        uint32_t addr = (abs_entry % RDP_TCAM_CTX64_ENTRIES_IN_MEM_SEG);
        hal_tcam_mem_indirect_addr_set(tcam_id, addr, mem_id);
        TCAM_LOG_DEBUG("hal_tcam_mem_indirect_addr_set(%u, %u, %u)\n", tcam_id, addr, mem_id);
        _drv_tcam_hal_op_set(tcam_id, TCAM_CMD_CTX_WRITE);
        _drv_tcam_wait_operation_done(tcam_id);
    }
    return BCM_ERR_OK;
#endif
}

/* write TCAM context associated with table entry */
static void _drv_tcam_context_write(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, uint32_t entry, const rdp_tcam_context *context)
{
    uint32_t ctx_size_words = _drv_tcam_ctx_size(tcam_id, table_id) / 32;
    uint32_t abs_entry;
    int i;

    /* Write context from right to left. Note that ctx_size_words is <= RDP_TCAM_CONTEXT_SIZE_WORDS */
    for (i = ctx_size_words - 1; i >= 0; i--)
    {
        abs_entry = _drv_tcam_ctx_entry_table_to_abs(tcam_id, table_id, entry, i);
        _drv_tcam_hal_context_write(tcam_id, abs_entry, i % RDP_TCAM_CONTEXT_SIZE_WORDS, 
            context->word[(RDP_TCAM_CONTEXT_SIZE_WORDS - 1) - i]);
        tcam_ctx_shadow[tcam_id][abs_entry].word[i] = context->word[i];
    }
}

/* Set TCAM table configuration */
bcmos_errno drv_tcam_table_cfg_set(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id, 
    const rdp_tcam_table_cfg *cfg)
{
    RDP_TCAM_DEFAULT_TCAM_ID_IF_NEEDED
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    uint32_t table_size;
    bcmos_errno err = BCM_ERR_PARM;

    if (cfg == NULL || table == NULL || !cfg->key_size || !cfg->ctx_size || cfg->ctx_size/32 > RDP_TCAM_CONTEXT_SIZE_WORDS)
        return BCM_ERR_PARM;

    /* Can change key size only when TCAM table is empty */
    if (table->num_entries)
        return BCM_ERR_ALREADY;

    table_size = BCMOS_ROUND_UP(cfg->table_size, RDP_TCAM_MIN_TABLE_SIZE);
    if (cfg->key_size == RDP_TCAM_KEY_SIZE_128)
    {
        if (table_size > RDP_TCAM_TABLE_SIZE_128)
            goto err_ret;
        if (!table_size)
            table_size = RDP_TCAM_TABLE_SIZE_128;
    }
    else if (cfg->key_size == RDP_TCAM_KEY_SIZE_256)
    {
        if (cfg->table_size > RDP_TCAM_TABLE_SIZE_256)
            goto err_ret;
        if (!table_size)
            table_size = RDP_TCAM_TABLE_SIZE_256;
    }
#if RDP_TCAM_MAX_KEY_SIZE > 256
    else if (cfg->key_size == RDP_TCAM_KEY_SIZE_384)
    {
        if (cfg->table_size > RDP_TCAM_TABLE_SIZE_384)
            goto err_ret;
        if (!table_size)
            table_size = RDP_TCAM_TABLE_SIZE_384;
    }
#endif
    else
    {
        goto err_ret;
    }
    table->ctx_size = cfg->ctx_size;
    table->key_size = cfg->key_size;
    table->max_entries = cfg->table_size;
#if RDP_TCAM_VERSION == 1
    if (_drv_tcam_entries(tcam_id) && tcam_key_size[tcam_id] != cfg->key_size)
        return BCM_ERR_ALREADY;
    tcam_max_entries[tcam_id] = table_size;
    tcam_context_size[tcam_id] = cfg->ctx_size;
    tcam_key_size[tcam_id] = cfg->key_size;
#else
    if (!cfg->num_key_fields)
    {
        TCAM_LOG_ERROR("table %d.%d: key_fields must be set\n", tcam_id, table_id);
        goto err_ret;
    }
    if (cfg->ctx_offset + cfg->ctx_size / 8 > RDP_TCAM_RESULT_SIZE_BYTES)
    {
        TCAM_LOG_ERROR("table %d.%d: ctx_offset+ctx_size > %d\n", tcam_id, table_id, RDP_TCAM_RESULT_SIZE_BYTES);
        goto err_ret;
    }
    /* Check for overlap with other tables */
    {
        int i;
        uint8_t end_offset = cfg->ctx_offset + cfg->ctx_size / 8 - 1;

        for (i = 0; i < RDP_TCAM_TABLE_ID__NUM_OF; i++)
        {
            const tcam_table *t = &tcam_tables[tcam_id][i];
            uint8_t t_end = t->ctx_offset + t->ctx_size / 8 - 1;
            if (!t->key_size || i == table_id || t->profile != cfg->profile)
                continue;
            if (!(t->ctx_offset > end_offset || t_end < cfg->ctx_offset))
            {
                TCAM_LOG_ERROR("table %d.%d: result overlaps with table %d\n", tcam_id, table_id, i);
                goto err_ret;
            }
        }
    }

    table->ctx_offset = cfg->ctx_offset;
    table->profile = cfg->profile;
    TCAM_LOG_INFO("table %d.%d: key_size=%d\n", tcam_id, table_id, table->key_size);
    _drv_tcam_table_assign_sp_id(tcam_id, table_id, cfg->profile);
    err = _drv_tcam_key_builder_prepare(tcam_id, table_id, cfg->num_key_fields, cfg->key_fields);
    if (cfg->table_size)
    {
        /* Pre-allocate table segments if table_size is set */
        int i;
        for (i = 0; i < cfg->table_size/RDP_TCAM_KEY_ENTRIES_IN_MEM_SEG && err == BCM_ERR_OK; i++)
            err = _drv_tcam_table_grow(tcam_id, table_id);
    }
    if (err != BCM_ERR_OK)
        goto err_ret;
#endif
    
    return BCM_ERR_OK;

err_ret:
    memset(table, 0, sizeof(*table));
    return err;
}

/*
 * Get tcam mode
 */
bcmos_errno drv_tcam_table_cfg_get(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id, 
    rdp_tcam_table_cfg *cfg)
{
    RDP_TCAM_DEFAULT_TCAM_ID_IF_NEEDED
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    if (!cfg || !table)
        return BCM_ERR_PARM;
    if (!_drv_tcam_key_size(tcam_id, table_id))
        return BCM_ERR_STATE;
    cfg->key_size = _drv_tcam_key_size(tcam_id, table_id);
    cfg->table_size = table->max_entries;
    cfg->ctx_size = _drv_tcam_ctx_size(tcam_id, table_id);
    return BCM_ERR_OK;
}

#ifdef KEY_BUILDER_VALIDATION
/* debug function for key builder validation */
static void build_keys_from_regs(const tcam_table *table, const rdp_tcam_key *key)
{
    int num_segs = table->key_size / RDP_TCAM_KEY_SEG_WIDTH;
    int seg_key_size = RDP_TCAM_KEY_SEG_WIDTH / 8;
    rdp_tcam_key table_key = {};
    int seg;
    
    for (seg = 0; seg < num_segs; seg++)
    {
        char name[16];
        int o = seg_key_size - 1;
        int j;
        /* 1 byte fields first */
        for (j = 0; j < TCAM_KEY_BUILDER_8BIT_FIELDS_NUM; j++)
        {
            uint8_t master_key_offset = table->key_builder_8bit_fields[seg * TCAM_KEY_BUILDER_8BIT_FIELDS_NUM + j];
            master_key_offset = RDP_TCAM_MASTER_KEY_SIZE_BYTES - master_key_offset - 1;
            table_key.b[o--] = key->b[master_key_offset];
        }
        /* 2 byte fields */
        for (j = 0; j < TCAM_KEY_BUILDER_16BIT_FIELDS_NUM; j++)
        {
            uint8_t master_key_offset = table->key_builder_16bit_fields[seg * TCAM_KEY_BUILDER_16BIT_FIELDS_NUM + j];
            master_key_offset = RDP_TCAM_MASTER_KEY_SIZE_BYTES - master_key_offset - 1;
            table_key.b[o--] = key->b[master_key_offset--];
            table_key.b[o--] = key->b[master_key_offset];
        }
        snprintf(name, sizeof(name) - 1, "s%d: ", seg);
        bcmcli_session_hexdump(NULL, table_key.b, 0, seg_key_size, name);
    }
}
#endif

/*
 * Add classification rule
 */
bcmos_errno drv_tcam_rule_add(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id,
    rdp_tcam_priority priority,
    const rdp_tcam_key *key,
    const rdp_tcam_key *mask,
    const rdp_tcam_context *context)
{
    RDP_TCAM_DEFAULT_TCAM_ID_IF_NEEDED
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    rdp_tcam_key key0, key1;
#if RDP_TCAM_VERSION > 1
    rdp_tcam_key table_key, table_mask;
#endif
    uint32_t insert_index = 0;
    bcmos_errno err;
    int i;

    if (!table || !key || !context)
        return BCM_ERR_PARM;

    if (!_drv_tcam_key_size(tcam_id, table_id))
        return BCM_ERR_STATE;          /* Not initialized */
        
    if (priority >= RDP_TCAM_MAX_PRIORITIES)
        return BCM_ERR_PARM;

    /* higher priority should configured in the lower entry indexes*/
    priority = (RDP_TCAM_MAX_PRIORITIES - 1) - priority;

#if RDP_TCAM_VERSION > 1
    /* 8 MS bytes of the result are reserved. That means that if context offset of the table is 0,
       MS byte of the context must be 0 as well. This MS byte will be overwritten by the hit mask */
    if (!table->ctx_offset && ((context->word[0] >> 24) & 0xff) != 0)
    {
        TCAM_LOG_ERROR("table %d.%d: MS context byte must be 0 because it is mapped to reserved MS result byte\n", tcam_id, table_id);
        return BCM_ERR_PARM;
    }

    /* key and mask are the master key. Translate to the table key/mask */
    _drv_tcam_key_mask_build(table, key, mask, &table_key, &table_mask);
#ifdef KEY_BUILDER_VALIDATION
    build_keys_from_regs(table, key);
#endif
    key = &table_key;
    mask = &table_mask;
#endif

    /* Check if table if full and expand it if necessary and possible */
    err = _drv_tcam_table_grow_if_full(tcam_id, table_id);
    if (err != BCM_ERR_OK)
        return err;

    /* Calculate number of flows with the same or higher priority.
       Note that higher priority is configured in the lower entry indexes */
    for (i = 0; i <= priority; i++)
    {
        insert_index += _drv_tcam_priority_count(tcam_id, table_id, i);
    }

    /* Shift TCAM table from insert_index down, free insert_index slot */
    if (table->num_entries > insert_index)
        _drv_tcam_shift_down(tcam_id, table_id, insert_index);

    /*
     * Insert the new entry. Note that at this point TCAM entry at insert_index
     * in invalid and can be updated safely
     */

    /* Set context */
    _drv_tcam_context_write(tcam_id, table_id, insert_index, context);

    /* Encode key and mask the way what h/w wants it */
    _drv_tcam_key_mask_to_key0_key1(key, mask, &key0, &key1);

    /* Write key1 */
    _drv_tcam_key_write(tcam_id, table_id, insert_index, RDP_TCAM_ADDRESS_KEY1, key1.b);

    /* write key0 + valid */
    _drv_tcam_key_write(tcam_id, table_id, insert_index, RDP_TCAM_ADDRESS_KEY0, key0.b);

    ++table->num_entries;
    _drv_tcam_priority_count_inc(tcam_id, table_id, priority);

    return BCM_ERR_OK;
}

/* 
 * Update rule key, mask and context by rule id
 */
bcmos_errno drv_tcam_rule_update(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id,
    uint16_t rule_index,
    const rdp_tcam_key *key,
    const rdp_tcam_key *mask,
    const rdp_tcam_context *context)
{
    RDP_TCAM_DEFAULT_TCAM_ID_IF_NEEDED
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    rdp_tcam_key key0, key1;
#if RDP_TCAM_VERSION > 1
    rdp_tcam_key table_key, table_mask;
#endif

    if (!table)
        return BCM_ERR_PARM;
    if (!_drv_tcam_key_size(tcam_id, table_id))
        return BCM_ERR_STATE;          /* Not initialized */
    if (rule_index >= table->num_entries)
        return BCM_ERR_OVERFLOW;       /* Table is full */

#if RDP_TCAM_VERSION > 1
    /* key and mask are the master key. Translate to the table key/mask */
    _drv_tcam_key_mask_build(table, key, mask, &table_key, &table_mask);
    key = &table_key;
    mask = &table_mask;
#endif

    /* Encode key and mask the way what h/w wants it */
    _drv_tcam_key_mask_to_key0_key1(key, mask, &key0, &key1);

    /* Set context */
    _drv_tcam_context_write(tcam_id, table_id, rule_index, context);

    /* Write key1 */
    _drv_tcam_key_write(tcam_id, table_id, rule_index, RDP_TCAM_ADDRESS_KEY1, key1.b);

    /* write key0 + valid */
    _drv_tcam_key_write(tcam_id, table_id, rule_index, RDP_TCAM_ADDRESS_KEY0, key0.b);

    return BCM_ERR_OK;
}

/*
 * Modify classification context
 */
bcmos_errno drv_tcam_rule_modify(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id,
    uint16_t rule_index,
    const rdp_tcam_context *context)
{
    RDP_TCAM_DEFAULT_TCAM_ID_IF_NEEDED
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);

    if (!table)
        return BCM_ERR_PARM;
    /* Set context */
    _drv_tcam_context_write(tcam_id, table_id, rule_index, context);
    return BCM_ERR_OK;
}

static bcmos_errno _drv_tcam_priority_by_index(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, 
    uint16_t rule_index, rdp_tcam_priority *rule_priority)
{
    uint32_t first_entry_for_priority = 0;
    rdp_tcam_priority priority;

    /* Find out rule's priority from its position in the table */
    for (priority = 0; priority < RDP_TCAM_MAX_PRIORITIES; priority++)
    {
        uint32_t priority_count = _drv_tcam_priority_count(tcam_id, table_id, priority);
        if (first_entry_for_priority + priority_count > rule_index)
            break;
        first_entry_for_priority += priority_count;
    }
    if (priority >= RDP_TCAM_MAX_PRIORITIES)
        return BCM_ERR_INTERNAL;

    *rule_priority = priority;
    return BCM_ERR_OK;
}


/*
 * Delete classification rule
 */
bcmos_errno drv_tcam_rule_delete(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id,
    const rdp_tcam_key *key,
    const rdp_tcam_key *mask)
{
    RDP_TCAM_DEFAULT_TCAM_ID_IF_NEEDED
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    uint16_t rule_index;
    rdp_tcam_priority priority;
    bcmos_errno err;

    if (!table)
        return BCM_ERR_PARM;

    /* Is mode set ? */
    if (!_drv_tcam_key_size(tcam_id, table_id))
        return BCM_ERR_STATE;

    /* Find TCAM entry */
    err =  _drv_tcam_rule_find_by_key_mask(tcam_id, table_id, key, mask, &rule_index);
    if (err != BCM_ERR_OK)
        return err;

    err = _drv_tcam_priority_by_index(tcam_id, table_id, rule_index, &priority);
    if (err != BCM_ERR_OK)
        return err;

    /* Remove entry and pack the table */
    _drv_tcam_shift_up(tcam_id, table_id, rule_index);

    /* Update use counts */
    _drv_tcam_priority_count_dec(tcam_id, table_id, priority);
    --table->num_entries;
    
#if RDP_TCAM_VERSION > 1
    /* Free key and context memory segments if no more entries in the segment */
    if (! (table->num_entries % RDP_TCAM_KEY_ENTRIES_IN_MEM_SEG))
        _drv_tcam_table_shrink(tcam_id, table_id);
#endif

    return BCM_ERR_OK;
}

/*
 * Find classification rule
 */
bcmos_errno drv_tcam_rule_find(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id,
    const rdp_tcam_key *key,
    rdp_tcam_priority *rule_priority,
    uint16_t *rule_index,
    rdp_tcam_context *context)
{
    RDP_TCAM_DEFAULT_TCAM_ID_IF_NEEDED
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    rdp_tcam_key key0, key1;
#if RDP_TCAM_VERSION > 1
    rdp_tcam_key table_key;
#endif
    bcmos_bool is_valid;
    int tcam_key_word_size;
    bcmos_errno err;
    int entry;
    int i;

    if (!table || !key || !rule_index || !context)
        return BCM_ERR_PARM;

    if (!table->num_entries)
        return BCM_ERR_NOENT;

#if RDP_TCAM_VERSION == 1
    /* For Single (128 bit) key use TCAM command.
     * For Double (256 bit) key and TCAM v2 we have no other recourse, but scanning the table row by row
     */
    if (_drv_tcam_key_size(tcam_id, table_id) == RDP_TCAM_KEY_SEG_WIDTH)
    {
        for (i = 0; i < RDP_TCAM_ENTRY_SIZE_WORDS; i++)
        {
            /* Convert key to words in CPU byte order. The words will be
             * swapped to BIG ENDIAN as part of register write operation
             */
            _drv_tcam_key_in_set(tcam_id, i, _drv_tcam_u8_to_u32(&key->b[i*4]));
        }
        _drv_tcam_hal_op_set(tcam_id, TCAM_CMD_COMPARE);
        _drv_tcam_wait_operation_done(tcam_id);
        _drv_tcam_result_get(tcam_id, &is_valid, rule_index);
        if (!is_valid)
            return BCM_ERR_NOENT;

        /* Get rule priority by index */
        err = _drv_tcam_priority_by_index(tcam_id, table_id, *rule_index, rule_priority);
        if (err != BCM_ERR_OK)
            return err;

        /* Read context */
        _drv_tcam_context_read(tcam_id, table_id, *rule_index, context);

        return BCM_ERR_OK;
    }
#endif /* #if RDP_TCAM_VERSION == 1 */

    /*
     * TCAM v2 or double key: 256 bit. Read TCAM tables row by row
     */
    /* key is the master key. Translate to the table key */
#if RDP_TCAM_VERSION > 1
    _drv_tcam_key_mask_build(table, key, NULL, &table_key, NULL);
    key = &table_key;
#endif

    tcam_key_word_size = _drv_tcam_key_size_words(tcam_id, table_id);
    for (entry = 0; entry < _drv_tcam_table_entries(tcam_id, table_id); entry++)
    {
        _drv_tcam_key_read(tcam_id, table_id, entry, RDP_TCAM_ADDRESS_KEY0, &is_valid, key0.b);
        if (!is_valid)
            continue;
        _drv_tcam_key_read(tcam_id, table_id, entry, RDP_TCAM_ADDRESS_KEY1, &is_valid, key1.b);

        /* Decode key0, key1 --> key, mask
         *      mask = ~key1 | key0
         *      key = key0
         * and check match
         *      key & mask == key & mask
         */
        for (i = 0; i < tcam_key_word_size; i++)
        {
            uint32_t mask_word;
            /* key0 = mask & key, key1 = mask & ~key; */
            mask_word = key0.w[i] ^ key1.w[i];
            if ((key->w[i] & mask_word) != key0.w[i])
                break;
        }
        if (i == tcam_key_word_size)
            break;
    }

    if (entry >= _drv_tcam_table_entries(tcam_id, table_id))
        return BCM_ERR_NOENT;

    /* Get rule priority by index */
    err = _drv_tcam_priority_by_index(tcam_id, table_id, entry, rule_priority);
    if (err != BCM_ERR_OK)
        return err;

    *rule_index = entry;
    _drv_tcam_context_read(tcam_id, table_id, entry, context);

    return BCM_ERR_OK;
}

uint16_t drv_tcam_rule_num_of(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id)
{
    RDP_TCAM_DEFAULT_TCAM_ID_IF_NEEDED
    return _drv_tcam_table_entries(tcam_id, table_id);
}

#if RDP_TCAM_VERSION > 1
static void _drv_tcam_key_mask_build(
    tcam_table *table,
    const rdp_tcam_key *master_key,
    const rdp_tcam_key *master_mask,
    rdp_tcam_key *table_key,
    rdp_tcam_key *table_mask)
{
    uint32_t key_size = table->key_size / 8;
    int i;

    memset(table_key, 0, key_size);
    if (table_mask)
        memset(table_mask, 0, key_size);
    for (i = 0; i < key_size; i++)
    {
        uint16_t o = table->key_offsets[i];
        if (o >= RDP_TCAM_MASTER_KEY_SIZE_BYTES)
            break;
        table_key->b[i] = master_key->b[o];
        if (table_mask)
            table_mask->b[i] = master_mask->b[o];
    }
    if (tcam_log_level == DEV_LOG_LEVEL_DEBUG)
    {
        bcmcli_session_hexdump(NULL, master_key->b, 0, RDP_TCAM_MASTER_KEY_SIZE_BYTES, "master_key :");
        if (table_mask)
            bcmcli_session_hexdump(NULL, master_mask->b, 0, RDP_TCAM_MASTER_KEY_SIZE_BYTES, "master_mask:");
        bcmcli_session_hexdump(NULL, table_key->b, 0, key_size, "table_key  :");
        if (table_mask)
            bcmcli_session_hexdump(NULL, table_mask->b, 0, key_size, "table_mask :");
    }
}
#endif

/** Build table key from the master key */
bcmos_errno drv_tcam_key_build(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id,
    const rdp_tcam_key *master_key,
    rdp_tcam_key *table_key)
{
    RDP_TCAM_DEFAULT_TCAM_ID_IF_NEEDED
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);

    if (!table || !master_key || !table_key)
        return BCM_ERR_PARM;

#if RDP_TCAM_VERSION > 1
    _drv_tcam_key_mask_build(table, master_key, NULL, table_key, NULL);
#else
    *table_key = *master_key;
#endif

    return BCM_ERR_OK;
}

/*
 * Internal helpers
 */

/* Copy 4 bytes to word in CPU byte order */
static uint32_t _drv_tcam_u8_to_u32(const uint8_t b[])
{
    uint32_t w;
    w = (b[0] << 24) | (b[1] << 16) | (b[2] << 8) | b[3];
    return w;
}

/* Convert 4 byte word in CPU bute order to 4 byte array */
static void _drv_tcam_u32_to_u8(uint32_t w, uint8_t b[])
{
    b[0] = (w >> 24) & 0xff;
    b[1] = (w >> 16) & 0xff;
    b[2] = (w >> 8) & 0xff;
    b[3] = w & 0xff;
}

/* convert key + mask to key0 + key1
 * key1 = ~mask | key
 * key0 = mask & key
 */
static void _drv_tcam_key_mask_to_key0_key1(const rdp_tcam_key *key, const rdp_tcam_key *mask,
    rdp_tcam_key *key0, rdp_tcam_key *key1)
{
    int i;

    for (i = 0; i < RDP_TCAM_MAX_KEY_SIZE_WORDS; i++)
    {
        key1->w[i] = mask->w[i] & ~key->w[i];
        key0->w[i] = mask->w[i] & key->w[i];
    }
}

/* Wait for "operation_done */
static void _drv_tcam_wait_operation_done(rdp_tcam_id tcam_id)
{
    bcmos_bool done;
#ifdef SIMULATION_BUILD
    tcam_sim_execute(tcam_id);
#endif
    do
    {
        hal_tcam_op_done_get(tcam_id, &done);
    } while (!done);
}

static inline bcmos_bool _drv_tcam_entry_is_valid(rdp_tcam_id tcam_id, uint32_t abs_entry)
{
    return tcam_key_shadow[tcam_id][abs_entry].valid;
}

/* Invalidate 1 table entry */
static void _drv_tcam_invalidate1(rdp_tcam_id tcam_id, uint32_t abs_entry)
{
#if RDP_TCAM_VERSION > 1
    if (tcam_key_shadow[tcam_id][abs_entry].valid)
        --tcam_key_seg_entries[tcam_id][abs_entry / RDP_TCAM_KEY_ENTRIES_IN_MEM_SEG];
#endif
    memset(&tcam_key_shadow[tcam_id][abs_entry], 0, sizeof(rdp_tcam_key_mask));
    _drv_tcam_key_addr_set(tcam_id, RDP_TCAM_ADDRESS_KEY0, abs_entry);
    hal_tcam_valid_in_set(tcam_id, 0);
    _drv_tcam_hal_op_set(tcam_id, TCAM_CMD_WRITE);
    _drv_tcam_wait_operation_done(tcam_id);
}

/* Invalidate any-size entry */
static void _drv_tcam_invalidate(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, uint32_t entry)
{
    uint32_t offset;
    for (offset = 0; offset < _drv_tcam_key_size(tcam_id, table_id); offset += RDP_TCAM_KEY_SEG_WIDTH)
    {
        _drv_tcam_invalidate1(tcam_id, _drv_tcam_key_entry_table_to_abs(tcam_id, table_id, entry, offset));
    }
}

/* Read 128 bit key0 or key1 */
static void _drv_tcam_key_read1(rdp_tcam_id tcam_id, uint32_t abs_entry, rdp_tcam_key_index key_ind, 
    bcmos_bool *is_valid, uint8_t key[])
{
    uint32_t *shadow_key = (key_ind == RDP_TCAM_ADDRESS_KEY0) ? 
        tcam_key_shadow[tcam_id][abs_entry].key0 : tcam_key_shadow[tcam_id][abs_entry].key1;
    int i;

    /* Don't try to access TCAM, read from the shadow */
    for (i = 0; i < RDP_TCAM_KEY_SEG_WIDTH_WORDS; i++)
    {
        uint32_t word = BCMOS_ENDIAN_BIG_TO_CPU_U32(shadow_key[i]);
        _drv_tcam_u32_to_u8(word, &key[i*4]);
    }
    *is_valid = _drv_tcam_entry_is_valid(tcam_id, abs_entry);
}

/* Read any-size key0 or key1 */
static void _drv_tcam_key_read(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, 
    uint32_t entry, rdp_tcam_key_index key_ind, bcmos_bool *is_valid, uint8_t key[])
{
    uint32_t offset;
    bcmos_bool valid = BCMOS_TRUE;
    for (offset = 0; offset < _drv_tcam_key_size(tcam_id, table_id); offset += RDP_TCAM_KEY_SEG_WIDTH)
    {
        bcmos_bool valid1;
        _drv_tcam_key_read1(tcam_id, _drv_tcam_key_entry_table_to_abs(tcam_id, table_id, entry, offset),
            key_ind, &valid1, &key[offset / 8]);
        valid = valid && valid1;
    }
    *is_valid = valid;
}

/* Write 128 bit key0 or key1.
   Note that the entry here is absolute in TCAM (not in the key memory segment)
 */
static void _drv_tcam_key_write1(rdp_tcam_id tcam_id, uint32_t abs_entry, rdp_tcam_key_index key_ind, uint8_t key[])
{
    uint32_t *shadow_key = (key_ind == RDP_TCAM_ADDRESS_KEY0) ? 
        tcam_key_shadow[tcam_id][abs_entry].key0 : tcam_key_shadow[tcam_id][abs_entry].key1;
    int i;

    /* Convert key to words in CPU byte order. The words will be swapped
     * to BIG ENDIAN as part of register write operation
     */
    for (i = 0; i < RDP_TCAM_KEY_SEG_WIDTH_WORDS; i++)
    {
        uint32_t w = _drv_tcam_u8_to_u32(&key[i*4]);
        _drv_tcam_key_in_set(tcam_id, i, w);
        shadow_key[i] = BCMOS_ENDIAN_CPU_TO_BIG_U32(w);
    }
    _drv_tcam_key_addr_set(tcam_id, key_ind, abs_entry);
    if (key_ind == RDP_TCAM_ADDRESS_KEY0)
    {
#if RDP_TCAM_VERSION > 1
        bcmos_bool was_valid = tcam_key_shadow[tcam_id][abs_entry].valid;
#endif
        tcam_key_shadow[tcam_id][abs_entry].valid = BCMOS_TRUE;
        hal_tcam_valid_in_set(tcam_id, TCAM_ENTRY_VALID);
#if RDP_TCAM_VERSION > 1
        if (!was_valid)
            ++tcam_key_seg_entries[tcam_id][abs_entry / RDP_TCAM_KEY_ENTRIES_IN_MEM_SEG];
#endif
    }
    _drv_tcam_hal_op_set(tcam_id, TCAM_CMD_WRITE);
    _drv_tcam_wait_operation_done(tcam_id);
}

/* Write 128 or 256 bit key0 or key1 */
static void _drv_tcam_key_write(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, 
    uint32_t entry, rdp_tcam_key_index key_ind, uint8_t key[])
{
    uint32_t offset;
    for (offset = 0; offset < _drv_tcam_key_size(tcam_id, table_id); offset += RDP_TCAM_KEY_SEG_WIDTH)
    {
        _drv_tcam_key_write1(tcam_id, _drv_tcam_key_entry_table_to_abs(tcam_id, table_id, entry, offset),
            key_ind, &key[offset / 8]);
    }
}

/* copy tcam table entry key or mask */
static void _drv_tcam_copy_key0_or_key1(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, 
    uint32_t to, uint32_t from, rdp_tcam_key_index key_index)
{
    rdp_tcam_key key0_key1;
    bcmos_bool is_valid;

    /* Read source entry mask */
    _drv_tcam_key_read(tcam_id, table_id, from, key_index, &is_valid, key0_key1.b);

    /* Write to destination entry */
    _drv_tcam_key_write(tcam_id, table_id, to, key_index, key0_key1.b);
}

/* copy tcam table entry safely */
static void _drv_tcam_copy_entry(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, uint32_t to, uint32_t from)
{
    rdp_tcam_context context;

    /* invalidate destination entry */
    _drv_tcam_invalidate(tcam_id, table_id, to);

    /* Read source context. Each table entry corresponds to 2 context entries (64 bit in total) */
    _drv_tcam_context_read(tcam_id, table_id, from, &context);

    /* Update destination entries's context */
    _drv_tcam_context_write(tcam_id, table_id, to, &context);

    /* Copy key1 */
    _drv_tcam_copy_key0_or_key1(tcam_id, table_id, to, from, RDP_TCAM_ADDRESS_KEY1);

    /* Copy key0 and make the entry valid */
    _drv_tcam_copy_key0_or_key1(tcam_id, table_id, to, from, RDP_TCAM_ADDRESS_KEY0);
}

/* shift entries down to open room for a new entry.
 * - In 256bit key mode both TCAM tables are shifted synchronously
 * - in 128bit key mode  the last entry of TCAM0 is shifted to the 1st entry of TCAM1
 * */
static void _drv_tcam_shift_down(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, uint32_t insert_index)
{
    int i;

    for (i = _drv_tcam_table_entries(tcam_id, table_id); i > insert_index; i--)
    {
        _drv_tcam_copy_entry(tcam_id, table_id, i, i - 1);
    }

    /* invalidate entry we've just freed */
    _drv_tcam_invalidate(tcam_id, table_id, insert_index);
}

static void _drv_tcam_shift_up(rdp_tcam_id tcam_id, rdp_tcam_table_id table_id, uint32_t delete_index)
{
    int i;

    for (i = delete_index + 1; i < _drv_tcam_table_entries(tcam_id, table_id); i++)
    {
        _drv_tcam_copy_entry(tcam_id, table_id, i - 1, i);
    }

    /* Invalidate the last entry */
    _drv_tcam_invalidate(tcam_id, table_id, _drv_tcam_table_entries(tcam_id, table_id) - 1);
}

/* Find classification rule by key & mask */
static bcmos_errno _drv_tcam_rule_find_by_key_mask(
    rdp_tcam_id tcam_id,
    rdp_tcam_table_id table_id,
    const rdp_tcam_key *key,
    const rdp_tcam_key *mask,
    uint16_t *rule_index)
{
    tcam_table *table = _drv_tcam_table(tcam_id, table_id);
    rdp_tcam_key key0, key1;
    rdp_tcam_key entry_key0, entry_key1;
#if RDP_TCAM_VERSION > 1
    rdp_tcam_key table_key, table_mask;
#endif
    bcmos_bool is_valid;
    bcmos_bool is_match = 0;
    int tcam_key_word_size = _drv_tcam_key_size_words(tcam_id, table_id);
    int entry;
    int i;

    if (!table)
        return BCM_ERR_PARM;
    if (!tcam_key_word_size)
        return BCM_ERR_STATE;

#if RDP_TCAM_VERSION > 1
    /* key and mask are the master key. Translate to the table key/mask */
    _drv_tcam_key_mask_build(table, key, mask, &table_key, &table_mask);
    key = &table_key;
    mask = &table_mask;
#endif

    /* Convert key and mask to what h/w needs */
    _drv_tcam_key_mask_to_key0_key1(key, mask, &key0, &key1);

    /* Go over TCAM table and look for valid entry that matches the search entry exactly */
    for (entry = 0; (entry < _drv_tcam_table_entries(tcam_id, table_id)) && !is_match; entry++)
    {
        _drv_tcam_key_read(tcam_id, table_id, entry, RDP_TCAM_ADDRESS_KEY0, &is_valid, entry_key0.b);
        if (!is_valid)
            continue;
        is_match = 1;
        _drv_tcam_key_read(tcam_id, table_id, entry, RDP_TCAM_ADDRESS_KEY1, &is_valid, entry_key1.b);
        for (i = 0; (i < tcam_key_word_size) && is_match; i++)
        {
            if ((key0.w[i] != entry_key0.w[i]) || (key1.w[i] != entry_key1.w[i]))
                is_match = 0;
        }
    }

    if (!is_match)
        return BCM_ERR_NOENT;

    *rule_index = entry - 1; /* -1 because of post-increment in the outer loop */

    return BCM_ERR_OK;
}

bcmos_errno drv_tcam_rule_lkup(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id,
    const rdp_tcam_key *key,
    const rdp_tcam_key *mask,
    uint16_t *rule_index)
{
    RDP_TCAM_DEFAULT_TCAM_ID_IF_NEEDED
    /* Find TCAM entry */
    return _drv_tcam_rule_find_by_key_mask(tcam_id, table_id, key, mask, rule_index);
}

#if RDP_TCAM_VERSION > 1
/** Calculate the required TCAM table key size */
uint32_t drv_tcam_keysize_calc(uint32_t num_key_fields, const rdp_tcam_key_field *key_fields)
{
    uint32_t occupied_bytes[RDP_TCAM_MASTER_KEY_SIZE_BYTES / 32]; /* bit per byte */
    uint32_t key_size_bytes;
    int i;
    bcmos_errno err;

    memset(occupied_bytes, 0, sizeof(occupied_bytes));
    err = _drv_tcam_key_occupied_bytes(num_key_fields, key_fields, occupied_bytes);
    if (err != BCM_ERR_OK)
        return 0; /* Shouldn't happen */

    /* Count the occupied bits */
    key_size_bytes = 0;
    for (i = 0; i < BCM_SIZEOFARRAY(occupied_bytes); i++)
        key_size_bytes += _drv_tcam_num_active_bits(occupied_bytes[i]);

    return key_size_bytes;
}
#endif

/*
 * CLI support
 */

#if RDP_TCAM_VERSION > 1
/* Parse 'fields' parameter: space delimited list of start_nibble:num_nibbles */
static bcmos_errno _tcam_cli_parse_key_fields(bcmcli_session *session, char *fields, rdp_tcam_table_cfg *cfg)
{
    char *field = NULL;
    bcmos_errno err = BCM_ERR_OK;

    cfg->num_key_fields = 0;

    field = strsep(&fields, " ");
    while (field != NULL)
    {
        char *start_str;
        char *p_end1=NULL, *p_end2=NULL;
        start_str = strsep(&field, ":");
        cfg->key_fields[cfg->num_key_fields].start_nibble = strtoul(start_str, &p_end1, 0);
        cfg->key_fields[cfg->num_key_fields].num_nibbles = strtoul(field, &p_end2, 0);
        if ((p_end1 && *p_end1) || (p_end2 && *p_end2))
        {
            bcmcli_print(session, "TCAM: failed to parse key list. Must be a space-delimited list of key fields in format start_nibble:num_nibbles\n");
            err = BCM_ERR_PARM;
            break;
        }
        ++cfg->num_key_fields;
        field = strsep(&fields, " ");
        if (cfg->num_key_fields >= RDP_TCAM_MAX_KEY_FIELDS_IN_TABLE && field)
        {
            bcmcli_print(session, "TCAM: too many key fields\n");
            err = BCM_ERR_TOO_MANY;
            break;
        }
    }
    return err;
}
#endif

/* Initialize TCAM driver */
static int _tcam_cli_init_handler(bcmcli_session *session, const bcmcli_cmd_parm parm[], uint16_t n_parms)
{
    return drv_tcam_init();
}

/* Configure TCAM table
    BCMCLI_MAKE_PARM_ENUM_DEFVAL("tcam", "TCAM", tcam_id_enum_table, BCMCLI_PARM_FLAG_NONE, "ds"),
    BCMCLI_MAKE_PARM_RANGE("table", "TCAM table", BCMCLI_PARM_NUMBER, 0, 0, RDP_TCAM_TABLE_ID__NUM_OF - 1),
    BCMCLI_MAKE_PARM_ENUM_DEFVAL("key_size", "TCAM key size", tcam_key_size_enum_table, BCMCLI_PARM_FLAG_NONE, "128"),
    BCMCLI_MAKE_PARM_ENUM_DEFVAL("ctx_size", "TCAM context size", tcam_context_size_enum_table, BCMCLI_PARM_FLAG_NONE, "64"),
    BCMCLI_MAKE_PARM("table_size", "Table size. 0=dynamic", BCMCLI_PARM_NUMBER, BCMCLI_PARM_FLAG_OPTIONAL),
    BCMCLI_MAKE_PARM_RANGE("profile", "Profile", BCMCLI_PARM_NUMBER, BCMCLI_PARM_FLAG_OPTIONAL, RDP_TCAM_PROFILE_0, RDP_TCAM_PROFILE_3),
    BCMCLI_MAKE_PARM_RANGE("ctx_offset", "Context offset in the result", BCMCLI_PARM_NUMBER, BCMCLI_PARM_FLAG_OPTIONAL),
    BCMCLI_MAKE_PARM_RANGE("key_fields", "Double-quoted space-delimited list of start_nibble:num_nibbles", BCMCLI_PARM_STRING, BCMCLI_PARM_FLAG_OPTIONAL));
 */
static int _tcam_cli_cfg_handler(bcmcli_session *session, const bcmcli_cmd_parm parm[], uint16_t n_parms)
{
#ifdef RDP_TCAM_API_HAS_TCAM_PARAMETER
    rdp_tcam_id tcam_id = (rdp_tcam_id)((bcmcli_parm_get(session, "tcam"))->value.number);
#endif
    rdp_tcam_table_id table_id = (rdp_tcam_table_id)((bcmcli_parm_get(session, "table"))->value.number);
    /* Optional parameters */
    const bcmcli_cmd_parm *key_size_parm = bcmcli_parm_get(session, "key_size");
    const bcmcli_cmd_parm *ctx_size_parm = bcmcli_parm_get(session, "ctx_size");
    const bcmcli_cmd_parm *table_size_parm = bcmcli_parm_get(session, "table_size");
#if RDP_TCAM_VERSION > 1
    const bcmcli_cmd_parm *profile_parm = bcmcli_parm_get(session, "profile");
    const bcmcli_cmd_parm *ctx_offset_parm = bcmcli_parm_get(session, "ctx_offset");
    bcmcli_cmd_parm *fields_parm = bcmcli_parm_get(session, "key_fields");
#endif

    rdp_tcam_table_cfg cfg = { 
        .key_size = (rdp_tcam_key_size)key_size_parm->value.number,
        .ctx_size = (rdp_tcam_context_size)ctx_size_parm->value.number,
        .table_size = bcmcli_parm_is_set(session, table_size_parm) ? table_size_parm->value.number : 0,
#if RDP_TCAM_VERSION > 1
        .profile = bcmcli_parm_is_set(session, profile_parm) ? profile_parm->value.number : 0,
        .ctx_offset = bcmcli_parm_is_set(session, ctx_offset_parm) ? ctx_offset_parm->value.number : 0,
#endif
    };

#if RDP_TCAM_VERSION > 1
    /* Parse 'fields' parameter */
    bcmos_errno err;
    err = _tcam_cli_parse_key_fields(session, (char *)(long)(fields_parm ? fields_parm->value.string : NULL), &cfg);
    if (err)
        return err;
#endif

    return drv_tcam_table_cfg_set(RDP_TCAM_PASS_TCAM_ID_PARAMETER_IF_NEEDED table_id, &cfg);
}

static bcmos_errno _tcam_str_to_key(bcmcli_session *session, 
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED 
    rdp_tcam_table_id table_id, 
    const char *str, 
    rdp_tcam_key *key_or_mask, 
    const char *who)
{
    uint32_t key_size;
    bcmos_errno err;

    err = drv_tcam_keysize_get(RDP_TCAM_PASS_TCAM_ID_PARAMETER_IF_NEEDED table_id, &key_size);
    if (err)
        return err;

    if (str == NULL || 
        strlen(str)/2 != key_size ||
        bcmolt_strhex(str, &key_or_mask->b[0], key_size) != key_size)
    {
        bcmcli_print(session, "Invalid %s: expected %d bytes hex string\n", who, key_size);
        return BCM_ERR_PARM;
    }
    return BCM_ERR_OK;
}

/* Add TCAM rule
 * BCMCLI_MAKE_PARM_ENUM("tcam", "TCAM id", tcam_id_enum_table, BCMCLI_PARM_FLAG_NONE),
 * BCMCLI_MAKE_PARM_RANGE("table", "TCAM table", BCMCLI_PARM_NUMBER, 0, 0, RDP_TCAM_TABLE_ID__NUM_OF - 1),
 * BCMCLI_MAKE_PARM_RANGE( "priority", "Rule priority", BCMCLI_PARM_NUMBER, 0, 0, RDP_TCAM_MAX_PRIORITIES-1),
 * BCMCLI_MAKE_PARM( "key", "Key (16/32 byte hex string)", BCMCLI_PARM_STRING, 0),
 * BCMCLI_MAKE_PARM( "mask", "Mask (16/32 byte hex string)", BCMCLI_PARM_STRING, 0),
 * BCMCLI_MAKE_PARM( "ctx0", "Context[0]", BCMCLI_PARM_NUMBER, 0),
 * BCMCLI_MAKE_PARM_DEFVAL( "ctx1", "Context[1]", BCMCLI_PARM_NUMBER, 0, 0) );
 */
static bcmos_errno _tcam_cli_add_handler(bcmcli_session *session, const bcmcli_cmd_parm parm[], uint16_t n_parms)
{
#ifdef RDP_TCAM_API_HAS_TCAM_PARAMETER
    rdp_tcam_id tcam_id = (rdp_tcam_id)((bcmcli_parm_get(session, "tcam"))->value.number);
#endif
    rdp_tcam_table_id table_id = (rdp_tcam_table_id)((bcmcli_parm_get(session, "table"))->value.number);
    rdp_tcam_priority priority = (rdp_tcam_priority)((bcmcli_parm_get(session, "priority"))->value.number);
    const char *key_buf = (bcmcli_parm_get(session, "key"))->value.string;
    const char *mask_buf = (bcmcli_parm_get(session, "mask"))->value.string;
    rdp_tcam_context ctx = { 
        .word = {
            (bcmcli_parm_get(session, "ctx0"))->value.number, 
            (bcmcli_parm_get(session, "ctx1"))->value.number 
        } 
    };
    rdp_tcam_key key, mask;
    bcmos_errno err;

    err = _tcam_str_to_key(session, RDP_TCAM_PASS_TCAM_ID_PARAMETER_IF_NEEDED table_id, key_buf, &key, "key");
    err = err ? err : _tcam_str_to_key(session, RDP_TCAM_PASS_TCAM_ID_PARAMETER_IF_NEEDED table_id, mask_buf, &mask, "mask");
    err = err ? err : drv_tcam_rule_add(RDP_TCAM_PASS_TCAM_ID_PARAMETER_IF_NEEDED table_id, priority, &key, &mask, &ctx);

    return err;
}

/* Delete TCAM rule
 * BCMCLI_MAKE_PARM_ENUM("tcam", "TCAM id", tcam_id_enum_table, BCMCLI_PARM_FLAG_NONE),
 * BCMCLI_MAKE_PARM_RANGE("table", "TCAM table", BCMCLI_PARM_NUMBER, 0, 0, RDP_TCAM_TABLE_ID__NUM_OF - 1),
 * BCMCLI_MAKE_PARM( "key", "Key (16/32 byte hex string)", BCMCLI_PARM_STRING, 0),
 * BCMCLI_MAKE_PARM( "mask", "Mask (16/32 byte hex string)", BCMCLI_PARM_STRING, 0),
 */
static bcmos_errno _tcam_cli_delete_handler(bcmcli_session *session, const bcmcli_cmd_parm parm[], uint16_t n_parms)
{
#ifdef RDP_TCAM_API_HAS_TCAM_PARAMETER
    rdp_tcam_id tcam_id = (rdp_tcam_id)((bcmcli_parm_get(session, "tcam"))->value.number);
#endif
    rdp_tcam_table_id table_id = (rdp_tcam_table_id)((bcmcli_parm_get(session, "table"))->value.number);
    const char *key_buf = (bcmcli_parm_get(session, "key"))->value.string;
    const char *mask_buf = (bcmcli_parm_get(session, "mask"))->value.string;
    rdp_tcam_key key, mask;
    bcmos_errno err;

    err = _tcam_str_to_key(session, RDP_TCAM_PASS_TCAM_ID_PARAMETER_IF_NEEDED table_id, key_buf, &key, "key");
    err = err ? err : _tcam_str_to_key(session, RDP_TCAM_PASS_TCAM_ID_PARAMETER_IF_NEEDED table_id, mask_buf, &mask, "mask");
    err = err ? err : drv_tcam_rule_delete(RDP_TCAM_PASS_TCAM_ID_PARAMETER_IF_NEEDED table_id, &key, &mask);

    return err;
}

/* Find TCAM rule
 * BCMCLI_MAKE_PARM_ENUM("tcam", "TCAM id", tcam_id_enum_table, BCMCLI_PARM_FLAG_NONE),
 * BCMCLI_MAKE_PARM_RANGE("table", "TCAM table", BCMCLI_PARM_NUMBER, 0, 0, RDP_TCAM_TABLE_ID__NUM_OF - 1),
 * BCMCLI_MAKE_PARM( "key", "Key (16/32 byte hex string)", BCMCLI_PARM_STRING, 0),
 */
static bcmos_errno _tcam_cli_find_handler(bcmcli_session *session, const bcmcli_cmd_parm parm[], uint16_t n_parms)
{
#ifdef RDP_TCAM_API_HAS_TCAM_PARAMETER
    rdp_tcam_id tcam_id = (rdp_tcam_id)((bcmcli_parm_get(session, "tcam"))->value.number);
#endif
    rdp_tcam_table_id table_id = (rdp_tcam_table_id)((bcmcli_parm_get(session, "table"))->value.number);
    const char *key_buf = (bcmcli_parm_get(session, "key"))->value.string;
    rdp_tcam_key key;
    uint16_t entry;
    rdp_tcam_context context;
    rdp_tcam_priority priority;
    bcmos_errno err;

    err = _tcam_str_to_key(session, RDP_TCAM_PASS_TCAM_ID_PARAMETER_IF_NEEDED table_id, key_buf, &key, "key");
    err = err ? err : drv_tcam_rule_find(RDP_TCAM_PASS_TCAM_ID_PARAMETER_IF_NEEDED table_id, &key, &priority, &entry, &context);
    if (err)
        return err;

    bcmcli_print(session, "Found rule: index=%u priority=%u context=0x%08x,0x%08x\n",
        entry, priority, context.word[0], context.word[1]);

    return BCM_ERR_OK;
}

/* Print TCAM table
 * BCMCLI_MAKE_PARM_ENUM("tcam", "TCAM id", tcam_id_enum_table, BCMCLI_PARM_FLAG_NONE),
 * BCMCLI_MAKE_PARM_RANGE("table", "TCAM table", BCMCLI_PARM_NUMBER, 0, 0, RDP_TCAM_TABLE_ID__NUM_OF - 1),
 */
static bcmos_errno _tcam_cli_print_handler(bcmcli_session *session, const bcmcli_cmd_parm parm[], uint16_t n_parms)
{
#ifdef RDP_TCAM_API_HAS_TCAM_PARAMETER
    rdp_tcam_id tcam_id = (rdp_tcam_id)((bcmcli_parm_get(session, "tcam"))->value.number);
#else
    rdp_tcam_id tcam_id = RDP_TCAM_ID_0;
#endif
    rdp_tcam_table_id table_id = (rdp_tcam_table_id)((bcmcli_parm_get(session, "table"))->value.number);
    uint32_t ctx_size_words = _drv_tcam_ctx_size(tcam_id, table_id) / 32;
    rdp_tcam_key key0, key1;
    rdp_tcam_key key, mask;
    rdp_tcam_context context;
    uint32_t max_entries = _drv_tcam_table_max_entries(tcam_id, table_id);
    int valid_records = 0;
    bcmos_bool is_valid;
    int entry;
    int i;

    bcmcli_print(session, "TCAM table (%d x %d). Expected valid records: %u\n",
        max_entries, _drv_tcam_key_size(tcam_id, table_id), 
        _drv_tcam_table_entries(tcam_id, table_id));
    for (entry = 0; entry < max_entries; entry++)
    {
        _drv_tcam_key_read(tcam_id, table_id, entry, RDP_TCAM_ADDRESS_KEY0, &is_valid, key0.b);
        if (!is_valid)
            continue;
        _drv_tcam_key_read(tcam_id, table_id, entry, RDP_TCAM_ADDRESS_KEY1, &is_valid, key1.b);
        _drv_tcam_context_read(tcam_id, table_id, entry, &context);
        /* Decode key0, key1 --> key, mask
         *      mask = key0 | key1
         *      key = key0
         */
        for (i = 0; i < _drv_tcam_key_size_words(tcam_id, table_id); i++)
        {
            key.w[i] = key0.w[i];
            mask.w[i] = key0.w[i] | key1.w[i];
        }

        bcmcli_print(session, "%4.4d: context:", entry); 
        for (i=0; i<ctx_size_words; i++)
            bcmcli_print(session, " 0x%08x", context.word[i]);
        bcmcli_print(session, "\n");
        bcmcli_session_hexdump(session, key.b, 0, 
            _drv_tcam_key_size_bytes(tcam_id, table_id), "key :");
        bcmcli_session_hexdump(session, mask.b, 0,
            _drv_tcam_key_size_bytes(tcam_id, table_id), "mask:");
        bcmcli_print(session, "\n");
        ++valid_records;
    }
    bcmcli_print(session, "Valid records: %d\n", valid_records);
    return BCM_ERR_OK;
}

/* Print TCAM counters
 * BCMCLI_MAKE_PARM_ENUM("tcam", "TCAM id", tcam_id_enum_table, BCMCLI_PARM_FLAG_NONE),
 */
static bcmos_errno _tcam_cli_counters_handler(bcmcli_session *session, const bcmcli_cmd_parm parm[], uint16_t n_parms)
{
#ifdef RDP_TCAM_API_HAS_TCAM_PARAMETER
    rdp_tcam_id tcam_id = (rdp_tcam_id)((bcmcli_parm_get(session, "tcam"))->value.number);
#else
    rdp_tcam_id tcam_id = RDP_TCAM_ID_0;
#endif
    bcmos_errno err = BCM_ERR_OK;
#if RDP_TCAM_VERSION == 1
    uint32_t srch_short_key, hit_short_key, srch_long_key, hit_long_key;
    POSSIBLY_UNUSED(tcam_id);

    hal_tcam_counters_get(tcam_id, &srch_short_key, &hit_short_key, &srch_long_key, &hit_long_key);
    bcmcli_print(session, "srch_short_key: %d\n", srch_short_key);
    bcmcli_print(session, "hit_short_key: %d\n", hit_short_key);
    bcmcli_print(session, "srch_long_key: %d\n", srch_long_key);
    bcmcli_print(session, "hit_long_keys: %d\n", hit_long_key);
#else
    rdp_tcam_profile prof;
    for (prof = RDP_TCAM_PROFILE_0; prof < RDP_TCAM_PROFILE__NUM_OF && err == BCM_ERR_OK; prof++)
    {
        uint32_t searches = 0, hits=0;
        err = hal_tcam_counters_get(tcam_id, prof, &searches, &hits);
        bcmcli_print(session, "TCAM profile %d.%d: searches=%u hits=%u\n", tcam_id, prof, searches, hits);
    }
#endif

    return err;
}

/* Enable/disable TCAM driver log
 * BCMCLI_MAKE_PARM("enable", "1=enable,0=disable", 0, 0),
 */
static bcmos_errno _tcam_cli_debug_log(bcmcli_session *session, const bcmcli_cmd_parm parm[], uint16_t n_parms)
{
    BCM_LOG_LEVEL_SET(tcam_log_id, tcam_log_level, (bcm_dev_log_level)parm[0].value.number);
    return BCM_ERR_OK;
}

bcmos_errno drv_tcam_cli_init(bcmcli_entry *parent_dir)
{
#ifdef RDP_TCAM_API_HAS_TCAM_PARAMETER
    static bcmcli_enum_val tcam_id_enum_table[] = {
        { .name = "ds", .val = 0 /*BCMOLT_RDP_DIRECTION_E_DS*/},
        { .name = "us", .val = 1 /*BCMOLT_RDP_DIRECTION_E_US*/},
        BCMCLI_ENUM_LAST
    };
#endif
    static bcmcli_enum_val tcam_key_size_enum_table[] = {
        { .name = "128", .val = RDP_TCAM_KEY_SIZE_128},
        { .name = "256", .val = RDP_TCAM_KEY_SIZE_256},
#if RDP_TCAM_MAX_KEY_SIZE > 256
        { .name = "384", .val = RDP_TCAM_KEY_SIZE_384},
#endif
#if RDP_TCAM_MAX_KEY_SIZE > 384
        { .name = "512", .val = RDP_TCAM_KEY_SIZE_512},
#endif
        BCMCLI_ENUM_LAST
    };
#define max_key_size  (RDP_TCAM_MAX_KEY_SIZE_WORDS * sizeof(uint32_t))

    static bcmcli_enum_val tcam_context_size_enum_table[] = {
        { .name = "8", .val = RDP_TCAM_CONTEXT_SIZE_8},
        { .name = "16", .val = RDP_TCAM_CONTEXT_SIZE_16},
        { .name = "32", .val = RDP_TCAM_CONTEXT_SIZE_32},
        { .name = "64", .val = RDP_TCAM_CONTEXT_SIZE_64},
        { .name = "128", .val = RDP_TCAM_CONTEXT_SIZE_128},
        BCMCLI_ENUM_LAST
    };

    static bcmcli_enum_val tcam_log_level_enum_table[] = {
        { .name = "error", .val = DEV_LOG_LEVEL_ERROR},
        { .name = "info", .val = DEV_LOG_LEVEL_INFO},
        { .name = "debug", .val = DEV_LOG_LEVEL_DEBUG},
        BCMCLI_ENUM_LAST
    };

    if (debug_tcam_cli_dir)
    {
        return BCM_ERR_ALREADY;
    }
#ifdef ONU
    ag_drv_tcam_cli_init(parent_dir);
#endif

    debug_tcam_cli_dir = bcmcli_dir_find(parent_dir, "tcam");
    if (debug_tcam_cli_dir == NULL)
    {
        debug_tcam_cli_dir = bcmcli_dir_add(parent_dir, "tcam", "TCAM debug CLI commands", NULL);
    }

    BCMCLI_MAKE_CMD_NOPARM(debug_tcam_cli_dir, "init", "Initialize TCAM driver", _tcam_cli_init_handler);

    BCMCLI_MAKE_CMD(debug_tcam_cli_dir, "cfg", "Configure TCAM table", _tcam_cli_cfg_handler,
#ifdef RDP_TCAM_API_HAS_TCAM_PARAMETER
        BCMCLI_MAKE_PARM_ENUM_DEFVAL("tcam", "TCAM", tcam_id_enum_table, BCMCLI_PARM_FLAG_NONE, "ds"),
#endif
        BCMCLI_MAKE_PARM_RANGE("table", "TCAM table", BCMCLI_PARM_NUMBER, 0, 0, RDP_TCAM_TABLE_ID__NUM_OF - 1),
        BCMCLI_MAKE_PARM_ENUM_DEFVAL("key_size", "TCAM key size", tcam_key_size_enum_table, BCMCLI_PARM_FLAG_NONE, "128"),
        BCMCLI_MAKE_PARM_ENUM_DEFVAL("ctx_size", "TCAM context size", tcam_context_size_enum_table, BCMCLI_PARM_FLAG_NONE, "64"),
        BCMCLI_MAKE_PARM("table_size", "Table size. 0=dynamic", BCMCLI_PARM_NUMBER, BCMCLI_PARM_FLAG_OPTIONAL)
#if RDP_TCAM_VERSION > 1
        ,BCMCLI_MAKE_PARM_RANGE("profile", "Profile", BCMCLI_PARM_NUMBER, BCMCLI_PARM_FLAG_OPTIONAL, RDP_TCAM_PROFILE_0, RDP_TCAM_PROFILE_3),
        BCMCLI_MAKE_PARM("ctx_offset", "Context offset in the result", BCMCLI_PARM_NUMBER, BCMCLI_PARM_FLAG_OPTIONAL),
        BCMCLI_MAKE_PARM("key_fields", "Double-quoted space-delimited list of start_nibble:num_nibbles", BCMCLI_PARM_STRING, BCMCLI_PARM_FLAG_OPTIONAL)
#endif
        );

    BCMCLI_MAKE_CMD(debug_tcam_cli_dir, "new", "Add rule", _tcam_cli_add_handler,
#ifdef RDP_TCAM_API_HAS_TCAM_PARAMETER
        BCMCLI_MAKE_PARM_ENUM_DEFVAL("tcam", "TCAM", tcam_id_enum_table, BCMCLI_PARM_FLAG_NONE, "ds"),
#endif
        BCMCLI_MAKE_PARM_RANGE("table", "TCAM table", BCMCLI_PARM_NUMBER, 0, 0, RDP_TCAM_TABLE_ID__NUM_OF - 1),
        BCMCLI_MAKE_PARM_RANGE("priority", "Rule priority. 0=highest", BCMCLI_PARM_NUMBER, 0, 0, RDP_TCAM_MAX_PRIORITIES-1),
        BCMCLI_MAKE_PARM("key", "Key (32/64 byte hex string)", BCMCLI_PARM_STRING, 0),
        BCMCLI_MAKE_PARM("mask", "Mask (32/64 byte hex string)", BCMCLI_PARM_STRING, 0),
        BCMCLI_MAKE_PARM("ctx0", "Context[0]", BCMCLI_PARM_NUMBER, 0),
        BCMCLI_MAKE_PARM_DEFVAL("ctx1", "Context[1]", BCMCLI_PARM_NUMBER, 0, 0));

    BCMCLI_MAKE_CMD(debug_tcam_cli_dir, "remove", "Delete rule", _tcam_cli_delete_handler,
#ifdef RDP_TCAM_API_HAS_TCAM_PARAMETER
        BCMCLI_MAKE_PARM_ENUM_DEFVAL("tcam", "TCAM", tcam_id_enum_table, BCMCLI_PARM_FLAG_NONE, "ds"),
#endif
        BCMCLI_MAKE_PARM_RANGE("table", "TCAM table", BCMCLI_PARM_NUMBER, 0, 0, RDP_TCAM_TABLE_ID__NUM_OF - 1),
        BCMCLI_MAKE_PARM("key", "Key (32/64 byte hex string)", BCMCLI_PARM_STRING, 0),
        BCMCLI_MAKE_PARM("mask", "Mask (32/64 byte hex string)", BCMCLI_PARM_STRING, 0));

    BCMCLI_MAKE_CMD(debug_tcam_cli_dir, "find", "Find rule", _tcam_cli_find_handler,
#ifdef RDP_TCAM_API_HAS_TCAM_PARAMETER
        BCMCLI_MAKE_PARM_ENUM_DEFVAL("tcam", "TCAM", tcam_id_enum_table, BCMCLI_PARM_FLAG_NONE, "ds"),
#endif
        BCMCLI_MAKE_PARM_RANGE("table", "TCAM table", BCMCLI_PARM_NUMBER, 0, 0, RDP_TCAM_TABLE_ID__NUM_OF - 1),
        BCMCLI_MAKE_PARM("key", "Key (32/64 byte hex string)", BCMCLI_PARM_STRING, 0));

    BCMCLI_MAKE_CMD(debug_tcam_cli_dir, "print", "Print TCAM table", _tcam_cli_print_handler,
#ifdef RDP_TCAM_API_HAS_TCAM_PARAMETER
        BCMCLI_MAKE_PARM_ENUM_DEFVAL("tcam", "TCAM", tcam_id_enum_table, BCMCLI_PARM_FLAG_NONE, "ds"),
#endif
        BCMCLI_MAKE_PARM_RANGE("table", "TCAM table", BCMCLI_PARM_NUMBER, 0, 0, RDP_TCAM_TABLE_ID__NUM_OF - 1));

#ifdef RDP_TCAM_API_HAS_TCAM_PARAMETER
    BCMCLI_MAKE_CMD(debug_tcam_cli_dir, "counters", "Print TCAM counters", _tcam_cli_counters_handler,
        BCMCLI_MAKE_PARM_ENUM_DEFVAL("tcam", "TCAM", tcam_id_enum_table, BCMCLI_PARM_FLAG_NONE, "ds"));
#else
    BCMCLI_MAKE_CMD_NOPARM(debug_tcam_cli_dir, "counters", "Print TCAM counters", _tcam_cli_counters_handler);
#endif

    BCMCLI_MAKE_CMD(debug_tcam_cli_dir, "log", "Log level", _tcam_cli_debug_log,
        BCMCLI_MAKE_PARM_ENUM_DEFVAL("level", "Log level", tcam_log_level_enum_table, BCMCLI_PARM_FLAG_NONE, "debug"));

    return BCM_ERR_OK;
}    

void drv_tcam_cli_exit(bcmcli_entry *parent_dir)
{

    if (debug_tcam_cli_dir)
    {
        bcmcli_token_destroy(debug_tcam_cli_dir);
        debug_tcam_cli_dir = NULL;
    }
}

/*
 * TCAM indirect interface simulation
 */
#ifdef SIMULATION_BUILD

static inline bcmos_errno _drv_tcam_key_in_get(rdp_tcam_id tcam_id, uint8_t word_idx, uint32_t *p_value)
{
#if RDP_TCAM_VERSION == 1
    return hal_tcam_key_in_get(tcam_id, RDP_TCAM_KEY_SEG_WIDTH_WORDS - 1 - word_idx, p_value);
#else
    return BCM_ERR_NOT_SUPPORTED; /* TODO */
#endif
}

static void tcam_sim_set_done(rdp_tcam_id tcam_id)
{
    uint32_t reg_op_done = 0;
    reg_op_done = RU_FIELD_SET(tcam_id, TCAM, TCAM_INDIRECT_OP_DONE, DONE, reg_op_done, 1);
    RU_REG_WRITE(tcam_id, TCAM, TCAM_INDIRECT_OP_DONE, reg_op_done);
}

/* execute command. Nothing to do because entries are in the cache */
static void tcam_sim_execute_dummy(rdp_tcam_id tcam_id)
{
    tcam_sim_set_done(tcam_id);
}

#if RDP_TCAM_VERSION == 1
/* execute COMPARE command */
static void tcam_sim_execute_compare(rdp_tcam_id tcam_id)
{
    int entry;
    uint32_t search_key[RDP_TCAM_ENTRY_SIZE_WORDS];
    int is_match = 0;
    uint32_t reg_rslt = 0;
    int i;

    /* Read the requested key */
    for (i = 0; i < RDP_TCAM_ENTRY_SIZE_WORDS; i++)
    {
        _drv_tcam_key_in_get(tcam_id, i, &search_key[i]);
    }

    /*
     * Read TCAM tables row by row
     */
    for (entry = 0; entry < _drv_tcam_entries(tcam_id) && !is_match; entry++)
    {
        is_match = 1;
        for (i = 0; (i < RDP_TCAM_ENTRY_SIZE_WORDS) && is_match; i++)
        {
            uint32_t key, mask;
            /* Decode key0, key1 --> key, mask
             *      mask = key0 | key1
             *      key = key0
             * and check match
             *      key & mask == key & mask
             */
            mask = tcam_key_shadow[tcam_id][entry].key0[i] | tcam_key_shadow[tcam_id][entry].key1[i];
            key = tcam_key_shadow[tcam_id][entry].key0[i];
            if ((mask & key) != (mask & search_key[i]))
                is_match = 0;
        }
    }

    /* Set result */
    reg_rslt = RU_FIELD_SET(tcam_id, TCAM, INDIRECT_RSLT, MATCH, reg_rslt, is_match);
    reg_rslt = RU_FIELD_SET(tcam_id, TCAM, INDIRECT_RSLT, INDEX, reg_rslt, (entry - 1));
    RU_REG_WRITE(tcam_id, TCAM, INDIRECT_RSLT, reg_rslt);

    tcam_sim_set_done(tcam_id);
}

/* execute INVALIDATE command. Nothing to do because entries are in the cache */
static void tcam_sim_execute_invalidate(rdp_tcam_id tcam_id)
{
    tcam_sim_set_done(tcam_id);
}
#endif /* #if RDP_TCAM_VERSION == 1 */

/* Execute TCAM command */
static void tcam_sim_execute(rdp_tcam_id tcam_id)
{
    uint8_t cmd;

    /* Read command */
    hal_tcam_op_get(tcam_id, &cmd);

    /* Execute */
    switch (cmd)
    {
    case TCAM_CMD_READ:
    case TCAM_CMD_WRITE:
#if RDP_TCAM_VERSION > 1
    case TCAM_CMD_CTX_READ:
    case TCAM_CMD_CTX_WRITE:
#endif
        tcam_sim_execute_dummy(tcam_id);
        break;

#if RDP_TCAM_VERSION == 1
    case TCAM_CMD_COMPARE:
        tcam_sim_execute_compare(tcam_id);
        break;
    case TCAM_CMD_INVALIDATE:
        tcam_sim_execute_invalidate(tcam_id);
        break;
#endif

    default:
        BCMOS_TRACE_ERR("Operation %u is insane\n", cmd);
        return;
    }
}

#ifndef CONFIG_BCM_QEMU_SIM
/* Dump TCAM table for simulation */
bcmos_errno drv_tcam_mem_dump(
    bcmcli_session *session, 
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    const char *path)
{
    RDP_TCAM_DEFAULT_TCAM_ID_IF_NEEDED
    char filename[256];
    FILE *f;
    int i;

    if (path == NULL)
        return BCM_ERR_PARM;

#ifdef RDP_TCAM_API_HAS_TCAM_PARAMETER
    snprintf(filename, sizeof(filename) - 1, "%s%stcam%d", 
        path,
        (path[strlen(path)-1] != '/') ? "/" : "",
        tcam_id);
#else
    snprintf(filename, sizeof(filename) - 1, "%s%stcam", 
        path,
        (path[strlen(path)-1] != '/') ? "/" : "");
#endif

    f = fopen(filename, "w+");
    if (!f)
    {
        bcmcli_print(session, "TCAM%d Dump: Can't open file %s for writing\n", tcam_id, filename);
        return BCM_ERR_PARM;
    }

    /* Write records in binary big endian format. 
        1024 x 
           0     valid
           1-32  key0
           33-64 key1
           65-72 context
    */
    for (i = 0; i < RDP_TCAM_MAX_TABLE_SIZE; i++)
    {
        uint8_t valid = _drv_tcam_entry_is_valid(tcam_id, i);
        int j;
        int n;

        n = fwrite(&valid, 1, 1, f);
        if (n != 1)
            goto write_error;

        /* Write key0 */
        for (j = 0; j < RDP_TCAM_KEY_SEG_WIDTH_WORDS; j++)
        {
            n = fwrite(&tcam_key_shadow[tcam_id][i].key0[j], 4, 1, f);
            if (n != 4)
                goto write_error;
        }

        /* Write key1 */
        for (j = 0; j < RDP_TCAM_KEY_SEG_WIDTH_WORDS; j++)
        {
            n = fwrite(&tcam_key_shadow[tcam_id][i].key1[j], 4, 1, f);
            if (n != 4)
                goto write_error;
        }

        /* Write context */
        for (j = 0; j < RDP_TCAM_CONTEXT_SIZE_WORDS; j++)
        {
            n = fwrite(&tcam_ctx_shadow[tcam_id][i].word[j], 4, 1, f);
            if (n != 4)
                goto write_error;
        }
    }
    fclose(f);
    return 0;

write_error:
    fclose(f);
    bcmcli_print(session, "TCAM Dump: write error in record %d\n", i);
    return BCM_ERR_IO;
}
#endif
#endif /* #ifdef SIMULATION_BUILD */
