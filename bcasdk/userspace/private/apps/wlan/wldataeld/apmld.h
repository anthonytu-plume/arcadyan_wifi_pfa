/***********************************************************************
 *
 *  Copyright (c) 2024 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:standard

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
************************************************************************/
#ifndef __APMLD__
#define __APMLD__

#include <typedefs.h>
#include <bcmwifi_channels.h>

#include "list.h"

#define LEN_MAC (6)

typedef struct lcwl_aap_entry
{
	struct list_head hook;
	uint8 link_id;
	uint8 wlc_unit;
	uint8 bsscfg_unit;
	unsigned char link_addr[LEN_MAC];
	chanspec_t chspec;
} LCWL_AAP_ENTRY;

typedef struct lcwl_asta_entry
{
	struct list_head hook;
	unsigned char addr[LEN_MAC];
	uint8 scb_link_id;
} LCWL_ASTA_ENTRY;

typedef struct lcwl_stamld_entry
{
	struct list_head hook;
	unsigned char mld_addr[LEN_MAC];
	uint8 tid_map;
	uint8 mld_mode;
	uint8 num_asta;
	struct list_head asta_list; //Affiliated STA list;
} LCWL_STAMLD_ENTRY;

typedef struct lcwl_apmld_entry
{
	struct list_head hook;
	uint8 mld_id;
	unsigned char mld_addr[LEN_MAC];
	uint8 num_aap;
	struct list_head aap_list;    // Affiliated AP list.
	uint8 num_stamld;
	struct list_head stamld_list; // stamld list which is associated with this apmld.
} LCWL_APMLD_ENTRY;

/* Represents an affiliated back haul station. */
typedef struct lcwl_affiliated_bsta_entry
{
	struct list_head hook;
	unsigned char link_addr[LEN_MAC];
} LCWL_AFFILIATED_BSTA_ENTRY;

typedef struct lcwl_bstamld_config
{
	bool EMLMREnabled;
	bool EMLSREnabled;
	bool STREnabled;
	bool NSTREnabled;
	bool TIDLinkMapNegotiation;
} LCWL_BSTAMLD_CONFIG;

typedef struct lcwl_bstamld
{
	unsigned char mld_addr[LEN_MAC];
	unsigned char bssid[LEN_MAC];
	struct list_head affiliated_bsta_list;
} LCWL_BSTAMLD;

void lcwl_get_apmld_list(const struct list_head *intf_list, struct list_head *apmld_list);
void lcwl_dump_apmld_list(const struct list_head *apmld_list);
void lcwl_free_apmld_list(struct list_head *apmld_list);

void lcwl_get_bstamld(const struct list_head *intf_list, struct lcwl_bstamld *bstamld,
		struct lcwl_bstamld_config *bstamld_config);
void lcwl_dump_bstamld(const struct lcwl_bstamld *bstamld);
void lcwl_free_affiliated_bsta_list(struct list_head *absta_list);

#endif /* __APMLD__ */
