/*
 * acs_channels.c
 *
 * This module will calculate Candidate scores for all the channels.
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
 * <<Broadcom-WL-IPTag/Proprietary>>
 *
 * $Id: acs_channels.c 872833 2026-05-20 08:59:12Z $
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include <assert.h>
#include <typedefs.h>

#include "acsd_svr.h"

/*
 * channel_pick_t: Return value from the channel pick (preference comparison) functions
 *	PICK_NONE	: Function made no choice, someone else is to decide.
 *	PICK_CANDIDATE	: Candidate chanspec preferred over current chanspec
 *	PICK_CURRENT	: Current chanspec is preferred over candidate.
 */
typedef enum { PICK_NONE = 0, PICK_CURRENT, PICK_CANDIDATE } channel_pick_t;

#define ACS_CHANNEL_1 1
#define ACS_CHANNEL_6 6
#define ACS_CHANNEL_11 11

bool acs_is_initial_selection(acs_chaninfo_t *c_info);
bool acs_has_valid_candidate(acs_chaninfo_t* c_info, int bw);
/*
* acs_cns_normalize_score() - Normalizes the CNS score
* cns:		The highest and lowest noise scores to use for normalization
* score:	The CNS score to normalize
*
* This function normalizes the score by computing ((score-lowest noise score)*10)
* and dividing it by (highest noise score - lowest noise score)
*
*/
static int
acs_cns_normalize_score(cns_score_t *cns, int score)
{
	int diff = score - cns->lowest_score;
	int range = cns->highest_score - cns->lowest_score;
	ACSD_DFSR("Score before normalization = %d lowest noise score"
		" = %d highest noise score = %d \n Numerator = %d"
		" Denominator = %d\n", score, cns->lowest_score,
		cns->highest_score, diff * 10, range);
	if (range) {
		return (diff * 10) / range;
	} else {
		ACSD_ERROR("range is %d and hence no normalization is possible\n", range);
		return diff;
	}
}

/*
 * acs_pick_best_possible_channel - ACSD channel selection algorithm
 * Returns the best possible channel from a list of candidates
 */
static channel_pick_t
acs_pick_best_possible_channel(acs_chaninfo_t *c_info, ch_candidate_t *current,
	ch_candidate_t *candidate, int score_type, cns_score_t *cns)
{
	int current_normalized_score, candidate_normalized_score;

	ACSD_INFO("%s: Current: %sDFS channel #%d (0x%x) score[%d] %d,"
			" candidate: %sDFS channel #%d (0x%x) score %d\n",
			c_info->name,
			current->is_dfs ? "" : "non-",
			CHSPEC_CHANNEL(current->chspec), current->chspec,
			score_type,
			current->chscore[score_type].score,
			candidate->is_dfs ? "" : "non-",
			CHSPEC_CHANNEL(candidate->chspec), candidate->chspec,
			candidate->chscore[score_type].score);

	/* Pick the channel having the better score */
	if (candidate->chscore[score_type].score < current->chscore[score_type].score) {
		ACSD_INFO("%s: -- selecting candidate: better score.\n", c_info->name);
		return PICK_CANDIDATE;
	} else if (current->chscore[score_type].score <
			candidate->chscore[score_type].score) {
		ACSD_INFO("%s: -- keeping current: better score.\n", c_info->name);
		return PICK_CURRENT;
	}

	/* In the event of a tie, pick the channel with the lower noise for 5G
	 * This includes currently CCI, ACI.
	 * TBD - Non-Wifi Interference
	 */
	if (CHSPEC_IS5G(candidate->chspec) || CHSPEC_IS6G(candidate->chspec)) {
			current_normalized_score = acs_cns_normalize_score(cns,
				current->chscore[CH_SCORE_CNS].score);
			candidate_normalized_score = acs_cns_normalize_score(cns,
				candidate->chscore[CH_SCORE_CNS].score);

			ACSD_INFO("%s: current channel normalized score = %d, "
				"candidate normal score = %d\n", c_info->name,
				current_normalized_score, candidate_normalized_score);

			/* lower noise wins */
			if (candidate_normalized_score < current_normalized_score) {
				ACSD_INFO("%s: -- selecting candidate: better CNS score.\n",
					c_info->name);
				return PICK_CANDIDATE;
			} else if (current_normalized_score < candidate_normalized_score) {
				ACSD_INFO("%s: -- keeping current : better CNS score.\n",
					c_info->name);
				return PICK_CURRENT;
			}

		/* Both same score - leave Channel selection to the other selection parameters
		*/
		return PICK_NONE;
	} else {
		/* For 2G if there is a tie in the first level score pick the channel
		 * with the least INTFADJ score
		 */
		int intadj_score = current->chscore[CH_SCORE_INTFADJ].score;
		if (candidate->chscore[CH_SCORE_INTFADJ].score < intadj_score) {
			ACSD_INFO("%s: -- selecting candidate: quieter 2G channel.\n",
				c_info->name);
			return PICK_CANDIDATE;
		} else {
			ACSD_INFO("%s: -- keeping current : quieter 2G channel.\n", c_info->name);
			return PICK_CURRENT;
		}
	}
}

/*
 * acs_remove_noisy_cns() - Find candidate with best CNS score and disable too distant candidates.
 *
 * candi:	pointer to the candidate array
 * c_count:	number of candidates in the array
 * distance:	value of configuration parameter acs_trigger_var
 *
 * This function looks up the candidate with the best (lowest) CNS score, and removes all
 * other candidates whose CNS score is further than a certain distance by disabling them.
 * It returns the best CNS noise score which is used to normalize the CNS scores
 */
static int
acs_remove_noisy_cns(ch_candidate_t *candi, int c_count, int distance)
{
	ch_score_t *best_score_p = NULL;
	int i;

	if (!candi) {
		return BCME_OK;
	}
	/* Determine candidate with the best (lowest) CNS score */
	for (i = 0; i < c_count; i++) {
		if (!candi[i].valid)
			continue;
		if (!best_score_p) {
			best_score_p = candi[i].chscore;
			continue;
		}
		if ((candi[i].chscore[CH_SCORE_CNS].score
			< best_score_p[CH_SCORE_CNS].score)) {
			best_score_p = candi[i].chscore;
		}
	}

	/* ban chanspec that are too far away from best figure */
	for (i = 0; i < c_count; i++) {
		if (!best_score_p) {
			return BCME_OK;
		}
		if (candi[i].valid &&
			(candi[i].chscore[CH_SCORE_CNS].score >=
			(best_score_p[CH_SCORE_CNS].score + distance))) {
			ACSD_INFO("banning chanspec 0x%x because of interference \n",
				candi[i].chspec);
			candi[i].valid = FALSE;
			candi[i].reason |= ACS_INVALID_NOISE;
		}
	}
	if (!best_score_p) {
		return BCME_OK;
	}
	return best_score_p[CH_SCORE_CNS].score;
}

/* Select channel based on the following constraints
 * For EU - prefer DFS high power, DFS low power and then low power
 * For US - prefer high power, DFS, low power
 */
static int
acs_prioritize_channels(acs_chaninfo_t *c_info, ch_candidate_t *current,
	ch_candidate_t *candidate)
{
	bool is_cur_lp = acsd_is_lp_chan(c_info, current->chspec);
	bool is_candidate_lp = acsd_is_lp_chan(c_info, candidate->chspec);

	if (BAND_6G(c_info->rs_info.band_type) && c_info->acs_6g_pref_lower_chanspec) {
		if (CHSPEC_CHANNEL(current->chspec) <
				CHSPEC_CHANNEL(candidate->chspec)) {
			ACSD_INFO("%s: -- selecting current: better channel. \n",
					c_info->name);
			return PICK_CURRENT;
		}
	}

	if (c_info->country_is_dfs_etsi) {
		if (!current->is_dfs && candidate->is_dfs) {
			ACSD_INFO("%s: -- selecting candidate: DFS channel. \n", c_info->name);
			goto pick_candidate;
		} else if (current->is_dfs && candidate->is_dfs) {
			if (is_cur_lp && !is_candidate_lp) {
				ACSD_INFO("%s: -- selecting candidate: High power channel. \n",
					c_info->name);
				goto pick_candidate;
			} else if (CHSPEC_CHANNEL(current->chspec) <
					CHSPEC_CHANNEL(candidate->chspec)) {
				ACSD_INFO("%s: -- selecting candidate: Higher channel. \n",
					c_info->name);
				goto pick_candidate;
			}
		} else if (!current->is_dfs && !candidate->is_dfs) {
			if (CHSPEC_CHANNEL(current->chspec) <
					CHSPEC_CHANNEL(candidate->chspec)) {
				ACSD_INFO("%s: -- selecting candidate: Higher channel. \n",
					c_info->name);
				goto pick_candidate;
			}

		}
	} else {
		if (is_cur_lp && !is_candidate_lp) {
			ACSD_INFO("%s: -- selecting candidate: High power channel. \n",
				c_info->name);
			goto pick_candidate;
		} else if (!is_cur_lp && !is_candidate_lp) {
			if (current->is_dfs && !candidate->is_dfs) {
				ACSD_INFO("%s: -- selecting candidate: Non-DFS channel. \n",
					c_info->name);
				goto pick_candidate;
			} else if ((current->is_dfs && candidate->is_dfs)||
					(!current->is_dfs && !candidate->is_dfs)) {
				if (CHSPEC_CHANNEL(current->chspec) <
						CHSPEC_CHANNEL(candidate->chspec)) {
					ACSD_INFO("%s: -- selecting candidate: Higher channel. \n",
						c_info->name);
					goto pick_candidate;
				}
			}
		} else if (is_cur_lp && is_candidate_lp) {
			if (CHSPEC_CHANNEL(current->chspec) <
					CHSPEC_CHANNEL(candidate->chspec)) {
				ACSD_INFO("%s: -- selecting candidate: Higher channel. \n",
					c_info->name);
				goto pick_candidate;
			}
		}
	}
	ACSD_INFO("%s: -- Keeping current channel. \n", c_info->name);
	return PICK_CURRENT;
pick_candidate:
	return PICK_CANDIDATE;
}

int
acs_check_for_txop_on_curchan(acs_chaninfo_t *c_info)
{
	acsd_chanim_query(c_info, WL_CHANIM_COUNT_ONE, 0);
	if (c_info->txop_score < c_info->acs_txop_limit) {
		ACSD_INFO("ifname: %s Allow BGDFS/DFS_REENTRY when txop score is: %d, "
			"less than limit: %d\n",
			c_info->name, c_info->txop_score, c_info->acs_txop_limit);
		return TRUE;
	} else {
		ACSD_INFO("ifname: %s Don't allow BGDFS/DFS_REENTRY when txop score "
			"is: %d, greater than limit: %d\n",
			c_info->name, c_info->txop_score, c_info->acs_txop_limit);
		return FALSE;
	}
}

/* For EU region, prefer weather over non-weather channels
 */
static int
acs_pick_eu_weather(acs_chaninfo_t *c_info, ch_candidate_t *current,
	ch_candidate_t *candidate)
{
	/* To break further ties, prefer non-weather over
	 * weather channels
	 */
	bool current_is_weather, candidate_is_weather;

	if (!c_info->country_is_dfs_etsi) {
		return PICK_NONE;
	}

	current_is_weather = acs_is_dfs_weather_chanspec(c_info,
			(current->chspec));
	candidate_is_weather = acs_is_dfs_weather_chanspec(c_info,
			(candidate->chspec));

	ACSD_INFO("%s: channel and weather:: current: 0x%x %d, candidate: 0x%x %d\n",
			c_info->name, current->chspec, current_is_weather,
			candidate->chspec, candidate_is_weather);

	/* Both DFS, same score - non weather wins. */
	if (!candidate_is_weather && current_is_weather) {
		ACSD_INFO("%s: -- selecting candidate: not weather.\n", c_info->name);
		return PICK_CANDIDATE;
	} else if (candidate_is_weather && !current_is_weather) {
		ACSD_INFO("%s: -- keeping current: not weather.\n", c_info->name);
		return PICK_CURRENT;
	}

	return PICK_NONE;
}

/* update the chanspec before calling csa for channel change */
int acs_csa_handle_request(acs_chaninfo_t *c_info)
{
	wl_bcmdcs_data_t dcs_data;
	int ret;

	dcs_data.reason = 0;
	dcs_data.chspec = c_info->selected_chspec;
	if ((ret = dcs_handle_request(c_info->name, &dcs_data,
			DOT11_CSA_MODE_ADVISORY, ACS_CSA_COUNT,
			c_info->acs_dcs_csa))) {
		ACSD_ERROR("%s: err from dcs_handle_request:%d\n",
				c_info->name, ret);
	} else { /* on CSA success, update if we have reached full bandwidth */
		if (c_info->bw_upgradable) {
			c_info->bw_upgradable = !ACS_CHSPEC_MAXED_BWCAP(c_info->selected_chspec,
					c_info->rs_info.bw_cap);
		}
	}
	return ret;
}

/* update the chanspec before calling csa for channel change */
int acs_csa_mode_handle_request(acs_chaninfo_t *c_info, wl_chan_switch_t *csa)
{
	wl_bcmdcs_data_t dcs_data;
	int ret;
	dcs_data.reason = 0;
	dcs_data.chspec = c_info->selected_chspec;
	if ((ret = dcs_handle_request(c_info->name, &dcs_data,
			csa->mode, ACS_CSA_COUNT,
			c_info->acs_dcs_csa))) {
		ACSD_ERROR("%s: err from dcs_handle_request:%d\n",
				c_info->name, ret);
	}
	return ret;
}

/* check current chanspec is exlcuded */
bool acs_cur_chanspec_is_exclude(acs_chaninfo_t *c_info)
{
	acs_conf_chspec_t *excl_chans = &(c_info->excl_chans);

	if (acs_found_chspec_in_list(c_info->cur_chspec, excl_chans->clist, excl_chans->count) ||
		acs_found_chspec_in_list(c_info->cur_chspec, excl_chans->rep_clist,
			excl_chans->rep_excl_count)) {
			ACSD_INFO("%s: cur:0x%04X is in excl list\n",
				c_info->name, c_info->cur_chspec);
				return TRUE;
	}
	return FALSE;
}

/*
 * acs_pick_chanspec_common() - shared function to pick a chanspec to switch to.
 *
 * c_info:	pointer to the acs_chaninfo_t for this interface.
 * bw:		bandwidth to chose from
 * score_type:	CS_SCORE_xxx (index into the candidate score array)
 *
 * Returned value:
 *	The returned value is the most preferred valid chanspec from the candidate array.
 *
 * This function starts by eliminating all candidates whose CNS is too far away from the best
 * CNS score, and then selects a chanspec to use by walking the list of valid candidates and
 * selecting the most preferred one. This selection is currently based on the score_type only,
 * further selection mechanisms are in the works.
 */
