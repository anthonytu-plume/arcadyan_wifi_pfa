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
#include "drv_wan50_pfb_wan50_dbg_ag.h"
bdmf_error_t ag_drv_wan50_dbg_pfb_dbg_fifo_status_get(uint8_t *ing_full, uint8_t *ing_empty, uint8_t *egr_full, uint8_t *egr_empty)
{
    uint32_t reg_pfb_dbg_fifo_status=0;

#ifdef VALIDATE_PARMS
    if(!ing_full || !ing_empty || !egr_full || !egr_empty)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN50_DBG, PFB_DBG_FIFO_STATUS, reg_pfb_dbg_fifo_status);

    *ing_full = RU_FIELD_GET(0, WAN50_DBG, PFB_DBG_FIFO_STATUS, ING_FULL, reg_pfb_dbg_fifo_status);
    *ing_empty = RU_FIELD_GET(0, WAN50_DBG, PFB_DBG_FIFO_STATUS, ING_EMPTY, reg_pfb_dbg_fifo_status);
    *egr_full = RU_FIELD_GET(0, WAN50_DBG, PFB_DBG_FIFO_STATUS, EGR_FULL, reg_pfb_dbg_fifo_status);
    *egr_empty = RU_FIELD_GET(0, WAN50_DBG, PFB_DBG_FIFO_STATUS, EGR_EMPTY, reg_pfb_dbg_fifo_status);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_dbg_pfb_dbg_ingress_used_words_get(uint8_t i, uint32_t *used_words)
{
    uint32_t reg_pfb_dbg_ingress_used_words=0;

#ifdef VALIDATE_PARMS
    if(!used_words)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((i >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, i, WAN50_DBG, PFB_DBG_INGRESS_USED_WORDS, reg_pfb_dbg_ingress_used_words);

    *used_words = RU_FIELD_GET(0, WAN50_DBG, PFB_DBG_INGRESS_USED_WORDS, USED_WORDS, reg_pfb_dbg_ingress_used_words);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_dbg_pfb_dbg_egress_used_words_get(uint8_t i, uint32_t *used_words)
{
    uint32_t reg_pfb_dbg_egress_used_words=0;

#ifdef VALIDATE_PARMS
    if(!used_words)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((i >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, i, WAN50_DBG, PFB_DBG_EGRESS_USED_WORDS, reg_pfb_dbg_egress_used_words);

    *used_words = RU_FIELD_GET(0, WAN50_DBG, PFB_DBG_EGRESS_USED_WORDS, USED_WORDS, reg_pfb_dbg_egress_used_words);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_dbg_pfb_dbg_ingress_bb_msg_trans_get(uint8_t i, uint32_t *bb_msg_trans)
{
    uint32_t reg_pfb_dbg_ingress_bb_msg_trans=0;

#ifdef VALIDATE_PARMS
    if(!bb_msg_trans)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((i >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, i, WAN50_DBG, PFB_DBG_INGRESS_BB_MSG_TRANS, reg_pfb_dbg_ingress_bb_msg_trans);

    *bb_msg_trans = RU_FIELD_GET(0, WAN50_DBG, PFB_DBG_INGRESS_BB_MSG_TRANS, BB_MSG_TRANS, reg_pfb_dbg_ingress_bb_msg_trans);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_dbg_pfb_dbg_egress_bb_msg_trans_get(uint8_t i, uint32_t *bb_msg_trans)
{
    uint32_t reg_pfb_dbg_egress_bb_msg_trans=0;

#ifdef VALIDATE_PARMS
    if(!bb_msg_trans)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((i >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, i, WAN50_DBG, PFB_DBG_EGRESS_BB_MSG_TRANS, reg_pfb_dbg_egress_bb_msg_trans);

    *bb_msg_trans = RU_FIELD_GET(0, WAN50_DBG, PFB_DBG_EGRESS_BB_MSG_TRANS, BB_MSG_TRANS, reg_pfb_dbg_egress_bb_msg_trans);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_dbg_pfb_dbg_ingress_credit_cnt_get(uint8_t i, uint32_t *ingress_credit_cnt)
{
    uint32_t reg_pfb_dbg_ingress_credit_cnt=0;

#ifdef VALIDATE_PARMS
    if(!ingress_credit_cnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((i >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, i, WAN50_DBG, PFB_DBG_INGRESS_CREDIT_CNT, reg_pfb_dbg_ingress_credit_cnt);

    *ingress_credit_cnt = RU_FIELD_GET(0, WAN50_DBG, PFB_DBG_INGRESS_CREDIT_CNT, INGRESS_CREDIT_CNT, reg_pfb_dbg_ingress_credit_cnt);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL
enum
{
    BDMF_pfb_dbg_fifo_status,
    BDMF_pfb_dbg_ingress_used_words,
    BDMF_pfb_dbg_egress_used_words,
    BDMF_pfb_dbg_ingress_bb_msg_trans,
    BDMF_pfb_dbg_egress_bb_msg_trans,
    BDMF_pfb_dbg_ingress_credit_cnt,
};

typedef enum
{
    bdmf_address_pfb_dbg_fifo_status,
    bdmf_address_pfb_dbg_ingress_used_words,
    bdmf_address_pfb_dbg_egress_used_words,
    bdmf_address_pfb_dbg_ingress_bb_msg_trans,
    bdmf_address_pfb_dbg_egress_bb_msg_trans,
    bdmf_address_pfb_dbg_ingress_credit_cnt,
}
bdmf_address;

static int bcm_wan50_dbg_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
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

static int bcm_wan50_dbg_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_pfb_dbg_fifo_status:
    {
        uint8_t ing_full;
        uint8_t ing_empty;
        uint8_t egr_full;
        uint8_t egr_empty;
        err = ag_drv_wan50_dbg_pfb_dbg_fifo_status_get(&ing_full, &ing_empty, &egr_full, &egr_empty);
        bdmf_session_print(session, "ing_full = %u = 0x%x\n", ing_full, ing_full);
        bdmf_session_print(session, "ing_empty = %u = 0x%x\n", ing_empty, ing_empty);
        bdmf_session_print(session, "egr_full = %u = 0x%x\n", egr_full, egr_full);
        bdmf_session_print(session, "egr_empty = %u = 0x%x\n", egr_empty, egr_empty);
        break;
    }
    case BDMF_pfb_dbg_ingress_used_words:
    {
        uint32_t used_words;
        err = ag_drv_wan50_dbg_pfb_dbg_ingress_used_words_get(parm[1].value.unumber, &used_words);
        bdmf_session_print(session, "used_words = %u = 0x%x\n", used_words, used_words);
        break;
    }
    case BDMF_pfb_dbg_egress_used_words:
    {
        uint32_t used_words;
        err = ag_drv_wan50_dbg_pfb_dbg_egress_used_words_get(parm[1].value.unumber, &used_words);
        bdmf_session_print(session, "used_words = %u = 0x%x\n", used_words, used_words);
        break;
    }
    case BDMF_pfb_dbg_ingress_bb_msg_trans:
    {
        uint32_t bb_msg_trans;
        err = ag_drv_wan50_dbg_pfb_dbg_ingress_bb_msg_trans_get(parm[1].value.unumber, &bb_msg_trans);
        bdmf_session_print(session, "bb_msg_trans = %u = 0x%x\n", bb_msg_trans, bb_msg_trans);
        break;
    }
    case BDMF_pfb_dbg_egress_bb_msg_trans:
    {
        uint32_t bb_msg_trans;
        err = ag_drv_wan50_dbg_pfb_dbg_egress_bb_msg_trans_get(parm[1].value.unumber, &bb_msg_trans);
        bdmf_session_print(session, "bb_msg_trans = %u = 0x%x\n", bb_msg_trans, bb_msg_trans);
        break;
    }
    case BDMF_pfb_dbg_ingress_credit_cnt:
    {
        uint32_t ingress_credit_cnt;
        err = ag_drv_wan50_dbg_pfb_dbg_ingress_credit_cnt_get(parm[1].value.unumber, &ingress_credit_cnt);
        bdmf_session_print(session, "ingress_credit_cnt = %u = 0x%x\n", ingress_credit_cnt, ingress_credit_cnt);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_wan50_dbg_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    bdmf_error_t err = BDMF_ERR_OK;

    {
        uint8_t ing_full=gtmv(m, 8);
        uint8_t ing_empty=gtmv(m, 8);
        uint8_t egr_full=gtmv(m, 8);
        uint8_t egr_empty=gtmv(m, 8);
        if(!err) ag_drv_wan50_dbg_pfb_dbg_fifo_status_get( &ing_full, &ing_empty, &egr_full, &egr_empty);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_dbg_pfb_dbg_fifo_status_get( %u %u %u %u)\n", ing_full, ing_empty, egr_full, egr_empty);
    }
    {
        uint8_t i=gtmv(m, 2);
        uint32_t used_words=gtmv(m, 32);
        if(!err) ag_drv_wan50_dbg_pfb_dbg_ingress_used_words_get( i, &used_words);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_dbg_pfb_dbg_ingress_used_words_get( %u %u)\n", i, used_words);
    }
    {
        uint8_t i=gtmv(m, 2);
        uint32_t used_words=gtmv(m, 32);
        if(!err) ag_drv_wan50_dbg_pfb_dbg_egress_used_words_get( i, &used_words);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_dbg_pfb_dbg_egress_used_words_get( %u %u)\n", i, used_words);
    }
    {
        uint8_t i=gtmv(m, 2);
        uint32_t bb_msg_trans=gtmv(m, 32);
        if(!err) ag_drv_wan50_dbg_pfb_dbg_ingress_bb_msg_trans_get( i, &bb_msg_trans);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_dbg_pfb_dbg_ingress_bb_msg_trans_get( %u %u)\n", i, bb_msg_trans);
    }
    {
        uint8_t i=gtmv(m, 2);
        uint32_t bb_msg_trans=gtmv(m, 32);
        if(!err) ag_drv_wan50_dbg_pfb_dbg_egress_bb_msg_trans_get( i, &bb_msg_trans);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_dbg_pfb_dbg_egress_bb_msg_trans_get( %u %u)\n", i, bb_msg_trans);
    }
    {
        uint8_t i=gtmv(m, 2);
        uint32_t ingress_credit_cnt=gtmv(m, 32);
        if(!err) ag_drv_wan50_dbg_pfb_dbg_ingress_credit_cnt_get( i, &ingress_credit_cnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_dbg_pfb_dbg_ingress_credit_cnt_get( %u %u)\n", i, ingress_credit_cnt);
    }
    return err;
}

static int bcm_wan50_dbg_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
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
    case bdmf_address_pfb_dbg_fifo_status : reg = &RU_REG(WAN50_DBG, PFB_DBG_FIFO_STATUS); blk = &RU_BLK(WAN50_DBG); break;
    case bdmf_address_pfb_dbg_ingress_used_words : reg = &RU_REG(WAN50_DBG, PFB_DBG_INGRESS_USED_WORDS); blk = &RU_BLK(WAN50_DBG); break;
    case bdmf_address_pfb_dbg_egress_used_words : reg = &RU_REG(WAN50_DBG, PFB_DBG_EGRESS_USED_WORDS); blk = &RU_BLK(WAN50_DBG); break;
    case bdmf_address_pfb_dbg_ingress_bb_msg_trans : reg = &RU_REG(WAN50_DBG, PFB_DBG_INGRESS_BB_MSG_TRANS); blk = &RU_BLK(WAN50_DBG); break;
    case bdmf_address_pfb_dbg_egress_bb_msg_trans : reg = &RU_REG(WAN50_DBG, PFB_DBG_EGRESS_BB_MSG_TRANS); blk = &RU_BLK(WAN50_DBG); break;
    case bdmf_address_pfb_dbg_ingress_credit_cnt : reg = &RU_REG(WAN50_DBG, PFB_DBG_INGRESS_CREDIT_CNT); blk = &RU_BLK(WAN50_DBG); break;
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

bdmfmon_handle_t ag_drv_wan50_dbg_cli_init(bdmfmon_handle_t driver_dir)
{
    bdmfmon_handle_t dir;

    if ((dir = bdmfmon_dir_find(driver_dir, "wan50_dbg"))!=NULL)
        return dir;
    dir = bdmfmon_dir_add(driver_dir, "wan50_dbg", "wan50_dbg", NULL);

    {
        static bdmfmon_enum_val_t selector_table[] = {
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "set", "set", bcm_wan50_dbg_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t set_default[]={
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_pfb_dbg_ingress_used_words[]={
            BDMFMON_MAKE_PARM("i", "i", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_pfb_dbg_egress_used_words[]={
            BDMFMON_MAKE_PARM("i", "i", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_pfb_dbg_ingress_bb_msg_trans[]={
            BDMFMON_MAKE_PARM("i", "i", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_pfb_dbg_egress_bb_msg_trans[]={
            BDMFMON_MAKE_PARM("i", "i", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_pfb_dbg_ingress_credit_cnt[]={
            BDMFMON_MAKE_PARM("i", "i", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="pfb_dbg_fifo_status", .val=BDMF_pfb_dbg_fifo_status, .parms=set_default },
            { .name="pfb_dbg_ingress_used_words", .val=BDMF_pfb_dbg_ingress_used_words, .parms=set_pfb_dbg_ingress_used_words },
            { .name="pfb_dbg_egress_used_words", .val=BDMF_pfb_dbg_egress_used_words, .parms=set_pfb_dbg_egress_used_words },
            { .name="pfb_dbg_ingress_bb_msg_trans", .val=BDMF_pfb_dbg_ingress_bb_msg_trans, .parms=set_pfb_dbg_ingress_bb_msg_trans },
            { .name="pfb_dbg_egress_bb_msg_trans", .val=BDMF_pfb_dbg_egress_bb_msg_trans, .parms=set_pfb_dbg_egress_bb_msg_trans },
            { .name="pfb_dbg_ingress_credit_cnt", .val=BDMF_pfb_dbg_ingress_credit_cnt, .parms=set_pfb_dbg_ingress_credit_cnt },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_wan50_dbg_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name="low" , .val=bdmf_test_method_low },
            { .name="mid" , .val=bdmf_test_method_mid },
            { .name="high" , .val=bdmf_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "test", "test", bcm_wan50_dbg_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name="PFB_DBG_FIFO_STATUS" , .val=bdmf_address_pfb_dbg_fifo_status },
            { .name="PFB_DBG_INGRESS_USED_WORDS" , .val=bdmf_address_pfb_dbg_ingress_used_words },
            { .name="PFB_DBG_EGRESS_USED_WORDS" , .val=bdmf_address_pfb_dbg_egress_used_words },
            { .name="PFB_DBG_INGRESS_BB_MSG_TRANS" , .val=bdmf_address_pfb_dbg_ingress_bb_msg_trans },
            { .name="PFB_DBG_EGRESS_BB_MSG_TRANS" , .val=bdmf_address_pfb_dbg_egress_bb_msg_trans },
            { .name="PFB_DBG_INGRESS_CREDIT_CNT" , .val=bdmf_address_pfb_dbg_ingress_credit_cnt },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "address", "address", bcm_wan50_dbg_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
    return dir;
}
#endif /* USE_BDMF_SHELL */

