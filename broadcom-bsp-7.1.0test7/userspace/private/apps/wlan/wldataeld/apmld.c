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
 * Reference function wl_mlo_cmd_info() in wlan code stack for usage
 * of wl_mlo_info_v1_t. In wlan code, mlo data are organised for each
 * wlan interfaces. Whereas in the TR181 DE or WFA DE, mlo data are
 * organised for each mld. Thus we need to retrieve mlo information
 * for each wlan interfaces and reorganize them as a list of mld.
************************************************************************/

#include <string.h>
#include <stdlib.h>

#include "wlioctl.h"
#include "apmld.h"
#include "local_wl_access.h"
#include "local_wl_util.h"
#include "util.h"
#include "debug.h"

static int update_stamld_entry(LCWL_STAMLD_ENTRY *stamld_entry,
		const wl_mlo_scb_info_v1_t *scb_info);


static LCWL_APMLD_ENTRY *find_apmld_entry(struct list_head *apmld_list, uint8_t mld_id)
{
	LCWL_APMLD_ENTRY *apmld_entry = NULL;
	struct list_head *pos = NULL;

	LIST_FOR_EACH(apmld_list, pos)
	{
		apmld_entry = bcontainer_of(pos, LCWL_APMLD_ENTRY, hook);
		if (apmld_entry->mld_id == mld_id)
		{
			return apmld_entry;
		}
	}
	return NULL;
}

static LCWL_STAMLD_ENTRY *find_stamld_entry(struct list_head *stamld_list,
		struct ether_addr mld_addr)
{
	LCWL_STAMLD_ENTRY *stamld_entry = NULL;
	struct list_head *pos = NULL;

	LIST_FOR_EACH(stamld_list, pos)
	{
		stamld_entry = bcontainer_of(pos, LCWL_STAMLD_ENTRY, hook);
		if (memcmp(&stamld_entry->mld_addr,
			(const void *)&mld_addr,
			sizeof(stamld_entry->mld_addr)) == 0)
		{
			return stamld_entry;
		}
	}
	return NULL;
}

static LCWL_ASTA_ENTRY *find_asta_entry(struct list_head *asta_list, struct ether_addr scb_addr)
{
	LCWL_ASTA_ENTRY *asta_entry = NULL;
	struct list_head *pos = NULL;

	LIST_FOR_EACH(asta_list, pos)
	{
		asta_entry = bcontainer_of(pos, LCWL_ASTA_ENTRY, hook);
		if (memcmp(&asta_entry->addr,
			(const void *)&scb_addr,
			sizeof(asta_entry->addr)) == 0)
		{
			return asta_entry;
		}
	}
	return NULL;
}

static LCWL_AFFILIATED_BSTA_ENTRY *find_absta_entry(struct list_head *absta_list,
		struct ether_addr link_addr)
{
	LCWL_AFFILIATED_BSTA_ENTRY *absta_entry = NULL;
	struct list_head *pos = NULL;

	LIST_FOR_EACH(absta_list, pos)
	{
		absta_entry = bcontainer_of(pos, LCWL_AFFILIATED_BSTA_ENTRY, hook);
		if (memcmp(&absta_entry->link_addr,
			(const void *)&link_addr,
			sizeof(absta_entry->link_addr)) == 0)
		{
			return absta_entry;
		}
	}
	return NULL;
}

static LCWL_AAP_ENTRY *create_aap_entry(const wl_mlo_link_info_v1_t *link_info)
{
	LCWL_AAP_ENTRY *aap_entry = NULL;

	aap_entry = (LCWL_AAP_ENTRY *)malloc(sizeof(LCWL_AAP_ENTRY));
	if (aap_entry == NULL)
	{
		ERROR("Failed to allocate memory!");
		return NULL;
	}
	aap_entry->link_id = link_info->link_id;
	aap_entry->wlc_unit = link_info->wlc_unit;
	aap_entry->bsscfg_unit = link_info->bsscfg_unit;
	memcpy(&aap_entry->link_addr,
		(const void *)&link_info->link_addr, sizeof(aap_entry->link_addr));
	aap_entry->chspec = link_info->chspec;
	return aap_entry;
}

