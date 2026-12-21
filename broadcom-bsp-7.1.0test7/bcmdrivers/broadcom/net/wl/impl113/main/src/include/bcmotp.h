/*
 * OTP support.
 *
 * Copyright (C) 2026, Broadcom. All Rights Reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 *
 * <<Broadcom-WL-IPTag/Open:>>
 *
 * $Id: bcmotp.h 877892 2026-08-25 01:32:32Z $
 */

#ifndef	_bcmotp_h_
#define	_bcmotp_h_

/* OTP regions */
#define OTP_HW_RGN	1
#define OTP_SW_RGN	2
#define OTP_CI_RGN	4
#define OTP_FUSE_RGN	8
#define OTP_NW_RGN	9
#define OTP_ALL_RGN	0xf	/* From h/w region to end of OTP including checksum */

/* OTP Size */
#define OTP_SZ_MAX		(16384/8)	/* maximum bytes read/written in one go */

/* Fixed size subregions sizes in words */
#define OTPGU_CI_SZ		2
#define OTP_NW_SZ		0x14
#define OTP_NW_BASE		0x9c

/* OTP bit offset for HW config options */
#define OTP_HW_CONFIG_OPTIONS_BITS	7
#define OTP67XX_HW_CONFIG_OPTIONS_0	724 /* OTP bit[724] for 6726, 6711 and 6718 */
#define OTP6719_HW_CONFIG_OPTIONS_0	980 /* OTP bit[980] for 6719 and 6712 */
#define OTPFLAG_6726_HI_VOLT_DIS_BIT	(1<<2)   /* OTP bit[726], bit 2 in otpflag */
#define OTPFLAG_6718_HI_VOLT_DIS_BIT	OTPFLAG_6726_HI_VOLT_DIS_BIT
#define OTPFLAG_6719_OTP_BIT980		1

/* OTP bit offset for PROCESS which is set in Wafer Sort sub-region of Manufacturer info */
#define OTP_PROCESS_BASE		0	/* OTP bit[15:0] */
#define OTP_PROCESS_BITS		16
#define OTP_PROCESS_UNSPECIFIED		0x0	/* default value for unspecfied */

/* OTP bit offset for FOUNDRY FAB which is set in FINAL Test sub-region of Manufacturer info */
#define OTP_FOUNDRY_FAB_BITS		5
#define OTP_FOUNDRY_FAB_0		256 /* OTP bit[256] for 6726, 6711, 6718 and 6719 */

/* OTP usage */
#define OTP4325_FM_DISABLED_OFFSET	188

/* 47722 OTP CHIPVAR (chip variant) field - 1=BT die present on MCM */
#define CHIPVAR_47722_BT_DIE_PRESENT	1

#ifdef BCMNVRAMW
/* Global RDE index for chips not having an OTP PMU resource. */
#define OTP_GLOBAL_RDE_IDX 0xFF
#endif

#ifdef BCMOTPWRTYPE
#define OTPWRTYPE(owt)  (BCMOTPWRTYPE)
#else
#define OTPWRTYPE(owt)  (owt)
#endif

#define OTP6719B0_SLICE0(sih)	(BCM6719_CHIP(sih->chip) && (sih->chiprev <= 0x1) && \
				(OSL_SLICE(si_osh(sih)) == 0))
#define OTP6719B0_SLICE1(sih)	(BCM6719_CHIP(sih->chip) && (sih->chiprev <= 0x1) && \
				(OSL_SLICE(si_osh(sih)) == 1))

#define GCI_OTP6719B0_COREUNIT(sih)	((BCM6719_CHIP(sih->chip) && (sih->chiprev <= 0x1)) ? \
					(uint)(-1) : 0)

/* Exported functions */
extern int	otp_status(void *oh);
extern int	otp_size(void *oh);
extern bool	otp_isunified(void *oh);
extern uint16	otp_avsbitslen(void *oh);
extern uint16	otp_read_bit(void *oh, uint offset);
extern void*	otp_init(si_t *sih);
#if !defined(BCMDONGLEHOST)
extern int	otp_read_region(si_t *sih, int region, uint16 *data, uint *wlen);
extern int	otp_read_word(si_t *sih, uint wn, uint16 *data);
extern int	otp_nvread(void *oh, char *data, uint *len);
#ifdef BCMNVRAMW
extern int	otp_write_region(si_t *sih, int region, uint16 *data, uint wlen, uint flags);
extern int	otp_write_word(si_t *sih, uint wn, uint16 data);
extern int	otp_lock(si_t *sih);
extern int	otp_nvwrite(void *oh, uint16 *data, uint wlen);
#endif /* BCMNVRAMW */
#endif /* !defined(BCMDONGLEHOST) */

#if defined(WLTEST)
extern int	otp_dump(void *oh, int arg, char *buf, uint size);
extern int	otp_read(void *oh, void *arg, char *buf, uint size);
extern int	otp_dumpstats(void *oh, int arg, char *buf, uint size);
#endif

#if !defined(BCMDONGLEHOST) && defined(BCMNVRAMW)
extern int otp_write_bits(void *oh, uint offset, int bits, uint8* data);
extern int otp_ecc_write(void *oh, uint offset, uint32 data, uint32 type);

#ifdef OTP_DEBUG
extern int otp_verify1x(void *oh, uint off, uint fuse);
extern int otp_read1x(void *oh, uint off, uint fuse);
extern int otp_write_ones(void *oh, uint off, uint bits);
extern int otp_write_ones_old(void *oh, uint off, uint bits);
#endif
#endif /* !defined(BCMDONGLEHOST) && defined(BCMNVRAMW) */

extern int	otp_ecc_rows_dump(void *oh, int *arg, char *buf, uint size);

extern uint32 otp_ecc_status(si_t *sih, uint offset);
extern int otp_ecc_enable(si_t *sih, uint enab);
extern int otp_ecc_clear_dblerrbit(si_t *sih);

extern int otp_pcie_hwhdr_sz(si_t *sih);

/**
 * otp_read_bits - Read bits
 * @sih: SI handle
 * @offset: Bit offset from start of OTP data (0-based)
 * @bits: Number of bits to read
 * @data: Output buffer to store read data
 *
 * Returns: 0 on success, -1 on error
 *
 * This function reads a specified number of bits
 * starting at the given bit offset. The data is stored in the output buffer
 * in little-endian format (LSB first).
 */
extern int otp_read_bits(si_t *sih, uint32 offset, uint32 bits, uint8 *data);

#endif /* _bcmotp_h_ */
