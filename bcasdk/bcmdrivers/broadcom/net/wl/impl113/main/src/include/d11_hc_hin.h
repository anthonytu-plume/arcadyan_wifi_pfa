/*
 * D11 HandCoded Host interface register definitions
 * Broadcom 802.11abg Networking Device Driver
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
 * $Id$
 */

#ifndef	_D11_HC_HIN_H
#define	_D11_HC_HIN_H

/* Bits in mlo_ctl */
#define HC_HIN_MLO_CTRL_REGS_OFFSET                             0x5c
#define D11_HC_HIN_MLO_CTRL_IDX_MODE_SHIFT                      0
#define D11_HC_HIN_MLO_CTRL_IDX_MODE_MASK \
	(1 << D11_HC_HIN_MLO_CTRL_IDX_MODE_SHIFT)
#define D11_HC_HIN_MLO_CTRL_HOST_NIC_MODE_SHIFT                 16
#define D11_HC_HIN_MLO_CTRL_HOST_NIC_MODE_MASK \
	(1 << D11_HC_HIN_MLO_CTRL_HOST_NIC_MODE_SHIFT)
#define D11_HC_HIN_MLO_CTRL_MLO_HOST_NIC_MODE_SHIFT             17
#define D11_HC_HIN_MLO_CTRL_MLO_HOST_NIC_MODE_MASK \
	(1 << D11_HC_HIN_MLO_CTRL_MLO_HOST_NIC_MODE_SHIFT)
#define D11_HC_HIN_MLO_CTRL_MLO_RX_LFRAG_PACK_EN_SHIFT          22
#define D11_HC_HIN_MLO_CTRL_MLO_RX_LFRAG_PACK_EN_MASK \
	(0x1 << D11_HC_HIN_MLO_CTRL_MLO_RX_LFRAG_PACK_EN_SHIFT)
#define D11_HC_HIN_MLO_CTRL_QREMAP_MODE_EN_SHIFT                31
#define D11_HC_HIN_MLO_CTRL_QREMAP_MODE_EN_MASK \
	(0x1 << D11_HC_HIN_MLO_CTRL_QREMAP_MODE_EN_SHIFT)

/* Bits in ctdma_ctl */
#define HC_HIN_CTDMA_CTL_REGS_OFFSET                            0x58
#define D11_HC_HIN_CTDMA_CTL_MPDUEXT_DATA_OFFSET_SHIFT          16
#define D11_HC_HIN_CTDMA_CTL_MPDUEXT_DATA_OFFSET_MASK \
	(0x3f << D11_HC_HIN_CTDMA_CTL_MPDUEXT_DATA_OFFSET_SHIFT)

/* Bits in dagg_ctl */
#define HC_HIN_DAGG_CTL_REGS_OFFSET                             0x5f0
#define D11_HC_HIN_DAGG_CTL_MAX_MSDU_COUNT_SHIFT                4
#define D11_HC_HIN_DAGG_CTL_MAX_MSDU_COUNT_MASK \
	(0x3f << D11_HC_HIN_DAGG_CTL_MAX_MSDU_COUNT_SHIFT)
#define D11_HC_HIN_DAGG_CTL_EN_MAX_MSDU_COUNT_CHECK_SHIFT       10
#define D11_HC_HIN_DAGG_CTL_EN_MAX_MSDU_COUNT_CHECK_MASK \
	(0x1 << D11_HC_HIN_DAGG_CTL_EN_MAX_MSDU_COUNT_CHECK_SHIFT)

#define D11_HC_MLO_HIN_INTRCVLZY0_OFFSET			0x200
#define D11_HC_MLO_HIN_INTRCVLZY1_OFFSET			0x204
#define D11_HC_MLO_HIN_INTRCVLZY2_OFFSET			0x208
#define D11_HC_MLO_HIN_RXDMA_HWIF_CTRL_OFFSET			0x114
#define D11_HC_MLO_HIN_RMO_UCONTROL_OFFSET			0x120
#define D11_HC_MLO_HIN_RMO_DATASEL_OFFSET			0x124
#define D11_HC_MLO_HIN_RMO_PULL_BASE_ADDR_L_OFFSET		0x128
#define D11_HC_MLO_HIN_RMO_PULL_BASE_ADDR_H_OFFSET		0x12C

/*
 * -----------------------------------------------------------------------------
 * HC HIN REGISTER MAP: hc_hin_reg_defs.h
 * PSM REGISTER MAP: hc_psm_reg_defs.h
 * -----------------------------------------------------------------------------
 */

