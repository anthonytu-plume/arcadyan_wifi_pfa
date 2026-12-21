/*
 * XTLV circular buffer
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
 * <<Broadcom-WL-IPTag/Dual:>>
 *
 * $Id: $
 *
 */

#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <bcmtlv.h>
#include <bcm_xtlv_cbuf.h>

/* xtlv circular buffer struct */
struct bcm_xtlv_cbuf_s {
	uint16 size;	/* size of buffer */
	uint16 evicted;	/* evicted count for sizing purposes */
	uint8 *read;	/* read pointer */
	uint8 *write;	/* write pointer */
	bool is_empty;	/* empty flag */
	uint8 buf[];	/* variable size array */
};

/* allocate and init circular buffer */
bcm_xtlv_cbuf_t *
bcm_xtlv_cbuf_init(osl_t *osh, uint16 size)
{
	bcm_xtlv_cbuf_t *cbuf;

	if (size == 0) {
		return NULL;
	}

	cbuf = (bcm_xtlv_cbuf_t *)
		MALLOCZ(osh, sizeof(*cbuf) + size);
	if (cbuf == NULL) {
		return NULL;
	}

	cbuf->size = size;
	cbuf->is_empty = TRUE;
	cbuf->read = cbuf->buf;
	cbuf->write = cbuf->buf;

	return cbuf;
}

/* deallocate circular buffer */
void
bcm_xtlv_cbuf_deinit(osl_t *osh, bcm_xtlv_cbuf_t *cbuf)
{
	MFREE(osh, cbuf, sizeof(*cbuf) + cbuf->size);
}

/* reset circular buffer */
void
bcm_xtlv_cbuf_reset(bcm_xtlv_cbuf_t *cbuf)
{
	cbuf->is_empty = TRUE;
	cbuf->read = cbuf->buf;
	cbuf->write = cbuf->buf;
}

/* remaining size from tlv before wrap */
static uint16
bcm_xtlv_cbuf_remain_before_wrap(bcm_xtlv_cbuf_t *cbuf, uint8 *tlv)
{
	return (cbuf->size - (tlv - cbuf->buf));
}

/* advance ptr within circular buffer by length */
static uint8 *
bcm_xtlv_cbuf_ptr_advance(bcm_xtlv_cbuf_t *cbuf, uint8 *ptr, uint16 len)
{
	uint8 *adv;

	ASSERT(len <= cbuf->size);

	adv = ptr + len;
	if (adv >= cbuf->buf + cbuf->size) {
		adv -= cbuf->size;
	}

	return adv;
}

/* evict oldest tlv from read ptr */
static void
bcm_xtlv_cbuf_evict(bcm_xtlv_cbuf_t *cbuf)
{
	bcm_xtlv_t *tlv;

	ASSERT(!cbuf->is_empty);

	/* wrap to start of buffer if not enough for header */
	if (bcm_xtlv_cbuf_remain_before_wrap(cbuf, cbuf->read) < BCM_XTLV_HDR_SIZE) {
		cbuf->read = cbuf->buf;
	}

	/* advance to next tlv */
	tlv = (bcm_xtlv_t *)cbuf->read;
	cbuf->read = bcm_xtlv_cbuf_ptr_advance(cbuf, (uint8 *)tlv,
		BCM_XTLV_HDR_SIZE + tlv->len);

	/* update empty flag */
	if (cbuf->read == cbuf->write) {
		cbuf->is_empty = TRUE;
	}

	cbuf->evicted++;
}

/* free size including wrap */
static uint16
bcm_xtlv_cbuf_free_size(bcm_xtlv_cbuf_t *cbuf)
{
	uint16 avail;

	if (cbuf->is_empty) {
		avail = cbuf->size;
	} else if (cbuf->read == cbuf->write) {
		avail = 0;
	} else if (cbuf->read < cbuf->write) {
		avail = cbuf->size - (cbuf->write - cbuf->read);
	} else {
		avail = cbuf->read - cbuf->write;
	}

	return avail;
}

/* data size including wrap */
uint16
bcm_xtlv_cbuf_data_size(bcm_xtlv_cbuf_t *cbuf)
{
	return cbuf->size - bcm_xtlv_cbuf_free_size(cbuf);
}

