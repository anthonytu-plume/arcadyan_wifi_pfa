/*
 * Declarations for Broadcom PHY core tables,
 * Networking Adapter Device Driver.
 *
 * THIS IS A GENERATED FILE - DO NOT EDIT
 * Generated on Tue Aug 16 16:22:54 PDT 2011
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
 * All Rights Reserved.
 *
 * $Id: wlc_phytbl_ac.h 879663 2026-09-28 08:16:30Z $
 */
/* FILE-CSTYLED */
#ifndef _wlc_phytbl_ac_h_
#define _wlc_phytbl_ac_h_

#include <phy_ac_info.h>

#define NUM_ROWS_CHAN_TUNING 77
#define NUM_ALTCLKPLN_CHANS 5
#define TXGAIN_TABLES_LEN 384

extern CONST acphytbl_info_t acphytbl_info_rev133[];
extern CONST uint32 acphytbl_info_sz_rev133;
extern CONST acphytbl_info_t acphytbl_info_rev134[];
extern CONST uint32 acphytbl_info_sz_rev134;
extern CONST acphytbl_info_t acphytbl_info_rev135[];
extern CONST uint32 acphytbl_info_sz_rev135;
extern CONST acphytbl_info_t acphytbl_info_rev136[];
extern CONST uint32 acphytbl_info_sz_rev136;
extern CONST acphytbl_info_t acphytbl_info_rev137[];
extern CONST uint32 acphytbl_info_sz_rev137;
extern CONST acphytbl_info_t acphytbl_info_rev138[];
extern CONST uint32 acphytbl_info_sz_rev138;
extern CONST acphytbl_info_t acphytbl_info_rev139[];
extern CONST uint32 acphytbl_info_sz_rev139;
extern CONST acphytbl_info_t acphytbl_info_rev140_142[];
extern CONST uint32 acphytbl_info_sz_rev140_142;
extern CONST acphytbl_info_t acphytbl_info_rev142p1[];
extern CONST uint32 acphytbl_info_sz_rev142p1;
extern CONST acphytbl_info_t acphytbl_info_rev141_143[];
extern CONST uint32 acphytbl_info_sz_rev141_143;
extern CONST acphytbl_info_t acphytbl_info_rev143p1[];
extern CONST uint32 acphytbl_info_sz_rev143p1;
extern CONST acphytbl_info_t acphytbl_info_rev144[];
extern CONST uint32 acphytbl_info_sz_rev144;
extern CONST acphytbl_info_t acphytbl_info_rev145[];
extern CONST uint32 acphytbl_info_sz_rev145;
extern CONST acphytbl_info_t acphytbl_info_rev146[];
extern CONST uint32 acphytbl_info_sz_rev146;
extern CONST acphytbl_info_t acphytbl_info_rev147[];
extern CONST uint32 acphytbl_info_sz_rev147;
extern CONST acphytbl_info_t acphytbl_info_rev148[];
extern CONST uint32 acphytbl_info_sz_rev148;
extern CONST acphytbl_info_t acphytbl_info_rev149[];
extern CONST uint32 acphytbl_info_sz_rev149;

extern CONST acphytbl_info_t acphyzerotbl_info_rev133[];
extern CONST uint32 acphyzerotbl_info_cnt_rev133;
extern CONST acphytbl_info_t acphyzerotbl_info_rev134[];
extern CONST uint32 acphyzerotbl_info_cnt_rev134;
extern CONST acphytbl_info_t acphyzerotbl_info_rev135[];
extern CONST uint32 acphyzerotbl_info_cnt_rev135;
extern CONST acphytbl_info_t acphyzerotbl_info_rev136[];
extern CONST uint32 acphyzerotbl_info_cnt_rev136;
extern CONST acphytbl_info_t acphyzerotbl_info_rev137[];
extern CONST uint32 acphyzerotbl_info_cnt_rev137;
extern CONST acphytbl_info_t acphyzerotbl_info_rev138[];
extern CONST uint32 acphyzerotbl_info_cnt_rev138;
extern CONST acphytbl_info_t acphyzerotbl_info_rev139[];
extern CONST uint32 acphyzerotbl_info_cnt_rev139;
extern CONST acphytbl_info_t acphyzerotbl_info_rev140_142[];
extern CONST uint32 acphyzerotbl_info_cnt_rev140_142;
extern CONST acphytbl_info_t acphyzerotbl_info_rev141_143[];
extern CONST uint32 acphyzerotbl_info_cnt_rev141_143;
extern CONST acphytbl_info_t acphyzerotbl_info_rev144[];
extern CONST uint32 acphyzerotbl_info_cnt_rev144;
extern CONST acphytbl_info_t acphyzerotbl_info_rev145[];
extern CONST uint32 acphyzerotbl_info_cnt_rev145;
extern CONST acphytbl_info_t acphyzerotbl_info_rev146[];
extern CONST uint32 acphyzerotbl_info_cnt_rev146;
extern CONST acphytbl_info_t acphyzerotbl_info_rev147[];
extern CONST uint32 acphyzerotbl_info_cnt_rev147;
extern CONST acphytbl_info_t acphyzerotbl_info_rev148[];
extern CONST uint32 acphyzerotbl_info_cnt_rev148;
extern CONST acphytbl_info_t acphyzerotbl_info_rev149[];
extern CONST uint32 acphyzerotbl_info_cnt_rev149;

#ifndef ACPHY_1X1_ONLY
extern CONST chan_info_rx_farrow BCMATTACHDATA(rx_farrow_tbl)[ACPHY_NUM_BW][ACPHY_NUM_CHANS];
extern CONST chan_info_tx_farrow BCMATTACHDATA(tx_farrow_dac1_tbl)[ACPHY_NUM_BW][ACPHY_NUM_CHANS];
extern CONST chan_info_tx_farrow BCMATTACHDATA(tx_farrow_dac2_tbl)[ACPHY_NUM_BW][ACPHY_NUM_CHANS];
extern CONST chan_info_tx_farrow BCMATTACHDATA(tx_farrow_dac3_tbl)[ACPHY_NUM_BW][ACPHY_NUM_CHANS];
#else /* ACPHY_1X1_ONLY */
extern CONST chan_info_rx_farrow BCMATTACHDATA(rx_farrow_tbl[1][ACPHY_NUM_CHANS]);
extern CONST chan_info_tx_farrow BCMATTACHDATA(tx_farrow_dac1_tbl[1][ACPHY_NUM_CHANS]);
#endif /* ACPHY_1X1_ONLY */

extern CONST uint32 acphy_txv_for_spexp[];

/* RFSEQ table ID's */
typedef enum {
	RESET2RX_SEQ_CMD_TBL,
	RESET2RX_SEQ_DLY_TBL,
	TX2RX_SEQ_CMD_TBL,
	TX2RX_SEQ_DLY_TBL,
	RX2TX_SEQ_CMD_TBL,
	RX2TX_SEQ_DLY_TBL,
	RX2TX_TSSISLEEPEN_SEQ_CMD_TBL,
	RX2TX_TSSISLEEPEN_SEQ_DLY_TBL,
	TX2RX_CAL_SEQ_CMD_TBL,
	TX2RX_CAL_SEQ_DLY_TBL,
} phy_ac_rfseq_tbl_id_t;

#endif /* _wlc_phytbl_ac_h_ */
