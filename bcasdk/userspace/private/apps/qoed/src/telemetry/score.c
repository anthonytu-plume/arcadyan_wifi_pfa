/******************************************************************************
 *
 * <:copyright-BRCM:2026:proprietary:standard
 *
 *    Copyright (c) 2026 Broadcom
 *    All Rights Reserved
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 *****************************************************************************/
#include <qoed_local.h>
#include <telemetry.h>
#include <score.h>

#if SCORE_SUPPORT

static struct score_handle *session;
static int refcount;
static pthread_mutex_t score_lock = PTHREAD_MUTEX_INITIALIZER;

struct score_handle *qoe_score_get_session(void)
{
	/* coverity[missing_lock] Not an issue */
	return session;
}

int qoe_score_init(void)
{
	struct score_notifiers notifiers = {0};
	struct score_info cfg_info = {
		.notif = &notifiers,
	};
	int ret = 0;

	pthread_mutex_lock(&score_lock);
	if (refcount++ > 0)
		goto out;

	info("initializing SCORE session\n");

	ret = score_init(&cfg_info, &session);
	if (ret) {
		err("score_init failed: %s\n", score_strerror(ret));
		refcount--;
	}

out:
	pthread_mutex_unlock(&score_lock);
	return ret;
}

void qoe_score_deinit(void)
{
	int ret;

	pthread_mutex_lock(&score_lock);
	if (--refcount > 0)
		goto out;

	info("closing SCORE session\n");
	ret = score_uninit(session);
	if (ret)
		err("score_uninit failed: %s\n", score_strerror(ret));
	session = NULL;

out:
	pthread_mutex_unlock(&score_lock);
}

int qoe_score_is_supported(int force_recheck)
{
	static int cached_status = -1;

	if (!force_recheck && cached_status >= 0)
		return cached_status;

	cached_status = kernel_module_is_loaded("bcm_score");

	return cached_status;
}

void qoe_score_fill_tuple(struct score_stream_tuple *dst, struct ct_tuple *src)
{
	if (src->family == AF_INET6) {
		dst->family = SCORE_FAMILY_IPV6;
		memcpy(&dst->source_ip_addr.ipv6, &src->src.ip.v6,
		       sizeof(src->src.ip.v6));
		memcpy(&dst->dest_ip_addr.ipv6, &src->dst.ip.v6,
		       sizeof(src->dst.ip.v6));
	} else {
		dst->family = SCORE_FAMILY_IPV4;
		memcpy(&dst->source_ip_addr.ipv4, &src->src.ip.v4,
		       sizeof(src->src.ip.v4));
		memcpy(&dst->dest_ip_addr.ipv4, &src->dst.ip.v4,
		       sizeof(src->dst.ip.v4));
	}
	dst->source_port = htons(src->src.port);
	dst->dest_port = htons(src->dst.port);
	dst->proto = src->proto;
}
#else
struct score_handle *qoe_score_get_session(void) { return NULL; }
int qoe_score_init(void) { return 0; }
void qoe_score_deinit(void) {}
int qoe_score_is_supported(int force_recheck) { return 0; }
void qoe_score_fill_tuple(struct score_stream_tuple *dst, struct ct_tuple *src) {}
#endif /* SCORE_SUPPORT */