// MAC HandCoded Host Interface: objaddr and objdata for indirect access
typedef volatile struct hc_hin_regs {
	uint32 PAD[22];                                     // 0x000 - 0x057
	uint32 ctdma_ctl;                                   // 0x058
	uint32 mlo_ctl;                                     // 0x05c
	uint32 PAD[64];                                     // 0x060 - 0x15c
	uint32 objaddr;                                     // 0x160
	uint32 objdata;                                     // 0x164
	uint32 PAD[150];                                    // 0x168 - 0x3bf
	uint32 rxfilteren;                                  // 0x3c0
	uint32 rxhwactrl;                                   // 0x3c4
	uint32 PAD[138];                                    // 0x3c8 - 0x5ef
	uint16 dagg_ctl;                                    // 0x5f0
	uint16 PAD;                                         // 0x5f2
	uint32 PAD[111];                                    // 0x5f4 - 0x7af
	uint16 PAD;                                         // 0x7b0
	uint16 hwa_macif_ctl;                               // 0x7b2
} hc_hin_regs_t;

/*
 * -----------------------------------------------------------------------------
 * HC MLO HIN REGISTER MAP
 * -----------------------------------------------------------------------------
 */

typedef volatile struct hc_mlo_hin_regs {
	uint32 suspreq0;                                    // 0x000
	uint32 flushreq0;                                   // 0x004
	uint32 chn_flush_status0;                           // 0x008
	uint32 chn_susp_status0;                            // 0x00c
	uint32 suspreq1;                                    // 0x010
	uint32 flushreq1;                                   // 0x014
	uint32 chn_flush_status1;                           // 0x018
	uint32 chn_susp_status1;                            // 0x01c
	uint32 suspreq2;                                    // 0x020
	uint32 flushreq2;                                   // 0x024
	uint32 chn_flush_status2;                           // 0x028
	uint32 chn_susp_status2;                            // 0x02c
	uint32 PAD[52];                                     // 0x030 - 0xFF
	uint32 rxfilteren;                                  // 0x100
	uint32 rxhwactrl;                                   // 0x104
	uint32 rxdmaxfer_cnt;                               // 0x108
	uint32 rxdmaxfer_cnt_max;                           // 0x10c
	uint32 rxfifo_cnt;                                  // 0x110
	uint32 rxdma_hwif_ctrl;                             // 0x114
	uint32 PAD[58];                                     // 0x118 - 0x1FF
	uint32 intrcvlzy0;                                  // 0x200
	uint32 intrcvlzy1;                                  // 0x204
	uint32 intrcvlzy2;                                  // 0x208
	uint32 PAD[5];                                      // 0x20c - 0x21f
	dma64regs_t rcv0;                                   // 0x220
	uint32 PAD[10];                                     // 0x238 - 0x25f
	dma64regs_t rcv1;                                   // 0x260
	uint32 PAD[10];                                     // 0x278 - 0x29f
	dma64regs_t rcv2;                                   // 0x2a0
} hc_mlo_hin_regs_t;
/*
 * -----------------------------------------------------------------------------
 * HC WCM HIN REGISTER MAP
 * -----------------------------------------------------------------------------
 */
/* MAC region 1 APB base 0x28017000
 * WCM regsiter range 0x2801_7400~2801_74FF
 */
#define D11_MAC1_APB_WCM_ADDR_OFFSET	0x400

#define D11_WCM_CRBR_CFG0_OFFSET			0x000 // WCM buffer addr[31:0]
#define D11_WCM_CRBR_CFG1_OFFSET			0x004 // WCM buffer addr[63:32]
#define D11_WCM_CRBR_CFG2_OFFSET			0x008
// entry number:[31:16] entry size[15:0]
#define D11_WCM_CRBR_CFG2_ENTRY_SZ_SHIFT			0
#define D11_WCM_CRBR_CFG2_ENTRY_SZ_MASK \
		(0xFFFF << D11_WCM_CRBR_CFG2_ENTRY_SZ_SHIFT)
#define D11_WCM_CRBR_CFG2_ENTRY_NUM_SHIFT		16
#define D11_WCM_CRBR_CFG2_ENTRY_NUM_MASK \
		(0xFFFF << D11_WCM_CRBR_CFG2_ENTRY_NUM_SHIFT)

#define D11_WCM_CRBR_CFG3_OFFSET			0x00C
// [7:0]: headroom length
#define D11_WCM_CRBR_CFG3_HDRM_LEN_SHIFT				0
#define D11_WCM_CRBR_CFG3_HDRM_LEN_MASK \
		(0xFF << D11_WCM_CRBR_CFG3_HDRM_LEN_SHIFT)
