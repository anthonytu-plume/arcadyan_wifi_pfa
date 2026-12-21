/*
   Copyright (c) 2026 Broadcom Corporation
   All Rights Reserved

    <:label-BRCM:2026:DUAL/GPL:standard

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

#include "drivers_xxv_onu_ag.h"
#include "drv_wan50_pfb_if_tx_wan50_if_tx_config_ag.h"
bdmf_error_t ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_mac_type_set(uint8_t mac_type)
{
    uint32_t reg_wan_pfb_if_tx_config_mac_type=0;

#ifdef VALIDATE_PARMS
    if((mac_type >= _2BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_wan_pfb_if_tx_config_mac_type = RU_FIELD_SET(0, WAN50_IF_TX_CONFIG, WAN_PFB_IF_TX_CONFIG_MAC_TYPE, MAC_TYPE, reg_wan_pfb_if_tx_config_mac_type, mac_type);

    RU_REG_WRITE(0, WAN50_IF_TX_CONFIG, WAN_PFB_IF_TX_CONFIG_MAC_TYPE, reg_wan_pfb_if_tx_config_mac_type);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_mac_type_get(uint8_t *mac_type)
{
    uint32_t reg_wan_pfb_if_tx_config_mac_type=0;

#ifdef VALIDATE_PARMS
    if(!mac_type)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN50_IF_TX_CONFIG, WAN_PFB_IF_TX_CONFIG_MAC_TYPE, reg_wan_pfb_if_tx_config_mac_type);

    *mac_type = RU_FIELD_GET(0, WAN50_IF_TX_CONFIG, WAN_PFB_IF_TX_CONFIG_MAC_TYPE, MAC_TYPE, reg_wan_pfb_if_tx_config_mac_type);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_gencfg_set(bdmf_boolean disqinbrst)
{
    uint32_t reg_wan_pfb_if_tx_config_gencfg=0;

#ifdef VALIDATE_PARMS
    if((disqinbrst >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_wan_pfb_if_tx_config_gencfg = RU_FIELD_SET(0, WAN50_IF_TX_CONFIG, WAN_PFB_IF_TX_CONFIG_GENCFG, DISQINBRST, reg_wan_pfb_if_tx_config_gencfg, disqinbrst);

    RU_REG_WRITE(0, WAN50_IF_TX_CONFIG, WAN_PFB_IF_TX_CONFIG_GENCFG, reg_wan_pfb_if_tx_config_gencfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_gencfg_get(bdmf_boolean *disqinbrst)
{
    uint32_t reg_wan_pfb_if_tx_config_gencfg=0;

#ifdef VALIDATE_PARMS
    if(!disqinbrst)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN50_IF_TX_CONFIG, WAN_PFB_IF_TX_CONFIG_GENCFG, reg_wan_pfb_if_tx_config_gencfg);

    *disqinbrst = RU_FIELD_GET(0, WAN50_IF_TX_CONFIG, WAN_PFB_IF_TX_CONFIG_GENCFG, DISQINBRST, reg_wan_pfb_if_tx_config_gencfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_wrr_set(uint32_t weight)
{
    uint32_t reg_wan_pfb_if_tx_config_wrr=0;

#ifdef VALIDATE_PARMS
#endif

    reg_wan_pfb_if_tx_config_wrr = RU_FIELD_SET(0, WAN50_IF_TX_CONFIG, WAN_PFB_IF_TX_CONFIG_WRR, WEIGHT, reg_wan_pfb_if_tx_config_wrr, weight);

    RU_REG_WRITE(0, WAN50_IF_TX_CONFIG, WAN_PFB_IF_TX_CONFIG_WRR, reg_wan_pfb_if_tx_config_wrr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_wrr_get(uint32_t *weight)
{
    uint32_t reg_wan_pfb_if_tx_config_wrr=0;

#ifdef VALIDATE_PARMS
    if(!weight)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN50_IF_TX_CONFIG, WAN_PFB_IF_TX_CONFIG_WRR, reg_wan_pfb_if_tx_config_wrr);

    *weight = RU_FIELD_GET(0, WAN50_IF_TX_CONFIG, WAN_PFB_IF_TX_CONFIG_WRR, WEIGHT, reg_wan_pfb_if_tx_config_wrr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_emptythr_set(uint8_t thr)
{
    uint32_t reg_wan_pfb_if_tx_config_emptythr=0;

#ifdef VALIDATE_PARMS
    if((thr >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_wan_pfb_if_tx_config_emptythr = RU_FIELD_SET(0, WAN50_IF_TX_CONFIG, WAN_PFB_IF_TX_CONFIG_EMPTYTHR, THR, reg_wan_pfb_if_tx_config_emptythr, thr);

    RU_REG_WRITE(0, WAN50_IF_TX_CONFIG, WAN_PFB_IF_TX_CONFIG_EMPTYTHR, reg_wan_pfb_if_tx_config_emptythr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_emptythr_get(uint8_t *thr)
{
    uint32_t reg_wan_pfb_if_tx_config_emptythr=0;

#ifdef VALIDATE_PARMS
    if(!thr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN50_IF_TX_CONFIG, WAN_PFB_IF_TX_CONFIG_EMPTYTHR, reg_wan_pfb_if_tx_config_emptythr);

    *thr = RU_FIELD_GET(0, WAN50_IF_TX_CONFIG, WAN_PFB_IF_TX_CONFIG_EMPTYTHR, THR, reg_wan_pfb_if_tx_config_emptythr);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL
enum
{
    BDMF_wan_pfb_if_tx_config_mac_type,
    BDMF_wan_pfb_if_tx_config_gencfg,
    BDMF_wan_pfb_if_tx_config_wrr,
    BDMF_wan_pfb_if_tx_config_emptythr,
};

typedef enum
{
    bdmf_address_wan_pfb_if_tx_config_mac_type,
    bdmf_address_wan_pfb_if_tx_config_gencfg,
    bdmf_address_wan_pfb_if_tx_config_wrr,
    bdmf_address_wan_pfb_if_tx_config_emptythr,
}
bdmf_address;

static int bcm_wan50_if_tx_config_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_wan_pfb_if_tx_config_mac_type:
        err = ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_mac_type_set(parm[1].value.unumber);
        break;
    case BDMF_wan_pfb_if_tx_config_gencfg:
        err = ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_gencfg_set(parm[1].value.unumber);
        break;
    case BDMF_wan_pfb_if_tx_config_wrr:
        err = ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_wrr_set(parm[1].value.unumber);
        break;
    case BDMF_wan_pfb_if_tx_config_emptythr:
        err = ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_emptythr_set(parm[1].value.unumber);
        break;
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_wan50_if_tx_config_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_wan_pfb_if_tx_config_mac_type:
    {
        uint8_t mac_type;
        err = ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_mac_type_get(&mac_type);
        bdmf_session_print(session, "mac_type = %u = 0x%x\n", mac_type, mac_type);
        break;
    }
    case BDMF_wan_pfb_if_tx_config_gencfg:
    {
        bdmf_boolean disqinbrst;
        err = ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_gencfg_get(&disqinbrst);
        bdmf_session_print(session, "disqinbrst = %u = 0x%x\n", disqinbrst, disqinbrst);
        break;
    }
    case BDMF_wan_pfb_if_tx_config_wrr:
    {
        uint32_t weight;
        err = ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_wrr_get(&weight);
        bdmf_session_print(session, "weight = %u = 0x%x\n", weight, weight);
        break;
    }
    case BDMF_wan_pfb_if_tx_config_emptythr:
    {
        uint8_t thr;
        err = ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_emptythr_get(&thr);
        bdmf_session_print(session, "thr = %u = 0x%x\n", thr, thr);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_wan50_if_tx_config_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    bdmf_error_t err = BDMF_ERR_OK;

    {
        uint8_t mac_type=gtmv(m, 2);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_mac_type_set( %u)\n", mac_type);
        if(!err) ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_mac_type_set(mac_type);
        if(!err) ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_mac_type_get( &mac_type);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_mac_type_get( %u)\n", mac_type);
        if(err || mac_type!=gtmv(m, 2))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean disqinbrst=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_gencfg_set( %u)\n", disqinbrst);
        if(!err) ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_gencfg_set(disqinbrst);
        if(!err) ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_gencfg_get( &disqinbrst);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_gencfg_get( %u)\n", disqinbrst);
        if(err || disqinbrst!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t weight=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_wrr_set( %u)\n", weight);
        if(!err) ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_wrr_set(weight);
        if(!err) ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_wrr_get( &weight);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_wrr_get( %u)\n", weight);
        if(err || weight!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t thr=gtmv(m, 4);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_emptythr_set( %u)\n", thr);
        if(!err) ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_emptythr_set(thr);
        if(!err) ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_emptythr_get( &thr);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_if_tx_config_wan_pfb_if_tx_config_emptythr_get( %u)\n", thr);
        if(err || thr!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    return err;
}

static int bcm_wan50_if_tx_config_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t i;
    uint32_t j;
    uint32_t index1_start=0;
    uint32_t index1_stop;
    uint32_t index2_start=0;
    uint32_t index2_stop;
    bdmfmon_cmd_parm_t * bdmf_parm;
    const ru_reg_rec * reg;
    const ru_block_rec * blk;
    const char * enum_string = bdmfmon_enum_parm_stringval(session, 0, parm[0].value.unumber);

    if(!enum_string)
        return BDMF_ERR_INTERNAL;

    switch (parm[0].value.unumber)
    {
    case bdmf_address_wan_pfb_if_tx_config_mac_type : reg = &RU_REG(WAN50_IF_TX_CONFIG, WAN_PFB_IF_TX_CONFIG_MAC_TYPE); blk = &RU_BLK(WAN50_IF_TX_CONFIG); break;
    case bdmf_address_wan_pfb_if_tx_config_gencfg : reg = &RU_REG(WAN50_IF_TX_CONFIG, WAN_PFB_IF_TX_CONFIG_GENCFG); blk = &RU_BLK(WAN50_IF_TX_CONFIG); break;
    case bdmf_address_wan_pfb_if_tx_config_wrr : reg = &RU_REG(WAN50_IF_TX_CONFIG, WAN_PFB_IF_TX_CONFIG_WRR); blk = &RU_BLK(WAN50_IF_TX_CONFIG); break;
    case bdmf_address_wan_pfb_if_tx_config_emptythr : reg = &RU_REG(WAN50_IF_TX_CONFIG, WAN_PFB_IF_TX_CONFIG_EMPTYTHR); blk = &RU_BLK(WAN50_IF_TX_CONFIG); break;
    default :
        return BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    if((bdmf_parm = bdmfmon_find_named_parm(session,"index1")))
    {
        index1_start = bdmf_parm->value.unumber;
        index1_stop = index1_start + 1;
    }
    else
        index1_stop = blk->addr_count;
    if((bdmf_parm = bdmfmon_find_named_parm(session,"index2")))
    {
        index2_start = bdmf_parm->value.unumber;
        index2_stop = index2_start + 1;
    }
    else
        index2_stop = reg->ram_count + 1;
    if(index1_stop > blk->addr_count)
    {
        bdmf_session_print(session, "index1 (%u) is out of range (%u).\n", index1_stop, blk->addr_count);
        return BDMF_ERR_RANGE;
    }
    if(index2_stop > (reg->ram_count + 1))
    {
        bdmf_session_print(session, "index2 (%u) is out of range (%u).\n", index2_stop, reg->ram_count + 1);
        return BDMF_ERR_RANGE;
    }
    if(reg->ram_count)
        for (i = index1_start; i < index1_stop; i++)
        {
            bdmf_session_print(session, "index1 = %u\n", i);
            for (j = index2_start; j < index2_stop; j++)
                bdmf_session_print(session, 	 "(%5u) 0x%08X\n", j, (uint32_t)((uint32_t*)(blk->addr[i] + reg->addr) + j));
        }
    else
        for (i = index1_start; i < index1_stop; i++)
            bdmf_session_print(session, "(%3u) 0x%08X\n", i, (uint32_t)((uint32_t*)(blk->addr[i] + reg->addr)));
    return 0;
}

bdmfmon_handle_t ag_drv_wan50_if_tx_config_cli_init(bdmfmon_handle_t driver_dir)
{
    bdmfmon_handle_t dir;

    if ((dir = bdmfmon_dir_find(driver_dir, "wan50_if_tx_config"))!=NULL)
        return dir;
    dir = bdmfmon_dir_add(driver_dir, "wan50_if_tx_config", "wan50_if_tx_config", NULL);

    {
        static bdmfmon_cmd_parm_t set_wan_pfb_if_tx_config_mac_type[]={
            BDMFMON_MAKE_PARM("mac_type", "mac_type", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_wan_pfb_if_tx_config_gencfg[]={
            BDMFMON_MAKE_PARM("disqinbrst", "disqinbrst", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_wan_pfb_if_tx_config_wrr[]={
            BDMFMON_MAKE_PARM("weight", "weight", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_wan_pfb_if_tx_config_emptythr[]={
            BDMFMON_MAKE_PARM("thr", "thr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="wan_pfb_if_tx_config_mac_type", .val=BDMF_wan_pfb_if_tx_config_mac_type, .parms=set_wan_pfb_if_tx_config_mac_type },
            { .name="wan_pfb_if_tx_config_gencfg", .val=BDMF_wan_pfb_if_tx_config_gencfg, .parms=set_wan_pfb_if_tx_config_gencfg },
            { .name="wan_pfb_if_tx_config_wrr", .val=BDMF_wan_pfb_if_tx_config_wrr, .parms=set_wan_pfb_if_tx_config_wrr },
            { .name="wan_pfb_if_tx_config_emptythr", .val=BDMF_wan_pfb_if_tx_config_emptythr, .parms=set_wan_pfb_if_tx_config_emptythr },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "set", "set", bcm_wan50_if_tx_config_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t set_default[]={
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="wan_pfb_if_tx_config_mac_type", .val=BDMF_wan_pfb_if_tx_config_mac_type, .parms=set_default },
            { .name="wan_pfb_if_tx_config_gencfg", .val=BDMF_wan_pfb_if_tx_config_gencfg, .parms=set_default },
            { .name="wan_pfb_if_tx_config_wrr", .val=BDMF_wan_pfb_if_tx_config_wrr, .parms=set_default },
            { .name="wan_pfb_if_tx_config_emptythr", .val=BDMF_wan_pfb_if_tx_config_emptythr, .parms=set_default },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_wan50_if_tx_config_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name="low" , .val=bdmf_test_method_low },
            { .name="mid" , .val=bdmf_test_method_mid },
            { .name="high" , .val=bdmf_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "test", "test", bcm_wan50_if_tx_config_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name="WAN_PFB_IF_TX_CONFIG_MAC_TYPE" , .val=bdmf_address_wan_pfb_if_tx_config_mac_type },
            { .name="WAN_PFB_IF_TX_CONFIG_GENCFG" , .val=bdmf_address_wan_pfb_if_tx_config_gencfg },
            { .name="WAN_PFB_IF_TX_CONFIG_WRR" , .val=bdmf_address_wan_pfb_if_tx_config_wrr },
            { .name="WAN_PFB_IF_TX_CONFIG_EMPTYTHR" , .val=bdmf_address_wan_pfb_if_tx_config_emptythr },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "address", "address", bcm_wan50_if_tx_config_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
    return dir;
}
#endif /* USE_BDMF_SHELL */

