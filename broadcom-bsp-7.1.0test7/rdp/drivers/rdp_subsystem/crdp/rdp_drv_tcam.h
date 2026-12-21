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
  rdp_drv_tcam.h
*/

#ifndef _RDP_DRV_TCAM_H
#define _RDP_DRV_TCAM_H

#include <rdp_drv_tcam_olt_cpe_compat.h>

#define RDP_TCAM_KEY_SEG_WIDTH              128
#define RDP_TCAM_KEY_SEG_WIDTH_BYTES        (RDP_TCAM_KEY_SEG_WIDTH / 8)
#define RDP_TCAM_KEY_SEG_WIDTH_WORDS        (RDP_TCAM_KEY_SEG_WIDTH_BYTES / 4)

#if RDP_TCAM_VERSION > 1
#define RDP_TCAM_CTX64_ENTRIES_IN_MEM_SEG   512
#define RDP_TCAM_CTX_SEG_WIDTH              64
#define RDP_TCAM_MASTER_KEY_SIZE            512
#define RDP_TCAM_RESULT_SIZE                256
#endif

#if defined(SIMULATION_BUILD)
#define RDP_TCAM_FEATURE_KEYS_IN_SHMEM
#endif

/* Max TCAM key size in 32 bit words and in bytes */
#define RDP_TCAM_MAX_KEY_SIZE_WORDS         (RDP_TCAM_MAX_KEY_SIZE / 32)
#define RDP_TCAM_MAX_KEY_SIZE_BYTES         (RDP_TCAM_MAX_KEY_SIZE / 8)

/* Max TCAM key+mask size in 32 bit words */
#define RDP_TCAM_MAX_KEY_MASK_SIZE_WORDS    (RDP_TCAM_MAX_KEY_SIZE_WORDS * 2)

/* Master key is the key for all tables in TCAMv2 */
#ifndef RDP_TCAM_MASTER_KEY_SIZE
#define RDP_TCAM_MASTER_KEY_SIZE            RDP_TCAM_MAX_KEY_SIZE
#endif
#define RDP_TCAM_MASTER_KEY_SIZE_BYTES      (RDP_TCAM_MASTER_KEY_SIZE / 8)
#define RDP_TCAM_MASTER_KEY_SIZE_WORDS      (RDP_TCAM_MASTER_KEY_SIZE_BYTES / 4)
#define RDP_TCAM_RESULT_SIZE_BYTES          (RDP_TCAM_RESULT_SIZE / 8)

/* Max number of TCAM entries with 256 bit key */
#define RDP_TCAM_TABLE_SIZE_256             (RDP_TCAM_TABLE_SIZE_128 / 2)

#if RDP_TCAM_MAX_KEY_SIZE > 256
/* Max number of TCAM entries with 384 bit key */
#define RDP_TCAM_TABLE_SIZE_384             (RDP_TCAM_TABLE_SIZE_128 / 3)
#endif

#if RDP_TCAM_MAX_KEY_SIZE > 384
/* Max number of TCAM entries with 256 bit key */
#define RDP_TCAM_TABLE_SIZE_512             (RDP_TCAM_TABLE_SIZE_128 / 4)
#endif

/* Max number of TCAM entries with 128 bit key */
#define RDP_TCAM_MAX_TABLE_SIZE             RDP_TCAM_TABLE_SIZE_128

/* Min number of TCAM entries in a table */
#define RDP_TCAM_MIN_TABLE_SIZE             512

/** TCAM id */
typedef enum
{
    RDP_TCAM_ID_0,     /**< TCAM 0 */
#if RDP_TCAM__NUM_OF > 1
    RDP_TCAM_ID_1,     /**< TCAM 1 */
#endif
} rdp_tcam_id;

