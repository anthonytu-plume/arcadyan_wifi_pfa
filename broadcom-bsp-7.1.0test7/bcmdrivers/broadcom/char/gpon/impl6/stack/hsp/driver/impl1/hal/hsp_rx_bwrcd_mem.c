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
#include "hsp_rx_bwrcd_mem.h"

bdmf_error_t ag_drv_hsp_rx_bwrcd_mem_mem_msb_get(uint32_t mem_msb_table, uint16_t *starttime, uint16_t *allocid)
{
    uint32_t reg_mem_msb;

#ifdef VALIDATE_PARMS
    if(!starttime || !allocid)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((mem_msb_table >= 1024))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, mem_msb_table, HSP_RX_BWRCD_MEM, MEM_MSB, reg_mem_msb);

    *starttime = RU_FIELD_GET(0, HSP_RX_BWRCD_MEM, MEM_MSB, STARTTIME, reg_mem_msb);
    *allocid = RU_FIELD_GET(0, HSP_RX_BWRCD_MEM, MEM_MSB, ALLOCID, reg_mem_msb);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwrcd_mem_mem_lsb_get(uint32_t mem_lsb_table, hsp_rx_bwrcd_mem_mem_lsb *mem_lsb)
{
    uint32_t reg_mem_lsb;

#ifdef VALIDATE_PARMS
    if(!mem_lsb)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((mem_lsb_table >= 1024))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, mem_lsb_table, HSP_RX_BWRCD_MEM, MEM_LSB, reg_mem_lsb);

    mem_lsb->sfc_ls = RU_FIELD_GET(0, HSP_RX_BWRCD_MEM, MEM_LSB, SFC_LS, reg_mem_lsb);
    mem_lsb->hec_ok = RU_FIELD_GET(0, HSP_RX_BWRCD_MEM, MEM_LSB, HEC_OK, reg_mem_lsb);
    mem_lsb->bprofile = RU_FIELD_GET(0, HSP_RX_BWRCD_MEM, MEM_LSB, BPROFILE, reg_mem_lsb);
    mem_lsb->fwi = RU_FIELD_GET(0, HSP_RX_BWRCD_MEM, MEM_LSB, FWI, reg_mem_lsb);
    mem_lsb->ploamu = RU_FIELD_GET(0, HSP_RX_BWRCD_MEM, MEM_LSB, PLOAMU, reg_mem_lsb);
    mem_lsb->dbru = RU_FIELD_GET(0, HSP_RX_BWRCD_MEM, MEM_LSB, DBRU, reg_mem_lsb);
    mem_lsb->grantsize = RU_FIELD_GET(0, HSP_RX_BWRCD_MEM, MEM_LSB, GRANTSIZE, reg_mem_lsb);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL
typedef enum
{
    bdmf_address_mem_msb,
    bdmf_address_mem_lsb,
}
bdmf_address;

