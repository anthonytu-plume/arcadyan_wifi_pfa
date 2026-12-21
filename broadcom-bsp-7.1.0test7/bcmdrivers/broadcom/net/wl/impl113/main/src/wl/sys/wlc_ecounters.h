/*
 * Ecounters interface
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
 * $Id: wlc_ecounters.h 879349 2026-09-21 08:19:32Z $
 */

#ifndef __ECOUNTERS_H_
#define __ECOUNTERS_H_
#include <wlioctl.h>

typedef struct wlc_info wlc_info_t;

#define ECOUNTERS_ENAB(wlc)   ecounters_enabled(wlc)

#define ECOUNTERS_COMPACT_ENAB(wlc)    ecounters_compact_enabled(wlc)

#define ECOUNTER_ERROR WL_ERROR

#define ECOUNTER_INFORM(args)

#define ECOUNTERS_VERSION ECOUNTERS_VERSION_2

/* A top level module like WL_RTE can tell ecounters to
 * call its entry point instead of calling its clients directly.
 * If an entry point is not defined, or top level module is
 * not present in client, the registered function is called
 * directly.
 */
#define ECOUNTERS_TOP_LEVEL_SW_ENTITY_WL	0
#define ECOUNTERS_TOP_LEVEL_SW_ENTITY_BUS	1
#define ECOUNTERS_TOP_LEVEL_SW_ENTITY_MAX	2

#define ECOUNTERS_WILDCARD_SUB_REASON	0xFFFFFFFFu
#define ECOUNTERS_WILDCARD_REASON	0xFFFFu

#define EVENT_LOW_WATER_MARK  100

/* Ecounters work items mask */
#define ECOUNTERS_USER_JOB_OPTION_INVALID		0x0u
/* Run to completion or best effort work item */
#define ECOUNTERS_USER_JOB_OPTION_BE			0x1u
/* Fill in as much information as possible in one event log buffer and stop
 * processing work item.
 */
#define ECOUNTERS_USER_JOB_OPTION_ONE_SHOT		0x2u

#ifndef ECOUNTERS_WATCHDOG_INTERVAL
/* This also acts as a feature enab flag hence initialize to zero */
#define ECOUNTERS_WATCHDOG_INTERVAL	0
#endif /* ECOUNTERS_WATCHDOG_INTERVAL */

/* Initial value of cookie passed to client as a parameter */
#define ECOUNTERS_CLIENT_PARAM_COOKIE_INVALID	~0u

/* Max number of client entries or callback registrations supported */
#define ECOUNTERS_CLIENT_MAX	20

/* The user of ecounters framework could set bit 12 in
 * Ecounters_stats_type_req_t->flags field.
 * Setting bit 12 in the flag field means skip processing
 * of the container. Note that bits 12 - 15 of ecounters_stats_type_req_t->flag
 * are reserved for internal use.
 */
#define ECOUNTERS_JOB_CONTAINER_FILTER	(0x1u << 12u)

typedef int (*wlc_ecounters_stats_get)(uint16 stats_type, struct wlc_info *wlc,
		const ecounters_stats_types_report_req_t * req, struct bcm_xtlvbuf *xtlvbuf,
		uint32 *cookie, const bcm_xtlv_t* tlv, uint16 *attempted_write_len);
extern int wlc_ecounters_register_source(struct wlc_info *wl, uint16 stats_type,
		wlc_ecounters_stats_get some_fn);
extern int wlc_ecounters_register_source_periodic(struct wlc_info *wl, uint16 stats_type,
		wlc_ecounters_stats_get periodic_fn, wlc_ecounters_stats_get some_fn);
// end of ported functions

typedef ecounters_config_request_v2_t ecounters_timer_based_config_t;
typedef struct wlc_ecounters_info wlc_ecounters_info_t;

#define ECOUNTERS_SUSPEND_VERSION ECOUNTERS_SUSPEND_VERSION_V1

/* ecounters_stats_get_fn: Called by ecounters to collect stats from a
 * registered source.
 * stats_type: Types present in wl_ifstats_xtlv_id in wlioctl.h
 * context: Any context information required by source to collect
 *	stats
 * req: Ecounters report request that came down from the host
 * xtlvbuf: XTLV buffer context that can be used to populate data
 *	in buffer provided by the ecounters framework.
 * cookie: Some state information that the callback expects across
 *	multiple invocations. This cookie is actually populated
 *	by callback function but stored in ecounters framework.
 *	For example, if the callback could not fit all its data in
 *	buffer provided, the cookie may contain some opaque
 *	information  about where the callback left off.
 *	When the ecounters framework calls it again with a bigger buffer,
 *	this cookie could help the callback continue to continue from
 *	where it left off.
 * attempted_write_len: If this function could not write data in the
 *	buffer provided in XTLV buffer context, tell the framework
 *	how many bytes the function attempted to write. Ecounters framework
 *	will call this callback again with a bigger buffer.
 *	If this field is populated, the callback function needs to decide
 *	if the cookie needs to be populated.
 * tlv: Some client callbacks may need to look into the payload of requested
 *	XTLV type for reporting purposes. This parameter give access to the
 *	payload of the requested XTLV type
 *
 * Some rules in coding a client callback function:
 * 1.  Note on when to set attempted_write_len. attempted_write_len essentially
 *	means how much a callback attempted to write in a single call to
 *	bcm_xtlv_put_data(). If that functions returns BCME_NOMEM or
 *	BCME_BUFTOOSHORT, the callback is supposed to tell the framework
 *	how much more buffer space it needs to report stats.
 *	atempted_write_len cannot be > 1024.
 * 2. cookie: Ecounters framework will call the callback multiple times if
 *	the client callback function returned BCME_NOMEM or BCME_BUFTOOSHORT.
 *	It is the responsibility of the client callback to store the state of
 *	where it left off during stats population. If the client function
 *	successfully wrote all its data in the buffer then it must return
 *	BCME_OK and clear cookie.
 * 3. When there is no space in the buffer provided, the client function must
 *	return BCME_BUFTOOSHORT or BCME_NOMEM.
 * 4. All XTLV records must be aligned to word boundaries.
 * 5. Client function must not access/manipulate XTLV buffer context directly
 *	All clients must use BCM XTLV APIs to write XTLVs records to buffer
 * 6. A callback function must be registered only once for a given reportable
 *	stats type. The context information registered with ecounters
 *	framework along with other parameters passed at the time of
 *	stats collection must be sufficient to deliver necessary stats.
 */