chanspec_t
acs_pick_chanspec_common(acs_chaninfo_t *c_info, int bw, int score_type)
{
	chanspec_t chspec = 0;
	int i, index = -1;
	ch_candidate_t *candi = c_info->candidate[bw];
	cns_score_t cns;
	ch_candidate_t *current, *candidate;
	wl_chanim_stats_t *chstats = c_info->chanim_stats;
	chanim_stats_t *stats = NULL;
	int txop_score = 0;
	uint8 *nstats = NULL;
	uint elmt_size = 0;

	if (!chstats || !c_info->chanim_info) {
		return c_info->selected_chspec;
	}

	ACSD_INFO("%s: Selecting channel, score type %d...\n", c_info->name, score_type);
	/* find the chanspec with best figure (cns) */
	cns.lowest_score = acs_remove_noisy_cns(candi, c_info->c_count[bw],
		c_info->chanim_info->config.acs_trigger_var);
	cns.highest_score = cns.lowest_score +
		c_info->chanim_info->config.acs_trigger_var;

	if (chstats->version == WL_CHANIM_STATS_VERSION) {
		elmt_size = sizeof(chanim_stats_t);
	} else {
		ACSD_ERROR("%s: Unsupported ver: %d\n", c_info->name, chstats->version);
		return 0;
	}
	nstats = (uint8 *)chstats->stats;
	stats = chstats->stats;

	if (BAND_5G(c_info->rs_info.band_type) && (c_info->acs_dfs == ACS_DFS_DISABLED) &&
			c_info->is160_bwcap) {
		ACSD_DEBUG("%s: Don't upgrade the bw when acs_dfs is %s and "
			" upgradable bw is 160MHz: %d\n", c_info->name,
			c_info->acs_dfs ? "Enabled" : "Disabled",
			c_info->is160_bwcap);
		c_info->bw_upgradable = 0;
	} else {
		/* ensure latest bw_upgradable status is available */
		acs_update_bw_status(c_info);
	}

	if (!c_info->acs_chan_change_on_edcrs_hi && !acs_is_initial_selection(c_info) &&
			!c_info->bw_upgradable && !c_info->autochannel_through_cli &&
			!((c_info->switch_reason == ACS_DFSREENTRY) && c_info->dfs_reentry) &&
			!c_info->acs_restart &&
			!acs_candidate_current_channel_is_lowpower(c_info) &&
			!c_info->acs_ch_change_due_to_puncturing) {
		for (i = 0; i < (int)chstats->count; i++) {
			if (chstats->version == WL_CHANIM_STATS_VERSION) {
				chspec = wf_chspec_primary20_chspec(c_info->cur_chspec);
				if (chspec == stats->chanspec) {
#ifdef ACSD_SEGMENT_CHANIM
					if (c_info->ch_avail && c_info->ch_avail_count > i) {
						txop_score = c_info->ch_avail[i];
					} else
#endif /* ACSD_SEGMENT_CHANIM */
					{
						txop_score = stats->ccastats[CCASTATS_TXOP] +
							stats->ccastats[CCASTATS_INBSS] +
							stats->ccastats[CCASTATS_TXDUR];
					}
					if (txop_score < c_info->acs_txop_limit ||
						acs_cur_chanspec_is_exclude(c_info)) {
						if (c_info->switch_reason != ACS_TXFAIL) {
							c_info->txop_channel_select =
								ACS_TXOP_CHANNEL_SELECT;
						}
						c_info->timestamp = stats->timestamp;
						ACSD_INFO("%s: timestamp %d txop_score %d\n",
								c_info->name,
								c_info->timestamp, txop_score);
						break;
					} else if (!c_info->acs_cur_chspec_invalid) {
						ACSD_INFO("%s: staying on cur channel%x score %d\n",
								c_info->name, c_info->cur_chspec,
								txop_score);
						return c_info->cur_chspec;
					}
				}

				/* move to the next element in the list */
				nstats += elmt_size;
				stats = (chanim_stats_t *)nstats;
			}
		}
	}

	if (c_info->eht_punct_features && c_info->acs_ch_change_due_to_puncturing) {
		c_info->txop_channel_select = ACS_TXOP_CHANNEL_SELECT;
	}

	/* Walk all candidate chanspecs and select the best one to use. */
	for (i = 0; i < c_info->c_count[bw]; i++) {
		channel_pick_t choice;

		if (!candi[i].valid)
			continue;

		if (index < 0) { /* No previous candi, avoid comparing against random memory */
			index = i; /* Select first valid candidate as a starting point */
			ACSD_INFO("%s: [%d] Default: %s channel #%d (0x%x) with score %d\n",
				c_info->name,
				i, (candi[i].is_dfs) ? "DFS" : "non-DFS",
				CHSPEC_CHANNEL(candi[i].chspec), candi[i].chspec,
				candi[i].chscore[score_type].score);
			continue;
		}

		ACSD_INFO("%s: [%d] Checking %s channel #%d (0x%x) with score %d\n",
			c_info->name,
			i, (candi[i].is_dfs) ? "DFS" : "non-DFS",
			CHSPEC_CHANNEL(candi[i].chspec), candi[i].chspec,
			candi[i].chscore[score_type].score);

		/*
		 * See if one of our choice mechanisms has a preferred candidate. Whoever picks
		 * a chanspec first wins.
		 */
		choice = PICK_NONE;
		current = &candi[index];
		candidate = &candi[i];

		if (choice == PICK_NONE) {
			choice = acs_pick_best_possible_channel(c_info, current, candidate,
					score_type, &cns);
		}

		if (BAND_5G(c_info->rs_info.band_type) && choice == PICK_NONE) {
			/* EU region -- decide between weather and non-weather
			 */
			choice = acs_pick_eu_weather(c_info, current, candidate);
		}

		if (choice == PICK_NONE) {
			/* Use the default prioritzation schemes
			*/
			choice = acs_prioritize_channels(c_info, current, candidate);
		}

		if (choice == PICK_CANDIDATE) {
			index = i;
		}
	}

	/* reset monitoring state machine */
	chanim_mark(c_info->chanim_info).best_score = 0;

	if (index >= 0) {
		chspec = candi[index].chspec;
		ACSD_INFO("%s: Selected Channel #%d (0x%x)\n",
			c_info->name, CHSPEC_CHANNEL(chspec), chspec);
	}
	return chspec;
}

void
acs_parse_chanspec(chanspec_t chanspec, acs_channel_t* chan_ptr)
{
	bzero(chan_ptr, sizeof(acs_channel_t));
	GET_ALL_EXT(chanspec, (uint8 *) chan_ptr);
}

#ifdef ACSD_SEGMENT_CHANIM
int acs_segment_allocate(acs_chaninfo_t *c_info)
{
	if (c_info->segment_chanim && !c_info->ch_avail) {
		c_info->ch_avail = (uint8*) acsd_malloc(WL_NUMCHANNELS * sizeof(uint8));
		c_info->ch_avail_count = WL_NUMCHANNELS;
	}
	return 0;
}
#endif /* ACSD_SEGMENT_CHANIM */

int
acs_build_repeater_stats(acs_chaninfo_t *c_info)
{
	wl_uint32_list_t *list;
	chanspec_t input = 0, c = 0;
	int ret = 0, i, length = 0;
	int count = 0;
	acs_rsi_t *rsi = &c_info->rs_info;

	char data_buf[ACS_SM_BUF_LEN] = {0};

	input |= WL_CHANSPEC_BW_20;

	if (BAND_6G(rsi->band_type)) {
		input |= WL_CHANSPEC_BAND_6G;
	} else if (BAND_5G(rsi->band_type)) {
		input |= WL_CHANSPEC_BAND_5G;
	} else {
		input |= WL_CHANSPEC_BAND_2G;
	}

	ret = acs_get_perband_chanspecs(c_info, input, data_buf, ACS_SM_BUF_LEN);
	ACS_ERR(ret, "failed to get valid chanspec lists");

	list = (wl_uint32_list_t *)&data_buf;
	count = dtoh32(list->count);

	if (!count) {
		ACSD_ERROR("%s: number of valid chanspec is 0\n", c_info->name);
		ret = -1;
		goto cleanup;
	}
	length = (count * sizeof(acs_perchan_stats_t));
	if (c_info->perchan_stats == NULL) {
		c_info->perchan_stats = (acs_perchan_stats_t *)acsd_malloc(length);
		c_info->perchan_count = count;
		for (i = 0; i < count; i++) {
			c = (chanspec_t)dtoh32(list->element[i]);
			c_info->perchan_stats[i].chanspec = c;
		}
	}

cleanup:
	return ret;
}

int
acs_build_candidates(acs_chaninfo_t *c_info, int bw)
{
	wl_uint32_list_t *list;
	chanspec_t input = 0, c = 0;
	int ret = 0, i, j;
	int count = 0;
	ch_candidate_t *candi;
	acs_rsi_t *rsi = &c_info->rs_info;

	char *data_buf;
	data_buf = acsd_malloc(ACS_SM_BUF_LEN);

	if (bw == ACS_BW_320) {
		input |= WL_CHANSPEC_BW_320;
	} else if (bw == ACS_BW_160) {
		input |= WL_CHANSPEC_BW_160;
	} else if (bw == ACS_BW_8080) {
		input |= WL_CHANSPEC_BW_8080;
	} else if (bw == ACS_BW_80) {
		input |= WL_CHANSPEC_BW_80;
	} else if (bw == ACS_BW_40) {
		input |= WL_CHANSPEC_BW_40;
	} else {
		input |= WL_CHANSPEC_BW_20;
	}

	if (BAND_6G(rsi->band_type)) {
		input |= WL_CHANSPEC_BAND_6G;
	} else if (BAND_5G(rsi->band_type)) {
		input |= WL_CHANSPEC_BAND_5G;
	} else {
		input |= WL_CHANSPEC_BAND_2G;
	}

	ret = acs_get_perband_chanspecs(c_info, input, data_buf, ACS_SM_BUF_LEN);

	if (ret < 0)
		ACS_FREE(data_buf);
	ACS_ERR(ret, "failed to get valid chanspec lists");

	list = (wl_uint32_list_t *)data_buf;
	count = dtoh32(list->count);

	if (!count) {
		ACSD_ERROR("%s: number of valid chanspec is 0\n", c_info->name);
		ret = -1;
		goto cleanup;
	}
#ifdef ACSD_SEGMENT_CHANIM
	acs_segment_allocate(c_info);
#endif /* ACSD_SEGMENT_CHANIM */

	ACS_FREE(c_info->candidate[bw]);
	c_info->candidate[bw] = (ch_candidate_t*)acsd_malloc(count * sizeof(ch_candidate_t));
	candi = c_info->candidate[bw];

	ACSD_DEBUG("%s: address of candi: %p\n", c_info->name, candi);
	for (i = 0; i < count; i++) {
		c = (chanspec_t)dtoh32(list->element[i]);
		candi[i].chspec = c;
		candi[i].valid = TRUE;
		candi[i].reason = 0;

		if (acs_is_dfs_chanspec(c_info, candi[i].chspec)) {
			candi[i].is_dfs = TRUE;
			if (!rsi->reg_11h) {
				/* DFS Channels can be used only if 802.11h is enabled */
				candi[i].valid = FALSE;
				candi[i].reason |= ACS_INVALID_DFS_NO_11H;
			}
		} else {
			candi[i].is_dfs = FALSE;
		}

		/* assign weight based on config */
		for (j = 0; j < CH_SCORE_MAX; j++) {
			candi[i].chscore[j].weight = c_info->acs_policy.acs_weight[j];
			ACSD_DEBUG("%s: chanspec: (0x%04x) score: %d, weight: %d\n",
				c_info->name,
				c, candi[i].chscore[j].score, candi[i].chscore[j].weight);
		}
	}
	c_info->c_count[bw] = count;
	c_info->cur_bw = bw;

cleanup:
	free(data_buf);
	return ret;
}

bool
acs_has_valid_candidate(acs_chaninfo_t* c_info, int bw)
{
	int i;
	bool result = FALSE;
	ch_candidate_t* candi = c_info->candidate[bw];

	if (!candi) {
		return result;
	}

	for (i = 0; i < c_info->c_count[bw]; i++) {
		if (candi[i].valid) {
			result = TRUE;
			break;
		}
	}
	ACSD_DEBUG("result: %d\n", result);
	return result;
}

bool
acs_found_chspec_in_list(chanspec_t chspec, chanspec_t *list, uint16 list_len)
{
	int i;

	/* NULL pointer check and chanspec validation */
	if (!list || list_len == 0 || wf_chspec_malformed(chspec)) {
		return FALSE;
	}

	for (i = 0; i < list_len; i++) {
		/* Skip invalid chanspecs in list and compare with chanspec */
		if (wf_chspec_malformed(list[i])) {
			continue;
		}
		if (chspec == list[i]) {
			return TRUE;
		}
	}
	return FALSE;
}

/* Invalidate all channels from selection present in Exclusion list,
 */
void
acs_invalidate_exclusion_channels(ch_candidate_t *candi,
	int count, acs_conf_chspec_t *excl_chans)
{
	int i;

	if (!candi || count <= 0) {
		return;
	}

	for (i = 0; i < count; i++) {
		/* Exclude channels build candidate */
		if (excl_chans && excl_chans->count) {
			if (acs_found_chspec_in_list(candi[i].chspec, excl_chans->clist,
					excl_chans->count)) {
				candi[i].valid = FALSE;
				candi[i].reason |= ACS_INVALID_EXCL;
			}
		}
	}
}

void
acs_invalidate_rep_exclusion_channels(ch_candidate_t *candi,
	int count, acs_conf_chspec_t *excl_chans)
{
	int i;

	if (!candi || count <= 0) {
		return;
	}

	for (i = 0; i < count; i++) {
		/* Exclude channels build candidate */
		if (excl_chans && excl_chans->rep_excl_count) {
			if (acs_found_chspec_in_list(candi[i].chspec, excl_chans->rep_clist,
					excl_chans->rep_excl_count)) {
				candi[i].valid = FALSE;
				candi[i].reason |= ACS_INVALID_EXCL;
			}
		}
	}
}

/* comparing ext20,ext40,ext80 and ext160 with ch, on success return TRUE else FALSE */
static int
acs_check_for_ext(acs_channel_t *chan, int ch)
{
	uint8 *ext_channel = (uint8 *) chan;
	int i;
	bool result = FALSE;
	for (i = 0; i < 16; i++) {
		if (ch == ext_channel[i]) {
			result = TRUE;
			break;
		}
	}
	return result;
}

/* Added new nvram to accept range of channels. If set then, giving low preference
 * to the lower edge, higher edge channels and as well the channels not mentioned in nvram.
 * i.e give preference only to the channels mentioned in nvram
 */
static int
acs_6g_reduce_pref_for_lowrange_highrange_edge_ch(chanspec_t chanspec, int low_range_ch,
		int high_range_ch)
{
	uint16 first_ch, last_ch;
	first_ch = CH_FIRST_20_SB(chanspec);
	last_ch = CH_LAST_20_SB(chanspec);

	if (CHSPEC_IS20(chanspec)) {
		return FALSE;
	} else if (first_ch < low_range_ch && last_ch >= low_range_ch) {
		return TRUE;
	} else if (first_ch <= high_range_ch && last_ch > high_range_ch) {
		return TRUE;
	} else {
		return FALSE;
	}
}

static int
acs_score_round(int score, int div)
{
	double tmp = ((double)score / (double)div) + 0.5;
	return (int)tmp;
}

/*
 * Individual scoring algorithm. It is subject to tuning or customization based on
 * testing results or customer requirement.
 *
 * Due to CS0001228814, bss score calculation has been changed
 * based on channels in the range of BW instead of each control channel based caculation.
 * But some customers want the control channel based calcuation from CS00012358016.
 * So if acs_use_ctrl_chan_bss_score is set to TRUE, bss score will be based on
 * each control channl.
 * It can be controlled by nvram set "wlX_acs_use_ctrl_chan_bss_score".
 */