static LCWL_STAMLD_ENTRY *create_stamld_entry(const wl_mlo_scb_info_v1_t *scb_info)
{
	LCWL_STAMLD_ENTRY *stamld_entry = NULL;

	stamld_entry = (LCWL_STAMLD_ENTRY *) malloc(sizeof(LCWL_STAMLD_ENTRY));
	if (stamld_entry == NULL)
	{
		ERROR("Failed to allocate memory!");
		return NULL;
	}
	memcpy(&stamld_entry->mld_addr,
			(const void *)&scb_info->peer_mld_addr, sizeof(stamld_entry->mld_addr));
	INIT_LIST_HEAD(stamld_entry->asta_list);
	stamld_entry->num_asta = 0;
	update_stamld_entry(stamld_entry, scb_info);
	return stamld_entry;
}

static LCWL_ASTA_ENTRY *create_asta_entry(const wl_mlo_scb_info_v1_t *scb_info)
{
	LCWL_ASTA_ENTRY *asta_entry = NULL;

	asta_entry = (LCWL_ASTA_ENTRY *)malloc(sizeof(LCWL_ASTA_ENTRY));
	if (asta_entry == NULL)
	{
		ERROR("Failed to allocate memory!");
		return NULL;
	}
	memcpy(&asta_entry->addr, (const void *)&scb_info->ea, sizeof(asta_entry->addr));
	asta_entry->scb_link_id = scb_info->scb_link_id;
	return asta_entry;
}

static int update_stamld_entry(LCWL_STAMLD_ENTRY *stamld_entry,
		const wl_mlo_scb_info_v1_t *scb_info)
{
	LCWL_ASTA_ENTRY *asta_entry;

	asta_entry = find_asta_entry(&stamld_entry->asta_list, scb_info->ea);
	if (asta_entry == NULL)
	{
		asta_entry = create_asta_entry(scb_info);
		if (asta_entry != NULL)
		{
			list_add_tail(&(stamld_entry->asta_list), &(asta_entry->hook));
			stamld_entry->num_asta++;
		}
	}
	return 0;
}

static int create_aap_list(LCWL_APMLD_ENTRY *apmld_entry, const wl_mlo_info_v1_t *mlo_info)
{
	uint8_t i;
	LCWL_AAP_ENTRY *aap_entry = NULL;
	const wl_mlo_link_info_v1_t *link_info;

	apmld_entry->num_aap = mlo_info->num_links;
	INIT_LIST_HEAD(apmld_entry->aap_list);
	for (i = 0; i < mlo_info->num_links; i++)
	{
		link_info = &mlo_info->mli[i];
		aap_entry = create_aap_entry(link_info);
		if (aap_entry == NULL)
		{
			ERROR("Failed to allocate memory!");
			break;
		}
		list_add_tail(&(apmld_entry->aap_list), &(aap_entry->hook));
	}
	return 0;
}

static int create_stamld_list(LCWL_APMLD_ENTRY *apmld_entry, const wl_mlo_info_v1_t *mlo_info)
{
	LCWL_STAMLD_ENTRY *stamld_entry = NULL;
	const wl_mlo_scb_info_v1_t *scb_info;
	uint8_t i;

	INIT_LIST_HEAD(apmld_entry->stamld_list);
	apmld_entry->num_stamld = 0;
	for (i = 0; i < mlo_info->no_of_mlo_scb; i++)
	{
		scb_info = &mlo_info->msi[i];
		stamld_entry = find_stamld_entry(&apmld_entry->stamld_list,
				scb_info->peer_mld_addr);
		if (stamld_entry == NULL)
		{
			stamld_entry = create_stamld_entry(scb_info);
			list_add_tail(&(apmld_entry->stamld_list), &(stamld_entry->hook));
			apmld_entry->num_stamld++;
		}
		else
		{
			/* the scb_info may contain information about another affiliated STA,
			 * update the corresponding stamld with the scb_info here.
			 */
			update_stamld_entry(stamld_entry, scb_info);
		}
	}
	return 0;
}

