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
#include "drv_wan50_pfb_wan50_if_tx_mac_config_ag.h"
bdmf_error_t ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_mactype_set(bdmf_boolean protocol, bdmf_boolean rate)
{
    uint32_t reg_wan_pfb_if_tx_mac_cfg_mactype=0;

#ifdef VALIDATE_PARMS
    if((protocol >= _1BITS_MAX_VAL_) ||
       (rate >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_wan_pfb_if_tx_mac_cfg_mactype = RU_FIELD_SET(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_MACTYPE, PROTOCOL, reg_wan_pfb_if_tx_mac_cfg_mactype, protocol);
    reg_wan_pfb_if_tx_mac_cfg_mactype = RU_FIELD_SET(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_MACTYPE, RATE, reg_wan_pfb_if_tx_mac_cfg_mactype, rate);

    RU_REG_WRITE(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_MACTYPE, reg_wan_pfb_if_tx_mac_cfg_mactype);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_mactype_get(bdmf_boolean *protocol, bdmf_boolean *rate)
{
    uint32_t reg_wan_pfb_if_tx_mac_cfg_mactype=0;

#ifdef VALIDATE_PARMS
    if(!protocol || !rate)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_MACTYPE, reg_wan_pfb_if_tx_mac_cfg_mactype);

    *protocol = RU_FIELD_GET(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_MACTYPE, PROTOCOL, reg_wan_pfb_if_tx_mac_cfg_mactype);
    *rate = RU_FIELD_GET(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_MACTYPE, RATE, reg_wan_pfb_if_tx_mac_cfg_mactype);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_fecrdtthr_set(uint16_t data_thr, uint16_t pd_thr)
{
    uint32_t reg_wan_pfb_if_tx_mac_cfg_fecrdtthr=0;

#ifdef VALIDATE_PARMS
#endif

    reg_wan_pfb_if_tx_mac_cfg_fecrdtthr = RU_FIELD_SET(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR, DATA_THR, reg_wan_pfb_if_tx_mac_cfg_fecrdtthr, data_thr);
    reg_wan_pfb_if_tx_mac_cfg_fecrdtthr = RU_FIELD_SET(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR, PD_THR, reg_wan_pfb_if_tx_mac_cfg_fecrdtthr, pd_thr);

    RU_REG_WRITE(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR, reg_wan_pfb_if_tx_mac_cfg_fecrdtthr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_fecrdtthr_get(uint16_t *data_thr, uint16_t *pd_thr)
{
    uint32_t reg_wan_pfb_if_tx_mac_cfg_fecrdtthr=0;

#ifdef VALIDATE_PARMS
    if(!data_thr || !pd_thr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR, reg_wan_pfb_if_tx_mac_cfg_fecrdtthr);

    *data_thr = RU_FIELD_GET(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR, DATA_THR, reg_wan_pfb_if_tx_mac_cfg_fecrdtthr);
    *pd_thr = RU_FIELD_GET(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR, PD_THR, reg_wan_pfb_if_tx_mac_cfg_fecrdtthr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_fecrdttimer_set(uint16_t timer)
{
    uint32_t reg_wan_pfb_if_tx_mac_cfg_fecrdttimer=0;

#ifdef VALIDATE_PARMS
#endif

    reg_wan_pfb_if_tx_mac_cfg_fecrdttimer = RU_FIELD_SET(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER, TIMER, reg_wan_pfb_if_tx_mac_cfg_fecrdttimer, timer);

    RU_REG_WRITE(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER, reg_wan_pfb_if_tx_mac_cfg_fecrdttimer);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_fecrdttimer_get(uint16_t *timer)
{
    uint32_t reg_wan_pfb_if_tx_mac_cfg_fecrdttimer=0;

#ifdef VALIDATE_PARMS
    if(!timer)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER, reg_wan_pfb_if_tx_mac_cfg_fecrdttimer);

    *timer = RU_FIELD_GET(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER, TIMER, reg_wan_pfb_if_tx_mac_cfg_fecrdttimer);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_allocfilter_set(uint16_t mintslot)
{
    uint32_t reg_wan_pfb_if_tx_mac_cfg_allocfilter=0;

#ifdef VALIDATE_PARMS
#endif

    reg_wan_pfb_if_tx_mac_cfg_allocfilter = RU_FIELD_SET(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER, MINTSLOT, reg_wan_pfb_if_tx_mac_cfg_allocfilter, mintslot);

    RU_REG_WRITE(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER, reg_wan_pfb_if_tx_mac_cfg_allocfilter);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_allocfilter_get(uint16_t *mintslot)
{
    uint32_t reg_wan_pfb_if_tx_mac_cfg_allocfilter=0;

#ifdef VALIDATE_PARMS
    if(!mintslot)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER, reg_wan_pfb_if_tx_mac_cfg_allocfilter);

    *mintslot = RU_FIELD_GET(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER, MINTSLOT, reg_wan_pfb_if_tx_mac_cfg_allocfilter);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_flush_set(uint8_t tcont, bdmf_boolean en)
{
    uint32_t reg_wan_pfb_if_tx_mac_cfg_flush=0;

#ifdef VALIDATE_PARMS
    if((tcont >= _6BITS_MAX_VAL_) ||
       (en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_wan_pfb_if_tx_mac_cfg_flush = RU_FIELD_SET(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_FLUSH, TCONT, reg_wan_pfb_if_tx_mac_cfg_flush, tcont);
    reg_wan_pfb_if_tx_mac_cfg_flush = RU_FIELD_SET(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_FLUSH, EN, reg_wan_pfb_if_tx_mac_cfg_flush, en);

    RU_REG_WRITE(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_FLUSH, reg_wan_pfb_if_tx_mac_cfg_flush);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_flush_get(uint8_t *tcont, bdmf_boolean *en)
{
    uint32_t reg_wan_pfb_if_tx_mac_cfg_flush=0;

#ifdef VALIDATE_PARMS
    if(!tcont || !en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_FLUSH, reg_wan_pfb_if_tx_mac_cfg_flush);

    *tcont = RU_FIELD_GET(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_FLUSH, TCONT, reg_wan_pfb_if_tx_mac_cfg_flush);
    *en = RU_FIELD_GET(0, WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_FLUSH, EN, reg_wan_pfb_if_tx_mac_cfg_flush);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL
enum
{
    BDMF_wan_pfb_if_tx_mac_cfg_mactype,
    BDMF_wan_pfb_if_tx_mac_cfg_fecrdtthr,
    BDMF_wan_pfb_if_tx_mac_cfg_fecrdttimer,
    BDMF_wan_pfb_if_tx_mac_cfg_allocfilter,
    BDMF_wan_pfb_if_tx_mac_cfg_flush,
};

typedef enum
{
    bdmf_address_wan_pfb_if_tx_mac_cfg_mactype,
    bdmf_address_wan_pfb_if_tx_mac_cfg_fecrdtthr,
    bdmf_address_wan_pfb_if_tx_mac_cfg_fecrdttimer,
    bdmf_address_wan_pfb_if_tx_mac_cfg_allocfilter,
    bdmf_address_wan_pfb_if_tx_mac_cfg_flush,
}
bdmf_address;

static int bcm_wan50_if_tx_mac_config_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_wan_pfb_if_tx_mac_cfg_mactype:
        err = ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_mactype_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_wan_pfb_if_tx_mac_cfg_fecrdtthr:
        err = ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_fecrdtthr_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_wan_pfb_if_tx_mac_cfg_fecrdttimer:
        err = ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_fecrdttimer_set(parm[1].value.unumber);
        break;
    case BDMF_wan_pfb_if_tx_mac_cfg_allocfilter:
        err = ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_allocfilter_set(parm[1].value.unumber);
        break;
    case BDMF_wan_pfb_if_tx_mac_cfg_flush:
        err = ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_flush_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_wan50_if_tx_mac_config_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_wan_pfb_if_tx_mac_cfg_mactype:
    {
        bdmf_boolean protocol;
        bdmf_boolean rate;
        err = ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_mactype_get(&protocol, &rate);
        bdmf_session_print(session, "protocol = %u = 0x%x\n", protocol, protocol);
        bdmf_session_print(session, "rate = %u = 0x%x\n", rate, rate);
        break;
    }
    case BDMF_wan_pfb_if_tx_mac_cfg_fecrdtthr:
    {
        uint16_t data_thr;
        uint16_t pd_thr;
        err = ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_fecrdtthr_get(&data_thr, &pd_thr);
        bdmf_session_print(session, "data_thr = %u = 0x%x\n", data_thr, data_thr);
        bdmf_session_print(session, "pd_thr = %u = 0x%x\n", pd_thr, pd_thr);
        break;
    }
    case BDMF_wan_pfb_if_tx_mac_cfg_fecrdttimer:
    {
        uint16_t timer;
        err = ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_fecrdttimer_get(&timer);
        bdmf_session_print(session, "timer = %u = 0x%x\n", timer, timer);
        break;
    }
    case BDMF_wan_pfb_if_tx_mac_cfg_allocfilter:
    {
        uint16_t mintslot;
        err = ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_allocfilter_get(&mintslot);
        bdmf_session_print(session, "mintslot = %u = 0x%x\n", mintslot, mintslot);
        break;
    }
    case BDMF_wan_pfb_if_tx_mac_cfg_flush:
    {
        uint8_t tcont;
        bdmf_boolean en;
        err = ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_flush_get(&tcont, &en);
        bdmf_session_print(session, "tcont = %u = 0x%x\n", tcont, tcont);
        bdmf_session_print(session, "en = %u = 0x%x\n", en, en);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_wan50_if_tx_mac_config_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    bdmf_error_t err = BDMF_ERR_OK;

    {
        bdmf_boolean protocol=gtmv(m, 1);
        bdmf_boolean rate=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_mactype_set( %u %u)\n", protocol, rate);
        if(!err) ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_mactype_set(protocol, rate);
        if(!err) ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_mactype_get( &protocol, &rate);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_mactype_get( %u %u)\n", protocol, rate);
        if(err || protocol!=gtmv(m, 1) || rate!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t data_thr=gtmv(m, 16);
        uint16_t pd_thr=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_fecrdtthr_set( %u %u)\n", data_thr, pd_thr);
        if(!err) ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_fecrdtthr_set(data_thr, pd_thr);
        if(!err) ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_fecrdtthr_get( &data_thr, &pd_thr);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_fecrdtthr_get( %u %u)\n", data_thr, pd_thr);
        if(err || data_thr!=gtmv(m, 16) || pd_thr!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t timer=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_fecrdttimer_set( %u)\n", timer);
        if(!err) ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_fecrdttimer_set(timer);
        if(!err) ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_fecrdttimer_get( &timer);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_fecrdttimer_get( %u)\n", timer);
        if(err || timer!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t mintslot=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_allocfilter_set( %u)\n", mintslot);
        if(!err) ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_allocfilter_set(mintslot);
        if(!err) ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_allocfilter_get( &mintslot);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_allocfilter_get( %u)\n", mintslot);
        if(err || mintslot!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t tcont=gtmv(m, 6);
        bdmf_boolean en=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_flush_set( %u %u)\n", tcont, en);
        if(!err) ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_flush_set(tcont, en);
        if(!err) ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_flush_get( &tcont, &en);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_if_tx_mac_config_wan_pfb_if_tx_mac_cfg_flush_get( %u %u)\n", tcont, en);
        if(err || tcont!=gtmv(m, 6) || en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    return err;
}

static int bcm_wan50_if_tx_mac_config_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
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
    case bdmf_address_wan_pfb_if_tx_mac_cfg_mactype : reg = &RU_REG(WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_MACTYPE); blk = &RU_BLK(WAN50_IF_TX_MAC_CONFIG); break;
    case bdmf_address_wan_pfb_if_tx_mac_cfg_fecrdtthr : reg = &RU_REG(WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR); blk = &RU_BLK(WAN50_IF_TX_MAC_CONFIG); break;
    case bdmf_address_wan_pfb_if_tx_mac_cfg_fecrdttimer : reg = &RU_REG(WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER); blk = &RU_BLK(WAN50_IF_TX_MAC_CONFIG); break;
    case bdmf_address_wan_pfb_if_tx_mac_cfg_allocfilter : reg = &RU_REG(WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER); blk = &RU_BLK(WAN50_IF_TX_MAC_CONFIG); break;
    case bdmf_address_wan_pfb_if_tx_mac_cfg_flush : reg = &RU_REG(WAN50_IF_TX_MAC_CONFIG, WAN_PFB_IF_TX_MAC_CFG_FLUSH); blk = &RU_BLK(WAN50_IF_TX_MAC_CONFIG); break;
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

bdmfmon_handle_t ag_drv_wan50_if_tx_mac_config_cli_init(bdmfmon_handle_t driver_dir)
{
    bdmfmon_handle_t dir;

    if ((dir = bdmfmon_dir_find(driver_dir, "wan50_if_tx_mac_config"))!=NULL)
        return dir;
    dir = bdmfmon_dir_add(driver_dir, "wan50_if_tx_mac_config", "wan50_if_tx_mac_config", NULL);

    {
        static bdmfmon_cmd_parm_t set_wan_pfb_if_tx_mac_cfg_mactype[]={
            BDMFMON_MAKE_PARM("protocol", "protocol", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("rate", "rate", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_wan_pfb_if_tx_mac_cfg_fecrdtthr[]={
            BDMFMON_MAKE_PARM("data_thr", "data_thr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("pd_thr", "pd_thr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_wan_pfb_if_tx_mac_cfg_fecrdttimer[]={
            BDMFMON_MAKE_PARM("timer", "timer", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_wan_pfb_if_tx_mac_cfg_allocfilter[]={
            BDMFMON_MAKE_PARM("mintslot", "mintslot", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_wan_pfb_if_tx_mac_cfg_flush[]={
            BDMFMON_MAKE_PARM("tcont", "tcont", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("en", "en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="wan_pfb_if_tx_mac_cfg_mactype", .val=BDMF_wan_pfb_if_tx_mac_cfg_mactype, .parms=set_wan_pfb_if_tx_mac_cfg_mactype },
            { .name="wan_pfb_if_tx_mac_cfg_fecrdtthr", .val=BDMF_wan_pfb_if_tx_mac_cfg_fecrdtthr, .parms=set_wan_pfb_if_tx_mac_cfg_fecrdtthr },
            { .name="wan_pfb_if_tx_mac_cfg_fecrdttimer", .val=BDMF_wan_pfb_if_tx_mac_cfg_fecrdttimer, .parms=set_wan_pfb_if_tx_mac_cfg_fecrdttimer },
            { .name="wan_pfb_if_tx_mac_cfg_allocfilter", .val=BDMF_wan_pfb_if_tx_mac_cfg_allocfilter, .parms=set_wan_pfb_if_tx_mac_cfg_allocfilter },
            { .name="wan_pfb_if_tx_mac_cfg_flush", .val=BDMF_wan_pfb_if_tx_mac_cfg_flush, .parms=set_wan_pfb_if_tx_mac_cfg_flush },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "set", "set", bcm_wan50_if_tx_mac_config_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t set_default[]={
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="wan_pfb_if_tx_mac_cfg_mactype", .val=BDMF_wan_pfb_if_tx_mac_cfg_mactype, .parms=set_default },
            { .name="wan_pfb_if_tx_mac_cfg_fecrdtthr", .val=BDMF_wan_pfb_if_tx_mac_cfg_fecrdtthr, .parms=set_default },
            { .name="wan_pfb_if_tx_mac_cfg_fecrdttimer", .val=BDMF_wan_pfb_if_tx_mac_cfg_fecrdttimer, .parms=set_default },
            { .name="wan_pfb_if_tx_mac_cfg_allocfilter", .val=BDMF_wan_pfb_if_tx_mac_cfg_allocfilter, .parms=set_default },
            { .name="wan_pfb_if_tx_mac_cfg_flush", .val=BDMF_wan_pfb_if_tx_mac_cfg_flush, .parms=set_default },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_wan50_if_tx_mac_config_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name="low" , .val=bdmf_test_method_low },
            { .name="mid" , .val=bdmf_test_method_mid },
            { .name="high" , .val=bdmf_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "test", "test", bcm_wan50_if_tx_mac_config_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name="WAN_PFB_IF_TX_MAC_CFG_MACTYPE" , .val=bdmf_address_wan_pfb_if_tx_mac_cfg_mactype },
            { .name="WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR" , .val=bdmf_address_wan_pfb_if_tx_mac_cfg_fecrdtthr },
            { .name="WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER" , .val=bdmf_address_wan_pfb_if_tx_mac_cfg_fecrdttimer },
            { .name="WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER" , .val=bdmf_address_wan_pfb_if_tx_mac_cfg_allocfilter },
            { .name="WAN_PFB_IF_TX_MAC_CFG_FLUSH" , .val=bdmf_address_wan_pfb_if_tx_mac_cfg_flush },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "address", "address", bcm_wan50_if_tx_mac_config_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
    return dir;
}
#endif /* USE_BDMF_SHELL */