// [18:16]: DMA burst length(0-128B)
#define WCM_BURST_LEN_32B					0
#define WCM_BURST_LEN_64B					1
#define WCM_BURST_LEN_128B					3
#define D11_WCM_CRBR_CFG3_BURST_LEN_SHIFT			16
#define D11_WCM_CRBR_CFG3_BURST_LEN_MASK \
		(0x7 << D11_WCM_CRBR_CFG3_BURST_LEN_SHIFT)
// [22:20]: WCM short header length
#define D11_WCM_CRBR_CFG3_HDR_LEN_SHIFT				20
#define D11_WCM_CRBR_CFG3_HDR_LEN_MASK \
		(0x7 << D11_WCM_CRBR_CFG3_HDR_LEN_SHIFT)
// [27:24] WCM RX header length
#define D11_WCM_CRBR_CFG3_RXHDR_LEN_SHIFT			24
#define D11_WCM_CRBR_CFG3_RXHDR_LEN_MASK \
		(0xF << D11_WCM_CRBR_CFG3_RXHDR_LEN_SHIFT)

#define D11_WCM_CRBR_CFG4_OFFSET			0x010
// [31:0] max time for WCM producer DMA

#define D11_WCM_CRBR_CFG5_OFFSET			0x014
// [10:0]: buffer offset
#define D11_WCM_CRBR_CFG5_BUFFER_OFFSET_SHIFT			0
#define D11_WCM_CRBR_CFG5_BUFFER_OFFSET_MASK \
		(0x7FF << D11_WCM_CRBR_CFG5_BUFFER_OFFSET_SHIFT)
// [26:16]: max payload size(bytes)
#define D11_WCM_CRBR_CFG5_MAX_PAYLOAD_LEN_SHIFT			16
#define D11_WCM_CRBR_CFG5_MAX_PAYLOAD_LEN_MASK \
		(0x7FF << D11_WCM_CRBR_CFG5_MAX_PAYLOAD_LEN_SHIFT)
#define D11_WCM_CRBR_CFG6_OFFSET			0x018
// [6:0]: template header len(byte). 0 to disable
#define D11_WCM_CRBR_CFG6_TMPL_HDR_LEN_SHIFT			0
#define D11_WCM_CRBR_CFG6_TMPL_HDR_LEN_MASK \
		(0x7F << D11_WCM_CRBR_CFG6_TMPL_HDR_LEN_SHIFT)
// [13:8]: transport header len(byte). 0 to disable
#define D11_WCM_CRBR_CFG6_TRANS_HDR_LEN_SHIFT			8
#define D11_WCM_CRBR_CFG6_TRANS_HDR_LEN_MASK \
		(0x3F << D11_WCM_CRBR_CFG6_TRANS_HDR_LEN_SHIFT)
// [21:16]: common header len(byte). 0 to disable
#define D11_WCM_CRBR_CFG6_COMMON_HDR_LEN_SHIFT			16
#define D11_WCM_CRBR_CFG6_COMMON_HDR_LEN_MASK \
		(0x3F << D11_WCM_CRBR_CFG6_COMMON_HDR_LEN_SHIFT)
