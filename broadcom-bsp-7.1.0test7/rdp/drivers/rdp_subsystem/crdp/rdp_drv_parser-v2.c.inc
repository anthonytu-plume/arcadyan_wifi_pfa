/*
 * rdp_drv_parser-v2.c
 *
 * Parser key builder driver V2 (bcm68850, bcm68860-b0)
 * 
 * This is NOT an independent .c file. It is included from rdp_drv_parser.c
 */

#ifndef BCM_SUBSYSTEM_SWITCH
BCM_LOG_LEVEL_DECLARE_INIT(static, parser_log_level, DEV_LOG_LEVEL_INFO);
#endif

#define RDP_PARSER_ZERO_WORD                    17
#define RDP_PARSER_VPORT_GROUP_MASK_WORD        18
#define RDP_PARSER_GEN_FIELD_0_WORD             22
#define RDP_PARSER_AUX_FIELD_0_WORD             30

/* OLT */
/* Classification field descriptor array.
   The array is sorted in a way that is easy to optimize 
*/
static const rdp_parser_field parser_fields[] = {
#if defined(BCM_SUBSYSTEM_SWITCH)
    /* Lotus >= B0 */
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_SRC_PORT, 7, 0, 4},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_DST_MAC, 7, 4, 12},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_DST_PORT, 9, 0, 4},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_SRC_MAC, 9, 4, 12},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_SRC_IP, 11, 0, 8},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_DST_IP, 12, 0, 8},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_SVC_PORT_ID, RDP_PARSER_AUX_FIELD_0_WORD+1, 4, 4}, /* 64 bit aux field == EH */
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_ETHER_TYPE, 6, 0, 4},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_IP_PROTOCOL, 13, 6, 2},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_IP_TOS, 4, 2, 2},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_PORT, 16, 6, 2},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_O_PBITS_DEI, 2, 0, 1},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_O_VID, 2, 1, 3},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_I_PBITS_DEI, 2, 4, 1},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_I_VID, 2, 5, 3},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_THIRD_PBITS_DEI, 6, 4, 1},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_THIRD_VID, 6, 5, 3},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_O_TPID, 3, 2, 1},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_I_TPID, 3, 3, 1},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_TUNNEL_ID, 13, 0, 6},

    /* The following fields are configurable per profile.
       - generic fields offset and length is set by rdp_drv_parser_generic_field_cfg_set()
       - vport length is calculated by adding up non-zero bytes in vport_mask passed in 
         rdp_drv_parser_key_build_and_apply()
         BCM6866_B0_TODO: enable vport mapper
     */
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_PORT_LIST, RDP_PARSER_VPORT_GROUP_MASK_WORD, 0, 0},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_1, RDP_PARSER_GEN_FIELD_0_WORD, 0, 0},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_2, RDP_PARSER_GEN_FIELD_0_WORD + 1, 0, 0},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_3, RDP_PARSER_GEN_FIELD_0_WORD + 2, 0, 0},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_4, RDP_PARSER_GEN_FIELD_0_WORD + 3, 0, 0},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_5, RDP_PARSER_GEN_FIELD_0_WORD + 4, 0, 0},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_6, RDP_PARSER_GEN_FIELD_0_WORD + 5, 0, 0},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_7, RDP_PARSER_GEN_FIELD_0_WORD + 6, 0, 0},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_8, RDP_PARSER_GEN_FIELD_0_WORD + 7, 0, 0},
    {BCMOLT_RDP_GEN_CLASS_FIELDS_ID_NUMBER_OF_VLANS, 4, 1, 1},