static int bcm_hsp_rx_bwrcd_mem_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err = BDMF_ERR_OK;

    switch(parm[0].value.unumber)
    {
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

int bcm_hsp_rx_bwrcd_mem_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err = BDMF_ERR_OK;

    switch(parm[0].value.unumber)
    {
    case cli_hsp_rx_bwrcd_mem_mem_msb:
    {
        uint16_t starttime;
        uint16_t allocid;
        err = ag_drv_hsp_rx_bwrcd_mem_mem_msb_get(parm[1].value.unumber, &starttime, &allocid);
        bdmf_session_print(session, "starttime = %u (0x%x)\n", starttime, starttime);
        bdmf_session_print(session, "allocid = %u (0x%x)\n", allocid, allocid);
        break;
    }
    case cli_hsp_rx_bwrcd_mem_mem_lsb:
    {
        hsp_rx_bwrcd_mem_mem_lsb mem_lsb;
        err = ag_drv_hsp_rx_bwrcd_mem_mem_lsb_get(parm[1].value.unumber, &mem_lsb);
        bdmf_session_print(session, "sfc_ls = %u (0x%x)\n", mem_lsb.sfc_ls, mem_lsb.sfc_ls);
        bdmf_session_print(session, "hec_ok = %u (0x%x)\n", mem_lsb.hec_ok, mem_lsb.hec_ok);
        bdmf_session_print(session, "bprofile = %u (0x%x)\n", mem_lsb.bprofile, mem_lsb.bprofile);
        bdmf_session_print(session, "fwi = %u (0x%x)\n", mem_lsb.fwi, mem_lsb.fwi);
        bdmf_session_print(session, "ploamu = %u (0x%x)\n", mem_lsb.ploamu, mem_lsb.ploamu);
        bdmf_session_print(session, "dbru = %u (0x%x)\n", mem_lsb.dbru, mem_lsb.dbru);
        bdmf_session_print(session, "grantsize = %u (0x%x)\n", mem_lsb.grantsize, mem_lsb.grantsize);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_hsp_rx_bwrcd_mem_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    bdmf_error_t err = BDMF_ERR_OK;

    {
        uint32_t mem_msb_table=gtmv(m, 10);
        uint16_t starttime=gtmv(m, 16);
        uint16_t allocid=gtmv(m, 14);
        if(!err) ag_drv_hsp_rx_bwrcd_mem_mem_msb_get( mem_msb_table, &starttime, &allocid);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwrcd_mem_mem_msb_get( %u %u %u)\n", mem_msb_table, starttime, allocid);
    }
    {
        uint32_t mem_lsb_table=gtmv(m, 10);
        hsp_rx_bwrcd_mem_mem_lsb mem_lsb = {.sfc_ls=gtmv(m, 10), .hec_ok=gtmv(m, 1), .bprofile=gtmv(m, 2), .fwi=gtmv(m, 1), .ploamu=gtmv(m, 1), .dbru=gtmv(m, 1), .grantsize=gtmv(m, 16)};
        if(!err) ag_drv_hsp_rx_bwrcd_mem_mem_lsb_get( mem_lsb_table, &mem_lsb);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwrcd_mem_mem_lsb_get( %u %u %u %u %u %u %u %u)\n", mem_lsb_table, mem_lsb.sfc_ls, mem_lsb.hec_ok, mem_lsb.bprofile, mem_lsb.fwi, mem_lsb.ploamu, mem_lsb.dbru, mem_lsb.grantsize);
    }
    return err;
}

static int bcm_hsp_rx_bwrcd_mem_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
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
    case bdmf_address_mem_msb : reg = &RU_REG(HSP_RX_BWRCD_MEM, MEM_MSB); blk = &RU_BLK(HSP_RX_BWRCD_MEM); break;
    case bdmf_address_mem_lsb : reg = &RU_REG(HSP_RX_BWRCD_MEM, MEM_LSB); blk = &RU_BLK(HSP_RX_BWRCD_MEM); break;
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

bdmfmon_handle_t ag_drv_hsp_rx_bwrcd_mem_cli_init(bdmfmon_handle_t driver_dir)
{
    bdmfmon_handle_t dir;

    if ((dir = bdmfmon_dir_find(driver_dir, "hsp_rx_bwrcd_mem"))!=NULL)
        return dir;
    dir = bdmfmon_dir_add(driver_dir, "hsp_rx_bwrcd_mem", "hsp_rx_bwrcd_mem", NULL);

    {
        static bdmfmon_enum_val_t selector_table[] = {
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "set", "set", bcm_hsp_rx_bwrcd_mem_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t set_mem_msb[]={
            BDMFMON_MAKE_PARM("mem_msb_table", "mem_msb_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_mem_lsb[]={
            BDMFMON_MAKE_PARM("mem_lsb_table", "mem_lsb_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="mem_msb", .val=cli_hsp_rx_bwrcd_mem_mem_msb, .parms=set_mem_msb },
            { .name="mem_lsb", .val=cli_hsp_rx_bwrcd_mem_mem_lsb, .parms=set_mem_lsb },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_hsp_rx_bwrcd_mem_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name="low" , .val=bdmf_test_method_low },
            { .name="mid" , .val=bdmf_test_method_mid },
            { .name="high" , .val=bdmf_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "test", "test", bcm_hsp_rx_bwrcd_mem_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name="MEM_MSB" , .val=bdmf_address_mem_msb },
            { .name="MEM_LSB" , .val=bdmf_address_mem_lsb },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "address", "address", bcm_hsp_rx_bwrcd_mem_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
    return dir;
}
#endif /* USE_BDMF_SHELL */

