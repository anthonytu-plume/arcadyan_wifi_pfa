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
#ifndef RDP_DRV_PARSER_OLT_CPE_COMPAT__H
#define RDP_DRV_PARSER_OLT_CPE_COMPAT__H

#include <rdp_drv_olt_cpe_compat.h>

#if defined(BCM6866_A0)
#define RDP_PARSER_VERSION 1
#else
#define RDP_PARSER_VERSION 2
#endif

#ifdef BCM_SUBSYSTEM_SWITCH
/* OLT */
#include <rdd.h>
#include <bcm_dev_log.h>
#include <bcmcli.h>
#include <bcmolt_api_metadata.h>
#include <rdp_gen_class.h>

/* Parser per direction */
#define RDP_PARSER__NUM_OF              2
#define RDP_PARSER_PROFILE_NUM_OF       4

#if RDP_PARSER_VERSION == 1
#define RDP_PARSER_KEY_COMMAND_DWORDS   6  /* Number of DWORDs aavailable for key builder commands */
#else
#define RDP_PARSER_KEY_COMMAND_DWORDS   7  /* Number of DWORDs aavailable for key builder commands */
#endif

/* Master key size */
#define RDP_PARSER_KEY_SIZE             512

#define PARSER_LOG(_level, _fmt, _args...) BCM_LOG(_level, gc_log_id, _fmt, ## _args)

typedef DS_PARSER_KEY_BUILD_TABLE_STRUCT PARSER_KEY_BUILD_TABLE_STRUCT;

#else /* of #ifdef BCM_SUBSYSTEM_SWITCH */
/* CPE */
#include "rdd_runner_proj_defs.h"
#include "rdpa_types.h"

#define RDP_PARSER__NUM_OF              1
#define RDP_PARSER_PROFILE_NUM_OF       1
#define RDP_PARSER_KEY_COMMAND_DWORDS   3  /* Number of DWORDs aavailable for key builder commands */

/* Master key size */
#define RDP_PARSER_KEY_SIZE             256

#define PARSER_LOG(_level, _fmt, _args...) if (parser_log_level >= DEV_LOG_LEVEL_ ## _level) BCM_LOG(_level, parser_log_id, _fmt, ## _args)

/* Classification fields */
typedef rdpa_ic_value                   bcmolt_rdp_gen_class_fields_id;
typedef rdpa_ic_fields                  bcmolt_rdp_gen_class_field_e;

typedef rdd_vport_mask                  rdp_vport_mask;

/* Key field descriptor describes field location in the key */
typedef struct
{
    bcmolt_rdp_gen_class_fields_id field_id;
    uint8_t start_nibble; /* Start nibble index in the key area */
    uint8_t num_nibbles;  /* Field width in nibbles */
} bcmolt_rdp_gen_class_field_descr;

/* Key descriptor lists all fields and their locations.
   Note that field array is sorted by field offset
*/
typedef struct
{
    uint8_t num_fields;
    bcmolt_rdp_gen_class_field_descr fields[RDPA_IC_LAST_KEY];
} bcmolt_rdp_gen_class_key_descr;

/** Layer type */
typedef enum
{
    BCMOLT_LAYER_TYPE__BEGIN = 2,
    BCMOLT_LAYER_TYPE_LAYER_2 = 2, /**< Layer 2 */
    BCMOLT_LAYER_TYPE_LAYER_3 = 3, /**< Layer 3 */
    BCMOLT_LAYER_TYPE_LAYER_4 = 4, /**< Layer 4 */
    BCMOLT_LAYER_TYPE__NUM_OF, /**< Constant to use for sizing arrays - note that enum may have holes. */
} bcmolt_layer_type;

/** Generic classification field descriptor */
typedef struct
{
    bcmolt_layer_type layer; /**< layer (L2/L3/L4) */
    uint8_t offset; /**< Offset from the start of the layer. */
    uint8_t bit_size; /**< Size in bits. Must be a multiple of 4 <= 32. */
} bcmolt_rdp_generic_field;

#define BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_1    RDPA_IC_GENERIC_1
#define BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_2    RDPA_IC_GENERIC_2
#define BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_3    RDPA_IC_GENERIC_3
#define BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_4    RDPA_IC_GENERIC_4

#endif /* else of #ifdef BCM_SUBSYSTEM_SWITCH */

#endif
