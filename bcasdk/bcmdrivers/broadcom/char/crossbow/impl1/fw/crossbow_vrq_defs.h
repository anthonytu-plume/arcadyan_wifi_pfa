/*
  <:copyright-BRCM:2025:DUAL/GPL:standard

  Copyright (c) 2025 Broadcom 
  All Rights Reserved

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

/*
*******************************************************************************
* File Name  : crossbow_vrq_defs.h
*
* Description: The VRQ and DCP contract shared by CM7 firmware, the host
*              driver, and consumers outside this driver.
*
*              Split out of crossbow_fw.h so that a consumer needs only this,
*              crossbow_vrq.h and crossbow_score_record.h.  Including
*              crossbow_fw.h instead would drag in the whole DTCM and WQ layout
*              along with the classifier, SGDMA, DHD and SPC headers -- none of
*              which is anyone else's business.
*
*              What stays in crossbow_fw.h: the DTCM structures firmware and the
*              host use to talk to each other (crossbow_dtcm_vrq_t and friends).
*              Those are the implementation of this contract, not the contract.
*
*******************************************************************************
*/

#ifndef __CROSSBOW_VRQ_DEFS_H__
#define __CROSSBOW_VRQ_DEFS_H__

#include "crossbow_score_record.h"

/* Also defined in crossbow_wq.h (sizes the per-packet VRQ descriptor block);
 * identical value, either include order works. */
#ifndef CROSSBOW_VRQ_MAX
#define CROSSBOW_VRQ_MAX          16
#endif
#define CROSSBOW_VRQ_MAX_REC_SIZE 512

/* Which SCORE object this profile serves; BNL/SDR are single-source, QSTAT has
 * multiple producers so this only answers "is QSTAT wanted for this flow". */
#define CROSSBOW_DCP_TYPE_SCORE  0
#define CROSSBOW_DCP_TYPE_QSTAT  1
#define CROSSBOW_DCP_TYPE_BNL    2

/* vrq_type is a VRQ property (sizes its DTCM footprint at create time), not a
 * DCP one; firmware reads it from crossbow_dtcm_vrq_state_t.flags. */
#define CROSSBOW_VRQ_TYPE_WQ  0 /* deferred: DMA rides the packet's PFR forward request */
#define CROSSBOW_VRQ_TYPE_GP  1 /* immediate: firmware issues the request and waits */

/* Host word-copy loops size themselves off sizeof(this struct); keep it a
 * multiple of 4 bytes. */
struct crossbow_dcp_config {
    uint8_t dcp_id;
    uint8_t target_vrq_id;
    uint16_t match_flags;
    uint32_t collect_mask;
    /* SDR only: byte ranges to lift from the packet header (0 length = unused);
     * clamped against report_size at create time, not re-checked on the datapath. */
    uint8_t region_offset[CROSSBOW_SCORE_REGION_MAX];
    uint8_t region_length[CROSSBOW_SCORE_REGION_MAX];
    /* Total record bytes this profile produces; <= the target VRQ's rec_size. */
    uint8_t report_size;
    uint8_t dcp_type; /* CROSSBOW_DCP_TYPE_* */
};

#define CROSSBOW_MAX_DCP 16
/* Backed by crossbow_wq_natc_t (crossbow_wq.h), a real HW-populated field. */
#define DCP_MATCH_FLOW_HIT  (1 << 2)

#define COLLECT_TIMESTAMP   (1 << 0)
#define COLLECT_PKT_LEN     (1 << 1)
#define COLLECT_PKT_HDR     (1 << 3)
/* SCORE's 16-bit stream key, from the NATC telemetry context; every record
 * layout leads with it since it's how the host attributes a record. */
#define COLLECT_STREAM_KEY  (1 << 4)

/* Whole-record layouts (fw/crossbow_score_record.h): positional, parsed by
 * offset -- a profile selects exactly one, and the field bits above don't apply. */
#define COLLECT_BNL         (1 << 5)  /* crossbow_score_bnl_record_t, 32 bytes */
#define COLLECT_SDR         (1 << 6)  /* header + regions + tcp_fields + tos/ttl */
#define COLLECT_SDR_TCP     (1 << 7)  /* SDR: append crossbow_score_report_tcp_fields_t */
#define COLLECT_SDR_TOS_TTL (1 << 8)  /* SDR: append tos and ttl */

#define COLLECT_RECORD_MASK (COLLECT_BNL | COLLECT_SDR)

/* Bytes of packet header copied for COLLECT_PKT_HDR; a request, not a
 * requirement -- a short record truncates this rather than fields ahead of it. */
#define COLLECT_PKT_HDR_LENGTH  64


#endif /* __CROSSBOW_VRQ_DEFS_H__ */