static LCWL_APMLD_ENTRY *create_apmld_entry(const wl_mlo_info_v1_t *mlo_info)
{
	LCWL_APMLD_ENTRY *apmld_entry = NULL;

	apmld_entry = (LCWL_APMLD_ENTRY *) malloc(sizeof(LCWL_APMLD_ENTRY));
	if (apmld_entry == NULL)
	{
		ERROR("Failed to allocate memory!");
		return NULL;
	}
	apmld_entry->mld_id = mlo_info->mld_unit;
	memcpy(&apmld_entry->mld_addr,
			(const void *)&mlo_info->self_mld_addr, sizeof(apmld_entry->mld_addr));

	/* Populate the affiliated AP list. */
	create_aap_list(apmld_entry, mlo_info);

	/* Populate the stamld list. */
	create_stamld_list(apmld_entry, mlo_info);
	return apmld_entry;
}

static LCWL_AFFILIATED_BSTA_ENTRY *create_affiliated_bsta_entry(
		const wl_mlo_link_info_v1_t *mlo_link_info)
{
	LCWL_AFFILIATED_BSTA_ENTRY *absta_entry = NULL;

	absta_entry = (LCWL_AFFILIATED_BSTA_ENTRY *)
		malloc(sizeof(LCWL_AFFILIATED_BSTA_ENTRY));
	if (absta_entry == NULL)
	{
		ERROR("Failed to allocate memory!");
		return NULL;
	}
	memcpy(&absta_entry->link_addr,
			(const void *)&mlo_link_info->link_addr,
			sizeof(absta_entry->link_addr));

	return absta_entry;
}

static int update_affiliated_bsta_list(LCWL_BSTAMLD *bstamld,
		const wl_mlo_info_v1_t *mlo_info)
{
	uint8_t i;
	LCWL_AFFILIATED_BSTA_ENTRY *absta_entry = NULL;
	const wl_mlo_link_info_v1_t *link_info;

	for (i = 0; i < mlo_info->num_links; i++)
	{
		char mac_addr[32] = {0};
		link_info = &mlo_info->mli[i];
		util_etoa((char *)&mac_addr, (const unsigned char *)&link_info->link_addr);
		absta_entry = find_absta_entry(&bstamld->affiliated_bsta_list,
				link_info->link_addr);
		if (absta_entry == NULL)
		{
			absta_entry = create_affiliated_bsta_entry(link_info);
			if (absta_entry == NULL)
			{
				ERROR("Failed to create absta_entry for %s",
						mac_addr);
			}
			else
			{
				list_add_tail(&bstamld->affiliated_bsta_list,
						&(absta_entry->hook));
			}
		}
		else
		{
			DEBUG("absta_entry %s already exists, ignore...", mac_addr);
		}
	}
	return 0;
}

void lcwl_get_apmld_list(const struct list_head *intf_list, struct list_head *apmld_list)
{
	int ret = 0;
	LCWL_INTF_ENTRY *intf = NULL;
	struct list_head *pos = NULL;
	LCWL_APMLD_ENTRY *apmld_entry = NULL;
	wl_mlo_info_v1_t *mlo_info = NULL;
	bool mlo_cap;

	/* loop through intf_list to retrive information
	 * from wlan driver using wl iovar, and contstruct apmld array.
	 */
	LIST_FOR_EACH(intf_list, pos)
	{
		intf = bcontainer_of(pos, LCWL_INTF_ENTRY, hook);
		mlo_cap = lcwl_is_mlo_capable(intf->devname);
		if (!mlo_cap)
		{
			DEBUG("%s: doesn't have mlo capability!\n", intf->devname);
			continue;
		}

		DEBUG("collecting apmld info for %s", intf->devname);
		ret = lcwl_get_mld_info_per_intf(intf->devname, &mlo_info);
		if (ret != 0)
		{
			ERROR("%s: Failed to collect mld info\n", intf->devname);
			continue;
		}

		if (!mlo_info->enab)
		{
			DEBUG("%s: mld is disabled\n", intf->devname);
			free(mlo_info);
			continue;
		}

		if (mlo_info->num_links == 0)
		{
			ERROR("%s: no links contained, skip this mlo\n", intf->devname);
			free(mlo_info);
			continue;
		}

		if (mlo_info->mli[0].mode == WL_MLO_LINK_MODE_AP)
		{
			/* collect apmld info */
			apmld_entry = find_apmld_entry(apmld_list, mlo_info->mld_unit);
			if (apmld_entry == NULL)
			{
				apmld_entry = create_apmld_entry(mlo_info);
				if (apmld_entry == NULL)
				{
					ERROR("failed to create apmld_entry from mld_info for %s",
							intf->devname);
					continue;
				}
				list_add_tail(apmld_list, &(apmld_entry->hook));
			}
			else
			{
				/* As the mlo info always contains links, there is no need to update
				 * apmld list if the corresponding apmld has already been populated.
				 */
				DEBUG("apmld_entry mld_id=%d already exists for %s, ignore...",
						apmld_entry->mld_id, intf->devname);
			}
		}
		free(mlo_info);
	}
	return;
}

