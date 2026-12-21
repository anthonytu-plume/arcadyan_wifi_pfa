/*
 * PCIEDEV iomsg data structures and macro definitions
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
 * $Id:$
 */

#ifndef _pciedev_ctrlflow_h_
#define _pciedev_ctrlflow_h_

#include <typedefs.h>
#include <osl.h>
#include <bcmmsgbuf.h>
#include <pciedev_rings.h>

#define HOST_DMA_BUF_POOL_EMPTY(pool)	((((pool)->ready) == NULL) ? TRUE : FALSE)

typedef struct host_dma_buf {
	struct host_dma_buf *next;
	haddr64_t  buf_addr;
	uint32 pktid;
	uint16	len;
	uint16	rsvd;
} host_dma_buf_t;

typedef struct host_dma_buf_pool {
	host_dma_buf_t	*free;
	host_dma_buf_t	*ready;
	uint16		max;
	uint16		ready_cnt;
	host_dma_buf_t	pool_array[0];
} host_dma_buf_pool_t;

/* **** msgring data strcture definition **** */
#define LCL_BUFPOOL_AVAILABLE(ring)	((ring)->buf_pool->availcnt)
#define INUSEPOOL(ring)			((ring)->buf_pool->inuse_pool)

/** Node to store lcl (local) buffer pkt next/orev pointers */
typedef struct	lcl_buf {
	struct  lcl_buf *nxt;
	struct  lcl_buf *prv;
	void	*p;
} lcl_buf_t;

/** Current lcl (local) buffer that is in use */
typedef struct inuse_lcl_buf {
	void *p;
	uint8 max_items;  /**< one lcl buffer may contain multiple messages from the host */
	uint8 used_items; /**< number of host messages already parsed by firmware */
} inuse_lcl_buf_t;

/** inuse lcl (local) buf pool */
typedef struct inuse_lclbuf_pool {
	uint16 depth;
	uint16 w_ptr;
	uint16 r_ptr;
	uint8 inited;
	inuse_lcl_buf_t	buf[0];
} inuse_lclbuf_pool_t;

/** Pool of lcl (local) bufs */
typedef struct lcl_buf_pool {
	uint8		buf_cnt;
	uint8		item_cnt;
	uint8		availcnt;
	uint8		rsvd;
	lcl_buf_t	*head;
	lcl_buf_t	*tail;
	lcl_buf_t	*free;
	uint32		pend_item_cnt;
	/** inuse_pool: local buffers set up to receive rx buf post messages from host */
	inuse_lclbuf_pool_t *inuse_pool;
	lcl_buf_t	buf[0];
} lcl_buf_pool_t;

/* Queue to store resp to ctrl msg */
typedef struct pciedev_ctrl_resp_q {
	uint8	w_indx;
	uint8	r_indx;
	uint8	depth;
	uint8	status;
	uint8	num_flow_ring_delete_resp_pend;
	uint8	num_flow_ring_flush_resp_pend;
	uint8	ctrl_resp_q_full;	/* Cnt: ring_cmplt_q is full */
	uint8	ring_space_lack_cnt;	/* Cnt: no space in host ring */
	uint8	dma_problem_cnt;	/* Cnt: problem w. DMA */
	uint8	scheduled_empty;	/* Cnt: scheduled when the queue is empty */
	ctrl_completion_item_t  *response;
} pciedev_ctrl_resp_q_t;

/* Handlings and operations of msgbuf ring
 */
extern char *pciedev_ring_name(msgring_t *ring);

/** Common rings setup/cleanup (also used for support info/debug rings) */
extern int  BCMATTACHFN(pciedev_setup_common_rings)(struct dngl_bus *pciedev);
extern void BCMATTACHFN(pciedev_cleanup_common_rings)(struct dngl_bus *pciedev);
/** Helpers to setup/cleanup lcl_buf_pools for msgbuf (common and info rings) */
extern int BCMATTACHFN(pciedev_setup_msgbuf_lpool)(struct dngl_bus *pciedev,
	msgring_t *ring, uint16 ringid, uint8 bufcnt, uint8 item_cnt,
	uint16 fetch_limit, bool inusepool);
extern void pciedev_cleanup_msgbuf_lpool(struct dngl_bus *pciedev, msgring_t *ring);
/* Link bus layer msgbuf_ring to the PCIE IPC host side shared regions */
extern int pciedev_msgbuf_link_pcie_ipc(struct dngl_bus *pciedev, msgring_t *ring);
extern int pciedev_process_d2h_wlevent(struct dngl_bus *pciedev, void *p);
extern uint8 pciedev_dump_lclbuf_pool(msgring_t *ring);
#ifdef PCIEDEV_DBG_LOCAL_POOL
extern void pciedev_check_free_p(msgring_t *ring, lcl_buf_t *free, void *p,
	const char *caller);
#endif
extern void* pciedev_lclpool_alloc_lclbuf(msgring_t *ring);
extern void pciedev_lclpool_free_lclbuf(msgring_t * ring, void *p);

extern uint32 pciedev_get_ring_space(struct dngl_bus *pciedev, msgring_t *ring, uint16 msglen);
extern uint8 pciedev_bme_xmit_msgbuf_packet(struct dngl_bus *pciedev, void *p,
	uint8 msgtype, uint16  msglen, msgring_t *ring);
extern bool pciedev_read_ctrl_submit_host_buffer(struct dngl_bus *pciedev);
extern void pciedev_ring_update_readptr(struct dngl_bus *pciedev, msgring_t *ring,
	uint16 bytes_read);
extern void pciedev_ring_bme_update_readptr(struct dngl_bus *pciedev, msgring_t *ring,
	uint16 bytes_read);
extern void pciedev_ring_update_writeptr(msgring_t *ring, uint16 bytes_written);
extern void pciedev_ring_bme_update_writeptr(struct dngl_bus *pciedev,
	msgring_t *ring, uint16 bytes_written);
extern void pciedev_ring_d2h_doorbell_ringer(struct dngl_bus *pciedev, msgring_t *ring);

extern void pciedev_send_ioctl_completion(struct dngl_bus *pciedev);
extern void pciedev_process_ioctl_done(struct dngl_bus *pciedev);
extern bool pciedev_sched_ctrl_resp_process_worklet_fn(void *cbdata);
extern bool pciedev_sched_msgbuf_intr_process_worklet_fn(void *cbdata);

extern void *pciedev_get_msgbuf_host_addr(struct dngl_bus *pciedev, msgring_cmn_t *ring,
	uint16 *available_len, uint16 max_len, uint16 availcnt);

extern int BCMATTACHFN(pciedev_setup_host_dma_buf_pool)(struct dngl_bus *pciedev);
extern void BCMATTACHFN(pciedev_cleanup_host_dma_buf_pool)(struct dngl_bus *pciedev);

extern pciedev_ctrl_resp_q_t *
BCMATTACHFN(pciedev_setup_ctrl_resp_q)(struct dngl_bus *pciedev, uint8 item_cnt);

/* Dynamic ring creation - common handlers for all D2H/H2D dynamic rings */
extern int pciedev_process_d2h_ring_create(struct dngl_bus *pciedev, d2h_ring_create_req_t *req,
	msgring_t *msgbuf);
extern int pciedev_process_h2d_ring_create(struct dngl_bus *pciedev, h2d_ring_create_req_t *req,
	msgring_t *h2d_ring);
extern void pciedev_process_d2h_ring_create_request(struct dngl_bus *pciedev, void *p);
extern void pciedev_process_h2d_ring_create_request(struct dngl_bus *pciedev, void *p);

#endif /* _pciedev_ctrlflow_h_ */