#else
    /* CPE */
    {RDPA_IC_SRC_PORT, 13, 0, 4},
    {RDPA_IC_DST_PORT, 13, 4, 4},
    {RDPA_IC_ETHER_TYPE, 15, 0, 4},
    {RDPA_IC_GEM_FLOW, RDP_PARSER_AUX_FIELD_0_WORD+1, 6, 2}, /* 64 bit aux field == EH */
    {RDPA_IC_IP_PROTOCOL, 14, 5, 2},
    {RDPA_IC_OUTER_TPID, 3, 2, 1}, /* IPv6, O_TPID */
    {RDPA_IC_INNER_TPID, 3, 3, 1}, /* IPv4, I_TPID */
    {RDPA_IC_OUTER_PBIT, 2, 0, 1}, /* O_PBIT, O_DEI */
    {RDPA_IC_OUTER_VID, 2, 1, 3},
    {RDPA_IC_INNER_PBIT, 2, 4, 1}, /* I_PBIT, I_DEI */
    {RDPA_IC_INNER_VID, 2, 5, 3},
    {RDPA_IC_TOS, 4, 2, 2},
    {RDPA_IC_INGRESS_PORT, 16, 6, 2},
    {RDPA_IC_NUM_OF_VLANS, 4, 1, 1},
    {RDPA_IC_BC, 0, 1, 1},         /* MC_L3, BC, MC, DoS */
    {RDPA_IC_DST_MAC, 7, 0, 8}, /* DA_CRC */
    {RDPA_IC_GENERIC_1, RDP_PARSER_GEN_FIELD_0_WORD, 0, 0},
    {RDPA_IC_SRC_MAC, 8, 0, 8}, /* SA_CRC */
    {RDPA_IC_GENERIC_2, RDP_PARSER_GEN_FIELD_0_WORD + 1, 0, 0},
    {RDPA_IC_DST_IP, 12, 0, 8},
    {RDPA_IC_GENERIC_3, RDP_PARSER_GEN_FIELD_0_WORD + 2, 0, 0},
    {RDPA_IC_SRC_IP, 11, 0, 8},
    {RDPA_IC_GENERIC_4, RDP_PARSER_GEN_FIELD_0_WORD + 3, 0, 0},
#endif
};

/* Key set configuration descriptor */
struct rdp_parser_keyset
{
    rdp_parser_id_e parser_id;
    rdp_parser_profile_e profile_id;
    rdp_parser_keyset_e keyset_id;
    bcmolt_rdp_gen_class_field_e classification_fields;
    rdp_parser_key_size_e key_size;
    uint8_t reserved_nibbles;
    bcmos_bool assigned;
};

/* Parser profile */
struct rdp_parser_profile
{
    rdp_parser_id_e parser_id;
    rdp_parser_profile_e profile_id;
    bcmolt_rdp_generic_field gen_field[RDP_PARSER_GENERIC_FIELD__NUM_OF];
    rdp_vport_mask vport_mask;
    bcmos_bool aux_field_enable;
    uint16_t aux_field_offset;
    int8_t aux_field_extra_offset;
    bcmolt_rdp_gen_class_field_e classification_fields;
    rdp_parser_keyset_e keyset_id[RDP_PARSER_MAX_KEYSETS_PER_PROFILE];
    bcmolt_rdp_gen_class_key_descr master_key;
    uint8_t num_keysets;
    rdp_parser_cmdset cmdset;
};

/*
 * h/w definitions
 */

 typedef enum
 {
    RDP_PARSER_LAYER_2,
    RDP_PARSER_LAYER_3,
    RDP_PARSER_LAYER_4,
    RDP_PARSER_LAYER_5 /* Past L4 header */
} rdp_parser_layer;

/* Redwood, Lotus B0 */
union key_build_sram_cfg
{
    uint64_t dword;
    uint32_t word[2];
    struct 
    {
        uint64_t num_of_key_build_dwords :3;
        uint64_t aux_field_offset        :10;
        uint64_t aux_field_en            :1;
        uint64_t generic_field_7_state   :2;
        uint64_t generic_field_6_state   :2;
        uint64_t generic_field_5_state   :2;
        uint64_t generic_field_4_state   :2;
        uint64_t generic_field_3_state   :2;
        uint64_t generic_field_2_state   :2;
        uint64_t generic_field_1_state   :2;
        uint64_t generic_field_0_state   :2;
        uint64_t generic_field_7_cnt     :4;
        uint64_t generic_field_6_cnt     :4;
        uint64_t generic_field_5_cnt     :4;
        uint64_t generic_field_4_cnt     :4;
        uint64_t generic_field_3_cnt     :4;
        uint64_t generic_field_2_cnt     :4;
        uint64_t generic_field_1_cnt     :5;
        uint64_t generic_field_0_cnt     :5;
    } bits;
};

