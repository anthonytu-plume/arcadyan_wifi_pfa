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
#include "drv_wan50_pfb_if_rx_wan50_if_rx_debug_ag.h"
bdmf_error_t ag_drv_wan50_if_rx_debug_wan_pfb_if_rx_debug_dbg_get(uint32_t *info)
{
    uint32_t reg_wan_pfb_if_rx_debug_dbg=0;

#ifdef VALIDATE_PARMS
    if(!info)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN50_IF_RX_DEBUG, WAN_PFB_IF_RX_DEBUG_DBG, reg_wan_pfb_if_rx_debug_dbg);

    *info = RU_FIELD_GET(0, WAN50_IF_RX_DEBUG, WAN_PFB_IF_RX_DEBUG_DBG, INFO, reg_wan_pfb_if_rx_debug_dbg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_if_rx_debug_wan_pfb_if_rx_debug_err_cnt_0_get(uint16_t *false_hec, uint16_t *sop_after_sop)
{
    uint32_t reg_wan_pfb_if_rx_debug_err_cnt_0=0;

#ifdef VALIDATE_PARMS
    if(!false_hec || !sop_after_sop)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN50_IF_RX_DEBUG, WAN_PFB_IF_RX_DEBUG_ERR_CNT_0, reg_wan_pfb_if_rx_debug_err_cnt_0);

    *false_hec = RU_FIELD_GET(0, WAN50_IF_RX_DEBUG, WAN_PFB_IF_RX_DEBUG_ERR_CNT_0, FALSE_HEC, reg_wan_pfb_if_rx_debug_err_cnt_0);
    *sop_after_sop = RU_FIELD_GET(0, WAN50_IF_RX_DEBUG, WAN_PFB_IF_RX_DEBUG_ERR_CNT_0, SOP_AFTER_SOP, reg_wan_pfb_if_rx_debug_err_cnt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_if_rx_debug_wan_pfb_if_rx_debug_err_cnt_1_get(uint16_t *frag, uint16_t *crc)
{
    uint32_t reg_wan_pfb_if_rx_debug_err_cnt_1=0;

#ifdef VALIDATE_PARMS
    if(!frag || !crc)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN50_IF_RX_DEBUG, WAN_PFB_IF_RX_DEBUG_ERR_CNT_1, reg_wan_pfb_if_rx_debug_err_cnt_1);

    *frag = RU_FIELD_GET(0, WAN50_IF_RX_DEBUG, WAN_PFB_IF_RX_DEBUG_ERR_CNT_1, FRAG, reg_wan_pfb_if_rx_debug_err_cnt_1);
    *crc = RU_FIELD_GET(0, WAN50_IF_RX_DEBUG, WAN_PFB_IF_RX_DEBUG_ERR_CNT_1, CRC, reg_wan_pfb_if_rx_debug_err_cnt_1);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL
enum
{
    BDMF_wan_pfb_if_rx_debug_dbg,
    BDMF_wan_pfb_if_rx_debug_err_cnt_0,
    BDMF_wan_pfb_if_rx_debug_err_cnt_1,
};

typedef enum
{
    bdmf_address_wan_pfb_if_rx_debug_dbg,
    bdmf_address_wan_pfb_if_rx_debug_err_cnt_0,
    bdmf_address_wan_pfb_if_rx_debug_err_cnt_1,
}
bdmf_address;

static int bcm_wan50_if_rx_debug_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_wan50_if_rx_debug_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_wan_pfb_if_rx_debug_dbg:
    {
        uint32_t info;
        err = ag_drv_wan50_if_rx_debug_wan_pfb_if_rx_debug_dbg_get(&info);
        bdmf_session_print(session, "info = %u = 0x%x\n", info, info);
        break;
    }
    case BDMF_wan_pfb_if_rx_debug_err_cnt_0:
    {
        uint16_t false_hec;
        uint16_t sop_after_sop;
        err = ag_drv_wan50_if_rx_debug_wan_pfb_if_rx_debug_err_cnt_0_get(&false_hec, &sop_after_sop);
        bdmf_session_print(session, "false_hec = %u = 0x%x\n", false_hec, false_hec);
        bdmf_session_print(session, "sop_after_sop = %u = 0x%x\n", sop_after_sop, sop_after_sop);
        break;
    }
    case BDMF_wan_pfb_if_rx_debug_err_cnt_1:
    {
        uint16_t frag;
        uint16_t crc;
        err = ag_drv_wan50_if_rx_debug_wan_pfb_if_rx_debug_err_cnt_1_get(&frag, &crc);
        bdmf_session_print(session, "frag = %u = 0x%x\n", frag, frag);
        bdmf_session_print(session, "crc = %u = 0x%x\n", crc, crc);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_wan50_if_rx_debug_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    bdmf_error_t err = BDMF_ERR_OK;

    {
        uint32_t info=gtmv(m, 32);
        if(!err) ag_drv_wan50_if_rx_debug_wan_pfb_if_rx_debug_dbg_get( &info);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_if_rx_debug_wan_pfb_if_rx_debug_dbg_get( %u)\n", info);
    }
    {
        uint16_t false_hec=gtmv(m, 16);
        uint16_t sop_after_sop=gtmv(m, 16);
        if(!err) ag_drv_wan50_if_rx_debug_wan_pfb_if_rx_debug_err_cnt_0_get( &false_hec, &sop_after_sop);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_if_rx_debug_wan_pfb_if_rx_debug_err_cnt_0_get( %u %u)\n", false_hec, sop_after_sop);
    }
    {
        uint16_t frag=gtmv(m, 16);
        uint16_t crc=gtmv(m, 16);
        if(!err) ag_drv_wan50_if_rx_debug_wan_pfb_if_rx_debug_err_cnt_1_get( &frag, &crc);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_if_rx_debug_wan_pfb_if_rx_debug_err_cnt_1_get( %u %u)\n", frag, crc);
    }
    return err;
}

static int bcm_wan50_if_rx_debug_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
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
    case bdmf_address_wan_pfb_if_rx_debug_dbg : reg = &RU_REG(WAN50_IF_RX_DEBUG, WAN_PFB_IF_RX_DEBUG_DBG); blk = &RU_BLK(WAN50_IF_RX_DEBUG); break;
    case bdmf_address_wan_pfb_if_rx_debug_err_cnt_0 : reg = &RU_REG(WAN50_IF_RX_DEBUG, WAN_PFB_IF_RX_DEBUG_ERR_CNT_0); blk = &RU_BLK(WAN50_IF_RX_DEBUG); break;
    case bdmf_address_wan_pfb_if_rx_debug_err_cnt_1 : reg = &RU_REG(WAN50_IF_RX_DEBUG, WAN_PFB_IF_RX_DEBUG_ERR_CNT_1); blk = &RU_BLK(WAN50_IF_RX_DEBUG); break;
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

bdmfmon_handle_t ag_drv_wan50_if_rx_debug_cli_init(bdmfmon_handle_t driver_dir)
{
    bdmfmon_handle_t dir;

    if ((dir = bdmfmon_dir_find(driver_dir, "wan50_if_rx_debug"))!=NULL)
        return dir;
    dir = bdmfmon_dir_add(driver_dir, "wan50_if_rx_debug", "wan50_if_rx_debug", NULL);

    {
        static bdmfmon_enum_val_t selector_table[] = {
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "set", "set", bcm_wan50_if_rx_debug_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t set_default[]={
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="wan_pfb_if_rx_debug_dbg", .val=BDMF_wan_pfb_if_rx_debug_dbg, .parms=set_default },
            { .name="wan_pfb_if_rx_debug_err_cnt_0", .val=BDMF_wan_pfb_if_rx_debug_err_cnt_0, .parms=set_default },
            { .name="wan_pfb_if_rx_debug_err_cnt_1", .val=BDMF_wan_pfb_if_rx_debug_err_cnt_1, .parms=set_default },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_wan50_if_rx_debug_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name="low" , .val=bdmf_test_method_low },
            { .name="mid" , .val=bdmf_test_method_mid },
            { .name="high" , .val=bdmf_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "test", "test", bcm_wan50_if_rx_debug_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name="WAN_PFB_IF_RX_DEBUG_DBG" , .val=bdmf_address_wan_pfb_if_rx_debug_dbg },
            { .name="WAN_PFB_IF_RX_DEBUG_ERR_CNT_0" , .val=bdmf_address_wan_pfb_if_rx_debug_err_cnt_0 },
            { .name="WAN_PFB_IF_RX_DEBUG_ERR_CNT_1" , .val=bdmf_address_wan_pfb_if_rx_debug_err_cnt_1 },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "address", "address", bcm_wan50_if_rx_debug_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
    return dir;
}
#endif /* USE_BDMF_SHELL */