// [30:24]: ethernet length field offset(byte).
#define D11_WCM_CRBR_CFG6_ETH_LEN_FD_OFFSET_SHIFT		24
#define D11_WCM_CRBR_CFG6_ETH_LEN_FD_OFFSET_MASK \
		(0x3F << D11_WCM_CRBR_CFG6_ETH_LEN_FD_OFFSET_SHIFT
#define D11_WCM_CRBR_CFG7_OFFSET			0x01C
// [6:0]: IP header offset
#define D11_WCM_CRBR_CFG7_IP_HDR_OFFSET_SHIFT			0
#define D11_WCM_CRBR_CFG7_IP_HDR_OFFSET_MASK \
		(0x7F << D11_WCM_CRBR_CFG7_IP_HDR_OFFSET_SHIFT)
// [14:8]: transport length field offset
#define D11_WCM_CRBR_CFG7_TRANS_LEN_OFFSET_SHIFT		8
#define D11_WCM_CRBR_CFG7_TRANS_LEN_OFFSET_MASK \
		(0x7F << D11_WCM_CRBR_CFG7_TRANS_LEN_OFFSET_SHIFT)
// [31:16]: IPv4 checksum initial value
#define D11_WCM_CRBR_CFG7_IPV4_CHKSUM_INIT_SHIFT		16
#define D11_WCM_CRBR_CFG7_IPV4_CHKSUM_INIT_MASK \
		(0xFFFF << D11_WCM_CRBR_CFG7_IPV4_CHKSUM_INIT_SHIFT)
#define D11_WCM_INTR_CTL_OFFSET			0x020
// [2]: enable intr update after completion of soft doorbell write
#define D11_WCM_INTR_CTL_INTR_VEC_UPD_SHIFT	2
#define D11_WCM_INTR_CTL_INTR_VEC_UPD_EN \
	(1 << D11_WCM_INTR_CTL_INTR_VEC_UPD_SHIFT)
// [1]: enable soft doorbell wait for completion
#define D11_WCM_INTR_CTL_WAIT_FOR_COMP_SHIFT	1
#define D11_WCM_INTR_CTL_WAIT_FOR_COMP_EN \
	(1 << D11_WCM_INTR_CTL_WAIT_FOR_COMP_SHIFT)
// [0]: enable soft doorbell interrupt(write index copy)
#define D11_WCM_INTR_CTL_INTR_DOORBELL_UPD_SHIFT	0
#define D11_WCM_INTR_CTL_INTR_DOORBELL_UPD_EN \
	(1 << D11_WCM_INTR_CTL_INTR_DOORBELL_UPD_SHIFT)

#define D11_WCM_DB_ADDRLO_OFFSET			0x024
// [31:0] address of soft doorbell register
#define D11_WCM_DB_ADDRHI_OFFSET			0x028
// [63:32] address of soft doorbell register
#define D11_WCM_INTR_VEC_ADDRLO_OFFSET		0x02C
// [31:0] address of interrupt vector register
#define D11_WCM_INTR_VEC_ADDRHI_OFFSET		0x030
// [63:32] address of interrupt vector register
#define D11_WCM_INTR_VEC_VAL_OFFSET		0x034
// [31:0] vlue to be written to the interrupt register
#define D11_WCM_CRBR_CTL0_OFFSET			0x040
// [1:0]: error interrupt mask
#define D11_WCM_CRBR_CTL0_ERR_INT_MASK_SHIFT			0
#define D11_WCM_CRBR_CTL0_ERR_INT_MASK \
		(0x3 << D11_WCM_CRBR_CTL0_ERR_INT_MASK_SHIFT)
// [8] DMA enable
#define D11_WCM_CRBR_CTL0_DMA_EN_MASK_SHIFT			8
#define D11_WCM_CRBR_CTL0_DMA_EN	\
		(0x1 << D11_WCM_CRBR_CTL0_DMA_EN_MASK_SHIFT)
// [9] IPv4 header enable
#define D11_WCM_CRBR_CTL0_IPV4_HDR_EN_MASK_SHIFT		9
#define D11_WCM_CRBR_CTL0_IPV4_HDR_EN	\
		(0x1 << D11_WCM_CRBR_CTL0_IPV4_HDR_EN_MASK_SHIFT)
// [10] IPv6 header enable
#define D11_WCM_CRBR_CTL0_IPV6_HDR_EN_MASK_SHIFT		10
#define D11_WCM_CRBR_CTL0_IPV6_HDR_EN	\
		(0x1 << D11_WCM_CRBR_CTL0_IPV6_HDR_EN_MASK_SHIFT)
// [11] ethernet header enable
#define D11_WCM_CRBR_CTL0_ETH_HDR_EN_MASK_SHIFT			11
#define D11_WCM_CRBR_CTL0_ETH_HDR_EN	\
		(0x1 << D11_WCM_CRBR_CTL0_ETH_HDR_EN_MASK_SHIFT)
// [12] template header enable
#define D11_WCM_CRBR_CTL0_TMPL_HDR_EN_MASK_SHIFT		12
#define D11_WCM_CRBR_CTL0_TMPL_HDR_EN	\
		(0x1 << D11_WCM_CRBR_CTL0_TMPL_HDR_EN_MASK_SHIFT)
#define D11_WCM_CRBR_CTL1_OFFSET			0x044
#define D11_WCM_CRBR_CTL1_INT_AT_FRAMEND_SHIFT			0
#define D11_WCM_CRBR_CTL0_INT_AT_FRAMEND_EN \
	(1 << D11_WCM_CRBR_CTL1_INT_AT_FRAMEND_SHIFT)
#define D11_WCM_WCM_RESET_OFFSET			0x04C
#define D11_WCM_WCM_RESET_SHIFT					0
#define D11_WCM_WCM_RESET \
	(1 << D11_WCM_WCM_RESET_SHIFT)
#define D11_WCM_ETHER_DA_LO_OFFSET		0x050
// [31:0] ethernet DA address[31:0]
#define D11_WCM_ETHER_DA_HI_OFFSET		0x054
// [63:32] ethernet DA address[63:32]
#define D11_WCM_ETHER_SA_LO_OFFSET		0x058
// [31:0] ethernet SA address[31:0]
#define D11_WCM_ETHER_SA_HI_OFFSET		0x05C
// [63:32] ethernet SA address[63:32]
#define D11_WCM_CHANSPEC_OFFSET			0x060
//[15:0] radio chanspec
#define D11_WCM_CHANSPEC_MASK_SHIFT			0
#define D11_WCM_CHANSPEC_MASK \
		(0xFFFF << D11_WCM_CHANSPEC_MASK_SHIFT)

#define D11_WCM_CRBR_STS0_OFFSET			0x080
//[15:0] write index
#define D11_WCM_CRBR_STS0_WRITE_IDX_MASK_SHIFT			0
#define D11_WCM_CRBR_STS0_WRITE_IDX_MASK \
		(0xFFFF << D11_WCM_CRBR_STS0_WRITE_IDX_MASK_SHIFT)

#define D11_WCM_CRBR_STS1_OFFSET			0x084
//[15:0] read index
#define D11_WCM_CRBR_STS1_READ_IDX_MASK_SHIFT			0
#define D11_WCM_CRBR_STS1_READ_IDX_MASK \
		(0xFFFF << D11_WCM_CRBR_STS1_READ_IDX_MASK_SHIFT)

#define D11_WCM_CRBR_STS2_OFFSET			0x088
//[1]: producer DMA timeout error interrupt
//[0]: full error interrupt
#define D11_WCM_CRBR_STS2_PRD_DMA_TO_SHIFT			1
#define D11_WCM_CRBR_STS2_PRD_DMA_TO	(1 << D11_WCM_CRBR_STS2_PRD_DMA_TO_SHIFT)
#define D11_WCM_CRBR_STS2_BUFFER_FULL_SHIFT			0
#define D11_WCM_CRBR_STS2_BUFFER_FULL	(1 << D11_WCM_CRBR_STS2_BUFFER_FULL_SHIFT)

#define D11_WCM_WCM_ERR_STS_OFFSET		0x08C
//[31:0] error status

// 17 WCM template header registers address offset 0x90 to 0xD0
#define D11_WCM_TMPL_HDR_BASE_OFFSET		0x090
#define D11_WCM_TMPL_HDR_MAX_NUM		17

typedef volatile struct hc_wcm_hin_regs {
	uint32 wcm_crbr_cfg0;				// 0x000
	uint32 wcm_crbr_cfg1;				// 0x004
	uint32 wcm_crbr_cfg2;				// 0x008
	uint32 wcm_crbr_cfg3;				// 0x00C
	uint32 wcm_crbr_cfg4;				// 0x010
	uint32 wcm_crbr_cfg5;				// 0x014
	uint32 wcm_crbr_cfg6;				// 0x018
	uint32 wcm_crbr_cfg7;				// 0x01C
	uint32 wcm_intr_ctl;				// 0x020
	uint32 wcm_db_addrlo;				// 0x024
	uint32 wcm_db_addrhi;				// 0x028
	uint32 wcm_intr_vec_addrlo;			// 0x02c
	uint32 wcm_intr_vec_addrhi;			// 0x030
	uint32 wcm_intr_vec_val;			// 0x034
	uint32 PAD[2];					// 0x038-0x03C
	uint32 wcm_crbr_ctl0;				// 0x040
	uint32 wcm_crbr_ctl1;				// 0x044
	uint32 PAD[1];					// 0x048
	uint32 wcm_reset;				// 0x04C
	uint32 wcm_ether_da_lo;				// 0x050
	uint32 wcm_ether_da_hi;				// 0x054
	uint32 wcm_ether_sa_lo;				// 0x058
	uint32 wcm_ether_sa_hi;				// 0x05C
	uint32 wcm_chanspec;				// 0x060
	uint32 PAD[7];					// 0x064-0x07C
	uint32 wcm_crbr_sts0;				// 0x080
	uint32 wcm_crbr_sts1;				// 0x084
	uint32 wcm_crbr_sts2;				// 0x088
	uint32 wcm_err_sts;				// 0x08C
	uint32 wcm_tmpl_hd[17];				// 0x090-0x0D0
} hc_wcm_hin_regs_t;
#endif /* _D11_HC_HIN_H */