void lcwl_get_bstamld(const struct list_head *intf_list, struct lcwl_bstamld *bstamld,
		struct lcwl_bstamld_config *bstamld_config)
{
	int ret = 0;
	LCWL_INTF_ENTRY *intf = NULL;
	struct list_head *pos = NULL;
	wl_mlo_info_v1_t *mlo_info = NULL;
	bool mlo_cap;

	/* loop through intf_list to retrive information
	 * from wlan driver using wl iovar, and contstruct apmld array.
	 */
	LIST_FOR_EACH(intf_list, pos)
	{
		intf = bcontainer_of(pos, LCWL_INTF_ENTRY, hook);
		mlo_cap = lcwl_is_mlo_capable(intf->devname);
		if (!mlo_cap)
		{
			DEBUG("%s: doesn't have mlo capability!\n", intf->devname);
			continue;
		}

		DEBUG("collecting apmld info for %s", intf->devname);
		ret = lcwl_get_mld_info_per_intf(intf->devname, &mlo_info);
		if (ret != 0)
		{
			ERROR("%s: Failed to collect mld info\n", intf->devname);
			continue;
		}

		if (!mlo_info->enab)
		{
			DEBUG("%s: mld is disabled\n", intf->devname);
			free(mlo_info);
			continue;
		}

		if (mlo_info->num_links == 0)
		{
			ERROR("%s: no links contained, skip this mlo\n", intf->devname);
			free(mlo_info);
			continue;
		}

		if (mlo_info->mli[0].mode == WL_MLO_LINK_MODE_STA)
		{
			/* collect bstamld info */
			memcpy(&bstamld->mld_addr,
					(const void *)&mlo_info->self_mld_addr,
					sizeof(bstamld->mld_addr));
			if (mlo_info->no_of_mlo_scb == 1)
			{
				memcpy(&bstamld->bssid,
						(const void *)&mlo_info->msi[0].peer_mld_addr,
						sizeof(bstamld->bssid));
			}
			update_affiliated_bsta_list(bstamld, mlo_info);
		}
		free(mlo_info);
	}
	return;
}

static void free_aap_list(struct list_head *aap_list)
{
	LCWL_AAP_ENTRY *aap_entry = NULL;

	LIST_FOR_EACH_SAFE_POS(aap_list, aap_entry, LCWL_AAP_ENTRY, hook)
	{
		free(aap_entry);
	}
}

static void free_asta_list(struct list_head *asta_list)
{
	LCWL_ASTA_ENTRY *asta_entry = NULL;

	LIST_FOR_EACH_SAFE_POS(asta_list, asta_entry, LCWL_ASTA_ENTRY, hook)
	{
		free(asta_entry);
	}
}

static void free_stamld_list(struct list_head *stamld_list)
{
	LCWL_STAMLD_ENTRY *stamld_entry = NULL;

	LIST_FOR_EACH_SAFE_POS(stamld_list, stamld_entry, LCWL_STAMLD_ENTRY, hook)
	{
		free_asta_list(&stamld_entry->asta_list);
		free(stamld_entry);
	}
}


void lcwl_free_apmld_list(struct list_head *apmld_list)
{
	LCWL_APMLD_ENTRY *apmld_entry = NULL;

	LIST_FOR_EACH_SAFE_POS(apmld_list, apmld_entry, LCWL_APMLD_ENTRY, hook)
	{
		free_aap_list(&apmld_entry->aap_list);
		free_stamld_list(&apmld_entry->stamld_list);
		free(apmld_entry);
	}
}

void lcwl_free_affiliated_bsta_list(struct list_head *absta_list)
{
	LCWL_AFFILIATED_BSTA_ENTRY *absta_entry = NULL;

	LIST_FOR_EACH_SAFE_POS(absta_list, absta_entry, LCWL_AFFILIATED_BSTA_ENTRY, hook)
	{
		free(absta_entry);
	}
}

