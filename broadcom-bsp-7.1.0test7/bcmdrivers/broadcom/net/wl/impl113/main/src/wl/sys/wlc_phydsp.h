/*
 * WAR-engine related declarations
 * Broadcom 802.11abg Networking Device Driver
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
 * $Id: wlc_phydsp.h 875699 2026-07-03 06:15:28Z $
 */

#ifndef _WLC_PHYDSP_H_
#define _WLC_PHYDSP_H_

/* Module states */
struct wlc_phydsp_info {
	wlc_info_t *wlc;
	uint srom_Ntx;
	uint mu_supported_Ntx;
	uint fw_rev;
	CONST uint16 *sym_map;
	CONST uint16 *sym_map_size;
};

#if defined(WLPHYDSP)

/* PHYDSP FW verison */
#define PHYDSP_FW_REV_NUM(Vmaj, Vmin) ((Vmaj)*10000 + (((Vmin) < 100)? ((Vmin)*100): (Vmin)))
#define PHYDSP_FW_REV                 PHYDSP_FW_REV_NUM(PHYDSP_FW_VER_MAJOR, PHYDSP_FW_VER_MINOR)

#define PHYDSP_FW_REV_MAJ(revnum)     (revnum/10000)
#define PHYDSP_FW_REv_MIN(revnum)     (revnum%10000)

#define PHYDSP_ACCESS_ITCM      0
#define PHYDSP_ACCESS_DTCM      1
#define PHYDSP_ACCESS_SHMEM     2
#define PHYDSP_ACCESS_IPCREGS   3

#define PHYDSP_RTCAP_SGI_NBIT    0x2
#define PHYDSP_RTCAP_LDPC_NBIT   0x4
#define PHYDSP_RTCAP_BCMSTA_NBIT 0x5
#define PHYDSP_RTCAP_NRX_NBIT    0x6

#define PHYDSP_CODE_OFFSET       0

#define PHYDSP_SYM_SIZE_INVALID  0
#define PHYDSP_SYM_ADDR_INVALID  0xfefe
#define PHYDSP_ADDR_INVALID      0xfefefefe
#define PHYDSP_SYM(SYM)                 (__phydsp_map_##SYM)
#define PHYDSP_SHARED_OFFSET(HW, SYM)   (phydsp_shared_offset(HW, PHYDSP_SYM(SYM)))
#define PHYDSP_SHARED_SIZE(HW, SYM)     (phydsp_shared_size(HW, PHYDSP_SYM(SYM)))

#define PHYDSP_GRP_USERS_MAX     4
#define PHYDSP_GRP_HIST_NUM      7
#define PHYDSP_GRP_HIST_SIZE    16
#define PHYDSP_GRP_HIST_BUFSIZE (PHYDSP_GRP_HIST_NUM*PHYDSP_GRP_HIST_SIZE)

#define PHYDSP_GRP_FORCED_NUM_MAX       8
#define PHYDSP_GRP_FORCED_SIZE          4
#define PHYDSP_GRP_FORCED_NUM(gf)       ((gf) & 0x00ff)

#define PHYDSP_IS_11BN(corerev)         (D11REV_GE(corerev, 141) && D11REV_LE(corerev, 156))

uint32 phydsp_shared_offset(wlc_hw_info_t *wlc_hw, unsigned int sym);
uint16 phydsp_shared_size(wlc_hw_info_t *wlc_hw, unsigned int sym);
void wlc_phydspfw_download(wlc_hw_info_t *wlc_hw);
void wlc_phydsp_update_ratecap(wlc_info_t *wlc, scb_t *scb, uint16 bfm_index, uint8 bfe_nr);

int wlc_phydsp_mu_txchains(wlc_info_t *wlc);

int wlc_phydsp_read(wlc_hw_info_t *wlc_hw, uint32 offset, uint16 len, uint16 *val, uint16 sel);
int wlc_phydsp_write(wlc_hw_info_t *wlc_hw, uint32 offset, uint16 len, uint16 *val, uint16 sel);
int wlc_phydsp_read32(wlc_hw_info_t *wlc_hw, uint32 offset, uint16 len, uint32 *val, uint16 sel);
int wlc_phydsp_write32(wlc_hw_info_t *wlc_hw, uint32 offset, uint16 len, uint32 *val, uint16 sel);
void wlc_phydsp_dtcm_setval16(wlc_hw_info_t *wlc_hw, uint32 offset, uint16 len, uint16 val);
void wlc_phydsp_dtcm_setval32(wlc_hw_info_t *wlc_hw, uint32 offset, uint16 len, uint32 val);