typedef int (*ecounters_stats_get_fn)(uint16 stats_type, void *context,
	const ecounters_stats_types_report_req_t *req,
	struct bcm_xtlvbuf *xtlvbuf, uint32 *cookie, const bcm_xtlv_t* tlv,
	uint16 *attempted_write_len);

/* ecounters_entity_entry_point: Gateway to the stats callback functions. In
 * some cases this gateway may need to do some additional processing
 * before calling registered stats functions.
 * stats_type: Types present in wl_ifstats_xtlv_id in wlioctl.h
 * ecounters_stats_get_fn: Ccallback that this gateway needs to call to
 *	report stats using other parameters to this function
 * context: Any context information required by source to collect
 *	stats
 * req: Ecounters report request that came down from the host
 * xtlvbuf: XTLV buffer context that can be used to populate data
 *	in buffer provided by the ecounters framework.
 * cookie: Some state information that the callback expects across
 *	multiple invocations. This cookie is actually populated
 *	by callback function but stored in ecounters framework.
 *	For example, if the callback could not fit all its data in
 *	buffer provided, the cookie may contain some opaque
 *	information  about where the callback left off.
 *	When the ecounters framework calls it again with a bigger buffer,
 *	this cookie could help the callback continue to continue from
 *	where it left off.
 * attempted_write_len: If this function could not write data in the
 *	buffer provided in XTLV buffer context, tell the framework
 *	how many bytes the function attempted to write. Ecounters framework
 *	will call this callback again with a bigger buffer.
 */
typedef int (*ecounters_entity_entry_point)(uint16 stats_type,
	ecounters_stats_get_fn fn, void *context,
	const ecounters_stats_types_report_req_t *req,
	struct bcm_xtlvbuf *xtlvbuf, uint32 *cookie,
	const bcm_xtlv_t *tlv, uint16 *attempted_write_len);

extern wlc_ecounters_info_t* wlc_ecounters_attach(wlc_info_t *wlc);
extern void wlc_ecounters_detach(wlc_ecounters_info_t *ecounters_data);

/* A top level software entity needs to register its entry point with ecounters.
 * ecounters calls this entry point so callbacks of interested sources is called with right
 * set of parameters. ecounters, by itself, does not call the registered callbacks.
 */
extern int ecounters_register_entity_entry_point(wlc_ecounters_info_t *ecounters_data,
		uint16 id, ecounters_entity_entry_point fn);

/* ecounters_register_source: Each source advertises its type supported by
 * registering itself with ecounters.
 * stats_type: Which statistics are advertised.
 * top_level_module: The top level entity to which this module belongs. The top level
 *	entity may have to expose an entry point if this function cannot be called
 *	directly.
 * context: Any context information that is required for this client to
 *	execute.
 * some_fn: Some client's function that needs to be passed to the entry point for
 *	execution.
 */
extern int ecounters_register_source(uint16 stats_type, uint16 top_level_module,
	ecounters_stats_get_fn some_fn, void* context);

/* ecounters_register_source_periodic: Each source advertises its type supported by
 * registering itself with ecounters.
 * stats_type: Which statistics are advertised.
 * top_level_module: The top level entity to which this module belongs. The top level
 *	entity may have to expose an entry point if this function cannot be called
 *	directly.
 * context: Any context information that is required for this client to
 *	execute.
 * periodicfn: Some client's function that needs to be passed to the entry point for
 *	execution. Provides periodic callback for buffering ecounters data.
 * fn: Some client's function that needs to be passed to the entry point for
 *	execution.
 */
extern int ecounters_register_source_periodic(uint16 stats_type, uint16 top_level_entity,
	ecounters_stats_get_fn periodic_fn, ecounters_stats_get_fn fn, void* context);

/* Useful in ECOUNTERS_ENAB() */
extern wlc_ecounters_info_t* ecounters_enabled(wlc_info_t *wlc);

/* enabling optimisation on ecounters */
extern bool ecounters_compact_enabled(wlc_info_t *wlc);

#endif /* __ECOUNTERS_H */