/** TCAM table id */
typedef enum
{
    RDP_TCAM_TABLE_ID_FIRST = 0,
    RDP_TCAM_TABLE_ID_0 = RDP_TCAM_TABLE_ID_FIRST,
    RDP_TCAM_TABLE_ID_1,
    RDP_TCAM_TABLE_ID_2,
#if RDP_TCAM_VERSION > 1
    RDP_TCAM_TABLE_ID_3,
    RDP_TCAM_TABLE_ID_4,
    RDP_TCAM_TABLE_ID_5,
    RDP_TCAM_TABLE_ID_6,
    RDP_TCAM_TABLE_ID_7,
#endif
    RDP_TCAM_TABLE_ID__NUM_OF
} rdp_tcam_table_id;

/** TCAM key size (bits) */
typedef enum
{
    RDP_TCAM_KEY_SIZE_128 = 128,
    RDP_TCAM_KEY_SIZE_256 = 256,
#if RDP_TCAM_MAX_KEY_SIZE > 256
    RDP_TCAM_KEY_SIZE_384 = 384,
#if RDP_TCAM_MAX_KEY_SIZE > 384
    RDP_TCAM_KEY_SIZE_512 = 512,
#endif
#endif
} rdp_tcam_key_size;

/** TCAM context size (bits) */
typedef enum
{
    RDP_TCAM_CONTEXT_SIZE_8  = 8,
    RDP_TCAM_CONTEXT_SIZE_16 = 16,
    RDP_TCAM_CONTEXT_SIZE_32 = 32,
    RDP_TCAM_CONTEXT_SIZE_64 = 64,
    RDP_TCAM_CONTEXT_SIZE_128= 128,
} rdp_tcam_context_size;

/* TCAM rule priority. The value range is 0..RDP_TCAM_MAX_PRIORITIES-1 */
typedef uint16_t rdp_tcam_priority;

/* TCAM key / mask area */
typedef union
{
    uint8_t b[RDP_TCAM_MASTER_KEY_SIZE_BYTES];
    uint32_t w[RDP_TCAM_MASTER_KEY_SIZE_WORDS];
} rdp_tcam_key;

/** TCAM context */
typedef struct
{
    uint32_t word[RDP_TCAM_CONTEXT_SIZE_WORDS];   /**< Context words in CPU byte order */
} rdp_tcam_context;

typedef struct
{
    uint32_t key0[RDP_TCAM_KEY_SEG_WIDTH_WORDS];
    uint32_t key1[RDP_TCAM_KEY_SEG_WIDTH_WORDS];
    uint32_t valid;
} rdp_tcam_key_mask;

typedef enum
{
    RDP_TCAM_PROFILE_0,
    RDP_TCAM_PROFILE_1,
    RDP_TCAM_PROFILE_2,
    RDP_TCAM_PROFILE_3,

    RDP_TCAM_PROFILE__NUM_OF
} rdp_tcam_profile;

typedef struct
{
    uint32_t start_nibble;  /* Start nibble in the master key counting from left to right */
    uint32_t num_nibbles;   /* Number of nibbles */
} rdp_tcam_key_field;

typedef struct
{
    rdp_tcam_key_size key_size;
    rdp_tcam_context_size ctx_size;
    uint32_t table_size;    /* Must be a multiple of RDP_TCAM_MIN_TABLE_SIZE or 0==dynamic */
#if RDP_TCAM_VERSION > 1
    rdp_tcam_profile profile;
    uint32_t ctx_offset;    /* Context byte offset in the result counting from the MS byte of 64 byte result.
                               Note that if the offset is 0, 8 MS context bits must be reserved because
                               they will be overwritten by the hit vector */
    uint32_t num_key_fields;
#define RDP_TCAM_MAX_KEY_FIELDS_IN_TABLE    16
    rdp_tcam_key_field key_fields[RDP_TCAM_MAX_KEY_FIELDS_IN_TABLE];
#endif
} rdp_tcam_table_cfg;

#ifdef RDP_TCAM_API_HAS_TCAM_PARAMETER
#define RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED    rdp_tcam_id tcam_id,
#define DRV_TCAM_FUNCTION_CALL(_f, tcam_id, _table_id, args...)  _f(tcam_id, _table_id, ## args)
#else
#define RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
#define DRV_TCAM_FUNCTION_CALL(_f, _table_id, args...)  _f(_table_id, ## args)
#endif