static int
acs_chan_score_bss(ch_candidate_t* candi, acs_chan_bssinfo_t* bss_info, int ncis,
		acs_chaninfo_t* c_info)
{
	acs_channel_t chan;
	int score = 0, tmp_score = 0, nbssch = 0;
	int i, min, max;
	int ch;
	bool is_ctrl_chan_bss = c_info->acs_use_ctrl_chan_bss_score;

	if (bss_info == NULL) {
		return score;
	}

	acs_parse_chanspec(candi->chspec, &chan);

	for (i = 0; i < ncis; i++) {
		ch = (int)bss_info[i].channel;

		ACSD_DEBUG("nCtrl=%2d nExt20=%2d nExt40=%2d nExt80=%2d nExt160=%2d\n",
			bss_info[i].nCtrl, bss_info[i].nExt20, bss_info[i].nExt40,
			bss_info[i].nExt80, bss_info[i].nExt160);

		if (!is_ctrl_chan_bss) {
			/* bss score is based on channels in the range of BW */
			min = (int) CH_FIRST_20_SB(candi->chspec);
			max = (int) CH_LAST_20_SB(candi->chspec);

			ACSD_DEBUG("ch: %d, min: %d, max: %d\n", ch, min, max);

			if (!(min <= ch && ch <= max)) {
				continue;
			}
		} else {
			ACSD_DEBUG("ch: %d, ctrl chan: %d\n", ch, (int)chan.control);

			/* Only consider ctrl channel */
			if (ch != (int)chan.control) {
				continue;
			}
		}

		tmp_score = bss_info[i].nExt20 + bss_info[i].nExt40;

		if (tmp_score > 0) {
			if ((!CHSPEC_IS20(candi->chspec)) && !CHSPEC_IS6G(candi->chspec) &&
				(nvram_match("acs_no_restrict_align", "0"))) {
				/* mark this candidate invalid if it is not used or is 80MHz */
				candi->valid = FALSE;
				candi->reason = ACS_INVALID_ALIGN;
				break;
			}
		}

		tmp_score = bss_info[i].nCtrl + bss_info[i].nExt20 + bss_info[i].nExt40 +
			bss_info[i].nExt80 + bss_info[i].nExt160;

		score += tmp_score;

		if (!is_ctrl_chan_bss && (tmp_score > 0)) {
			nbssch++;
		}
	}

	if (!is_ctrl_chan_bss && nbssch) {
		score = acs_score_round(score, nbssch);
	}

	ACSD_INFO("candidate: %x, score_bss: %d, nbssch: %d\n", candi->chspec,
		score, nbssch);
	return score;
}

static void
acs_candidate_score_bss(ch_candidate_t *candi, acs_chaninfo_t* c_info)
{
	acs_chan_bssinfo_t* bss_info = c_info->ch_bssinfo;
	int score = 0;
	int ncis = c_info->scan_chspec_list.count;

	score = acs_chan_score_bss(candi, bss_info, ncis, c_info);
	candi->chscore[CH_SCORE_BSS].score = score;
	ACSD_DEBUG("%s: bss score: %d for chanspec 0x%x\n", c_info->name, score, candi->chspec);
}

static void
acs_candidate_score_busy(ch_candidate_t *candi, acs_chaninfo_t* c_info)
{
	wl_chanim_stats_t *ch_stats = c_info->chanim_stats;
	chanim_stats_t *stats = NULL;
	chanspec_t chspec = candi->chspec;
	acs_channel_t chan;
	int i, ch, score = 0, hits = 0;
	bool done = FALSE;
	uint8 *nstats = NULL;
	uint elmt_size = 0;

	acs_parse_chanspec(candi->chspec, &chan);
	if (ch_stats->version == WL_CHANIM_STATS_VERSION_4) {
		elmt_size = sizeof(chanim_stats_t);
	} else {
		ACSD_ERROR("%s: Unsupported ver: %d\n", c_info->name, ch_stats->version);
		return;
	}
	nstats = (uint8 *)ch_stats->stats;
	stats = ch_stats->stats;

	for (i = 0; i < (int)ch_stats->count; i++) {
		ch = CHSPEC_CHANNEL(stats->chanspec);

		if (acs_check_for_ext(&chan, ch)) {
			score += stats->ccastats[CCASTATS_OBSS] +
				stats->ccastats[CCASTATS_NOCTG];
			hits ++;
		}

		/* move to the next element in the list */
		nstats += elmt_size;
		stats = (chanim_stats_t *)nstats;

		if ((hits == 16) || (hits == 8 && !chan.ext160[0]) ||
				(hits == 4 && !chan.ext80[0]) ||
				(hits == 2 && !chan.ext40[0]) || (hits && !chan.ext20)) {
			done = TRUE;
			break;
		}
	}
	if (!done) {
		ACSD_ERROR("%s: busy check failed for chanspec: 0x%x\n", c_info->name, chspec);
		return;
	}

	if (hits) {
		/*
		* if score is less than hits, score is zero.
		* in this case, we need to set 1.
		*/
		if (score && (hits > score)) {
			candi->chscore[CH_SCORE_BUSY].score = 1;
		} else {
			candi->chscore[CH_SCORE_BUSY].score = acs_score_round(score, hits);
		}
	}
	ACSD_DEBUG("%s: busy score: %d, hits:%d for chanspec 0x%x\n", c_info->name,
		score, hits, chspec);
}

static void
acs_candidate_score_intf(ch_candidate_t *candi, acs_chaninfo_t* c_info)
{
	wl_chanim_stats_t *ch_stats = c_info->chanim_stats;
	chanspec_t chspec = candi->chspec;
	chanim_stats_t *stats = NULL;
	acs_channel_t chan;
	int i, ch, score = 0, hits = 0;
	bool done = FALSE;
	uint8 *nstats = NULL;
	uint elmt_size = 0;

	acs_parse_chanspec(chspec, &chan);
	if (ch_stats->version == WL_CHANIM_STATS_VERSION_4) {
		elmt_size = sizeof(chanim_stats_t);
	} else {
		ACSD_ERROR("%s: Unsupported ver: %d\n", c_info->name, ch_stats->version);
		return;
	}
	nstats = (uint8 *)ch_stats->stats;
	stats = ch_stats->stats;

	for (i = 0; i < (int)ch_stats->count; i++) {
		ch = CHSPEC_CHANNEL(stats->chanspec);

		if (acs_check_for_ext(&chan, ch)) {
			score += stats->ccastats[CCASTATS_NOPKT];
			hits ++;
		}

		/* move to the next element in the list */
		nstats += elmt_size;
		stats = (chanim_stats_t *)nstats;

		if ((hits == 16) || (hits == 8 && !chan.ext160[0]) ||
				(hits == 4 && !chan.ext80[0]) ||
				(hits == 2 && !chan.ext40[0]) || (hits && !chan.ext20)) {
			done = TRUE;
			break;
		}
	}
	if (!done) {
		ACSD_ERROR("%s: intf check failed for chanspec: 0x%x\n", c_info->name, chspec);
		return;
	}

	if (hits) {
		/*
		* if score is less than hits, score is zero.
		* in this case, we need to set 1.
		*/
		if (score && (hits > score)) {
			candi->chscore[CH_SCORE_INTF].score = 1;
		} else {
			candi->chscore[CH_SCORE_INTF].score = acs_score_round(score, hits);
		}
	}
	ACSD_DEBUG("%s: intf score: %d, hits:%d for chanspec 0x%x\n", c_info->name,
		score, hits, chspec);
}

static void
acs_candidate_score_intfadj(ch_candidate_t *candi, acs_chaninfo_t* c_info)
{
	wl_chanim_stats_t *ch_stats = c_info->chanim_stats;
	chanim_stats_t *stats = NULL;
	chanspec_t chspec = candi->chspec;
	acs_channel_t chan;
	int i, ch, score = 0;
	int dist, d_weight = 10;
	uint8 *nstats = NULL;
	uint elmt_size = 0;

	acs_parse_chanspec(chspec, &chan);
	if (ch_stats->version == WL_CHANIM_STATS_VERSION_4) {
		elmt_size = sizeof(chanim_stats_t);
	} else {
		ACSD_ERROR("%s: Unsupported ver: %d\n", c_info->name, ch_stats->version);
		return;
	}
	nstats = (uint8 *)ch_stats->stats;
	stats = ch_stats->stats;

	for (i = 0; i < (int)ch_stats->count; i++) {
		ch = CHSPEC_CHANNEL(stats->chanspec);
		ACSD_DEBUG("%s: channel: %d, ch: %d\n", c_info->name, chan.control, ch);

		if (ch != chan.control) {
			dist = ch - chan.control;
			dist = dist > 0 ? dist : dist * -1;
			score += stats->ccastats[CCASTATS_NOPKT] * d_weight / dist;

			ACSD_DEBUG("%s: dist: %d, count: %d, score: %d\n",
					c_info->name,
					dist, stats->ccastats[CCASTATS_NOPKT], score);
			if (chan.ext20 != 0 && ch != chan.ext20) {
				dist = ABS(ch - chan.ext20);
				score += stats->ccastats[CCASTATS_NOPKT]* d_weight / dist;
			}

			ACSD_DEBUG("%s: channel: %d, ch: %d score: %d\n",
					c_info->name,
					chan.control, ch, score);
		}

		/* move to the next element in the list */
		nstats += elmt_size;
		stats = (chanim_stats_t *)nstats;
	}

	candi->chscore[CH_SCORE_INTFADJ].score = score / d_weight;
	ACSD_DEBUG("%s: intf_adj score: %d for chanspec 0x%x\n", c_info->name, score, chspec);
}

static void
acs_candidate_score_fcs(ch_candidate_t *candi, acs_chaninfo_t* c_info)
{
	wl_chanim_stats_t *ch_stats = c_info->chanim_stats;
	chanim_stats_t *stats = NULL;
	chanspec_t chspec = candi->chspec;
	acs_channel_t chan;
	int i, ch, score = 0, hits = 0;
	bool done = FALSE;
	uint8 *nstats = NULL;
	uint elmt_size = 0;

	acs_parse_chanspec(chspec, &chan);
	if (ch_stats->version == WL_CHANIM_STATS_VERSION_4) {
		elmt_size = sizeof(chanim_stats_t);
	} else {
		ACSD_ERROR("%s: Unsupported ver: %d\n", c_info->name, ch_stats->version);
		return;
	}

	nstats = (uint8 *)ch_stats->stats;
	stats = ch_stats->stats;

	for (i = 0; i < (int)ch_stats->count; i++) {
		ch = CHSPEC_CHANNEL(stats->chanspec);

		if (acs_check_for_ext(&chan, ch)) {
			score += stats->ccastats[CCASTATS_NOCTG];
			hits ++;
		}

		/* move to the next element in the list */
		nstats += elmt_size;
		stats = (chanim_stats_t *)nstats;

		if ((hits == 16) || (hits == 8 && !chan.ext160[0]) ||
				(hits == 4 && !chan.ext80[0]) ||
				(hits == 2 && !chan.ext40[0]) || (hits && !chan.ext20)) {
			done = TRUE;
			break;
		}
	}
	if (!done) {
		ACSD_ERROR("%s: fcs check failed for chanspec: 0x%x\n", c_info->name, chspec);
		return;
	}

	if (hits) {
		/*
		* if score is less than hits, score is zero.
		* in this case, we need to set 1.
		*/
		if (score && (hits > score)) {
			candi->chscore[CH_SCORE_FCS].score = 1;
		} else {
			candi->chscore[CH_SCORE_FCS].score = acs_score_round(score, hits);
		}
	}
	ACSD_DEBUG("%s: fcs score: %d, hits:%d for chanspec 0x%x\n", c_info->name,
		score, hits, chspec);
}

static acs_record_t*
acs_get_latest_acs_record_of_ch(acs_chaninfo_t *c_info, chanspec_t chspec)
{
	chanim_info_t *ch_info = c_info->chanim_info;
	uint8 idx;
	int i;

	if (!ch_info) {
		return NULL;
	}

	idx = chanim_mark(ch_info).record_idx;

	for (i = 0; i < ACS_MAX_RECORD; i++) {
		if (ch_info->record[idx].valid && ch_info->record[idx].selected_chspc == chspec) {
			return &ch_info->record[idx];
		}
		idx = (idx > 0) ? (idx - 1) : (ACS_MAX_RECORD - 1);
	}

	return NULL;
}

#define ACS_RECENT_DEPRIO_SECS	3600	/* deprioritize for channels used in the recent hour only */
#define ACS_RECENT_DEPRIO_STEP	(ACS_RECENT_DEPRIO_SECS / 10)

static void
acs_candidate_score_age(ch_candidate_t *candi, acs_chaninfo_t* c_info)
{
	int score = 0;
	uint age = 0;
	acs_record_t *rec = acs_get_latest_acs_record_of_ch(c_info, candi->chspec);

	if (!c_info->acs_restart && rec) {
		uint now = (uint) time(NULL);
		age = now - rec->timestamp;
		/* if the chspec was used recently, lower its rank (increase chscore) */
		if (age < ACS_RECENT_DEPRIO_SECS) {
			score = 1 + ((ACS_RECENT_DEPRIO_SECS - age) / ACS_RECENT_DEPRIO_STEP);
		}
	}
	candi->chscore[CH_SCORE_DFS].score += score;
	ACSD_INFO("%s: DFS+age score: %d chanspec 0x%04x, age:%ds (restart:%d)\n",
		c_info->name, score, candi->chspec, age, c_info->acs_restart);
}

static void
acs_candidate_score_dfs(ch_candidate_t *candi, acs_chaninfo_t* c_info)
{
	bool is_eu = c_info->country_is_dfs_etsi;	/* is in DFS_EU, DFS_UK, DFS_BR */
	bool is_dfs = acs_is_dfs_chanspec(c_info, candi->chspec);	/* is DFS/radar ch */
	int score = 0;
	bool allow_uncleared_dfs_ch = c_info->acs_allow_uncleared_dfs_ch;

	if (!CHSPEC_IS5G(candi->chspec) || allow_uncleared_dfs_ch) {
		goto score_dfs_end;
	}

	if (is_eu) { /* ETSI/EDCRS_EU/Europe */
		bool is_we = FALSE; /* is TDWR (weather radar channel) */
		if (is_dfs) {
			/* Increase priority to weather radar channels if already cleared before */
			is_we = acs_is_dfs_weather_chanspec(c_info, candi->chspec) &&
				ACS_CHINFO_IS_UNCLEAR(acs_get_chanspec_info(c_info,
					candi->chspec));
		}
		score = 3 - (1 + is_dfs - 3 * is_we);
	} else { /* FCC/US */
		score = 2 - (is_dfs);
	}

score_dfs_end:
	candi->chscore[CH_SCORE_DFS].score = score;
	ACSD_INFO("%s: DFS score is %d chanspec 0x%x\n", c_info->name, score, candi->chspec);

	acs_candidate_score_age(candi, c_info);
}

static void
acs_candidate_score_chidx_pref(ch_candidate_t *candi, acs_chaninfo_t* c_info)
{
	int acs_chan_idx_score = 0;

	if (!candi) {
		return;
	}

	acs_chan_idx_score = (wf_chspec_ctlchan(candi->chspec)) / 8;
	candi->chscore[CH_SCORE_CHIDX].score = acs_chan_idx_score;
	ACSD_INFO("%s: CHIDX score is %d chanspec 0x%x\n", c_info->name, acs_chan_idx_score,
			candi->chspec);
}

