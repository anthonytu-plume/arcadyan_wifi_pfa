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
* File Name  : crossbow_score_record.h
*
* Description: On-the-wire layout of the telemetry records CM7 firmware writes
*              into a VRQ for the SCORE framework.
*
*              These mirror the Runner definitions in rdp/firmware/score/fw/
*              score.xml field for field, so the two platforms produce the same
*              record and a decoder written for one reads the other.
*
*              One difference that cannot be mirrored: Runner rings hold their
*              records big-endian and the host reads them through swapping
*              accessors.  A VRQ record is written by CM7 with native stores
*              into coherent memory and read back natively, so the host side
*              must not reuse Runner's unpacking.
*
*              Shared by firmware and the host SCORE backend, which is what
*              keeps the producer and the consumer from drifting.
*
*******************************************************************************
*/

#ifndef __CROSSBOW_SCORE_RECORD_H__
#define __CROSSBOW_SCORE_RECORD_H__

/* Redefined here rather than included from crossbow_util.h, so an external
 * consumer doesn't pull in the CM7 CMSIS headers; same definition either way. */
#ifndef __PACKED__
#define __PACKED__ __attribute__ ((__packed__))
#endif

/* SCORE_REPORT_HEADER: 12 bytes, leads every record. data1/2/3_length record
 * how many bytes of each region are actually present, for a truncated record. */
typedef struct {
    uint16_t stream_key;
    uint16_t length;        /* packet length */
    uint32_t timestamp;
    uint8_t  data1_length;
    uint8_t  data2_length;
    uint8_t  data3_length;
    uint8_t  status;
} __PACKED__ crossbow_score_report_header_t;

/* status bits */
#define CROSSBOW_SCORE_STATUS_PARSING_ERROR      (1 << 0)
#define CROSSBOW_SCORE_STATUS_IP_CHECKSUM_ERROR  (1 << 1)
#define CROSSBOW_SCORE_STATUS_REPORTS_DROPPED    (1 << 2)

/* BNL_DATA_ENTRY: 20 bytes. Flags are masks, not a bitfield, so their bit
 * position doesn't depend on compiler bitfield ordering. */
#define CROSSBOW_SCORE_BNL_UDP_SPIN_BIT     (1 << 0)
#define CROSSBOW_SCORE_BNL_TCP_PURE_ACK     (1 << 1)
#define CROSSBOW_SCORE_BNL_PROTOCOL_IS_TCP  (1 << 2)

typedef struct {
    uint32_t flags;
    uint32_t tcp_seq;
    uint32_t tcp_ack;
    uint32_t tcp_tsval;
    uint32_t tcp_tsecr;
} __PACKED__ crossbow_score_bnl_data_t;

/* 32 bytes, already a legal VRQ rec_size: a power of two and a multiple of 16. */
typedef struct {
    crossbow_score_report_header_t header;
    crossbow_score_bnl_data_t data;
} __PACKED__ crossbow_score_bnl_record_t;

/* SCORE_REPORT_TCP_FIELDS: 8 bytes. */
typedef struct {
    uint32_t sequence_number;
    uint16_t window;
    uint8_t  flags;         /* CROSSBOW_SCORE_TCP_FLAG_* */
    uint8_t  reserved;
} __PACKED__ crossbow_score_report_tcp_fields_t;

#define CROSSBOW_SCORE_TCP_FLAG_FIN  (1 << 0)
#define CROSSBOW_SCORE_TCP_FLAG_SYN  (1 << 1)
#define CROSSBOW_SCORE_TCP_FLAG_RST  (1 << 2)
#define CROSSBOW_SCORE_TCP_FLAG_PSH  (1 << 3)
#define CROSSBOW_SCORE_TCP_FLAG_ACK  (1 << 4)
#define CROSSBOW_SCORE_TCP_FLAG_URG  (1 << 5)
#define CROSSBOW_SCORE_TCP_FLAG_ECE  (1 << 6)
#define CROSSBOW_SCORE_TCP_FLAG_CWR  (1 << 7)

/* An SDR record: header, then the selected regions widest-first (so a dropped
 * tail keeps earlier offsets valid), then the optional tail:
 *
 *   header (12) | region1 | region2 | region3 | tcp_fields (8) | tos | ttl
 *
 * crossbow_dcp_create() caps a profile's regions to its target VRQ's rec_size. */
#define CROSSBOW_SCORE_REGION_MAX          3
#define CROSSBOW_SCORE_REGION_LENGTH_MAX   64
#define CROSSBOW_SCORE_REGION_OFFSET_MAX   106

#endif /* __CROSSBOW_SCORE_RECORD_H__ */