/* Key builder profile h/w configuration */
struct rdp_parser_key_build_table
{
    union key_build_sram_cfg cfg;
    uint64_t key_commands[RDP_PARSER_KEY_COMMAND_DWORDS];
};

#define RDP_PARSER_GENERIC_FIELD_OFFSET_UNIT        4

#if RDP_PARSER__NUM_OF > 1
static rdp_parser_profile parser_profiles[RDP_PARSER__NUM_OF][RDP_PARSER_PROFILE__NUM_OF];
static rdp_parser_keyset parser_keysets[RDP_PARSER__NUM_OF][RDP_PARSER_KEYSET__NUM_OF];
#else
static rdp_parser_profile parser_profiles[RDP_PARSER_PROFILE__NUM_OF];
static rdp_parser_keyset parser_keysets[RDP_PARSER_KEYSET__NUM_OF];
#endif

/* Helper functions */
static inline uint8_t _rdp_drv_parser_get_num_commands_in_profile(rdp_parser_profile *profile)
{
    return profile->cmdset.num_commands;
}

/* Init key build table for a profile */
static bcmos_errno _rdp_drv_parser_pad_profile(rdp_parser_profile *profile);

/* Profile can be modified only if there are no associated keysets with configured keys */
static bcmos_errno _rdp_drv_parser_validate_modify_profile(rdp_parser_profile *profile)
{
    int i;
    for (i = 0; i < profile->num_keysets; i++)
    {
#if RDP_PARSER__NUM_OF > 1
        rdp_parser_keyset *keyset = _rdp_drv_parser_keyset(profile->parser_id, profile->keyset_id[i]);
#else
        rdp_parser_keyset *keyset = _rdp_drv_parser_keyset(profile->keyset_id[i]);
#endif
        if (keyset->classification_fields)
        {
            PARSER_LOG(ERROR, "rdp_parser: can't modify profile %d: associated keyset %d is still configured\n", 
                profile->profile_id, profile->keyset_id[i]);
            return BCM_ERR_STATE;
        }
    }
    return BCM_ERR_OK;
}

/*
 * External interface
 */

/* High-level profile configuration */
bcmos_errno rdp_drv_parser_profile_cfg_set(
    RDP_PARSER_ID_PARM_DECL_IF_NEEDED
    rdp_parser_profile_e profile_id,
    rdp_parser_key_size_e key_size,
    uint8_t reserved_nibbles)
{
    rdp_parser_profile *profile = _rdp_drv_parser_profile(RDP_PARSER_ID_PARM_IF_NEEDED(parser_id) profile_id);

    if (profile->cmdset.num_commands)
        return BCM_ERR_ALREADY;

    _rdp_drv_parser_cmdset_clear(&profile->cmdset);
    profile->cmdset.key_size_nibbles = key_size / 4;
    profile->cmdset.reserved_nibbles = reserved_nibbles;
    _rdp_drv_parser_cfg_apply(RDP_PARSER_ID_PARM_IF_NEEDED(parser_id) profile_id);
    
    return BCM_ERR_OK;
}