static void
acs_candidate_score_txpwr(acs_chaninfo_t* c_info, ch_candidate_t *candi, int bw, int count)
{
	int i = 0, j = 0, score;
	chanspec_t chanspec = 0;
	char chspec_str[CHANSPEC_STR_LEN];
	bool is_eu, is_hp;
	ch_candidate_t *current, *candidate;

	if (!candi) {
		return;
	}

	if (c_info->fallback_legacy_txpwr || (c_info->txpwr_params == NULL)) {
		if (count == ACS_TXPWR_COUNT_ONE) {
			goto txpwr_count_one_legacy;
		}
		for (i = 0; i < c_info->c_count[bw]; i++) {
txpwr_count_one_legacy:
			is_eu = c_info->country_is_dfs_etsi;	/* is in DFS_EU, DFS_UK, DFS_BR */
			is_hp = !ACS_IS_LOW_POW_CH(wf_chspec_ctlchan(candi[i].chspec),
					is_eu);		/* is high power ch */
			score = 0;

			if (is_eu) { /* ETSI/EDCRS_EU/Europe */
				/* Order of preference DFS high power, DFS low power,
				 * low power channel, weather
				 */
				score = 3 - (1 + is_hp);
			} else { /* FCC/US */
				/* order of preference High power (DFS/non), DFS, low power
				 * non-DFS channels
				 */
				score = 2 - (2 * is_hp);
			}

			if (!candi[i].valid) {
				continue;
			}

			if (candi[i].chscore[CH_SCORE_TXPWR].weight) {
				candi[i].chscore[CH_SCORE_TXPWR].score = score;
				ACSD_DEBUG("%s: txpower score is %d chanspec 0x%x\n", c_info->name,
						score, candi[i].chspec);
			}
			if (count == ACS_TXPWR_COUNT_ONE)
				return;
		}
	} else {
		if (count == ACS_TXPWR_COUNT_ONE) {
			goto txpwr_count_one;
		}
		for (i = 0; i < c_info->c_count[bw]; i++) {
txpwr_count_one:
			if (!candi[i].valid) {
				continue;
			}

			for (j = 0; j < (int)c_info->txpwr_params->count; j++) {
				uint8 sub_ch;
				int k = 0;

				if (candi[i].chspec != c_info->txpwr_params->txpwr[j].chanspec ||
						!candi[i].chscore[CH_SCORE_TXPWR].weight) {
					continue;
				}
				chanspec = c_info->txpwr_params->txpwr[j].chanspec;
				candi[i].chscore[CH_SCORE_TXPWR].score = ACS_MAX_TXPWR -
					(c_info->txpwr_params->txpwr[j].txpwr_max / 4);
				if (bw == 0) {
					goto candi_done; /* nothing more for 20MHz chanspecs */
				}

				/* if bw > 20MHz halve the contribution to the score at full bw */
				candi[i].chscore[CH_SCORE_TXPWR].score /= 2;

				/* other half of the score is contributed by 20MHz sub-channels */
				FOREACH_20_SB(chanspec, sub_ch) {
					for (k = 0; k < (int)c_info->txpwr_params->count; k++) {
						chanspec_t k_chsp = c_info->txpwr_params->txpwr[k].
							chanspec;
						if (CHSPEC_BW(k_chsp) != WL_CHANSPEC_BW_20 ||
							(sub_ch != wf_chspec_ctlchan(k_chsp))) {
							continue;
						}
						candi[i].chscore[CH_SCORE_TXPWR].score +=
							(ACS_MAX_TXPWR - (c_info->txpwr_params->
								txpwr[k].txpwr_max / 4)) / (bw+2);
						break;
					}
				}
candi_done:
				ACSD_DEBUG("%s: txpower score is %d chanspec 0x%x\n",
						c_info->name,
						candi[i].chscore[CH_SCORE_TXPWR].score,
						candi[i].chspec);
				if (acsd_debug_level & ACSD_DEBUG_DETAIL) {
					wf_chspec_ntoa(chanspec, chspec_str);
				}

				ACSD_DEBUG("%s\t%s\t(0x%04x)\t%2d.%02d(dbm)\n",
						c_info->name, chspec_str, chanspec,
						c_info->txpwr_params->txpwr[j].txpwr_max / 4,
						c_info->txpwr_params->txpwr[j].txpwr_max % 4);
				break;
			}
			if (candi[i].chscore[CH_SCORE_TXPWR].weight &&
				!candi[i].chscore[CH_SCORE_TXPWR].score) {
				candi[i].chscore[CH_SCORE_TXPWR].score = ACS_MAX_TXPWR -
					ACS_TXPWR_DEFAULT;
			}
			if (count == ACS_TXPWR_COUNT_ONE)
			{
				goto txpwr_pref;
			}
		}
		if (c_info->fallback_to_txpwr_max || BAND_6G(c_info->rs_info.band_type)) {
			ACSD_INFO("%s: consider only txpwr max values\n", c_info->name);
			goto txpwr_pref;
		}
		for (i = 0; i < c_info->c_count[bw]; i++) {
			if (!candi[i].valid) {
				continue;
			}
			if (!candi[i].chscore[CH_SCORE_TXPWR].weight) {
				continue;
			}
			current = &candi[i];
			for (j = i+1; j < c_info->c_count[bw]; j++) {
				int ch;
				candidate = &candi[j];
				if ((current->chscore[CH_SCORE_TXPWR].score ==
					candidate->chscore[CH_SCORE_TXPWR].score) ||
					(current->chscore[CH_SCORE_TXPWR].score <
					candidate->chscore[CH_SCORE_TXPWR].score)) {
					ch = wf_chspec_ctlchan(candidate->chspec);
					if (ch == CHSPEC_CHANNEL(c_info->reg_txpwr_params->
							reg_txpwr[j].chanspec)) {
						candidate->chscore[CH_SCORE_TXPWR].score =
						ACS_MAX_TXPWR -
						(c_info->reg_txpwr_params->reg_txpwr[j].reg_txpwr);
						current->chscore[CH_SCORE_TXPWR].score =
						ACS_MAX_TXPWR -
						(c_info->reg_txpwr_params->reg_txpwr[i].reg_txpwr);
						continue;
					}
				}
			}
		}
txpwr_pref:
		if (BAND_6G(c_info->rs_info.band_type)) {
			for (i = 0; i < c_info->c_count[bw]; i++) {
				if (!candi[i].valid) {
					continue;
				}
				if (!candi[i].chscore[CH_SCORE_TXPWR].weight) {
					continue;
				}
				if (!c_info->acs_6g_pref_ch_low_range ||
						!c_info->acs_6g_pref_ch_high_range) {
					continue;
				}

				/* Giving less preference to the channels not mentioned
				 * in nvram(i.e wl<x>_acs_6g_pref_chan_range ="low_range
				 *  high_range") and hence adding extra score to avoid getting
				 * selected(by using if condition).
				 */
				if (c_info->acs_6g_pref_ch_low_range >
					wf_chspec_ctlchan(candi[i].chspec) ||
					c_info->acs_6g_pref_ch_high_range <
					wf_chspec_ctlchan(candi[i].chspec)) {
						candi[i].chscore[CH_SCORE_TXPWR].score +=
							ACS_6G_PREF_TXPWR_LIMIT;
				} else {
					if (acs_6g_reduce_pref_for_lowrange_highrange_edge_ch(
						candi[i].chspec, c_info->acs_6g_pref_ch_low_range,
						c_info->acs_6g_pref_ch_high_range)) {
						/* Giving less preference to band edge channels
						 * i.e if starting or ending range channel
						 * mentioned in nvram mixes with other side bands
						 * of channels not mentioned in nvram.
						 */
						candi[i].chscore[CH_SCORE_TXPWR].score +=
							ACS_6G_PREF_TXPWR_LIMIT;
					}
				}

				if (count == ACS_TXPWR_COUNT_ONE) {
					break;
				}
			}
		}
	}
}

bool
acs_candidate_current_channel_is_lowpower(acs_chaninfo_t* c_info)
{
	int i, bw = ACS_BW_20;
	unsigned int cur_chan_txpwr = ACS_MAX_TXPWR;
	acs_rsi_t *rsi = &c_info->rs_info;
	bool is_eu = c_info->country_is_dfs_etsi;	/* is in DFS_EU, DFS_UK, DFS_BR */
	ch_candidate_t *candidate;

	if (!CHSPEC_IS5G(c_info->cur_chspec) || !is_eu) {
		return FALSE;
	}

	if (WL_BW_CAP_320MHZ(rsi->bw_cap)) {
		bw = ACS_BW_320;
	} else if (WL_BW_CAP_160MHZ(rsi->bw_cap)) {
		bw = ACS_BW_160;
	} else if (WL_BW_CAP_80MHZ(rsi->bw_cap)) {
		bw = ACS_BW_80;
	} else if (WL_BW_CAP_40MHZ(rsi->bw_cap)) {
		bw = ACS_BW_40;
	}

check_bw:
	if (!c_info->candidate[bw]) {
		if (bw != ACS_BW_20) {
			bw = bw - 1;
			goto check_bw;
		}
	}

	/* Check txpwr only if valid candidates */
	if (c_info->candidate[bw]) {
		for (i = 0; i < c_info->c_count[bw]; i++) {
			candidate = &c_info->candidate[bw][i];
			if (candidate->chspec == c_info->cur_chspec) {
				cur_chan_txpwr = candidate->chscore[CH_SCORE_TXPWR].score;
				break;
			}
		}
		for (i = 0; i < c_info->c_count[bw]; i++) {
			candidate = &c_info->candidate[bw][i];
			if (c_info->cur_chspec == candidate->chspec) {
				continue;
			}
			if (cur_chan_txpwr > (unsigned int)candidate->chscore[CH_SCORE_TXPWR].score) {
				return TRUE;
			}
		}
	}
	return FALSE;
}

/* check candidate channel is highpower channel (only EU) */
bool acs_candidate_selected_channel_is_highpower(acs_chaninfo_t* c_info) {
	int i, bw = ACS_BW_20;
	unsigned int sel_chan_txpwr_score = 0;
	acs_rsi_t *rsi = &c_info->rs_info;
	bool is_eu = c_info->country_is_dfs_etsi; /* is in DFS_EU, DFS_UK, DFS_BR */
	ch_candidate_t *candidate = NULL;

	if (!CHSPEC_IS5G(c_info->cur_chspec) || !is_eu || c_info->fallback_legacy_txpwr) {
		return FALSE;
	}

	if (WL_BW_CAP_160MHZ(rsi->bw_cap)) {
		bw = ACS_BW_160;
	} else if (WL_BW_CAP_80MHZ(rsi->bw_cap)) {
		bw = ACS_BW_80;
	} else if (WL_BW_CAP_40MHZ(rsi->bw_cap)) {
		bw = ACS_BW_40;
	}
check_bw:
	if (!c_info->candidate[bw]) {
		bw = bw - 1;
		goto check_bw;
	}

	for (i = 0; i < c_info->c_count[bw]; i++) {
		candidate = &c_info->candidate[bw][i];
		if (c_info->selected_chspec == candidate->chspec) {
			sel_chan_txpwr_score = candidate->chscore[CH_SCORE_TXPWR].score;
			break;
		}
	}
	for (i = 0; i < c_info->c_count[bw]; i++) {
		candidate = &c_info->candidate[bw][i];
		if (c_info->selected_chspec == candidate->chspec) {
			continue;
		}
		if (sel_chan_txpwr_score < (uint)candidate->chscore[CH_SCORE_TXPWR].score) {
			return TRUE;
		}
	}
	return FALSE;
}

static void
acs_candidate_score_bgnoise(ch_candidate_t *candi, acs_chaninfo_t* c_info)
{
	wl_chanim_stats_t *ch_stats = c_info->chanim_stats;
	chanim_stats_t *stats = NULL;
	chanspec_t chspec = candi->chspec;
	acs_channel_t chan;
	int i, ch, score = 0, hits = 0;
	bool done = FALSE;
	uint8 *nstats = NULL;
	uint elmt_size = 0;

	acs_parse_chanspec(chspec, &chan);
	if (ch_stats->version == WL_CHANIM_STATS_VERSION_4) {
		elmt_size = sizeof(chanim_stats_t);
	} else {
		ACSD_ERROR("%s: Unsupported ver: %d\n", c_info->name, ch_stats->version);
		return;
	}
	nstats = (uint8 *)ch_stats->stats;
	stats = ch_stats->stats;

	for (i = 0; i < (int)ch_stats->count; i++) {
		ch = CHSPEC_CHANNEL(stats->chanspec);

		if (acs_check_for_ext(&chan, ch)) {
			if (stats->bgnoise && stats->bgnoise > ACS_BGNOISE_BASE) {
				score += MIN(10, stats->bgnoise - ACS_BGNOISE_BASE);
			}
			hits ++;
		}

		/* move to the next element in the list */
		nstats += elmt_size;
		stats = (chanim_stats_t *)nstats;

		if ((hits == 16) || (hits == 8 && !chan.ext160[0]) ||
				(hits == 4 && !chan.ext80[0]) ||
				(hits == 2 && !chan.ext40[0]) || (hits && !chan.ext20)) {
			done = TRUE;
			break;
		}
	}
	if (!done) {
		ACSD_ERROR("%s: bgnoise check failed for chanspec: 0x%x\n", c_info->name, chspec);
		return;
	}
	if (hits) {
	   /*
		* if score is less than hits, score is zero.
		* in this case, we need to set 1.
		*/
		if (score && (hits > score)) {
			candi->chscore[CH_SCORE_BGNOISE].score = 1;
		} else {
			candi->chscore[CH_SCORE_BGNOISE].score = acs_score_round(score, hits);
		}
	}
	ACSD_DEBUG("%s: bgnoise score: %d, hits:%d for chanspec 0x%x\n", c_info->name,
		score, hits, chspec);
}

static void
acs_candidate_score_total(ch_candidate_t *candi, acs_chaninfo_t* c_info)
{
	int i, total;
	ch_score_t *score_p;

	total = 0;
	score_p = candi->chscore;

	for (i = 0; i < CH_SCORE_TOTAL; i++) {
		total += score_p[i].score * score_p[i].weight;
	}

	if (BAND_5G(c_info->rs_info.band_type) && c_info->txop_weight) {
		total += score_p[CH_SCORE_TXOP].score * c_info->txop_weight;
	} else {
		total += score_p[CH_SCORE_TXOP].score * score_p[CH_SCORE_TXOP].weight;
	}
	/* Calculate DFS/age score seperately */
	if (score_p[CH_SCORE_DFS].weight) {
		total += score_p[CH_SCORE_DFS].score * score_p[CH_SCORE_DFS].weight;
	}
	if (c_info->acs_6g_pref_lower_chanspec && score_p[CH_SCORE_CHIDX].weight) {
		total += score_p[CH_SCORE_CHIDX].score * score_p[CH_SCORE_CHIDX].weight;
	}
	for (i = CH_SCORE_MAX-3; i < CH_SCORE_MAX-1; i++)
		total += score_p[i].score * score_p[i].weight;

	score_p[CH_SCORE_TOTAL].score = total;
}

static void
acs_candidate_score_cns(ch_candidate_t *candi, acs_chaninfo_t* c_info)
{
	wl_chanim_stats_t *ch_stats = c_info->chanim_stats;
	chanim_stats_t *stats = NULL;
	chanspec_t chspec = candi->chspec;
	acs_channel_t chan;
	int i, ch, score = 0, max_score = -200, hits = 0;
	uint8 *nstats = NULL;
	uint elmt_size = 0;

	/*
	 * Check ch_stats to handle rare crash occurence due to ch_stats being NULL.
	 */
	if (!ch_stats) {
		ACSD_ERROR("%s: No chanim_stats available to calculate CNS scores\n",
			c_info->name);
		return;
	}

	acs_parse_chanspec(chspec, &chan);
	if (ch_stats->version == WL_CHANIM_STATS_VERSION_4) {
		elmt_size = sizeof(chanim_stats_t);
	} else {
		ACSD_ERROR("%s: Unsupported ver: %d\n", c_info->name, ch_stats->version);
		return;
	}
	nstats = (uint8 *)ch_stats->stats;
	stats = ch_stats->stats;

	for (i = 0; i < (int)ch_stats->count; i++) {
		ch = CHSPEC_CHANNEL(stats->chanspec);

		if (acs_check_for_ext(&chan, ch)) {
			score = stats->bgnoise;
			score += chanim_txop_to_noise(stats->ccastats[CCASTATS_TXOP]);
			hits ++;
			max_score = MAX(max_score, score);
		}

		/* move to the next element in the list */
		nstats += elmt_size;
		stats = (chanim_stats_t *)nstats;

		if ((hits == 16) || (hits == 8 && !chan.ext160[0]) ||
				(hits == 4 && !chan.ext80[0]) ||
				(hits == 2 && !chan.ext40[0]) || (hits && !chan.ext20)) {
			break;
		}
	}

	/*
	 * Calculate the CNS based on the noise on any valid 20MHz subchannel of a 40 or 80MHz
	 * channel. NOTE that setting CNS=0 is a high noise value and effectively invalidates
	 * the channel. Only set CNS=0 if all the 20MHz subchannels are excluded.
	 */
	if (!hits) {
		ACSD_ERROR("%s: knoise check failed for chanspec: 0x%x\n", c_info->name, chspec);
		return;
	}
	candi->chscore[CH_SCORE_CNS].score = max_score;
	ACSD_INFO("%s: Composite Noise Score (CNS): %d for chanspec 0x%x\n", c_info->name,
		max_score, chspec);
}