/** Set tcam table configuration
 * \param[in]   tcam_id              TCAM id
 * \param[in]   table_id             TCAM table id
 * \param[in]   cfg                  TCAM table configuration
 * \returns: 0=0 or error < 0
 */
bcmos_errno drv_tcam_table_cfg_set(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id, 
    const rdp_tcam_table_cfg *cfg);

/** Get tcam mode
 * \param[in]   tcam_id              TCAM id
 * \param[in]   table_id             TCAM table id
 * \param[out]  cfg                  TCAM table configuration
 * \returns: 0=0 or error < 0
 */
bcmos_errno drv_tcam_table_cfg_get(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id, 
    rdp_tcam_table_cfg *cfg);

/** Get TCAM table key size
 * \param[in]   tcam_id              TCAM id
 * \param[in]   table_id             TCAM table id
 * \param[out]  key_size             Key size (bytes)
 * \returns: 0=0 or error < 0
 */
static inline bcmos_errno drv_tcam_keysize_get(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id, 
    uint32_t *key_size)
{
    rdp_tcam_table_cfg cfg;
    bcmos_errno err = drv_tcam_table_cfg_get(
#ifdef RDP_TCAM_API_HAS_TCAM_PARAMETER
        tcam_id,
#endif
        table_id, 
        &cfg);
    if (err)
        return err;
    *key_size = (uint32_t)cfg.key_size / 8;
    return BCM_ERR_OK;
}

#if RDP_TCAM_VERSION > 1
/** Calculate the required TCAM table key size
 * \param[in]   num_key_fields       Number of key fields
 * \param[in]   key_fields           Key fields array
 * \returns Key size (bytes)
 */
uint32_t drv_tcam_keysize_calc(
    uint32_t num_key_fields,
    const rdp_tcam_key_field *key_fields);
#endif

/** Get the max number of rules supported by the TCAM
 * \param[in]   tcam_id              TCAM id
 * \param[in]   table_id             TCAM table id
 * \param[out]  max_rules            Max number of rules
 * \returns: 0=0 or error < 0
 */
static inline bcmos_errno drv_tcam_max_rules_get(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id, 
    uint32_t *max_rules)
{
    rdp_tcam_table_cfg cfg;
    bcmos_errno err = drv_tcam_table_cfg_get(
#ifdef RDP_TCAM_API_HAS_TCAM_PARAMETER
        tcam_id,
#endif
        table_id, 
        &cfg);
    if (err)
        return err;
#if RDP_TCAM_VERSION == 1
    *max_rules = cfg.table_size;
#else
    *max_rules = cfg.table_size ? 
        cfg.table_size : 
        RDP_TCAM_KEY_MEM_SEGS * RDP_TCAM_KEY_ENTRIES_IN_MEM_SEG * (cfg.key_size / 128);
#endif
    return BCM_ERR_OK;
}

/** Add classification rule
 *
 * The function inserts new entry into the correct place in TCAM table(s)
 * based on the entry's priority.
 * The tables are updated safely. Firmware can perform searches while
 * the tables are being updated.
 *
 * The function must be called under lock!
 *
 * \param[in]   tcam_id              TCAM id
 * \param[in]   table_id             TCAM table id
 * \param[in]   priority             Rule priority. Lesser number means higher priority
 * \param[in]   key                  Key area
 * \param[in]   mask                 Mask area
 * \param[in]   context              Rule context
 * \returns: 0=0 or error < 0
 */
bcmos_errno drv_tcam_rule_add(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id,
    rdp_tcam_priority priority,
    const rdp_tcam_key *key,
    const rdp_tcam_key *mask,
    const rdp_tcam_context *context);

/** Update rule key, mask and context by rule id
 *
 * The function must be called under lock!
 *
 * \param[in]   tcam_id              TCAM id
 * \param[in]   table_id             TCAM table id
 * \param[in]   rule_index           Index in TCAM table
 * \param[in]   key                  Key area
 * \param[in]   mask                 Mask area
 * \param[in]   context              Rule context
 * \returns: 0=0 or error < 0
 */
