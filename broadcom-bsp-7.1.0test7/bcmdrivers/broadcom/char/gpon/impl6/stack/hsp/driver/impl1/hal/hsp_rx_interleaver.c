/*
* <:copyright-BRCM:2025:proprietary:gpon
* 
*    Copyright (c) 2025 Broadcom 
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


#include "hsp_common.h"
#include "hsp_rx_interleaver.h"

bdmf_error_t ag_drv_hsp_rx_interleaver_inter_cfg_set(const hsp_rx_interleaver_inter_cfg *inter_cfg)
{
    uint32_t reg_inter_cfg=0;

#ifdef VALIDATE_PARMS
    if(!inter_cfg)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((inter_cfg->input_polarity >= _1BITS_MAX_VAL_) ||
       (inter_cfg->psync_max_errors >= _5BITS_MAX_VAL_) ||
       (inter_cfg->blobk_bypass >= _1BITS_MAX_VAL_) ||
       (inter_cfg->bypass_cw_en_src_fsm >= _1BITS_MAX_VAL_) ||
       (inter_cfg->fifo_th >= _10BITS_MAX_VAL_) ||
       (inter_cfg->cw_size >= _9BITS_MAX_VAL_) ||
       (inter_cfg->timeout >= _4BITS_MAX_VAL_) ||
       (inter_cfg->block_en >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_inter_cfg = RU_FIELD_SET(0, HSP_RX_INTERLEAVER, INTER_CFG, INPUT_POLARITY, reg_inter_cfg, inter_cfg->input_polarity);
    reg_inter_cfg = RU_FIELD_SET(0, HSP_RX_INTERLEAVER, INTER_CFG, PSYNC_MAX_ERRORS, reg_inter_cfg, inter_cfg->psync_max_errors);
    reg_inter_cfg = RU_FIELD_SET(0, HSP_RX_INTERLEAVER, INTER_CFG, BLOBK_BYPASS, reg_inter_cfg, inter_cfg->blobk_bypass);
    reg_inter_cfg = RU_FIELD_SET(0, HSP_RX_INTERLEAVER, INTER_CFG, BYPASS_CW_EN_SRC_FSM, reg_inter_cfg, inter_cfg->bypass_cw_en_src_fsm);
    reg_inter_cfg = RU_FIELD_SET(0, HSP_RX_INTERLEAVER, INTER_CFG, FIFO_TH, reg_inter_cfg, inter_cfg->fifo_th);
    reg_inter_cfg = RU_FIELD_SET(0, HSP_RX_INTERLEAVER, INTER_CFG, CW_SIZE, reg_inter_cfg, inter_cfg->cw_size);
    reg_inter_cfg = RU_FIELD_SET(0, HSP_RX_INTERLEAVER, INTER_CFG, TIMEOUT, reg_inter_cfg, inter_cfg->timeout);
    reg_inter_cfg = RU_FIELD_SET(0, HSP_RX_INTERLEAVER, INTER_CFG, BLOCK_EN, reg_inter_cfg, inter_cfg->block_en);

    RU_REG_WRITE(0, HSP_RX_INTERLEAVER, INTER_CFG, reg_inter_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_interleaver_inter_cfg_get(hsp_rx_interleaver_inter_cfg *inter_cfg)
{
    uint32_t reg_inter_cfg;

#ifdef VALIDATE_PARMS
    if(!inter_cfg)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_INTERLEAVER, INTER_CFG, reg_inter_cfg);

    inter_cfg->input_polarity = RU_FIELD_GET(0, HSP_RX_INTERLEAVER, INTER_CFG, INPUT_POLARITY, reg_inter_cfg);
    inter_cfg->psync_max_errors = RU_FIELD_GET(0, HSP_RX_INTERLEAVER, INTER_CFG, PSYNC_MAX_ERRORS, reg_inter_cfg);
    inter_cfg->blobk_bypass = RU_FIELD_GET(0, HSP_RX_INTERLEAVER, INTER_CFG, BLOBK_BYPASS, reg_inter_cfg);
    inter_cfg->bypass_cw_en_src_fsm = RU_FIELD_GET(0, HSP_RX_INTERLEAVER, INTER_CFG, BYPASS_CW_EN_SRC_FSM, reg_inter_cfg);
    inter_cfg->fifo_th = RU_FIELD_GET(0, HSP_RX_INTERLEAVER, INTER_CFG, FIFO_TH, reg_inter_cfg);
    inter_cfg->cw_size = RU_FIELD_GET(0, HSP_RX_INTERLEAVER, INTER_CFG, CW_SIZE, reg_inter_cfg);
    inter_cfg->timeout = RU_FIELD_GET(0, HSP_RX_INTERLEAVER, INTER_CFG, TIMEOUT, reg_inter_cfg);
    inter_cfg->block_en = RU_FIELD_GET(0, HSP_RX_INTERLEAVER, INTER_CFG, BLOCK_EN, reg_inter_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_interleaver_inter_dbg_get(bdmf_boolean *match_lock, uint8_t *align_ps, uint8_t *align_ps_match)
{
    uint32_t reg_inter_dbg;

#ifdef VALIDATE_PARMS
    if(!match_lock || !align_ps || !align_ps_match)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_INTERLEAVER, INTER_DBG, reg_inter_dbg);

    *match_lock = RU_FIELD_GET(0, HSP_RX_INTERLEAVER, INTER_DBG, MATCH_LOCK, reg_inter_dbg);
    *align_ps = RU_FIELD_GET(0, HSP_RX_INTERLEAVER, INTER_DBG, ALIGN_PS, reg_inter_dbg);
    *align_ps_match = RU_FIELD_GET(0, HSP_RX_INTERLEAVER, INTER_DBG, ALIGN_PS_MATCH, reg_inter_dbg);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL
typedef enum
{
    bdmf_address_inter_cfg,
    bdmf_address_inter_dbg,
}
bdmf_address;

static int bcm_hsp_rx_interleaver_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err = BDMF_ERR_OK;

    switch(parm[0].value.unumber)
    {
    case cli_hsp_rx_interleaver_inter_cfg:
    {
        hsp_rx_interleaver_inter_cfg inter_cfg = { .input_polarity=parm[1].value.unumber, .psync_max_errors=parm[2].value.unumber, .blobk_bypass=parm[3].value.unumber, .bypass_cw_en_src_fsm=parm[4].value.unumber, .fifo_th=parm[5].value.unumber, .cw_size=parm[6].value.unumber, .timeout=parm[7].value.unumber, .block_en=parm[8].value.unumber};
        err = ag_drv_hsp_rx_interleaver_inter_cfg_set(&inter_cfg);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

int bcm_hsp_rx_interleaver_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err = BDMF_ERR_OK;

    switch(parm[0].value.unumber)
    {
    case cli_hsp_rx_interleaver_inter_cfg:
    {
        hsp_rx_interleaver_inter_cfg inter_cfg;
        err = ag_drv_hsp_rx_interleaver_inter_cfg_get(&inter_cfg);
        bdmf_session_print(session, "input_polarity = %u (0x%x)\n", inter_cfg.input_polarity, inter_cfg.input_polarity);
        bdmf_session_print(session, "psync_max_errors = %u (0x%x)\n", inter_cfg.psync_max_errors, inter_cfg.psync_max_errors);
        bdmf_session_print(session, "blobk_bypass = %u (0x%x)\n", inter_cfg.blobk_bypass, inter_cfg.blobk_bypass);
        bdmf_session_print(session, "bypass_cw_en_src_fsm = %u (0x%x)\n", inter_cfg.bypass_cw_en_src_fsm, inter_cfg.bypass_cw_en_src_fsm);
        bdmf_session_print(session, "fifo_th = %u (0x%x)\n", inter_cfg.fifo_th, inter_cfg.fifo_th);
        bdmf_session_print(session, "cw_size = %u (0x%x)\n", inter_cfg.cw_size, inter_cfg.cw_size);
        bdmf_session_print(session, "timeout = %u (0x%x)\n", inter_cfg.timeout, inter_cfg.timeout);
        bdmf_session_print(session, "block_en = %u (0x%x)\n", inter_cfg.block_en, inter_cfg.block_en);
        break;
    }
    case cli_hsp_rx_interleaver_inter_dbg:
    {
        bdmf_boolean match_lock;
        uint8_t align_ps;
        uint8_t align_ps_match;
        err = ag_drv_hsp_rx_interleaver_inter_dbg_get(&match_lock, &align_ps, &align_ps_match);
        bdmf_session_print(session, "match_lock = %u (0x%x)\n", match_lock, match_lock);
        bdmf_session_print(session, "align_ps = %u (0x%x)\n", align_ps, align_ps);
        bdmf_session_print(session, "align_ps_match = %u (0x%x)\n", align_ps_match, align_ps_match);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_hsp_rx_interleaver_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    bdmf_error_t err = BDMF_ERR_OK;

    {
        hsp_rx_interleaver_inter_cfg inter_cfg = {.input_polarity=gtmv(m, 1), .psync_max_errors=gtmv(m, 5), .blobk_bypass=gtmv(m, 1), .bypass_cw_en_src_fsm=gtmv(m, 1), .fifo_th=gtmv(m, 10), .cw_size=gtmv(m, 9), .timeout=gtmv(m, 4), .block_en=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_interleaver_inter_cfg_set( %u %u %u %u %u %u %u %u)\n", inter_cfg.input_polarity, inter_cfg.psync_max_errors, inter_cfg.blobk_bypass, inter_cfg.bypass_cw_en_src_fsm, inter_cfg.fifo_th, inter_cfg.cw_size, inter_cfg.timeout, inter_cfg.block_en);
        if(!err) ag_drv_hsp_rx_interleaver_inter_cfg_set(&inter_cfg);
        if(!err) ag_drv_hsp_rx_interleaver_inter_cfg_get( &inter_cfg);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_interleaver_inter_cfg_get( %u %u %u %u %u %u %u %u)\n", inter_cfg.input_polarity, inter_cfg.psync_max_errors, inter_cfg.blobk_bypass, inter_cfg.bypass_cw_en_src_fsm, inter_cfg.fifo_th, inter_cfg.cw_size, inter_cfg.timeout, inter_cfg.block_en);
        if(err || inter_cfg.input_polarity!=gtmv(m, 1) || inter_cfg.psync_max_errors!=gtmv(m, 5) || inter_cfg.blobk_bypass!=gtmv(m, 1) || inter_cfg.bypass_cw_en_src_fsm!=gtmv(m, 1) || inter_cfg.fifo_th!=gtmv(m, 10) || inter_cfg.cw_size!=gtmv(m, 9) || inter_cfg.timeout!=gtmv(m, 4) || inter_cfg.block_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean match_lock=gtmv(m, 1);
        uint8_t align_ps=gtmv(m, 3);
        uint8_t align_ps_match=gtmv(m, 3);
        if(!err) ag_drv_hsp_rx_interleaver_inter_dbg_get( &match_lock, &align_ps, &align_ps_match);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_interleaver_inter_dbg_get( %u %u %u)\n", match_lock, align_ps, align_ps_match);
    }
    return err;
}

static int bcm_hsp_rx_interleaver_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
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
    case bdmf_address_inter_cfg : reg = &RU_REG(HSP_RX_INTERLEAVER, INTER_CFG); blk = &RU_BLK(HSP_RX_INTERLEAVER); break;
    case bdmf_address_inter_dbg : reg = &RU_REG(HSP_RX_INTERLEAVER, INTER_DBG); blk = &RU_BLK(HSP_RX_INTERLEAVER); break;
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
                bdmf_session_print(session, 	 "(%5u) 0x%lX\n", j, (blk->addr[i] + reg->addr + j));
        }
    else
        for (i = index1_start; i < index1_stop; i++)
            bdmf_session_print(session, "(%3u) 0x%lX\n", i, blk->addr[i]+reg->addr);
    return 0;
}

bdmfmon_handle_t ag_drv_hsp_rx_interleaver_cli_init(bdmfmon_handle_t driver_dir)
{
    bdmfmon_handle_t dir;

    if ((dir = bdmfmon_dir_find(driver_dir, "hsp_rx_interleaver"))!=NULL)
        return dir;
    dir = bdmfmon_dir_add(driver_dir, "hsp_rx_interleaver", "hsp_rx_interleaver", NULL);

    {
        static bdmfmon_cmd_parm_t set_inter_cfg[]={
            BDMFMON_MAKE_PARM("input_polarity", "input_polarity", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("psync_max_errors", "psync_max_errors", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("blobk_bypass", "blobk_bypass", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("bypass_cw_en_src_fsm", "bypass_cw_en_src_fsm", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("fifo_th", "fifo_th", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cw_size", "cw_size", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("timeout", "timeout", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("block_en", "block_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="inter_cfg", .val=cli_hsp_rx_interleaver_inter_cfg, .parms=set_inter_cfg },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "set", "set", bcm_hsp_rx_interleaver_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t set_default[]={
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="inter_cfg", .val=cli_hsp_rx_interleaver_inter_cfg, .parms=set_default },
            { .name="inter_dbg", .val=cli_hsp_rx_interleaver_inter_dbg, .parms=set_default },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_hsp_rx_interleaver_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name="low" , .val=bdmf_test_method_low },
            { .name="mid" , .val=bdmf_test_method_mid },
            { .name="high" , .val=bdmf_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "test", "test", bcm_hsp_rx_interleaver_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name="INTER_CFG" , .val=bdmf_address_inter_cfg },
            { .name="INTER_DBG" , .val=bdmf_address_inter_dbg },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "address", "address", bcm_hsp_rx_interleaver_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
    return dir;
}
#endif /* USE_BDMF_SHELL */