/* This function is used to determine whether the current channel is an adjacent channel
* to the candidate channel
*/
static bool
acs_check_adjacent_bss(acs_chaninfo_t *c_info, int ch, int channel_lower,
	int channel_higher)
{
	bool ret = FALSE;
	if (BAND_2G(c_info->rs_info.band_type)) {
		if ((ch == (int)(channel_lower + (CH_20MHZ_APART + CH_5MHZ_APART))) ||
			(ch == (int)(channel_lower - (CH_20MHZ_APART + CH_5MHZ_APART)))) {
			ret = TRUE;
		}
	} else {
		if ((ch == (int)(channel_lower - CH_20MHZ_APART)) ||
			(ch == (int)(channel_higher + CH_20MHZ_APART))) {
			ret = TRUE;
		}
	}
	return ret;
}

static void
acs_candidate_adjacent_bss(ch_candidate_t *candi, acs_chaninfo_t* c_info)
{
	acs_chan_bssinfo_t* bss_info = c_info->ch_bssinfo;
	int i, ch, adjbss = 0;
	int ncis = c_info->scan_chspec_list.count;
	acs_channel_t chan;
	bool add_to_bss_check = FALSE;
	uint8 channel_sb_lower, channel_sb_upper;

	if (bss_info == NULL) {
		return;
	}

	acs_parse_chanspec(candi->chspec, &chan);

	if (CHSPEC_IS320(candi->chspec)) {
		channel_sb_lower = LLLLL_20_SB_320(CHSPEC_CHANNEL(candi->chspec));
		channel_sb_upper = LUUUU_20_SB_320(CHSPEC_CHANNEL(candi->chspec));
	} else if (CHSPEC_IS160(candi->chspec)) {
		channel_sb_lower = LLL_20_SB_160(CHSPEC_CHANNEL(candi->chspec));
		channel_sb_upper = UUU_20_SB_160(CHSPEC_CHANNEL(candi->chspec));
	} else if (CHSPEC_IS8080(candi->chspec)) {
		channel_sb_lower = LLL_20_SB_8080(CHSPEC_CHANNEL(candi->chspec));
		channel_sb_upper = LUU_20_SB_8080(CHSPEC_CHANNEL(candi->chspec));
	} else if (CHSPEC_IS80(candi->chspec)) {
		channel_sb_lower = LL_20_SB(CHSPEC_CHANNEL(candi->chspec));
		channel_sb_upper = UU_20_SB(CHSPEC_CHANNEL(candi->chspec));
	} else if (CHSPEC_IS40(candi->chspec)) {
		channel_sb_lower = LOWER_20_SB(CHSPEC_CHANNEL(candi->chspec));
		channel_sb_upper = UPPER_20_SB(CHSPEC_CHANNEL(candi->chspec));
	} else {
		channel_sb_lower = channel_sb_upper = CHSPEC_CHANNEL(candi->chspec);
	}

	for (i = 0; i < ncis; i++) {
		ch = (int)bss_info[i].channel;
		if (BAND_2G(c_info->rs_info.band_type)) {
			if (CHSPEC_SB_LOWER(candi->chspec)) {
				add_to_bss_check =
					acs_check_adjacent_bss(c_info, ch, channel_sb_lower, 0);
			} else {
				add_to_bss_check =
					acs_check_adjacent_bss(c_info, ch, channel_sb_upper, 0);
			}
		} else {
			add_to_bss_check = acs_check_adjacent_bss(c_info, ch,
				channel_sb_lower, channel_sb_upper);
			if (CHSPEC_IS8080(candi->chspec)) {
				uint8 chan2_sb_lower, chan2_sb_upper;

				chan2_sb_lower = ULL_20_SB_8080(
						CHSPEC_CHANNEL(candi->chspec));
				chan2_sb_upper = UUU_20_SB_8080(
						CHSPEC_CHANNEL(candi->chspec));
				add_to_bss_check |= acs_check_adjacent_bss(
						c_info, ch, chan2_sb_lower, chan2_sb_upper);
			}
		}

		if (add_to_bss_check) {
			adjbss += bss_info[i].nCtrl;
			adjbss += bss_info[i].nExt20 + bss_info[i].nExt40 +
				bss_info[i].nExt80 + bss_info[i].nExt160;
		}
	}

	candi->chscore[CH_SCORE_ADJ].score = adjbss;
	ACSD_5G("%s: adjacent bss score: %d for chanspec 0x%x\n", c_info->name,
		adjbss, candi->chspec);
}

int acs_return_nof_punc_sb_based_on_cur_chspec(acs_chaninfo_t *c_info, acs_channel_t *chan)
{
	int ch, no_of_punct_sb = 0;

	ch = CHSPEC_CHANNEL(wf_chspec_primary20_chspec(c_info->punct_chspec));

	if (acs_check_for_ext(chan, ch)) {
		no_of_punct_sb = __builtin_popcount(c_info->sbrssi_bmap);
	}
	return no_of_punct_sb;
}

static void
acs_candidate_score_txop(ch_candidate_t *candi, acs_chaninfo_t* c_info)
{
	wl_chanim_stats_t *ch_stats = c_info->chanim_stats;
	chanim_stats_t *stats = NULL;
	chanspec_t chspec = candi->chspec;
	acs_channel_t chan;
	int i, ch, score = 0, hits = 0;
	bool done = FALSE, is_punctured = FALSE;
	uint8 *nstats = NULL;
	uint elmt_size = 0, no_of_valid_chans = 0;
	int no_of_punct_sb = 0;

	acs_parse_chanspec(candi->chspec, &chan);
	if (ch_stats->version == WL_CHANIM_STATS_VERSION_4) {
		elmt_size = sizeof(chanim_stats_t);
	} else {
		ACSD_ERROR("%s: Unsupported ver: %d\n", c_info->name, ch_stats->version);
		return;
	}
	nstats = (uint8 *)ch_stats->stats;
	stats = ch_stats->stats;

	for (i = 0; i < (int)ch_stats->count; i++) {
		ch = CHSPEC_CHANNEL(stats->chanspec);

		if (acs_check_for_ext(&chan, ch)) {
			/* busy/unable-to-tx time */
			if (acs_is_dfs_chanspec(c_info, stats->chanspec) &&
				!acs_dfs_channel_is_usable(c_info, stats->chanspec)) {
				is_punctured = TRUE;
			}

#ifdef ACSD_SEGMENT_CHANIM
			if (c_info->ch_avail && c_info->ch_avail_count > i) {
				score = MAX(score, 100 - c_info->ch_avail[i]);
			} else
#endif /* ACSD_SEGMENT_CHANIM */
			{
				score = MAX(score, 100 - stats->ccastats[CCASTATS_TXOP] -
						stats->ccastats[CCASTATS_INBSS] -
						stats->ccastats[CCASTATS_TXDUR]);

			}
			hits ++;
			if (!is_punctured) {
				no_of_valid_chans++;
			}
		}

		is_punctured = FALSE;
		/* move to the next element in the list */
		nstats += elmt_size;
		stats = (chanim_stats_t *)nstats;

		if ((hits == 16) || (hits == 8 && !chan.ext160[0]) ||
				(hits == 4 && !chan.ext80[0]) ||
				(hits == 2 && !chan.ext40[0]) || (hits && !chan.ext20)) {
			done = TRUE;
			break;
		}
	}

	if (c_info->eht_punct_features) {
		if (c_info->cur_bw < (ACS_BW_MAX - 1)) {
			score += ((hits - no_of_valid_chans) * (15 - 3 * c_info->cur_bw));
		}
		no_of_punct_sb = acs_return_nof_punc_sb_based_on_cur_chspec(c_info, &chan);
		if (no_of_punct_sb) {
			no_of_valid_chans = (hits - no_of_punct_sb);
			score += ((hits - no_of_valid_chans) * (15 - 3 * c_info->cur_bw));
		}
	}

	if (done) {
		candi->chscore[CH_SCORE_TXOP].score = score;
	} else {
		ACSD_ERROR("%s: txop check failed for chanspec: 0x%x\n", c_info->name, chspec);
		return;
	}

	ACSD_DEBUG("%s: txop score: %d for chanspec 0x%x\n", c_info->name,
		candi->chscore[CH_SCORE_TXOP].score, chspec);
}

static void
acs_candidate_score_repbss(ch_candidate_t* candi, acs_chaninfo_t* c_info)
{
	chanspec_t chspec = candi->chspec;
	acs_channel_t chan;
	int i, ch, score = 0, control;

	if (!c_info->perchan_stats) {
		return;
	}
	acs_parse_chanspec(chspec, &chan);
	for (i = 0; i < c_info->perchan_count; i++) {
		ch = CHSPEC_CHANNEL(c_info->perchan_stats[i].chanspec);
		control = (int)chan.control;

		if (ch == control) {
			score = c_info->perchan_stats[i].rep_nbr_nctrl +
				c_info->perchan_stats[i].rep_nbr_next20 +
				c_info->perchan_stats[i].rep_nbr_next40 +
				c_info->perchan_stats[i].rep_nbr_next80 +
				c_info->perchan_stats[i].rep_nbr_next160;
			break;
		}
	}

	candi->chscore[CH_SCORE_REPBSS].score = score;
	ACSD_DEBUG("ifname: %s rep-bss score is %d chspec:0x%x\n", c_info->name,
		candi->chscore[CH_SCORE_REPBSS].score, chspec);
}

static void
acs_candidate_score_reptxop(ch_candidate_t* candi, acs_chaninfo_t* c_info)
{
	chanspec_t chspec = candi->chspec;
	acs_channel_t chan;
	int i, ch, score = 0, hits = 0;
	bool done = FALSE;

	if (!c_info->perchan_stats) {
		return;
	}
	acs_parse_chanspec(chspec, &chan);
	for (i = 0; i < c_info->perchan_count; i++) {
		ch = CHSPEC_CHANNEL(c_info->perchan_stats[i].chanspec);

		if (acs_check_for_ext(&chan, ch)) {
			score = MAX(score, c_info->perchan_stats[i].rep_nbr_util);
			hits ++;
		}
		if ((hits == 16) || (hits == 8 && !chan.ext160[0]) ||
				(hits == 4 && !chan.ext80[0]) ||
				(hits == 2 && !chan.ext40[0]) || (hits && !chan.ext20)) {
			done = TRUE;
			break;
		}
	}

	if (done) {
		candi->chscore[CH_SCORE_REPTXOP].score = score;
	}
	ACSD_DEBUG("ifname: %s rep-txop score is %d chspec is 0x%x\n", c_info->name,
			candi->chscore[CH_SCORE_REPTXOP].score, chspec);
}

int
acs_get_channel_weight(acs_chaninfo_t* c_info, chanspec_t chspec)
{
	int i;
	uint8* ch_list = c_info->channel_weights.ch_list;
	int16 *wt_list = c_info->channel_weights.wt_list;
	uint8 channel = wf_chspec_ctlchan(chspec);

	for (i = 0; i < c_info->channel_weights.count; i++) {
		if (ch_list[i] == channel)
			break;
	}
	if (i == c_info->channel_weights.count) {
		/* If no channel weight specified, use default 1x value */
		return 1;
	} else {
		return wt_list[i];
	}
}

static void
acs_candidate_score_channel_weight(ch_candidate_t *candi, acs_chaninfo_t* c_info)
{
	int16 channel_weight;
	ch_score_t *score_p = candi->chscore;

	/* Recalculate total score if channel weights enabled */
	if (c_info->channel_weights.count) {
		channel_weight = acs_get_channel_weight(c_info, candi->chspec);
		if (!channel_weight) {
			/* Mark as excluded if channel weight == 0 */
			candi->valid = FALSE;
			candi->reason |= ACS_INVALID_EXCL;
		} else {
			/* Multiply total score by complement of channel weight %
			 * complement = 101 - channel weight %, as lowest is
			 * preferred score
			 */
			score_p[CH_SCORE_CHWT].score = score_p[CH_SCORE_TOTAL].score *
				(101 - channel_weight) / 100;
		}
	}
}

static void
acs_fill_score(acs_chaninfo_t* c_info, ch_candidate_t* candi)
{
	ch_score_t *score_p = candi->chscore;

	/* calculate the score for each factor */
	if (score_p[CH_SCORE_BSS].weight) {
		acs_candidate_score_bss(candi, c_info);
	}

	if (score_p[CH_SCORE_BUSY].weight) {
		acs_candidate_score_busy(candi, c_info);
	}

	if (score_p[CH_SCORE_INTF].weight) {
		acs_candidate_score_intf(candi, c_info);
	}

	if (score_p[CH_SCORE_INTFADJ].weight) {
		acs_candidate_score_intfadj(candi, c_info);
	}

	if (score_p[CH_SCORE_FCS].weight) {
		acs_candidate_score_fcs(candi, c_info);
	}

	if (score_p[CH_SCORE_BGNOISE].weight) {
		acs_candidate_score_bgnoise(candi, c_info);
	}

	if (score_p[CH_SCORE_TXOP].weight ||
			(BAND_5G(c_info->rs_info.band_type) && c_info->txop_weight)) {
		acs_candidate_score_txop(candi, c_info);
	}

	acs_candidate_score_cns(candi, c_info);

	if (score_p[CH_SCORE_ADJ].weight) {
		acs_candidate_adjacent_bss(candi, c_info);
	}

	if (score_p[CH_SCORE_DFS].weight) {
		acs_candidate_score_dfs(candi, c_info);
	}

	if (c_info->acs_6g_pref_lower_chanspec && score_p[CH_SCORE_CHIDX].weight) {
		acs_candidate_score_chidx_pref(candi, c_info);
	}
	if (!acs_is_initial_selection(c_info)) {
		if (score_p[CH_SCORE_REPBSS].weight) {
			acs_candidate_score_repbss(candi, c_info);
		}

		if (score_p[CH_SCORE_REPTXOP].weight) {
			acs_candidate_score_reptxop(candi, c_info);
		}
	}

	acs_candidate_score_total(candi, c_info);
	acs_candidate_score_channel_weight(candi, c_info);
}

static void
acs_get_txpwr_score(acs_chaninfo_t* c_info, ch_candidate_t *candi, int bw)
{
	ch_candidate_t* candi_local = NULL;
	int i;

	for (i = 0; i < c_info->c_count[bw]; i++) {
		candi_local = &c_info->candidate[bw][i];
		if (!candi_local || !candi_local->valid) {
			continue;
		}
		if (candi_local->chspec == candi->chspec) {
			candi->chscore[CH_SCORE_TXPWR].score =
				candi_local->chscore[CH_SCORE_TXPWR].score;
			break;
		}
	}
}
/* given a chanspec returns its total score */
static int
acs_get_ch_score(acs_chaninfo_t* c_info, chanspec_t chspec, int bw)
{
	ch_candidate_t candi = {0};
	int i;

	candi.chspec = chspec;
	candi.valid = TRUE;
	candi.is_dfs = acs_is_dfs_chanspec(c_info, chspec);

	/* assign weight based on configured policy */
	for (i = 0; i < CH_SCORE_MAX; ++i) {
		candi.chscore[i].weight = c_info->acs_policy.acs_weight[i];
	}

	if (!c_info->chanim_stats) {
		return FALSE;
	}
	acs_get_txpwr_score(c_info, &candi, bw);
	acs_fill_score(c_info, &candi);
	if (c_info->channel_weights.count) {
		return candi.chscore[CH_SCORE_CHWT].score;
	} else {
		return candi.chscore[CH_SCORE_TOTAL].score;
	}
}