bcmos_errno drv_tcam_rule_update(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id,
    uint16_t rule_index,
    const rdp_tcam_key *key,
    const rdp_tcam_key *mask,
    const rdp_tcam_context *context);

/** Modify classification context
 *
 * The function inserts new context into the correct place in TCAM table(s)
 * based on the entry's index.
 *
 * The function must be called under lock!
 *
 * \param[in]   tcam_id              TCAM id
 * \param[in]   table_id             TCAM table id
 * \param[in]   rule_index           Index in TCAM table
 * \param[in]   context              Rule context
 * \returns: 0=0 or error < 0
 */
bcmos_errno drv_tcam_rule_modify(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id,
    uint16_t rule_index,
    const rdp_tcam_context *context);

/** Delete classification rule
 *
 * The function deletes existing entry from TCAM table(s).
 * The tables are updated safely. Firmware can perform searches while
 * the tables are being updated.
 *
 * The function must be called under lock!
 *
 * \param[in]   tcam_id              TCAM id
 * \param[in]   table_id             TCAM table id
 * \param[in]   key                  Key area
 * \param[in]   mask                 Mask area
 * \returns: 0=0 or error < 0
 */
bcmos_errno drv_tcam_rule_delete(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id,
    const rdp_tcam_key *key,
    const rdp_tcam_key *mask);

/** Find classification rule
 *
 * The function must be called under lock!
 *
 * \param[in]   tcam_id              TCAM id
 * \param[in]   table_id             TCAM table id
 * \param[in]   key                  Key area
 * \param[out]  rule_priority        Priority
 * \param[out]  rule_index           Index in TCAM table
 * \param[out]  context              Rule context
 * \returns: 0=0 or error < 0
 */
bcmos_errno drv_tcam_rule_find(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id,
    const rdp_tcam_key *key,
    rdp_tcam_priority *rule_priority,
    uint16_t *rule_index,
    rdp_tcam_context *context);

/** Find TCAM rule and return index
 *
 * \param[in]   tcam_id              TCAM id
 * \param[in]   table_id             TCAM table id
 * \param[in]   key                  Key area
 * \param[in]   mask                 Mask area
 * \param[in]   rule_index           Index in TCAM table
 * \returns: 0=0 or error < 0
 */
bcmos_errno drv_tcam_rule_lkup(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id,
    const rdp_tcam_key *key,
    const rdp_tcam_key *mask,
    uint16_t *rule_index);

/** Get the number of active classification rules
 *
 * \param[in]   tcam_id              TCAM id
 * \param[in]   table_id             TCAM table id
 * \returns: number of active rules >= 0
 */
uint16_t drv_tcam_rule_num_of(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id);

#ifdef SIMULATION_BUILD
bcmos_errno drv_tcam_mem_dump(
    bcmcli_session *session, 
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    const char *pathname);
#endif

/** Build table key from the master key
 *
 * The function converts from master key to table-specific key.
 *
 * \param[in]   tcam_id              TCAM id
 * \param[in]   table_id             TCAM table id
 * \param[in]   master_key           Master key
 * \param[out]  table_key            Table key
 * \returns: 0=0 or error < 0
 */
bcmos_errno drv_tcam_key_build(
    RDP_TCAM_TCAM_ID_PARAMETER_IF_NEEDED
    rdp_tcam_table_id table_id,
    const rdp_tcam_key *master_key,
    rdp_tcam_key *table_key);

bcmos_errno drv_tcam_init(void);
bcmos_errno drv_tcam_cli_init(bcmcli_entry *parent_dir);
void drv_tcam_cli_exit(bcmcli_entry *parent_dir);

#ifdef BCM_SUBSYSTEM_SWITCH
extern bcmcli_entry *debug_cli_dir;
static inline bcmos_errno rdp_drv_tcam_debug_cli_init(void)
{
    return drv_tcam_cli_init(debug_cli_dir);
}
#endif

#endif /* _RDP_DRV_TCAM_H */

