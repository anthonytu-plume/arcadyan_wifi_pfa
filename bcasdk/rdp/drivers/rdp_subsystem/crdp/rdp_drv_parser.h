/*
 * rdp_drv_parser.h
 */

#ifndef _RDP_DRV_PARSER_H
#define _RDP_DRV_PARSER_H

#include "rdp_drv_parser_olt_cpe_compat.h"

#define RDP_PARSER_KEY_SIZE_BYTES (RDP_PARSER_KEY_SIZE / 8)

/* Parser id */
typedef enum
{
    RDP_PARSER_ID_0,
#if RDP_PARSER__NUM_OF > 1
    RDP_PARSER_ID_1,
#endif

    RDP_PARSER_ID__NUM_OF
} rdp_parser_id_e;

#if RDP_PARSER__NUM_OF > 1
#define RDP_PARSER_ID_PARM_DECL_IF_NEEDED    rdp_parser_id_e parser_id,
#define RDP_PARSER_ID_PARM_IF_NEEDED(_p)     _p,
#else
#define RDP_PARSER_ID_PARM_DECL_IF_NEEDED
#define RDP_PARSER_ID_PARM_IF_NEEDED(_p)
#endif

/* Parser h/w profile */
typedef enum
{
    RDP_PARSER_PROFILE_0,
#if RDP_PARSER_PROFILE_NUM_OF > 1
    RDP_PARSER_PROFILE_1,
    RDP_PARSER_PROFILE_2,
    RDP_PARSER_PROFILE_3,
#endif
    RDP_PARSER_PROFILE__NUM_OF
} rdp_parser_profile_e;

/* Generic fields that can be configured per h/w profile */
typedef enum
{
    RDP_PARSER_GENERIC_FIELD_1,
    RDP_PARSER_GENERIC_FIELD_2,
#if RDP_PARSER_VERSION > 1
    RDP_PARSER_GENERIC_FIELD_3,
    RDP_PARSER_GENERIC_FIELD_4,
    RDP_PARSER_GENERIC_FIELD_5,
    RDP_PARSER_GENERIC_FIELD_6,
    RDP_PARSER_GENERIC_FIELD_7,
    RDP_PARSER_GENERIC_FIELD_8,
#endif
    RDP_PARSER_GENERIC_FIELD__NUM_OF
} rdp_parser_generic_field_e;

/* Supported key sizes */
typedef enum
{
    RDP_PARSER_KEY_SIZE_128 = 128,
    RDP_PARSER_KEY_SIZE_256 = 256,
    RDP_PARSER_KEY_SIZE_384 = 384,
    RDP_PARSER_KEY_SIZE_512 = 512,
} rdp_parser_key_size_e;

/* Key set identifier.
   A single h/w profile can include multiple key sets.
   Key set is an essential part of key builder configuration for RDP_PARSER_VERSION 1,
   but only optional and auxiliary for RDP_PARSER_VERSION 2
 */
typedef enum
{
    RDP_PARSER_KEYSET_0,
    RDP_PARSER_KEYSET_1,

    RDP_PARSER_KEYSET__NUM_OF
} rdp_parser_keyset_e;

#define RDP_PARSER_MAX_KEYSETS_PER_PROFILE   2

/* High-level profile configuration
 */

/* Initialize parser driver */
bcmos_errno rdp_drv_parser_init(void);

/* Provision generic field structure in the parser */
bcmos_errno rdp_drv_parser_generic_field_cfg_set(
    RDP_PARSER_ID_PARM_DECL_IF_NEEDED
    rdp_parser_profile_e profile_id,
    rdp_parser_generic_field_e field_id,
    const bcmolt_rdp_generic_field *gen_field);

bcmos_errno rdp_drv_parser_generic_field_cfg_get(
    RDP_PARSER_ID_PARM_DECL_IF_NEEDED 
    rdp_parser_profile_e profile_id,
    rdp_parser_generic_field_e field,
    bcmolt_rdp_generic_field *gen_field);

/* Provision auxiliary field offset in the parser */
bcmos_errno rdp_drv_parser_aux_field_cfg_set(
    RDP_PARSER_ID_PARM_DECL_IF_NEEDED
    rdp_parser_profile_e profile_id,
    uint16_t offset); /* Offset from the beginning of the packet buffer */

/* Set parser profile configuration */
bcmos_errno rdp_drv_parser_profile_cfg_set(
    RDP_PARSER_ID_PARM_DECL_IF_NEEDED
    rdp_parser_profile_e profile_id,
    rdp_parser_key_size_e key_size,
    uint8_t reserved_nibbles);

/* Set key configuration for a parser profile.
   This function is supported for RDP_PARSER_VERSION 2 only
 */
bcmos_errno rdp_drv_parser_profile_key_cfg_set(
    RDP_PARSER_ID_PARM_DECL_IF_NEEDED
    rdp_parser_profile_e profile_id,
    bcmolt_rdp_gen_class_field_e classification_fields,
    const rdp_vport_mask *vport_mask,
    bcmolt_rdp_gen_class_key_descr *key_descr);

/* Clear key configuration for a parser profile.
   This function is supported for RDP_PARSER_VERSION 2 only
 */
bcmos_errno rdp_drv_parser_profile_key_cfg_clear(
    RDP_PARSER_ID_PARM_DECL_IF_NEEDED
    rdp_parser_profile_e profile_id);

/* Key set configuration
   - assignes keyset to a profile
   - key size
   Multiple keysets can be assigned to the same parser profile
 */
bcmos_errno rdp_drv_parser_keyset_cfg_set(
    RDP_PARSER_ID_PARM_DECL_IF_NEEDED
    rdp_parser_keyset_e keyset_id,
    rdp_parser_profile_e profile_id,
    rdp_parser_key_size_e key_size,
    uint8_t reserved_nibbles);

/* Set key configuration for a keyset.
   When used with RDP_PARSER_VERSION 1, this function updates parser h/w configuration
   to build the key for all keysets in the profile.
   When used with RDP_PARSER_VERSION 2, this function validates the keyset configuration
   against profile configuration and updates the key_descr outpout parameter.
 */
bcmos_errno rdp_drv_parser_keyset_key_cfg_set(
    RDP_PARSER_ID_PARM_DECL_IF_NEEDED
    rdp_parser_keyset_e keyset_id,
    bcmolt_rdp_gen_class_field_e classification_fields,
    const rdp_vport_mask *vport_mask,
    bcmolt_rdp_gen_class_key_descr *key_descr);

/* Clear key configuration fopr a keyset */
bcmos_errno rdp_drv_parser_keyset_key_cfg_clear(
    RDP_PARSER_ID_PARM_DECL_IF_NEEDED
    rdp_parser_keyset_e keyset_id);

void rdp_drv_parser_key_build_cli_init(bcmcli_entry *parent);

#endif /* _RDP_DRV_PARSER_H */