static void dump_aap_entry(const LCWL_AAP_ENTRY *aap_entry)
{
	char mac_addr[32] = {0};
	util_etoa((char *)&mac_addr, aap_entry->link_addr);
	printf("aap[%u]: wl%d.%d, addr=%s\n", aap_entry->link_id,
			aap_entry->wlc_unit, aap_entry->bsscfg_unit, mac_addr);
}

static void dump_aap_list(const struct list_head *aap_list)
{
	const LCWL_AAP_ENTRY *aap_entry = NULL;
	struct list_head *pos = NULL;

	LIST_FOR_EACH(aap_list, pos)
	{
		aap_entry = bcontainer_of(pos, LCWL_AAP_ENTRY, hook);
		dump_aap_entry(aap_entry);
	}
	return;
}

static void dump_asta_entry(const LCWL_ASTA_ENTRY *asta_entry)
{
	char mac_addr[32] = {0};
	util_etoa((char *)&mac_addr, asta_entry->addr);
	printf("asta[%d]: addr=%s\n", asta_entry->scb_link_id, mac_addr);
	return;
}

static void dump_asta_list(const struct list_head *asta_list)
{
	const LCWL_ASTA_ENTRY *asta_entry = NULL;
	struct list_head *pos = NULL;

	LIST_FOR_EACH(asta_list, pos)
	{
		asta_entry = bcontainer_of(pos, LCWL_ASTA_ENTRY, hook);
		dump_asta_entry(asta_entry);
	}
	return;
}
static void dump_stamld_entry(const LCWL_STAMLD_ENTRY *stamld_entry)
{
	char mac_addr[32] = {0};
	util_etoa((char *)&mac_addr, stamld_entry->mld_addr);
	printf("stamld: mode=%u addr=%s\n", stamld_entry->mld_mode, mac_addr);
	dump_asta_list(&stamld_entry->asta_list);
}

static void dump_stamld_list(const struct list_head *stamld_list)
{
	const LCWL_STAMLD_ENTRY *stamld_entry = NULL;
	struct list_head *pos = NULL;

	LIST_FOR_EACH(stamld_list, pos)
	{
		stamld_entry = bcontainer_of(pos, LCWL_STAMLD_ENTRY, hook);
		dump_stamld_entry(stamld_entry);
	}
	return;
}

static void dump_apmld_entry(const LCWL_APMLD_ENTRY *apmld_entry)
{
	char mac_addr[32] = {0};

	util_etoa((char *)mac_addr, apmld_entry->mld_addr);
	printf("mld_id=%u mld_addr=%s, num_aap=%u, num_stamld=%u\n",
			apmld_entry->mld_id, mac_addr, apmld_entry->num_aap,
			apmld_entry->num_stamld);
	dump_aap_list(&apmld_entry->aap_list);
	dump_stamld_list(&apmld_entry->stamld_list);
}

void lcwl_dump_apmld_list(const struct list_head *apmld_list)
{
	const LCWL_APMLD_ENTRY *apmld_entry = NULL;
	struct list_head *pos = NULL;

	LIST_FOR_EACH(apmld_list, pos)
	{
		apmld_entry = bcontainer_of(pos, LCWL_APMLD_ENTRY, hook);
		dump_apmld_entry(apmld_entry);
	}
	return;
}

void lcwl_dump_bstamld(const struct lcwl_bstamld *bstamld)
{
	char mac_addr[32] = {0};
	struct list_head *pos = NULL;
	const LCWL_AFFILIATED_BSTA_ENTRY *absta_entry = NULL;

	util_etoa((char *)mac_addr, bstamld->mld_addr);
	printf("mld_addr=%s, ", mac_addr);
	util_etoa((char *)mac_addr, bstamld->bssid);
	printf("peer bssid=%s\n", mac_addr);
	printf("affiliated bsta entries:\n");
	LIST_FOR_EACH(&bstamld->affiliated_bsta_list, pos)
	{
		absta_entry = bcontainer_of(pos, LCWL_AFFILIATED_BSTA_ENTRY, hook);
		util_etoa((char *)mac_addr, absta_entry->link_addr);
		printf("\t %s\n", mac_addr);
	}
}