/* Provision generic field structure in the parser */
bcmos_errno rdp_drv_parser_generic_field_cfg_set(
    RDP_PARSER_ID_PARM_DECL_IF_NEEDED 
    rdp_parser_profile_e profile_id,
    rdp_parser_generic_field_e field,
    const bcmolt_rdp_generic_field *gen_field)
{
    rdp_parser_profile *profile = _rdp_drv_parser_profile(RDP_PARSER_ID_PARM_IF_NEEDED(parser_id) profile_id);
    uint32_t max_offset;
    uint32_t align = RDP_PARSER_GENERIC_FIELD_OFFSET_UNIT;
    bcmos_errno err = BCM_ERR_OK;

    /* Can't change the generic field size if there are active commands */
    if (profile->cmdset.num_commands &&
        (profile->classification_fields & (1LL << (BCMOLT_RDP_GEN_CLASS_FIELDS_ID_GENERIC_FIELD_1 + field))) != 0 &&
        gen_field->bit_size != profile->gen_field[field].bit_size)
    {
        PARSER_LOG(ERROR, "rdp_parser: can't change size of active field %d\n", 1 + (field - RDP_PARSER_GENERIC_FIELD_1));
        return BCM_ERR_PARM;
    }

    /* gen field is up to 4 bytes / 8 nibbles */
    if ((gen_field->offset & (align - 1)) * 2 + gen_field->bit_size / 4 > 8)
    {
        PARSER_LOG(ERROR, "rdp_parser: generic field %d overflows 32 bit word\n", 
            1 + (field - RDP_PARSER_GENERIC_FIELD_1));
        return BCM_ERR_PARM;
    }

    /* offset is stored in units of align in a short bitfield, make sure that it is not too large */
    max_offset = field <= RDP_PARSER_GENERIC_FIELD_2 ? 32 : 16;
    if (gen_field->offset / align > max_offset)
    {
        PARSER_LOG(ERROR, "rdp_parser: generic field %d's offset %u exceeds %u\n", 
            1 + (field - RDP_PARSER_GENERIC_FIELD_1), gen_field->offset, max_offset * align);
        return BCM_ERR_PARM;
    }

    profile->gen_field[field] = *gen_field;

    /* Reapply commands if profile is active. Field locations will not change,
       but nibble offset inside the generic field might */
    if (profile->cmdset.num_commands)
    {
        err = _rdp_drv_parser_cmdset_key_cfg_set(profile, &profile->cmdset, 
            profile->classification_fields, &profile->vport_mask, &profile->master_key);
    }

    return err;
}

bcmos_errno rdp_drv_parser_generic_field_cfg_get(
    RDP_PARSER_ID_PARM_DECL_IF_NEEDED 
    rdp_parser_profile_e profile_id,
    rdp_parser_generic_field_e field,
    bcmolt_rdp_generic_field *gen_field)
{
    rdp_parser_profile *profile = _rdp_drv_parser_profile(RDP_PARSER_ID_PARM_IF_NEEDED(parser_id) profile_id);
    *gen_field = profile->gen_field[field];
    return BCM_ERR_OK;
}

/* This is the main function of the parser driver. It does the following
   - uses classification_fields bitmask, vport_mask as an input
   - builds a set of parser commands and applies it in a safe manner in the parser profile
   - builds a key_descr allowing the top level logic to build a TCAM key in the same format
   returns: 0=OK or error <0
 */
bcmos_errno rdp_drv_parser_profile_key_cfg_set(
    RDP_PARSER_ID_PARM_DECL_IF_NEEDED
    rdp_parser_profile_e profile_id,
    bcmolt_rdp_gen_class_field_e classification_fields,
    const rdp_vport_mask *vport_mask,
    bcmolt_rdp_gen_class_key_descr *key_descr)
{
    rdp_parser_profile *profile = _rdp_drv_parser_profile(RDP_PARSER_ID_PARM_IF_NEEDED(parser_id) profile_id);
    bcmos_errno err;

    err = _rdp_drv_parser_validate_modify_profile(profile);
    if (err != BCM_ERR_OK)
        return err;

    err = _rdp_drv_parser_cmdset_key_cfg_set(profile, &profile->cmdset, classification_fields, vport_mask, key_descr);
    if (err == BCM_ERR_OK)
    {
        profile->classification_fields = classification_fields;
        profile->master_key = *key_descr;
        if (vport_mask != NULL)
            profile->vport_mask = *vport_mask;
        else
            memset(&profile->vport_mask, 0, sizeof(profile->vport_mask));
    }
    return err;
}

