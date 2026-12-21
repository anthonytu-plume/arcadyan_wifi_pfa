/*
 * rdp_drv_parser.c
 */
#include "rdp_drv_parser.h"

extern dev_log_id gc_log_id;
extern bcmcli_entry *debug_cli_dir;                                           /* Pointer to parent directory for CLI command: /dbg/cntr... */

/*
 * h/w definitions
 */

/* Parser key builder command format. There are up to 5 commands per DWORD */
#define RDP_PARSER_KEY_COMMANDS_IN_DWORD            5
#define RDP_PARSER_KEY_COMMAND_SIZE                 12
#define RDP_PARSER_COMMAND__NUM_OF                  (RDP_PARSER_KEY_COMMAND_DWORDS * RDP_PARSER_KEY_COMMANDS_IN_DWORD)

#define RDP_PARSER_KEY_COMMAND_WORD_SHIFT           0
#define RDP_PARSER_KEY_COMMAND_WORD_WIDTH           5
#define RDP_PARSER_KEY_COMMAND_START_NIBBLE_SHIFT   5
#define RDP_PARSER_KEY_COMMAND_START_NIBBLE_WIDTH   3
#define RDP_PARSER_KEY_COMMAND_EXTRA_NIBBLES_SHIFT  8
#define RDP_PARSER_KEY_COMMAND_EXTRA_NIBBLES_WIDTH  3 /* Number nibbles - 1 */
#define RDP_PARSER_KEY_COMMAND_LAST_SHIFT           11
#define RDP_PARSER_KEY_COMMAND_LAST_WIDTH           1