static void
acs_candidate_score(acs_chaninfo_t* c_info, int bw)
{
	ch_candidate_t* candi;
	int i;

	for (i = 0; i < c_info->c_count[bw]; i++) {
		candi = &c_info->candidate[bw][i];
		if (!candi->valid)
			continue;

		ACSD_DEBUG("%s: calc score for candidate chanspec: 0x%x\n",
			c_info->name, candi->chspec);

		if (!c_info->chanim_stats) {
			return;
		}

		/* calculate the score for each factor */
		acs_fill_score(c_info, candi);
#ifdef ACS_DEBUG
		acs_dump_score(candi->chscore);
		acs_dump_score_csv(candi->chspec, candi->chscore);
#endif
	}
}

/*
 * acs_refresh_candidate_scores - recalculate scores for all valid candidates (all bw).
 * Call after clearing invalid:dfs so that newly valid DFS entries get scores filled,
 * and so dump cscore shows up-to-date values (BSS/busy/intf still 0 if no scan/chanim data).
 */
void
acs_refresh_candidate_scores(acs_chaninfo_t *c_info)
{
	int bw;

	if (!c_info || !c_info->chanim_stats) {
		return;
	}

	for (bw = ACS_BW_20; bw < ACS_BW_MAX; bw++) {
		if (c_info->candidate[bw] &&
			c_info->c_count[bw]) {
			acs_candidate_score(c_info, bw);
		}
	}
}

static void
acs_candidate_check_intf(ch_candidate_t *candi, acs_chaninfo_t* c_info)
{
	wl_chanim_stats_t *ch_stats = c_info->chanim_stats;
	chanim_stats_t *stats = NULL;
	chanspec_t chspec = candi->chspec;
	acs_channel_t chan;
	int i, ch, intf = 0, hits = 0;
	bool done = FALSE;
	uint8 *nstats = NULL;
	uint elmt_size = 0;

	if (!ch_stats) {
		return;
	}

	acs_parse_chanspec(chspec, &chan);
	if (ch_stats->version == WL_CHANIM_STATS_VERSION_4) {
		elmt_size = sizeof(chanim_stats_t);
	} else {
		ACSD_ERROR("%s: Unsupported ver: %d\n", c_info->name, ch_stats->version);
		return;
	}
	nstats = (uint8 *)ch_stats->stats;
	stats = ch_stats->stats;

	for (i = 0; i < (int)ch_stats->count; i++) {
		ch = CHSPEC_CHANNEL(stats->chanspec);

		if (ch == chan.control || ch == chan.ext20) {
			if (c_info->flags & ACS_FLAGS_INTF_THRES_CCA) {
				intf = stats->ccastats[CCASTATS_NOPKT];
				if (intf > c_info->acs_policy.intf_threshold) {
					candi->valid = FALSE;
					candi->reason |= ACS_INVALID_INTF_CCA;
					break;
				}
			}
			if (c_info->flags & ACS_FLAGS_INTF_THRES_BGN) {
				intf = stats->bgnoise;
				if (intf && intf > c_info->acs_policy.bgnoise_thres) {
					candi->valid = FALSE;
					candi->reason |= ACS_INVALID_INTF_BGN;
					break;
				}
			}
			hits ++;
		}

		/* move to the next element in the list */
		nstats += elmt_size;
		stats = (chanim_stats_t *)nstats;

		if (hits == 2 || (hits && (chan.ext20 == 0))) {
			done = TRUE;
			break;
		}
	}
	if (!done) {
		ACSD_ERROR("%s: intf check failed for chanspec: 0x%x\n", c_info->name, chspec);
		return;
	}
}

static void
acs_candidate_check_ch_available(ch_candidate_t *candi, acs_chaninfo_t* c_info)
{
	wl_chanim_stats_t *ch_stats = c_info->chanim_stats;
	chanim_stats_t *stats = NULL;
	chanspec_t chspec = candi->chspec;
	acs_channel_t chan;
	int i, ch, ch_avail = 100, hits = 0;
	bool done = FALSE;

	acs_parse_chanspec(candi->chspec, &chan);

	for (i = 0; i < (int)ch_stats->count; i++) {
		stats = (chanim_stats_t *)&ch_stats->stats[i];
		ch = CHSPEC_CHANNEL(stats->chanspec);

		if (acs_check_for_ext(&chan, ch)) {
			/* busy/unable-to-tx time */
#ifdef ACSD_SEGMENT_CHANIM
			if (c_info->ch_avail && c_info->ch_avail_count > i) {
				ch_avail = MIN(ch_avail, c_info->ch_avail[i]);
			} else
#endif /* ACSD_SEGMENT_CHANIM */
			{
				ch_avail = MIN(ch_avail, stats->ccastats[CCASTATS_TXOP] +
					stats->ccastats[CCASTATS_INBSS] +
					stats->ccastats[CCASTATS_TXDUR]);
			}
			hits ++;
		}

		if ((hits == 16) || (hits == 8 && !chan.ext160[0]) ||
				(hits == 4 && !chan.ext80[0]) ||
				(hits == 2 && !chan.ext40[0]) || (hits && !chan.ext20)) {
			done = TRUE;
			break;
		}
	}

	if (done) {
		if (ch_avail < c_info->acs_ch_avail_thresh) {
			candi->valid = FALSE;
			candi->reason |= ACS_INVALID_INTF_CCA;
		}
	} else {
		ACSD_ERROR("%s: candidate ch_avail check failed for chanspec: 0x%x\n",
			c_info->name, chspec);
		return;
	}

	ACSD_DEBUG("%s: candidate ch_avail %d for chanspec 0x%x\n", c_info->name,
		ch_avail, chspec);
}

/*
 * 20/40 Coex compliance check:
 * Return a 20/40 Coex compatible chanspec based on the scan data.
 * Verify that the 40MHz input_chspec passes 20/40 Coex rules.
 * If so, return the same chanspec.
 * Otherwise return a 20MHz chanspec which is centered on the
 * input_chspec's control channel.
 */
static chanspec_t
acs_coex_check(acs_chaninfo_t* c_info, chanspec_t input_chspec)
{
	int forty_center;
	uint ctrl_ch, ext_ch;
	acs_channel_t chan;
	chanspec_t chspec_out;
	int ci_index, ninfo = c_info->scan_chspec_list.count;
	bool conflict = FALSE;
	acs_chan_bssinfo_t *ci = c_info->ch_bssinfo;
	char err_msg[128] = {0};
#ifdef RDKB
	char log_buf[256] = {0};
#endif /* RDKB */

	if (ci == NULL) {
		return input_chspec;
	}

	if (!CHSPEC_IS40(input_chspec))
		ACSD_ERROR("%s: input channel spec is not 40MHz!\n", c_info->name);

	/* this will get us the center of the input 40MHz channel */
	forty_center = CHSPEC_CHANNEL(input_chspec);

	acs_parse_chanspec(input_chspec, &chan);

	ctrl_ch = chan.control;
	ext_ch = chan.ext20;

	ACSD_DEBUG("InputChanspec:  40Center %d, CtrlCenter %d, ExtCenter %d\n",
	          forty_center, ctrl_ch, ext_ch);

	/* Loop over scan data looking for interferance based on 20/40 Coex Rules. */
	for (ci_index = 0; ci_index < ninfo; ci_index++) {
		ACSD_DEBUG("%s: Examining ci[%d].channel = %d, forty_center-5 = %d, "
		          "forty_center+5 = %d\n", c_info->name,
		          ci_index, ci[ci_index].channel, forty_center - WLC_2G_25MHZ_OFFSET,
		          forty_center+WLC_2G_25MHZ_OFFSET);

		/* Ignore any channels not within the range we care about.
		 * 20/40 Coex rules for 2.4GHz:
		 * Must look at all channels where a 20MHz BSS would overlap with our
		 * 40MHz BW + 5MHz on each side.  This means that we must inspect any channel
		 * within 5 5MHz channels of the center of our 40MHz chanspec.
		 *
		 * Example:
		 * 40MHz Chanspec centered on Ch.8
		 *              +5 ----------40MHz-------------  +5
		 *              |  |           |              |   |
		 * -1  0  1  2  3  4  5  6  7  8  9  10  11  12  13  14
		 *
		 * Existing 20MHz BSS on Ch. 1 (Doesn't interfere with our 40MHz AP)
		 *  -----20MHz---
		 *  |     |     |
		 * -1  0  1  2  3  4  5  6  7  8  9  10  11  12  13  14
		 *
		 * Existing 20MHz BSS on Ch. 3 (Does interfere our 40MHz AP)
		 *        -----20MHz---
		 *        |     |     |
		 * -1  0  1  2  3  4  5  6  7  8  9  10  11  12  13  14
		 *
		 *  In this example, we only pay attention to channels in the range of 3 thru 13.
		 */

		if (ci[ci_index].channel < forty_center - WLC_2G_25MHZ_OFFSET ||
		    ci[ci_index].channel > forty_center + WLC_2G_25MHZ_OFFSET) {
			ACSD_DEBUG("%s: Not in range, continue.\n", c_info->name);
			continue;
		}

		ACSD_DEBUG("%s: In range.\n", c_info->name);
		if ((ci[ci_index].channel != forty_center) &&
			(ci[ci_index].n2g40Ctr != 0)) {
			ACSD_DEBUG("%s: Existing HT40 BSSs on channel %d\n", c_info->name,
				ci[ci_index].channel);
			conflict = TRUE;
			break;
		}

		if (ci[ci_index].nCtrl || ci[ci_index].nExt20) {
			/* Is there an existing BSS? */
			ACSD_DEBUG("%s: Existing BSSs on channel %d\n", c_info->name,
				ci[ci_index].channel);

			/* Existing BSS is ONLY okay if:
			 * Our control channel is aligned with existing 20 or Control Channel
			 * Our extension channel is aligned with an existing extension channel
			 */
			if (ci[ci_index].channel == ctrl_ch) {
				ACSD_DEBUG("%s: Examining ctrl_ch\n", c_info->name);

				/* Two problems that we need to detect here:
				 *
				 * 1:  If this channel is being used as a 40MHz extension.
				 * 2:  If this channel is being used as a control channel for an
				 *     existing 40MHz, we must both use the same CTRL sideband
				 */

				if (ci[ci_index].nExt20) {
					acs_snprintf(err_msg, sizeof(err_msg), "ctrl channel: %d"
							" existing ext. channel", ctrl_ch);
					conflict = TRUE;
					break;
				}
			} else if (ci[ci_index].channel == ext_ch) {
				ACSD_DEBUG("%s: Examining ext_ch\n", c_info->name);

				/* Any BSS using this as it's center is an interference */
				if (ci[ci_index].nCtrl) {
					acs_snprintf(err_msg, sizeof(err_msg), "ext channel %d"
							" used as ctrl channel by existing BSSs",
							ext_ch);
					conflict = TRUE;
					break;
				}
			} else {
				/* If anyone is using this channel, it's an conflict */
				conflict = TRUE;
				acs_snprintf(err_msg, sizeof(err_msg),
						"channel %d used by exiting BSSs ",
						ci[ci_index].channel);
				break;
			}
		}
	}

	if (conflict) {
		chspec_out = CH20MHZ_CHSPEC(ctrl_ch, WL_CHANNEL_2G5G_BAND(ctrl_ch));
		if (c_info->rs_info.pref_chspec) {
			ACSD_PRINT("%s: COEX: downgraded chanspec 0x%x to 0x%x: %s\n",
				c_info->name, input_chspec, chspec_out, err_msg);
#ifdef RDKB
			snprintf(log_buf, sizeof(log_buf),
				"%s: COEX: downgraded chanspec 0x%x to 0x%x: %s\n",
				c_info->name, input_chspec, chspec_out, err_msg);
			WLAN_APPS_LOGS("ACSD", log_buf);
#endif /* RDKB */
		}
	} else {
		chspec_out = input_chspec;
		ACSD_DEBUG("%s: No conflict found, returning 40MHz chanspec 0x%x\n",
		          c_info->name, chspec_out);
#ifdef RDKB
		snprintf(log_buf, sizeof(log_buf),
			"%s: No conflict found, returning 40MHz chanspec 0x%x\n",
			c_info->name, chspec_out);
		WLAN_APPS_LOGS("ACSD", log_buf);
#endif /* RDKB */
	}

	return chspec_out;
}

bool
acs_is_initial_selection(acs_chaninfo_t* c_info)
{
	bool initial_selection = FALSE;
	chanim_info_t * ch_info = c_info->chanim_info;
	uint8 cur_idx;
	uint8 start_idx;
	acs_record_t *start_record;

	if (!ch_info) {
		ACSD_DFSR("%s: NULL ch_info. Initial selection is %d\n",
			c_info->name, initial_selection);
		return TRUE;
	}
	cur_idx = chanim_mark(ch_info).record_idx;
	/* Customer request for autochannel cli to behave like initial selecion  */
	if (c_info->autochannel_through_cli && c_info->acs_initial_autochannel) {
		ACSD_DFSR("%s: autochannel_through_cli:%d, acs_initial_autochannel: %d\n",
			c_info->name, c_info->autochannel_through_cli,
			c_info->acs_initial_autochannel);
		return TRUE;
	}
	start_idx = MODSUB(cur_idx, 1, ACS_MAX_RECORD);
	start_record = &ch_info->record[start_idx];
	if ((start_idx == ACS_MAX_RECORD - 1) && (start_record->timestamp == 0))
		initial_selection = TRUE;

	ACSD_DFSR("%s: Initial selection is %d\n", c_info->name, initial_selection);
	return initial_selection;
}