/* Clear parser profile */
bcmos_errno rdp_drv_parser_profile_key_cfg_clear(
    RDP_PARSER_ID_PARM_DECL_IF_NEEDED
    rdp_parser_profile_e profile_id)
{
    rdp_parser_profile *profile = _rdp_drv_parser_profile(RDP_PARSER_ID_PARM_IF_NEEDED(parser_id) profile_id);
    bcmos_errno err;

    err = _rdp_drv_parser_validate_modify_profile(profile);
    if (err != BCM_ERR_OK)
        return err;
    _rdp_drv_parser_cmdset_clear(&profile->cmdset);
    _rdp_drv_parser_pad_profile(profile);
    _rdp_drv_parser_cfg_apply(RDP_PARSER_ID_PARM_IF_NEEDED(parser_id) profile_id);
    profile->classification_fields = 0;
    profile->master_key.num_fields = 0;
    memset(&profile->vport_mask, 0, sizeof(profile->vport_mask));

    return BCM_ERR_OK;
}

/* Attach keyset to profile */
bcmos_errno rdp_drv_parser_keyset_cfg_set(
    RDP_PARSER_ID_PARM_DECL_IF_NEEDED
    rdp_parser_keyset_e keyset_id,
    rdp_parser_profile_e profile_id,
    rdp_parser_key_size_e key_size,
    uint8_t reserved_nibbles)
{
    rdp_parser_profile *profile = _rdp_drv_parser_profile(RDP_PARSER_ID_PARM_IF_NEEDED(parser_id) profile_id);
    rdp_parser_keyset *keyset = _rdp_drv_parser_keyset(RDP_PARSER_ID_PARM_IF_NEEDED(parser_id) keyset_id);

    if (!keyset->assigned)
    {
        if (profile->num_keysets + 1 > RDP_PARSER_MAX_KEYSETS_PER_PROFILE)
            return BCM_ERR_TOO_MANY;
        profile->keyset_id[profile->num_keysets++] = keyset_id;
        keyset->profile_id = profile_id;
        keyset->assigned = BCMOS_TRUE;
    }
    else
    {
        if (keyset->profile_id != profile_id)
            return BCM_ERR_PARM;
    }
    keyset->key_size = key_size;
    keyset->reserved_nibbles = reserved_nibbles;
    
    return BCM_ERR_OK;
}

#ifdef BCM_SUBSYSTEM_SWITCH
/* This function copies vport_mask from profile to keyset trimming unused head and tail bytes .
   On input 'field' contains a copy of the relevant (vport_mask) field from the profile.
   The function adjusts start_nibble and num_nibbles
*/
static void _rdp_drv_parser_keyset_vport_mask_add(rdp_parser_profile *profile, const rdp_vport_mask *vport_mask,
    bcmolt_rdp_gen_class_field_descr *field)
{
    int w, b;
    bcmos_bool keyset_started = BCMOS_FALSE;
    int profile_num_bytes = 0;
    int keyset_num_bytes = 0;

    for (w = 0; w < BCM_SIZEOFARRAY(vport_mask->word); w++)
    {
        uint32_t profile_mask_word = profile->vport_mask.word[w];
        uint32_t keyset_mask_word = vport_mask->word[w];
        for (b = 0; b < sizeof(uint32_t) && profile_mask_word; b++)
        {
            uint8_t profile_mask_byte = (uint8_t)((profile_mask_word >> (24 - b*8)) & 0xff);
            uint8_t keyset_mask_byte = (uint8_t)((keyset_mask_word >> (24 - b*8)) & 0xff);
            if (!profile_mask_byte)
                continue;
            if (!keyset_mask_byte && !keyset_started)
                field->start_nibble += 2;
            if (keyset_mask_byte)
                keyset_started = BCMOS_TRUE;
            if (keyset_started)
                ++profile_num_bytes;
            if (keyset_mask_byte)
                keyset_num_bytes = profile_num_bytes;
        }
    }
    field->num_nibbles = keyset_num_bytes*2;
}
#endif

/* This function doesn't build any key for parser-v2, it just validates
   that key_set doesn't use any keys that were not defined at profile level
 */
