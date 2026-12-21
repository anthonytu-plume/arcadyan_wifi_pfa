/** \file bcm_m2m.h
 *
 * M2MDMA core management module.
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
 * $Id: bcm_m2m.h 867153 2026-01-31 16:50:16Z $
 */

#ifndef _bcm_m2m_h_
#define _bcm_m2m_h_

#include <typedefs.h>
#include <osl_decl.h>
#include <siutils.h>
#include <m2mdma_core.h>
#include <bcm_uma.h>

#ifndef M2M_CORE_COUNT
#define M2M_CORE_COUNT		2
#endif

typedef struct m2m_module_instance m2m_module_instance_t;

/* M2M core information */
typedef struct {
	osl_t		*osh;		/* Pointer to OS handle */
	si_t		*sih;		/* Pointer to SI handle */
	uint		index;		/* M2M core index */
	uma_window_t	*core_window;	/* UMA window to M2M core register space */
	uint		rev;		/* M2M core revision */
	uint		si_flag;	/* M2M core flag in (FD only) */
	struct {
		uint8	channel_cnt;		/* M2M core channel count */
		uint8	max_burst_len;		/* M2M core max burst length */
		uint8	max_read_outstanding;	/* M2M core max read outstanding */
		uint8	sm2m_cnt;		/* M2M core SM2M count */
	} capabilities;
} m2m_core_info_t;

/* Initialization */
bool m2m_module_init(osl_t *osh, si_t *sih);
void m2m_module_deinit(osl_t *osh);

/* Accessors */
m2m_module_instance_t*	m2m_module_get_inst(osl_t *osh);
m2m_core_info_t*	m2m_module_get_core_info(osl_t *osh, uint core_index);
uint			m2m_module_get_core_siflag(osl_t *osh, uint core_index);
void			m2m_module_reset_core(osl_t *osh, uint core_index, bool force);

/* Helper functions */
void m2m_module_config_tx_channel(osl_t *osh, uint core_index, uint eng_index,
	uint32 mr_value, uint32 burstlen_value, bool enable, bool coherent);
void m2m_module_config_rx_channel(osl_t *osh, uint core_index, uint eng_index,
	uint32 rcv_offset, uint32 burstlen_value, bool enable, bool coherent, bool wcpd,
	bool wait_complete);
void m2m_module_enable_tx_channel(osl_t *osh, uint core_index, uint eng_index, bool enable);
void m2m_module_enable_rx_channel(osl_t *osh, uint core_index, uint eng_index, bool enable);
bool m2m_module_wait_tx_channel_disabled(osl_t *osh, uint core_index, uint eng_index,
	time_us_t timeout);
bool m2m_module_wait_rx_channel_disabled(osl_t *osh, uint core_index, uint eng_index,
	time_us_t timeout);

/* Dump helpers */
void m2m_module_dump_core_regs(osl_t *osh, uint core_index, struct bcmstrbuf *buf);
void m2m_module_dump_eng_regs(osl_t *osh, uint core_index, uint eng_index, struct bcmstrbuf *buf);

#endif /* _bcm_m2m_h_ */
