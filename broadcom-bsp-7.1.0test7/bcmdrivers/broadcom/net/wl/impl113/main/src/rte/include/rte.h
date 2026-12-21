/*
 * HND RTE misc interfaces.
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
 * $Id: rte.h 877842 2026-08-24 10:32:23Z $
 */

#ifndef _rte_h_
#define _rte_h_

#include <typedefs.h>
#include <siutils.h>
#include <osl_ext.h>
#ifdef BCMPCIEDEV
#include <bcmpcie.h>
#include <bcmmsgbuf.h>
#endif /* BCMPCIEDEV */
#include <hnd_debug.h>

#define WATCHDOG_DISABLE	0

extern uint32 c0counts_per_us;
extern uint32 c0counts_per_ms;

/* ========================== system ========================== */
si_t *hnd_init(void);
/* Each CPU/Arch must implement this interface - idle loop */
void hnd_idle(si_t *sih);
void hnd_sys_enab(si_t *sih);
void hnd_set_stack_size(uint stksz);
#if (defined(__ARM_ARCH_7A__) || defined(__ARM_ARCH_8A__)) && defined(RTE_CACHED) && \
	!defined(BCM_BOOTLOADER)
extern void ca7_execute_protect_on(si_t *sih);
extern void ca7_disable_rodata_protection(si_t *sih);
#else
static inline void ca7_execute_protect_on(si_t *sih) { return; }
#endif /* (__ARM_ARCH_7A__ || __ARM_ARCH_8A__) && RTE_CACHED && !BCM_BOOTLOADER */

/* ======================= debug ===================== */
void BCMATTACHFN(hnd_debug_info_net_dev_set)(uint32 net_dev);
void BCMATTACHFN(hnd_debug_info_bus_dev_set)(uint32 bus_dev);

/* ============================ misc =========================== */
extern int hnd_register_trapnotify_callback(void *cb, void *arg);

/* ============================ thread =========================== */
osl_ext_status_t hnd_thread_create(char* name, void *stack, unsigned int stack_size,
	osl_ext_task_priority_t priority, osl_ext_task_entry func, osl_ext_task_arg_t arg,
	osl_ext_task_t *task);
void hnd_thread_run_scheduler(void);
void hnd_thread_default_implementation(osl_ext_task_arg_t arg);
void hnd_thread_initialize(void);

osl_ext_status_t hnd_thread_set_scheduler(osl_ext_task_t *thread, void *scheduler);
void* hnd_thread_get_scheduler(osl_ext_task_t *thread);
osl_ext_task_t* hnd_thread_find_by_name(const char *name);

osl_ext_status_t hnd_thread_watchdog_init(osl_ext_task_t *thread, time_ms_t interval,
	time_ms_t timeout);
osl_ext_status_t hnd_thread_watchdog_start(osl_ext_task_t *thread, time_ms_t interval,
	time_ms_t timeout);
osl_ext_status_t hnd_thread_watchdog_feed(osl_ext_task_t *thread, time_ms_t timeout);
void hnd_thread_watchdog_enable(bool enable);

void hnd_thread_check_os_stack(void);
#ifdef MMU_STACK_PROT
uint32 hnd_thread_update_stacks(void);
#endif /* MMU_STACK_PROT */

#if defined(BCM_HMO_EVENT)
/* HMO_EVENT_RING_SIZE and HMO_EVENT_RING_DEPTH are defined in bcmmsgbuf.h */
#define HMO_EVENT_MAX_SIZE		4096
#define HMO_EVENT_DROP_THOLD		64
#define HMO_EVENT_PCI64ADDR_HIGH	0x80000000	/* PCI64ADDR_HIGH */
/* Assume that the ring depth is a power of 2 */
#define HMO_EVENT_RING_MASK	(HMO_EVENT_RING_DEPTH - 1)

typedef struct hnd_hmo_event {
	bool hmo_event_up;
	void *pciedev;
	uint32 rdidx;
	uint32 wridx;
	uint32 da_base_l;
	uint32 da_base_h;
	uint16 ring_size;
	uint16 ring_depth;
	haddr64_t ring_buf;
	uint32 xfer_success;		/* Number of successful d2h xfer */
	uint32 xfer_fail;		/* Number of d2h xfer failures */
	uint32 drop_cnt;		/* Number of dropped pkts due to low resourcce */
	uint32 msg_type_rx_pyld_cnt;	/* Number of rx pyld pkts */
	uint16 overlength_cnt;		/* Number of overlength events (len > RING_SIZE) */
	uint16 tot_xfer_len;		/* The total number of bytes to the host ring */
	uint16 tot_len128_cnt;		/* Number of < 128 bytes to the host ring */
	uint16 tot_len256_cnt;		/* Number of 128~256 bytes to the host ring */
	uint16 tot_len512_cnt;		/* Number of 256~512 bytes to the host ring */
	uint16 tot_len1024_cnt;		/* Number of 512~1024 bytes to the host ring */
	uint16 tot_len2048_cnt;		/* Number of 1024~2048 bytes to the host ring */
	uint16 tot_len4096_cnt;		/* Number of 2048~4096 bytes to the host ring */
	uint16 tot_lenBT4096_cnt;	/* Number of >4096 bytes to the host ring */
#if defined(HMO_EVENT_DOORBELL)
	uint32 doorbell_addr;
	uint32 timestamp;		/* timestamp with last successful transfer */
	bool ring_bell;			/* flag to ring the doorbell */
#endif
} hnd_hmo_event_t;

extern void hnd_cons_hmoevent_dump(void *arg, int argc, char *argv[]);
extern int hnd_hmo_event_xfer(osl_t *osh, void *p, uint32 event_type);
extern int hnd_hmo_event_init(osl_t *osh);
int hmo_event_link_pcie_ipc(void *pciedev, pcie_ipc_t *pcie_ipc);
#endif /* BCM_HMO_EVENT */

uint32 hnd_get_reftime_ms(void);
void hnd_set_reftime_ms(uint32 ms);

#endif /* _rte_h_ */
