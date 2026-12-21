/*
   Copyright (c) 2026 Broadcom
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


#include "xrdp_drv_drivers_common_ag.h"
#include "xrdp_drv_crdp_ds_cmn_bbh_tx_ag.h"

#define BLOCK_ADDR_COUNT_BITS 0
#define BLOCK_ADDR_COUNT (1<<BLOCK_ADDR_COUNT_BITS)

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_mac_type_set(uint8_t bbh_id, uint8_t zero, uint8_t type)
{
    uint32_t reg_common_configurations_mactype = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (zero >= 8) ||
       (type >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, zero, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MACTYPE, reg_common_configurations_mactype);

    reg_common_configurations_mactype = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MACTYPE, TYPE, reg_common_configurations_mactype, type);

    RU_REG_RAM_WRITE(bbh_id, zero, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MACTYPE, reg_common_configurations_mactype);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_mac_type_get(uint8_t bbh_id, uint8_t zero, uint8_t *type)
{
    uint32_t reg_common_configurations_mactype;

#ifdef VALIDATE_PARMS
    if (!type)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (zero >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, zero, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MACTYPE, reg_common_configurations_mactype);

    *type = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MACTYPE, TYPE, reg_common_configurations_mactype);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ddrbyte_get(uint8_t bbh_id, uint32_t *ddrbyte)
{
    uint32_t reg_debug_counters_txddrbyte;

#ifdef VALIDATE_PARMS
    if (!ddrbyte)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_TXDDRBYTE, reg_debug_counters_txddrbyte);

    *ddrbyte = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_TXDDRBYTE, DDRBYTE, reg_debug_counters_txddrbyte);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbcfg_tx_set(uint8_t bbh_id, uint16_t sbpmsrc, uint16_t fpmsrc)
{
    uint32_t reg_common_configurations_bbcfg_tx = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (sbpmsrc >= _9BITS_MAX_VAL_) ||
       (fpmsrc >= _9BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_bbcfg_tx = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBCFG_TX, SBPMSRC, reg_common_configurations_bbcfg_tx, sbpmsrc);
    reg_common_configurations_bbcfg_tx = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBCFG_TX, FPMSRC, reg_common_configurations_bbcfg_tx, fpmsrc);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBCFG_TX, reg_common_configurations_bbcfg_tx);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbcfg_tx_get(uint8_t bbh_id, uint16_t *sbpmsrc, uint16_t *fpmsrc)
{
    uint32_t reg_common_configurations_bbcfg_tx;

#ifdef VALIDATE_PARMS
    if (!sbpmsrc || !fpmsrc)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBCFG_TX, reg_common_configurations_bbcfg_tx);

    *sbpmsrc = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBCFG_TX, SBPMSRC, reg_common_configurations_bbcfg_tx);
    *fpmsrc = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBCFG_TX, FPMSRC, reg_common_configurations_bbcfg_tx);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_sbpmcfg_set(uint8_t bbh_id, const crdp_ds_cmn_bbh_tx_common_configurations_sbpmcfg *common_configurations_sbpmcfg)
{
    uint32_t reg_common_configurations_sbpmcfg = 0;

#ifdef VALIDATE_PARMS
    if(!common_configurations_sbpmcfg)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (common_configurations_sbpmcfg->freenocntxt >= _1BITS_MAX_VAL_) ||
       (common_configurations_sbpmcfg->mc_type_3 >= _1BITS_MAX_VAL_) ||
       (common_configurations_sbpmcfg->mc_type_2 >= _1BITS_MAX_VAL_) ||
       (common_configurations_sbpmcfg->second_bn_dis >= _1BITS_MAX_VAL_) ||
       (common_configurations_sbpmcfg->bufsize >= _1BITS_MAX_VAL_) ||
       (common_configurations_sbpmcfg->enrrspread >= _1BITS_MAX_VAL_) ||
       (common_configurations_sbpmcfg->maxgn >= _5BITS_MAX_VAL_) ||
       (common_configurations_sbpmcfg->listfreetimer >= _10BITS_MAX_VAL_) ||
       (common_configurations_sbpmcfg->listfreethr >= _3BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_sbpmcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, FREENOCNTXT, reg_common_configurations_sbpmcfg, common_configurations_sbpmcfg->freenocntxt);
    reg_common_configurations_sbpmcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, MC_TYPE_3, reg_common_configurations_sbpmcfg, common_configurations_sbpmcfg->mc_type_3);
    reg_common_configurations_sbpmcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, MC_TYPE_2, reg_common_configurations_sbpmcfg, common_configurations_sbpmcfg->mc_type_2);
    reg_common_configurations_sbpmcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, SECOND_BN_DIS, reg_common_configurations_sbpmcfg, common_configurations_sbpmcfg->second_bn_dis);
    reg_common_configurations_sbpmcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, BUFSIZE, reg_common_configurations_sbpmcfg, common_configurations_sbpmcfg->bufsize);
    reg_common_configurations_sbpmcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, ENRRSPREAD, reg_common_configurations_sbpmcfg, common_configurations_sbpmcfg->enrrspread);
    reg_common_configurations_sbpmcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, MAXGN, reg_common_configurations_sbpmcfg, common_configurations_sbpmcfg->maxgn);
    reg_common_configurations_sbpmcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, LISTFREETIMER, reg_common_configurations_sbpmcfg, common_configurations_sbpmcfg->listfreetimer);
    reg_common_configurations_sbpmcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, LISTFREETHR, reg_common_configurations_sbpmcfg, common_configurations_sbpmcfg->listfreethr);
    reg_common_configurations_sbpmcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, SMID, reg_common_configurations_sbpmcfg, common_configurations_sbpmcfg->smid);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, reg_common_configurations_sbpmcfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_sbpmcfg_get(uint8_t bbh_id, crdp_ds_cmn_bbh_tx_common_configurations_sbpmcfg *common_configurations_sbpmcfg)
{
    uint32_t reg_common_configurations_sbpmcfg;

#ifdef VALIDATE_PARMS
    if (!common_configurations_sbpmcfg)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, reg_common_configurations_sbpmcfg);

    common_configurations_sbpmcfg->freenocntxt = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, FREENOCNTXT, reg_common_configurations_sbpmcfg);
    common_configurations_sbpmcfg->mc_type_3 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, MC_TYPE_3, reg_common_configurations_sbpmcfg);
    common_configurations_sbpmcfg->mc_type_2 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, MC_TYPE_2, reg_common_configurations_sbpmcfg);
    common_configurations_sbpmcfg->second_bn_dis = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, SECOND_BN_DIS, reg_common_configurations_sbpmcfg);
    common_configurations_sbpmcfg->bufsize = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, BUFSIZE, reg_common_configurations_sbpmcfg);
    common_configurations_sbpmcfg->enrrspread = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, ENRRSPREAD, reg_common_configurations_sbpmcfg);
    common_configurations_sbpmcfg->maxgn = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, MAXGN, reg_common_configurations_sbpmcfg);
    common_configurations_sbpmcfg->listfreetimer = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, LISTFREETIMER, reg_common_configurations_sbpmcfg);
    common_configurations_sbpmcfg->listfreethr = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, LISTFREETHR, reg_common_configurations_sbpmcfg);
    common_configurations_sbpmcfg->smid = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG, SMID, reg_common_configurations_sbpmcfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbsrcid_set(uint8_t bbh_id, uint16_t bbsrcid, bdmf_boolean byp)
{
    uint32_t reg_common_configurations_bbsrcid = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (bbsrcid >= _9BITS_MAX_VAL_) ||
       (byp >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_bbsrcid = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBSRCID, BBSRCID, reg_common_configurations_bbsrcid, bbsrcid);
    reg_common_configurations_bbsrcid = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBSRCID, BYP, reg_common_configurations_bbsrcid, byp);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBSRCID, reg_common_configurations_bbsrcid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbsrcid_get(uint8_t bbh_id, uint16_t *bbsrcid, bdmf_boolean *byp)
{
    uint32_t reg_common_configurations_bbsrcid;

#ifdef VALIDATE_PARMS
    if (!bbsrcid || !byp)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBSRCID, reg_common_configurations_bbsrcid);

    *bbsrcid = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBSRCID, BBSRCID, reg_common_configurations_bbsrcid);
    *byp = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBSRCID, BYP, reg_common_configurations_bbsrcid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrcfg_tx_set(uint8_t bbh_id, uint8_t bufsize0, uint8_t bufsize1, uint8_t hnsize)
{
    uint32_t reg_common_configurations_ddrcfg_tx = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (bufsize0 >= _3BITS_MAX_VAL_) ||
       (bufsize1 >= _3BITS_MAX_VAL_) ||
       (hnsize >= _7BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_ddrcfg_tx = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DDRCFG_TX, BUFSIZE0, reg_common_configurations_ddrcfg_tx, bufsize0);
    reg_common_configurations_ddrcfg_tx = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DDRCFG_TX, BUFSIZE1, reg_common_configurations_ddrcfg_tx, bufsize1);
    reg_common_configurations_ddrcfg_tx = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DDRCFG_TX, HNSIZE, reg_common_configurations_ddrcfg_tx, hnsize);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DDRCFG_TX, reg_common_configurations_ddrcfg_tx);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrcfg_tx_get(uint8_t bbh_id, uint8_t *bufsize0, uint8_t *bufsize1, uint8_t *hnsize)
{
    uint32_t reg_common_configurations_ddrcfg_tx;

#ifdef VALIDATE_PARMS
    if (!bufsize0 || !bufsize1 || !hnsize)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DDRCFG_TX, reg_common_configurations_ddrcfg_tx);

    *bufsize0 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DDRCFG_TX, BUFSIZE0, reg_common_configurations_ddrcfg_tx);
    *bufsize1 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DDRCFG_TX, BUFSIZE1, reg_common_configurations_ddrcfg_tx);
    *hnsize = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DDRCFG_TX, HNSIZE, reg_common_configurations_ddrcfg_tx);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_pdrnrcfg_set(uint8_t bbh_id, uint8_t pd_rnr_cfg_index, uint16_t wkpaddr, uint8_t task, uint16_t bbsrcid)
{
    uint32_t reg_common_configurations_pdrnrcfg = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (pd_rnr_cfg_index >= 8) ||
       (task >= _4BITS_MAX_VAL_) ||
       (bbsrcid >= _9BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_pdrnrcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_PDRNRCFG, WKPADDR, reg_common_configurations_pdrnrcfg, wkpaddr);
    reg_common_configurations_pdrnrcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_PDRNRCFG, TASK, reg_common_configurations_pdrnrcfg, task);
    reg_common_configurations_pdrnrcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_PDRNRCFG, BBSRCID, reg_common_configurations_pdrnrcfg, bbsrcid);

    RU_REG_RAM_WRITE(bbh_id, pd_rnr_cfg_index, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_PDRNRCFG, reg_common_configurations_pdrnrcfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_pdrnrcfg_get(uint8_t bbh_id, uint8_t pd_rnr_cfg_index, uint16_t *wkpaddr, uint8_t *task, uint16_t *bbsrcid)
{
    uint32_t reg_common_configurations_pdrnrcfg;

#ifdef VALIDATE_PARMS
    if (!wkpaddr || !task || !bbsrcid)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (pd_rnr_cfg_index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, pd_rnr_cfg_index, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_PDRNRCFG, reg_common_configurations_pdrnrcfg);

    *wkpaddr = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_PDRNRCFG, WKPADDR, reg_common_configurations_pdrnrcfg);
    *task = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_PDRNRCFG, TASK, reg_common_configurations_pdrnrcfg);
    *bbsrcid = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_PDRNRCFG, BBSRCID, reg_common_configurations_pdrnrcfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_txrstcmd_set(uint8_t bbh_id, const crdp_ds_cmn_bbh_tx_common_configurations_txrstcmd *common_configurations_txrstcmd)
{
    uint32_t reg_common_configurations_txrstcmd = 0;

#ifdef VALIDATE_PARMS
    if(!common_configurations_txrstcmd)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (common_configurations_txrstcmd->cntxtrst >= _1BITS_MAX_VAL_) ||
       (common_configurations_txrstcmd->pdfiforst >= _1BITS_MAX_VAL_) ||
       (common_configurations_txrstcmd->bpmfiforst >= _1BITS_MAX_VAL_) ||
       (common_configurations_txrstcmd->sbpmfiforst >= _1BITS_MAX_VAL_) ||
       (common_configurations_txrstcmd->ddrfiforst >= _1BITS_MAX_VAL_) ||
       (common_configurations_txrstcmd->sramfiforst >= _1BITS_MAX_VAL_) ||
       (common_configurations_txrstcmd->skbptrrst >= _1BITS_MAX_VAL_) ||
       (common_configurations_txrstcmd->gnxtfiforst >= _1BITS_MAX_VAL_) ||
       (common_configurations_txrstcmd->fbnfiforst >= _1BITS_MAX_VAL_) ||
       (common_configurations_txrstcmd->port >= _3BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_txrstcmd = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, CNTXTRST, reg_common_configurations_txrstcmd, common_configurations_txrstcmd->cntxtrst);
    reg_common_configurations_txrstcmd = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, PDFIFORST, reg_common_configurations_txrstcmd, common_configurations_txrstcmd->pdfiforst);
    reg_common_configurations_txrstcmd = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, BPMFIFORST, reg_common_configurations_txrstcmd, common_configurations_txrstcmd->bpmfiforst);
    reg_common_configurations_txrstcmd = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, SBPMFIFORST, reg_common_configurations_txrstcmd, common_configurations_txrstcmd->sbpmfiforst);
    reg_common_configurations_txrstcmd = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, DDRFIFORST, reg_common_configurations_txrstcmd, common_configurations_txrstcmd->ddrfiforst);
    reg_common_configurations_txrstcmd = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, SRAMFIFORST, reg_common_configurations_txrstcmd, common_configurations_txrstcmd->sramfiforst);
    reg_common_configurations_txrstcmd = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, SKBPTRRST, reg_common_configurations_txrstcmd, common_configurations_txrstcmd->skbptrrst);
    reg_common_configurations_txrstcmd = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, GNXTFIFORST, reg_common_configurations_txrstcmd, common_configurations_txrstcmd->gnxtfiforst);
    reg_common_configurations_txrstcmd = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, FBNFIFORST, reg_common_configurations_txrstcmd, common_configurations_txrstcmd->fbnfiforst);
    reg_common_configurations_txrstcmd = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, PORT, reg_common_configurations_txrstcmd, common_configurations_txrstcmd->port);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, reg_common_configurations_txrstcmd);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_txrstcmd_get(uint8_t bbh_id, crdp_ds_cmn_bbh_tx_common_configurations_txrstcmd *common_configurations_txrstcmd)
{
    uint32_t reg_common_configurations_txrstcmd;

#ifdef VALIDATE_PARMS
    if (!common_configurations_txrstcmd)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, reg_common_configurations_txrstcmd);

    common_configurations_txrstcmd->cntxtrst = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, CNTXTRST, reg_common_configurations_txrstcmd);
    common_configurations_txrstcmd->pdfiforst = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, PDFIFORST, reg_common_configurations_txrstcmd);
    common_configurations_txrstcmd->bpmfiforst = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, BPMFIFORST, reg_common_configurations_txrstcmd);
    common_configurations_txrstcmd->sbpmfiforst = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, SBPMFIFORST, reg_common_configurations_txrstcmd);
    common_configurations_txrstcmd->ddrfiforst = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, DDRFIFORST, reg_common_configurations_txrstcmd);
    common_configurations_txrstcmd->sramfiforst = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, SRAMFIFORST, reg_common_configurations_txrstcmd);
    common_configurations_txrstcmd->skbptrrst = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, SKBPTRRST, reg_common_configurations_txrstcmd);
    common_configurations_txrstcmd->gnxtfiforst = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, GNXTFIFORST, reg_common_configurations_txrstcmd);
    common_configurations_txrstcmd->fbnfiforst = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, FBNFIFORST, reg_common_configurations_txrstcmd);
    common_configurations_txrstcmd->port = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD, PORT, reg_common_configurations_txrstcmd);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_dbgsel_set(uint8_t bbh_id, uint8_t dbgsel)
{
    uint32_t reg_common_configurations_dbgsel = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (dbgsel >= _6BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_dbgsel = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DBGSEL, DBGSEL, reg_common_configurations_dbgsel, dbgsel);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DBGSEL, reg_common_configurations_dbgsel);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_dbgsel_get(uint8_t bbh_id, uint8_t *dbgsel)
{
    uint32_t reg_common_configurations_dbgsel;

#ifdef VALIDATE_PARMS
    if (!dbgsel)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DBGSEL, reg_common_configurations_dbgsel);

    *dbgsel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DBGSEL, DBGSEL, reg_common_configurations_dbgsel);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_clk_gate_cntrl_set(uint8_t bbh_id, const crdp_ds_cmn_bbh_tx_common_configurations_clk_gate_cntrl *common_configurations_clk_gate_cntrl)
{
    uint32_t reg_common_configurations_clk_gate_cntrl = 0;

#ifdef VALIDATE_PARMS
    if(!common_configurations_clk_gate_cntrl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (common_configurations_clk_gate_cntrl->bypass_clk_gate >= _1BITS_MAX_VAL_) ||
       (common_configurations_clk_gate_cntrl->keep_alive_en >= _1BITS_MAX_VAL_) ||
       (common_configurations_clk_gate_cntrl->keep_alive_intrvl >= _3BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_clk_gate_cntrl = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_CLK_GATE_CNTRL, BYPASS_CLK_GATE, reg_common_configurations_clk_gate_cntrl, common_configurations_clk_gate_cntrl->bypass_clk_gate);
    reg_common_configurations_clk_gate_cntrl = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_CLK_GATE_CNTRL, TIMER_VAL, reg_common_configurations_clk_gate_cntrl, common_configurations_clk_gate_cntrl->timer_val);
    reg_common_configurations_clk_gate_cntrl = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_CLK_GATE_CNTRL, KEEP_ALIVE_EN, reg_common_configurations_clk_gate_cntrl, common_configurations_clk_gate_cntrl->keep_alive_en);
    reg_common_configurations_clk_gate_cntrl = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_CLK_GATE_CNTRL, KEEP_ALIVE_INTRVL, reg_common_configurations_clk_gate_cntrl, common_configurations_clk_gate_cntrl->keep_alive_intrvl);
    reg_common_configurations_clk_gate_cntrl = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_CLK_GATE_CNTRL, KEEP_ALIVE_CYC, reg_common_configurations_clk_gate_cntrl, common_configurations_clk_gate_cntrl->keep_alive_cyc);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_CLK_GATE_CNTRL, reg_common_configurations_clk_gate_cntrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_clk_gate_cntrl_get(uint8_t bbh_id, crdp_ds_cmn_bbh_tx_common_configurations_clk_gate_cntrl *common_configurations_clk_gate_cntrl)
{
    uint32_t reg_common_configurations_clk_gate_cntrl;

#ifdef VALIDATE_PARMS
    if (!common_configurations_clk_gate_cntrl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_CLK_GATE_CNTRL, reg_common_configurations_clk_gate_cntrl);

    common_configurations_clk_gate_cntrl->bypass_clk_gate = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_CLK_GATE_CNTRL, BYPASS_CLK_GATE, reg_common_configurations_clk_gate_cntrl);
    common_configurations_clk_gate_cntrl->timer_val = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_CLK_GATE_CNTRL, TIMER_VAL, reg_common_configurations_clk_gate_cntrl);
    common_configurations_clk_gate_cntrl->keep_alive_en = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_CLK_GATE_CNTRL, KEEP_ALIVE_EN, reg_common_configurations_clk_gate_cntrl);
    common_configurations_clk_gate_cntrl->keep_alive_intrvl = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_CLK_GATE_CNTRL, KEEP_ALIVE_INTRVL, reg_common_configurations_clk_gate_cntrl);
    common_configurations_clk_gate_cntrl->keep_alive_cyc = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_CLK_GATE_CNTRL, KEEP_ALIVE_CYC, reg_common_configurations_clk_gate_cntrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_gpr_set(uint8_t bbh_id, uint32_t gpr)
{
    uint32_t reg_common_configurations_gpr = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_gpr = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GPR, GPR, reg_common_configurations_gpr, gpr);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GPR, reg_common_configurations_gpr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_gpr_get(uint8_t bbh_id, uint32_t *gpr)
{
    uint32_t reg_common_configurations_gpr;

#ifdef VALIDATE_PARMS
    if (!gpr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GPR, reg_common_configurations_gpr);

    *gpr = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GPR, GPR, reg_common_configurations_gpr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_general_cfg_set(uint8_t bbh_id, const crdp_ds_cmn_bbh_tx_common_configurations_general_cfg *common_configurations_general_cfg)
{
    uint32_t reg_common_configurations_general_cfg = 0;

#ifdef VALIDATE_PARMS
    if(!common_configurations_general_cfg)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (common_configurations_general_cfg->discopycrdt >= _1BITS_MAX_VAL_) ||
       (common_configurations_general_cfg->ecnrmrk >= _1BITS_MAX_VAL_) ||
       (common_configurations_general_cfg->cntraddcrc >= _1BITS_MAX_VAL_) ||
       (common_configurations_general_cfg->crcforward >= _1BITS_MAX_VAL_) ||
       (common_configurations_general_cfg->multi_tcont >= _1BITS_MAX_VAL_) ||
       (common_configurations_general_cfg->distargetperport >= _1BITS_MAX_VAL_) ||
       (common_configurations_general_cfg->discrdtchk >= _1BITS_MAX_VAL_) ||
       (common_configurations_general_cfg->takedflt >= _1BITS_MAX_VAL_) ||
       (common_configurations_general_cfg->disfecrdtchk >= _1BITS_MAX_VAL_) ||
       (common_configurations_general_cfg->disallocarb >= _1BITS_MAX_VAL_) ||
       (common_configurations_general_cfg->usefepdonly >= _1BITS_MAX_VAL_) ||
       (common_configurations_general_cfg->consider_most_waited >= _1BITS_MAX_VAL_) ||
       (common_configurations_general_cfg->diseherr >= _1BITS_MAX_VAL_) ||
       (common_configurations_general_cfg->passmtu >= _1BITS_MAX_VAL_) ||
       (common_configurations_general_cfg->cntpertcnt >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_general_cfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, DISCOPYCRDT, reg_common_configurations_general_cfg, common_configurations_general_cfg->discopycrdt);
    reg_common_configurations_general_cfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, ECNRMRK, reg_common_configurations_general_cfg, common_configurations_general_cfg->ecnrmrk);
    reg_common_configurations_general_cfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, CNTRADDCRC, reg_common_configurations_general_cfg, common_configurations_general_cfg->cntraddcrc);
    reg_common_configurations_general_cfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, CRCFORWARD, reg_common_configurations_general_cfg, common_configurations_general_cfg->crcforward);
    reg_common_configurations_general_cfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, MULTI_TCONT, reg_common_configurations_general_cfg, common_configurations_general_cfg->multi_tcont);
    reg_common_configurations_general_cfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, DISTARGETPERPORT, reg_common_configurations_general_cfg, common_configurations_general_cfg->distargetperport);
    reg_common_configurations_general_cfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, DISCRDTCHK, reg_common_configurations_general_cfg, common_configurations_general_cfg->discrdtchk);
    reg_common_configurations_general_cfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, TAKEDFLT, reg_common_configurations_general_cfg, common_configurations_general_cfg->takedflt);
    reg_common_configurations_general_cfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, DISFECRDTCHK, reg_common_configurations_general_cfg, common_configurations_general_cfg->disfecrdtchk);
    reg_common_configurations_general_cfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, DISALLOCARB, reg_common_configurations_general_cfg, common_configurations_general_cfg->disallocarb);
    reg_common_configurations_general_cfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, USEFEPDONLY, reg_common_configurations_general_cfg, common_configurations_general_cfg->usefepdonly);
    reg_common_configurations_general_cfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, CONSIDER_MOST_WAITED, reg_common_configurations_general_cfg, common_configurations_general_cfg->consider_most_waited);
    reg_common_configurations_general_cfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, DISEHERR, reg_common_configurations_general_cfg, common_configurations_general_cfg->diseherr);
    reg_common_configurations_general_cfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, PASSMTU, reg_common_configurations_general_cfg, common_configurations_general_cfg->passmtu);
    reg_common_configurations_general_cfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, CNTPERTCNT, reg_common_configurations_general_cfg, common_configurations_general_cfg->cntpertcnt);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, reg_common_configurations_general_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_general_cfg_get(uint8_t bbh_id, crdp_ds_cmn_bbh_tx_common_configurations_general_cfg *common_configurations_general_cfg)
{
    uint32_t reg_common_configurations_general_cfg;

#ifdef VALIDATE_PARMS
    if (!common_configurations_general_cfg)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, reg_common_configurations_general_cfg);

    common_configurations_general_cfg->discopycrdt = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, DISCOPYCRDT, reg_common_configurations_general_cfg);
    common_configurations_general_cfg->ecnrmrk = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, ECNRMRK, reg_common_configurations_general_cfg);
    common_configurations_general_cfg->cntraddcrc = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, CNTRADDCRC, reg_common_configurations_general_cfg);
    common_configurations_general_cfg->crcforward = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, CRCFORWARD, reg_common_configurations_general_cfg);
    common_configurations_general_cfg->multi_tcont = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, MULTI_TCONT, reg_common_configurations_general_cfg);
    common_configurations_general_cfg->distargetperport = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, DISTARGETPERPORT, reg_common_configurations_general_cfg);
    common_configurations_general_cfg->discrdtchk = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, DISCRDTCHK, reg_common_configurations_general_cfg);
    common_configurations_general_cfg->takedflt = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, TAKEDFLT, reg_common_configurations_general_cfg);
    common_configurations_general_cfg->disfecrdtchk = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, DISFECRDTCHK, reg_common_configurations_general_cfg);
    common_configurations_general_cfg->disallocarb = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, DISALLOCARB, reg_common_configurations_general_cfg);
    common_configurations_general_cfg->usefepdonly = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, USEFEPDONLY, reg_common_configurations_general_cfg);
    common_configurations_general_cfg->consider_most_waited = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, CONSIDER_MOST_WAITED, reg_common_configurations_general_cfg);
    common_configurations_general_cfg->diseherr = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, DISEHERR, reg_common_configurations_general_cfg);
    common_configurations_general_cfg->passmtu = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, PASSMTU, reg_common_configurations_general_cfg);
    common_configurations_general_cfg->cntpertcnt = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG, CNTPERTCNT, reg_common_configurations_general_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ecncfg_set(uint8_t bbh_id, const crdp_ds_cmn_bbh_tx_common_configurations_ecncfg *common_configurations_ecncfg)
{
    uint32_t reg_common_configurations_ecncfg = 0;

#ifdef VALIDATE_PARMS
    if(!common_configurations_ecncfg)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (common_configurations_ecncfg->ecnbyteipv4 >= _5BITS_MAX_VAL_) ||
       (common_configurations_ecncfg->ecnbitipv4 >= _3BITS_MAX_VAL_) ||
       (common_configurations_ecncfg->ecnbyteipv6 >= _5BITS_MAX_VAL_) ||
       (common_configurations_ecncfg->ecnbitipv6 >= _3BITS_MAX_VAL_) ||
       (common_configurations_ecncfg->chksumbyteipv4 >= _6BITS_MAX_VAL_) ||
       (common_configurations_ecncfg->assignedqcnt >= _3BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_ecncfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ECNCFG, ECNBYTEIPV4, reg_common_configurations_ecncfg, common_configurations_ecncfg->ecnbyteipv4);
    reg_common_configurations_ecncfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ECNCFG, ECNBITIPV4, reg_common_configurations_ecncfg, common_configurations_ecncfg->ecnbitipv4);
    reg_common_configurations_ecncfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ECNCFG, ECNBYTEIPV6, reg_common_configurations_ecncfg, common_configurations_ecncfg->ecnbyteipv6);
    reg_common_configurations_ecncfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ECNCFG, ECNBITIPV6, reg_common_configurations_ecncfg, common_configurations_ecncfg->ecnbitipv6);
    reg_common_configurations_ecncfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ECNCFG, CHKSUMBYTEIPV4, reg_common_configurations_ecncfg, common_configurations_ecncfg->chksumbyteipv4);
    reg_common_configurations_ecncfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ECNCFG, ASSIGNEDQCNT, reg_common_configurations_ecncfg, common_configurations_ecncfg->assignedqcnt);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ECNCFG, reg_common_configurations_ecncfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ecncfg_get(uint8_t bbh_id, crdp_ds_cmn_bbh_tx_common_configurations_ecncfg *common_configurations_ecncfg)
{
    uint32_t reg_common_configurations_ecncfg;

#ifdef VALIDATE_PARMS
    if (!common_configurations_ecncfg)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ECNCFG, reg_common_configurations_ecncfg);

    common_configurations_ecncfg->ecnbyteipv4 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ECNCFG, ECNBYTEIPV4, reg_common_configurations_ecncfg);
    common_configurations_ecncfg->ecnbitipv4 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ECNCFG, ECNBITIPV4, reg_common_configurations_ecncfg);
    common_configurations_ecncfg->ecnbyteipv6 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ECNCFG, ECNBYTEIPV6, reg_common_configurations_ecncfg);
    common_configurations_ecncfg->ecnbitipv6 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ECNCFG, ECNBITIPV6, reg_common_configurations_ecncfg);
    common_configurations_ecncfg->chksumbyteipv4 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ECNCFG, CHKSUMBYTEIPV4, reg_common_configurations_ecncfg);
    common_configurations_ecncfg->assignedqcnt = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ECNCFG, ASSIGNEDQCNT, reg_common_configurations_ecncfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibasel_set(uint8_t bbh_id, uint8_t ddr_fpmini_basel_index, uint32_t ddrfpminibase)
{
    uint32_t reg_common_configurations_ddrfpminibasel = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (ddr_fpmini_basel_index >= 2))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_ddrfpminibasel = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DDRFPMINIBASEL, DDRFPMINIBASE, reg_common_configurations_ddrfpminibasel, ddrfpminibase);

    RU_REG_RAM_WRITE(bbh_id, ddr_fpmini_basel_index, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DDRFPMINIBASEL, reg_common_configurations_ddrfpminibasel);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibasel_get(uint8_t bbh_id, uint8_t ddr_fpmini_basel_index, uint32_t *ddrfpminibase)
{
    uint32_t reg_common_configurations_ddrfpminibasel;

#ifdef VALIDATE_PARMS
    if (!ddrfpminibase)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (ddr_fpmini_basel_index >= 2))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, ddr_fpmini_basel_index, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DDRFPMINIBASEL, reg_common_configurations_ddrfpminibasel);

    *ddrfpminibase = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DDRFPMINIBASEL, DDRFPMINIBASE, reg_common_configurations_ddrfpminibasel);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibaseh_set(uint8_t bbh_id, uint8_t ddr_fpmini_baseh_index, uint8_t ddrfpminibase)
{
    uint32_t reg_common_configurations_ddrfpminibaseh = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (ddr_fpmini_baseh_index >= 2))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_ddrfpminibaseh = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DDRFPMINIBASEH, DDRFPMINIBASE, reg_common_configurations_ddrfpminibaseh, ddrfpminibase);

    RU_REG_RAM_WRITE(bbh_id, ddr_fpmini_baseh_index, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DDRFPMINIBASEH, reg_common_configurations_ddrfpminibaseh);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibaseh_get(uint8_t bbh_id, uint8_t ddr_fpmini_baseh_index, uint8_t *ddrfpminibase)
{
    uint32_t reg_common_configurations_ddrfpminibaseh;

#ifdef VALIDATE_PARMS
    if (!ddrfpminibase)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (ddr_fpmini_baseh_index >= 2))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, ddr_fpmini_baseh_index, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DDRFPMINIBASEH, reg_common_configurations_ddrfpminibaseh);

    *ddrfpminibase = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DDRFPMINIBASEH, DDRFPMINIBASE, reg_common_configurations_ddrfpminibaseh);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdroute_set(uint8_t bbh_id, uint32_t route)
{
    uint32_t reg_common_configurations_bbovrdroute = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (route >= _25BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_bbovrdroute = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBOVRDROUTE, ROUTE, reg_common_configurations_bbovrdroute, route);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBOVRDROUTE, reg_common_configurations_bbovrdroute);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdroute_get(uint8_t bbh_id, uint32_t *route)
{
    uint32_t reg_common_configurations_bbovrdroute;

#ifdef VALIDATE_PARMS
    if (!route)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBOVRDROUTE, reg_common_configurations_bbovrdroute);

    *route = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBOVRDROUTE, ROUTE, reg_common_configurations_bbovrdroute);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdctrl_set(uint8_t bbh_id, uint16_t dest, bdmf_boolean en)
{
    uint32_t reg_common_configurations_bbovrdctrl = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (dest >= _9BITS_MAX_VAL_) ||
       (en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_bbovrdctrl = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBOVRDCTRL, DEST, reg_common_configurations_bbovrdctrl, dest);
    reg_common_configurations_bbovrdctrl = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBOVRDCTRL, EN, reg_common_configurations_bbovrdctrl, en);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBOVRDCTRL, reg_common_configurations_bbovrdctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdctrl_get(uint8_t bbh_id, uint16_t *dest, bdmf_boolean *en)
{
    uint32_t reg_common_configurations_bbovrdctrl;

#ifdef VALIDATE_PARMS
    if (!dest || !en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBOVRDCTRL, reg_common_configurations_bbovrdctrl);

    *dest = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBOVRDCTRL, DEST, reg_common_configurations_bbovrdctrl);
    *en = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBOVRDCTRL, EN, reg_common_configurations_bbovrdctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbasel_set(uint8_t bbh_id, uint8_t tm_basel_index, uint32_t ddrtmbase)
{
    uint32_t reg_common_configurations_tmbasel = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (tm_basel_index >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_tmbasel = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TMBASEL, DDRTMBASE, reg_common_configurations_tmbasel, ddrtmbase);

    RU_REG_RAM_WRITE(bbh_id, tm_basel_index, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TMBASEL, reg_common_configurations_tmbasel);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbasel_get(uint8_t bbh_id, uint8_t tm_basel_index, uint32_t *ddrtmbase)
{
    uint32_t reg_common_configurations_tmbasel;

#ifdef VALIDATE_PARMS
    if (!ddrtmbase)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (tm_basel_index >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, tm_basel_index, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TMBASEL, reg_common_configurations_tmbasel);

    *ddrtmbase = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TMBASEL, DDRTMBASE, reg_common_configurations_tmbasel);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbaseh_set(uint8_t bbh_id, uint8_t tm_baseh_index, uint8_t ddrtmbase)
{
    uint32_t reg_common_configurations_tmbaseh = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (tm_baseh_index >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_tmbaseh = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TMBASEH, DDRTMBASE, reg_common_configurations_tmbaseh, ddrtmbase);

    RU_REG_RAM_WRITE(bbh_id, tm_baseh_index, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TMBASEH, reg_common_configurations_tmbaseh);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbaseh_get(uint8_t bbh_id, uint8_t tm_baseh_index, uint8_t *ddrtmbase)
{
    uint32_t reg_common_configurations_tmbaseh;

#ifdef VALIDATE_PARMS
    if (!ddrtmbase)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (tm_baseh_index >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, tm_baseh_index, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TMBASEH, reg_common_configurations_tmbaseh);

    *ddrtmbase = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TMBASEH, DDRTMBASE, reg_common_configurations_tmbaseh);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_reorderfifosize_set(uint8_t bbh_id, uint8_t index, uint16_t size)
{
    uint32_t reg_common_configurations_reorderfifosize = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 24) ||
       (size >= _10BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_reorderfifosize = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_REORDERFIFOSIZE, SIZE, reg_common_configurations_reorderfifosize, size);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_REORDERFIFOSIZE, reg_common_configurations_reorderfifosize);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_reorderfifosize_get(uint8_t bbh_id, uint8_t index, uint16_t *size)
{
    uint32_t reg_common_configurations_reorderfifosize;

#ifdef VALIDATE_PARMS
    if (!size)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 24))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_REORDERFIFOSIZE, reg_common_configurations_reorderfifosize);

    *size = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_REORDERFIFOSIZE, SIZE, reg_common_configurations_reorderfifosize);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ubuscredits_set(uint8_t bbh_id, uint8_t index, uint8_t credits)
{
    uint32_t reg_common_configurations_ubuscredits = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 24))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_ubuscredits = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_UBUSCREDITS, CREDITS, reg_common_configurations_ubuscredits, credits);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_UBUSCREDITS, reg_common_configurations_ubuscredits);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ubuscredits_get(uint8_t bbh_id, uint8_t index, uint8_t *credits)
{
    uint32_t reg_common_configurations_ubuscredits;

#ifdef VALIDATE_PARMS
    if (!credits)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 24))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_UBUSCREDITS, reg_common_configurations_ubuscredits);

    *credits = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_UBUSCREDITS, CREDITS, reg_common_configurations_ubuscredits);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_creditinit_set(uint8_t bbh_id, uint32_t init)
{
    uint32_t reg_common_configurations_creditinit = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (init >= _24BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_creditinit = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_CREDITINIT, INIT, reg_common_configurations_creditinit, init);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_CREDITINIT, reg_common_configurations_creditinit);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_creditinit_get(uint8_t bbh_id, uint32_t *init)
{
    uint32_t reg_common_configurations_creditinit;

#ifdef VALIDATE_PARMS
    if (!init)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_CREDITINIT, reg_common_configurations_creditinit);

    *init = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_CREDITINIT, INIT, reg_common_configurations_creditinit);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_absrnrcfg_set(uint8_t bbh_id, uint16_t wkpaddr, uint8_t task, uint16_t bbsrcid, bdmf_boolean ptrrst)
{
    uint32_t reg_common_configurations_absrnrcfg = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (task >= _4BITS_MAX_VAL_) ||
       (bbsrcid >= _9BITS_MAX_VAL_) ||
       (ptrrst >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_absrnrcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ABSRNRCFG, WKPADDR, reg_common_configurations_absrnrcfg, wkpaddr);
    reg_common_configurations_absrnrcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ABSRNRCFG, TASK, reg_common_configurations_absrnrcfg, task);
    reg_common_configurations_absrnrcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ABSRNRCFG, BBSRCID, reg_common_configurations_absrnrcfg, bbsrcid);
    reg_common_configurations_absrnrcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ABSRNRCFG, PTRRST, reg_common_configurations_absrnrcfg, ptrrst);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ABSRNRCFG, reg_common_configurations_absrnrcfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_absrnrcfg_get(uint8_t bbh_id, uint16_t *wkpaddr, uint8_t *task, uint16_t *bbsrcid, bdmf_boolean *ptrrst)
{
    uint32_t reg_common_configurations_absrnrcfg;

#ifdef VALIDATE_PARMS
    if (!wkpaddr || !task || !bbsrcid || !ptrrst)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ABSRNRCFG, reg_common_configurations_absrnrcfg);

    *wkpaddr = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ABSRNRCFG, WKPADDR, reg_common_configurations_absrnrcfg);
    *task = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ABSRNRCFG, TASK, reg_common_configurations_absrnrcfg);
    *bbsrcid = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ABSRNRCFG, BBSRCID, reg_common_configurations_absrnrcfg);
    *ptrrst = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ABSRNRCFG, PTRRST, reg_common_configurations_absrnrcfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_epnonucfg_set(uint8_t bbh_id, uint8_t numofllids, bdmf_boolean acdcrc, uint8_t stscreitsinitval)
{
    uint32_t reg_common_configurations_epnonucfg = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (numofllids >= _2BITS_MAX_VAL_) ||
       (acdcrc >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_epnonucfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_EPNONUCFG, NUMOFLLIDS, reg_common_configurations_epnonucfg, numofllids);
    reg_common_configurations_epnonucfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_EPNONUCFG, ACDCRC, reg_common_configurations_epnonucfg, acdcrc);
    reg_common_configurations_epnonucfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_EPNONUCFG, STSCREITSINITVAL, reg_common_configurations_epnonucfg, stscreitsinitval);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_EPNONUCFG, reg_common_configurations_epnonucfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_epnonucfg_get(uint8_t bbh_id, uint8_t *numofllids, bdmf_boolean *acdcrc, uint8_t *stscreitsinitval)
{
    uint32_t reg_common_configurations_epnonucfg;

#ifdef VALIDATE_PARMS
    if (!numofllids || !acdcrc || !stscreitsinitval)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_EPNONUCFG, reg_common_configurations_epnonucfg);

    *numofllids = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_EPNONUCFG, NUMOFLLIDS, reg_common_configurations_epnonucfg);
    *acdcrc = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_EPNONUCFG, ACDCRC, reg_common_configurations_epnonucfg);
    *stscreitsinitval = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_EPNONUCFG, STSCREITSINITVAL, reg_common_configurations_epnonucfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_epn_sts_credit_init_set(uint8_t bbh_id, uint32_t init)
{
    uint32_t reg_common_configurations_epn_sts_credit_init = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_epn_sts_credit_init = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_EPN_STS_CREDIT_INIT, INIT, reg_common_configurations_epn_sts_credit_init, init);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_EPN_STS_CREDIT_INIT, reg_common_configurations_epn_sts_credit_init);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_epn_sts_credit_init_get(uint8_t bbh_id, uint32_t *init)
{
    uint32_t reg_common_configurations_epn_sts_credit_init;

#ifdef VALIDATE_PARMS
    if (!init)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_EPN_STS_CREDIT_INIT, reg_common_configurations_epn_sts_credit_init);

    *init = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_EPN_STS_CREDIT_INIT, INIT, reg_common_configurations_epn_sts_credit_init);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tcontflush_set(uint8_t bbh_id, uint8_t flushq, bdmf_boolean flushvalid)
{
    uint32_t reg_common_configurations_tcontflush = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (flushq >= _6BITS_MAX_VAL_) ||
       (flushvalid >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_tcontflush = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TCONTFLUSH, FLUSHQ, reg_common_configurations_tcontflush, flushq);
    reg_common_configurations_tcontflush = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TCONTFLUSH, FLUSHVALID, reg_common_configurations_tcontflush, flushvalid);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TCONTFLUSH, reg_common_configurations_tcontflush);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tcontflush_get(uint8_t bbh_id, uint8_t *flushq, bdmf_boolean *flushvalid)
{
    uint32_t reg_common_configurations_tcontflush;

#ifdef VALIDATE_PARMS
    if (!flushq || !flushvalid)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TCONTFLUSH, reg_common_configurations_tcontflush);

    *flushq = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TCONTFLUSH, FLUSHQ, reg_common_configurations_tcontflush);
    *flushvalid = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TCONTFLUSH, FLUSHVALID, reg_common_configurations_tcontflush);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorrnrcfg_set(uint8_t bbh_id, uint8_t index, uint16_t wkpaddr, uint8_t task, uint16_t bbsrcid)
{
    uint32_t reg_common_configurations_mirrorrnrcfg = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8) ||
       (task >= _4BITS_MAX_VAL_) ||
       (bbsrcid >= _9BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_mirrorrnrcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MIRRORRNRCFG, WKPADDR, reg_common_configurations_mirrorrnrcfg, wkpaddr);
    reg_common_configurations_mirrorrnrcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MIRRORRNRCFG, TASK, reg_common_configurations_mirrorrnrcfg, task);
    reg_common_configurations_mirrorrnrcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MIRRORRNRCFG, BBSRCID, reg_common_configurations_mirrorrnrcfg, bbsrcid);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MIRRORRNRCFG, reg_common_configurations_mirrorrnrcfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorrnrcfg_get(uint8_t bbh_id, uint8_t index, uint16_t *wkpaddr, uint8_t *task, uint16_t *bbsrcid)
{
    uint32_t reg_common_configurations_mirrorrnrcfg;

#ifdef VALIDATE_PARMS
    if (!wkpaddr || !task || !bbsrcid)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MIRRORRNRCFG, reg_common_configurations_mirrorrnrcfg);

    *wkpaddr = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MIRRORRNRCFG, WKPADDR, reg_common_configurations_mirrorrnrcfg);
    *task = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MIRRORRNRCFG, TASK, reg_common_configurations_mirrorrnrcfg);
    *bbsrcid = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MIRRORRNRCFG, BBSRCID, reg_common_configurations_mirrorrnrcfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorcfg_set(uint8_t bbh_id, uint8_t index, uint8_t wkpgran, bdmf_boolean ptrrst, bdmf_boolean enable, uint8_t timer)
{
    uint32_t reg_common_configurations_mirrorcfg = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8) ||
       (ptrrst >= _1BITS_MAX_VAL_) ||
       (enable >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_mirrorcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MIRRORCFG, WKPGRAN, reg_common_configurations_mirrorcfg, wkpgran);
    reg_common_configurations_mirrorcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MIRRORCFG, PTRRST, reg_common_configurations_mirrorcfg, ptrrst);
    reg_common_configurations_mirrorcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MIRRORCFG, ENABLE, reg_common_configurations_mirrorcfg, enable);
    reg_common_configurations_mirrorcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MIRRORCFG, TIMER, reg_common_configurations_mirrorcfg, timer);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MIRRORCFG, reg_common_configurations_mirrorcfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorcfg_get(uint8_t bbh_id, uint8_t index, uint8_t *wkpgran, bdmf_boolean *ptrrst, bdmf_boolean *enable, uint8_t *timer)
{
    uint32_t reg_common_configurations_mirrorcfg;

#ifdef VALIDATE_PARMS
    if (!wkpgran || !ptrrst || !enable || !timer)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MIRRORCFG, reg_common_configurations_mirrorcfg);

    *wkpgran = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MIRRORCFG, WKPGRAN, reg_common_configurations_mirrorcfg);
    *ptrrst = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MIRRORCFG, PTRRST, reg_common_configurations_mirrorcfg);
    *enable = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MIRRORCFG, ENABLE, reg_common_configurations_mirrorcfg);
    *timer = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MIRRORCFG, TIMER, reg_common_configurations_mirrorcfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbhcfg_set(uint8_t bbh_id, uint16_t sninitval, bdmf_boolean sninit, uint8_t lbctrrst, uint8_t mode)
{
    uint32_t reg_common_configurations_multibbhcfg = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (sninit >= _1BITS_MAX_VAL_) ||
       (lbctrrst >= _4BITS_MAX_VAL_) ||
       (mode >= _2BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_multibbhcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MULTIBBHCFG, SNINITVAL, reg_common_configurations_multibbhcfg, sninitval);
    reg_common_configurations_multibbhcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MULTIBBHCFG, SNINIT, reg_common_configurations_multibbhcfg, sninit);
    reg_common_configurations_multibbhcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MULTIBBHCFG, LBCTRRST, reg_common_configurations_multibbhcfg, lbctrrst);
    reg_common_configurations_multibbhcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MULTIBBHCFG, MODE, reg_common_configurations_multibbhcfg, mode);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MULTIBBHCFG, reg_common_configurations_multibbhcfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbhcfg_get(uint8_t bbh_id, uint16_t *sninitval, bdmf_boolean *sninit, uint8_t *lbctrrst, uint8_t *mode)
{
    uint32_t reg_common_configurations_multibbhcfg;

#ifdef VALIDATE_PARMS
    if (!sninitval || !sninit || !lbctrrst || !mode)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MULTIBBHCFG, reg_common_configurations_multibbhcfg);

    *sninitval = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MULTIBBHCFG, SNINITVAL, reg_common_configurations_multibbhcfg);
    *sninit = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MULTIBBHCFG, SNINIT, reg_common_configurations_multibbhcfg);
    *lbctrrst = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MULTIBBHCFG, LBCTRRST, reg_common_configurations_multibbhcfg);
    *mode = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MULTIBBHCFG, MODE, reg_common_configurations_multibbhcfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbsrc_set(uint8_t bbh_id, uint8_t idx, uint16_t bbsrcid)
{
    uint32_t reg_common_configurations_multibbsrc = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (idx >= 3) ||
       (bbsrcid >= _9BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_multibbsrc = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MULTIBBSRC, BBSRCID, reg_common_configurations_multibbsrc, bbsrcid);

    RU_REG_RAM_WRITE(bbh_id, idx, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MULTIBBSRC, reg_common_configurations_multibbsrc);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbsrc_get(uint8_t bbh_id, uint8_t idx, uint16_t *bbsrcid)
{
    uint32_t reg_common_configurations_multibbsrc;

#ifdef VALIDATE_PARMS
    if (!bbsrcid)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (idx >= 3))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, idx, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MULTIBBSRC, reg_common_configurations_multibbsrc);

    *bbsrcid = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MULTIBBSRC, BBSRCID, reg_common_configurations_multibbsrc);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_addr_spreader_set(uint8_t bbh_id, const crdp_ds_cmn_bbh_tx_common_configurations_addr_spreader *common_configurations_addr_spreader)
{
    uint32_t reg_common_configurations_addr_spreader = 0;

#ifdef VALIDATE_PARMS
    if(!common_configurations_addr_spreader)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (common_configurations_addr_spreader->num_active_dram >= _2BITS_MAX_VAL_) ||
       (common_configurations_addr_spreader->en_ddr >= _1BITS_MAX_VAL_) ||
       (common_configurations_addr_spreader->en_epsr >= _1BITS_MAX_VAL_) ||
       (common_configurations_addr_spreader->simple_spread >= _1BITS_MAX_VAL_) ||
       (common_configurations_addr_spreader->active_dram_0 >= _3BITS_MAX_VAL_) ||
       (common_configurations_addr_spreader->active_dram_1 >= _3BITS_MAX_VAL_) ||
       (common_configurations_addr_spreader->block_spread_zone_en >= _1BITS_MAX_VAL_) ||
       (common_configurations_addr_spreader->block_spread_zone >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_addr_spreader = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ADDR_SPREADER, NUM_ACTIVE_DRAM, reg_common_configurations_addr_spreader, common_configurations_addr_spreader->num_active_dram);
    reg_common_configurations_addr_spreader = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ADDR_SPREADER, EN_DDR, reg_common_configurations_addr_spreader, common_configurations_addr_spreader->en_ddr);
    reg_common_configurations_addr_spreader = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ADDR_SPREADER, EN_EPSR, reg_common_configurations_addr_spreader, common_configurations_addr_spreader->en_epsr);
    reg_common_configurations_addr_spreader = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ADDR_SPREADER, SIMPLE_SPREAD, reg_common_configurations_addr_spreader, common_configurations_addr_spreader->simple_spread);
    reg_common_configurations_addr_spreader = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ADDR_SPREADER, ACTIVE_DRAM_0, reg_common_configurations_addr_spreader, common_configurations_addr_spreader->active_dram_0);
    reg_common_configurations_addr_spreader = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ADDR_SPREADER, ACTIVE_DRAM_1, reg_common_configurations_addr_spreader, common_configurations_addr_spreader->active_dram_1);
    reg_common_configurations_addr_spreader = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ADDR_SPREADER, BLOCK_SPREAD_ZONE_EN, reg_common_configurations_addr_spreader, common_configurations_addr_spreader->block_spread_zone_en);
    reg_common_configurations_addr_spreader = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ADDR_SPREADER, BLOCK_SPREAD_ZONE, reg_common_configurations_addr_spreader, common_configurations_addr_spreader->block_spread_zone);
    reg_common_configurations_addr_spreader = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ADDR_SPREADER, SPARE, reg_common_configurations_addr_spreader, common_configurations_addr_spreader->spare);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ADDR_SPREADER, reg_common_configurations_addr_spreader);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_addr_spreader_get(uint8_t bbh_id, crdp_ds_cmn_bbh_tx_common_configurations_addr_spreader *common_configurations_addr_spreader)
{
    uint32_t reg_common_configurations_addr_spreader;

#ifdef VALIDATE_PARMS
    if (!common_configurations_addr_spreader)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ADDR_SPREADER, reg_common_configurations_addr_spreader);

    common_configurations_addr_spreader->num_active_dram = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ADDR_SPREADER, NUM_ACTIVE_DRAM, reg_common_configurations_addr_spreader);
    common_configurations_addr_spreader->en_ddr = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ADDR_SPREADER, EN_DDR, reg_common_configurations_addr_spreader);
    common_configurations_addr_spreader->en_epsr = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ADDR_SPREADER, EN_EPSR, reg_common_configurations_addr_spreader);
    common_configurations_addr_spreader->simple_spread = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ADDR_SPREADER, SIMPLE_SPREAD, reg_common_configurations_addr_spreader);
    common_configurations_addr_spreader->active_dram_0 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ADDR_SPREADER, ACTIVE_DRAM_0, reg_common_configurations_addr_spreader);
    common_configurations_addr_spreader->active_dram_1 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ADDR_SPREADER, ACTIVE_DRAM_1, reg_common_configurations_addr_spreader);
    common_configurations_addr_spreader->block_spread_zone_en = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ADDR_SPREADER, BLOCK_SPREAD_ZONE_EN, reg_common_configurations_addr_spreader);
    common_configurations_addr_spreader->block_spread_zone = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ADDR_SPREADER, BLOCK_SPREAD_ZONE, reg_common_configurations_addr_spreader);
    common_configurations_addr_spreader->spare = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ADDR_SPREADER, SPARE, reg_common_configurations_addr_spreader);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_flowctrcfg_set(uint8_t bbh_id, bdmf_boolean numports, uint8_t numctrs, uint8_t macflowcnten, uint8_t ctridxcnten)
{
    uint32_t reg_common_configurations_flowctrcfg = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (numports >= _1BITS_MAX_VAL_) ||
       (numctrs >= _2BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_flowctrcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FLOWCTRCFG, NUMPORTS, reg_common_configurations_flowctrcfg, numports);
    reg_common_configurations_flowctrcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FLOWCTRCFG, NUMCTRS, reg_common_configurations_flowctrcfg, numctrs);
    reg_common_configurations_flowctrcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FLOWCTRCFG, MACFLOWCNTEN, reg_common_configurations_flowctrcfg, macflowcnten);
    reg_common_configurations_flowctrcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FLOWCTRCFG, CTRIDXCNTEN, reg_common_configurations_flowctrcfg, ctridxcnten);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FLOWCTRCFG, reg_common_configurations_flowctrcfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_flowctrcfg_get(uint8_t bbh_id, bdmf_boolean *numports, uint8_t *numctrs, uint8_t *macflowcnten, uint8_t *ctridxcnten)
{
    uint32_t reg_common_configurations_flowctrcfg;

#ifdef VALIDATE_PARMS
    if (!numports || !numctrs || !macflowcnten || !ctridxcnten)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FLOWCTRCFG, reg_common_configurations_flowctrcfg);

    *numports = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FLOWCTRCFG, NUMPORTS, reg_common_configurations_flowctrcfg);
    *numctrs = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FLOWCTRCFG, NUMCTRS, reg_common_configurations_flowctrcfg);
    *macflowcnten = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FLOWCTRCFG, MACFLOWCNTEN, reg_common_configurations_flowctrcfg);
    *ctridxcnten = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FLOWCTRCFG, CTRIDXCNTEN, reg_common_configurations_flowctrcfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fcrnrcfg_set(uint8_t bbh_id, uint8_t fc_rnr_cfg_index, uint16_t wkpaddr, uint8_t task, uint16_t bbsrcid)
{
    uint32_t reg_common_configurations_fcrnrcfg = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (fc_rnr_cfg_index >= 8) ||
       (task >= _4BITS_MAX_VAL_) ||
       (bbsrcid >= _9BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_fcrnrcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FCRNRCFG, WKPADDR, reg_common_configurations_fcrnrcfg, wkpaddr);
    reg_common_configurations_fcrnrcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FCRNRCFG, TASK, reg_common_configurations_fcrnrcfg, task);
    reg_common_configurations_fcrnrcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FCRNRCFG, BBSRCID, reg_common_configurations_fcrnrcfg, bbsrcid);

    RU_REG_RAM_WRITE(bbh_id, fc_rnr_cfg_index, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FCRNRCFG, reg_common_configurations_fcrnrcfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fcrnrcfg_get(uint8_t bbh_id, uint8_t fc_rnr_cfg_index, uint16_t *wkpaddr, uint8_t *task, uint16_t *bbsrcid)
{
    uint32_t reg_common_configurations_fcrnrcfg;

#ifdef VALIDATE_PARMS
    if (!wkpaddr || !task || !bbsrcid)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (fc_rnr_cfg_index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, fc_rnr_cfg_index, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FCRNRCFG, reg_common_configurations_fcrnrcfg);

    *wkpaddr = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FCRNRCFG, WKPADDR, reg_common_configurations_fcrnrcfg);
    *task = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FCRNRCFG, TASK, reg_common_configurations_fcrnrcfg);
    *bbsrcid = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FCRNRCFG, BBSRCID, reg_common_configurations_fcrnrcfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fccfg_set(uint8_t bbh_id, uint16_t fc_stblfilter, bdmf_boolean fc_en)
{
    uint32_t reg_common_configurations_fccfg = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (fc_stblfilter >= _10BITS_MAX_VAL_) ||
       (fc_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_fccfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FCCFG, FC_STBLFILTER, reg_common_configurations_fccfg, fc_stblfilter);
    reg_common_configurations_fccfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FCCFG, FC_EN, reg_common_configurations_fccfg, fc_en);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FCCFG, reg_common_configurations_fccfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fccfg_get(uint8_t bbh_id, uint16_t *fc_stblfilter, bdmf_boolean *fc_en)
{
    uint32_t reg_common_configurations_fccfg;

#ifdef VALIDATE_PARMS
    if (!fc_stblfilter || !fc_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FCCFG, reg_common_configurations_fccfg);

    *fc_stblfilter = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FCCFG, FC_STBLFILTER, reg_common_configurations_fccfg);
    *fc_en = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FCCFG, FC_EN, reg_common_configurations_fccfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_minpkt_set(uint8_t bbh_id, uint16_t min)
{
    uint32_t reg_common_configurations_minpkt = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (min >= _14BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_common_configurations_minpkt = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MINPKT, MIN, reg_common_configurations_minpkt, min);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MINPKT, reg_common_configurations_minpkt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_minpkt_get(uint8_t bbh_id, uint16_t *min)
{
    uint32_t reg_common_configurations_minpkt;

#ifdef VALIDATE_PARMS
    if (!min)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MINPKT, reg_common_configurations_minpkt);

    *min = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MINPKT, MIN, reg_common_configurations_minpkt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdack_set(uint8_t bbh_id, uint8_t index, uint32_t q)
{
    uint32_t reg_per_port_configurations_pdack = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 2))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_pdack = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PDACK, Q, reg_per_port_configurations_pdack, q);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PDACK, reg_per_port_configurations_pdack);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdack_get(uint8_t bbh_id, uint8_t index, uint32_t *q)
{
    uint32_t reg_per_port_configurations_pdack;

#ifdef VALIDATE_PARMS
    if (!q)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 2))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PDACK, reg_per_port_configurations_pdack);

    *q = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PDACK, Q, reg_per_port_configurations_pdack);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_decprophdr_set(uint8_t bbh_id, uint8_t dph)
{
    uint32_t reg_per_port_configurations_decprophdr = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_decprophdr = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_DECPROPHDR, DPH, reg_per_port_configurations_decprophdr, dph);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_DECPROPHDR, reg_per_port_configurations_decprophdr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_decprophdr_get(uint8_t bbh_id, uint8_t *dph)
{
    uint32_t reg_per_port_configurations_decprophdr;

#ifdef VALIDATE_PARMS
    if (!dph)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_DECPROPHDR, reg_per_port_configurations_decprophdr);

    *dph = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_DECPROPHDR, DPH, reg_per_port_configurations_decprophdr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdsize_set(uint8_t bbh_id, uint8_t index, uint16_t fifosize)
{
    uint32_t reg_per_port_configurations_pdsize = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8) ||
       (fifosize >= _14BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_pdsize = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PDSIZE, FIFOSIZE, reg_per_port_configurations_pdsize, fifosize);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PDSIZE, reg_per_port_configurations_pdsize);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdsize_get(uint8_t bbh_id, uint8_t index, uint16_t *fifosize)
{
    uint32_t reg_per_port_configurations_pdsize;

#ifdef VALIDATE_PARMS
    if (!fifosize)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PDSIZE, reg_per_port_configurations_pdsize);

    *fifosize = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PDSIZE, FIFOSIZE, reg_per_port_configurations_pdsize);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdwkuph_set(uint8_t bbh_id, uint8_t index, uint16_t wkupthresh)
{
    uint32_t reg_per_port_configurations_pdwkuph = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8) ||
       (wkupthresh >= _14BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_pdwkuph = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PDWKUPH, WKUPTHRESH, reg_per_port_configurations_pdwkuph, wkupthresh);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PDWKUPH, reg_per_port_configurations_pdwkuph);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdwkuph_get(uint8_t bbh_id, uint8_t index, uint16_t *wkupthresh)
{
    uint32_t reg_per_port_configurations_pdwkuph;

#ifdef VALIDATE_PARMS
    if (!wkupthresh)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PDWKUPH, reg_per_port_configurations_pdwkuph);

    *wkupthresh = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PDWKUPH, WKUPTHRESH, reg_per_port_configurations_pdwkuph);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdempty_set(uint8_t bbh_id, uint8_t index, uint16_t empty)
{
    uint32_t reg_per_port_configurations_pdempty = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8) ||
       (empty >= _14BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_pdempty = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PDEMPTY, EMPTY, reg_per_port_configurations_pdempty, empty);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PDEMPTY, reg_per_port_configurations_pdempty);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdempty_get(uint8_t bbh_id, uint8_t index, uint16_t *empty)
{
    uint32_t reg_per_port_configurations_pdempty;

#ifdef VALIDATE_PARMS
    if (!empty)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PDEMPTY, reg_per_port_configurations_pdempty);

    *empty = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PDEMPTY, EMPTY, reg_per_port_configurations_pdempty);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_set(uint8_t bbh_id, uint8_t index, uint16_t bytelimit)
{
    uint32_t reg_per_port_configurations_pd_byte_th = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_pd_byte_th = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PD_BYTE_TH, BYTELIMIT, reg_per_port_configurations_pd_byte_th, bytelimit);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PD_BYTE_TH, reg_per_port_configurations_pd_byte_th);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_get(uint8_t bbh_id, uint8_t index, uint16_t *bytelimit)
{
    uint32_t reg_per_port_configurations_pd_byte_th;

#ifdef VALIDATE_PARMS
    if (!bytelimit)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PD_BYTE_TH, reg_per_port_configurations_pd_byte_th);

    *bytelimit = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PD_BYTE_TH, BYTELIMIT, reg_per_port_configurations_pd_byte_th);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_max_pd_th_set(uint8_t bbh_id, uint8_t index, uint16_t pdlimit)
{
    uint32_t reg_per_port_configurations_max_pd_th = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8) ||
       (pdlimit >= _14BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_max_pd_th = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_MAX_PD_TH, PDLIMIT, reg_per_port_configurations_max_pd_th, pdlimit);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_MAX_PD_TH, reg_per_port_configurations_max_pd_th);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_max_pd_th_get(uint8_t bbh_id, uint8_t index, uint16_t *pdlimit)
{
    uint32_t reg_per_port_configurations_max_pd_th;

#ifdef VALIDATE_PARMS
    if (!pdlimit)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_MAX_PD_TH, reg_per_port_configurations_max_pd_th);

    *pdlimit = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_MAX_PD_TH, PDLIMIT, reg_per_port_configurations_max_pd_th);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_en_set(uint8_t bbh_id, uint8_t pdbytelimiten, uint8_t pdmaxlimiten, uint8_t disfesf)
{
    uint32_t reg_per_port_configurations_pd_byte_th_en = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_pd_byte_th_en = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PD_BYTE_TH_EN, PDBYTELIMITEN, reg_per_port_configurations_pd_byte_th_en, pdbytelimiten);
    reg_per_port_configurations_pd_byte_th_en = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PD_BYTE_TH_EN, PDMAXLIMITEN, reg_per_port_configurations_pd_byte_th_en, pdmaxlimiten);
    reg_per_port_configurations_pd_byte_th_en = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PD_BYTE_TH_EN, DISFESF, reg_per_port_configurations_pd_byte_th_en, disfesf);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PD_BYTE_TH_EN, reg_per_port_configurations_pd_byte_th_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_en_get(uint8_t bbh_id, uint8_t *pdbytelimiten, uint8_t *pdmaxlimiten, uint8_t *disfesf)
{
    uint32_t reg_per_port_configurations_pd_byte_th_en;

#ifdef VALIDATE_PARMS
    if (!pdbytelimiten || !pdmaxlimiten || !disfesf)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PD_BYTE_TH_EN, reg_per_port_configurations_pd_byte_th_en);

    *pdbytelimiten = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PD_BYTE_TH_EN, PDBYTELIMITEN, reg_per_port_configurations_pd_byte_th_en);
    *pdmaxlimiten = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PD_BYTE_TH_EN, PDMAXLIMITEN, reg_per_port_configurations_pd_byte_th_en);
    *disfesf = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PD_BYTE_TH_EN, DISFESF, reg_per_port_configurations_pd_byte_th_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemoffset_set(uint8_t bbh_id, uint8_t index, uint16_t offset0, uint16_t offset1)
{
    uint32_t reg_per_port_configurations_flowtogemoffset = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_flowtogemoffset = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FLOWTOGEMOFFSET, OFFSET0, reg_per_port_configurations_flowtogemoffset, offset0);
    reg_per_port_configurations_flowtogemoffset = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FLOWTOGEMOFFSET, OFFSET1, reg_per_port_configurations_flowtogemoffset, offset1);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FLOWTOGEMOFFSET, reg_per_port_configurations_flowtogemoffset);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemoffset_get(uint8_t bbh_id, uint8_t index, uint16_t *offset0, uint16_t *offset1)
{
    uint32_t reg_per_port_configurations_flowtogemoffset;

#ifdef VALIDATE_PARMS
    if (!offset0 || !offset1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FLOWTOGEMOFFSET, reg_per_port_configurations_flowtogemoffset);

    *offset0 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FLOWTOGEMOFFSET, OFFSET0, reg_per_port_configurations_flowtogemoffset);
    *offset1 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FLOWTOGEMOFFSET, OFFSET1, reg_per_port_configurations_flowtogemoffset);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemthr_set(uint8_t bbh_id, uint8_t index, uint16_t thr)
{
    uint32_t reg_per_port_configurations_flowtogemthr = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8) ||
       (thr >= _13BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_flowtogemthr = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FLOWTOGEMTHR, THR, reg_per_port_configurations_flowtogemthr, thr);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FLOWTOGEMTHR, reg_per_port_configurations_flowtogemthr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemthr_get(uint8_t bbh_id, uint8_t index, uint16_t *thr)
{
    uint32_t reg_per_port_configurations_flowtogemthr;

#ifdef VALIDATE_PARMS
    if (!thr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FLOWTOGEMTHR, reg_per_port_configurations_flowtogemthr);

    *thr = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FLOWTOGEMTHR, THR, reg_per_port_configurations_flowtogemthr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_febase_set(uint8_t bbh_id, uint8_t per_port_fe_base_index, uint16_t fifobase0)
{
    uint32_t reg_per_port_configurations_febase = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (per_port_fe_base_index >= 8) ||
       (fifobase0 >= _12BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_febase = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FEBASE, FIFOBASE0, reg_per_port_configurations_febase, fifobase0);

    RU_REG_RAM_WRITE(bbh_id, per_port_fe_base_index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FEBASE, reg_per_port_configurations_febase);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_febase_get(uint8_t bbh_id, uint8_t per_port_fe_base_index, uint16_t *fifobase0)
{
    uint32_t reg_per_port_configurations_febase;

#ifdef VALIDATE_PARMS
    if (!fifobase0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (per_port_fe_base_index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, per_port_fe_base_index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FEBASE, reg_per_port_configurations_febase);

    *fifobase0 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FEBASE, FIFOBASE0, reg_per_port_configurations_febase);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fesize_set(uint8_t bbh_id, uint8_t per_port_fe_size_index, uint16_t fifosize)
{
    uint32_t reg_per_port_configurations_fesize = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (per_port_fe_size_index >= 8) ||
       (fifosize >= _12BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_fesize = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FESIZE, FIFOSIZE, reg_per_port_configurations_fesize, fifosize);

    RU_REG_RAM_WRITE(bbh_id, per_port_fe_size_index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FESIZE, reg_per_port_configurations_fesize);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fesize_get(uint8_t bbh_id, uint8_t per_port_fe_size_index, uint16_t *fifosize)
{
    uint32_t reg_per_port_configurations_fesize;

#ifdef VALIDATE_PARMS
    if (!fifosize)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (per_port_fe_size_index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, per_port_fe_size_index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FESIZE, reg_per_port_configurations_fesize);

    *fifosize = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FESIZE, FIFOSIZE, reg_per_port_configurations_fesize);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdbase_set(uint8_t bbh_id, uint8_t per_port_fe_pd_base_index, uint16_t fifobase0)
{
    uint32_t reg_per_port_configurations_fepdbase = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (per_port_fe_pd_base_index >= 8) ||
       (fifobase0 >= _9BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_fepdbase = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FEPDBASE, FIFOBASE0, reg_per_port_configurations_fepdbase, fifobase0);

    RU_REG_RAM_WRITE(bbh_id, per_port_fe_pd_base_index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FEPDBASE, reg_per_port_configurations_fepdbase);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdbase_get(uint8_t bbh_id, uint8_t per_port_fe_pd_base_index, uint16_t *fifobase0)
{
    uint32_t reg_per_port_configurations_fepdbase;

#ifdef VALIDATE_PARMS
    if (!fifobase0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (per_port_fe_pd_base_index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, per_port_fe_pd_base_index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FEPDBASE, reg_per_port_configurations_fepdbase);

    *fifobase0 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FEPDBASE, FIFOBASE0, reg_per_port_configurations_fepdbase);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdsize_set(uint8_t bbh_id, uint8_t per_port_fe_pd_size_index, uint16_t fifosize0)
{
    uint32_t reg_per_port_configurations_fepdsize = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (per_port_fe_pd_size_index >= 8) ||
       (fifosize0 >= _9BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_fepdsize = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FEPDSIZE, FIFOSIZE0, reg_per_port_configurations_fepdsize, fifosize0);

    RU_REG_RAM_WRITE(bbh_id, per_port_fe_pd_size_index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FEPDSIZE, reg_per_port_configurations_fepdsize);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdsize_get(uint8_t bbh_id, uint8_t per_port_fe_pd_size_index, uint16_t *fifosize0)
{
    uint32_t reg_per_port_configurations_fepdsize;

#ifdef VALIDATE_PARMS
    if (!fifosize0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (per_port_fe_pd_size_index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, per_port_fe_pd_size_index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FEPDSIZE, reg_per_port_configurations_fepdsize);

    *fifosize0 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FEPDSIZE, FIFOSIZE0, reg_per_port_configurations_fepdsize);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_sgmtwrr_set(uint8_t bbh_id, uint8_t per_port_q_profile_index, uint8_t w0)
{
    uint32_t reg_per_port_configurations_sgmtwrr = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (per_port_q_profile_index >= 8) ||
       (w0 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_sgmtwrr = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_SGMTWRR, W0, reg_per_port_configurations_sgmtwrr, w0);

    RU_REG_RAM_WRITE(bbh_id, per_port_q_profile_index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_SGMTWRR, reg_per_port_configurations_sgmtwrr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_sgmtwrr_get(uint8_t bbh_id, uint8_t per_port_q_profile_index, uint8_t *w0)
{
    uint32_t reg_per_port_configurations_sgmtwrr;

#ifdef VALIDATE_PARMS
    if (!w0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (per_port_q_profile_index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, per_port_q_profile_index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_SGMTWRR, reg_per_port_configurations_sgmtwrr);

    *w0 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_SGMTWRR, W0, reg_per_port_configurations_sgmtwrr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits_set(uint8_t bbh_id, uint8_t init, uint16_t min_pd, uint16_t min_data)
{
    uint32_t reg_per_port_configurations_fe_credits = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (min_pd >= _9BITS_MAX_VAL_) ||
       (min_data >= _12BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_fe_credits = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FE_CREDITS, INIT, reg_per_port_configurations_fe_credits, init);
    reg_per_port_configurations_fe_credits = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FE_CREDITS, MIN_PD, reg_per_port_configurations_fe_credits, min_pd);
    reg_per_port_configurations_fe_credits = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FE_CREDITS, MIN_DATA, reg_per_port_configurations_fe_credits, min_data);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FE_CREDITS, reg_per_port_configurations_fe_credits);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits_get(uint8_t bbh_id, uint8_t *init, uint16_t *min_pd, uint16_t *min_data)
{
    uint32_t reg_per_port_configurations_fe_credits;

#ifdef VALIDATE_PARMS
    if (!init || !min_pd || !min_data)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FE_CREDITS, reg_per_port_configurations_fe_credits);

    *init = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FE_CREDITS, INIT, reg_per_port_configurations_fe_credits);
    *min_pd = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FE_CREDITS, MIN_PD, reg_per_port_configurations_fe_credits);
    *min_data = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FE_CREDITS, MIN_DATA, reg_per_port_configurations_fe_credits);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_en_init_set(uint8_t bbh_id, uint16_t init)
{
    uint32_t reg_per_port_configurations_gem_en_init = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_gem_en_init = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_GEM_EN_INIT, INIT, reg_per_port_configurations_gem_en_init, init);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_GEM_EN_INIT, reg_per_port_configurations_gem_en_init);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_en_init_get(uint8_t bbh_id, uint16_t *init)
{
    uint32_t reg_per_port_configurations_gem_en_init;

#ifdef VALIDATE_PARMS
    if (!init)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_GEM_EN_INIT, reg_per_port_configurations_gem_en_init);

    *init = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_GEM_EN_INIT, INIT, reg_per_port_configurations_gem_en_init);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_trns_init_set(uint8_t bbh_id, uint8_t init)
{
    uint32_t reg_per_port_configurations_gem_trns_init = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (init >= _2BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_gem_trns_init = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_GEM_TRNS_INIT, INIT, reg_per_port_configurations_gem_trns_init, init);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_GEM_TRNS_INIT, reg_per_port_configurations_gem_trns_init);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_trns_init_get(uint8_t bbh_id, uint8_t *init)
{
    uint32_t reg_per_port_configurations_gem_trns_init;

#ifdef VALIDATE_PARMS
    if (!init)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_GEM_TRNS_INIT, reg_per_port_configurations_gem_trns_init);

    *init = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_GEM_TRNS_INIT, INIT, reg_per_port_configurations_gem_trns_init);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits2_set(uint8_t bbh_id, uint32_t init)
{
    uint32_t reg_per_port_configurations_fe_credits2 = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (init >= _25BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_fe_credits2 = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FE_CREDITS2, INIT, reg_per_port_configurations_fe_credits2, init);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FE_CREDITS2, reg_per_port_configurations_fe_credits2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits2_get(uint8_t bbh_id, uint32_t *init)
{
    uint32_t reg_per_port_configurations_fe_credits2;

#ifdef VALIDATE_PARMS
    if (!init)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FE_CREDITS2, reg_per_port_configurations_fe_credits2);

    *init = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FE_CREDITS2, INIT, reg_per_port_configurations_fe_credits2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfbytes_set(uint8_t bbh_id, uint8_t index, uint16_t ddr, uint16_t psram0, uint16_t psram1)
{
    uint32_t reg_per_port_configurations_otfbytes = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8) ||
       (ddr >= _10BITS_MAX_VAL_) ||
       (psram0 >= _10BITS_MAX_VAL_) ||
       (psram1 >= _10BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_otfbytes = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_OTFBYTES, DDR, reg_per_port_configurations_otfbytes, ddr);
    reg_per_port_configurations_otfbytes = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_OTFBYTES, PSRAM0, reg_per_port_configurations_otfbytes, psram0);
    reg_per_port_configurations_otfbytes = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_OTFBYTES, PSRAM1, reg_per_port_configurations_otfbytes, psram1);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_OTFBYTES, reg_per_port_configurations_otfbytes);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfbytes_get(uint8_t bbh_id, uint8_t index, uint16_t *ddr, uint16_t *psram0, uint16_t *psram1)
{
    uint32_t reg_per_port_configurations_otfbytes;

#ifdef VALIDATE_PARMS
    if (!ddr || !psram0 || !psram1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_OTFBYTES, reg_per_port_configurations_otfbytes);

    *ddr = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_OTFBYTES, DDR, reg_per_port_configurations_otfbytes);
    *psram0 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_OTFBYTES, PSRAM0, reg_per_port_configurations_otfbytes);
    *psram1 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_OTFBYTES, PSRAM1, reg_per_port_configurations_otfbytes);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfcmd_set(uint8_t bbh_id, uint8_t index, uint8_t ddr, uint8_t psram0, uint8_t psram1)
{
    uint32_t reg_per_port_configurations_otfcmd = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_otfcmd = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_OTFCMD, DDR, reg_per_port_configurations_otfcmd, ddr);
    reg_per_port_configurations_otfcmd = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_OTFCMD, PSRAM0, reg_per_port_configurations_otfcmd, psram0);
    reg_per_port_configurations_otfcmd = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_OTFCMD, PSRAM1, reg_per_port_configurations_otfcmd, psram1);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_OTFCMD, reg_per_port_configurations_otfcmd);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfcmd_get(uint8_t bbh_id, uint8_t index, uint8_t *ddr, uint8_t *psram0, uint8_t *psram1)
{
    uint32_t reg_per_port_configurations_otfcmd;

#ifdef VALIDATE_PARMS
    if (!ddr || !psram0 || !psram1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_OTFCMD, reg_per_port_configurations_otfcmd);

    *ddr = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_OTFCMD, DDR, reg_per_port_configurations_otfcmd);
    *psram0 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_OTFCMD, PSRAM0, reg_per_port_configurations_otfcmd);
    *psram1 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_OTFCMD, PSRAM1, reg_per_port_configurations_otfcmd);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_autootfcredits_set(uint8_t bbh_id, uint8_t numports)
{
    uint32_t reg_per_port_configurations_autootfcredits = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (numports >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_autootfcredits = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_AUTOOTFCREDITS, NUMPORTS, reg_per_port_configurations_autootfcredits, numports);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_AUTOOTFCREDITS, reg_per_port_configurations_autootfcredits);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_autootfcredits_get(uint8_t bbh_id, uint8_t *numports)
{
    uint32_t reg_per_port_configurations_autootfcredits;

#ifdef VALIDATE_PARMS
    if (!numports)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_AUTOOTFCREDITS, reg_per_port_configurations_autootfcredits);

    *numports = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_AUTOOTFCREDITS, NUMPORTS, reg_per_port_configurations_autootfcredits);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_qprof_set(uint8_t bbh_id, uint32_t index, const crdp_ds_cmn_bbh_tx_per_port_configurations_qprof *per_port_configurations_qprof)
{
    uint32_t reg_per_port_configurations_qprof = 0;

#ifdef VALIDATE_PARMS
    if(!per_port_configurations_qprof)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 5) ||
       (per_port_configurations_qprof->q0 >= _3BITS_MAX_VAL_) ||
       (per_port_configurations_qprof->q1 >= _3BITS_MAX_VAL_) ||
       (per_port_configurations_qprof->q2 >= _3BITS_MAX_VAL_) ||
       (per_port_configurations_qprof->q3 >= _3BITS_MAX_VAL_) ||
       (per_port_configurations_qprof->q4 >= _3BITS_MAX_VAL_) ||
       (per_port_configurations_qprof->q5 >= _3BITS_MAX_VAL_) ||
       (per_port_configurations_qprof->q6 >= _3BITS_MAX_VAL_) ||
       (per_port_configurations_qprof->q7 >= _3BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_qprof = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_QPROF, Q0, reg_per_port_configurations_qprof, per_port_configurations_qprof->q0);
    reg_per_port_configurations_qprof = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_QPROF, Q1, reg_per_port_configurations_qprof, per_port_configurations_qprof->q1);
    reg_per_port_configurations_qprof = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_QPROF, Q2, reg_per_port_configurations_qprof, per_port_configurations_qprof->q2);
    reg_per_port_configurations_qprof = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_QPROF, Q3, reg_per_port_configurations_qprof, per_port_configurations_qprof->q3);
    reg_per_port_configurations_qprof = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_QPROF, Q4, reg_per_port_configurations_qprof, per_port_configurations_qprof->q4);
    reg_per_port_configurations_qprof = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_QPROF, Q5, reg_per_port_configurations_qprof, per_port_configurations_qprof->q5);
    reg_per_port_configurations_qprof = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_QPROF, Q6, reg_per_port_configurations_qprof, per_port_configurations_qprof->q6);
    reg_per_port_configurations_qprof = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_QPROF, Q7, reg_per_port_configurations_qprof, per_port_configurations_qprof->q7);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_QPROF, reg_per_port_configurations_qprof);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_qprof_get(uint8_t bbh_id, uint32_t index, crdp_ds_cmn_bbh_tx_per_port_configurations_qprof *per_port_configurations_qprof)
{
    uint32_t reg_per_port_configurations_qprof;

#ifdef VALIDATE_PARMS
    if (!per_port_configurations_qprof)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 5))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_QPROF, reg_per_port_configurations_qprof);

    per_port_configurations_qprof->q0 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_QPROF, Q0, reg_per_port_configurations_qprof);
    per_port_configurations_qprof->q1 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_QPROF, Q1, reg_per_port_configurations_qprof);
    per_port_configurations_qprof->q2 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_QPROF, Q2, reg_per_port_configurations_qprof);
    per_port_configurations_qprof->q3 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_QPROF, Q3, reg_per_port_configurations_qprof);
    per_port_configurations_qprof->q4 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_QPROF, Q4, reg_per_port_configurations_qprof);
    per_port_configurations_qprof->q5 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_QPROF, Q5, reg_per_port_configurations_qprof);
    per_port_configurations_qprof->q6 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_QPROF, Q6, reg_per_port_configurations_qprof);
    per_port_configurations_qprof->q7 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_QPROF, Q7, reg_per_port_configurations_qprof);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_checksumq_set(uint8_t bbh_id, uint8_t q)
{
    uint32_t reg_per_port_configurations_checksumq = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_checksumq = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_CHECKSUMQ, Q, reg_per_port_configurations_checksumq, q);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_CHECKSUMQ, reg_per_port_configurations_checksumq);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_checksumq_get(uint8_t bbh_id, uint8_t *q)
{
    uint32_t reg_per_port_configurations_checksumq;

#ifdef VALIDATE_PARMS
    if (!q)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_CHECKSUMQ, reg_per_port_configurations_checksumq);

    *q = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_CHECKSUMQ, Q, reg_per_port_configurations_checksumq);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_absq_set(uint8_t bbh_id, uint8_t q)
{
    uint32_t reg_per_port_configurations_absq = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_absq = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_ABSQ, Q, reg_per_port_configurations_absq, q);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_ABSQ, reg_per_port_configurations_absq);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_absq_get(uint8_t bbh_id, uint8_t *q)
{
    uint32_t reg_per_port_configurations_absq;

#ifdef VALIDATE_PARMS
    if (!q)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_ABSQ, reg_per_port_configurations_absq);

    *q = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_ABSQ, Q, reg_per_port_configurations_absq);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_ctrbase_set(uint8_t bbh_id, uint8_t index, uint16_t base)
{
    uint32_t reg_per_port_configurations_ctrbase = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_ctrbase = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_CTRBASE, BASE, reg_per_port_configurations_ctrbase, base);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_CTRBASE, reg_per_port_configurations_ctrbase);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_ctrbase_get(uint8_t bbh_id, uint8_t index, uint16_t *base)
{
    uint32_t reg_per_port_configurations_ctrbase;

#ifdef VALIDATE_PARMS
    if (!base)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_CTRBASE, reg_per_port_configurations_ctrbase);

    *base = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_CTRBASE, BASE, reg_per_port_configurations_ctrbase);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_mtu_set(uint8_t bbh_id, uint8_t index, uint16_t mtu)
{
    uint32_t reg_per_port_configurations_mtu = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8) ||
       (mtu >= _14BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_per_port_configurations_mtu = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_MTU, MTU, reg_per_port_configurations_mtu, mtu);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_MTU, reg_per_port_configurations_mtu);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_mtu_get(uint8_t bbh_id, uint8_t index, uint16_t *mtu)
{
    uint32_t reg_per_port_configurations_mtu;

#ifdef VALIDATE_PARMS
    if (!mtu)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_MTU, reg_per_port_configurations_mtu);

    *mtu = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_MTU, MTU, reg_per_port_configurations_mtu);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_txsram0pd_get(uint8_t bbh_id, uint32_t *srampd)
{
    uint32_t reg_debug_counters_txsram0pd;

#ifdef VALIDATE_PARMS
    if (!srampd)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_TXSRAM0PD, reg_debug_counters_txsram0pd);

    *srampd = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_TXSRAM0PD, SRAMPD, reg_debug_counters_txsram0pd);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_txsram1pd_get(uint8_t bbh_id, uint32_t *srampd)
{
    uint32_t reg_debug_counters_txsram1pd;

#ifdef VALIDATE_PARMS
    if (!srampd)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_TXSRAM1PD, reg_debug_counters_txsram1pd);

    *srampd = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_TXSRAM1PD, SRAMPD, reg_debug_counters_txsram1pd);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_txddrpd_get(uint8_t bbh_id, uint32_t *ddrpd)
{
    uint32_t reg_debug_counters_txddrpd;

#ifdef VALIDATE_PARMS
    if (!ddrpd)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_TXDDRPD, reg_debug_counters_txddrpd);

    *ddrpd = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_TXDDRPD, DDRPD, reg_debug_counters_txddrpd);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pddrop_get(uint8_t bbh_id, uint16_t *pddrop)
{
    uint32_t reg_debug_counters_pddrop;

#ifdef VALIDATE_PARMS
    if (!pddrop)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PDDROP, reg_debug_counters_pddrop);

    *pddrop = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PDDROP, PDDROP, reg_debug_counters_pddrop);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_epnlenerr_get(uint8_t bbh_id, uint8_t *lenerr)
{
    uint32_t reg_debug_counters_epnlenerr;

#ifdef VALIDATE_PARMS
    if (!lenerr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_EPNLENERR, reg_debug_counters_epnlenerr);

    *lenerr = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_EPNLENERR, LENERR, reg_debug_counters_epnlenerr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_absptr_get(uint8_t bbh_id, uint8_t *rdptr)
{
    uint32_t reg_debug_counters_absptr;

#ifdef VALIDATE_PARMS
    if (!rdptr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_ABSPTR, reg_debug_counters_absptr);

    *rdptr = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_ABSPTR, RDPTR, reg_debug_counters_absptr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_getnextnull_get(uint8_t bbh_id, uint16_t *getnextnull)
{
    uint32_t reg_debug_counters_getnextnull;

#ifdef VALIDATE_PARMS
    if (!getnextnull)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_GETNEXTNULL, reg_debug_counters_getnextnull);

    *getnextnull = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_GETNEXTNULL, GETNEXTNULL, reg_debug_counters_getnextnull);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_getnextdrop_get(uint8_t bbh_id, uint16_t *getnextdrop)
{
    uint32_t reg_debug_counters_getnextdrop;

#ifdef VALIDATE_PARMS
    if (!getnextdrop)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_GETNEXTDROP, reg_debug_counters_getnextdrop);

    *getnextdrop = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_GETNEXTDROP, GETNEXTDROP, reg_debug_counters_getnextdrop);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_inputfifodrop_get(uint8_t bbh_id, uint16_t *inputfifodrop)
{
    uint32_t reg_debug_counters_inputfifodrop;

#ifdef VALIDATE_PARMS
    if (!inputfifodrop)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_INPUTFIFODROP, reg_debug_counters_inputfifodrop);

    *inputfifodrop = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_INPUTFIFODROP, INPUTFIFODROP, reg_debug_counters_inputfifodrop);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_sram0pkt_get(uint8_t bbh_id, uint32_t *srampkt)
{
    uint32_t reg_debug_counters_sram0pkt;

#ifdef VALIDATE_PARMS
    if (!srampkt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SRAM0PKT, reg_debug_counters_sram0pkt);

    *srampkt = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SRAM0PKT, SRAMPKT, reg_debug_counters_sram0pkt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_sram1pkt_get(uint8_t bbh_id, uint32_t *srampkt)
{
    uint32_t reg_debug_counters_sram1pkt;

#ifdef VALIDATE_PARMS
    if (!srampkt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SRAM1PKT, reg_debug_counters_sram1pkt);

    *srampkt = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SRAM1PKT, SRAMPKT, reg_debug_counters_sram1pkt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ddrpkt_get(uint8_t bbh_id, uint32_t *ddrpkt)
{
    uint32_t reg_debug_counters_ddrpkt;

#ifdef VALIDATE_PARMS
    if (!ddrpkt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_DDRPKT, reg_debug_counters_ddrpkt);

    *ddrpkt = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_DDRPKT, DDRPKT, reg_debug_counters_ddrpkt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_txsram0byte_get(uint8_t bbh_id, uint32_t *srambyte)
{
    uint32_t reg_debug_counters_txsram0byte;

#ifdef VALIDATE_PARMS
    if (!srambyte)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_TXSRAM0BYTE, reg_debug_counters_txsram0byte);

    *srambyte = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_TXSRAM0BYTE, SRAMBYTE, reg_debug_counters_txsram0byte);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_txsram1byte_get(uint8_t bbh_id, uint32_t *srambyte)
{
    uint32_t reg_debug_counters_txsram1byte;

#ifdef VALIDATE_PARMS
    if (!srambyte)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_TXSRAM1BYTE, reg_debug_counters_txsram1byte);

    *srambyte = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_TXSRAM1BYTE, SRAMBYTE, reg_debug_counters_txsram1byte);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_swrden_set(uint8_t bbh_id, const crdp_ds_cmn_bbh_tx_debug_counters_swrden *debug_counters_swrden)
{
    uint32_t reg_debug_counters_swrden = 0;

#ifdef VALIDATE_PARMS
    if(!debug_counters_swrden)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (debug_counters_swrden->pdsel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->pdvsel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->pdemptysel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->pdfullsel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->pdbemptysel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->pdffwkpsel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->fbn_0_sel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->fbnv_0_sel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->fbnempty_0_sel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->fbnfull_0_sel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->getnext_0_sel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->getnextv_0_sel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->getnextempty_0_sel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->getnextfull_0_sel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->fpm_0_sel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->sbpm_0_sel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->fbnv_1_sel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->fbnempty_1_sel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->fbnfull_1_sel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->getnext_1_sel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->getnextv_1_sel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->getnextempty_1_sel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->getnextfull_1_sel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->fpm_1_sel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->sbpm_1_sel >= _1BITS_MAX_VAL_) ||
       (debug_counters_swrden->fbn_1_sel >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, PDSEL, reg_debug_counters_swrden, debug_counters_swrden->pdsel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, PDVSEL, reg_debug_counters_swrden, debug_counters_swrden->pdvsel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, PDEMPTYSEL, reg_debug_counters_swrden, debug_counters_swrden->pdemptysel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, PDFULLSEL, reg_debug_counters_swrden, debug_counters_swrden->pdfullsel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, PDBEMPTYSEL, reg_debug_counters_swrden, debug_counters_swrden->pdbemptysel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, PDFFWKPSEL, reg_debug_counters_swrden, debug_counters_swrden->pdffwkpsel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, FBN_0_SEL, reg_debug_counters_swrden, debug_counters_swrden->fbn_0_sel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, FBNV_0_SEL, reg_debug_counters_swrden, debug_counters_swrden->fbnv_0_sel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, FBNEMPTY_0_SEL, reg_debug_counters_swrden, debug_counters_swrden->fbnempty_0_sel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, FBNFULL_0_SEL, reg_debug_counters_swrden, debug_counters_swrden->fbnfull_0_sel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, GETNEXT_0_SEL, reg_debug_counters_swrden, debug_counters_swrden->getnext_0_sel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, GETNEXTV_0_SEL, reg_debug_counters_swrden, debug_counters_swrden->getnextv_0_sel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, GETNEXTEMPTY_0_SEL, reg_debug_counters_swrden, debug_counters_swrden->getnextempty_0_sel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, GETNEXTFULL_0_SEL, reg_debug_counters_swrden, debug_counters_swrden->getnextfull_0_sel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, FPM_0_SEL, reg_debug_counters_swrden, debug_counters_swrden->fpm_0_sel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, SBPM_0_SEL, reg_debug_counters_swrden, debug_counters_swrden->sbpm_0_sel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, FBNV_1_SEL, reg_debug_counters_swrden, debug_counters_swrden->fbnv_1_sel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, FBNEMPTY_1_SEL, reg_debug_counters_swrden, debug_counters_swrden->fbnempty_1_sel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, FBNFULL_1_SEL, reg_debug_counters_swrden, debug_counters_swrden->fbnfull_1_sel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, GETNEXT_1_SEL, reg_debug_counters_swrden, debug_counters_swrden->getnext_1_sel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, GETNEXTV_1_SEL, reg_debug_counters_swrden, debug_counters_swrden->getnextv_1_sel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, GETNEXTEMPTY_1_SEL, reg_debug_counters_swrden, debug_counters_swrden->getnextempty_1_sel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, GETNEXTFULL_1_SEL, reg_debug_counters_swrden, debug_counters_swrden->getnextfull_1_sel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, FPM_1_SEL, reg_debug_counters_swrden, debug_counters_swrden->fpm_1_sel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, SBPM_1_SEL, reg_debug_counters_swrden, debug_counters_swrden->sbpm_1_sel);
    reg_debug_counters_swrden = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, FBN_1_SEL, reg_debug_counters_swrden, debug_counters_swrden->fbn_1_sel);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, reg_debug_counters_swrden);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_swrden_get(uint8_t bbh_id, crdp_ds_cmn_bbh_tx_debug_counters_swrden *debug_counters_swrden)
{
    uint32_t reg_debug_counters_swrden;

#ifdef VALIDATE_PARMS
    if (!debug_counters_swrden)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, reg_debug_counters_swrden);

    debug_counters_swrden->pdsel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, PDSEL, reg_debug_counters_swrden);
    debug_counters_swrden->pdvsel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, PDVSEL, reg_debug_counters_swrden);
    debug_counters_swrden->pdemptysel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, PDEMPTYSEL, reg_debug_counters_swrden);
    debug_counters_swrden->pdfullsel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, PDFULLSEL, reg_debug_counters_swrden);
    debug_counters_swrden->pdbemptysel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, PDBEMPTYSEL, reg_debug_counters_swrden);
    debug_counters_swrden->pdffwkpsel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, PDFFWKPSEL, reg_debug_counters_swrden);
    debug_counters_swrden->fbn_0_sel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, FBN_0_SEL, reg_debug_counters_swrden);
    debug_counters_swrden->fbnv_0_sel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, FBNV_0_SEL, reg_debug_counters_swrden);
    debug_counters_swrden->fbnempty_0_sel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, FBNEMPTY_0_SEL, reg_debug_counters_swrden);
    debug_counters_swrden->fbnfull_0_sel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, FBNFULL_0_SEL, reg_debug_counters_swrden);
    debug_counters_swrden->getnext_0_sel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, GETNEXT_0_SEL, reg_debug_counters_swrden);
    debug_counters_swrden->getnextv_0_sel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, GETNEXTV_0_SEL, reg_debug_counters_swrden);
    debug_counters_swrden->getnextempty_0_sel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, GETNEXTEMPTY_0_SEL, reg_debug_counters_swrden);
    debug_counters_swrden->getnextfull_0_sel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, GETNEXTFULL_0_SEL, reg_debug_counters_swrden);
    debug_counters_swrden->fpm_0_sel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, FPM_0_SEL, reg_debug_counters_swrden);
    debug_counters_swrden->sbpm_0_sel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, SBPM_0_SEL, reg_debug_counters_swrden);
    debug_counters_swrden->fbnv_1_sel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, FBNV_1_SEL, reg_debug_counters_swrden);
    debug_counters_swrden->fbnempty_1_sel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, FBNEMPTY_1_SEL, reg_debug_counters_swrden);
    debug_counters_swrden->fbnfull_1_sel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, FBNFULL_1_SEL, reg_debug_counters_swrden);
    debug_counters_swrden->getnext_1_sel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, GETNEXT_1_SEL, reg_debug_counters_swrden);
    debug_counters_swrden->getnextv_1_sel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, GETNEXTV_1_SEL, reg_debug_counters_swrden);
    debug_counters_swrden->getnextempty_1_sel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, GETNEXTEMPTY_1_SEL, reg_debug_counters_swrden);
    debug_counters_swrden->getnextfull_1_sel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, GETNEXTFULL_1_SEL, reg_debug_counters_swrden);
    debug_counters_swrden->fpm_1_sel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, FPM_1_SEL, reg_debug_counters_swrden);
    debug_counters_swrden->sbpm_1_sel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, SBPM_1_SEL, reg_debug_counters_swrden);
    debug_counters_swrden->fbn_1_sel = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN, FBN_1_SEL, reg_debug_counters_swrden);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_swrdaddr_set(uint8_t bbh_id, uint16_t rdaddr)
{
    uint32_t reg_debug_counters_swrdaddr = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (rdaddr >= _11BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_debug_counters_swrdaddr = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDADDR, RDADDR, reg_debug_counters_swrdaddr, rdaddr);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDADDR, reg_debug_counters_swrdaddr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_swrdaddr_get(uint8_t bbh_id, uint16_t *rdaddr)
{
    uint32_t reg_debug_counters_swrdaddr;

#ifdef VALIDATE_PARMS
    if (!rdaddr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDADDR, reg_debug_counters_swrdaddr);

    *rdaddr = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDADDR, RDADDR, reg_debug_counters_swrdaddr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_swrddata_get(uint8_t bbh_id, uint32_t *data)
{
    uint32_t reg_debug_counters_swrddata;

#ifdef VALIDATE_PARMS
    if (!data)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDDATA, reg_debug_counters_swrddata);

    *data = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDDATA, DATA, reg_debug_counters_swrddata);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_unifiedpkt_get(uint8_t bbh_id, uint8_t debug_unified_pkt_ctr_idx, uint32_t *unified_pkt)
{
    uint32_t reg_debug_counters_unifiedpkt;

#ifdef VALIDATE_PARMS
    if (!unified_pkt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (debug_unified_pkt_ctr_idx >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, debug_unified_pkt_ctr_idx, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_UNIFIEDPKT, reg_debug_counters_unifiedpkt);

    *unified_pkt = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_UNIFIEDPKT, UNIFIED_PKT, reg_debug_counters_unifiedpkt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_unifiedbyte_get(uint8_t bbh_id, uint8_t debug_unified_byte_ctr_idx, uint32_t *ddrbyte)
{
    uint32_t reg_debug_counters_unifiedbyte;

#ifdef VALIDATE_PARMS
    if (!ddrbyte)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (debug_unified_byte_ctr_idx >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, debug_unified_byte_ctr_idx, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_UNIFIEDBYTE, reg_debug_counters_unifiedbyte);

    *ddrbyte = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_UNIFIEDBYTE, DDRBYTE, reg_debug_counters_unifiedbyte);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_dbgoutreg_get(uint8_t bbh_id, uint8_t zero, crdp_ds_cmn_bbh_tx_debug_counters_dbgoutreg *debug_counters_dbgoutreg)
{
#ifdef VALIDATE_PARMS
    if (!debug_counters_dbgoutreg)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (zero >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, zero * 8 + 0, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_DBGOUTREG, debug_counters_dbgoutreg->debug_out_reg[0]);
    RU_REG_RAM_READ_IN_PLACE(bbh_id, zero * 8 + 1, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_DBGOUTREG, debug_counters_dbgoutreg->debug_out_reg[1]);
    RU_REG_RAM_READ_IN_PLACE(bbh_id, zero * 8 + 2, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_DBGOUTREG, debug_counters_dbgoutreg->debug_out_reg[2]);
    RU_REG_RAM_READ_IN_PLACE(bbh_id, zero * 8 + 3, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_DBGOUTREG, debug_counters_dbgoutreg->debug_out_reg[3]);
    RU_REG_RAM_READ_IN_PLACE(bbh_id, zero * 8 + 4, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_DBGOUTREG, debug_counters_dbgoutreg->debug_out_reg[4]);
    RU_REG_RAM_READ_IN_PLACE(bbh_id, zero * 8 + 5, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_DBGOUTREG, debug_counters_dbgoutreg->debug_out_reg[5]);
    RU_REG_RAM_READ_IN_PLACE(bbh_id, zero * 8 + 6, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_DBGOUTREG, debug_counters_dbgoutreg->debug_out_reg[6]);
    RU_REG_RAM_READ_IN_PLACE(bbh_id, zero * 8 + 7, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_DBGOUTREG, debug_counters_dbgoutreg->debug_out_reg[7]);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_in_segmentation_get(uint8_t bbh_id, uint32_t *in_segmentation)
{
    uint32_t reg_debug_counters_in_segmentation;

#ifdef VALIDATE_PARMS
    if (!in_segmentation)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_IN_SEGMENTATION, reg_debug_counters_in_segmentation);

    *in_segmentation = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_IN_SEGMENTATION, IN_SEGMENTATION, reg_debug_counters_in_segmentation);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_unified_data_credits_get(uint8_t bbh_id, uint8_t bbh_tx_debug_counters_unified_data_credits_byte_ctr_idx, uint16_t *credits)
{
    uint32_t reg_debug_counters_unified_data_credits;

#ifdef VALIDATE_PARMS
    if (!credits)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (bbh_tx_debug_counters_unified_data_credits_byte_ctr_idx >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, bbh_tx_debug_counters_unified_data_credits_byte_ctr_idx, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_UNIFIED_DATA_CREDITS, reg_debug_counters_unified_data_credits);

    *credits = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_UNIFIED_DATA_CREDITS, CREDITS, reg_debug_counters_unified_data_credits);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_unified_pd_credits_get(uint8_t bbh_id, uint8_t bbh_tx_debug_counters_unified_pd_credits_byte_ctr_idx, uint16_t *credits)
{
    uint32_t reg_debug_counters_unified_pd_credits;

#ifdef VALIDATE_PARMS
    if (!credits)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (bbh_tx_debug_counters_unified_pd_credits_byte_ctr_idx >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, bbh_tx_debug_counters_unified_pd_credits_byte_ctr_idx, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_UNIFIED_PD_CREDITS, reg_debug_counters_unified_pd_credits);

    *credits = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_UNIFIED_PD_CREDITS, CREDITS, reg_debug_counters_unified_pd_credits);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_disflowdroppkt_get(uint8_t bbh_id, uint32_t *droppkt)
{
    uint32_t reg_debug_counters_disflowdroppkt;

#ifdef VALIDATE_PARMS
    if (!droppkt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_DISFLOWDROPPKT, reg_debug_counters_disflowdroppkt);

    *droppkt = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_DISFLOWDROPPKT, DROPPKT, reg_debug_counters_disflowdroppkt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_disflowdropbyte_get(uint8_t bbh_id, uint32_t *dropbyte)
{
    uint32_t reg_debug_counters_disflowdropbyte;

#ifdef VALIDATE_PARMS
    if (!dropbyte)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_DISFLOWDROPBYTE, reg_debug_counters_disflowdropbyte);

    *dropbyte = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_DISFLOWDROPBYTE, DROPBYTE, reg_debug_counters_disflowdropbyte);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ecnpkt_get(uint8_t bbh_id, uint32_t *ecnpkt)
{
    uint32_t reg_debug_counters_ecnpkt;

#ifdef VALIDATE_PARMS
    if (!ecnpkt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_ECNPKT, reg_debug_counters_ecnpkt);

    *ecnpkt = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_ECNPKT, ECNPKT, reg_debug_counters_ecnpkt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ecnbytes_get(uint8_t bbh_id, uint32_t *ecnbytes)
{
    uint32_t reg_debug_counters_ecnbytes;

#ifdef VALIDATE_PARMS
    if (!ecnbytes)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_ECNBYTES, reg_debug_counters_ecnbytes);

    *ecnbytes = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_ECNBYTES, ECNBYTES, reg_debug_counters_ecnbytes);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ecnmarkerr_get(uint8_t bbh_id, uint16_t *v1, uint16_t *v2)
{
    uint32_t reg_debug_counters_ecnmarkerr;

#ifdef VALIDATE_PARMS
    if (!v1 || !v2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_ECNMARKERR, reg_debug_counters_ecnmarkerr);

    *v1 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_ECNMARKERR, V1, reg_debug_counters_ecnmarkerr);
    *v2 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_ECNMARKERR, V2, reg_debug_counters_ecnmarkerr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ecnlenerr_get(uint8_t bbh_id, uint16_t *v1, uint16_t *v2)
{
    uint32_t reg_debug_counters_ecnlenerr;

#ifdef VALIDATE_PARMS
    if (!v1 || !v2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_ECNLENERR, reg_debug_counters_ecnlenerr);

    *v1 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_ECNLENERR, V1, reg_debug_counters_ecnlenerr);
    *v2 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_ECNLENERR, V2, reg_debug_counters_ecnlenerr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_flush_info_get(uint8_t bbh_id, uint16_t *sn, uint8_t *pdfifoempty, uint8_t *pdarrayempty)
{
    uint32_t reg_debug_counters_flush_info;

#ifdef VALIDATE_PARMS
    if (!sn || !pdfifoempty || !pdarrayempty)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_FLUSH_INFO, reg_debug_counters_flush_info);

    *sn = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_FLUSH_INFO, SN, reg_debug_counters_flush_info);
    *pdfifoempty = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_FLUSH_INFO, PDFIFOEMPTY, reg_debug_counters_flush_info);
    *pdarrayempty = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_FLUSH_INFO, PDARRAYEMPTY, reg_debug_counters_flush_info);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_flush_info2_get(uint8_t bbh_id, uint8_t *pfbingempty, uint8_t *fepdempty, uint8_t *fedataempty, uint8_t *portvld)
{
    uint32_t reg_debug_counters_flush_info2;

#ifdef VALIDATE_PARMS
    if (!pfbingempty || !fepdempty || !fedataempty || !portvld)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_FLUSH_INFO2, reg_debug_counters_flush_info2);

    *pfbingempty = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_FLUSH_INFO2, PFBINGEMPTY, reg_debug_counters_flush_info2);
    *fepdempty = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_FLUSH_INFO2, FEPDEMPTY, reg_debug_counters_flush_info2);
    *fedataempty = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_FLUSH_INFO2, FEDATAEMPTY, reg_debug_counters_flush_info2);
    *portvld = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_FLUSH_INFO2, PORTVLD, reg_debug_counters_flush_info2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pon_flush_info_get(uint8_t bbh_id, uint32_t *tcont_empty)
{
    uint32_t reg_debug_counters_pon_flush_info;

#ifdef VALIDATE_PARMS
    if (!tcont_empty)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PON_FLUSH_INFO, reg_debug_counters_pon_flush_info);

    *tcont_empty = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PON_FLUSH_INFO, TCONT_EMPTY, reg_debug_counters_pon_flush_info);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pon_flush_info_2_get(uint8_t bbh_id, bdmf_boolean *tcont_empty)
{
    uint32_t reg_debug_counters_pon_flush_info_2;

#ifdef VALIDATE_PARMS
    if (!tcont_empty)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PON_FLUSH_INFO_2, reg_debug_counters_pon_flush_info_2);

    *tcont_empty = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PON_FLUSH_INFO_2, TCONT_EMPTY, reg_debug_counters_pon_flush_info_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pd_eh_mismatch_get(uint8_t bbh_id, uint16_t *cnt)
{
    uint32_t reg_debug_counters_pd_eh_mismatch;

#ifdef VALIDATE_PARMS
    if (!cnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PD_EH_MISMATCH, reg_debug_counters_pd_eh_mismatch);

    *cnt = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PD_EH_MISMATCH, CNT, reg_debug_counters_pd_eh_mismatch);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pd_eh_mismatch_data_get(uint8_t bbh_id, uint8_t *port, uint16_t *plen, uint8_t *pktnum)
{
    uint32_t reg_debug_counters_pd_eh_mismatch_data;

#ifdef VALIDATE_PARMS
    if (!port || !plen || !pktnum)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PD_EH_MISMATCH_DATA, reg_debug_counters_pd_eh_mismatch_data);

    *port = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PD_EH_MISMATCH_DATA, PORT, reg_debug_counters_pd_eh_mismatch_data);
    *plen = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PD_EH_MISMATCH_DATA, PLEN, reg_debug_counters_pd_eh_mismatch_data);
    *pktnum = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PD_EH_MISMATCH_DATA, PKTNUM, reg_debug_counters_pd_eh_mismatch_data);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_outofrange_errors_get(uint8_t bbh_id, bdmf_boolean *macflow, bdmf_boolean *ctridx, uint8_t *port)
{
    uint32_t reg_debug_counters_outofrange_errors;

#ifdef VALIDATE_PARMS
    if (!macflow || !ctridx || !port)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_OUTOFRANGE_ERRORS, reg_debug_counters_outofrange_errors);

    *macflow = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_OUTOFRANGE_ERRORS, MACFLOW, reg_debug_counters_outofrange_errors);
    *ctridx = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_OUTOFRANGE_ERRORS, CTRIDX, reg_debug_counters_outofrange_errors);
    *port = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_OUTOFRANGE_ERRORS, PORT, reg_debug_counters_outofrange_errors);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_gemdroppkt_get(uint8_t bbh_id, uint32_t index, uint32_t *pkt)
{
    uint32_t reg_debug_counters_gemdroppkt;

#ifdef VALIDATE_PARMS
    if (!pkt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_GEMDROPPKT, reg_debug_counters_gemdroppkt);

    *pkt = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_GEMDROPPKT, PKT, reg_debug_counters_gemdroppkt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_gemdropbytes_get(uint8_t bbh_id, uint32_t index, uint32_t *bytes)
{
    uint32_t reg_debug_counters_gemdropbytes;

#ifdef VALIDATE_PARMS
    if (!bytes)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_GEMDROPBYTES, reg_debug_counters_gemdropbytes);

    *bytes = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_GEMDROPBYTES, BYTES, reg_debug_counters_gemdropbytes);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfddr_get(uint8_t bbh_id, uint32_t index, uint8_t *value)
{
    uint32_t reg_debug_counters_cmdotfddr;

#ifdef VALIDATE_PARMS
    if (!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_CMDOTFDDR, reg_debug_counters_cmdotfddr);

    *value = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_CMDOTFDDR, VALUE, reg_debug_counters_cmdotfddr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfddr_get(uint8_t bbh_id, uint32_t index, uint16_t *value)
{
    uint32_t reg_debug_counters_bytesotfddr;

#ifdef VALIDATE_PARMS
    if (!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_BYTESOTFDDR, reg_debug_counters_bytesotfddr);

    *value = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_BYTESOTFDDR, VALUE, reg_debug_counters_bytesotfddr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfepsram_get(uint8_t bbh_id, uint32_t index, uint8_t *value)
{
    uint32_t reg_debug_counters_cmdotfepsram;

#ifdef VALIDATE_PARMS
    if (!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 16))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_CMDOTFEPSRAM, reg_debug_counters_cmdotfepsram);

    *value = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_CMDOTFEPSRAM, VALUE, reg_debug_counters_cmdotfepsram);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfepsram_get(uint8_t bbh_id, uint32_t index, uint16_t *value)
{
    uint32_t reg_debug_counters_bytesotfepsram;

#ifdef VALIDATE_PARMS
    if (!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 16))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_BYTESOTFEPSRAM, reg_debug_counters_bytesotfepsram);

    *value = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_BYTESOTFEPSRAM, VALUE, reg_debug_counters_bytesotfepsram);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_gnext_get(uint8_t bbh_id, uint32_t index, uint32_t *entry)
{
    uint32_t reg_debug_counters_gnext;

#ifdef VALIDATE_PARMS
    if (!entry)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 64))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_GNEXT, reg_debug_counters_gnext);

    *entry = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_GNEXT, ENTRY, reg_debug_counters_gnext);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pdarray_get(uint8_t bbh_id, uint32_t index, uint32_t *entry)
{
    uint32_t reg_debug_counters_pdarray;

#ifdef VALIDATE_PARMS
    if (!entry)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PDARRAY, reg_debug_counters_pdarray);

    *entry = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PDARRAY, ENTRY, reg_debug_counters_pdarray);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_curpd_get(uint8_t bbh_id, uint32_t index, uint32_t *entry)
{
    uint32_t reg_debug_counters_curpd;

#ifdef VALIDATE_PARMS
    if (!entry)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_CURPD, reg_debug_counters_curpd);

    *entry = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_CURPD, ENTRY, reg_debug_counters_curpd);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_space4req_get(uint8_t bbh_id, uint8_t *resps, uint8_t *target_mem, uint8_t *fe, uint8_t *dp)
{
    uint32_t reg_debug_counters_space4req;

#ifdef VALIDATE_PARMS
    if (!resps || !target_mem || !fe || !dp)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SPACE4REQ, reg_debug_counters_space4req);

    *resps = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SPACE4REQ, RESPS, reg_debug_counters_space4req);
    *target_mem = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SPACE4REQ, TARGET_MEM, reg_debug_counters_space4req);
    *fe = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SPACE4REQ, FE, reg_debug_counters_space4req);
    *dp = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SPACE4REQ, DP, reg_debug_counters_space4req);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_seginfo_get(uint8_t bbh_id, uint8_t *pdempty, uint8_t *gnrdy0, uint8_t *gnrdy1, uint8_t *qrdy)
{
    uint32_t reg_debug_counters_seginfo;

#ifdef VALIDATE_PARMS
    if (!pdempty || !gnrdy0 || !gnrdy1 || !qrdy)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SEGINFO, reg_debug_counters_seginfo);

    *pdempty = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SEGINFO, PDEMPTY, reg_debug_counters_seginfo);
    *gnrdy0 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SEGINFO, GNRDY0, reg_debug_counters_seginfo);
    *gnrdy1 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SEGINFO, GNRDY1, reg_debug_counters_seginfo);
    *qrdy = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SEGINFO, QRDY, reg_debug_counters_seginfo);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ehdatval_get(uint8_t bbh_id, uint8_t *val)
{
    uint32_t reg_debug_counters_ehdatval;

#ifdef VALIDATE_PARMS
    if (!val)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_EHDATVAL, reg_debug_counters_ehdatval);

    *val = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_EHDATVAL, VAL, reg_debug_counters_ehdatval);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ehdat_get(uint8_t bbh_id, uint32_t index, uint32_t *data)
{
    uint32_t reg_debug_counters_ehdat;

#ifdef VALIDATE_PARMS
    if (!data)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_EHDAT, reg_debug_counters_ehdat);

    *data = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_EHDAT, DATA, reg_debug_counters_ehdat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rmtpdocc_get(uint8_t bbh_id, uint16_t *occ1, uint16_t *occ2, uint16_t *occ3)
{
    uint32_t reg_debug_counters_rmtpdocc;

#ifdef VALIDATE_PARMS
    if (!occ1 || !occ2 || !occ3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RMTPDOCC, reg_debug_counters_rmtpdocc);

    *occ1 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RMTPDOCC, OCC1, reg_debug_counters_rmtpdocc);
    *occ2 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RMTPDOCC, OCC2, reg_debug_counters_rmtpdocc);
    *occ3 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RMTPDOCC, OCC3, reg_debug_counters_rmtpdocc);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rmtbytes_get(uint8_t bbh_id, uint32_t *val)
{
    uint32_t reg_debug_counters_rmtbytes;

#ifdef VALIDATE_PARMS
    if (!val)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RMTBYTES, reg_debug_counters_rmtbytes);

    *val = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RMTBYTES, VAL, reg_debug_counters_rmtbytes);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rmtsn_get(uint8_t bbh_id, uint8_t index, uint16_t *sn0, uint16_t *sn1)
{
    uint32_t reg_debug_counters_rmtsn;

#ifdef VALIDATE_PARMS
    if (!sn0 || !sn1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 2))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RMTSN, reg_debug_counters_rmtsn);

    *sn0 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RMTSN, SN0, reg_debug_counters_rmtsn);
    *sn1 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RMTSN, SN1, reg_debug_counters_rmtsn);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rmtlbcnt_get(uint8_t bbh_id, uint32_t index, uint32_t *val)
{
    uint32_t reg_debug_counters_rmtlbcnt;

#ifdef VALIDATE_PARMS
    if (!val)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RMTLBCNT, reg_debug_counters_rmtlbcnt);

    *val = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RMTLBCNT, VAL, reg_debug_counters_rmtlbcnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_respspd_get(uint8_t bbh_id, uint32_t index, uint8_t *credit)
{
    uint32_t reg_debug_counters_respspd;

#ifdef VALIDATE_PARMS
    if (!credit)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 24))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RESPSPD, reg_debug_counters_respspd);

    *credit = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RESPSPD, CREDIT, reg_debug_counters_respspd);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_respsdata_get(uint8_t bbh_id, uint32_t index, uint8_t *credit)
{
    uint32_t reg_debug_counters_respsdata;

#ifdef VALIDATE_PARMS
    if (!credit)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 24))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RESPSDATA, reg_debug_counters_respsdata);

    *credit = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RESPSDATA, CREDIT, reg_debug_counters_respsdata);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rnrsmpdcnt_get(uint8_t bbh_id, uint32_t index, uint32_t *value)
{
    uint32_t reg_debug_counters_rnrsmpdcnt;

#ifdef VALIDATE_PARMS
    if (!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RNRSMPDCNT, reg_debug_counters_rnrsmpdcnt);

    *value = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RNRSMPDCNT, VALUE, reg_debug_counters_rnrsmpdcnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rnrsmbytecnt_get(uint8_t bbh_id, uint32_t index, uint32_t *value)
{
    uint32_t reg_debug_counters_rnrsmbytecnt;

#ifdef VALIDATE_PARMS
    if (!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RNRSMBYTECNT, reg_debug_counters_rnrsmbytecnt);

    *value = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RNRSMBYTECNT, VALUE, reg_debug_counters_rnrsmbytecnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_portdbg_get(uint8_t bbh_id, uint32_t index, uint32_t *data)
{
    uint32_t reg_debug_counters_portdbg;

#ifdef VALIDATE_PARMS
    if (!data)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 24))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PORTDBG, reg_debug_counters_portdbg);

    *data = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PORTDBG, DATA, reg_debug_counters_portdbg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_respdbg_get(uint8_t bbh_id, uint32_t index, uint32_t *data)
{
    uint32_t reg_debug_counters_respdbg;

#ifdef VALIDATE_PARMS
    if (!data)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 24))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RESPDBG, reg_debug_counters_respdbg);

    *data = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RESPDBG, DATA, reg_debug_counters_respdbg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_fe_credits_get(uint8_t bbh_id, uint32_t index, uint16_t *dcredits, uint16_t *pcredits)
{
    uint32_t reg_debug_counters_fe_credits;

#ifdef VALIDATE_PARMS
    if (!dcredits || !pcredits)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 33))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_FE_CREDITS, reg_debug_counters_fe_credits);

    *dcredits = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_FE_CREDITS, DCREDITS, reg_debug_counters_fe_credits);
    *pcredits = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_FE_CREDITS, PCREDITS, reg_debug_counters_fe_credits);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfddrpon_get(uint8_t bbh_id, uint32_t index, uint8_t *value)
{
    uint32_t reg_debug_counters_cmdotfddrpon;

#ifdef VALIDATE_PARMS
    if (!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 33))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_CMDOTFDDRPON, reg_debug_counters_cmdotfddrpon);

    *value = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_CMDOTFDDRPON, VALUE, reg_debug_counters_cmdotfddrpon);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfddrpon_get(uint8_t bbh_id, uint32_t index, uint16_t *value)
{
    uint32_t reg_debug_counters_bytesotfddrpon;

#ifdef VALIDATE_PARMS
    if (!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 33))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_BYTESOTFDDRPON, reg_debug_counters_bytesotfddrpon);

    *value = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_BYTESOTFDDRPON, VALUE, reg_debug_counters_bytesotfddrpon);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfepsrampon_get(uint8_t bbh_id, uint32_t index, uint8_t *value)
{
    uint32_t reg_debug_counters_cmdotfepsrampon;

#ifdef VALIDATE_PARMS
    if (!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 33))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_CMDOTFEPSRAMPON, reg_debug_counters_cmdotfepsrampon);

    *value = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_CMDOTFEPSRAMPON, VALUE, reg_debug_counters_cmdotfepsrampon);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfepsrampon_get(uint8_t bbh_id, uint32_t index, uint16_t *value)
{
    uint32_t reg_debug_counters_bytesotfepsrampon;

#ifdef VALIDATE_PARMS
    if (!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 33))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_BYTESOTFEPSRAMPON, reg_debug_counters_bytesotfepsrampon);

    *value = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_BYTESOTFEPSRAMPON, VALUE, reg_debug_counters_bytesotfepsrampon);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_fe_pointers_get(uint8_t bbh_id, uint32_t index, uint16_t *wrptr, uint16_t *rdptr)
{
    uint32_t reg_debug_counters_fe_pointers;

#ifdef VALIDATE_PARMS
    if (!wrptr || !rdptr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 33))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_FE_POINTERS, reg_debug_counters_fe_pointers);

    *wrptr = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_FE_POINTERS, WRPTR, reg_debug_counters_fe_pointers);
    *rdptr = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_FE_POINTERS, RDPTR, reg_debug_counters_fe_pointers);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_mtudrop_get(uint8_t bbh_id, uint8_t index, uint32_t *drop)
{
    uint32_t reg_debug_counters_mtudrop;

#ifdef VALIDATE_PARMS
    if (!drop)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_MTUDROP, reg_debug_counters_mtudrop);

    *drop = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_MTUDROP, DROP, reg_debug_counters_mtudrop);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_mtudropinfo_get(uint8_t bbh_id, uint8_t index, uint16_t *pktlen, uint16_t *agglen)
{
    uint32_t reg_debug_counters_mtudropinfo;

#ifdef VALIDATE_PARMS
    if (!pktlen || !agglen)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_MTUDROPINFO, reg_debug_counters_mtudropinfo);

    *pktlen = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_MTUDROPINFO, PKTLEN, reg_debug_counters_mtudropinfo);
    *agglen = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_MTUDROPINFO, AGGLEN, reg_debug_counters_mtudropinfo);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_dpherr_get(uint8_t bbh_id, uint8_t index, uint32_t *val)
{
    uint32_t reg_debug_counters_dpherr;

#ifdef VALIDATE_PARMS
    if (!val)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_DPHERR, reg_debug_counters_dpherr);

    *val = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_DPHERR, VAL, reg_debug_counters_dpherr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringack_set(uint8_t bbh_id, uint16_t q)
{
    uint32_t reg_wakeup_acc_ringack = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_wakeup_acc_ringack = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGACK, Q, reg_wakeup_acc_ringack, q);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGACK, reg_wakeup_acc_ringack);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringack_get(uint8_t bbh_id, uint16_t *q)
{
    uint32_t reg_wakeup_acc_ringack;

#ifdef VALIDATE_PARMS
    if (!q)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGACK, reg_wakeup_acc_ringack);

    *q = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGACK, Q, reg_wakeup_acc_ringack);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringrnrcfg_set(uint8_t bbh_id, uint16_t wkpaddr, uint8_t task, uint16_t bbsrcid)
{
    uint32_t reg_wakeup_acc_ringrnrcfg = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (task >= _4BITS_MAX_VAL_) ||
       (bbsrcid >= _9BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_wakeup_acc_ringrnrcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGRNRCFG, WKPADDR, reg_wakeup_acc_ringrnrcfg, wkpaddr);
    reg_wakeup_acc_ringrnrcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGRNRCFG, TASK, reg_wakeup_acc_ringrnrcfg, task);
    reg_wakeup_acc_ringrnrcfg = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGRNRCFG, BBSRCID, reg_wakeup_acc_ringrnrcfg, bbsrcid);

    RU_REG_WRITE(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGRNRCFG, reg_wakeup_acc_ringrnrcfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringrnrcfg_get(uint8_t bbh_id, uint16_t *wkpaddr, uint8_t *task, uint16_t *bbsrcid)
{
    uint32_t reg_wakeup_acc_ringrnrcfg;

#ifdef VALIDATE_PARMS
    if (!wkpaddr || !task || !bbsrcid)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGRNRCFG, reg_wakeup_acc_ringrnrcfg);

    *wkpaddr = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGRNRCFG, WKPADDR, reg_wakeup_acc_ringrnrcfg);
    *task = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGRNRCFG, TASK, reg_wakeup_acc_ringrnrcfg);
    *bbsrcid = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGRNRCFG, BBSRCID, reg_wakeup_acc_ringrnrcfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringsize_set(uint8_t bbh_id, uint32_t index, uint16_t fifosize)
{
    uint32_t reg_wakeup_acc_ringsize = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 16) ||
       (fifosize >= _9BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_wakeup_acc_ringsize = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGSIZE, FIFOSIZE, reg_wakeup_acc_ringsize, fifosize);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGSIZE, reg_wakeup_acc_ringsize);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringsize_get(uint8_t bbh_id, uint32_t index, uint16_t *fifosize)
{
    uint32_t reg_wakeup_acc_ringsize;

#ifdef VALIDATE_PARMS
    if (!fifosize)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 16))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGSIZE, reg_wakeup_acc_ringsize);

    *fifosize = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGSIZE, FIFOSIZE, reg_wakeup_acc_ringsize);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringwkuph_set(uint8_t bbh_id, uint32_t index, uint16_t wkupthresh)
{
    uint32_t reg_wakeup_acc_ringwkuph = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 16) ||
       (wkupthresh >= _9BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_wakeup_acc_ringwkuph = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGWKUPH, WKUPTHRESH, reg_wakeup_acc_ringwkuph, wkupthresh);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGWKUPH, reg_wakeup_acc_ringwkuph);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringwkuph_get(uint8_t bbh_id, uint32_t index, uint16_t *wkupthresh)
{
    uint32_t reg_wakeup_acc_ringwkuph;

#ifdef VALIDATE_PARMS
    if (!wkupthresh)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 16))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGWKUPH, reg_wakeup_acc_ringwkuph);

    *wkupthresh = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGWKUPH, WKUPTHRESH, reg_wakeup_acc_ringwkuph);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringempty_set(uint8_t bbh_id, uint32_t index, uint8_t empty)
{
    uint32_t reg_wakeup_acc_ringempty = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 16))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_wakeup_acc_ringempty = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGEMPTY, EMPTY, reg_wakeup_acc_ringempty, empty);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGEMPTY, reg_wakeup_acc_ringempty);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringempty_get(uint8_t bbh_id, uint32_t index, uint8_t *empty)
{
    uint32_t reg_wakeup_acc_ringempty;

#ifdef VALIDATE_PARMS
    if (!empty)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 16))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGEMPTY, reg_wakeup_acc_ringempty);

    *empty = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGEMPTY, EMPTY, reg_wakeup_acc_ringempty);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ring_max_pd_th_set(uint8_t bbh_id, uint32_t index, uint16_t pdlimit)
{
    uint32_t reg_wakeup_acc_ring_max_pd_th = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 16) ||
       (pdlimit >= _9BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_wakeup_acc_ring_max_pd_th = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RING_MAX_PD_TH, PDLIMIT, reg_wakeup_acc_ring_max_pd_th, pdlimit);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RING_MAX_PD_TH, reg_wakeup_acc_ring_max_pd_th);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ring_max_pd_th_get(uint8_t bbh_id, uint32_t index, uint16_t *pdlimit)
{
    uint32_t reg_wakeup_acc_ring_max_pd_th;

#ifdef VALIDATE_PARMS
    if (!pdlimit)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 16))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RING_MAX_PD_TH, reg_wakeup_acc_ring_max_pd_th);

    *pdlimit = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RING_MAX_PD_TH, PDLIMIT, reg_wakeup_acc_ring_max_pd_th);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_rd_ptr_set(uint8_t bbh_id, uint32_t index, uint16_t rdptr)
{
    uint32_t reg_wakeup_acc_pd_rd_ptr = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 16) ||
       (rdptr >= _9BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_wakeup_acc_pd_rd_ptr = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_PD_RD_PTR, RDPTR, reg_wakeup_acc_pd_rd_ptr, rdptr);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_PD_RD_PTR, reg_wakeup_acc_pd_rd_ptr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_rd_ptr_get(uint8_t bbh_id, uint32_t index, uint16_t *rdptr)
{
    uint32_t reg_wakeup_acc_pd_rd_ptr;

#ifdef VALIDATE_PARMS
    if (!rdptr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 16))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_PD_RD_PTR, reg_wakeup_acc_pd_rd_ptr);

    *rdptr = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_PD_RD_PTR, RDPTR, reg_wakeup_acc_pd_rd_ptr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_wr_ptr_set(uint8_t bbh_id, uint32_t index, uint16_t wrptr)
{
    uint32_t reg_wakeup_acc_pd_wr_ptr = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 16) ||
       (wrptr >= _9BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_wakeup_acc_pd_wr_ptr = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_PD_WR_PTR, WRPTR, reg_wakeup_acc_pd_wr_ptr, wrptr);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_PD_WR_PTR, reg_wakeup_acc_pd_wr_ptr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_wr_ptr_get(uint8_t bbh_id, uint32_t index, uint16_t *wrptr)
{
    uint32_t reg_wakeup_acc_pd_wr_ptr;

#ifdef VALIDATE_PARMS
    if (!wrptr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 16))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_PD_WR_PTR, reg_wakeup_acc_pd_wr_ptr);

    *wrptr = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_PD_WR_PTR, WRPTR, reg_wakeup_acc_pd_wr_ptr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_idx_to_gem_translate_table_entry_set(uint8_t bbh_id, uint8_t instance, uint8_t gem_translate_table, uint16_t flow, uint16_t gem, bdmf_boolean valid)
{
    uint32_t reg_idx_to_gem_translate_table_entry = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (instance >= 8) ||
       (gem_translate_table >= 8) ||
       (flow >= _13BITS_MAX_VAL_) ||
       (valid >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_idx_to_gem_translate_table_entry = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, IDX_TO_GEM_TRANSLATE_TABLE_ENTRY, FLOW, reg_idx_to_gem_translate_table_entry, flow);
    reg_idx_to_gem_translate_table_entry = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, IDX_TO_GEM_TRANSLATE_TABLE_ENTRY, GEM, reg_idx_to_gem_translate_table_entry, gem);
    reg_idx_to_gem_translate_table_entry = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, IDX_TO_GEM_TRANSLATE_TABLE_ENTRY, VALID, reg_idx_to_gem_translate_table_entry, valid);

    RU_REG_RAM2_WRITE(bbh_id, instance, gem_translate_table, CRDP_DS_CMN_BBH_TX, IDX_TO_GEM_TRANSLATE_TABLE_ENTRY, reg_idx_to_gem_translate_table_entry);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_idx_to_gem_translate_table_entry_get(uint8_t bbh_id, uint8_t instance, uint8_t gem_translate_table, uint16_t *flow, uint16_t *gem, bdmf_boolean *valid)
{
    uint32_t reg_idx_to_gem_translate_table_entry;

#ifdef VALIDATE_PARMS
    if (!flow || !gem || !valid)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (instance >= 8) ||
       (gem_translate_table >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM2_READ_IN_PLACE(bbh_id, instance, gem_translate_table, CRDP_DS_CMN_BBH_TX, IDX_TO_GEM_TRANSLATE_TABLE_ENTRY, reg_idx_to_gem_translate_table_entry);

    *flow = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, IDX_TO_GEM_TRANSLATE_TABLE_ENTRY, FLOW, reg_idx_to_gem_translate_table_entry);
    *gem = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, IDX_TO_GEM_TRANSLATE_TABLE_ENTRY, GEM, reg_idx_to_gem_translate_table_entry);
    *valid = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, IDX_TO_GEM_TRANSLATE_TABLE_ENTRY, VALID, reg_idx_to_gem_translate_table_entry);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_gem_trans_tbl_gem_trns_val_set(uint8_t bbh_id, uint8_t index, uint32_t val)
{
    uint32_t reg_gem_trans_tbl_gem_trns_val = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 128))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_gem_trans_tbl_gem_trns_val = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, GEM_TRANS_TBL_GEM_TRNS_VAL, VAL, reg_gem_trans_tbl_gem_trns_val, val);

    RU_REG_RAM_WRITE(bbh_id, index, CRDP_DS_CMN_BBH_TX, GEM_TRANS_TBL_GEM_TRNS_VAL, reg_gem_trans_tbl_gem_trns_val);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_gem_trans_tbl_gem_trns_val_get(uint8_t bbh_id, uint8_t index, uint32_t *val)
{
    uint32_t reg_gem_trans_tbl_gem_trns_val;

#ifdef VALIDATE_PARMS
    if (!val)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 128))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, GEM_TRANS_TBL_GEM_TRNS_VAL, reg_gem_trans_tbl_gem_trns_val);

    *val = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, GEM_TRANS_TBL_GEM_TRNS_VAL, VAL, reg_gem_trans_tbl_gem_trns_val);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t64_get(uint8_t bbh_id, uint8_t index, uint32_t *t64)
{
    uint32_t reg_pon_tmon_counters_t64;

#ifdef VALIDATE_PARMS
    if (!t64)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T64, reg_pon_tmon_counters_t64);

    *t64 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T64, T64, reg_pon_tmon_counters_t64);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t127_get(uint8_t bbh_id, uint8_t index, uint32_t *t127)
{
    uint32_t reg_pon_tmon_counters_t127;

#ifdef VALIDATE_PARMS
    if (!t127)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T127, reg_pon_tmon_counters_t127);

    *t127 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T127, T127, reg_pon_tmon_counters_t127);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t255_get(uint8_t bbh_id, uint8_t index, uint32_t *t255)
{
    uint32_t reg_pon_tmon_counters_t255;

#ifdef VALIDATE_PARMS
    if (!t255)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T255, reg_pon_tmon_counters_t255);

    *t255 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T255, T255, reg_pon_tmon_counters_t255);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t511_get(uint8_t bbh_id, uint8_t index, uint32_t *t511)
{
    uint32_t reg_pon_tmon_counters_t511;

#ifdef VALIDATE_PARMS
    if (!t511)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T511, reg_pon_tmon_counters_t511);

    *t511 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T511, T511, reg_pon_tmon_counters_t511);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t1023_get(uint8_t bbh_id, uint8_t index, uint32_t *t1023)
{
    uint32_t reg_pon_tmon_counters_t1023;

#ifdef VALIDATE_PARMS
    if (!t1023)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T1023, reg_pon_tmon_counters_t1023);

    *t1023 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T1023, T1023, reg_pon_tmon_counters_t1023);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t1518_get(uint8_t bbh_id, uint8_t index, uint32_t *t1518)
{
    uint32_t reg_pon_tmon_counters_t1518;

#ifdef VALIDATE_PARMS
    if (!t1518)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T1518, reg_pon_tmon_counters_t1518);

    *t1518 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T1518, T1518, reg_pon_tmon_counters_t1518);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t2047_get(uint8_t bbh_id, uint8_t index, uint32_t *t1518)
{
    uint32_t reg_pon_tmon_counters_t2047;

#ifdef VALIDATE_PARMS
    if (!t1518)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T2047, reg_pon_tmon_counters_t2047);

    *t1518 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T2047, T1518, reg_pon_tmon_counters_t2047);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t4095_get(uint8_t bbh_id, uint8_t index, uint32_t *t4095)
{
    uint32_t reg_pon_tmon_counters_t4095;

#ifdef VALIDATE_PARMS
    if (!t4095)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T4095, reg_pon_tmon_counters_t4095);

    *t4095 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T4095, T4095, reg_pon_tmon_counters_t4095);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t9216_get(uint8_t bbh_id, uint8_t index, uint32_t *t9216)
{
    uint32_t reg_pon_tmon_counters_t9216;

#ifdef VALIDATE_PARMS
    if (!t9216)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T9216, reg_pon_tmon_counters_t9216);

    *t9216 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T9216, T9216, reg_pon_tmon_counters_t9216);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t16383_get(uint8_t bbh_id, uint8_t index, uint32_t *t16383)
{
    uint32_t reg_pon_tmon_counters_t16383;

#ifdef VALIDATE_PARMS
    if (!t16383)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T16383, reg_pon_tmon_counters_t16383);

    *t16383 = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T16383, T16383, reg_pon_tmon_counters_t16383);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_tshort_get(uint8_t bbh_id, uint8_t index, uint32_t *tshort)
{
    uint32_t reg_pon_tmon_counters_tshort;

#ifdef VALIDATE_PARMS
    if (!tshort)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_TSHORT, reg_pon_tmon_counters_tshort);

    *tshort = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_TSHORT, TSHORT, reg_pon_tmon_counters_tshort);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_tbrcst_get(uint8_t bbh_id, uint8_t index, uint32_t *tbrcst)
{
    uint32_t reg_pon_tmon_counters_tbrcst;

#ifdef VALIDATE_PARMS
    if (!tbrcst)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_TBRCST, reg_pon_tmon_counters_tbrcst);

    *tbrcst = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_TBRCST, TBRCST, reg_pon_tmon_counters_tbrcst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_tmcst_get(uint8_t bbh_id, uint8_t index, uint32_t *tmcst)
{
    uint32_t reg_pon_tmon_counters_tmcst;

#ifdef VALIDATE_PARMS
    if (!tmcst)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (index >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, index, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_TMCST, reg_pon_tmon_counters_tmcst);

    *tmcst = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_TMCST, TMCST, reg_pon_tmon_counters_tmcst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_mac_flow_en_table_gem_en_set(uint8_t bbh_id, uint16_t idx, uint32_t enable)
{
    uint32_t reg_mac_flow_en_table_gem_en = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (idx >= 2048))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_mac_flow_en_table_gem_en = RU_FIELD_SET(bbh_id, CRDP_DS_CMN_BBH_TX, MAC_FLOW_EN_TABLE_GEM_EN, ENABLE, reg_mac_flow_en_table_gem_en, enable);

    RU_REG_RAM_WRITE(bbh_id, idx, CRDP_DS_CMN_BBH_TX, MAC_FLOW_EN_TABLE_GEM_EN, reg_mac_flow_en_table_gem_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_crdp_ds_cmn_bbh_tx_mac_flow_en_table_gem_en_get(uint8_t bbh_id, uint16_t idx, uint32_t *enable)
{
    uint32_t reg_mac_flow_en_table_gem_en;

#ifdef VALIDATE_PARMS
    if (!enable)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_id >= BLOCK_ADDR_COUNT) ||
       (idx >= 2048))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_id, idx, CRDP_DS_CMN_BBH_TX, MAC_FLOW_EN_TABLE_GEM_EN, reg_mac_flow_en_table_gem_en);

    *enable = RU_FIELD_GET(bbh_id, CRDP_DS_CMN_BBH_TX, MAC_FLOW_EN_TABLE_GEM_EN, ENABLE, reg_mac_flow_en_table_gem_en);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL

typedef enum
{
    bdmf_address_common_configurations_mactype,
    bdmf_address_common_configurations_bbcfg_tx,
    bdmf_address_common_configurations_sbpmcfg,
    bdmf_address_common_configurations_bbsrcid,
    bdmf_address_common_configurations_ddrcfg_tx,
    bdmf_address_common_configurations_pdrnrcfg,
    bdmf_address_common_configurations_txrstcmd,
    bdmf_address_common_configurations_dbgsel,
    bdmf_address_common_configurations_clk_gate_cntrl,
    bdmf_address_common_configurations_gpr,
    bdmf_address_common_configurations_general_cfg,
    bdmf_address_common_configurations_ecncfg,
    bdmf_address_common_configurations_ddrfpminibasel,
    bdmf_address_common_configurations_ddrfpminibaseh,
    bdmf_address_common_configurations_bbovrdroute,
    bdmf_address_common_configurations_bbovrdctrl,
    bdmf_address_common_configurations_tmbasel,
    bdmf_address_common_configurations_tmbaseh,
    bdmf_address_common_configurations_reorderfifosize,
    bdmf_address_common_configurations_ubuscredits,
    bdmf_address_common_configurations_creditinit,
    bdmf_address_common_configurations_absrnrcfg,
    bdmf_address_common_configurations_epnonucfg,
    bdmf_address_common_configurations_epn_sts_credit_init,
    bdmf_address_common_configurations_tcontflush,
    bdmf_address_common_configurations_mirrorrnrcfg,
    bdmf_address_common_configurations_mirrorcfg,
    bdmf_address_common_configurations_multibbhcfg,
    bdmf_address_common_configurations_multibbsrc,
    bdmf_address_common_configurations_addr_spreader,
    bdmf_address_common_configurations_flowctrcfg,
    bdmf_address_common_configurations_fcrnrcfg,
    bdmf_address_common_configurations_fccfg,
    bdmf_address_common_configurations_minpkt,
    bdmf_address_per_port_configurations_pdack,
    bdmf_address_per_port_configurations_decprophdr,
    bdmf_address_per_port_configurations_pdsize,
    bdmf_address_per_port_configurations_pdwkuph,
    bdmf_address_per_port_configurations_pdempty,
    bdmf_address_per_port_configurations_pd_byte_th,
    bdmf_address_per_port_configurations_max_pd_th,
    bdmf_address_per_port_configurations_pd_byte_th_en,
    bdmf_address_per_port_configurations_flowtogemoffset,
    bdmf_address_per_port_configurations_flowtogemthr,
    bdmf_address_per_port_configurations_febase,
    bdmf_address_per_port_configurations_fesize,
    bdmf_address_per_port_configurations_fepdbase,
    bdmf_address_per_port_configurations_fepdsize,
    bdmf_address_per_port_configurations_sgmtwrr,
    bdmf_address_per_port_configurations_fe_credits,
    bdmf_address_per_port_configurations_gem_en_init,
    bdmf_address_per_port_configurations_gem_trns_init,
    bdmf_address_per_port_configurations_fe_credits2,
    bdmf_address_per_port_configurations_otfbytes,
    bdmf_address_per_port_configurations_otfcmd,
    bdmf_address_per_port_configurations_autootfcredits,
    bdmf_address_per_port_configurations_qprof,
    bdmf_address_per_port_configurations_checksumq,
    bdmf_address_per_port_configurations_absq,
    bdmf_address_per_port_configurations_ctrbase,
    bdmf_address_per_port_configurations_mtu,
    bdmf_address_debug_counters_txsram0pd,
    bdmf_address_debug_counters_txsram1pd,
    bdmf_address_debug_counters_txddrpd,
    bdmf_address_debug_counters_pddrop,
    bdmf_address_debug_counters_epnlenerr,
    bdmf_address_debug_counters_absptr,
    bdmf_address_debug_counters_getnextnull,
    bdmf_address_debug_counters_getnextdrop,
    bdmf_address_debug_counters_inputfifodrop,
    bdmf_address_debug_counters_sram0pkt,
    bdmf_address_debug_counters_sram1pkt,
    bdmf_address_debug_counters_ddrpkt,
    bdmf_address_debug_counters_txsram0byte,
    bdmf_address_debug_counters_txsram1byte,
    bdmf_address_debug_counters_txddrbyte,
    bdmf_address_debug_counters_swrden,
    bdmf_address_debug_counters_swrdaddr,
    bdmf_address_debug_counters_swrddata,
    bdmf_address_debug_counters_unifiedpkt,
    bdmf_address_debug_counters_unifiedbyte,
    bdmf_address_debug_counters_dbgoutreg,
    bdmf_address_debug_counters_in_segmentation,
    bdmf_address_debug_counters_unified_data_credits,
    bdmf_address_debug_counters_unified_pd_credits,
    bdmf_address_debug_counters_disflowdroppkt,
    bdmf_address_debug_counters_disflowdropbyte,
    bdmf_address_debug_counters_ecnpkt,
    bdmf_address_debug_counters_ecnbytes,
    bdmf_address_debug_counters_ecnmarkerr,
    bdmf_address_debug_counters_ecnlenerr,
    bdmf_address_debug_counters_flush_info,
    bdmf_address_debug_counters_flush_info2,
    bdmf_address_debug_counters_pon_flush_info,
    bdmf_address_debug_counters_pon_flush_info_2,
    bdmf_address_debug_counters_pd_eh_mismatch,
    bdmf_address_debug_counters_pd_eh_mismatch_data,
    bdmf_address_debug_counters_outofrange_errors,
    bdmf_address_debug_counters_gemdroppkt,
    bdmf_address_debug_counters_gemdropbytes,
    bdmf_address_debug_counters_cmdotfddr,
    bdmf_address_debug_counters_bytesotfddr,
    bdmf_address_debug_counters_cmdotfepsram,
    bdmf_address_debug_counters_bytesotfepsram,
    bdmf_address_debug_counters_gnext,
    bdmf_address_debug_counters_pdarray,
    bdmf_address_debug_counters_curpd,
    bdmf_address_debug_counters_space4req,
    bdmf_address_debug_counters_seginfo,
    bdmf_address_debug_counters_ehdatval,
    bdmf_address_debug_counters_ehdat,
    bdmf_address_debug_counters_rmtpdocc,
    bdmf_address_debug_counters_rmtbytes,
    bdmf_address_debug_counters_rmtsn,
    bdmf_address_debug_counters_rmtlbcnt,
    bdmf_address_debug_counters_respspd,
    bdmf_address_debug_counters_respsdata,
    bdmf_address_debug_counters_rnrsmpdcnt,
    bdmf_address_debug_counters_rnrsmbytecnt,
    bdmf_address_debug_counters_portdbg,
    bdmf_address_debug_counters_respdbg,
    bdmf_address_debug_counters_fe_credits,
    bdmf_address_debug_counters_cmdotfddrpon,
    bdmf_address_debug_counters_bytesotfddrpon,
    bdmf_address_debug_counters_cmdotfepsrampon,
    bdmf_address_debug_counters_bytesotfepsrampon,
    bdmf_address_debug_counters_fe_pointers,
    bdmf_address_debug_counters_mtudrop,
    bdmf_address_debug_counters_mtudropinfo,
    bdmf_address_debug_counters_dpherr,
    bdmf_address_wakeup_acc_ringack,
    bdmf_address_wakeup_acc_ringrnrcfg,
    bdmf_address_wakeup_acc_ringsize,
    bdmf_address_wakeup_acc_ringwkuph,
    bdmf_address_wakeup_acc_ringempty,
    bdmf_address_wakeup_acc_ring_max_pd_th,
    bdmf_address_wakeup_acc_pd_rd_ptr,
    bdmf_address_wakeup_acc_pd_wr_ptr,
    bdmf_address_idx_to_gem_translate_table_entry,
    bdmf_address_gem_trans_tbl_gem_trns_val,
    bdmf_address_pon_tmon_counters_t64,
    bdmf_address_pon_tmon_counters_t127,
    bdmf_address_pon_tmon_counters_t255,
    bdmf_address_pon_tmon_counters_t511,
    bdmf_address_pon_tmon_counters_t1023,
    bdmf_address_pon_tmon_counters_t1518,
    bdmf_address_pon_tmon_counters_t2047,
    bdmf_address_pon_tmon_counters_t4095,
    bdmf_address_pon_tmon_counters_t9216,
    bdmf_address_pon_tmon_counters_t16383,
    bdmf_address_pon_tmon_counters_tshort,
    bdmf_address_pon_tmon_counters_tbrcst,
    bdmf_address_pon_tmon_counters_tmcst,
    bdmf_address_mac_flow_en_table_gem_en,
}
bdmf_address;

static int ag_drv_crdp_ds_cmn_bbh_tx_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t ag_err;

    switch (parm[0].value.unumber)
    {
    case cli_crdp_ds_cmn_bbh_tx_mac_type:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_mac_type_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_bbcfg_tx:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbcfg_tx_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_sbpmcfg:
    {
        crdp_ds_cmn_bbh_tx_common_configurations_sbpmcfg common_configurations_sbpmcfg = { .freenocntxt = parm[2].value.unumber, .mc_type_3 = parm[3].value.unumber, .mc_type_2 = parm[4].value.unumber, .second_bn_dis = parm[5].value.unumber, .bufsize = parm[6].value.unumber, .enrrspread = parm[7].value.unumber, .maxgn = parm[8].value.unumber, .listfreetimer = parm[9].value.unumber, .listfreethr = parm[10].value.unumber, .smid = parm[11].value.unumber};
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_sbpmcfg_set(parm[1].value.unumber, &common_configurations_sbpmcfg);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_bbsrcid:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbsrcid_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_ddrcfg_tx:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrcfg_tx_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_pdrnrcfg:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_pdrnrcfg_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber, parm[5].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_txrstcmd:
    {
        crdp_ds_cmn_bbh_tx_common_configurations_txrstcmd common_configurations_txrstcmd = { .cntxtrst = parm[2].value.unumber, .pdfiforst = parm[3].value.unumber, .bpmfiforst = parm[4].value.unumber, .sbpmfiforst = parm[5].value.unumber, .ddrfiforst = parm[6].value.unumber, .sramfiforst = parm[7].value.unumber, .skbptrrst = parm[8].value.unumber, .gnxtfiforst = parm[9].value.unumber, .fbnfiforst = parm[10].value.unumber, .port = parm[11].value.unumber};
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_txrstcmd_set(parm[1].value.unumber, &common_configurations_txrstcmd);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_dbgsel:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_dbgsel_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_clk_gate_cntrl:
    {
        crdp_ds_cmn_bbh_tx_common_configurations_clk_gate_cntrl common_configurations_clk_gate_cntrl = { .bypass_clk_gate = parm[2].value.unumber, .timer_val = parm[3].value.unumber, .keep_alive_en = parm[4].value.unumber, .keep_alive_intrvl = parm[5].value.unumber, .keep_alive_cyc = parm[6].value.unumber};
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_clk_gate_cntrl_set(parm[1].value.unumber, &common_configurations_clk_gate_cntrl);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_gpr:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_gpr_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_general_cfg:
    {
        crdp_ds_cmn_bbh_tx_common_configurations_general_cfg common_configurations_general_cfg = { .discopycrdt = parm[2].value.unumber, .ecnrmrk = parm[3].value.unumber, .cntraddcrc = parm[4].value.unumber, .crcforward = parm[5].value.unumber, .multi_tcont = parm[6].value.unumber, .distargetperport = parm[7].value.unumber, .discrdtchk = parm[8].value.unumber, .takedflt = parm[9].value.unumber, .disfecrdtchk = parm[10].value.unumber, .disallocarb = parm[11].value.unumber, .usefepdonly = parm[12].value.unumber, .consider_most_waited = parm[13].value.unumber, .diseherr = parm[14].value.unumber, .passmtu = parm[15].value.unumber, .cntpertcnt = parm[16].value.unumber};
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_general_cfg_set(parm[1].value.unumber, &common_configurations_general_cfg);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_ecncfg:
    {
        crdp_ds_cmn_bbh_tx_common_configurations_ecncfg common_configurations_ecncfg = { .ecnbyteipv4 = parm[2].value.unumber, .ecnbitipv4 = parm[3].value.unumber, .ecnbyteipv6 = parm[4].value.unumber, .ecnbitipv6 = parm[5].value.unumber, .chksumbyteipv4 = parm[6].value.unumber, .assignedqcnt = parm[7].value.unumber};
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ecncfg_set(parm[1].value.unumber, &common_configurations_ecncfg);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibasel:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibasel_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibaseh:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibaseh_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdroute:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdroute_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdctrl:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdctrl_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_tmbasel:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbasel_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_tmbaseh:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbaseh_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_reorderfifosize:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_reorderfifosize_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_ubuscredits:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ubuscredits_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_creditinit:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_creditinit_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_absrnrcfg:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_absrnrcfg_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber, parm[5].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_epnonucfg:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_epnonucfg_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_epn_sts_credit_init:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_epn_sts_credit_init_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_tcontflush:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tcontflush_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_mirrorrnrcfg:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorrnrcfg_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber, parm[5].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_mirrorcfg:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorcfg_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber, parm[5].value.unumber, parm[6].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_multibbhcfg:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbhcfg_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber, parm[5].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_multibbsrc:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbsrc_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_addr_spreader:
    {
        crdp_ds_cmn_bbh_tx_common_configurations_addr_spreader common_configurations_addr_spreader = { .num_active_dram = parm[2].value.unumber, .en_ddr = parm[3].value.unumber, .en_epsr = parm[4].value.unumber, .simple_spread = parm[5].value.unumber, .active_dram_0 = parm[6].value.unumber, .active_dram_1 = parm[7].value.unumber, .block_spread_zone_en = parm[8].value.unumber, .block_spread_zone = parm[9].value.unumber, .spare = parm[10].value.unumber};
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_addr_spreader_set(parm[1].value.unumber, &common_configurations_addr_spreader);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_flowctrcfg:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_flowctrcfg_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber, parm[5].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_fcrnrcfg:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fcrnrcfg_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber, parm[5].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_fccfg:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fccfg_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_minpkt:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_minpkt_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdack:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdack_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_decprophdr:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_decprophdr_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdsize:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdsize_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdwkuph:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdwkuph_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdempty:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdempty_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_max_pd_th:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_max_pd_th_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_en:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_en_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemoffset:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemoffset_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemthr:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemthr_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_febase:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_febase_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fesize:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fesize_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdbase:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdbase_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdsize:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdsize_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_sgmtwrr:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_sgmtwrr_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_en_init:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_en_init_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_trns_init:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_trns_init_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits2:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits2_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_otfbytes:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfbytes_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber, parm[5].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_otfcmd:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfcmd_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber, parm[5].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_autootfcredits:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_autootfcredits_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_qprof:
    {
        crdp_ds_cmn_bbh_tx_per_port_configurations_qprof per_port_configurations_qprof = { .q0 = parm[3].value.unumber, .q1 = parm[4].value.unumber, .q2 = parm[5].value.unumber, .q3 = parm[6].value.unumber, .q4 = parm[7].value.unumber, .q5 = parm[8].value.unumber, .q6 = parm[9].value.unumber, .q7 = parm[10].value.unumber};
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_qprof_set(parm[1].value.unumber, parm[2].value.unumber, &per_port_configurations_qprof);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_checksumq:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_checksumq_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_absq:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_absq_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_ctrbase:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_ctrbase_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_mtu:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_mtu_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_swrden:
    {
        crdp_ds_cmn_bbh_tx_debug_counters_swrden debug_counters_swrden = { .pdsel = parm[2].value.unumber, .pdvsel = parm[3].value.unumber, .pdemptysel = parm[4].value.unumber, .pdfullsel = parm[5].value.unumber, .pdbemptysel = parm[6].value.unumber, .pdffwkpsel = parm[7].value.unumber, .fbn_0_sel = parm[8].value.unumber, .fbnv_0_sel = parm[9].value.unumber, .fbnempty_0_sel = parm[10].value.unumber, .fbnfull_0_sel = parm[11].value.unumber, .getnext_0_sel = parm[12].value.unumber, .getnextv_0_sel = parm[13].value.unumber, .getnextempty_0_sel = parm[14].value.unumber, .getnextfull_0_sel = parm[15].value.unumber, .fpm_0_sel = parm[16].value.unumber, .sbpm_0_sel = parm[17].value.unumber, .fbnv_1_sel = parm[18].value.unumber, .fbnempty_1_sel = parm[19].value.unumber, .fbnfull_1_sel = parm[20].value.unumber, .getnext_1_sel = parm[21].value.unumber, .getnextv_1_sel = parm[22].value.unumber, .getnextempty_1_sel = parm[23].value.unumber, .getnextfull_1_sel = parm[24].value.unumber, .fpm_1_sel = parm[25].value.unumber, .sbpm_1_sel = parm[26].value.unumber, .fbn_1_sel = parm[27].value.unumber};
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_swrden_set(parm[1].value.unumber, &debug_counters_swrden);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_swrdaddr:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_swrdaddr_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringack:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringack_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringrnrcfg:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringrnrcfg_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringsize:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringsize_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringwkuph:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringwkuph_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringempty:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringempty_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ring_max_pd_th:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ring_max_pd_th_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_rd_ptr:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_rd_ptr_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_wr_ptr:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_wr_ptr_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_idx_to_gem_translate_table_entry:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_idx_to_gem_translate_table_entry_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber, parm[5].value.unumber, parm[6].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_gem_trans_tbl_gem_trns_val:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_gem_trans_tbl_gem_trns_val_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_crdp_ds_cmn_bbh_tx_mac_flow_en_table_gem_en:
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_mac_flow_en_table_gem_en_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    default:
        ag_err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return ag_err;
}

int bcm_crdp_ds_cmn_bbh_tx_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t ag_err;

    switch (parm[0].value.unumber)
    {
    case cli_crdp_ds_cmn_bbh_tx_mac_type:
    {
        uint8_t type;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_mac_type_get(parm[1].value.unumber, parm[2].value.unumber, &type);
        bdmf_session_print(session, "type = %u = 0x%x\n", type, type);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_ddrbyte:
    {
        uint32_t ddrbyte;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ddrbyte_get(parm[1].value.unumber, &ddrbyte);
        bdmf_session_print(session, "ddrbyte = %u = 0x%x\n", ddrbyte, ddrbyte);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_bbcfg_tx:
    {
        uint16_t sbpmsrc;
        uint16_t fpmsrc;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbcfg_tx_get(parm[1].value.unumber, &sbpmsrc, &fpmsrc);
        bdmf_session_print(session, "sbpmsrc = %u = 0x%x\n", sbpmsrc, sbpmsrc);
        bdmf_session_print(session, "fpmsrc = %u = 0x%x\n", fpmsrc, fpmsrc);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_sbpmcfg:
    {
        crdp_ds_cmn_bbh_tx_common_configurations_sbpmcfg common_configurations_sbpmcfg;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_sbpmcfg_get(parm[1].value.unumber, &common_configurations_sbpmcfg);
        bdmf_session_print(session, "freenocntxt = %u = 0x%x\n", common_configurations_sbpmcfg.freenocntxt, common_configurations_sbpmcfg.freenocntxt);
        bdmf_session_print(session, "mc_type_3 = %u = 0x%x\n", common_configurations_sbpmcfg.mc_type_3, common_configurations_sbpmcfg.mc_type_3);
        bdmf_session_print(session, "mc_type_2 = %u = 0x%x\n", common_configurations_sbpmcfg.mc_type_2, common_configurations_sbpmcfg.mc_type_2);
        bdmf_session_print(session, "second_bn_dis = %u = 0x%x\n", common_configurations_sbpmcfg.second_bn_dis, common_configurations_sbpmcfg.second_bn_dis);
        bdmf_session_print(session, "bufsize = %u = 0x%x\n", common_configurations_sbpmcfg.bufsize, common_configurations_sbpmcfg.bufsize);
        bdmf_session_print(session, "enrrspread = %u = 0x%x\n", common_configurations_sbpmcfg.enrrspread, common_configurations_sbpmcfg.enrrspread);
        bdmf_session_print(session, "maxgn = %u = 0x%x\n", common_configurations_sbpmcfg.maxgn, common_configurations_sbpmcfg.maxgn);
        bdmf_session_print(session, "listfreetimer = %u = 0x%x\n", common_configurations_sbpmcfg.listfreetimer, common_configurations_sbpmcfg.listfreetimer);
        bdmf_session_print(session, "listfreethr = %u = 0x%x\n", common_configurations_sbpmcfg.listfreethr, common_configurations_sbpmcfg.listfreethr);
        bdmf_session_print(session, "smid = %u = 0x%x\n", common_configurations_sbpmcfg.smid, common_configurations_sbpmcfg.smid);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_bbsrcid:
    {
        uint16_t bbsrcid;
        bdmf_boolean byp;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbsrcid_get(parm[1].value.unumber, &bbsrcid, &byp);
        bdmf_session_print(session, "bbsrcid = %u = 0x%x\n", bbsrcid, bbsrcid);
        bdmf_session_print(session, "byp = %u = 0x%x\n", byp, byp);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_ddrcfg_tx:
    {
        uint8_t bufsize0;
        uint8_t bufsize1;
        uint8_t hnsize;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrcfg_tx_get(parm[1].value.unumber, &bufsize0, &bufsize1, &hnsize);
        bdmf_session_print(session, "bufsize0 = %u = 0x%x\n", bufsize0, bufsize0);
        bdmf_session_print(session, "bufsize1 = %u = 0x%x\n", bufsize1, bufsize1);
        bdmf_session_print(session, "hnsize = %u = 0x%x\n", hnsize, hnsize);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_pdrnrcfg:
    {
        uint16_t wkpaddr;
        uint8_t task;
        uint16_t bbsrcid;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_pdrnrcfg_get(parm[1].value.unumber, parm[2].value.unumber, &wkpaddr, &task, &bbsrcid);
        bdmf_session_print(session, "wkpaddr = %u = 0x%x\n", wkpaddr, wkpaddr);
        bdmf_session_print(session, "task = %u = 0x%x\n", task, task);
        bdmf_session_print(session, "bbsrcid = %u = 0x%x\n", bbsrcid, bbsrcid);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_txrstcmd:
    {
        crdp_ds_cmn_bbh_tx_common_configurations_txrstcmd common_configurations_txrstcmd;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_txrstcmd_get(parm[1].value.unumber, &common_configurations_txrstcmd);
        bdmf_session_print(session, "cntxtrst = %u = 0x%x\n", common_configurations_txrstcmd.cntxtrst, common_configurations_txrstcmd.cntxtrst);
        bdmf_session_print(session, "pdfiforst = %u = 0x%x\n", common_configurations_txrstcmd.pdfiforst, common_configurations_txrstcmd.pdfiforst);
        bdmf_session_print(session, "bpmfiforst = %u = 0x%x\n", common_configurations_txrstcmd.bpmfiforst, common_configurations_txrstcmd.bpmfiforst);
        bdmf_session_print(session, "sbpmfiforst = %u = 0x%x\n", common_configurations_txrstcmd.sbpmfiforst, common_configurations_txrstcmd.sbpmfiforst);
        bdmf_session_print(session, "ddrfiforst = %u = 0x%x\n", common_configurations_txrstcmd.ddrfiforst, common_configurations_txrstcmd.ddrfiforst);
        bdmf_session_print(session, "sramfiforst = %u = 0x%x\n", common_configurations_txrstcmd.sramfiforst, common_configurations_txrstcmd.sramfiforst);
        bdmf_session_print(session, "skbptrrst = %u = 0x%x\n", common_configurations_txrstcmd.skbptrrst, common_configurations_txrstcmd.skbptrrst);
        bdmf_session_print(session, "gnxtfiforst = %u = 0x%x\n", common_configurations_txrstcmd.gnxtfiforst, common_configurations_txrstcmd.gnxtfiforst);
        bdmf_session_print(session, "fbnfiforst = %u = 0x%x\n", common_configurations_txrstcmd.fbnfiforst, common_configurations_txrstcmd.fbnfiforst);
        bdmf_session_print(session, "port = %u = 0x%x\n", common_configurations_txrstcmd.port, common_configurations_txrstcmd.port);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_dbgsel:
    {
        uint8_t dbgsel;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_dbgsel_get(parm[1].value.unumber, &dbgsel);
        bdmf_session_print(session, "dbgsel = %u = 0x%x\n", dbgsel, dbgsel);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_clk_gate_cntrl:
    {
        crdp_ds_cmn_bbh_tx_common_configurations_clk_gate_cntrl common_configurations_clk_gate_cntrl;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_clk_gate_cntrl_get(parm[1].value.unumber, &common_configurations_clk_gate_cntrl);
        bdmf_session_print(session, "bypass_clk_gate = %u = 0x%x\n", common_configurations_clk_gate_cntrl.bypass_clk_gate, common_configurations_clk_gate_cntrl.bypass_clk_gate);
        bdmf_session_print(session, "timer_val = %u = 0x%x\n", common_configurations_clk_gate_cntrl.timer_val, common_configurations_clk_gate_cntrl.timer_val);
        bdmf_session_print(session, "keep_alive_en = %u = 0x%x\n", common_configurations_clk_gate_cntrl.keep_alive_en, common_configurations_clk_gate_cntrl.keep_alive_en);
        bdmf_session_print(session, "keep_alive_intrvl = %u = 0x%x\n", common_configurations_clk_gate_cntrl.keep_alive_intrvl, common_configurations_clk_gate_cntrl.keep_alive_intrvl);
        bdmf_session_print(session, "keep_alive_cyc = %u = 0x%x\n", common_configurations_clk_gate_cntrl.keep_alive_cyc, common_configurations_clk_gate_cntrl.keep_alive_cyc);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_gpr:
    {
        uint32_t gpr;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_gpr_get(parm[1].value.unumber, &gpr);
        bdmf_session_print(session, "gpr = %u = 0x%x\n", gpr, gpr);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_general_cfg:
    {
        crdp_ds_cmn_bbh_tx_common_configurations_general_cfg common_configurations_general_cfg;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_general_cfg_get(parm[1].value.unumber, &common_configurations_general_cfg);
        bdmf_session_print(session, "discopycrdt = %u = 0x%x\n", common_configurations_general_cfg.discopycrdt, common_configurations_general_cfg.discopycrdt);
        bdmf_session_print(session, "ecnrmrk = %u = 0x%x\n", common_configurations_general_cfg.ecnrmrk, common_configurations_general_cfg.ecnrmrk);
        bdmf_session_print(session, "cntraddcrc = %u = 0x%x\n", common_configurations_general_cfg.cntraddcrc, common_configurations_general_cfg.cntraddcrc);
        bdmf_session_print(session, "crcforward = %u = 0x%x\n", common_configurations_general_cfg.crcforward, common_configurations_general_cfg.crcforward);
        bdmf_session_print(session, "multi_tcont = %u = 0x%x\n", common_configurations_general_cfg.multi_tcont, common_configurations_general_cfg.multi_tcont);
        bdmf_session_print(session, "distargetperport = %u = 0x%x\n", common_configurations_general_cfg.distargetperport, common_configurations_general_cfg.distargetperport);
        bdmf_session_print(session, "discrdtchk = %u = 0x%x\n", common_configurations_general_cfg.discrdtchk, common_configurations_general_cfg.discrdtchk);
        bdmf_session_print(session, "takedflt = %u = 0x%x\n", common_configurations_general_cfg.takedflt, common_configurations_general_cfg.takedflt);
        bdmf_session_print(session, "disfecrdtchk = %u = 0x%x\n", common_configurations_general_cfg.disfecrdtchk, common_configurations_general_cfg.disfecrdtchk);
        bdmf_session_print(session, "disallocarb = %u = 0x%x\n", common_configurations_general_cfg.disallocarb, common_configurations_general_cfg.disallocarb);
        bdmf_session_print(session, "usefepdonly = %u = 0x%x\n", common_configurations_general_cfg.usefepdonly, common_configurations_general_cfg.usefepdonly);
        bdmf_session_print(session, "consider_most_waited = %u = 0x%x\n", common_configurations_general_cfg.consider_most_waited, common_configurations_general_cfg.consider_most_waited);
        bdmf_session_print(session, "diseherr = %u = 0x%x\n", common_configurations_general_cfg.diseherr, common_configurations_general_cfg.diseherr);
        bdmf_session_print(session, "passmtu = %u = 0x%x\n", common_configurations_general_cfg.passmtu, common_configurations_general_cfg.passmtu);
        bdmf_session_print(session, "cntpertcnt = %u = 0x%x\n", common_configurations_general_cfg.cntpertcnt, common_configurations_general_cfg.cntpertcnt);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_ecncfg:
    {
        crdp_ds_cmn_bbh_tx_common_configurations_ecncfg common_configurations_ecncfg;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ecncfg_get(parm[1].value.unumber, &common_configurations_ecncfg);
        bdmf_session_print(session, "ecnbyteipv4 = %u = 0x%x\n", common_configurations_ecncfg.ecnbyteipv4, common_configurations_ecncfg.ecnbyteipv4);
        bdmf_session_print(session, "ecnbitipv4 = %u = 0x%x\n", common_configurations_ecncfg.ecnbitipv4, common_configurations_ecncfg.ecnbitipv4);
        bdmf_session_print(session, "ecnbyteipv6 = %u = 0x%x\n", common_configurations_ecncfg.ecnbyteipv6, common_configurations_ecncfg.ecnbyteipv6);
        bdmf_session_print(session, "ecnbitipv6 = %u = 0x%x\n", common_configurations_ecncfg.ecnbitipv6, common_configurations_ecncfg.ecnbitipv6);
        bdmf_session_print(session, "chksumbyteipv4 = %u = 0x%x\n", common_configurations_ecncfg.chksumbyteipv4, common_configurations_ecncfg.chksumbyteipv4);
        bdmf_session_print(session, "assignedqcnt = %u = 0x%x\n", common_configurations_ecncfg.assignedqcnt, common_configurations_ecncfg.assignedqcnt);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibasel:
    {
        uint32_t ddrfpminibase;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibasel_get(parm[1].value.unumber, parm[2].value.unumber, &ddrfpminibase);
        bdmf_session_print(session, "ddrfpminibase = %u = 0x%x\n", ddrfpminibase, ddrfpminibase);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibaseh:
    {
        uint8_t ddrfpminibase;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibaseh_get(parm[1].value.unumber, parm[2].value.unumber, &ddrfpminibase);
        bdmf_session_print(session, "ddrfpminibase = %u = 0x%x\n", ddrfpminibase, ddrfpminibase);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdroute:
    {
        uint32_t route;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdroute_get(parm[1].value.unumber, &route);
        bdmf_session_print(session, "route = %u = 0x%x\n", route, route);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdctrl:
    {
        uint16_t dest;
        bdmf_boolean en;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdctrl_get(parm[1].value.unumber, &dest, &en);
        bdmf_session_print(session, "dest = %u = 0x%x\n", dest, dest);
        bdmf_session_print(session, "en = %u = 0x%x\n", en, en);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_tmbasel:
    {
        uint32_t ddrtmbase;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbasel_get(parm[1].value.unumber, parm[2].value.unumber, &ddrtmbase);
        bdmf_session_print(session, "ddrtmbase = %u = 0x%x\n", ddrtmbase, ddrtmbase);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_tmbaseh:
    {
        uint8_t ddrtmbase;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbaseh_get(parm[1].value.unumber, parm[2].value.unumber, &ddrtmbase);
        bdmf_session_print(session, "ddrtmbase = %u = 0x%x\n", ddrtmbase, ddrtmbase);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_reorderfifosize:
    {
        uint16_t size;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_reorderfifosize_get(parm[1].value.unumber, parm[2].value.unumber, &size);
        bdmf_session_print(session, "size = %u = 0x%x\n", size, size);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_ubuscredits:
    {
        uint8_t credits;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ubuscredits_get(parm[1].value.unumber, parm[2].value.unumber, &credits);
        bdmf_session_print(session, "credits = %u = 0x%x\n", credits, credits);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_creditinit:
    {
        uint32_t init;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_creditinit_get(parm[1].value.unumber, &init);
        bdmf_session_print(session, "init = %u = 0x%x\n", init, init);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_absrnrcfg:
    {
        uint16_t wkpaddr;
        uint8_t task;
        uint16_t bbsrcid;
        bdmf_boolean ptrrst;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_absrnrcfg_get(parm[1].value.unumber, &wkpaddr, &task, &bbsrcid, &ptrrst);
        bdmf_session_print(session, "wkpaddr = %u = 0x%x\n", wkpaddr, wkpaddr);
        bdmf_session_print(session, "task = %u = 0x%x\n", task, task);
        bdmf_session_print(session, "bbsrcid = %u = 0x%x\n", bbsrcid, bbsrcid);
        bdmf_session_print(session, "ptrrst = %u = 0x%x\n", ptrrst, ptrrst);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_epnonucfg:
    {
        uint8_t numofllids;
        bdmf_boolean acdcrc;
        uint8_t stscreitsinitval;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_epnonucfg_get(parm[1].value.unumber, &numofllids, &acdcrc, &stscreitsinitval);
        bdmf_session_print(session, "numofllids = %u = 0x%x\n", numofllids, numofllids);
        bdmf_session_print(session, "acdcrc = %u = 0x%x\n", acdcrc, acdcrc);
        bdmf_session_print(session, "stscreitsinitval = %u = 0x%x\n", stscreitsinitval, stscreitsinitval);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_epn_sts_credit_init:
    {
        uint32_t init;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_epn_sts_credit_init_get(parm[1].value.unumber, &init);
        bdmf_session_print(session, "init = %u = 0x%x\n", init, init);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_tcontflush:
    {
        uint8_t flushq;
        bdmf_boolean flushvalid;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tcontflush_get(parm[1].value.unumber, &flushq, &flushvalid);
        bdmf_session_print(session, "flushq = %u = 0x%x\n", flushq, flushq);
        bdmf_session_print(session, "flushvalid = %u = 0x%x\n", flushvalid, flushvalid);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_mirrorrnrcfg:
    {
        uint16_t wkpaddr;
        uint8_t task;
        uint16_t bbsrcid;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorrnrcfg_get(parm[1].value.unumber, parm[2].value.unumber, &wkpaddr, &task, &bbsrcid);
        bdmf_session_print(session, "wkpaddr = %u = 0x%x\n", wkpaddr, wkpaddr);
        bdmf_session_print(session, "task = %u = 0x%x\n", task, task);
        bdmf_session_print(session, "bbsrcid = %u = 0x%x\n", bbsrcid, bbsrcid);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_mirrorcfg:
    {
        uint8_t wkpgran;
        bdmf_boolean ptrrst;
        bdmf_boolean enable;
        uint8_t timer;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorcfg_get(parm[1].value.unumber, parm[2].value.unumber, &wkpgran, &ptrrst, &enable, &timer);
        bdmf_session_print(session, "wkpgran = %u = 0x%x\n", wkpgran, wkpgran);
        bdmf_session_print(session, "ptrrst = %u = 0x%x\n", ptrrst, ptrrst);
        bdmf_session_print(session, "enable = %u = 0x%x\n", enable, enable);
        bdmf_session_print(session, "timer = %u = 0x%x\n", timer, timer);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_multibbhcfg:
    {
        uint16_t sninitval;
        bdmf_boolean sninit;
        uint8_t lbctrrst;
        uint8_t mode;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbhcfg_get(parm[1].value.unumber, &sninitval, &sninit, &lbctrrst, &mode);
        bdmf_session_print(session, "sninitval = %u = 0x%x\n", sninitval, sninitval);
        bdmf_session_print(session, "sninit = %u = 0x%x\n", sninit, sninit);
        bdmf_session_print(session, "lbctrrst = %u = 0x%x\n", lbctrrst, lbctrrst);
        bdmf_session_print(session, "mode = %u = 0x%x\n", mode, mode);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_multibbsrc:
    {
        uint16_t bbsrcid;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbsrc_get(parm[1].value.unumber, parm[2].value.unumber, &bbsrcid);
        bdmf_session_print(session, "bbsrcid = %u = 0x%x\n", bbsrcid, bbsrcid);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_addr_spreader:
    {
        crdp_ds_cmn_bbh_tx_common_configurations_addr_spreader common_configurations_addr_spreader;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_addr_spreader_get(parm[1].value.unumber, &common_configurations_addr_spreader);
        bdmf_session_print(session, "num_active_dram = %u = 0x%x\n", common_configurations_addr_spreader.num_active_dram, common_configurations_addr_spreader.num_active_dram);
        bdmf_session_print(session, "en_ddr = %u = 0x%x\n", common_configurations_addr_spreader.en_ddr, common_configurations_addr_spreader.en_ddr);
        bdmf_session_print(session, "en_epsr = %u = 0x%x\n", common_configurations_addr_spreader.en_epsr, common_configurations_addr_spreader.en_epsr);
        bdmf_session_print(session, "simple_spread = %u = 0x%x\n", common_configurations_addr_spreader.simple_spread, common_configurations_addr_spreader.simple_spread);
        bdmf_session_print(session, "active_dram_0 = %u = 0x%x\n", common_configurations_addr_spreader.active_dram_0, common_configurations_addr_spreader.active_dram_0);
        bdmf_session_print(session, "active_dram_1 = %u = 0x%x\n", common_configurations_addr_spreader.active_dram_1, common_configurations_addr_spreader.active_dram_1);
        bdmf_session_print(session, "block_spread_zone_en = %u = 0x%x\n", common_configurations_addr_spreader.block_spread_zone_en, common_configurations_addr_spreader.block_spread_zone_en);
        bdmf_session_print(session, "block_spread_zone = %u = 0x%x\n", common_configurations_addr_spreader.block_spread_zone, common_configurations_addr_spreader.block_spread_zone);
        bdmf_session_print(session, "spare = %u = 0x%x\n", common_configurations_addr_spreader.spare, common_configurations_addr_spreader.spare);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_flowctrcfg:
    {
        bdmf_boolean numports;
        uint8_t numctrs;
        uint8_t macflowcnten;
        uint8_t ctridxcnten;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_flowctrcfg_get(parm[1].value.unumber, &numports, &numctrs, &macflowcnten, &ctridxcnten);
        bdmf_session_print(session, "numports = %u = 0x%x\n", numports, numports);
        bdmf_session_print(session, "numctrs = %u = 0x%x\n", numctrs, numctrs);
        bdmf_session_print(session, "macflowcnten = %u = 0x%x\n", macflowcnten, macflowcnten);
        bdmf_session_print(session, "ctridxcnten = %u = 0x%x\n", ctridxcnten, ctridxcnten);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_fcrnrcfg:
    {
        uint16_t wkpaddr;
        uint8_t task;
        uint16_t bbsrcid;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fcrnrcfg_get(parm[1].value.unumber, parm[2].value.unumber, &wkpaddr, &task, &bbsrcid);
        bdmf_session_print(session, "wkpaddr = %u = 0x%x\n", wkpaddr, wkpaddr);
        bdmf_session_print(session, "task = %u = 0x%x\n", task, task);
        bdmf_session_print(session, "bbsrcid = %u = 0x%x\n", bbsrcid, bbsrcid);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_fccfg:
    {
        uint16_t fc_stblfilter;
        bdmf_boolean fc_en;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fccfg_get(parm[1].value.unumber, &fc_stblfilter, &fc_en);
        bdmf_session_print(session, "fc_stblfilter = %u = 0x%x\n", fc_stblfilter, fc_stblfilter);
        bdmf_session_print(session, "fc_en = %u = 0x%x\n", fc_en, fc_en);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_minpkt:
    {
        uint16_t min;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_minpkt_get(parm[1].value.unumber, &min);
        bdmf_session_print(session, "min = %u = 0x%x\n", min, min);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdack:
    {
        uint32_t q;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdack_get(parm[1].value.unumber, parm[2].value.unumber, &q);
        bdmf_session_print(session, "q = %u = 0x%x\n", q, q);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_decprophdr:
    {
        uint8_t dph;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_decprophdr_get(parm[1].value.unumber, &dph);
        bdmf_session_print(session, "dph = %u = 0x%x\n", dph, dph);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdsize:
    {
        uint16_t fifosize;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdsize_get(parm[1].value.unumber, parm[2].value.unumber, &fifosize);
        bdmf_session_print(session, "fifosize = %u = 0x%x\n", fifosize, fifosize);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdwkuph:
    {
        uint16_t wkupthresh;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdwkuph_get(parm[1].value.unumber, parm[2].value.unumber, &wkupthresh);
        bdmf_session_print(session, "wkupthresh = %u = 0x%x\n", wkupthresh, wkupthresh);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdempty:
    {
        uint16_t empty;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdempty_get(parm[1].value.unumber, parm[2].value.unumber, &empty);
        bdmf_session_print(session, "empty = %u = 0x%x\n", empty, empty);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th:
    {
        uint16_t bytelimit;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_get(parm[1].value.unumber, parm[2].value.unumber, &bytelimit);
        bdmf_session_print(session, "bytelimit = %u = 0x%x\n", bytelimit, bytelimit);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_max_pd_th:
    {
        uint16_t pdlimit;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_max_pd_th_get(parm[1].value.unumber, parm[2].value.unumber, &pdlimit);
        bdmf_session_print(session, "pdlimit = %u = 0x%x\n", pdlimit, pdlimit);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_en:
    {
        uint8_t pdbytelimiten;
        uint8_t pdmaxlimiten;
        uint8_t disfesf;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_en_get(parm[1].value.unumber, &pdbytelimiten, &pdmaxlimiten, &disfesf);
        bdmf_session_print(session, "pdbytelimiten = %u = 0x%x\n", pdbytelimiten, pdbytelimiten);
        bdmf_session_print(session, "pdmaxlimiten = %u = 0x%x\n", pdmaxlimiten, pdmaxlimiten);
        bdmf_session_print(session, "disfesf = %u = 0x%x\n", disfesf, disfesf);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemoffset:
    {
        uint16_t offset0;
        uint16_t offset1;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemoffset_get(parm[1].value.unumber, parm[2].value.unumber, &offset0, &offset1);
        bdmf_session_print(session, "offset0 = %u = 0x%x\n", offset0, offset0);
        bdmf_session_print(session, "offset1 = %u = 0x%x\n", offset1, offset1);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemthr:
    {
        uint16_t thr;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemthr_get(parm[1].value.unumber, parm[2].value.unumber, &thr);
        bdmf_session_print(session, "thr = %u = 0x%x\n", thr, thr);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_febase:
    {
        uint16_t fifobase0;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_febase_get(parm[1].value.unumber, parm[2].value.unumber, &fifobase0);
        bdmf_session_print(session, "fifobase0 = %u = 0x%x\n", fifobase0, fifobase0);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fesize:
    {
        uint16_t fifosize;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fesize_get(parm[1].value.unumber, parm[2].value.unumber, &fifosize);
        bdmf_session_print(session, "fifosize = %u = 0x%x\n", fifosize, fifosize);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdbase:
    {
        uint16_t fifobase0;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdbase_get(parm[1].value.unumber, parm[2].value.unumber, &fifobase0);
        bdmf_session_print(session, "fifobase0 = %u = 0x%x\n", fifobase0, fifobase0);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdsize:
    {
        uint16_t fifosize0;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdsize_get(parm[1].value.unumber, parm[2].value.unumber, &fifosize0);
        bdmf_session_print(session, "fifosize0 = %u = 0x%x\n", fifosize0, fifosize0);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_sgmtwrr:
    {
        uint8_t w0;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_sgmtwrr_get(parm[1].value.unumber, parm[2].value.unumber, &w0);
        bdmf_session_print(session, "w0 = %u = 0x%x\n", w0, w0);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits:
    {
        uint8_t init;
        uint16_t min_pd;
        uint16_t min_data;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits_get(parm[1].value.unumber, &init, &min_pd, &min_data);
        bdmf_session_print(session, "init = %u = 0x%x\n", init, init);
        bdmf_session_print(session, "min_pd = %u = 0x%x\n", min_pd, min_pd);
        bdmf_session_print(session, "min_data = %u = 0x%x\n", min_data, min_data);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_en_init:
    {
        uint16_t init;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_en_init_get(parm[1].value.unumber, &init);
        bdmf_session_print(session, "init = %u = 0x%x\n", init, init);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_trns_init:
    {
        uint8_t init;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_trns_init_get(parm[1].value.unumber, &init);
        bdmf_session_print(session, "init = %u = 0x%x\n", init, init);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits2:
    {
        uint32_t init;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits2_get(parm[1].value.unumber, &init);
        bdmf_session_print(session, "init = %u = 0x%x\n", init, init);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_otfbytes:
    {
        uint16_t ddr;
        uint16_t psram0;
        uint16_t psram1;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfbytes_get(parm[1].value.unumber, parm[2].value.unumber, &ddr, &psram0, &psram1);
        bdmf_session_print(session, "ddr = %u = 0x%x\n", ddr, ddr);
        bdmf_session_print(session, "psram0 = %u = 0x%x\n", psram0, psram0);
        bdmf_session_print(session, "psram1 = %u = 0x%x\n", psram1, psram1);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_otfcmd:
    {
        uint8_t ddr;
        uint8_t psram0;
        uint8_t psram1;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfcmd_get(parm[1].value.unumber, parm[2].value.unumber, &ddr, &psram0, &psram1);
        bdmf_session_print(session, "ddr = %u = 0x%x\n", ddr, ddr);
        bdmf_session_print(session, "psram0 = %u = 0x%x\n", psram0, psram0);
        bdmf_session_print(session, "psram1 = %u = 0x%x\n", psram1, psram1);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_autootfcredits:
    {
        uint8_t numports;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_autootfcredits_get(parm[1].value.unumber, &numports);
        bdmf_session_print(session, "numports = %u = 0x%x\n", numports, numports);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_qprof:
    {
        crdp_ds_cmn_bbh_tx_per_port_configurations_qprof per_port_configurations_qprof;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_qprof_get(parm[1].value.unumber, parm[2].value.unumber, &per_port_configurations_qprof);
        bdmf_session_print(session, "q0 = %u = 0x%x\n", per_port_configurations_qprof.q0, per_port_configurations_qprof.q0);
        bdmf_session_print(session, "q1 = %u = 0x%x\n", per_port_configurations_qprof.q1, per_port_configurations_qprof.q1);
        bdmf_session_print(session, "q2 = %u = 0x%x\n", per_port_configurations_qprof.q2, per_port_configurations_qprof.q2);
        bdmf_session_print(session, "q3 = %u = 0x%x\n", per_port_configurations_qprof.q3, per_port_configurations_qprof.q3);
        bdmf_session_print(session, "q4 = %u = 0x%x\n", per_port_configurations_qprof.q4, per_port_configurations_qprof.q4);
        bdmf_session_print(session, "q5 = %u = 0x%x\n", per_port_configurations_qprof.q5, per_port_configurations_qprof.q5);
        bdmf_session_print(session, "q6 = %u = 0x%x\n", per_port_configurations_qprof.q6, per_port_configurations_qprof.q6);
        bdmf_session_print(session, "q7 = %u = 0x%x\n", per_port_configurations_qprof.q7, per_port_configurations_qprof.q7);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_checksumq:
    {
        uint8_t q;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_checksumq_get(parm[1].value.unumber, &q);
        bdmf_session_print(session, "q = %u = 0x%x\n", q, q);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_absq:
    {
        uint8_t q;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_absq_get(parm[1].value.unumber, &q);
        bdmf_session_print(session, "q = %u = 0x%x\n", q, q);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_ctrbase:
    {
        uint16_t base;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_ctrbase_get(parm[1].value.unumber, parm[2].value.unumber, &base);
        bdmf_session_print(session, "base = %u = 0x%x\n", base, base);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_mtu:
    {
        uint16_t mtu;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_mtu_get(parm[1].value.unumber, parm[2].value.unumber, &mtu);
        bdmf_session_print(session, "mtu = %u = 0x%x\n", mtu, mtu);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_txsram0pd:
    {
        uint32_t srampd;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_txsram0pd_get(parm[1].value.unumber, &srampd);
        bdmf_session_print(session, "srampd = %u = 0x%x\n", srampd, srampd);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_txsram1pd:
    {
        uint32_t srampd;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_txsram1pd_get(parm[1].value.unumber, &srampd);
        bdmf_session_print(session, "srampd = %u = 0x%x\n", srampd, srampd);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_txddrpd:
    {
        uint32_t ddrpd;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_txddrpd_get(parm[1].value.unumber, &ddrpd);
        bdmf_session_print(session, "ddrpd = %u = 0x%x\n", ddrpd, ddrpd);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_pddrop:
    {
        uint16_t pddrop;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pddrop_get(parm[1].value.unumber, &pddrop);
        bdmf_session_print(session, "pddrop = %u = 0x%x\n", pddrop, pddrop);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_epnlenerr:
    {
        uint8_t lenerr;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_epnlenerr_get(parm[1].value.unumber, &lenerr);
        bdmf_session_print(session, "lenerr = %u = 0x%x\n", lenerr, lenerr);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_absptr:
    {
        uint8_t rdptr;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_absptr_get(parm[1].value.unumber, &rdptr);
        bdmf_session_print(session, "rdptr = %u = 0x%x\n", rdptr, rdptr);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_getnextnull:
    {
        uint16_t getnextnull;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_getnextnull_get(parm[1].value.unumber, &getnextnull);
        bdmf_session_print(session, "getnextnull = %u = 0x%x\n", getnextnull, getnextnull);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_getnextdrop:
    {
        uint16_t getnextdrop;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_getnextdrop_get(parm[1].value.unumber, &getnextdrop);
        bdmf_session_print(session, "getnextdrop = %u = 0x%x\n", getnextdrop, getnextdrop);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_inputfifodrop:
    {
        uint16_t inputfifodrop;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_inputfifodrop_get(parm[1].value.unumber, &inputfifodrop);
        bdmf_session_print(session, "inputfifodrop = %u = 0x%x\n", inputfifodrop, inputfifodrop);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_sram0pkt:
    {
        uint32_t srampkt;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_sram0pkt_get(parm[1].value.unumber, &srampkt);
        bdmf_session_print(session, "srampkt = %u = 0x%x\n", srampkt, srampkt);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_sram1pkt:
    {
        uint32_t srampkt;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_sram1pkt_get(parm[1].value.unumber, &srampkt);
        bdmf_session_print(session, "srampkt = %u = 0x%x\n", srampkt, srampkt);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_ddrpkt:
    {
        uint32_t ddrpkt;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ddrpkt_get(parm[1].value.unumber, &ddrpkt);
        bdmf_session_print(session, "ddrpkt = %u = 0x%x\n", ddrpkt, ddrpkt);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_txsram0byte:
    {
        uint32_t srambyte;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_txsram0byte_get(parm[1].value.unumber, &srambyte);
        bdmf_session_print(session, "srambyte = %u = 0x%x\n", srambyte, srambyte);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_txsram1byte:
    {
        uint32_t srambyte;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_txsram1byte_get(parm[1].value.unumber, &srambyte);
        bdmf_session_print(session, "srambyte = %u = 0x%x\n", srambyte, srambyte);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_swrden:
    {
        crdp_ds_cmn_bbh_tx_debug_counters_swrden debug_counters_swrden;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_swrden_get(parm[1].value.unumber, &debug_counters_swrden);
        bdmf_session_print(session, "pdsel = %u = 0x%x\n", debug_counters_swrden.pdsel, debug_counters_swrden.pdsel);
        bdmf_session_print(session, "pdvsel = %u = 0x%x\n", debug_counters_swrden.pdvsel, debug_counters_swrden.pdvsel);
        bdmf_session_print(session, "pdemptysel = %u = 0x%x\n", debug_counters_swrden.pdemptysel, debug_counters_swrden.pdemptysel);
        bdmf_session_print(session, "pdfullsel = %u = 0x%x\n", debug_counters_swrden.pdfullsel, debug_counters_swrden.pdfullsel);
        bdmf_session_print(session, "pdbemptysel = %u = 0x%x\n", debug_counters_swrden.pdbemptysel, debug_counters_swrden.pdbemptysel);
        bdmf_session_print(session, "pdffwkpsel = %u = 0x%x\n", debug_counters_swrden.pdffwkpsel, debug_counters_swrden.pdffwkpsel);
        bdmf_session_print(session, "fbn_0_sel = %u = 0x%x\n", debug_counters_swrden.fbn_0_sel, debug_counters_swrden.fbn_0_sel);
        bdmf_session_print(session, "fbnv_0_sel = %u = 0x%x\n", debug_counters_swrden.fbnv_0_sel, debug_counters_swrden.fbnv_0_sel);
        bdmf_session_print(session, "fbnempty_0_sel = %u = 0x%x\n", debug_counters_swrden.fbnempty_0_sel, debug_counters_swrden.fbnempty_0_sel);
        bdmf_session_print(session, "fbnfull_0_sel = %u = 0x%x\n", debug_counters_swrden.fbnfull_0_sel, debug_counters_swrden.fbnfull_0_sel);
        bdmf_session_print(session, "getnext_0_sel = %u = 0x%x\n", debug_counters_swrden.getnext_0_sel, debug_counters_swrden.getnext_0_sel);
        bdmf_session_print(session, "getnextv_0_sel = %u = 0x%x\n", debug_counters_swrden.getnextv_0_sel, debug_counters_swrden.getnextv_0_sel);
        bdmf_session_print(session, "getnextempty_0_sel = %u = 0x%x\n", debug_counters_swrden.getnextempty_0_sel, debug_counters_swrden.getnextempty_0_sel);
        bdmf_session_print(session, "getnextfull_0_sel = %u = 0x%x\n", debug_counters_swrden.getnextfull_0_sel, debug_counters_swrden.getnextfull_0_sel);
        bdmf_session_print(session, "fpm_0_sel = %u = 0x%x\n", debug_counters_swrden.fpm_0_sel, debug_counters_swrden.fpm_0_sel);
        bdmf_session_print(session, "sbpm_0_sel = %u = 0x%x\n", debug_counters_swrden.sbpm_0_sel, debug_counters_swrden.sbpm_0_sel);
        bdmf_session_print(session, "fbnv_1_sel = %u = 0x%x\n", debug_counters_swrden.fbnv_1_sel, debug_counters_swrden.fbnv_1_sel);
        bdmf_session_print(session, "fbnempty_1_sel = %u = 0x%x\n", debug_counters_swrden.fbnempty_1_sel, debug_counters_swrden.fbnempty_1_sel);
        bdmf_session_print(session, "fbnfull_1_sel = %u = 0x%x\n", debug_counters_swrden.fbnfull_1_sel, debug_counters_swrden.fbnfull_1_sel);
        bdmf_session_print(session, "getnext_1_sel = %u = 0x%x\n", debug_counters_swrden.getnext_1_sel, debug_counters_swrden.getnext_1_sel);
        bdmf_session_print(session, "getnextv_1_sel = %u = 0x%x\n", debug_counters_swrden.getnextv_1_sel, debug_counters_swrden.getnextv_1_sel);
        bdmf_session_print(session, "getnextempty_1_sel = %u = 0x%x\n", debug_counters_swrden.getnextempty_1_sel, debug_counters_swrden.getnextempty_1_sel);
        bdmf_session_print(session, "getnextfull_1_sel = %u = 0x%x\n", debug_counters_swrden.getnextfull_1_sel, debug_counters_swrden.getnextfull_1_sel);
        bdmf_session_print(session, "fpm_1_sel = %u = 0x%x\n", debug_counters_swrden.fpm_1_sel, debug_counters_swrden.fpm_1_sel);
        bdmf_session_print(session, "sbpm_1_sel = %u = 0x%x\n", debug_counters_swrden.sbpm_1_sel, debug_counters_swrden.sbpm_1_sel);
        bdmf_session_print(session, "fbn_1_sel = %u = 0x%x\n", debug_counters_swrden.fbn_1_sel, debug_counters_swrden.fbn_1_sel);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_swrdaddr:
    {
        uint16_t rdaddr;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_swrdaddr_get(parm[1].value.unumber, &rdaddr);
        bdmf_session_print(session, "rdaddr = %u = 0x%x\n", rdaddr, rdaddr);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_swrddata:
    {
        uint32_t data;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_swrddata_get(parm[1].value.unumber, &data);
        bdmf_session_print(session, "data = %u = 0x%x\n", data, data);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_unifiedpkt:
    {
        uint32_t unified_pkt;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_unifiedpkt_get(parm[1].value.unumber, parm[2].value.unumber, &unified_pkt);
        bdmf_session_print(session, "unified_pkt = %u = 0x%x\n", unified_pkt, unified_pkt);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_unifiedbyte:
    {
        uint32_t ddrbyte;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_unifiedbyte_get(parm[1].value.unumber, parm[2].value.unumber, &ddrbyte);
        bdmf_session_print(session, "ddrbyte = %u = 0x%x\n", ddrbyte, ddrbyte);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_dbgoutreg:
    {
        crdp_ds_cmn_bbh_tx_debug_counters_dbgoutreg debug_counters_dbgoutreg;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_dbgoutreg_get(parm[1].value.unumber, parm[2].value.unumber, &debug_counters_dbgoutreg);
        bdmf_session_print(session, "debug_out_reg[0] = %u = 0x%x\n", debug_counters_dbgoutreg.debug_out_reg[0], debug_counters_dbgoutreg.debug_out_reg[0]);
        bdmf_session_print(session, "debug_out_reg[1] = %u = 0x%x\n", debug_counters_dbgoutreg.debug_out_reg[1], debug_counters_dbgoutreg.debug_out_reg[1]);
        bdmf_session_print(session, "debug_out_reg[2] = %u = 0x%x\n", debug_counters_dbgoutreg.debug_out_reg[2], debug_counters_dbgoutreg.debug_out_reg[2]);
        bdmf_session_print(session, "debug_out_reg[3] = %u = 0x%x\n", debug_counters_dbgoutreg.debug_out_reg[3], debug_counters_dbgoutreg.debug_out_reg[3]);
        bdmf_session_print(session, "debug_out_reg[4] = %u = 0x%x\n", debug_counters_dbgoutreg.debug_out_reg[4], debug_counters_dbgoutreg.debug_out_reg[4]);
        bdmf_session_print(session, "debug_out_reg[5] = %u = 0x%x\n", debug_counters_dbgoutreg.debug_out_reg[5], debug_counters_dbgoutreg.debug_out_reg[5]);
        bdmf_session_print(session, "debug_out_reg[6] = %u = 0x%x\n", debug_counters_dbgoutreg.debug_out_reg[6], debug_counters_dbgoutreg.debug_out_reg[6]);
        bdmf_session_print(session, "debug_out_reg[7] = %u = 0x%x\n", debug_counters_dbgoutreg.debug_out_reg[7], debug_counters_dbgoutreg.debug_out_reg[7]);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_in_segmentation:
    {
        uint32_t in_segmentation;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_in_segmentation_get(parm[1].value.unumber, &in_segmentation);
        bdmf_session_print(session, "in_segmentation = %u = 0x%x\n", in_segmentation, in_segmentation);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_unified_data_credits:
    {
        uint16_t credits;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_unified_data_credits_get(parm[1].value.unumber, parm[2].value.unumber, &credits);
        bdmf_session_print(session, "credits = %u = 0x%x\n", credits, credits);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_unified_pd_credits:
    {
        uint16_t credits;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_unified_pd_credits_get(parm[1].value.unumber, parm[2].value.unumber, &credits);
        bdmf_session_print(session, "credits = %u = 0x%x\n", credits, credits);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_disflowdroppkt:
    {
        uint32_t droppkt;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_disflowdroppkt_get(parm[1].value.unumber, &droppkt);
        bdmf_session_print(session, "droppkt = %u = 0x%x\n", droppkt, droppkt);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_disflowdropbyte:
    {
        uint32_t dropbyte;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_disflowdropbyte_get(parm[1].value.unumber, &dropbyte);
        bdmf_session_print(session, "dropbyte = %u = 0x%x\n", dropbyte, dropbyte);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_ecnpkt:
    {
        uint32_t ecnpkt;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ecnpkt_get(parm[1].value.unumber, &ecnpkt);
        bdmf_session_print(session, "ecnpkt = %u = 0x%x\n", ecnpkt, ecnpkt);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_ecnbytes:
    {
        uint32_t ecnbytes;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ecnbytes_get(parm[1].value.unumber, &ecnbytes);
        bdmf_session_print(session, "ecnbytes = %u = 0x%x\n", ecnbytes, ecnbytes);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_ecnmarkerr:
    {
        uint16_t v1;
        uint16_t v2;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ecnmarkerr_get(parm[1].value.unumber, &v1, &v2);
        bdmf_session_print(session, "v1 = %u = 0x%x\n", v1, v1);
        bdmf_session_print(session, "v2 = %u = 0x%x\n", v2, v2);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_ecnlenerr:
    {
        uint16_t v1;
        uint16_t v2;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ecnlenerr_get(parm[1].value.unumber, &v1, &v2);
        bdmf_session_print(session, "v1 = %u = 0x%x\n", v1, v1);
        bdmf_session_print(session, "v2 = %u = 0x%x\n", v2, v2);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_flush_info:
    {
        uint16_t sn;
        uint8_t pdfifoempty;
        uint8_t pdarrayempty;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_flush_info_get(parm[1].value.unumber, &sn, &pdfifoempty, &pdarrayempty);
        bdmf_session_print(session, "sn = %u = 0x%x\n", sn, sn);
        bdmf_session_print(session, "pdfifoempty = %u = 0x%x\n", pdfifoempty, pdfifoempty);
        bdmf_session_print(session, "pdarrayempty = %u = 0x%x\n", pdarrayempty, pdarrayempty);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_flush_info2:
    {
        uint8_t pfbingempty;
        uint8_t fepdempty;
        uint8_t fedataempty;
        uint8_t portvld;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_flush_info2_get(parm[1].value.unumber, &pfbingempty, &fepdempty, &fedataempty, &portvld);
        bdmf_session_print(session, "pfbingempty = %u = 0x%x\n", pfbingempty, pfbingempty);
        bdmf_session_print(session, "fepdempty = %u = 0x%x\n", fepdempty, fepdempty);
        bdmf_session_print(session, "fedataempty = %u = 0x%x\n", fedataempty, fedataempty);
        bdmf_session_print(session, "portvld = %u = 0x%x\n", portvld, portvld);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_pon_flush_info:
    {
        uint32_t tcont_empty;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pon_flush_info_get(parm[1].value.unumber, &tcont_empty);
        bdmf_session_print(session, "tcont_empty = %u = 0x%x\n", tcont_empty, tcont_empty);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_pon_flush_info_2:
    {
        bdmf_boolean tcont_empty;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pon_flush_info_2_get(parm[1].value.unumber, &tcont_empty);
        bdmf_session_print(session, "tcont_empty = %u = 0x%x\n", tcont_empty, tcont_empty);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_pd_eh_mismatch:
    {
        uint16_t cnt;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pd_eh_mismatch_get(parm[1].value.unumber, &cnt);
        bdmf_session_print(session, "cnt = %u = 0x%x\n", cnt, cnt);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_pd_eh_mismatch_data:
    {
        uint8_t port;
        uint16_t plen;
        uint8_t pktnum;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pd_eh_mismatch_data_get(parm[1].value.unumber, &port, &plen, &pktnum);
        bdmf_session_print(session, "port = %u = 0x%x\n", port, port);
        bdmf_session_print(session, "plen = %u = 0x%x\n", plen, plen);
        bdmf_session_print(session, "pktnum = %u = 0x%x\n", pktnum, pktnum);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_outofrange_errors:
    {
        bdmf_boolean macflow;
        bdmf_boolean ctridx;
        uint8_t port;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_outofrange_errors_get(parm[1].value.unumber, &macflow, &ctridx, &port);
        bdmf_session_print(session, "macflow = %u = 0x%x\n", macflow, macflow);
        bdmf_session_print(session, "ctridx = %u = 0x%x\n", ctridx, ctridx);
        bdmf_session_print(session, "port = %u = 0x%x\n", port, port);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_gemdroppkt:
    {
        uint32_t pkt;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_gemdroppkt_get(parm[1].value.unumber, parm[2].value.unumber, &pkt);
        bdmf_session_print(session, "pkt = %u = 0x%x\n", pkt, pkt);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_gemdropbytes:
    {
        uint32_t bytes;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_gemdropbytes_get(parm[1].value.unumber, parm[2].value.unumber, &bytes);
        bdmf_session_print(session, "bytes = %u = 0x%x\n", bytes, bytes);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfddr:
    {
        uint8_t value;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfddr_get(parm[1].value.unumber, parm[2].value.unumber, &value);
        bdmf_session_print(session, "value = %u = 0x%x\n", value, value);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfddr:
    {
        uint16_t value;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfddr_get(parm[1].value.unumber, parm[2].value.unumber, &value);
        bdmf_session_print(session, "value = %u = 0x%x\n", value, value);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfepsram:
    {
        uint8_t value;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfepsram_get(parm[1].value.unumber, parm[2].value.unumber, &value);
        bdmf_session_print(session, "value = %u = 0x%x\n", value, value);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfepsram:
    {
        uint16_t value;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfepsram_get(parm[1].value.unumber, parm[2].value.unumber, &value);
        bdmf_session_print(session, "value = %u = 0x%x\n", value, value);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_gnext:
    {
        uint32_t entry;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_gnext_get(parm[1].value.unumber, parm[2].value.unumber, &entry);
        bdmf_session_print(session, "entry = %u = 0x%x\n", entry, entry);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_pdarray:
    {
        uint32_t entry;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pdarray_get(parm[1].value.unumber, parm[2].value.unumber, &entry);
        bdmf_session_print(session, "entry = %u = 0x%x\n", entry, entry);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_curpd:
    {
        uint32_t entry;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_curpd_get(parm[1].value.unumber, parm[2].value.unumber, &entry);
        bdmf_session_print(session, "entry = %u = 0x%x\n", entry, entry);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_space4req:
    {
        uint8_t resps;
        uint8_t target_mem;
        uint8_t fe;
        uint8_t dp;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_space4req_get(parm[1].value.unumber, &resps, &target_mem, &fe, &dp);
        bdmf_session_print(session, "resps = %u = 0x%x\n", resps, resps);
        bdmf_session_print(session, "target_mem = %u = 0x%x\n", target_mem, target_mem);
        bdmf_session_print(session, "fe = %u = 0x%x\n", fe, fe);
        bdmf_session_print(session, "dp = %u = 0x%x\n", dp, dp);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_seginfo:
    {
        uint8_t pdempty;
        uint8_t gnrdy0;
        uint8_t gnrdy1;
        uint8_t qrdy;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_seginfo_get(parm[1].value.unumber, &pdempty, &gnrdy0, &gnrdy1, &qrdy);
        bdmf_session_print(session, "pdempty = %u = 0x%x\n", pdempty, pdempty);
        bdmf_session_print(session, "gnrdy0 = %u = 0x%x\n", gnrdy0, gnrdy0);
        bdmf_session_print(session, "gnrdy1 = %u = 0x%x\n", gnrdy1, gnrdy1);
        bdmf_session_print(session, "qrdy = %u = 0x%x\n", qrdy, qrdy);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_ehdatval:
    {
        uint8_t val;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ehdatval_get(parm[1].value.unumber, &val);
        bdmf_session_print(session, "val = %u = 0x%x\n", val, val);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_ehdat:
    {
        uint32_t data;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ehdat_get(parm[1].value.unumber, parm[2].value.unumber, &data);
        bdmf_session_print(session, "data = %u = 0x%x\n", data, data);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_rmtpdocc:
    {
        uint16_t occ1;
        uint16_t occ2;
        uint16_t occ3;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rmtpdocc_get(parm[1].value.unumber, &occ1, &occ2, &occ3);
        bdmf_session_print(session, "occ1 = %u = 0x%x\n", occ1, occ1);
        bdmf_session_print(session, "occ2 = %u = 0x%x\n", occ2, occ2);
        bdmf_session_print(session, "occ3 = %u = 0x%x\n", occ3, occ3);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_rmtbytes:
    {
        uint32_t val;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rmtbytes_get(parm[1].value.unumber, &val);
        bdmf_session_print(session, "val = %u = 0x%x\n", val, val);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_rmtsn:
    {
        uint16_t sn0;
        uint16_t sn1;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rmtsn_get(parm[1].value.unumber, parm[2].value.unumber, &sn0, &sn1);
        bdmf_session_print(session, "sn0 = %u = 0x%x\n", sn0, sn0);
        bdmf_session_print(session, "sn1 = %u = 0x%x\n", sn1, sn1);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_rmtlbcnt:
    {
        uint32_t val;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rmtlbcnt_get(parm[1].value.unumber, parm[2].value.unumber, &val);
        bdmf_session_print(session, "val = %u = 0x%x\n", val, val);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_respspd:
    {
        uint8_t credit;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_respspd_get(parm[1].value.unumber, parm[2].value.unumber, &credit);
        bdmf_session_print(session, "credit = %u = 0x%x\n", credit, credit);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_respsdata:
    {
        uint8_t credit;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_respsdata_get(parm[1].value.unumber, parm[2].value.unumber, &credit);
        bdmf_session_print(session, "credit = %u = 0x%x\n", credit, credit);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_rnrsmpdcnt:
    {
        uint32_t value;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rnrsmpdcnt_get(parm[1].value.unumber, parm[2].value.unumber, &value);
        bdmf_session_print(session, "value = %u = 0x%x\n", value, value);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_rnrsmbytecnt:
    {
        uint32_t value;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rnrsmbytecnt_get(parm[1].value.unumber, parm[2].value.unumber, &value);
        bdmf_session_print(session, "value = %u = 0x%x\n", value, value);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_portdbg:
    {
        uint32_t data;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_portdbg_get(parm[1].value.unumber, parm[2].value.unumber, &data);
        bdmf_session_print(session, "data = %u = 0x%x\n", data, data);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_respdbg:
    {
        uint32_t data;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_respdbg_get(parm[1].value.unumber, parm[2].value.unumber, &data);
        bdmf_session_print(session, "data = %u = 0x%x\n", data, data);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_fe_credits:
    {
        uint16_t dcredits;
        uint16_t pcredits;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_fe_credits_get(parm[1].value.unumber, parm[2].value.unumber, &dcredits, &pcredits);
        bdmf_session_print(session, "dcredits = %u = 0x%x\n", dcredits, dcredits);
        bdmf_session_print(session, "pcredits = %u = 0x%x\n", pcredits, pcredits);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfddrpon:
    {
        uint8_t value;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfddrpon_get(parm[1].value.unumber, parm[2].value.unumber, &value);
        bdmf_session_print(session, "value = %u = 0x%x\n", value, value);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfddrpon:
    {
        uint16_t value;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfddrpon_get(parm[1].value.unumber, parm[2].value.unumber, &value);
        bdmf_session_print(session, "value = %u = 0x%x\n", value, value);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfepsrampon:
    {
        uint8_t value;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfepsrampon_get(parm[1].value.unumber, parm[2].value.unumber, &value);
        bdmf_session_print(session, "value = %u = 0x%x\n", value, value);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfepsrampon:
    {
        uint16_t value;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfepsrampon_get(parm[1].value.unumber, parm[2].value.unumber, &value);
        bdmf_session_print(session, "value = %u = 0x%x\n", value, value);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_fe_pointers:
    {
        uint16_t wrptr;
        uint16_t rdptr;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_fe_pointers_get(parm[1].value.unumber, parm[2].value.unumber, &wrptr, &rdptr);
        bdmf_session_print(session, "wrptr = %u = 0x%x\n", wrptr, wrptr);
        bdmf_session_print(session, "rdptr = %u = 0x%x\n", rdptr, rdptr);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_mtudrop:
    {
        uint32_t drop;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_mtudrop_get(parm[1].value.unumber, parm[2].value.unumber, &drop);
        bdmf_session_print(session, "drop = %u = 0x%x\n", drop, drop);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_mtudropinfo:
    {
        uint16_t pktlen;
        uint16_t agglen;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_mtudropinfo_get(parm[1].value.unumber, parm[2].value.unumber, &pktlen, &agglen);
        bdmf_session_print(session, "pktlen = %u = 0x%x\n", pktlen, pktlen);
        bdmf_session_print(session, "agglen = %u = 0x%x\n", agglen, agglen);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_debug_counters_dpherr:
    {
        uint32_t val;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_dpherr_get(parm[1].value.unumber, parm[2].value.unumber, &val);
        bdmf_session_print(session, "val = %u = 0x%x\n", val, val);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringack:
    {
        uint16_t q;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringack_get(parm[1].value.unumber, &q);
        bdmf_session_print(session, "q = %u = 0x%x\n", q, q);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringrnrcfg:
    {
        uint16_t wkpaddr;
        uint8_t task;
        uint16_t bbsrcid;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringrnrcfg_get(parm[1].value.unumber, &wkpaddr, &task, &bbsrcid);
        bdmf_session_print(session, "wkpaddr = %u = 0x%x\n", wkpaddr, wkpaddr);
        bdmf_session_print(session, "task = %u = 0x%x\n", task, task);
        bdmf_session_print(session, "bbsrcid = %u = 0x%x\n", bbsrcid, bbsrcid);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringsize:
    {
        uint16_t fifosize;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringsize_get(parm[1].value.unumber, parm[2].value.unumber, &fifosize);
        bdmf_session_print(session, "fifosize = %u = 0x%x\n", fifosize, fifosize);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringwkuph:
    {
        uint16_t wkupthresh;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringwkuph_get(parm[1].value.unumber, parm[2].value.unumber, &wkupthresh);
        bdmf_session_print(session, "wkupthresh = %u = 0x%x\n", wkupthresh, wkupthresh);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringempty:
    {
        uint8_t empty;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringempty_get(parm[1].value.unumber, parm[2].value.unumber, &empty);
        bdmf_session_print(session, "empty = %u = 0x%x\n", empty, empty);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ring_max_pd_th:
    {
        uint16_t pdlimit;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ring_max_pd_th_get(parm[1].value.unumber, parm[2].value.unumber, &pdlimit);
        bdmf_session_print(session, "pdlimit = %u = 0x%x\n", pdlimit, pdlimit);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_rd_ptr:
    {
        uint16_t rdptr;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_rd_ptr_get(parm[1].value.unumber, parm[2].value.unumber, &rdptr);
        bdmf_session_print(session, "rdptr = %u = 0x%x\n", rdptr, rdptr);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_wr_ptr:
    {
        uint16_t wrptr;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_wr_ptr_get(parm[1].value.unumber, parm[2].value.unumber, &wrptr);
        bdmf_session_print(session, "wrptr = %u = 0x%x\n", wrptr, wrptr);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_idx_to_gem_translate_table_entry:
    {
        uint16_t flow;
        uint16_t gem;
        bdmf_boolean valid;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_idx_to_gem_translate_table_entry_get(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, &flow, &gem, &valid);
        bdmf_session_print(session, "flow = %u = 0x%x\n", flow, flow);
        bdmf_session_print(session, "gem = %u = 0x%x\n", gem, gem);
        bdmf_session_print(session, "valid = %u = 0x%x\n", valid, valid);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_gem_trans_tbl_gem_trns_val:
    {
        uint32_t val;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_gem_trans_tbl_gem_trns_val_get(parm[1].value.unumber, parm[2].value.unumber, &val);
        bdmf_session_print(session, "val = %u = 0x%x\n", val, val);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t64:
    {
        uint32_t t64;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t64_get(parm[1].value.unumber, parm[2].value.unumber, &t64);
        bdmf_session_print(session, "t64 = %u = 0x%x\n", t64, t64);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t127:
    {
        uint32_t t127;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t127_get(parm[1].value.unumber, parm[2].value.unumber, &t127);
        bdmf_session_print(session, "t127 = %u = 0x%x\n", t127, t127);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t255:
    {
        uint32_t t255;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t255_get(parm[1].value.unumber, parm[2].value.unumber, &t255);
        bdmf_session_print(session, "t255 = %u = 0x%x\n", t255, t255);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t511:
    {
        uint32_t t511;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t511_get(parm[1].value.unumber, parm[2].value.unumber, &t511);
        bdmf_session_print(session, "t511 = %u = 0x%x\n", t511, t511);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t1023:
    {
        uint32_t t1023;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t1023_get(parm[1].value.unumber, parm[2].value.unumber, &t1023);
        bdmf_session_print(session, "t1023 = %u = 0x%x\n", t1023, t1023);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t1518:
    {
        uint32_t t1518;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t1518_get(parm[1].value.unumber, parm[2].value.unumber, &t1518);
        bdmf_session_print(session, "t1518 = %u = 0x%x\n", t1518, t1518);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t2047:
    {
        uint32_t t1518;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t2047_get(parm[1].value.unumber, parm[2].value.unumber, &t1518);
        bdmf_session_print(session, "t1518 = %u = 0x%x\n", t1518, t1518);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t4095:
    {
        uint32_t t4095;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t4095_get(parm[1].value.unumber, parm[2].value.unumber, &t4095);
        bdmf_session_print(session, "t4095 = %u = 0x%x\n", t4095, t4095);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t9216:
    {
        uint32_t t9216;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t9216_get(parm[1].value.unumber, parm[2].value.unumber, &t9216);
        bdmf_session_print(session, "t9216 = %u = 0x%x\n", t9216, t9216);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t16383:
    {
        uint32_t t16383;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t16383_get(parm[1].value.unumber, parm[2].value.unumber, &t16383);
        bdmf_session_print(session, "t16383 = %u = 0x%x\n", t16383, t16383);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_tshort:
    {
        uint32_t tshort;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_tshort_get(parm[1].value.unumber, parm[2].value.unumber, &tshort);
        bdmf_session_print(session, "tshort = %u = 0x%x\n", tshort, tshort);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_tbrcst:
    {
        uint32_t tbrcst;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_tbrcst_get(parm[1].value.unumber, parm[2].value.unumber, &tbrcst);
        bdmf_session_print(session, "tbrcst = %u = 0x%x\n", tbrcst, tbrcst);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_tmcst:
    {
        uint32_t tmcst;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_tmcst_get(parm[1].value.unumber, parm[2].value.unumber, &tmcst);
        bdmf_session_print(session, "tmcst = %u = 0x%x\n", tmcst, tmcst);
        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_mac_flow_en_table_gem_en:
    {
        uint32_t enable;
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_mac_flow_en_table_gem_en_get(parm[1].value.unumber, parm[2].value.unumber, &enable);
        bdmf_session_print(session, "enable = %u = 0x%x\n", enable, enable);
        break;
    }
    default:
        ag_err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return ag_err;
}

#ifdef HAL_DRV_TEST_ENABLE
static int ag_drv_crdp_ds_cmn_bbh_tx_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    uint8_t bbh_id = parm[1].value.unumber;
    bdmf_error_t ag_err = BDMF_ERR_OK;
    uint32_t test_success_cnt = 0;
    uint32_t test_failure_cnt = 0;

    {
        uint8_t zero = gtmv(m, 3);
        uint8_t type = gtmv(m, 4);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_mac_type_set(%u %u %u)\n", bbh_id, zero,
            type);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_mac_type_set(bbh_id, zero, type);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_mac_type_get(bbh_id, zero, &type);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_mac_type_get(%u %u %u)\n", bbh_id, zero,
                type);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (type != gtmv(m, 4))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t ddrbyte = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ddrbyte_get(bbh_id, &ddrbyte);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ddrbyte_get(%u %u)\n", bbh_id,
                ddrbyte);
        }
    }

    {
        uint16_t sbpmsrc = gtmv(m, 9);
        uint16_t fpmsrc = gtmv(m, 9);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbcfg_tx_set(%u %u %u)\n", bbh_id,
            sbpmsrc, fpmsrc);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbcfg_tx_set(bbh_id, sbpmsrc, fpmsrc);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbcfg_tx_get(bbh_id, &sbpmsrc, &fpmsrc);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbcfg_tx_get(%u %u %u)\n", bbh_id,
                sbpmsrc, fpmsrc);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (sbpmsrc != gtmv(m, 9) || fpmsrc != gtmv(m, 9))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        crdp_ds_cmn_bbh_tx_common_configurations_sbpmcfg common_configurations_sbpmcfg = {.freenocntxt = gtmv(m, 1), .mc_type_3 = gtmv(m, 1), .mc_type_2 = gtmv(m, 1), .second_bn_dis = gtmv(m, 1), .bufsize = gtmv(m, 1), .enrrspread = gtmv(m, 1), .maxgn = gtmv(m, 5), .listfreetimer = gtmv(m, 10), .listfreethr = gtmv(m, 3), .smid = gtmv(m, 8)};
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_sbpmcfg_set(%u %u %u %u %u %u %u %u %u %u %u)\n", bbh_id,
            common_configurations_sbpmcfg.freenocntxt, common_configurations_sbpmcfg.mc_type_3, common_configurations_sbpmcfg.mc_type_2, common_configurations_sbpmcfg.second_bn_dis, 
            common_configurations_sbpmcfg.bufsize, common_configurations_sbpmcfg.enrrspread, common_configurations_sbpmcfg.maxgn, common_configurations_sbpmcfg.listfreetimer, 
            common_configurations_sbpmcfg.listfreethr, common_configurations_sbpmcfg.smid);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_sbpmcfg_set(bbh_id, &common_configurations_sbpmcfg);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_sbpmcfg_get(bbh_id, &common_configurations_sbpmcfg);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_sbpmcfg_get(%u %u %u %u %u %u %u %u %u %u %u)\n", bbh_id,
                common_configurations_sbpmcfg.freenocntxt, common_configurations_sbpmcfg.mc_type_3, common_configurations_sbpmcfg.mc_type_2, common_configurations_sbpmcfg.second_bn_dis, 
                common_configurations_sbpmcfg.bufsize, common_configurations_sbpmcfg.enrrspread, common_configurations_sbpmcfg.maxgn, common_configurations_sbpmcfg.listfreetimer, 
                common_configurations_sbpmcfg.listfreethr, common_configurations_sbpmcfg.smid);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (common_configurations_sbpmcfg.freenocntxt != gtmv(m, 1) || common_configurations_sbpmcfg.mc_type_3 != gtmv(m, 1) || common_configurations_sbpmcfg.mc_type_2 != gtmv(m, 1) || common_configurations_sbpmcfg.second_bn_dis != gtmv(m, 1) || common_configurations_sbpmcfg.bufsize != gtmv(m, 1) || common_configurations_sbpmcfg.enrrspread != gtmv(m, 1) || common_configurations_sbpmcfg.maxgn != gtmv(m, 5) || common_configurations_sbpmcfg.listfreetimer != gtmv(m, 10) || common_configurations_sbpmcfg.listfreethr != gtmv(m, 3) || common_configurations_sbpmcfg.smid != gtmv(m, 8))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint16_t bbsrcid = gtmv(m, 9);
        bdmf_boolean byp = gtmv(m, 1);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbsrcid_set(%u %u %u)\n", bbh_id,
            bbsrcid, byp);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbsrcid_set(bbh_id, bbsrcid, byp);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbsrcid_get(bbh_id, &bbsrcid, &byp);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbsrcid_get(%u %u %u)\n", bbh_id,
                bbsrcid, byp);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (bbsrcid != gtmv(m, 9) || byp != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t bufsize0 = gtmv(m, 3);
        uint8_t bufsize1 = gtmv(m, 3);
        uint8_t hnsize = gtmv(m, 7);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrcfg_tx_set(%u %u %u %u)\n", bbh_id,
            bufsize0, bufsize1, hnsize);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrcfg_tx_set(bbh_id, bufsize0, bufsize1, hnsize);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrcfg_tx_get(bbh_id, &bufsize0, &bufsize1, &hnsize);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrcfg_tx_get(%u %u %u %u)\n", bbh_id,
                bufsize0, bufsize1, hnsize);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (bufsize0 != gtmv(m, 3) || bufsize1 != gtmv(m, 3) || hnsize != gtmv(m, 7))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t pd_rnr_cfg_index = gtmv(m, 3);
        uint16_t wkpaddr = gtmv(m, 16);
        uint8_t task = gtmv(m, 4);
        uint16_t bbsrcid = gtmv(m, 9);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_pdrnrcfg_set(%u %u %u %u %u)\n", bbh_id, pd_rnr_cfg_index,
            wkpaddr, task, bbsrcid);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_pdrnrcfg_set(bbh_id, pd_rnr_cfg_index, wkpaddr, task, bbsrcid);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_pdrnrcfg_get(bbh_id, pd_rnr_cfg_index, &wkpaddr, &task, &bbsrcid);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_pdrnrcfg_get(%u %u %u %u %u)\n", bbh_id, pd_rnr_cfg_index,
                wkpaddr, task, bbsrcid);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (wkpaddr != gtmv(m, 16) || task != gtmv(m, 4) || bbsrcid != gtmv(m, 9))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        crdp_ds_cmn_bbh_tx_common_configurations_txrstcmd common_configurations_txrstcmd = {.cntxtrst = gtmv(m, 1), .pdfiforst = gtmv(m, 1), .bpmfiforst = gtmv(m, 1), .sbpmfiforst = gtmv(m, 1), .ddrfiforst = gtmv(m, 1), .sramfiforst = gtmv(m, 1), .skbptrrst = gtmv(m, 1), .gnxtfiforst = gtmv(m, 1), .fbnfiforst = gtmv(m, 1), .port = gtmv(m, 3)};
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_txrstcmd_set(%u %u %u %u %u %u %u %u %u %u %u)\n", bbh_id,
            common_configurations_txrstcmd.cntxtrst, common_configurations_txrstcmd.pdfiforst, common_configurations_txrstcmd.bpmfiforst, common_configurations_txrstcmd.sbpmfiforst, 
            common_configurations_txrstcmd.ddrfiforst, common_configurations_txrstcmd.sramfiforst, common_configurations_txrstcmd.skbptrrst, common_configurations_txrstcmd.gnxtfiforst, 
            common_configurations_txrstcmd.fbnfiforst, common_configurations_txrstcmd.port);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_txrstcmd_set(bbh_id, &common_configurations_txrstcmd);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_txrstcmd_get(bbh_id, &common_configurations_txrstcmd);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_txrstcmd_get(%u %u %u %u %u %u %u %u %u %u %u)\n", bbh_id,
                common_configurations_txrstcmd.cntxtrst, common_configurations_txrstcmd.pdfiforst, common_configurations_txrstcmd.bpmfiforst, common_configurations_txrstcmd.sbpmfiforst, 
                common_configurations_txrstcmd.ddrfiforst, common_configurations_txrstcmd.sramfiforst, common_configurations_txrstcmd.skbptrrst, common_configurations_txrstcmd.gnxtfiforst, 
                common_configurations_txrstcmd.fbnfiforst, common_configurations_txrstcmd.port);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (common_configurations_txrstcmd.cntxtrst != gtmv(m, 1) || common_configurations_txrstcmd.pdfiforst != gtmv(m, 1) || common_configurations_txrstcmd.bpmfiforst != gtmv(m, 1) || common_configurations_txrstcmd.sbpmfiforst != gtmv(m, 1) || common_configurations_txrstcmd.ddrfiforst != gtmv(m, 1) || common_configurations_txrstcmd.sramfiforst != gtmv(m, 1) || common_configurations_txrstcmd.skbptrrst != gtmv(m, 1) || common_configurations_txrstcmd.gnxtfiforst != gtmv(m, 1) || common_configurations_txrstcmd.fbnfiforst != gtmv(m, 1) || common_configurations_txrstcmd.port != gtmv(m, 3))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t dbgsel = gtmv(m, 6);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_dbgsel_set(%u %u)\n", bbh_id,
            dbgsel);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_dbgsel_set(bbh_id, dbgsel);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_dbgsel_get(bbh_id, &dbgsel);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_dbgsel_get(%u %u)\n", bbh_id,
                dbgsel);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (dbgsel != gtmv(m, 6))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        crdp_ds_cmn_bbh_tx_common_configurations_clk_gate_cntrl common_configurations_clk_gate_cntrl = {.bypass_clk_gate = gtmv(m, 1), .timer_val = gtmv(m, 8), .keep_alive_en = gtmv(m, 1), .keep_alive_intrvl = gtmv(m, 3), .keep_alive_cyc = gtmv(m, 8)};
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_clk_gate_cntrl_set(%u %u %u %u %u %u)\n", bbh_id,
            common_configurations_clk_gate_cntrl.bypass_clk_gate, common_configurations_clk_gate_cntrl.timer_val, common_configurations_clk_gate_cntrl.keep_alive_en, common_configurations_clk_gate_cntrl.keep_alive_intrvl, 
            common_configurations_clk_gate_cntrl.keep_alive_cyc);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_clk_gate_cntrl_set(bbh_id, &common_configurations_clk_gate_cntrl);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_clk_gate_cntrl_get(bbh_id, &common_configurations_clk_gate_cntrl);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_clk_gate_cntrl_get(%u %u %u %u %u %u)\n", bbh_id,
                common_configurations_clk_gate_cntrl.bypass_clk_gate, common_configurations_clk_gate_cntrl.timer_val, common_configurations_clk_gate_cntrl.keep_alive_en, common_configurations_clk_gate_cntrl.keep_alive_intrvl, 
                common_configurations_clk_gate_cntrl.keep_alive_cyc);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (common_configurations_clk_gate_cntrl.bypass_clk_gate != gtmv(m, 1) || common_configurations_clk_gate_cntrl.timer_val != gtmv(m, 8) || common_configurations_clk_gate_cntrl.keep_alive_en != gtmv(m, 1) || common_configurations_clk_gate_cntrl.keep_alive_intrvl != gtmv(m, 3) || common_configurations_clk_gate_cntrl.keep_alive_cyc != gtmv(m, 8))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t gpr = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_gpr_set(%u %u)\n", bbh_id,
            gpr);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_gpr_set(bbh_id, gpr);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_gpr_get(bbh_id, &gpr);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_gpr_get(%u %u)\n", bbh_id,
                gpr);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (gpr != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        crdp_ds_cmn_bbh_tx_common_configurations_general_cfg common_configurations_general_cfg = {.discopycrdt = gtmv(m, 1), .ecnrmrk = gtmv(m, 1), .cntraddcrc = gtmv(m, 1), .crcforward = gtmv(m, 1), .multi_tcont = gtmv(m, 1), .distargetperport = gtmv(m, 1), .discrdtchk = gtmv(m, 1), .takedflt = gtmv(m, 1), .disfecrdtchk = gtmv(m, 1), .disallocarb = gtmv(m, 1), .usefepdonly = gtmv(m, 1), .consider_most_waited = gtmv(m, 1), .diseherr = gtmv(m, 1), .passmtu = gtmv(m, 1), .cntpertcnt = gtmv(m, 1)};
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_general_cfg_set(%u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", bbh_id,
            common_configurations_general_cfg.discopycrdt, common_configurations_general_cfg.ecnrmrk, common_configurations_general_cfg.cntraddcrc, common_configurations_general_cfg.crcforward, 
            common_configurations_general_cfg.multi_tcont, common_configurations_general_cfg.distargetperport, common_configurations_general_cfg.discrdtchk, common_configurations_general_cfg.takedflt, 
            common_configurations_general_cfg.disfecrdtchk, common_configurations_general_cfg.disallocarb, common_configurations_general_cfg.usefepdonly, common_configurations_general_cfg.consider_most_waited, 
            common_configurations_general_cfg.diseherr, common_configurations_general_cfg.passmtu, common_configurations_general_cfg.cntpertcnt);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_general_cfg_set(bbh_id, &common_configurations_general_cfg);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_general_cfg_get(bbh_id, &common_configurations_general_cfg);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_general_cfg_get(%u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", bbh_id,
                common_configurations_general_cfg.discopycrdt, common_configurations_general_cfg.ecnrmrk, common_configurations_general_cfg.cntraddcrc, common_configurations_general_cfg.crcforward, 
                common_configurations_general_cfg.multi_tcont, common_configurations_general_cfg.distargetperport, common_configurations_general_cfg.discrdtchk, common_configurations_general_cfg.takedflt, 
                common_configurations_general_cfg.disfecrdtchk, common_configurations_general_cfg.disallocarb, common_configurations_general_cfg.usefepdonly, common_configurations_general_cfg.consider_most_waited, 
                common_configurations_general_cfg.diseherr, common_configurations_general_cfg.passmtu, common_configurations_general_cfg.cntpertcnt);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (common_configurations_general_cfg.discopycrdt != gtmv(m, 1) || common_configurations_general_cfg.ecnrmrk != gtmv(m, 1) || common_configurations_general_cfg.cntraddcrc != gtmv(m, 1) || common_configurations_general_cfg.crcforward != gtmv(m, 1) || common_configurations_general_cfg.multi_tcont != gtmv(m, 1) || common_configurations_general_cfg.distargetperport != gtmv(m, 1) || common_configurations_general_cfg.discrdtchk != gtmv(m, 1) || common_configurations_general_cfg.takedflt != gtmv(m, 1) || common_configurations_general_cfg.disfecrdtchk != gtmv(m, 1) || common_configurations_general_cfg.disallocarb != gtmv(m, 1) || common_configurations_general_cfg.usefepdonly != gtmv(m, 1) || common_configurations_general_cfg.consider_most_waited != gtmv(m, 1) || common_configurations_general_cfg.diseherr != gtmv(m, 1) || common_configurations_general_cfg.passmtu != gtmv(m, 1) || common_configurations_general_cfg.cntpertcnt != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        crdp_ds_cmn_bbh_tx_common_configurations_ecncfg common_configurations_ecncfg = {.ecnbyteipv4 = gtmv(m, 5), .ecnbitipv4 = gtmv(m, 3), .ecnbyteipv6 = gtmv(m, 5), .ecnbitipv6 = gtmv(m, 3), .chksumbyteipv4 = gtmv(m, 6), .assignedqcnt = gtmv(m, 3)};
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ecncfg_set(%u %u %u %u %u %u %u)\n", bbh_id,
            common_configurations_ecncfg.ecnbyteipv4, common_configurations_ecncfg.ecnbitipv4, common_configurations_ecncfg.ecnbyteipv6, common_configurations_ecncfg.ecnbitipv6, 
            common_configurations_ecncfg.chksumbyteipv4, common_configurations_ecncfg.assignedqcnt);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ecncfg_set(bbh_id, &common_configurations_ecncfg);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ecncfg_get(bbh_id, &common_configurations_ecncfg);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ecncfg_get(%u %u %u %u %u %u %u)\n", bbh_id,
                common_configurations_ecncfg.ecnbyteipv4, common_configurations_ecncfg.ecnbitipv4, common_configurations_ecncfg.ecnbyteipv6, common_configurations_ecncfg.ecnbitipv6, 
                common_configurations_ecncfg.chksumbyteipv4, common_configurations_ecncfg.assignedqcnt);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (common_configurations_ecncfg.ecnbyteipv4 != gtmv(m, 5) || common_configurations_ecncfg.ecnbitipv4 != gtmv(m, 3) || common_configurations_ecncfg.ecnbyteipv6 != gtmv(m, 5) || common_configurations_ecncfg.ecnbitipv6 != gtmv(m, 3) || common_configurations_ecncfg.chksumbyteipv4 != gtmv(m, 6) || common_configurations_ecncfg.assignedqcnt != gtmv(m, 3))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t ddr_fpmini_basel_index = gtmv(m, 1);
        uint32_t ddrfpminibase = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibasel_set(%u %u %u)\n", bbh_id, ddr_fpmini_basel_index,
            ddrfpminibase);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibasel_set(bbh_id, ddr_fpmini_basel_index, ddrfpminibase);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibasel_get(bbh_id, ddr_fpmini_basel_index, &ddrfpminibase);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibasel_get(%u %u %u)\n", bbh_id, ddr_fpmini_basel_index,
                ddrfpminibase);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ddrfpminibase != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t ddr_fpmini_baseh_index = gtmv(m, 1);
        uint8_t ddrfpminibase = gtmv(m, 8);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibaseh_set(%u %u %u)\n", bbh_id, ddr_fpmini_baseh_index,
            ddrfpminibase);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibaseh_set(bbh_id, ddr_fpmini_baseh_index, ddrfpminibase);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibaseh_get(bbh_id, ddr_fpmini_baseh_index, &ddrfpminibase);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibaseh_get(%u %u %u)\n", bbh_id, ddr_fpmini_baseh_index,
                ddrfpminibase);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ddrfpminibase != gtmv(m, 8))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t route = gtmv(m, 25);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdroute_set(%u %u)\n", bbh_id,
            route);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdroute_set(bbh_id, route);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdroute_get(bbh_id, &route);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdroute_get(%u %u)\n", bbh_id,
                route);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (route != gtmv(m, 25))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint16_t dest = gtmv(m, 9);
        bdmf_boolean en = gtmv(m, 1);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdctrl_set(%u %u %u)\n", bbh_id,
            dest, en);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdctrl_set(bbh_id, dest, en);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdctrl_get(bbh_id, &dest, &en);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdctrl_get(%u %u %u)\n", bbh_id,
                dest, en);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (dest != gtmv(m, 9) || en != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t tm_basel_index = gtmv(m, 2);
        uint32_t ddrtmbase = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbasel_set(%u %u %u)\n", bbh_id, tm_basel_index,
            ddrtmbase);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbasel_set(bbh_id, tm_basel_index, ddrtmbase);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbasel_get(bbh_id, tm_basel_index, &ddrtmbase);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbasel_get(%u %u %u)\n", bbh_id, tm_basel_index,
                ddrtmbase);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ddrtmbase != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t tm_baseh_index = gtmv(m, 2);
        uint8_t ddrtmbase = gtmv(m, 8);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbaseh_set(%u %u %u)\n", bbh_id, tm_baseh_index,
            ddrtmbase);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbaseh_set(bbh_id, tm_baseh_index, ddrtmbase);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbaseh_get(bbh_id, tm_baseh_index, &ddrtmbase);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbaseh_get(%u %u %u)\n", bbh_id, tm_baseh_index,
                ddrtmbase);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ddrtmbase != gtmv(m, 8))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 4);
        uint16_t size = gtmv(m, 10);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_reorderfifosize_set(%u %u %u)\n", bbh_id, index,
            size);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_reorderfifosize_set(bbh_id, index, size);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_reorderfifosize_get(bbh_id, index, &size);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_reorderfifosize_get(%u %u %u)\n", bbh_id, index,
                size);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (size != gtmv(m, 10))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 4);
        uint8_t credits = gtmv(m, 8);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ubuscredits_set(%u %u %u)\n", bbh_id, index,
            credits);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ubuscredits_set(bbh_id, index, credits);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ubuscredits_get(bbh_id, index, &credits);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ubuscredits_get(%u %u %u)\n", bbh_id, index,
                credits);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (credits != gtmv(m, 8))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t init = gtmv(m, 24);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_creditinit_set(%u %u)\n", bbh_id,
            init);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_creditinit_set(bbh_id, init);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_creditinit_get(bbh_id, &init);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_creditinit_get(%u %u)\n", bbh_id,
                init);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (init != gtmv(m, 24))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint16_t wkpaddr = gtmv(m, 16);
        uint8_t task = gtmv(m, 4);
        uint16_t bbsrcid = gtmv(m, 9);
        bdmf_boolean ptrrst = gtmv(m, 1);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_absrnrcfg_set(%u %u %u %u %u)\n", bbh_id,
            wkpaddr, task, bbsrcid, ptrrst);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_absrnrcfg_set(bbh_id, wkpaddr, task, bbsrcid, ptrrst);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_absrnrcfg_get(bbh_id, &wkpaddr, &task, &bbsrcid, &ptrrst);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_absrnrcfg_get(%u %u %u %u %u)\n", bbh_id,
                wkpaddr, task, bbsrcid, ptrrst);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (wkpaddr != gtmv(m, 16) || task != gtmv(m, 4) || bbsrcid != gtmv(m, 9) || ptrrst != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t numofllids = gtmv(m, 2);
        bdmf_boolean acdcrc = gtmv(m, 1);
        uint8_t stscreitsinitval = gtmv(m, 8);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_epnonucfg_set(%u %u %u %u)\n", bbh_id,
            numofllids, acdcrc, stscreitsinitval);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_epnonucfg_set(bbh_id, numofllids, acdcrc, stscreitsinitval);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_epnonucfg_get(bbh_id, &numofllids, &acdcrc, &stscreitsinitval);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_epnonucfg_get(%u %u %u %u)\n", bbh_id,
                numofllids, acdcrc, stscreitsinitval);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (numofllids != gtmv(m, 2) || acdcrc != gtmv(m, 1) || stscreitsinitval != gtmv(m, 8))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t init = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_epn_sts_credit_init_set(%u %u)\n", bbh_id,
            init);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_epn_sts_credit_init_set(bbh_id, init);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_epn_sts_credit_init_get(bbh_id, &init);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_epn_sts_credit_init_get(%u %u)\n", bbh_id,
                init);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (init != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t flushq = gtmv(m, 6);
        bdmf_boolean flushvalid = gtmv(m, 1);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tcontflush_set(%u %u %u)\n", bbh_id,
            flushq, flushvalid);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tcontflush_set(bbh_id, flushq, flushvalid);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tcontflush_get(bbh_id, &flushq, &flushvalid);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tcontflush_get(%u %u %u)\n", bbh_id,
                flushq, flushvalid);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (flushq != gtmv(m, 6) || flushvalid != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint16_t wkpaddr = gtmv(m, 16);
        uint8_t task = gtmv(m, 4);
        uint16_t bbsrcid = gtmv(m, 9);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorrnrcfg_set(%u %u %u %u %u)\n", bbh_id, index,
            wkpaddr, task, bbsrcid);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorrnrcfg_set(bbh_id, index, wkpaddr, task, bbsrcid);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorrnrcfg_get(bbh_id, index, &wkpaddr, &task, &bbsrcid);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorrnrcfg_get(%u %u %u %u %u)\n", bbh_id, index,
                wkpaddr, task, bbsrcid);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (wkpaddr != gtmv(m, 16) || task != gtmv(m, 4) || bbsrcid != gtmv(m, 9))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint8_t wkpgran = gtmv(m, 8);
        bdmf_boolean ptrrst = gtmv(m, 1);
        bdmf_boolean enable = gtmv(m, 1);
        uint8_t timer = gtmv(m, 8);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorcfg_set(%u %u %u %u %u %u)\n", bbh_id, index,
            wkpgran, ptrrst, enable, timer);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorcfg_set(bbh_id, index, wkpgran, ptrrst, enable, timer);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorcfg_get(bbh_id, index, &wkpgran, &ptrrst, &enable, &timer);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorcfg_get(%u %u %u %u %u %u)\n", bbh_id, index,
                wkpgran, ptrrst, enable, timer);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (wkpgran != gtmv(m, 8) || ptrrst != gtmv(m, 1) || enable != gtmv(m, 1) || timer != gtmv(m, 8))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint16_t sninitval = gtmv(m, 16);
        bdmf_boolean sninit = gtmv(m, 1);
        uint8_t lbctrrst = gtmv(m, 4);
        uint8_t mode = gtmv(m, 2);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbhcfg_set(%u %u %u %u %u)\n", bbh_id,
            sninitval, sninit, lbctrrst, mode);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbhcfg_set(bbh_id, sninitval, sninit, lbctrrst, mode);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbhcfg_get(bbh_id, &sninitval, &sninit, &lbctrrst, &mode);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbhcfg_get(%u %u %u %u %u)\n", bbh_id,
                sninitval, sninit, lbctrrst, mode);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (sninitval != gtmv(m, 16) || sninit != gtmv(m, 1) || lbctrrst != gtmv(m, 4) || mode != gtmv(m, 2))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t idx = gtmv(m, 1);
        uint16_t bbsrcid = gtmv(m, 9);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbsrc_set(%u %u %u)\n", bbh_id, idx,
            bbsrcid);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbsrc_set(bbh_id, idx, bbsrcid);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbsrc_get(bbh_id, idx, &bbsrcid);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbsrc_get(%u %u %u)\n", bbh_id, idx,
                bbsrcid);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (bbsrcid != gtmv(m, 9))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        crdp_ds_cmn_bbh_tx_common_configurations_addr_spreader common_configurations_addr_spreader = {.num_active_dram = gtmv(m, 2), .en_ddr = gtmv(m, 1), .en_epsr = gtmv(m, 1), .simple_spread = gtmv(m, 1), .active_dram_0 = gtmv(m, 3), .active_dram_1 = gtmv(m, 3), .block_spread_zone_en = gtmv(m, 1), .block_spread_zone = gtmv(m, 4), .spare = gtmv(m, 16)};
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_addr_spreader_set(%u %u %u %u %u %u %u %u %u %u)\n", bbh_id,
            common_configurations_addr_spreader.num_active_dram, common_configurations_addr_spreader.en_ddr, common_configurations_addr_spreader.en_epsr, common_configurations_addr_spreader.simple_spread, 
            common_configurations_addr_spreader.active_dram_0, common_configurations_addr_spreader.active_dram_1, common_configurations_addr_spreader.block_spread_zone_en, common_configurations_addr_spreader.block_spread_zone, 
            common_configurations_addr_spreader.spare);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_addr_spreader_set(bbh_id, &common_configurations_addr_spreader);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_addr_spreader_get(bbh_id, &common_configurations_addr_spreader);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_addr_spreader_get(%u %u %u %u %u %u %u %u %u %u)\n", bbh_id,
                common_configurations_addr_spreader.num_active_dram, common_configurations_addr_spreader.en_ddr, common_configurations_addr_spreader.en_epsr, common_configurations_addr_spreader.simple_spread, 
                common_configurations_addr_spreader.active_dram_0, common_configurations_addr_spreader.active_dram_1, common_configurations_addr_spreader.block_spread_zone_en, common_configurations_addr_spreader.block_spread_zone, 
                common_configurations_addr_spreader.spare);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (common_configurations_addr_spreader.num_active_dram != gtmv(m, 2) || common_configurations_addr_spreader.en_ddr != gtmv(m, 1) || common_configurations_addr_spreader.en_epsr != gtmv(m, 1) || common_configurations_addr_spreader.simple_spread != gtmv(m, 1) || common_configurations_addr_spreader.active_dram_0 != gtmv(m, 3) || common_configurations_addr_spreader.active_dram_1 != gtmv(m, 3) || common_configurations_addr_spreader.block_spread_zone_en != gtmv(m, 1) || common_configurations_addr_spreader.block_spread_zone != gtmv(m, 4) || common_configurations_addr_spreader.spare != gtmv(m, 16))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        bdmf_boolean numports = gtmv(m, 1);
        uint8_t numctrs = gtmv(m, 2);
        uint8_t macflowcnten = gtmv(m, 8);
        uint8_t ctridxcnten = gtmv(m, 8);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_flowctrcfg_set(%u %u %u %u %u)\n", bbh_id,
            numports, numctrs, macflowcnten, ctridxcnten);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_flowctrcfg_set(bbh_id, numports, numctrs, macflowcnten, ctridxcnten);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_flowctrcfg_get(bbh_id, &numports, &numctrs, &macflowcnten, &ctridxcnten);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_flowctrcfg_get(%u %u %u %u %u)\n", bbh_id,
                numports, numctrs, macflowcnten, ctridxcnten);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (numports != gtmv(m, 1) || numctrs != gtmv(m, 2) || macflowcnten != gtmv(m, 8) || ctridxcnten != gtmv(m, 8))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t fc_rnr_cfg_index = gtmv(m, 3);
        uint16_t wkpaddr = gtmv(m, 16);
        uint8_t task = gtmv(m, 4);
        uint16_t bbsrcid = gtmv(m, 9);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fcrnrcfg_set(%u %u %u %u %u)\n", bbh_id, fc_rnr_cfg_index,
            wkpaddr, task, bbsrcid);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fcrnrcfg_set(bbh_id, fc_rnr_cfg_index, wkpaddr, task, bbsrcid);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fcrnrcfg_get(bbh_id, fc_rnr_cfg_index, &wkpaddr, &task, &bbsrcid);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fcrnrcfg_get(%u %u %u %u %u)\n", bbh_id, fc_rnr_cfg_index,
                wkpaddr, task, bbsrcid);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (wkpaddr != gtmv(m, 16) || task != gtmv(m, 4) || bbsrcid != gtmv(m, 9))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint16_t fc_stblfilter = gtmv(m, 10);
        bdmf_boolean fc_en = gtmv(m, 1);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fccfg_set(%u %u %u)\n", bbh_id,
            fc_stblfilter, fc_en);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fccfg_set(bbh_id, fc_stblfilter, fc_en);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fccfg_get(bbh_id, &fc_stblfilter, &fc_en);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fccfg_get(%u %u %u)\n", bbh_id,
                fc_stblfilter, fc_en);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (fc_stblfilter != gtmv(m, 10) || fc_en != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint16_t min = gtmv(m, 14);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_minpkt_set(%u %u)\n", bbh_id,
            min);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_minpkt_set(bbh_id, min);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_minpkt_get(bbh_id, &min);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_minpkt_get(%u %u)\n", bbh_id,
                min);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (min != gtmv(m, 14))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 1);
        uint32_t q = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdack_set(%u %u %u)\n", bbh_id, index,
            q);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdack_set(bbh_id, index, q);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdack_get(bbh_id, index, &q);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdack_get(%u %u %u)\n", bbh_id, index,
                q);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (q != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t dph = gtmv(m, 8);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_decprophdr_set(%u %u)\n", bbh_id,
            dph);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_decprophdr_set(bbh_id, dph);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_decprophdr_get(bbh_id, &dph);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_decprophdr_get(%u %u)\n", bbh_id,
                dph);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (dph != gtmv(m, 8))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint16_t fifosize = gtmv(m, 14);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdsize_set(%u %u %u)\n", bbh_id, index,
            fifosize);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdsize_set(bbh_id, index, fifosize);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdsize_get(bbh_id, index, &fifosize);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdsize_get(%u %u %u)\n", bbh_id, index,
                fifosize);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (fifosize != gtmv(m, 14))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint16_t wkupthresh = gtmv(m, 14);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdwkuph_set(%u %u %u)\n", bbh_id, index,
            wkupthresh);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdwkuph_set(bbh_id, index, wkupthresh);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdwkuph_get(bbh_id, index, &wkupthresh);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdwkuph_get(%u %u %u)\n", bbh_id, index,
                wkupthresh);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (wkupthresh != gtmv(m, 14))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint16_t empty = gtmv(m, 14);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdempty_set(%u %u %u)\n", bbh_id, index,
            empty);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdempty_set(bbh_id, index, empty);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdempty_get(bbh_id, index, &empty);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdempty_get(%u %u %u)\n", bbh_id, index,
                empty);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (empty != gtmv(m, 14))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint16_t bytelimit = gtmv(m, 16);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_set(%u %u %u)\n", bbh_id, index,
            bytelimit);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_set(bbh_id, index, bytelimit);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_get(bbh_id, index, &bytelimit);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_get(%u %u %u)\n", bbh_id, index,
                bytelimit);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (bytelimit != gtmv(m, 16))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint16_t pdlimit = gtmv(m, 14);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_max_pd_th_set(%u %u %u)\n", bbh_id, index,
            pdlimit);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_max_pd_th_set(bbh_id, index, pdlimit);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_max_pd_th_get(bbh_id, index, &pdlimit);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_max_pd_th_get(%u %u %u)\n", bbh_id, index,
                pdlimit);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (pdlimit != gtmv(m, 14))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t pdbytelimiten = gtmv(m, 8);
        uint8_t pdmaxlimiten = gtmv(m, 8);
        uint8_t disfesf = gtmv(m, 8);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_en_set(%u %u %u %u)\n", bbh_id,
            pdbytelimiten, pdmaxlimiten, disfesf);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_en_set(bbh_id, pdbytelimiten, pdmaxlimiten, disfesf);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_en_get(bbh_id, &pdbytelimiten, &pdmaxlimiten, &disfesf);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_en_get(%u %u %u %u)\n", bbh_id,
                pdbytelimiten, pdmaxlimiten, disfesf);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (pdbytelimiten != gtmv(m, 8) || pdmaxlimiten != gtmv(m, 8) || disfesf != gtmv(m, 8))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint16_t offset0 = gtmv(m, 16);
        uint16_t offset1 = gtmv(m, 16);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemoffset_set(%u %u %u %u)\n", bbh_id, index,
            offset0, offset1);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemoffset_set(bbh_id, index, offset0, offset1);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemoffset_get(bbh_id, index, &offset0, &offset1);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemoffset_get(%u %u %u %u)\n", bbh_id, index,
                offset0, offset1);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (offset0 != gtmv(m, 16) || offset1 != gtmv(m, 16))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint16_t thr = gtmv(m, 13);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemthr_set(%u %u %u)\n", bbh_id, index,
            thr);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemthr_set(bbh_id, index, thr);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemthr_get(bbh_id, index, &thr);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemthr_get(%u %u %u)\n", bbh_id, index,
                thr);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (thr != gtmv(m, 13))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t per_port_fe_base_index = gtmv(m, 3);
        uint16_t fifobase0 = gtmv(m, 12);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_febase_set(%u %u %u)\n", bbh_id, per_port_fe_base_index,
            fifobase0);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_febase_set(bbh_id, per_port_fe_base_index, fifobase0);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_febase_get(bbh_id, per_port_fe_base_index, &fifobase0);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_febase_get(%u %u %u)\n", bbh_id, per_port_fe_base_index,
                fifobase0);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (fifobase0 != gtmv(m, 12))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t per_port_fe_size_index = gtmv(m, 3);
        uint16_t fifosize = gtmv(m, 12);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fesize_set(%u %u %u)\n", bbh_id, per_port_fe_size_index,
            fifosize);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fesize_set(bbh_id, per_port_fe_size_index, fifosize);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fesize_get(bbh_id, per_port_fe_size_index, &fifosize);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fesize_get(%u %u %u)\n", bbh_id, per_port_fe_size_index,
                fifosize);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (fifosize != gtmv(m, 12))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t per_port_fe_pd_base_index = gtmv(m, 3);
        uint16_t fifobase0 = gtmv(m, 9);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdbase_set(%u %u %u)\n", bbh_id, per_port_fe_pd_base_index,
            fifobase0);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdbase_set(bbh_id, per_port_fe_pd_base_index, fifobase0);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdbase_get(bbh_id, per_port_fe_pd_base_index, &fifobase0);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdbase_get(%u %u %u)\n", bbh_id, per_port_fe_pd_base_index,
                fifobase0);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (fifobase0 != gtmv(m, 9))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t per_port_fe_pd_size_index = gtmv(m, 3);
        uint16_t fifosize0 = gtmv(m, 9);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdsize_set(%u %u %u)\n", bbh_id, per_port_fe_pd_size_index,
            fifosize0);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdsize_set(bbh_id, per_port_fe_pd_size_index, fifosize0);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdsize_get(bbh_id, per_port_fe_pd_size_index, &fifosize0);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdsize_get(%u %u %u)\n", bbh_id, per_port_fe_pd_size_index,
                fifosize0);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (fifosize0 != gtmv(m, 9))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t per_port_q_profile_index = gtmv(m, 3);
        uint8_t w0 = gtmv(m, 4);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_sgmtwrr_set(%u %u %u)\n", bbh_id, per_port_q_profile_index,
            w0);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_sgmtwrr_set(bbh_id, per_port_q_profile_index, w0);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_sgmtwrr_get(bbh_id, per_port_q_profile_index, &w0);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_sgmtwrr_get(%u %u %u)\n", bbh_id, per_port_q_profile_index,
                w0);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (w0 != gtmv(m, 4))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t init = gtmv(m, 8);
        uint16_t min_pd = gtmv(m, 9);
        uint16_t min_data = gtmv(m, 12);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits_set(%u %u %u %u)\n", bbh_id,
            init, min_pd, min_data);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits_set(bbh_id, init, min_pd, min_data);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits_get(bbh_id, &init, &min_pd, &min_data);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits_get(%u %u %u %u)\n", bbh_id,
                init, min_pd, min_data);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (init != gtmv(m, 8) || min_pd != gtmv(m, 9) || min_data != gtmv(m, 12))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint16_t init = gtmv(m, 16);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_en_init_set(%u %u)\n", bbh_id,
            init);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_en_init_set(bbh_id, init);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_en_init_get(bbh_id, &init);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_en_init_get(%u %u)\n", bbh_id,
                init);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (init != gtmv(m, 16))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t init = gtmv(m, 2);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_trns_init_set(%u %u)\n", bbh_id,
            init);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_trns_init_set(bbh_id, init);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_trns_init_get(bbh_id, &init);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_trns_init_get(%u %u)\n", bbh_id,
                init);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (init != gtmv(m, 2))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t init = gtmv(m, 25);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits2_set(%u %u)\n", bbh_id,
            init);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits2_set(bbh_id, init);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits2_get(bbh_id, &init);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits2_get(%u %u)\n", bbh_id,
                init);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (init != gtmv(m, 25))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint16_t ddr = gtmv(m, 10);
        uint16_t psram0 = gtmv(m, 10);
        uint16_t psram1 = gtmv(m, 10);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfbytes_set(%u %u %u %u %u)\n", bbh_id, index,
            ddr, psram0, psram1);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfbytes_set(bbh_id, index, ddr, psram0, psram1);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfbytes_get(bbh_id, index, &ddr, &psram0, &psram1);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfbytes_get(%u %u %u %u %u)\n", bbh_id, index,
                ddr, psram0, psram1);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ddr != gtmv(m, 10) || psram0 != gtmv(m, 10) || psram1 != gtmv(m, 10))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint8_t ddr = gtmv(m, 8);
        uint8_t psram0 = gtmv(m, 8);
        uint8_t psram1 = gtmv(m, 8);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfcmd_set(%u %u %u %u %u)\n", bbh_id, index,
            ddr, psram0, psram1);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfcmd_set(bbh_id, index, ddr, psram0, psram1);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfcmd_get(bbh_id, index, &ddr, &psram0, &psram1);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfcmd_get(%u %u %u %u %u)\n", bbh_id, index,
                ddr, psram0, psram1);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ddr != gtmv(m, 8) || psram0 != gtmv(m, 8) || psram1 != gtmv(m, 8))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t numports = gtmv(m, 4);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_autootfcredits_set(%u %u)\n", bbh_id,
            numports);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_autootfcredits_set(bbh_id, numports);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_autootfcredits_get(bbh_id, &numports);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_autootfcredits_get(%u %u)\n", bbh_id,
                numports);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (numports != gtmv(m, 4))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t index = gtmv(m, 2);
        crdp_ds_cmn_bbh_tx_per_port_configurations_qprof per_port_configurations_qprof = {.q0 = gtmv(m, 3), .q1 = gtmv(m, 3), .q2 = gtmv(m, 3), .q3 = gtmv(m, 3), .q4 = gtmv(m, 3), .q5 = gtmv(m, 3), .q6 = gtmv(m, 3), .q7 = gtmv(m, 3)};
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_qprof_set(%u %u %u %u %u %u %u %u %u %u)\n", bbh_id, index,
            per_port_configurations_qprof.q0, per_port_configurations_qprof.q1, per_port_configurations_qprof.q2, per_port_configurations_qprof.q3, 
            per_port_configurations_qprof.q4, per_port_configurations_qprof.q5, per_port_configurations_qprof.q6, per_port_configurations_qprof.q7);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_qprof_set(bbh_id, index, &per_port_configurations_qprof);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_qprof_get(bbh_id, index, &per_port_configurations_qprof);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_qprof_get(%u %u %u %u %u %u %u %u %u %u)\n", bbh_id, index,
                per_port_configurations_qprof.q0, per_port_configurations_qprof.q1, per_port_configurations_qprof.q2, per_port_configurations_qprof.q3, 
                per_port_configurations_qprof.q4, per_port_configurations_qprof.q5, per_port_configurations_qprof.q6, per_port_configurations_qprof.q7);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (per_port_configurations_qprof.q0 != gtmv(m, 3) || per_port_configurations_qprof.q1 != gtmv(m, 3) || per_port_configurations_qprof.q2 != gtmv(m, 3) || per_port_configurations_qprof.q3 != gtmv(m, 3) || per_port_configurations_qprof.q4 != gtmv(m, 3) || per_port_configurations_qprof.q5 != gtmv(m, 3) || per_port_configurations_qprof.q6 != gtmv(m, 3) || per_port_configurations_qprof.q7 != gtmv(m, 3))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t q = gtmv(m, 8);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_checksumq_set(%u %u)\n", bbh_id,
            q);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_checksumq_set(bbh_id, q);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_checksumq_get(bbh_id, &q);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_checksumq_get(%u %u)\n", bbh_id,
                q);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (q != gtmv(m, 8))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t q = gtmv(m, 8);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_absq_set(%u %u)\n", bbh_id,
            q);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_absq_set(bbh_id, q);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_absq_get(bbh_id, &q);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_absq_get(%u %u)\n", bbh_id,
                q);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (q != gtmv(m, 8))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint16_t base = gtmv(m, 16);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_ctrbase_set(%u %u %u)\n", bbh_id, index,
            base);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_ctrbase_set(bbh_id, index, base);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_ctrbase_get(bbh_id, index, &base);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_ctrbase_get(%u %u %u)\n", bbh_id, index,
                base);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (base != gtmv(m, 16))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint16_t mtu = gtmv(m, 14);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_mtu_set(%u %u %u)\n", bbh_id, index,
            mtu);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_mtu_set(bbh_id, index, mtu);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_mtu_get(bbh_id, index, &mtu);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_mtu_get(%u %u %u)\n", bbh_id, index,
                mtu);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (mtu != gtmv(m, 14))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t srampd = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_txsram0pd_get(bbh_id, &srampd);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_txsram0pd_get(%u %u)\n", bbh_id,
                srampd);
        }
    }

    {
        uint32_t srampd = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_txsram1pd_get(bbh_id, &srampd);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_txsram1pd_get(%u %u)\n", bbh_id,
                srampd);
        }
    }

    {
        uint32_t ddrpd = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_txddrpd_get(bbh_id, &ddrpd);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_txddrpd_get(%u %u)\n", bbh_id,
                ddrpd);
        }
    }

    {
        uint16_t pddrop = gtmv(m, 16);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pddrop_get(bbh_id, &pddrop);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pddrop_get(%u %u)\n", bbh_id,
                pddrop);
        }
    }

    {
        uint8_t lenerr = gtmv(m, 8);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_epnlenerr_get(bbh_id, &lenerr);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_epnlenerr_get(%u %u)\n", bbh_id,
                lenerr);
        }
    }

    {
        uint8_t rdptr = gtmv(m, 8);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_absptr_get(bbh_id, &rdptr);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_absptr_get(%u %u)\n", bbh_id,
                rdptr);
        }
    }

    {
        uint16_t getnextnull = gtmv(m, 16);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_getnextnull_get(bbh_id, &getnextnull);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_getnextnull_get(%u %u)\n", bbh_id,
                getnextnull);
        }
    }

    {
        uint16_t getnextdrop = gtmv(m, 16);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_getnextdrop_get(bbh_id, &getnextdrop);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_getnextdrop_get(%u %u)\n", bbh_id,
                getnextdrop);
        }
    }

    {
        uint16_t inputfifodrop = gtmv(m, 16);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_inputfifodrop_get(bbh_id, &inputfifodrop);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_inputfifodrop_get(%u %u)\n", bbh_id,
                inputfifodrop);
        }
    }

    {
        uint32_t srampkt = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_sram0pkt_get(bbh_id, &srampkt);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_sram0pkt_get(%u %u)\n", bbh_id,
                srampkt);
        }
    }

    {
        uint32_t srampkt = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_sram1pkt_get(bbh_id, &srampkt);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_sram1pkt_get(%u %u)\n", bbh_id,
                srampkt);
        }
    }

    {
        uint32_t ddrpkt = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ddrpkt_get(bbh_id, &ddrpkt);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ddrpkt_get(%u %u)\n", bbh_id,
                ddrpkt);
        }
    }

    {
        uint32_t srambyte = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_txsram0byte_get(bbh_id, &srambyte);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_txsram0byte_get(%u %u)\n", bbh_id,
                srambyte);
        }
    }

    {
        uint32_t srambyte = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_txsram1byte_get(bbh_id, &srambyte);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_txsram1byte_get(%u %u)\n", bbh_id,
                srambyte);
        }
    }

    {
        crdp_ds_cmn_bbh_tx_debug_counters_swrden debug_counters_swrden = {.pdsel = gtmv(m, 1), .pdvsel = gtmv(m, 1), .pdemptysel = gtmv(m, 1), .pdfullsel = gtmv(m, 1), .pdbemptysel = gtmv(m, 1), .pdffwkpsel = gtmv(m, 1), .fbn_0_sel = gtmv(m, 1), .fbnv_0_sel = gtmv(m, 1), .fbnempty_0_sel = gtmv(m, 1), .fbnfull_0_sel = gtmv(m, 1), .getnext_0_sel = gtmv(m, 1), .getnextv_0_sel = gtmv(m, 1), .getnextempty_0_sel = gtmv(m, 1), .getnextfull_0_sel = gtmv(m, 1), .fpm_0_sel = gtmv(m, 1), .sbpm_0_sel = gtmv(m, 1), .fbnv_1_sel = gtmv(m, 1), .fbnempty_1_sel = gtmv(m, 1), .fbnfull_1_sel = gtmv(m, 1), .getnext_1_sel = gtmv(m, 1), .getnextv_1_sel = gtmv(m, 1), .getnextempty_1_sel = gtmv(m, 1), .getnextfull_1_sel = gtmv(m, 1), .fpm_1_sel = gtmv(m, 1), .sbpm_1_sel = gtmv(m, 1), .fbn_1_sel = gtmv(m, 1)};
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_swrden_set(%u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", bbh_id,
            debug_counters_swrden.pdsel, debug_counters_swrden.pdvsel, debug_counters_swrden.pdemptysel, debug_counters_swrden.pdfullsel, 
            debug_counters_swrden.pdbemptysel, debug_counters_swrden.pdffwkpsel, debug_counters_swrden.fbn_0_sel, debug_counters_swrden.fbnv_0_sel, 
            debug_counters_swrden.fbnempty_0_sel, debug_counters_swrden.fbnfull_0_sel, debug_counters_swrden.getnext_0_sel, debug_counters_swrden.getnextv_0_sel, 
            debug_counters_swrden.getnextempty_0_sel, debug_counters_swrden.getnextfull_0_sel, debug_counters_swrden.fpm_0_sel, debug_counters_swrden.sbpm_0_sel, 
            debug_counters_swrden.fbnv_1_sel, debug_counters_swrden.fbnempty_1_sel, debug_counters_swrden.fbnfull_1_sel, debug_counters_swrden.getnext_1_sel, 
            debug_counters_swrden.getnextv_1_sel, debug_counters_swrden.getnextempty_1_sel, debug_counters_swrden.getnextfull_1_sel, debug_counters_swrden.fpm_1_sel, 
            debug_counters_swrden.sbpm_1_sel, debug_counters_swrden.fbn_1_sel);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_swrden_set(bbh_id, &debug_counters_swrden);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_swrden_get(bbh_id, &debug_counters_swrden);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_swrden_get(%u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", bbh_id,
                debug_counters_swrden.pdsel, debug_counters_swrden.pdvsel, debug_counters_swrden.pdemptysel, debug_counters_swrden.pdfullsel, 
                debug_counters_swrden.pdbemptysel, debug_counters_swrden.pdffwkpsel, debug_counters_swrden.fbn_0_sel, debug_counters_swrden.fbnv_0_sel, 
                debug_counters_swrden.fbnempty_0_sel, debug_counters_swrden.fbnfull_0_sel, debug_counters_swrden.getnext_0_sel, debug_counters_swrden.getnextv_0_sel, 
                debug_counters_swrden.getnextempty_0_sel, debug_counters_swrden.getnextfull_0_sel, debug_counters_swrden.fpm_0_sel, debug_counters_swrden.sbpm_0_sel, 
                debug_counters_swrden.fbnv_1_sel, debug_counters_swrden.fbnempty_1_sel, debug_counters_swrden.fbnfull_1_sel, debug_counters_swrden.getnext_1_sel, 
                debug_counters_swrden.getnextv_1_sel, debug_counters_swrden.getnextempty_1_sel, debug_counters_swrden.getnextfull_1_sel, debug_counters_swrden.fpm_1_sel, 
                debug_counters_swrden.sbpm_1_sel, debug_counters_swrden.fbn_1_sel);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (debug_counters_swrden.pdsel != gtmv(m, 1) || debug_counters_swrden.pdvsel != gtmv(m, 1) || debug_counters_swrden.pdemptysel != gtmv(m, 1) || debug_counters_swrden.pdfullsel != gtmv(m, 1) || debug_counters_swrden.pdbemptysel != gtmv(m, 1) || debug_counters_swrden.pdffwkpsel != gtmv(m, 1) || debug_counters_swrden.fbn_0_sel != gtmv(m, 1) || debug_counters_swrden.fbnv_0_sel != gtmv(m, 1) || debug_counters_swrden.fbnempty_0_sel != gtmv(m, 1) || debug_counters_swrden.fbnfull_0_sel != gtmv(m, 1) || debug_counters_swrden.getnext_0_sel != gtmv(m, 1) || debug_counters_swrden.getnextv_0_sel != gtmv(m, 1) || debug_counters_swrden.getnextempty_0_sel != gtmv(m, 1) || debug_counters_swrden.getnextfull_0_sel != gtmv(m, 1) || debug_counters_swrden.fpm_0_sel != gtmv(m, 1) || debug_counters_swrden.sbpm_0_sel != gtmv(m, 1) || debug_counters_swrden.fbnv_1_sel != gtmv(m, 1) || debug_counters_swrden.fbnempty_1_sel != gtmv(m, 1) || debug_counters_swrden.fbnfull_1_sel != gtmv(m, 1) || debug_counters_swrden.getnext_1_sel != gtmv(m, 1) || debug_counters_swrden.getnextv_1_sel != gtmv(m, 1) || debug_counters_swrden.getnextempty_1_sel != gtmv(m, 1) || debug_counters_swrden.getnextfull_1_sel != gtmv(m, 1) || debug_counters_swrden.fpm_1_sel != gtmv(m, 1) || debug_counters_swrden.sbpm_1_sel != gtmv(m, 1) || debug_counters_swrden.fbn_1_sel != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint16_t rdaddr = gtmv(m, 11);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_swrdaddr_set(%u %u)\n", bbh_id,
            rdaddr);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_swrdaddr_set(bbh_id, rdaddr);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_swrdaddr_get(bbh_id, &rdaddr);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_swrdaddr_get(%u %u)\n", bbh_id,
                rdaddr);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (rdaddr != gtmv(m, 11))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t data = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_swrddata_get(bbh_id, &data);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_swrddata_get(%u %u)\n", bbh_id,
                data);
        }
    }

    {
        uint8_t debug_unified_pkt_ctr_idx = gtmv(m, 3);
        uint32_t unified_pkt = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_unifiedpkt_get(bbh_id, debug_unified_pkt_ctr_idx, &unified_pkt);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_unifiedpkt_get(%u %u %u)\n", bbh_id, debug_unified_pkt_ctr_idx,
                unified_pkt);
        }
    }

    {
        uint8_t debug_unified_byte_ctr_idx = gtmv(m, 3);
        uint32_t ddrbyte = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_unifiedbyte_get(bbh_id, debug_unified_byte_ctr_idx, &ddrbyte);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_unifiedbyte_get(%u %u %u)\n", bbh_id, debug_unified_byte_ctr_idx,
                ddrbyte);
        }
    }

    {
        uint8_t zero = gtmv(m, 2);
        crdp_ds_cmn_bbh_tx_debug_counters_dbgoutreg debug_counters_dbgoutreg = {.debug_out_reg = {gtmv(m, 32), gtmv(m, 32), gtmv(m, 32), gtmv(m, 32), gtmv(m, 32), gtmv(m, 32), gtmv(m, 32), gtmv(m, 32)}};
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_dbgoutreg_get(bbh_id, zero, &debug_counters_dbgoutreg);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_dbgoutreg_get(%u %u %u %u %u %u %u %u %u %u)\n", bbh_id, zero,
                debug_counters_dbgoutreg.debug_out_reg[0], debug_counters_dbgoutreg.debug_out_reg[1], debug_counters_dbgoutreg.debug_out_reg[2], debug_counters_dbgoutreg.debug_out_reg[3], 
                debug_counters_dbgoutreg.debug_out_reg[4], debug_counters_dbgoutreg.debug_out_reg[5], debug_counters_dbgoutreg.debug_out_reg[6], debug_counters_dbgoutreg.debug_out_reg[7]);
        }
    }

    {
        uint32_t in_segmentation = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_in_segmentation_get(bbh_id, &in_segmentation);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_in_segmentation_get(%u %u)\n", bbh_id,
                in_segmentation);
        }
    }

    {
        uint8_t bbh_tx_debug_counters_unified_data_credits_byte_ctr_idx = gtmv(m, 3);
        uint16_t credits = gtmv(m, 12);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_unified_data_credits_get(bbh_id, bbh_tx_debug_counters_unified_data_credits_byte_ctr_idx, &credits);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_unified_data_credits_get(%u %u %u)\n", bbh_id, bbh_tx_debug_counters_unified_data_credits_byte_ctr_idx,
                credits);
        }
    }

    {
        uint8_t bbh_tx_debug_counters_unified_pd_credits_byte_ctr_idx = gtmv(m, 3);
        uint16_t credits = gtmv(m, 9);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_unified_pd_credits_get(bbh_id, bbh_tx_debug_counters_unified_pd_credits_byte_ctr_idx, &credits);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_unified_pd_credits_get(%u %u %u)\n", bbh_id, bbh_tx_debug_counters_unified_pd_credits_byte_ctr_idx,
                credits);
        }
    }

    {
        uint32_t droppkt = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_disflowdroppkt_get(bbh_id, &droppkt);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_disflowdroppkt_get(%u %u)\n", bbh_id,
                droppkt);
        }
    }

    {
        uint32_t dropbyte = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_disflowdropbyte_get(bbh_id, &dropbyte);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_disflowdropbyte_get(%u %u)\n", bbh_id,
                dropbyte);
        }
    }

    {
        uint32_t ecnpkt = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ecnpkt_get(bbh_id, &ecnpkt);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ecnpkt_get(%u %u)\n", bbh_id,
                ecnpkt);
        }
    }

    {
        uint32_t ecnbytes = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ecnbytes_get(bbh_id, &ecnbytes);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ecnbytes_get(%u %u)\n", bbh_id,
                ecnbytes);
        }
    }

    {
        uint16_t v1 = gtmv(m, 16);
        uint16_t v2 = gtmv(m, 16);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ecnmarkerr_get(bbh_id, &v1, &v2);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ecnmarkerr_get(%u %u %u)\n", bbh_id,
                v1, v2);
        }
    }

    {
        uint16_t v1 = gtmv(m, 16);
        uint16_t v2 = gtmv(m, 16);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ecnlenerr_get(bbh_id, &v1, &v2);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ecnlenerr_get(%u %u %u)\n", bbh_id,
                v1, v2);
        }
    }

    {
        uint16_t sn = gtmv(m, 16);
        uint8_t pdfifoempty = gtmv(m, 8);
        uint8_t pdarrayempty = gtmv(m, 8);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_flush_info_get(bbh_id, &sn, &pdfifoempty, &pdarrayempty);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_flush_info_get(%u %u %u %u)\n", bbh_id,
                sn, pdfifoempty, pdarrayempty);
        }
    }

    {
        uint8_t pfbingempty = gtmv(m, 8);
        uint8_t fepdempty = gtmv(m, 8);
        uint8_t fedataempty = gtmv(m, 8);
        uint8_t portvld = gtmv(m, 8);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_flush_info2_get(bbh_id, &pfbingempty, &fepdempty, &fedataempty, &portvld);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_flush_info2_get(%u %u %u %u %u)\n", bbh_id,
                pfbingempty, fepdempty, fedataempty, portvld);
        }
    }

    {
        uint32_t tcont_empty = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pon_flush_info_get(bbh_id, &tcont_empty);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pon_flush_info_get(%u %u)\n", bbh_id,
                tcont_empty);
        }
    }

    {
        bdmf_boolean tcont_empty = gtmv(m, 1);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pon_flush_info_2_get(bbh_id, &tcont_empty);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pon_flush_info_2_get(%u %u)\n", bbh_id,
                tcont_empty);
        }
    }

    {
        uint16_t cnt = gtmv(m, 16);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pd_eh_mismatch_get(bbh_id, &cnt);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pd_eh_mismatch_get(%u %u)\n", bbh_id,
                cnt);
        }
    }

    {
        uint8_t port = gtmv(m, 3);
        uint16_t plen = gtmv(m, 14);
        uint8_t pktnum = gtmv(m, 7);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pd_eh_mismatch_data_get(bbh_id, &port, &plen, &pktnum);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pd_eh_mismatch_data_get(%u %u %u %u)\n", bbh_id,
                port, plen, pktnum);
        }
    }

    {
        bdmf_boolean macflow = gtmv(m, 1);
        bdmf_boolean ctridx = gtmv(m, 1);
        uint8_t port = gtmv(m, 3);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_outofrange_errors_get(bbh_id, &macflow, &ctridx, &port);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_outofrange_errors_get(%u %u %u %u)\n", bbh_id,
                macflow, ctridx, port);
        }
    }

    {
        uint32_t index = gtmv(m, 3);
        uint32_t pkt = gtmv(m, 26);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_gemdroppkt_get(bbh_id, index, &pkt);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_gemdroppkt_get(%u %u %u)\n", bbh_id, index,
                pkt);
        }
    }

    {
        uint32_t index = gtmv(m, 3);
        uint32_t bytes = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_gemdropbytes_get(bbh_id, index, &bytes);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_gemdropbytes_get(%u %u %u)\n", bbh_id, index,
                bytes);
        }
    }

    {
        uint32_t index = gtmv(m, 3);
        uint8_t value = gtmv(m, 8);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfddr_get(bbh_id, index, &value);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfddr_get(%u %u %u)\n", bbh_id, index,
                value);
        }
    }

    {
        uint32_t index = gtmv(m, 3);
        uint16_t value = gtmv(m, 10);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfddr_get(bbh_id, index, &value);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfddr_get(%u %u %u)\n", bbh_id, index,
                value);
        }
    }

    {
        uint32_t index = gtmv(m, 4);
        uint8_t value = gtmv(m, 8);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfepsram_get(bbh_id, index, &value);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfepsram_get(%u %u %u)\n", bbh_id, index,
                value);
        }
    }

    {
        uint32_t index = gtmv(m, 4);
        uint16_t value = gtmv(m, 10);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfepsram_get(bbh_id, index, &value);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfepsram_get(%u %u %u)\n", bbh_id, index,
                value);
        }
    }

    {
        uint32_t index = gtmv(m, 6);
        uint32_t entry = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_gnext_get(bbh_id, index, &entry);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_gnext_get(%u %u %u)\n", bbh_id, index,
                entry);
        }
    }

    {
        uint32_t index = gtmv(m, 5);
        uint32_t entry = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pdarray_get(bbh_id, index, &entry);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_pdarray_get(%u %u %u)\n", bbh_id, index,
                entry);
        }
    }

    {
        uint32_t index = gtmv(m, 2);
        uint32_t entry = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_curpd_get(bbh_id, index, &entry);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_curpd_get(%u %u %u)\n", bbh_id, index,
                entry);
        }
    }

    {
        uint8_t resps = gtmv(m, 8);
        uint8_t target_mem = gtmv(m, 8);
        uint8_t fe = gtmv(m, 8);
        uint8_t dp = gtmv(m, 8);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_space4req_get(bbh_id, &resps, &target_mem, &fe, &dp);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_space4req_get(%u %u %u %u %u)\n", bbh_id,
                resps, target_mem, fe, dp);
        }
    }

    {
        uint8_t pdempty = gtmv(m, 8);
        uint8_t gnrdy0 = gtmv(m, 8);
        uint8_t gnrdy1 = gtmv(m, 8);
        uint8_t qrdy = gtmv(m, 8);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_seginfo_get(bbh_id, &pdempty, &gnrdy0, &gnrdy1, &qrdy);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_seginfo_get(%u %u %u %u %u)\n", bbh_id,
                pdempty, gnrdy0, gnrdy1, qrdy);
        }
    }

    {
        uint8_t val = gtmv(m, 8);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ehdatval_get(bbh_id, &val);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ehdatval_get(%u %u)\n", bbh_id,
                val);
        }
    }

    {
        uint32_t index = gtmv(m, 3);
        uint32_t data = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ehdat_get(bbh_id, index, &data);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_ehdat_get(%u %u %u)\n", bbh_id, index,
                data);
        }
    }

    {
        uint16_t occ1 = gtmv(m, 9);
        uint16_t occ2 = gtmv(m, 9);
        uint16_t occ3 = gtmv(m, 9);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rmtpdocc_get(bbh_id, &occ1, &occ2, &occ3);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rmtpdocc_get(%u %u %u %u)\n", bbh_id,
                occ1, occ2, occ3);
        }
    }

    {
        uint32_t val = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rmtbytes_get(bbh_id, &val);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rmtbytes_get(%u %u)\n", bbh_id,
                val);
        }
    }

    {
        uint8_t index = gtmv(m, 1);
        uint16_t sn0 = gtmv(m, 16);
        uint16_t sn1 = gtmv(m, 16);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rmtsn_get(bbh_id, index, &sn0, &sn1);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rmtsn_get(%u %u %u %u)\n", bbh_id, index,
                sn0, sn1);
        }
    }

    {
        uint32_t index = gtmv(m, 2);
        uint32_t val = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rmtlbcnt_get(bbh_id, index, &val);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rmtlbcnt_get(%u %u %u)\n", bbh_id, index,
                val);
        }
    }

    {
        uint32_t index = gtmv(m, 4);
        uint8_t credit = gtmv(m, 8);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_respspd_get(bbh_id, index, &credit);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_respspd_get(%u %u %u)\n", bbh_id, index,
                credit);
        }
    }

    {
        uint32_t index = gtmv(m, 4);
        uint8_t credit = gtmv(m, 8);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_respsdata_get(bbh_id, index, &credit);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_respsdata_get(%u %u %u)\n", bbh_id, index,
                credit);
        }
    }

    {
        uint32_t index = gtmv(m, 3);
        uint32_t value = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rnrsmpdcnt_get(bbh_id, index, &value);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rnrsmpdcnt_get(%u %u %u)\n", bbh_id, index,
                value);
        }
    }

    {
        uint32_t index = gtmv(m, 3);
        uint32_t value = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rnrsmbytecnt_get(bbh_id, index, &value);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_rnrsmbytecnt_get(%u %u %u)\n", bbh_id, index,
                value);
        }
    }

    {
        uint32_t index = gtmv(m, 4);
        uint32_t data = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_portdbg_get(bbh_id, index, &data);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_portdbg_get(%u %u %u)\n", bbh_id, index,
                data);
        }
    }

    {
        uint32_t index = gtmv(m, 4);
        uint32_t data = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_respdbg_get(bbh_id, index, &data);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_respdbg_get(%u %u %u)\n", bbh_id, index,
                data);
        }
    }

    {
        uint32_t index = gtmv(m, 5);
        uint16_t dcredits = gtmv(m, 12);
        uint16_t pcredits = gtmv(m, 12);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_fe_credits_get(bbh_id, index, &dcredits, &pcredits);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_fe_credits_get(%u %u %u %u)\n", bbh_id, index,
                dcredits, pcredits);
        }
    }

    {
        uint32_t index = gtmv(m, 5);
        uint8_t value = gtmv(m, 8);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfddrpon_get(bbh_id, index, &value);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfddrpon_get(%u %u %u)\n", bbh_id, index,
                value);
        }
    }

    {
        uint32_t index = gtmv(m, 5);
        uint16_t value = gtmv(m, 10);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfddrpon_get(bbh_id, index, &value);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfddrpon_get(%u %u %u)\n", bbh_id, index,
                value);
        }
    }

    {
        uint32_t index = gtmv(m, 5);
        uint8_t value = gtmv(m, 8);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfepsrampon_get(bbh_id, index, &value);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfepsrampon_get(%u %u %u)\n", bbh_id, index,
                value);
        }
    }

    {
        uint32_t index = gtmv(m, 5);
        uint16_t value = gtmv(m, 10);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfepsrampon_get(bbh_id, index, &value);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfepsrampon_get(%u %u %u)\n", bbh_id, index,
                value);
        }
    }

    {
        uint32_t index = gtmv(m, 5);
        uint16_t wrptr = gtmv(m, 16);
        uint16_t rdptr = gtmv(m, 16);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_fe_pointers_get(bbh_id, index, &wrptr, &rdptr);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_fe_pointers_get(%u %u %u %u)\n", bbh_id, index,
                wrptr, rdptr);
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint32_t drop = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_mtudrop_get(bbh_id, index, &drop);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_mtudrop_get(%u %u %u)\n", bbh_id, index,
                drop);
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint16_t pktlen = gtmv(m, 14);
        uint16_t agglen = gtmv(m, 14);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_mtudropinfo_get(bbh_id, index, &pktlen, &agglen);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_mtudropinfo_get(%u %u %u %u)\n", bbh_id, index,
                pktlen, agglen);
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint32_t val = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_dpherr_get(bbh_id, index, &val);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_debug_counters_dpherr_get(%u %u %u)\n", bbh_id, index,
                val);
        }
    }

    {
        uint16_t q = gtmv(m, 16);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringack_set(%u %u)\n", bbh_id,
            q);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringack_set(bbh_id, q);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringack_get(bbh_id, &q);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringack_get(%u %u)\n", bbh_id,
                q);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (q != gtmv(m, 16))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint16_t wkpaddr = gtmv(m, 16);
        uint8_t task = gtmv(m, 4);
        uint16_t bbsrcid = gtmv(m, 9);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringrnrcfg_set(%u %u %u %u)\n", bbh_id,
            wkpaddr, task, bbsrcid);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringrnrcfg_set(bbh_id, wkpaddr, task, bbsrcid);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringrnrcfg_get(bbh_id, &wkpaddr, &task, &bbsrcid);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringrnrcfg_get(%u %u %u %u)\n", bbh_id,
                wkpaddr, task, bbsrcid);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (wkpaddr != gtmv(m, 16) || task != gtmv(m, 4) || bbsrcid != gtmv(m, 9))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t index = gtmv(m, 4);
        uint16_t fifosize = gtmv(m, 9);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringsize_set(%u %u %u)\n", bbh_id, index,
            fifosize);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringsize_set(bbh_id, index, fifosize);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringsize_get(bbh_id, index, &fifosize);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringsize_get(%u %u %u)\n", bbh_id, index,
                fifosize);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (fifosize != gtmv(m, 9))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t index = gtmv(m, 4);
        uint16_t wkupthresh = gtmv(m, 9);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringwkuph_set(%u %u %u)\n", bbh_id, index,
            wkupthresh);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringwkuph_set(bbh_id, index, wkupthresh);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringwkuph_get(bbh_id, index, &wkupthresh);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringwkuph_get(%u %u %u)\n", bbh_id, index,
                wkupthresh);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (wkupthresh != gtmv(m, 9))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t index = gtmv(m, 4);
        uint8_t empty = gtmv(m, 8);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringempty_set(%u %u %u)\n", bbh_id, index,
            empty);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringempty_set(bbh_id, index, empty);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringempty_get(bbh_id, index, &empty);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringempty_get(%u %u %u)\n", bbh_id, index,
                empty);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (empty != gtmv(m, 8))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t index = gtmv(m, 4);
        uint16_t pdlimit = gtmv(m, 9);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ring_max_pd_th_set(%u %u %u)\n", bbh_id, index,
            pdlimit);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ring_max_pd_th_set(bbh_id, index, pdlimit);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ring_max_pd_th_get(bbh_id, index, &pdlimit);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ring_max_pd_th_get(%u %u %u)\n", bbh_id, index,
                pdlimit);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (pdlimit != gtmv(m, 9))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t index = gtmv(m, 4);
        uint16_t rdptr = gtmv(m, 9);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_rd_ptr_set(%u %u %u)\n", bbh_id, index,
            rdptr);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_rd_ptr_set(bbh_id, index, rdptr);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_rd_ptr_get(bbh_id, index, &rdptr);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_rd_ptr_get(%u %u %u)\n", bbh_id, index,
                rdptr);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (rdptr != gtmv(m, 9))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t index = gtmv(m, 4);
        uint16_t wrptr = gtmv(m, 9);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_wr_ptr_set(%u %u %u)\n", bbh_id, index,
            wrptr);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_wr_ptr_set(bbh_id, index, wrptr);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_wr_ptr_get(bbh_id, index, &wrptr);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_wr_ptr_get(%u %u %u)\n", bbh_id, index,
                wrptr);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (wrptr != gtmv(m, 9))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t instance = gtmv(m, 3);
        uint8_t gem_translate_table = gtmv(m, 3);
        uint16_t flow = gtmv(m, 13);
        uint16_t gem = gtmv(m, 16);
        bdmf_boolean valid = gtmv(m, 1);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_idx_to_gem_translate_table_entry_set(%u %u %u %u %u)\n", bbh_id, instance,
            flow, gem, valid);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_idx_to_gem_translate_table_entry_set(bbh_id, instance, flow, gem, valid);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_idx_to_gem_translate_table_entry_get(bbh_id, instance, &flow, &gem, &valid);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_idx_to_gem_translate_table_entry_get(%u %u %u %u %u)\n", bbh_id, instance,
                flow, gem, valid);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (flow != gtmv(m, 13) || gem != gtmv(m, 16) || valid != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 7);
        uint32_t val = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_gem_trans_tbl_gem_trns_val_set(%u %u %u)\n", bbh_id, index,
            val);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_gem_trans_tbl_gem_trns_val_set(bbh_id, index, val);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_gem_trans_tbl_gem_trns_val_get(bbh_id, index, &val);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_gem_trans_tbl_gem_trns_val_get(%u %u %u)\n", bbh_id, index,
                val);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (val != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint32_t t64 = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t64_get(bbh_id, index, &t64);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t64_get(%u %u %u)\n", bbh_id, index,
                t64);
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint32_t t127 = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t127_get(bbh_id, index, &t127);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t127_get(%u %u %u)\n", bbh_id, index,
                t127);
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint32_t t255 = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t255_get(bbh_id, index, &t255);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t255_get(%u %u %u)\n", bbh_id, index,
                t255);
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint32_t t511 = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t511_get(bbh_id, index, &t511);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t511_get(%u %u %u)\n", bbh_id, index,
                t511);
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint32_t t1023 = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t1023_get(bbh_id, index, &t1023);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t1023_get(%u %u %u)\n", bbh_id, index,
                t1023);
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint32_t t1518 = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t1518_get(bbh_id, index, &t1518);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t1518_get(%u %u %u)\n", bbh_id, index,
                t1518);
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint32_t t1518 = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t2047_get(bbh_id, index, &t1518);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t2047_get(%u %u %u)\n", bbh_id, index,
                t1518);
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint32_t t4095 = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t4095_get(bbh_id, index, &t4095);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t4095_get(%u %u %u)\n", bbh_id, index,
                t4095);
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint32_t t9216 = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t9216_get(bbh_id, index, &t9216);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t9216_get(%u %u %u)\n", bbh_id, index,
                t9216);
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint32_t t16383 = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t16383_get(bbh_id, index, &t16383);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t16383_get(%u %u %u)\n", bbh_id, index,
                t16383);
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint32_t tshort = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_tshort_get(bbh_id, index, &tshort);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_tshort_get(%u %u %u)\n", bbh_id, index,
                tshort);
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint32_t tbrcst = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_tbrcst_get(bbh_id, index, &tbrcst);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_tbrcst_get(%u %u %u)\n", bbh_id, index,
                tbrcst);
        }
    }

    {
        uint8_t index = gtmv(m, 3);
        uint32_t tmcst = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_tmcst_get(bbh_id, index, &tmcst);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_pon_tmon_counters_tmcst_get(%u %u %u)\n", bbh_id, index,
                tmcst);
        }
    }

    {
        uint16_t idx = gtmv(m, 11);
        uint32_t enable = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_mac_flow_en_table_gem_en_set(%u %u %u)\n", bbh_id, idx,
            enable);
        ag_err = ag_drv_crdp_ds_cmn_bbh_tx_mac_flow_en_table_gem_en_set(bbh_id, idx, enable);
        if (!ag_err)
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_mac_flow_en_table_gem_en_get(bbh_id, idx, &enable);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_mac_flow_en_table_gem_en_get(%u %u %u)\n", bbh_id, idx,
                enable);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (enable != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    bdmf_session_print(session, "successes=%u failures=%u\n", test_success_cnt, test_failure_cnt);

    return ag_err;
}
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

#ifdef HAL_DRV_TEST_ENABLE
static int ag_drv_crdp_ds_cmn_bbh_tx_cli_ext_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m, input_method = parm[0].value.unumber;
    uint8_t bbh_id = parm[2].value.unumber;
    bdmfmon_cmd_parm_t *p_start, *p_stop;
    bdmf_error_t ag_err = BDMF_ERR_OK;
    uint32_t ext_test_success_cnt = 0;
    uint32_t ext_test_failure_cnt = 0;
    uint32_t start_idx = 0;
    uint32_t stop_idx = 0;

    p_start = bdmfmon_cmd_find(session, "start_idx");
    p_stop = bdmfmon_cmd_find(session, "stop_idx");

    if (p_start)
        start_idx = p_start->value.unumber;
    if (p_stop)
        stop_idx = p_stop->value.unumber;

    if ((start_idx > stop_idx) && (stop_idx != 0))
    {
        bdmf_session_print(session, "ERROR: start_idx must be less than stop_idx\n");
        return BDMF_ERR_PARM;
    }

    m = bdmf_test_method_high; /* "Initialization" method */
    switch (parm[1].value.unumber)
    {
    case cli_crdp_ds_cmn_bbh_tx_mac_type:
    {
        uint8_t max_zero = 8;
        uint8_t zero = gtmv(m, 3);
        uint8_t type = gtmv(m, 4);

        if ((start_idx >= max_zero) || (stop_idx >= max_zero))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_zero);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (zero = 0; zero < max_zero; zero++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_mac_type_set(%u %u %u)\n", bbh_id, zero,
                type);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_mac_type_set(bbh_id, zero, type);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", zero);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        type = gtmv(m, 4);

        for (zero = start_idx; zero <= stop_idx; zero++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_mac_type_set(%u %u %u)\n", bbh_id, zero,
                type);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_mac_type_set(bbh_id, zero, type);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", zero);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (zero = 0; zero < max_zero; zero++)
        {
            if (zero < start_idx || zero > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_mac_type_get(bbh_id, zero, &type);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_mac_type_get(%u %u %u)\n", bbh_id, zero,
                type);

            if (type != gtmv(m, 4) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", zero);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of mac_type completed. Number of tested entries %u.\n", max_zero);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_pdrnrcfg:
    {
        uint8_t max_pd_rnr_cfg_index = 8;
        uint8_t pd_rnr_cfg_index = gtmv(m, 3);
        uint16_t wkpaddr = gtmv(m, 16);
        uint8_t task = gtmv(m, 4);
        uint16_t bbsrcid = gtmv(m, 9);

        if ((start_idx >= max_pd_rnr_cfg_index) || (stop_idx >= max_pd_rnr_cfg_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_pd_rnr_cfg_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (pd_rnr_cfg_index = 0; pd_rnr_cfg_index < max_pd_rnr_cfg_index; pd_rnr_cfg_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_pdrnrcfg_set(%u %u %u %u %u)\n", bbh_id, pd_rnr_cfg_index,
                wkpaddr, task, bbsrcid);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_pdrnrcfg_set(bbh_id, pd_rnr_cfg_index, wkpaddr, task, bbsrcid);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", pd_rnr_cfg_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        wkpaddr = gtmv(m, 16);
        task = gtmv(m, 4);
        bbsrcid = gtmv(m, 9);

        for (pd_rnr_cfg_index = start_idx; pd_rnr_cfg_index <= stop_idx; pd_rnr_cfg_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_pdrnrcfg_set(%u %u %u %u %u)\n", bbh_id, pd_rnr_cfg_index,
                wkpaddr, task, bbsrcid);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_pdrnrcfg_set(bbh_id, pd_rnr_cfg_index, wkpaddr, task, bbsrcid);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", pd_rnr_cfg_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (pd_rnr_cfg_index = 0; pd_rnr_cfg_index < max_pd_rnr_cfg_index; pd_rnr_cfg_index++)
        {
            if (pd_rnr_cfg_index < start_idx || pd_rnr_cfg_index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_pdrnrcfg_get(bbh_id, pd_rnr_cfg_index, &wkpaddr, &task, &bbsrcid);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_pdrnrcfg_get(%u %u %u %u %u)\n", bbh_id, pd_rnr_cfg_index,
                wkpaddr, task, bbsrcid);

            if (wkpaddr != gtmv(m, 16) || task != gtmv(m, 4) || bbsrcid != gtmv(m, 9) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", pd_rnr_cfg_index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of common_configurations_pdrnrcfg completed. Number of tested entries %u.\n", max_pd_rnr_cfg_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibasel:
    {
        uint8_t max_ddr_fpmini_basel_index = 2;
        uint8_t ddr_fpmini_basel_index = gtmv(m, 1);
        uint32_t ddrfpminibase = gtmv(m, 32);

        if ((start_idx >= max_ddr_fpmini_basel_index) || (stop_idx >= max_ddr_fpmini_basel_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_ddr_fpmini_basel_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (ddr_fpmini_basel_index = 0; ddr_fpmini_basel_index < max_ddr_fpmini_basel_index; ddr_fpmini_basel_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibasel_set(%u %u %u)\n", bbh_id, ddr_fpmini_basel_index,
                ddrfpminibase);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibasel_set(bbh_id, ddr_fpmini_basel_index, ddrfpminibase);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", ddr_fpmini_basel_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ddrfpminibase = gtmv(m, 32);

        for (ddr_fpmini_basel_index = start_idx; ddr_fpmini_basel_index <= stop_idx; ddr_fpmini_basel_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibasel_set(%u %u %u)\n", bbh_id, ddr_fpmini_basel_index,
                ddrfpminibase);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibasel_set(bbh_id, ddr_fpmini_basel_index, ddrfpminibase);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", ddr_fpmini_basel_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (ddr_fpmini_basel_index = 0; ddr_fpmini_basel_index < max_ddr_fpmini_basel_index; ddr_fpmini_basel_index++)
        {
            if (ddr_fpmini_basel_index < start_idx || ddr_fpmini_basel_index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibasel_get(bbh_id, ddr_fpmini_basel_index, &ddrfpminibase);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibasel_get(%u %u %u)\n", bbh_id, ddr_fpmini_basel_index,
                ddrfpminibase);

            if (ddrfpminibase != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", ddr_fpmini_basel_index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of common_configurations_ddrfpminibasel completed. Number of tested entries %u.\n", max_ddr_fpmini_basel_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibaseh:
    {
        uint8_t max_ddr_fpmini_baseh_index = 2;
        uint8_t ddr_fpmini_baseh_index = gtmv(m, 1);
        uint8_t ddrfpminibase = gtmv(m, 8);

        if ((start_idx >= max_ddr_fpmini_baseh_index) || (stop_idx >= max_ddr_fpmini_baseh_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_ddr_fpmini_baseh_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (ddr_fpmini_baseh_index = 0; ddr_fpmini_baseh_index < max_ddr_fpmini_baseh_index; ddr_fpmini_baseh_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibaseh_set(%u %u %u)\n", bbh_id, ddr_fpmini_baseh_index,
                ddrfpminibase);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibaseh_set(bbh_id, ddr_fpmini_baseh_index, ddrfpminibase);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", ddr_fpmini_baseh_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ddrfpminibase = gtmv(m, 8);

        for (ddr_fpmini_baseh_index = start_idx; ddr_fpmini_baseh_index <= stop_idx; ddr_fpmini_baseh_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibaseh_set(%u %u %u)\n", bbh_id, ddr_fpmini_baseh_index,
                ddrfpminibase);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibaseh_set(bbh_id, ddr_fpmini_baseh_index, ddrfpminibase);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", ddr_fpmini_baseh_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (ddr_fpmini_baseh_index = 0; ddr_fpmini_baseh_index < max_ddr_fpmini_baseh_index; ddr_fpmini_baseh_index++)
        {
            if (ddr_fpmini_baseh_index < start_idx || ddr_fpmini_baseh_index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibaseh_get(bbh_id, ddr_fpmini_baseh_index, &ddrfpminibase);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibaseh_get(%u %u %u)\n", bbh_id, ddr_fpmini_baseh_index,
                ddrfpminibase);

            if (ddrfpminibase != gtmv(m, 8) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", ddr_fpmini_baseh_index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of common_configurations_ddrfpminibaseh completed. Number of tested entries %u.\n", max_ddr_fpmini_baseh_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_tmbasel:
    {
        uint8_t max_tm_basel_index = 4;
        uint8_t tm_basel_index = gtmv(m, 2);
        uint32_t ddrtmbase = gtmv(m, 32);

        if ((start_idx >= max_tm_basel_index) || (stop_idx >= max_tm_basel_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_tm_basel_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (tm_basel_index = 0; tm_basel_index < max_tm_basel_index; tm_basel_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbasel_set(%u %u %u)\n", bbh_id, tm_basel_index,
                ddrtmbase);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbasel_set(bbh_id, tm_basel_index, ddrtmbase);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", tm_basel_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ddrtmbase = gtmv(m, 32);

        for (tm_basel_index = start_idx; tm_basel_index <= stop_idx; tm_basel_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbasel_set(%u %u %u)\n", bbh_id, tm_basel_index,
                ddrtmbase);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbasel_set(bbh_id, tm_basel_index, ddrtmbase);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", tm_basel_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (tm_basel_index = 0; tm_basel_index < max_tm_basel_index; tm_basel_index++)
        {
            if (tm_basel_index < start_idx || tm_basel_index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbasel_get(bbh_id, tm_basel_index, &ddrtmbase);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbasel_get(%u %u %u)\n", bbh_id, tm_basel_index,
                ddrtmbase);

            if (ddrtmbase != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", tm_basel_index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of common_configurations_tmbasel completed. Number of tested entries %u.\n", max_tm_basel_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_tmbaseh:
    {
        uint8_t max_tm_baseh_index = 4;
        uint8_t tm_baseh_index = gtmv(m, 2);
        uint8_t ddrtmbase = gtmv(m, 8);

        if ((start_idx >= max_tm_baseh_index) || (stop_idx >= max_tm_baseh_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_tm_baseh_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (tm_baseh_index = 0; tm_baseh_index < max_tm_baseh_index; tm_baseh_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbaseh_set(%u %u %u)\n", bbh_id, tm_baseh_index,
                ddrtmbase);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbaseh_set(bbh_id, tm_baseh_index, ddrtmbase);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", tm_baseh_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ddrtmbase = gtmv(m, 8);

        for (tm_baseh_index = start_idx; tm_baseh_index <= stop_idx; tm_baseh_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbaseh_set(%u %u %u)\n", bbh_id, tm_baseh_index,
                ddrtmbase);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbaseh_set(bbh_id, tm_baseh_index, ddrtmbase);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", tm_baseh_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (tm_baseh_index = 0; tm_baseh_index < max_tm_baseh_index; tm_baseh_index++)
        {
            if (tm_baseh_index < start_idx || tm_baseh_index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbaseh_get(bbh_id, tm_baseh_index, &ddrtmbase);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbaseh_get(%u %u %u)\n", bbh_id, tm_baseh_index,
                ddrtmbase);

            if (ddrtmbase != gtmv(m, 8) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", tm_baseh_index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of common_configurations_tmbaseh completed. Number of tested entries %u.\n", max_tm_baseh_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_reorderfifosize:
    {
        uint8_t max_index = 24;
        uint8_t index = gtmv(m, 4);
        uint16_t size = gtmv(m, 10);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_reorderfifosize_set(%u %u %u)\n", bbh_id, index,
                size);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_reorderfifosize_set(bbh_id, index, size);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        size = gtmv(m, 10);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_reorderfifosize_set(%u %u %u)\n", bbh_id, index,
                size);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_reorderfifosize_set(bbh_id, index, size);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_reorderfifosize_get(bbh_id, index, &size);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_reorderfifosize_get(%u %u %u)\n", bbh_id, index,
                size);

            if (size != gtmv(m, 10) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of common_configurations_reorderfifosize completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_ubuscredits:
    {
        uint8_t max_index = 24;
        uint8_t index = gtmv(m, 4);
        uint8_t credits = gtmv(m, 8);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ubuscredits_set(%u %u %u)\n", bbh_id, index,
                credits);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ubuscredits_set(bbh_id, index, credits);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        credits = gtmv(m, 8);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ubuscredits_set(%u %u %u)\n", bbh_id, index,
                credits);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ubuscredits_set(bbh_id, index, credits);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ubuscredits_get(bbh_id, index, &credits);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ubuscredits_get(%u %u %u)\n", bbh_id, index,
                credits);

            if (credits != gtmv(m, 8) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of common_configurations_ubuscredits completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_mirrorrnrcfg:
    {
        uint8_t max_index = 8;
        uint8_t index = gtmv(m, 3);
        uint16_t wkpaddr = gtmv(m, 16);
        uint8_t task = gtmv(m, 4);
        uint16_t bbsrcid = gtmv(m, 9);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorrnrcfg_set(%u %u %u %u %u)\n", bbh_id, index,
                wkpaddr, task, bbsrcid);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorrnrcfg_set(bbh_id, index, wkpaddr, task, bbsrcid);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        wkpaddr = gtmv(m, 16);
        task = gtmv(m, 4);
        bbsrcid = gtmv(m, 9);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorrnrcfg_set(%u %u %u %u %u)\n", bbh_id, index,
                wkpaddr, task, bbsrcid);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorrnrcfg_set(bbh_id, index, wkpaddr, task, bbsrcid);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorrnrcfg_get(bbh_id, index, &wkpaddr, &task, &bbsrcid);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorrnrcfg_get(%u %u %u %u %u)\n", bbh_id, index,
                wkpaddr, task, bbsrcid);

            if (wkpaddr != gtmv(m, 16) || task != gtmv(m, 4) || bbsrcid != gtmv(m, 9) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of common_configurations_mirrorrnrcfg completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_mirrorcfg:
    {
        uint8_t max_index = 8;
        uint8_t index = gtmv(m, 3);
        uint8_t wkpgran = gtmv(m, 8);
        bdmf_boolean ptrrst = gtmv(m, 1);
        bdmf_boolean enable = gtmv(m, 1);
        uint8_t timer = gtmv(m, 8);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorcfg_set(%u %u %u %u %u %u)\n", bbh_id, index,
                wkpgran, ptrrst, enable, timer);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorcfg_set(bbh_id, index, wkpgran, ptrrst, enable, timer);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        wkpgran = gtmv(m, 8);
        ptrrst = gtmv(m, 1);
        enable = gtmv(m, 1);
        timer = gtmv(m, 8);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorcfg_set(%u %u %u %u %u %u)\n", bbh_id, index,
                wkpgran, ptrrst, enable, timer);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorcfg_set(bbh_id, index, wkpgran, ptrrst, enable, timer);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorcfg_get(bbh_id, index, &wkpgran, &ptrrst, &enable, &timer);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_mirrorcfg_get(%u %u %u %u %u %u)\n", bbh_id, index,
                wkpgran, ptrrst, enable, timer);

            if (wkpgran != gtmv(m, 8) || ptrrst != gtmv(m, 1) || enable != gtmv(m, 1) || timer != gtmv(m, 8) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of common_configurations_mirrorcfg completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_multibbsrc:
    {
        uint8_t max_idx = 3;
        uint8_t idx = gtmv(m, 1);
        uint16_t bbsrcid = gtmv(m, 9);

        if ((start_idx >= max_idx) || (stop_idx >= max_idx))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_idx);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (idx = 0; idx < max_idx; idx++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbsrc_set(%u %u %u)\n", bbh_id, idx,
                bbsrcid);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbsrc_set(bbh_id, idx, bbsrcid);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        bbsrcid = gtmv(m, 9);

        for (idx = start_idx; idx <= stop_idx; idx++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbsrc_set(%u %u %u)\n", bbh_id, idx,
                bbsrcid);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbsrc_set(bbh_id, idx, bbsrcid);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (idx = 0; idx < max_idx; idx++)
        {
            if (idx < start_idx || idx > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbsrc_get(bbh_id, idx, &bbsrcid);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_multibbsrc_get(%u %u %u)\n", bbh_id, idx,
                bbsrcid);

            if (bbsrcid != gtmv(m, 9) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", idx);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of common_configurations_multibbsrc completed. Number of tested entries %u.\n", max_idx);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_common_configurations_fcrnrcfg:
    {
        uint8_t max_fc_rnr_cfg_index = 8;
        uint8_t fc_rnr_cfg_index = gtmv(m, 3);
        uint16_t wkpaddr = gtmv(m, 16);
        uint8_t task = gtmv(m, 4);
        uint16_t bbsrcid = gtmv(m, 9);

        if ((start_idx >= max_fc_rnr_cfg_index) || (stop_idx >= max_fc_rnr_cfg_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_fc_rnr_cfg_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (fc_rnr_cfg_index = 0; fc_rnr_cfg_index < max_fc_rnr_cfg_index; fc_rnr_cfg_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fcrnrcfg_set(%u %u %u %u %u)\n", bbh_id, fc_rnr_cfg_index,
                wkpaddr, task, bbsrcid);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fcrnrcfg_set(bbh_id, fc_rnr_cfg_index, wkpaddr, task, bbsrcid);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", fc_rnr_cfg_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        wkpaddr = gtmv(m, 16);
        task = gtmv(m, 4);
        bbsrcid = gtmv(m, 9);

        for (fc_rnr_cfg_index = start_idx; fc_rnr_cfg_index <= stop_idx; fc_rnr_cfg_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fcrnrcfg_set(%u %u %u %u %u)\n", bbh_id, fc_rnr_cfg_index,
                wkpaddr, task, bbsrcid);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fcrnrcfg_set(bbh_id, fc_rnr_cfg_index, wkpaddr, task, bbsrcid);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", fc_rnr_cfg_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (fc_rnr_cfg_index = 0; fc_rnr_cfg_index < max_fc_rnr_cfg_index; fc_rnr_cfg_index++)
        {
            if (fc_rnr_cfg_index < start_idx || fc_rnr_cfg_index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fcrnrcfg_get(bbh_id, fc_rnr_cfg_index, &wkpaddr, &task, &bbsrcid);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_fcrnrcfg_get(%u %u %u %u %u)\n", bbh_id, fc_rnr_cfg_index,
                wkpaddr, task, bbsrcid);

            if (wkpaddr != gtmv(m, 16) || task != gtmv(m, 4) || bbsrcid != gtmv(m, 9) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", fc_rnr_cfg_index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of common_configurations_fcrnrcfg completed. Number of tested entries %u.\n", max_fc_rnr_cfg_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdack:
    {
        uint8_t max_index = 2;
        uint8_t index = gtmv(m, 1);
        uint32_t q = gtmv(m, 32);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdack_set(%u %u %u)\n", bbh_id, index,
                q);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdack_set(bbh_id, index, q);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        q = gtmv(m, 32);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdack_set(%u %u %u)\n", bbh_id, index,
                q);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdack_set(bbh_id, index, q);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdack_get(bbh_id, index, &q);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdack_get(%u %u %u)\n", bbh_id, index,
                q);

            if (q != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of per_port_configurations_pdack completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdsize:
    {
        uint8_t max_index = 8;
        uint8_t index = gtmv(m, 3);
        uint16_t fifosize = gtmv(m, 14);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdsize_set(%u %u %u)\n", bbh_id, index,
                fifosize);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdsize_set(bbh_id, index, fifosize);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        fifosize = gtmv(m, 14);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdsize_set(%u %u %u)\n", bbh_id, index,
                fifosize);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdsize_set(bbh_id, index, fifosize);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdsize_get(bbh_id, index, &fifosize);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdsize_get(%u %u %u)\n", bbh_id, index,
                fifosize);

            if (fifosize != gtmv(m, 14) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of per_port_configurations_pdsize completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdwkuph:
    {
        uint8_t max_index = 8;
        uint8_t index = gtmv(m, 3);
        uint16_t wkupthresh = gtmv(m, 14);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdwkuph_set(%u %u %u)\n", bbh_id, index,
                wkupthresh);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdwkuph_set(bbh_id, index, wkupthresh);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        wkupthresh = gtmv(m, 14);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdwkuph_set(%u %u %u)\n", bbh_id, index,
                wkupthresh);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdwkuph_set(bbh_id, index, wkupthresh);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdwkuph_get(bbh_id, index, &wkupthresh);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdwkuph_get(%u %u %u)\n", bbh_id, index,
                wkupthresh);

            if (wkupthresh != gtmv(m, 14) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of per_port_configurations_pdwkuph completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdempty:
    {
        uint8_t max_index = 8;
        uint8_t index = gtmv(m, 3);
        uint16_t empty = gtmv(m, 14);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdempty_set(%u %u %u)\n", bbh_id, index,
                empty);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdempty_set(bbh_id, index, empty);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        empty = gtmv(m, 14);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdempty_set(%u %u %u)\n", bbh_id, index,
                empty);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdempty_set(bbh_id, index, empty);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdempty_get(bbh_id, index, &empty);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdempty_get(%u %u %u)\n", bbh_id, index,
                empty);

            if (empty != gtmv(m, 14) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of per_port_configurations_pdempty completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th:
    {
        uint8_t max_index = 8;
        uint8_t index = gtmv(m, 3);
        uint16_t bytelimit = gtmv(m, 16);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_set(%u %u %u)\n", bbh_id, index,
                bytelimit);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_set(bbh_id, index, bytelimit);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        bytelimit = gtmv(m, 16);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_set(%u %u %u)\n", bbh_id, index,
                bytelimit);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_set(bbh_id, index, bytelimit);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_get(bbh_id, index, &bytelimit);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_get(%u %u %u)\n", bbh_id, index,
                bytelimit);

            if (bytelimit != gtmv(m, 16) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of per_port_configurations_pd_byte_th completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_max_pd_th:
    {
        uint8_t max_index = 8;
        uint8_t index = gtmv(m, 3);
        uint16_t pdlimit = gtmv(m, 14);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_max_pd_th_set(%u %u %u)\n", bbh_id, index,
                pdlimit);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_max_pd_th_set(bbh_id, index, pdlimit);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        pdlimit = gtmv(m, 14);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_max_pd_th_set(%u %u %u)\n", bbh_id, index,
                pdlimit);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_max_pd_th_set(bbh_id, index, pdlimit);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_max_pd_th_get(bbh_id, index, &pdlimit);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_max_pd_th_get(%u %u %u)\n", bbh_id, index,
                pdlimit);

            if (pdlimit != gtmv(m, 14) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of per_port_configurations_max_pd_th completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemoffset:
    {
        uint8_t max_index = 8;
        uint8_t index = gtmv(m, 3);
        uint16_t offset0 = gtmv(m, 16);
        uint16_t offset1 = gtmv(m, 16);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemoffset_set(%u %u %u %u)\n", bbh_id, index,
                offset0, offset1);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemoffset_set(bbh_id, index, offset0, offset1);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        offset0 = gtmv(m, 16);
        offset1 = gtmv(m, 16);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemoffset_set(%u %u %u %u)\n", bbh_id, index,
                offset0, offset1);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemoffset_set(bbh_id, index, offset0, offset1);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemoffset_get(bbh_id, index, &offset0, &offset1);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemoffset_get(%u %u %u %u)\n", bbh_id, index,
                offset0, offset1);

            if (offset0 != gtmv(m, 16) || offset1 != gtmv(m, 16) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of per_port_configurations_flowtogemoffset completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemthr:
    {
        uint8_t max_index = 8;
        uint8_t index = gtmv(m, 3);
        uint16_t thr = gtmv(m, 13);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemthr_set(%u %u %u)\n", bbh_id, index,
                thr);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemthr_set(bbh_id, index, thr);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        thr = gtmv(m, 13);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemthr_set(%u %u %u)\n", bbh_id, index,
                thr);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemthr_set(bbh_id, index, thr);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemthr_get(bbh_id, index, &thr);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemthr_get(%u %u %u)\n", bbh_id, index,
                thr);

            if (thr != gtmv(m, 13) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of per_port_configurations_flowtogemthr completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_febase:
    {
        uint8_t max_per_port_fe_base_index = 8;
        uint8_t per_port_fe_base_index = gtmv(m, 3);
        uint16_t fifobase0 = gtmv(m, 12);

        if ((start_idx >= max_per_port_fe_base_index) || (stop_idx >= max_per_port_fe_base_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_per_port_fe_base_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (per_port_fe_base_index = 0; per_port_fe_base_index < max_per_port_fe_base_index; per_port_fe_base_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_febase_set(%u %u %u)\n", bbh_id, per_port_fe_base_index,
                fifobase0);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_febase_set(bbh_id, per_port_fe_base_index, fifobase0);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", per_port_fe_base_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        fifobase0 = gtmv(m, 12);

        for (per_port_fe_base_index = start_idx; per_port_fe_base_index <= stop_idx; per_port_fe_base_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_febase_set(%u %u %u)\n", bbh_id, per_port_fe_base_index,
                fifobase0);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_febase_set(bbh_id, per_port_fe_base_index, fifobase0);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", per_port_fe_base_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (per_port_fe_base_index = 0; per_port_fe_base_index < max_per_port_fe_base_index; per_port_fe_base_index++)
        {
            if (per_port_fe_base_index < start_idx || per_port_fe_base_index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_febase_get(bbh_id, per_port_fe_base_index, &fifobase0);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_febase_get(%u %u %u)\n", bbh_id, per_port_fe_base_index,
                fifobase0);

            if (fifobase0 != gtmv(m, 12) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", per_port_fe_base_index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of per_port_configurations_febase completed. Number of tested entries %u.\n", max_per_port_fe_base_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fesize:
    {
        uint8_t max_per_port_fe_size_index = 8;
        uint8_t per_port_fe_size_index = gtmv(m, 3);
        uint16_t fifosize = gtmv(m, 12);

        if ((start_idx >= max_per_port_fe_size_index) || (stop_idx >= max_per_port_fe_size_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_per_port_fe_size_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (per_port_fe_size_index = 0; per_port_fe_size_index < max_per_port_fe_size_index; per_port_fe_size_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fesize_set(%u %u %u)\n", bbh_id, per_port_fe_size_index,
                fifosize);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fesize_set(bbh_id, per_port_fe_size_index, fifosize);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", per_port_fe_size_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        fifosize = gtmv(m, 12);

        for (per_port_fe_size_index = start_idx; per_port_fe_size_index <= stop_idx; per_port_fe_size_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fesize_set(%u %u %u)\n", bbh_id, per_port_fe_size_index,
                fifosize);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fesize_set(bbh_id, per_port_fe_size_index, fifosize);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", per_port_fe_size_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (per_port_fe_size_index = 0; per_port_fe_size_index < max_per_port_fe_size_index; per_port_fe_size_index++)
        {
            if (per_port_fe_size_index < start_idx || per_port_fe_size_index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fesize_get(bbh_id, per_port_fe_size_index, &fifosize);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fesize_get(%u %u %u)\n", bbh_id, per_port_fe_size_index,
                fifosize);

            if (fifosize != gtmv(m, 12) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", per_port_fe_size_index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of per_port_configurations_fesize completed. Number of tested entries %u.\n", max_per_port_fe_size_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdbase:
    {
        uint8_t max_per_port_fe_pd_base_index = 8;
        uint8_t per_port_fe_pd_base_index = gtmv(m, 3);
        uint16_t fifobase0 = gtmv(m, 9);

        if ((start_idx >= max_per_port_fe_pd_base_index) || (stop_idx >= max_per_port_fe_pd_base_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_per_port_fe_pd_base_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (per_port_fe_pd_base_index = 0; per_port_fe_pd_base_index < max_per_port_fe_pd_base_index; per_port_fe_pd_base_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdbase_set(%u %u %u)\n", bbh_id, per_port_fe_pd_base_index,
                fifobase0);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdbase_set(bbh_id, per_port_fe_pd_base_index, fifobase0);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", per_port_fe_pd_base_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        fifobase0 = gtmv(m, 9);

        for (per_port_fe_pd_base_index = start_idx; per_port_fe_pd_base_index <= stop_idx; per_port_fe_pd_base_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdbase_set(%u %u %u)\n", bbh_id, per_port_fe_pd_base_index,
                fifobase0);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdbase_set(bbh_id, per_port_fe_pd_base_index, fifobase0);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", per_port_fe_pd_base_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (per_port_fe_pd_base_index = 0; per_port_fe_pd_base_index < max_per_port_fe_pd_base_index; per_port_fe_pd_base_index++)
        {
            if (per_port_fe_pd_base_index < start_idx || per_port_fe_pd_base_index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdbase_get(bbh_id, per_port_fe_pd_base_index, &fifobase0);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdbase_get(%u %u %u)\n", bbh_id, per_port_fe_pd_base_index,
                fifobase0);

            if (fifobase0 != gtmv(m, 9) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", per_port_fe_pd_base_index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of per_port_configurations_fepdbase completed. Number of tested entries %u.\n", max_per_port_fe_pd_base_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdsize:
    {
        uint8_t max_per_port_fe_pd_size_index = 8;
        uint8_t per_port_fe_pd_size_index = gtmv(m, 3);
        uint16_t fifosize0 = gtmv(m, 9);

        if ((start_idx >= max_per_port_fe_pd_size_index) || (stop_idx >= max_per_port_fe_pd_size_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_per_port_fe_pd_size_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (per_port_fe_pd_size_index = 0; per_port_fe_pd_size_index < max_per_port_fe_pd_size_index; per_port_fe_pd_size_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdsize_set(%u %u %u)\n", bbh_id, per_port_fe_pd_size_index,
                fifosize0);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdsize_set(bbh_id, per_port_fe_pd_size_index, fifosize0);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", per_port_fe_pd_size_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        fifosize0 = gtmv(m, 9);

        for (per_port_fe_pd_size_index = start_idx; per_port_fe_pd_size_index <= stop_idx; per_port_fe_pd_size_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdsize_set(%u %u %u)\n", bbh_id, per_port_fe_pd_size_index,
                fifosize0);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdsize_set(bbh_id, per_port_fe_pd_size_index, fifosize0);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", per_port_fe_pd_size_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (per_port_fe_pd_size_index = 0; per_port_fe_pd_size_index < max_per_port_fe_pd_size_index; per_port_fe_pd_size_index++)
        {
            if (per_port_fe_pd_size_index < start_idx || per_port_fe_pd_size_index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdsize_get(bbh_id, per_port_fe_pd_size_index, &fifosize0);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdsize_get(%u %u %u)\n", bbh_id, per_port_fe_pd_size_index,
                fifosize0);

            if (fifosize0 != gtmv(m, 9) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", per_port_fe_pd_size_index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of per_port_configurations_fepdsize completed. Number of tested entries %u.\n", max_per_port_fe_pd_size_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_sgmtwrr:
    {
        uint8_t max_per_port_q_profile_index = 8;
        uint8_t per_port_q_profile_index = gtmv(m, 3);
        uint8_t w0 = gtmv(m, 4);

        if ((start_idx >= max_per_port_q_profile_index) || (stop_idx >= max_per_port_q_profile_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_per_port_q_profile_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (per_port_q_profile_index = 0; per_port_q_profile_index < max_per_port_q_profile_index; per_port_q_profile_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_sgmtwrr_set(%u %u %u)\n", bbh_id, per_port_q_profile_index,
                w0);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_sgmtwrr_set(bbh_id, per_port_q_profile_index, w0);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", per_port_q_profile_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        w0 = gtmv(m, 4);

        for (per_port_q_profile_index = start_idx; per_port_q_profile_index <= stop_idx; per_port_q_profile_index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_sgmtwrr_set(%u %u %u)\n", bbh_id, per_port_q_profile_index,
                w0);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_sgmtwrr_set(bbh_id, per_port_q_profile_index, w0);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", per_port_q_profile_index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (per_port_q_profile_index = 0; per_port_q_profile_index < max_per_port_q_profile_index; per_port_q_profile_index++)
        {
            if (per_port_q_profile_index < start_idx || per_port_q_profile_index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_sgmtwrr_get(bbh_id, per_port_q_profile_index, &w0);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_sgmtwrr_get(%u %u %u)\n", bbh_id, per_port_q_profile_index,
                w0);

            if (w0 != gtmv(m, 4) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", per_port_q_profile_index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of per_port_configurations_sgmtwrr completed. Number of tested entries %u.\n", max_per_port_q_profile_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_otfbytes:
    {
        uint8_t max_index = 8;
        uint8_t index = gtmv(m, 3);
        uint16_t ddr = gtmv(m, 10);
        uint16_t psram0 = gtmv(m, 10);
        uint16_t psram1 = gtmv(m, 10);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfbytes_set(%u %u %u %u %u)\n", bbh_id, index,
                ddr, psram0, psram1);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfbytes_set(bbh_id, index, ddr, psram0, psram1);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ddr = gtmv(m, 10);
        psram0 = gtmv(m, 10);
        psram1 = gtmv(m, 10);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfbytes_set(%u %u %u %u %u)\n", bbh_id, index,
                ddr, psram0, psram1);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfbytes_set(bbh_id, index, ddr, psram0, psram1);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfbytes_get(bbh_id, index, &ddr, &psram0, &psram1);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfbytes_get(%u %u %u %u %u)\n", bbh_id, index,
                ddr, psram0, psram1);

            if (ddr != gtmv(m, 10) || psram0 != gtmv(m, 10) || psram1 != gtmv(m, 10) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of per_port_configurations_otfbytes completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_otfcmd:
    {
        uint8_t max_index = 8;
        uint8_t index = gtmv(m, 3);
        uint8_t ddr = gtmv(m, 8);
        uint8_t psram0 = gtmv(m, 8);
        uint8_t psram1 = gtmv(m, 8);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfcmd_set(%u %u %u %u %u)\n", bbh_id, index,
                ddr, psram0, psram1);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfcmd_set(bbh_id, index, ddr, psram0, psram1);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ddr = gtmv(m, 8);
        psram0 = gtmv(m, 8);
        psram1 = gtmv(m, 8);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfcmd_set(%u %u %u %u %u)\n", bbh_id, index,
                ddr, psram0, psram1);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfcmd_set(bbh_id, index, ddr, psram0, psram1);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfcmd_get(bbh_id, index, &ddr, &psram0, &psram1);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_otfcmd_get(%u %u %u %u %u)\n", bbh_id, index,
                ddr, psram0, psram1);

            if (ddr != gtmv(m, 8) || psram0 != gtmv(m, 8) || psram1 != gtmv(m, 8) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of per_port_configurations_otfcmd completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_qprof:
    {
        uint32_t max_index = 5;
        uint32_t index = gtmv(m, 2);
        crdp_ds_cmn_bbh_tx_per_port_configurations_qprof per_port_configurations_qprof = {
            .q0 = gtmv(m, 3), 
            .q1 = gtmv(m, 3), 
            .q2 = gtmv(m, 3), 
            .q3 = gtmv(m, 3), 
            .q4 = gtmv(m, 3), 
            .q5 = gtmv(m, 3), 
            .q6 = gtmv(m, 3), 
            .q7 = gtmv(m, 3) };

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_qprof_set(%u %u %u %u %u %u %u %u %u %u)\n", bbh_id, index,
                per_port_configurations_qprof.q0, per_port_configurations_qprof.q1, per_port_configurations_qprof.q2, per_port_configurations_qprof.q3, 
                per_port_configurations_qprof.q4, per_port_configurations_qprof.q5, per_port_configurations_qprof.q6, per_port_configurations_qprof.q7);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_qprof_set(bbh_id, index, &per_port_configurations_qprof);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        per_port_configurations_qprof.q0 = gtmv(m, 3);
        per_port_configurations_qprof.q1 = gtmv(m, 3);
        per_port_configurations_qprof.q2 = gtmv(m, 3);
        per_port_configurations_qprof.q3 = gtmv(m, 3);
        per_port_configurations_qprof.q4 = gtmv(m, 3);
        per_port_configurations_qprof.q5 = gtmv(m, 3);
        per_port_configurations_qprof.q6 = gtmv(m, 3);
        per_port_configurations_qprof.q7 = gtmv(m, 3);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_qprof_set(%u %u %u %u %u %u %u %u %u %u)\n", bbh_id, index,
                per_port_configurations_qprof.q0, per_port_configurations_qprof.q1, per_port_configurations_qprof.q2, per_port_configurations_qprof.q3, 
                per_port_configurations_qprof.q4, per_port_configurations_qprof.q5, per_port_configurations_qprof.q6, per_port_configurations_qprof.q7);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_qprof_set(bbh_id, index, &per_port_configurations_qprof);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_qprof_get(bbh_id, index, &per_port_configurations_qprof);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_qprof_get(%u %u %u %u %u %u %u %u %u %u)\n", bbh_id, index,
                per_port_configurations_qprof.q0, per_port_configurations_qprof.q1, per_port_configurations_qprof.q2, per_port_configurations_qprof.q3, 
                per_port_configurations_qprof.q4, per_port_configurations_qprof.q5, per_port_configurations_qprof.q6, per_port_configurations_qprof.q7);

            if (per_port_configurations_qprof.q0 != gtmv(m, 3) || 
                per_port_configurations_qprof.q1 != gtmv(m, 3) || 
                per_port_configurations_qprof.q2 != gtmv(m, 3) || 
                per_port_configurations_qprof.q3 != gtmv(m, 3) || 
                per_port_configurations_qprof.q4 != gtmv(m, 3) || 
                per_port_configurations_qprof.q5 != gtmv(m, 3) || 
                per_port_configurations_qprof.q6 != gtmv(m, 3) || 
                per_port_configurations_qprof.q7 != gtmv(m, 3) || 
                0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of per_port_configurations_qprof completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_ctrbase:
    {
        uint8_t max_index = 8;
        uint8_t index = gtmv(m, 3);
        uint16_t base = gtmv(m, 16);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_ctrbase_set(%u %u %u)\n", bbh_id, index,
                base);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_ctrbase_set(bbh_id, index, base);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        base = gtmv(m, 16);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_ctrbase_set(%u %u %u)\n", bbh_id, index,
                base);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_ctrbase_set(bbh_id, index, base);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_ctrbase_get(bbh_id, index, &base);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_ctrbase_get(%u %u %u)\n", bbh_id, index,
                base);

            if (base != gtmv(m, 16) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of per_port_configurations_ctrbase completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_per_port_configurations_mtu:
    {
        uint8_t max_index = 8;
        uint8_t index = gtmv(m, 3);
        uint16_t mtu = gtmv(m, 14);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_mtu_set(%u %u %u)\n", bbh_id, index,
                mtu);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_mtu_set(bbh_id, index, mtu);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        mtu = gtmv(m, 14);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_mtu_set(%u %u %u)\n", bbh_id, index,
                mtu);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_mtu_set(bbh_id, index, mtu);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_mtu_get(bbh_id, index, &mtu);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_mtu_get(%u %u %u)\n", bbh_id, index,
                mtu);

            if (mtu != gtmv(m, 14) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of per_port_configurations_mtu completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringsize:
    {
        uint32_t max_index = 16;
        uint32_t index = gtmv(m, 4);
        uint16_t fifosize = gtmv(m, 9);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringsize_set(%u %u %u)\n", bbh_id, index,
                fifosize);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringsize_set(bbh_id, index, fifosize);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        fifosize = gtmv(m, 9);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringsize_set(%u %u %u)\n", bbh_id, index,
                fifosize);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringsize_set(bbh_id, index, fifosize);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringsize_get(bbh_id, index, &fifosize);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringsize_get(%u %u %u)\n", bbh_id, index,
                fifosize);

            if (fifosize != gtmv(m, 9) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of wakeup_acc_ringsize completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringwkuph:
    {
        uint32_t max_index = 16;
        uint32_t index = gtmv(m, 4);
        uint16_t wkupthresh = gtmv(m, 9);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringwkuph_set(%u %u %u)\n", bbh_id, index,
                wkupthresh);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringwkuph_set(bbh_id, index, wkupthresh);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        wkupthresh = gtmv(m, 9);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringwkuph_set(%u %u %u)\n", bbh_id, index,
                wkupthresh);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringwkuph_set(bbh_id, index, wkupthresh);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringwkuph_get(bbh_id, index, &wkupthresh);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringwkuph_get(%u %u %u)\n", bbh_id, index,
                wkupthresh);

            if (wkupthresh != gtmv(m, 9) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of wakeup_acc_ringwkuph completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringempty:
    {
        uint32_t max_index = 16;
        uint32_t index = gtmv(m, 4);
        uint8_t empty = gtmv(m, 8);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringempty_set(%u %u %u)\n", bbh_id, index,
                empty);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringempty_set(bbh_id, index, empty);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        empty = gtmv(m, 8);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringempty_set(%u %u %u)\n", bbh_id, index,
                empty);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringempty_set(bbh_id, index, empty);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringempty_get(bbh_id, index, &empty);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ringempty_get(%u %u %u)\n", bbh_id, index,
                empty);

            if (empty != gtmv(m, 8) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of wakeup_acc_ringempty completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ring_max_pd_th:
    {
        uint32_t max_index = 16;
        uint32_t index = gtmv(m, 4);
        uint16_t pdlimit = gtmv(m, 9);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ring_max_pd_th_set(%u %u %u)\n", bbh_id, index,
                pdlimit);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ring_max_pd_th_set(bbh_id, index, pdlimit);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        pdlimit = gtmv(m, 9);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ring_max_pd_th_set(%u %u %u)\n", bbh_id, index,
                pdlimit);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ring_max_pd_th_set(bbh_id, index, pdlimit);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ring_max_pd_th_get(bbh_id, index, &pdlimit);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_ring_max_pd_th_get(%u %u %u)\n", bbh_id, index,
                pdlimit);

            if (pdlimit != gtmv(m, 9) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of wakeup_acc_ring_max_pd_th completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_rd_ptr:
    {
        uint32_t max_index = 16;
        uint32_t index = gtmv(m, 4);
        uint16_t rdptr = gtmv(m, 9);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_rd_ptr_set(%u %u %u)\n", bbh_id, index,
                rdptr);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_rd_ptr_set(bbh_id, index, rdptr);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        rdptr = gtmv(m, 9);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_rd_ptr_set(%u %u %u)\n", bbh_id, index,
                rdptr);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_rd_ptr_set(bbh_id, index, rdptr);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_rd_ptr_get(bbh_id, index, &rdptr);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_rd_ptr_get(%u %u %u)\n", bbh_id, index,
                rdptr);

            if (rdptr != gtmv(m, 9) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of wakeup_acc_pd_rd_ptr completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_wr_ptr:
    {
        uint32_t max_index = 16;
        uint32_t index = gtmv(m, 4);
        uint16_t wrptr = gtmv(m, 9);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_wr_ptr_set(%u %u %u)\n", bbh_id, index,
                wrptr);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_wr_ptr_set(bbh_id, index, wrptr);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        wrptr = gtmv(m, 9);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_wr_ptr_set(%u %u %u)\n", bbh_id, index,
                wrptr);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_wr_ptr_set(bbh_id, index, wrptr);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_wr_ptr_get(bbh_id, index, &wrptr);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_wr_ptr_get(%u %u %u)\n", bbh_id, index,
                wrptr);

            if (wrptr != gtmv(m, 9) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of wakeup_acc_pd_wr_ptr completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_idx_to_gem_translate_table_entry:
    {
        uint8_t max_instance = 8;
        uint8_t instance = gtmv(m, 3);
        uint8_t gem_translate_table = gtmv(m, 3);
        uint16_t flow = gtmv(m, 13);
        uint16_t gem = gtmv(m, 16);
        bdmf_boolean valid = gtmv(m, 1);

        if ((start_idx >= max_instance) || (stop_idx >= max_instance))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_instance);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (instance = 0; instance < max_instance; instance++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_idx_to_gem_translate_table_entry_set(%u %u %u %u %u)\n", bbh_id, instance,
                flow, gem, valid);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_idx_to_gem_translate_table_entry_set(bbh_id, instance, flow, gem, valid);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", instance);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        flow = gtmv(m, 13);
        gem = gtmv(m, 16);
        valid = gtmv(m, 1);

        for (instance = start_idx; instance <= stop_idx; instance++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_idx_to_gem_translate_table_entry_set(%u %u %u %u %u)\n", bbh_id, instance,
                flow, gem, valid);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_idx_to_gem_translate_table_entry_set(bbh_id, instance, flow, gem, valid);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", instance);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (instance = 0; instance < max_instance; instance++)
        {
            if (instance < start_idx || instance > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_idx_to_gem_translate_table_entry_get(bbh_id, instance, &flow, &gem, &valid);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_idx_to_gem_translate_table_entry_get(%u %u %u %u %u)\n", bbh_id, instance,
                flow, gem, valid);

            if (flow != gtmv(m, 13) || gem != gtmv(m, 16) || valid != gtmv(m, 1) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", instance);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of idx_to_gem_translate_table_entry completed. Number of tested entries %u.\n", max_instance);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_gem_trans_tbl_gem_trns_val:
    {
        uint8_t max_index = 128;
        uint8_t index = gtmv(m, 7);
        uint32_t val = gtmv(m, 32);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_gem_trans_tbl_gem_trns_val_set(%u %u %u)\n", bbh_id, index,
                val);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_gem_trans_tbl_gem_trns_val_set(bbh_id, index, val);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        val = gtmv(m, 32);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_gem_trans_tbl_gem_trns_val_set(%u %u %u)\n", bbh_id, index,
                val);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_gem_trans_tbl_gem_trns_val_set(bbh_id, index, val);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_gem_trans_tbl_gem_trns_val_get(bbh_id, index, &val);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_gem_trans_tbl_gem_trns_val_get(%u %u %u)\n", bbh_id, index,
                val);

            if (val != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of gem_trans_tbl_gem_trns_val completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_crdp_ds_cmn_bbh_tx_mac_flow_en_table_gem_en:
    {
        uint16_t max_idx = 2048;
        uint16_t idx = gtmv(m, 11);
        uint32_t enable = gtmv(m, 32);

        if ((start_idx >= max_idx) || (stop_idx >= max_idx))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_idx);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (idx = 0; idx < max_idx; idx++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_mac_flow_en_table_gem_en_set(%u %u %u)\n", bbh_id, idx,
                enable);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_mac_flow_en_table_gem_en_set(bbh_id, idx, enable);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        enable = gtmv(m, 32);

        for (idx = start_idx; idx <= stop_idx; idx++)
        {
            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_mac_flow_en_table_gem_en_set(%u %u %u)\n", bbh_id, idx,
                enable);
            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_mac_flow_en_table_gem_en_set(bbh_id, idx, enable);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (idx = 0; idx < max_idx; idx++)
        {
            if (idx < start_idx || idx > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_crdp_ds_cmn_bbh_tx_mac_flow_en_table_gem_en_get(bbh_id, idx, &enable);

            bdmf_session_print(session, "ag_drv_crdp_ds_cmn_bbh_tx_mac_flow_en_table_gem_en_get(%u %u %u)\n", bbh_id, idx,
                enable);

            if (enable != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", idx);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of mac_flow_en_table_gem_en completed. Number of tested entries %u.\n", max_idx);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    default:
        ag_err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }

    return ag_err;
}
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

#ifdef HAL_DRV_TEST_ENABLE
static int ag_drv_crdp_ds_cmn_bbh_tx_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    int chip_rev_idx = RU_CHIP_REV_IDX_GET();
    uint32_t i;
    uint32_t j;
    uint32_t index1_start = 0;
    uint32_t index1_stop;
    uint32_t index2_start = 0;
    uint32_t index2_stop;
    bdmfmon_cmd_parm_t *cliparm;
    const ru_reg_rec *reg;
    const ru_block_rec *blk;
    const char *enum_string = bdmfmon_enum_parm_stringval(session, &parm[0]);

    if(!enum_string)
        return BDMF_ERR_INTERNAL;

    switch (parm[0].value.unumber)
    {
    case bdmf_address_common_configurations_mactype: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MACTYPE); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_bbcfg_tx: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBCFG_TX); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_sbpmcfg: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_SBPMCFG); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_bbsrcid: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBSRCID); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_ddrcfg_tx: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DDRCFG_TX); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_pdrnrcfg: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_PDRNRCFG); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_txrstcmd: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TXRSTCMD); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_dbgsel: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DBGSEL); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_clk_gate_cntrl: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_CLK_GATE_CNTRL); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_gpr: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GPR); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_general_cfg: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_GENERAL_CFG); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_ecncfg: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ECNCFG); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_ddrfpminibasel: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DDRFPMINIBASEL); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_ddrfpminibaseh: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_DDRFPMINIBASEH); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_bbovrdroute: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBOVRDROUTE); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_bbovrdctrl: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_BBOVRDCTRL); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_tmbasel: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TMBASEL); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_tmbaseh: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TMBASEH); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_reorderfifosize: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_REORDERFIFOSIZE); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_ubuscredits: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_UBUSCREDITS); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_creditinit: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_CREDITINIT); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_absrnrcfg: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ABSRNRCFG); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_epnonucfg: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_EPNONUCFG); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_epn_sts_credit_init: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_EPN_STS_CREDIT_INIT); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_tcontflush: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_TCONTFLUSH); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_mirrorrnrcfg: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MIRRORRNRCFG); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_mirrorcfg: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MIRRORCFG); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_multibbhcfg: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MULTIBBHCFG); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_multibbsrc: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MULTIBBSRC); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_addr_spreader: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_ADDR_SPREADER); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_flowctrcfg: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FLOWCTRCFG); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_fcrnrcfg: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FCRNRCFG); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_fccfg: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_FCCFG); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_common_configurations_minpkt: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, COMMON_CONFIGURATIONS_MINPKT); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_pdack: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PDACK); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_decprophdr: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_DECPROPHDR); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_pdsize: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PDSIZE); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_pdwkuph: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PDWKUPH); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_pdempty: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PDEMPTY); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_pd_byte_th: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PD_BYTE_TH); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_max_pd_th: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_MAX_PD_TH); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_pd_byte_th_en: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_PD_BYTE_TH_EN); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_flowtogemoffset: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FLOWTOGEMOFFSET); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_flowtogemthr: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FLOWTOGEMTHR); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_febase: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FEBASE); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_fesize: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FESIZE); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_fepdbase: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FEPDBASE); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_fepdsize: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FEPDSIZE); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_sgmtwrr: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_SGMTWRR); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_fe_credits: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FE_CREDITS); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_gem_en_init: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_GEM_EN_INIT); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_gem_trns_init: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_GEM_TRNS_INIT); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_fe_credits2: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_FE_CREDITS2); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_otfbytes: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_OTFBYTES); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_otfcmd: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_OTFCMD); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_autootfcredits: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_AUTOOTFCREDITS); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_qprof: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_QPROF); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_checksumq: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_CHECKSUMQ); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_absq: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_ABSQ); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_ctrbase: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_CTRBASE); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_per_port_configurations_mtu: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PER_PORT_CONFIGURATIONS_MTU); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_txsram0pd: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_TXSRAM0PD); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_txsram1pd: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_TXSRAM1PD); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_txddrpd: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_TXDDRPD); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_pddrop: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PDDROP); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_epnlenerr: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_EPNLENERR); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_absptr: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_ABSPTR); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_getnextnull: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_GETNEXTNULL); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_getnextdrop: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_GETNEXTDROP); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_inputfifodrop: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_INPUTFIFODROP); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_sram0pkt: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SRAM0PKT); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_sram1pkt: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SRAM1PKT); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_ddrpkt: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_DDRPKT); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_txsram0byte: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_TXSRAM0BYTE); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_txsram1byte: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_TXSRAM1BYTE); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_txddrbyte: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_TXDDRBYTE); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_swrden: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDEN); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_swrdaddr: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDADDR); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_swrddata: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SWRDDATA); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_unifiedpkt: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_UNIFIEDPKT); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_unifiedbyte: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_UNIFIEDBYTE); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_dbgoutreg: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_DBGOUTREG); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_in_segmentation: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_IN_SEGMENTATION); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_unified_data_credits: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_UNIFIED_DATA_CREDITS); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_unified_pd_credits: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_UNIFIED_PD_CREDITS); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_disflowdroppkt: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_DISFLOWDROPPKT); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_disflowdropbyte: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_DISFLOWDROPBYTE); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_ecnpkt: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_ECNPKT); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_ecnbytes: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_ECNBYTES); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_ecnmarkerr: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_ECNMARKERR); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_ecnlenerr: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_ECNLENERR); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_flush_info: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_FLUSH_INFO); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_flush_info2: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_FLUSH_INFO2); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_pon_flush_info: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PON_FLUSH_INFO); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_pon_flush_info_2: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PON_FLUSH_INFO_2); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_pd_eh_mismatch: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PD_EH_MISMATCH); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_pd_eh_mismatch_data: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PD_EH_MISMATCH_DATA); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_outofrange_errors: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_OUTOFRANGE_ERRORS); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_gemdroppkt: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_GEMDROPPKT); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_gemdropbytes: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_GEMDROPBYTES); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_cmdotfddr: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_CMDOTFDDR); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_bytesotfddr: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_BYTESOTFDDR); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_cmdotfepsram: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_CMDOTFEPSRAM); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_bytesotfepsram: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_BYTESOTFEPSRAM); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_gnext: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_GNEXT); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_pdarray: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PDARRAY); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_curpd: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_CURPD); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_space4req: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SPACE4REQ); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_seginfo: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_SEGINFO); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_ehdatval: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_EHDATVAL); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_ehdat: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_EHDAT); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_rmtpdocc: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RMTPDOCC); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_rmtbytes: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RMTBYTES); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_rmtsn: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RMTSN); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_rmtlbcnt: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RMTLBCNT); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_respspd: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RESPSPD); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_respsdata: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RESPSDATA); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_rnrsmpdcnt: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RNRSMPDCNT); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_rnrsmbytecnt: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RNRSMBYTECNT); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_portdbg: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_PORTDBG); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_respdbg: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_RESPDBG); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_fe_credits: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_FE_CREDITS); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_cmdotfddrpon: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_CMDOTFDDRPON); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_bytesotfddrpon: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_BYTESOTFDDRPON); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_cmdotfepsrampon: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_CMDOTFEPSRAMPON); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_bytesotfepsrampon: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_BYTESOTFEPSRAMPON); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_fe_pointers: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_FE_POINTERS); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_mtudrop: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_MTUDROP); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_mtudropinfo: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_MTUDROPINFO); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_debug_counters_dpherr: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, DEBUG_COUNTERS_DPHERR); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_wakeup_acc_ringack: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGACK); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_wakeup_acc_ringrnrcfg: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGRNRCFG); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_wakeup_acc_ringsize: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGSIZE); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_wakeup_acc_ringwkuph: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGWKUPH); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_wakeup_acc_ringempty: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RINGEMPTY); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_wakeup_acc_ring_max_pd_th: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_RING_MAX_PD_TH); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_wakeup_acc_pd_rd_ptr: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_PD_RD_PTR); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_wakeup_acc_pd_wr_ptr: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, WAKEUP_ACC_PD_WR_PTR); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_idx_to_gem_translate_table_entry: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, IDX_TO_GEM_TRANSLATE_TABLE_ENTRY); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_gem_trans_tbl_gem_trns_val: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, GEM_TRANS_TBL_GEM_TRNS_VAL); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_pon_tmon_counters_t64: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T64); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_pon_tmon_counters_t127: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T127); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_pon_tmon_counters_t255: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T255); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_pon_tmon_counters_t511: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T511); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_pon_tmon_counters_t1023: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T1023); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_pon_tmon_counters_t1518: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T1518); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_pon_tmon_counters_t2047: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T2047); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_pon_tmon_counters_t4095: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T4095); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_pon_tmon_counters_t9216: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T9216); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_pon_tmon_counters_t16383: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_T16383); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_pon_tmon_counters_tshort: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_TSHORT); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_pon_tmon_counters_tbrcst: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_TBRCST); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_pon_tmon_counters_tmcst: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, PON_TMON_COUNTERS_TMCST); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    case bdmf_address_mac_flow_en_table_gem_en: reg = &RU_REG(CRDP_DS_CMN_BBH_TX, MAC_FLOW_EN_TABLE_GEM_EN); blk = &RU_BLK(CRDP_DS_CMN_BBH_TX); break;
    default :
        return BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    if ((cliparm = bdmfmon_cmd_find(session, "index1")))
    {
        index1_start = cliparm->value.unumber;
        index1_stop = index1_start + 1;
    }
    else
        index1_stop = blk->addr_count[chip_rev_idx];
    if ((cliparm = bdmfmon_cmd_find(session, "index2")))
    {
        index2_start = cliparm->value.unumber;
        index2_stop = index2_start + 1;
    }
    else
        index2_stop = reg->ram_count;
    if (index1_stop > blk->addr_count[chip_rev_idx])
    {
        bdmf_session_print(session, "index1 (%u) is out of range (%u).\n", index1_stop, blk->addr_count[chip_rev_idx]);
        return BDMF_ERR_RANGE;
    }
    if (index2_stop > (reg->ram_count))
    {
        bdmf_session_print(session, "index2 (%u) is out of range (%u).\n", index2_stop, reg->ram_count);
        return BDMF_ERR_RANGE;
    }
    if (reg->ram_count)
        for (i = index1_start; i < index1_stop; i++)
        {
            bdmf_session_print(session, "index1 = %u\n", i);
            for (j = index2_start; j < index2_stop; j++)
                bdmf_session_print(session, TAB "(%5u) 0x%08X\n", j, ((blk->addr[chip_rev_idx][i] + reg->addr[chip_rev_idx]) + j));
        }
    else
        for (i = index1_start; i < index1_stop; i++)
            bdmf_session_print(session, "(%3u) 0x%08X\n", i, blk->addr[chip_rev_idx][i]+reg->addr[chip_rev_idx]);
    return 0;
}
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

bdmfmon_handle_t ag_drv_crdp_ds_cmn_bbh_tx_cli_init(bdmfmon_handle_t root_dir)
{
    bdmfmon_handle_t dir;

    dir = bdmfmon_dir_add(root_dir, "crdp_ds_cmn_bbh_tx", "crdp_ds_cmn_bbh_tx", NULL);
    BUG_ON(dir == NULL);

    {
        static bdmfmon_cmd_parm_t set_mac_type[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("zero", "zero", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("type", "type", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_bbcfg_tx[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("sbpmsrc", "sbpmsrc", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fpmsrc", "fpmsrc", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_sbpmcfg[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("freenocntxt", "freenocntxt", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("mc_type_3", "mc_type_3", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("mc_type_2", "mc_type_2", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("second_bn_dis", "second_bn_dis", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("bufsize", "bufsize", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("enrrspread", "enrrspread", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("maxgn", "maxgn", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("listfreetimer", "listfreetimer", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("listfreethr", "listfreethr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("smid", "smid", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_bbsrcid[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("bbsrcid", "bbsrcid", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("byp", "byp", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_ddrcfg_tx[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("bufsize0", "bufsize0", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("bufsize1", "bufsize1", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("hnsize", "hnsize", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_pdrnrcfg[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("pd_rnr_cfg_index", "pd_rnr_cfg_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("wkpaddr", "wkpaddr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("task", "task", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("bbsrcid", "bbsrcid", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_txrstcmd[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("cntxtrst", "cntxtrst", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("pdfiforst", "pdfiforst", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("bpmfiforst", "bpmfiforst", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("sbpmfiforst", "sbpmfiforst", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ddrfiforst", "ddrfiforst", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("sramfiforst", "sramfiforst", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("skbptrrst", "skbptrrst", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("gnxtfiforst", "gnxtfiforst", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fbnfiforst", "fbnfiforst", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("port", "port", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_dbgsel[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("dbgsel", "dbgsel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_clk_gate_cntrl[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("bypass_clk_gate", "bypass_clk_gate", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("timer_val", "timer_val", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("keep_alive_en", "keep_alive_en", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("keep_alive_intrvl", "keep_alive_intrvl", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("keep_alive_cyc", "keep_alive_cyc", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_gpr[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("gpr", "gpr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_general_cfg[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("discopycrdt", "discopycrdt", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ecnrmrk", "ecnrmrk", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("cntraddcrc", "cntraddcrc", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("crcforward", "crcforward", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("multi_tcont", "multi_tcont", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("distargetperport", "distargetperport", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("discrdtchk", "discrdtchk", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("takedflt", "takedflt", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("disfecrdtchk", "disfecrdtchk", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("disallocarb", "disallocarb", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("usefepdonly", "usefepdonly", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("consider_most_waited", "consider_most_waited", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("diseherr", "diseherr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("passmtu", "passmtu", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("cntpertcnt", "cntpertcnt", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_ecncfg[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ecnbyteipv4", "ecnbyteipv4", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ecnbitipv4", "ecnbitipv4", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ecnbyteipv6", "ecnbyteipv6", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ecnbitipv6", "ecnbitipv6", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("chksumbyteipv4", "chksumbyteipv4", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("assignedqcnt", "assignedqcnt", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_ddrfpminibasel[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ddr_fpmini_basel_index", "ddr_fpmini_basel_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ddrfpminibase", "ddrfpminibase", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_ddrfpminibaseh[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ddr_fpmini_baseh_index", "ddr_fpmini_baseh_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ddrfpminibase", "ddrfpminibase", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_bbovrdroute[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("route", "route", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_bbovrdctrl[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("dest", "dest", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("en", "en", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_tmbasel[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("tm_basel_index", "tm_basel_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ddrtmbase", "ddrtmbase", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_tmbaseh[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("tm_baseh_index", "tm_baseh_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ddrtmbase", "ddrtmbase", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_reorderfifosize[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("size", "size", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_ubuscredits[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("credits", "credits", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_creditinit[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("init", "init", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_absrnrcfg[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("wkpaddr", "wkpaddr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("task", "task", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("bbsrcid", "bbsrcid", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ptrrst", "ptrrst", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_epnonucfg[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("numofllids", "numofllids", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("acdcrc", "acdcrc", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("stscreitsinitval", "stscreitsinitval", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_epn_sts_credit_init[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("init", "init", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_tcontflush[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("flushq", "flushq", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("flushvalid", "flushvalid", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_mirrorrnrcfg[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("wkpaddr", "wkpaddr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("task", "task", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("bbsrcid", "bbsrcid", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_mirrorcfg[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("wkpgran", "wkpgran", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ptrrst", "ptrrst", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("enable", "enable", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("timer", "timer", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_multibbhcfg[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("sninitval", "sninitval", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("sninit", "sninit", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("lbctrrst", "lbctrrst", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("mode", "mode", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_multibbsrc[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("idx", "idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("bbsrcid", "bbsrcid", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_addr_spreader[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("num_active_dram", "num_active_dram", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("en_ddr", "en_ddr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("en_epsr", "en_epsr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("simple_spread", "simple_spread", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("active_dram_0", "active_dram_0", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("active_dram_1", "active_dram_1", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("block_spread_zone_en", "block_spread_zone_en", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("block_spread_zone", "block_spread_zone", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("spare", "spare", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_flowctrcfg[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("numports", "numports", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("numctrs", "numctrs", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("macflowcnten", "macflowcnten", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ctridxcnten", "ctridxcnten", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_fcrnrcfg[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fc_rnr_cfg_index", "fc_rnr_cfg_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("wkpaddr", "wkpaddr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("task", "task", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("bbsrcid", "bbsrcid", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_fccfg[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fc_stblfilter", "fc_stblfilter", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fc_en", "fc_en", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_common_configurations_minpkt[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("min", "min", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_pdack[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("q", "q", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_decprophdr[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("dph", "dph", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_pdsize[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fifosize", "fifosize", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_pdwkuph[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("wkupthresh", "wkupthresh", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_pdempty[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("empty", "empty", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_pd_byte_th[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("bytelimit", "bytelimit", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_max_pd_th[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("pdlimit", "pdlimit", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_pd_byte_th_en[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("pdbytelimiten", "pdbytelimiten", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("pdmaxlimiten", "pdmaxlimiten", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("disfesf", "disfesf", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_flowtogemoffset[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("offset0", "offset0", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("offset1", "offset1", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_flowtogemthr[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("thr", "thr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_febase[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("per_port_fe_base_index", "per_port_fe_base_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fifobase0", "fifobase0", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_fesize[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("per_port_fe_size_index", "per_port_fe_size_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fifosize", "fifosize", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_fepdbase[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("per_port_fe_pd_base_index", "per_port_fe_pd_base_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fifobase0", "fifobase0", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_fepdsize[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("per_port_fe_pd_size_index", "per_port_fe_pd_size_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fifosize0", "fifosize0", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_sgmtwrr[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("per_port_q_profile_index", "per_port_q_profile_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("w0", "w0", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_fe_credits[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("init", "init", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("min_pd", "min_pd", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("min_data", "min_data", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_gem_en_init[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("init", "init", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_gem_trns_init[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("init", "init", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_fe_credits2[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("init", "init", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_otfbytes[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ddr", "ddr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("psram0", "psram0", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("psram1", "psram1", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_otfcmd[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ddr", "ddr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("psram0", "psram0", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("psram1", "psram1", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_autootfcredits[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("numports", "numports", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_qprof[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("q0", "q0", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("q1", "q1", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("q2", "q2", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("q3", "q3", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("q4", "q4", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("q5", "q5", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("q6", "q6", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("q7", "q7", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_checksumq[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("q", "q", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_absq[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("q", "q", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_ctrbase[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("base", "base", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_per_port_configurations_mtu[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("mtu", "mtu", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_debug_counters_swrden[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("pdsel", "pdsel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("pdvsel", "pdvsel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("pdemptysel", "pdemptysel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("pdfullsel", "pdfullsel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("pdbemptysel", "pdbemptysel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("pdffwkpsel", "pdffwkpsel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fbn_0_sel", "fbn_0_sel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fbnv_0_sel", "fbnv_0_sel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fbnempty_0_sel", "fbnempty_0_sel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fbnfull_0_sel", "fbnfull_0_sel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("getnext_0_sel", "getnext_0_sel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("getnextv_0_sel", "getnextv_0_sel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("getnextempty_0_sel", "getnextempty_0_sel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("getnextfull_0_sel", "getnextfull_0_sel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fpm_0_sel", "fpm_0_sel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("sbpm_0_sel", "sbpm_0_sel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fbnv_1_sel", "fbnv_1_sel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fbnempty_1_sel", "fbnempty_1_sel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fbnfull_1_sel", "fbnfull_1_sel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("getnext_1_sel", "getnext_1_sel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("getnextv_1_sel", "getnextv_1_sel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("getnextempty_1_sel", "getnextempty_1_sel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("getnextfull_1_sel", "getnextfull_1_sel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fpm_1_sel", "fpm_1_sel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("sbpm_1_sel", "sbpm_1_sel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fbn_1_sel", "fbn_1_sel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_debug_counters_swrdaddr[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rdaddr", "rdaddr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_wakeup_acc_ringack[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("q", "q", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_wakeup_acc_ringrnrcfg[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("wkpaddr", "wkpaddr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("task", "task", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("bbsrcid", "bbsrcid", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_wakeup_acc_ringsize[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fifosize", "fifosize", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_wakeup_acc_ringwkuph[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("wkupthresh", "wkupthresh", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_wakeup_acc_ringempty[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("empty", "empty", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_wakeup_acc_ring_max_pd_th[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("pdlimit", "pdlimit", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_wakeup_acc_pd_rd_ptr[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rdptr", "rdptr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_wakeup_acc_pd_wr_ptr[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("wrptr", "wrptr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_idx_to_gem_translate_table_entry[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("instance", "instance", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("gem_translate_table", "gem_translate_table", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("flow", "flow", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("gem", "gem", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("valid", "valid", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_gem_trans_tbl_gem_trns_val[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("val", "val", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_mac_flow_en_table_gem_en[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("idx", "idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("enable", "enable", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[155];
        uint32_t selector_idx = 0;
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "mac_type", .val = cli_crdp_ds_cmn_bbh_tx_mac_type, .parms = set_mac_type };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_bbcfg_tx", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_bbcfg_tx, .parms = set_common_configurations_bbcfg_tx };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_sbpmcfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_sbpmcfg, .parms = set_common_configurations_sbpmcfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_bbsrcid", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_bbsrcid, .parms = set_common_configurations_bbsrcid };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_ddrcfg_tx", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_ddrcfg_tx, .parms = set_common_configurations_ddrcfg_tx };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_pdrnrcfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_pdrnrcfg, .parms = set_common_configurations_pdrnrcfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_txrstcmd", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_txrstcmd, .parms = set_common_configurations_txrstcmd };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_dbgsel", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_dbgsel, .parms = set_common_configurations_dbgsel };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_clk_gate_cntrl", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_clk_gate_cntrl, .parms = set_common_configurations_clk_gate_cntrl };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_gpr", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_gpr, .parms = set_common_configurations_gpr };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_general_cfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_general_cfg, .parms = set_common_configurations_general_cfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_ecncfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_ecncfg, .parms = set_common_configurations_ecncfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_ddrfpminibasel", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibasel, .parms = set_common_configurations_ddrfpminibasel };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_ddrfpminibaseh", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibaseh, .parms = set_common_configurations_ddrfpminibaseh };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_bbovrdroute", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdroute, .parms = set_common_configurations_bbovrdroute };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_bbovrdctrl", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdctrl, .parms = set_common_configurations_bbovrdctrl };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_tmbasel", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_tmbasel, .parms = set_common_configurations_tmbasel };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_tmbaseh", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_tmbaseh, .parms = set_common_configurations_tmbaseh };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_reorderfifosize", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_reorderfifosize, .parms = set_common_configurations_reorderfifosize };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_ubuscredits", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_ubuscredits, .parms = set_common_configurations_ubuscredits };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_creditinit", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_creditinit, .parms = set_common_configurations_creditinit };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_absrnrcfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_absrnrcfg, .parms = set_common_configurations_absrnrcfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_epnonucfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_epnonucfg, .parms = set_common_configurations_epnonucfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_epn_sts_credit_init", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_epn_sts_credit_init, .parms = set_common_configurations_epn_sts_credit_init };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_tcontflush", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_tcontflush, .parms = set_common_configurations_tcontflush };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_mirrorrnrcfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_mirrorrnrcfg, .parms = set_common_configurations_mirrorrnrcfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_mirrorcfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_mirrorcfg, .parms = set_common_configurations_mirrorcfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_multibbhcfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_multibbhcfg, .parms = set_common_configurations_multibbhcfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_multibbsrc", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_multibbsrc, .parms = set_common_configurations_multibbsrc };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_addr_spreader", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_addr_spreader, .parms = set_common_configurations_addr_spreader };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_flowctrcfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_flowctrcfg, .parms = set_common_configurations_flowctrcfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_fcrnrcfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_fcrnrcfg, .parms = set_common_configurations_fcrnrcfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_fccfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_fccfg, .parms = set_common_configurations_fccfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_minpkt", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_minpkt, .parms = set_common_configurations_minpkt };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_pdack", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdack, .parms = set_per_port_configurations_pdack };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_decprophdr", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_decprophdr, .parms = set_per_port_configurations_decprophdr };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_pdsize", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdsize, .parms = set_per_port_configurations_pdsize };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_pdwkuph", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdwkuph, .parms = set_per_port_configurations_pdwkuph };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_pdempty", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdempty, .parms = set_per_port_configurations_pdempty };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_pd_byte_th", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th, .parms = set_per_port_configurations_pd_byte_th };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_max_pd_th", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_max_pd_th, .parms = set_per_port_configurations_max_pd_th };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_pd_byte_th_en", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_en, .parms = set_per_port_configurations_pd_byte_th_en };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_flowtogemoffset", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemoffset, .parms = set_per_port_configurations_flowtogemoffset };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_flowtogemthr", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemthr, .parms = set_per_port_configurations_flowtogemthr };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_febase", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_febase, .parms = set_per_port_configurations_febase };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_fesize", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fesize, .parms = set_per_port_configurations_fesize };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_fepdbase", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdbase, .parms = set_per_port_configurations_fepdbase };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_fepdsize", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdsize, .parms = set_per_port_configurations_fepdsize };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_sgmtwrr", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_sgmtwrr, .parms = set_per_port_configurations_sgmtwrr };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_fe_credits", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits, .parms = set_per_port_configurations_fe_credits };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_gem_en_init", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_en_init, .parms = set_per_port_configurations_gem_en_init };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_gem_trns_init", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_trns_init, .parms = set_per_port_configurations_gem_trns_init };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_fe_credits2", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits2, .parms = set_per_port_configurations_fe_credits2 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_otfbytes", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_otfbytes, .parms = set_per_port_configurations_otfbytes };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_otfcmd", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_otfcmd, .parms = set_per_port_configurations_otfcmd };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_autootfcredits", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_autootfcredits, .parms = set_per_port_configurations_autootfcredits };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_qprof", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_qprof, .parms = set_per_port_configurations_qprof };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_checksumq", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_checksumq, .parms = set_per_port_configurations_checksumq };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_absq", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_absq, .parms = set_per_port_configurations_absq };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_ctrbase", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_ctrbase, .parms = set_per_port_configurations_ctrbase };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_mtu", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_mtu, .parms = set_per_port_configurations_mtu };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_swrden", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_swrden, .parms = set_debug_counters_swrden };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_swrdaddr", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_swrdaddr, .parms = set_debug_counters_swrdaddr };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "wakeup_acc_ringack", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringack, .parms = set_wakeup_acc_ringack };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "wakeup_acc_ringrnrcfg", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringrnrcfg, .parms = set_wakeup_acc_ringrnrcfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "wakeup_acc_ringsize", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringsize, .parms = set_wakeup_acc_ringsize };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "wakeup_acc_ringwkuph", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringwkuph, .parms = set_wakeup_acc_ringwkuph };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "wakeup_acc_ringempty", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringempty, .parms = set_wakeup_acc_ringempty };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "wakeup_acc_ring_max_pd_th", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ring_max_pd_th, .parms = set_wakeup_acc_ring_max_pd_th };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "wakeup_acc_pd_rd_ptr", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_rd_ptr, .parms = set_wakeup_acc_pd_rd_ptr };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "wakeup_acc_pd_wr_ptr", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_wr_ptr, .parms = set_wakeup_acc_pd_wr_ptr };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "idx_to_gem_translate_table_entry", .val = cli_crdp_ds_cmn_bbh_tx_idx_to_gem_translate_table_entry, .parms = set_idx_to_gem_translate_table_entry };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "gem_trans_tbl_gem_trns_val", .val = cli_crdp_ds_cmn_bbh_tx_gem_trans_tbl_gem_trns_val, .parms = set_gem_trans_tbl_gem_trns_val };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "mac_flow_en_table_gem_en", .val = cli_crdp_ds_cmn_bbh_tx_mac_flow_en_table_gem_en, .parms = set_mac_flow_en_table_gem_en };
        selector_table[selector_idx] = (bdmfmon_enum_val_t) BDMFMON_ENUM_LAST;
        BDMFMON_MAKE_CMD(dir, "set", "set", ag_drv_crdp_ds_cmn_bbh_tx_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t get_default[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_mac_type[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("zero", "zero", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_common_configurations_pdrnrcfg[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("pd_rnr_cfg_index", "pd_rnr_cfg_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_common_configurations_ddrfpminibasel[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ddr_fpmini_basel_index", "ddr_fpmini_basel_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_common_configurations_ddrfpminibaseh[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ddr_fpmini_baseh_index", "ddr_fpmini_baseh_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_common_configurations_tmbasel[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("tm_basel_index", "tm_basel_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_common_configurations_tmbaseh[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("tm_baseh_index", "tm_baseh_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_common_configurations_reorderfifosize[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_common_configurations_ubuscredits[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_common_configurations_mirrorrnrcfg[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_common_configurations_mirrorcfg[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_common_configurations_multibbsrc[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("idx", "idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_common_configurations_fcrnrcfg[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("fc_rnr_cfg_index", "fc_rnr_cfg_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_per_port_configurations_pdack[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_per_port_configurations_pdsize[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_per_port_configurations_pdwkuph[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_per_port_configurations_pdempty[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_per_port_configurations_pd_byte_th[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_per_port_configurations_max_pd_th[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_per_port_configurations_flowtogemoffset[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_per_port_configurations_flowtogemthr[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_per_port_configurations_febase[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("per_port_fe_base_index", "per_port_fe_base_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_per_port_configurations_fesize[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("per_port_fe_size_index", "per_port_fe_size_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_per_port_configurations_fepdbase[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("per_port_fe_pd_base_index", "per_port_fe_pd_base_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_per_port_configurations_fepdsize[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("per_port_fe_pd_size_index", "per_port_fe_pd_size_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_per_port_configurations_sgmtwrr[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("per_port_q_profile_index", "per_port_q_profile_index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_per_port_configurations_otfbytes[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_per_port_configurations_otfcmd[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_per_port_configurations_qprof[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_per_port_configurations_ctrbase[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_per_port_configurations_mtu[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_unifiedpkt[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("debug_unified_pkt_ctr_idx", "debug_unified_pkt_ctr_idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_unifiedbyte[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("debug_unified_byte_ctr_idx", "debug_unified_byte_ctr_idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_dbgoutreg[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("zero", "zero", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_unified_data_credits[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("bbh_tx_debug_counters_unified_data_credits_byte_ctr_idx", "bbh_tx_debug_counters_unified_data_credits_byte_ctr_idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_unified_pd_credits[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("bbh_tx_debug_counters_unified_pd_credits_byte_ctr_idx", "bbh_tx_debug_counters_unified_pd_credits_byte_ctr_idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_gemdroppkt[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_gemdropbytes[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_cmdotfddr[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_bytesotfddr[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_cmdotfepsram[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_bytesotfepsram[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_gnext[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_pdarray[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_curpd[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_ehdat[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_rmtsn[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_rmtlbcnt[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_respspd[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_respsdata[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_rnrsmpdcnt[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_rnrsmbytecnt[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_portdbg[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_respdbg[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_fe_credits[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_cmdotfddrpon[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_bytesotfddrpon[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_cmdotfepsrampon[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_bytesotfepsrampon[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_fe_pointers[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_mtudrop[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_mtudropinfo[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_debug_counters_dpherr[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_wakeup_acc_ringsize[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_wakeup_acc_ringwkuph[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_wakeup_acc_ringempty[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_wakeup_acc_ring_max_pd_th[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_wakeup_acc_pd_rd_ptr[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_wakeup_acc_pd_wr_ptr[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_idx_to_gem_translate_table_entry[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("instance", "instance", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("gem_translate_table", "gem_translate_table", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_gem_trans_tbl_gem_trns_val[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_pon_tmon_counters_t64[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_pon_tmon_counters_t127[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_pon_tmon_counters_t255[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_pon_tmon_counters_t511[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_pon_tmon_counters_t1023[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_pon_tmon_counters_t1518[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_pon_tmon_counters_t2047[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_pon_tmon_counters_t4095[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_pon_tmon_counters_t9216[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_pon_tmon_counters_t16383[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_pon_tmon_counters_tshort[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_pon_tmon_counters_tbrcst[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_pon_tmon_counters_tmcst[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_mac_flow_en_table_gem_en[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("idx", "idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[155];
        uint32_t selector_idx = 0;
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "mac_type", .val = cli_crdp_ds_cmn_bbh_tx_mac_type, .parms = get_mac_type };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_ddrbyte", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_ddrbyte, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_bbcfg_tx", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_bbcfg_tx, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_sbpmcfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_sbpmcfg, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_bbsrcid", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_bbsrcid, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_ddrcfg_tx", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_ddrcfg_tx, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_pdrnrcfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_pdrnrcfg, .parms = get_common_configurations_pdrnrcfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_txrstcmd", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_txrstcmd, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_dbgsel", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_dbgsel, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_clk_gate_cntrl", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_clk_gate_cntrl, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_gpr", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_gpr, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_general_cfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_general_cfg, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_ecncfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_ecncfg, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_ddrfpminibasel", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibasel, .parms = get_common_configurations_ddrfpminibasel };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_ddrfpminibaseh", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibaseh, .parms = get_common_configurations_ddrfpminibaseh };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_bbovrdroute", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdroute, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_bbovrdctrl", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_bbovrdctrl, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_tmbasel", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_tmbasel, .parms = get_common_configurations_tmbasel };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_tmbaseh", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_tmbaseh, .parms = get_common_configurations_tmbaseh };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_reorderfifosize", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_reorderfifosize, .parms = get_common_configurations_reorderfifosize };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_ubuscredits", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_ubuscredits, .parms = get_common_configurations_ubuscredits };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_creditinit", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_creditinit, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_absrnrcfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_absrnrcfg, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_epnonucfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_epnonucfg, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_epn_sts_credit_init", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_epn_sts_credit_init, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_tcontflush", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_tcontflush, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_mirrorrnrcfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_mirrorrnrcfg, .parms = get_common_configurations_mirrorrnrcfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_mirrorcfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_mirrorcfg, .parms = get_common_configurations_mirrorcfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_multibbhcfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_multibbhcfg, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_multibbsrc", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_multibbsrc, .parms = get_common_configurations_multibbsrc };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_addr_spreader", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_addr_spreader, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_flowctrcfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_flowctrcfg, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_fcrnrcfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_fcrnrcfg, .parms = get_common_configurations_fcrnrcfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_fccfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_fccfg, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "common_configurations_minpkt", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_minpkt, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_pdack", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdack, .parms = get_per_port_configurations_pdack };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_decprophdr", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_decprophdr, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_pdsize", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdsize, .parms = get_per_port_configurations_pdsize };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_pdwkuph", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdwkuph, .parms = get_per_port_configurations_pdwkuph };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_pdempty", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdempty, .parms = get_per_port_configurations_pdempty };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_pd_byte_th", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th, .parms = get_per_port_configurations_pd_byte_th };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_max_pd_th", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_max_pd_th, .parms = get_per_port_configurations_max_pd_th };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_pd_byte_th_en", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_en, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_flowtogemoffset", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemoffset, .parms = get_per_port_configurations_flowtogemoffset };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_flowtogemthr", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemthr, .parms = get_per_port_configurations_flowtogemthr };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_febase", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_febase, .parms = get_per_port_configurations_febase };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_fesize", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fesize, .parms = get_per_port_configurations_fesize };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_fepdbase", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdbase, .parms = get_per_port_configurations_fepdbase };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_fepdsize", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdsize, .parms = get_per_port_configurations_fepdsize };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_sgmtwrr", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_sgmtwrr, .parms = get_per_port_configurations_sgmtwrr };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_fe_credits", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_gem_en_init", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_en_init, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_gem_trns_init", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_gem_trns_init, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_fe_credits2", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits2, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_otfbytes", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_otfbytes, .parms = get_per_port_configurations_otfbytes };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_otfcmd", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_otfcmd, .parms = get_per_port_configurations_otfcmd };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_autootfcredits", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_autootfcredits, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_qprof", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_qprof, .parms = get_per_port_configurations_qprof };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_checksumq", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_checksumq, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_absq", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_absq, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_ctrbase", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_ctrbase, .parms = get_per_port_configurations_ctrbase };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "per_port_configurations_mtu", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_mtu, .parms = get_per_port_configurations_mtu };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_txsram0pd", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_txsram0pd, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_txsram1pd", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_txsram1pd, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_txddrpd", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_txddrpd, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_pddrop", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_pddrop, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_epnlenerr", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_epnlenerr, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_absptr", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_absptr, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_getnextnull", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_getnextnull, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_getnextdrop", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_getnextdrop, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_inputfifodrop", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_inputfifodrop, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_sram0pkt", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_sram0pkt, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_sram1pkt", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_sram1pkt, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_ddrpkt", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_ddrpkt, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_txsram0byte", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_txsram0byte, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_txsram1byte", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_txsram1byte, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_swrden", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_swrden, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_swrdaddr", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_swrdaddr, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_swrddata", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_swrddata, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_unifiedpkt", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_unifiedpkt, .parms = get_debug_counters_unifiedpkt };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_unifiedbyte", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_unifiedbyte, .parms = get_debug_counters_unifiedbyte };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_dbgoutreg", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_dbgoutreg, .parms = get_debug_counters_dbgoutreg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_in_segmentation", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_in_segmentation, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_unified_data_credits", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_unified_data_credits, .parms = get_debug_counters_unified_data_credits };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_unified_pd_credits", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_unified_pd_credits, .parms = get_debug_counters_unified_pd_credits };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_disflowdroppkt", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_disflowdroppkt, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_disflowdropbyte", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_disflowdropbyte, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_ecnpkt", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_ecnpkt, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_ecnbytes", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_ecnbytes, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_ecnmarkerr", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_ecnmarkerr, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_ecnlenerr", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_ecnlenerr, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_flush_info", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_flush_info, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_flush_info2", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_flush_info2, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_pon_flush_info", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_pon_flush_info, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_pon_flush_info_2", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_pon_flush_info_2, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_pd_eh_mismatch", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_pd_eh_mismatch, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_pd_eh_mismatch_data", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_pd_eh_mismatch_data, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_outofrange_errors", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_outofrange_errors, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_gemdroppkt", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_gemdroppkt, .parms = get_debug_counters_gemdroppkt };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_gemdropbytes", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_gemdropbytes, .parms = get_debug_counters_gemdropbytes };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_cmdotfddr", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfddr, .parms = get_debug_counters_cmdotfddr };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_bytesotfddr", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfddr, .parms = get_debug_counters_bytesotfddr };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_cmdotfepsram", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfepsram, .parms = get_debug_counters_cmdotfepsram };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_bytesotfepsram", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfepsram, .parms = get_debug_counters_bytesotfepsram };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_gnext", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_gnext, .parms = get_debug_counters_gnext };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_pdarray", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_pdarray, .parms = get_debug_counters_pdarray };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_curpd", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_curpd, .parms = get_debug_counters_curpd };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_space4req", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_space4req, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_seginfo", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_seginfo, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_ehdatval", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_ehdatval, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_ehdat", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_ehdat, .parms = get_debug_counters_ehdat };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_rmtpdocc", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_rmtpdocc, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_rmtbytes", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_rmtbytes, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_rmtsn", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_rmtsn, .parms = get_debug_counters_rmtsn };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_rmtlbcnt", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_rmtlbcnt, .parms = get_debug_counters_rmtlbcnt };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_respspd", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_respspd, .parms = get_debug_counters_respspd };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_respsdata", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_respsdata, .parms = get_debug_counters_respsdata };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_rnrsmpdcnt", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_rnrsmpdcnt, .parms = get_debug_counters_rnrsmpdcnt };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_rnrsmbytecnt", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_rnrsmbytecnt, .parms = get_debug_counters_rnrsmbytecnt };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_portdbg", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_portdbg, .parms = get_debug_counters_portdbg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_respdbg", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_respdbg, .parms = get_debug_counters_respdbg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_fe_credits", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_fe_credits, .parms = get_debug_counters_fe_credits };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_cmdotfddrpon", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfddrpon, .parms = get_debug_counters_cmdotfddrpon };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_bytesotfddrpon", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfddrpon, .parms = get_debug_counters_bytesotfddrpon };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_cmdotfepsrampon", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_cmdotfepsrampon, .parms = get_debug_counters_cmdotfepsrampon };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_bytesotfepsrampon", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_bytesotfepsrampon, .parms = get_debug_counters_bytesotfepsrampon };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_fe_pointers", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_fe_pointers, .parms = get_debug_counters_fe_pointers };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_mtudrop", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_mtudrop, .parms = get_debug_counters_mtudrop };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_mtudropinfo", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_mtudropinfo, .parms = get_debug_counters_mtudropinfo };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "debug_counters_dpherr", .val = cli_crdp_ds_cmn_bbh_tx_debug_counters_dpherr, .parms = get_debug_counters_dpherr };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "wakeup_acc_ringack", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringack, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "wakeup_acc_ringrnrcfg", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringrnrcfg, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "wakeup_acc_ringsize", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringsize, .parms = get_wakeup_acc_ringsize };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "wakeup_acc_ringwkuph", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringwkuph, .parms = get_wakeup_acc_ringwkuph };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "wakeup_acc_ringempty", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringempty, .parms = get_wakeup_acc_ringempty };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "wakeup_acc_ring_max_pd_th", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ring_max_pd_th, .parms = get_wakeup_acc_ring_max_pd_th };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "wakeup_acc_pd_rd_ptr", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_rd_ptr, .parms = get_wakeup_acc_pd_rd_ptr };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "wakeup_acc_pd_wr_ptr", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_wr_ptr, .parms = get_wakeup_acc_pd_wr_ptr };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "idx_to_gem_translate_table_entry", .val = cli_crdp_ds_cmn_bbh_tx_idx_to_gem_translate_table_entry, .parms = get_idx_to_gem_translate_table_entry };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "gem_trans_tbl_gem_trns_val", .val = cli_crdp_ds_cmn_bbh_tx_gem_trans_tbl_gem_trns_val, .parms = get_gem_trans_tbl_gem_trns_val };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "pon_tmon_counters_t64", .val = cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t64, .parms = get_pon_tmon_counters_t64 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "pon_tmon_counters_t127", .val = cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t127, .parms = get_pon_tmon_counters_t127 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "pon_tmon_counters_t255", .val = cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t255, .parms = get_pon_tmon_counters_t255 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "pon_tmon_counters_t511", .val = cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t511, .parms = get_pon_tmon_counters_t511 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "pon_tmon_counters_t1023", .val = cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t1023, .parms = get_pon_tmon_counters_t1023 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "pon_tmon_counters_t1518", .val = cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t1518, .parms = get_pon_tmon_counters_t1518 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "pon_tmon_counters_t2047", .val = cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t2047, .parms = get_pon_tmon_counters_t2047 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "pon_tmon_counters_t4095", .val = cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t4095, .parms = get_pon_tmon_counters_t4095 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "pon_tmon_counters_t9216", .val = cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t9216, .parms = get_pon_tmon_counters_t9216 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "pon_tmon_counters_t16383", .val = cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_t16383, .parms = get_pon_tmon_counters_t16383 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "pon_tmon_counters_tshort", .val = cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_tshort, .parms = get_pon_tmon_counters_tshort };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "pon_tmon_counters_tbrcst", .val = cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_tbrcst, .parms = get_pon_tmon_counters_tbrcst };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "pon_tmon_counters_tmcst", .val = cli_crdp_ds_cmn_bbh_tx_pon_tmon_counters_tmcst, .parms = get_pon_tmon_counters_tmcst };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "mac_flow_en_table_gem_en", .val = cli_crdp_ds_cmn_bbh_tx_mac_flow_en_table_gem_en, .parms = get_mac_flow_en_table_gem_en };
        selector_table[selector_idx] = (bdmfmon_enum_val_t) BDMFMON_ENUM_LAST;
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_crdp_ds_cmn_bbh_tx_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
#ifdef HAL_DRV_TEST_ENABLE
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name = "low", .val = ag_drv_cli_test_method_low },
            { .name = "mid", .val = ag_drv_cli_test_method_mid },
            { .name = "high", .val = ag_drv_cli_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_PARM(dir, "test", "test", ag_drv_crdp_ds_cmn_bbh_tx_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0)            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0));
    }
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

#ifdef HAL_DRV_TEST_ENABLE
    {
        static bdmfmon_cmd_parm_t ext_test_default[] = {
            BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name = "mac_type", .val = cli_crdp_ds_cmn_bbh_tx_mac_type, .parms = ext_test_default},
            { .name = "common_configurations_pdrnrcfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_pdrnrcfg, .parms = ext_test_default},
            { .name = "common_configurations_ddrfpminibasel", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibasel, .parms = ext_test_default},
            { .name = "common_configurations_ddrfpminibaseh", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_ddrfpminibaseh, .parms = ext_test_default},
            { .name = "common_configurations_tmbasel", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_tmbasel, .parms = ext_test_default},
            { .name = "common_configurations_tmbaseh", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_tmbaseh, .parms = ext_test_default},
            { .name = "common_configurations_reorderfifosize", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_reorderfifosize, .parms = ext_test_default},
            { .name = "common_configurations_ubuscredits", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_ubuscredits, .parms = ext_test_default},
            { .name = "common_configurations_mirrorrnrcfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_mirrorrnrcfg, .parms = ext_test_default},
            { .name = "common_configurations_mirrorcfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_mirrorcfg, .parms = ext_test_default},
            { .name = "common_configurations_multibbsrc", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_multibbsrc, .parms = ext_test_default},
            { .name = "common_configurations_fcrnrcfg", .val = cli_crdp_ds_cmn_bbh_tx_common_configurations_fcrnrcfg, .parms = ext_test_default},
            { .name = "per_port_configurations_pdack", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdack, .parms = ext_test_default},
            { .name = "per_port_configurations_pdsize", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdsize, .parms = ext_test_default},
            { .name = "per_port_configurations_pdwkuph", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdwkuph, .parms = ext_test_default},
            { .name = "per_port_configurations_pdempty", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pdempty, .parms = ext_test_default},
            { .name = "per_port_configurations_pd_byte_th", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th, .parms = ext_test_default},
            { .name = "per_port_configurations_max_pd_th", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_max_pd_th, .parms = ext_test_default},
            { .name = "per_port_configurations_flowtogemoffset", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemoffset, .parms = ext_test_default},
            { .name = "per_port_configurations_flowtogemthr", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_flowtogemthr, .parms = ext_test_default},
            { .name = "per_port_configurations_febase", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_febase, .parms = ext_test_default},
            { .name = "per_port_configurations_fesize", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fesize, .parms = ext_test_default},
            { .name = "per_port_configurations_fepdbase", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdbase, .parms = ext_test_default},
            { .name = "per_port_configurations_fepdsize", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_fepdsize, .parms = ext_test_default},
            { .name = "per_port_configurations_sgmtwrr", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_sgmtwrr, .parms = ext_test_default},
            { .name = "per_port_configurations_otfbytes", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_otfbytes, .parms = ext_test_default},
            { .name = "per_port_configurations_otfcmd", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_otfcmd, .parms = ext_test_default},
            { .name = "per_port_configurations_qprof", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_qprof, .parms = ext_test_default},
            { .name = "per_port_configurations_ctrbase", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_ctrbase, .parms = ext_test_default},
            { .name = "per_port_configurations_mtu", .val = cli_crdp_ds_cmn_bbh_tx_per_port_configurations_mtu, .parms = ext_test_default},
            { .name = "wakeup_acc_ringsize", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringsize, .parms = ext_test_default},
            { .name = "wakeup_acc_ringwkuph", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringwkuph, .parms = ext_test_default},
            { .name = "wakeup_acc_ringempty", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ringempty, .parms = ext_test_default},
            { .name = "wakeup_acc_ring_max_pd_th", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_ring_max_pd_th, .parms = ext_test_default},
            { .name = "wakeup_acc_pd_rd_ptr", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_rd_ptr, .parms = ext_test_default},
            { .name = "wakeup_acc_pd_wr_ptr", .val = cli_crdp_ds_cmn_bbh_tx_wakeup_acc_pd_wr_ptr, .parms = ext_test_default},
            { .name = "idx_to_gem_translate_table_entry", .val = cli_crdp_ds_cmn_bbh_tx_idx_to_gem_translate_table_entry, .parms = ext_test_default},
            { .name = "gem_trans_tbl_gem_trns_val", .val = cli_crdp_ds_cmn_bbh_tx_gem_trans_tbl_gem_trns_val, .parms = ext_test_default},
            { .name = "mac_flow_en_table_gem_en", .val = cli_crdp_ds_cmn_bbh_tx_mac_flow_en_table_gem_en, .parms = ext_test_default},
            BDMFMON_ENUM_LAST
        };
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name = "low", .val = ag_drv_cli_test_method_low },
            { .name = "mid", .val = ag_drv_cli_test_method_mid },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_PARM(dir, "ext_test", "ext_test", ag_drv_crdp_ds_cmn_bbh_tx_cli_ext_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0),
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0),
            BDMFMON_MAKE_PARM("start_idx", "array index to start test", BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL),
            BDMFMON_MAKE_PARM("stop_idx", "array index to stop test", BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

#ifdef HAL_DRV_TEST_ENABLE
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name = "COMMON_CONFIGURATIONS_MACTYPE", .val = bdmf_address_common_configurations_mactype },
            { .name = "COMMON_CONFIGURATIONS_BBCFG_TX", .val = bdmf_address_common_configurations_bbcfg_tx },
            { .name = "COMMON_CONFIGURATIONS_SBPMCFG", .val = bdmf_address_common_configurations_sbpmcfg },
            { .name = "COMMON_CONFIGURATIONS_BBSRCID", .val = bdmf_address_common_configurations_bbsrcid },
            { .name = "COMMON_CONFIGURATIONS_DDRCFG_TX", .val = bdmf_address_common_configurations_ddrcfg_tx },
            { .name = "COMMON_CONFIGURATIONS_PDRNRCFG", .val = bdmf_address_common_configurations_pdrnrcfg },
            { .name = "COMMON_CONFIGURATIONS_TXRSTCMD", .val = bdmf_address_common_configurations_txrstcmd },
            { .name = "COMMON_CONFIGURATIONS_DBGSEL", .val = bdmf_address_common_configurations_dbgsel },
            { .name = "COMMON_CONFIGURATIONS_CLK_GATE_CNTRL", .val = bdmf_address_common_configurations_clk_gate_cntrl },
            { .name = "COMMON_CONFIGURATIONS_GPR", .val = bdmf_address_common_configurations_gpr },
            { .name = "COMMON_CONFIGURATIONS_GENERAL_CFG", .val = bdmf_address_common_configurations_general_cfg },
            { .name = "COMMON_CONFIGURATIONS_ECNCFG", .val = bdmf_address_common_configurations_ecncfg },
            { .name = "COMMON_CONFIGURATIONS_DDRFPMINIBASEL", .val = bdmf_address_common_configurations_ddrfpminibasel },
            { .name = "COMMON_CONFIGURATIONS_DDRFPMINIBASEH", .val = bdmf_address_common_configurations_ddrfpminibaseh },
            { .name = "COMMON_CONFIGURATIONS_BBOVRDROUTE", .val = bdmf_address_common_configurations_bbovrdroute },
            { .name = "COMMON_CONFIGURATIONS_BBOVRDCTRL", .val = bdmf_address_common_configurations_bbovrdctrl },
            { .name = "COMMON_CONFIGURATIONS_TMBASEL", .val = bdmf_address_common_configurations_tmbasel },
            { .name = "COMMON_CONFIGURATIONS_TMBASEH", .val = bdmf_address_common_configurations_tmbaseh },
            { .name = "COMMON_CONFIGURATIONS_REORDERFIFOSIZE", .val = bdmf_address_common_configurations_reorderfifosize },
            { .name = "COMMON_CONFIGURATIONS_UBUSCREDITS", .val = bdmf_address_common_configurations_ubuscredits },
            { .name = "COMMON_CONFIGURATIONS_CREDITINIT", .val = bdmf_address_common_configurations_creditinit },
            { .name = "COMMON_CONFIGURATIONS_ABSRNRCFG", .val = bdmf_address_common_configurations_absrnrcfg },
            { .name = "COMMON_CONFIGURATIONS_EPNONUCFG", .val = bdmf_address_common_configurations_epnonucfg },
            { .name = "COMMON_CONFIGURATIONS_EPN_STS_CREDIT_INIT", .val = bdmf_address_common_configurations_epn_sts_credit_init },
            { .name = "COMMON_CONFIGURATIONS_TCONTFLUSH", .val = bdmf_address_common_configurations_tcontflush },
            { .name = "COMMON_CONFIGURATIONS_MIRRORRNRCFG", .val = bdmf_address_common_configurations_mirrorrnrcfg },
            { .name = "COMMON_CONFIGURATIONS_MIRRORCFG", .val = bdmf_address_common_configurations_mirrorcfg },
            { .name = "COMMON_CONFIGURATIONS_MULTIBBHCFG", .val = bdmf_address_common_configurations_multibbhcfg },
            { .name = "COMMON_CONFIGURATIONS_MULTIBBSRC", .val = bdmf_address_common_configurations_multibbsrc },
            { .name = "COMMON_CONFIGURATIONS_ADDR_SPREADER", .val = bdmf_address_common_configurations_addr_spreader },
            { .name = "COMMON_CONFIGURATIONS_FLOWCTRCFG", .val = bdmf_address_common_configurations_flowctrcfg },
            { .name = "COMMON_CONFIGURATIONS_FCRNRCFG", .val = bdmf_address_common_configurations_fcrnrcfg },
            { .name = "COMMON_CONFIGURATIONS_FCCFG", .val = bdmf_address_common_configurations_fccfg },
            { .name = "COMMON_CONFIGURATIONS_MINPKT", .val = bdmf_address_common_configurations_minpkt },
            { .name = "PER_PORT_CONFIGURATIONS_PDACK", .val = bdmf_address_per_port_configurations_pdack },
            { .name = "PER_PORT_CONFIGURATIONS_DECPROPHDR", .val = bdmf_address_per_port_configurations_decprophdr },
            { .name = "PER_PORT_CONFIGURATIONS_PDSIZE", .val = bdmf_address_per_port_configurations_pdsize },
            { .name = "PER_PORT_CONFIGURATIONS_PDWKUPH", .val = bdmf_address_per_port_configurations_pdwkuph },
            { .name = "PER_PORT_CONFIGURATIONS_PDEMPTY", .val = bdmf_address_per_port_configurations_pdempty },
            { .name = "PER_PORT_CONFIGURATIONS_PD_BYTE_TH", .val = bdmf_address_per_port_configurations_pd_byte_th },
            { .name = "PER_PORT_CONFIGURATIONS_MAX_PD_TH", .val = bdmf_address_per_port_configurations_max_pd_th },
            { .name = "PER_PORT_CONFIGURATIONS_PD_BYTE_TH_EN", .val = bdmf_address_per_port_configurations_pd_byte_th_en },
            { .name = "PER_PORT_CONFIGURATIONS_FLOWTOGEMOFFSET", .val = bdmf_address_per_port_configurations_flowtogemoffset },
            { .name = "PER_PORT_CONFIGURATIONS_FLOWTOGEMTHR", .val = bdmf_address_per_port_configurations_flowtogemthr },
            { .name = "PER_PORT_CONFIGURATIONS_FEBASE", .val = bdmf_address_per_port_configurations_febase },
            { .name = "PER_PORT_CONFIGURATIONS_FESIZE", .val = bdmf_address_per_port_configurations_fesize },
            { .name = "PER_PORT_CONFIGURATIONS_FEPDBASE", .val = bdmf_address_per_port_configurations_fepdbase },
            { .name = "PER_PORT_CONFIGURATIONS_FEPDSIZE", .val = bdmf_address_per_port_configurations_fepdsize },
            { .name = "PER_PORT_CONFIGURATIONS_SGMTWRR", .val = bdmf_address_per_port_configurations_sgmtwrr },
            { .name = "PER_PORT_CONFIGURATIONS_FE_CREDITS", .val = bdmf_address_per_port_configurations_fe_credits },
            { .name = "PER_PORT_CONFIGURATIONS_GEM_EN_INIT", .val = bdmf_address_per_port_configurations_gem_en_init },
            { .name = "PER_PORT_CONFIGURATIONS_GEM_TRNS_INIT", .val = bdmf_address_per_port_configurations_gem_trns_init },
            { .name = "PER_PORT_CONFIGURATIONS_FE_CREDITS2", .val = bdmf_address_per_port_configurations_fe_credits2 },
            { .name = "PER_PORT_CONFIGURATIONS_OTFBYTES", .val = bdmf_address_per_port_configurations_otfbytes },
            { .name = "PER_PORT_CONFIGURATIONS_OTFCMD", .val = bdmf_address_per_port_configurations_otfcmd },
            { .name = "PER_PORT_CONFIGURATIONS_AUTOOTFCREDITS", .val = bdmf_address_per_port_configurations_autootfcredits },
            { .name = "PER_PORT_CONFIGURATIONS_QPROF", .val = bdmf_address_per_port_configurations_qprof },
            { .name = "PER_PORT_CONFIGURATIONS_CHECKSUMQ", .val = bdmf_address_per_port_configurations_checksumq },
            { .name = "PER_PORT_CONFIGURATIONS_ABSQ", .val = bdmf_address_per_port_configurations_absq },
            { .name = "PER_PORT_CONFIGURATIONS_CTRBASE", .val = bdmf_address_per_port_configurations_ctrbase },
            { .name = "PER_PORT_CONFIGURATIONS_MTU", .val = bdmf_address_per_port_configurations_mtu },
            { .name = "DEBUG_COUNTERS_TXSRAM0PD", .val = bdmf_address_debug_counters_txsram0pd },
            { .name = "DEBUG_COUNTERS_TXSRAM1PD", .val = bdmf_address_debug_counters_txsram1pd },
            { .name = "DEBUG_COUNTERS_TXDDRPD", .val = bdmf_address_debug_counters_txddrpd },
            { .name = "DEBUG_COUNTERS_PDDROP", .val = bdmf_address_debug_counters_pddrop },
            { .name = "DEBUG_COUNTERS_EPNLENERR", .val = bdmf_address_debug_counters_epnlenerr },
            { .name = "DEBUG_COUNTERS_ABSPTR", .val = bdmf_address_debug_counters_absptr },
            { .name = "DEBUG_COUNTERS_GETNEXTNULL", .val = bdmf_address_debug_counters_getnextnull },
            { .name = "DEBUG_COUNTERS_GETNEXTDROP", .val = bdmf_address_debug_counters_getnextdrop },
            { .name = "DEBUG_COUNTERS_INPUTFIFODROP", .val = bdmf_address_debug_counters_inputfifodrop },
            { .name = "DEBUG_COUNTERS_SRAM0PKT", .val = bdmf_address_debug_counters_sram0pkt },
            { .name = "DEBUG_COUNTERS_SRAM1PKT", .val = bdmf_address_debug_counters_sram1pkt },
            { .name = "DEBUG_COUNTERS_DDRPKT", .val = bdmf_address_debug_counters_ddrpkt },
            { .name = "DEBUG_COUNTERS_TXSRAM0BYTE", .val = bdmf_address_debug_counters_txsram0byte },
            { .name = "DEBUG_COUNTERS_TXSRAM1BYTE", .val = bdmf_address_debug_counters_txsram1byte },
            { .name = "DEBUG_COUNTERS_TXDDRBYTE", .val = bdmf_address_debug_counters_txddrbyte },
            { .name = "DEBUG_COUNTERS_SWRDEN", .val = bdmf_address_debug_counters_swrden },
            { .name = "DEBUG_COUNTERS_SWRDADDR", .val = bdmf_address_debug_counters_swrdaddr },
            { .name = "DEBUG_COUNTERS_SWRDDATA", .val = bdmf_address_debug_counters_swrddata },
            { .name = "DEBUG_COUNTERS_UNIFIEDPKT", .val = bdmf_address_debug_counters_unifiedpkt },
            { .name = "DEBUG_COUNTERS_UNIFIEDBYTE", .val = bdmf_address_debug_counters_unifiedbyte },
            { .name = "DEBUG_COUNTERS_DBGOUTREG", .val = bdmf_address_debug_counters_dbgoutreg },
            { .name = "DEBUG_COUNTERS_IN_SEGMENTATION", .val = bdmf_address_debug_counters_in_segmentation },
            { .name = "DEBUG_COUNTERS_UNIFIED_DATA_CREDITS", .val = bdmf_address_debug_counters_unified_data_credits },
            { .name = "DEBUG_COUNTERS_UNIFIED_PD_CREDITS", .val = bdmf_address_debug_counters_unified_pd_credits },
            { .name = "DEBUG_COUNTERS_DISFLOWDROPPKT", .val = bdmf_address_debug_counters_disflowdroppkt },
            { .name = "DEBUG_COUNTERS_DISFLOWDROPBYTE", .val = bdmf_address_debug_counters_disflowdropbyte },
            { .name = "DEBUG_COUNTERS_ECNPKT", .val = bdmf_address_debug_counters_ecnpkt },
            { .name = "DEBUG_COUNTERS_ECNBYTES", .val = bdmf_address_debug_counters_ecnbytes },
            { .name = "DEBUG_COUNTERS_ECNMARKERR", .val = bdmf_address_debug_counters_ecnmarkerr },
            { .name = "DEBUG_COUNTERS_ECNLENERR", .val = bdmf_address_debug_counters_ecnlenerr },
            { .name = "DEBUG_COUNTERS_FLUSH_INFO", .val = bdmf_address_debug_counters_flush_info },
            { .name = "DEBUG_COUNTERS_FLUSH_INFO2", .val = bdmf_address_debug_counters_flush_info2 },
            { .name = "DEBUG_COUNTERS_PON_FLUSH_INFO", .val = bdmf_address_debug_counters_pon_flush_info },
            { .name = "DEBUG_COUNTERS_PON_FLUSH_INFO_2", .val = bdmf_address_debug_counters_pon_flush_info_2 },
            { .name = "DEBUG_COUNTERS_PD_EH_MISMATCH", .val = bdmf_address_debug_counters_pd_eh_mismatch },
            { .name = "DEBUG_COUNTERS_PD_EH_MISMATCH_DATA", .val = bdmf_address_debug_counters_pd_eh_mismatch_data },
            { .name = "DEBUG_COUNTERS_OUTOFRANGE_ERRORS", .val = bdmf_address_debug_counters_outofrange_errors },
            { .name = "DEBUG_COUNTERS_GEMDROPPKT", .val = bdmf_address_debug_counters_gemdroppkt },
            { .name = "DEBUG_COUNTERS_GEMDROPBYTES", .val = bdmf_address_debug_counters_gemdropbytes },
            { .name = "DEBUG_COUNTERS_CMDOTFDDR", .val = bdmf_address_debug_counters_cmdotfddr },
            { .name = "DEBUG_COUNTERS_BYTESOTFDDR", .val = bdmf_address_debug_counters_bytesotfddr },
            { .name = "DEBUG_COUNTERS_CMDOTFEPSRAM", .val = bdmf_address_debug_counters_cmdotfepsram },
            { .name = "DEBUG_COUNTERS_BYTESOTFEPSRAM", .val = bdmf_address_debug_counters_bytesotfepsram },
            { .name = "DEBUG_COUNTERS_GNEXT", .val = bdmf_address_debug_counters_gnext },
            { .name = "DEBUG_COUNTERS_PDARRAY", .val = bdmf_address_debug_counters_pdarray },
            { .name = "DEBUG_COUNTERS_CURPD", .val = bdmf_address_debug_counters_curpd },
            { .name = "DEBUG_COUNTERS_SPACE4REQ", .val = bdmf_address_debug_counters_space4req },
            { .name = "DEBUG_COUNTERS_SEGINFO", .val = bdmf_address_debug_counters_seginfo },
            { .name = "DEBUG_COUNTERS_EHDATVAL", .val = bdmf_address_debug_counters_ehdatval },
            { .name = "DEBUG_COUNTERS_EHDAT", .val = bdmf_address_debug_counters_ehdat },
            { .name = "DEBUG_COUNTERS_RMTPDOCC", .val = bdmf_address_debug_counters_rmtpdocc },
            { .name = "DEBUG_COUNTERS_RMTBYTES", .val = bdmf_address_debug_counters_rmtbytes },
            { .name = "DEBUG_COUNTERS_RMTSN", .val = bdmf_address_debug_counters_rmtsn },
            { .name = "DEBUG_COUNTERS_RMTLBCNT", .val = bdmf_address_debug_counters_rmtlbcnt },
            { .name = "DEBUG_COUNTERS_RESPSPD", .val = bdmf_address_debug_counters_respspd },
            { .name = "DEBUG_COUNTERS_RESPSDATA", .val = bdmf_address_debug_counters_respsdata },
            { .name = "DEBUG_COUNTERS_RNRSMPDCNT", .val = bdmf_address_debug_counters_rnrsmpdcnt },
            { .name = "DEBUG_COUNTERS_RNRSMBYTECNT", .val = bdmf_address_debug_counters_rnrsmbytecnt },
            { .name = "DEBUG_COUNTERS_PORTDBG", .val = bdmf_address_debug_counters_portdbg },
            { .name = "DEBUG_COUNTERS_RESPDBG", .val = bdmf_address_debug_counters_respdbg },
            { .name = "DEBUG_COUNTERS_FE_CREDITS", .val = bdmf_address_debug_counters_fe_credits },
            { .name = "DEBUG_COUNTERS_CMDOTFDDRPON", .val = bdmf_address_debug_counters_cmdotfddrpon },
            { .name = "DEBUG_COUNTERS_BYTESOTFDDRPON", .val = bdmf_address_debug_counters_bytesotfddrpon },
            { .name = "DEBUG_COUNTERS_CMDOTFEPSRAMPON", .val = bdmf_address_debug_counters_cmdotfepsrampon },
            { .name = "DEBUG_COUNTERS_BYTESOTFEPSRAMPON", .val = bdmf_address_debug_counters_bytesotfepsrampon },
            { .name = "DEBUG_COUNTERS_FE_POINTERS", .val = bdmf_address_debug_counters_fe_pointers },
            { .name = "DEBUG_COUNTERS_MTUDROP", .val = bdmf_address_debug_counters_mtudrop },
            { .name = "DEBUG_COUNTERS_MTUDROPINFO", .val = bdmf_address_debug_counters_mtudropinfo },
            { .name = "DEBUG_COUNTERS_DPHERR", .val = bdmf_address_debug_counters_dpherr },
            { .name = "WAKEUP_ACC_RINGACK", .val = bdmf_address_wakeup_acc_ringack },
            { .name = "WAKEUP_ACC_RINGRNRCFG", .val = bdmf_address_wakeup_acc_ringrnrcfg },
            { .name = "WAKEUP_ACC_RINGSIZE", .val = bdmf_address_wakeup_acc_ringsize },
            { .name = "WAKEUP_ACC_RINGWKUPH", .val = bdmf_address_wakeup_acc_ringwkuph },
            { .name = "WAKEUP_ACC_RINGEMPTY", .val = bdmf_address_wakeup_acc_ringempty },
            { .name = "WAKEUP_ACC_RING_MAX_PD_TH", .val = bdmf_address_wakeup_acc_ring_max_pd_th },
            { .name = "WAKEUP_ACC_PD_RD_PTR", .val = bdmf_address_wakeup_acc_pd_rd_ptr },
            { .name = "WAKEUP_ACC_PD_WR_PTR", .val = bdmf_address_wakeup_acc_pd_wr_ptr },
            { .name = "IDX_TO_GEM_TRANSLATE_TABLE_ENTRY", .val = bdmf_address_idx_to_gem_translate_table_entry },
            { .name = "GEM_TRANS_TBL_GEM_TRNS_VAL", .val = bdmf_address_gem_trans_tbl_gem_trns_val },
            { .name = "PON_TMON_COUNTERS_T64", .val = bdmf_address_pon_tmon_counters_t64 },
            { .name = "PON_TMON_COUNTERS_T127", .val = bdmf_address_pon_tmon_counters_t127 },
            { .name = "PON_TMON_COUNTERS_T255", .val = bdmf_address_pon_tmon_counters_t255 },
            { .name = "PON_TMON_COUNTERS_T511", .val = bdmf_address_pon_tmon_counters_t511 },
            { .name = "PON_TMON_COUNTERS_T1023", .val = bdmf_address_pon_tmon_counters_t1023 },
            { .name = "PON_TMON_COUNTERS_T1518", .val = bdmf_address_pon_tmon_counters_t1518 },
            { .name = "PON_TMON_COUNTERS_T2047", .val = bdmf_address_pon_tmon_counters_t2047 },
            { .name = "PON_TMON_COUNTERS_T4095", .val = bdmf_address_pon_tmon_counters_t4095 },
            { .name = "PON_TMON_COUNTERS_T9216", .val = bdmf_address_pon_tmon_counters_t9216 },
            { .name = "PON_TMON_COUNTERS_T16383", .val = bdmf_address_pon_tmon_counters_t16383 },
            { .name = "PON_TMON_COUNTERS_TSHORT", .val = bdmf_address_pon_tmon_counters_tshort },
            { .name = "PON_TMON_COUNTERS_TBRCST", .val = bdmf_address_pon_tmon_counters_tbrcst },
            { .name = "PON_TMON_COUNTERS_TMCST", .val = bdmf_address_pon_tmon_counters_tmcst },
            { .name = "MAC_FLOW_EN_TABLE_GEM_EN", .val = bdmf_address_mac_flow_en_table_gem_en },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_PARM(dir, "address", "address", bcm_crdp_ds_cmn_bbh_tx_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index1", "bbh_id", BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

    return dir;
}
#endif /* #ifdef USE_BDMF_SHELL */
