/*
  <:copyright-BRCM:2026:DUAL/GPL:standard

  Copyright (c) 2026 Broadcom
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
* File Name  : crossbow_fhq.h
*
* Description: TDMA Flow History Queue (FHQ) consumer interface.
*
*              TDMA writes one record per scheduled packet whose NATC
*              telemetry_flow_id (TFLOW_ID) is non-zero.  Self-contained, so a
*              consumer outside this driver includes it alone.
*
*******************************************************************************
*/

#ifndef __CROSSBOW_FHQ_H__
#define __CROSSBOW_FHQ_H__

#include <linux/types.h>

/* Timestamps are 16-bit 100 us PTM ticks; subtract in that width. */
typedef union {
    struct {
        uint16_t flow_id;       /* TFLOW_ID: the flow's SCORE stream key */
        uint16_t ts_arrival;
        uint16_t ts_enqueue;
        uint16_t ts_departure;
    };
    uint64_t u64;
} crossbow_fhq_record_t;

/* Called once per record by crossbow_fhq_read_inplace().  Returning non-zero
 * stops the walk after the record it was passed, which counts as consumed. */
typedef int (*crossbow_fhq_rec_fn)(const crossbow_fhq_record_t *rec, void *ctx);

/* Called from the FHQ ISR, with the FHQ interrupt masked.  Wake a queue and
 * return; crossbow_fhq_read_inplace() re-arms on the drain that empties the ring. */
typedef void (*crossbow_fhq_notify_fn)(void *ctx);

/* One consumer.  Register discards records already in the ring; unregister
 * returns once no ISR can still be running fn, so ctx and fn may then go. */
int crossbow_fhq_notify_register(crossbow_fhq_notify_fn fn, void *ctx);
int crossbow_fhq_notify_unregister(void);

/* Reads up to max_records and returns the number consumed.  Fewer than
 * max_records, unless fn stopped the walk, means the ring was found empty and
 * the interrupt unmasked. */
int crossbow_fhq_read_inplace(int max_records, crossbow_fhq_rec_fn fn, void *ctx);

#endif /* __CROSSBOW_FHQ_H__ */