#define wlc_phydsp_itcm_read(a, b, c, d)        wlc_phydsp_read(a, b, c, d, PHYDSP_ACCESS_ITCM)
#define wlc_phydsp_dtcm_read(a, b, c, d)        wlc_phydsp_read(a, b, c, d, PHYDSP_ACCESS_DTCM)
#define wlc_phydsp_dtcm_write(a, b, c, d)       wlc_phydsp_write(a, b, c, d, PHYDSP_ACCESS_DTCM)
#define wlc_phydsp_dtcm_read32(a, b, c, d)      wlc_phydsp_read32(a, b, c, d, PHYDSP_ACCESS_DTCM)
#define wlc_phydsp_dtcm_write32(a, b, c, d)     wlc_phydsp_write32(a, b, c, d, PHYDSP_ACCESS_DTCM)
#define wlc_cm_shmem_read(a, b, c, d)           wlc_phydsp_read(a, b, c, d, PHYDSP_ACCESS_SHMEM)
#define wlc_cm_shmem_write(a, b, c, d)          wlc_phydsp_write(a, b, c, d, PHYDSP_ACCESS_SHMEM)
#define wlc_cm_shmem_read32(a, b, c, d)         wlc_phydsp_read32(a, b, c, d, PHYDSP_ACCESS_SHMEM)
#define wlc_cm_shmem_write32(a, b, c, d)        wlc_phydsp_write32(a, b, c, d, PHYDSP_ACCESS_SHMEM)
#define wlc_cm_ipcregs_read(a, b, c, d)         wlc_phydsp_read32(a, b, c, d, PHYDSP_ACCESS_IPCREGS)
#define wlc_cm_ipcregs_status_read(a, d)        wlc_cm_ipcregs_read(a, 0, 4, d)
#define wlc_cm_ipcregs_chan_read(a, b, d)       wlc_cm_ipcregs_read(a, ((b)+1)*8, 6, d)

#define PHYDSP_DTCM_GETVAR(HW, SYM, arg)        wlc_phydsp_dtcm_read(HW, \
						PHYDSP_SHARED_OFFSET(HW, SYM), \
						PHYDSP_SHARED_SIZE(HW, SYM), arg)
#define PHYDSP_DTCM_GETBUF16_OFFSET(HW, SYM, off, arg, n)  wlc_phydsp_dtcm_read(HW, \
						PHYDSP_SHARED_OFFSET(HW, SYM) + (off), n, arg)
#define PHYDSP_DTCM_GETVAL16_OFFSET(HW, SYM, off, arg)  wlc_phydsp_dtcm_read(HW, \
						PHYDSP_SHARED_OFFSET(HW, SYM) + (off), 1, arg)
#define PHYDSP_DTCM_GETVAL32_OFFSET(HW, SYM, off, arg)  wlc_phydsp_dtcm_read32(HW, \
						(PHYDSP_SHARED_OFFSET(HW, SYM)>>1) + (off), 1, arg)
#define PHYDSP_DTCM_SETVAL16_OFFSET(HW, SYM, off, val)  wlc_phydsp_dtcm_setval16(HW, \
						PHYDSP_SHARED_OFFSET(HW, SYM) + (off), 1, val)
#define PHYDSP_DTCM_SETVAL32_OFFSET(HW, SYM, off, val)  wlc_phydsp_dtcm_setval32(HW, \
						(PHYDSP_SHARED_OFFSET(HW, SYM)>>1) + (off), 1, val)
#define PHYDSP_DTCM_GETVAL16(HW, SYM, arg)      PHYDSP_DTCM_GETVAL16_OFFSET(HW, SYM, 0, arg)
#define PHYDSP_DTCM_GETVAL32(HW, SYM, arg)      PHYDSP_DTCM_GETVAL32_OFFSET(HW, SYM, 0, arg)
#define PHYDSP_DTCM_SETVAL16(HW, SYM, val)      PHYDSP_DTCM_SETVAL16_OFFSET(HW, SYM, 0, val)
#define PHYDSP_DTCM_SETVAL32(HW, SYM, val)      PHYDSP_DTCM_SETVAL32_OFFSET(HW, SYM, 0, val)
#define PHYDSP_DTCM_GETBUF16(HW, SYM, arg, n)   PHYDSP_DTCM_GETBUF16_OFFSET(HW, SYM, 0, arg, n)

