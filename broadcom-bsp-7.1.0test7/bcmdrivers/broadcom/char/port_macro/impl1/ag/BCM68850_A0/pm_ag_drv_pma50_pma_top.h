/*
   Copyright (c) 2026 Broadcom Limited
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

#ifndef _PM_AG_DRV_PMA50_PMA_TOP_H_
#define _PM_AG_DRV_PMA50_PMA_TOP_H_

#include <ru.h>

typedef struct
{
	uint8_t flush_0;
	uint8_t flush_1;
	uint8_t flush_2;
	uint8_t flush_3;
	uint8_t abort_0;
	uint8_t abort_1;
	uint8_t abort_2;
	uint8_t abort_3;
} pma50_pma_top_tx_flush_abort;

typedef struct
{
	uint8_t fifo_0_full;
	uint8_t fifo_1_full;
	uint8_t fifo_2_full;
	uint8_t fifo_3_full;
	uint8_t fifo_0_empty;
	uint8_t fifo_1_empty;
	uint8_t fifo_2_empty;
	uint8_t fifo_3_empty;
} pma50_pma_top_tx_status;

typedef struct
{
	uint8_t fifo_0_full;
	uint8_t fifo_1_full;
	uint8_t fifo_2_full;
	uint8_t fifo_3_full;
	uint8_t fifo_0_empty;
	uint8_t fifo_1_empty;
	uint8_t fifo_2_empty;
	uint8_t fifo_3_empty;
} pma50_pma_top_rx_status;


/**********************************************************************************************************************
 * tdm_cfg:
 * 		Determines the PFB channel - PM port mapping in the PMA.
 * 		 - 00 MODE_8PORTS - 8 Ports max 50Gbps each
 * 		   The PM port to PMA PFB channel is as follows:
 * 		   P0 -> A0
 * 		   P1 -> A1
 * 		   P2 -> B0
 * 		   P3 -> UNUSED
 * 		   P4 -> UNUSED
 * 		   P5 -> UNUSED
 * 		   P6 -> UNUSED
 * 		   P7 -> UNUSED
 * 		- 01 RESERVED- 10 RESERVED- 11 RESERVED
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_cfg_set(uint8_t instance, uint8_t tdm_cfg);
int pm_ag_drv_pma50_pma_top_cfg_get(uint8_t instance, uint8_t *tdm_cfg);

/**********************************************************************************************************************
 * fc_rx_mode_sel:
 * 		RX Flow Control mode select
 * 		0 When receiving an ingress congestion message from BBHRX, PMA will relay it to the PM.
 * 		1 When receiving an ingress congestion message from BBHRX, PMA will discard RX packets internally according to
 * 		the method defined by FC_RX_DISCARD_SEL.
 * fc_rx_discard_sel:
 * 		Criteria to discard packets when either:
 * 		- the RX_THRESHOLD has been reched or
 * 		- FC_RX_MODE_SEL is set to 1 and an ingress congestion message from BBHRX has been received
 * 		0 Discard all the RX packets it receives.
 * 		1 Discard all the RX packets it receives, except those matching the settings on RX_PRIORITY_PATTERN/MASK/OFFSET.
 * fc_rx_en:
 * 		Enable for the Flow Control messages from PM to be routed to BBHTX
 * 		(note that RX in FC_RX_EN refers to the direction of the control message itself, as seen in PMA)
 * 		0 disabled.
 * 		1 enabled.
 * fc_tx_en:
 * 		Enable the Flow Control messages from BBHRX to be routed to PM
 * 		(note that TX in FC_TX_EN refers to the direction of the control message itself, as seen in PMA)
 * 		0 disabled.
 * 		1 enabled.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_fc_cfg_set(uint8_t instance, uint8_t fc_rx_mode_sel, uint8_t fc_rx_discard_sel, uint8_t fc_rx_en, uint8_t fc_tx_en);
int pm_ag_drv_pma50_pma_top_fc_cfg_get(uint8_t instance, uint8_t *fc_rx_mode_sel, uint8_t *fc_rx_discard_sel, uint8_t *fc_rx_en, uint8_t *fc_tx_en);

/**********************************************************************************************************************
 * enable:
 * 		1: Enabled. On enable, the transmission starts from a reset state and at packet boundary (SOP).
 * 		0: Disabled. On disable, the transmission stops inmediately and any internal data is lost. The PMA TX logic is
 * 		held at reset state.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_tx_enable_set(uint8_t instance, uint8_t enable);
int pm_ag_drv_pma50_pma_top_tx_enable_get(uint8_t instance, uint8_t *enable);

/**********************************************************************************************************************
 * flush_0:
 * 		Flush command for PM port 0.
 * flush_1:
 * 		Flush command for PM port 1.
 * flush_2:
 * 		Flush command for PM port 2.
 * flush_3:
 * 		Flush command for PM port 3.
 * abort_0:
 * 		Abort command for PM port 0.
 * abort_1:
 * 		Abort command for PM port 1.
 * abort_2:
 * 		Abort command for PM port 2.
 * abort_3:
 * 		Abort command for PM port 3.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_tx_flush_abort_set(uint8_t instance, const pma50_pma_top_tx_flush_abort *tx_flush_abort);
int pm_ag_drv_pma50_pma_top_tx_flush_abort_get(uint8_t instance, pma50_pma_top_tx_flush_abort *tx_flush_abort);

/**********************************************************************************************************************
 * fifo_0_full:
 * 		When set, FIFO 0 is full. This is field is not sticky.
 * fifo_1_full:
 * 		When set, FIFO 1 is full. This is field is not sticky.
 * fifo_2_full:
 * 		When set, FIFO 2 is full. This is field is not sticky.
 * fifo_3_full:
 * 		When set, FIFO 3 is full. This is field is not sticky.
 * fifo_0_empty:
 * 		When set, FIFO 0 is empty. This is field is not sticky.
 * fifo_1_empty:
 * 		When set, FIFO 1 is empty. This is field is not sticky.
 * fifo_2_empty:
 * 		When set, FIFO 2 is empty. This is field is not sticky.
 * fifo_3_empty:
 * 		When set, FIFO 3 is empty. This is field is not sticky.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_tx_status_get(uint8_t instance, pma50_pma_top_tx_status *tx_status);

/**********************************************************************************************************************
 * enable:
 * 		1: Enabled.
 * 		0: Disabled. On disable, the transmission stops inmediately and any internal data is lost. The PMA RX logic is
 * 		held at reset state.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_enable_set(uint8_t instance, uint8_t enable);
int pm_ag_drv_pma50_pma_top_rx_enable_get(uint8_t instance, uint8_t *enable);

/**********************************************************************************************************************
 * flush_0:
 * 		Flush command for PMA port 0.
 * flush_1:
 * 		Flush command for PMA port 1.
 * flush_2:
 * 		Flush command for PMA port 2.
 * flush_3:
 * 		Flush command for PMA port 3.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_flush_set(uint8_t instance, uint8_t flush_0, uint8_t flush_1, uint8_t flush_2, uint8_t flush_3);
int pm_ag_drv_pma50_pma_top_rx_flush_get(uint8_t instance, uint8_t *flush_0, uint8_t *flush_1, uint8_t *flush_2, uint8_t *flush_3);

/**********************************************************************************************************************
 * fifo_0_full:
 * 		When set, FIFO 0 is full. This is field is not sticky.
 * fifo_1_full:
 * 		When set, FIFO 1 is full. This is field is not sticky.
 * fifo_2_full:
 * 		When set, FIFO 2 is full. This is field is not sticky.
 * fifo_3_full:
 * 		When set, FIFO 3 is full. This is field is not sticky.
 * fifo_0_empty:
 * 		When set, FIFO 0 is empty. This is field is not sticky.
 * fifo_1_empty:
 * 		When set, FIFO 1 is empty. This is field is not sticky.
 * fifo_2_empty:
 * 		When set, FIFO 2 is empty. This is field is not sticky.
 * fifo_3_empty:
 * 		When set, FIFO 3 is empty. This is field is not sticky.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_status_get(uint8_t instance, pma50_pma_top_rx_status *rx_status);

/**********************************************************************************************************************
 * fifo_threshold:
 * 		Overflow threshold for the PMA RX FIFO.
 * 		When the amount of data in the RX FIFO size exceeds FIFO_THRESHOLD, PMA will discard data according to
 * 		FC_RX_DISCARD_SEL
 * 		A value of 0 means the whole length of the FIFO is used.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_threshold0_set(uint8_t instance, uint16_t fifo_threshold);
int pm_ag_drv_pma50_pma_top_rx_threshold0_get(uint8_t instance, uint16_t *fifo_threshold);

/**********************************************************************************************************************
 * fifo_threshold:
 * 		Overflow threshold for the PMA RX FIFO.
 * 		When the amount of data in the RX FIFO size exceeds FIFO_THRESHOLD, PMA will discard data according to
 * 		FC_RX_DISCARD_SEL
 * 		A value of 0 means the whole length of the FIFO is used.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_threshold1_set(uint8_t instance, uint16_t fifo_threshold);
int pm_ag_drv_pma50_pma_top_rx_threshold1_get(uint8_t instance, uint16_t *fifo_threshold);

/**********************************************************************************************************************
 * fifo_threshold:
 * 		Overflow threshold for the PMA RX FIFO.
 * 		When the amount of data in the RX FIFO size exceeds FIFO_THRESHOLD, PMA will discard data according to
 * 		FC_RX_DISCARD_SEL
 * 		A value of 0 means the whole length of the FIFO is used.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_threshold2_set(uint8_t instance, uint16_t fifo_threshold);
int pm_ag_drv_pma50_pma_top_rx_threshold2_get(uint8_t instance, uint16_t *fifo_threshold);

/**********************************************************************************************************************
 * fifo_threshold:
 * 		Overflow threshold for the PMA RX FIFO.
 * 		When the amount of data in the RX FIFO size exceeds FIFO_THRESHOLD, PMA will discard data according to
 * 		FC_RX_DISCARD_SEL
 * 		A value of 0 means the whole length of the FIFO is used.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_threshold3_set(uint8_t instance, uint16_t fifo_threshold);
int pm_ag_drv_pma50_pma_top_rx_threshold3_get(uint8_t instance, uint16_t *fifo_threshold);

/**********************************************************************************************************************
 * packet_drop_count:
 * 		Number of RX packets dropped in PMA.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_packet_drop_count0_set(uint8_t instance, uint32_t packet_drop_count);
int pm_ag_drv_pma50_pma_top_rx_packet_drop_count0_get(uint8_t instance, uint32_t *packet_drop_count);

/**********************************************************************************************************************
 * packet_drop_count:
 * 		Number of RX packets dropped in PMA.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_packet_drop_count1_set(uint8_t instance, uint32_t packet_drop_count);
int pm_ag_drv_pma50_pma_top_rx_packet_drop_count1_get(uint8_t instance, uint32_t *packet_drop_count);

/**********************************************************************************************************************
 * packet_drop_count:
 * 		Number of RX packets dropped in PMA.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_packet_drop_count2_set(uint8_t instance, uint32_t packet_drop_count);
int pm_ag_drv_pma50_pma_top_rx_packet_drop_count2_get(uint8_t instance, uint32_t *packet_drop_count);

/**********************************************************************************************************************
 * packet_drop_count:
 * 		Number of RX packets dropped in PMA.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_packet_drop_count3_set(uint8_t instance, uint32_t packet_drop_count);
int pm_ag_drv_pma50_pma_top_rx_packet_drop_count3_get(uint8_t instance, uint32_t *packet_drop_count);

/**********************************************************************************************************************
 * byte_drop_count:
 * 		Number of RX bytes dropped in PMA.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_byte_drop_count0_set(uint8_t instance, uint32_t byte_drop_count);
int pm_ag_drv_pma50_pma_top_rx_byte_drop_count0_get(uint8_t instance, uint32_t *byte_drop_count);

/**********************************************************************************************************************
 * byte_drop_count:
 * 		Number of RX bytes dropped in PMA.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_byte_drop_count1_set(uint8_t instance, uint32_t byte_drop_count);
int pm_ag_drv_pma50_pma_top_rx_byte_drop_count1_get(uint8_t instance, uint32_t *byte_drop_count);

/**********************************************************************************************************************
 * byte_drop_count:
 * 		Number of RX bytes dropped in PMA.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_byte_drop_count2_set(uint8_t instance, uint32_t byte_drop_count);
int pm_ag_drv_pma50_pma_top_rx_byte_drop_count2_get(uint8_t instance, uint32_t *byte_drop_count);

/**********************************************************************************************************************
 * byte_drop_count:
 * 		Number of RX bytes dropped in PMA.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_byte_drop_count3_set(uint8_t instance, uint32_t byte_drop_count);
int pm_ag_drv_pma50_pma_top_rx_byte_drop_count3_get(uint8_t instance, uint32_t *byte_drop_count);

/**********************************************************************************************************************
 * pattern:
 * 		Match pattern for packet priority and VIQ identification.
 * 		If the RX_MATCH_ENABLE enables this RX_MATCH for a port, the 32b MATCH_PATTERN & MATCH_MASK are applied at the
 * 		offset determined by the RX_MATCH_OFFSET.
 * 		The pattern can only be applied to 32b on the first 512b on a packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_pattern0_set(uint8_t instance, uint32_t pattern);
int pm_ag_drv_pma50_pma_top_rx_match_pattern0_get(uint8_t instance, uint32_t *pattern);

/**********************************************************************************************************************
 * pattern:
 * 		Match pattern for packet priority and VIQ identification.
 * 		If the RX_MATCH_ENABLE enables this RX_MATCH for a port, the 32b MATCH_PATTERN & MATCH_MASK are applied at the
 * 		offset determined by the RX_MATCH_OFFSET.
 * 		The pattern can only be applied to 32b on the first 512b on a packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_pattern1_set(uint8_t instance, uint32_t pattern);
int pm_ag_drv_pma50_pma_top_rx_match_pattern1_get(uint8_t instance, uint32_t *pattern);

/**********************************************************************************************************************
 * pattern:
 * 		Match pattern for packet priority and VIQ identification.
 * 		If the RX_MATCH_ENABLE enables this RX_MATCH for a port, the 32b MATCH_PATTERN & MATCH_MASK are applied at the
 * 		offset determined by the RX_MATCH_OFFSET.
 * 		The pattern can only be applied to 32b on the first 512b on a packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_pattern2_set(uint8_t instance, uint32_t pattern);
int pm_ag_drv_pma50_pma_top_rx_match_pattern2_get(uint8_t instance, uint32_t *pattern);

/**********************************************************************************************************************
 * pattern:
 * 		Match pattern for packet priority and VIQ identification.
 * 		If the RX_MATCH_ENABLE enables this RX_MATCH for a port, the 32b MATCH_PATTERN & MATCH_MASK are applied at the
 * 		offset determined by the RX_MATCH_OFFSET.
 * 		The pattern can only be applied to 32b on the first 512b on a packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_pattern3_set(uint8_t instance, uint32_t pattern);
int pm_ag_drv_pma50_pma_top_rx_match_pattern3_get(uint8_t instance, uint32_t *pattern);

/**********************************************************************************************************************
 * pattern:
 * 		Match pattern for packet priority and VIQ identification.
 * 		If the RX_MATCH_ENABLE enables this RX_MATCH for a port, the 32b MATCH_PATTERN & MATCH_MASK are applied at the
 * 		offset determined by the RX_MATCH_OFFSET.
 * 		The pattern can only be applied to 32b on the first 512b on a packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_pattern4_set(uint8_t instance, uint32_t pattern);
int pm_ag_drv_pma50_pma_top_rx_match_pattern4_get(uint8_t instance, uint32_t *pattern);

/**********************************************************************************************************************
 * pattern:
 * 		Match pattern for packet priority and VIQ identification.
 * 		If the RX_MATCH_ENABLE enables this RX_MATCH for a port, the 32b MATCH_PATTERN & MATCH_MASK are applied at the
 * 		offset determined by the RX_MATCH_OFFSET.
 * 		The pattern can only be applied to 32b on the first 512b on a packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_pattern5_set(uint8_t instance, uint32_t pattern);
int pm_ag_drv_pma50_pma_top_rx_match_pattern5_get(uint8_t instance, uint32_t *pattern);

/**********************************************************************************************************************
 * pattern:
 * 		32b of the long Match pattern for packet priority and VIQ identification.
 * 		If the RX_MATCH_ENABLE enables this RX_MATCH for a port, the 64b MATCH_PATTERN & MATCH_MASK are applied at the
 * 		offset determined by the RX_MATCH_OFFSET.
 * 		The pattern can only be applied to 64b on the first 512b on a packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_pattern6_0_set(uint8_t instance, uint32_t pattern);
int pm_ag_drv_pma50_pma_top_rx_match_pattern6_0_get(uint8_t instance, uint32_t *pattern);

/**********************************************************************************************************************
 * pattern:
 * 		32b of the long Match pattern for packet priority and VIQ identification.
 * 		If the RX_MATCH_ENABLE enables this RX_MATCH for a port, the 64b MATCH_PATTERN & MATCH_MASK are applied at the
 * 		offset determined by the RX_MATCH_OFFSET.
 * 		The pattern can only be applied to 64b on the first 512b on a packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_pattern6_1_set(uint8_t instance, uint32_t pattern);
int pm_ag_drv_pma50_pma_top_rx_match_pattern6_1_get(uint8_t instance, uint32_t *pattern);

/**********************************************************************************************************************
 * pattern:
 * 		32b of the long Match pattern for packet priority and VIQ identification.
 * 		If the RX_MATCH_ENABLE enables this RX_MATCH for a port, the 64b MATCH_PATTERN & MATCH_MASK are applied at the
 * 		offset determined by the RX_MATCH_OFFSET.
 * 		The pattern can only be applied to 64b on the first 512b on a packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_pattern7_0_set(uint8_t instance, uint32_t pattern);
int pm_ag_drv_pma50_pma_top_rx_match_pattern7_0_get(uint8_t instance, uint32_t *pattern);

/**********************************************************************************************************************
 * pattern:
 * 		32b of the long Match pattern for packet priority and VIQ identification.
 * 		If the RX_MATCH_ENABLE enables this RX_MATCH for a port, the 64b MATCH_PATTERN & MATCH_MASK are applied at the
 * 		offset determined by the RX_MATCH_OFFSET.
 * 		The pattern can only be applied to 64b on the first 512b on a packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_pattern7_1_set(uint8_t instance, uint32_t pattern);
int pm_ag_drv_pma50_pma_top_rx_match_pattern7_1_get(uint8_t instance, uint32_t *pattern);

/**********************************************************************************************************************
 * mask:
 * 		Mask applied to the match pattern.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_mask0_set(uint8_t instance, uint32_t mask);
int pm_ag_drv_pma50_pma_top_rx_match_mask0_get(uint8_t instance, uint32_t *mask);

/**********************************************************************************************************************
 * mask:
 * 		Mask applied to the match pattern.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_mask1_set(uint8_t instance, uint32_t mask);
int pm_ag_drv_pma50_pma_top_rx_match_mask1_get(uint8_t instance, uint32_t *mask);

/**********************************************************************************************************************
 * mask:
 * 		Mask applied to the match pattern.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_mask2_set(uint8_t instance, uint32_t mask);
int pm_ag_drv_pma50_pma_top_rx_match_mask2_get(uint8_t instance, uint32_t *mask);

/**********************************************************************************************************************
 * mask:
 * 		Mask applied to the match pattern.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_mask3_set(uint8_t instance, uint32_t mask);
int pm_ag_drv_pma50_pma_top_rx_match_mask3_get(uint8_t instance, uint32_t *mask);

/**********************************************************************************************************************
 * mask:
 * 		Mask applied to the match pattern.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_mask4_set(uint8_t instance, uint32_t mask);
int pm_ag_drv_pma50_pma_top_rx_match_mask4_get(uint8_t instance, uint32_t *mask);

/**********************************************************************************************************************
 * mask:
 * 		Mask applied to the match pattern.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_mask5_set(uint8_t instance, uint32_t mask);
int pm_ag_drv_pma50_pma_top_rx_match_mask5_get(uint8_t instance, uint32_t *mask);

/**********************************************************************************************************************
 * mask:
 * 		Mask applied to the match pattern.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_mask6_0_set(uint8_t instance, uint32_t mask);
int pm_ag_drv_pma50_pma_top_rx_match_mask6_0_get(uint8_t instance, uint32_t *mask);

/**********************************************************************************************************************
 * mask:
 * 		Mask applied to the match pattern.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_mask6_1_set(uint8_t instance, uint32_t mask);
int pm_ag_drv_pma50_pma_top_rx_match_mask6_1_get(uint8_t instance, uint32_t *mask);

/**********************************************************************************************************************
 * mask:
 * 		Mask applied to the match pattern.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_mask7_0_set(uint8_t instance, uint32_t mask);
int pm_ag_drv_pma50_pma_top_rx_match_mask7_0_get(uint8_t instance, uint32_t *mask);

/**********************************************************************************************************************
 * mask:
 * 		Mask applied to the match pattern.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_mask7_1_set(uint8_t instance, uint32_t mask);
int pm_ag_drv_pma50_pma_top_rx_match_mask7_1_get(uint8_t instance, uint32_t *mask);

/**********************************************************************************************************************
 * offset:
 * 		Byte offset for the match pattern.
 * 		The offset has a granularity of 1B, and covers the first 512b of the packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_offset0_set(uint8_t instance, uint8_t offset);
int pm_ag_drv_pma50_pma_top_rx_match_offset0_get(uint8_t instance, uint8_t *offset);

/**********************************************************************************************************************
 * offset:
 * 		Byte offset for the match pattern.
 * 		The offset has a granularity of 1B, and covers the first 512b of the packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_offset1_set(uint8_t instance, uint8_t offset);
int pm_ag_drv_pma50_pma_top_rx_match_offset1_get(uint8_t instance, uint8_t *offset);

/**********************************************************************************************************************
 * offset:
 * 		Byte offset for the match pattern.
 * 		The offset has a granularity of 1B, and covers the first 512b of the packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_offset2_set(uint8_t instance, uint8_t offset);
int pm_ag_drv_pma50_pma_top_rx_match_offset2_get(uint8_t instance, uint8_t *offset);

/**********************************************************************************************************************
 * offset:
 * 		Byte offset for the match pattern.
 * 		The offset has a granularity of 1B, and covers the first 512b of the packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_offset3_set(uint8_t instance, uint8_t offset);
int pm_ag_drv_pma50_pma_top_rx_match_offset3_get(uint8_t instance, uint8_t *offset);

/**********************************************************************************************************************
 * offset:
 * 		Byte offset for the match pattern.
 * 		The offset has a granularity of 1B, and covers the first 512b of the packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_offset4_set(uint8_t instance, uint8_t offset);
int pm_ag_drv_pma50_pma_top_rx_match_offset4_get(uint8_t instance, uint8_t *offset);

/**********************************************************************************************************************
 * offset:
 * 		Byte offset for the match pattern.
 * 		The offset has a granularity of 1B, and covers the first 512b of the packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_offset5_set(uint8_t instance, uint8_t offset);
int pm_ag_drv_pma50_pma_top_rx_match_offset5_get(uint8_t instance, uint8_t *offset);

/**********************************************************************************************************************
 * offset:
 * 		Byte offset for the 64b match pattern.
 * 		The offset has a granularity of 1B, and covers the first 512b of the packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_offset6_set(uint8_t instance, uint8_t offset);
int pm_ag_drv_pma50_pma_top_rx_match_offset6_get(uint8_t instance, uint8_t *offset);

/**********************************************************************************************************************
 * offset:
 * 		Byte offset for the 64b match pattern.
 * 		The offset has a granularity of 1B, and covers the first 512b of the packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_match_offset7_set(uint8_t instance, uint8_t offset);
int pm_ag_drv_pma50_pma_top_rx_match_offset7_get(uint8_t instance, uint8_t *offset);

/**********************************************************************************************************************
 * enable_priority_match:
 * 		Bit i of ENABLE_PRIORITY_MATCH enables the match pattern i for packet priority identification.
 * 		If FC_RX_DISCARD_SEL is set, all the match patterns enabled by ENABLE_PRIORITY_MATCH are applied to the first
 * 		512b on a packet.
 * 		If all the enabled match patterns match, the PMA will forward the packet. If there is not a match, the packet
 * 		will be discarded inside PMA.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_priority_match_enable0_set(uint8_t instance, uint8_t enable_priority_match);
int pm_ag_drv_pma50_pma_top_rx_priority_match_enable0_get(uint8_t instance, uint8_t *enable_priority_match);

/**********************************************************************************************************************
 * enable_priority_match:
 * 		Bit i of ENABLE_PRIORITY_MATCH enables the match pattern i for packet priority identification.
 * 		If FC_RX_DISCARD_SEL is set, all the match patterns enabled by ENABLE_PRIORITY_MATCH are applied to the first
 * 		512b on a packet.
 * 		If all the enabled match patterns match, the PMA will forward the packet. If there is not a match, the packet
 * 		will be discarded inside PMA.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_priority_match_enable1_set(uint8_t instance, uint8_t enable_priority_match);
int pm_ag_drv_pma50_pma_top_rx_priority_match_enable1_get(uint8_t instance, uint8_t *enable_priority_match);

/**********************************************************************************************************************
 * enable_priority_match:
 * 		Bit i of ENABLE_PRIORITY_MATCH enables the match pattern i for packet priority identification.
 * 		If FC_RX_DISCARD_SEL is set, all the match patterns enabled by ENABLE_PRIORITY_MATCH are applied to the first
 * 		512b on a packet.
 * 		If all the enabled match patterns match, the PMA will forward the packet. If there is not a match, the packet
 * 		will be discarded inside PMA.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_priority_match_enable2_set(uint8_t instance, uint8_t enable_priority_match);
int pm_ag_drv_pma50_pma_top_rx_priority_match_enable2_get(uint8_t instance, uint8_t *enable_priority_match);

/**********************************************************************************************************************
 * enable_priority_match:
 * 		Bit i of ENABLE_PRIORITY_MATCH enables the match pattern i for packet priority identification.
 * 		If FC_RX_DISCARD_SEL is set, all the match patterns enabled by ENABLE_PRIORITY_MATCH are applied to the first
 * 		512b on a packet.
 * 		If all the enabled match patterns match, the PMA will forward the packet. If there is not a match, the packet
 * 		will be discarded inside PMA.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_priority_match_enable3_set(uint8_t instance, uint8_t enable_priority_match);
int pm_ag_drv_pma50_pma_top_rx_priority_match_enable3_get(uint8_t instance, uint8_t *enable_priority_match);

/**********************************************************************************************************************
 * enable_detect:
 * 		Only applicable for MODE_2PORTS and MODE_1PORT.
 * 		Each bit enables the match pattern i for VIQ detection.
 * 		Bit i of ENABLE_DETECT enables the match pattern i for VIQ packet identification.
 * 		All the match patterns enabled by ENABLE_PRIORITY_MATCH are applied to the first 512b on a packet.
 * 		If all the enabled match patterns match, the PMA will indicate VIQ packet by setting a flag on the packet
 * 		descriptor when it forwards the packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_detect_match_enable0_set(uint8_t instance, uint8_t enable_detect);
int pm_ag_drv_pma50_pma_top_rx_detect_match_enable0_get(uint8_t instance, uint8_t *enable_detect);

/**********************************************************************************************************************
 * enable_detect:
 * 		Only applicable for MODE_2PORTS and MODE_1PORT.
 * 		Each bit enables the match pattern i for VIQ detection.
 * 		Bit i of ENABLE_DETECT enables the match pattern i for VIQ packet identification.
 * 		All the match patterns enabled by ENABLE_PRIORITY_MATCH are applied to the first 512b on a packet.
 * 		If all the enabled match patterns match, the PMA will indicate VIQ packet by setting a flag on the packet
 * 		descriptor when it forwards the packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_detect_match_enable1_set(uint8_t instance, uint8_t enable_detect);
int pm_ag_drv_pma50_pma_top_rx_detect_match_enable1_get(uint8_t instance, uint8_t *enable_detect);

/**********************************************************************************************************************
 * enable_detect:
 * 		Only applicable for MODE_2PORTS and MODE_1PORT.
 * 		Each bit enables the match pattern i for VIQ detection.
 * 		Bit i of ENABLE_DETECT enables the match pattern i for VIQ packet identification.
 * 		All the match patterns enabled by ENABLE_PRIORITY_MATCH are applied to the first 512b on a packet.
 * 		If all the enabled match patterns match, the PMA will indicate VIQ packet by setting a flag on the packet
 * 		descriptor when it forwards the packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_detect_match_enable2_set(uint8_t instance, uint8_t enable_detect);
int pm_ag_drv_pma50_pma_top_rx_detect_match_enable2_get(uint8_t instance, uint8_t *enable_detect);

/**********************************************************************************************************************
 * enable_detect:
 * 		Only applicable for MODE_2PORTS and MODE_1PORT.
 * 		Each bit enables the match pattern i for VIQ detection.
 * 		Bit i of ENABLE_DETECT enables the match pattern i for VIQ packet identification.
 * 		All the match patterns enabled by ENABLE_PRIORITY_MATCH are applied to the first 512b on a packet.
 * 		If all the enabled match patterns match, the PMA will indicate VIQ packet by setting a flag on the packet
 * 		descriptor when it forwards the packet.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_detect_match_enable3_set(uint8_t instance, uint8_t enable_detect);
int pm_ag_drv_pma50_pma_top_rx_detect_match_enable3_get(uint8_t instance, uint8_t *enable_detect);

/**********************************************************************************************************************
 * set_credits:
 * 		Allows directly writing a credit value on the PMA TX TDM interface.
 * 		PMA has a internal credit counter that gets incremented every time PM sends a port_to_ep_cell_req, and
 * 		decremented every time the PMA sends TX data. This register allows to overwrite the value of the internal PMA
 * 		counter. This is intended for debug.
 * 		Note that the credits are not reset to zero by the TX_ENABLE, a manual write is needed.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_tx_if_ctrl0_set(uint8_t instance, uint16_t set_credits);
int pm_ag_drv_pma50_pma_top_tx_if_ctrl0_get(uint8_t instance, uint16_t *set_credits);

/**********************************************************************************************************************
 * set_credits:
 * 		Allows directly writing a credit value on the PMA TX TDM interface.
 * 		PMA has a internal credit counter that gets incremented every time PM sends a port_to_ep_cell_req, and
 * 		decremented every time the PMA sends TX data. This register allows to overwrite the value of the internal PMA
 * 		counter. This is intended for debug.
 * 		Note that the credits are not reset to zero by the TX_ENABLE, a manual write is needed.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_tx_if_ctrl1_set(uint8_t instance, uint16_t set_credits);
int pm_ag_drv_pma50_pma_top_tx_if_ctrl1_get(uint8_t instance, uint16_t *set_credits);

/**********************************************************************************************************************
 * set_credits:
 * 		Allows directly writing a credit value on the PMA TX TDM interface.
 * 		PMA has a internal credit counter that gets incremented every time PM sends a port_to_ep_cell_req, and
 * 		decremented every time the PMA sends TX data. This register allows to overwrite the value of the internal PMA
 * 		counter. This is intended for debug.
 * 		Note that the credits are not reset to zero by the TX_ENABLE, a manual write is needed.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_tx_if_ctrl2_set(uint8_t instance, uint16_t set_credits);
int pm_ag_drv_pma50_pma_top_tx_if_ctrl2_get(uint8_t instance, uint16_t *set_credits);

/**********************************************************************************************************************
 * set_credits:
 * 		Allows directly writing a credit value on the PMA TX TDM interface.
 * 		PMA has a internal credit counter that gets incremented every time PM sends a port_to_ep_cell_req, and
 * 		decremented every time the PMA sends TX data. This register allows to overwrite the value of the internal PMA
 * 		counter. This is intended for debug.
 * 		Note that the credits are not reset to zero by the TX_ENABLE, a manual write is needed.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_tx_if_ctrl3_set(uint8_t instance, uint16_t set_credits);
int pm_ag_drv_pma50_pma_top_tx_if_ctrl3_get(uint8_t instance, uint16_t *set_credits);

/**********************************************************************************************************************
 * fifo_fill_lvl:
 * 		Fill level for the FIFO in 32B units.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_tx_fifo_fill_lvl0_get(uint8_t instance, uint16_t *fifo_fill_lvl);

/**********************************************************************************************************************
 * fifo_fill_lvl:
 * 		Fill level for the FIFO in 32B units.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_tx_fifo_fill_lvl1_get(uint8_t instance, uint16_t *fifo_fill_lvl);

/**********************************************************************************************************************
 * fifo_fill_lvl:
 * 		Fill level for the FIFO in 32B units.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_tx_fifo_fill_lvl2_get(uint8_t instance, uint16_t *fifo_fill_lvl);

/**********************************************************************************************************************
 * fifo_fill_lvl:
 * 		Fill level for the FIFO in 32B units.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_tx_fifo_fill_lvl3_get(uint8_t instance, uint16_t *fifo_fill_lvl);

/**********************************************************************************************************************
 * fifo_fill_lvl:
 * 		Fill level for the FIFO in 32B units.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_fifo_fill_lvl0_get(uint8_t instance, uint16_t *fifo_fill_lvl);

/**********************************************************************************************************************
 * fifo_fill_lvl:
 * 		Fill level for the FIFO in 32B units.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_fifo_fill_lvl1_get(uint8_t instance, uint16_t *fifo_fill_lvl);

/**********************************************************************************************************************
 * fifo_fill_lvl:
 * 		Fill level for the FIFO in 32B units.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_fifo_fill_lvl2_get(uint8_t instance, uint16_t *fifo_fill_lvl);

/**********************************************************************************************************************
 * fifo_fill_lvl:
 * 		Fill level for the FIFO in 32B units.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pma_top_rx_fifo_fill_lvl3_get(uint8_t instance, uint16_t *fifo_fill_lvl);

#endif