bcmos_errno rdp_drv_parser_keyset_key_cfg_set(
    RDP_PARSER_ID_PARM_DECL_IF_NEEDED 
    rdp_parser_keyset_e keyset_id,
    bcmolt_rdp_gen_class_field_e classification_fields,
    const rdp_vport_mask *vport_mask,
    bcmolt_rdp_gen_class_key_descr *key_descr)
{
    rdp_parser_keyset *keyset = _rdp_drv_parser_keyset(RDP_PARSER_ID_PARM_IF_NEEDED(parser_id) keyset_id);
    rdp_parser_profile *profile = _rdp_drv_parser_profile(RDP_PARSER_ID_PARM_IF_NEEDED(parser_id) keyset->profile_id);
    bcmolt_rdp_gen_class_key_descr *master_key = &profile->master_key;
    int total_nibbles;
    int i;

    if ((classification_fields & ~profile->classification_fields) != 0)
    {
        PARSER_LOG(ERROR, "rdp_parser: keyset %d includes classification fields (0x%lx) that are not configured at profile level (0x%lx). \n", 
            keyset_id, (unsigned long)classification_fields, (unsigned long)profile->classification_fields);
        return BCM_ERR_PARM;
    }
    if (vport_mask != NULL)
    {
        for (i = 0; i < BCM_SIZEOFARRAY(vport_mask->word); i++)
        {
            if ((vport_mask->word[i] & ~profile->vport_mask.word[i]) != 0)
            {
                PARSER_LOG(ERROR, "rdp_parser: keyset %d vport mask[%d]=0x%08x includes ports not present in profile's vport_mask 0x%08x.\n", 
                    keyset_id, i, vport_mask->word[i], profile->vport_mask.word[i]);
                return BCM_ERR_PARM;
            }
        }
    }

    /* Create keyset key_descr and check for overflow */
    total_nibbles = 0;
    key_descr->num_fields = 0;
    for (i = 0; i < master_key->num_fields; i++)
    {
        if ((classification_fields & (1LL << master_key->fields[i].field_id)) != 0)
        {
            key_descr->fields[key_descr->num_fields] = master_key->fields[i];
#ifdef BCM_SUBSYSTEM_SWITCH
            /* Skip unneeded head and tail port_mask bytes */
            if (vport_mask != NULL && master_key->fields[i].field_id == BCMOLT_RDP_GEN_CLASS_FIELDS_ID_PORT_LIST)
            {
                _rdp_drv_parser_keyset_vport_mask_add(profile, vport_mask, &key_descr->fields[key_descr->num_fields]);
            }
#endif
            total_nibbles += key_descr->fields[key_descr->num_fields].num_nibbles;
            ++key_descr->num_fields;
        }
    }

    if ((total_nibbles + keyset->reserved_nibbles) * 4 > keyset->key_size)
        return BCM_ERR_OVERFLOW;

    keyset->classification_fields = classification_fields;

    return BCM_ERR_OK;
}

bcmos_errno rdp_drv_parser_keyset_key_cfg_clear(
    RDP_PARSER_ID_PARM_DECL_IF_NEEDED 
    rdp_parser_keyset_e keyset_id)
{
    rdp_parser_keyset *keyset = _rdp_drv_parser_keyset(RDP_PARSER_ID_PARM_IF_NEEDED(parser_id) keyset_id);
    keyset->classification_fields = 0;
    return BCM_ERR_OK;
}

/* 
 * Helper functions 
 */

/* Pad profile and make sure that cumulative command list over all keysets is not too long */
static bcmos_errno _rdp_drv_parser_pad_profile(rdp_parser_profile *profile)
{
    return _rdp_drv_parser_pad_cmdset(profile, &profile->cmdset);
}

static inline rdp_parser_layer _rdp_drv_parser_layer_to_parser_layer(bcmolt_layer_type layer)
{
    rdp_parser_layer parser_layer;
    switch(layer)
    {
        case BCMOLT_LAYER_TYPE_LAYER_2:
            parser_layer = RDP_PARSER_LAYER_2;
            break;
        case BCMOLT_LAYER_TYPE_LAYER_3:
            parser_layer = RDP_PARSER_LAYER_3;
            break;
        case BCMOLT_LAYER_TYPE_LAYER_4:
            parser_layer = RDP_PARSER_LAYER_4;
            break;
        default:
            parser_layer = RDP_PARSER_LAYER_5;
    }
    return parser_layer;
}