#define MUPPR_VHT(tbl, rate)    ((tbl[(rate)]) & 0xff)
#define MUPPR_HE(tbl, rate)     (((tbl[(rate)]) >> 8) & 0xff)
#define MUPPR(tbl, rate, ff)    (((ff) == 0) ? (MUPPR_VHT((tbl), (rate))) : \
						(MUPPR_HE((tbl), (rate))))

//////////////
// V2M v5.0 //
//////////////
#define V2M_V5_MSGID_GRP_VHT    2
#define V2M_V5_MSGID_GRP_HE     6
#define V2M_V5_MSGID_GRP_EHT    10

#define GID_FROM_GRPINFO(grpinfo) ((grpinfo) & 0x3F)
#define SGI_FROM_GRPINFO(grpinfo) (((grpinfo) >> 15) & 0x1)
#define TXPWR_FROM_GRPINFO(grpinfo) (((grpinfo) >> 8) & 0x7F)

#define MU_TXVIDX_INVALID   0xFF
#define MU_FGRPIDX_INVALID  MUCLIENT_NUM
#define MU_LINKIDX_INVALID  D11_RATE_LINK_MEM_IDX_INVALID

////////////////////////////////////////
// V2M v5.x: EHT has no valid fgrpIdx //
////////////////////////////////////////
#define MU_FGRPIDX_FROM_LINKIDX

typedef struct
{
	uint8   bytelen;    // w[0][0:7]    length in bytes
	uint8   msgID;      // w[0][8:15]   msgID
	uint16  seqnum;     // w[1]         seqence number
	uint8   nusr;       // w[2][0:7]    number of users
	uint8   rsvd;       // w[2][8:15]
	uint16  group_info; // w[3][0:15]   error code or SGI_TxPwr_GID
} __attribute__ ((packed)) v2m_hdr_grp_v5_t;

typedef struct
{
	uint8   txvIdx;     // w[0][0:7]    txvIdx
	uint8   ndpPwr;     // w[0][8:15]   NDP Pwr
	uint16  linkIdx:9;  // w[1][0:8]    linkIdx
	uint16  fgrpIdx:5;  // w[1][9:13]   fgrpIdx
	uint16  rsvd:2;     // w[1][14:15]
	uint8   rate;       // w[2][0:8]    Nss+MCS
	 int8   snr;        // w[2][8:15]   SNR in dB
} __attribute__ ((packed)) v2m_usr_grp_v5_t;

typedef struct
{
	v2m_hdr_grp_v5_t hdr;
	v2m_usr_grp_v5_t usr[4];
} __attribute__ ((packed)) v2m_msg_grp_v5_t;

typedef struct
{
	uint8   rate;       // w[0][0:7]    Nss+MCS
	uint8   uIdx;       // w[0][8:15]
} __attribute__ ((packed)) forced_grp_usr_t;

typedef struct
{
	forced_grp_usr_t   usr[4];
} __attribute__ ((packed)) forced_grp_t;

//////////////////////////////////
// MMU PPDU INFO from PHYDSP FW //
//////////////////////////////////
typedef struct {
	uint16    nssmcs:8;   /* w[0,7:0]  */
	uint16    txvidx:8;   /* w[0,15:8] */
	uint16    txcnt;      /* w[1]      */
	uint16    txfail;     /* w[2]      */
} __attribute__ ((packed)) mmuppdu_info_usr_t;

typedef struct {
	uint16              seqnum; /* w[0]      */
	uint16              vidx:8; /* w[1,7:0]  */
	uint16              nusr:8; /* w[1,15:7] */
	mmuppdu_info_usr_t  usr[4]; /* w[9:2]    */
	uint8               per[4];
} __attribute__ ((packed)) mmuppdu_info_t;

#define MU_GROUP_FMT_VHT 0
#define MU_GROUP_FMT_HE  1
#define MU_GROUP_FMT_EHT 2

#if defined(BCMDBG)
/* dump phydsp code info */
void wlc_phydsp_code_info(wlc_info_t *wlc, struct bcmstrbuf *b);
#endif

/* attach/detach */
extern wlc_phydsp_info_t * BCMATTACHFN(wlc_phydsp_attach)(wlc_info_t *wlc);
extern void BCMATTACHFN(wlc_phydsp_detach)(wlc_phydsp_info_t *phydsp);

#endif /* WLPHYDSP */

#endif /* _WLC_PHYDSP_H_ */
