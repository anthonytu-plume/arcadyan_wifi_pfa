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
#include "drv_xxv_onu_wan_xxvif_ag.h"
bdmf_error_t ag_drv_wan_xxvif_ctl_set(const wan_xxvif_ctl *ctl)
{
    uint32_t reg_ctl=0;

#ifdef VALIDATE_PARMS
    if(!ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ctl->rxencrypten >= _1BITS_MAX_VAL_) ||
       (ctl->cfgdisrxdasaencrpt >= _1BITS_MAX_VAL_) ||
       (ctl->rxencryptmode >= _2BITS_MAX_VAL_) ||
       (ctl->txencrypten >= _1BITS_MAX_VAL_) ||
       (ctl->cfgdistxdasaencrpt >= _1BITS_MAX_VAL_) ||
       (ctl->txencryptmode >= _2BITS_MAX_VAL_) ||
       (ctl->cfgencrc8bitflip >= _1BITS_MAX_VAL_) ||
       (ctl->cfgllidmodemsk >= _1BITS_MAX_VAL_) ||
       (ctl->cfgxpnbadcrc32 >= _1BITS_MAX_VAL_) ||
       (ctl->cfgdisdiscinfo >= _1BITS_MAX_VAL_) ||
       (ctl->cfgtxfcs2bmode >= _1BITS_MAX_VAL_) ||
       (ctl->cfgpmctxencrc8bad >= _1BITS_MAX_VAL_) ||
       (ctl->cfgenp2p >= _1BITS_MAX_VAL_) ||
       (ctl->cfgllidpromiscuousmode >= _1BITS_MAX_VAL_) ||
       (ctl->cfgenponpreamble >= _1BITS_MAX_VAL_) ||
       (ctl->cfgpmcrxencrc8chk >= _1BITS_MAX_VAL_) ||
       (ctl->cfgentx1588 >= _1BITS_MAX_VAL_) ||
       (ctl->cfgfecen >= _1BITS_MAX_VAL_) ||
       (ctl->cfgdistxmanageencrpt >= _1BITS_MAX_VAL_) ||
       (ctl->cfgentxfcsappend >= _1BITS_MAX_VAL_) ||
       (ctl->cfgenup10gshortipg >= _1BITS_MAX_VAL_) ||
       (ctl->xxvifnotrdy >= _1BITS_MAX_VAL_) ||
       (ctl->xxvifdtportrstn >= _1BITS_MAX_VAL_) ||
       (ctl->xpntxrstn >= _1BITS_MAX_VAL_) ||
       (ctl->pmctxrstn >= _1BITS_MAX_VAL_) ||
       (ctl->sectxrstn >= _1BITS_MAX_VAL_) ||
       (ctl->cfgdistxoamencrpt >= _1BITS_MAX_VAL_) ||
       (ctl->cfgdistxmpcpencrpt >= _1BITS_MAX_VAL_) ||
       (ctl->pmcrxrstn >= _1BITS_MAX_VAL_) ||
       (ctl->secrxrstn >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, RXENCRYPTEN, reg_ctl, ctl->rxencrypten);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, CFGDISRXDASAENCRPT, reg_ctl, ctl->cfgdisrxdasaencrpt);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, RXENCRYPTMODE, reg_ctl, ctl->rxencryptmode);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, TXENCRYPTEN, reg_ctl, ctl->txencrypten);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, CFGDISTXDASAENCRPT, reg_ctl, ctl->cfgdistxdasaencrpt);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, TXENCRYPTMODE, reg_ctl, ctl->txencryptmode);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, CFGENCRC8BITFLIP, reg_ctl, ctl->cfgencrc8bitflip);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, CFGLLIDMODEMSK, reg_ctl, ctl->cfgllidmodemsk);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, CFGXPNBADCRC32, reg_ctl, ctl->cfgxpnbadcrc32);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, CFGDISDISCINFO, reg_ctl, ctl->cfgdisdiscinfo);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, CFGTXFCS2BMODE, reg_ctl, ctl->cfgtxfcs2bmode);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, CFGPMCTXENCRC8BAD, reg_ctl, ctl->cfgpmctxencrc8bad);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, CFGENP2P, reg_ctl, ctl->cfgenp2p);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, CFGLLIDPROMISCUOUSMODE, reg_ctl, ctl->cfgllidpromiscuousmode);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, CFGENPONPREAMBLE, reg_ctl, ctl->cfgenponpreamble);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, CFGPMCRXENCRC8CHK, reg_ctl, ctl->cfgpmcrxencrc8chk);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, CFGENTX1588, reg_ctl, ctl->cfgentx1588);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, CFGFECEN, reg_ctl, ctl->cfgfecen);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, CFGDISTXMANAGEENCRPT, reg_ctl, ctl->cfgdistxmanageencrpt);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, CFGENTXFCSAPPEND, reg_ctl, ctl->cfgentxfcsappend);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, CFGENUP10GSHORTIPG, reg_ctl, ctl->cfgenup10gshortipg);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, XXVIFNOTRDY, reg_ctl, ctl->xxvifnotrdy);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, XXVIFDTPORTRSTN, reg_ctl, ctl->xxvifdtportrstn);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, XPNTXRSTN, reg_ctl, ctl->xpntxrstn);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, PMCTXRSTN, reg_ctl, ctl->pmctxrstn);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, SECTXRSTN, reg_ctl, ctl->sectxrstn);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, CFGDISTXOAMENCRPT, reg_ctl, ctl->cfgdistxoamencrpt);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, CFGDISTXMPCPENCRPT, reg_ctl, ctl->cfgdistxmpcpencrpt);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, PMCRXRSTN, reg_ctl, ctl->pmcrxrstn);
    reg_ctl = RU_FIELD_SET(0, WAN_XXVIF, CTL, SECRXRSTN, reg_ctl, ctl->secrxrstn);

    RU_REG_WRITE(0, WAN_XXVIF, CTL, reg_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_ctl_get(wan_xxvif_ctl *ctl)
{
    uint32_t reg_ctl=0;

#ifdef VALIDATE_PARMS
    if(!ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, CTL, reg_ctl);

    ctl->rxencrypten = RU_FIELD_GET(0, WAN_XXVIF, CTL, RXENCRYPTEN, reg_ctl);
    ctl->cfgdisrxdasaencrpt = RU_FIELD_GET(0, WAN_XXVIF, CTL, CFGDISRXDASAENCRPT, reg_ctl);
    ctl->rxencryptmode = RU_FIELD_GET(0, WAN_XXVIF, CTL, RXENCRYPTMODE, reg_ctl);
    ctl->txencrypten = RU_FIELD_GET(0, WAN_XXVIF, CTL, TXENCRYPTEN, reg_ctl);
    ctl->cfgdistxdasaencrpt = RU_FIELD_GET(0, WAN_XXVIF, CTL, CFGDISTXDASAENCRPT, reg_ctl);
    ctl->txencryptmode = RU_FIELD_GET(0, WAN_XXVIF, CTL, TXENCRYPTMODE, reg_ctl);
    ctl->cfgencrc8bitflip = RU_FIELD_GET(0, WAN_XXVIF, CTL, CFGENCRC8BITFLIP, reg_ctl);
    ctl->cfgllidmodemsk = RU_FIELD_GET(0, WAN_XXVIF, CTL, CFGLLIDMODEMSK, reg_ctl);
    ctl->cfgxpnbadcrc32 = RU_FIELD_GET(0, WAN_XXVIF, CTL, CFGXPNBADCRC32, reg_ctl);
    ctl->cfgdisdiscinfo = RU_FIELD_GET(0, WAN_XXVIF, CTL, CFGDISDISCINFO, reg_ctl);
    ctl->cfgtxfcs2bmode = RU_FIELD_GET(0, WAN_XXVIF, CTL, CFGTXFCS2BMODE, reg_ctl);
    ctl->cfgpmctxencrc8bad = RU_FIELD_GET(0, WAN_XXVIF, CTL, CFGPMCTXENCRC8BAD, reg_ctl);
    ctl->cfgenp2p = RU_FIELD_GET(0, WAN_XXVIF, CTL, CFGENP2P, reg_ctl);
    ctl->cfgllidpromiscuousmode = RU_FIELD_GET(0, WAN_XXVIF, CTL, CFGLLIDPROMISCUOUSMODE, reg_ctl);
    ctl->cfgenponpreamble = RU_FIELD_GET(0, WAN_XXVIF, CTL, CFGENPONPREAMBLE, reg_ctl);
    ctl->cfgpmcrxencrc8chk = RU_FIELD_GET(0, WAN_XXVIF, CTL, CFGPMCRXENCRC8CHK, reg_ctl);
    ctl->cfgentx1588 = RU_FIELD_GET(0, WAN_XXVIF, CTL, CFGENTX1588, reg_ctl);
    ctl->cfgfecen = RU_FIELD_GET(0, WAN_XXVIF, CTL, CFGFECEN, reg_ctl);
    ctl->cfgdistxmanageencrpt = RU_FIELD_GET(0, WAN_XXVIF, CTL, CFGDISTXMANAGEENCRPT, reg_ctl);
    ctl->cfgentxfcsappend = RU_FIELD_GET(0, WAN_XXVIF, CTL, CFGENTXFCSAPPEND, reg_ctl);
    ctl->cfgenup10gshortipg = RU_FIELD_GET(0, WAN_XXVIF, CTL, CFGENUP10GSHORTIPG, reg_ctl);
    ctl->xxvifnotrdy = RU_FIELD_GET(0, WAN_XXVIF, CTL, XXVIFNOTRDY, reg_ctl);
    ctl->xxvifdtportrstn = RU_FIELD_GET(0, WAN_XXVIF, CTL, XXVIFDTPORTRSTN, reg_ctl);
    ctl->xpntxrstn = RU_FIELD_GET(0, WAN_XXVIF, CTL, XPNTXRSTN, reg_ctl);
    ctl->pmctxrstn = RU_FIELD_GET(0, WAN_XXVIF, CTL, PMCTXRSTN, reg_ctl);
    ctl->sectxrstn = RU_FIELD_GET(0, WAN_XXVIF, CTL, SECTXRSTN, reg_ctl);
    ctl->cfgdistxoamencrpt = RU_FIELD_GET(0, WAN_XXVIF, CTL, CFGDISTXOAMENCRPT, reg_ctl);
    ctl->cfgdistxmpcpencrpt = RU_FIELD_GET(0, WAN_XXVIF, CTL, CFGDISTXMPCPENCRPT, reg_ctl);
    ctl->pmcrxrstn = RU_FIELD_GET(0, WAN_XXVIF, CTL, PMCRXRSTN, reg_ctl);
    ctl->secrxrstn = RU_FIELD_GET(0, WAN_XXVIF, CTL, SECRXRSTN, reg_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_int_status_set(const wan_xxvif_int_status *int_status)
{
    uint32_t reg_int_status=0;

#ifdef VALIDATE_PARMS
    if(!int_status)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((int_status->txkey_err_ev_int >= _1BITS_MAX_VAL_) ||
       (int_status->rxkey_err_ev_3_int >= _1BITS_MAX_VAL_) ||
       (int_status->rxkey_err_ev_2_int >= _1BITS_MAX_VAL_) ||
       (int_status->rxkey_err_ev_1_int >= _1BITS_MAX_VAL_) ||
       (int_status->rxkey_err_ev_0_int >= _1BITS_MAX_VAL_) ||
       (int_status->onestepdetctwtfrag >= _1BITS_MAX_VAL_) ||
       (int_status->ts1588pktabort >= _1BITS_MAX_VAL_) ||
       (int_status->ts1588twostepff >= _1BITS_MAX_VAL_) ||
       (int_status->dataexceedenvsize >= _1BITS_MAX_VAL_) ||
       (int_status->secrxrplyprtctabrtint >= _1BITS_MAX_VAL_) ||
       (int_status->sectxpktnummaxint >= _1BITS_MAX_VAL_) ||
       (int_status->tsfullupdint >= _1BITS_MAX_VAL_) ||
       (int_status->negtimeint >= _1BITS_MAX_VAL_) ||
       (int_status->pmctsjttrint >= _1BITS_MAX_VAL_) ||
       (int_status->secrxoutffovrflwint >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_int_status = RU_FIELD_SET(0, WAN_XXVIF, INT_STATUS, TXKEY_ERR_EV_INT, reg_int_status, int_status->txkey_err_ev_int);
    reg_int_status = RU_FIELD_SET(0, WAN_XXVIF, INT_STATUS, RXKEY_ERR_EV_3_INT, reg_int_status, int_status->rxkey_err_ev_3_int);
    reg_int_status = RU_FIELD_SET(0, WAN_XXVIF, INT_STATUS, RXKEY_ERR_EV_2_INT, reg_int_status, int_status->rxkey_err_ev_2_int);
    reg_int_status = RU_FIELD_SET(0, WAN_XXVIF, INT_STATUS, RXKEY_ERR_EV_1_INT, reg_int_status, int_status->rxkey_err_ev_1_int);
    reg_int_status = RU_FIELD_SET(0, WAN_XXVIF, INT_STATUS, RXKEY_ERR_EV_0_INT, reg_int_status, int_status->rxkey_err_ev_0_int);
    reg_int_status = RU_FIELD_SET(0, WAN_XXVIF, INT_STATUS, ONESTEPDETCTWTFRAG, reg_int_status, int_status->onestepdetctwtfrag);
    reg_int_status = RU_FIELD_SET(0, WAN_XXVIF, INT_STATUS, TS1588PKTABORT, reg_int_status, int_status->ts1588pktabort);
    reg_int_status = RU_FIELD_SET(0, WAN_XXVIF, INT_STATUS, TS1588TWOSTEPFF, reg_int_status, int_status->ts1588twostepff);
    reg_int_status = RU_FIELD_SET(0, WAN_XXVIF, INT_STATUS, DATAEXCEEDENVSIZE, reg_int_status, int_status->dataexceedenvsize);
    reg_int_status = RU_FIELD_SET(0, WAN_XXVIF, INT_STATUS, SECRXRPLYPRTCTABRTINT, reg_int_status, int_status->secrxrplyprtctabrtint);
    reg_int_status = RU_FIELD_SET(0, WAN_XXVIF, INT_STATUS, SECTXPKTNUMMAXINT, reg_int_status, int_status->sectxpktnummaxint);
    reg_int_status = RU_FIELD_SET(0, WAN_XXVIF, INT_STATUS, TSFULLUPDINT, reg_int_status, int_status->tsfullupdint);
    reg_int_status = RU_FIELD_SET(0, WAN_XXVIF, INT_STATUS, NEGTIMEINT, reg_int_status, int_status->negtimeint);
    reg_int_status = RU_FIELD_SET(0, WAN_XXVIF, INT_STATUS, PMCTSJTTRINT, reg_int_status, int_status->pmctsjttrint);
    reg_int_status = RU_FIELD_SET(0, WAN_XXVIF, INT_STATUS, SECRXOUTFFOVRFLWINT, reg_int_status, int_status->secrxoutffovrflwint);

    RU_REG_WRITE(0, WAN_XXVIF, INT_STATUS, reg_int_status);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_int_status_get(wan_xxvif_int_status *int_status)
{
    uint32_t reg_int_status=0;

#ifdef VALIDATE_PARMS
    if(!int_status)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, INT_STATUS, reg_int_status);

    int_status->txkey_err_ev_int = RU_FIELD_GET(0, WAN_XXVIF, INT_STATUS, TXKEY_ERR_EV_INT, reg_int_status);
    int_status->rxkey_err_ev_3_int = RU_FIELD_GET(0, WAN_XXVIF, INT_STATUS, RXKEY_ERR_EV_3_INT, reg_int_status);
    int_status->rxkey_err_ev_2_int = RU_FIELD_GET(0, WAN_XXVIF, INT_STATUS, RXKEY_ERR_EV_2_INT, reg_int_status);
    int_status->rxkey_err_ev_1_int = RU_FIELD_GET(0, WAN_XXVIF, INT_STATUS, RXKEY_ERR_EV_1_INT, reg_int_status);
    int_status->rxkey_err_ev_0_int = RU_FIELD_GET(0, WAN_XXVIF, INT_STATUS, RXKEY_ERR_EV_0_INT, reg_int_status);
    int_status->onestepdetctwtfrag = RU_FIELD_GET(0, WAN_XXVIF, INT_STATUS, ONESTEPDETCTWTFRAG, reg_int_status);
    int_status->ts1588pktabort = RU_FIELD_GET(0, WAN_XXVIF, INT_STATUS, TS1588PKTABORT, reg_int_status);
    int_status->ts1588twostepff = RU_FIELD_GET(0, WAN_XXVIF, INT_STATUS, TS1588TWOSTEPFF, reg_int_status);
    int_status->dataexceedenvsize = RU_FIELD_GET(0, WAN_XXVIF, INT_STATUS, DATAEXCEEDENVSIZE, reg_int_status);
    int_status->secrxrplyprtctabrtint = RU_FIELD_GET(0, WAN_XXVIF, INT_STATUS, SECRXRPLYPRTCTABRTINT, reg_int_status);
    int_status->sectxpktnummaxint = RU_FIELD_GET(0, WAN_XXVIF, INT_STATUS, SECTXPKTNUMMAXINT, reg_int_status);
    int_status->tsfullupdint = RU_FIELD_GET(0, WAN_XXVIF, INT_STATUS, TSFULLUPDINT, reg_int_status);
    int_status->negtimeint = RU_FIELD_GET(0, WAN_XXVIF, INT_STATUS, NEGTIMEINT, reg_int_status);
    int_status->pmctsjttrint = RU_FIELD_GET(0, WAN_XXVIF, INT_STATUS, PMCTSJTTRINT, reg_int_status);
    int_status->secrxoutffovrflwint = RU_FIELD_GET(0, WAN_XXVIF, INT_STATUS, SECRXOUTFFOVRFLWINT, reg_int_status);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_int_mask_set(const wan_xxvif_int_mask *int_mask)
{
    uint32_t reg_int_mask=0;

#ifdef VALIDATE_PARMS
    if(!int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((int_mask->msk_txkey_err_ev_3_int >= _1BITS_MAX_VAL_) ||
       (int_mask->msk_rxkey_err_ev_3_int >= _1BITS_MAX_VAL_) ||
       (int_mask->msk_rxkey_err_ev_2_int >= _1BITS_MAX_VAL_) ||
       (int_mask->msk_rxkey_err_ev_1_int >= _1BITS_MAX_VAL_) ||
       (int_mask->msk_rxkey_err_ev_0_int >= _1BITS_MAX_VAL_) ||
       (int_mask->onestepdetctwtfragmsk >= _1BITS_MAX_VAL_) ||
       (int_mask->ts1588pktabortmsk >= _1BITS_MAX_VAL_) ||
       (int_mask->ts1588twostepffmsk >= _1BITS_MAX_VAL_) ||
       (int_mask->mskdataexceedenvsize >= _1BITS_MAX_VAL_) ||
       (int_mask->msksecrxreplayprotctabort >= _1BITS_MAX_VAL_) ||
       (int_mask->mskpktnumthreshint >= _1BITS_MAX_VAL_) ||
       (int_mask->msktsfullupdint >= _1BITS_MAX_VAL_) ||
       (int_mask->msknegtimeint >= _1BITS_MAX_VAL_) ||
       (int_mask->mskpmctsjttrint >= _1BITS_MAX_VAL_) ||
       (int_mask->msksecrxoutffint >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_int_mask = RU_FIELD_SET(0, WAN_XXVIF, INT_MASK, MSK_TXKEY_ERR_EV_3_INT, reg_int_mask, int_mask->msk_txkey_err_ev_3_int);
    reg_int_mask = RU_FIELD_SET(0, WAN_XXVIF, INT_MASK, MSK_RXKEY_ERR_EV_3_INT, reg_int_mask, int_mask->msk_rxkey_err_ev_3_int);
    reg_int_mask = RU_FIELD_SET(0, WAN_XXVIF, INT_MASK, MSK_RXKEY_ERR_EV_2_INT, reg_int_mask, int_mask->msk_rxkey_err_ev_2_int);
    reg_int_mask = RU_FIELD_SET(0, WAN_XXVIF, INT_MASK, MSK_RXKEY_ERR_EV_1_INT, reg_int_mask, int_mask->msk_rxkey_err_ev_1_int);
    reg_int_mask = RU_FIELD_SET(0, WAN_XXVIF, INT_MASK, MSK_RXKEY_ERR_EV_0_INT, reg_int_mask, int_mask->msk_rxkey_err_ev_0_int);
    reg_int_mask = RU_FIELD_SET(0, WAN_XXVIF, INT_MASK, ONESTEPDETCTWTFRAGMSK, reg_int_mask, int_mask->onestepdetctwtfragmsk);
    reg_int_mask = RU_FIELD_SET(0, WAN_XXVIF, INT_MASK, TS1588PKTABORTMSK, reg_int_mask, int_mask->ts1588pktabortmsk);
    reg_int_mask = RU_FIELD_SET(0, WAN_XXVIF, INT_MASK, TS1588TWOSTEPFFMSK, reg_int_mask, int_mask->ts1588twostepffmsk);
    reg_int_mask = RU_FIELD_SET(0, WAN_XXVIF, INT_MASK, MSKDATAEXCEEDENVSIZE, reg_int_mask, int_mask->mskdataexceedenvsize);
    reg_int_mask = RU_FIELD_SET(0, WAN_XXVIF, INT_MASK, MSKSECRXREPLAYPROTCTABORT, reg_int_mask, int_mask->msksecrxreplayprotctabort);
    reg_int_mask = RU_FIELD_SET(0, WAN_XXVIF, INT_MASK, MSKPKTNUMTHRESHINT, reg_int_mask, int_mask->mskpktnumthreshint);
    reg_int_mask = RU_FIELD_SET(0, WAN_XXVIF, INT_MASK, MSKTSFULLUPDINT, reg_int_mask, int_mask->msktsfullupdint);
    reg_int_mask = RU_FIELD_SET(0, WAN_XXVIF, INT_MASK, MSKNEGTIMEINT, reg_int_mask, int_mask->msknegtimeint);
    reg_int_mask = RU_FIELD_SET(0, WAN_XXVIF, INT_MASK, MSKPMCTSJTTRINT, reg_int_mask, int_mask->mskpmctsjttrint);
    reg_int_mask = RU_FIELD_SET(0, WAN_XXVIF, INT_MASK, MSKSECRXOUTFFINT, reg_int_mask, int_mask->msksecrxoutffint);

    RU_REG_WRITE(0, WAN_XXVIF, INT_MASK, reg_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_int_mask_get(wan_xxvif_int_mask *int_mask)
{
    uint32_t reg_int_mask=0;

#ifdef VALIDATE_PARMS
    if(!int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, INT_MASK, reg_int_mask);

    int_mask->msk_txkey_err_ev_3_int = RU_FIELD_GET(0, WAN_XXVIF, INT_MASK, MSK_TXKEY_ERR_EV_3_INT, reg_int_mask);
    int_mask->msk_rxkey_err_ev_3_int = RU_FIELD_GET(0, WAN_XXVIF, INT_MASK, MSK_RXKEY_ERR_EV_3_INT, reg_int_mask);
    int_mask->msk_rxkey_err_ev_2_int = RU_FIELD_GET(0, WAN_XXVIF, INT_MASK, MSK_RXKEY_ERR_EV_2_INT, reg_int_mask);
    int_mask->msk_rxkey_err_ev_1_int = RU_FIELD_GET(0, WAN_XXVIF, INT_MASK, MSK_RXKEY_ERR_EV_1_INT, reg_int_mask);
    int_mask->msk_rxkey_err_ev_0_int = RU_FIELD_GET(0, WAN_XXVIF, INT_MASK, MSK_RXKEY_ERR_EV_0_INT, reg_int_mask);
    int_mask->onestepdetctwtfragmsk = RU_FIELD_GET(0, WAN_XXVIF, INT_MASK, ONESTEPDETCTWTFRAGMSK, reg_int_mask);
    int_mask->ts1588pktabortmsk = RU_FIELD_GET(0, WAN_XXVIF, INT_MASK, TS1588PKTABORTMSK, reg_int_mask);
    int_mask->ts1588twostepffmsk = RU_FIELD_GET(0, WAN_XXVIF, INT_MASK, TS1588TWOSTEPFFMSK, reg_int_mask);
    int_mask->mskdataexceedenvsize = RU_FIELD_GET(0, WAN_XXVIF, INT_MASK, MSKDATAEXCEEDENVSIZE, reg_int_mask);
    int_mask->msksecrxreplayprotctabort = RU_FIELD_GET(0, WAN_XXVIF, INT_MASK, MSKSECRXREPLAYPROTCTABORT, reg_int_mask);
    int_mask->mskpktnumthreshint = RU_FIELD_GET(0, WAN_XXVIF, INT_MASK, MSKPKTNUMTHRESHINT, reg_int_mask);
    int_mask->msktsfullupdint = RU_FIELD_GET(0, WAN_XXVIF, INT_MASK, MSKTSFULLUPDINT, reg_int_mask);
    int_mask->msknegtimeint = RU_FIELD_GET(0, WAN_XXVIF, INT_MASK, MSKNEGTIMEINT, reg_int_mask);
    int_mask->mskpmctsjttrint = RU_FIELD_GET(0, WAN_XXVIF, INT_MASK, MSKPMCTSJTTRINT, reg_int_mask);
    int_mask->msksecrxoutffint = RU_FIELD_GET(0, WAN_XXVIF, INT_MASK, MSKSECRXOUTFFINT, reg_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_command_set(bdmf_boolean dataportbusy, uint8_t portselect, uint8_t portopcode, uint16_t portaddress)
{
    uint32_t reg_port_command=0;

#ifdef VALIDATE_PARMS
    if((dataportbusy >= _1BITS_MAX_VAL_) ||
       (portselect >= _6BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_port_command = RU_FIELD_SET(0, WAN_XXVIF, PORT_COMMAND, DATAPORTBUSY, reg_port_command, dataportbusy);
    reg_port_command = RU_FIELD_SET(0, WAN_XXVIF, PORT_COMMAND, PORTSELECT, reg_port_command, portselect);
    reg_port_command = RU_FIELD_SET(0, WAN_XXVIF, PORT_COMMAND, PORTOPCODE, reg_port_command, portopcode);
    reg_port_command = RU_FIELD_SET(0, WAN_XXVIF, PORT_COMMAND, PORTADDRESS, reg_port_command, portaddress);

    RU_REG_WRITE(0, WAN_XXVIF, PORT_COMMAND, reg_port_command);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_command_get(bdmf_boolean *dataportbusy, uint8_t *portselect, uint8_t *portopcode, uint16_t *portaddress)
{
    uint32_t reg_port_command=0;

#ifdef VALIDATE_PARMS
    if(!dataportbusy || !portselect || !portopcode || !portaddress)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, PORT_COMMAND, reg_port_command);

    *dataportbusy = RU_FIELD_GET(0, WAN_XXVIF, PORT_COMMAND, DATAPORTBUSY, reg_port_command);
    *portselect = RU_FIELD_GET(0, WAN_XXVIF, PORT_COMMAND, PORTSELECT, reg_port_command);
    *portopcode = RU_FIELD_GET(0, WAN_XXVIF, PORT_COMMAND, PORTOPCODE, reg_port_command);
    *portaddress = RU_FIELD_GET(0, WAN_XXVIF, PORT_COMMAND, PORTADDRESS, reg_port_command);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_0_set(uint32_t portdata0)
{
    uint32_t reg_port_data_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_port_data_0 = RU_FIELD_SET(0, WAN_XXVIF, PORT_DATA_0, PORTDATA0, reg_port_data_0, portdata0);

    RU_REG_WRITE(0, WAN_XXVIF, PORT_DATA_0, reg_port_data_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_0_get(uint32_t *portdata0)
{
    uint32_t reg_port_data_0=0;

#ifdef VALIDATE_PARMS
    if(!portdata0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, PORT_DATA_0, reg_port_data_0);

    *portdata0 = RU_FIELD_GET(0, WAN_XXVIF, PORT_DATA_0, PORTDATA0, reg_port_data_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_1_set(uint32_t portdata1)
{
    uint32_t reg_port_data_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_port_data_1 = RU_FIELD_SET(0, WAN_XXVIF, PORT_DATA_1, PORTDATA1, reg_port_data_1, portdata1);

    RU_REG_WRITE(0, WAN_XXVIF, PORT_DATA_1, reg_port_data_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_1_get(uint32_t *portdata1)
{
    uint32_t reg_port_data_1=0;

#ifdef VALIDATE_PARMS
    if(!portdata1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, PORT_DATA_1, reg_port_data_1);

    *portdata1 = RU_FIELD_GET(0, WAN_XXVIF, PORT_DATA_1, PORTDATA1, reg_port_data_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_2_set(uint32_t portdata2)
{
    uint32_t reg_port_data_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_port_data_2 = RU_FIELD_SET(0, WAN_XXVIF, PORT_DATA_2, PORTDATA2, reg_port_data_2, portdata2);

    RU_REG_WRITE(0, WAN_XXVIF, PORT_DATA_2, reg_port_data_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_2_get(uint32_t *portdata2)
{
    uint32_t reg_port_data_2=0;

#ifdef VALIDATE_PARMS
    if(!portdata2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, PORT_DATA_2, reg_port_data_2);

    *portdata2 = RU_FIELD_GET(0, WAN_XXVIF, PORT_DATA_2, PORTDATA2, reg_port_data_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_3_set(uint32_t portdata3)
{
    uint32_t reg_port_data_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_port_data_3 = RU_FIELD_SET(0, WAN_XXVIF, PORT_DATA_3, PORTDATA3, reg_port_data_3, portdata3);

    RU_REG_WRITE(0, WAN_XXVIF, PORT_DATA_3, reg_port_data_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_3_get(uint32_t *portdata3)
{
    uint32_t reg_port_data_3=0;

#ifdef VALIDATE_PARMS
    if(!portdata3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, PORT_DATA_3, reg_port_data_3);

    *portdata3 = RU_FIELD_GET(0, WAN_XXVIF, PORT_DATA_3, PORTDATA3, reg_port_data_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_4_set(uint32_t portdata4)
{
    uint32_t reg_port_data_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_port_data_4 = RU_FIELD_SET(0, WAN_XXVIF, PORT_DATA_4, PORTDATA4, reg_port_data_4, portdata4);

    RU_REG_WRITE(0, WAN_XXVIF, PORT_DATA_4, reg_port_data_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_4_get(uint32_t *portdata4)
{
    uint32_t reg_port_data_4=0;

#ifdef VALIDATE_PARMS
    if(!portdata4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, PORT_DATA_4, reg_port_data_4);

    *portdata4 = RU_FIELD_GET(0, WAN_XXVIF, PORT_DATA_4, PORTDATA4, reg_port_data_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_5_set(uint32_t portdata5)
{
    uint32_t reg_port_data_5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_port_data_5 = RU_FIELD_SET(0, WAN_XXVIF, PORT_DATA_5, PORTDATA5, reg_port_data_5, portdata5);

    RU_REG_WRITE(0, WAN_XXVIF, PORT_DATA_5, reg_port_data_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_5_get(uint32_t *portdata5)
{
    uint32_t reg_port_data_5=0;

#ifdef VALIDATE_PARMS
    if(!portdata5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, PORT_DATA_5, reg_port_data_5);

    *portdata5 = RU_FIELD_GET(0, WAN_XXVIF, PORT_DATA_5, PORTDATA5, reg_port_data_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_6_set(uint32_t portdata6)
{
    uint32_t reg_port_data_6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_port_data_6 = RU_FIELD_SET(0, WAN_XXVIF, PORT_DATA_6, PORTDATA6, reg_port_data_6, portdata6);

    RU_REG_WRITE(0, WAN_XXVIF, PORT_DATA_6, reg_port_data_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_6_get(uint32_t *portdata6)
{
    uint32_t reg_port_data_6=0;

#ifdef VALIDATE_PARMS
    if(!portdata6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, PORT_DATA_6, reg_port_data_6);

    *portdata6 = RU_FIELD_GET(0, WAN_XXVIF, PORT_DATA_6, PORTDATA6, reg_port_data_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_7_set(uint32_t portdata7)
{
    uint32_t reg_port_data_7=0;

#ifdef VALIDATE_PARMS
#endif

    reg_port_data_7 = RU_FIELD_SET(0, WAN_XXVIF, PORT_DATA_7, PORTDATA7, reg_port_data_7, portdata7);

    RU_REG_WRITE(0, WAN_XXVIF, PORT_DATA_7, reg_port_data_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_7_get(uint32_t *portdata7)
{
    uint32_t reg_port_data_7=0;

#ifdef VALIDATE_PARMS
    if(!portdata7)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, PORT_DATA_7, reg_port_data_7);

    *portdata7 = RU_FIELD_GET(0, WAN_XXVIF, PORT_DATA_7, PORTDATA7, reg_port_data_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_macsec_set(uint16_t cfgmacsecethertype)
{
    uint32_t reg_macsec=0;

#ifdef VALIDATE_PARMS
#endif

    reg_macsec = RU_FIELD_SET(0, WAN_XXVIF, MACSEC, CFGMACSECETHERTYPE, reg_macsec, cfgmacsecethertype);

    RU_REG_WRITE(0, WAN_XXVIF, MACSEC, reg_macsec);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_macsec_get(uint16_t *cfgmacsecethertype)
{
    uint32_t reg_macsec=0;

#ifdef VALIDATE_PARMS
    if(!cfgmacsecethertype)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, MACSEC, reg_macsec);

    *cfgmacsecethertype = RU_FIELD_GET(0, WAN_XXVIF, MACSEC, CFGMACSECETHERTYPE, reg_macsec);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_xpn_xmt_offset_set(bdmf_boolean cfgendefcnt, uint16_t cfgxpnxmtoffset)
{
    uint32_t reg_xpn_xmt_offset=0;

#ifdef VALIDATE_PARMS
    if((cfgendefcnt >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xpn_xmt_offset = RU_FIELD_SET(0, WAN_XXVIF, XPN_XMT_OFFSET, CFGENDEFCNT, reg_xpn_xmt_offset, cfgendefcnt);
    reg_xpn_xmt_offset = RU_FIELD_SET(0, WAN_XXVIF, XPN_XMT_OFFSET, CFGXPNXMTOFFSET, reg_xpn_xmt_offset, cfgxpnxmtoffset);

    RU_REG_WRITE(0, WAN_XXVIF, XPN_XMT_OFFSET, reg_xpn_xmt_offset);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_xpn_xmt_offset_get(bdmf_boolean *cfgendefcnt, uint16_t *cfgxpnxmtoffset)
{
    uint32_t reg_xpn_xmt_offset=0;

#ifdef VALIDATE_PARMS
    if(!cfgendefcnt || !cfgxpnxmtoffset)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, XPN_XMT_OFFSET, reg_xpn_xmt_offset);

    *cfgendefcnt = RU_FIELD_GET(0, WAN_XXVIF, XPN_XMT_OFFSET, CFGENDEFCNT, reg_xpn_xmt_offset);
    *cfgxpnxmtoffset = RU_FIELD_GET(0, WAN_XXVIF, XPN_XMT_OFFSET, CFGXPNXMTOFFSET, reg_xpn_xmt_offset);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_xpn_timestamp_offset_set(uint32_t cfgxpnmpcptsoffset)
{
    uint32_t reg_xpn_timestamp_offset=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xpn_timestamp_offset = RU_FIELD_SET(0, WAN_XXVIF, XPN_TIMESTAMP_OFFSET, CFGXPNMPCPTSOFFSET, reg_xpn_timestamp_offset, cfgxpnmpcptsoffset);

    RU_REG_WRITE(0, WAN_XXVIF, XPN_TIMESTAMP_OFFSET, reg_xpn_timestamp_offset);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_xpn_timestamp_offset_get(uint32_t *cfgxpnmpcptsoffset)
{
    uint32_t reg_xpn_timestamp_offset=0;

#ifdef VALIDATE_PARMS
    if(!cfgxpnmpcptsoffset)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, XPN_TIMESTAMP_OFFSET, reg_xpn_timestamp_offset);

    *cfgxpnmpcptsoffset = RU_FIELD_GET(0, WAN_XXVIF, XPN_TIMESTAMP_OFFSET, CFGXPNMPCPTSOFFSET, reg_xpn_timestamp_offset);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_ts_jitter_thresh_set(uint32_t cfgtsjttrthresh)
{
    uint32_t reg_ts_jitter_thresh=0;

#ifdef VALIDATE_PARMS
    if((cfgtsjttrthresh >= _31BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ts_jitter_thresh = RU_FIELD_SET(0, WAN_XXVIF, TS_JITTER_THRESH, CFGTSJTTRTHRESH, reg_ts_jitter_thresh, cfgtsjttrthresh);

    RU_REG_WRITE(0, WAN_XXVIF, TS_JITTER_THRESH, reg_ts_jitter_thresh);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_ts_jitter_thresh_get(uint32_t *cfgtsjttrthresh)
{
    uint32_t reg_ts_jitter_thresh=0;

#ifdef VALIDATE_PARMS
    if(!cfgtsjttrthresh)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, TS_JITTER_THRESH, reg_ts_jitter_thresh);

    *cfgtsjttrthresh = RU_FIELD_GET(0, WAN_XXVIF, TS_JITTER_THRESH, CFGTSJTTRTHRESH, reg_ts_jitter_thresh);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_ts_update_set(uint16_t cfgtsfullupdthr, uint8_t cfgtsupdper)
{
    uint32_t reg_ts_update=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ts_update = RU_FIELD_SET(0, WAN_XXVIF, TS_UPDATE, CFGTSFULLUPDTHR, reg_ts_update, cfgtsfullupdthr);
    reg_ts_update = RU_FIELD_SET(0, WAN_XXVIF, TS_UPDATE, CFGTSUPDPER, reg_ts_update, cfgtsupdper);

    RU_REG_WRITE(0, WAN_XXVIF, TS_UPDATE, reg_ts_update);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_ts_update_get(uint16_t *cfgtsfullupdthr, uint8_t *cfgtsupdper)
{
    uint32_t reg_ts_update=0;

#ifdef VALIDATE_PARMS
    if(!cfgtsfullupdthr || !cfgtsupdper)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, TS_UPDATE, reg_ts_update);

    *cfgtsfullupdthr = RU_FIELD_GET(0, WAN_XXVIF, TS_UPDATE, CFGTSFULLUPDTHR, reg_ts_update);
    *cfgtsupdper = RU_FIELD_GET(0, WAN_XXVIF, TS_UPDATE, CFGTSUPDPER, reg_ts_update);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_discover_info_set(uint16_t cfgdiscinfofld)
{
    uint32_t reg_discover_info=0;

#ifdef VALIDATE_PARMS
#endif

    reg_discover_info = RU_FIELD_SET(0, WAN_XXVIF, DISCOVER_INFO, CFGDISCINFOFLD, reg_discover_info, cfgdiscinfofld);

    RU_REG_WRITE(0, WAN_XXVIF, DISCOVER_INFO, reg_discover_info);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_discover_info_get(uint16_t *cfgdiscinfofld)
{
    uint32_t reg_discover_info=0;

#ifdef VALIDATE_PARMS
    if(!cfgdiscinfofld)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, DISCOVER_INFO, reg_discover_info);

    *cfgdiscinfofld = RU_FIELD_GET(0, WAN_XXVIF, DISCOVER_INFO, CFGDISCINFOFLD, reg_discover_info);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_secrx_keynum_get(uint8_t link_idx, bdmf_boolean *keyStatRx)
{
    uint32_t reg_secrx_keynum=0;

#ifdef VALIDATE_PARMS
    if(!keyStatRx)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, SECRX_KEYNUM, reg_secrx_keynum);

    *keyStatRx = RDP_FIELD_GET(reg_secrx_keynum, (link_idx % 32) *1, 0x1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_secrx_encrypt_get(uint8_t link_idx, bdmf_boolean *enEncryptRx)
{
    uint32_t reg_secrx_encrypt=0;

#ifdef VALIDATE_PARMS
    if(!enEncryptRx)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, SECRX_ENCRYPT, reg_secrx_encrypt);

    *enEncryptRx = RDP_FIELD_GET(reg_secrx_encrypt, (link_idx % 32) *1, 0x1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_pmc_frame_rx_cnt_get(uint32_t *pmcrxframecnt)
{
    uint32_t reg_pmc_frame_rx_cnt=0;

#ifdef VALIDATE_PARMS
    if(!pmcrxframecnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, PMC_FRAME_RX_CNT, reg_pmc_frame_rx_cnt);

    *pmcrxframecnt = RU_FIELD_GET(0, WAN_XXVIF, PMC_FRAME_RX_CNT, PMCRXFRAMECNT, reg_pmc_frame_rx_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_pmc_byte_rx_cnt_get(uint32_t *pmcrxbytecnt)
{
    uint32_t reg_pmc_byte_rx_cnt=0;

#ifdef VALIDATE_PARMS
    if(!pmcrxbytecnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, PMC_BYTE_RX_CNT, reg_pmc_byte_rx_cnt);

    *pmcrxbytecnt = RU_FIELD_GET(0, WAN_XXVIF, PMC_BYTE_RX_CNT, PMCRXBYTECNT, reg_pmc_byte_rx_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_pmc_crc8_err_rx_cnt_get(uint32_t *pmcrxcrc8errcnt)
{
    uint32_t reg_pmc_crc8_err_rx_cnt=0;

#ifdef VALIDATE_PARMS
    if(!pmcrxcrc8errcnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, PMC_CRC8_ERR_RX_CNT, reg_pmc_crc8_err_rx_cnt);

    *pmcrxcrc8errcnt = RU_FIELD_GET(0, WAN_XXVIF, PMC_CRC8_ERR_RX_CNT, PMCRXCRC8ERRCNT, reg_pmc_crc8_err_rx_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_xpn_data_frm_cnt_get(uint32_t *xpndtframecnt)
{
    uint32_t reg_xpn_data_frm_cnt=0;

#ifdef VALIDATE_PARMS
    if(!xpndtframecnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, XPN_DATA_FRM_CNT, reg_xpn_data_frm_cnt);

    *xpndtframecnt = RU_FIELD_GET(0, WAN_XXVIF, XPN_DATA_FRM_CNT, XPNDTFRAMECNT, reg_xpn_data_frm_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_xpn_data_byte_cnt_get(uint32_t *xpndtbytecnt)
{
    uint32_t reg_xpn_data_byte_cnt=0;

#ifdef VALIDATE_PARMS
    if(!xpndtbytecnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, XPN_DATA_BYTE_CNT, reg_xpn_data_byte_cnt);

    *xpndtbytecnt = RU_FIELD_GET(0, WAN_XXVIF, XPN_DATA_BYTE_CNT, XPNDTBYTECNT, reg_xpn_data_byte_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_xpn_mpcp_frm_cnt_get(uint32_t *xpnmpcpframecnt)
{
    uint32_t reg_xpn_mpcp_frm_cnt=0;

#ifdef VALIDATE_PARMS
    if(!xpnmpcpframecnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, XPN_MPCP_FRM_CNT, reg_xpn_mpcp_frm_cnt);

    *xpnmpcpframecnt = RU_FIELD_GET(0, WAN_XXVIF, XPN_MPCP_FRM_CNT, XPNMPCPFRAMECNT, reg_xpn_mpcp_frm_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_xpn_oam_frm_cnt_get(uint32_t *xpnoamframecnt)
{
    uint32_t reg_xpn_oam_frm_cnt=0;

#ifdef VALIDATE_PARMS
    if(!xpnoamframecnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, XPN_OAM_FRM_CNT, reg_xpn_oam_frm_cnt);

    *xpnoamframecnt = RU_FIELD_GET(0, WAN_XXVIF, XPN_OAM_FRM_CNT, XPNOAMFRAMECNT, reg_xpn_oam_frm_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_xpn_oam_byte_cnt_get(uint32_t *xpnoambytecnt)
{
    uint32_t reg_xpn_oam_byte_cnt=0;

#ifdef VALIDATE_PARMS
    if(!xpnoambytecnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, XPN_OAM_BYTE_CNT, reg_xpn_oam_byte_cnt);

    *xpnoambytecnt = RU_FIELD_GET(0, WAN_XXVIF, XPN_OAM_BYTE_CNT, XPNOAMBYTECNT, reg_xpn_oam_byte_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_abort_frm_cnt_get(uint32_t *secrxabortfrmcnt)
{
    uint32_t reg_sec_abort_frm_cnt=0;

#ifdef VALIDATE_PARMS
    if(!secrxabortfrmcnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, SEC_ABORT_FRM_CNT, reg_sec_abort_frm_cnt);

    *secrxabortfrmcnt = RU_FIELD_GET(0, WAN_XXVIF, SEC_ABORT_FRM_CNT, SECRXABORTFRMCNT, reg_sec_abort_frm_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_llid_set(uint8_t llid_idx, uint32_t cfgonullid0)
{
    uint32_t reg_llid=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32) ||
       (cfgonullid0 >= _19BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_llid = RU_FIELD_SET(0, WAN_XXVIF, LLID, CFGONULLID0, reg_llid, cfgonullid0);

    RU_REG_RAM_WRITE(0, llid_idx, WAN_XXVIF, LLID, reg_llid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_llid_get(uint8_t llid_idx, uint32_t *cfgonullid0)
{
    uint32_t reg_llid=0;

#ifdef VALIDATE_PARMS
    if(!cfgonullid0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, WAN_XXVIF, LLID, reg_llid);

    *cfgonullid0 = RU_FIELD_GET(0, WAN_XXVIF, LLID, CFGONULLID0, reg_llid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_transport_time_set(uint32_t cftransporttime)
{
    uint32_t reg_transport_time=0;

#ifdef VALIDATE_PARMS
#endif

    reg_transport_time = RU_FIELD_SET(0, WAN_XXVIF, TRANSPORT_TIME, CFTRANSPORTTIME, reg_transport_time, cftransporttime);

    RU_REG_WRITE(0, WAN_XXVIF, TRANSPORT_TIME, reg_transport_time);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_transport_time_get(uint32_t *cftransporttime)
{
    uint32_t reg_transport_time=0;

#ifdef VALIDATE_PARMS
    if(!cftransporttime)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, TRANSPORT_TIME, reg_transport_time);

    *cftransporttime = RU_FIELD_GET(0, WAN_XXVIF, TRANSPORT_TIME, CFTRANSPORTTIME, reg_transport_time);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_mpcp_time_get(uint32_t *curmpcpts)
{
    uint32_t reg_mpcp_time=0;

#ifdef VALIDATE_PARMS
    if(!curmpcpts)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, MPCP_TIME, reg_mpcp_time);

    *curmpcpts = RU_FIELD_GET(0, WAN_XXVIF, MPCP_TIME, CURMPCPTS, reg_mpcp_time);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_pmctx_ctl_set(bdmf_boolean cfgennowaitmpcpupd, bdmf_boolean cfgenidledscrd, bdmf_boolean cfgengtxmttime)
{
    uint32_t reg_pmctx_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfgennowaitmpcpupd >= _1BITS_MAX_VAL_) ||
       (cfgenidledscrd >= _1BITS_MAX_VAL_) ||
       (cfgengtxmttime >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_pmctx_ctl = RU_FIELD_SET(0, WAN_XXVIF, PMCTX_CTL, CFGENNOWAITMPCPUPD, reg_pmctx_ctl, cfgennowaitmpcpupd);
    reg_pmctx_ctl = RU_FIELD_SET(0, WAN_XXVIF, PMCTX_CTL, CFGENIDLEDSCRD, reg_pmctx_ctl, cfgenidledscrd);
    reg_pmctx_ctl = RU_FIELD_SET(0, WAN_XXVIF, PMCTX_CTL, CFGENGTXMTTIME, reg_pmctx_ctl, cfgengtxmttime);

    RU_REG_WRITE(0, WAN_XXVIF, PMCTX_CTL, reg_pmctx_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_pmctx_ctl_get(bdmf_boolean *cfgennowaitmpcpupd, bdmf_boolean *cfgenidledscrd, bdmf_boolean *cfgengtxmttime)
{
    uint32_t reg_pmctx_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfgennowaitmpcpupd || !cfgenidledscrd || !cfgengtxmttime)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, PMCTX_CTL, reg_pmctx_ctl);

    *cfgennowaitmpcpupd = RU_FIELD_GET(0, WAN_XXVIF, PMCTX_CTL, CFGENNOWAITMPCPUPD, reg_pmctx_ctl);
    *cfgenidledscrd = RU_FIELD_GET(0, WAN_XXVIF, PMCTX_CTL, CFGENIDLEDSCRD, reg_pmctx_ctl);
    *cfgengtxmttime = RU_FIELD_GET(0, WAN_XXVIF, PMCTX_CTL, CFGENGTXMTTIME, reg_pmctx_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_ctl_set(const wan_xxvif_sec_ctl *sec_ctl)
{
    uint32_t reg_sec_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sec_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sec_ctl->cfg_macsec_xpn_tx >= _1BITS_MAX_VAL_) ||
       (sec_ctl->cfg_macsec_xpn_rx >= _1BITS_MAX_VAL_) ||
       (sec_ctl->cfgenaes_256_tx >= _1BITS_MAX_VAL_) ||
       (sec_ctl->cfgenaes_256_rx >= _1BITS_MAX_VAL_) ||
       (sec_ctl->cfgdisp2pdnindexmap >= _1BITS_MAX_VAL_) ||
       (sec_ctl->cfgdisp2pupindexmap >= _1BITS_MAX_VAL_) ||
       (sec_ctl->cfgdismpcpmux4encrptmpcp >= _1BITS_MAX_VAL_) ||
       (sec_ctl->cfgkeynum_4_an_3 >= _1BITS_MAX_VAL_) ||
       (sec_ctl->cfgkeynum_4_an_2 >= _1BITS_MAX_VAL_) ||
       (sec_ctl->cfgkeynum_4_an_1 >= _1BITS_MAX_VAL_) ||
       (sec_ctl->cfgkeynum_4_an_0 >= _1BITS_MAX_VAL_) ||
       (sec_ctl->cfgenzeroohmpcpcorrect >= _1BITS_MAX_VAL_) ||
       (sec_ctl->cfgsecrxenshortlen >= _1BITS_MAX_VAL_) ||
       (sec_ctl->cfgensectxfakeaes >= _1BITS_MAX_VAL_) ||
       (sec_ctl->cfgensecrxfakeaes >= _1BITS_MAX_VAL_) ||
       (sec_ctl->cfgsecrxenpktnumrlovr >= _1BITS_MAX_VAL_) ||
       (sec_ctl->cfgsectxenpktnumrlovr >= _1BITS_MAX_VAL_) ||
       (sec_ctl->cfgenaereplayprct >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sec_ctl = RU_FIELD_SET(0, WAN_XXVIF, SEC_CTL, CFG_MACSEC_XPN_TX, reg_sec_ctl, sec_ctl->cfg_macsec_xpn_tx);
    reg_sec_ctl = RU_FIELD_SET(0, WAN_XXVIF, SEC_CTL, CFG_MACSEC_XPN_RX, reg_sec_ctl, sec_ctl->cfg_macsec_xpn_rx);
    reg_sec_ctl = RU_FIELD_SET(0, WAN_XXVIF, SEC_CTL, CFGENAES_256_TX, reg_sec_ctl, sec_ctl->cfgenaes_256_tx);
    reg_sec_ctl = RU_FIELD_SET(0, WAN_XXVIF, SEC_CTL, CFGENAES_256_RX, reg_sec_ctl, sec_ctl->cfgenaes_256_rx);
    reg_sec_ctl = RU_FIELD_SET(0, WAN_XXVIF, SEC_CTL, CFGDISP2PDNINDEXMAP, reg_sec_ctl, sec_ctl->cfgdisp2pdnindexmap);
    reg_sec_ctl = RU_FIELD_SET(0, WAN_XXVIF, SEC_CTL, CFGDISP2PUPINDEXMAP, reg_sec_ctl, sec_ctl->cfgdisp2pupindexmap);
    reg_sec_ctl = RU_FIELD_SET(0, WAN_XXVIF, SEC_CTL, CFGDISMPCPMUX4ENCRPTMPCP, reg_sec_ctl, sec_ctl->cfgdismpcpmux4encrptmpcp);
    reg_sec_ctl = RU_FIELD_SET(0, WAN_XXVIF, SEC_CTL, CFGKEYNUM_4_AN_3, reg_sec_ctl, sec_ctl->cfgkeynum_4_an_3);
    reg_sec_ctl = RU_FIELD_SET(0, WAN_XXVIF, SEC_CTL, CFGKEYNUM_4_AN_2, reg_sec_ctl, sec_ctl->cfgkeynum_4_an_2);
    reg_sec_ctl = RU_FIELD_SET(0, WAN_XXVIF, SEC_CTL, CFGKEYNUM_4_AN_1, reg_sec_ctl, sec_ctl->cfgkeynum_4_an_1);
    reg_sec_ctl = RU_FIELD_SET(0, WAN_XXVIF, SEC_CTL, CFGKEYNUM_4_AN_0, reg_sec_ctl, sec_ctl->cfgkeynum_4_an_0);
    reg_sec_ctl = RU_FIELD_SET(0, WAN_XXVIF, SEC_CTL, CFGENZEROOHMPCPCORRECT, reg_sec_ctl, sec_ctl->cfgenzeroohmpcpcorrect);
    reg_sec_ctl = RU_FIELD_SET(0, WAN_XXVIF, SEC_CTL, CFGSECRXENSHORTLEN, reg_sec_ctl, sec_ctl->cfgsecrxenshortlen);
    reg_sec_ctl = RU_FIELD_SET(0, WAN_XXVIF, SEC_CTL, CFGENSECTXFAKEAES, reg_sec_ctl, sec_ctl->cfgensectxfakeaes);
    reg_sec_ctl = RU_FIELD_SET(0, WAN_XXVIF, SEC_CTL, CFGENSECRXFAKEAES, reg_sec_ctl, sec_ctl->cfgensecrxfakeaes);
    reg_sec_ctl = RU_FIELD_SET(0, WAN_XXVIF, SEC_CTL, CFGSECRXENPKTNUMRLOVR, reg_sec_ctl, sec_ctl->cfgsecrxenpktnumrlovr);
    reg_sec_ctl = RU_FIELD_SET(0, WAN_XXVIF, SEC_CTL, CFGSECTXENPKTNUMRLOVR, reg_sec_ctl, sec_ctl->cfgsectxenpktnumrlovr);
    reg_sec_ctl = RU_FIELD_SET(0, WAN_XXVIF, SEC_CTL, CFGENAEREPLAYPRCT, reg_sec_ctl, sec_ctl->cfgenaereplayprct);

    RU_REG_WRITE(0, WAN_XXVIF, SEC_CTL, reg_sec_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_ctl_get(wan_xxvif_sec_ctl *sec_ctl)
{
    uint32_t reg_sec_ctl=0;

#ifdef VALIDATE_PARMS
    if(!sec_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, SEC_CTL, reg_sec_ctl);

    sec_ctl->cfg_macsec_xpn_tx = RU_FIELD_GET(0, WAN_XXVIF, SEC_CTL, CFG_MACSEC_XPN_TX, reg_sec_ctl);
    sec_ctl->cfg_macsec_xpn_rx = RU_FIELD_GET(0, WAN_XXVIF, SEC_CTL, CFG_MACSEC_XPN_RX, reg_sec_ctl);
    sec_ctl->cfgenaes_256_tx = RU_FIELD_GET(0, WAN_XXVIF, SEC_CTL, CFGENAES_256_TX, reg_sec_ctl);
    sec_ctl->cfgenaes_256_rx = RU_FIELD_GET(0, WAN_XXVIF, SEC_CTL, CFGENAES_256_RX, reg_sec_ctl);
    sec_ctl->cfgdisp2pdnindexmap = RU_FIELD_GET(0, WAN_XXVIF, SEC_CTL, CFGDISP2PDNINDEXMAP, reg_sec_ctl);
    sec_ctl->cfgdisp2pupindexmap = RU_FIELD_GET(0, WAN_XXVIF, SEC_CTL, CFGDISP2PUPINDEXMAP, reg_sec_ctl);
    sec_ctl->cfgdismpcpmux4encrptmpcp = RU_FIELD_GET(0, WAN_XXVIF, SEC_CTL, CFGDISMPCPMUX4ENCRPTMPCP, reg_sec_ctl);
    sec_ctl->cfgkeynum_4_an_3 = RU_FIELD_GET(0, WAN_XXVIF, SEC_CTL, CFGKEYNUM_4_AN_3, reg_sec_ctl);
    sec_ctl->cfgkeynum_4_an_2 = RU_FIELD_GET(0, WAN_XXVIF, SEC_CTL, CFGKEYNUM_4_AN_2, reg_sec_ctl);
    sec_ctl->cfgkeynum_4_an_1 = RU_FIELD_GET(0, WAN_XXVIF, SEC_CTL, CFGKEYNUM_4_AN_1, reg_sec_ctl);
    sec_ctl->cfgkeynum_4_an_0 = RU_FIELD_GET(0, WAN_XXVIF, SEC_CTL, CFGKEYNUM_4_AN_0, reg_sec_ctl);
    sec_ctl->cfgenzeroohmpcpcorrect = RU_FIELD_GET(0, WAN_XXVIF, SEC_CTL, CFGENZEROOHMPCPCORRECT, reg_sec_ctl);
    sec_ctl->cfgsecrxenshortlen = RU_FIELD_GET(0, WAN_XXVIF, SEC_CTL, CFGSECRXENSHORTLEN, reg_sec_ctl);
    sec_ctl->cfgensectxfakeaes = RU_FIELD_GET(0, WAN_XXVIF, SEC_CTL, CFGENSECTXFAKEAES, reg_sec_ctl);
    sec_ctl->cfgensecrxfakeaes = RU_FIELD_GET(0, WAN_XXVIF, SEC_CTL, CFGENSECRXFAKEAES, reg_sec_ctl);
    sec_ctl->cfgsecrxenpktnumrlovr = RU_FIELD_GET(0, WAN_XXVIF, SEC_CTL, CFGSECRXENPKTNUMRLOVR, reg_sec_ctl);
    sec_ctl->cfgsectxenpktnumrlovr = RU_FIELD_GET(0, WAN_XXVIF, SEC_CTL, CFGSECTXENPKTNUMRLOVR, reg_sec_ctl);
    sec_ctl->cfgenaereplayprct = RU_FIELD_GET(0, WAN_XXVIF, SEC_CTL, CFGENAEREPLAYPRCT, reg_sec_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_ae_pktnum_window_set(uint32_t cfgaepktnumwnd)
{
    uint32_t reg_ae_pktnum_window=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ae_pktnum_window = RU_FIELD_SET(0, WAN_XXVIF, AE_PKTNUM_WINDOW, CFGAEPKTNUMWND, reg_ae_pktnum_window, cfgaepktnumwnd);

    RU_REG_WRITE(0, WAN_XXVIF, AE_PKTNUM_WINDOW, reg_ae_pktnum_window);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_ae_pktnum_window_get(uint32_t *cfgaepktnumwnd)
{
    uint32_t reg_ae_pktnum_window=0;

#ifdef VALIDATE_PARMS
    if(!cfgaepktnumwnd)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, AE_PKTNUM_WINDOW, reg_ae_pktnum_window);

    *cfgaepktnumwnd = RU_FIELD_GET(0, WAN_XXVIF, AE_PKTNUM_WINDOW, CFGAEPKTNUMWND, reg_ae_pktnum_window);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_ae_pktnum_thresh_set(uint32_t cfgpktnummaxthresh)
{
    uint32_t reg_ae_pktnum_thresh=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ae_pktnum_thresh = RU_FIELD_SET(0, WAN_XXVIF, AE_PKTNUM_THRESH, CFGPKTNUMMAXTHRESH, reg_ae_pktnum_thresh, cfgpktnummaxthresh);

    RU_REG_WRITE(0, WAN_XXVIF, AE_PKTNUM_THRESH, reg_ae_pktnum_thresh);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_ae_pktnum_thresh_get(uint32_t *cfgpktnummaxthresh)
{
    uint32_t reg_ae_pktnum_thresh=0;

#ifdef VALIDATE_PARMS
    if(!cfgpktnummaxthresh)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, AE_PKTNUM_THRESH, reg_ae_pktnum_thresh);

    *cfgpktnummaxthresh = RU_FIELD_GET(0, WAN_XXVIF, AE_PKTNUM_THRESH, CFGPKTNUMMAXTHRESH, reg_ae_pktnum_thresh);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sectx_keynum_get(uint8_t link_idx, bdmf_boolean *keyNumTx)
{
    uint32_t reg_sectx_keynum=0;

#ifdef VALIDATE_PARMS
    if(!keyNumTx)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, SECTX_KEYNUM, reg_sectx_keynum);

    *keyNumTx = RDP_FIELD_GET(reg_sectx_keynum, (link_idx % 32) *1, 0x1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sectx_encrypt_get(uint8_t link_idx, bdmf_boolean *enEncryptTx)
{
    uint32_t reg_sectx_encrypt=0;

#ifdef VALIDATE_PARMS
    if(!enEncryptTx)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, SECTX_ENCRYPT, reg_sectx_encrypt);

    *enEncryptTx = RDP_FIELD_GET(reg_sectx_encrypt, (link_idx % 32) *1, 0x1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_ae_pktnum_stat_get(uint8_t *sectxindxwtpktnummax, uint8_t *secrxindxwtpktnumabort)
{
    uint32_t reg_ae_pktnum_stat=0;

#ifdef VALIDATE_PARMS
    if(!sectxindxwtpktnummax || !secrxindxwtpktnumabort)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, AE_PKTNUM_STAT, reg_ae_pktnum_stat);

    *sectxindxwtpktnummax = RU_FIELD_GET(0, WAN_XXVIF, AE_PKTNUM_STAT, SECTXINDXWTPKTNUMMAX, reg_ae_pktnum_stat);
    *secrxindxwtpktnumabort = RU_FIELD_GET(0, WAN_XXVIF, AE_PKTNUM_STAT, SECRXINDXWTPKTNUMABORT, reg_ae_pktnum_stat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_burst_prelaunch_offset_set(uint32_t cfgburstprelaunchoffset)
{
    uint32_t reg_burst_prelaunch_offset=0;

#ifdef VALIDATE_PARMS
#endif

    reg_burst_prelaunch_offset = RU_FIELD_SET(0, WAN_XXVIF, BURST_PRELAUNCH_OFFSET, CFGBURSTPRELAUNCHOFFSET, reg_burst_prelaunch_offset, cfgburstprelaunchoffset);

    RU_REG_WRITE(0, WAN_XXVIF, BURST_PRELAUNCH_OFFSET, reg_burst_prelaunch_offset);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_burst_prelaunch_offset_get(uint32_t *cfgburstprelaunchoffset)
{
    uint32_t reg_burst_prelaunch_offset=0;

#ifdef VALIDATE_PARMS
    if(!cfgburstprelaunchoffset)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, BURST_PRELAUNCH_OFFSET, reg_burst_prelaunch_offset);

    *cfgburstprelaunchoffset = RU_FIELD_GET(0, WAN_XXVIF, BURST_PRELAUNCH_OFFSET, CFGBURSTPRELAUNCHOFFSET, reg_burst_prelaunch_offset);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_vlan_type_set(uint16_t cfgvlantype)
{
    uint32_t reg_vlan_type=0;

#ifdef VALIDATE_PARMS
#endif

    reg_vlan_type = RU_FIELD_SET(0, WAN_XXVIF, VLAN_TYPE, CFGVLANTYPE, reg_vlan_type, cfgvlantype);

    RU_REG_WRITE(0, WAN_XXVIF, VLAN_TYPE, reg_vlan_type);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_vlan_type_get(uint16_t *cfgvlantype)
{
    uint32_t reg_vlan_type=0;

#ifdef VALIDATE_PARMS
    if(!cfgvlantype)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, VLAN_TYPE, reg_vlan_type);

    *cfgvlantype = RU_FIELD_GET(0, WAN_XXVIF, VLAN_TYPE, CFGVLANTYPE, reg_vlan_type);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_en_set(uint32_t cfgp2pscien)
{
    uint32_t reg_p2p_ae_sci_en=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_en = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_EN, CFGP2PSCIEN, reg_p2p_ae_sci_en, cfgp2pscien);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_EN, reg_p2p_ae_sci_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_en_get(uint32_t *cfgp2pscien)
{
    uint32_t reg_p2p_ae_sci_en=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2pscien)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_EN, reg_p2p_ae_sci_en);

    *cfgp2pscien = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_EN, CFGP2PSCIEN, reg_p2p_ae_sci_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_0_set(uint32_t cfgp2psci_lo_0)
{
    uint32_t reg_p2p_ae_sci_lo_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_0 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_0, CFGP2PSCI_LO_0, reg_p2p_ae_sci_lo_0, cfgp2psci_lo_0);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_0, reg_p2p_ae_sci_lo_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_0_get(uint32_t *cfgp2psci_lo_0)
{
    uint32_t reg_p2p_ae_sci_lo_0=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_0, reg_p2p_ae_sci_lo_0);

    *cfgp2psci_lo_0 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_0, CFGP2PSCI_LO_0, reg_p2p_ae_sci_lo_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_0_set(uint32_t cfgp2psci_hi_0)
{
    uint32_t reg_p2p_ae_sci_hi_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_0 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_0, CFGP2PSCI_HI_0, reg_p2p_ae_sci_hi_0, cfgp2psci_hi_0);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_0, reg_p2p_ae_sci_hi_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_0_get(uint32_t *cfgp2psci_hi_0)
{
    uint32_t reg_p2p_ae_sci_hi_0=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_0, reg_p2p_ae_sci_hi_0);

    *cfgp2psci_hi_0 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_0, CFGP2PSCI_HI_0, reg_p2p_ae_sci_hi_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_1_set(uint32_t cfgp2psci_lo_1)
{
    uint32_t reg_p2p_ae_sci_lo_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_1 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_1, CFGP2PSCI_LO_1, reg_p2p_ae_sci_lo_1, cfgp2psci_lo_1);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_1, reg_p2p_ae_sci_lo_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_1_get(uint32_t *cfgp2psci_lo_1)
{
    uint32_t reg_p2p_ae_sci_lo_1=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_1, reg_p2p_ae_sci_lo_1);

    *cfgp2psci_lo_1 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_1, CFGP2PSCI_LO_1, reg_p2p_ae_sci_lo_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_1_set(uint32_t cfgp2psci_hi_1)
{
    uint32_t reg_p2p_ae_sci_hi_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_1 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_1, CFGP2PSCI_HI_1, reg_p2p_ae_sci_hi_1, cfgp2psci_hi_1);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_1, reg_p2p_ae_sci_hi_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_1_get(uint32_t *cfgp2psci_hi_1)
{
    uint32_t reg_p2p_ae_sci_hi_1=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_1, reg_p2p_ae_sci_hi_1);

    *cfgp2psci_hi_1 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_1, CFGP2PSCI_HI_1, reg_p2p_ae_sci_hi_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_2_set(uint32_t cfgp2psci_lo_2)
{
    uint32_t reg_p2p_ae_sci_lo_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_2 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_2, CFGP2PSCI_LO_2, reg_p2p_ae_sci_lo_2, cfgp2psci_lo_2);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_2, reg_p2p_ae_sci_lo_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_2_get(uint32_t *cfgp2psci_lo_2)
{
    uint32_t reg_p2p_ae_sci_lo_2=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_2, reg_p2p_ae_sci_lo_2);

    *cfgp2psci_lo_2 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_2, CFGP2PSCI_LO_2, reg_p2p_ae_sci_lo_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_2_set(uint32_t cfgp2psci_hi_2)
{
    uint32_t reg_p2p_ae_sci_hi_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_2 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_2, CFGP2PSCI_HI_2, reg_p2p_ae_sci_hi_2, cfgp2psci_hi_2);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_2, reg_p2p_ae_sci_hi_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_2_get(uint32_t *cfgp2psci_hi_2)
{
    uint32_t reg_p2p_ae_sci_hi_2=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_2, reg_p2p_ae_sci_hi_2);

    *cfgp2psci_hi_2 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_2, CFGP2PSCI_HI_2, reg_p2p_ae_sci_hi_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_3_set(uint32_t cfgp2psci_lo_3)
{
    uint32_t reg_p2p_ae_sci_lo_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_3 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_3, CFGP2PSCI_LO_3, reg_p2p_ae_sci_lo_3, cfgp2psci_lo_3);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_3, reg_p2p_ae_sci_lo_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_3_get(uint32_t *cfgp2psci_lo_3)
{
    uint32_t reg_p2p_ae_sci_lo_3=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_3, reg_p2p_ae_sci_lo_3);

    *cfgp2psci_lo_3 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_3, CFGP2PSCI_LO_3, reg_p2p_ae_sci_lo_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_3_set(uint32_t cfgp2psci_hi_3)
{
    uint32_t reg_p2p_ae_sci_hi_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_3 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_3, CFGP2PSCI_HI_3, reg_p2p_ae_sci_hi_3, cfgp2psci_hi_3);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_3, reg_p2p_ae_sci_hi_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_3_get(uint32_t *cfgp2psci_hi_3)
{
    uint32_t reg_p2p_ae_sci_hi_3=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_3, reg_p2p_ae_sci_hi_3);

    *cfgp2psci_hi_3 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_3, CFGP2PSCI_HI_3, reg_p2p_ae_sci_hi_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_4_set(uint32_t cfgp2psci_lo_4)
{
    uint32_t reg_p2p_ae_sci_lo_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_4 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_4, CFGP2PSCI_LO_4, reg_p2p_ae_sci_lo_4, cfgp2psci_lo_4);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_4, reg_p2p_ae_sci_lo_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_4_get(uint32_t *cfgp2psci_lo_4)
{
    uint32_t reg_p2p_ae_sci_lo_4=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_4, reg_p2p_ae_sci_lo_4);

    *cfgp2psci_lo_4 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_4, CFGP2PSCI_LO_4, reg_p2p_ae_sci_lo_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_4_set(uint32_t cfgp2psci_hi_4)
{
    uint32_t reg_p2p_ae_sci_hi_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_4 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_4, CFGP2PSCI_HI_4, reg_p2p_ae_sci_hi_4, cfgp2psci_hi_4);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_4, reg_p2p_ae_sci_hi_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_4_get(uint32_t *cfgp2psci_hi_4)
{
    uint32_t reg_p2p_ae_sci_hi_4=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_4, reg_p2p_ae_sci_hi_4);

    *cfgp2psci_hi_4 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_4, CFGP2PSCI_HI_4, reg_p2p_ae_sci_hi_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_5_set(uint32_t cfgp2psci_lo_5)
{
    uint32_t reg_p2p_ae_sci_lo_5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_5 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_5, CFGP2PSCI_LO_5, reg_p2p_ae_sci_lo_5, cfgp2psci_lo_5);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_5, reg_p2p_ae_sci_lo_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_5_get(uint32_t *cfgp2psci_lo_5)
{
    uint32_t reg_p2p_ae_sci_lo_5=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_5, reg_p2p_ae_sci_lo_5);

    *cfgp2psci_lo_5 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_5, CFGP2PSCI_LO_5, reg_p2p_ae_sci_lo_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_5_set(uint32_t cfgp2psci_hi_5)
{
    uint32_t reg_p2p_ae_sci_hi_5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_5 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_5, CFGP2PSCI_HI_5, reg_p2p_ae_sci_hi_5, cfgp2psci_hi_5);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_5, reg_p2p_ae_sci_hi_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_5_get(uint32_t *cfgp2psci_hi_5)
{
    uint32_t reg_p2p_ae_sci_hi_5=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_5, reg_p2p_ae_sci_hi_5);

    *cfgp2psci_hi_5 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_5, CFGP2PSCI_HI_5, reg_p2p_ae_sci_hi_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_6_set(uint32_t cfgp2psci_lo_6)
{
    uint32_t reg_p2p_ae_sci_lo_6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_6 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_6, CFGP2PSCI_LO_6, reg_p2p_ae_sci_lo_6, cfgp2psci_lo_6);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_6, reg_p2p_ae_sci_lo_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_6_get(uint32_t *cfgp2psci_lo_6)
{
    uint32_t reg_p2p_ae_sci_lo_6=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_6, reg_p2p_ae_sci_lo_6);

    *cfgp2psci_lo_6 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_6, CFGP2PSCI_LO_6, reg_p2p_ae_sci_lo_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_6_set(uint32_t cfgp2psci_hi_6)
{
    uint32_t reg_p2p_ae_sci_hi_6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_6 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_6, CFGP2PSCI_HI_6, reg_p2p_ae_sci_hi_6, cfgp2psci_hi_6);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_6, reg_p2p_ae_sci_hi_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_6_get(uint32_t *cfgp2psci_hi_6)
{
    uint32_t reg_p2p_ae_sci_hi_6=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_6, reg_p2p_ae_sci_hi_6);

    *cfgp2psci_hi_6 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_6, CFGP2PSCI_HI_6, reg_p2p_ae_sci_hi_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_7_set(uint32_t cfgp2psci_lo_7)
{
    uint32_t reg_p2p_ae_sci_lo_7=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_7 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_7, CFGP2PSCI_LO_7, reg_p2p_ae_sci_lo_7, cfgp2psci_lo_7);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_7, reg_p2p_ae_sci_lo_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_7_get(uint32_t *cfgp2psci_lo_7)
{
    uint32_t reg_p2p_ae_sci_lo_7=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_7)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_7, reg_p2p_ae_sci_lo_7);

    *cfgp2psci_lo_7 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_7, CFGP2PSCI_LO_7, reg_p2p_ae_sci_lo_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_7_set(uint32_t cfgp2psci_hi_7)
{
    uint32_t reg_p2p_ae_sci_hi_7=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_7 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_7, CFGP2PSCI_HI_7, reg_p2p_ae_sci_hi_7, cfgp2psci_hi_7);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_7, reg_p2p_ae_sci_hi_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_7_get(uint32_t *cfgp2psci_hi_7)
{
    uint32_t reg_p2p_ae_sci_hi_7=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_7)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_7, reg_p2p_ae_sci_hi_7);

    *cfgp2psci_hi_7 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_7, CFGP2PSCI_HI_7, reg_p2p_ae_sci_hi_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_8_set(uint32_t cfgp2psci_lo_8)
{
    uint32_t reg_p2p_ae_sci_lo_8=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_8 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_8, CFGP2PSCI_LO_8, reg_p2p_ae_sci_lo_8, cfgp2psci_lo_8);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_8, reg_p2p_ae_sci_lo_8);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_8_get(uint32_t *cfgp2psci_lo_8)
{
    uint32_t reg_p2p_ae_sci_lo_8=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_8)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_8, reg_p2p_ae_sci_lo_8);

    *cfgp2psci_lo_8 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_8, CFGP2PSCI_LO_8, reg_p2p_ae_sci_lo_8);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_8_set(uint32_t cfgp2psci_hi_8)
{
    uint32_t reg_p2p_ae_sci_hi_8=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_8 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_8, CFGP2PSCI_HI_8, reg_p2p_ae_sci_hi_8, cfgp2psci_hi_8);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_8, reg_p2p_ae_sci_hi_8);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_8_get(uint32_t *cfgp2psci_hi_8)
{
    uint32_t reg_p2p_ae_sci_hi_8=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_8)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_8, reg_p2p_ae_sci_hi_8);

    *cfgp2psci_hi_8 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_8, CFGP2PSCI_HI_8, reg_p2p_ae_sci_hi_8);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_9_set(uint32_t cfgp2psci_lo_9)
{
    uint32_t reg_p2p_ae_sci_lo_9=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_9 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_9, CFGP2PSCI_LO_9, reg_p2p_ae_sci_lo_9, cfgp2psci_lo_9);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_9, reg_p2p_ae_sci_lo_9);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_9_get(uint32_t *cfgp2psci_lo_9)
{
    uint32_t reg_p2p_ae_sci_lo_9=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_9)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_9, reg_p2p_ae_sci_lo_9);

    *cfgp2psci_lo_9 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_9, CFGP2PSCI_LO_9, reg_p2p_ae_sci_lo_9);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_9_set(uint32_t cfgp2psci_hi_9)
{
    uint32_t reg_p2p_ae_sci_hi_9=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_9 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_9, CFGP2PSCI_HI_9, reg_p2p_ae_sci_hi_9, cfgp2psci_hi_9);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_9, reg_p2p_ae_sci_hi_9);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_9_get(uint32_t *cfgp2psci_hi_9)
{
    uint32_t reg_p2p_ae_sci_hi_9=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_9)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_9, reg_p2p_ae_sci_hi_9);

    *cfgp2psci_hi_9 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_9, CFGP2PSCI_HI_9, reg_p2p_ae_sci_hi_9);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_10_set(uint32_t cfgp2psci_lo_10)
{
    uint32_t reg_p2p_ae_sci_lo_10=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_10 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_10, CFGP2PSCI_LO_10, reg_p2p_ae_sci_lo_10, cfgp2psci_lo_10);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_10, reg_p2p_ae_sci_lo_10);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_10_get(uint32_t *cfgp2psci_lo_10)
{
    uint32_t reg_p2p_ae_sci_lo_10=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_10)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_10, reg_p2p_ae_sci_lo_10);

    *cfgp2psci_lo_10 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_10, CFGP2PSCI_LO_10, reg_p2p_ae_sci_lo_10);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_10_set(uint32_t cfgp2psci_hi_10)
{
    uint32_t reg_p2p_ae_sci_hi_10=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_10 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_10, CFGP2PSCI_HI_10, reg_p2p_ae_sci_hi_10, cfgp2psci_hi_10);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_10, reg_p2p_ae_sci_hi_10);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_10_get(uint32_t *cfgp2psci_hi_10)
{
    uint32_t reg_p2p_ae_sci_hi_10=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_10)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_10, reg_p2p_ae_sci_hi_10);

    *cfgp2psci_hi_10 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_10, CFGP2PSCI_HI_10, reg_p2p_ae_sci_hi_10);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_11_set(uint32_t cfgp2psci_lo_11)
{
    uint32_t reg_p2p_ae_sci_lo_11=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_11 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_11, CFGP2PSCI_LO_11, reg_p2p_ae_sci_lo_11, cfgp2psci_lo_11);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_11, reg_p2p_ae_sci_lo_11);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_11_get(uint32_t *cfgp2psci_lo_11)
{
    uint32_t reg_p2p_ae_sci_lo_11=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_11)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_11, reg_p2p_ae_sci_lo_11);

    *cfgp2psci_lo_11 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_11, CFGP2PSCI_LO_11, reg_p2p_ae_sci_lo_11);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_11_set(uint32_t cfgp2psci_hi_11)
{
    uint32_t reg_p2p_ae_sci_hi_11=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_11 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_11, CFGP2PSCI_HI_11, reg_p2p_ae_sci_hi_11, cfgp2psci_hi_11);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_11, reg_p2p_ae_sci_hi_11);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_11_get(uint32_t *cfgp2psci_hi_11)
{
    uint32_t reg_p2p_ae_sci_hi_11=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_11)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_11, reg_p2p_ae_sci_hi_11);

    *cfgp2psci_hi_11 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_11, CFGP2PSCI_HI_11, reg_p2p_ae_sci_hi_11);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_12_set(uint32_t cfgp2psci_lo_12)
{
    uint32_t reg_p2p_ae_sci_lo_12=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_12 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_12, CFGP2PSCI_LO_12, reg_p2p_ae_sci_lo_12, cfgp2psci_lo_12);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_12, reg_p2p_ae_sci_lo_12);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_12_get(uint32_t *cfgp2psci_lo_12)
{
    uint32_t reg_p2p_ae_sci_lo_12=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_12)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_12, reg_p2p_ae_sci_lo_12);

    *cfgp2psci_lo_12 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_12, CFGP2PSCI_LO_12, reg_p2p_ae_sci_lo_12);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_12_set(uint32_t cfgp2psci_hi_12)
{
    uint32_t reg_p2p_ae_sci_hi_12=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_12 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_12, CFGP2PSCI_HI_12, reg_p2p_ae_sci_hi_12, cfgp2psci_hi_12);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_12, reg_p2p_ae_sci_hi_12);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_12_get(uint32_t *cfgp2psci_hi_12)
{
    uint32_t reg_p2p_ae_sci_hi_12=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_12)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_12, reg_p2p_ae_sci_hi_12);

    *cfgp2psci_hi_12 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_12, CFGP2PSCI_HI_12, reg_p2p_ae_sci_hi_12);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_13_set(uint32_t cfgp2psci_lo_13)
{
    uint32_t reg_p2p_ae_sci_lo_13=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_13 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_13, CFGP2PSCI_LO_13, reg_p2p_ae_sci_lo_13, cfgp2psci_lo_13);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_13, reg_p2p_ae_sci_lo_13);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_13_get(uint32_t *cfgp2psci_lo_13)
{
    uint32_t reg_p2p_ae_sci_lo_13=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_13)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_13, reg_p2p_ae_sci_lo_13);

    *cfgp2psci_lo_13 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_13, CFGP2PSCI_LO_13, reg_p2p_ae_sci_lo_13);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_13_set(uint32_t cfgp2psci_hi_13)
{
    uint32_t reg_p2p_ae_sci_hi_13=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_13 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_13, CFGP2PSCI_HI_13, reg_p2p_ae_sci_hi_13, cfgp2psci_hi_13);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_13, reg_p2p_ae_sci_hi_13);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_13_get(uint32_t *cfgp2psci_hi_13)
{
    uint32_t reg_p2p_ae_sci_hi_13=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_13)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_13, reg_p2p_ae_sci_hi_13);

    *cfgp2psci_hi_13 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_13, CFGP2PSCI_HI_13, reg_p2p_ae_sci_hi_13);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_14_set(uint32_t cfgp2psci_lo_14)
{
    uint32_t reg_p2p_ae_sci_lo_14=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_14 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_14, CFGP2PSCI_LO_14, reg_p2p_ae_sci_lo_14, cfgp2psci_lo_14);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_14, reg_p2p_ae_sci_lo_14);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_14_get(uint32_t *cfgp2psci_lo_14)
{
    uint32_t reg_p2p_ae_sci_lo_14=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_14)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_14, reg_p2p_ae_sci_lo_14);

    *cfgp2psci_lo_14 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_14, CFGP2PSCI_LO_14, reg_p2p_ae_sci_lo_14);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_14_set(uint32_t cfgp2psci_hi_14)
{
    uint32_t reg_p2p_ae_sci_hi_14=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_14 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_14, CFGP2PSCI_HI_14, reg_p2p_ae_sci_hi_14, cfgp2psci_hi_14);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_14, reg_p2p_ae_sci_hi_14);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_14_get(uint32_t *cfgp2psci_hi_14)
{
    uint32_t reg_p2p_ae_sci_hi_14=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_14)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_14, reg_p2p_ae_sci_hi_14);

    *cfgp2psci_hi_14 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_14, CFGP2PSCI_HI_14, reg_p2p_ae_sci_hi_14);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_15_set(uint32_t cfgp2psci_lo_15)
{
    uint32_t reg_p2p_ae_sci_lo_15=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_15 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_15, CFGP2PSCI_LO_15, reg_p2p_ae_sci_lo_15, cfgp2psci_lo_15);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_15, reg_p2p_ae_sci_lo_15);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_15_get(uint32_t *cfgp2psci_lo_15)
{
    uint32_t reg_p2p_ae_sci_lo_15=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_15)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_15, reg_p2p_ae_sci_lo_15);

    *cfgp2psci_lo_15 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_15, CFGP2PSCI_LO_15, reg_p2p_ae_sci_lo_15);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_15_set(uint32_t cfgp2psci_hi_15)
{
    uint32_t reg_p2p_ae_sci_hi_15=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_15 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_15, CFGP2PSCI_HI_15, reg_p2p_ae_sci_hi_15, cfgp2psci_hi_15);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_15, reg_p2p_ae_sci_hi_15);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_15_get(uint32_t *cfgp2psci_hi_15)
{
    uint32_t reg_p2p_ae_sci_hi_15=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_15)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_15, reg_p2p_ae_sci_hi_15);

    *cfgp2psci_hi_15 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_15, CFGP2PSCI_HI_15, reg_p2p_ae_sci_hi_15);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_secrx_keynum_1_get(uint8_t link_idx, bdmf_boolean *keyStatRx_Hi)
{
    uint32_t reg_secrx_keynum_1=0;

#ifdef VALIDATE_PARMS
    if(!keyStatRx_Hi)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, SECRX_KEYNUM_1, reg_secrx_keynum_1);

    *keyStatRx_Hi = RDP_FIELD_GET(reg_secrx_keynum_1, (link_idx % 32) *1, 0x1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_up_1588_ts_offset_lo_set(uint32_t cfgup1588tsoffset_lo)
{
    uint32_t reg_up_1588_ts_offset_lo=0;

#ifdef VALIDATE_PARMS
#endif

    reg_up_1588_ts_offset_lo = RU_FIELD_SET(0, WAN_XXVIF, UP_1588_TS_OFFSET_LO, CFGUP1588TSOFFSET_LO, reg_up_1588_ts_offset_lo, cfgup1588tsoffset_lo);

    RU_REG_WRITE(0, WAN_XXVIF, UP_1588_TS_OFFSET_LO, reg_up_1588_ts_offset_lo);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_up_1588_ts_offset_lo_get(uint32_t *cfgup1588tsoffset_lo)
{
    uint32_t reg_up_1588_ts_offset_lo=0;

#ifdef VALIDATE_PARMS
    if(!cfgup1588tsoffset_lo)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, UP_1588_TS_OFFSET_LO, reg_up_1588_ts_offset_lo);

    *cfgup1588tsoffset_lo = RU_FIELD_GET(0, WAN_XXVIF, UP_1588_TS_OFFSET_LO, CFGUP1588TSOFFSET_LO, reg_up_1588_ts_offset_lo);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_up_1588_ts_offset_hi_set(uint8_t cfgcmhoffset, uint16_t cfgup1588tsoffset_hi)
{
    uint32_t reg_up_1588_ts_offset_hi=0;

#ifdef VALIDATE_PARMS
#endif

    reg_up_1588_ts_offset_hi = RU_FIELD_SET(0, WAN_XXVIF, UP_1588_TS_OFFSET_HI, CFGCMHOFFSET, reg_up_1588_ts_offset_hi, cfgcmhoffset);
    reg_up_1588_ts_offset_hi = RU_FIELD_SET(0, WAN_XXVIF, UP_1588_TS_OFFSET_HI, CFGUP1588TSOFFSET_HI, reg_up_1588_ts_offset_hi, cfgup1588tsoffset_hi);

    RU_REG_WRITE(0, WAN_XXVIF, UP_1588_TS_OFFSET_HI, reg_up_1588_ts_offset_hi);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_up_1588_ts_offset_hi_get(uint8_t *cfgcmhoffset, uint16_t *cfgup1588tsoffset_hi)
{
    uint32_t reg_up_1588_ts_offset_hi=0;

#ifdef VALIDATE_PARMS
    if(!cfgcmhoffset || !cfgup1588tsoffset_hi)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, UP_1588_TS_OFFSET_HI, reg_up_1588_ts_offset_hi);

    *cfgcmhoffset = RU_FIELD_GET(0, WAN_XXVIF, UP_1588_TS_OFFSET_HI, CFGCMHOFFSET, reg_up_1588_ts_offset_hi);
    *cfgup1588tsoffset_hi = RU_FIELD_GET(0, WAN_XXVIF, UP_1588_TS_OFFSET_HI, CFGUP1588TSOFFSET_HI, reg_up_1588_ts_offset_hi);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_up_1588_two_step_ts_ctl_set(bdmf_boolean twostepffrd, uint8_t twostepffentries)
{
    uint32_t reg_up_1588_two_step_ts_ctl=0;

#ifdef VALIDATE_PARMS
    if((twostepffrd >= _1BITS_MAX_VAL_) ||
       (twostepffentries >= _3BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_up_1588_two_step_ts_ctl = RU_FIELD_SET(0, WAN_XXVIF, UP_1588_TWO_STEP_TS_CTL, TWOSTEPFFRD, reg_up_1588_two_step_ts_ctl, twostepffrd);
    reg_up_1588_two_step_ts_ctl = RU_FIELD_SET(0, WAN_XXVIF, UP_1588_TWO_STEP_TS_CTL, TWOSTEPFFENTRIES, reg_up_1588_two_step_ts_ctl, twostepffentries);

    RU_REG_WRITE(0, WAN_XXVIF, UP_1588_TWO_STEP_TS_CTL, reg_up_1588_two_step_ts_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_up_1588_two_step_ts_ctl_get(bdmf_boolean *twostepffrd, uint8_t *twostepffentries)
{
    uint32_t reg_up_1588_two_step_ts_ctl=0;

#ifdef VALIDATE_PARMS
    if(!twostepffrd || !twostepffentries)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, UP_1588_TWO_STEP_TS_CTL, reg_up_1588_two_step_ts_ctl);

    *twostepffrd = RU_FIELD_GET(0, WAN_XXVIF, UP_1588_TWO_STEP_TS_CTL, TWOSTEPFFRD, reg_up_1588_two_step_ts_ctl);
    *twostepffentries = RU_FIELD_GET(0, WAN_XXVIF, UP_1588_TWO_STEP_TS_CTL, TWOSTEPFFENTRIES, reg_up_1588_two_step_ts_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_up_1588_two_step_ts_value_lo_get(uint32_t *twosteptimestamp_lo)
{
    uint32_t reg_up_1588_two_step_ts_value_lo=0;

#ifdef VALIDATE_PARMS
    if(!twosteptimestamp_lo)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, UP_1588_TWO_STEP_TS_VALUE_LO, reg_up_1588_two_step_ts_value_lo);

    *twosteptimestamp_lo = RU_FIELD_GET(0, WAN_XXVIF, UP_1588_TWO_STEP_TS_VALUE_LO, TWOSTEPTIMESTAMP_LO, reg_up_1588_two_step_ts_value_lo);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_up_1588_two_step_ts_value_hi_get(uint16_t *twosteptimestamp_hi)
{
    uint32_t reg_up_1588_two_step_ts_value_hi=0;

#ifdef VALIDATE_PARMS
    if(!twosteptimestamp_hi)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, UP_1588_TWO_STEP_TS_VALUE_HI, reg_up_1588_two_step_ts_value_hi);

    *twosteptimestamp_hi = RU_FIELD_GET(0, WAN_XXVIF, UP_1588_TWO_STEP_TS_VALUE_HI, TWOSTEPTIMESTAMP_HI, reg_up_1588_two_step_ts_value_hi);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_tx_sp_set(uint16_t cfgspcnt)
{
    uint32_t reg_tx_sp=0;

#ifdef VALIDATE_PARMS
#endif

    reg_tx_sp = RU_FIELD_SET(0, WAN_XXVIF, TX_SP, CFGSPCNT, reg_tx_sp, cfgspcnt);

    RU_REG_WRITE(0, WAN_XXVIF, TX_SP, reg_tx_sp);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_tx_sp_get(uint16_t *cfgspcnt)
{
    uint32_t reg_tx_sp=0;

#ifdef VALIDATE_PARMS
    if(!cfgspcnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, TX_SP, reg_tx_sp);

    *cfgspcnt = RU_FIELD_GET(0, WAN_XXVIF, TX_SP, CFGSPCNT, reg_tx_sp);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_extra_ipg_set(uint8_t cfgextraipg)
{
    uint32_t reg_extra_ipg=0;

#ifdef VALIDATE_PARMS
    if((cfgextraipg >= _2BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_extra_ipg = RU_FIELD_SET(0, WAN_XXVIF, EXTRA_IPG, CFGEXTRAIPG, reg_extra_ipg, cfgextraipg);

    RU_REG_WRITE(0, WAN_XXVIF, EXTRA_IPG, reg_extra_ipg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_extra_ipg_get(uint8_t *cfgextraipg)
{
    uint32_t reg_extra_ipg=0;

#ifdef VALIDATE_PARMS
    if(!cfgextraipg)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, EXTRA_IPG, reg_extra_ipg);

    *cfgextraipg = RU_FIELD_GET(0, WAN_XXVIF, EXTRA_IPG, CFGEXTRAIPG, reg_extra_ipg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_mpcp_sync_threshold_set(uint32_t cfgmpcpsyncthresh)
{
    uint32_t reg_mpcp_sync_threshold=0;

#ifdef VALIDATE_PARMS
    if((cfgmpcpsyncthresh >= _31BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_mpcp_sync_threshold = RU_FIELD_SET(0, WAN_XXVIF, MPCP_SYNC_THRESHOLD, CFGMPCPSYNCTHRESH, reg_mpcp_sync_threshold, cfgmpcpsyncthresh);

    RU_REG_WRITE(0, WAN_XXVIF, MPCP_SYNC_THRESHOLD, reg_mpcp_sync_threshold);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_mpcp_sync_threshold_get(uint32_t *cfgmpcpsyncthresh)
{
    uint32_t reg_mpcp_sync_threshold=0;

#ifdef VALIDATE_PARMS
    if(!cfgmpcpsyncthresh)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, MPCP_SYNC_THRESHOLD, reg_mpcp_sync_threshold);

    *cfgmpcpsyncthresh = RU_FIELD_GET(0, WAN_XXVIF, MPCP_SYNC_THRESHOLD, CFGMPCPSYNCTHRESH, reg_mpcp_sync_threshold);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_sci_lo_set(uint32_t cfg_sci_lo)
{
    uint32_t reg_sec_sci_lo=0;

#ifdef VALIDATE_PARMS
#endif

    reg_sec_sci_lo = RU_FIELD_SET(0, WAN_XXVIF, SEC_SCI_LO, CFG_SCI_LO, reg_sec_sci_lo, cfg_sci_lo);

    RU_REG_WRITE(0, WAN_XXVIF, SEC_SCI_LO, reg_sec_sci_lo);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_sci_lo_get(uint32_t *cfg_sci_lo)
{
    uint32_t reg_sec_sci_lo=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sci_lo)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, SEC_SCI_LO, reg_sec_sci_lo);

    *cfg_sci_lo = RU_FIELD_GET(0, WAN_XXVIF, SEC_SCI_LO, CFG_SCI_LO, reg_sec_sci_lo);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_sci_hi_set(uint16_t cfg_sci_hi)
{
    uint32_t reg_sec_sci_hi=0;

#ifdef VALIDATE_PARMS
#endif

    reg_sec_sci_hi = RU_FIELD_SET(0, WAN_XXVIF, SEC_SCI_HI, CFG_SCI_HI, reg_sec_sci_hi, cfg_sci_hi);

    RU_REG_WRITE(0, WAN_XXVIF, SEC_SCI_HI, reg_sec_sci_hi);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_sci_hi_get(uint16_t *cfg_sci_hi)
{
    uint32_t reg_sec_sci_hi=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sci_hi)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, SEC_SCI_HI, reg_sec_sci_hi);

    *cfg_sci_hi = RU_FIELD_GET(0, WAN_XXVIF, SEC_SCI_HI, CFG_SCI_HI, reg_sec_sci_hi);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_zero_overhead_range_override_set(bdmf_boolean cfg_en_zoh_rng_override, uint32_t cfg_zoh_rng_override)
{
    uint32_t reg_zero_overhead_range_override=0;

#ifdef VALIDATE_PARMS
    if((cfg_en_zoh_rng_override >= _1BITS_MAX_VAL_) ||
       (cfg_zoh_rng_override >= _18BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_zero_overhead_range_override = RU_FIELD_SET(0, WAN_XXVIF, ZERO_OVERHEAD_RANGE_OVERRIDE, CFG_EN_ZOH_RNG_OVERRIDE, reg_zero_overhead_range_override, cfg_en_zoh_rng_override);
    reg_zero_overhead_range_override = RU_FIELD_SET(0, WAN_XXVIF, ZERO_OVERHEAD_RANGE_OVERRIDE, CFG_ZOH_RNG_OVERRIDE, reg_zero_overhead_range_override, cfg_zoh_rng_override);

    RU_REG_WRITE(0, WAN_XXVIF, ZERO_OVERHEAD_RANGE_OVERRIDE, reg_zero_overhead_range_override);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_zero_overhead_range_override_get(bdmf_boolean *cfg_en_zoh_rng_override, uint32_t *cfg_zoh_rng_override)
{
    uint32_t reg_zero_overhead_range_override=0;

#ifdef VALIDATE_PARMS
    if(!cfg_en_zoh_rng_override || !cfg_zoh_rng_override)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, ZERO_OVERHEAD_RANGE_OVERRIDE, reg_zero_overhead_range_override);

    *cfg_en_zoh_rng_override = RU_FIELD_GET(0, WAN_XXVIF, ZERO_OVERHEAD_RANGE_OVERRIDE, CFG_EN_ZOH_RNG_OVERRIDE, reg_zero_overhead_range_override);
    *cfg_zoh_rng_override = RU_FIELD_GET(0, WAN_XXVIF, ZERO_OVERHEAD_RANGE_OVERRIDE, CFG_ZOH_RNG_OVERRIDE, reg_zero_overhead_range_override);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_discovery_range_get(uint32_t *onu_range)
{
    uint32_t reg_discovery_range=0;

#ifdef VALIDATE_PARMS
    if(!onu_range)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, DISCOVERY_RANGE, reg_discovery_range);

    *onu_range = RU_FIELD_GET(0, WAN_XXVIF, DISCOVERY_RANGE, ONU_RANGE, reg_discovery_range);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_vlan_type_1_set(uint16_t cfgvlantype_1)
{
    uint32_t reg_vlan_type_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_vlan_type_1 = RU_FIELD_SET(0, WAN_XXVIF, VLAN_TYPE_1, CFGVLANTYPE_1, reg_vlan_type_1, cfgvlantype_1);

    RU_REG_WRITE(0, WAN_XXVIF, VLAN_TYPE_1, reg_vlan_type_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_vlan_type_1_get(uint16_t *cfgvlantype_1)
{
    uint32_t reg_vlan_type_1=0;

#ifdef VALIDATE_PARMS
    if(!cfgvlantype_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, VLAN_TYPE_1, reg_vlan_type_1);

    *cfgvlantype_1 = RU_FIELD_GET(0, WAN_XXVIF, VLAN_TYPE_1, CFGVLANTYPE_1, reg_vlan_type_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_manage_pkt_type_set(uint16_t cfgtxmanagetype)
{
    uint32_t reg_manage_pkt_type=0;

#ifdef VALIDATE_PARMS
#endif

    reg_manage_pkt_type = RU_FIELD_SET(0, WAN_XXVIF, MANAGE_PKT_TYPE, CFGTXMANAGETYPE, reg_manage_pkt_type, cfgtxmanagetype);

    RU_REG_WRITE(0, WAN_XXVIF, MANAGE_PKT_TYPE, reg_manage_pkt_type);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_manage_pkt_type_get(uint16_t *cfgtxmanagetype)
{
    uint32_t reg_manage_pkt_type=0;

#ifdef VALIDATE_PARMS
    if(!cfgtxmanagetype)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, MANAGE_PKT_TYPE, reg_manage_pkt_type);

    *cfgtxmanagetype = RU_FIELD_GET(0, WAN_XXVIF, MANAGE_PKT_TYPE, CFGTXMANAGETYPE, reg_manage_pkt_type);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_plid_set(uint16_t cfg_plid)
{
    uint32_t reg_plid=0;

#ifdef VALIDATE_PARMS
#endif

    reg_plid = RU_FIELD_SET(0, WAN_XXVIF, PLID, CFG_PLID, reg_plid, cfg_plid);

    RU_REG_WRITE(0, WAN_XXVIF, PLID, reg_plid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_plid_get(uint16_t *cfg_plid)
{
    uint32_t reg_plid=0;

#ifdef VALIDATE_PARMS
    if(!cfg_plid)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, PLID, reg_plid);

    *cfg_plid = RU_FIELD_GET(0, WAN_XXVIF, PLID, CFG_PLID, reg_plid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_xpn_mof_cnt_get(uint16_t *xpnmofframecnt)
{
    uint32_t reg_xpn_mof_cnt=0;

#ifdef VALIDATE_PARMS
    if(!xpnmofframecnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, XPN_MOF_CNT, reg_xpn_mof_cnt);

    *xpnmofframecnt = RU_FIELD_GET(0, WAN_XXVIF, XPN_MOF_CNT, XPNMOFFRAMECNT, reg_xpn_mof_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_8_set(uint32_t portdata8)
{
    uint32_t reg_port_data_8=0;

#ifdef VALIDATE_PARMS
#endif

    reg_port_data_8 = RU_FIELD_SET(0, WAN_XXVIF, PORT_DATA_8, PORTDATA8, reg_port_data_8, portdata8);

    RU_REG_WRITE(0, WAN_XXVIF, PORT_DATA_8, reg_port_data_8);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_8_get(uint32_t *portdata8)
{
    uint32_t reg_port_data_8=0;

#ifdef VALIDATE_PARMS
    if(!portdata8)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, PORT_DATA_8, reg_port_data_8);

    *portdata8 = RU_FIELD_GET(0, WAN_XXVIF, PORT_DATA_8, PORTDATA8, reg_port_data_8);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_9_set(uint32_t portdata9)
{
    uint32_t reg_port_data_9=0;

#ifdef VALIDATE_PARMS
#endif

    reg_port_data_9 = RU_FIELD_SET(0, WAN_XXVIF, PORT_DATA_9, PORTDATA9, reg_port_data_9, portdata9);

    RU_REG_WRITE(0, WAN_XXVIF, PORT_DATA_9, reg_port_data_9);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_9_get(uint32_t *portdata9)
{
    uint32_t reg_port_data_9=0;

#ifdef VALIDATE_PARMS
    if(!portdata9)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, PORT_DATA_9, reg_port_data_9);

    *portdata9 = RU_FIELD_GET(0, WAN_XXVIF, PORT_DATA_9, PORTDATA9, reg_port_data_9);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_10_set(uint32_t portdata10)
{
    uint32_t reg_port_data_10=0;

#ifdef VALIDATE_PARMS
#endif

    reg_port_data_10 = RU_FIELD_SET(0, WAN_XXVIF, PORT_DATA_10, PORTDATA10, reg_port_data_10, portdata10);

    RU_REG_WRITE(0, WAN_XXVIF, PORT_DATA_10, reg_port_data_10);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_port_data_10_get(uint32_t *portdata10)
{
    uint32_t reg_port_data_10=0;

#ifdef VALIDATE_PARMS
    if(!portdata10)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, PORT_DATA_10, reg_port_data_10);

    *portdata10 = RU_FIELD_GET(0, WAN_XXVIF, PORT_DATA_10, PORTDATA10, reg_port_data_10);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_tx_ssci_set(uint32_t cfg_macsec_xpn_tx_ssci)
{
    uint32_t reg_sec_tx_ssci=0;

#ifdef VALIDATE_PARMS
#endif

    reg_sec_tx_ssci = RU_FIELD_SET(0, WAN_XXVIF, SEC_TX_SSCI, CFG_MACSEC_XPN_TX_SSCI, reg_sec_tx_ssci, cfg_macsec_xpn_tx_ssci);

    RU_REG_WRITE(0, WAN_XXVIF, SEC_TX_SSCI, reg_sec_tx_ssci);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_tx_ssci_get(uint32_t *cfg_macsec_xpn_tx_ssci)
{
    uint32_t reg_sec_tx_ssci=0;

#ifdef VALIDATE_PARMS
    if(!cfg_macsec_xpn_tx_ssci)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, SEC_TX_SSCI, reg_sec_tx_ssci);

    *cfg_macsec_xpn_tx_ssci = RU_FIELD_GET(0, WAN_XXVIF, SEC_TX_SSCI, CFG_MACSEC_XPN_TX_SSCI, reg_sec_tx_ssci);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_tx_salt_0_set(uint32_t cfg_macsec_xpn_tx_salt_0)
{
    uint32_t reg_sec_tx_salt_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_sec_tx_salt_0 = RU_FIELD_SET(0, WAN_XXVIF, SEC_TX_SALT_0, CFG_MACSEC_XPN_TX_SALT_0, reg_sec_tx_salt_0, cfg_macsec_xpn_tx_salt_0);

    RU_REG_WRITE(0, WAN_XXVIF, SEC_TX_SALT_0, reg_sec_tx_salt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_tx_salt_0_get(uint32_t *cfg_macsec_xpn_tx_salt_0)
{
    uint32_t reg_sec_tx_salt_0=0;

#ifdef VALIDATE_PARMS
    if(!cfg_macsec_xpn_tx_salt_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, SEC_TX_SALT_0, reg_sec_tx_salt_0);

    *cfg_macsec_xpn_tx_salt_0 = RU_FIELD_GET(0, WAN_XXVIF, SEC_TX_SALT_0, CFG_MACSEC_XPN_TX_SALT_0, reg_sec_tx_salt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_tx_salt_1_set(uint32_t cfg_macsec_xpn_tx_salt_1)
{
    uint32_t reg_sec_tx_salt_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_sec_tx_salt_1 = RU_FIELD_SET(0, WAN_XXVIF, SEC_TX_SALT_1, CFG_MACSEC_XPN_TX_SALT_1, reg_sec_tx_salt_1, cfg_macsec_xpn_tx_salt_1);

    RU_REG_WRITE(0, WAN_XXVIF, SEC_TX_SALT_1, reg_sec_tx_salt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_tx_salt_1_get(uint32_t *cfg_macsec_xpn_tx_salt_1)
{
    uint32_t reg_sec_tx_salt_1=0;

#ifdef VALIDATE_PARMS
    if(!cfg_macsec_xpn_tx_salt_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, SEC_TX_SALT_1, reg_sec_tx_salt_1);

    *cfg_macsec_xpn_tx_salt_1 = RU_FIELD_GET(0, WAN_XXVIF, SEC_TX_SALT_1, CFG_MACSEC_XPN_TX_SALT_1, reg_sec_tx_salt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_tx_salt_2_set(uint32_t cfg_macsec_xpn_tx_salt_2)
{
    uint32_t reg_sec_tx_salt_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_sec_tx_salt_2 = RU_FIELD_SET(0, WAN_XXVIF, SEC_TX_SALT_2, CFG_MACSEC_XPN_TX_SALT_2, reg_sec_tx_salt_2, cfg_macsec_xpn_tx_salt_2);

    RU_REG_WRITE(0, WAN_XXVIF, SEC_TX_SALT_2, reg_sec_tx_salt_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_tx_salt_2_get(uint32_t *cfg_macsec_xpn_tx_salt_2)
{
    uint32_t reg_sec_tx_salt_2=0;

#ifdef VALIDATE_PARMS
    if(!cfg_macsec_xpn_tx_salt_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, SEC_TX_SALT_2, reg_sec_tx_salt_2);

    *cfg_macsec_xpn_tx_salt_2 = RU_FIELD_GET(0, WAN_XXVIF, SEC_TX_SALT_2, CFG_MACSEC_XPN_TX_SALT_2, reg_sec_tx_salt_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_rx_ssci_set(uint32_t cfg_macsec_xpn_rx_ssci)
{
    uint32_t reg_sec_rx_ssci=0;

#ifdef VALIDATE_PARMS
#endif

    reg_sec_rx_ssci = RU_FIELD_SET(0, WAN_XXVIF, SEC_RX_SSCI, CFG_MACSEC_XPN_RX_SSCI, reg_sec_rx_ssci, cfg_macsec_xpn_rx_ssci);

    RU_REG_WRITE(0, WAN_XXVIF, SEC_RX_SSCI, reg_sec_rx_ssci);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_rx_ssci_get(uint32_t *cfg_macsec_xpn_rx_ssci)
{
    uint32_t reg_sec_rx_ssci=0;

#ifdef VALIDATE_PARMS
    if(!cfg_macsec_xpn_rx_ssci)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, SEC_RX_SSCI, reg_sec_rx_ssci);

    *cfg_macsec_xpn_rx_ssci = RU_FIELD_GET(0, WAN_XXVIF, SEC_RX_SSCI, CFG_MACSEC_XPN_RX_SSCI, reg_sec_rx_ssci);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_rx_salt_0_set(uint32_t cfg_macsec_xpn_rx_salt_0)
{
    uint32_t reg_sec_rx_salt_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_sec_rx_salt_0 = RU_FIELD_SET(0, WAN_XXVIF, SEC_RX_SALT_0, CFG_MACSEC_XPN_RX_SALT_0, reg_sec_rx_salt_0, cfg_macsec_xpn_rx_salt_0);

    RU_REG_WRITE(0, WAN_XXVIF, SEC_RX_SALT_0, reg_sec_rx_salt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_rx_salt_0_get(uint32_t *cfg_macsec_xpn_rx_salt_0)
{
    uint32_t reg_sec_rx_salt_0=0;

#ifdef VALIDATE_PARMS
    if(!cfg_macsec_xpn_rx_salt_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, SEC_RX_SALT_0, reg_sec_rx_salt_0);

    *cfg_macsec_xpn_rx_salt_0 = RU_FIELD_GET(0, WAN_XXVIF, SEC_RX_SALT_0, CFG_MACSEC_XPN_RX_SALT_0, reg_sec_rx_salt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_rx_salt_1_set(uint32_t cfg_macsec_xpn_rx_salt_1)
{
    uint32_t reg_sec_rx_salt_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_sec_rx_salt_1 = RU_FIELD_SET(0, WAN_XXVIF, SEC_RX_SALT_1, CFG_MACSEC_XPN_RX_SALT_1, reg_sec_rx_salt_1, cfg_macsec_xpn_rx_salt_1);

    RU_REG_WRITE(0, WAN_XXVIF, SEC_RX_SALT_1, reg_sec_rx_salt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_rx_salt_1_get(uint32_t *cfg_macsec_xpn_rx_salt_1)
{
    uint32_t reg_sec_rx_salt_1=0;

#ifdef VALIDATE_PARMS
    if(!cfg_macsec_xpn_rx_salt_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, SEC_RX_SALT_1, reg_sec_rx_salt_1);

    *cfg_macsec_xpn_rx_salt_1 = RU_FIELD_GET(0, WAN_XXVIF, SEC_RX_SALT_1, CFG_MACSEC_XPN_RX_SALT_1, reg_sec_rx_salt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_rx_salt_2_set(uint32_t cfg_macsec_xpn_rx_salt_2)
{
    uint32_t reg_sec_rx_salt_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_sec_rx_salt_2 = RU_FIELD_SET(0, WAN_XXVIF, SEC_RX_SALT_2, CFG_MACSEC_XPN_RX_SALT_2, reg_sec_rx_salt_2, cfg_macsec_xpn_rx_salt_2);

    RU_REG_WRITE(0, WAN_XXVIF, SEC_RX_SALT_2, reg_sec_rx_salt_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_sec_rx_salt_2_get(uint32_t *cfg_macsec_xpn_rx_salt_2)
{
    uint32_t reg_sec_rx_salt_2=0;

#ifdef VALIDATE_PARMS
    if(!cfg_macsec_xpn_rx_salt_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, SEC_RX_SALT_2, reg_sec_rx_salt_2);

    *cfg_macsec_xpn_rx_salt_2 = RU_FIELD_GET(0, WAN_XXVIF, SEC_RX_SALT_2, CFG_MACSEC_XPN_RX_SALT_2, reg_sec_rx_salt_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_16_set(uint32_t cfgp2psci_lo_16)
{
    uint32_t reg_p2p_ae_sci_lo_16=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_16 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_16, CFGP2PSCI_LO_16, reg_p2p_ae_sci_lo_16, cfgp2psci_lo_16);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_16, reg_p2p_ae_sci_lo_16);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_16_get(uint32_t *cfgp2psci_lo_16)
{
    uint32_t reg_p2p_ae_sci_lo_16=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_16)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_16, reg_p2p_ae_sci_lo_16);

    *cfgp2psci_lo_16 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_16, CFGP2PSCI_LO_16, reg_p2p_ae_sci_lo_16);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_16_set(uint32_t cfgp2psci_hi_16)
{
    uint32_t reg_p2p_ae_sci_hi_16=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_16 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_16, CFGP2PSCI_HI_16, reg_p2p_ae_sci_hi_16, cfgp2psci_hi_16);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_16, reg_p2p_ae_sci_hi_16);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_16_get(uint32_t *cfgp2psci_hi_16)
{
    uint32_t reg_p2p_ae_sci_hi_16=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_16)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_16, reg_p2p_ae_sci_hi_16);

    *cfgp2psci_hi_16 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_16, CFGP2PSCI_HI_16, reg_p2p_ae_sci_hi_16);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_17_set(uint32_t cfgp2psci_lo_17)
{
    uint32_t reg_p2p_ae_sci_lo_17=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_17 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_17, CFGP2PSCI_LO_17, reg_p2p_ae_sci_lo_17, cfgp2psci_lo_17);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_17, reg_p2p_ae_sci_lo_17);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_17_get(uint32_t *cfgp2psci_lo_17)
{
    uint32_t reg_p2p_ae_sci_lo_17=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_17)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_17, reg_p2p_ae_sci_lo_17);

    *cfgp2psci_lo_17 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_17, CFGP2PSCI_LO_17, reg_p2p_ae_sci_lo_17);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_17_set(uint32_t cfgp2psci_hi_17)
{
    uint32_t reg_p2p_ae_sci_hi_17=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_17 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_17, CFGP2PSCI_HI_17, reg_p2p_ae_sci_hi_17, cfgp2psci_hi_17);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_17, reg_p2p_ae_sci_hi_17);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_17_get(uint32_t *cfgp2psci_hi_17)
{
    uint32_t reg_p2p_ae_sci_hi_17=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_17)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_17, reg_p2p_ae_sci_hi_17);

    *cfgp2psci_hi_17 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_17, CFGP2PSCI_HI_17, reg_p2p_ae_sci_hi_17);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_18_set(uint32_t cfgp2psci_lo_18)
{
    uint32_t reg_p2p_ae_sci_lo_18=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_18 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_18, CFGP2PSCI_LO_18, reg_p2p_ae_sci_lo_18, cfgp2psci_lo_18);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_18, reg_p2p_ae_sci_lo_18);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_18_get(uint32_t *cfgp2psci_lo_18)
{
    uint32_t reg_p2p_ae_sci_lo_18=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_18)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_18, reg_p2p_ae_sci_lo_18);

    *cfgp2psci_lo_18 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_18, CFGP2PSCI_LO_18, reg_p2p_ae_sci_lo_18);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_18_set(uint32_t cfgp2psci_hi_18)
{
    uint32_t reg_p2p_ae_sci_hi_18=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_18 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_18, CFGP2PSCI_HI_18, reg_p2p_ae_sci_hi_18, cfgp2psci_hi_18);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_18, reg_p2p_ae_sci_hi_18);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_18_get(uint32_t *cfgp2psci_hi_18)
{
    uint32_t reg_p2p_ae_sci_hi_18=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_18)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_18, reg_p2p_ae_sci_hi_18);

    *cfgp2psci_hi_18 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_18, CFGP2PSCI_HI_18, reg_p2p_ae_sci_hi_18);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_19_set(uint32_t cfgp2psci_lo_19)
{
    uint32_t reg_p2p_ae_sci_lo_19=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_19 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_19, CFGP2PSCI_LO_19, reg_p2p_ae_sci_lo_19, cfgp2psci_lo_19);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_19, reg_p2p_ae_sci_lo_19);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_19_get(uint32_t *cfgp2psci_lo_19)
{
    uint32_t reg_p2p_ae_sci_lo_19=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_19)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_19, reg_p2p_ae_sci_lo_19);

    *cfgp2psci_lo_19 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_19, CFGP2PSCI_LO_19, reg_p2p_ae_sci_lo_19);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_19_set(uint32_t cfgp2psci_hi_19)
{
    uint32_t reg_p2p_ae_sci_hi_19=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_19 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_19, CFGP2PSCI_HI_19, reg_p2p_ae_sci_hi_19, cfgp2psci_hi_19);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_19, reg_p2p_ae_sci_hi_19);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_19_get(uint32_t *cfgp2psci_hi_19)
{
    uint32_t reg_p2p_ae_sci_hi_19=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_19)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_19, reg_p2p_ae_sci_hi_19);

    *cfgp2psci_hi_19 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_19, CFGP2PSCI_HI_19, reg_p2p_ae_sci_hi_19);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_20_set(uint32_t cfgp2psci_lo_20)
{
    uint32_t reg_p2p_ae_sci_lo_20=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_20 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_20, CFGP2PSCI_LO_20, reg_p2p_ae_sci_lo_20, cfgp2psci_lo_20);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_20, reg_p2p_ae_sci_lo_20);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_20_get(uint32_t *cfgp2psci_lo_20)
{
    uint32_t reg_p2p_ae_sci_lo_20=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_20)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_20, reg_p2p_ae_sci_lo_20);

    *cfgp2psci_lo_20 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_20, CFGP2PSCI_LO_20, reg_p2p_ae_sci_lo_20);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_20_set(uint32_t cfgp2psci_hi_20)
{
    uint32_t reg_p2p_ae_sci_hi_20=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_20 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_20, CFGP2PSCI_HI_20, reg_p2p_ae_sci_hi_20, cfgp2psci_hi_20);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_20, reg_p2p_ae_sci_hi_20);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_20_get(uint32_t *cfgp2psci_hi_20)
{
    uint32_t reg_p2p_ae_sci_hi_20=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_20)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_20, reg_p2p_ae_sci_hi_20);

    *cfgp2psci_hi_20 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_20, CFGP2PSCI_HI_20, reg_p2p_ae_sci_hi_20);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_21_set(uint32_t cfgp2psci_lo_21)
{
    uint32_t reg_p2p_ae_sci_lo_21=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_21 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_21, CFGP2PSCI_LO_21, reg_p2p_ae_sci_lo_21, cfgp2psci_lo_21);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_21, reg_p2p_ae_sci_lo_21);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_21_get(uint32_t *cfgp2psci_lo_21)
{
    uint32_t reg_p2p_ae_sci_lo_21=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_21)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_21, reg_p2p_ae_sci_lo_21);

    *cfgp2psci_lo_21 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_21, CFGP2PSCI_LO_21, reg_p2p_ae_sci_lo_21);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_21_set(uint32_t cfgp2psci_hi_21)
{
    uint32_t reg_p2p_ae_sci_hi_21=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_21 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_21, CFGP2PSCI_HI_21, reg_p2p_ae_sci_hi_21, cfgp2psci_hi_21);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_21, reg_p2p_ae_sci_hi_21);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_21_get(uint32_t *cfgp2psci_hi_21)
{
    uint32_t reg_p2p_ae_sci_hi_21=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_21)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_21, reg_p2p_ae_sci_hi_21);

    *cfgp2psci_hi_21 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_21, CFGP2PSCI_HI_21, reg_p2p_ae_sci_hi_21);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_22_set(uint32_t cfgp2psci_lo_22)
{
    uint32_t reg_p2p_ae_sci_lo_22=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_22 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_22, CFGP2PSCI_LO_22, reg_p2p_ae_sci_lo_22, cfgp2psci_lo_22);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_22, reg_p2p_ae_sci_lo_22);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_22_get(uint32_t *cfgp2psci_lo_22)
{
    uint32_t reg_p2p_ae_sci_lo_22=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_22)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_22, reg_p2p_ae_sci_lo_22);

    *cfgp2psci_lo_22 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_22, CFGP2PSCI_LO_22, reg_p2p_ae_sci_lo_22);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_22_set(uint32_t cfgp2psci_hi_22)
{
    uint32_t reg_p2p_ae_sci_hi_22=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_22 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_22, CFGP2PSCI_HI_22, reg_p2p_ae_sci_hi_22, cfgp2psci_hi_22);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_22, reg_p2p_ae_sci_hi_22);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_22_get(uint32_t *cfgp2psci_hi_22)
{
    uint32_t reg_p2p_ae_sci_hi_22=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_22)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_22, reg_p2p_ae_sci_hi_22);

    *cfgp2psci_hi_22 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_22, CFGP2PSCI_HI_22, reg_p2p_ae_sci_hi_22);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_23_set(uint32_t cfgp2psci_lo_23)
{
    uint32_t reg_p2p_ae_sci_lo_23=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_23 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_23, CFGP2PSCI_LO_23, reg_p2p_ae_sci_lo_23, cfgp2psci_lo_23);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_23, reg_p2p_ae_sci_lo_23);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_23_get(uint32_t *cfgp2psci_lo_23)
{
    uint32_t reg_p2p_ae_sci_lo_23=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_23)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_23, reg_p2p_ae_sci_lo_23);

    *cfgp2psci_lo_23 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_23, CFGP2PSCI_LO_23, reg_p2p_ae_sci_lo_23);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_23_set(uint32_t cfgp2psci_hi_23)
{
    uint32_t reg_p2p_ae_sci_hi_23=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_23 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_23, CFGP2PSCI_HI_23, reg_p2p_ae_sci_hi_23, cfgp2psci_hi_23);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_23, reg_p2p_ae_sci_hi_23);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_23_get(uint32_t *cfgp2psci_hi_23)
{
    uint32_t reg_p2p_ae_sci_hi_23=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_23)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_23, reg_p2p_ae_sci_hi_23);

    *cfgp2psci_hi_23 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_23, CFGP2PSCI_HI_23, reg_p2p_ae_sci_hi_23);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_24_set(uint32_t cfgp2psci_lo_24)
{
    uint32_t reg_p2p_ae_sci_lo_24=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_24 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_24, CFGP2PSCI_LO_24, reg_p2p_ae_sci_lo_24, cfgp2psci_lo_24);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_24, reg_p2p_ae_sci_lo_24);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_24_get(uint32_t *cfgp2psci_lo_24)
{
    uint32_t reg_p2p_ae_sci_lo_24=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_24)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_24, reg_p2p_ae_sci_lo_24);

    *cfgp2psci_lo_24 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_24, CFGP2PSCI_LO_24, reg_p2p_ae_sci_lo_24);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_24_set(uint32_t cfgp2psci_hi_24)
{
    uint32_t reg_p2p_ae_sci_hi_24=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_24 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_24, CFGP2PSCI_HI_24, reg_p2p_ae_sci_hi_24, cfgp2psci_hi_24);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_24, reg_p2p_ae_sci_hi_24);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_24_get(uint32_t *cfgp2psci_hi_24)
{
    uint32_t reg_p2p_ae_sci_hi_24=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_24)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_24, reg_p2p_ae_sci_hi_24);

    *cfgp2psci_hi_24 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_24, CFGP2PSCI_HI_24, reg_p2p_ae_sci_hi_24);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_25_set(uint32_t cfgp2psci_lo_25)
{
    uint32_t reg_p2p_ae_sci_lo_25=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_25 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_25, CFGP2PSCI_LO_25, reg_p2p_ae_sci_lo_25, cfgp2psci_lo_25);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_25, reg_p2p_ae_sci_lo_25);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_25_get(uint32_t *cfgp2psci_lo_25)
{
    uint32_t reg_p2p_ae_sci_lo_25=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_25)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_25, reg_p2p_ae_sci_lo_25);

    *cfgp2psci_lo_25 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_25, CFGP2PSCI_LO_25, reg_p2p_ae_sci_lo_25);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_25_set(uint32_t cfgp2psci_hi_25)
{
    uint32_t reg_p2p_ae_sci_hi_25=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_25 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_25, CFGP2PSCI_HI_25, reg_p2p_ae_sci_hi_25, cfgp2psci_hi_25);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_25, reg_p2p_ae_sci_hi_25);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_25_get(uint32_t *cfgp2psci_hi_25)
{
    uint32_t reg_p2p_ae_sci_hi_25=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_25)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_25, reg_p2p_ae_sci_hi_25);

    *cfgp2psci_hi_25 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_25, CFGP2PSCI_HI_25, reg_p2p_ae_sci_hi_25);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_26_set(uint32_t cfgp2psci_lo_26)
{
    uint32_t reg_p2p_ae_sci_lo_26=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_26 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_26, CFGP2PSCI_LO_26, reg_p2p_ae_sci_lo_26, cfgp2psci_lo_26);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_26, reg_p2p_ae_sci_lo_26);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_26_get(uint32_t *cfgp2psci_lo_26)
{
    uint32_t reg_p2p_ae_sci_lo_26=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_26)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_26, reg_p2p_ae_sci_lo_26);

    *cfgp2psci_lo_26 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_26, CFGP2PSCI_LO_26, reg_p2p_ae_sci_lo_26);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_26_set(uint32_t cfgp2psci_hi_26)
{
    uint32_t reg_p2p_ae_sci_hi_26=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_26 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_26, CFGP2PSCI_HI_26, reg_p2p_ae_sci_hi_26, cfgp2psci_hi_26);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_26, reg_p2p_ae_sci_hi_26);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_26_get(uint32_t *cfgp2psci_hi_26)
{
    uint32_t reg_p2p_ae_sci_hi_26=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_26)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_26, reg_p2p_ae_sci_hi_26);

    *cfgp2psci_hi_26 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_26, CFGP2PSCI_HI_26, reg_p2p_ae_sci_hi_26);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_27_set(uint32_t cfgp2psci_lo_27)
{
    uint32_t reg_p2p_ae_sci_lo_27=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_27 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_27, CFGP2PSCI_LO_27, reg_p2p_ae_sci_lo_27, cfgp2psci_lo_27);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_27, reg_p2p_ae_sci_lo_27);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_27_get(uint32_t *cfgp2psci_lo_27)
{
    uint32_t reg_p2p_ae_sci_lo_27=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_27)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_27, reg_p2p_ae_sci_lo_27);

    *cfgp2psci_lo_27 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_27, CFGP2PSCI_LO_27, reg_p2p_ae_sci_lo_27);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_27_set(uint32_t cfgp2psci_hi_27)
{
    uint32_t reg_p2p_ae_sci_hi_27=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_27 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_27, CFGP2PSCI_HI_27, reg_p2p_ae_sci_hi_27, cfgp2psci_hi_27);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_27, reg_p2p_ae_sci_hi_27);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_27_get(uint32_t *cfgp2psci_hi_27)
{
    uint32_t reg_p2p_ae_sci_hi_27=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_27)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_27, reg_p2p_ae_sci_hi_27);

    *cfgp2psci_hi_27 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_27, CFGP2PSCI_HI_27, reg_p2p_ae_sci_hi_27);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_28_set(uint32_t cfgp2psci_lo_28)
{
    uint32_t reg_p2p_ae_sci_lo_28=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_28 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_28, CFGP2PSCI_LO_28, reg_p2p_ae_sci_lo_28, cfgp2psci_lo_28);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_28, reg_p2p_ae_sci_lo_28);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_28_get(uint32_t *cfgp2psci_lo_28)
{
    uint32_t reg_p2p_ae_sci_lo_28=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_28)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_28, reg_p2p_ae_sci_lo_28);

    *cfgp2psci_lo_28 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_28, CFGP2PSCI_LO_28, reg_p2p_ae_sci_lo_28);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_28_set(uint32_t cfgp2psci_hi_28)
{
    uint32_t reg_p2p_ae_sci_hi_28=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_28 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_28, CFGP2PSCI_HI_28, reg_p2p_ae_sci_hi_28, cfgp2psci_hi_28);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_28, reg_p2p_ae_sci_hi_28);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_28_get(uint32_t *cfgp2psci_hi_28)
{
    uint32_t reg_p2p_ae_sci_hi_28=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_28)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_28, reg_p2p_ae_sci_hi_28);

    *cfgp2psci_hi_28 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_28, CFGP2PSCI_HI_28, reg_p2p_ae_sci_hi_28);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_29_set(uint32_t cfgp2psci_lo_29)
{
    uint32_t reg_p2p_ae_sci_lo_29=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_29 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_29, CFGP2PSCI_LO_29, reg_p2p_ae_sci_lo_29, cfgp2psci_lo_29);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_29, reg_p2p_ae_sci_lo_29);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_29_get(uint32_t *cfgp2psci_lo_29)
{
    uint32_t reg_p2p_ae_sci_lo_29=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_29)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_29, reg_p2p_ae_sci_lo_29);

    *cfgp2psci_lo_29 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_29, CFGP2PSCI_LO_29, reg_p2p_ae_sci_lo_29);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_29_set(uint32_t cfgp2psci_hi_29)
{
    uint32_t reg_p2p_ae_sci_hi_29=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_29 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_29, CFGP2PSCI_HI_29, reg_p2p_ae_sci_hi_29, cfgp2psci_hi_29);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_29, reg_p2p_ae_sci_hi_29);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_29_get(uint32_t *cfgp2psci_hi_29)
{
    uint32_t reg_p2p_ae_sci_hi_29=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_29)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_29, reg_p2p_ae_sci_hi_29);

    *cfgp2psci_hi_29 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_29, CFGP2PSCI_HI_29, reg_p2p_ae_sci_hi_29);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_30_set(uint32_t cfgp2psci_lo_30)
{
    uint32_t reg_p2p_ae_sci_lo_30=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_30 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_30, CFGP2PSCI_LO_30, reg_p2p_ae_sci_lo_30, cfgp2psci_lo_30);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_30, reg_p2p_ae_sci_lo_30);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_30_get(uint32_t *cfgp2psci_lo_30)
{
    uint32_t reg_p2p_ae_sci_lo_30=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_30)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_30, reg_p2p_ae_sci_lo_30);

    *cfgp2psci_lo_30 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_30, CFGP2PSCI_LO_30, reg_p2p_ae_sci_lo_30);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_30_set(uint32_t cfgp2psci_hi_30)
{
    uint32_t reg_p2p_ae_sci_hi_30=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_30 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_30, CFGP2PSCI_HI_30, reg_p2p_ae_sci_hi_30, cfgp2psci_hi_30);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_30, reg_p2p_ae_sci_hi_30);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_30_get(uint32_t *cfgp2psci_hi_30)
{
    uint32_t reg_p2p_ae_sci_hi_30=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_30)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_30, reg_p2p_ae_sci_hi_30);

    *cfgp2psci_hi_30 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_30, CFGP2PSCI_HI_30, reg_p2p_ae_sci_hi_30);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_31_set(uint32_t cfgp2psci_lo_31)
{
    uint32_t reg_p2p_ae_sci_lo_31=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_lo_31 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_LO_31, CFGP2PSCI_LO_31, reg_p2p_ae_sci_lo_31, cfgp2psci_lo_31);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_LO_31, reg_p2p_ae_sci_lo_31);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_31_get(uint32_t *cfgp2psci_lo_31)
{
    uint32_t reg_p2p_ae_sci_lo_31=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_lo_31)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_LO_31, reg_p2p_ae_sci_lo_31);

    *cfgp2psci_lo_31 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_LO_31, CFGP2PSCI_LO_31, reg_p2p_ae_sci_lo_31);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_31_set(uint32_t cfgp2psci_hi_31)
{
    uint32_t reg_p2p_ae_sci_hi_31=0;

#ifdef VALIDATE_PARMS
#endif

    reg_p2p_ae_sci_hi_31 = RU_FIELD_SET(0, WAN_XXVIF, P2P_AE_SCI_HI_31, CFGP2PSCI_HI_31, reg_p2p_ae_sci_hi_31, cfgp2psci_hi_31);

    RU_REG_WRITE(0, WAN_XXVIF, P2P_AE_SCI_HI_31, reg_p2p_ae_sci_hi_31);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_31_get(uint32_t *cfgp2psci_hi_31)
{
    uint32_t reg_p2p_ae_sci_hi_31=0;

#ifdef VALIDATE_PARMS
    if(!cfgp2psci_hi_31)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_XXVIF, P2P_AE_SCI_HI_31, reg_p2p_ae_sci_hi_31);

    *cfgp2psci_hi_31 = RU_FIELD_GET(0, WAN_XXVIF, P2P_AE_SCI_HI_31, CFGP2PSCI_HI_31, reg_p2p_ae_sci_hi_31);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL
enum
{
    BDMF_ctl,
    BDMF_int_status,
    BDMF_int_mask,
    BDMF_port_command,
    BDMF_port_data_0,
    BDMF_port_data_1,
    BDMF_port_data_2,
    BDMF_port_data_3,
    BDMF_port_data_4,
    BDMF_port_data_5,
    BDMF_port_data_6,
    BDMF_port_data_7,
    BDMF_macsec,
    BDMF_xpn_xmt_offset,
    BDMF_xpn_timestamp_offset,
    BDMF_ts_jitter_thresh,
    BDMF_ts_update,
    BDMF_discover_info,
    BDMF_secrx_keynum,
    BDMF_secrx_encrypt,
    BDMF_pmc_frame_rx_cnt,
    BDMF_pmc_byte_rx_cnt,
    BDMF_pmc_crc8_err_rx_cnt,
    BDMF_xpn_data_frm_cnt,
    BDMF_xpn_data_byte_cnt,
    BDMF_xpn_mpcp_frm_cnt,
    BDMF_xpn_oam_frm_cnt,
    BDMF_xpn_oam_byte_cnt,
    BDMF_sec_abort_frm_cnt,
    BDMF_llid,
    BDMF_transport_time,
    BDMF_mpcp_time,
    BDMF_pmctx_ctl,
    BDMF_sec_ctl,
    BDMF_ae_pktnum_window,
    BDMF_ae_pktnum_thresh,
    BDMF_sectx_keynum,
    BDMF_sectx_encrypt,
    BDMF_ae_pktnum_stat,
    BDMF_burst_prelaunch_offset,
    BDMF_vlan_type,
    BDMF_p2p_ae_sci_en,
    BDMF_p2p_ae_sci_lo_0,
    BDMF_p2p_ae_sci_hi_0,
    BDMF_p2p_ae_sci_lo_1,
    BDMF_p2p_ae_sci_hi_1,
    BDMF_p2p_ae_sci_lo_2,
    BDMF_p2p_ae_sci_hi_2,
    BDMF_p2p_ae_sci_lo_3,
    BDMF_p2p_ae_sci_hi_3,
    BDMF_p2p_ae_sci_lo_4,
    BDMF_p2p_ae_sci_hi_4,
    BDMF_p2p_ae_sci_lo_5,
    BDMF_p2p_ae_sci_hi_5,
    BDMF_p2p_ae_sci_lo_6,
    BDMF_p2p_ae_sci_hi_6,
    BDMF_p2p_ae_sci_lo_7,
    BDMF_p2p_ae_sci_hi_7,
    BDMF_p2p_ae_sci_lo_8,
    BDMF_p2p_ae_sci_hi_8,
    BDMF_p2p_ae_sci_lo_9,
    BDMF_p2p_ae_sci_hi_9,
    BDMF_p2p_ae_sci_lo_10,
    BDMF_p2p_ae_sci_hi_10,
    BDMF_p2p_ae_sci_lo_11,
    BDMF_p2p_ae_sci_hi_11,
    BDMF_p2p_ae_sci_lo_12,
    BDMF_p2p_ae_sci_hi_12,
    BDMF_p2p_ae_sci_lo_13,
    BDMF_p2p_ae_sci_hi_13,
    BDMF_p2p_ae_sci_lo_14,
    BDMF_p2p_ae_sci_hi_14,
    BDMF_p2p_ae_sci_lo_15,
    BDMF_p2p_ae_sci_hi_15,
    BDMF_secrx_keynum_1,
    BDMF_up_1588_ts_offset_lo,
    BDMF_up_1588_ts_offset_hi,
    BDMF_up_1588_two_step_ts_ctl,
    BDMF_up_1588_two_step_ts_value_lo,
    BDMF_up_1588_two_step_ts_value_hi,
    BDMF_tx_sp,
    BDMF_extra_ipg,
    BDMF_mpcp_sync_threshold,
    BDMF_sec_sci_lo,
    BDMF_sec_sci_hi,
    BDMF_zero_overhead_range_override,
    BDMF_discovery_range,
    BDMF_vlan_type_1,
    BDMF_manage_pkt_type,
    BDMF_plid,
    BDMF_xpn_mof_cnt,
    BDMF_port_data_8,
    BDMF_port_data_9,
    BDMF_port_data_10,
    BDMF_sec_tx_ssci,
    BDMF_sec_tx_salt_0,
    BDMF_sec_tx_salt_1,
    BDMF_sec_tx_salt_2,
    BDMF_sec_rx_ssci,
    BDMF_sec_rx_salt_0,
    BDMF_sec_rx_salt_1,
    BDMF_sec_rx_salt_2,
    BDMF_p2p_ae_sci_lo_16,
    BDMF_p2p_ae_sci_hi_16,
    BDMF_p2p_ae_sci_lo_17,
    BDMF_p2p_ae_sci_hi_17,
    BDMF_p2p_ae_sci_lo_18,
    BDMF_p2p_ae_sci_hi_18,
    BDMF_p2p_ae_sci_lo_19,
    BDMF_p2p_ae_sci_hi_19,
    BDMF_p2p_ae_sci_lo_20,
    BDMF_p2p_ae_sci_hi_20,
    BDMF_p2p_ae_sci_lo_21,
    BDMF_p2p_ae_sci_hi_21,
    BDMF_p2p_ae_sci_lo_22,
    BDMF_p2p_ae_sci_hi_22,
    BDMF_p2p_ae_sci_lo_23,
    BDMF_p2p_ae_sci_hi_23,
    BDMF_p2p_ae_sci_lo_24,
    BDMF_p2p_ae_sci_hi_24,
    BDMF_p2p_ae_sci_lo_25,
    BDMF_p2p_ae_sci_hi_25,
    BDMF_p2p_ae_sci_lo_26,
    BDMF_p2p_ae_sci_hi_26,
    BDMF_p2p_ae_sci_lo_27,
    BDMF_p2p_ae_sci_hi_27,
    BDMF_p2p_ae_sci_lo_28,
    BDMF_p2p_ae_sci_hi_28,
    BDMF_p2p_ae_sci_lo_29,
    BDMF_p2p_ae_sci_hi_29,
    BDMF_p2p_ae_sci_lo_30,
    BDMF_p2p_ae_sci_hi_30,
    BDMF_p2p_ae_sci_lo_31,
    BDMF_p2p_ae_sci_hi_31,
};

typedef enum
{
    bdmf_address_ctl,
    bdmf_address_int_status,
    bdmf_address_int_mask,
    bdmf_address_port_command,
    bdmf_address_port_data_0,
    bdmf_address_port_data_1,
    bdmf_address_port_data_2,
    bdmf_address_port_data_3,
    bdmf_address_port_data_4,
    bdmf_address_port_data_5,
    bdmf_address_port_data_6,
    bdmf_address_port_data_7,
    bdmf_address_macsec,
    bdmf_address_xpn_xmt_offset,
    bdmf_address_xpn_timestamp_offset,
    bdmf_address_ts_jitter_thresh,
    bdmf_address_ts_update,
    bdmf_address_discover_info,
    bdmf_address_secrx_keynum,
    bdmf_address_secrx_encrypt,
    bdmf_address_pmc_frame_rx_cnt,
    bdmf_address_pmc_byte_rx_cnt,
    bdmf_address_pmc_crc8_err_rx_cnt,
    bdmf_address_xpn_data_frm_cnt,
    bdmf_address_xpn_data_byte_cnt,
    bdmf_address_xpn_mpcp_frm_cnt,
    bdmf_address_xpn_oam_frm_cnt,
    bdmf_address_xpn_oam_byte_cnt,
    bdmf_address_sec_abort_frm_cnt,
    bdmf_address_llid,
    bdmf_address_transport_time,
    bdmf_address_mpcp_time,
    bdmf_address_pmctx_ctl,
    bdmf_address_sec_ctl,
    bdmf_address_ae_pktnum_window,
    bdmf_address_ae_pktnum_thresh,
    bdmf_address_sectx_keynum,
    bdmf_address_sectx_encrypt,
    bdmf_address_ae_pktnum_stat,
    bdmf_address_burst_prelaunch_offset,
    bdmf_address_vlan_type,
    bdmf_address_p2p_ae_sci_en,
    bdmf_address_p2p_ae_sci_lo_0,
    bdmf_address_p2p_ae_sci_hi_0,
    bdmf_address_p2p_ae_sci_lo_1,
    bdmf_address_p2p_ae_sci_hi_1,
    bdmf_address_p2p_ae_sci_lo_2,
    bdmf_address_p2p_ae_sci_hi_2,
    bdmf_address_p2p_ae_sci_lo_3,
    bdmf_address_p2p_ae_sci_hi_3,
    bdmf_address_p2p_ae_sci_lo_4,
    bdmf_address_p2p_ae_sci_hi_4,
    bdmf_address_p2p_ae_sci_lo_5,
    bdmf_address_p2p_ae_sci_hi_5,
    bdmf_address_p2p_ae_sci_lo_6,
    bdmf_address_p2p_ae_sci_hi_6,
    bdmf_address_p2p_ae_sci_lo_7,
    bdmf_address_p2p_ae_sci_hi_7,
    bdmf_address_p2p_ae_sci_lo_8,
    bdmf_address_p2p_ae_sci_hi_8,
    bdmf_address_p2p_ae_sci_lo_9,
    bdmf_address_p2p_ae_sci_hi_9,
    bdmf_address_p2p_ae_sci_lo_10,
    bdmf_address_p2p_ae_sci_hi_10,
    bdmf_address_p2p_ae_sci_lo_11,
    bdmf_address_p2p_ae_sci_hi_11,
    bdmf_address_p2p_ae_sci_lo_12,
    bdmf_address_p2p_ae_sci_hi_12,
    bdmf_address_p2p_ae_sci_lo_13,
    bdmf_address_p2p_ae_sci_hi_13,
    bdmf_address_p2p_ae_sci_lo_14,
    bdmf_address_p2p_ae_sci_hi_14,
    bdmf_address_p2p_ae_sci_lo_15,
    bdmf_address_p2p_ae_sci_hi_15,
    bdmf_address_secrx_keynum_1,
    bdmf_address_up_1588_ts_offset_lo,
    bdmf_address_up_1588_ts_offset_hi,
    bdmf_address_up_1588_two_step_ts_ctl,
    bdmf_address_up_1588_two_step_ts_value_lo,
    bdmf_address_up_1588_two_step_ts_value_hi,
    bdmf_address_tx_sp,
    bdmf_address_extra_ipg,
    bdmf_address_mpcp_sync_threshold,
    bdmf_address_sec_sci_lo,
    bdmf_address_sec_sci_hi,
    bdmf_address_zero_overhead_range_override,
    bdmf_address_discovery_range,
    bdmf_address_vlan_type_1,
    bdmf_address_manage_pkt_type,
    bdmf_address_plid,
    bdmf_address_xpn_mof_cnt,
    bdmf_address_port_data_8,
    bdmf_address_port_data_9,
    bdmf_address_port_data_10,
    bdmf_address_sec_tx_ssci,
    bdmf_address_sec_tx_salt_0,
    bdmf_address_sec_tx_salt_1,
    bdmf_address_sec_tx_salt_2,
    bdmf_address_sec_rx_ssci,
    bdmf_address_sec_rx_salt_0,
    bdmf_address_sec_rx_salt_1,
    bdmf_address_sec_rx_salt_2,
    bdmf_address_p2p_ae_sci_lo_16,
    bdmf_address_p2p_ae_sci_hi_16,
    bdmf_address_p2p_ae_sci_lo_17,
    bdmf_address_p2p_ae_sci_hi_17,
    bdmf_address_p2p_ae_sci_lo_18,
    bdmf_address_p2p_ae_sci_hi_18,
    bdmf_address_p2p_ae_sci_lo_19,
    bdmf_address_p2p_ae_sci_hi_19,
    bdmf_address_p2p_ae_sci_lo_20,
    bdmf_address_p2p_ae_sci_hi_20,
    bdmf_address_p2p_ae_sci_lo_21,
    bdmf_address_p2p_ae_sci_hi_21,
    bdmf_address_p2p_ae_sci_lo_22,
    bdmf_address_p2p_ae_sci_hi_22,
    bdmf_address_p2p_ae_sci_lo_23,
    bdmf_address_p2p_ae_sci_hi_23,
    bdmf_address_p2p_ae_sci_lo_24,
    bdmf_address_p2p_ae_sci_hi_24,
    bdmf_address_p2p_ae_sci_lo_25,
    bdmf_address_p2p_ae_sci_hi_25,
    bdmf_address_p2p_ae_sci_lo_26,
    bdmf_address_p2p_ae_sci_hi_26,
    bdmf_address_p2p_ae_sci_lo_27,
    bdmf_address_p2p_ae_sci_hi_27,
    bdmf_address_p2p_ae_sci_lo_28,
    bdmf_address_p2p_ae_sci_hi_28,
    bdmf_address_p2p_ae_sci_lo_29,
    bdmf_address_p2p_ae_sci_hi_29,
    bdmf_address_p2p_ae_sci_lo_30,
    bdmf_address_p2p_ae_sci_hi_30,
    bdmf_address_p2p_ae_sci_lo_31,
    bdmf_address_p2p_ae_sci_hi_31,
}
bdmf_address;

static int bcm_wan_xxvif_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_ctl:
    {
        wan_xxvif_ctl ctl = { .rxencrypten=parm[1].value.unumber, .cfgdisrxdasaencrpt=parm[2].value.unumber, .rxencryptmode=parm[3].value.unumber, .txencrypten=parm[4].value.unumber, .cfgdistxdasaencrpt=parm[5].value.unumber, .txencryptmode=parm[6].value.unumber, .cfgencrc8bitflip=parm[7].value.unumber, .cfgllidmodemsk=parm[8].value.unumber, .cfgxpnbadcrc32=parm[9].value.unumber, .cfgdisdiscinfo=parm[10].value.unumber, .cfgtxfcs2bmode=parm[11].value.unumber, .cfgpmctxencrc8bad=parm[12].value.unumber, .cfgenp2p=parm[13].value.unumber, .cfgllidpromiscuousmode=parm[14].value.unumber, .cfgenponpreamble=parm[15].value.unumber, .cfgpmcrxencrc8chk=parm[16].value.unumber, .cfgentx1588=parm[17].value.unumber, .cfgfecen=parm[18].value.unumber, .cfgdistxmanageencrpt=parm[19].value.unumber, .cfgentxfcsappend=parm[20].value.unumber, .cfgenup10gshortipg=parm[21].value.unumber, .xxvifnotrdy=parm[22].value.unumber, .xxvifdtportrstn=parm[23].value.unumber, .xpntxrstn=parm[24].value.unumber, .pmctxrstn=parm[25].value.unumber, .sectxrstn=parm[26].value.unumber, .cfgdistxoamencrpt=parm[27].value.unumber, .cfgdistxmpcpencrpt=parm[28].value.unumber, .pmcrxrstn=parm[29].value.unumber, .secrxrstn=parm[30].value.unumber};
        err = ag_drv_wan_xxvif_ctl_set(&ctl);
        break;
    }
    case BDMF_int_status:
    {
        wan_xxvif_int_status int_status = { .txkey_err_ev_int=parm[1].value.unumber, .rxkey_err_ev_3_int=parm[2].value.unumber, .rxkey_err_ev_2_int=parm[3].value.unumber, .rxkey_err_ev_1_int=parm[4].value.unumber, .rxkey_err_ev_0_int=parm[5].value.unumber, .onestepdetctwtfrag=parm[6].value.unumber, .ts1588pktabort=parm[7].value.unumber, .ts1588twostepff=parm[8].value.unumber, .dataexceedenvsize=parm[9].value.unumber, .secrxrplyprtctabrtint=parm[10].value.unumber, .sectxpktnummaxint=parm[11].value.unumber, .tsfullupdint=parm[12].value.unumber, .negtimeint=parm[13].value.unumber, .pmctsjttrint=parm[14].value.unumber, .secrxoutffovrflwint=parm[15].value.unumber};
        err = ag_drv_wan_xxvif_int_status_set(&int_status);
        break;
    }
    case BDMF_int_mask:
    {
        wan_xxvif_int_mask int_mask = { .msk_txkey_err_ev_3_int=parm[1].value.unumber, .msk_rxkey_err_ev_3_int=parm[2].value.unumber, .msk_rxkey_err_ev_2_int=parm[3].value.unumber, .msk_rxkey_err_ev_1_int=parm[4].value.unumber, .msk_rxkey_err_ev_0_int=parm[5].value.unumber, .onestepdetctwtfragmsk=parm[6].value.unumber, .ts1588pktabortmsk=parm[7].value.unumber, .ts1588twostepffmsk=parm[8].value.unumber, .mskdataexceedenvsize=parm[9].value.unumber, .msksecrxreplayprotctabort=parm[10].value.unumber, .mskpktnumthreshint=parm[11].value.unumber, .msktsfullupdint=parm[12].value.unumber, .msknegtimeint=parm[13].value.unumber, .mskpmctsjttrint=parm[14].value.unumber, .msksecrxoutffint=parm[15].value.unumber};
        err = ag_drv_wan_xxvif_int_mask_set(&int_mask);
        break;
    }
    case BDMF_port_command:
        err = ag_drv_wan_xxvif_port_command_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case BDMF_port_data_0:
        err = ag_drv_wan_xxvif_port_data_0_set(parm[1].value.unumber);
        break;
    case BDMF_port_data_1:
        err = ag_drv_wan_xxvif_port_data_1_set(parm[1].value.unumber);
        break;
    case BDMF_port_data_2:
        err = ag_drv_wan_xxvif_port_data_2_set(parm[1].value.unumber);
        break;
    case BDMF_port_data_3:
        err = ag_drv_wan_xxvif_port_data_3_set(parm[1].value.unumber);
        break;
    case BDMF_port_data_4:
        err = ag_drv_wan_xxvif_port_data_4_set(parm[1].value.unumber);
        break;
    case BDMF_port_data_5:
        err = ag_drv_wan_xxvif_port_data_5_set(parm[1].value.unumber);
        break;
    case BDMF_port_data_6:
        err = ag_drv_wan_xxvif_port_data_6_set(parm[1].value.unumber);
        break;
    case BDMF_port_data_7:
        err = ag_drv_wan_xxvif_port_data_7_set(parm[1].value.unumber);
        break;
    case BDMF_macsec:
        err = ag_drv_wan_xxvif_macsec_set(parm[1].value.unumber);
        break;
    case BDMF_xpn_xmt_offset:
        err = ag_drv_wan_xxvif_xpn_xmt_offset_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xpn_timestamp_offset:
        err = ag_drv_wan_xxvif_xpn_timestamp_offset_set(parm[1].value.unumber);
        break;
    case BDMF_ts_jitter_thresh:
        err = ag_drv_wan_xxvif_ts_jitter_thresh_set(parm[1].value.unumber);
        break;
    case BDMF_ts_update:
        err = ag_drv_wan_xxvif_ts_update_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_discover_info:
        err = ag_drv_wan_xxvif_discover_info_set(parm[1].value.unumber);
        break;
    case BDMF_llid:
        err = ag_drv_wan_xxvif_llid_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_transport_time:
        err = ag_drv_wan_xxvif_transport_time_set(parm[1].value.unumber);
        break;
    case BDMF_pmctx_ctl:
        err = ag_drv_wan_xxvif_pmctx_ctl_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case BDMF_sec_ctl:
    {
        wan_xxvif_sec_ctl sec_ctl = { .cfg_macsec_xpn_tx=parm[1].value.unumber, .cfg_macsec_xpn_rx=parm[2].value.unumber, .cfgenaes_256_tx=parm[3].value.unumber, .cfgenaes_256_rx=parm[4].value.unumber, .cfgdisp2pdnindexmap=parm[5].value.unumber, .cfgdisp2pupindexmap=parm[6].value.unumber, .cfgdismpcpmux4encrptmpcp=parm[7].value.unumber, .cfgkeynum_4_an_3=parm[8].value.unumber, .cfgkeynum_4_an_2=parm[9].value.unumber, .cfgkeynum_4_an_1=parm[10].value.unumber, .cfgkeynum_4_an_0=parm[11].value.unumber, .cfgenzeroohmpcpcorrect=parm[12].value.unumber, .cfgsecrxenshortlen=parm[13].value.unumber, .cfgensectxfakeaes=parm[14].value.unumber, .cfgensecrxfakeaes=parm[15].value.unumber, .cfgsecrxenpktnumrlovr=parm[16].value.unumber, .cfgsectxenpktnumrlovr=parm[17].value.unumber, .cfgenaereplayprct=parm[18].value.unumber};
        err = ag_drv_wan_xxvif_sec_ctl_set(&sec_ctl);
        break;
    }
    case BDMF_ae_pktnum_window:
        err = ag_drv_wan_xxvif_ae_pktnum_window_set(parm[1].value.unumber);
        break;
    case BDMF_ae_pktnum_thresh:
        err = ag_drv_wan_xxvif_ae_pktnum_thresh_set(parm[1].value.unumber);
        break;
    case BDMF_burst_prelaunch_offset:
        err = ag_drv_wan_xxvif_burst_prelaunch_offset_set(parm[1].value.unumber);
        break;
    case BDMF_vlan_type:
        err = ag_drv_wan_xxvif_vlan_type_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_en:
        err = ag_drv_wan_xxvif_p2p_ae_sci_en_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_0:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_0_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_0:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_0_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_1:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_1_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_1:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_1_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_2:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_2_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_2:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_2_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_3:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_3_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_3:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_3_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_4:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_4_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_4:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_4_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_5:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_5_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_5:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_5_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_6:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_6_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_6:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_6_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_7:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_7_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_7:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_7_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_8:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_8_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_8:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_8_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_9:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_9_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_9:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_9_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_10:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_10_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_10:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_10_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_11:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_11_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_11:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_11_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_12:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_12_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_12:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_12_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_13:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_13_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_13:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_13_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_14:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_14_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_14:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_14_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_15:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_15_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_15:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_15_set(parm[1].value.unumber);
        break;
    case BDMF_up_1588_ts_offset_lo:
        err = ag_drv_wan_xxvif_up_1588_ts_offset_lo_set(parm[1].value.unumber);
        break;
    case BDMF_up_1588_ts_offset_hi:
        err = ag_drv_wan_xxvif_up_1588_ts_offset_hi_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_up_1588_two_step_ts_ctl:
        err = ag_drv_wan_xxvif_up_1588_two_step_ts_ctl_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_tx_sp:
        err = ag_drv_wan_xxvif_tx_sp_set(parm[1].value.unumber);
        break;
    case BDMF_extra_ipg:
        err = ag_drv_wan_xxvif_extra_ipg_set(parm[1].value.unumber);
        break;
    case BDMF_mpcp_sync_threshold:
        err = ag_drv_wan_xxvif_mpcp_sync_threshold_set(parm[1].value.unumber);
        break;
    case BDMF_sec_sci_lo:
        err = ag_drv_wan_xxvif_sec_sci_lo_set(parm[1].value.unumber);
        break;
    case BDMF_sec_sci_hi:
        err = ag_drv_wan_xxvif_sec_sci_hi_set(parm[1].value.unumber);
        break;
    case BDMF_zero_overhead_range_override:
        err = ag_drv_wan_xxvif_zero_overhead_range_override_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_vlan_type_1:
        err = ag_drv_wan_xxvif_vlan_type_1_set(parm[1].value.unumber);
        break;
    case BDMF_manage_pkt_type:
        err = ag_drv_wan_xxvif_manage_pkt_type_set(parm[1].value.unumber);
        break;
    case BDMF_plid:
        err = ag_drv_wan_xxvif_plid_set(parm[1].value.unumber);
        break;
    case BDMF_port_data_8:
        err = ag_drv_wan_xxvif_port_data_8_set(parm[1].value.unumber);
        break;
    case BDMF_port_data_9:
        err = ag_drv_wan_xxvif_port_data_9_set(parm[1].value.unumber);
        break;
    case BDMF_port_data_10:
        err = ag_drv_wan_xxvif_port_data_10_set(parm[1].value.unumber);
        break;
    case BDMF_sec_tx_ssci:
        err = ag_drv_wan_xxvif_sec_tx_ssci_set(parm[1].value.unumber);
        break;
    case BDMF_sec_tx_salt_0:
        err = ag_drv_wan_xxvif_sec_tx_salt_0_set(parm[1].value.unumber);
        break;
    case BDMF_sec_tx_salt_1:
        err = ag_drv_wan_xxvif_sec_tx_salt_1_set(parm[1].value.unumber);
        break;
    case BDMF_sec_tx_salt_2:
        err = ag_drv_wan_xxvif_sec_tx_salt_2_set(parm[1].value.unumber);
        break;
    case BDMF_sec_rx_ssci:
        err = ag_drv_wan_xxvif_sec_rx_ssci_set(parm[1].value.unumber);
        break;
    case BDMF_sec_rx_salt_0:
        err = ag_drv_wan_xxvif_sec_rx_salt_0_set(parm[1].value.unumber);
        break;
    case BDMF_sec_rx_salt_1:
        err = ag_drv_wan_xxvif_sec_rx_salt_1_set(parm[1].value.unumber);
        break;
    case BDMF_sec_rx_salt_2:
        err = ag_drv_wan_xxvif_sec_rx_salt_2_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_16:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_16_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_16:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_16_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_17:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_17_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_17:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_17_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_18:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_18_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_18:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_18_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_19:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_19_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_19:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_19_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_20:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_20_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_20:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_20_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_21:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_21_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_21:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_21_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_22:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_22_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_22:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_22_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_23:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_23_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_23:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_23_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_24:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_24_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_24:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_24_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_25:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_25_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_25:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_25_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_26:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_26_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_26:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_26_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_27:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_27_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_27:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_27_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_28:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_28_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_28:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_28_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_29:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_29_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_29:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_29_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_30:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_30_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_30:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_30_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_lo_31:
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_31_set(parm[1].value.unumber);
        break;
    case BDMF_p2p_ae_sci_hi_31:
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_31_set(parm[1].value.unumber);
        break;
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_wan_xxvif_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_ctl:
    {
        wan_xxvif_ctl ctl;
        err = ag_drv_wan_xxvif_ctl_get(&ctl);
        bdmf_session_print(session, "rxencrypten = %u = 0x%x\n", ctl.rxencrypten, ctl.rxencrypten);
        bdmf_session_print(session, "cfgdisrxdasaencrpt = %u = 0x%x\n", ctl.cfgdisrxdasaencrpt, ctl.cfgdisrxdasaencrpt);
        bdmf_session_print(session, "rxencryptmode = %u = 0x%x\n", ctl.rxencryptmode, ctl.rxencryptmode);
        bdmf_session_print(session, "txencrypten = %u = 0x%x\n", ctl.txencrypten, ctl.txencrypten);
        bdmf_session_print(session, "cfgdistxdasaencrpt = %u = 0x%x\n", ctl.cfgdistxdasaencrpt, ctl.cfgdistxdasaencrpt);
        bdmf_session_print(session, "txencryptmode = %u = 0x%x\n", ctl.txencryptmode, ctl.txencryptmode);
        bdmf_session_print(session, "cfgencrc8bitflip = %u = 0x%x\n", ctl.cfgencrc8bitflip, ctl.cfgencrc8bitflip);
        bdmf_session_print(session, "cfgllidmodemsk = %u = 0x%x\n", ctl.cfgllidmodemsk, ctl.cfgllidmodemsk);
        bdmf_session_print(session, "cfgxpnbadcrc32 = %u = 0x%x\n", ctl.cfgxpnbadcrc32, ctl.cfgxpnbadcrc32);
        bdmf_session_print(session, "cfgdisdiscinfo = %u = 0x%x\n", ctl.cfgdisdiscinfo, ctl.cfgdisdiscinfo);
        bdmf_session_print(session, "cfgtxfcs2bmode = %u = 0x%x\n", ctl.cfgtxfcs2bmode, ctl.cfgtxfcs2bmode);
        bdmf_session_print(session, "cfgpmctxencrc8bad = %u = 0x%x\n", ctl.cfgpmctxencrc8bad, ctl.cfgpmctxencrc8bad);
        bdmf_session_print(session, "cfgenp2p = %u = 0x%x\n", ctl.cfgenp2p, ctl.cfgenp2p);
        bdmf_session_print(session, "cfgllidpromiscuousmode = %u = 0x%x\n", ctl.cfgllidpromiscuousmode, ctl.cfgllidpromiscuousmode);
        bdmf_session_print(session, "cfgenponpreamble = %u = 0x%x\n", ctl.cfgenponpreamble, ctl.cfgenponpreamble);
        bdmf_session_print(session, "cfgpmcrxencrc8chk = %u = 0x%x\n", ctl.cfgpmcrxencrc8chk, ctl.cfgpmcrxencrc8chk);
        bdmf_session_print(session, "cfgentx1588 = %u = 0x%x\n", ctl.cfgentx1588, ctl.cfgentx1588);
        bdmf_session_print(session, "cfgfecen = %u = 0x%x\n", ctl.cfgfecen, ctl.cfgfecen);
        bdmf_session_print(session, "cfgdistxmanageencrpt = %u = 0x%x\n", ctl.cfgdistxmanageencrpt, ctl.cfgdistxmanageencrpt);
        bdmf_session_print(session, "cfgentxfcsappend = %u = 0x%x\n", ctl.cfgentxfcsappend, ctl.cfgentxfcsappend);
        bdmf_session_print(session, "cfgenup10gshortipg = %u = 0x%x\n", ctl.cfgenup10gshortipg, ctl.cfgenup10gshortipg);
        bdmf_session_print(session, "xxvifnotrdy = %u = 0x%x\n", ctl.xxvifnotrdy, ctl.xxvifnotrdy);
        bdmf_session_print(session, "xxvifdtportrstn = %u = 0x%x\n", ctl.xxvifdtportrstn, ctl.xxvifdtportrstn);
        bdmf_session_print(session, "xpntxrstn = %u = 0x%x\n", ctl.xpntxrstn, ctl.xpntxrstn);
        bdmf_session_print(session, "pmctxrstn = %u = 0x%x\n", ctl.pmctxrstn, ctl.pmctxrstn);
        bdmf_session_print(session, "sectxrstn = %u = 0x%x\n", ctl.sectxrstn, ctl.sectxrstn);
        bdmf_session_print(session, "cfgdistxoamencrpt = %u = 0x%x\n", ctl.cfgdistxoamencrpt, ctl.cfgdistxoamencrpt);
        bdmf_session_print(session, "cfgdistxmpcpencrpt = %u = 0x%x\n", ctl.cfgdistxmpcpencrpt, ctl.cfgdistxmpcpencrpt);
        bdmf_session_print(session, "pmcrxrstn = %u = 0x%x\n", ctl.pmcrxrstn, ctl.pmcrxrstn);
        bdmf_session_print(session, "secrxrstn = %u = 0x%x\n", ctl.secrxrstn, ctl.secrxrstn);
        break;
    }
    case BDMF_int_status:
    {
        wan_xxvif_int_status int_status;
        err = ag_drv_wan_xxvif_int_status_get(&int_status);
        bdmf_session_print(session, "txkey_err_ev_int = %u = 0x%x\n", int_status.txkey_err_ev_int, int_status.txkey_err_ev_int);
        bdmf_session_print(session, "rxkey_err_ev_3_int = %u = 0x%x\n", int_status.rxkey_err_ev_3_int, int_status.rxkey_err_ev_3_int);
        bdmf_session_print(session, "rxkey_err_ev_2_int = %u = 0x%x\n", int_status.rxkey_err_ev_2_int, int_status.rxkey_err_ev_2_int);
        bdmf_session_print(session, "rxkey_err_ev_1_int = %u = 0x%x\n", int_status.rxkey_err_ev_1_int, int_status.rxkey_err_ev_1_int);
        bdmf_session_print(session, "rxkey_err_ev_0_int = %u = 0x%x\n", int_status.rxkey_err_ev_0_int, int_status.rxkey_err_ev_0_int);
        bdmf_session_print(session, "onestepdetctwtfrag = %u = 0x%x\n", int_status.onestepdetctwtfrag, int_status.onestepdetctwtfrag);
        bdmf_session_print(session, "ts1588pktabort = %u = 0x%x\n", int_status.ts1588pktabort, int_status.ts1588pktabort);
        bdmf_session_print(session, "ts1588twostepff = %u = 0x%x\n", int_status.ts1588twostepff, int_status.ts1588twostepff);
        bdmf_session_print(session, "dataexceedenvsize = %u = 0x%x\n", int_status.dataexceedenvsize, int_status.dataexceedenvsize);
        bdmf_session_print(session, "secrxrplyprtctabrtint = %u = 0x%x\n", int_status.secrxrplyprtctabrtint, int_status.secrxrplyprtctabrtint);
        bdmf_session_print(session, "sectxpktnummaxint = %u = 0x%x\n", int_status.sectxpktnummaxint, int_status.sectxpktnummaxint);
        bdmf_session_print(session, "tsfullupdint = %u = 0x%x\n", int_status.tsfullupdint, int_status.tsfullupdint);
        bdmf_session_print(session, "negtimeint = %u = 0x%x\n", int_status.negtimeint, int_status.negtimeint);
        bdmf_session_print(session, "pmctsjttrint = %u = 0x%x\n", int_status.pmctsjttrint, int_status.pmctsjttrint);
        bdmf_session_print(session, "secrxoutffovrflwint = %u = 0x%x\n", int_status.secrxoutffovrflwint, int_status.secrxoutffovrflwint);
        break;
    }
    case BDMF_int_mask:
    {
        wan_xxvif_int_mask int_mask;
        err = ag_drv_wan_xxvif_int_mask_get(&int_mask);
        bdmf_session_print(session, "msk_txkey_err_ev_3_int = %u = 0x%x\n", int_mask.msk_txkey_err_ev_3_int, int_mask.msk_txkey_err_ev_3_int);
        bdmf_session_print(session, "msk_rxkey_err_ev_3_int = %u = 0x%x\n", int_mask.msk_rxkey_err_ev_3_int, int_mask.msk_rxkey_err_ev_3_int);
        bdmf_session_print(session, "msk_rxkey_err_ev_2_int = %u = 0x%x\n", int_mask.msk_rxkey_err_ev_2_int, int_mask.msk_rxkey_err_ev_2_int);
        bdmf_session_print(session, "msk_rxkey_err_ev_1_int = %u = 0x%x\n", int_mask.msk_rxkey_err_ev_1_int, int_mask.msk_rxkey_err_ev_1_int);
        bdmf_session_print(session, "msk_rxkey_err_ev_0_int = %u = 0x%x\n", int_mask.msk_rxkey_err_ev_0_int, int_mask.msk_rxkey_err_ev_0_int);
        bdmf_session_print(session, "onestepdetctwtfragmsk = %u = 0x%x\n", int_mask.onestepdetctwtfragmsk, int_mask.onestepdetctwtfragmsk);
        bdmf_session_print(session, "ts1588pktabortmsk = %u = 0x%x\n", int_mask.ts1588pktabortmsk, int_mask.ts1588pktabortmsk);
        bdmf_session_print(session, "ts1588twostepffmsk = %u = 0x%x\n", int_mask.ts1588twostepffmsk, int_mask.ts1588twostepffmsk);
        bdmf_session_print(session, "mskdataexceedenvsize = %u = 0x%x\n", int_mask.mskdataexceedenvsize, int_mask.mskdataexceedenvsize);
        bdmf_session_print(session, "msksecrxreplayprotctabort = %u = 0x%x\n", int_mask.msksecrxreplayprotctabort, int_mask.msksecrxreplayprotctabort);
        bdmf_session_print(session, "mskpktnumthreshint = %u = 0x%x\n", int_mask.mskpktnumthreshint, int_mask.mskpktnumthreshint);
        bdmf_session_print(session, "msktsfullupdint = %u = 0x%x\n", int_mask.msktsfullupdint, int_mask.msktsfullupdint);
        bdmf_session_print(session, "msknegtimeint = %u = 0x%x\n", int_mask.msknegtimeint, int_mask.msknegtimeint);
        bdmf_session_print(session, "mskpmctsjttrint = %u = 0x%x\n", int_mask.mskpmctsjttrint, int_mask.mskpmctsjttrint);
        bdmf_session_print(session, "msksecrxoutffint = %u = 0x%x\n", int_mask.msksecrxoutffint, int_mask.msksecrxoutffint);
        break;
    }
    case BDMF_port_command:
    {
        bdmf_boolean dataportbusy;
        uint8_t portselect;
        uint8_t portopcode;
        uint16_t portaddress;
        err = ag_drv_wan_xxvif_port_command_get(&dataportbusy, &portselect, &portopcode, &portaddress);
        bdmf_session_print(session, "dataportbusy = %u = 0x%x\n", dataportbusy, dataportbusy);
        bdmf_session_print(session, "portselect = %u = 0x%x\n", portselect, portselect);
        bdmf_session_print(session, "portopcode = %u = 0x%x\n", portopcode, portopcode);
        bdmf_session_print(session, "portaddress = %u = 0x%x\n", portaddress, portaddress);
        break;
    }
    case BDMF_port_data_0:
    {
        uint32_t portdata0;
        err = ag_drv_wan_xxvif_port_data_0_get(&portdata0);
        bdmf_session_print(session, "portdata0 = %u = 0x%x\n", portdata0, portdata0);
        break;
    }
    case BDMF_port_data_1:
    {
        uint32_t portdata1;
        err = ag_drv_wan_xxvif_port_data_1_get(&portdata1);
        bdmf_session_print(session, "portdata1 = %u = 0x%x\n", portdata1, portdata1);
        break;
    }
    case BDMF_port_data_2:
    {
        uint32_t portdata2;
        err = ag_drv_wan_xxvif_port_data_2_get(&portdata2);
        bdmf_session_print(session, "portdata2 = %u = 0x%x\n", portdata2, portdata2);
        break;
    }
    case BDMF_port_data_3:
    {
        uint32_t portdata3;
        err = ag_drv_wan_xxvif_port_data_3_get(&portdata3);
        bdmf_session_print(session, "portdata3 = %u = 0x%x\n", portdata3, portdata3);
        break;
    }
    case BDMF_port_data_4:
    {
        uint32_t portdata4;
        err = ag_drv_wan_xxvif_port_data_4_get(&portdata4);
        bdmf_session_print(session, "portdata4 = %u = 0x%x\n", portdata4, portdata4);
        break;
    }
    case BDMF_port_data_5:
    {
        uint32_t portdata5;
        err = ag_drv_wan_xxvif_port_data_5_get(&portdata5);
        bdmf_session_print(session, "portdata5 = %u = 0x%x\n", portdata5, portdata5);
        break;
    }
    case BDMF_port_data_6:
    {
        uint32_t portdata6;
        err = ag_drv_wan_xxvif_port_data_6_get(&portdata6);
        bdmf_session_print(session, "portdata6 = %u = 0x%x\n", portdata6, portdata6);
        break;
    }
    case BDMF_port_data_7:
    {
        uint32_t portdata7;
        err = ag_drv_wan_xxvif_port_data_7_get(&portdata7);
        bdmf_session_print(session, "portdata7 = %u = 0x%x\n", portdata7, portdata7);
        break;
    }
    case BDMF_macsec:
    {
        uint16_t cfgmacsecethertype;
        err = ag_drv_wan_xxvif_macsec_get(&cfgmacsecethertype);
        bdmf_session_print(session, "cfgmacsecethertype = %u = 0x%x\n", cfgmacsecethertype, cfgmacsecethertype);
        break;
    }
    case BDMF_xpn_xmt_offset:
    {
        bdmf_boolean cfgendefcnt;
        uint16_t cfgxpnxmtoffset;
        err = ag_drv_wan_xxvif_xpn_xmt_offset_get(&cfgendefcnt, &cfgxpnxmtoffset);
        bdmf_session_print(session, "cfgendefcnt = %u = 0x%x\n", cfgendefcnt, cfgendefcnt);
        bdmf_session_print(session, "cfgxpnxmtoffset = %u = 0x%x\n", cfgxpnxmtoffset, cfgxpnxmtoffset);
        break;
    }
    case BDMF_xpn_timestamp_offset:
    {
        uint32_t cfgxpnmpcptsoffset;
        err = ag_drv_wan_xxvif_xpn_timestamp_offset_get(&cfgxpnmpcptsoffset);
        bdmf_session_print(session, "cfgxpnmpcptsoffset = %u = 0x%x\n", cfgxpnmpcptsoffset, cfgxpnmpcptsoffset);
        break;
    }
    case BDMF_ts_jitter_thresh:
    {
        uint32_t cfgtsjttrthresh;
        err = ag_drv_wan_xxvif_ts_jitter_thresh_get(&cfgtsjttrthresh);
        bdmf_session_print(session, "cfgtsjttrthresh = %u = 0x%x\n", cfgtsjttrthresh, cfgtsjttrthresh);
        break;
    }
    case BDMF_ts_update:
    {
        uint16_t cfgtsfullupdthr;
        uint8_t cfgtsupdper;
        err = ag_drv_wan_xxvif_ts_update_get(&cfgtsfullupdthr, &cfgtsupdper);
        bdmf_session_print(session, "cfgtsfullupdthr = %u = 0x%x\n", cfgtsfullupdthr, cfgtsfullupdthr);
        bdmf_session_print(session, "cfgtsupdper = %u = 0x%x\n", cfgtsupdper, cfgtsupdper);
        break;
    }
    case BDMF_discover_info:
    {
        uint16_t cfgdiscinfofld;
        err = ag_drv_wan_xxvif_discover_info_get(&cfgdiscinfofld);
        bdmf_session_print(session, "cfgdiscinfofld = %u = 0x%x\n", cfgdiscinfofld, cfgdiscinfofld);
        break;
    }
    case BDMF_secrx_keynum:
    {
        bdmf_boolean keyStatRx;
        err = ag_drv_wan_xxvif_secrx_keynum_get(parm[1].value.unumber, &keyStatRx);
        bdmf_session_print(session, "keyStatRx = %u = 0x%x\n", keyStatRx, keyStatRx);
        break;
    }
    case BDMF_secrx_encrypt:
    {
        bdmf_boolean enEncryptRx;
        err = ag_drv_wan_xxvif_secrx_encrypt_get(parm[1].value.unumber, &enEncryptRx);
        bdmf_session_print(session, "enEncryptRx = %u = 0x%x\n", enEncryptRx, enEncryptRx);
        break;
    }
    case BDMF_pmc_frame_rx_cnt:
    {
        uint32_t pmcrxframecnt;
        err = ag_drv_wan_xxvif_pmc_frame_rx_cnt_get(&pmcrxframecnt);
        bdmf_session_print(session, "pmcrxframecnt = %u = 0x%x\n", pmcrxframecnt, pmcrxframecnt);
        break;
    }
    case BDMF_pmc_byte_rx_cnt:
    {
        uint32_t pmcrxbytecnt;
        err = ag_drv_wan_xxvif_pmc_byte_rx_cnt_get(&pmcrxbytecnt);
        bdmf_session_print(session, "pmcrxbytecnt = %u = 0x%x\n", pmcrxbytecnt, pmcrxbytecnt);
        break;
    }
    case BDMF_pmc_crc8_err_rx_cnt:
    {
        uint32_t pmcrxcrc8errcnt;
        err = ag_drv_wan_xxvif_pmc_crc8_err_rx_cnt_get(&pmcrxcrc8errcnt);
        bdmf_session_print(session, "pmcrxcrc8errcnt = %u = 0x%x\n", pmcrxcrc8errcnt, pmcrxcrc8errcnt);
        break;
    }
    case BDMF_xpn_data_frm_cnt:
    {
        uint32_t xpndtframecnt;
        err = ag_drv_wan_xxvif_xpn_data_frm_cnt_get(&xpndtframecnt);
        bdmf_session_print(session, "xpndtframecnt = %u = 0x%x\n", xpndtframecnt, xpndtframecnt);
        break;
    }
    case BDMF_xpn_data_byte_cnt:
    {
        uint32_t xpndtbytecnt;
        err = ag_drv_wan_xxvif_xpn_data_byte_cnt_get(&xpndtbytecnt);
        bdmf_session_print(session, "xpndtbytecnt = %u = 0x%x\n", xpndtbytecnt, xpndtbytecnt);
        break;
    }
    case BDMF_xpn_mpcp_frm_cnt:
    {
        uint32_t xpnmpcpframecnt;
        err = ag_drv_wan_xxvif_xpn_mpcp_frm_cnt_get(&xpnmpcpframecnt);
        bdmf_session_print(session, "xpnmpcpframecnt = %u = 0x%x\n", xpnmpcpframecnt, xpnmpcpframecnt);
        break;
    }
    case BDMF_xpn_oam_frm_cnt:
    {
        uint32_t xpnoamframecnt;
        err = ag_drv_wan_xxvif_xpn_oam_frm_cnt_get(&xpnoamframecnt);
        bdmf_session_print(session, "xpnoamframecnt = %u = 0x%x\n", xpnoamframecnt, xpnoamframecnt);
        break;
    }
    case BDMF_xpn_oam_byte_cnt:
    {
        uint32_t xpnoambytecnt;
        err = ag_drv_wan_xxvif_xpn_oam_byte_cnt_get(&xpnoambytecnt);
        bdmf_session_print(session, "xpnoambytecnt = %u = 0x%x\n", xpnoambytecnt, xpnoambytecnt);
        break;
    }
    case BDMF_sec_abort_frm_cnt:
    {
        uint32_t secrxabortfrmcnt;
        err = ag_drv_wan_xxvif_sec_abort_frm_cnt_get(&secrxabortfrmcnt);
        bdmf_session_print(session, "secrxabortfrmcnt = %u = 0x%x\n", secrxabortfrmcnt, secrxabortfrmcnt);
        break;
    }
    case BDMF_llid:
    {
        uint32_t cfgonullid0;
        err = ag_drv_wan_xxvif_llid_get(parm[1].value.unumber, &cfgonullid0);
        bdmf_session_print(session, "cfgonullid0 = %u = 0x%x\n", cfgonullid0, cfgonullid0);
        break;
    }
    case BDMF_transport_time:
    {
        uint32_t cftransporttime;
        err = ag_drv_wan_xxvif_transport_time_get(&cftransporttime);
        bdmf_session_print(session, "cftransporttime = %u = 0x%x\n", cftransporttime, cftransporttime);
        break;
    }
    case BDMF_mpcp_time:
    {
        uint32_t curmpcpts;
        err = ag_drv_wan_xxvif_mpcp_time_get(&curmpcpts);
        bdmf_session_print(session, "curmpcpts = %u = 0x%x\n", curmpcpts, curmpcpts);
        break;
    }
    case BDMF_pmctx_ctl:
    {
        bdmf_boolean cfgennowaitmpcpupd;
        bdmf_boolean cfgenidledscrd;
        bdmf_boolean cfgengtxmttime;
        err = ag_drv_wan_xxvif_pmctx_ctl_get(&cfgennowaitmpcpupd, &cfgenidledscrd, &cfgengtxmttime);
        bdmf_session_print(session, "cfgennowaitmpcpupd = %u = 0x%x\n", cfgennowaitmpcpupd, cfgennowaitmpcpupd);
        bdmf_session_print(session, "cfgenidledscrd = %u = 0x%x\n", cfgenidledscrd, cfgenidledscrd);
        bdmf_session_print(session, "cfgengtxmttime = %u = 0x%x\n", cfgengtxmttime, cfgengtxmttime);
        break;
    }
    case BDMF_sec_ctl:
    {
        wan_xxvif_sec_ctl sec_ctl;
        err = ag_drv_wan_xxvif_sec_ctl_get(&sec_ctl);
        bdmf_session_print(session, "cfg_macsec_xpn_tx = %u = 0x%x\n", sec_ctl.cfg_macsec_xpn_tx, sec_ctl.cfg_macsec_xpn_tx);
        bdmf_session_print(session, "cfg_macsec_xpn_rx = %u = 0x%x\n", sec_ctl.cfg_macsec_xpn_rx, sec_ctl.cfg_macsec_xpn_rx);
        bdmf_session_print(session, "cfgenaes_256_tx = %u = 0x%x\n", sec_ctl.cfgenaes_256_tx, sec_ctl.cfgenaes_256_tx);
        bdmf_session_print(session, "cfgenaes_256_rx = %u = 0x%x\n", sec_ctl.cfgenaes_256_rx, sec_ctl.cfgenaes_256_rx);
        bdmf_session_print(session, "cfgdisp2pdnindexmap = %u = 0x%x\n", sec_ctl.cfgdisp2pdnindexmap, sec_ctl.cfgdisp2pdnindexmap);
        bdmf_session_print(session, "cfgdisp2pupindexmap = %u = 0x%x\n", sec_ctl.cfgdisp2pupindexmap, sec_ctl.cfgdisp2pupindexmap);
        bdmf_session_print(session, "cfgdismpcpmux4encrptmpcp = %u = 0x%x\n", sec_ctl.cfgdismpcpmux4encrptmpcp, sec_ctl.cfgdismpcpmux4encrptmpcp);
        bdmf_session_print(session, "cfgkeynum_4_an_3 = %u = 0x%x\n", sec_ctl.cfgkeynum_4_an_3, sec_ctl.cfgkeynum_4_an_3);
        bdmf_session_print(session, "cfgkeynum_4_an_2 = %u = 0x%x\n", sec_ctl.cfgkeynum_4_an_2, sec_ctl.cfgkeynum_4_an_2);
        bdmf_session_print(session, "cfgkeynum_4_an_1 = %u = 0x%x\n", sec_ctl.cfgkeynum_4_an_1, sec_ctl.cfgkeynum_4_an_1);
        bdmf_session_print(session, "cfgkeynum_4_an_0 = %u = 0x%x\n", sec_ctl.cfgkeynum_4_an_0, sec_ctl.cfgkeynum_4_an_0);
        bdmf_session_print(session, "cfgenzeroohmpcpcorrect = %u = 0x%x\n", sec_ctl.cfgenzeroohmpcpcorrect, sec_ctl.cfgenzeroohmpcpcorrect);
        bdmf_session_print(session, "cfgsecrxenshortlen = %u = 0x%x\n", sec_ctl.cfgsecrxenshortlen, sec_ctl.cfgsecrxenshortlen);
        bdmf_session_print(session, "cfgensectxfakeaes = %u = 0x%x\n", sec_ctl.cfgensectxfakeaes, sec_ctl.cfgensectxfakeaes);
        bdmf_session_print(session, "cfgensecrxfakeaes = %u = 0x%x\n", sec_ctl.cfgensecrxfakeaes, sec_ctl.cfgensecrxfakeaes);
        bdmf_session_print(session, "cfgsecrxenpktnumrlovr = %u = 0x%x\n", sec_ctl.cfgsecrxenpktnumrlovr, sec_ctl.cfgsecrxenpktnumrlovr);
        bdmf_session_print(session, "cfgsectxenpktnumrlovr = %u = 0x%x\n", sec_ctl.cfgsectxenpktnumrlovr, sec_ctl.cfgsectxenpktnumrlovr);
        bdmf_session_print(session, "cfgenaereplayprct = %u = 0x%x\n", sec_ctl.cfgenaereplayprct, sec_ctl.cfgenaereplayprct);
        break;
    }
    case BDMF_ae_pktnum_window:
    {
        uint32_t cfgaepktnumwnd;
        err = ag_drv_wan_xxvif_ae_pktnum_window_get(&cfgaepktnumwnd);
        bdmf_session_print(session, "cfgaepktnumwnd = %u = 0x%x\n", cfgaepktnumwnd, cfgaepktnumwnd);
        break;
    }
    case BDMF_ae_pktnum_thresh:
    {
        uint32_t cfgpktnummaxthresh;
        err = ag_drv_wan_xxvif_ae_pktnum_thresh_get(&cfgpktnummaxthresh);
        bdmf_session_print(session, "cfgpktnummaxthresh = %u = 0x%x\n", cfgpktnummaxthresh, cfgpktnummaxthresh);
        break;
    }
    case BDMF_sectx_keynum:
    {
        bdmf_boolean keyNumTx;
        err = ag_drv_wan_xxvif_sectx_keynum_get(parm[1].value.unumber, &keyNumTx);
        bdmf_session_print(session, "keyNumTx = %u = 0x%x\n", keyNumTx, keyNumTx);
        break;
    }
    case BDMF_sectx_encrypt:
    {
        bdmf_boolean enEncryptTx;
        err = ag_drv_wan_xxvif_sectx_encrypt_get(parm[1].value.unumber, &enEncryptTx);
        bdmf_session_print(session, "enEncryptTx = %u = 0x%x\n", enEncryptTx, enEncryptTx);
        break;
    }
    case BDMF_ae_pktnum_stat:
    {
        uint8_t sectxindxwtpktnummax;
        uint8_t secrxindxwtpktnumabort;
        err = ag_drv_wan_xxvif_ae_pktnum_stat_get(&sectxindxwtpktnummax, &secrxindxwtpktnumabort);
        bdmf_session_print(session, "sectxindxwtpktnummax = %u = 0x%x\n", sectxindxwtpktnummax, sectxindxwtpktnummax);
        bdmf_session_print(session, "secrxindxwtpktnumabort = %u = 0x%x\n", secrxindxwtpktnumabort, secrxindxwtpktnumabort);
        break;
    }
    case BDMF_burst_prelaunch_offset:
    {
        uint32_t cfgburstprelaunchoffset;
        err = ag_drv_wan_xxvif_burst_prelaunch_offset_get(&cfgburstprelaunchoffset);
        bdmf_session_print(session, "cfgburstprelaunchoffset = %u = 0x%x\n", cfgburstprelaunchoffset, cfgburstprelaunchoffset);
        break;
    }
    case BDMF_vlan_type:
    {
        uint16_t cfgvlantype;
        err = ag_drv_wan_xxvif_vlan_type_get(&cfgvlantype);
        bdmf_session_print(session, "cfgvlantype = %u = 0x%x\n", cfgvlantype, cfgvlantype);
        break;
    }
    case BDMF_p2p_ae_sci_en:
    {
        uint32_t cfgp2pscien;
        err = ag_drv_wan_xxvif_p2p_ae_sci_en_get(&cfgp2pscien);
        bdmf_session_print(session, "cfgp2pscien = %u = 0x%x\n", cfgp2pscien, cfgp2pscien);
        break;
    }
    case BDMF_p2p_ae_sci_lo_0:
    {
        uint32_t cfgp2psci_lo_0;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_0_get(&cfgp2psci_lo_0);
        bdmf_session_print(session, "cfgp2psci_lo_0 = %u = 0x%x\n", cfgp2psci_lo_0, cfgp2psci_lo_0);
        break;
    }
    case BDMF_p2p_ae_sci_hi_0:
    {
        uint32_t cfgp2psci_hi_0;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_0_get(&cfgp2psci_hi_0);
        bdmf_session_print(session, "cfgp2psci_hi_0 = %u = 0x%x\n", cfgp2psci_hi_0, cfgp2psci_hi_0);
        break;
    }
    case BDMF_p2p_ae_sci_lo_1:
    {
        uint32_t cfgp2psci_lo_1;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_1_get(&cfgp2psci_lo_1);
        bdmf_session_print(session, "cfgp2psci_lo_1 = %u = 0x%x\n", cfgp2psci_lo_1, cfgp2psci_lo_1);
        break;
    }
    case BDMF_p2p_ae_sci_hi_1:
    {
        uint32_t cfgp2psci_hi_1;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_1_get(&cfgp2psci_hi_1);
        bdmf_session_print(session, "cfgp2psci_hi_1 = %u = 0x%x\n", cfgp2psci_hi_1, cfgp2psci_hi_1);
        break;
    }
    case BDMF_p2p_ae_sci_lo_2:
    {
        uint32_t cfgp2psci_lo_2;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_2_get(&cfgp2psci_lo_2);
        bdmf_session_print(session, "cfgp2psci_lo_2 = %u = 0x%x\n", cfgp2psci_lo_2, cfgp2psci_lo_2);
        break;
    }
    case BDMF_p2p_ae_sci_hi_2:
    {
        uint32_t cfgp2psci_hi_2;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_2_get(&cfgp2psci_hi_2);
        bdmf_session_print(session, "cfgp2psci_hi_2 = %u = 0x%x\n", cfgp2psci_hi_2, cfgp2psci_hi_2);
        break;
    }
    case BDMF_p2p_ae_sci_lo_3:
    {
        uint32_t cfgp2psci_lo_3;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_3_get(&cfgp2psci_lo_3);
        bdmf_session_print(session, "cfgp2psci_lo_3 = %u = 0x%x\n", cfgp2psci_lo_3, cfgp2psci_lo_3);
        break;
    }
    case BDMF_p2p_ae_sci_hi_3:
    {
        uint32_t cfgp2psci_hi_3;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_3_get(&cfgp2psci_hi_3);
        bdmf_session_print(session, "cfgp2psci_hi_3 = %u = 0x%x\n", cfgp2psci_hi_3, cfgp2psci_hi_3);
        break;
    }
    case BDMF_p2p_ae_sci_lo_4:
    {
        uint32_t cfgp2psci_lo_4;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_4_get(&cfgp2psci_lo_4);
        bdmf_session_print(session, "cfgp2psci_lo_4 = %u = 0x%x\n", cfgp2psci_lo_4, cfgp2psci_lo_4);
        break;
    }
    case BDMF_p2p_ae_sci_hi_4:
    {
        uint32_t cfgp2psci_hi_4;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_4_get(&cfgp2psci_hi_4);
        bdmf_session_print(session, "cfgp2psci_hi_4 = %u = 0x%x\n", cfgp2psci_hi_4, cfgp2psci_hi_4);
        break;
    }
    case BDMF_p2p_ae_sci_lo_5:
    {
        uint32_t cfgp2psci_lo_5;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_5_get(&cfgp2psci_lo_5);
        bdmf_session_print(session, "cfgp2psci_lo_5 = %u = 0x%x\n", cfgp2psci_lo_5, cfgp2psci_lo_5);
        break;
    }
    case BDMF_p2p_ae_sci_hi_5:
    {
        uint32_t cfgp2psci_hi_5;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_5_get(&cfgp2psci_hi_5);
        bdmf_session_print(session, "cfgp2psci_hi_5 = %u = 0x%x\n", cfgp2psci_hi_5, cfgp2psci_hi_5);
        break;
    }
    case BDMF_p2p_ae_sci_lo_6:
    {
        uint32_t cfgp2psci_lo_6;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_6_get(&cfgp2psci_lo_6);
        bdmf_session_print(session, "cfgp2psci_lo_6 = %u = 0x%x\n", cfgp2psci_lo_6, cfgp2psci_lo_6);
        break;
    }
    case BDMF_p2p_ae_sci_hi_6:
    {
        uint32_t cfgp2psci_hi_6;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_6_get(&cfgp2psci_hi_6);
        bdmf_session_print(session, "cfgp2psci_hi_6 = %u = 0x%x\n", cfgp2psci_hi_6, cfgp2psci_hi_6);
        break;
    }
    case BDMF_p2p_ae_sci_lo_7:
    {
        uint32_t cfgp2psci_lo_7;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_7_get(&cfgp2psci_lo_7);
        bdmf_session_print(session, "cfgp2psci_lo_7 = %u = 0x%x\n", cfgp2psci_lo_7, cfgp2psci_lo_7);
        break;
    }
    case BDMF_p2p_ae_sci_hi_7:
    {
        uint32_t cfgp2psci_hi_7;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_7_get(&cfgp2psci_hi_7);
        bdmf_session_print(session, "cfgp2psci_hi_7 = %u = 0x%x\n", cfgp2psci_hi_7, cfgp2psci_hi_7);
        break;
    }
    case BDMF_p2p_ae_sci_lo_8:
    {
        uint32_t cfgp2psci_lo_8;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_8_get(&cfgp2psci_lo_8);
        bdmf_session_print(session, "cfgp2psci_lo_8 = %u = 0x%x\n", cfgp2psci_lo_8, cfgp2psci_lo_8);
        break;
    }
    case BDMF_p2p_ae_sci_hi_8:
    {
        uint32_t cfgp2psci_hi_8;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_8_get(&cfgp2psci_hi_8);
        bdmf_session_print(session, "cfgp2psci_hi_8 = %u = 0x%x\n", cfgp2psci_hi_8, cfgp2psci_hi_8);
        break;
    }
    case BDMF_p2p_ae_sci_lo_9:
    {
        uint32_t cfgp2psci_lo_9;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_9_get(&cfgp2psci_lo_9);
        bdmf_session_print(session, "cfgp2psci_lo_9 = %u = 0x%x\n", cfgp2psci_lo_9, cfgp2psci_lo_9);
        break;
    }
    case BDMF_p2p_ae_sci_hi_9:
    {
        uint32_t cfgp2psci_hi_9;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_9_get(&cfgp2psci_hi_9);
        bdmf_session_print(session, "cfgp2psci_hi_9 = %u = 0x%x\n", cfgp2psci_hi_9, cfgp2psci_hi_9);
        break;
    }
    case BDMF_p2p_ae_sci_lo_10:
    {
        uint32_t cfgp2psci_lo_10;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_10_get(&cfgp2psci_lo_10);
        bdmf_session_print(session, "cfgp2psci_lo_10 = %u = 0x%x\n", cfgp2psci_lo_10, cfgp2psci_lo_10);
        break;
    }
    case BDMF_p2p_ae_sci_hi_10:
    {
        uint32_t cfgp2psci_hi_10;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_10_get(&cfgp2psci_hi_10);
        bdmf_session_print(session, "cfgp2psci_hi_10 = %u = 0x%x\n", cfgp2psci_hi_10, cfgp2psci_hi_10);
        break;
    }
    case BDMF_p2p_ae_sci_lo_11:
    {
        uint32_t cfgp2psci_lo_11;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_11_get(&cfgp2psci_lo_11);
        bdmf_session_print(session, "cfgp2psci_lo_11 = %u = 0x%x\n", cfgp2psci_lo_11, cfgp2psci_lo_11);
        break;
    }
    case BDMF_p2p_ae_sci_hi_11:
    {
        uint32_t cfgp2psci_hi_11;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_11_get(&cfgp2psci_hi_11);
        bdmf_session_print(session, "cfgp2psci_hi_11 = %u = 0x%x\n", cfgp2psci_hi_11, cfgp2psci_hi_11);
        break;
    }
    case BDMF_p2p_ae_sci_lo_12:
    {
        uint32_t cfgp2psci_lo_12;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_12_get(&cfgp2psci_lo_12);
        bdmf_session_print(session, "cfgp2psci_lo_12 = %u = 0x%x\n", cfgp2psci_lo_12, cfgp2psci_lo_12);
        break;
    }
    case BDMF_p2p_ae_sci_hi_12:
    {
        uint32_t cfgp2psci_hi_12;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_12_get(&cfgp2psci_hi_12);
        bdmf_session_print(session, "cfgp2psci_hi_12 = %u = 0x%x\n", cfgp2psci_hi_12, cfgp2psci_hi_12);
        break;
    }
    case BDMF_p2p_ae_sci_lo_13:
    {
        uint32_t cfgp2psci_lo_13;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_13_get(&cfgp2psci_lo_13);
        bdmf_session_print(session, "cfgp2psci_lo_13 = %u = 0x%x\n", cfgp2psci_lo_13, cfgp2psci_lo_13);
        break;
    }
    case BDMF_p2p_ae_sci_hi_13:
    {
        uint32_t cfgp2psci_hi_13;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_13_get(&cfgp2psci_hi_13);
        bdmf_session_print(session, "cfgp2psci_hi_13 = %u = 0x%x\n", cfgp2psci_hi_13, cfgp2psci_hi_13);
        break;
    }
    case BDMF_p2p_ae_sci_lo_14:
    {
        uint32_t cfgp2psci_lo_14;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_14_get(&cfgp2psci_lo_14);
        bdmf_session_print(session, "cfgp2psci_lo_14 = %u = 0x%x\n", cfgp2psci_lo_14, cfgp2psci_lo_14);
        break;
    }
    case BDMF_p2p_ae_sci_hi_14:
    {
        uint32_t cfgp2psci_hi_14;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_14_get(&cfgp2psci_hi_14);
        bdmf_session_print(session, "cfgp2psci_hi_14 = %u = 0x%x\n", cfgp2psci_hi_14, cfgp2psci_hi_14);
        break;
    }
    case BDMF_p2p_ae_sci_lo_15:
    {
        uint32_t cfgp2psci_lo_15;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_15_get(&cfgp2psci_lo_15);
        bdmf_session_print(session, "cfgp2psci_lo_15 = %u = 0x%x\n", cfgp2psci_lo_15, cfgp2psci_lo_15);
        break;
    }
    case BDMF_p2p_ae_sci_hi_15:
    {
        uint32_t cfgp2psci_hi_15;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_15_get(&cfgp2psci_hi_15);
        bdmf_session_print(session, "cfgp2psci_hi_15 = %u = 0x%x\n", cfgp2psci_hi_15, cfgp2psci_hi_15);
        break;
    }
    case BDMF_secrx_keynum_1:
    {
        bdmf_boolean keyStatRx_Hi;
        err = ag_drv_wan_xxvif_secrx_keynum_1_get(parm[1].value.unumber, &keyStatRx_Hi);
        bdmf_session_print(session, "keyStatRx_Hi = %u = 0x%x\n", keyStatRx_Hi, keyStatRx_Hi);
        break;
    }
    case BDMF_up_1588_ts_offset_lo:
    {
        uint32_t cfgup1588tsoffset_lo;
        err = ag_drv_wan_xxvif_up_1588_ts_offset_lo_get(&cfgup1588tsoffset_lo);
        bdmf_session_print(session, "cfgup1588tsoffset_lo = %u = 0x%x\n", cfgup1588tsoffset_lo, cfgup1588tsoffset_lo);
        break;
    }
    case BDMF_up_1588_ts_offset_hi:
    {
        uint8_t cfgcmhoffset;
        uint16_t cfgup1588tsoffset_hi;
        err = ag_drv_wan_xxvif_up_1588_ts_offset_hi_get(&cfgcmhoffset, &cfgup1588tsoffset_hi);
        bdmf_session_print(session, "cfgcmhoffset = %u = 0x%x\n", cfgcmhoffset, cfgcmhoffset);
        bdmf_session_print(session, "cfgup1588tsoffset_hi = %u = 0x%x\n", cfgup1588tsoffset_hi, cfgup1588tsoffset_hi);
        break;
    }
    case BDMF_up_1588_two_step_ts_ctl:
    {
        bdmf_boolean twostepffrd;
        uint8_t twostepffentries;
        err = ag_drv_wan_xxvif_up_1588_two_step_ts_ctl_get(&twostepffrd, &twostepffentries);
        bdmf_session_print(session, "twostepffrd = %u = 0x%x\n", twostepffrd, twostepffrd);
        bdmf_session_print(session, "twostepffentries = %u = 0x%x\n", twostepffentries, twostepffentries);
        break;
    }
    case BDMF_up_1588_two_step_ts_value_lo:
    {
        uint32_t twosteptimestamp_lo;
        err = ag_drv_wan_xxvif_up_1588_two_step_ts_value_lo_get(&twosteptimestamp_lo);
        bdmf_session_print(session, "twosteptimestamp_lo = %u = 0x%x\n", twosteptimestamp_lo, twosteptimestamp_lo);
        break;
    }
    case BDMF_up_1588_two_step_ts_value_hi:
    {
        uint16_t twosteptimestamp_hi;
        err = ag_drv_wan_xxvif_up_1588_two_step_ts_value_hi_get(&twosteptimestamp_hi);
        bdmf_session_print(session, "twosteptimestamp_hi = %u = 0x%x\n", twosteptimestamp_hi, twosteptimestamp_hi);
        break;
    }
    case BDMF_tx_sp:
    {
        uint16_t cfgspcnt;
        err = ag_drv_wan_xxvif_tx_sp_get(&cfgspcnt);
        bdmf_session_print(session, "cfgspcnt = %u = 0x%x\n", cfgspcnt, cfgspcnt);
        break;
    }
    case BDMF_extra_ipg:
    {
        uint8_t cfgextraipg;
        err = ag_drv_wan_xxvif_extra_ipg_get(&cfgextraipg);
        bdmf_session_print(session, "cfgextraipg = %u = 0x%x\n", cfgextraipg, cfgextraipg);
        break;
    }
    case BDMF_mpcp_sync_threshold:
    {
        uint32_t cfgmpcpsyncthresh;
        err = ag_drv_wan_xxvif_mpcp_sync_threshold_get(&cfgmpcpsyncthresh);
        bdmf_session_print(session, "cfgmpcpsyncthresh = %u = 0x%x\n", cfgmpcpsyncthresh, cfgmpcpsyncthresh);
        break;
    }
    case BDMF_sec_sci_lo:
    {
        uint32_t cfg_sci_lo;
        err = ag_drv_wan_xxvif_sec_sci_lo_get(&cfg_sci_lo);
        bdmf_session_print(session, "cfg_sci_lo = %u = 0x%x\n", cfg_sci_lo, cfg_sci_lo);
        break;
    }
    case BDMF_sec_sci_hi:
    {
        uint16_t cfg_sci_hi;
        err = ag_drv_wan_xxvif_sec_sci_hi_get(&cfg_sci_hi);
        bdmf_session_print(session, "cfg_sci_hi = %u = 0x%x\n", cfg_sci_hi, cfg_sci_hi);
        break;
    }
    case BDMF_zero_overhead_range_override:
    {
        bdmf_boolean cfg_en_zoh_rng_override;
        uint32_t cfg_zoh_rng_override;
        err = ag_drv_wan_xxvif_zero_overhead_range_override_get(&cfg_en_zoh_rng_override, &cfg_zoh_rng_override);
        bdmf_session_print(session, "cfg_en_zoh_rng_override = %u = 0x%x\n", cfg_en_zoh_rng_override, cfg_en_zoh_rng_override);
        bdmf_session_print(session, "cfg_zoh_rng_override = %u = 0x%x\n", cfg_zoh_rng_override, cfg_zoh_rng_override);
        break;
    }
    case BDMF_discovery_range:
    {
        uint32_t onu_range;
        err = ag_drv_wan_xxvif_discovery_range_get(&onu_range);
        bdmf_session_print(session, "onu_range = %u = 0x%x\n", onu_range, onu_range);
        break;
    }
    case BDMF_vlan_type_1:
    {
        uint16_t cfgvlantype_1;
        err = ag_drv_wan_xxvif_vlan_type_1_get(&cfgvlantype_1);
        bdmf_session_print(session, "cfgvlantype_1 = %u = 0x%x\n", cfgvlantype_1, cfgvlantype_1);
        break;
    }
    case BDMF_manage_pkt_type:
    {
        uint16_t cfgtxmanagetype;
        err = ag_drv_wan_xxvif_manage_pkt_type_get(&cfgtxmanagetype);
        bdmf_session_print(session, "cfgtxmanagetype = %u = 0x%x\n", cfgtxmanagetype, cfgtxmanagetype);
        break;
    }
    case BDMF_plid:
    {
        uint16_t cfg_plid;
        err = ag_drv_wan_xxvif_plid_get(&cfg_plid);
        bdmf_session_print(session, "cfg_plid = %u = 0x%x\n", cfg_plid, cfg_plid);
        break;
    }
    case BDMF_xpn_mof_cnt:
    {
        uint16_t xpnmofframecnt;
        err = ag_drv_wan_xxvif_xpn_mof_cnt_get(&xpnmofframecnt);
        bdmf_session_print(session, "xpnmofframecnt = %u = 0x%x\n", xpnmofframecnt, xpnmofframecnt);
        break;
    }
    case BDMF_port_data_8:
    {
        uint32_t portdata8;
        err = ag_drv_wan_xxvif_port_data_8_get(&portdata8);
        bdmf_session_print(session, "portdata8 = %u = 0x%x\n", portdata8, portdata8);
        break;
    }
    case BDMF_port_data_9:
    {
        uint32_t portdata9;
        err = ag_drv_wan_xxvif_port_data_9_get(&portdata9);
        bdmf_session_print(session, "portdata9 = %u = 0x%x\n", portdata9, portdata9);
        break;
    }
    case BDMF_port_data_10:
    {
        uint32_t portdata10;
        err = ag_drv_wan_xxvif_port_data_10_get(&portdata10);
        bdmf_session_print(session, "portdata10 = %u = 0x%x\n", portdata10, portdata10);
        break;
    }
    case BDMF_sec_tx_ssci:
    {
        uint32_t cfg_macsec_xpn_tx_ssci;
        err = ag_drv_wan_xxvif_sec_tx_ssci_get(&cfg_macsec_xpn_tx_ssci);
        bdmf_session_print(session, "cfg_macsec_xpn_tx_ssci = %u = 0x%x\n", cfg_macsec_xpn_tx_ssci, cfg_macsec_xpn_tx_ssci);
        break;
    }
    case BDMF_sec_tx_salt_0:
    {
        uint32_t cfg_macsec_xpn_tx_salt_0;
        err = ag_drv_wan_xxvif_sec_tx_salt_0_get(&cfg_macsec_xpn_tx_salt_0);
        bdmf_session_print(session, "cfg_macsec_xpn_tx_salt_0 = %u = 0x%x\n", cfg_macsec_xpn_tx_salt_0, cfg_macsec_xpn_tx_salt_0);
        break;
    }
    case BDMF_sec_tx_salt_1:
    {
        uint32_t cfg_macsec_xpn_tx_salt_1;
        err = ag_drv_wan_xxvif_sec_tx_salt_1_get(&cfg_macsec_xpn_tx_salt_1);
        bdmf_session_print(session, "cfg_macsec_xpn_tx_salt_1 = %u = 0x%x\n", cfg_macsec_xpn_tx_salt_1, cfg_macsec_xpn_tx_salt_1);
        break;
    }
    case BDMF_sec_tx_salt_2:
    {
        uint32_t cfg_macsec_xpn_tx_salt_2;
        err = ag_drv_wan_xxvif_sec_tx_salt_2_get(&cfg_macsec_xpn_tx_salt_2);
        bdmf_session_print(session, "cfg_macsec_xpn_tx_salt_2 = %u = 0x%x\n", cfg_macsec_xpn_tx_salt_2, cfg_macsec_xpn_tx_salt_2);
        break;
    }
    case BDMF_sec_rx_ssci:
    {
        uint32_t cfg_macsec_xpn_rx_ssci;
        err = ag_drv_wan_xxvif_sec_rx_ssci_get(&cfg_macsec_xpn_rx_ssci);
        bdmf_session_print(session, "cfg_macsec_xpn_rx_ssci = %u = 0x%x\n", cfg_macsec_xpn_rx_ssci, cfg_macsec_xpn_rx_ssci);
        break;
    }
    case BDMF_sec_rx_salt_0:
    {
        uint32_t cfg_macsec_xpn_rx_salt_0;
        err = ag_drv_wan_xxvif_sec_rx_salt_0_get(&cfg_macsec_xpn_rx_salt_0);
        bdmf_session_print(session, "cfg_macsec_xpn_rx_salt_0 = %u = 0x%x\n", cfg_macsec_xpn_rx_salt_0, cfg_macsec_xpn_rx_salt_0);
        break;
    }
    case BDMF_sec_rx_salt_1:
    {
        uint32_t cfg_macsec_xpn_rx_salt_1;
        err = ag_drv_wan_xxvif_sec_rx_salt_1_get(&cfg_macsec_xpn_rx_salt_1);
        bdmf_session_print(session, "cfg_macsec_xpn_rx_salt_1 = %u = 0x%x\n", cfg_macsec_xpn_rx_salt_1, cfg_macsec_xpn_rx_salt_1);
        break;
    }
    case BDMF_sec_rx_salt_2:
    {
        uint32_t cfg_macsec_xpn_rx_salt_2;
        err = ag_drv_wan_xxvif_sec_rx_salt_2_get(&cfg_macsec_xpn_rx_salt_2);
        bdmf_session_print(session, "cfg_macsec_xpn_rx_salt_2 = %u = 0x%x\n", cfg_macsec_xpn_rx_salt_2, cfg_macsec_xpn_rx_salt_2);
        break;
    }
    case BDMF_p2p_ae_sci_lo_16:
    {
        uint32_t cfgp2psci_lo_16;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_16_get(&cfgp2psci_lo_16);
        bdmf_session_print(session, "cfgp2psci_lo_16 = %u = 0x%x\n", cfgp2psci_lo_16, cfgp2psci_lo_16);
        break;
    }
    case BDMF_p2p_ae_sci_hi_16:
    {
        uint32_t cfgp2psci_hi_16;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_16_get(&cfgp2psci_hi_16);
        bdmf_session_print(session, "cfgp2psci_hi_16 = %u = 0x%x\n", cfgp2psci_hi_16, cfgp2psci_hi_16);
        break;
    }
    case BDMF_p2p_ae_sci_lo_17:
    {
        uint32_t cfgp2psci_lo_17;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_17_get(&cfgp2psci_lo_17);
        bdmf_session_print(session, "cfgp2psci_lo_17 = %u = 0x%x\n", cfgp2psci_lo_17, cfgp2psci_lo_17);
        break;
    }
    case BDMF_p2p_ae_sci_hi_17:
    {
        uint32_t cfgp2psci_hi_17;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_17_get(&cfgp2psci_hi_17);
        bdmf_session_print(session, "cfgp2psci_hi_17 = %u = 0x%x\n", cfgp2psci_hi_17, cfgp2psci_hi_17);
        break;
    }
    case BDMF_p2p_ae_sci_lo_18:
    {
        uint32_t cfgp2psci_lo_18;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_18_get(&cfgp2psci_lo_18);
        bdmf_session_print(session, "cfgp2psci_lo_18 = %u = 0x%x\n", cfgp2psci_lo_18, cfgp2psci_lo_18);
        break;
    }
    case BDMF_p2p_ae_sci_hi_18:
    {
        uint32_t cfgp2psci_hi_18;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_18_get(&cfgp2psci_hi_18);
        bdmf_session_print(session, "cfgp2psci_hi_18 = %u = 0x%x\n", cfgp2psci_hi_18, cfgp2psci_hi_18);
        break;
    }
    case BDMF_p2p_ae_sci_lo_19:
    {
        uint32_t cfgp2psci_lo_19;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_19_get(&cfgp2psci_lo_19);
        bdmf_session_print(session, "cfgp2psci_lo_19 = %u = 0x%x\n", cfgp2psci_lo_19, cfgp2psci_lo_19);
        break;
    }
    case BDMF_p2p_ae_sci_hi_19:
    {
        uint32_t cfgp2psci_hi_19;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_19_get(&cfgp2psci_hi_19);
        bdmf_session_print(session, "cfgp2psci_hi_19 = %u = 0x%x\n", cfgp2psci_hi_19, cfgp2psci_hi_19);
        break;
    }
    case BDMF_p2p_ae_sci_lo_20:
    {
        uint32_t cfgp2psci_lo_20;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_20_get(&cfgp2psci_lo_20);
        bdmf_session_print(session, "cfgp2psci_lo_20 = %u = 0x%x\n", cfgp2psci_lo_20, cfgp2psci_lo_20);
        break;
    }
    case BDMF_p2p_ae_sci_hi_20:
    {
        uint32_t cfgp2psci_hi_20;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_20_get(&cfgp2psci_hi_20);
        bdmf_session_print(session, "cfgp2psci_hi_20 = %u = 0x%x\n", cfgp2psci_hi_20, cfgp2psci_hi_20);
        break;
    }
    case BDMF_p2p_ae_sci_lo_21:
    {
        uint32_t cfgp2psci_lo_21;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_21_get(&cfgp2psci_lo_21);
        bdmf_session_print(session, "cfgp2psci_lo_21 = %u = 0x%x\n", cfgp2psci_lo_21, cfgp2psci_lo_21);
        break;
    }
    case BDMF_p2p_ae_sci_hi_21:
    {
        uint32_t cfgp2psci_hi_21;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_21_get(&cfgp2psci_hi_21);
        bdmf_session_print(session, "cfgp2psci_hi_21 = %u = 0x%x\n", cfgp2psci_hi_21, cfgp2psci_hi_21);
        break;
    }
    case BDMF_p2p_ae_sci_lo_22:
    {
        uint32_t cfgp2psci_lo_22;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_22_get(&cfgp2psci_lo_22);
        bdmf_session_print(session, "cfgp2psci_lo_22 = %u = 0x%x\n", cfgp2psci_lo_22, cfgp2psci_lo_22);
        break;
    }
    case BDMF_p2p_ae_sci_hi_22:
    {
        uint32_t cfgp2psci_hi_22;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_22_get(&cfgp2psci_hi_22);
        bdmf_session_print(session, "cfgp2psci_hi_22 = %u = 0x%x\n", cfgp2psci_hi_22, cfgp2psci_hi_22);
        break;
    }
    case BDMF_p2p_ae_sci_lo_23:
    {
        uint32_t cfgp2psci_lo_23;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_23_get(&cfgp2psci_lo_23);
        bdmf_session_print(session, "cfgp2psci_lo_23 = %u = 0x%x\n", cfgp2psci_lo_23, cfgp2psci_lo_23);
        break;
    }
    case BDMF_p2p_ae_sci_hi_23:
    {
        uint32_t cfgp2psci_hi_23;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_23_get(&cfgp2psci_hi_23);
        bdmf_session_print(session, "cfgp2psci_hi_23 = %u = 0x%x\n", cfgp2psci_hi_23, cfgp2psci_hi_23);
        break;
    }
    case BDMF_p2p_ae_sci_lo_24:
    {
        uint32_t cfgp2psci_lo_24;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_24_get(&cfgp2psci_lo_24);
        bdmf_session_print(session, "cfgp2psci_lo_24 = %u = 0x%x\n", cfgp2psci_lo_24, cfgp2psci_lo_24);
        break;
    }
    case BDMF_p2p_ae_sci_hi_24:
    {
        uint32_t cfgp2psci_hi_24;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_24_get(&cfgp2psci_hi_24);
        bdmf_session_print(session, "cfgp2psci_hi_24 = %u = 0x%x\n", cfgp2psci_hi_24, cfgp2psci_hi_24);
        break;
    }
    case BDMF_p2p_ae_sci_lo_25:
    {
        uint32_t cfgp2psci_lo_25;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_25_get(&cfgp2psci_lo_25);
        bdmf_session_print(session, "cfgp2psci_lo_25 = %u = 0x%x\n", cfgp2psci_lo_25, cfgp2psci_lo_25);
        break;
    }
    case BDMF_p2p_ae_sci_hi_25:
    {
        uint32_t cfgp2psci_hi_25;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_25_get(&cfgp2psci_hi_25);
        bdmf_session_print(session, "cfgp2psci_hi_25 = %u = 0x%x\n", cfgp2psci_hi_25, cfgp2psci_hi_25);
        break;
    }
    case BDMF_p2p_ae_sci_lo_26:
    {
        uint32_t cfgp2psci_lo_26;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_26_get(&cfgp2psci_lo_26);
        bdmf_session_print(session, "cfgp2psci_lo_26 = %u = 0x%x\n", cfgp2psci_lo_26, cfgp2psci_lo_26);
        break;
    }
    case BDMF_p2p_ae_sci_hi_26:
    {
        uint32_t cfgp2psci_hi_26;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_26_get(&cfgp2psci_hi_26);
        bdmf_session_print(session, "cfgp2psci_hi_26 = %u = 0x%x\n", cfgp2psci_hi_26, cfgp2psci_hi_26);
        break;
    }
    case BDMF_p2p_ae_sci_lo_27:
    {
        uint32_t cfgp2psci_lo_27;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_27_get(&cfgp2psci_lo_27);
        bdmf_session_print(session, "cfgp2psci_lo_27 = %u = 0x%x\n", cfgp2psci_lo_27, cfgp2psci_lo_27);
        break;
    }
    case BDMF_p2p_ae_sci_hi_27:
    {
        uint32_t cfgp2psci_hi_27;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_27_get(&cfgp2psci_hi_27);
        bdmf_session_print(session, "cfgp2psci_hi_27 = %u = 0x%x\n", cfgp2psci_hi_27, cfgp2psci_hi_27);
        break;
    }
    case BDMF_p2p_ae_sci_lo_28:
    {
        uint32_t cfgp2psci_lo_28;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_28_get(&cfgp2psci_lo_28);
        bdmf_session_print(session, "cfgp2psci_lo_28 = %u = 0x%x\n", cfgp2psci_lo_28, cfgp2psci_lo_28);
        break;
    }
    case BDMF_p2p_ae_sci_hi_28:
    {
        uint32_t cfgp2psci_hi_28;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_28_get(&cfgp2psci_hi_28);
        bdmf_session_print(session, "cfgp2psci_hi_28 = %u = 0x%x\n", cfgp2psci_hi_28, cfgp2psci_hi_28);
        break;
    }
    case BDMF_p2p_ae_sci_lo_29:
    {
        uint32_t cfgp2psci_lo_29;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_29_get(&cfgp2psci_lo_29);
        bdmf_session_print(session, "cfgp2psci_lo_29 = %u = 0x%x\n", cfgp2psci_lo_29, cfgp2psci_lo_29);
        break;
    }
    case BDMF_p2p_ae_sci_hi_29:
    {
        uint32_t cfgp2psci_hi_29;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_29_get(&cfgp2psci_hi_29);
        bdmf_session_print(session, "cfgp2psci_hi_29 = %u = 0x%x\n", cfgp2psci_hi_29, cfgp2psci_hi_29);
        break;
    }
    case BDMF_p2p_ae_sci_lo_30:
    {
        uint32_t cfgp2psci_lo_30;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_30_get(&cfgp2psci_lo_30);
        bdmf_session_print(session, "cfgp2psci_lo_30 = %u = 0x%x\n", cfgp2psci_lo_30, cfgp2psci_lo_30);
        break;
    }
    case BDMF_p2p_ae_sci_hi_30:
    {
        uint32_t cfgp2psci_hi_30;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_30_get(&cfgp2psci_hi_30);
        bdmf_session_print(session, "cfgp2psci_hi_30 = %u = 0x%x\n", cfgp2psci_hi_30, cfgp2psci_hi_30);
        break;
    }
    case BDMF_p2p_ae_sci_lo_31:
    {
        uint32_t cfgp2psci_lo_31;
        err = ag_drv_wan_xxvif_p2p_ae_sci_lo_31_get(&cfgp2psci_lo_31);
        bdmf_session_print(session, "cfgp2psci_lo_31 = %u = 0x%x\n", cfgp2psci_lo_31, cfgp2psci_lo_31);
        break;
    }
    case BDMF_p2p_ae_sci_hi_31:
    {
        uint32_t cfgp2psci_hi_31;
        err = ag_drv_wan_xxvif_p2p_ae_sci_hi_31_get(&cfgp2psci_hi_31);
        bdmf_session_print(session, "cfgp2psci_hi_31 = %u = 0x%x\n", cfgp2psci_hi_31, cfgp2psci_hi_31);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_wan_xxvif_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    bdmf_error_t err = BDMF_ERR_OK;

    {
        wan_xxvif_ctl ctl = {.rxencrypten=gtmv(m, 1), .cfgdisrxdasaencrpt=gtmv(m, 1), .rxencryptmode=gtmv(m, 2), .txencrypten=gtmv(m, 1), .cfgdistxdasaencrpt=gtmv(m, 1), .txencryptmode=gtmv(m, 2), .cfgencrc8bitflip=gtmv(m, 1), .cfgllidmodemsk=gtmv(m, 1), .cfgxpnbadcrc32=gtmv(m, 1), .cfgdisdiscinfo=gtmv(m, 1), .cfgtxfcs2bmode=gtmv(m, 1), .cfgpmctxencrc8bad=gtmv(m, 1), .cfgenp2p=gtmv(m, 1), .cfgllidpromiscuousmode=gtmv(m, 1), .cfgenponpreamble=gtmv(m, 1), .cfgpmcrxencrc8chk=gtmv(m, 1), .cfgentx1588=gtmv(m, 1), .cfgfecen=gtmv(m, 1), .cfgdistxmanageencrpt=gtmv(m, 1), .cfgentxfcsappend=gtmv(m, 1), .cfgenup10gshortipg=gtmv(m, 1), .xxvifnotrdy=gtmv(m, 1), .xxvifdtportrstn=gtmv(m, 1), .xpntxrstn=gtmv(m, 1), .pmctxrstn=gtmv(m, 1), .sectxrstn=gtmv(m, 1), .cfgdistxoamencrpt=gtmv(m, 1), .cfgdistxmpcpencrpt=gtmv(m, 1), .pmcrxrstn=gtmv(m, 1), .secrxrstn=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_ctl_set( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", ctl.rxencrypten, ctl.cfgdisrxdasaencrpt, ctl.rxencryptmode, ctl.txencrypten, ctl.cfgdistxdasaencrpt, ctl.txencryptmode, ctl.cfgencrc8bitflip, ctl.cfgllidmodemsk, ctl.cfgxpnbadcrc32, ctl.cfgdisdiscinfo, ctl.cfgtxfcs2bmode, ctl.cfgpmctxencrc8bad, ctl.cfgenp2p, ctl.cfgllidpromiscuousmode, ctl.cfgenponpreamble, ctl.cfgpmcrxencrc8chk, ctl.cfgentx1588, ctl.cfgfecen, ctl.cfgdistxmanageencrpt, ctl.cfgentxfcsappend, ctl.cfgenup10gshortipg, ctl.xxvifnotrdy, ctl.xxvifdtportrstn, ctl.xpntxrstn, ctl.pmctxrstn, ctl.sectxrstn, ctl.cfgdistxoamencrpt, ctl.cfgdistxmpcpencrpt, ctl.pmcrxrstn, ctl.secrxrstn);
        if(!err) ag_drv_wan_xxvif_ctl_set(&ctl);
        if(!err) ag_drv_wan_xxvif_ctl_get( &ctl);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_ctl_get( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", ctl.rxencrypten, ctl.cfgdisrxdasaencrpt, ctl.rxencryptmode, ctl.txencrypten, ctl.cfgdistxdasaencrpt, ctl.txencryptmode, ctl.cfgencrc8bitflip, ctl.cfgllidmodemsk, ctl.cfgxpnbadcrc32, ctl.cfgdisdiscinfo, ctl.cfgtxfcs2bmode, ctl.cfgpmctxencrc8bad, ctl.cfgenp2p, ctl.cfgllidpromiscuousmode, ctl.cfgenponpreamble, ctl.cfgpmcrxencrc8chk, ctl.cfgentx1588, ctl.cfgfecen, ctl.cfgdistxmanageencrpt, ctl.cfgentxfcsappend, ctl.cfgenup10gshortipg, ctl.xxvifnotrdy, ctl.xxvifdtportrstn, ctl.xpntxrstn, ctl.pmctxrstn, ctl.sectxrstn, ctl.cfgdistxoamencrpt, ctl.cfgdistxmpcpencrpt, ctl.pmcrxrstn, ctl.secrxrstn);
        if(err || ctl.rxencrypten!=gtmv(m, 1) || ctl.cfgdisrxdasaencrpt!=gtmv(m, 1) || ctl.rxencryptmode!=gtmv(m, 2) || ctl.txencrypten!=gtmv(m, 1) || ctl.cfgdistxdasaencrpt!=gtmv(m, 1) || ctl.txencryptmode!=gtmv(m, 2) || ctl.cfgencrc8bitflip!=gtmv(m, 1) || ctl.cfgllidmodemsk!=gtmv(m, 1) || ctl.cfgxpnbadcrc32!=gtmv(m, 1) || ctl.cfgdisdiscinfo!=gtmv(m, 1) || ctl.cfgtxfcs2bmode!=gtmv(m, 1) || ctl.cfgpmctxencrc8bad!=gtmv(m, 1) || ctl.cfgenp2p!=gtmv(m, 1) || ctl.cfgllidpromiscuousmode!=gtmv(m, 1) || ctl.cfgenponpreamble!=gtmv(m, 1) || ctl.cfgpmcrxencrc8chk!=gtmv(m, 1) || ctl.cfgentx1588!=gtmv(m, 1) || ctl.cfgfecen!=gtmv(m, 1) || ctl.cfgdistxmanageencrpt!=gtmv(m, 1) || ctl.cfgentxfcsappend!=gtmv(m, 1) || ctl.cfgenup10gshortipg!=gtmv(m, 1) || ctl.xxvifnotrdy!=gtmv(m, 1) || ctl.xxvifdtportrstn!=gtmv(m, 1) || ctl.xpntxrstn!=gtmv(m, 1) || ctl.pmctxrstn!=gtmv(m, 1) || ctl.sectxrstn!=gtmv(m, 1) || ctl.cfgdistxoamencrpt!=gtmv(m, 1) || ctl.cfgdistxmpcpencrpt!=gtmv(m, 1) || ctl.pmcrxrstn!=gtmv(m, 1) || ctl.secrxrstn!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan_xxvif_int_status int_status = {.txkey_err_ev_int=gtmv(m, 1), .rxkey_err_ev_3_int=gtmv(m, 1), .rxkey_err_ev_2_int=gtmv(m, 1), .rxkey_err_ev_1_int=gtmv(m, 1), .rxkey_err_ev_0_int=gtmv(m, 1), .onestepdetctwtfrag=gtmv(m, 1), .ts1588pktabort=gtmv(m, 1), .ts1588twostepff=gtmv(m, 1), .dataexceedenvsize=gtmv(m, 1), .secrxrplyprtctabrtint=gtmv(m, 1), .sectxpktnummaxint=gtmv(m, 1), .tsfullupdint=gtmv(m, 1), .negtimeint=gtmv(m, 1), .pmctsjttrint=gtmv(m, 1), .secrxoutffovrflwint=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_int_status_set( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", int_status.txkey_err_ev_int, int_status.rxkey_err_ev_3_int, int_status.rxkey_err_ev_2_int, int_status.rxkey_err_ev_1_int, int_status.rxkey_err_ev_0_int, int_status.onestepdetctwtfrag, int_status.ts1588pktabort, int_status.ts1588twostepff, int_status.dataexceedenvsize, int_status.secrxrplyprtctabrtint, int_status.sectxpktnummaxint, int_status.tsfullupdint, int_status.negtimeint, int_status.pmctsjttrint, int_status.secrxoutffovrflwint);
        if(!err) ag_drv_wan_xxvif_int_status_set(&int_status);
        if(!err) ag_drv_wan_xxvif_int_status_get( &int_status);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_int_status_get( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", int_status.txkey_err_ev_int, int_status.rxkey_err_ev_3_int, int_status.rxkey_err_ev_2_int, int_status.rxkey_err_ev_1_int, int_status.rxkey_err_ev_0_int, int_status.onestepdetctwtfrag, int_status.ts1588pktabort, int_status.ts1588twostepff, int_status.dataexceedenvsize, int_status.secrxrplyprtctabrtint, int_status.sectxpktnummaxint, int_status.tsfullupdint, int_status.negtimeint, int_status.pmctsjttrint, int_status.secrxoutffovrflwint);
        if(err || int_status.txkey_err_ev_int!=gtmv(m, 1) || int_status.rxkey_err_ev_3_int!=gtmv(m, 1) || int_status.rxkey_err_ev_2_int!=gtmv(m, 1) || int_status.rxkey_err_ev_1_int!=gtmv(m, 1) || int_status.rxkey_err_ev_0_int!=gtmv(m, 1) || int_status.onestepdetctwtfrag!=gtmv(m, 1) || int_status.ts1588pktabort!=gtmv(m, 1) || int_status.ts1588twostepff!=gtmv(m, 1) || int_status.dataexceedenvsize!=gtmv(m, 1) || int_status.secrxrplyprtctabrtint!=gtmv(m, 1) || int_status.sectxpktnummaxint!=gtmv(m, 1) || int_status.tsfullupdint!=gtmv(m, 1) || int_status.negtimeint!=gtmv(m, 1) || int_status.pmctsjttrint!=gtmv(m, 1) || int_status.secrxoutffovrflwint!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan_xxvif_int_mask int_mask = {.msk_txkey_err_ev_3_int=gtmv(m, 1), .msk_rxkey_err_ev_3_int=gtmv(m, 1), .msk_rxkey_err_ev_2_int=gtmv(m, 1), .msk_rxkey_err_ev_1_int=gtmv(m, 1), .msk_rxkey_err_ev_0_int=gtmv(m, 1), .onestepdetctwtfragmsk=gtmv(m, 1), .ts1588pktabortmsk=gtmv(m, 1), .ts1588twostepffmsk=gtmv(m, 1), .mskdataexceedenvsize=gtmv(m, 1), .msksecrxreplayprotctabort=gtmv(m, 1), .mskpktnumthreshint=gtmv(m, 1), .msktsfullupdint=gtmv(m, 1), .msknegtimeint=gtmv(m, 1), .mskpmctsjttrint=gtmv(m, 1), .msksecrxoutffint=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_int_mask_set( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", int_mask.msk_txkey_err_ev_3_int, int_mask.msk_rxkey_err_ev_3_int, int_mask.msk_rxkey_err_ev_2_int, int_mask.msk_rxkey_err_ev_1_int, int_mask.msk_rxkey_err_ev_0_int, int_mask.onestepdetctwtfragmsk, int_mask.ts1588pktabortmsk, int_mask.ts1588twostepffmsk, int_mask.mskdataexceedenvsize, int_mask.msksecrxreplayprotctabort, int_mask.mskpktnumthreshint, int_mask.msktsfullupdint, int_mask.msknegtimeint, int_mask.mskpmctsjttrint, int_mask.msksecrxoutffint);
        if(!err) ag_drv_wan_xxvif_int_mask_set(&int_mask);
        if(!err) ag_drv_wan_xxvif_int_mask_get( &int_mask);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_int_mask_get( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", int_mask.msk_txkey_err_ev_3_int, int_mask.msk_rxkey_err_ev_3_int, int_mask.msk_rxkey_err_ev_2_int, int_mask.msk_rxkey_err_ev_1_int, int_mask.msk_rxkey_err_ev_0_int, int_mask.onestepdetctwtfragmsk, int_mask.ts1588pktabortmsk, int_mask.ts1588twostepffmsk, int_mask.mskdataexceedenvsize, int_mask.msksecrxreplayprotctabort, int_mask.mskpktnumthreshint, int_mask.msktsfullupdint, int_mask.msknegtimeint, int_mask.mskpmctsjttrint, int_mask.msksecrxoutffint);
        if(err || int_mask.msk_txkey_err_ev_3_int!=gtmv(m, 1) || int_mask.msk_rxkey_err_ev_3_int!=gtmv(m, 1) || int_mask.msk_rxkey_err_ev_2_int!=gtmv(m, 1) || int_mask.msk_rxkey_err_ev_1_int!=gtmv(m, 1) || int_mask.msk_rxkey_err_ev_0_int!=gtmv(m, 1) || int_mask.onestepdetctwtfragmsk!=gtmv(m, 1) || int_mask.ts1588pktabortmsk!=gtmv(m, 1) || int_mask.ts1588twostepffmsk!=gtmv(m, 1) || int_mask.mskdataexceedenvsize!=gtmv(m, 1) || int_mask.msksecrxreplayprotctabort!=gtmv(m, 1) || int_mask.mskpktnumthreshint!=gtmv(m, 1) || int_mask.msktsfullupdint!=gtmv(m, 1) || int_mask.msknegtimeint!=gtmv(m, 1) || int_mask.mskpmctsjttrint!=gtmv(m, 1) || int_mask.msksecrxoutffint!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean dataportbusy=gtmv(m, 1);
        uint8_t portselect=gtmv(m, 6);
        uint8_t portopcode=gtmv(m, 8);
        uint16_t portaddress=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_command_set( %u %u %u %u)\n", dataportbusy, portselect, portopcode, portaddress);
        if(!err) ag_drv_wan_xxvif_port_command_set(dataportbusy, portselect, portopcode, portaddress);
        if(!err) ag_drv_wan_xxvif_port_command_get( &dataportbusy, &portselect, &portopcode, &portaddress);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_command_get( %u %u %u %u)\n", dataportbusy, portselect, portopcode, portaddress);
        if(err || dataportbusy!=gtmv(m, 1) || portselect!=gtmv(m, 6) || portopcode!=gtmv(m, 8) || portaddress!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t portdata0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_0_set( %u)\n", portdata0);
        if(!err) ag_drv_wan_xxvif_port_data_0_set(portdata0);
        if(!err) ag_drv_wan_xxvif_port_data_0_get( &portdata0);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_0_get( %u)\n", portdata0);
        if(err || portdata0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t portdata1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_1_set( %u)\n", portdata1);
        if(!err) ag_drv_wan_xxvif_port_data_1_set(portdata1);
        if(!err) ag_drv_wan_xxvif_port_data_1_get( &portdata1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_1_get( %u)\n", portdata1);
        if(err || portdata1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t portdata2=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_2_set( %u)\n", portdata2);
        if(!err) ag_drv_wan_xxvif_port_data_2_set(portdata2);
        if(!err) ag_drv_wan_xxvif_port_data_2_get( &portdata2);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_2_get( %u)\n", portdata2);
        if(err || portdata2!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t portdata3=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_3_set( %u)\n", portdata3);
        if(!err) ag_drv_wan_xxvif_port_data_3_set(portdata3);
        if(!err) ag_drv_wan_xxvif_port_data_3_get( &portdata3);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_3_get( %u)\n", portdata3);
        if(err || portdata3!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t portdata4=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_4_set( %u)\n", portdata4);
        if(!err) ag_drv_wan_xxvif_port_data_4_set(portdata4);
        if(!err) ag_drv_wan_xxvif_port_data_4_get( &portdata4);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_4_get( %u)\n", portdata4);
        if(err || portdata4!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t portdata5=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_5_set( %u)\n", portdata5);
        if(!err) ag_drv_wan_xxvif_port_data_5_set(portdata5);
        if(!err) ag_drv_wan_xxvif_port_data_5_get( &portdata5);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_5_get( %u)\n", portdata5);
        if(err || portdata5!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t portdata6=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_6_set( %u)\n", portdata6);
        if(!err) ag_drv_wan_xxvif_port_data_6_set(portdata6);
        if(!err) ag_drv_wan_xxvif_port_data_6_get( &portdata6);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_6_get( %u)\n", portdata6);
        if(err || portdata6!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t portdata7=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_7_set( %u)\n", portdata7);
        if(!err) ag_drv_wan_xxvif_port_data_7_set(portdata7);
        if(!err) ag_drv_wan_xxvif_port_data_7_get( &portdata7);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_7_get( %u)\n", portdata7);
        if(err || portdata7!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfgmacsecethertype=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_macsec_set( %u)\n", cfgmacsecethertype);
        if(!err) ag_drv_wan_xxvif_macsec_set(cfgmacsecethertype);
        if(!err) ag_drv_wan_xxvif_macsec_get( &cfgmacsecethertype);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_macsec_get( %u)\n", cfgmacsecethertype);
        if(err || cfgmacsecethertype!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfgendefcnt=gtmv(m, 1);
        uint16_t cfgxpnxmtoffset=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_xpn_xmt_offset_set( %u %u)\n", cfgendefcnt, cfgxpnxmtoffset);
        if(!err) ag_drv_wan_xxvif_xpn_xmt_offset_set(cfgendefcnt, cfgxpnxmtoffset);
        if(!err) ag_drv_wan_xxvif_xpn_xmt_offset_get( &cfgendefcnt, &cfgxpnxmtoffset);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_xpn_xmt_offset_get( %u %u)\n", cfgendefcnt, cfgxpnxmtoffset);
        if(err || cfgendefcnt!=gtmv(m, 1) || cfgxpnxmtoffset!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgxpnmpcptsoffset=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_xpn_timestamp_offset_set( %u)\n", cfgxpnmpcptsoffset);
        if(!err) ag_drv_wan_xxvif_xpn_timestamp_offset_set(cfgxpnmpcptsoffset);
        if(!err) ag_drv_wan_xxvif_xpn_timestamp_offset_get( &cfgxpnmpcptsoffset);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_xpn_timestamp_offset_get( %u)\n", cfgxpnmpcptsoffset);
        if(err || cfgxpnmpcptsoffset!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgtsjttrthresh=gtmv(m, 31);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_ts_jitter_thresh_set( %u)\n", cfgtsjttrthresh);
        if(!err) ag_drv_wan_xxvif_ts_jitter_thresh_set(cfgtsjttrthresh);
        if(!err) ag_drv_wan_xxvif_ts_jitter_thresh_get( &cfgtsjttrthresh);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_ts_jitter_thresh_get( %u)\n", cfgtsjttrthresh);
        if(err || cfgtsjttrthresh!=gtmv(m, 31))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfgtsfullupdthr=gtmv(m, 16);
        uint8_t cfgtsupdper=gtmv(m, 8);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_ts_update_set( %u %u)\n", cfgtsfullupdthr, cfgtsupdper);
        if(!err) ag_drv_wan_xxvif_ts_update_set(cfgtsfullupdthr, cfgtsupdper);
        if(!err) ag_drv_wan_xxvif_ts_update_get( &cfgtsfullupdthr, &cfgtsupdper);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_ts_update_get( %u %u)\n", cfgtsfullupdthr, cfgtsupdper);
        if(err || cfgtsfullupdthr!=gtmv(m, 16) || cfgtsupdper!=gtmv(m, 8))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfgdiscinfofld=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_discover_info_set( %u)\n", cfgdiscinfofld);
        if(!err) ag_drv_wan_xxvif_discover_info_set(cfgdiscinfofld);
        if(!err) ag_drv_wan_xxvif_discover_info_get( &cfgdiscinfofld);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_discover_info_get( %u)\n", cfgdiscinfofld);
        if(err || cfgdiscinfofld!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t link_idx=gtmv(m, 5);
        bdmf_boolean keyStatRx=gtmv(m, 1);
        if(!err) ag_drv_wan_xxvif_secrx_keynum_get( link_idx, &keyStatRx);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_secrx_keynum_get( %u %u)\n", link_idx, keyStatRx);
    }
    {
        uint8_t link_idx=gtmv(m, 5);
        bdmf_boolean enEncryptRx=gtmv(m, 1);
        if(!err) ag_drv_wan_xxvif_secrx_encrypt_get( link_idx, &enEncryptRx);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_secrx_encrypt_get( %u %u)\n", link_idx, enEncryptRx);
    }
    {
        uint32_t pmcrxframecnt=gtmv(m, 32);
        if(!err) ag_drv_wan_xxvif_pmc_frame_rx_cnt_get( &pmcrxframecnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_pmc_frame_rx_cnt_get( %u)\n", pmcrxframecnt);
    }
    {
        uint32_t pmcrxbytecnt=gtmv(m, 32);
        if(!err) ag_drv_wan_xxvif_pmc_byte_rx_cnt_get( &pmcrxbytecnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_pmc_byte_rx_cnt_get( %u)\n", pmcrxbytecnt);
    }
    {
        uint32_t pmcrxcrc8errcnt=gtmv(m, 32);
        if(!err) ag_drv_wan_xxvif_pmc_crc8_err_rx_cnt_get( &pmcrxcrc8errcnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_pmc_crc8_err_rx_cnt_get( %u)\n", pmcrxcrc8errcnt);
    }
    {
        uint32_t xpndtframecnt=gtmv(m, 32);
        if(!err) ag_drv_wan_xxvif_xpn_data_frm_cnt_get( &xpndtframecnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_xpn_data_frm_cnt_get( %u)\n", xpndtframecnt);
    }
    {
        uint32_t xpndtbytecnt=gtmv(m, 32);
        if(!err) ag_drv_wan_xxvif_xpn_data_byte_cnt_get( &xpndtbytecnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_xpn_data_byte_cnt_get( %u)\n", xpndtbytecnt);
    }
    {
        uint32_t xpnmpcpframecnt=gtmv(m, 32);
        if(!err) ag_drv_wan_xxvif_xpn_mpcp_frm_cnt_get( &xpnmpcpframecnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_xpn_mpcp_frm_cnt_get( %u)\n", xpnmpcpframecnt);
    }
    {
        uint32_t xpnoamframecnt=gtmv(m, 32);
        if(!err) ag_drv_wan_xxvif_xpn_oam_frm_cnt_get( &xpnoamframecnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_xpn_oam_frm_cnt_get( %u)\n", xpnoamframecnt);
    }
    {
        uint32_t xpnoambytecnt=gtmv(m, 32);
        if(!err) ag_drv_wan_xxvif_xpn_oam_byte_cnt_get( &xpnoambytecnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_xpn_oam_byte_cnt_get( %u)\n", xpnoambytecnt);
    }
    {
        uint32_t secrxabortfrmcnt=gtmv(m, 32);
        if(!err) ag_drv_wan_xxvif_sec_abort_frm_cnt_get( &secrxabortfrmcnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_abort_frm_cnt_get( %u)\n", secrxabortfrmcnt);
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cfgonullid0=gtmv(m, 19);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_llid_set( %u %u)\n", llid_idx, cfgonullid0);
        if(!err) ag_drv_wan_xxvif_llid_set(llid_idx, cfgonullid0);
        if(!err) ag_drv_wan_xxvif_llid_get( llid_idx, &cfgonullid0);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_llid_get( %u %u)\n", llid_idx, cfgonullid0);
        if(err || cfgonullid0!=gtmv(m, 19))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cftransporttime=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_transport_time_set( %u)\n", cftransporttime);
        if(!err) ag_drv_wan_xxvif_transport_time_set(cftransporttime);
        if(!err) ag_drv_wan_xxvif_transport_time_get( &cftransporttime);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_transport_time_get( %u)\n", cftransporttime);
        if(err || cftransporttime!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t curmpcpts=gtmv(m, 32);
        if(!err) ag_drv_wan_xxvif_mpcp_time_get( &curmpcpts);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_mpcp_time_get( %u)\n", curmpcpts);
    }
    {
        bdmf_boolean cfgennowaitmpcpupd=gtmv(m, 1);
        bdmf_boolean cfgenidledscrd=gtmv(m, 1);
        bdmf_boolean cfgengtxmttime=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_pmctx_ctl_set( %u %u %u)\n", cfgennowaitmpcpupd, cfgenidledscrd, cfgengtxmttime);
        if(!err) ag_drv_wan_xxvif_pmctx_ctl_set(cfgennowaitmpcpupd, cfgenidledscrd, cfgengtxmttime);
        if(!err) ag_drv_wan_xxvif_pmctx_ctl_get( &cfgennowaitmpcpupd, &cfgenidledscrd, &cfgengtxmttime);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_pmctx_ctl_get( %u %u %u)\n", cfgennowaitmpcpupd, cfgenidledscrd, cfgengtxmttime);
        if(err || cfgennowaitmpcpupd!=gtmv(m, 1) || cfgenidledscrd!=gtmv(m, 1) || cfgengtxmttime!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan_xxvif_sec_ctl sec_ctl = {.cfg_macsec_xpn_tx=gtmv(m, 1), .cfg_macsec_xpn_rx=gtmv(m, 1), .cfgenaes_256_tx=gtmv(m, 1), .cfgenaes_256_rx=gtmv(m, 1), .cfgdisp2pdnindexmap=gtmv(m, 1), .cfgdisp2pupindexmap=gtmv(m, 1), .cfgdismpcpmux4encrptmpcp=gtmv(m, 1), .cfgkeynum_4_an_3=gtmv(m, 1), .cfgkeynum_4_an_2=gtmv(m, 1), .cfgkeynum_4_an_1=gtmv(m, 1), .cfgkeynum_4_an_0=gtmv(m, 1), .cfgenzeroohmpcpcorrect=gtmv(m, 1), .cfgsecrxenshortlen=gtmv(m, 1), .cfgensectxfakeaes=gtmv(m, 1), .cfgensecrxfakeaes=gtmv(m, 1), .cfgsecrxenpktnumrlovr=gtmv(m, 1), .cfgsectxenpktnumrlovr=gtmv(m, 1), .cfgenaereplayprct=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_ctl_set( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", sec_ctl.cfg_macsec_xpn_tx, sec_ctl.cfg_macsec_xpn_rx, sec_ctl.cfgenaes_256_tx, sec_ctl.cfgenaes_256_rx, sec_ctl.cfgdisp2pdnindexmap, sec_ctl.cfgdisp2pupindexmap, sec_ctl.cfgdismpcpmux4encrptmpcp, sec_ctl.cfgkeynum_4_an_3, sec_ctl.cfgkeynum_4_an_2, sec_ctl.cfgkeynum_4_an_1, sec_ctl.cfgkeynum_4_an_0, sec_ctl.cfgenzeroohmpcpcorrect, sec_ctl.cfgsecrxenshortlen, sec_ctl.cfgensectxfakeaes, sec_ctl.cfgensecrxfakeaes, sec_ctl.cfgsecrxenpktnumrlovr, sec_ctl.cfgsectxenpktnumrlovr, sec_ctl.cfgenaereplayprct);
        if(!err) ag_drv_wan_xxvif_sec_ctl_set(&sec_ctl);
        if(!err) ag_drv_wan_xxvif_sec_ctl_get( &sec_ctl);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_ctl_get( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", sec_ctl.cfg_macsec_xpn_tx, sec_ctl.cfg_macsec_xpn_rx, sec_ctl.cfgenaes_256_tx, sec_ctl.cfgenaes_256_rx, sec_ctl.cfgdisp2pdnindexmap, sec_ctl.cfgdisp2pupindexmap, sec_ctl.cfgdismpcpmux4encrptmpcp, sec_ctl.cfgkeynum_4_an_3, sec_ctl.cfgkeynum_4_an_2, sec_ctl.cfgkeynum_4_an_1, sec_ctl.cfgkeynum_4_an_0, sec_ctl.cfgenzeroohmpcpcorrect, sec_ctl.cfgsecrxenshortlen, sec_ctl.cfgensectxfakeaes, sec_ctl.cfgensecrxfakeaes, sec_ctl.cfgsecrxenpktnumrlovr, sec_ctl.cfgsectxenpktnumrlovr, sec_ctl.cfgenaereplayprct);
        if(err || sec_ctl.cfg_macsec_xpn_tx!=gtmv(m, 1) || sec_ctl.cfg_macsec_xpn_rx!=gtmv(m, 1) || sec_ctl.cfgenaes_256_tx!=gtmv(m, 1) || sec_ctl.cfgenaes_256_rx!=gtmv(m, 1) || sec_ctl.cfgdisp2pdnindexmap!=gtmv(m, 1) || sec_ctl.cfgdisp2pupindexmap!=gtmv(m, 1) || sec_ctl.cfgdismpcpmux4encrptmpcp!=gtmv(m, 1) || sec_ctl.cfgkeynum_4_an_3!=gtmv(m, 1) || sec_ctl.cfgkeynum_4_an_2!=gtmv(m, 1) || sec_ctl.cfgkeynum_4_an_1!=gtmv(m, 1) || sec_ctl.cfgkeynum_4_an_0!=gtmv(m, 1) || sec_ctl.cfgenzeroohmpcpcorrect!=gtmv(m, 1) || sec_ctl.cfgsecrxenshortlen!=gtmv(m, 1) || sec_ctl.cfgensectxfakeaes!=gtmv(m, 1) || sec_ctl.cfgensecrxfakeaes!=gtmv(m, 1) || sec_ctl.cfgsecrxenpktnumrlovr!=gtmv(m, 1) || sec_ctl.cfgsectxenpktnumrlovr!=gtmv(m, 1) || sec_ctl.cfgenaereplayprct!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgaepktnumwnd=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_ae_pktnum_window_set( %u)\n", cfgaepktnumwnd);
        if(!err) ag_drv_wan_xxvif_ae_pktnum_window_set(cfgaepktnumwnd);
        if(!err) ag_drv_wan_xxvif_ae_pktnum_window_get( &cfgaepktnumwnd);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_ae_pktnum_window_get( %u)\n", cfgaepktnumwnd);
        if(err || cfgaepktnumwnd!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgpktnummaxthresh=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_ae_pktnum_thresh_set( %u)\n", cfgpktnummaxthresh);
        if(!err) ag_drv_wan_xxvif_ae_pktnum_thresh_set(cfgpktnummaxthresh);
        if(!err) ag_drv_wan_xxvif_ae_pktnum_thresh_get( &cfgpktnummaxthresh);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_ae_pktnum_thresh_get( %u)\n", cfgpktnummaxthresh);
        if(err || cfgpktnummaxthresh!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t link_idx=gtmv(m, 5);
        bdmf_boolean keyNumTx=gtmv(m, 1);
        if(!err) ag_drv_wan_xxvif_sectx_keynum_get( link_idx, &keyNumTx);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sectx_keynum_get( %u %u)\n", link_idx, keyNumTx);
    }
    {
        uint8_t link_idx=gtmv(m, 5);
        bdmf_boolean enEncryptTx=gtmv(m, 1);
        if(!err) ag_drv_wan_xxvif_sectx_encrypt_get( link_idx, &enEncryptTx);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sectx_encrypt_get( %u %u)\n", link_idx, enEncryptTx);
    }
    {
        uint8_t sectxindxwtpktnummax=gtmv(m, 5);
        uint8_t secrxindxwtpktnumabort=gtmv(m, 5);
        if(!err) ag_drv_wan_xxvif_ae_pktnum_stat_get( &sectxindxwtpktnummax, &secrxindxwtpktnumabort);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_ae_pktnum_stat_get( %u %u)\n", sectxindxwtpktnummax, secrxindxwtpktnumabort);
    }
    {
        uint32_t cfgburstprelaunchoffset=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_burst_prelaunch_offset_set( %u)\n", cfgburstprelaunchoffset);
        if(!err) ag_drv_wan_xxvif_burst_prelaunch_offset_set(cfgburstprelaunchoffset);
        if(!err) ag_drv_wan_xxvif_burst_prelaunch_offset_get( &cfgburstprelaunchoffset);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_burst_prelaunch_offset_get( %u)\n", cfgburstprelaunchoffset);
        if(err || cfgburstprelaunchoffset!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfgvlantype=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_vlan_type_set( %u)\n", cfgvlantype);
        if(!err) ag_drv_wan_xxvif_vlan_type_set(cfgvlantype);
        if(!err) ag_drv_wan_xxvif_vlan_type_get( &cfgvlantype);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_vlan_type_get( %u)\n", cfgvlantype);
        if(err || cfgvlantype!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2pscien=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_en_set( %u)\n", cfgp2pscien);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_en_set(cfgp2pscien);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_en_get( &cfgp2pscien);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_en_get( %u)\n", cfgp2pscien);
        if(err || cfgp2pscien!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_0_set( %u)\n", cfgp2psci_lo_0);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_0_set(cfgp2psci_lo_0);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_0_get( &cfgp2psci_lo_0);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_0_get( %u)\n", cfgp2psci_lo_0);
        if(err || cfgp2psci_lo_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_0_set( %u)\n", cfgp2psci_hi_0);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_0_set(cfgp2psci_hi_0);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_0_get( &cfgp2psci_hi_0);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_0_get( %u)\n", cfgp2psci_hi_0);
        if(err || cfgp2psci_hi_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_1_set( %u)\n", cfgp2psci_lo_1);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_1_set(cfgp2psci_lo_1);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_1_get( &cfgp2psci_lo_1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_1_get( %u)\n", cfgp2psci_lo_1);
        if(err || cfgp2psci_lo_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_1_set( %u)\n", cfgp2psci_hi_1);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_1_set(cfgp2psci_hi_1);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_1_get( &cfgp2psci_hi_1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_1_get( %u)\n", cfgp2psci_hi_1);
        if(err || cfgp2psci_hi_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_2=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_2_set( %u)\n", cfgp2psci_lo_2);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_2_set(cfgp2psci_lo_2);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_2_get( &cfgp2psci_lo_2);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_2_get( %u)\n", cfgp2psci_lo_2);
        if(err || cfgp2psci_lo_2!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_2=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_2_set( %u)\n", cfgp2psci_hi_2);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_2_set(cfgp2psci_hi_2);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_2_get( &cfgp2psci_hi_2);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_2_get( %u)\n", cfgp2psci_hi_2);
        if(err || cfgp2psci_hi_2!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_3=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_3_set( %u)\n", cfgp2psci_lo_3);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_3_set(cfgp2psci_lo_3);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_3_get( &cfgp2psci_lo_3);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_3_get( %u)\n", cfgp2psci_lo_3);
        if(err || cfgp2psci_lo_3!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_3=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_3_set( %u)\n", cfgp2psci_hi_3);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_3_set(cfgp2psci_hi_3);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_3_get( &cfgp2psci_hi_3);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_3_get( %u)\n", cfgp2psci_hi_3);
        if(err || cfgp2psci_hi_3!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_4=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_4_set( %u)\n", cfgp2psci_lo_4);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_4_set(cfgp2psci_lo_4);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_4_get( &cfgp2psci_lo_4);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_4_get( %u)\n", cfgp2psci_lo_4);
        if(err || cfgp2psci_lo_4!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_4=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_4_set( %u)\n", cfgp2psci_hi_4);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_4_set(cfgp2psci_hi_4);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_4_get( &cfgp2psci_hi_4);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_4_get( %u)\n", cfgp2psci_hi_4);
        if(err || cfgp2psci_hi_4!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_5=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_5_set( %u)\n", cfgp2psci_lo_5);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_5_set(cfgp2psci_lo_5);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_5_get( &cfgp2psci_lo_5);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_5_get( %u)\n", cfgp2psci_lo_5);
        if(err || cfgp2psci_lo_5!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_5=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_5_set( %u)\n", cfgp2psci_hi_5);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_5_set(cfgp2psci_hi_5);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_5_get( &cfgp2psci_hi_5);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_5_get( %u)\n", cfgp2psci_hi_5);
        if(err || cfgp2psci_hi_5!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_6=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_6_set( %u)\n", cfgp2psci_lo_6);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_6_set(cfgp2psci_lo_6);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_6_get( &cfgp2psci_lo_6);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_6_get( %u)\n", cfgp2psci_lo_6);
        if(err || cfgp2psci_lo_6!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_6=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_6_set( %u)\n", cfgp2psci_hi_6);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_6_set(cfgp2psci_hi_6);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_6_get( &cfgp2psci_hi_6);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_6_get( %u)\n", cfgp2psci_hi_6);
        if(err || cfgp2psci_hi_6!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_7=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_7_set( %u)\n", cfgp2psci_lo_7);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_7_set(cfgp2psci_lo_7);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_7_get( &cfgp2psci_lo_7);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_7_get( %u)\n", cfgp2psci_lo_7);
        if(err || cfgp2psci_lo_7!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_7=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_7_set( %u)\n", cfgp2psci_hi_7);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_7_set(cfgp2psci_hi_7);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_7_get( &cfgp2psci_hi_7);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_7_get( %u)\n", cfgp2psci_hi_7);
        if(err || cfgp2psci_hi_7!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_8=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_8_set( %u)\n", cfgp2psci_lo_8);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_8_set(cfgp2psci_lo_8);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_8_get( &cfgp2psci_lo_8);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_8_get( %u)\n", cfgp2psci_lo_8);
        if(err || cfgp2psci_lo_8!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_8=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_8_set( %u)\n", cfgp2psci_hi_8);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_8_set(cfgp2psci_hi_8);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_8_get( &cfgp2psci_hi_8);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_8_get( %u)\n", cfgp2psci_hi_8);
        if(err || cfgp2psci_hi_8!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_9=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_9_set( %u)\n", cfgp2psci_lo_9);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_9_set(cfgp2psci_lo_9);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_9_get( &cfgp2psci_lo_9);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_9_get( %u)\n", cfgp2psci_lo_9);
        if(err || cfgp2psci_lo_9!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_9=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_9_set( %u)\n", cfgp2psci_hi_9);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_9_set(cfgp2psci_hi_9);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_9_get( &cfgp2psci_hi_9);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_9_get( %u)\n", cfgp2psci_hi_9);
        if(err || cfgp2psci_hi_9!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_10=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_10_set( %u)\n", cfgp2psci_lo_10);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_10_set(cfgp2psci_lo_10);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_10_get( &cfgp2psci_lo_10);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_10_get( %u)\n", cfgp2psci_lo_10);
        if(err || cfgp2psci_lo_10!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_10=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_10_set( %u)\n", cfgp2psci_hi_10);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_10_set(cfgp2psci_hi_10);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_10_get( &cfgp2psci_hi_10);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_10_get( %u)\n", cfgp2psci_hi_10);
        if(err || cfgp2psci_hi_10!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_11=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_11_set( %u)\n", cfgp2psci_lo_11);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_11_set(cfgp2psci_lo_11);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_11_get( &cfgp2psci_lo_11);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_11_get( %u)\n", cfgp2psci_lo_11);
        if(err || cfgp2psci_lo_11!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_11=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_11_set( %u)\n", cfgp2psci_hi_11);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_11_set(cfgp2psci_hi_11);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_11_get( &cfgp2psci_hi_11);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_11_get( %u)\n", cfgp2psci_hi_11);
        if(err || cfgp2psci_hi_11!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_12=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_12_set( %u)\n", cfgp2psci_lo_12);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_12_set(cfgp2psci_lo_12);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_12_get( &cfgp2psci_lo_12);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_12_get( %u)\n", cfgp2psci_lo_12);
        if(err || cfgp2psci_lo_12!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_12=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_12_set( %u)\n", cfgp2psci_hi_12);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_12_set(cfgp2psci_hi_12);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_12_get( &cfgp2psci_hi_12);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_12_get( %u)\n", cfgp2psci_hi_12);
        if(err || cfgp2psci_hi_12!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_13=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_13_set( %u)\n", cfgp2psci_lo_13);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_13_set(cfgp2psci_lo_13);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_13_get( &cfgp2psci_lo_13);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_13_get( %u)\n", cfgp2psci_lo_13);
        if(err || cfgp2psci_lo_13!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_13=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_13_set( %u)\n", cfgp2psci_hi_13);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_13_set(cfgp2psci_hi_13);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_13_get( &cfgp2psci_hi_13);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_13_get( %u)\n", cfgp2psci_hi_13);
        if(err || cfgp2psci_hi_13!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_14=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_14_set( %u)\n", cfgp2psci_lo_14);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_14_set(cfgp2psci_lo_14);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_14_get( &cfgp2psci_lo_14);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_14_get( %u)\n", cfgp2psci_lo_14);
        if(err || cfgp2psci_lo_14!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_14=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_14_set( %u)\n", cfgp2psci_hi_14);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_14_set(cfgp2psci_hi_14);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_14_get( &cfgp2psci_hi_14);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_14_get( %u)\n", cfgp2psci_hi_14);
        if(err || cfgp2psci_hi_14!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_15=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_15_set( %u)\n", cfgp2psci_lo_15);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_15_set(cfgp2psci_lo_15);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_15_get( &cfgp2psci_lo_15);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_15_get( %u)\n", cfgp2psci_lo_15);
        if(err || cfgp2psci_lo_15!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_15=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_15_set( %u)\n", cfgp2psci_hi_15);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_15_set(cfgp2psci_hi_15);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_15_get( &cfgp2psci_hi_15);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_15_get( %u)\n", cfgp2psci_hi_15);
        if(err || cfgp2psci_hi_15!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t link_idx=gtmv(m, 5);
        bdmf_boolean keyStatRx_Hi=gtmv(m, 1);
        if(!err) ag_drv_wan_xxvif_secrx_keynum_1_get( link_idx, &keyStatRx_Hi);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_secrx_keynum_1_get( %u %u)\n", link_idx, keyStatRx_Hi);
    }
    {
        uint32_t cfgup1588tsoffset_lo=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_up_1588_ts_offset_lo_set( %u)\n", cfgup1588tsoffset_lo);
        if(!err) ag_drv_wan_xxvif_up_1588_ts_offset_lo_set(cfgup1588tsoffset_lo);
        if(!err) ag_drv_wan_xxvif_up_1588_ts_offset_lo_get( &cfgup1588tsoffset_lo);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_up_1588_ts_offset_lo_get( %u)\n", cfgup1588tsoffset_lo);
        if(err || cfgup1588tsoffset_lo!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfgcmhoffset=gtmv(m, 8);
        uint16_t cfgup1588tsoffset_hi=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_up_1588_ts_offset_hi_set( %u %u)\n", cfgcmhoffset, cfgup1588tsoffset_hi);
        if(!err) ag_drv_wan_xxvif_up_1588_ts_offset_hi_set(cfgcmhoffset, cfgup1588tsoffset_hi);
        if(!err) ag_drv_wan_xxvif_up_1588_ts_offset_hi_get( &cfgcmhoffset, &cfgup1588tsoffset_hi);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_up_1588_ts_offset_hi_get( %u %u)\n", cfgcmhoffset, cfgup1588tsoffset_hi);
        if(err || cfgcmhoffset!=gtmv(m, 8) || cfgup1588tsoffset_hi!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean twostepffrd=gtmv(m, 1);
        uint8_t twostepffentries=gtmv(m, 3);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_up_1588_two_step_ts_ctl_set( %u %u)\n", twostepffrd, twostepffentries);
        if(!err) ag_drv_wan_xxvif_up_1588_two_step_ts_ctl_set(twostepffrd, twostepffentries);
        if(!err) ag_drv_wan_xxvif_up_1588_two_step_ts_ctl_get( &twostepffrd, &twostepffentries);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_up_1588_two_step_ts_ctl_get( %u %u)\n", twostepffrd, twostepffentries);
        if(err || twostepffrd!=gtmv(m, 1) || twostepffentries!=gtmv(m, 3))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t twosteptimestamp_lo=gtmv(m, 32);
        if(!err) ag_drv_wan_xxvif_up_1588_two_step_ts_value_lo_get( &twosteptimestamp_lo);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_up_1588_two_step_ts_value_lo_get( %u)\n", twosteptimestamp_lo);
    }
    {
        uint16_t twosteptimestamp_hi=gtmv(m, 16);
        if(!err) ag_drv_wan_xxvif_up_1588_two_step_ts_value_hi_get( &twosteptimestamp_hi);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_up_1588_two_step_ts_value_hi_get( %u)\n", twosteptimestamp_hi);
    }
    {
        uint16_t cfgspcnt=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_tx_sp_set( %u)\n", cfgspcnt);
        if(!err) ag_drv_wan_xxvif_tx_sp_set(cfgspcnt);
        if(!err) ag_drv_wan_xxvif_tx_sp_get( &cfgspcnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_tx_sp_get( %u)\n", cfgspcnt);
        if(err || cfgspcnt!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfgextraipg=gtmv(m, 2);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_extra_ipg_set( %u)\n", cfgextraipg);
        if(!err) ag_drv_wan_xxvif_extra_ipg_set(cfgextraipg);
        if(!err) ag_drv_wan_xxvif_extra_ipg_get( &cfgextraipg);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_extra_ipg_get( %u)\n", cfgextraipg);
        if(err || cfgextraipg!=gtmv(m, 2))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgmpcpsyncthresh=gtmv(m, 31);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_mpcp_sync_threshold_set( %u)\n", cfgmpcpsyncthresh);
        if(!err) ag_drv_wan_xxvif_mpcp_sync_threshold_set(cfgmpcpsyncthresh);
        if(!err) ag_drv_wan_xxvif_mpcp_sync_threshold_get( &cfgmpcpsyncthresh);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_mpcp_sync_threshold_get( %u)\n", cfgmpcpsyncthresh);
        if(err || cfgmpcpsyncthresh!=gtmv(m, 31))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_sci_lo=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_sci_lo_set( %u)\n", cfg_sci_lo);
        if(!err) ag_drv_wan_xxvif_sec_sci_lo_set(cfg_sci_lo);
        if(!err) ag_drv_wan_xxvif_sec_sci_lo_get( &cfg_sci_lo);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_sci_lo_get( %u)\n", cfg_sci_lo);
        if(err || cfg_sci_lo!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_sci_hi=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_sci_hi_set( %u)\n", cfg_sci_hi);
        if(!err) ag_drv_wan_xxvif_sec_sci_hi_set(cfg_sci_hi);
        if(!err) ag_drv_wan_xxvif_sec_sci_hi_get( &cfg_sci_hi);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_sci_hi_get( %u)\n", cfg_sci_hi);
        if(err || cfg_sci_hi!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_en_zoh_rng_override=gtmv(m, 1);
        uint32_t cfg_zoh_rng_override=gtmv(m, 18);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_zero_overhead_range_override_set( %u %u)\n", cfg_en_zoh_rng_override, cfg_zoh_rng_override);
        if(!err) ag_drv_wan_xxvif_zero_overhead_range_override_set(cfg_en_zoh_rng_override, cfg_zoh_rng_override);
        if(!err) ag_drv_wan_xxvif_zero_overhead_range_override_get( &cfg_en_zoh_rng_override, &cfg_zoh_rng_override);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_zero_overhead_range_override_get( %u %u)\n", cfg_en_zoh_rng_override, cfg_zoh_rng_override);
        if(err || cfg_en_zoh_rng_override!=gtmv(m, 1) || cfg_zoh_rng_override!=gtmv(m, 18))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t onu_range=gtmv(m, 18);
        if(!err) ag_drv_wan_xxvif_discovery_range_get( &onu_range);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_discovery_range_get( %u)\n", onu_range);
    }
    {
        uint16_t cfgvlantype_1=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_vlan_type_1_set( %u)\n", cfgvlantype_1);
        if(!err) ag_drv_wan_xxvif_vlan_type_1_set(cfgvlantype_1);
        if(!err) ag_drv_wan_xxvif_vlan_type_1_get( &cfgvlantype_1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_vlan_type_1_get( %u)\n", cfgvlantype_1);
        if(err || cfgvlantype_1!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfgtxmanagetype=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_manage_pkt_type_set( %u)\n", cfgtxmanagetype);
        if(!err) ag_drv_wan_xxvif_manage_pkt_type_set(cfgtxmanagetype);
        if(!err) ag_drv_wan_xxvif_manage_pkt_type_get( &cfgtxmanagetype);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_manage_pkt_type_get( %u)\n", cfgtxmanagetype);
        if(err || cfgtxmanagetype!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_plid=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_plid_set( %u)\n", cfg_plid);
        if(!err) ag_drv_wan_xxvif_plid_set(cfg_plid);
        if(!err) ag_drv_wan_xxvif_plid_get( &cfg_plid);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_plid_get( %u)\n", cfg_plid);
        if(err || cfg_plid!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t xpnmofframecnt=gtmv(m, 16);
        if(!err) ag_drv_wan_xxvif_xpn_mof_cnt_get( &xpnmofframecnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_xpn_mof_cnt_get( %u)\n", xpnmofframecnt);
    }
    {
        uint32_t portdata8=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_8_set( %u)\n", portdata8);
        if(!err) ag_drv_wan_xxvif_port_data_8_set(portdata8);
        if(!err) ag_drv_wan_xxvif_port_data_8_get( &portdata8);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_8_get( %u)\n", portdata8);
        if(err || portdata8!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t portdata9=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_9_set( %u)\n", portdata9);
        if(!err) ag_drv_wan_xxvif_port_data_9_set(portdata9);
        if(!err) ag_drv_wan_xxvif_port_data_9_get( &portdata9);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_9_get( %u)\n", portdata9);
        if(err || portdata9!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t portdata10=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_10_set( %u)\n", portdata10);
        if(!err) ag_drv_wan_xxvif_port_data_10_set(portdata10);
        if(!err) ag_drv_wan_xxvif_port_data_10_get( &portdata10);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_port_data_10_get( %u)\n", portdata10);
        if(err || portdata10!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_macsec_xpn_tx_ssci=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_tx_ssci_set( %u)\n", cfg_macsec_xpn_tx_ssci);
        if(!err) ag_drv_wan_xxvif_sec_tx_ssci_set(cfg_macsec_xpn_tx_ssci);
        if(!err) ag_drv_wan_xxvif_sec_tx_ssci_get( &cfg_macsec_xpn_tx_ssci);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_tx_ssci_get( %u)\n", cfg_macsec_xpn_tx_ssci);
        if(err || cfg_macsec_xpn_tx_ssci!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_macsec_xpn_tx_salt_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_tx_salt_0_set( %u)\n", cfg_macsec_xpn_tx_salt_0);
        if(!err) ag_drv_wan_xxvif_sec_tx_salt_0_set(cfg_macsec_xpn_tx_salt_0);
        if(!err) ag_drv_wan_xxvif_sec_tx_salt_0_get( &cfg_macsec_xpn_tx_salt_0);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_tx_salt_0_get( %u)\n", cfg_macsec_xpn_tx_salt_0);
        if(err || cfg_macsec_xpn_tx_salt_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_macsec_xpn_tx_salt_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_tx_salt_1_set( %u)\n", cfg_macsec_xpn_tx_salt_1);
        if(!err) ag_drv_wan_xxvif_sec_tx_salt_1_set(cfg_macsec_xpn_tx_salt_1);
        if(!err) ag_drv_wan_xxvif_sec_tx_salt_1_get( &cfg_macsec_xpn_tx_salt_1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_tx_salt_1_get( %u)\n", cfg_macsec_xpn_tx_salt_1);
        if(err || cfg_macsec_xpn_tx_salt_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_macsec_xpn_tx_salt_2=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_tx_salt_2_set( %u)\n", cfg_macsec_xpn_tx_salt_2);
        if(!err) ag_drv_wan_xxvif_sec_tx_salt_2_set(cfg_macsec_xpn_tx_salt_2);
        if(!err) ag_drv_wan_xxvif_sec_tx_salt_2_get( &cfg_macsec_xpn_tx_salt_2);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_tx_salt_2_get( %u)\n", cfg_macsec_xpn_tx_salt_2);
        if(err || cfg_macsec_xpn_tx_salt_2!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_macsec_xpn_rx_ssci=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_rx_ssci_set( %u)\n", cfg_macsec_xpn_rx_ssci);
        if(!err) ag_drv_wan_xxvif_sec_rx_ssci_set(cfg_macsec_xpn_rx_ssci);
        if(!err) ag_drv_wan_xxvif_sec_rx_ssci_get( &cfg_macsec_xpn_rx_ssci);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_rx_ssci_get( %u)\n", cfg_macsec_xpn_rx_ssci);
        if(err || cfg_macsec_xpn_rx_ssci!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_macsec_xpn_rx_salt_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_rx_salt_0_set( %u)\n", cfg_macsec_xpn_rx_salt_0);
        if(!err) ag_drv_wan_xxvif_sec_rx_salt_0_set(cfg_macsec_xpn_rx_salt_0);
        if(!err) ag_drv_wan_xxvif_sec_rx_salt_0_get( &cfg_macsec_xpn_rx_salt_0);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_rx_salt_0_get( %u)\n", cfg_macsec_xpn_rx_salt_0);
        if(err || cfg_macsec_xpn_rx_salt_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_macsec_xpn_rx_salt_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_rx_salt_1_set( %u)\n", cfg_macsec_xpn_rx_salt_1);
        if(!err) ag_drv_wan_xxvif_sec_rx_salt_1_set(cfg_macsec_xpn_rx_salt_1);
        if(!err) ag_drv_wan_xxvif_sec_rx_salt_1_get( &cfg_macsec_xpn_rx_salt_1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_rx_salt_1_get( %u)\n", cfg_macsec_xpn_rx_salt_1);
        if(err || cfg_macsec_xpn_rx_salt_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_macsec_xpn_rx_salt_2=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_rx_salt_2_set( %u)\n", cfg_macsec_xpn_rx_salt_2);
        if(!err) ag_drv_wan_xxvif_sec_rx_salt_2_set(cfg_macsec_xpn_rx_salt_2);
        if(!err) ag_drv_wan_xxvif_sec_rx_salt_2_get( &cfg_macsec_xpn_rx_salt_2);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_sec_rx_salt_2_get( %u)\n", cfg_macsec_xpn_rx_salt_2);
        if(err || cfg_macsec_xpn_rx_salt_2!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_16=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_16_set( %u)\n", cfgp2psci_lo_16);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_16_set(cfgp2psci_lo_16);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_16_get( &cfgp2psci_lo_16);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_16_get( %u)\n", cfgp2psci_lo_16);
        if(err || cfgp2psci_lo_16!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_16=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_16_set( %u)\n", cfgp2psci_hi_16);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_16_set(cfgp2psci_hi_16);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_16_get( &cfgp2psci_hi_16);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_16_get( %u)\n", cfgp2psci_hi_16);
        if(err || cfgp2psci_hi_16!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_17=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_17_set( %u)\n", cfgp2psci_lo_17);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_17_set(cfgp2psci_lo_17);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_17_get( &cfgp2psci_lo_17);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_17_get( %u)\n", cfgp2psci_lo_17);
        if(err || cfgp2psci_lo_17!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_17=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_17_set( %u)\n", cfgp2psci_hi_17);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_17_set(cfgp2psci_hi_17);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_17_get( &cfgp2psci_hi_17);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_17_get( %u)\n", cfgp2psci_hi_17);
        if(err || cfgp2psci_hi_17!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_18=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_18_set( %u)\n", cfgp2psci_lo_18);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_18_set(cfgp2psci_lo_18);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_18_get( &cfgp2psci_lo_18);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_18_get( %u)\n", cfgp2psci_lo_18);
        if(err || cfgp2psci_lo_18!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_18=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_18_set( %u)\n", cfgp2psci_hi_18);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_18_set(cfgp2psci_hi_18);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_18_get( &cfgp2psci_hi_18);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_18_get( %u)\n", cfgp2psci_hi_18);
        if(err || cfgp2psci_hi_18!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_19=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_19_set( %u)\n", cfgp2psci_lo_19);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_19_set(cfgp2psci_lo_19);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_19_get( &cfgp2psci_lo_19);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_19_get( %u)\n", cfgp2psci_lo_19);
        if(err || cfgp2psci_lo_19!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_19=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_19_set( %u)\n", cfgp2psci_hi_19);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_19_set(cfgp2psci_hi_19);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_19_get( &cfgp2psci_hi_19);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_19_get( %u)\n", cfgp2psci_hi_19);
        if(err || cfgp2psci_hi_19!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_20=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_20_set( %u)\n", cfgp2psci_lo_20);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_20_set(cfgp2psci_lo_20);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_20_get( &cfgp2psci_lo_20);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_20_get( %u)\n", cfgp2psci_lo_20);
        if(err || cfgp2psci_lo_20!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_20=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_20_set( %u)\n", cfgp2psci_hi_20);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_20_set(cfgp2psci_hi_20);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_20_get( &cfgp2psci_hi_20);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_20_get( %u)\n", cfgp2psci_hi_20);
        if(err || cfgp2psci_hi_20!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_21=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_21_set( %u)\n", cfgp2psci_lo_21);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_21_set(cfgp2psci_lo_21);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_21_get( &cfgp2psci_lo_21);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_21_get( %u)\n", cfgp2psci_lo_21);
        if(err || cfgp2psci_lo_21!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_21=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_21_set( %u)\n", cfgp2psci_hi_21);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_21_set(cfgp2psci_hi_21);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_21_get( &cfgp2psci_hi_21);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_21_get( %u)\n", cfgp2psci_hi_21);
        if(err || cfgp2psci_hi_21!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_22=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_22_set( %u)\n", cfgp2psci_lo_22);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_22_set(cfgp2psci_lo_22);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_22_get( &cfgp2psci_lo_22);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_22_get( %u)\n", cfgp2psci_lo_22);
        if(err || cfgp2psci_lo_22!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_22=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_22_set( %u)\n", cfgp2psci_hi_22);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_22_set(cfgp2psci_hi_22);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_22_get( &cfgp2psci_hi_22);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_22_get( %u)\n", cfgp2psci_hi_22);
        if(err || cfgp2psci_hi_22!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_23=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_23_set( %u)\n", cfgp2psci_lo_23);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_23_set(cfgp2psci_lo_23);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_23_get( &cfgp2psci_lo_23);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_23_get( %u)\n", cfgp2psci_lo_23);
        if(err || cfgp2psci_lo_23!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_23=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_23_set( %u)\n", cfgp2psci_hi_23);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_23_set(cfgp2psci_hi_23);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_23_get( &cfgp2psci_hi_23);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_23_get( %u)\n", cfgp2psci_hi_23);
        if(err || cfgp2psci_hi_23!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_24=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_24_set( %u)\n", cfgp2psci_lo_24);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_24_set(cfgp2psci_lo_24);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_24_get( &cfgp2psci_lo_24);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_24_get( %u)\n", cfgp2psci_lo_24);
        if(err || cfgp2psci_lo_24!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_24=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_24_set( %u)\n", cfgp2psci_hi_24);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_24_set(cfgp2psci_hi_24);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_24_get( &cfgp2psci_hi_24);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_24_get( %u)\n", cfgp2psci_hi_24);
        if(err || cfgp2psci_hi_24!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_25=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_25_set( %u)\n", cfgp2psci_lo_25);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_25_set(cfgp2psci_lo_25);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_25_get( &cfgp2psci_lo_25);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_25_get( %u)\n", cfgp2psci_lo_25);
        if(err || cfgp2psci_lo_25!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_25=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_25_set( %u)\n", cfgp2psci_hi_25);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_25_set(cfgp2psci_hi_25);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_25_get( &cfgp2psci_hi_25);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_25_get( %u)\n", cfgp2psci_hi_25);
        if(err || cfgp2psci_hi_25!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_26=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_26_set( %u)\n", cfgp2psci_lo_26);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_26_set(cfgp2psci_lo_26);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_26_get( &cfgp2psci_lo_26);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_26_get( %u)\n", cfgp2psci_lo_26);
        if(err || cfgp2psci_lo_26!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_26=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_26_set( %u)\n", cfgp2psci_hi_26);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_26_set(cfgp2psci_hi_26);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_26_get( &cfgp2psci_hi_26);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_26_get( %u)\n", cfgp2psci_hi_26);
        if(err || cfgp2psci_hi_26!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_27=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_27_set( %u)\n", cfgp2psci_lo_27);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_27_set(cfgp2psci_lo_27);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_27_get( &cfgp2psci_lo_27);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_27_get( %u)\n", cfgp2psci_lo_27);
        if(err || cfgp2psci_lo_27!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_27=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_27_set( %u)\n", cfgp2psci_hi_27);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_27_set(cfgp2psci_hi_27);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_27_get( &cfgp2psci_hi_27);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_27_get( %u)\n", cfgp2psci_hi_27);
        if(err || cfgp2psci_hi_27!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_28=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_28_set( %u)\n", cfgp2psci_lo_28);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_28_set(cfgp2psci_lo_28);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_28_get( &cfgp2psci_lo_28);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_28_get( %u)\n", cfgp2psci_lo_28);
        if(err || cfgp2psci_lo_28!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_28=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_28_set( %u)\n", cfgp2psci_hi_28);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_28_set(cfgp2psci_hi_28);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_28_get( &cfgp2psci_hi_28);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_28_get( %u)\n", cfgp2psci_hi_28);
        if(err || cfgp2psci_hi_28!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_29=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_29_set( %u)\n", cfgp2psci_lo_29);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_29_set(cfgp2psci_lo_29);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_29_get( &cfgp2psci_lo_29);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_29_get( %u)\n", cfgp2psci_lo_29);
        if(err || cfgp2psci_lo_29!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_29=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_29_set( %u)\n", cfgp2psci_hi_29);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_29_set(cfgp2psci_hi_29);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_29_get( &cfgp2psci_hi_29);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_29_get( %u)\n", cfgp2psci_hi_29);
        if(err || cfgp2psci_hi_29!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_30=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_30_set( %u)\n", cfgp2psci_lo_30);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_30_set(cfgp2psci_lo_30);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_30_get( &cfgp2psci_lo_30);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_30_get( %u)\n", cfgp2psci_lo_30);
        if(err || cfgp2psci_lo_30!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_30=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_30_set( %u)\n", cfgp2psci_hi_30);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_30_set(cfgp2psci_hi_30);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_30_get( &cfgp2psci_hi_30);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_30_get( %u)\n", cfgp2psci_hi_30);
        if(err || cfgp2psci_hi_30!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_lo_31=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_31_set( %u)\n", cfgp2psci_lo_31);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_31_set(cfgp2psci_lo_31);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_lo_31_get( &cfgp2psci_lo_31);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_lo_31_get( %u)\n", cfgp2psci_lo_31);
        if(err || cfgp2psci_lo_31!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgp2psci_hi_31=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_31_set( %u)\n", cfgp2psci_hi_31);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_31_set(cfgp2psci_hi_31);
        if(!err) ag_drv_wan_xxvif_p2p_ae_sci_hi_31_get( &cfgp2psci_hi_31);
        if(!err) bdmf_session_print(session, "ag_drv_wan_xxvif_p2p_ae_sci_hi_31_get( %u)\n", cfgp2psci_hi_31);
        if(err || cfgp2psci_hi_31!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    return err;
}

static int bcm_wan_xxvif_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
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
    case bdmf_address_ctl : reg = &RU_REG(WAN_XXVIF, CTL); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_int_status : reg = &RU_REG(WAN_XXVIF, INT_STATUS); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_int_mask : reg = &RU_REG(WAN_XXVIF, INT_MASK); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_port_command : reg = &RU_REG(WAN_XXVIF, PORT_COMMAND); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_port_data_0 : reg = &RU_REG(WAN_XXVIF, PORT_DATA_0); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_port_data_1 : reg = &RU_REG(WAN_XXVIF, PORT_DATA_1); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_port_data_2 : reg = &RU_REG(WAN_XXVIF, PORT_DATA_2); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_port_data_3 : reg = &RU_REG(WAN_XXVIF, PORT_DATA_3); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_port_data_4 : reg = &RU_REG(WAN_XXVIF, PORT_DATA_4); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_port_data_5 : reg = &RU_REG(WAN_XXVIF, PORT_DATA_5); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_port_data_6 : reg = &RU_REG(WAN_XXVIF, PORT_DATA_6); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_port_data_7 : reg = &RU_REG(WAN_XXVIF, PORT_DATA_7); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_macsec : reg = &RU_REG(WAN_XXVIF, MACSEC); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_xpn_xmt_offset : reg = &RU_REG(WAN_XXVIF, XPN_XMT_OFFSET); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_xpn_timestamp_offset : reg = &RU_REG(WAN_XXVIF, XPN_TIMESTAMP_OFFSET); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_ts_jitter_thresh : reg = &RU_REG(WAN_XXVIF, TS_JITTER_THRESH); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_ts_update : reg = &RU_REG(WAN_XXVIF, TS_UPDATE); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_discover_info : reg = &RU_REG(WAN_XXVIF, DISCOVER_INFO); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_secrx_keynum : reg = &RU_REG(WAN_XXVIF, SECRX_KEYNUM); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_secrx_encrypt : reg = &RU_REG(WAN_XXVIF, SECRX_ENCRYPT); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_pmc_frame_rx_cnt : reg = &RU_REG(WAN_XXVIF, PMC_FRAME_RX_CNT); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_pmc_byte_rx_cnt : reg = &RU_REG(WAN_XXVIF, PMC_BYTE_RX_CNT); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_pmc_crc8_err_rx_cnt : reg = &RU_REG(WAN_XXVIF, PMC_CRC8_ERR_RX_CNT); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_xpn_data_frm_cnt : reg = &RU_REG(WAN_XXVIF, XPN_DATA_FRM_CNT); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_xpn_data_byte_cnt : reg = &RU_REG(WAN_XXVIF, XPN_DATA_BYTE_CNT); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_xpn_mpcp_frm_cnt : reg = &RU_REG(WAN_XXVIF, XPN_MPCP_FRM_CNT); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_xpn_oam_frm_cnt : reg = &RU_REG(WAN_XXVIF, XPN_OAM_FRM_CNT); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_xpn_oam_byte_cnt : reg = &RU_REG(WAN_XXVIF, XPN_OAM_BYTE_CNT); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_sec_abort_frm_cnt : reg = &RU_REG(WAN_XXVIF, SEC_ABORT_FRM_CNT); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_llid : reg = &RU_REG(WAN_XXVIF, LLID); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_transport_time : reg = &RU_REG(WAN_XXVIF, TRANSPORT_TIME); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_mpcp_time : reg = &RU_REG(WAN_XXVIF, MPCP_TIME); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_pmctx_ctl : reg = &RU_REG(WAN_XXVIF, PMCTX_CTL); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_sec_ctl : reg = &RU_REG(WAN_XXVIF, SEC_CTL); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_ae_pktnum_window : reg = &RU_REG(WAN_XXVIF, AE_PKTNUM_WINDOW); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_ae_pktnum_thresh : reg = &RU_REG(WAN_XXVIF, AE_PKTNUM_THRESH); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_sectx_keynum : reg = &RU_REG(WAN_XXVIF, SECTX_KEYNUM); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_sectx_encrypt : reg = &RU_REG(WAN_XXVIF, SECTX_ENCRYPT); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_ae_pktnum_stat : reg = &RU_REG(WAN_XXVIF, AE_PKTNUM_STAT); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_burst_prelaunch_offset : reg = &RU_REG(WAN_XXVIF, BURST_PRELAUNCH_OFFSET); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_vlan_type : reg = &RU_REG(WAN_XXVIF, VLAN_TYPE); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_en : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_EN); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_0 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_0); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_0 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_0); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_1 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_1); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_1 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_1); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_2 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_2); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_2 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_2); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_3 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_3); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_3 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_3); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_4 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_4); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_4 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_4); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_5 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_5); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_5 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_5); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_6 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_6); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_6 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_6); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_7 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_7); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_7 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_7); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_8 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_8); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_8 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_8); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_9 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_9); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_9 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_9); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_10 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_10); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_10 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_10); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_11 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_11); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_11 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_11); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_12 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_12); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_12 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_12); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_13 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_13); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_13 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_13); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_14 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_14); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_14 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_14); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_15 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_15); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_15 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_15); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_secrx_keynum_1 : reg = &RU_REG(WAN_XXVIF, SECRX_KEYNUM_1); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_up_1588_ts_offset_lo : reg = &RU_REG(WAN_XXVIF, UP_1588_TS_OFFSET_LO); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_up_1588_ts_offset_hi : reg = &RU_REG(WAN_XXVIF, UP_1588_TS_OFFSET_HI); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_up_1588_two_step_ts_ctl : reg = &RU_REG(WAN_XXVIF, UP_1588_TWO_STEP_TS_CTL); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_up_1588_two_step_ts_value_lo : reg = &RU_REG(WAN_XXVIF, UP_1588_TWO_STEP_TS_VALUE_LO); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_up_1588_two_step_ts_value_hi : reg = &RU_REG(WAN_XXVIF, UP_1588_TWO_STEP_TS_VALUE_HI); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_tx_sp : reg = &RU_REG(WAN_XXVIF, TX_SP); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_extra_ipg : reg = &RU_REG(WAN_XXVIF, EXTRA_IPG); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_mpcp_sync_threshold : reg = &RU_REG(WAN_XXVIF, MPCP_SYNC_THRESHOLD); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_sec_sci_lo : reg = &RU_REG(WAN_XXVIF, SEC_SCI_LO); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_sec_sci_hi : reg = &RU_REG(WAN_XXVIF, SEC_SCI_HI); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_zero_overhead_range_override : reg = &RU_REG(WAN_XXVIF, ZERO_OVERHEAD_RANGE_OVERRIDE); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_discovery_range : reg = &RU_REG(WAN_XXVIF, DISCOVERY_RANGE); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_vlan_type_1 : reg = &RU_REG(WAN_XXVIF, VLAN_TYPE_1); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_manage_pkt_type : reg = &RU_REG(WAN_XXVIF, MANAGE_PKT_TYPE); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_plid : reg = &RU_REG(WAN_XXVIF, PLID); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_xpn_mof_cnt : reg = &RU_REG(WAN_XXVIF, XPN_MOF_CNT); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_port_data_8 : reg = &RU_REG(WAN_XXVIF, PORT_DATA_8); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_port_data_9 : reg = &RU_REG(WAN_XXVIF, PORT_DATA_9); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_port_data_10 : reg = &RU_REG(WAN_XXVIF, PORT_DATA_10); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_sec_tx_ssci : reg = &RU_REG(WAN_XXVIF, SEC_TX_SSCI); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_sec_tx_salt_0 : reg = &RU_REG(WAN_XXVIF, SEC_TX_SALT_0); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_sec_tx_salt_1 : reg = &RU_REG(WAN_XXVIF, SEC_TX_SALT_1); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_sec_tx_salt_2 : reg = &RU_REG(WAN_XXVIF, SEC_TX_SALT_2); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_sec_rx_ssci : reg = &RU_REG(WAN_XXVIF, SEC_RX_SSCI); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_sec_rx_salt_0 : reg = &RU_REG(WAN_XXVIF, SEC_RX_SALT_0); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_sec_rx_salt_1 : reg = &RU_REG(WAN_XXVIF, SEC_RX_SALT_1); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_sec_rx_salt_2 : reg = &RU_REG(WAN_XXVIF, SEC_RX_SALT_2); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_16 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_16); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_16 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_16); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_17 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_17); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_17 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_17); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_18 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_18); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_18 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_18); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_19 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_19); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_19 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_19); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_20 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_20); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_20 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_20); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_21 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_21); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_21 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_21); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_22 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_22); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_22 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_22); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_23 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_23); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_23 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_23); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_24 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_24); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_24 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_24); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_25 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_25); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_25 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_25); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_26 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_26); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_26 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_26); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_27 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_27); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_27 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_27); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_28 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_28); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_28 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_28); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_29 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_29); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_29 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_29); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_30 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_30); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_30 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_30); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_lo_31 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_LO_31); blk = &RU_BLK(WAN_XXVIF); break;
    case bdmf_address_p2p_ae_sci_hi_31 : reg = &RU_REG(WAN_XXVIF, P2P_AE_SCI_HI_31); blk = &RU_BLK(WAN_XXVIF); break;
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

bdmfmon_handle_t ag_drv_wan_xxvif_cli_init(bdmfmon_handle_t driver_dir)
{
    bdmfmon_handle_t dir;

    if ((dir = bdmfmon_dir_find(driver_dir, "wan_xxvif"))!=NULL)
        return dir;
    dir = bdmfmon_dir_add(driver_dir, "wan_xxvif", "wan_xxvif", NULL);

    {
        static bdmfmon_cmd_parm_t set_ctl[]={
            BDMFMON_MAKE_PARM("rxencrypten", "rxencrypten", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgdisrxdasaencrpt", "cfgdisrxdasaencrpt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("rxencryptmode", "rxencryptmode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("txencrypten", "txencrypten", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgdistxdasaencrpt", "cfgdistxdasaencrpt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("txencryptmode", "txencryptmode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgencrc8bitflip", "cfgencrc8bitflip", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllidmodemsk", "cfgllidmodemsk", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgxpnbadcrc32", "cfgxpnbadcrc32", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgdisdiscinfo", "cfgdisdiscinfo", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgtxfcs2bmode", "cfgtxfcs2bmode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgpmctxencrc8bad", "cfgpmctxencrc8bad", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgenp2p", "cfgenp2p", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllidpromiscuousmode", "cfgllidpromiscuousmode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgenponpreamble", "cfgenponpreamble", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgpmcrxencrc8chk", "cfgpmcrxencrc8chk", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgentx1588", "cfgentx1588", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgfecen", "cfgfecen", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgdistxmanageencrpt", "cfgdistxmanageencrpt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgentxfcsappend", "cfgentxfcsappend", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgenup10gshortipg", "cfgenup10gshortipg", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxvifnotrdy", "xxvifnotrdy", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxvifdtportrstn", "xxvifdtportrstn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xpntxrstn", "xpntxrstn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("pmctxrstn", "pmctxrstn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sectxrstn", "sectxrstn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgdistxoamencrpt", "cfgdistxoamencrpt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgdistxmpcpencrpt", "cfgdistxmpcpencrpt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("pmcrxrstn", "pmcrxrstn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("secrxrstn", "secrxrstn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_int_status[]={
            BDMFMON_MAKE_PARM("txkey_err_ev_int", "txkey_err_ev_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("rxkey_err_ev_3_int", "rxkey_err_ev_3_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("rxkey_err_ev_2_int", "rxkey_err_ev_2_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("rxkey_err_ev_1_int", "rxkey_err_ev_1_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("rxkey_err_ev_0_int", "rxkey_err_ev_0_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("onestepdetctwtfrag", "onestepdetctwtfrag", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ts1588pktabort", "ts1588pktabort", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ts1588twostepff", "ts1588twostepff", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("dataexceedenvsize", "dataexceedenvsize", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("secrxrplyprtctabrtint", "secrxrplyprtctabrtint", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sectxpktnummaxint", "sectxpktnummaxint", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("tsfullupdint", "tsfullupdint", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("negtimeint", "negtimeint", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("pmctsjttrint", "pmctsjttrint", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("secrxoutffovrflwint", "secrxoutffovrflwint", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_int_mask[]={
            BDMFMON_MAKE_PARM("msk_txkey_err_ev_3_int", "msk_txkey_err_ev_3_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("msk_rxkey_err_ev_3_int", "msk_rxkey_err_ev_3_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("msk_rxkey_err_ev_2_int", "msk_rxkey_err_ev_2_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("msk_rxkey_err_ev_1_int", "msk_rxkey_err_ev_1_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("msk_rxkey_err_ev_0_int", "msk_rxkey_err_ev_0_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("onestepdetctwtfragmsk", "onestepdetctwtfragmsk", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ts1588pktabortmsk", "ts1588pktabortmsk", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ts1588twostepffmsk", "ts1588twostepffmsk", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mskdataexceedenvsize", "mskdataexceedenvsize", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("msksecrxreplayprotctabort", "msksecrxreplayprotctabort", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mskpktnumthreshint", "mskpktnumthreshint", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("msktsfullupdint", "msktsfullupdint", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("msknegtimeint", "msknegtimeint", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mskpmctsjttrint", "mskpmctsjttrint", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("msksecrxoutffint", "msksecrxoutffint", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_port_command[]={
            BDMFMON_MAKE_PARM("dataportbusy", "dataportbusy", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("portselect", "portselect", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("portopcode", "portopcode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("portaddress", "portaddress", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_port_data_0[]={
            BDMFMON_MAKE_PARM("portdata0", "portdata0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_port_data_1[]={
            BDMFMON_MAKE_PARM("portdata1", "portdata1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_port_data_2[]={
            BDMFMON_MAKE_PARM("portdata2", "portdata2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_port_data_3[]={
            BDMFMON_MAKE_PARM("portdata3", "portdata3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_port_data_4[]={
            BDMFMON_MAKE_PARM("portdata4", "portdata4", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_port_data_5[]={
            BDMFMON_MAKE_PARM("portdata5", "portdata5", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_port_data_6[]={
            BDMFMON_MAKE_PARM("portdata6", "portdata6", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_port_data_7[]={
            BDMFMON_MAKE_PARM("portdata7", "portdata7", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_macsec[]={
            BDMFMON_MAKE_PARM("cfgmacsecethertype", "cfgmacsecethertype", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xpn_xmt_offset[]={
            BDMFMON_MAKE_PARM("cfgendefcnt", "cfgendefcnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgxpnxmtoffset", "cfgxpnxmtoffset", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xpn_timestamp_offset[]={
            BDMFMON_MAKE_PARM("cfgxpnmpcptsoffset", "cfgxpnmpcptsoffset", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ts_jitter_thresh[]={
            BDMFMON_MAKE_PARM("cfgtsjttrthresh", "cfgtsjttrthresh", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ts_update[]={
            BDMFMON_MAKE_PARM("cfgtsfullupdthr", "cfgtsfullupdthr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgtsupdper", "cfgtsupdper", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_discover_info[]={
            BDMFMON_MAKE_PARM("cfgdiscinfofld", "cfgdiscinfofld", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_llid[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgonullid0", "cfgonullid0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_transport_time[]={
            BDMFMON_MAKE_PARM("cftransporttime", "cftransporttime", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_pmctx_ctl[]={
            BDMFMON_MAKE_PARM("cfgennowaitmpcpupd", "cfgennowaitmpcpupd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgenidledscrd", "cfgenidledscrd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgengtxmttime", "cfgengtxmttime", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sec_ctl[]={
            BDMFMON_MAKE_PARM("cfg_macsec_xpn_tx", "cfg_macsec_xpn_tx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_macsec_xpn_rx", "cfg_macsec_xpn_rx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgenaes_256_tx", "cfgenaes_256_tx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgenaes_256_rx", "cfgenaes_256_rx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgdisp2pdnindexmap", "cfgdisp2pdnindexmap", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgdisp2pupindexmap", "cfgdisp2pupindexmap", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgdismpcpmux4encrptmpcp", "cfgdismpcpmux4encrptmpcp", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgkeynum_4_an_3", "cfgkeynum_4_an_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgkeynum_4_an_2", "cfgkeynum_4_an_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgkeynum_4_an_1", "cfgkeynum_4_an_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgkeynum_4_an_0", "cfgkeynum_4_an_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgenzeroohmpcpcorrect", "cfgenzeroohmpcpcorrect", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgsecrxenshortlen", "cfgsecrxenshortlen", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgensectxfakeaes", "cfgensectxfakeaes", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgensecrxfakeaes", "cfgensecrxfakeaes", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgsecrxenpktnumrlovr", "cfgsecrxenpktnumrlovr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgsectxenpktnumrlovr", "cfgsectxenpktnumrlovr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgenaereplayprct", "cfgenaereplayprct", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ae_pktnum_window[]={
            BDMFMON_MAKE_PARM("cfgaepktnumwnd", "cfgaepktnumwnd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ae_pktnum_thresh[]={
            BDMFMON_MAKE_PARM("cfgpktnummaxthresh", "cfgpktnummaxthresh", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_burst_prelaunch_offset[]={
            BDMFMON_MAKE_PARM("cfgburstprelaunchoffset", "cfgburstprelaunchoffset", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_vlan_type[]={
            BDMFMON_MAKE_PARM("cfgvlantype", "cfgvlantype", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_en[]={
            BDMFMON_MAKE_PARM("cfgp2pscien", "cfgp2pscien", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_0[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_0", "cfgp2psci_lo_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_0[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_0", "cfgp2psci_hi_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_1[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_1", "cfgp2psci_lo_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_1[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_1", "cfgp2psci_hi_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_2[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_2", "cfgp2psci_lo_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_2[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_2", "cfgp2psci_hi_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_3[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_3", "cfgp2psci_lo_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_3[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_3", "cfgp2psci_hi_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_4[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_4", "cfgp2psci_lo_4", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_4[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_4", "cfgp2psci_hi_4", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_5[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_5", "cfgp2psci_lo_5", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_5[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_5", "cfgp2psci_hi_5", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_6[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_6", "cfgp2psci_lo_6", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_6[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_6", "cfgp2psci_hi_6", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_7[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_7", "cfgp2psci_lo_7", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_7[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_7", "cfgp2psci_hi_7", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_8[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_8", "cfgp2psci_lo_8", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_8[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_8", "cfgp2psci_hi_8", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_9[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_9", "cfgp2psci_lo_9", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_9[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_9", "cfgp2psci_hi_9", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_10[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_10", "cfgp2psci_lo_10", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_10[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_10", "cfgp2psci_hi_10", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_11[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_11", "cfgp2psci_lo_11", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_11[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_11", "cfgp2psci_hi_11", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_12[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_12", "cfgp2psci_lo_12", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_12[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_12", "cfgp2psci_hi_12", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_13[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_13", "cfgp2psci_lo_13", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_13[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_13", "cfgp2psci_hi_13", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_14[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_14", "cfgp2psci_lo_14", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_14[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_14", "cfgp2psci_hi_14", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_15[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_15", "cfgp2psci_lo_15", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_15[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_15", "cfgp2psci_hi_15", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_up_1588_ts_offset_lo[]={
            BDMFMON_MAKE_PARM("cfgup1588tsoffset_lo", "cfgup1588tsoffset_lo", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_up_1588_ts_offset_hi[]={
            BDMFMON_MAKE_PARM("cfgcmhoffset", "cfgcmhoffset", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgup1588tsoffset_hi", "cfgup1588tsoffset_hi", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_up_1588_two_step_ts_ctl[]={
            BDMFMON_MAKE_PARM("twostepffrd", "twostepffrd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("twostepffentries", "twostepffentries", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_tx_sp[]={
            BDMFMON_MAKE_PARM("cfgspcnt", "cfgspcnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_extra_ipg[]={
            BDMFMON_MAKE_PARM("cfgextraipg", "cfgextraipg", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_mpcp_sync_threshold[]={
            BDMFMON_MAKE_PARM("cfgmpcpsyncthresh", "cfgmpcpsyncthresh", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sec_sci_lo[]={
            BDMFMON_MAKE_PARM("cfg_sci_lo", "cfg_sci_lo", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sec_sci_hi[]={
            BDMFMON_MAKE_PARM("cfg_sci_hi", "cfg_sci_hi", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_zero_overhead_range_override[]={
            BDMFMON_MAKE_PARM("cfg_en_zoh_rng_override", "cfg_en_zoh_rng_override", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_zoh_rng_override", "cfg_zoh_rng_override", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_vlan_type_1[]={
            BDMFMON_MAKE_PARM("cfgvlantype_1", "cfgvlantype_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_manage_pkt_type[]={
            BDMFMON_MAKE_PARM("cfgtxmanagetype", "cfgtxmanagetype", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_plid[]={
            BDMFMON_MAKE_PARM("cfg_plid", "cfg_plid", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_port_data_8[]={
            BDMFMON_MAKE_PARM("portdata8", "portdata8", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_port_data_9[]={
            BDMFMON_MAKE_PARM("portdata9", "portdata9", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_port_data_10[]={
            BDMFMON_MAKE_PARM("portdata10", "portdata10", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sec_tx_ssci[]={
            BDMFMON_MAKE_PARM("cfg_macsec_xpn_tx_ssci", "cfg_macsec_xpn_tx_ssci", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sec_tx_salt_0[]={
            BDMFMON_MAKE_PARM("cfg_macsec_xpn_tx_salt_0", "cfg_macsec_xpn_tx_salt_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sec_tx_salt_1[]={
            BDMFMON_MAKE_PARM("cfg_macsec_xpn_tx_salt_1", "cfg_macsec_xpn_tx_salt_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sec_tx_salt_2[]={
            BDMFMON_MAKE_PARM("cfg_macsec_xpn_tx_salt_2", "cfg_macsec_xpn_tx_salt_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sec_rx_ssci[]={
            BDMFMON_MAKE_PARM("cfg_macsec_xpn_rx_ssci", "cfg_macsec_xpn_rx_ssci", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sec_rx_salt_0[]={
            BDMFMON_MAKE_PARM("cfg_macsec_xpn_rx_salt_0", "cfg_macsec_xpn_rx_salt_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sec_rx_salt_1[]={
            BDMFMON_MAKE_PARM("cfg_macsec_xpn_rx_salt_1", "cfg_macsec_xpn_rx_salt_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sec_rx_salt_2[]={
            BDMFMON_MAKE_PARM("cfg_macsec_xpn_rx_salt_2", "cfg_macsec_xpn_rx_salt_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_16[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_16", "cfgp2psci_lo_16", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_16[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_16", "cfgp2psci_hi_16", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_17[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_17", "cfgp2psci_lo_17", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_17[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_17", "cfgp2psci_hi_17", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_18[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_18", "cfgp2psci_lo_18", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_18[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_18", "cfgp2psci_hi_18", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_19[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_19", "cfgp2psci_lo_19", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_19[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_19", "cfgp2psci_hi_19", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_20[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_20", "cfgp2psci_lo_20", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_20[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_20", "cfgp2psci_hi_20", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_21[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_21", "cfgp2psci_lo_21", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_21[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_21", "cfgp2psci_hi_21", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_22[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_22", "cfgp2psci_lo_22", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_22[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_22", "cfgp2psci_hi_22", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_23[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_23", "cfgp2psci_lo_23", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_23[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_23", "cfgp2psci_hi_23", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_24[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_24", "cfgp2psci_lo_24", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_24[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_24", "cfgp2psci_hi_24", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_25[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_25", "cfgp2psci_lo_25", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_25[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_25", "cfgp2psci_hi_25", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_26[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_26", "cfgp2psci_lo_26", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_26[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_26", "cfgp2psci_hi_26", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_27[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_27", "cfgp2psci_lo_27", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_27[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_27", "cfgp2psci_hi_27", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_28[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_28", "cfgp2psci_lo_28", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_28[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_28", "cfgp2psci_hi_28", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_29[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_29", "cfgp2psci_lo_29", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_29[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_29", "cfgp2psci_hi_29", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_30[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_30", "cfgp2psci_lo_30", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_30[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_30", "cfgp2psci_hi_30", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_lo_31[]={
            BDMFMON_MAKE_PARM("cfgp2psci_lo_31", "cfgp2psci_lo_31", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_p2p_ae_sci_hi_31[]={
            BDMFMON_MAKE_PARM("cfgp2psci_hi_31", "cfgp2psci_hi_31", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="ctl", .val=BDMF_ctl, .parms=set_ctl },
            { .name="int_status", .val=BDMF_int_status, .parms=set_int_status },
            { .name="int_mask", .val=BDMF_int_mask, .parms=set_int_mask },
            { .name="port_command", .val=BDMF_port_command, .parms=set_port_command },
            { .name="port_data_0", .val=BDMF_port_data_0, .parms=set_port_data_0 },
            { .name="port_data_1", .val=BDMF_port_data_1, .parms=set_port_data_1 },
            { .name="port_data_2", .val=BDMF_port_data_2, .parms=set_port_data_2 },
            { .name="port_data_3", .val=BDMF_port_data_3, .parms=set_port_data_3 },
            { .name="port_data_4", .val=BDMF_port_data_4, .parms=set_port_data_4 },
            { .name="port_data_5", .val=BDMF_port_data_5, .parms=set_port_data_5 },
            { .name="port_data_6", .val=BDMF_port_data_6, .parms=set_port_data_6 },
            { .name="port_data_7", .val=BDMF_port_data_7, .parms=set_port_data_7 },
            { .name="macsec", .val=BDMF_macsec, .parms=set_macsec },
            { .name="xpn_xmt_offset", .val=BDMF_xpn_xmt_offset, .parms=set_xpn_xmt_offset },
            { .name="xpn_timestamp_offset", .val=BDMF_xpn_timestamp_offset, .parms=set_xpn_timestamp_offset },
            { .name="ts_jitter_thresh", .val=BDMF_ts_jitter_thresh, .parms=set_ts_jitter_thresh },
            { .name="ts_update", .val=BDMF_ts_update, .parms=set_ts_update },
            { .name="discover_info", .val=BDMF_discover_info, .parms=set_discover_info },
            { .name="llid", .val=BDMF_llid, .parms=set_llid },
            { .name="transport_time", .val=BDMF_transport_time, .parms=set_transport_time },
            { .name="pmctx_ctl", .val=BDMF_pmctx_ctl, .parms=set_pmctx_ctl },
            { .name="sec_ctl", .val=BDMF_sec_ctl, .parms=set_sec_ctl },
            { .name="ae_pktnum_window", .val=BDMF_ae_pktnum_window, .parms=set_ae_pktnum_window },
            { .name="ae_pktnum_thresh", .val=BDMF_ae_pktnum_thresh, .parms=set_ae_pktnum_thresh },
            { .name="burst_prelaunch_offset", .val=BDMF_burst_prelaunch_offset, .parms=set_burst_prelaunch_offset },
            { .name="vlan_type", .val=BDMF_vlan_type, .parms=set_vlan_type },
            { .name="p2p_ae_sci_en", .val=BDMF_p2p_ae_sci_en, .parms=set_p2p_ae_sci_en },
            { .name="p2p_ae_sci_lo_0", .val=BDMF_p2p_ae_sci_lo_0, .parms=set_p2p_ae_sci_lo_0 },
            { .name="p2p_ae_sci_hi_0", .val=BDMF_p2p_ae_sci_hi_0, .parms=set_p2p_ae_sci_hi_0 },
            { .name="p2p_ae_sci_lo_1", .val=BDMF_p2p_ae_sci_lo_1, .parms=set_p2p_ae_sci_lo_1 },
            { .name="p2p_ae_sci_hi_1", .val=BDMF_p2p_ae_sci_hi_1, .parms=set_p2p_ae_sci_hi_1 },
            { .name="p2p_ae_sci_lo_2", .val=BDMF_p2p_ae_sci_lo_2, .parms=set_p2p_ae_sci_lo_2 },
            { .name="p2p_ae_sci_hi_2", .val=BDMF_p2p_ae_sci_hi_2, .parms=set_p2p_ae_sci_hi_2 },
            { .name="p2p_ae_sci_lo_3", .val=BDMF_p2p_ae_sci_lo_3, .parms=set_p2p_ae_sci_lo_3 },
            { .name="p2p_ae_sci_hi_3", .val=BDMF_p2p_ae_sci_hi_3, .parms=set_p2p_ae_sci_hi_3 },
            { .name="p2p_ae_sci_lo_4", .val=BDMF_p2p_ae_sci_lo_4, .parms=set_p2p_ae_sci_lo_4 },
            { .name="p2p_ae_sci_hi_4", .val=BDMF_p2p_ae_sci_hi_4, .parms=set_p2p_ae_sci_hi_4 },
            { .name="p2p_ae_sci_lo_5", .val=BDMF_p2p_ae_sci_lo_5, .parms=set_p2p_ae_sci_lo_5 },
            { .name="p2p_ae_sci_hi_5", .val=BDMF_p2p_ae_sci_hi_5, .parms=set_p2p_ae_sci_hi_5 },
            { .name="p2p_ae_sci_lo_6", .val=BDMF_p2p_ae_sci_lo_6, .parms=set_p2p_ae_sci_lo_6 },
            { .name="p2p_ae_sci_hi_6", .val=BDMF_p2p_ae_sci_hi_6, .parms=set_p2p_ae_sci_hi_6 },
            { .name="p2p_ae_sci_lo_7", .val=BDMF_p2p_ae_sci_lo_7, .parms=set_p2p_ae_sci_lo_7 },
            { .name="p2p_ae_sci_hi_7", .val=BDMF_p2p_ae_sci_hi_7, .parms=set_p2p_ae_sci_hi_7 },
            { .name="p2p_ae_sci_lo_8", .val=BDMF_p2p_ae_sci_lo_8, .parms=set_p2p_ae_sci_lo_8 },
            { .name="p2p_ae_sci_hi_8", .val=BDMF_p2p_ae_sci_hi_8, .parms=set_p2p_ae_sci_hi_8 },
            { .name="p2p_ae_sci_lo_9", .val=BDMF_p2p_ae_sci_lo_9, .parms=set_p2p_ae_sci_lo_9 },
            { .name="p2p_ae_sci_hi_9", .val=BDMF_p2p_ae_sci_hi_9, .parms=set_p2p_ae_sci_hi_9 },
            { .name="p2p_ae_sci_lo_10", .val=BDMF_p2p_ae_sci_lo_10, .parms=set_p2p_ae_sci_lo_10 },
            { .name="p2p_ae_sci_hi_10", .val=BDMF_p2p_ae_sci_hi_10, .parms=set_p2p_ae_sci_hi_10 },
            { .name="p2p_ae_sci_lo_11", .val=BDMF_p2p_ae_sci_lo_11, .parms=set_p2p_ae_sci_lo_11 },
            { .name="p2p_ae_sci_hi_11", .val=BDMF_p2p_ae_sci_hi_11, .parms=set_p2p_ae_sci_hi_11 },
            { .name="p2p_ae_sci_lo_12", .val=BDMF_p2p_ae_sci_lo_12, .parms=set_p2p_ae_sci_lo_12 },
            { .name="p2p_ae_sci_hi_12", .val=BDMF_p2p_ae_sci_hi_12, .parms=set_p2p_ae_sci_hi_12 },
            { .name="p2p_ae_sci_lo_13", .val=BDMF_p2p_ae_sci_lo_13, .parms=set_p2p_ae_sci_lo_13 },
            { .name="p2p_ae_sci_hi_13", .val=BDMF_p2p_ae_sci_hi_13, .parms=set_p2p_ae_sci_hi_13 },
            { .name="p2p_ae_sci_lo_14", .val=BDMF_p2p_ae_sci_lo_14, .parms=set_p2p_ae_sci_lo_14 },
            { .name="p2p_ae_sci_hi_14", .val=BDMF_p2p_ae_sci_hi_14, .parms=set_p2p_ae_sci_hi_14 },
            { .name="p2p_ae_sci_lo_15", .val=BDMF_p2p_ae_sci_lo_15, .parms=set_p2p_ae_sci_lo_15 },
            { .name="p2p_ae_sci_hi_15", .val=BDMF_p2p_ae_sci_hi_15, .parms=set_p2p_ae_sci_hi_15 },
            { .name="up_1588_ts_offset_lo", .val=BDMF_up_1588_ts_offset_lo, .parms=set_up_1588_ts_offset_lo },
            { .name="up_1588_ts_offset_hi", .val=BDMF_up_1588_ts_offset_hi, .parms=set_up_1588_ts_offset_hi },
            { .name="up_1588_two_step_ts_ctl", .val=BDMF_up_1588_two_step_ts_ctl, .parms=set_up_1588_two_step_ts_ctl },
            { .name="tx_sp", .val=BDMF_tx_sp, .parms=set_tx_sp },
            { .name="extra_ipg", .val=BDMF_extra_ipg, .parms=set_extra_ipg },
            { .name="mpcp_sync_threshold", .val=BDMF_mpcp_sync_threshold, .parms=set_mpcp_sync_threshold },
            { .name="sec_sci_lo", .val=BDMF_sec_sci_lo, .parms=set_sec_sci_lo },
            { .name="sec_sci_hi", .val=BDMF_sec_sci_hi, .parms=set_sec_sci_hi },
            { .name="zero_overhead_range_override", .val=BDMF_zero_overhead_range_override, .parms=set_zero_overhead_range_override },
            { .name="vlan_type_1", .val=BDMF_vlan_type_1, .parms=set_vlan_type_1 },
            { .name="manage_pkt_type", .val=BDMF_manage_pkt_type, .parms=set_manage_pkt_type },
            { .name="plid", .val=BDMF_plid, .parms=set_plid },
            { .name="port_data_8", .val=BDMF_port_data_8, .parms=set_port_data_8 },
            { .name="port_data_9", .val=BDMF_port_data_9, .parms=set_port_data_9 },
            { .name="port_data_10", .val=BDMF_port_data_10, .parms=set_port_data_10 },
            { .name="sec_tx_ssci", .val=BDMF_sec_tx_ssci, .parms=set_sec_tx_ssci },
            { .name="sec_tx_salt_0", .val=BDMF_sec_tx_salt_0, .parms=set_sec_tx_salt_0 },
            { .name="sec_tx_salt_1", .val=BDMF_sec_tx_salt_1, .parms=set_sec_tx_salt_1 },
            { .name="sec_tx_salt_2", .val=BDMF_sec_tx_salt_2, .parms=set_sec_tx_salt_2 },
            { .name="sec_rx_ssci", .val=BDMF_sec_rx_ssci, .parms=set_sec_rx_ssci },
            { .name="sec_rx_salt_0", .val=BDMF_sec_rx_salt_0, .parms=set_sec_rx_salt_0 },
            { .name="sec_rx_salt_1", .val=BDMF_sec_rx_salt_1, .parms=set_sec_rx_salt_1 },
            { .name="sec_rx_salt_2", .val=BDMF_sec_rx_salt_2, .parms=set_sec_rx_salt_2 },
            { .name="p2p_ae_sci_lo_16", .val=BDMF_p2p_ae_sci_lo_16, .parms=set_p2p_ae_sci_lo_16 },
            { .name="p2p_ae_sci_hi_16", .val=BDMF_p2p_ae_sci_hi_16, .parms=set_p2p_ae_sci_hi_16 },
            { .name="p2p_ae_sci_lo_17", .val=BDMF_p2p_ae_sci_lo_17, .parms=set_p2p_ae_sci_lo_17 },
            { .name="p2p_ae_sci_hi_17", .val=BDMF_p2p_ae_sci_hi_17, .parms=set_p2p_ae_sci_hi_17 },
            { .name="p2p_ae_sci_lo_18", .val=BDMF_p2p_ae_sci_lo_18, .parms=set_p2p_ae_sci_lo_18 },
            { .name="p2p_ae_sci_hi_18", .val=BDMF_p2p_ae_sci_hi_18, .parms=set_p2p_ae_sci_hi_18 },
            { .name="p2p_ae_sci_lo_19", .val=BDMF_p2p_ae_sci_lo_19, .parms=set_p2p_ae_sci_lo_19 },
            { .name="p2p_ae_sci_hi_19", .val=BDMF_p2p_ae_sci_hi_19, .parms=set_p2p_ae_sci_hi_19 },
            { .name="p2p_ae_sci_lo_20", .val=BDMF_p2p_ae_sci_lo_20, .parms=set_p2p_ae_sci_lo_20 },
            { .name="p2p_ae_sci_hi_20", .val=BDMF_p2p_ae_sci_hi_20, .parms=set_p2p_ae_sci_hi_20 },
            { .name="p2p_ae_sci_lo_21", .val=BDMF_p2p_ae_sci_lo_21, .parms=set_p2p_ae_sci_lo_21 },
            { .name="p2p_ae_sci_hi_21", .val=BDMF_p2p_ae_sci_hi_21, .parms=set_p2p_ae_sci_hi_21 },
            { .name="p2p_ae_sci_lo_22", .val=BDMF_p2p_ae_sci_lo_22, .parms=set_p2p_ae_sci_lo_22 },
            { .name="p2p_ae_sci_hi_22", .val=BDMF_p2p_ae_sci_hi_22, .parms=set_p2p_ae_sci_hi_22 },
            { .name="p2p_ae_sci_lo_23", .val=BDMF_p2p_ae_sci_lo_23, .parms=set_p2p_ae_sci_lo_23 },
            { .name="p2p_ae_sci_hi_23", .val=BDMF_p2p_ae_sci_hi_23, .parms=set_p2p_ae_sci_hi_23 },
            { .name="p2p_ae_sci_lo_24", .val=BDMF_p2p_ae_sci_lo_24, .parms=set_p2p_ae_sci_lo_24 },
            { .name="p2p_ae_sci_hi_24", .val=BDMF_p2p_ae_sci_hi_24, .parms=set_p2p_ae_sci_hi_24 },
            { .name="p2p_ae_sci_lo_25", .val=BDMF_p2p_ae_sci_lo_25, .parms=set_p2p_ae_sci_lo_25 },
            { .name="p2p_ae_sci_hi_25", .val=BDMF_p2p_ae_sci_hi_25, .parms=set_p2p_ae_sci_hi_25 },
            { .name="p2p_ae_sci_lo_26", .val=BDMF_p2p_ae_sci_lo_26, .parms=set_p2p_ae_sci_lo_26 },
            { .name="p2p_ae_sci_hi_26", .val=BDMF_p2p_ae_sci_hi_26, .parms=set_p2p_ae_sci_hi_26 },
            { .name="p2p_ae_sci_lo_27", .val=BDMF_p2p_ae_sci_lo_27, .parms=set_p2p_ae_sci_lo_27 },
            { .name="p2p_ae_sci_hi_27", .val=BDMF_p2p_ae_sci_hi_27, .parms=set_p2p_ae_sci_hi_27 },
            { .name="p2p_ae_sci_lo_28", .val=BDMF_p2p_ae_sci_lo_28, .parms=set_p2p_ae_sci_lo_28 },
            { .name="p2p_ae_sci_hi_28", .val=BDMF_p2p_ae_sci_hi_28, .parms=set_p2p_ae_sci_hi_28 },
            { .name="p2p_ae_sci_lo_29", .val=BDMF_p2p_ae_sci_lo_29, .parms=set_p2p_ae_sci_lo_29 },
            { .name="p2p_ae_sci_hi_29", .val=BDMF_p2p_ae_sci_hi_29, .parms=set_p2p_ae_sci_hi_29 },
            { .name="p2p_ae_sci_lo_30", .val=BDMF_p2p_ae_sci_lo_30, .parms=set_p2p_ae_sci_lo_30 },
            { .name="p2p_ae_sci_hi_30", .val=BDMF_p2p_ae_sci_hi_30, .parms=set_p2p_ae_sci_hi_30 },
            { .name="p2p_ae_sci_lo_31", .val=BDMF_p2p_ae_sci_lo_31, .parms=set_p2p_ae_sci_lo_31 },
            { .name="p2p_ae_sci_hi_31", .val=BDMF_p2p_ae_sci_hi_31, .parms=set_p2p_ae_sci_hi_31 },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "set", "set", bcm_wan_xxvif_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t set_default[]={
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_llid[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="ctl", .val=BDMF_ctl, .parms=set_default },
            { .name="int_status", .val=BDMF_int_status, .parms=set_default },
            { .name="int_mask", .val=BDMF_int_mask, .parms=set_default },
            { .name="port_command", .val=BDMF_port_command, .parms=set_default },
            { .name="port_data_0", .val=BDMF_port_data_0, .parms=set_default },
            { .name="port_data_1", .val=BDMF_port_data_1, .parms=set_default },
            { .name="port_data_2", .val=BDMF_port_data_2, .parms=set_default },
            { .name="port_data_3", .val=BDMF_port_data_3, .parms=set_default },
            { .name="port_data_4", .val=BDMF_port_data_4, .parms=set_default },
            { .name="port_data_5", .val=BDMF_port_data_5, .parms=set_default },
            { .name="port_data_6", .val=BDMF_port_data_6, .parms=set_default },
            { .name="port_data_7", .val=BDMF_port_data_7, .parms=set_default },
            { .name="macsec", .val=BDMF_macsec, .parms=set_default },
            { .name="xpn_xmt_offset", .val=BDMF_xpn_xmt_offset, .parms=set_default },
            { .name="xpn_timestamp_offset", .val=BDMF_xpn_timestamp_offset, .parms=set_default },
            { .name="ts_jitter_thresh", .val=BDMF_ts_jitter_thresh, .parms=set_default },
            { .name="ts_update", .val=BDMF_ts_update, .parms=set_default },
            { .name="discover_info", .val=BDMF_discover_info, .parms=set_default },
            { .name="secrx_keynum", .val=BDMF_secrx_keynum, .parms=set_default },
            { .name="secrx_encrypt", .val=BDMF_secrx_encrypt, .parms=set_default },
            { .name="pmc_frame_rx_cnt", .val=BDMF_pmc_frame_rx_cnt, .parms=set_default },
            { .name="pmc_byte_rx_cnt", .val=BDMF_pmc_byte_rx_cnt, .parms=set_default },
            { .name="pmc_crc8_err_rx_cnt", .val=BDMF_pmc_crc8_err_rx_cnt, .parms=set_default },
            { .name="xpn_data_frm_cnt", .val=BDMF_xpn_data_frm_cnt, .parms=set_default },
            { .name="xpn_data_byte_cnt", .val=BDMF_xpn_data_byte_cnt, .parms=set_default },
            { .name="xpn_mpcp_frm_cnt", .val=BDMF_xpn_mpcp_frm_cnt, .parms=set_default },
            { .name="xpn_oam_frm_cnt", .val=BDMF_xpn_oam_frm_cnt, .parms=set_default },
            { .name="xpn_oam_byte_cnt", .val=BDMF_xpn_oam_byte_cnt, .parms=set_default },
            { .name="sec_abort_frm_cnt", .val=BDMF_sec_abort_frm_cnt, .parms=set_default },
            { .name="llid", .val=BDMF_llid, .parms=set_llid },
            { .name="transport_time", .val=BDMF_transport_time, .parms=set_default },
            { .name="mpcp_time", .val=BDMF_mpcp_time, .parms=set_default },
            { .name="pmctx_ctl", .val=BDMF_pmctx_ctl, .parms=set_default },
            { .name="sec_ctl", .val=BDMF_sec_ctl, .parms=set_default },
            { .name="ae_pktnum_window", .val=BDMF_ae_pktnum_window, .parms=set_default },
            { .name="ae_pktnum_thresh", .val=BDMF_ae_pktnum_thresh, .parms=set_default },
            { .name="sectx_keynum", .val=BDMF_sectx_keynum, .parms=set_default },
            { .name="sectx_encrypt", .val=BDMF_sectx_encrypt, .parms=set_default },
            { .name="ae_pktnum_stat", .val=BDMF_ae_pktnum_stat, .parms=set_default },
            { .name="burst_prelaunch_offset", .val=BDMF_burst_prelaunch_offset, .parms=set_default },
            { .name="vlan_type", .val=BDMF_vlan_type, .parms=set_default },
            { .name="p2p_ae_sci_en", .val=BDMF_p2p_ae_sci_en, .parms=set_default },
            { .name="p2p_ae_sci_lo_0", .val=BDMF_p2p_ae_sci_lo_0, .parms=set_default },
            { .name="p2p_ae_sci_hi_0", .val=BDMF_p2p_ae_sci_hi_0, .parms=set_default },
            { .name="p2p_ae_sci_lo_1", .val=BDMF_p2p_ae_sci_lo_1, .parms=set_default },
            { .name="p2p_ae_sci_hi_1", .val=BDMF_p2p_ae_sci_hi_1, .parms=set_default },
            { .name="p2p_ae_sci_lo_2", .val=BDMF_p2p_ae_sci_lo_2, .parms=set_default },
            { .name="p2p_ae_sci_hi_2", .val=BDMF_p2p_ae_sci_hi_2, .parms=set_default },
            { .name="p2p_ae_sci_lo_3", .val=BDMF_p2p_ae_sci_lo_3, .parms=set_default },
            { .name="p2p_ae_sci_hi_3", .val=BDMF_p2p_ae_sci_hi_3, .parms=set_default },
            { .name="p2p_ae_sci_lo_4", .val=BDMF_p2p_ae_sci_lo_4, .parms=set_default },
            { .name="p2p_ae_sci_hi_4", .val=BDMF_p2p_ae_sci_hi_4, .parms=set_default },
            { .name="p2p_ae_sci_lo_5", .val=BDMF_p2p_ae_sci_lo_5, .parms=set_default },
            { .name="p2p_ae_sci_hi_5", .val=BDMF_p2p_ae_sci_hi_5, .parms=set_default },
            { .name="p2p_ae_sci_lo_6", .val=BDMF_p2p_ae_sci_lo_6, .parms=set_default },
            { .name="p2p_ae_sci_hi_6", .val=BDMF_p2p_ae_sci_hi_6, .parms=set_default },
            { .name="p2p_ae_sci_lo_7", .val=BDMF_p2p_ae_sci_lo_7, .parms=set_default },
            { .name="p2p_ae_sci_hi_7", .val=BDMF_p2p_ae_sci_hi_7, .parms=set_default },
            { .name="p2p_ae_sci_lo_8", .val=BDMF_p2p_ae_sci_lo_8, .parms=set_default },
            { .name="p2p_ae_sci_hi_8", .val=BDMF_p2p_ae_sci_hi_8, .parms=set_default },
            { .name="p2p_ae_sci_lo_9", .val=BDMF_p2p_ae_sci_lo_9, .parms=set_default },
            { .name="p2p_ae_sci_hi_9", .val=BDMF_p2p_ae_sci_hi_9, .parms=set_default },
            { .name="p2p_ae_sci_lo_10", .val=BDMF_p2p_ae_sci_lo_10, .parms=set_default },
            { .name="p2p_ae_sci_hi_10", .val=BDMF_p2p_ae_sci_hi_10, .parms=set_default },
            { .name="p2p_ae_sci_lo_11", .val=BDMF_p2p_ae_sci_lo_11, .parms=set_default },
            { .name="p2p_ae_sci_hi_11", .val=BDMF_p2p_ae_sci_hi_11, .parms=set_default },
            { .name="p2p_ae_sci_lo_12", .val=BDMF_p2p_ae_sci_lo_12, .parms=set_default },
            { .name="p2p_ae_sci_hi_12", .val=BDMF_p2p_ae_sci_hi_12, .parms=set_default },
            { .name="p2p_ae_sci_lo_13", .val=BDMF_p2p_ae_sci_lo_13, .parms=set_default },
            { .name="p2p_ae_sci_hi_13", .val=BDMF_p2p_ae_sci_hi_13, .parms=set_default },
            { .name="p2p_ae_sci_lo_14", .val=BDMF_p2p_ae_sci_lo_14, .parms=set_default },
            { .name="p2p_ae_sci_hi_14", .val=BDMF_p2p_ae_sci_hi_14, .parms=set_default },
            { .name="p2p_ae_sci_lo_15", .val=BDMF_p2p_ae_sci_lo_15, .parms=set_default },
            { .name="p2p_ae_sci_hi_15", .val=BDMF_p2p_ae_sci_hi_15, .parms=set_default },
            { .name="secrx_keynum_1", .val=BDMF_secrx_keynum_1, .parms=set_default },
            { .name="up_1588_ts_offset_lo", .val=BDMF_up_1588_ts_offset_lo, .parms=set_default },
            { .name="up_1588_ts_offset_hi", .val=BDMF_up_1588_ts_offset_hi, .parms=set_default },
            { .name="up_1588_two_step_ts_ctl", .val=BDMF_up_1588_two_step_ts_ctl, .parms=set_default },
            { .name="up_1588_two_step_ts_value_lo", .val=BDMF_up_1588_two_step_ts_value_lo, .parms=set_default },
            { .name="up_1588_two_step_ts_value_hi", .val=BDMF_up_1588_two_step_ts_value_hi, .parms=set_default },
            { .name="tx_sp", .val=BDMF_tx_sp, .parms=set_default },
            { .name="extra_ipg", .val=BDMF_extra_ipg, .parms=set_default },
            { .name="mpcp_sync_threshold", .val=BDMF_mpcp_sync_threshold, .parms=set_default },
            { .name="sec_sci_lo", .val=BDMF_sec_sci_lo, .parms=set_default },
            { .name="sec_sci_hi", .val=BDMF_sec_sci_hi, .parms=set_default },
            { .name="zero_overhead_range_override", .val=BDMF_zero_overhead_range_override, .parms=set_default },
            { .name="discovery_range", .val=BDMF_discovery_range, .parms=set_default },
            { .name="vlan_type_1", .val=BDMF_vlan_type_1, .parms=set_default },
            { .name="manage_pkt_type", .val=BDMF_manage_pkt_type, .parms=set_default },
            { .name="plid", .val=BDMF_plid, .parms=set_default },
            { .name="xpn_mof_cnt", .val=BDMF_xpn_mof_cnt, .parms=set_default },
            { .name="port_data_8", .val=BDMF_port_data_8, .parms=set_default },
            { .name="port_data_9", .val=BDMF_port_data_9, .parms=set_default },
            { .name="port_data_10", .val=BDMF_port_data_10, .parms=set_default },
            { .name="sec_tx_ssci", .val=BDMF_sec_tx_ssci, .parms=set_default },
            { .name="sec_tx_salt_0", .val=BDMF_sec_tx_salt_0, .parms=set_default },
            { .name="sec_tx_salt_1", .val=BDMF_sec_tx_salt_1, .parms=set_default },
            { .name="sec_tx_salt_2", .val=BDMF_sec_tx_salt_2, .parms=set_default },
            { .name="sec_rx_ssci", .val=BDMF_sec_rx_ssci, .parms=set_default },
            { .name="sec_rx_salt_0", .val=BDMF_sec_rx_salt_0, .parms=set_default },
            { .name="sec_rx_salt_1", .val=BDMF_sec_rx_salt_1, .parms=set_default },
            { .name="sec_rx_salt_2", .val=BDMF_sec_rx_salt_2, .parms=set_default },
            { .name="p2p_ae_sci_lo_16", .val=BDMF_p2p_ae_sci_lo_16, .parms=set_default },
            { .name="p2p_ae_sci_hi_16", .val=BDMF_p2p_ae_sci_hi_16, .parms=set_default },
            { .name="p2p_ae_sci_lo_17", .val=BDMF_p2p_ae_sci_lo_17, .parms=set_default },
            { .name="p2p_ae_sci_hi_17", .val=BDMF_p2p_ae_sci_hi_17, .parms=set_default },
            { .name="p2p_ae_sci_lo_18", .val=BDMF_p2p_ae_sci_lo_18, .parms=set_default },
            { .name="p2p_ae_sci_hi_18", .val=BDMF_p2p_ae_sci_hi_18, .parms=set_default },
            { .name="p2p_ae_sci_lo_19", .val=BDMF_p2p_ae_sci_lo_19, .parms=set_default },
            { .name="p2p_ae_sci_hi_19", .val=BDMF_p2p_ae_sci_hi_19, .parms=set_default },
            { .name="p2p_ae_sci_lo_20", .val=BDMF_p2p_ae_sci_lo_20, .parms=set_default },
            { .name="p2p_ae_sci_hi_20", .val=BDMF_p2p_ae_sci_hi_20, .parms=set_default },
            { .name="p2p_ae_sci_lo_21", .val=BDMF_p2p_ae_sci_lo_21, .parms=set_default },
            { .name="p2p_ae_sci_hi_21", .val=BDMF_p2p_ae_sci_hi_21, .parms=set_default },
            { .name="p2p_ae_sci_lo_22", .val=BDMF_p2p_ae_sci_lo_22, .parms=set_default },
            { .name="p2p_ae_sci_hi_22", .val=BDMF_p2p_ae_sci_hi_22, .parms=set_default },
            { .name="p2p_ae_sci_lo_23", .val=BDMF_p2p_ae_sci_lo_23, .parms=set_default },
            { .name="p2p_ae_sci_hi_23", .val=BDMF_p2p_ae_sci_hi_23, .parms=set_default },
            { .name="p2p_ae_sci_lo_24", .val=BDMF_p2p_ae_sci_lo_24, .parms=set_default },
            { .name="p2p_ae_sci_hi_24", .val=BDMF_p2p_ae_sci_hi_24, .parms=set_default },
            { .name="p2p_ae_sci_lo_25", .val=BDMF_p2p_ae_sci_lo_25, .parms=set_default },
            { .name="p2p_ae_sci_hi_25", .val=BDMF_p2p_ae_sci_hi_25, .parms=set_default },
            { .name="p2p_ae_sci_lo_26", .val=BDMF_p2p_ae_sci_lo_26, .parms=set_default },
            { .name="p2p_ae_sci_hi_26", .val=BDMF_p2p_ae_sci_hi_26, .parms=set_default },
            { .name="p2p_ae_sci_lo_27", .val=BDMF_p2p_ae_sci_lo_27, .parms=set_default },
            { .name="p2p_ae_sci_hi_27", .val=BDMF_p2p_ae_sci_hi_27, .parms=set_default },
            { .name="p2p_ae_sci_lo_28", .val=BDMF_p2p_ae_sci_lo_28, .parms=set_default },
            { .name="p2p_ae_sci_hi_28", .val=BDMF_p2p_ae_sci_hi_28, .parms=set_default },
            { .name="p2p_ae_sci_lo_29", .val=BDMF_p2p_ae_sci_lo_29, .parms=set_default },
            { .name="p2p_ae_sci_hi_29", .val=BDMF_p2p_ae_sci_hi_29, .parms=set_default },
            { .name="p2p_ae_sci_lo_30", .val=BDMF_p2p_ae_sci_lo_30, .parms=set_default },
            { .name="p2p_ae_sci_hi_30", .val=BDMF_p2p_ae_sci_hi_30, .parms=set_default },
            { .name="p2p_ae_sci_lo_31", .val=BDMF_p2p_ae_sci_lo_31, .parms=set_default },
            { .name="p2p_ae_sci_hi_31", .val=BDMF_p2p_ae_sci_hi_31, .parms=set_default },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_wan_xxvif_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name="low" , .val=bdmf_test_method_low },
            { .name="mid" , .val=bdmf_test_method_mid },
            { .name="high" , .val=bdmf_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "test", "test", bcm_wan_xxvif_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name="CTL" , .val=bdmf_address_ctl },
            { .name="INT_STATUS" , .val=bdmf_address_int_status },
            { .name="INT_MASK" , .val=bdmf_address_int_mask },
            { .name="PORT_COMMAND" , .val=bdmf_address_port_command },
            { .name="PORT_DATA_0" , .val=bdmf_address_port_data_0 },
            { .name="PORT_DATA_1" , .val=bdmf_address_port_data_1 },
            { .name="PORT_DATA_2" , .val=bdmf_address_port_data_2 },
            { .name="PORT_DATA_3" , .val=bdmf_address_port_data_3 },
            { .name="PORT_DATA_4" , .val=bdmf_address_port_data_4 },
            { .name="PORT_DATA_5" , .val=bdmf_address_port_data_5 },
            { .name="PORT_DATA_6" , .val=bdmf_address_port_data_6 },
            { .name="PORT_DATA_7" , .val=bdmf_address_port_data_7 },
            { .name="MACSEC" , .val=bdmf_address_macsec },
            { .name="XPN_XMT_OFFSET" , .val=bdmf_address_xpn_xmt_offset },
            { .name="XPN_TIMESTAMP_OFFSET" , .val=bdmf_address_xpn_timestamp_offset },
            { .name="TS_JITTER_THRESH" , .val=bdmf_address_ts_jitter_thresh },
            { .name="TS_UPDATE" , .val=bdmf_address_ts_update },
            { .name="DISCOVER_INFO" , .val=bdmf_address_discover_info },
            { .name="SECRX_KEYNUM" , .val=bdmf_address_secrx_keynum },
            { .name="SECRX_ENCRYPT" , .val=bdmf_address_secrx_encrypt },
            { .name="PMC_FRAME_RX_CNT" , .val=bdmf_address_pmc_frame_rx_cnt },
            { .name="PMC_BYTE_RX_CNT" , .val=bdmf_address_pmc_byte_rx_cnt },
            { .name="PMC_CRC8_ERR_RX_CNT" , .val=bdmf_address_pmc_crc8_err_rx_cnt },
            { .name="XPN_DATA_FRM_CNT" , .val=bdmf_address_xpn_data_frm_cnt },
            { .name="XPN_DATA_BYTE_CNT" , .val=bdmf_address_xpn_data_byte_cnt },
            { .name="XPN_MPCP_FRM_CNT" , .val=bdmf_address_xpn_mpcp_frm_cnt },
            { .name="XPN_OAM_FRM_CNT" , .val=bdmf_address_xpn_oam_frm_cnt },
            { .name="XPN_OAM_BYTE_CNT" , .val=bdmf_address_xpn_oam_byte_cnt },
            { .name="SEC_ABORT_FRM_CNT" , .val=bdmf_address_sec_abort_frm_cnt },
            { .name="LLID" , .val=bdmf_address_llid },
            { .name="TRANSPORT_TIME" , .val=bdmf_address_transport_time },
            { .name="MPCP_TIME" , .val=bdmf_address_mpcp_time },
            { .name="PMCTX_CTL" , .val=bdmf_address_pmctx_ctl },
            { .name="SEC_CTL" , .val=bdmf_address_sec_ctl },
            { .name="AE_PKTNUM_WINDOW" , .val=bdmf_address_ae_pktnum_window },
            { .name="AE_PKTNUM_THRESH" , .val=bdmf_address_ae_pktnum_thresh },
            { .name="SECTX_KEYNUM" , .val=bdmf_address_sectx_keynum },
            { .name="SECTX_ENCRYPT" , .val=bdmf_address_sectx_encrypt },
            { .name="AE_PKTNUM_STAT" , .val=bdmf_address_ae_pktnum_stat },
            { .name="BURST_PRELAUNCH_OFFSET" , .val=bdmf_address_burst_prelaunch_offset },
            { .name="VLAN_TYPE" , .val=bdmf_address_vlan_type },
            { .name="P2P_AE_SCI_EN" , .val=bdmf_address_p2p_ae_sci_en },
            { .name="P2P_AE_SCI_LO_0" , .val=bdmf_address_p2p_ae_sci_lo_0 },
            { .name="P2P_AE_SCI_HI_0" , .val=bdmf_address_p2p_ae_sci_hi_0 },
            { .name="P2P_AE_SCI_LO_1" , .val=bdmf_address_p2p_ae_sci_lo_1 },
            { .name="P2P_AE_SCI_HI_1" , .val=bdmf_address_p2p_ae_sci_hi_1 },
            { .name="P2P_AE_SCI_LO_2" , .val=bdmf_address_p2p_ae_sci_lo_2 },
            { .name="P2P_AE_SCI_HI_2" , .val=bdmf_address_p2p_ae_sci_hi_2 },
            { .name="P2P_AE_SCI_LO_3" , .val=bdmf_address_p2p_ae_sci_lo_3 },
            { .name="P2P_AE_SCI_HI_3" , .val=bdmf_address_p2p_ae_sci_hi_3 },
            { .name="P2P_AE_SCI_LO_4" , .val=bdmf_address_p2p_ae_sci_lo_4 },
            { .name="P2P_AE_SCI_HI_4" , .val=bdmf_address_p2p_ae_sci_hi_4 },
            { .name="P2P_AE_SCI_LO_5" , .val=bdmf_address_p2p_ae_sci_lo_5 },
            { .name="P2P_AE_SCI_HI_5" , .val=bdmf_address_p2p_ae_sci_hi_5 },
            { .name="P2P_AE_SCI_LO_6" , .val=bdmf_address_p2p_ae_sci_lo_6 },
            { .name="P2P_AE_SCI_HI_6" , .val=bdmf_address_p2p_ae_sci_hi_6 },
            { .name="P2P_AE_SCI_LO_7" , .val=bdmf_address_p2p_ae_sci_lo_7 },
            { .name="P2P_AE_SCI_HI_7" , .val=bdmf_address_p2p_ae_sci_hi_7 },
            { .name="P2P_AE_SCI_LO_8" , .val=bdmf_address_p2p_ae_sci_lo_8 },
            { .name="P2P_AE_SCI_HI_8" , .val=bdmf_address_p2p_ae_sci_hi_8 },
            { .name="P2P_AE_SCI_LO_9" , .val=bdmf_address_p2p_ae_sci_lo_9 },
            { .name="P2P_AE_SCI_HI_9" , .val=bdmf_address_p2p_ae_sci_hi_9 },
            { .name="P2P_AE_SCI_LO_10" , .val=bdmf_address_p2p_ae_sci_lo_10 },
            { .name="P2P_AE_SCI_HI_10" , .val=bdmf_address_p2p_ae_sci_hi_10 },
            { .name="P2P_AE_SCI_LO_11" , .val=bdmf_address_p2p_ae_sci_lo_11 },
            { .name="P2P_AE_SCI_HI_11" , .val=bdmf_address_p2p_ae_sci_hi_11 },
            { .name="P2P_AE_SCI_LO_12" , .val=bdmf_address_p2p_ae_sci_lo_12 },
            { .name="P2P_AE_SCI_HI_12" , .val=bdmf_address_p2p_ae_sci_hi_12 },
            { .name="P2P_AE_SCI_LO_13" , .val=bdmf_address_p2p_ae_sci_lo_13 },
            { .name="P2P_AE_SCI_HI_13" , .val=bdmf_address_p2p_ae_sci_hi_13 },
            { .name="P2P_AE_SCI_LO_14" , .val=bdmf_address_p2p_ae_sci_lo_14 },
            { .name="P2P_AE_SCI_HI_14" , .val=bdmf_address_p2p_ae_sci_hi_14 },
            { .name="P2P_AE_SCI_LO_15" , .val=bdmf_address_p2p_ae_sci_lo_15 },
            { .name="P2P_AE_SCI_HI_15" , .val=bdmf_address_p2p_ae_sci_hi_15 },
            { .name="SECRX_KEYNUM_1" , .val=bdmf_address_secrx_keynum_1 },
            { .name="UP_1588_TS_OFFSET_LO" , .val=bdmf_address_up_1588_ts_offset_lo },
            { .name="UP_1588_TS_OFFSET_HI" , .val=bdmf_address_up_1588_ts_offset_hi },
            { .name="UP_1588_TWO_STEP_TS_CTL" , .val=bdmf_address_up_1588_two_step_ts_ctl },
            { .name="UP_1588_TWO_STEP_TS_VALUE_LO" , .val=bdmf_address_up_1588_two_step_ts_value_lo },
            { .name="UP_1588_TWO_STEP_TS_VALUE_HI" , .val=bdmf_address_up_1588_two_step_ts_value_hi },
            { .name="TX_SP" , .val=bdmf_address_tx_sp },
            { .name="EXTRA_IPG" , .val=bdmf_address_extra_ipg },
            { .name="MPCP_SYNC_THRESHOLD" , .val=bdmf_address_mpcp_sync_threshold },
            { .name="SEC_SCI_LO" , .val=bdmf_address_sec_sci_lo },
            { .name="SEC_SCI_HI" , .val=bdmf_address_sec_sci_hi },
            { .name="ZERO_OVERHEAD_RANGE_OVERRIDE" , .val=bdmf_address_zero_overhead_range_override },
            { .name="DISCOVERY_RANGE" , .val=bdmf_address_discovery_range },
            { .name="VLAN_TYPE_1" , .val=bdmf_address_vlan_type_1 },
            { .name="MANAGE_PKT_TYPE" , .val=bdmf_address_manage_pkt_type },
            { .name="PLID" , .val=bdmf_address_plid },
            { .name="XPN_MOF_CNT" , .val=bdmf_address_xpn_mof_cnt },
            { .name="PORT_DATA_8" , .val=bdmf_address_port_data_8 },
            { .name="PORT_DATA_9" , .val=bdmf_address_port_data_9 },
            { .name="PORT_DATA_10" , .val=bdmf_address_port_data_10 },
            { .name="SEC_TX_SSCI" , .val=bdmf_address_sec_tx_ssci },
            { .name="SEC_TX_SALT_0" , .val=bdmf_address_sec_tx_salt_0 },
            { .name="SEC_TX_SALT_1" , .val=bdmf_address_sec_tx_salt_1 },
            { .name="SEC_TX_SALT_2" , .val=bdmf_address_sec_tx_salt_2 },
            { .name="SEC_RX_SSCI" , .val=bdmf_address_sec_rx_ssci },
            { .name="SEC_RX_SALT_0" , .val=bdmf_address_sec_rx_salt_0 },
            { .name="SEC_RX_SALT_1" , .val=bdmf_address_sec_rx_salt_1 },
            { .name="SEC_RX_SALT_2" , .val=bdmf_address_sec_rx_salt_2 },
            { .name="P2P_AE_SCI_LO_16" , .val=bdmf_address_p2p_ae_sci_lo_16 },
            { .name="P2P_AE_SCI_HI_16" , .val=bdmf_address_p2p_ae_sci_hi_16 },
            { .name="P2P_AE_SCI_LO_17" , .val=bdmf_address_p2p_ae_sci_lo_17 },
            { .name="P2P_AE_SCI_HI_17" , .val=bdmf_address_p2p_ae_sci_hi_17 },
            { .name="P2P_AE_SCI_LO_18" , .val=bdmf_address_p2p_ae_sci_lo_18 },
            { .name="P2P_AE_SCI_HI_18" , .val=bdmf_address_p2p_ae_sci_hi_18 },
            { .name="P2P_AE_SCI_LO_19" , .val=bdmf_address_p2p_ae_sci_lo_19 },
            { .name="P2P_AE_SCI_HI_19" , .val=bdmf_address_p2p_ae_sci_hi_19 },
            { .name="P2P_AE_SCI_LO_20" , .val=bdmf_address_p2p_ae_sci_lo_20 },
            { .name="P2P_AE_SCI_HI_20" , .val=bdmf_address_p2p_ae_sci_hi_20 },
            { .name="P2P_AE_SCI_LO_21" , .val=bdmf_address_p2p_ae_sci_lo_21 },
            { .name="P2P_AE_SCI_HI_21" , .val=bdmf_address_p2p_ae_sci_hi_21 },
            { .name="P2P_AE_SCI_LO_22" , .val=bdmf_address_p2p_ae_sci_lo_22 },
            { .name="P2P_AE_SCI_HI_22" , .val=bdmf_address_p2p_ae_sci_hi_22 },
            { .name="P2P_AE_SCI_LO_23" , .val=bdmf_address_p2p_ae_sci_lo_23 },
            { .name="P2P_AE_SCI_HI_23" , .val=bdmf_address_p2p_ae_sci_hi_23 },
            { .name="P2P_AE_SCI_LO_24" , .val=bdmf_address_p2p_ae_sci_lo_24 },
            { .name="P2P_AE_SCI_HI_24" , .val=bdmf_address_p2p_ae_sci_hi_24 },
            { .name="P2P_AE_SCI_LO_25" , .val=bdmf_address_p2p_ae_sci_lo_25 },
            { .name="P2P_AE_SCI_HI_25" , .val=bdmf_address_p2p_ae_sci_hi_25 },
            { .name="P2P_AE_SCI_LO_26" , .val=bdmf_address_p2p_ae_sci_lo_26 },
            { .name="P2P_AE_SCI_HI_26" , .val=bdmf_address_p2p_ae_sci_hi_26 },
            { .name="P2P_AE_SCI_LO_27" , .val=bdmf_address_p2p_ae_sci_lo_27 },
            { .name="P2P_AE_SCI_HI_27" , .val=bdmf_address_p2p_ae_sci_hi_27 },
            { .name="P2P_AE_SCI_LO_28" , .val=bdmf_address_p2p_ae_sci_lo_28 },
            { .name="P2P_AE_SCI_HI_28" , .val=bdmf_address_p2p_ae_sci_hi_28 },
            { .name="P2P_AE_SCI_LO_29" , .val=bdmf_address_p2p_ae_sci_lo_29 },
            { .name="P2P_AE_SCI_HI_29" , .val=bdmf_address_p2p_ae_sci_hi_29 },
            { .name="P2P_AE_SCI_LO_30" , .val=bdmf_address_p2p_ae_sci_lo_30 },
            { .name="P2P_AE_SCI_HI_30" , .val=bdmf_address_p2p_ae_sci_hi_30 },
            { .name="P2P_AE_SCI_LO_31" , .val=bdmf_address_p2p_ae_sci_lo_31 },
            { .name="P2P_AE_SCI_HI_31" , .val=bdmf_address_p2p_ae_sci_hi_31 },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "address", "address", bcm_wan_xxvif_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
    return dir;
}
#endif /* USE_BDMF_SHELL */