static void
acs_invalidate_candidates(acs_chaninfo_t *c_info, ch_candidate_t *candi, int bw)
{
	acs_rsi_t *rsi = &c_info->rs_info;
	bool need_coex_check = BAND_2G(rsi->band_type) &&
	(rsi->bw_cap == WLC_BW_CAP_40MHZ) &&
	rsi->coex_enb;

	bool dfsr_disable = !(acs_dfsr_reentry_type(ACS_DFSR_CTX(c_info)) == DFS_REENTRY_IMMEDIATE);
	chanim_info_t * ch_info = c_info->chanim_info;
	time_t now = time(NULL);
	acs_conf_chspec_t *excl_chans;
	chanspec_t cur_chspec = 0;
	int tmp_chspec, i, j;
	chanspec_t in_chspec = 0, out_chspec = 0;
	bool allow_uncleared_dfs_ch = c_info->acs_allow_uncleared_dfs_ch;

	excl_chans = &(c_info->excl_chans);
	acs_invalidate_exclusion_channels(c_info->candidate[bw], c_info->c_count[bw],
		excl_chans);
	if (!acs_is_initial_selection(c_info)) {
		acs_invalidate_rep_exclusion_channels(c_info->candidate[bw], c_info->c_count[bw],
				excl_chans);
	}
	if (acs_get_chanspec(c_info, &tmp_chspec) < 0) {
		cur_chspec = c_info->selected_chspec;
	} else {
		cur_chspec = (chanspec_t)tmp_chspec;
	}

	for (i = 0; i < c_info->c_count[bw]; i++) {
		/* going through the  coex check if needed */
		if ((bw == ACS_BW_40) && need_coex_check) {
			in_chspec = candi[i].chspec;
			out_chspec = acs_coex_check(c_info, in_chspec);
			if (in_chspec != out_chspec) {
				candi[i].valid = FALSE;
				candi[i].reason |= ACS_INVALID_COEX;
				continue;
			}
		}

		/* going through the interference check if needed */
		if (c_info->flags & ACS_FLAGS_INTF_THRES_CCA ||
				c_info->flags & ACS_FLAGS_INTF_THRES_BGN) {
			acs_candidate_check_intf(&candi[i], c_info);
		}

		if (c_info->acs_ch_avail_thresh != 0) {
			acs_candidate_check_ch_available(&candi[i], c_info);
		}

		if (BAND_6G(rsi->band_type) && c_info->acs_pref_6g_psc_pri) {
			uint8 channel;
			channel = wf_chspec_ctlchan(candi[i].chspec);
			if (!WF_IS_6G_PSC_CHAN(channel)) {
				ACSD_DEBUG("%s: invalidate non-psc channel %d\n", c_info->name,
						channel);
				candi[i].valid = FALSE;
				candi[i].reason |= ACS_INVALID_NONPSC;
			}
		}

		/* on EDCRS_HI (/incumbent) invalidate overlap with current.
		 * When operating in EU country code,verify overlap chanspec only
		 * with cur_bw
		 */
		if (c_info->acs_chan_change_on_edcrs_hi && (!c_info->country_is_dfs_etsi ||
				(acs_derive_bw_from_given_chspec(c_info, cur_chspec) ==
				acs_derive_bw_from_given_chspec(c_info, candi[i].chspec))) &&
				acs_check_for_overlap(
				candi[i].chspec, cur_chspec)) {
			candi[i].valid = FALSE;
			candi[i].reason |= ACS_INVALID_SAMECHAN;
		}
		/*
		 * For 20MHz channels, only pick from 1, 6, 11
		 * For 40MHz channels, only pick from control channel being 1, 6, 11 (BT doc)
		 * Mark all the other candidates invalid
		 */

		if (BAND_2G(rsi->band_type)) {
			acs_channel_t chan;
			ACSD_DEBUG("%s: Filter chanspecs for 2G 40/20 MHz channels\n",
				c_info->name);
			acs_parse_chanspec(candi[i].chspec, &chan);

			ACSD_DEBUG("%s: channel: %d, ext: %d\n", c_info->name, chan.control,
				chan.ext20);

			if ((!nvram_match("acs_2g_ch_no_restrict", "1")) &&
					(chan.control != ACS_CHANNEL_1) &&
					(chan.control != ACS_CHANNEL_6) &&
					(chan.control != ACS_CHANNEL_11))  {
				candi[i].valid = FALSE;
				candi[i].reason |= ACS_INVALID_OVLP;
				continue;
			}
			ACSD_DEBUG("%s: valid channel: %d\n", c_info->name, chan.control);

		}

		if (BAND_5G(rsi->band_type)) {
			bool is_initial = FALSE;

			/* Invalidate Unusable DFS channels */
			if (candi[i].is_dfs &&
					!acs_dfs_channel_is_usable(c_info, candi[i].chspec)) {
				ACSD_INFO("%s: Invalidating %x - unusable DFS channel\n",
					c_info->name, candi[i].chspec);

				candi[i].valid = FALSE;
				candi[i].reason |= ACS_INVALID_DFS;
			}

			/* Invalidate weather radar channels for bw_upgradable case unless clear */
			if (c_info->bw_upgradable && candi[i].is_dfs && c_info->rs_info.reg_11h &&
					c_info->country_is_dfs_etsi &&
					acs_is_dfs_weather_chanspec(c_info, candi[i].chspec) &&
					ACS_CHINFO_IS_UNCLEAR(acs_get_chanspec_info(c_info,
					candi[i].chspec))) {
				candi[i].reason |= ACS_INVALID_DFS;
			}

			is_initial = acs_is_initial_selection(c_info);

			/* not boot up ch selection */
			if ((!is_initial && (!c_info->bw_upgradable ||
					c_info->acs_dfs == ACS_DFS_DISABLED) &&
					!c_info->acs_restart) || c_info->acs_bgdfs_move ||
					c_info->csa_move_invalidate_unclear) {
				/* Don't invalidate channels when already on 160MHz
				 */
				if ((c_info->is320_bwcap && CHSPEC_IS320(c_info->cur_chspec)) ||
						(c_info->is160_bwcap &&
						CHSPEC_IS160(c_info->cur_chspec))) {
					continue;
				}

				/* avoid select same channel */
				if (acs_check_for_overlap(cur_chspec, candi[i].chspec) &&
						(c_info->switch_reason != ACS_CSTIMER) &&
						(c_info->txop_weight == 0)) {
					ACSD_5G("%s: Skipping cur chan 0x%x\n",
						c_info->name, cur_chspec);
					candi[i].reason |= ACS_INVALID_SAMECHAN;
				}

				/* avoid ping pong on txfail if channel switched recently */
				if (ACS_11H_AND_BGDFS(c_info) &&
						candi[i].is_dfs &&
						c_info->switch_reason == ACS_TXFAIL &&
						candi[i].chspec == c_info->recent_prev_chspec &&
						(now - c_info->acs_prev_chan_at <
						 ACS_RECENT_CHANSWITCH_TIME)) {
					ACSD_5G("%s Skipping recent chan 0x%x\n", c_info->name,
							c_info->recent_prev_chspec);
					candi[i].reason |= ACS_INVALID_AVOID_PREV;
				}

				/* Use DFS channels if DFS reentry is OK
				 * or In ETSI, avoid using DFS channels if not pre-cleared before
				 */
				if (!(candi[i].reason & ACS_INVALID_DFS) && candi[i].is_dfs &&
						c_info->rs_info.reg_11h &&
						ACS_CHINFO_IS_UNCLEAR(acs_get_chanspec_info(c_info,
						candi[i].chspec)) && (dfsr_disable ||
						c_info->autochannel_through_cli) &&
						(!allow_uncleared_dfs_ch || !c_info->acs_dfs) &&
						!c_info->acs_allow_dfs_ch) {
					candi[i].reason |= ACS_INVALID_DFS;
				}
				/* Invalidate uncleared DFS channels for CSA fallback */
				if (c_info->csa_move_invalidate_unclear &&
						ACS_CHINFO_IS_UNCLEAR(acs_get_chanspec_info(c_info,
						candi[i].chspec))) {
					ACSD_5G("%s: Invalidating 0x%04x - uncleared DFS channel "
							"for CSA fallback\n",
							c_info->name, candi[i].chspec);
					candi[i].valid = FALSE;
					candi[i].reason |= ACS_INVALID_DFS;
				}
				if (!candi[i].is_dfs && (!dfsr_disable &&
					!c_info->autochannel_through_cli)) {
					/* DFS Re-entry - Invalidate Non-DFS channels */
					candi[i].reason |= ACS_INVALID_NONDFS;
				}
			}

			if (is_initial || c_info->acs_restart) { /* boot up ch selection (5G) */
				/*
				 * Use DFS channels if we are just coming up
				 * unless
				 *  - DFS is disabled
				 *  - DFS channel is inactive
				 *  - in EU and it is marked as a weather channel
				 */
				if (!(candi[i].reason & ACS_INVALID_DFS) &&
						candi[i].is_dfs &&
						((c_info->acs_dfs == ACS_DFS_DISABLED) ||
						(c_info->rs_info.reg_11h &&
						c_info->country_is_dfs_etsi &&
						acs_is_dfs_weather_chanspec(c_info,
						candi[i].chspec) &&
						ACS_CHINFO_IS_UNCLEAR(acs_get_chanspec_info(c_info,
						candi[i].chspec)))) && !allow_uncleared_dfs_ch) {
					/* invalidate the candidate for the current trial */
					candi[i].reason |= ACS_INVALID_DFS;
				}

				if (c_info->acs_start_on_nondfs && candi[i].is_dfs &&
						c_info->non_dfs_present) {
					candi[i].reason |= ACS_INVALID_DFS;
				}

				if (!c_info->acs_pref_max_bw && !candi[i].is_dfs &&
						c_info->acs_dfs != ACS_DFS_DISABLED &&
						!c_info->acs_start_on_nondfs) {
					/* Need to pick DFS channels on bootup -
					 * Invalidate Non-DFS channels
					 */
					candi[i].reason |= ACS_INVALID_NONDFS;
				}

			}

			/* If DFS move back disable is on and candidate is same subband
			 * as the last DFS chspec, then invalidate candidate channel.
			 */
			if (!c_info->acs_dfs_move_back &&
					CHSPEC_CHANNEL(c_info->last_dfs_chspec) ==
					CHSPEC_CHANNEL(candi[i].chspec)) {
				candi[i].reason |= ACS_INVALID_DFS;
				candi[i].reason |= ACS_INVALID_AVOID_PREV;
			}
		}
		candi[i].valid = (candi[i].reason == 0);
	}

	if (BAND_5G(rsi->band_type)) {
		acs_dfsr_reentry_done(ACS_DFSR_CTX(c_info));
		/* DFS Re-entry has been done
		 * avoid channel flip and flop, skip the channel which selected in
		 * some amount of time. If txop_weight is set, allow flip-flop in order
		 * to consider broader list of channels.
		 */
		if (c_info->txop_weight == 0) {
			for (i = 0; i < c_info->c_count[bw]; i++) {
				for (j = 0; j < ACS_MAX_RECORD; j++) {
					if (candi[i].chspec == ch_info->record[j].selected_chspc) {
						if (now - ch_info->record[j].timestamp <
								c_info->acs_chan_flop_period) {
							candi[i].valid = FALSE;
							candi[i].reason |=
								ACS_INVALID_CHAN_FLOP_PERIOD;
							j = ACS_MAX_RECORD;
						}
					}
				}
			}
		}
	}
}

static bool
acs_get_candidate_status(acs_chaninfo_t *c_info, int bw, chanspec_t chspec)
{
	ch_candidate_t *candi = c_info->candidate[bw];
	int i;

	if (!candi) {
		return FALSE;
	}
	for (i = 0; i < c_info->c_count[bw]; i++) {
		if (candi[i].chspec == chspec) {
			return candi[i].valid;
		}
	}
	return FALSE;
}

/* return TRUE only if the sel_ch chanspec is significantly better than cur_ch chanspec */
bool
acs_channel_compare(acs_chaninfo_t *c_info, chanspec_t cur_ch, chanspec_t sel_ch)
{
	int cur_bw = 0, sel_bw = 0, cur_score = 0, sel_score = 0;
	bool better = FALSE, cur_valid = FALSE;

	if (acs_cur_chanspec_is_exclude(c_info)) {
		ACSD_DEBUG("%s: Current Chanspec is in excluded list\n", c_info->name);
		return TRUE;
	}

	if (!c_info->chanim_stats) {
		ACSD_DEBUG("%s: Don't calculate scores when ch_stats are empty\n", c_info->name);
		return FALSE;
	}

	if ((cur_bw = acs_derive_bw_from_given_chspec(c_info, cur_ch)) == BCME_UNSUPPORTED) {
		ACSD_ERROR("%s: Bandwidth Unsupported cur_bw:%d\n", c_info->name, cur_bw);
		return FALSE;
	}
	if ((sel_bw = acs_derive_bw_from_given_chspec(c_info, sel_ch)) == BCME_UNSUPPORTED) {
		ACSD_ERROR("%s: Bandwidth Unsupported sel_bw:%d\n", c_info->name, sel_bw);
		return FALSE;
	}

	if (cur_bw != sel_bw) {
		ACSD_INFO("sel_bw is different with cur_bw. build candidate for sel_bw\n");
		acs_build_candidates(c_info, sel_bw);
	}

	cur_score = acs_get_ch_score(c_info, cur_ch, cur_bw);
	sel_score = acs_get_ch_score(c_info, sel_ch, sel_bw);

	better = ((sel_score + c_info->acs_switch_score_thresh) < cur_score);

	cur_valid = acs_get_candidate_status(c_info, cur_bw, cur_ch);

	if (COEXCHECK(c_info) && cur_bw != sel_bw) {
		better = TRUE;
		ACSD_INFO("%s: In coex mode allow acsd to downgrade without comparing scores\n",
				c_info->name);
		return better;
	}
	/* Choose selected chanspec if autochannel_through_cli and cur_bw != sel_bw */
	if ((c_info->autochannel_through_cli && (cur_bw != sel_bw)) || !cur_valid) {
		better = TRUE;
		ACSD_INFO("%s: acs_boot_only:%d, cur_bw:%d sel_bw:%d cur_valid:%d\n",
				c_info->name, c_info->acs_boot_only, cur_bw, sel_bw, cur_valid);
	}
	ACSD_INFO("%s: cur:0x%04X score:%d, sel:0x%04X score:%d, sw_sc_th:%d, %s\n",
			c_info->name, cur_ch, cur_score, sel_ch, sel_score,
			c_info->acs_switch_score_thresh, (better ? "Better" : "Avoid"));

	return better;
}

bool
acs_channel_compare_before_fallback(acs_chaninfo_t *c_info, chanspec_t cur_ch, chanspec_t sel_ch)
{
	int cur_bw = 0, sel_bw = 0, cur_score = 0, sel_score = 0;
	bool better = FALSE;

	if (acs_cur_chanspec_is_exclude(c_info)) {
		ACSD_DEBUG("%s: Current Chanspec is in excluded list\n", c_info->name);
		return TRUE;
	}

	cur_bw = acs_derive_bw_from_given_chspec(c_info, cur_ch);
	sel_bw = acs_derive_bw_from_given_chspec(c_info, sel_ch);
	if ((cur_bw = acs_derive_bw_from_given_chspec(c_info, cur_ch)) == BCME_UNSUPPORTED) {
		ACSD_ERROR("%s: Bandwidth Unsupported cur_bw:%d\n", c_info->name, cur_bw);
		return FALSE;
	}
	if ((sel_bw = acs_derive_bw_from_given_chspec(c_info, sel_ch)) == BCME_UNSUPPORTED) {
		ACSD_ERROR("%s: Bandwidth Unsupported sel_bw:%d\n", c_info->name, sel_bw);
		return FALSE;
	}
	cur_score = acs_get_ch_score(c_info, cur_ch, cur_bw);
	sel_score = acs_get_ch_score(c_info, sel_ch, sel_bw);
	better = ((sel_score + c_info->acs_switch_score_thresh_hi) < cur_score);

	ACSD_INFO("%s: cur:0x%04X score:%d, sel:0x%04X score:%d, sw_sc_th:%d, %s\n",
			c_info->name, cur_ch, cur_score, sel_ch, sel_score,
			c_info->acs_switch_score_thresh_hi, (better ? "Better" : "Avoid"));

	return better;
}

static void acs_validate_channels_in_6g(acs_chaninfo_t *c_info, ch_candidate_t *candi, int bw)
{
	unsigned int i, j = 0;
	acs_channel_t chan;

	if (!c_info->txpwr_params) {
		return;
	}
	c_info->acs_6g_dis_ch_cnt = 0;
	for (i = 0; i < c_info->txpwr_params->count; i++) {
		if (CHSPEC_BW(c_info->txpwr_params->txpwr[i].chanspec) == WL_CHANSPEC_BW_20) {
			if (c_info->txpwr_params->txpwr[i].txpwr_max == 0) {
				c_info->acs_6g_dis_ch_cnt++;
			}
		}
	}

	if (c_info->acs_6g_dis_ch_cnt) {
		ACS_FREE(c_info->acs_6g_disallowed_chans);
		c_info->acs_6g_disallowed_chans =
			(uint8 *)acsd_malloc(c_info->acs_6g_dis_ch_cnt * sizeof(uint8));
	} else {
		return;
	}

	for (i = 0; i < c_info->txpwr_params->count; i++) {
		if (CHSPEC_BW(c_info->txpwr_params->txpwr[i].chanspec) == WL_CHANSPEC_BW_20) {
			if (c_info->txpwr_params->txpwr[i].txpwr_max == 0) {
				c_info->acs_6g_disallowed_chans[j++] =
					CHSPEC_CHANNEL(c_info->txpwr_params->txpwr[i].chanspec);
				ACSD_INFO("%s: AFC Disallowed channel:0x%4x\n",
					c_info->name, c_info->txpwr_params->txpwr[i].chanspec);
			}
		}
	}

	for (i = 0; i < (unsigned int)c_info->c_count[bw]; i++) {
		if (!candi[i].valid) {
			continue;
		}
		acs_parse_chanspec(candi[i].chspec, &chan);
		for (j = 0; j < c_info->acs_6g_dis_ch_cnt; j++) {
			if (acs_check_for_ext(&chan, c_info->acs_6g_disallowed_chans[j])) {
				candi[i].valid = FALSE;
				candi[i].reason |= ACS_INVALID_DISALLOWED_AFC_CH;
				break;
			}
		}
	}

	return;
}