#define RDP_PARSER_SET_CMD_FIELD(_cmd, _field, _value) \
    RDP_FIELD_SET(_cmd, RDP_PARSER_KEY_COMMAND_ ## _field ## _SHIFT, \
        RDP_PARSER_KEY_COMMAND_ ## _field ## _WIDTH, (_value))
#define RDP_PARSER_GET_CMD_FIELD(_cmd, _field) \
    RDP_FIELD_GET(_cmd, RDP_PARSER_KEY_COMMAND_ ## _field ## _SHIFT, \
        RDP_PARSER_KEY_COMMAND_ ## _field ## _WIDTH)

#define RDP_PARSER_INSERT_CMD_IN_DWORD(_dw, _cmd_index, _cmd) \
    (_dw) |= (uint64_t)(_cmd) << (64 - RDP_PARSER_KEY_COMMAND_SIZE*((_cmd_index)+1))
#define RDP_PARSER_EXTRACT_CMD_FROM_DWORD(_dw, _cmd_index) \
    ((_dw) >> (64 - RDP_PARSER_KEY_COMMAND_SIZE*((_cmd_index)+1)) & 0xfff)

#define RDP_PARSER_KEY_DWORD(nibble)            ((nibble) / 16)
#define RDP_PARSER_KEY_NIBBLE_IN_DWORD(nibble)  ((nibble) % 16)

/* Classification field descriptor */
typedef struct
{
    bcmolt_rdp_gen_class_fields_id id; /* Field id */
    uint8_t word;           /* Word from the beginning of parser area or L2/L3/L4 header for generic fields */
    uint8_t start_nibble;   /* Start nibble in the word, counting from the left  */
    uint8_t num_nibbles;    /* Size in nibbles */
} rdp_parser_field;

/* Parser command */
typedef struct
{
    uint8_t word;
    uint8_t start_nibble;
    uint8_t num_nibbles;
} rdp_parser_command;

typedef struct
{
    uint8_t key_size_nibbles;
    uint8_t reserved_nibbles;
    uint8_t key_nibbles;
    uint8_t num_commands;
    rdp_parser_command commands[RDP_PARSER_COMMAND__NUM_OF];
} rdp_parser_cmdset;

#ifdef BCM_SUBSYSTEM_SWITCH
#ifdef BCM6866_B0_TODO
#define BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_MAX  BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_8
#else
#define BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_MAX  BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_2
#endif
#else
#define BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_MAX  BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_4
#endif

/* Forward declarations */
typedef struct rdp_parser_profile rdp_parser_profile;
typedef struct rdp_parser_keyset rdp_parser_keyset;
typedef union key_build_sram_cfg key_build_sram_cfg;
typedef struct rdp_parser_key_build_table rdp_parser_key_build_table;

/* Helper functions */
static bcmos_errno _rdp_drv_parser_add_field(rdp_parser_cmdset *cmdset, uint8_t start_nibble_in_key, 
    uint8_t word, uint8_t start_nibble, uint8_t num_nibbles);
static void _rdp_drv_parser_add_field_to_key_descr(bcmolt_rdp_gen_class_key_descr *key_descr,
    bcmolt_rdp_gen_class_fields_id field_id, uint8_t start_nibble, uint8_t num_nibbles);
#ifdef BCM_SUBSYSTEM_SWITCH
static bcmos_errno _rdp_drv_parser_add_vport_mask(rdp_parser_cmdset *cmdset, 
    const rdp_vport_mask *vport_mask, uint8_t *key_nibbles, bcmolt_rdp_gen_class_key_descr *key_descr);
#endif
static bcmos_errno _rdp_drv_parser_add_generic_field(rdp_parser_profile *profile, rdp_parser_cmdset *cmdset, 
    rdp_parser_generic_field_e gen_field_id, uint8_t *key_nibbles, bcmolt_rdp_gen_class_key_descr *key_descr);
static void _rdp_drv_parser_cfg_apply(RDP_PARSER_ID_PARM_DECL_IF_NEEDED rdp_parser_profile_e profile_id);
static void _rdp_drv_parser_create_cfg_and_cmds_table(rdp_parser_profile *profile, 
    rdp_parser_key_build_table *key_build_table);
static void _drv_parser_profile_cfg_print(bcmcli_session *session, const key_build_sram_cfg *sram_cfg);
static bcmos_errno _rdp_drv_check_aux_based_fields(rdp_parser_profile *profile, int extra_offset, bcmos_bool log);
static bcmos_errno _rdp_drv_adjust_aux_based_field(const rdp_parser_field *fld, rdp_parser_field *adjusted_fld, int extra_offset);
static bcmos_errno _rdp_drv_parser_cmdset_key_cfg_set(rdp_parser_profile *profile, rdp_parser_cmdset *cmdset,
    bcmolt_rdp_gen_class_field_e classification_fields, const rdp_vport_mask *vport_mask,
    bcmolt_rdp_gen_class_key_descr *key_descr);
static bcmos_errno _rdp_drv_parser_pad_cmdset(rdp_parser_profile *profile, rdp_parser_cmdset *cmdset);
static rdp_parser_profile *_rdp_drv_parser_profile(RDP_PARSER_ID_PARM_DECL_IF_NEEDED rdp_parser_profile_e profile_id);
static rdp_parser_keyset *_rdp_drv_parser_keyset(RDP_PARSER_ID_PARM_DECL_IF_NEEDED rdp_parser_keyset_e keyset_id);
static void _rdp_drv_parser_cmdset_clear(rdp_parser_cmdset *cmdset);

#if RDP_PARSER_VERSION == 1
#include "rdp_drv_parser-v1.c.inc"
#else
#include "rdp_drv_parser-v2.c.inc"
#endif

#if RDP_PARSER__NUM_OF > 1
static inline bcmolt_rdp_direction_e _rdp_drv_parser_id_to_dir(rdp_parser_id_e parser_id)
{
    return (bcmolt_rdp_direction_e)parser_id;
}
#endif

static void _rdp_drv_parser_cmdset_clear(rdp_parser_cmdset *cmdset)
{
    memset(&cmdset->commands[0], 0, sizeof(cmdset->commands));
    cmdset->num_commands = 0;
    cmdset->key_nibbles = 0;
}

static rdp_parser_profile *_rdp_drv_parser_profile(RDP_PARSER_ID_PARM_DECL_IF_NEEDED rdp_parser_profile_e profile_id)
{
    rdp_parser_profile *profile;
#if RDP_PARSER__NUM_OF > 1
    profile = &parser_profiles[parser_id][profile_id];
    profile->parser_id = parser_id;
#else
    profile = &parser_profiles[profile_id];
#endif
    profile->profile_id = profile_id;
    return profile;
}

static rdp_parser_keyset *_rdp_drv_parser_keyset(RDP_PARSER_ID_PARM_DECL_IF_NEEDED rdp_parser_keyset_e keyset_id)
{
    rdp_parser_keyset *keyset;
#if RDP_PARSER__NUM_OF > 1
    keyset = &parser_keysets[parser_id][keyset_id];
    keyset->parser_id = parser_id;
#else
    keyset = &parser_keysets[keyset_id];
#endif
    keyset->keyset_id = keyset_id;
    return keyset;
}

/*
 * External interface
 */

/* Initialize parser driver */
bcmos_errno rdp_drv_parser_init(void)
{
    int profile_id;
    int parser_id;
    for (parser_id = 0; parser_id < RDP_PARSER__NUM_OF; parser_id++)
    {
        for (profile_id = 0; profile_id < RDP_PARSER_PROFILE__NUM_OF; profile_id++)
        {
            _rdp_drv_parser_cfg_apply(RDP_PARSER_ID_PARM_IF_NEEDED(parser_id) profile_id);
        }
    }
    return BCM_ERR_OK;
}

/* Provision auxiliary field offset in the parser */
bcmos_errno rdp_drv_parser_aux_field_cfg_set(
    RDP_PARSER_ID_PARM_DECL_IF_NEEDED
    rdp_parser_profile_e profile_id,
    uint16_t offset)     /* Offset from the beginning of the packet buffer */
{
    rdp_parser_profile *profile = _rdp_drv_parser_profile(RDP_PARSER_ID_PARM_IF_NEEDED(parser_id)  profile_id);
    int extra_offset;
    bcmos_errno err;

    if (_rdp_drv_parser_get_num_commands_in_profile(profile) > 0)
    {
        PARSER_LOG(ERROR, "rdp_parser: aux field reconfiguration of active profile is not allowed\n");
        return BCM_ERR_STATE;
    }

    /* Offset must be aligned to 64 bits. Align it if it isn't and recalculate field offsets.
       Try aligning down first and then up */
    extra_offset = (int)(offset & ~7) - (int)offset;
    if (extra_offset)
    {
        err = _rdp_drv_check_aux_based_fields(profile, extra_offset, BCMOS_FALSE);
        if (err)
        {
            /* Try aligning up */
            extra_offset = (int)((offset + 7) & ~7) - (int)offset;
            err = _rdp_drv_check_aux_based_fields(profile, extra_offset, BCMOS_TRUE);
            if (err)
                return err; /* already logged */
        }
    }
    profile->aux_field_extra_offset = extra_offset;
    profile->aux_field_offset = offset;
    profile->aux_field_enable = BCMOS_TRUE;
    return BCM_ERR_OK;
}

/* 
 * Helper functions 
 */

/* The function returns true if the field is generic */
static bcmos_bool _drv_rdp_parser_is_generic_field(bcmolt_rdp_gen_class_fields_id field_id)
{
    return field_id >= BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_1 &&
        field_id <= BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_MAX;
}

/* This is the main function of the parser driver. It does the following
   - uses classification_fields bitmask, vport_mask as an input
   - builds a set of parser commands and applies it in a safe manner in the parser profile
   - builds a key_descr allowing the top level logic to build a TCAM key in the same format
   returns: 0=OK or error <0
 */
static bcmos_errno _rdp_drv_parser_cmdset_key_cfg_set(
    rdp_parser_profile *profile, 
    rdp_parser_cmdset *cmdset,
    bcmolt_rdp_gen_class_field_e classification_fields,
    const rdp_vport_mask *vport_mask,
    bcmolt_rdp_gen_class_key_descr *key_descr)
{
    const rdp_parser_field *fld;
    rdp_parser_field adjusted_fld;
    bcmos_errno err = BCM_ERR_OK;
    uint8_t key_nibbles = 0;
    int i;

    /* Make sure that cmdset is initialized */
    if (!cmdset->key_size_nibbles)
        return BCM_ERR_STATE;

    /* Start from scratch. We'll consider support updates later */
    _rdp_drv_parser_cmdset_clear(cmdset);
    memset(key_descr, 0, sizeof(*key_descr));

    /* Go from longer to shorter fields and add to the key if present in the key mask.
       Stop at vport_mask because it and the following fields require special handling */
    for (i = 0; i < BCM_SIZEOFARRAY(parser_fields) && err == BCM_ERR_OK; i++)
    {
        fld = &parser_fields[i];

        if ((classification_fields & (1LL << fld->id)) != 0)
        {
            if (_drv_rdp_parser_is_generic_field(fld->id))
            {
                err = _rdp_drv_parser_add_generic_field(profile, cmdset,
                    (rdp_parser_generic_field_e)(fld->id - BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_1),
                    &key_nibbles, key_descr);
            }
#ifdef BCM_SUBSYSTEM_SWITCH
            else if (fld->id == BCMOLT_RDP_GEN_CLASS_FIELDS_ID_PORT_LIST)
            {
                err = _rdp_drv_parser_add_vport_mask(cmdset, vport_mask, &key_nibbles, key_descr);
            }
#endif
            else
            {
                if ((fld->word == RDP_PARSER_AUX_FIELD_0_WORD || fld->word == RDP_PARSER_AUX_FIELD_0_WORD + 1) &&
                    profile->aux_field_extra_offset)
                {
                    _rdp_drv_adjust_aux_based_field(fld, &adjusted_fld, profile->aux_field_extra_offset);
                    fld = &adjusted_fld;
                }
                err = _rdp_drv_parser_add_field(cmdset, key_nibbles, fld->word, fld->start_nibble, fld->num_nibbles);

                /* Update rdp_gen_class field descriptor so that it can build TCAM key & mask */
                _rdp_drv_parser_add_field_to_key_descr(key_descr, fld->id, key_nibbles, fld->num_nibbles);

                key_nibbles += fld->num_nibbles;
            }
            if (key_nibbles > cmdset->key_size_nibbles - cmdset->reserved_nibbles)
            {
                err = BCM_ERR_OVERFLOW;
            }
        }
    }

    cmdset->key_nibbles = key_nibbles;

    /* Pad keyset and make sure that cumulative command list over all keysets is not too long */
    err = err ? err : _rdp_drv_parser_pad_cmdset(profile, cmdset);

    if (err != BCM_ERR_OK)
        return err;

    /* Finally apply parser profile */
    _rdp_drv_parser_cfg_apply(RDP_PARSER_ID_PARM_IF_NEEDED(profile->parser_id) profile->profile_id);

    return BCM_ERR_OK;
}

/* Add a field to the key */
static bcmos_errno _rdp_drv_parser_add_field(rdp_parser_cmdset *cmdset, uint8_t start_nibble_in_key, 
    uint8_t word, uint8_t start_nibble, uint8_t num_nibbles)
{
    rdp_parser_command *prev_command = cmdset->num_commands ? &cmdset->commands[cmdset->num_commands-1] : NULL;
    uint8_t spill_over_nibbles = 0;
    uint8_t spill_start_nibble;
    uint8_t spill_word;
    rdp_parser_command *command;
    bcmos_errno err = BCM_ERR_OK;

    if (cmdset->num_commands == RDP_PARSER_COMMAND__NUM_OF)
    {
        BCM_LOG(ERROR, gc_log_id, "rdp_parser: command table overflow\n");
        return BCM_ERR_OVERFLOW;
    }

    /* Merge with the previous command if possible. 
       - If start of *this commend immediately follows the previous command
       - *this command outputs to the same dword
       If true, step back and extend the previous command.
    */
    if (prev_command != NULL            && 
        prev_command->num_nibbles < 8   &&
        prev_command->word == word      &&
        (word == RDP_PARSER_ZERO_WORD || (prev_command->start_nibble + prev_command->num_nibbles) == start_nibble) &&
        (RDP_PARSER_KEY_DWORD(start_nibble_in_key - prev_command->num_nibbles) == RDP_PARSER_KEY_DWORD(start_nibble_in_key)))
    {
        --cmdset->num_commands;
        return _rdp_drv_parser_add_field(cmdset, start_nibble_in_key - prev_command->num_nibbles, 
            word, prev_command->start_nibble, prev_command->num_nibbles+num_nibbles);
    }

    /* Always start from 0 nibble in the ZERO word to utilize the entire word */
    if (word == RDP_PARSER_ZERO_WORD)
        start_nibble = 0;

    /* We need to split command if either of the 2 conditions is true:
       - crossing 32 bit boundary at the source. In this case need to move to a new word
       - crossing 64 bit boundary at destination (key)
    */
    if (start_nibble + num_nibbles > 8 ||
        RDP_PARSER_KEY_NIBBLE_IN_DWORD(start_nibble_in_key) + num_nibbles > 16)
    {
        int16_t left_in_src_word = 8 - start_nibble;
        int16_t left_in_dst_dword = 16 - RDP_PARSER_KEY_NIBBLE_IN_DWORD(start_nibble_in_key);
        int16_t spill_src = (int16_t)num_nibbles - left_in_src_word;
        int16_t spill_dst = (int16_t)num_nibbles - left_in_dst_dword;

        if (spill_src > 0 && (spill_dst == 0 || left_in_src_word <= left_in_dst_dword))
        {
            spill_over_nibbles = spill_src;
            spill_word = (word == RDP_PARSER_ZERO_WORD) ? word : word + 1;
            spill_start_nibble = 0;
        
        }
        else
        {
            spill_over_nibbles = spill_dst;
            spill_word = word;
            spill_start_nibble = start_nibble + num_nibbles - spill_over_nibbles;
        }
        num_nibbles -= spill_over_nibbles;
    }
    
    /* Add a new command */
    command = &cmdset->commands[cmdset->num_commands];
    command->word = word;
    command->start_nibble = start_nibble;
    command->num_nibbles = num_nibbles;

    ++cmdset->num_commands;

    /* Add command for spill-over nibbles if any */
    if (spill_over_nibbles)
    {
        err = _rdp_drv_parser_add_field(cmdset, start_nibble_in_key+num_nibbles, 
            spill_word, spill_start_nibble, spill_over_nibbles);
    }

    return err;
}

/* Adjust aux-based field by an extra offset */
static bcmos_errno _rdp_drv_adjust_aux_based_field(const rdp_parser_field *fld, rdp_parser_field *adjusted_fld, int extra_offset)
{
    int start_nibble;
    uint8_t word;

    *adjusted_fld = *fld;
    start_nibble = (int)fld->start_nibble;
    word = fld->word;

    if (word == RDP_PARSER_AUX_FIELD_0_WORD + 1)
        start_nibble += 8;
    start_nibble -= extra_offset*2;
    if (start_nibble < 0)
        return BCM_ERR_PARM;
    if (start_nibble + fld->num_nibbles > 16)
        return BCM_ERR_PARM;
    if (start_nibble >= 8)
    {
        word = RDP_PARSER_AUX_FIELD_0_WORD + 1;
        start_nibble -= 8;
    }
    else
    {
        word = RDP_PARSER_AUX_FIELD_0_WORD;
    }
    if (start_nibble + adjusted_fld->num_nibbles > 8)
        return BCM_ERR_PARM;

    adjusted_fld->word = word;
    adjusted_fld->start_nibble = start_nibble;

    return BCM_ERR_OK;
}

/* Make sure that all aux-based fields are reachable after re-alignment */
static bcmos_errno _rdp_drv_check_aux_based_fields(rdp_parser_profile *profile, int extra_offset, bcmos_bool log)
{
    const rdp_parser_field *fld;
    rdp_parser_field adjusted_fld;
    bcmos_errno err = BCM_ERR_OK;
    int i;

    for (i = 0; i < BCM_SIZEOFARRAY(parser_fields) && err == BCM_ERR_OK; i++)
    {
        fld = &parser_fields[i];
        if (fld->word == RDP_PARSER_AUX_FIELD_0_WORD || fld->word == RDP_PARSER_AUX_FIELD_0_WORD + 1)
        {
            err = _rdp_drv_adjust_aux_based_field(fld, &adjusted_fld, extra_offset);
            if (err != BCM_ERR_OK)
            {
                if (log)
                    PARSER_LOG(ERROR, "rdp_parser: profile[%d], aux-based field %d is not reachable.\n", profile->profile_id, fld->id);
                break;
            }
            PARSER_LOG(INFO, "rdp_parser: profile[%d], aux-based field %d adjusted by %d bytes. w:%u sn:%u nn:%u.\n", 
                profile->profile_id, adjusted_fld.id, extra_offset, adjusted_fld.word, adjusted_fld.start_nibble, adjusted_fld.num_nibbles);
        }
    }
    return err;
}

/* Add field to the key descriptor that is used by rdp_gen_class to build a tcam_key */
static void _rdp_drv_parser_add_field_to_key_descr(bcmolt_rdp_gen_class_key_descr *key_descr,
    bcmolt_rdp_gen_class_fields_id field_id, uint8_t start_nibble, uint8_t num_nibbles)
{
    bcmolt_rdp_gen_class_field_descr *gen_class_fld = &key_descr->fields[key_descr->num_fields];
    gen_class_fld->field_id = field_id;
    gen_class_fld->start_nibble = start_nibble;
    gen_class_fld->num_nibbles = num_nibbles;
    ++key_descr->num_fields;
}

#ifdef BCM_SUBSYSTEM_SWITCH
/* Add vport_mask. only bytes != 0 are added to the key.
   Port mask is organized as following:
   - physical NNI & VNNI ports are mapped to bits 0-31: (1 << vport_id)
   - physical PON ports are mapped to bits 0-31: (1 << (vport_id - BCMOLT_VPORT_ID_E_PON0))
   - special ports (protection, etc) are mapped to bits 32-61: 1LL << 32 + (vport_id - BCMOLT_VPORT_ID_E_SPECIAL_START)
*/
static bcmos_errno _rdp_drv_parser_add_vport_mask(rdp_parser_cmdset *cmdset, 
    const rdp_vport_mask *vport_mask, uint8_t *key_nibbles, bcmolt_rdp_gen_class_key_descr *key_descr)
{
    uint8_t num_nibbles = 0;
    uint32_t start_nibble_in_key = *key_nibbles;
    bcmos_errno err = BCM_ERR_OK;
    int w;

    /* Paranoya */
    if (!vport_mask)
        return BCM_ERR_INTERNAL;

    /* Add vport_mask bytes != 0 */
    for (w = 0; w < BCM_SIZEOFARRAY(vport_mask->word) && err == BCM_ERR_OK; w++)
    {
        uint32_t port_mask_word = vport_mask->word[w];
        int i;
        for (i = 0; i < sizeof(uint32_t) && port_mask_word && err == BCM_ERR_OK; i++)
        {
            uint8_t port_mask_byte = (uint8_t)((port_mask_word >> (24 - i*8)) & 0xff);
            if (port_mask_byte)
            {
                err = _rdp_drv_parser_add_field(cmdset, start_nibble_in_key, 
                    RDP_PARSER_VPORT_GROUP_MASK_WORD + w, (i % 4) * 2, 2);
                num_nibbles += 2;
                start_nibble_in_key += 2;
            }
            port_mask_word &= ~(port_mask_byte << (24 - i*8));
        }
    }

    /* Update rdp_gen_class field descriptor so that it can build TCAM key & mask */
    _rdp_drv_parser_add_field_to_key_descr(key_descr, BCMOLT_RDP_GEN_CLASS_FIELDS_ID_PORT_LIST,
        *key_nibbles, num_nibbles);

    *key_nibbles += num_nibbles;

    return err;
}
#endif

static bcmos_errno _rdp_drv_parser_add_generic_field(rdp_parser_profile *profile, rdp_parser_cmdset *cmdset,
    rdp_parser_generic_field_e gen_field_id, uint8_t *key_nibbles, bcmolt_rdp_gen_class_key_descr *key_descr)
{
    const bcmolt_rdp_generic_field *gen_field = &profile->gen_field[gen_field_id];
    uint8_t start_nibble;
    uint8_t num_nibbles;
    uint32_t align;
    bcmos_errno err;

    if (!gen_field->bit_size)
    {
        BCM_LOG(ERROR, gc_log_id, "rdp_parser: profile%d: couldn't add generic_field%d which is not configured.\n",
            profile->profile_id, gen_field_id);
        return BCM_ERR_PARM;
    }

#if RDP_PARSER_VERSION == 1
    align = (gen_field->layer == BCMOLT_LAYER_TYPE_LAYER_2) ? 2 : 4;
#else
    align = RDP_PARSER_GENERIC_FIELD_OFFSET_UNIT;
#endif
    start_nibble = (gen_field->offset & (align - 1)) * 2;
    num_nibbles = gen_field->bit_size / 4;

    err = _rdp_drv_parser_add_field(cmdset, *key_nibbles, 
        RDP_PARSER_GEN_FIELD_0_WORD + gen_field_id, start_nibble, num_nibbles);
    if (err != BCM_ERR_OK)
        return err;
    _rdp_drv_parser_add_field_to_key_descr(key_descr, 
        BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_1 + gen_field_id, 
        *key_nibbles, num_nibbles);
    *key_nibbles += num_nibbles;
    return BCM_ERR_OK;
}

/* Calculate the total number of commands in the h/w profile */
static bcmos_errno _rdp_drv_parser_check_num_commands_in_profile(rdp_parser_profile *profile)
{
    uint8_t num_commands = _rdp_drv_parser_get_num_commands_in_profile(profile);
    if (num_commands > RDP_PARSER_COMMAND__NUM_OF)
    {
        BCM_LOG(ERROR, gc_log_id, "rdp_parser: %sprofile command table overflow.\n",
#if RDP_PARSER__NUM_OF > 1
            (_rdp_drv_parser_id_to_dir(profile->parser_id) == BCMOLT_RDP_DIRECTION_E_DS) ? "ds" : "us");
#else
            "");
#endif
        return BCM_ERR_OVERFLOW;
    }
    return BCM_ERR_OK;
}

/* Pad command set and make sure that cumulative command list over is not too long */
static bcmos_errno _rdp_drv_parser_pad_cmdset(rdp_parser_profile *profile, rdp_parser_cmdset *cmdset)
{
    int remaining_nibbles = cmdset->key_size_nibbles - cmdset->key_nibbles;
    bcmos_errno err = BCM_ERR_OK;

    if (remaining_nibbles <= 0)
        return BCM_ERR_OK;

    while (remaining_nibbles > 0 && err == BCM_ERR_OK)
    {
        int pad_nibbles = (remaining_nibbles > 8) ? 8 : remaining_nibbles;
        err = _rdp_drv_parser_add_field(cmdset, cmdset->key_nibbles, RDP_PARSER_ZERO_WORD,
            0, pad_nibbles);
        cmdset->key_nibbles += pad_nibbles;
        remaining_nibbles -= pad_nibbles;
    }
    err = err ? err : _rdp_drv_parser_check_num_commands_in_profile(profile);
    return err;
}

static void _rdp_drv_parser_cfg_apply(RDP_PARSER_ID_PARM_DECL_IF_NEEDED rdp_parser_profile_e profile_id)
{
    rdp_parser_profile *profile = _rdp_drv_parser_profile(RDP_PARSER_ID_PARM_IF_NEEDED(parser_id)  profile_id);
    uint32_t *key_build_table_addr;
    rdp_parser_key_build_table key_build_table;
    int i;

    _rdp_drv_parser_create_cfg_and_cmds_table(profile, &key_build_table);

#if RDP_PARSER__NUM_OF > 1
    key_build_table_addr = ((bcmolt_rdp_direction_e)parser_id == BCMOLT_RDP_DIRECTION_E_US) ?
        RDD_US_PARSER_KEY_BUILD_TABLE_ADDRESS_ARR : RDD_DS_PARSER_KEY_BUILD_TABLE_ADDRESS_ARR;
#else
    key_build_table_addr = RDD_PARSER_KEY_BUILD_TABLE_ADDRESS_ARR;
#endif
    /* Copy commands first then configuration */
    for (i = 0; i < RDP_PARSER_KEY_COMMAND_DWORDS; i++)
    {
        RDD_PARSER_KEY_BUILD_ENTRY_KEY_CMDS_WRITE_G(key_build_table.key_commands[i] >> 32, 
            key_build_table_addr, profile_id, i*2);
        RDD_PARSER_KEY_BUILD_ENTRY_KEY_CMDS_WRITE_G(key_build_table.key_commands[i] & 0xffffffff, 
            key_build_table_addr, profile_id, i*2+1);
    }
    /* sram_cfg is word-swapped */
    RDD_PARSER_KEY_BUILD_ENTRY_CONFIG_WRITE_G(key_build_table.cfg.word[1], 
        key_build_table_addr, profile_id, 0);
    RDD_PARSER_KEY_BUILD_ENTRY_CONFIG_WRITE_G(key_build_table.cfg.word[0], 
        key_build_table_addr, profile_id, 1);
}

/* Dump key builder profile */
static bcmos_errno _drv_parser_dkbp_cli_handler(bcmcli_session *session, const bcmcli_cmd_parm parm[], uint16_t n_parms)
{
#if RDP_PARSER__NUM_OF > 1
    bcmolt_rdp_direction_e dir = (bcmolt_rdp_direction_e)parm[0].value.number;
#endif
    rdp_parser_profile_e profile_id = (rdp_parser_profile_e)bcmcli_parm_get(session, "profile")->value.number;

    uint32_t *key_build_table_addr;
    PARSER_KEY_BUILD_ENTRY_STRUCT *profile_entry = NULL;
    int core;
    uint32_t v1, v2;
    key_build_sram_cfg sram_cfg;
    uint16_t key_nibble = 0;
    bcmos_bool last_command=BCMOS_FALSE;
    int i;

#if RDP_PARSER__NUM_OF > 1
    key_build_table_addr = dir == BCMOLT_RDP_DIRECTION_E_US ?
        RDD_US_PARSER_KEY_BUILD_TABLE_ADDRESS_ARR : RDD_DS_PARSER_KEY_BUILD_TABLE_ADDRESS_ARR;
#else
    key_build_table_addr = RDD_PARSER_KEY_BUILD_TABLE_ADDRESS_ARR;
#endif

    /* Find any core for which table address is valid */
    for (core=0; profile_entry == NULL; core++)
    {
        if (key_build_table_addr[core] != INVALID_TABLE_ADDRESS)
        {
            /* DS and US structures are the same */
            PARSER_KEY_BUILD_TABLE_STRUCT *table = 
                (PARSER_KEY_BUILD_TABLE_STRUCT *)DEVICE_ADDRESS(rdp_runner_core_addr[core] + key_build_table_addr[core]);
#if RDP_PARSER_PROFILE_NUM_OF > 1
            profile_entry = &table->entry[profile_id];
#else
            profile_entry = &table->entry;
#endif
            break;
        }
    }

    bcmcli_print(session, "%sProfile %d: address 0x%04x at cores %d..\n",
#if RDP_PARSER__NUM_OF > 1
        dir == BCMOLT_RDP_DIRECTION_E_US ? "US " : "DS ",
#else
        "",
#endif
        profile_id,
        key_build_table_addr[core], core);

    RDD_PARSER_KEY_BUILD_ENTRY_CONFIG_READ(v1, profile_entry, 0);
    RDD_PARSER_KEY_BUILD_ENTRY_CONFIG_READ(v2, profile_entry, 1);
    /* sram_cfg is word-swapped */
    sram_cfg.word[0] = v2;
    sram_cfg.word[1] = v1;
    _drv_parser_profile_cfg_print(session, &sram_cfg);

    bcmcli_print(session, "Commands\n");
    for (i = 0; i < RDP_PARSER_KEY_COMMAND_DWORDS && !last_command; i++)
    {
        int cmd_idx;

        RDD_PARSER_KEY_BUILD_ENTRY_KEY_CMDS_READ(v1, profile_entry, i*2);
        RDD_PARSER_KEY_BUILD_ENTRY_KEY_CMDS_READ(v2, profile_entry, i*2 + 1);
        bcmcli_print(session, "    %08x %08x", v1, v2);
        for (cmd_idx=0; cmd_idx<5 && !last_command; cmd_idx++)
        {
            uint64_t dw = (uint64_t)v1 << 32 | (uint64_t)v2;
            uint16_t cmd = RDP_PARSER_EXTRACT_CMD_FROM_DWORD(dw, cmd_idx);
            last_command = RDP_PARSER_GET_CMD_FIELD(cmd, LAST);
            bcmcli_print(session, " 0x%03x={w=%-.2d sn=%1d nn=%1d -> %.2u%s}",
                cmd,
                RDP_PARSER_GET_CMD_FIELD(cmd, WORD),
                RDP_PARSER_GET_CMD_FIELD(cmd, START_NIBBLE),
                RDP_PARSER_GET_CMD_FIELD(cmd, EXTRA_NIBBLES) + 1,
                key_nibble,
                last_command ? ": LAST" : "");
            key_nibble += RDP_PARSER_GET_CMD_FIELD(cmd, EXTRA_NIBBLES) + 1;
        }
        bcmcli_print(session, "\n");
    }

    return BCM_ERR_OK;
}

/* CLI init */
void rdp_drv_parser_key_build_cli_init(bcmcli_entry *parent)
{
    bcmcli_entry *kb_dir;
#if RDP_PARSER__NUM_OF > 1
    static bcmcli_enum_val rdd_dir_enum_table[] = {
        { .name = "us", .val = BCMOLT_RDP_DIRECTION_E_US },
        { .name = "ds", .val = BCMOLT_RDP_DIRECTION_E_DS },
        BCMCLI_ENUM_LAST
    };
#endif

    kb_dir = bcmcli_dir_find(parent, "key_builder");
    if (!kb_dir)
    {
        kb_dir = bcmcli_dir_add(parent, "key_builder", "TCAM Key Builder", NULL);
    }
    
    BCMCLI_MAKE_CMD(kb_dir, "dkbp", "Dump parser key build profile", _drv_parser_dkbp_cli_handler,
#if RDP_PARSER__NUM_OF > 1
        BCMCLI_MAKE_PARM_ENUM("dir", "Direction", rdd_dir_enum_table, 0),
#endif
        BCMCLI_MAKE_PARM_RANGE("profile", "Profile index", BCMCLI_PARM_NUMBER, 0, 0, 3));
}