/* write tlv to circular buffer */
int
bcm_xtlv_cbuf_write(bcm_xtlv_cbuf_t *cbuf, uint16 id, uint16 len, uint8 *data)
{
	int ret = BCME_OK;
	uint16 size = len + BCM_XTLV_HDR_SIZE;
	uint16 remain;
	bcm_xtlv_t *tlv;

	/* tlv exceeds entire buffer */
	if (size > cbuf->size) {
		return BCME_NOMEM;
	}

	/* must have enough room without wrapping the tlv header */
	remain = bcm_xtlv_cbuf_remain_before_wrap(cbuf, cbuf->write);
	if (remain < BCM_XTLV_HDR_SIZE) {
		if (bcm_xtlv_cbuf_free_size(cbuf) < BCM_XTLV_HDR_SIZE) {
			/* evict to make room for tlv header */
			bcm_xtlv_cbuf_evict(cbuf);
		}

		/* wrap to start of buffer */
		cbuf->write = cbuf->buf;
	}

	/* evict until enough room for tlv */
	while (size > bcm_xtlv_cbuf_free_size(cbuf)) {
		bcm_xtlv_cbuf_evict(cbuf);
	}

	remain = bcm_xtlv_cbuf_remain_before_wrap(cbuf, cbuf->write);
	ASSERT(remain >= BCM_XTLV_HDR_SIZE);

	tlv = (bcm_xtlv_t *)cbuf->write;

	/* write tlv header */
	tlv->id = id;
	tlv->len = len;
	remain -= BCM_XTLV_HDR_SIZE;

	/* write tlv data */
	if (len <= remain) {
		/* no wrap */
#ifdef BCM_WCC_CODE // BCA tools coplaining this function.. need to enable __STDC_LIB_EXT1__
		(void)memcpy_s(tlv->data, remain, data, len);
	} else {
		/* data wraps */
		(void)memcpy_s(tlv->data, remain, data, remain);
		(void)memcpy_s(cbuf->buf, cbuf->size, &data[remain], (size_t)(len - remain));
#else

		(void)memcpy(tlv->data, data, len);
	} else {
		/* data wraps */
		(void)memcpy(tlv->data, data, remain);
		(void)memcpy(cbuf->buf, &data[remain], (size_t)(len - remain));

#endif
	}

	/* advance write ptr */
	cbuf->write = bcm_xtlv_cbuf_ptr_advance(cbuf, cbuf->write, size);

	cbuf->is_empty = FALSE;
	return ret;
}

/* read single tlv from circular buffer */
static uint16
bcm_xtlv_cbuf_read_single(bcm_xtlv_cbuf_t *cbuf, uint8 *outbuf, uint16 max)
{
	uint16 remain;
	bcm_xtlv_t *tlv;
	uint16 idx;

	if (cbuf->is_empty) {
		return 0;
	}

	/* wrap to start of buffer if not enough for header */
	if ((remain = bcm_xtlv_cbuf_remain_before_wrap(cbuf, cbuf->read)) <
		BCM_XTLV_HDR_SIZE) {
		cbuf->read = cbuf->buf;
		remain = cbuf->size;
	}
	ASSERT(remain >= BCM_XTLV_HDR_SIZE);

	tlv = (bcm_xtlv_t *)cbuf->read;

	if (max < BCM_XTLV_HDR_SIZE + tlv->len) {
		/* outbuf too small */
		return 0;
	}
	/* BCA tool  not supporting this function,need to enable __STDC_LIB_EXT1__ */
#ifdef BCM_WCC_CODE
	/* tlv header */
	(void)memcpy_s(outbuf, max, tlv, BCM_XTLV_HDR_SIZE);
#else
	/* tlv header */
	(void)memcpy(outbuf, tlv, BCM_XTLV_HDR_SIZE);
#endif
	idx = BCM_XTLV_HDR_SIZE;
	remain -= BCM_XTLV_HDR_SIZE;
#ifdef BCM_WCC_CODE
	/* tlv data */
	if (tlv->len <= remain) {
		/* no wrap */
		(void)memcpy_s(&outbuf[idx], (size_t)(max - idx), tlv->data, tlv->len);
		idx += tlv->len;
	} else {
		/* data wraps */
		(void)memcpy_s(&outbuf[idx], (size_t)(max - idx), tlv->data, remain);
		idx += remain;
		(void)memcpy_s(&outbuf[idx], (size_t)(max - idx), cbuf->buf,
			(size_t)(tlv->len - remain));
		idx += tlv->len - remain;
	}
#else

	/* tlv data */
	if (tlv->len <= remain) {
		/* no wrap */
		(void)memcpy(&outbuf[idx], tlv->data, tlv->len);
		idx += tlv->len;
	} else {
		/* data wraps */
		(void)memcpy(&outbuf[idx], tlv->data, remain);
		idx += remain;
		(void)memcpy(&outbuf[idx], cbuf->buf, (size_t)(tlv->len - remain));
		idx += tlv->len - remain;
	}

#endif /* BCM_WCC_CODE */
	/* advance to next tlv */
	cbuf->read = bcm_xtlv_cbuf_ptr_advance(cbuf, cbuf->read,
		BCM_XTLV_HDR_SIZE + tlv->len);

	/* update empty flag */
	if (cbuf->read == cbuf->write) {
		cbuf->is_empty = TRUE;
	}

	return idx;
}

/* read tlv from circular buffer */
uint16
bcm_xtlv_cbuf_read(bcm_xtlv_cbuf_t *cbuf, uint8 *outbuf, uint16 max)
{
	uint16 idx = 0;
	uint16 curr;

	/* keep reading until outbuf full */
	while ((curr = bcm_xtlv_cbuf_read_single(cbuf, &outbuf[idx], max - idx)) > 0) {
		idx += curr;
	}

	return idx;
}