bool
acs_select_chspec(acs_chaninfo_t *c_info)
{
	bool need_coex_check = FALSE;
	chanspec_t selected = 0;
	ch_candidate_t *candi;
	int bw = ACS_BW_20, iter = 0, i = 0;
	acs_rsi_t *rsi = &c_info->rs_info;
#ifdef RDKB
	char log_buf[256] = {0};
#endif /* RDKB */

	/* if given a chanspec but just need to pass coex check */
	need_coex_check = BAND_2G(rsi->band_type) &&
		(rsi->bw_cap == WLC_BW_CAP_40MHZ) &&
		rsi->coex_enb;
#ifdef RDKB
	snprintf(log_buf, sizeof(log_buf),
		"%s: bw_cap=%d, coex_enb=%d, need_coex_check=%d,"
		" cur_chspec=0x%0x, pref_chspec=0x%0x\n",
		c_info->name, rsi->bw_cap, rsi->coex_enb, need_coex_check,
		c_info->cur_chspec, rsi->pref_chspec);
	WLAN_APPS_LOGS("ACSD", log_buf);
#endif /* RDKB */
	/* Return when acsd is not in autochannel or coex mode */
	if (((BAND_5G(rsi->band_type) || BAND_6G(rsi->band_type)) && !AUTOCHANNEL(c_info)) ||
			(BAND_2G(rsi->band_type) && !AUTOCHANNEL(c_info) &&
			!need_coex_check)) {
		ACSD_ERROR("%s: %s called when not in auto mode or not in coex mode (%d)\n",
			c_info->name, __func__,	c_info->mode);
		return FALSE;
	}

	if (!AUTOCHANNEL(c_info) && BAND_2G(rsi->band_type) && CHSPEC_IS20(rsi->pref_chspec)) {
		ACSD_INFO("%s: honour nvram settings and be on configured chspec\n", c_info->name);
		c_info->selected_chspec = rsi->pref_chspec;
		return FALSE;
	}

	if (CHSPEC_IS2G(rsi->pref_chspec) && CHSPEC_IS40(rsi->pref_chspec) &&
		need_coex_check) {
		selected = acs_coex_check(c_info, rsi->pref_chspec);
		goto done;
	}

	if (WL_BW_CAP_320MHZ(rsi->bw_cap)) {
			bw = ACS_BW_320;
	} else if (WL_BW_CAP_160MHZ(rsi->bw_cap)) {
			bw = ACS_BW_160;
	} else if (WL_BW_CAP_80MHZ(rsi->bw_cap)) {
			bw = ACS_BW_80;
	} else if (WL_BW_CAP_40MHZ(rsi->bw_cap)) {
			bw = ACS_BW_40;
	}

	if (BAND_2G(rsi->band_type) && WL_BW_CAP_40MHZ(rsi->bw_cap)) {
		if (c_info->acs_nonwifi_enable) {
			if (!acs_is_initial_selection(c_info) && c_info->glitch_cnt >
					c_info->acs_chanim_glitch_thresh) {
				if (CHSPEC_IS40(c_info->selected_chspec)) {
					bw = ACS_BW_40;
					goto reduce_bw;
				} else if (CHSPEC_IS20(c_info->selected_chspec)) {
					bw = ACS_BW_20;
				}
			}
		}
	}

	if (BAND_5G(rsi->band_type) &&
		(acs_is_initial_selection(c_info) || c_info->acs_restart) &&
		c_info->acs_start_on_nondfs) {

		c_info->non_dfs_present = FALSE;

		for (i = bw; i >= ACS_BW_20; i--) {
			if (acs_build_candidates(c_info, i) == 0) {
				acs_invalidate_exclusion_channels(c_info->candidate[i],
					c_info->c_count[i], &c_info->excl_chans);

				acs_invalidate_rep_exclusion_channels(c_info->candidate[i],
					c_info->c_count[i], &c_info->excl_chans);

				if (acs_check_for_nondfs_chan(c_info, i)) {
					c_info->non_dfs_present = TRUE;
					break;
				}
			}
		}

		/* Print warning when "acs_start_on_nondfs" config cannot be respected */
		if (!c_info->non_dfs_present) {
			ACSD_ERROR("%s: acs_start_on_nondfs is set but no non-DFS"
				" channel present !!!\n", c_info->name);
		}
	}

recheck:
	ACSD_INFO("%s: Selected BW %d; 0-20Mhz, 4-320Mhz\n", c_info->name, bw);
#ifdef RDKB
	snprintf(log_buf, sizeof(log_buf),
			 "%s: Selected BW %d; 0-20Mhz, 4-320Mhz\n", c_info->name, bw);
	WLAN_APPS_LOGS("ACSD", log_buf);
#endif /* RDKB */
	/* build the candidate chanspec list */
	acs_build_candidates(c_info, bw);
	candi = c_info->candidate[bw];

	if (acs_is_initial_selection(c_info)) {
		acs_build_repeater_stats(c_info);
	}
	if (!candi) {
		ACSD_DEBUG("%s: No candidates, try again in 2 sec.\n", c_info->name);
		sleep_ms(2000);
		iter ++;
		if (bw > ACS_BW_20) {
			bw = bw -1;
			ACSD_INFO("wl %s no channels for BW %d for %d secs; Downgraded BW %d\n",
				c_info->name, bw+1, iter*2, bw);
#ifdef RDKB
			snprintf(log_buf, sizeof(log_buf),
				"wl %s no channels for BW %d for %d secs; Downgraded BW %d\n",
				c_info->name, bw+1, iter*2, bw);
			WLAN_APPS_LOGS("ACSD", log_buf);
#endif /* RDKB */
		}
		goto recheck;
	}

	acs_invalidate_candidates(c_info, candi, bw);

	/* Update txpwr values for all ACSD modes in AP interface */
	if (c_info->acs_is_in_ap_mode) {
		acs_get_txpwr_for_allchans(c_info);
		if (!c_info->fallback_to_txpwr_max) {
			acs_get_reg_txpwr_for_allchans(c_info);
		}
	}

	if (BAND_6G(rsi->band_type) && !c_info->eht_punct_features) {
		acs_validate_channels_in_6g(c_info, candi, bw);
	}
	acs_candidate_score_txpwr(c_info, candi, bw, 0);
	/* compute channel scores */
	acs_candidate_score(c_info, bw);

	/* if there is at least one valid chanspec */
	if (acs_has_valid_candidate(c_info, bw)) {
		acs_policy_t *a_pol = &c_info->acs_policy;
		if (a_pol->chan_selector)
			selected = a_pol->chan_selector(c_info, bw);
		else
			ACSD_ERROR("%s: chan_selector is null for the selected policy\n",
				c_info->name);
		goto done;
	} else if (BAND_5G(rsi->band_type)) {
		ACSD_DEBUG("%s no valid channel to select. BW is not adjust. \n", c_info->name);
		/* In 5G we downgrade bandwidth if there is no valid channel can be selected
		 * on 40/80/160/80p80 Mhz.
		 */

		if (bw > ACS_BW_20) {
			ACSD_INFO("%s Downgrading bw to find a proper channel of operation.\n",
				c_info->name);
#ifdef RDKB
			snprintf(log_buf, sizeof(log_buf),
				"%s Downgrading bw to find a proper channel of operation.\n",
				c_info->name);
			WLAN_APPS_LOGS("ACSD", log_buf);
#endif /* RDKB */
			goto reduce_bw;
		}

		/* DFSR if channel switch is due to packet loss */
		if (c_info->switch_reason == ACS_TXFAIL) {
			/* since we don't have any non-DFS channels left, allow immediate DFSR */
			acs_dfsr_set_reentry_type(ACS_DFSR_CTX(c_info), DFS_REENTRY_IMMEDIATE);
		}

		return FALSE;
	}

reduce_bw:
	/* if we failed to pick a chanspec, fall back to lower bw */
	if (bw > ACS_BW_20) {
		ACSD_DEBUG("%s: Failed to find a valid chanspec\n", c_info->name);
#ifdef RDKB
		snprintf(log_buf, sizeof(log_buf),
				 "%s: Failed to find a valid chanspec\n", c_info->name);
		WLAN_APPS_LOGS("ACSD", log_buf);
#endif /* RDKB */
		bw = bw - 1;
		goto recheck;
	} /* pick a chanspec if we are here */
	else {
		if (BAND_5G(rsi->band_type) && c_info->c_count[bw])
			selected = candi[(c_info->c_count[bw])-1].chspec;
		else
			selected = candi[0].chspec;
	}

done:
	if (acs_is_initial_selection(c_info) || ((c_info->switch_reason == ACS_TXFAIL) &&
			(selected != c_info->cur_chspec)) || c_info->acs_restart) {
		ACSD_PRINT("%s: selected channel spec: 0x%4x\n", c_info->name, selected);
		selected = acs_adjust_ctrl_chan(c_info, selected);
		ACSD_PRINT("%s: Adjusted channel spec: 0x%4x\n", c_info->name, selected);
		ACSD_PRINT("%s: selected channel spec: 0x%4x\n", c_info->name, selected);
	}

	if (!c_info->acs_restart && c_info->fallback_to_primary && CHSPEC_CHANNEL(selected) ==
			CHSPEC_CHANNEL(c_info->cur_chspec) &&
			!c_info->acs_cur_chspec_invalid) {
		ACSD_INFO("%s fallback_to_primary:%d matched selected:0x%04x cur:0x%04x\n",
				c_info->name, c_info->fallback_to_primary,
				selected, c_info->cur_chspec);
		c_info->selected_chspec = c_info->cur_chspec;
		return FALSE;
	}

	if (!selected) {
		ACSD_INFO("%s: selected chanspec is zero!!!\n", c_info->name);
		return FALSE;
	}

	if (c_info->cur_chspec == selected) {
		c_info->selected_chspec = selected;
		return FALSE;
	}

	if (!acs_is_initial_selection(c_info) && c_info->acs_bgdfs_move) {
		c_info->selected_chspec = selected;
		return TRUE;
	}

	/* compare score of current with selected; if not significantly better, avoid change */
	if (!acs_is_initial_selection(c_info) && !c_info->acs_restart &&
		!c_info->acs_cur_chspec_invalid &&
		!acs_candidate_current_channel_is_lowpower(c_info)) {
		if ((!(c_info->bw_upgradable && (CHSPEC_BW(selected) >
				CHSPEC_BW(c_info->cur_chspec))) || (c_info->eht_punct_features)) &&
				!c_info->acs_chan_change_on_edcrs_hi &&
				!acs_channel_compare(c_info, c_info->cur_chspec, selected)) {
			return FALSE;
		}
	}
	c_info->selected_chspec = selected;
#ifdef RDKB
	snprintf(log_buf, sizeof(log_buf), "%s: cur_chspec=0x%0x, selected_chspec=0x%0x\n",
		c_info->name, c_info->cur_chspec, c_info->selected_chspec);
	WLAN_APPS_LOGS("ACSD", log_buf);
#endif /* RDKB */
	return TRUE;
}

void
acs_set_chspec(acs_chaninfo_t * c_info, bool update_dfs_params, wl_chan_change_reason_t reason)
{
	int ret = 0, arg = 0;
	wl_chan_switch_t csa;
	chanspec_t chspec = c_info->selected_chspec;
	acs_bgdfs_info_t *acs_bgdfs = c_info->acs_bgdfs;
	int csa_count = ACS_CSA_COUNT * 100 + 100;

	if (c_info->txop_channel_select == 0) {
		if (chspec) {
			bool is_dfs = acs_is_dfs_chanspec(c_info, chspec);

			if (reason == WL_CHAN_REASON_CSA) {
				if (c_info->acs_use_csa) {
					ret = acs_csa_handle_request(c_info);
					if (!ret) {
						sleep_ms(csa_count);
					}
				} else {
					ret = acs_set_chanspec(c_info, chspec);
				}
			} else if (reason == WL_CHAN_REASON_CSA_TO_DFS_CHAN_FOR_CAC_ONLY) {
				memset(&csa, 0, sizeof(csa));
				csa.mode =
					DOT11_CSA_PROPRIETARY_MODE_DO_CAC_AND_RETURN_TO_OLD_CHAN;
				ret = acs_csa_mode_handle_request(c_info, &csa);
			} else if (reason == WL_CHAN_REASON_DFS_AP_MOVE_START) {

				c_info->switch_reason = ACS_DFSREENTRY;
				/* set mode to WBD_HANDLE_REQUEST */
				c_info->mode = ACS_MODE_MONITOR;
				if (!is_dfs || c_info->switch_reason != ACS_DFSREENTRY ||
						(ret = acs_bgdfs_attempt(c_info, chspec, FALSE))
						!= BCME_OK) {
					/* fallback to regular set chanspec */
					if (c_info->acs_use_csa) {
						ret = acs_csa_handle_request(c_info);
					} else {
						ret = acs_set_chanspec(c_info, chspec);
					}
				}
				/* revert the mode to fix chanspec */
				c_info->mode = ACS_MODE_FIXCHSPEC;
			} else if (reason == WL_CHAN_REASON_DFS_AP_MOVE_STUNT) {
				c_info->switch_reason = ACS_DFSREENTRY;
				/* set mode to WBD_HANDLE_REQUEST */
				c_info->mode = ACS_MODE_MONITOR;
				ACSD_INFO("%s: stunt request to initiate BGDFS ##on chspec:0x%x\n",
					c_info->name, chspec);
				if (!is_dfs || c_info->switch_reason != ACS_DFSREENTRY ||
						(ret = acs_bgdfs_attempt(c_info, chspec, TRUE))
						!= BCME_OK) {
					/* fallback to regular set chanspec */
					if (c_info->acs_use_csa) {
						ret = acs_csa_handle_request(c_info);
					} else {
						ret = acs_set_chanspec(c_info, chspec);
					}
				}
				/* revert the mode to fix chanspec */
				c_info->mode = ACS_MODE_FIXCHSPEC;
			} else if ((reason == WL_CHAN_REASON_DFS_AP_MOVE_ABORTED) ||
					(reason == WL_CHAN_REASON_DFS_AP_MOVE_RADAR_FOUND)) {
				arg = DFS_AP_MOVE_CANCEL;
				ret = acs_bgdfs_set(c_info, arg);
				if (ret != BCME_OK) {
					ACSD_ERROR("%s: Failed dfs_ap_move option %d \n",
						c_info->name, arg);
				} else {
					acs_bgdfs->state = BGDFS_STATE_IDLE;
				}
			} else {
				/* Default behavior for USE_ACSD_DEF_METHOD */
				c_info->selected_chspec = chspec;
				ret = acs_set_chanspec(c_info, chspec);
			}
			if (ret == 0 && ACS_11H_AND_BGDFS(c_info)) {
				if (update_dfs_params) {
					acs_dfsr_chanspec_update(ACS_DFSR_CTX(c_info), chspec,
							__FUNCTION__, c_info->name);
					acs_set_dfs_forced_chspec(c_info);
				}
			}
			else if (ret != 0 && ACS_11H_AND_BGDFS(c_info)) {
				ACSD_ERROR("%s: set chanspec 0x%x failed!\n",
					c_info->name, chspec);
			}
		}
	}
}
