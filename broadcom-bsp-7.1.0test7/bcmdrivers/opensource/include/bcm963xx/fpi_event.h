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
 * File Name : fpi_event.h
 *
 *******************************************************************************
 */

#ifndef __FPI_EVENT_H_INCLUDED__
#define __FPI_EVENT_H_INCLUDED__
#include "fpi_defs.h"

/* new event type for mid-life SCORE monitoring activation */
typedef enum {
	fpi_event_evict_by_device,
	fpi_event_evict_by_mac,
	fpi_event_evict_by_dstmac,
	fpi_event_evict_by_meta,
#if defined(CONFIG_BCM_SCORE) || defined(CONFIG_BCM_SCORE_MODULE)
	fpi_event_update_scoreinfo,
	fpi_event_evict_by_score_owner,
#endif
	fpi_event_max
} fpi_event_type_t;

/* carry SCORE params through the event queue */
typedef struct {
	fpi_event_type_t type;
	uint8_t mac[ETH_ALEN];
	int dev_id;
	fpi_meta_t meta;
#if defined(CONFIG_BCM_SCORE) || defined(CONFIG_BCM_SCORE_MODULE)
	void    *score_owner;		/* opaque match key; fpi_blog uses nf_conn ptr */
	uint16_t score_stream_key;
	uint16_t score_dcp_bitmask;
#endif
} fpi_event_param_t;

typedef int (* fpi_event_func_t)(fpi_event_param_t *param_p);

int fpi_event_register_callback(fpi_event_func_t func_p);

void fpi_event_unregister_callback(void);

#endif /* __FPI_EVENT_H_INCLUDED__ */