static void _rdp_drv_parser_create_cfg_and_cmds_table(rdp_parser_profile *profile, rdp_parser_key_build_table *key_build_table)
{
    uint8_t num_commands = profile->cmdset.num_commands;
    uint8_t key_dwords = (profile->cmdset.key_size_nibbles + 15) / 16;
    int commands_done = 0;
    int i;

    memset(key_build_table, 0, sizeof(*key_build_table));

    /* Set up configuration */
    key_build_table->cfg.bits.num_of_key_build_dwords = (key_dwords == 8) ? 0 : key_dwords ? key_dwords : 1;

    if (profile->gen_field[RDP_PARSER_GENERIC_FIELD_1].bit_size)
    {
        key_build_table->cfg.bits.generic_field_0_state = 
            _rdp_drv_parser_layer_to_parser_layer(profile->gen_field[RDP_PARSER_GENERIC_FIELD_1].layer);
        key_build_table->cfg.bits.generic_field_0_cnt = 
            profile->gen_field[RDP_PARSER_GENERIC_FIELD_1].offset / RDP_PARSER_GENERIC_FIELD_OFFSET_UNIT;
    }
    if (profile->gen_field[RDP_PARSER_GENERIC_FIELD_2].bit_size)
    {
        key_build_table->cfg.bits.generic_field_1_state =
            _rdp_drv_parser_layer_to_parser_layer(profile->gen_field[RDP_PARSER_GENERIC_FIELD_2].layer);
        key_build_table->cfg.bits.generic_field_1_cnt = 
            profile->gen_field[RDP_PARSER_GENERIC_FIELD_2].offset / RDP_PARSER_GENERIC_FIELD_OFFSET_UNIT;
    }
    if (profile->gen_field[RDP_PARSER_GENERIC_FIELD_3].bit_size)
    {
        key_build_table->cfg.bits.generic_field_2_state = 
            _rdp_drv_parser_layer_to_parser_layer(profile->gen_field[RDP_PARSER_GENERIC_FIELD_3].layer);
        key_build_table->cfg.bits.generic_field_2_cnt = 
            profile->gen_field[RDP_PARSER_GENERIC_FIELD_3].offset / RDP_PARSER_GENERIC_FIELD_OFFSET_UNIT;
    }
    if (profile->gen_field[RDP_PARSER_GENERIC_FIELD_4].bit_size)
    {
        key_build_table->cfg.bits.generic_field_3_state = 
            _rdp_drv_parser_layer_to_parser_layer(profile->gen_field[RDP_PARSER_GENERIC_FIELD_4].layer);
        key_build_table->cfg.bits.generic_field_3_cnt = 
            profile->gen_field[RDP_PARSER_GENERIC_FIELD_4].offset / RDP_PARSER_GENERIC_FIELD_OFFSET_UNIT;
    }
    if (profile->gen_field[RDP_PARSER_GENERIC_FIELD_5].bit_size)
    {
        key_build_table->cfg.bits.generic_field_4_state = 
            _rdp_drv_parser_layer_to_parser_layer(profile->gen_field[RDP_PARSER_GENERIC_FIELD_5].layer);
        key_build_table->cfg.bits.generic_field_4_cnt = 
            profile->gen_field[RDP_PARSER_GENERIC_FIELD_5].offset / RDP_PARSER_GENERIC_FIELD_OFFSET_UNIT;
    }
    if (profile->gen_field[RDP_PARSER_GENERIC_FIELD_6].bit_size)
    {
        key_build_table->cfg.bits.generic_field_5_state = 
            _rdp_drv_parser_layer_to_parser_layer(profile->gen_field[RDP_PARSER_GENERIC_FIELD_6].layer);
        key_build_table->cfg.bits.generic_field_5_cnt = 
            profile->gen_field[RDP_PARSER_GENERIC_FIELD_6].offset / RDP_PARSER_GENERIC_FIELD_OFFSET_UNIT;
    }
    if (profile->gen_field[RDP_PARSER_GENERIC_FIELD_7].bit_size)
    {
        key_build_table->cfg.bits.generic_field_6_state = 
            _rdp_drv_parser_layer_to_parser_layer(profile->gen_field[RDP_PARSER_GENERIC_FIELD_7].layer);
        key_build_table->cfg.bits.generic_field_6_cnt = 
            profile->gen_field[RDP_PARSER_GENERIC_FIELD_7].offset / RDP_PARSER_GENERIC_FIELD_OFFSET_UNIT;
    }
    if (profile->gen_field[RDP_PARSER_GENERIC_FIELD_8].bit_size)
    {
        key_build_table->cfg.bits.generic_field_7_state = 
            _rdp_drv_parser_layer_to_parser_layer(profile->gen_field[RDP_PARSER_GENERIC_FIELD_8].layer);
        key_build_table->cfg.bits.generic_field_7_cnt = 
            profile->gen_field[RDP_PARSER_GENERIC_FIELD_8].offset / RDP_PARSER_GENERIC_FIELD_OFFSET_UNIT;
    }

    if (profile->aux_field_enable)
    {
        key_build_table->cfg.bits.aux_field_en = 1;
        key_build_table->cfg.bits.aux_field_offset = profile->aux_field_offset;
    }

    /* Setup commands */
    for (i = 0; i < profile->cmdset.num_commands; i++, ++commands_done)
    {
        int dw = commands_done / RDP_PARSER_KEY_COMMANDS_IN_DWORD;
        int cmd_in_dw = commands_done % RDP_PARSER_KEY_COMMANDS_IN_DWORD;
        uint16_t cmd = 0;
        RDP_PARSER_SET_CMD_FIELD(cmd, WORD, profile->cmdset.commands[i].word);
        RDP_PARSER_SET_CMD_FIELD(cmd, START_NIBBLE, profile->cmdset.commands[i].start_nibble);
        RDP_PARSER_SET_CMD_FIELD(cmd, EXTRA_NIBBLES, profile->cmdset.commands[i].num_nibbles - 1);
        if (commands_done == num_commands - 1)
            RDP_PARSER_SET_CMD_FIELD(cmd, LAST, 1);
        RDP_PARSER_INSERT_CMD_IN_DWORD(key_build_table->key_commands[dw], cmd_in_dw, cmd);
    }
}

