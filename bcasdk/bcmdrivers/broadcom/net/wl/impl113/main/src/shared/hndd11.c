/*
 * Generic functions for d11 access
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
 * $Id: hndd11.c 877874 2026-08-24 17:20:35Z $
 */

#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <siutils.h>
#include <d11.h>
#include <hndd11.h>
#include <bcmendian.h>

static uint16
hndd11_read_objmem16(osl_t *osh, d11regs_info_t *regsinfo, uint offset, uint32 sel)
{
	volatile uint16* objdata_lo;
	volatile uint16* objdata_hi;
	uint16 v;

	objdata_lo = (volatile uint16*)(uintptr)D11_objdata(regsinfo);
	objdata_hi = objdata_lo + 1;

	W_REG(osh, D11_objaddr(regsinfo), sel | (offset >> 2));
	(void)R_REG(osh, D11_objaddr(regsinfo));
	if (offset & 2) {
		v = R_REG(osh, objdata_hi);
	} else {
		v = R_REG(osh, objdata_lo);
	}

	return v;
}

static void
hndd11_write_objmem16(osl_t *osh, d11regs_info_t *regsinfo, uint offset, uint16 v, uint32 sel)
{
	volatile uint16* objdata_lo;
	volatile uint16* objdata_hi;

	ASSERT((offset & 1) == 0);

	objdata_lo = (volatile uint16*)(uintptr)D11_objdata(regsinfo);
	objdata_hi = objdata_lo + 1;

	W_REG(osh, D11_objaddr(regsinfo), sel | (offset >> 2));
	(void)R_REG(osh, D11_objaddr(regsinfo));
	if (offset & 2) {
		W_REG(osh, objdata_hi, v);
	} else {
		W_REG(osh, objdata_lo, v);
	}
}

/**
 * Copy a piece of shared memory of type SHM to a buffer.
 * SHM 'offset' needs to be an even address and
 * Buffer length 'len' must be an even number of bytes
 */
void
hndd11_copyfrom_shm(si_t *sih, uint coreunit, uint offset, void* buf, int len)
{
	osl_t *osh = si_osh(sih);
	uint8* p = (uint8*)buf;
	int i;
	uint16 v16;
	d11regs_info_t regsinfo;
	uint32 ret = BCME_OK;

	/* offset and len need to be even */
	ASSERT((offset & 1) == 0);
	ASSERT((len & 1) == 0);

	if (len <= 0)
		goto exit;

	ret = hndd11_get_reginfo(sih, &regsinfo, coreunit);

	if (ret != BCME_OK)
		goto exit;

	for (i = 0; i < len; i += 2) {
		v16 = ltoh16(hndd11_read_objmem16(osh, &regsinfo, offset + i, OBJADDR_SHM_SEL));
		p[i] = v16 & 0xFF;
		p[i+1] = (v16 >> 8) & 0xFF;
	}

exit:
	return;
}

/**
 * Copy a buffer to shared memory of type SHM.
 * SHM 'offset' needs to be an even address and
 * Buffer length 'len' must be an even number of bytes
 */
void
hndd11_copyto_shm(si_t *sih, uint coreunit, uint offset, const void* buf, int len)
{
	osl_t *osh = si_osh(sih);
	d11regs_info_t regsinfo;
	const uint8* p = (const uint8*)buf;
	int i;
	uint16 v16;

	/* offset and len need to be even */
	ASSERT((offset & 1) == 0);
	ASSERT((len & 1) == 0);

	if (len <= 0)
		return;

	hndd11_get_reginfo(sih, &regsinfo, coreunit);

	for (i = 0; i < len; i += 2) {
		v16 = htol16(p[i] | (p[i+1] << 8));
		hndd11_write_objmem16(osh, &regsinfo, offset + i, v16, OBJADDR_SHM_SEL);
	}
}

uint32
hndd11_bm_write(osl_t *osh, d11regs_info_t *regsinfo, uint32 offset,
		uint32 len, const uint32 *buf)
{
	uint32 i = 0;
	ASSERT(ISALIGNED(offset, sizeof(uint32)));

	/* program base */
	W_REG(osh, D11_XMT_TEMPLATE_RW_PTR(regsinfo), offset);

	/* populate BM from base, ptr will auto increment */
	for (i = 0; i < len; i++, buf++) {
		W_REG(osh, D11_XMT_TEMPLATE_RW_DATA(regsinfo), *buf);
	}

	return (uint32)R_REG(osh, D11_XMT_TEMPLATE_RW_PTR(regsinfo));
}

int
hndd11_get_reginfo(si_t *sih, d11regs_info_t *regsinfo, uint coreunit)
{
	uint origidx = 0;
	int d11rev;
	uint32 ret = BCME_ERROR;

	if (!regsinfo)
		goto done;

	origidx = si_coreidx(sih);
	regsinfo->regs = si_setcore(sih, D11_CORE_ID, coreunit);
	if (!regsinfo->regs)
		goto done;

	d11rev = si_corerev(sih);
	si_setcoreidx(sih, origidx);

	ret = d11regs_select_offsets_tbl(&regsinfo->regoffsets, d11rev);

done:
	return ret;
}

#if defined(HNDD11_DBG_BMDUMP) && HNDD11_DBG_BMDUMP
void
hndd11_bm_dump(osl_t *osh, d11regs_info_t *regsinfo, uint32 offset, uint32 len)
{
	uint32 i = 0;

	HNDD11_DBG(("%s:\nDumping BM from offsets : 0x%08x to 0x%08x\n",
		__FUNCTION__, offset, offset + ((len - 1) * sizeof(uint32))));

	W_REG(osh, XMT_TEMPLATE_RW_PTR(regsinfo), offset);

	for (i = 0; i < len; i++) {
		FCBS_DBG(("%02d | 0x%08x : 0x%08x\n", i,
			R_REG(osh, XMT_TEMPLATE_RW_PTR(regsinfo)),
			R_REG(osh, D11_XMT_TEMPLATE_RW_DATA(regsinfo))));
	}
	HNDD11_DBG(("\n"));
}
#else
void hndd11_bm_dump(osl_t *osh, d11regs_info_t *regsinfo, uint32 offset,
		uint32 len) {}
#endif /* HNDD11_DBG_BMDUMP */
