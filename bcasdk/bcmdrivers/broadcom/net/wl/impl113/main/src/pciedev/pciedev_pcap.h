/*
 * PCIEDEV PCAP function and macro definitions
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
 * $Id: pciedev_pcap.h $
 */

#ifndef _pciedev_pcap_h_
#define _pciedev_pcap_h_

#include <typedefs.h>
#include <osl.h>
#include <pciedev_txflow.h>
#include <pciedev_priv.h>

extern const char BCMATTACHDATA(rstr_pcap_enable)[];

uint16 pciedev_handle_h2d_pcap_submit(struct dngl_bus *pciedev, void *p, uint16 pktlen,
	msgring_t *pcap_submit_ring);
void pciedev_process_pcap_d11pkt_request(struct dngl_bus *pciedev, void *p);
void pciedev_send_pcap_d11pkt_response(struct dngl_bus *pciedev, uint32 host_pktid,
                                              int16 status);
uint16 pciedev_pcap_ring_info(void *pciedev_hdl);
int pciedev_pcap_push_config(void *pciedev_hdl, uint32 pcap_config);

#define pciedev_pcap_txcomplete(pciedev, host_pktid, noise) \
		pciedev_pcap_complete((pciedev), (host_pktid), CMN_MSG_HDR_FLAG_TX, (noise))
#define pciedev_pcap_flush_pktid(pciedev, host_pktid) \
		pciedev_pcap_complete((pciedev), (host_pktid), CMN_MSG_HDR_FLAG_FLUSH, 0)
#define pciedev_pcap_rx_lcl_complete(pciedev, host_pktid, noise) \
		pciedev_pcap_complete((pciedev), (host_pktid), CMN_MSG_HDR_FLAG_RX, (noise))
int pciedev_pcap_rxcomplete(struct dngl_bus *pciedev, uint32 host_pktid, bool final, bool test,
	bool flush, int8 noise);
int pciedev_pcap_complete(struct dngl_bus *pciedev, uint32 host_pktid, uint8 flags, int8 noise);

int BCMATTACHFN(pciedev_setup_pcap)(struct dngl_bus *pciedev);
void BCMATTACHFN(pciedev_cleanup_pcap_rings)(struct dngl_bus *pciedev);
void pciedev_pcap_resume_submit_ring(struct dngl_bus *pciedev);
bool pciedev_pcap_process_submit_ring(struct dngl_bus *pciedev);

#endif /* _pciedev_pcap_h_ */
