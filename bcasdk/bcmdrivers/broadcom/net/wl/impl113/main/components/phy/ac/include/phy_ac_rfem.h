/*
 * ACPHY remote FEM (WSD) module implementation
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: phy_ac_rfem.h 877114 2026-08-07 22:35:19Z $
 */

#ifndef _phy_ac_rfem_h_
#define _phy_ac_rfem_h_

#include <phy_api.h>
#include <phy_ac.h>
#include <phy_rfem.h>
#include <phy_type_rfem.h>
#include <phy_ac_rfem_reg_10700.h>

/* forward declaration */
typedef struct phy_ac_rfem_info phy_ac_rfem_info_t;

/* Not gated on PHY_RFEM: the modular cal framework (phy_ac_calmgr_modular.c)
 * dispatches to this unconditionally, regardless of build config.
 */
extern bool phy_ac_rfem_temp_wrapper(phy_info_t *pi, bool mphase, uint8 searchmode);

#ifdef PHY_RFEM

#define RFEM_MAX_BW_NUM 5
#define RFEM7 0
#define RFEM8 1
#define RFEM2061 2
#define ERFEM 16   /* External (non-BRCM) FEMs */

#define RFEM10700_MAJORREV(rev)	rev

/* Tune register address buffer */
typedef struct rfem_tune_addr_tbl {
	uint32 len; /* address buffer length */
	uint16 *addrs;
} rfem_tune_addr_t;

typedef struct rfem_tune_val_tbl {
	uint32 len; /* Reg Vals buffer length */
	uint8 *vals;
} rfem_tune_val_tbl_t;

/* Tune LUT address/index pair */
typedef struct rfem_tune_lut_addr_idx {
	uint16 addr;
	uint16 idx;
} rfem_tune_lut_addr_idx_t;

/* Tune register address buffer */
typedef struct rfem_tune_lut_addr_tbl {
	uint32 len; /* lut address buffer length */
	rfem_tune_lut_addr_idx_t *addrs;
} rfem_tune_lut_addr_t;

phy_ac_rfem_info_t *phy_ac_rfem_register_impl(phy_info_t *pi,
	phy_ac_info_t *aci, phy_rfem_info_t *rfemi);
void phy_ac_rfem_unregister_impl(phy_ac_rfem_info_t *rfemaci);

void phy_ac_rfem_channel_tuning(phy_info_t *pi);

uint16 phy_ac_rfem_read_reg(phy_info_t *pi, uint8 core, uint16 addr);
void phy_ac_rfem_write_reg(phy_info_t *pi, uint8 core, uint16 addr, uint16 val);
uint16 phy_ac_rfem_read_lut(phy_info_t *pi, uint8 core, uint8 tblnum, uint8 tblidx);
void phy_ac_rfem_write_lut(phy_info_t *pi, uint8 core, uint8 tblnum,
                           uint8 tblidx, uint16 tbldata);
uint8 phy_ac_rfem_get_tblidx(phy_info_t *pi);
int phy_ac_rfem_set_tblidx(phy_info_t *pi, uint8 tblidx);
int phy_ac_rfem_get_crccheck(phy_info_t *pi, int32* crccheck);
phy_rfem_wlu_info_t phy_ac_rfem_get_info(phy_info_t *pi);

/* To be called from outside of RFEM module */
uint8 phy_ac_rfem_get_rev(phy_info_t *pi);
rfem_srom_info_t *phy_ac_rfem_get_band_srom(phy_info_t *pi, int8 band);

/* 2061 specific functions */
void phy_ac_rfem_2061_loopback_setup(phy_info_t *pi, uint8 mode);
void phy_ac_rfem_2061_loopback_cleanup(phy_info_t *pi);

#define READ_RFEM_REG(pi, core, regnm) \
	phy_ac_rfem_read_reg(pi, core, RF0_10700_##regnm(phy_ac_rfem_get_rev(pi)))
#define WRITE_RFEM_REG(pi, core, regnm) \
	phy_ac_rfem_write_reg(pi, core, RF0_10700_##regnm(phy_ac_rfem_get_rev(pi)), val) \

uint16 phy_ac_rfem_read_regfld(phy_info_t *pi, uint8 core, uint16 reg,uint16 mask, uint16 shft);
#define READ_RFEM_REGFLD(pi, regnm, core, fldname) \
	phy_ac_rfem_read_regfld(pi, core, \
                RF0_10700_##regnm(phy_ac_rfem_get_rev(pi)),	\
	        RF_10700_##regnm##_##fldname##_MASK(phy_ac_rfem_get_rev(pi)), \
                RF_10700_##regnm##_##fldname##_SHIFT(phy_ac_rfem_get_rev(pi)))
uint16 phy_ac_rfem_mod_regfld(phy_info_t *pi, uint8 core, uint16 reg,
                           uint16 mask, uint16 val);
#define MOD_RFEM_REGFLD(pi, regnm, core, fldname, value) \
	phy_ac_rfem_mod_regfld(pi, core, \
                    RF0_10700_##regnm(phy_ac_rfem_get_rev(pi)),	\
                    RF_10700_##regnm##_##fldname##_MASK(phy_ac_rfem_get_rev(pi)), \
                    ((value) << RF_10700_##regnm##_##fldname##_SHIFT(phy_ac_rfem_get_rev(pi))))
#endif /* PHY_RFEM */

#endif /* _phy_ac_rfem_h_ */
