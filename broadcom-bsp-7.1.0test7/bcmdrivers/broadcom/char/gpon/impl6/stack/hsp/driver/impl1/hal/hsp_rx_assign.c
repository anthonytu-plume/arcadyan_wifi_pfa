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
#include "hsp_rx_assign.h"

bdmf_error_t ag_drv_hsp_rx_assign_flow_set(uint32_t flow_table, const hsp_rx_assign_flow *flow)
{
    uint32_t reg_flow=0;

#ifdef VALIDATE_PARMS
    if(!flow)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((flow_table >= 256) ||
       (flow->priority >= _2BITS_MAX_VAL_) ||
       (flow->enc_ring >= _2BITS_MAX_VAL_) ||
       (flow->crc_en >= _1BITS_MAX_VAL_) ||
       (flow->en >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_flow = RU_FIELD_SET(0, HSP_RX_ASSIGN, FLOW, PORTID, reg_flow, flow->portid);
    reg_flow = RU_FIELD_SET(0, HSP_RX_ASSIGN, FLOW, PRIORITY, reg_flow, flow->priority);
    reg_flow = RU_FIELD_SET(0, HSP_RX_ASSIGN, FLOW, ENC_RING, reg_flow, flow->enc_ring);
    reg_flow = RU_FIELD_SET(0, HSP_RX_ASSIGN, FLOW, CRC_EN, reg_flow, flow->crc_en);
    reg_flow = RU_FIELD_SET(0, HSP_RX_ASSIGN, FLOW, EN, reg_flow, flow->en);

    RU_REG_RAM_WRITE(0, flow_table, HSP_RX_ASSIGN, FLOW, reg_flow);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_assign_flow_get(uint32_t flow_table, hsp_rx_assign_flow *flow)
{
    uint32_t reg_flow;

#ifdef VALIDATE_PARMS
    if(!flow)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((flow_table >= 256))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, flow_table, HSP_RX_ASSIGN, FLOW, reg_flow);

    flow->portid = RU_FIELD_GET(0, HSP_RX_ASSIGN, FLOW, PORTID, reg_flow);
    flow->priority = RU_FIELD_GET(0, HSP_RX_ASSIGN, FLOW, PRIORITY, reg_flow);
    flow->enc_ring = RU_FIELD_GET(0, HSP_RX_ASSIGN, FLOW, ENC_RING, reg_flow);
    flow->crc_en = RU_FIELD_GET(0, HSP_RX_ASSIGN, FLOW, CRC_EN, reg_flow);
    flow->en = RU_FIELD_GET(0, HSP_RX_ASSIGN, FLOW, EN, reg_flow);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_assign_last_flow_set(uint16_t mask)
{
    uint32_t reg_last_flow=0;

#ifdef VALIDATE_PARMS
#endif

    reg_last_flow = RU_FIELD_SET(0, HSP_RX_ASSIGN, LAST_FLOW, MASK, reg_last_flow, mask);

    RU_REG_WRITE(0, HSP_RX_ASSIGN, LAST_FLOW, reg_last_flow);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_assign_last_flow_get(uint16_t *mask)
{
    uint32_t reg_last_flow;

#ifdef VALIDATE_PARMS
    if(!mask)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_ASSIGN, LAST_FLOW, reg_last_flow);

    *mask = RU_FIELD_GET(0, HSP_RX_ASSIGN, LAST_FLOW, MASK, reg_last_flow);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL
typedef enum
{
    bdmf_address_flow,
    bdmf_address_last_flow,
}
bdmf_address;

static int bcm_hsp_rx_assign_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err = BDMF_ERR_OK;

    switch(parm[0].value.unumber)
    {
    case cli_hsp_rx_assign_flow:
    {
        hsp_rx_assign_flow flow = { .portid=parm[2].value.unumber, .priority=parm[3].value.unumber, .enc_ring=parm[4].value.unumber, .crc_en=parm[5].value.unumber, .en=parm[6].value.unumber};
        err = ag_drv_hsp_rx_assign_flow_set(parm[1].value.unumber, &flow);
        break;
    }
    case cli_hsp_rx_assign_last_flow:
        err = ag_drv_hsp_rx_assign_last_flow_set(parm[1].value.unumber);
        break;
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

int bcm_hsp_rx_assign_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err = BDMF_ERR_OK;

    switch(parm[0].value.unumber)
    {
    case cli_hsp_rx_assign_flow:
    {
        hsp_rx_assign_flow flow;
        err = ag_drv_hsp_rx_assign_flow_get(parm[1].value.unumber, &flow);
        bdmf_session_print(session, "portid = %u (0x%x)\n", flow.portid, flow.portid);
        bdmf_session_print(session, "priority = %u (0x%x)\n", flow.priority, flow.priority);
        bdmf_session_print(session, "enc_ring = %u (0x%x)\n", flow.enc_ring, flow.enc_ring);
        bdmf_session_print(session, "crc_en = %u (0x%x)\n", flow.crc_en, flow.crc_en);
        bdmf_session_print(session, "en = %u (0x%x)\n", flow.en, flow.en);
        break;
    }
    case cli_hsp_rx_assign_last_flow:
    {
        uint16_t mask;
        err = ag_drv_hsp_rx_assign_last_flow_get(&mask);
        bdmf_session_print(session, "mask = %u (0x%x)\n", mask, mask);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_hsp_rx_assign_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    bdmf_error_t err = BDMF_ERR_OK;

    {
        uint32_t flow_table=gtmv(m, 8);
        hsp_rx_assign_flow flow = {.portid=gtmv(m, 16), .priority=gtmv(m, 2), .enc_ring=gtmv(m, 2), .crc_en=gtmv(m, 1), .en=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_assign_flow_set( %u %u %u %u %u %u)\n", flow_table, flow.portid, flow.priority, flow.enc_ring, flow.crc_en, flow.en);
        if(!err) ag_drv_hsp_rx_assign_flow_set(flow_table, &flow);
        if(!err) ag_drv_hsp_rx_assign_flow_get( flow_table, &flow);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_assign_flow_get( %u %u %u %u %u %u)\n", flow_table, flow.portid, flow.priority, flow.enc_ring, flow.crc_en, flow.en);
        if(err || flow.portid!=gtmv(m, 16) || flow.priority!=gtmv(m, 2) || flow.enc_ring!=gtmv(m, 2) || flow.crc_en!=gtmv(m, 1) || flow.en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t mask=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_assign_last_flow_set( %u)\n", mask);
        if(!err) ag_drv_hsp_rx_assign_last_flow_set(mask);
        if(!err) ag_drv_hsp_rx_assign_last_flow_get( &mask);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_assign_last_flow_get( %u)\n", mask);
        if(err || mask!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    return err;
}

static int bcm_hsp_rx_assign_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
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
    case bdmf_address_flow : reg = &RU_REG(HSP_RX_ASSIGN, FLOW); blk = &RU_BLK(HSP_RX_ASSIGN); break;
    case bdmf_address_last_flow : reg = &RU_REG(HSP_RX_ASSIGN, LAST_FLOW); blk = &RU_BLK(HSP_RX_ASSIGN); break;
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

bdmfmon_handle_t ag_drv_hsp_rx_assign_cli_init(bdmfmon_handle_t driver_dir)
{
    bdmfmon_handle_t dir;

    if ((dir = bdmfmon_dir_find(driver_dir, "hsp_rx_assign"))!=NULL)
        return dir;
    dir = bdmfmon_dir_add(driver_dir, "hsp_rx_assign", "hsp_rx_assign", NULL);

    {
        static bdmfmon_cmd_parm_t set_flow[]={
            BDMFMON_MAKE_PARM("flow_table", "flow_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("portid", "portid", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("priority", "priority", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("enc_ring", "enc_ring", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("crc_en", "crc_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("en", "en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_last_flow[]={
            BDMFMON_MAKE_PARM("mask", "mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="flow", .val=cli_hsp_rx_assign_flow, .parms=set_flow },
            { .name="last_flow", .val=cli_hsp_rx_assign_last_flow, .parms=set_last_flow },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "set", "set", bcm_hsp_rx_assign_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t set_default[]={
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_flow[]={
            BDMFMON_MAKE_PARM("flow_table", "flow_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="flow", .val=cli_hsp_rx_assign_flow, .parms=set_flow },
            { .name="last_flow", .val=cli_hsp_rx_assign_last_flow, .parms=set_default },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_hsp_rx_assign_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name="low" , .val=bdmf_test_method_low },
            { .name="mid" , .val=bdmf_test_method_mid },
            { .name="high" , .val=bdmf_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "test", "test", bcm_hsp_rx_assign_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name="FLOW" , .val=bdmf_address_flow },
            { .name="LAST_FLOW" , .val=bdmf_address_last_flow },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "address", "address", bcm_hsp_rx_assign_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
    return dir;
}
#endif /* USE_BDMF_SHELL */