/* Print profile h/w configuration header */
static void _drv_parser_profile_cfg_print(bcmcli_session *session, const key_build_sram_cfg *sram_cfg)
{
    bcmcli_print(session, "Config: %08x %08x num_dw=%d aux_en=%u aux_o=0x%x\n", 
        sram_cfg->word[0], sram_cfg->word[1], sram_cfg->bits.num_of_key_build_dwords,
        sram_cfg->bits.aux_field_en, sram_cfg->bits.aux_field_offset);
    bcmcli_print(session, "Config: g0_s=%d g0_cnt=%d g1_s=%d g1_cnt=%d g2_s=%d g2_cnt=%d g3_s=%d g3_cnt=%d\n", 
        sram_cfg->bits.generic_field_0_state, sram_cfg->bits.generic_field_0_cnt,
        sram_cfg->bits.generic_field_1_state, sram_cfg->bits.generic_field_1_cnt,
        sram_cfg->bits.generic_field_2_state, sram_cfg->bits.generic_field_2_cnt,
        sram_cfg->bits.generic_field_3_state, sram_cfg->bits.generic_field_3_cnt);
#ifdef BCM_SUBSYSTEM_SWITCH
    bcmcli_print(session, "        g4_s=%d g4_cnt=%d g5_s=%d g5_cnt=%d g6_s=%d g6_cnt=%d g7_s=%d g7_cnt=%d\n", 
        sram_cfg->bits.generic_field_4_state, sram_cfg->bits.generic_field_4_cnt,
        sram_cfg->bits.generic_field_5_state, sram_cfg->bits.generic_field_5_cnt,
        sram_cfg->bits.generic_field_6_state, sram_cfg->bits.generic_field_6_cnt,
        sram_cfg->bits.generic_field_7_state, sram_cfg->bits.generic_field_7_cnt);
#endif
}
