/*
 * Routines to access SPROM and to parse SROM variables.
 *
 * Despite its file name, OTP contents is also parsed in this file.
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
 * $Id: bcmsrom.c 880528 2026-10-14 00:10:37Z $
 */

/*
 * List of non obvious preprocessor defines used in this file and their meaning:
 * DONGLEBUILD    : building firmware that runs on the dongle's CPU
 * BCM_DONGLEVARS : NVRAM variables can be read from OTP/S(P)ROM.
 * When host may supply nvram vars in addition to the ones in OTP/SROM:
 * 	BCMHOSTVARS    		: full nic / full dongle
 * BCMDONGLEHOST  : defined when building DHD, code executes on the host in a dongle environment.
 * DHD_SPROM      : defined when building a DHD that supports reading/writing to SPROM
 */

#include <bcm_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmstdarg.h>
#include <bcmutils.h>
#include <hndsoc.h>
#include <sbchipc.h>
#include <bcmdevs.h>
#include <bcmendian.h>
#include <pcicfg.h>
#include <siutils.h>
#include <bcmsrom.h>
#include <bcmsrom_tbl.h>

#include <bcmnvram.h>
#include <bcmotp.h>
#if defined(WLTEST) || defined(DHD_SPROM) || defined(BCMDBG)
#include <sbsprom.h>
#endif
#include <ethernet.h>	/* for sprom content groking */

#include <sbgci.h>

/* HW spin lock */
#define SROM_HW_SPIN_LOCK(sih)			\
do {						\
	if (MULTISLICE_WLAN_CHIP(sih->chip)) {	\
		si_pcie_hw_spin_lock(sih);	\
	}					\
} while (0)
#define SROM_HW_SPIN_UNLOCK(sih)		\
do {						\
	if (MULTISLICE_WLAN_CHIP(sih->chip)) {	\
		si_pcie_hw_spin_unlock(sih);	\
	}					\
} while (0)

#if defined(BCMDBG_ERR) || defined(WLTEST)
#define BS_ERROR(args)	printf args
#else
#define BS_ERROR(args)
#endif	/* defined(BCMDBG_ERR) || defined(WLTEST) */

/** a set of primitive operations both applicable to uWire and SPI SPROMs */
enum sprom_op_e {
	SPROM_OP_RD = 0,	/** read a 16 bit word from SPROM */
	SPROM_OP_WR,		/** write a 16 bit word to SPROM */
	SPROM_OP_WRLOCK		/** set or reset SPROM write lock */
};

#if !defined(BCMDONGLEHOST) && defined(CMWIFI) && defined(BCMEXTNVM)
extern int BCMATTACHFN(cmwifi_sromvars_map)(si_t *sih, uint chipId, void *buf, uint nbytes);
#endif /* !defined(BCMDONGLEHOST) && defined(CMWIFI) && defined(BCMEXTNVM) */

/**
 * At HW start of day, the lower part of the SPROM is copied to a 512 words (8192 bits) large
 * shadow RAM in the ChipCommon core.
 *
 * @param[in] curmap  Contains host start address of PCI BAR0 window
 *
 * @return  A byte pointer to the start of the 'SROM/OTP shadow area'
 */
uint8 *
srom_offset(si_t *sih, void *curmap)
{
	if ((sih->cccaps & CC_CAP_SROM) == 0)
		return NULL;

#if !defined(DSLCPE) && !defined(DSLCPE_WOMBO)
	if (BUSTYPE(sih->bustype) == SI_BUS)
		return (uint8 *)((uintptr)SI_ENUM_BASE_PA(sih) + CC_SROM_OTP);
#endif /* !DSLCPE && !DSLCPE_WOMBO */

	return (uint8 *)curmap + PCI_16KB0_CCREGS_OFFSET + CC_SROM_OTP;
}

#if defined(WLTEST) || defined(DHD_SPROM) || defined(BCMDBG)
#define WRITE_ENABLE_DELAY	500	/* 500 ms after write enable/disable toggle */
#define WRITE_WORD_DELAY	20	/* 20 ms between each word write */
#endif

#ifdef DONGLEBUILD
extern char *_vars;
extern uint _varsz;
char * BCMATTACHDATA(_vars_otp) = NULL;
#define DONGLE_STORE_VARS_OTP_PTR(v)	(_vars_otp = (v))
#else
#define DONGLE_STORE_VARS_OTP_PTR(v)
#endif

/* srom version check: Current valid versions are: 1-5, 8-11, 12, 13, 15, 16, 17, 18, 19, 20
 * This is a bit mask of all valid SROM versions.
 */
#define VALID_SROMREV   0x001fbf3e

void varbuf_init(varbuf_t *b, char *buf, uint size);
int varbuf_append(varbuf_t *b, const char *fmt, ...);

#if !defined(BCMDONGLEHOST)
void _initvars_srom_pci(si_t *sih, uint8 sromrev, uint16 *srom, uint off, varbuf_t *b);
int initvars_srom_pci(si_t *sih, void *curmap, char **vars, uint *count);
#if !defined(DONGLEBUILD)
static bool flash_nvram_present(si_t *sih, osl_t *osh, char **vars);
#endif
#endif /* !defined(BCMDONGLEHOST) */

#if !defined(BCMDONGLEHOST) && !defined(BCMPCIEDEV_ENABLED)
int initvars_si(si_t *sih, char **vars, uint *count);
#endif /* !BCMDONGLEHOST && !BCMPCIEDEV_ENABLED */
int sprom_read_pci(osl_t *osh, si_t *sih, uint16 *sprom, uint wordoff, uint16 *buf,
                          uint nwords, bool check_crc);
#if !defined(BCMDONGLEHOST)
#if defined(BCMNVRAMW) || defined(BCMNVRAMR)
static int otp_read_pci(osl_t *osh, si_t *sih, uint16 *buf, uint bufsz);
#endif /* defined(BCMNVRAMW) || defined(BCMNVRAMR) */
#endif /* !defined(BCMDONGLEHOST) */

static uint16 srom_cc_cmd(si_t *sih, osl_t *osh, chipcregs_t *cc,
                          enum sprom_op_e op, uint wordoff, uint16 data);

#if !defined(BCMDONGLEHOST)
static int initvars_table(osl_t *osh, char *start, char *end, char **vars, uint *count);
static int initvars_only_prefixed(si_t *sih, osl_t *osh, char **vp, uint len);
int dbushost_initvars_flash(si_t *sih, osl_t *osh, char **base, uint len);
#endif /* !defined(BCMDONGLEHOST) */
uint srom_vars_len(char *vars, int vars_len);

uint16 BCMATTACHDATA(caldata_array)[SROM_MAX/2];

/* BCMHOSTVARS is enabled only if WLTEST is enabled or BCMEXTNVM is enabled */
#if defined(BCMHOSTVARS)
/* Also used by wl_readconfigdata for vars download */
char BCMATTACHDATA(mfgsromvars)[VARS_MAX];
int BCMATTACHDATA(defvarslen) = 0;
#endif

#if !defined(BCMDONGLEHOST)
/* BCMHOSTVARS is enabled only if WLTEST is enabled or BCMEXTNVM is enabled */
#if defined(BCMHOSTVARS)
static char BCMATTACHDATA(defaultsromvars_wltest)[] =
	"macaddr=00:90:4c:f8:00:01\0"
	"et0macaddr=00:11:22:33:44:52\0"
	"et0phyaddr=30\0"
	"et0mdcport=0\0"
	"gpio2=robo_reset\0"
	"boardvendor=0x14e4\0"
	"boardflags=0x210\0"
	"boardflags2=0\0"
	"boardtype=0x04c3\0"
	"boardrev=0x1100\0"
	"sromrev=8\0"
	"devid=0x432c\0"
	"ccode=0\0"
	"regrev=0\0"
	"ledbh0=255\0"
	"ledbh1=255\0"
	"ledbh2=255\0"
	"ledbh3=255\0"
	"leddc=0xffff\0"
	"aa2g=3\0"
	"ag0=2\0"
	"ag1=2\0"
	"aa5g=3\0"
	"aa0=2\0"
	"aa1=2\0"
	"txchain=3\0"
	"rxchain=3\0"
	"antswitch=0\0"
	"itt2ga0=0x20\0"
	"maxp2ga0=0x48\0"
	"pa2gw0a0=0xfe9e\0"
	"pa2gw1a0=0x15d5\0"
	"pa2gw2a0=0xfae9\0"
	"itt2ga1=0x20\0"
	"maxp2ga1=0x48\0"
	"pa2gw0a1=0xfeb3\0"
	"pa2gw1a1=0x15c9\0"
	"pa2gw2a1=0xfaf7\0"
	"tssipos2g=1\0"
	"extpagain2g=0\0"
	"pdetrange2g=0\0"
	"triso2g=3\0"
	"antswctl2g=0\0"
	"tssipos5g=1\0"
	"extpagain5g=0\0"
	"pdetrange5g=0\0"
	"triso5g=3\0"
	"antswctl5g=0\0"
	"cck2gpo=0\0"
	"ofdm2gpo=0\0"
	"mcs2gpo0=0\0"
	"mcs2gpo1=0\0"
	"mcs2gpo2=0\0"
	"mcs2gpo3=0\0"
	"mcs2gpo4=0\0"
	"mcs2gpo5=0\0"
	"mcs2gpo6=0\0"
	"mcs2gpo7=0\0"
	"cddpo=0\0"
	"stbcpo=0\0"
	"bw40po=4\0"
	"bwduppo=0\0"
	"END\0";

static char BCMATTACHDATA(defaultsromvars_6726)[] =
	"sromrev=18\0"
	"boardrev=0x1101\0"
	"boardflags=0x10001000\0"
	"boardflags2=0x0\0"
	"boardtype=0xa36\0"
	"devid=0x6031\0"
#if defined(BCMQT) && defined(BCMQT_PHYLESS)
	"phy_qt_radioid=0x50e7\0"
	"phy_qt_phyrev=0x84\0"
#endif /* BCMQT && BCMQT_PHYLESS */
	"subvid=0x14e4\0"
	"boardflags3=0x0\0"
	"boardnum=9999\0"
	"macaddr=00:90:4c:3d:83:18\0"
	"ccode=0x0\0"
	"regrev=0\0"
	"aa2g=15\0"
	"aa5g=15\0"
	"agbg0=0\0"
	"agbg1=0\0"
	"agbg2=0\0"
	"aga0=0\0"
	"aga1=0\0"
	"aga2=0\0"
	"txchain=15\0"
	"rxchain=15\0"
	"antswitch=0\0"
	"tssiposslope2g=1\0"
	"epagain2g=0\0"
	"pdgain2g=0\0"
	"tworangetssi2g=0\0"
	"papdcap2g=0\0"
	"femctrl=2\0"
	"tssiposslope5g=1\0"
	"epagain5g=0\0"
	"pdgain5g=0\0"
	"tworangetssi5g=0\0"
	"papdcap5g=0\0"
	"gainctrlsph=0\0"
	"tempthresh=110\0"
	"tempoffset=255\0"
	"rawtempsense=0x20\0"
	"measpower=0x0\0"
	"tempsense_slope=0xff\0"
	"tempcorrx=0x3f\0"
	"tempsense_option=0x3\0"
	"xtalfreq=80000\0"
	"pa5gbw4080a1=0x0,0x739c,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
	"phycal_tempdelta=40\0"
	"temps_period=10\0"
	"temps_hysteresis=5\0"
	"measpower1=0x0\0"
	"measpower2=0x0\0"
	"tssifloor2g=0x1c\0"
	"tssifloor5g=0x0,0x300,0x35a,0x35a\0"
	"pdoffset2g40ma0=0\0"
	"pdoffset2g40ma1=0\0"
	"pdoffset2g40ma2=0\0"
	"pdoffset2g40mvalid=0\0"
	"pdoffset40ma0=0\0"
	"pdoffset40ma1=0\0"
	"pdoffset40ma2=0\0"
	"pdoffset80ma0=65535\0"
	"pdoffset80ma1=0\0"
	"pdoffset80ma2=0\0"
	"subband5gver=0x5\0"
	"paparambwver=0\0"
	"rx5ggainwar=0\0"
	"pa5gbw4080a0=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x14a5\0"
	"pa5gbw40a0=0x0,0x0,0x0,0x2020,0x3820,0x2020,0x3820,0x0,0x0,0x0,0x0,0x0\0"
	"pa5gbw80a0=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x14a5\0"
	"cckbw202gpo=8738\0"
	"cckbw20ul2gpo=8738\0"
	"mcsbw202gpo=3433731650\0"
	"mcsbw402gpo=3433731650\0"
	"dot11agofdmhrbw202gpo=43686\0"
	"ofdmlrbw202gpo=8770\0"
	"mcsbw205glpo=2558944322\0"
	"mcsbw405glpo=2575721538\0"
	"mcsbw805glpo=2844156994\0"
	"mcsbw205gmpo=2558944322\0"
	"mcsbw405gmpo=2558944322\0"
	"mcsbw805gmpo=2844156994\0"
	"mcsbw205ghpo=2288411714\0"
	"mcsbw405ghpo=2288411714\0"
	"mcsbw805ghpo=2826331202\0"
	"mcslr5glpo=0\0"
	"mcslr5gmpo=0\0"
	"mcslr5ghpo=0\0"
	"sb20in40hrpo=0\0"
	"sb20in80and160hr5glpo=0\0"
	"sb40and80hr5glpo=0\0"
	"sb20in80and160hr5gmpo=0\0"
	"sb40and80hr5gmpo=0\0"
	"sb20in80and160hr5ghpo=0\0"
	"sb40and80hr5ghpo=0\0"
	"sb20in40lrpo=0\0"
	"sb20in80and160lr5glpo=0\0"
	"sb40and80lr5glpo=0\0"
	"sb20in80and160lr5gmpo=0\0"
	"sb40and80lr5gmpo=0\0"
	"sb20in80and160lr5ghpo=0\0"
	"sb40and80lr5ghpo=0\0"
	"dot11agduphrpo=14\0"
	"dot11agduplrpo=0\0"
	"sar2g=18\0"
	"sar5g=15\0"
	"noiselvl2ga0=31\0"
	"noiselvl2ga1=31\0"
	"noiselvl2ga2=31\0"
	"noiselvl5ga0=31,31,31,31\0"
	"noiselvl5ga1=31,31,31,31\0"
	"noiselvl5ga2=31,31,31,31\0"
	"eu_edthresh2g=255\0"
	"eu_edthresh5g=255\0"
	"rxgainerr2ga0=8\0"
	"rxgainerr2ga1=0\0"
	"rxgainerr2ga2=4\0"
	"rxgainerr5ga0=4,8,6,10\0"
	"rxgainerr5ga1=0,30,30,26\0"
	"rxgainerr5ga2=2,0,2,30\0"
	"rpcal2g=0\0"
	"rpcal5gb0=0\0"
	"rpcal5gb1=0\0"
	"rpcal5gb2=0\0"
	"rpcal5gb3=0\0"
	"txidxcap2g=0\0"
	"txidxcap5g=0\0"
	"pdoffsetcckma0=0\0"
	"pdoffsetcckma1=0\0"
	"pdoffsetcckma2=0\0"
	"boardflags4=0x12230008\0"
	"pdoffsetcck=165\0"
	"pdoffset20in40m5gb0=27482\0"
	"pdoffset20in40m5gb1=27482\0"
	"pdoffset20in40m5gb2=27482\0"
	"pdoffset20in40m5gb3=27482\0"
	"pdoffset20in40m5gb4=27482\0"
	"pdoffset40in80m5gb0=0\0"
	"pdoffset40in80m5gb1=0\0"
	"pdoffset40in80m5gb2=0\0"
	"pdoffset40in80m5gb3=0\0"
	"pdoffset40in80m5gb4=0\0"
	"pdoffset20in80m5gb0=27482\0"
	"pdoffset20in80m5gb1=27482\0"
	"pdoffset20in80m5gb2=27482\0"
	"pdoffset20in80m5gb3=27482\0"
	"pdoffset20in80m5gb4=29530\0"
	"mcsbw205gx1po=2288411714\0"
	"mcsbw405gx1po=2288411714\0"
	"mcsbw805gx1po=2825282626\0"
	"mcsbw205gx2po=2825282626\0"
	"mcsbw405gx2po=2825282626\0"
	"mcsbw805gx2po=2825282626\0"
	"sb20in80and160hr5gx1po=0\0"
	"sb20in80and160lr5gx1po=0\0"
	"sb40and80hr5gx1po=0\0"
	"sb20in80and160hr5gx2po=0\0"
	"sb20in80and160lr5gx2po=0\0"
	"sb40and80hr5gx2po=0\0"
	"rxgains5gmelnagaina0=0\0"
	"rxgains5gmelnagaina1=0\0"
	"rxgains5gmelnagaina2=0\0"
	"rxgains5gmtrisoa0=0\0"
	"rxgains5gmtrisoa1=0\0"
	"rxgains5gmtrisoa2=0\0"
	"rxgains5gmtrelnabypa0=0\0"
	"rxgains5gmtrelnabypa1=0\0"
	"rxgains5gmtrelnabypa2=0\0"
	"rxgains5ghelnagaina0=7\0"
	"rxgains5ghelnagaina1=7\0"
	"rxgains5ghelnagaina2=7\0"
	"rxgains5ghtrisoa0=15\0"
	"rxgains5ghtrisoa1=15\0"
	"rxgains5ghtrisoa2=15\0"
	"rxgains5ghtrelnabypa0=1\0"
	"rxgains5ghtrelnabypa1=1\0"
	"rxgains5ghtrelnabypa2=1\0"
	"gpdn=0x0\0"
	"rpcal2gcore3=0\0"
	"rpcal5gb0core3=0\0"
	"rpcal5gb1core3=0\0"
	"rpcal5gb2core3=0\0"
	"rpcal5gb3core3=0\0"
	"sw_txchain_mask=15\0"
	"sw_rxchain_mask=15\0"
	"agbg3=0\0"
	"aga3=0\0"
	"noiselvl2ga3=31\0"
	"noiselvl5ga3=31,31,31,31\0"
	"rxgainerr2ga3=28\0"
	"rxgainerr5ga3=28,26,0,26\0"
	"rxgains5gmelnagaina3=0\0"
	"rxgains5gmtrisoa3=0\0"
	"rxgains5gmtrelnabypa3=0\0"
	"rxgains5ghelnagaina3=7\0"
	"rxgains5ghtrisoa3=15\0"
	"rxgains5ghtrelnabypa3=1\0"
	"wb_rxattn=0x0\0"
	"wb_tia_gain_mode=0x0\0"
	"wb_txbuf_offset=0x0\0"
	"peak_psd_limit_6G2G=0x0\0"
	"peak_psd_limit_5G0=0x0\0"
	"peak_psd_limit_5G1=0x0\0"
	"peak_psd_limit_5G2=0x0\0"
	"pdoffset20in40m5gb5=65535\0"
	"pdoffset20in40m5gb6=65535\0"
	"pdoffset20in80m5gb5=65535\0"
	"pdoffset20in80m5gb6=65535\0"
	"pdoffset40in80m5gb5=65535\0"
	"pdoffset40in80m5gb6=65535\0"
	"pdoffset20in40m5gcore3_2=65535\0"
	"pdoffset20in80m5gcore3_2=65535\0"
	"pdoffset40in80m5gcore3_2=65535\0"
	"pdoffset20in160m5gc4=65535\0"
	"pdoffset20in160m5gc5=65535\0"
	"pdoffset20in160m5gc6=65535\0"
	"pdoffset20in160m5gcore3_2=65535\0"
	"pdoffset40in160m5gc4=65535\0"
	"pdoffset40in160m5gc5=65535\0"
	"pdoffset40in160m5gc6=65535\0"
	"pdoffset40in160m5gcore3_2=65535\0"
	"pdoffset80in160m5gc4=65535\0"
	"pdoffset80in160m5gc5=65535\0"
	"pdoffset80in160m5gc6=65535\0"
	"pdoffset80in160m5gcore3_2=65535\0"
	"maxp5gb5a0=255\0"
	"maxp5gb6a0=255\0"
	"maxp5gb5a1=255\0"
	"maxp5gb6a1=255\0"
	"maxp5gb5a2=255\0"
	"maxp5gb6a2=255\0"
	"maxp5gb5a3=255\0"
	"maxp5gb6a3=255\0"
	"rxgains6gband0elnagaina0=7\0"
	"rxgains6gband0elnagaina1=7\0"
	"rxgains6gband0elnagaina2=7\0"
	"rxgains6gband0elnagaina3=7\0"
	"rxgains6gband0trisoa0=15\0"
	"rxgains6gband0trisoa1=15\0"
	"rxgains6gband0trisoa2=15\0"
	"rxgains6gband0trisoa3=15\0"
	"rxgains6gband0trelnabypa0=1\0"
	"rxgains6gband0trelnabypa1=1\0"
	"rxgains6gband0trelnabypa2=1\0"
	"rxgains6gband0trelnabypa3=1\0"
	"rxgains6gband1elnagaina0=7\0"
	"rxgains6gband1elnagaina1=7\0"
	"rxgains6gband1elnagaina2=7\0"
	"rxgains6gband1elnagaina3=7\0"
	"rxgains6gband1trisoa0=15\0"
	"rxgains6gband1trisoa1=15\0"
	"rxgains6gband1trisoa2=15\0"
	"rxgains6gband1trisoa3=15\0"
	"rxgains6gband1trelnabypa0=1\0"
	"rxgains6gband1trelnabypa1=1\0"
	"rxgains6gband1trelnabypa2=1\0"
	"rxgains6gband1trelnabypa3=1\0"
	"rxgains6gband2elnagaina0=7\0"
	"rxgains6gband2elnagaina1=7\0"
	"rxgains6gband2elnagaina2=7\0"
	"rxgains6gband2elnagaina3=7\0"
	"rxgains6gband2trisoa0=15\0"
	"rxgains6gband2trisoa1=15\0"
	"rxgains6gband2trisoa2=15\0"
	"rxgains6gband2trisoa3=15\0"
	"rxgains6gband2trelnabypa0=1\0"
	"rxgains6gband2trelnabypa1=1\0"
	"rxgains6gband2trelnabypa2=1\0"
	"rxgains6gband2trelnabypa3=1\0"
	"rxgains6gband3elnagaina0=7\0"
	"rxgains6gband3elnagaina1=7\0"
	"rxgains6gband3elnagaina2=7\0"
	"rxgains6gband3elnagaina3=7\0"
	"rxgains6gband3trisoa0=15\0"
	"rxgains6gband3trisoa1=15\0"
	"rxgains6gband3trisoa2=15\0"
	"rxgains6gband3trisoa3=15\0"
	"rxgains6gband3trelnabypa0=1\0"
	"rxgains6gband3trelnabypa1=1\0"
	"rxgains6gband3trelnabypa2=1\0"
	"rxgains6gband3trelnabypa3=1\0"
	"rxgains6gband4elnagaina0=7\0"
	"rxgains6gband4elnagaina1=7\0"
	"rxgains6gband4elnagaina2=7\0"
	"rxgains6gband4elnagaina3=7\0"
	"rxgains6gband4trisoa0=15\0"
	"rxgains6gband4trisoa1=15\0"
	"rxgains6gband4trisoa2=15\0"
	"rxgains6gband4trisoa3=15\0"
	"rxgains6gband4trelnabypa0=1\0"
	"rxgains6gband4trelnabypa1=1\0"
	"rxgains6gband4trelnabypa2=1\0"
	"rxgains6gband4trelnabypa3=1\0"
	"rxgains6gband5elnagaina0=7\0"
	"rxgains6gband5elnagaina1=7\0"
	"rxgains6gband5elnagaina2=7\0"
	"rxgains6gband5elnagaina3=7\0"
	"rxgains6gband5trisoa0=15\0"
	"rxgains6gband5trisoa1=15\0"
	"rxgains6gband5trisoa2=15\0"
	"rxgains6gband5trisoa3=15\0"
	"rxgains6gband5trelnabypa0=1\0"
	"rxgains6gband5trelnabypa1=1\0"
	"rxgains6gband5trelnabypa2=1\0"
	"rxgains6gband5trelnabypa3=1\0"
	"rxgains6gband6elnagaina0=7\0"
	"rxgains6gband6elnagaina1=7\0"
	"rxgains6gband6elnagaina2=7\0"
	"rxgains6gband6elnagaina3=7\0"
	"rxgains6gband6trisoa0=15\0"
	"rxgains6gband6trisoa1=15\0"
	"rxgains6gband6trisoa2=15\0"
	"rxgains6gband6trisoa3=15\0"
	"rxgains6gband6trelnabypa0=1\0"
	"rxgains6gband6trelnabypa1=1\0"
	"rxgains6gband6trelnabypa2=1\0"
	"rxgains6gband6trelnabypa3=1\0"
	"rxgainerr6ga0=63,63,63,63,63,63,63\0"
	"rxgainerr6ga1=31,31,31,31,31,31,31\0"
	"rxgainerr6ga2=31,31,31,31,31,31,31\0"
	"rxgainerr6ga3=31,31,31,31,31,31,31\0"
	"pdoffset20in40m5gcore3=27482\0"
	"pdoffset20in40m5gcore3_1=858\0"
	"pdoffset20in80m5gcore3=27485\0"
	"pdoffset20in80m5gcore3_1=922\0"
	"pdoffset40in80m5gcore3=0\0"
	"pdoffset40in80m5gcore3_1=0\0"
	"pdoffset20in40m2g=29596\0"
	"pdoffset20in40m2gcore3=28\0"
	"pdoffsetcck20m=5285\0"
	"pdoffsetcckch14=0\0"
	"mcs1024qam2gpo=65278\0"
	"mcs1024qam5glpo=4006399180\0"
	"mcs1024qam5gmpo=4006399180\0"
	"mcs1024qam5ghpo=13421772\0"
	"mcs1024qam5gx1po=13421772\0"
	"mcs1024qam5gx2po=0\0"
	"mcsbw1605glpo=3397936742\0"
	"mcsbw1605gmpo=3397936196\0"
	"mcsbw1605ghpo=3397936196\0"
	"mcsbw1605gx1po=3397936196\0"
	"mcsbw1605gx2po=3433718852\0"
	"mcs8poexp=0\0"
	"mcs9poexp=0\0"
	"mcs10poexp=941629472\0"
	"mcs11poexp=941629472\0"
	"cckbw202gpodelta=0\0"
	"sb20in40hrlrpox=0\0"
	"mcslr5gx1po=0\0"
	"mcslr5gx2po=0\0"
	"mcslr5gx3po=65535\0"
	"mcslr5gx4po=65535\0"
	"mcsbw205gx3po=4294967295\0"
	"mcsbw405gx3po=4294967295\0"
	"mcsbw805gx3po=4294967295\0"
	"mcsbw205gx4po=4294967295\0"
	"mcsbw405gx4po=4294967295\0"
	"mcsbw805gx4po=4294967295\0"
	"sb20in80and160hr5gx3po=65535\0"
	"sb40and80hr5gx3po=65535\0"
	"sb20in80and160lr5gx3po=65535\0"
	"sb20in80and160hr5gx4po=65535\0"
	"sb40and80hr5gx4po=65535\0"
	"sb20in80and160lr5gx4po=65535\0"
	"mcsbw1605gx3po=0\0"
	"mcsbw1605gx4po=0\0"
	"mcs1024qam5gx3po=4294967295\0"
	"mcs1024qam5gx4po=4294967295\0"
	"sb40and80lr5gx1po=0\0"
	"sb40and80lr5gx2po=0\0"
	"sb40and80lr5gx3po=65535\0"
	"sb40and80lr5gx4po=65535\0"
	"swctrlmap4_cfg=1793\0"
	"swctrlmap4_TX2g_fem3to0=26214\0"
	"swctrlmap4_RX2g_fem3to0=4369\0"
	"swctrlmap4_RXmid2g_fem3to0=17476\0"
	"swctrlmap4_RXByp2g_fem3to0=13107\0"
	"swctrlmap4_misc2g_fem3to0=0\0"
	"swctrlmap4_TX5g_fem3to0=26214\0"
	"swctrlmap4_RX5g_fem3to0=4369\0"
	"swctrlmap4_RXmid5g_fem3to0=17476\0"
	"swctrlmap4_RXByp5g_fem3to0=13107\0"
	"swctrlmap4_misc5g_fem3to0=0\0"
	"swctrlmap4_TX2g_fem7to4=0\0"
	"swctrlmap4_RX2g_fem7to4=0\0"
	"swctrlmap4_RXByp2g_fem7to4=0\0"
	"swctrlmap4_misc2g_fem7to4=0\0"
	"swctrlmap4_TX5g_fem7to4=0\0"
	"swctrlmap4_RX5g_fem7to4=0\0"
	"swctrlmap4_RXByp5g_fem7to4=0\0"
	"swctrlmap4_misc5g_fem7to4=0\0"
	"rxmid2g_elnagain=13107\0"
	"rxmid5g_elnagain=13107\0"
	"papd_swctrl=65535\0"
	"papd_swctrl_5g6g=65535\0"
	"papd_swctrlmap_fem2g=65535\0"
	"papd_swctrlmap_fem5g=65535\0"
	"papd_swctrlmap_fem6g=65535\0"
	"papd_swctrlmap_femlp2g=65535\0"
	"papd_swctrlmap_femlp5g=65535\0"
	"papd_swctrlmap_femlp6g=65535\0"
	"pdoffset20in160m5gc0=31710\0"
	"pdoffset20in160m5gc1=31710\0"
	"pdoffset20in160m5gc2=29628\0"
	"pdoffset20in160m5gc3=29628\0"
	"pdoffset20in160m5gcore3=924\0"
	"pdoffset20in160m5gcore3_1=924\0"
	"pdoffset40in160m5gc0=4294\0"
	"pdoffset40in160m5gc1=4294\0"
	"pdoffset40in160m5gc2=2178\0"
	"pdoffset40in160m5gc3=2178\0"
	"pdoffset40in160m5gcore3=98\0"
	"pdoffset40in160m5gcore3_1=0\0"
	"pdoffset80in160m5gc0=30750\0"
	"pdoffset80in160m5gc1=30750\0"
	"pdoffset80in160m5gc2=30750\0"
	"pdoffset80in160m5gc3=30750\0"
	"pdoffset80in160m5gcore3=924\0"
	"pdoffset80in160m5gcore3_1=924\0"
	"low_adc_rate_en=1\0"
	"ppr_backoff_2g=3\0"
	"ppr_backoff_5g=3\0"
	"dssf_dis_ch138=1\0"
	"olpc_2g_th=10\0"
	"olpc_5g_th=10\0"
	"coex_gpioctrl_0=65535\0"
	"coex_gpioctrl_1=65535\0"
	"coex_gpioctrl_2=65535\0"
	"coex_gpioctrl_3=65535\0"
	"ru106ppr_2g_0=38741\0"
	"ru106ppr_2g_1=15788\0"
	"ru106ppr_2g_2=17968\0"
	"ru242ppr_2g_0=38485\0"
	"ru242ppr_2g_1=15787\0"
	"ru242ppr_2g_2=16912\0"
	"ru106ppr_5g_0=38741\0"
	"ru106ppr_5g_1=15788\0"
	"ru106ppr_5g_2=17968\0"
	"ru242ppr_5g_0=38485\0"
	"ru242ppr_5g_1=15787\0"
	"ru242ppr_5g_2=16912\0"
	"ru484ppr_5g_0=38741\0"
	"ru484ppr_5g_1=15788\0"
	"ru484ppr_5g_2=17968\0"
	"ru996ppr_5g_0=38485\0"
	"ru996ppr_5g_1=15787\0"
	"ru996ppr_5g_2=16912\0"
	"txs_shaper_en_2g=1\0"
	"txs_shaper_en_5g=1\0"
	"txs_shaper_en_6g=1\0"
	"txs_shaper_bypass=0\0"
	"txs_chan_rate_en=103\0"
	"txs_shaper_dis_2g_nonbndg=1\0"
	"txs_shaper_dis_5g_nonbndg=1\0"
	"txs_shaper_en_unii3=1\0"
	"txs_shaper_en_unii4=1\0"
	"subband_ed_adj=65535\0"
	"avsflags=0xffff\0"
	"hwrssioffset_cmn_2g_0=15\0"
	"hwrssioffset_trt_2g_0=15\0"
	"hwrssioffset_cmn_2g_1=15\0"
	"hwrssioffset_trt_2g_1=15\0"
	"hwrssioffset_cmn_2g_2=15\0"
	"hwrssioffset_trt_2g_2=15\0"
	"hwrssioffset_cmn_2g_3=15\0"
	"hwrssioffset_trt_2g_3=15\0"
	"hwrssioffset_cmn_5g_6g_0=15,15,15,15,15,15,15\0"
	"hwrssioffset_cmn_5g_6g_1=15,15,15,15,15,15,15\0"
	"hwrssioffset_cmn_5g_6g_2=15,15,15,15,15,15,15\0"
	"hwrssioffset_cmn_5g_6g_3=15,15,15,15,15,15,15\0"
	"hwrssioffset_trt_5g_6g_0=15,15,15,15,15,15,15\0"
	"hwrssioffset_trt_5g_6g_1=15,15,15,15,15,15,15\0"
	"hwrssioffset_trt_5g_6g_2=15,15,15,15,15,15,15\0"
	"hwrssioffset_trt_5g_6g_3=15,15,15,15,15,15,15\0"
	"maxp2ga0=108\0"
	"maxp5gb4a0=100\0"
	"pa2ga0=0x1d2c,0xeaad,0xf1bd,0xc21\0"
	"pa2g40a0=0x1c68,0xfca6,0xe855,0x0\0"
	"maxp5gb0a0=100\0"
	"maxp5gb1a0=100\0"
	"maxp5gb2a0=100\0"
	"maxp5gb3a0=100\0"
	"pa5ga0=0x22ab,0xbf39,0x0,0x0,0x22fd,0xbef1,0x0,0x0,0x227d,0xc18e,0x0,0x0,0x223f,0xc1b2,"
	"0xffff,0x6b,0x21cd,0xc260,0x0,0x0\0"
	"pa5g40a0=0x22e6,0xc820,0xfb1c,0x844,0x2346,0xc5aa,0xfbd2,0x0,0x227c,0xcc82,0xf9c4,0x0,"
	"0x225d,0xcba8,0xfa6e,0x0,0x2207,0xc966,0xfbb7,0x0\0"
	"pa5g80a0=0x2344,0xbf25,0x0,0xac6,0x23c0,0xbdc7,0x0,0x0,0x234e,0xc0e6,0xffff,0x9b0,0x2310,"
	"0xc16a,0x0,0x835,0x22b3,0xc13a,0x0,0x0\0"
	"rxgains2gelnagaina0=4\0"
	"rxgains2gtrisoa0=7\0"
	"rxgains2gtrelnabypa0=1\0"
	"rxgains5gelnagaina0=4\0"
	"rxgains5gtrisoa0=7\0"
	"rxgains5gtrelnabypa0=1\0"
	"pa2g20ccka0=0x1dc8,0xfb13,0xe8fe,0x0\0"
	"pa5g160a0=0x234a,0xc071,0x0,0x1935,0x22db,0xcce7,0xfb55,0x1fab,0x2348,0xc360,0x0,0x210a,"
	"0x227f,0xc360,0x0,0x210a\0"
	"pa5gexta0=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext40a0=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext80a0=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext160a0=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,"
	"0xffff,0xffff\0"
	"maxp2ga1=108\0"
	"maxp5gb4a1=100\0"
	"pa2ga1=0x1d0a,0xec65,0xf0ac,0xcf6\0"
	"pa2g40a1=0x1d5f,0xf2ec,0xeceb,0xe04\0"
	"maxp5gb0a1=100\0"
	"maxp5gb1a1=100\0"
	"maxp5gb2a1=100\0"
	"maxp5gb3a1=100\0"
	"pa5ga1=0x223b,0xbf49,0x0,0x0,0x227c,0xbf2f,0x0,0x0,0x2291,0xbf6b,0x0,0x0,0x2280,0xc03f,"
	"0x0,0x0,0x2210,0xc099,0x0,0x0\0"
	"pa5g40a1=0x22f9,0xc456,0xfd0a,0xee3,0x23ad,0xc44e,0xfbfe,0x0,0x22d0,0xca54,0xfa2e,0x0,"
	"0x22d3,0xc810,0xfb61,0x0,0x229d,0xc6d6,0xfc41,0x0\0"
	"pa5g80a1=0x23ae,0xbd6c,0x0,0x0,0x23e3,0xbd94,0x0,0x0,0x23c9,0xbe39,0x0,0x0,0x2323,0xbf97,"
	"0x0,0x8bd,0x2363,0xbf4e,0x0,0x0\0"
	"rxgains2gelnagaina1=4\0"
	"rxgains2gtrisoa1=7\0"
	"rxgains2gtrelnabypa1=1\0"
	"rxgains5gelnagaina1=4\0"
	"rxgains5gtrisoa1=7\0"
	"rxgains5gtrelnabypa1=1\0"
	"pa2g20ccka1=0x1da9,0xfe92,0xe6f5,0x0\0"
	"pa5g160a1=0x2399,0xbf1c,0x0,0xdd0,0x2371,0xc76f,0xfde0,0x242e,0x2388,0xc2d2,0xfe84,0xc30,"
	"0x22f1,0xc2d2,0xfe84,0xc30\0"
	"pa5gexta1=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext40a1=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext80a1=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext160a1=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,"
	"0xffff,0xffff\0"
	"maxp2ga2=108\0"
	"maxp5gb4a2=100\0"
	"pa2ga2=0x1dad,0xead1,0xf17b,0x857\0"
	"pa2g40a2=0x1cb7,0xfd7c,0xe80c,0x0\0"
	"maxp5gb0a2=100\0"
	"maxp5gb1a2=100\0"
	"maxp5gb2a2=100\0"
	"maxp5gb3a2=100\0"
	"pa5ga2=0x229b,0xbefd,0x0,0x0,0x22db,0xbe81,0x0,0x0,0x22b5,0xbefc,0x0,0x0,0x225d,0xbf9d,"
	"0x0,0x0,0x21da,0xc0cc,0x0,0x0\0"
	"pa5g40a2=0x239b,0xc268,0xfdc2,0x1188,0x23b5,0xc2db,0xfd50,0xa39,0x231d,0xc663,0xfba9,0x0,"
	"0x23ad,0xc180,0xfe86,0x953,0x239b,0xc026,0xffd5,0x12b3\0"
	"pa5g80a2=0x2418,0xbcea,0x0,0x0,0x2412,0xbcd4,0x0,0x0,0x23f2,0xbd94,0x0,0x0,0x2380,0xbe25,"
	"0x0,0x0,0x2332,0xbec5,0x0,0x0\0"
	"rxgains2gelnagaina2=4\0"
	"rxgains2gtrisoa2=7\0"
	"rxgains2gtrelnabypa2=1\0"
	"rxgains5gelnagaina2=4\0"
	"rxgains5gtrisoa2=7\0"
	"rxgains5gtrelnabypa2=1\0"
	"pa2g20ccka2=0x1dc3,0xf7f7,0xea7e,0x0\0"
	"pa5g160a2=0x23ef,0xbed7,0x0,0x11f6,0x220a,0xcbf5,0xfcc9,0x246c,0x237f,0xc036,0xfffe,"
	"0x1770,0x231c,0xc036,0xfffe,0x1770\0"
	"pa5gexta2=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext40a2=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext80a2=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext160a2=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,"
	"0xffff,0xffff\0"
	"maxp2ga3=108\0"
	"maxp5gb4a3=100\0"
	"pa2ga3=0x1e6b,0xe643,0xf401,0xeae\0"
	"pa2g40a3=0x1e99,0xf084,0xee82,0xb88\0"
	"maxp5gb0a3=100\0"
	"maxp5gb1a3=100\0"
	"maxp5gb2a3=100\0"
	"maxp5gb3a3=100\0"
	"pa5ga3=0x2322,0xbf46,0x0,0x0,0x2364,0xbeef,0x0,0x0,0x2369,0xbf5d,0x0,0x0,0x229b,0xc0d7,"
	"0xfffe,0x0,0x2230,0xc1d0,0x0,0x0\0"
	"pa5g40a3=0x22b0,0xcbc1,0xf92b,0x4a7,0x241e,0xc707,0xfaed,0x0,0x23ee,0xc64d,0xfbc4,0x0,"
	"0x240b,0xc311,0xfded,0xa17,0x23f6,0xbfad,0xffff,0xb91\0"
	"pa5g80a3=0x23f4,0xbeee,0x0,0xdbf,0x248f,0xbcec,0x0,0x0,0x2493,0xbdb6,0x0,0x0,0x242e,"
	"0xbe61,0x0,0x0,0x23c4,0xbf0c,0x0,0x0\0"
	"rxgains2gelnagaina3=4\0"
	"rxgains2gtrisoa3=7\0"
	"rxgains2gtrelnabypa3=1\0"
	"rxgains5gelnagaina3=4\0"
	"rxgains5gtrisoa3=7\0"
	"rxgains5gtrelnabypa3=1\0"
	"pa2g20ccka3=0x1e1f,0xf493,0xebac,0x0\0"
	"pa5g160a3=0x2413,0xc0c4,0x0,0x1f51,0x223e,0xcb79,0xfc72,0x2340,0x2476,0xbfc2,0xff71,"
	"0x3f9,0x23d0,0xbfc2,0xff71,0x3f9\0"
	"pa5gexta3=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext40a3=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext80a3=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext160a3=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,"
	"0xffff,0xffff\0"
	"END\0";

static char BCMATTACHDATA(defaultsromvars_6711)[] =
	"sromrev=18\0"
	"boardrev=0x1101\0"
	"boardflags=0x10001000\0"
	"boardflags2=0x0\0"
	"boardtype=0xa36\0"
	"devid=0x6711\0" /* BCM6711_D11BE2G_ID */
#if defined(BCMQT) && defined(BCMQT_PHYLESS)
	/* Temporary use phyrev133 and radioid20712 (6726B0 used) instead of
	 * phyrev137 and radioid20714 to bypass phy assertions
	 */
	"phy_qt_radioid=0x50e8\0"
	"phy_qt_phyrev=0x85\0"
	"phy_qt_caps_no_5g=1\0"
	"phy_qt_caps_no_6g=1\0"
#endif /* BCMQT && BCMQT_PHYLESS */
	"subvid=0x14e4\0"
	"boardflags3=0x0\0"
	"boardnum=9999\0"
	"macaddr=00:90:4c:3d:83:18\0"
	"ccode=0x0\0"
	"regrev=0\0"
	"aa2g=15\0"
	"agbg0=0\0"
	"agbg1=0\0"
	"agbg2=0\0"
	"aga0=0\0"
	"aga1=0\0"
	"aga2=0\0"
	"txchain=7\0"
	"rxchain=7\0"
	"antswitch=0\0"
	"tssiposslope2g=1\0"
	"epagain2g=0\0"
	"pdgain2g=0\0"
	"tworangetssi2g=0\0"
	"papdcap2g=0\0"
	"femctrl=2\0"
	"gainctrlsph=0\0"
	"tempthresh=110\0"
	"tempoffset=255\0"
	"rawtempsense=0x20\0"
	"measpower=0x0\0"
	"tempsense_slope=0xff\0"
	"tempcorrx=0x3f\0"
	"tempsense_option=0x3\0"
	"xtalfreq=80000\0"
	"phycal_tempdelta=40\0"
	"temps_period=10\0"
	"temps_hysteresis=5\0"
	"measpower1=0x0\0"
	"measpower2=0x0\0"
	"tssifloor2g=0x1c\0"
	"pdoffset2g40ma0=0\0"
	"pdoffset2g40ma1=0\0"
	"pdoffset2g40ma2=0\0"
	"pdoffset2g40mvalid=0\0"
	"pdoffset40ma0=0\0"
	"pdoffset40ma1=0\0"
	"pdoffset40ma2=0\0"
	"pdoffset80ma0=65535\0"
	"pdoffset80ma1=0\0"
	"pdoffset80ma2=0\0"
	"paparambwver=0\0"
	"cckbw202gpo=8738\0"
	"cckbw20ul2gpo=8738\0"
	"mcsbw202gpo=3433731650\0"
	"mcsbw402gpo=3433731650\0"
	"dot11agofdmhrbw202gpo=43686\0"
	"ofdmlrbw202gpo=8770\0"
	"sb20in40hrpo=0\0"
	"sb20in40lrpo=0\0"
	"dot11agduphrpo=14\0"
	"dot11agduplrpo=0\0"
	"sar2g=18\0"
	"noiselvl2ga0=31\0"
	"noiselvl2ga1=31\0"
	"noiselvl2ga2=31\0"
	"eu_edthresh2g=255\0"
	"rxgainerr2ga0=8\0"
	"rxgainerr2ga1=0\0"
	"rxgainerr2ga2=4\0"
	"rpcal2g=0\0"
	"txidxcap2g=0\0"
	"pdoffsetcckma0=0\0"
	"pdoffsetcckma1=0\0"
	"pdoffsetcckma2=0\0"
	"boardflags4=0x12230008\0"
	"pdoffsetcck=165\0"
	"gpdn=0x0\0"
	"rpcal2gcore3=0\0"
	"sw_txchain_mask=15\0"
	"sw_rxchain_mask=15\0"
	"agbg3=0\0"
	"aga3=0\0"
	"noiselvl2ga3=31\0"
	"rxgainerr2ga3=28\0"
	"wb_rxattn=0x0\0"
	"wb_tia_gain_mode=0x0\0"
	"wb_txbuf_offset=0x0\0"
	"peak_psd_limit_6G2G=0x0\0"
	"pdoffset20in40m2g=29596\0"
	"pdoffset20in40m2gcore3=28\0"
	"pdoffsetcck20m=5285\0"
	"pdoffsetcckch14=0\0"
	"mcs1024qam2gpo=65278\0"
	"mcs8poexp=0\0"
	"mcs9poexp=0\0"
	"mcs10poexp=941629472\0"
	"mcs11poexp=941629472\0"
	"cckbw202gpodelta=0\0"
	"sb20in40hrlrpox=0\0"
	"swctrlmap4_cfg=1793\0"
	"swctrlmap4_TX2g_fem3to0=26214\0"
	"swctrlmap4_RX2g_fem3to0=4369\0"
	"swctrlmap4_RXmid2g_fem3to0=17476\0"
	"swctrlmap4_RXByp2g_fem3to0=13107\0"
	"swctrlmap4_misc2g_fem3to0=0\0"
	"swctrlmap4_TX2g_fem7to4=0\0"
	"swctrlmap4_RX2g_fem7to4=0\0"
	"swctrlmap4_RXByp2g_fem7to4=0\0"
	"swctrlmap4_misc2g_fem7to4=0\0"
	"rxmid2g_elnagain=13107\0"
	"papd_swctrl=65535\0"
	"papd_swctrlmap_fem2g=65535\0"
	"papd_swctrlmap_femlp2g=65535\0"
	"low_adc_rate_en=1\0"
	"ppr_backoff_2g=3\0"
	"dssf_dis_ch138=1\0"
	"olpc_2g_th=10\0"
	"coex_gpioctrl_0=65535\0"
	"coex_gpioctrl_1=65535\0"
	"coex_gpioctrl_2=65535\0"
	"coex_gpioctrl_3=65535\0"
	"ru106ppr_2g_0=38741\0"
	"ru106ppr_2g_1=15788\0"
	"ru106ppr_2g_2=17968\0"
	"ru242ppr_2g_0=38485\0"
	"ru242ppr_2g_1=15787\0"
	"ru242ppr_2g_2=16912\0"
	"txs_shaper_en_2g=1\0"
	"txs_shaper_bypass=0\0"
	"txs_chan_rate_en=103\0"
	"txs_shaper_dis_2g_nonbndg=1\0"
	"txs_shaper_en_unii3=1\0"
	"txs_shaper_en_unii4=1\0"
	"subband_ed_adj=65535\0"
	"avsflags=0xffff\0"
	"hwrssioffset_cmn_2g_0=15\0"
	"hwrssioffset_trt_2g_0=15\0"
	"hwrssioffset_cmn_2g_1=15\0"
	"hwrssioffset_trt_2g_1=15\0"
	"hwrssioffset_cmn_2g_2=15\0"
	"hwrssioffset_trt_2g_2=15\0"
	"hwrssioffset_cmn_2g_3=15\0"
	"hwrssioffset_trt_2g_3=15\0"
	"maxp2ga0=108\0"
	"pa2ga0=0x1d2c,0xeaad,0xf1bd,0xc21\0"
	"pa2g40a0=0x1c68,0xfca6,0xe855,0x0\0"
	"rxgains2gelnagaina0=4\0"
	"rxgains2gtrisoa0=7\0"
	"rxgains2gtrelnabypa0=1\0"
	"pa2g20ccka0=0x1dc8,0xfb13,0xe8fe,0x0\0"
	"maxp2ga1=108\0"
	"pa2ga1=0x1d0a,0xec65,0xf0ac,0xcf6\0"
	"pa2g40a1=0x1d5f,0xf2ec,0xeceb,0xe04\0"
	"rxgains2gelnagaina1=4\0"
	"rxgains2gtrisoa1=7\0"
	"rxgains2gtrelnabypa1=1\0"
	"pa2g20ccka1=0x1da9,0xfe92,0xe6f5,0x0\0"
	"maxp2ga2=108\0"
	"pa2ga2=0x1dad,0xead1,0xf17b,0x857\0"
	"pa2g40a2=0x1cb7,0xfd7c,0xe80c,0x0\0"
	"rxgains2gelnagaina2=4\0"
	"rxgains2gtrisoa2=7\0"
	"rxgains2gtrelnabypa2=1\0"
	"pa2g20ccka2=0x1dc3,0xf7f7,0xea7e,0x0\0"
	"maxp2ga3=108\0"
	"pa2ga3=0x1e6b,0xe643,0xf401,0xeae\0"
	"pa2g40a3=0x1e99,0xf084,0xee82,0xb88\0"
	"rxgains2gelnagaina3=4\0"
	"rxgains2gtrisoa3=7\0"
	"rxgains2gtrelnabypa3=1\0"
	"pa2g20ccka3=0x1e1f,0xf493,0xebac,0x0\0"
	"END\0";

static char BCMATTACHDATA(defaultsromvars_6718)[] =
	"sromrev=18\0"
	"boardrev=0x1101\0"
	"boardflags=0x10001000\0"
	"boardflags2=0x0\0"
	"boardtype=0xa36\0"
	"devid=0x6718\0"
#if defined(BCMQT) && defined(BCMQT_PHYLESS)
	/* Temporary use phyrev133 and radioid20712 (6726B0 used) instead of
	 * phyrev139 and radioid20718 to bypass phy assertions
	 */
	"phy_qt_radioid=0x50e8\0"
	"phy_qt_phyrev=0x85\0"
#endif /* BCMQT && BCMQT_PHYLESS */
	"subvid=0x14e4\0"
	"boardflags3=0x0\0"
	"boardnum=9999\0"
	"macaddr=00:90:4c:3d:83:18\0"
	"ccode=0x0\0"
	"regrev=0\0"
	"aa2g=15\0"
	"aa5g=15\0"
	"agbg0=0\0"
	"agbg1=0\0"
	"agbg2=0\0"
	"aga0=0\0"
	"aga1=0\0"
	"aga2=0\0"
	"txchain=15\0"
	"rxchain=15\0"
	"antswitch=0\0"
	"tssiposslope2g=1\0"
	"epagain2g=0\0"
	"pdgain2g=0\0"
	"tworangetssi2g=0\0"
	"papdcap2g=0\0"
	"femctrl=2\0"
	"tssiposslope5g=1\0"
	"epagain5g=0\0"
	"pdgain5g=0\0"
	"tworangetssi5g=0\0"
	"papdcap5g=0\0"
	"gainctrlsph=0\0"
	"tempthresh=110\0"
	"tempoffset=255\0"
	"rawtempsense=0x20\0"
	"measpower=0x0\0"
	"tempsense_slope=0xff\0"
	"tempcorrx=0x3f\0"
	"tempsense_option=0x3\0"
	"xtalfreq=80000\0"
	"pa5gbw4080a1=0x0,0x739c,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
	"phycal_tempdelta=40\0"
	"temps_period=10\0"
	"temps_hysteresis=5\0"
	"measpower1=0x0\0"
	"measpower2=0x0\0"
	"tssifloor2g=0x1c\0"
	"tssifloor5g=0x0,0x300,0x35a,0x35a\0"
	"pdoffset2g40ma0=0\0"
	"pdoffset2g40ma1=0\0"
	"pdoffset2g40ma2=0\0"
	"pdoffset2g40mvalid=0\0"
	"pdoffset40ma0=0\0"
	"pdoffset40ma1=0\0"
	"pdoffset40ma2=0\0"
	"pdoffset80ma0=65535\0"
	"pdoffset80ma1=0\0"
	"pdoffset80ma2=0\0"
	"subband5gver=0x5\0"
	"paparambwver=0\0"
	"rx5ggainwar=0\0"
	"pa5gbw4080a0=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x14a5\0"
	"pa5gbw40a0=0x0,0x0,0x0,0x2020,0x3820,0x2020,0x3820,0x0,0x0,0x0,0x0,0x0\0"
	"pa5gbw80a0=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x14a5\0"
	"cckbw202gpo=8738\0"
	"cckbw20ul2gpo=8738\0"
	"mcsbw202gpo=3433731650\0"
	"mcsbw402gpo=3433731650\0"
	"dot11agofdmhrbw202gpo=43686\0"
	"ofdmlrbw202gpo=8770\0"
	"mcsbw205glpo=2558944322\0"
	"mcsbw405glpo=2575721538\0"
	"mcsbw805glpo=2844156994\0"
	"mcsbw205gmpo=2558944322\0"
	"mcsbw405gmpo=2558944322\0"
	"mcsbw805gmpo=2844156994\0"
	"mcsbw205ghpo=2288411714\0"
	"mcsbw405ghpo=2288411714\0"
	"mcsbw805ghpo=2826331202\0"
	"mcslr5glpo=0\0"
	"mcslr5gmpo=0\0"
	"mcslr5ghpo=0\0"
	"sb20in40hrpo=0\0"
	"sb20in80and160hr5glpo=0\0"
	"sb40and80hr5glpo=0\0"
	"sb20in80and160hr5gmpo=0\0"
	"sb40and80hr5gmpo=0\0"
	"sb20in80and160hr5ghpo=0\0"
	"sb40and80hr5ghpo=0\0"
	"sb20in40lrpo=0\0"
	"sb20in80and160lr5glpo=0\0"
	"sb40and80lr5glpo=0\0"
	"sb20in80and160lr5gmpo=0\0"
	"sb40and80lr5gmpo=0\0"
	"sb20in80and160lr5ghpo=0\0"
	"sb40and80lr5ghpo=0\0"
	"dot11agduphrpo=14\0"
	"dot11agduplrpo=0\0"
	"sar2g=18\0"
	"sar5g=15\0"
	"noiselvl2ga0=31\0"
	"noiselvl2ga1=31\0"
	"noiselvl2ga2=31\0"
	"noiselvl5ga0=31,31,31,31\0"
	"noiselvl5ga1=31,31,31,31\0"
	"noiselvl5ga2=31,31,31,31\0"
	"eu_edthresh2g=255\0"
	"eu_edthresh5g=255\0"
	"rxgainerr2ga0=8\0"
	"rxgainerr2ga1=0\0"
	"rxgainerr2ga2=4\0"
	"rxgainerr5ga0=4,8,6,10\0"
	"rxgainerr5ga1=0,30,30,26\0"
	"rxgainerr5ga2=2,0,2,30\0"
	"rpcal2g=0\0"
	"rpcal5gb0=0\0"
	"rpcal5gb1=0\0"
	"rpcal5gb2=0\0"
	"rpcal5gb3=0\0"
	"txidxcap2g=0\0"
	"txidxcap5g=0\0"
	"pdoffsetcckma0=0\0"
	"pdoffsetcckma1=0\0"
	"pdoffsetcckma2=0\0"
	"boardflags4=0x12230008\0"
	"pdoffsetcck=165\0"
	"pdoffset20in40m5gb0=27482\0"
	"pdoffset20in40m5gb1=27482\0"
	"pdoffset20in40m5gb2=27482\0"
	"pdoffset20in40m5gb3=27482\0"
	"pdoffset20in40m5gb4=27482\0"
	"pdoffset40in80m5gb0=0\0"
	"pdoffset40in80m5gb1=0\0"
	"pdoffset40in80m5gb2=0\0"
	"pdoffset40in80m5gb3=0\0"
	"pdoffset40in80m5gb4=0\0"
	"pdoffset20in80m5gb0=27482\0"
	"pdoffset20in80m5gb1=27482\0"
	"pdoffset20in80m5gb2=27482\0"
	"pdoffset20in80m5gb3=27482\0"
	"pdoffset20in80m5gb4=29530\0"
	"mcsbw205gx1po=2288411714\0"
	"mcsbw405gx1po=2288411714\0"
	"mcsbw805gx1po=2825282626\0"
	"mcsbw205gx2po=2825282626\0"
	"mcsbw405gx2po=2825282626\0"
	"mcsbw805gx2po=2825282626\0"
	"sb20in80and160hr5gx1po=0\0"
	"sb20in80and160lr5gx1po=0\0"
	"sb40and80hr5gx1po=0\0"
	"sb20in80and160hr5gx2po=0\0"
	"sb20in80and160lr5gx2po=0\0"
	"sb40and80hr5gx2po=0\0"
	"rxgains5gmelnagaina0=0\0"
	"rxgains5gmelnagaina1=0\0"
	"rxgains5gmelnagaina2=0\0"
	"rxgains5gmtrisoa0=0\0"
	"rxgains5gmtrisoa1=0\0"
	"rxgains5gmtrisoa2=0\0"
	"rxgains5gmtrelnabypa0=0\0"
	"rxgains5gmtrelnabypa1=0\0"
	"rxgains5gmtrelnabypa2=0\0"
	"rxgains5ghelnagaina0=7\0"
	"rxgains5ghelnagaina1=7\0"
	"rxgains5ghelnagaina2=7\0"
	"rxgains5ghtrisoa0=15\0"
	"rxgains5ghtrisoa1=15\0"
	"rxgains5ghtrisoa2=15\0"
	"rxgains5ghtrelnabypa0=1\0"
	"rxgains5ghtrelnabypa1=1\0"
	"rxgains5ghtrelnabypa2=1\0"
	"gpdn=0x0\0"
	"rpcal2gcore3=0\0"
	"rpcal5gb0core3=0\0"
	"rpcal5gb1core3=0\0"
	"rpcal5gb2core3=0\0"
	"rpcal5gb3core3=0\0"
	"sw_txchain_mask=15\0"
	"sw_rxchain_mask=15\0"
	"agbg3=0\0"
	"aga3=0\0"
	"noiselvl2ga3=31\0"
	"noiselvl5ga3=31,31,31,31\0"
	"rxgainerr2ga3=28\0"
	"rxgainerr5ga3=28,26,0,26\0"
	"rxgains5gmelnagaina3=0\0"
	"rxgains5gmtrisoa3=0\0"
	"rxgains5gmtrelnabypa3=0\0"
	"rxgains5ghelnagaina3=7\0"
	"rxgains5ghtrisoa3=15\0"
	"rxgains5ghtrelnabypa3=1\0"
	"wb_rxattn=0x0\0"
	"wb_tia_gain_mode=0x0\0"
	"wb_txbuf_offset=0x0\0"
	"peak_psd_limit_6G2G=0x0\0"
	"peak_psd_limit_5G0=0x0\0"
	"peak_psd_limit_5G1=0x0\0"
	"peak_psd_limit_5G2=0x0\0"
	"pdoffset20in40m5gb5=65535\0"
	"pdoffset20in40m5gb6=65535\0"
	"pdoffset20in80m5gb5=65535\0"
	"pdoffset20in80m5gb6=65535\0"
	"pdoffset40in80m5gb5=65535\0"
	"pdoffset40in80m5gb6=65535\0"
	"pdoffset20in40m5gcore3_2=65535\0"
	"pdoffset20in80m5gcore3_2=65535\0"
	"pdoffset40in80m5gcore3_2=65535\0"
	"pdoffset20in160m5gc4=65535\0"
	"pdoffset20in160m5gc5=65535\0"
	"pdoffset20in160m5gc6=65535\0"
	"pdoffset20in160m5gcore3_2=65535\0"
	"pdoffset40in160m5gc4=65535\0"
	"pdoffset40in160m5gc5=65535\0"
	"pdoffset40in160m5gc6=65535\0"
	"pdoffset40in160m5gcore3_2=65535\0"
	"pdoffset80in160m5gc4=65535\0"
	"pdoffset80in160m5gc5=65535\0"
	"pdoffset80in160m5gc6=65535\0"
	"pdoffset80in160m5gcore3_2=65535\0"
	"maxp5gb5a0=255\0"
	"maxp5gb6a0=255\0"
	"maxp5gb5a1=255\0"
	"maxp5gb6a1=255\0"
	"maxp5gb5a2=255\0"
	"maxp5gb6a2=255\0"
	"maxp5gb5a3=255\0"
	"maxp5gb6a3=255\0"
	"rxgains6gband0elnagaina0=7\0"
	"rxgains6gband0elnagaina1=7\0"
	"rxgains6gband0elnagaina2=7\0"
	"rxgains6gband0elnagaina3=7\0"
	"rxgains6gband0trisoa0=15\0"
	"rxgains6gband0trisoa1=15\0"
	"rxgains6gband0trisoa2=15\0"
	"rxgains6gband0trisoa3=15\0"
	"rxgains6gband0trelnabypa0=1\0"
	"rxgains6gband0trelnabypa1=1\0"
	"rxgains6gband0trelnabypa2=1\0"
	"rxgains6gband0trelnabypa3=1\0"
	"rxgains6gband1elnagaina0=7\0"
	"rxgains6gband1elnagaina1=7\0"
	"rxgains6gband1elnagaina2=7\0"
	"rxgains6gband1elnagaina3=7\0"
	"rxgains6gband1trisoa0=15\0"
	"rxgains6gband1trisoa1=15\0"
	"rxgains6gband1trisoa2=15\0"
	"rxgains6gband1trisoa3=15\0"
	"rxgains6gband1trelnabypa0=1\0"
	"rxgains6gband1trelnabypa1=1\0"
	"rxgains6gband1trelnabypa2=1\0"
	"rxgains6gband1trelnabypa3=1\0"
	"rxgains6gband2elnagaina0=7\0"
	"rxgains6gband2elnagaina1=7\0"
	"rxgains6gband2elnagaina2=7\0"
	"rxgains6gband2elnagaina3=7\0"
	"rxgains6gband2trisoa0=15\0"
	"rxgains6gband2trisoa1=15\0"
	"rxgains6gband2trisoa2=15\0"
	"rxgains6gband2trisoa3=15\0"
	"rxgains6gband2trelnabypa0=1\0"
	"rxgains6gband2trelnabypa1=1\0"
	"rxgains6gband2trelnabypa2=1\0"
	"rxgains6gband2trelnabypa3=1\0"
	"rxgains6gband3elnagaina0=7\0"
	"rxgains6gband3elnagaina1=7\0"
	"rxgains6gband3elnagaina2=7\0"
	"rxgains6gband3elnagaina3=7\0"
	"rxgains6gband3trisoa0=15\0"
	"rxgains6gband3trisoa1=15\0"
	"rxgains6gband3trisoa2=15\0"
	"rxgains6gband3trisoa3=15\0"
	"rxgains6gband3trelnabypa0=1\0"
	"rxgains6gband3trelnabypa1=1\0"
	"rxgains6gband3trelnabypa2=1\0"
	"rxgains6gband3trelnabypa3=1\0"
	"rxgains6gband4elnagaina0=7\0"
	"rxgains6gband4elnagaina1=7\0"
	"rxgains6gband4elnagaina2=7\0"
	"rxgains6gband4elnagaina3=7\0"
	"rxgains6gband4trisoa0=15\0"
	"rxgains6gband4trisoa1=15\0"
	"rxgains6gband4trisoa2=15\0"
	"rxgains6gband4trisoa3=15\0"
	"rxgains6gband4trelnabypa0=1\0"
	"rxgains6gband4trelnabypa1=1\0"
	"rxgains6gband4trelnabypa2=1\0"
	"rxgains6gband4trelnabypa3=1\0"
	"rxgains6gband5elnagaina0=7\0"
	"rxgains6gband5elnagaina1=7\0"
	"rxgains6gband5elnagaina2=7\0"
	"rxgains6gband5elnagaina3=7\0"
	"rxgains6gband5trisoa0=15\0"
	"rxgains6gband5trisoa1=15\0"
	"rxgains6gband5trisoa2=15\0"
	"rxgains6gband5trisoa3=15\0"
	"rxgains6gband5trelnabypa0=1\0"
	"rxgains6gband5trelnabypa1=1\0"
	"rxgains6gband5trelnabypa2=1\0"
	"rxgains6gband5trelnabypa3=1\0"
	"rxgains6gband6elnagaina0=7\0"
	"rxgains6gband6elnagaina1=7\0"
	"rxgains6gband6elnagaina2=7\0"
	"rxgains6gband6elnagaina3=7\0"
	"rxgains6gband6trisoa0=15\0"
	"rxgains6gband6trisoa1=15\0"
	"rxgains6gband6trisoa2=15\0"
	"rxgains6gband6trisoa3=15\0"
	"rxgains6gband6trelnabypa0=1\0"
	"rxgains6gband6trelnabypa1=1\0"
	"rxgains6gband6trelnabypa2=1\0"
	"rxgains6gband6trelnabypa3=1\0"
	"rxgainerr6ga0=63,63,63,63,63,63,63\0"
	"rxgainerr6ga1=31,31,31,31,31,31,31\0"
	"rxgainerr6ga2=31,31,31,31,31,31,31\0"
	"rxgainerr6ga3=31,31,31,31,31,31,31\0"
	"pdoffset20in40m5gcore3=27482\0"
	"pdoffset20in40m5gcore3_1=858\0"
	"pdoffset20in80m5gcore3=27485\0"
	"pdoffset20in80m5gcore3_1=922\0"
	"pdoffset40in80m5gcore3=0\0"
	"pdoffset40in80m5gcore3_1=0\0"
	"pdoffset20in40m2g=29596\0"
	"pdoffset20in40m2gcore3=28\0"
	"pdoffsetcck20m=5285\0"
	"pdoffsetcckch14=0\0"
	"mcs1024qam2gpo=65278\0"
	"mcs1024qam5glpo=4006399180\0"
	"mcs1024qam5gmpo=4006399180\0"
	"mcs1024qam5ghpo=13421772\0"
	"mcs1024qam5gx1po=13421772\0"
	"mcs1024qam5gx2po=0\0"
	"mcsbw1605glpo=3397936742\0"
	"mcsbw1605gmpo=3397936196\0"
	"mcsbw1605ghpo=3397936196\0"
	"mcsbw1605gx1po=3397936196\0"
	"mcsbw1605gx2po=3433718852\0"
	"mcs8poexp=0\0"
	"mcs9poexp=0\0"
	"mcs10poexp=941629472\0"
	"mcs11poexp=941629472\0"
	"cckbw202gpodelta=0\0"
	"sb20in40hrlrpox=0\0"
	"mcslr5gx1po=0\0"
	"mcslr5gx2po=0\0"
	"mcslr5gx3po=65535\0"
	"mcslr5gx4po=65535\0"
	"mcsbw205gx3po=4294967295\0"
	"mcsbw405gx3po=4294967295\0"
	"mcsbw805gx3po=4294967295\0"
	"mcsbw205gx4po=4294967295\0"
	"mcsbw405gx4po=4294967295\0"
	"mcsbw805gx4po=4294967295\0"
	"sb20in80and160hr5gx3po=65535\0"
	"sb40and80hr5gx3po=65535\0"
	"sb20in80and160lr5gx3po=65535\0"
	"sb20in80and160hr5gx4po=65535\0"
	"sb40and80hr5gx4po=65535\0"
	"sb20in80and160lr5gx4po=65535\0"
	"mcsbw1605gx3po=0\0"
	"mcsbw1605gx4po=0\0"
	"mcs1024qam5gx3po=4294967295\0"
	"mcs1024qam5gx4po=4294967295\0"
	"sb40and80lr5gx1po=0\0"
	"sb40and80lr5gx2po=0\0"
	"sb40and80lr5gx3po=65535\0"
	"sb40and80lr5gx4po=65535\0"
	"swctrlmap4_cfg=1793\0"
	"swctrlmap4_TX2g_fem3to0=26214\0"
	"swctrlmap4_RX2g_fem3to0=4369\0"
	"swctrlmap4_RXmid2g_fem3to0=17476\0"
	"swctrlmap4_RXByp2g_fem3to0=13107\0"
	"swctrlmap4_misc2g_fem3to0=0\0"
	"swctrlmap4_TX5g_fem3to0=26214\0"
	"swctrlmap4_RX5g_fem3to0=4369\0"
	"swctrlmap4_RXmid5g_fem3to0=17476\0"
	"swctrlmap4_RXByp5g_fem3to0=13107\0"
	"swctrlmap4_misc5g_fem3to0=0\0"
	"swctrlmap4_TX2g_fem7to4=0\0"
	"swctrlmap4_RX2g_fem7to4=0\0"
	"swctrlmap4_RXByp2g_fem7to4=0\0"
	"swctrlmap4_misc2g_fem7to4=0\0"
	"swctrlmap4_TX5g_fem7to4=0\0"
	"swctrlmap4_RX5g_fem7to4=0\0"
	"swctrlmap4_RXByp5g_fem7to4=0\0"
	"swctrlmap4_misc5g_fem7to4=0\0"
	"rxmid2g_elnagain=13107\0"
	"rxmid5g_elnagain=13107\0"
	"papd_swctrl=65535\0"
	"papd_swctrl_5g6g=65535\0"
	"papd_swctrlmap_fem2g=65535\0"
	"papd_swctrlmap_fem5g=65535\0"
	"papd_swctrlmap_fem6g=65535\0"
	"papd_swctrlmap_femlp2g=65535\0"
	"papd_swctrlmap_femlp5g=65535\0"
	"papd_swctrlmap_femlp6g=65535\0"
	"pdoffset20in160m5gc0=31710\0"
	"pdoffset20in160m5gc1=31710\0"
	"pdoffset20in160m5gc2=29628\0"
	"pdoffset20in160m5gc3=29628\0"
	"pdoffset20in160m5gcore3=924\0"
	"pdoffset20in160m5gcore3_1=924\0"
	"pdoffset40in160m5gc0=4294\0"
	"pdoffset40in160m5gc1=4294\0"
	"pdoffset40in160m5gc2=2178\0"
	"pdoffset40in160m5gc3=2178\0"
	"pdoffset40in160m5gcore3=98\0"
	"pdoffset40in160m5gcore3_1=0\0"
	"pdoffset80in160m5gc0=30750\0"
	"pdoffset80in160m5gc1=30750\0"
	"pdoffset80in160m5gc2=30750\0"
	"pdoffset80in160m5gc3=30750\0"
	"pdoffset80in160m5gcore3=924\0"
	"pdoffset80in160m5gcore3_1=924\0"
	"low_adc_rate_en=1\0"
	"ppr_backoff_2g=3\0"
	"ppr_backoff_5g=3\0"
	"dssf_dis_ch138=1\0"
	"olpc_2g_th=10\0"
	"olpc_5g_th=10\0"
	"coex_gpioctrl_0=65535\0"
	"coex_gpioctrl_1=65535\0"
	"coex_gpioctrl_2=65535\0"
	"coex_gpioctrl_3=65535\0"
	"ru106ppr_2g_0=38741\0"
	"ru106ppr_2g_1=15788\0"
	"ru106ppr_2g_2=17968\0"
	"ru242ppr_2g_0=38485\0"
	"ru242ppr_2g_1=15787\0"
	"ru242ppr_2g_2=16912\0"
	"ru106ppr_5g_0=38741\0"
	"ru106ppr_5g_1=15788\0"
	"ru106ppr_5g_2=17968\0"
	"ru242ppr_5g_0=38485\0"
	"ru242ppr_5g_1=15787\0"
	"ru242ppr_5g_2=16912\0"
	"ru484ppr_5g_0=38741\0"
	"ru484ppr_5g_1=15788\0"
	"ru484ppr_5g_2=17968\0"
	"ru996ppr_5g_0=38485\0"
	"ru996ppr_5g_1=15787\0"
	"ru996ppr_5g_2=16912\0"
	"txs_shaper_en_2g=1\0"
	"txs_shaper_en_5g=1\0"
	"txs_shaper_en_6g=1\0"
	"txs_shaper_bypass=0\0"
	"txs_chan_rate_en=103\0"
	"txs_shaper_dis_2g_nonbndg=1\0"
	"txs_shaper_dis_5g_nonbndg=1\0"
	"txs_shaper_en_unii3=1\0"
	"txs_shaper_en_unii4=1\0"
	"subband_ed_adj=65535\0"
	"avsflags=0xffff\0"
	"hwrssioffset_cmn_2g_0=15\0"
	"hwrssioffset_trt_2g_0=15\0"
	"hwrssioffset_cmn_2g_1=15\0"
	"hwrssioffset_trt_2g_1=15\0"
	"hwrssioffset_cmn_2g_2=15\0"
	"hwrssioffset_trt_2g_2=15\0"
	"hwrssioffset_cmn_2g_3=15\0"
	"hwrssioffset_trt_2g_3=15\0"
	"hwrssioffset_cmn_5g_6g_0=15,15,15,15,15,15,15\0"
	"hwrssioffset_cmn_5g_6g_1=15,15,15,15,15,15,15\0"
	"hwrssioffset_cmn_5g_6g_2=15,15,15,15,15,15,15\0"
	"hwrssioffset_cmn_5g_6g_3=15,15,15,15,15,15,15\0"
	"hwrssioffset_trt_5g_6g_0=15,15,15,15,15,15,15\0"
	"hwrssioffset_trt_5g_6g_1=15,15,15,15,15,15,15\0"
	"hwrssioffset_trt_5g_6g_2=15,15,15,15,15,15,15\0"
	"hwrssioffset_trt_5g_6g_3=15,15,15,15,15,15,15\0"
	"maxp2ga0=108\0"
	"maxp5gb4a0=100\0"
	"pa2ga0=0x1d2c,0xeaad,0xf1bd,0xc21\0"
	"pa2g40a0=0x1c68,0xfca6,0xe855,0x0\0"
	"maxp5gb0a0=100\0"
	"maxp5gb1a0=100\0"
	"maxp5gb2a0=100\0"
	"maxp5gb3a0=100\0"
	"pa5ga0=0x22ab,0xbf39,0x0,0x0,0x22fd,0xbef1,0x0,0x0,0x227d,0xc18e,0x0,0x0,0x223f,0xc1b2,"
	"0xffff,0x6b,0x21cd,0xc260,0x0,0x0\0"
	"pa5g40a0=0x22e6,0xc820,0xfb1c,0x844,0x2346,0xc5aa,0xfbd2,0x0,0x227c,0xcc82,0xf9c4,0x0,"
	"0x225d,0xcba8,0xfa6e,0x0,0x2207,0xc966,0xfbb7,0x0\0"
	"pa5g80a0=0x2344,0xbf25,0x0,0xac6,0x23c0,0xbdc7,0x0,0x0,0x234e,0xc0e6,0xffff,0x9b0,0x2310,"
	"0xc16a,0x0,0x835,0x22b3,0xc13a,0x0,0x0\0"
	"rxgains2gelnagaina0=4\0"
	"rxgains2gtrisoa0=7\0"
	"rxgains2gtrelnabypa0=1\0"
	"rxgains5gelnagaina0=4\0"
	"rxgains5gtrisoa0=7\0"
	"rxgains5gtrelnabypa0=1\0"
	"pa2g20ccka0=0x1dc8,0xfb13,0xe8fe,0x0\0"
	"pa5g160a0=0x234a,0xc071,0x0,0x1935,0x22db,0xcce7,0xfb55,0x1fab,0x2348,0xc360,0x0,0x210a,"
	"0x227f,0xc360,0x0,0x210a\0"
	"pa5gexta0=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext40a0=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext80a0=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext160a0=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,"
	"0xffff,0xffff\0"
	"maxp2ga1=108\0"
	"maxp5gb4a1=100\0"
	"pa2ga1=0x1d0a,0xec65,0xf0ac,0xcf6\0"
	"pa2g40a1=0x1d5f,0xf2ec,0xeceb,0xe04\0"
	"maxp5gb0a1=100\0"
	"maxp5gb1a1=100\0"
	"maxp5gb2a1=100\0"
	"maxp5gb3a1=100\0"
	"pa5ga1=0x223b,0xbf49,0x0,0x0,0x227c,0xbf2f,0x0,0x0,0x2291,0xbf6b,0x0,0x0,0x2280,0xc03f,"
	"0x0,0x0,0x2210,0xc099,0x0,0x0\0"
	"pa5g40a1=0x22f9,0xc456,0xfd0a,0xee3,0x23ad,0xc44e,0xfbfe,0x0,0x22d0,0xca54,0xfa2e,0x0,"
	"0x22d3,0xc810,0xfb61,0x0,0x229d,0xc6d6,0xfc41,0x0\0"
	"pa5g80a1=0x23ae,0xbd6c,0x0,0x0,0x23e3,0xbd94,0x0,0x0,0x23c9,0xbe39,0x0,0x0,0x2323,0xbf97,"
	"0x0,0x8bd,0x2363,0xbf4e,0x0,0x0\0"
	"rxgains2gelnagaina1=4\0"
	"rxgains2gtrisoa1=7\0"
	"rxgains2gtrelnabypa1=1\0"
	"rxgains5gelnagaina1=4\0"
	"rxgains5gtrisoa1=7\0"
	"rxgains5gtrelnabypa1=1\0"
	"pa2g20ccka1=0x1da9,0xfe92,0xe6f5,0x0\0"
	"pa5g160a1=0x2399,0xbf1c,0x0,0xdd0,0x2371,0xc76f,0xfde0,0x242e,0x2388,0xc2d2,0xfe84,0xc30,"
	"0x22f1,0xc2d2,0xfe84,0xc30\0"
	"pa5gexta1=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext40a1=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext80a1=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext160a1=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,"
	"0xffff,0xffff\0"
	"maxp2ga2=108\0"
	"maxp5gb4a2=100\0"
	"pa2ga2=0x1dad,0xead1,0xf17b,0x857\0"
	"pa2g40a2=0x1cb7,0xfd7c,0xe80c,0x0\0"
	"maxp5gb0a2=100\0"
	"maxp5gb1a2=100\0"
	"maxp5gb2a2=100\0"
	"maxp5gb3a2=100\0"
	"pa5ga2=0x229b,0xbefd,0x0,0x0,0x22db,0xbe81,0x0,0x0,0x22b5,0xbefc,0x0,0x0,0x225d,0xbf9d,"
	"0x0,0x0,0x21da,0xc0cc,0x0,0x0\0"
	"pa5g40a2=0x239b,0xc268,0xfdc2,0x1188,0x23b5,0xc2db,0xfd50,0xa39,0x231d,0xc663,0xfba9,0x0,"
	"0x23ad,0xc180,0xfe86,0x953,0x239b,0xc026,0xffd5,0x12b3\0"
	"pa5g80a2=0x2418,0xbcea,0x0,0x0,0x2412,0xbcd4,0x0,0x0,0x23f2,0xbd94,0x0,0x0,0x2380,0xbe25,"
	"0x0,0x0,0x2332,0xbec5,0x0,0x0\0"
	"rxgains2gelnagaina2=4\0"
	"rxgains2gtrisoa2=7\0"
	"rxgains2gtrelnabypa2=1\0"
	"rxgains5gelnagaina2=4\0"
	"rxgains5gtrisoa2=7\0"
	"rxgains5gtrelnabypa2=1\0"
	"pa2g20ccka2=0x1dc3,0xf7f7,0xea7e,0x0\0"
	"pa5g160a2=0x23ef,0xbed7,0x0,0x11f6,0x220a,0xcbf5,0xfcc9,0x246c,0x237f,0xc036,0xfffe,"
	"0x1770,0x231c,0xc036,0xfffe,0x1770\0"
	"pa5gexta2=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext40a2=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext80a2=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext160a2=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,"
	"0xffff,0xffff\0"
	"maxp2ga3=108\0"
	"maxp5gb4a3=100\0"
	"pa2ga3=0x1e6b,0xe643,0xf401,0xeae\0"
	"pa2g40a3=0x1e99,0xf084,0xee82,0xb88\0"
	"maxp5gb0a3=100\0"
	"maxp5gb1a3=100\0"
	"maxp5gb2a3=100\0"
	"maxp5gb3a3=100\0"
	"pa5ga3=0x2322,0xbf46,0x0,0x0,0x2364,0xbeef,0x0,0x0,0x2369,0xbf5d,0x0,0x0,0x229b,0xc0d7,"
	"0xfffe,0x0,0x2230,0xc1d0,0x0,0x0\0"
	"pa5g40a3=0x22b0,0xcbc1,0xf92b,0x4a7,0x241e,0xc707,0xfaed,0x0,0x23ee,0xc64d,0xfbc4,0x0,"
	"0x240b,0xc311,0xfded,0xa17,0x23f6,0xbfad,0xffff,0xb91\0"
	"pa5g80a3=0x23f4,0xbeee,0x0,0xdbf,0x248f,0xbcec,0x0,0x0,0x2493,0xbdb6,0x0,0x0,0x242e,"
	"0xbe61,0x0,0x0,0x23c4,0xbf0c,0x0,0x0\0"
	"rxgains2gelnagaina3=4\0"
	"rxgains2gtrisoa3=7\0"
	"rxgains2gtrelnabypa3=1\0"
	"rxgains5gelnagaina3=4\0"
	"rxgains5gtrisoa3=7\0"
	"rxgains5gtrelnabypa3=1\0"
	"pa2g20ccka3=0x1e1f,0xf493,0xebac,0x0\0"
	"pa5g160a3=0x2413,0xc0c4,0x0,0x1f51,0x223e,0xcb79,0xfc72,0x2340,0x2476,0xbfc2,0xff71,"
	"0x3f9,0x23d0,0xbfc2,0xff71,0x3f9\0"
	"pa5gexta3=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext40a3=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext80a3=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext160a3=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,"
	"0xffff,0xffff\0"
	"END\0";

static char BCMATTACHDATA(defaultsromvars_6719)[] =
	"sromrev=20\0"
	"boardrev=0x1101\0"
	"boardflags=0x10001000\0"
	"boardflags2=0x0\0"
	"boardtype=0xa36\0"
	"devid=0x6719\0"
#if defined(BCMQT) && defined(BCMQT_PHYLESS)
	/* Temporary use phyrev133 and radioid20712 (6726B0 used) instead of
	 * phyrev139 and radioid20718 to bypass phy assertions
	 */
	"phy_qt_radioid=0x50e8\0"
	"phy_qt_phyrev=0x85\0"
#endif /* BCMQT && BCMQT_PHYLESS */
	"subvid=0x14e4\0"
	"boardflags3=0x0\0"
	"boardnum=9999\0"
	"macaddr=00:90:4c:3d:83:18\0"
	"ccode=0x0\0"
	"regrev=0\0"
	"aa2g=15\0"
	"aa5g=15\0"
	"agbg0=0\0"
	"agbg1=0\0"
	"agbg2=0\0"
	"aga0=0\0"
	"aga1=0\0"
	"aga2=0\0"
	"txchain=15\0"
	"rxchain=15\0"
	"antswitch=0\0"
	"tssiposslope2g=1\0"
	"epagain2g=0\0"
	"pdgain2g=0\0"
	"tworangetssi2g=0\0"
	"papdcap2g=0\0"
	"femctrl=2\0"
	"tssiposslope5g=1\0"
	"epagain5g=0\0"
	"pdgain5g=0\0"
	"tworangetssi5g=0\0"
	"papdcap5g=0\0"
	"gainctrlsph=0\0"
	"tempthresh=110\0"
	"tempoffset=255\0"
	"rawtempsense=0x20\0"
	"measpower=0x0\0"
	"tempsense_slope=0xff\0"
	"tempcorrx=0x3f\0"
	"tempsense_option=0x3\0"
	"xtalfreq=80000\0"
	"pa5gbw4080a1=0x0,0x739c,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
	"phycal_tempdelta=40\0"
	"temps_period=10\0"
	"temps_hysteresis=5\0"
	"measpower1=0x0\0"
	"measpower2=0x0\0"
	"tssifloor2g=0x1c\0"
	"tssifloor5g=0x0,0x300,0x35a,0x35a\0"
	"pdoffset2g40ma0=0\0"
	"pdoffset2g40ma1=0\0"
	"pdoffset2g40ma2=0\0"
	"pdoffset2g40mvalid=0\0"
	"pdoffset40ma0=0\0"
	"pdoffset40ma1=0\0"
	"pdoffset40ma2=0\0"
	"pdoffset80ma0=65535\0"
	"pdoffset80ma1=0\0"
	"pdoffset80ma2=0\0"
	"subband5gver=0x5\0"
	"paparambwver=0\0"
	"rx5ggainwar=0\0"
	"pa5gbw4080a0=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x14a5\0"
	"pa5gbw40a0=0x0,0x0,0x0,0x2020,0x3820,0x2020,0x3820,0x0,0x0,0x0,0x0,0x0\0"
	"pa5gbw80a0=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x14a5\0"
	"cckbw202gpo=8738\0"
	"cckbw20ul2gpo=8738\0"
	"mcsbw202gpo=3433731650\0"
	"mcsbw402gpo=3433731650\0"
	"dot11agofdmhrbw202gpo=43686\0"
	"ofdmlrbw202gpo=8770\0"
	"mcsbw205glpo=2558944322\0"
	"mcsbw405glpo=2575721538\0"
	"mcsbw805glpo=2844156994\0"
	"mcsbw205gmpo=2558944322\0"
	"mcsbw405gmpo=2558944322\0"
	"mcsbw805gmpo=2844156994\0"
	"mcsbw205ghpo=2288411714\0"
	"mcsbw405ghpo=2288411714\0"
	"mcsbw805ghpo=2826331202\0"
	"mcslr5glpo=0\0"
	"mcslr5gmpo=0\0"
	"mcslr5ghpo=0\0"
	"sb20in40hrpo=0\0"
	"sb20in80and160hr5glpo=0\0"
	"sb40and80hr5glpo=0\0"
	"sb20in80and160hr5gmpo=0\0"
	"sb40and80hr5gmpo=0\0"
	"sb20in80and160hr5ghpo=0\0"
	"sb40and80hr5ghpo=0\0"
	"sb20in40lrpo=0\0"
	"sb20in80and160lr5glpo=0\0"
	"sb40and80lr5glpo=0\0"
	"sb20in80and160lr5gmpo=0\0"
	"sb40and80lr5gmpo=0\0"
	"sb20in80and160lr5ghpo=0\0"
	"sb40and80lr5ghpo=0\0"
	"dot11agduphrpo=14\0"
	"dot11agduplrpo=0\0"
	"sar2g=18\0"
	"sar5g=15\0"
	"noiselvl2ga0=31\0"
	"noiselvl2ga1=31\0"
	"noiselvl2ga2=31\0"
	"noiselvl5ga0=31,31,31,31\0"
	"noiselvl5ga1=31,31,31,31\0"
	"noiselvl5ga2=31,31,31,31\0"
	"eu_edthresh2g=255\0"
	"eu_edthresh5g=255\0"
	"rxgainerr2ga0=8\0"
	"rxgainerr2ga1=0\0"
	"rxgainerr2ga2=4\0"
	"rxgainerr5ga0=4,8,6,10\0"
	"rxgainerr5ga1=0,30,30,26\0"
	"rxgainerr5ga2=2,0,2,30\0"
	"rpcal2g=0\0"
	"rpcal5gb0=0\0"
	"rpcal5gb1=0\0"
	"rpcal5gb2=0\0"
	"rpcal5gb3=0\0"
	"txidxcap2g=0\0"
	"txidxcap5g=0\0"
	"pdoffsetcckma0=0\0"
	"pdoffsetcckma1=0\0"
	"pdoffsetcckma2=0\0"
	"boardflags4=0x12230008\0"
	"pdoffsetcck=165\0"
	"pdoffset20in40m5gb0=27482\0"
	"pdoffset20in40m5gb1=27482\0"
	"pdoffset20in40m5gb2=27482\0"
	"pdoffset20in40m5gb3=27482\0"
	"pdoffset20in40m5gb4=27482\0"
	"pdoffset40in80m5gb0=0\0"
	"pdoffset40in80m5gb1=0\0"
	"pdoffset40in80m5gb2=0\0"
	"pdoffset40in80m5gb3=0\0"
	"pdoffset40in80m5gb4=0\0"
	"pdoffset20in80m5gb0=27482\0"
	"pdoffset20in80m5gb1=27482\0"
	"pdoffset20in80m5gb2=27482\0"
	"pdoffset20in80m5gb3=27482\0"
	"pdoffset20in80m5gb4=29530\0"
	"mcsbw205gx1po=2288411714\0"
	"mcsbw405gx1po=2288411714\0"
	"mcsbw805gx1po=2825282626\0"
	"mcsbw205gx2po=2825282626\0"
	"mcsbw405gx2po=2825282626\0"
	"mcsbw805gx2po=2825282626\0"
	"sb20in80and160hr5gx1po=0\0"
	"sb20in80and160lr5gx1po=0\0"
	"sb40and80hr5gx1po=0\0"
	"sb20in80and160hr5gx2po=0\0"
	"sb20in80and160lr5gx2po=0\0"
	"sb40and80hr5gx2po=0\0"
	"rxgains5gmelnagaina0=0\0"
	"rxgains5gmelnagaina1=0\0"
	"rxgains5gmelnagaina2=0\0"
	"rxgains5gmtrisoa0=0\0"
	"rxgains5gmtrisoa1=0\0"
	"rxgains5gmtrisoa2=0\0"
	"rxgains5gmtrelnabypa0=0\0"
	"rxgains5gmtrelnabypa1=0\0"
	"rxgains5gmtrelnabypa2=0\0"
	"rxgains5ghelnagaina0=7\0"
	"rxgains5ghelnagaina1=7\0"
	"rxgains5ghelnagaina2=7\0"
	"rxgains5ghtrisoa0=15\0"
	"rxgains5ghtrisoa1=15\0"
	"rxgains5ghtrisoa2=15\0"
	"rxgains5ghtrelnabypa0=1\0"
	"rxgains5ghtrelnabypa1=1\0"
	"rxgains5ghtrelnabypa2=1\0"
	"gpdn=0x0\0"
	"rpcal2gcore3=0\0"
	"rpcal5gb0core3=0\0"
	"rpcal5gb1core3=0\0"
	"rpcal5gb2core3=0\0"
	"rpcal5gb3core3=0\0"
	"sw_txchain_mask=15\0"
	"sw_rxchain_mask=15\0"
	"agbg3=0\0"
	"aga3=0\0"
	"noiselvl2ga3=31\0"
	"noiselvl5ga3=31,31,31,31\0"
	"rxgainerr2ga3=28\0"
	"rxgainerr5ga3=28,26,0,26\0"
	"rxgains5gmelnagaina3=0\0"
	"rxgains5gmtrisoa3=0\0"
	"rxgains5gmtrelnabypa3=0\0"
	"rxgains5ghelnagaina3=7\0"
	"rxgains5ghtrisoa3=15\0"
	"rxgains5ghtrelnabypa3=1\0"
	"wb_rxattn=0x0\0"
	"wb_tia_gain_mode=0x0\0"
	"wb_txbuf_offset=0x0\0"
	"peak_psd_limit_6G2G=0x0\0"
	"peak_psd_limit_5G0=0x0\0"
	"peak_psd_limit_5G1=0x0\0"
	"peak_psd_limit_5G2=0x0\0"
	"pdoffset20in40m5gb5=65535\0"
	"pdoffset20in40m5gb6=65535\0"
	"pdoffset20in80m5gb5=65535\0"
	"pdoffset20in80m5gb6=65535\0"
	"pdoffset40in80m5gb5=65535\0"
	"pdoffset40in80m5gb6=65535\0"
	"pdoffset20in40m5gcore3_2=65535\0"
	"pdoffset20in80m5gcore3_2=65535\0"
	"pdoffset40in80m5gcore3_2=65535\0"
	"pdoffset20in160m5gc4=65535\0"
	"pdoffset20in160m5gc5=65535\0"
	"pdoffset20in160m5gc6=65535\0"
	"pdoffset20in160m5gcore3_2=65535\0"
	"pdoffset40in160m5gc4=65535\0"
	"pdoffset40in160m5gc5=65535\0"
	"pdoffset40in160m5gc6=65535\0"
	"pdoffset40in160m5gcore3_2=65535\0"
	"pdoffset80in160m5gc4=65535\0"
	"pdoffset80in160m5gc5=65535\0"
	"pdoffset80in160m5gc6=65535\0"
	"pdoffset80in160m5gcore3_2=65535\0"
	"maxp5gb5a0=255\0"
	"maxp5gb6a0=255\0"
	"maxp5gb5a1=255\0"
	"maxp5gb6a1=255\0"
	"maxp5gb5a2=255\0"
	"maxp5gb6a2=255\0"
	"maxp5gb5a3=255\0"
	"maxp5gb6a3=255\0"
	"rxgains6gband0elnagaina0=7\0"
	"rxgains6gband0elnagaina1=7\0"
	"rxgains6gband0elnagaina2=7\0"
	"rxgains6gband0elnagaina3=7\0"
	"rxgains6gband0trisoa0=15\0"
	"rxgains6gband0trisoa1=15\0"
	"rxgains6gband0trisoa2=15\0"
	"rxgains6gband0trisoa3=15\0"
	"rxgains6gband0trelnabypa0=1\0"
	"rxgains6gband0trelnabypa1=1\0"
	"rxgains6gband0trelnabypa2=1\0"
	"rxgains6gband0trelnabypa3=1\0"
	"rxgains6gband1elnagaina0=7\0"
	"rxgains6gband1elnagaina1=7\0"
	"rxgains6gband1elnagaina2=7\0"
	"rxgains6gband1elnagaina3=7\0"
	"rxgains6gband1trisoa0=15\0"
	"rxgains6gband1trisoa1=15\0"
	"rxgains6gband1trisoa2=15\0"
	"rxgains6gband1trisoa3=15\0"
	"rxgains6gband1trelnabypa0=1\0"
	"rxgains6gband1trelnabypa1=1\0"
	"rxgains6gband1trelnabypa2=1\0"
	"rxgains6gband1trelnabypa3=1\0"
	"rxgains6gband2elnagaina0=7\0"
	"rxgains6gband2elnagaina1=7\0"
	"rxgains6gband2elnagaina2=7\0"
	"rxgains6gband2elnagaina3=7\0"
	"rxgains6gband2trisoa0=15\0"
	"rxgains6gband2trisoa1=15\0"
	"rxgains6gband2trisoa2=15\0"
	"rxgains6gband2trisoa3=15\0"
	"rxgains6gband2trelnabypa0=1\0"
	"rxgains6gband2trelnabypa1=1\0"
	"rxgains6gband2trelnabypa2=1\0"
	"rxgains6gband2trelnabypa3=1\0"
	"rxgains6gband3elnagaina0=7\0"
	"rxgains6gband3elnagaina1=7\0"
	"rxgains6gband3elnagaina2=7\0"
	"rxgains6gband3elnagaina3=7\0"
	"rxgains6gband3trisoa0=15\0"
	"rxgains6gband3trisoa1=15\0"
	"rxgains6gband3trisoa2=15\0"
	"rxgains6gband3trisoa3=15\0"
	"rxgains6gband3trelnabypa0=1\0"
	"rxgains6gband3trelnabypa1=1\0"
	"rxgains6gband3trelnabypa2=1\0"
	"rxgains6gband3trelnabypa3=1\0"
	"rxgains6gband4elnagaina0=7\0"
	"rxgains6gband4elnagaina1=7\0"
	"rxgains6gband4elnagaina2=7\0"
	"rxgains6gband4elnagaina3=7\0"
	"rxgains6gband4trisoa0=15\0"
	"rxgains6gband4trisoa1=15\0"
	"rxgains6gband4trisoa2=15\0"
	"rxgains6gband4trisoa3=15\0"
	"rxgains6gband4trelnabypa0=1\0"
	"rxgains6gband4trelnabypa1=1\0"
	"rxgains6gband4trelnabypa2=1\0"
	"rxgains6gband4trelnabypa3=1\0"
	"rxgains6gband5elnagaina0=7\0"
	"rxgains6gband5elnagaina1=7\0"
	"rxgains6gband5elnagaina2=7\0"
	"rxgains6gband5elnagaina3=7\0"
	"rxgains6gband5trisoa0=15\0"
	"rxgains6gband5trisoa1=15\0"
	"rxgains6gband5trisoa2=15\0"
	"rxgains6gband5trisoa3=15\0"
	"rxgains6gband5trelnabypa0=1\0"
	"rxgains6gband5trelnabypa1=1\0"
	"rxgains6gband5trelnabypa2=1\0"
	"rxgains6gband5trelnabypa3=1\0"
	"rxgains6gband6elnagaina0=7\0"
	"rxgains6gband6elnagaina1=7\0"
	"rxgains6gband6elnagaina2=7\0"
	"rxgains6gband6elnagaina3=7\0"
	"rxgains6gband6trisoa0=15\0"
	"rxgains6gband6trisoa1=15\0"
	"rxgains6gband6trisoa2=15\0"
	"rxgains6gband6trisoa3=15\0"
	"rxgains6gband6trelnabypa0=1\0"
	"rxgains6gband6trelnabypa1=1\0"
	"rxgains6gband6trelnabypa2=1\0"
	"rxgains6gband6trelnabypa3=1\0"
	"rxgainerr6ga0=63,63,63,63,63,63,63\0"
	"rxgainerr6ga1=31,31,31,31,31,31,31\0"
	"rxgainerr6ga2=31,31,31,31,31,31,31\0"
	"rxgainerr6ga3=31,31,31,31,31,31,31\0"
	"pdoffset20in40m5gcore3=27482\0"
	"pdoffset20in40m5gcore3_1=858\0"
	"pdoffset20in80m5gcore3=27485\0"
	"pdoffset20in80m5gcore3_1=922\0"
	"pdoffset40in80m5gcore3=0\0"
	"pdoffset40in80m5gcore3_1=0\0"
	"pdoffset20in40m2g=29596\0"
	"pdoffset20in40m2gcore3=28\0"
	"pdoffsetcck20m=5285\0"
	"pdoffsetcckch14=0\0"
	"mcs1024qam2gpo=65278\0"
	"mcs1024qam5glpo=4006399180\0"
	"mcs1024qam5gmpo=4006399180\0"
	"mcs1024qam5ghpo=13421772\0"
	"mcs1024qam5gx1po=13421772\0"
	"mcs1024qam5gx2po=0\0"
	"mcsbw1605glpo=3397936742\0"
	"mcsbw1605gmpo=3397936196\0"
	"mcsbw1605ghpo=3397936196\0"
	"mcsbw1605gx1po=3397936196\0"
	"mcsbw1605gx2po=3433718852\0"
	"mcs8poexp=0\0"
	"mcs9poexp=0\0"
	"mcs10poexp=941629472\0"
	"mcs11poexp=941629472\0"
	"cckbw202gpodelta=0\0"
	"sb20in40hrlrpox=0\0"
	"mcslr5gx1po=0\0"
	"mcslr5gx2po=0\0"
	"mcslr5gx3po=65535\0"
	"mcslr5gx4po=65535\0"
	"mcsbw205gx3po=4294967295\0"
	"mcsbw405gx3po=4294967295\0"
	"mcsbw805gx3po=4294967295\0"
	"mcsbw205gx4po=4294967295\0"
	"mcsbw405gx4po=4294967295\0"
	"mcsbw805gx4po=4294967295\0"
	"sb20in80and160hr5gx3po=65535\0"
	"sb40and80hr5gx3po=65535\0"
	"sb20in80and160lr5gx3po=65535\0"
	"sb20in80and160hr5gx4po=65535\0"
	"sb40and80hr5gx4po=65535\0"
	"sb20in80and160lr5gx4po=65535\0"
	"mcsbw1605gx3po=0\0"
	"mcsbw1605gx4po=0\0"
	"mcs1024qam5gx3po=4294967295\0"
	"mcs1024qam5gx4po=4294967295\0"
	"sb40and80lr5gx1po=0\0"
	"sb40and80lr5gx2po=0\0"
	"sb40and80lr5gx3po=65535\0"
	"sb40and80lr5gx4po=65535\0"
	"swctrlmap4_cfg=1793\0"
	"swctrlmap4_TX2g_fem3to0=26214\0"
	"swctrlmap4_RX2g_fem3to0=4369\0"
	"swctrlmap4_RXmid2g_fem3to0=17476\0"
	"swctrlmap4_RXByp2g_fem3to0=13107\0"
	"swctrlmap4_misc2g_fem3to0=0\0"
	"swctrlmap4_TX5g_fem3to0=26214\0"
	"swctrlmap4_RX5g_fem3to0=4369\0"
	"swctrlmap4_RXmid5g_fem3to0=17476\0"
	"swctrlmap4_RXByp5g_fem3to0=13107\0"
	"swctrlmap4_misc5g_fem3to0=0\0"
	"swctrlmap4_TX2g_fem7to4=0\0"
	"swctrlmap4_RX2g_fem7to4=0\0"
	"swctrlmap4_RXByp2g_fem7to4=0\0"
	"swctrlmap4_misc2g_fem7to4=0\0"
	"swctrlmap4_TX5g_fem7to4=0\0"
	"swctrlmap4_RX5g_fem7to4=0\0"
	"swctrlmap4_RXByp5g_fem7to4=0\0"
	"swctrlmap4_misc5g_fem7to4=0\0"
	"rxmid2g_elnagain=13107\0"
	"rxmid5g_elnagain=13107\0"
	"papd_swctrl=65535\0"
	"papd_swctrl_5g6g=65535\0"
	"papd_swctrlmap_fem2g=65535\0"
	"papd_swctrlmap_fem5g=65535\0"
	"papd_swctrlmap_fem6g=65535\0"
	"papd_swctrlmap_femlp2g=65535\0"
	"papd_swctrlmap_femlp5g=65535\0"
	"papd_swctrlmap_femlp6g=65535\0"
	"pdoffset20in160m5gc0=31710\0"
	"pdoffset20in160m5gc1=31710\0"
	"pdoffset20in160m5gc2=29628\0"
	"pdoffset20in160m5gc3=29628\0"
	"pdoffset20in160m5gcore3=924\0"
	"pdoffset20in160m5gcore3_1=924\0"
	"pdoffset40in160m5gc0=4294\0"
	"pdoffset40in160m5gc1=4294\0"
	"pdoffset40in160m5gc2=2178\0"
	"pdoffset40in160m5gc3=2178\0"
	"pdoffset40in160m5gcore3=98\0"
	"pdoffset40in160m5gcore3_1=0\0"
	"pdoffset80in160m5gc0=30750\0"
	"pdoffset80in160m5gc1=30750\0"
	"pdoffset80in160m5gc2=30750\0"
	"pdoffset80in160m5gc3=30750\0"
	"pdoffset80in160m5gcore3=924\0"
	"pdoffset80in160m5gcore3_1=924\0"
	"low_adc_rate_en=1\0"
	"ppr_backoff_2g=3\0"
	"ppr_backoff_5g=3\0"
	"dssf_dis_ch138=1\0"
	"olpc_2g_th=10\0"
	"olpc_5g_th=10\0"
	"coex_gpioctrl_0=65535\0"
	"coex_gpioctrl_1=65535\0"
	"coex_gpioctrl_2=65535\0"
	"coex_gpioctrl_3=65535\0"
	"ru106ppr_2g_0=38741\0"
	"ru106ppr_2g_1=15788\0"
	"ru106ppr_2g_2=17968\0"
	"ru242ppr_2g_0=38485\0"
	"ru242ppr_2g_1=15787\0"
	"ru242ppr_2g_2=16912\0"
	"ru106ppr_5g_0=38741\0"
	"ru106ppr_5g_1=15788\0"
	"ru106ppr_5g_2=17968\0"
	"ru242ppr_5g_0=38485\0"
	"ru242ppr_5g_1=15787\0"
	"ru242ppr_5g_2=16912\0"
	"ru484ppr_5g_0=38741\0"
	"ru484ppr_5g_1=15788\0"
	"ru484ppr_5g_2=17968\0"
	"ru996ppr_5g_0=38485\0"
	"ru996ppr_5g_1=15787\0"
	"ru996ppr_5g_2=16912\0"
	"txs_shaper_en_2g=1\0"
	"txs_shaper_en_5g=1\0"
	"txs_shaper_en_6g=1\0"
	"txs_shaper_bypass=0\0"
	"txs_chan_rate_en=103\0"
	"txs_shaper_dis_2g_nonbndg=1\0"
	"txs_shaper_dis_5g_nonbndg=1\0"
	"txs_shaper_en_unii3=1\0"
	"txs_shaper_en_unii4=1\0"
	"subband_ed_adj=65535\0"
	"avsflags=0xffff\0"
	"hwrssioffset_cmn_2g_0=15\0"
	"hwrssioffset_trt_2g_0=15\0"
	"hwrssioffset_cmn_2g_1=15\0"
	"hwrssioffset_trt_2g_1=15\0"
	"hwrssioffset_cmn_2g_2=15\0"
	"hwrssioffset_trt_2g_2=15\0"
	"hwrssioffset_cmn_2g_3=15\0"
	"hwrssioffset_trt_2g_3=15\0"
	"hwrssioffset_cmn_5g_6g_0=15,15,15,15,15,15,15\0"
	"hwrssioffset_cmn_5g_6g_1=15,15,15,15,15,15,15\0"
	"hwrssioffset_cmn_5g_6g_2=15,15,15,15,15,15,15\0"
	"hwrssioffset_cmn_5g_6g_3=15,15,15,15,15,15,15\0"
	"hwrssioffset_trt_5g_6g_0=15,15,15,15,15,15,15\0"
	"hwrssioffset_trt_5g_6g_1=15,15,15,15,15,15,15\0"
	"hwrssioffset_trt_5g_6g_2=15,15,15,15,15,15,15\0"
	"hwrssioffset_trt_5g_6g_3=15,15,15,15,15,15,15\0"
	"maxp2ga0=108\0"
	"maxp5gb4a0=100\0"
	"pa2ga0=0x1d2c,0xeaad,0xf1bd,0xc21\0"
	"pa2g40a0=0x1c68,0xfca6,0xe855,0x0\0"
	"maxp5gb0a0=100\0"
	"maxp5gb1a0=100\0"
	"maxp5gb2a0=100\0"
	"maxp5gb3a0=100\0"
	"pa5ga0=0x22ab,0xbf39,0x0,0x0,0x22fd,0xbef1,0x0,0x0,0x227d,0xc18e,0x0,0x0,0x223f,0xc1b2,"
	"0xffff,0x6b,0x21cd,0xc260,0x0,0x0\0"
	"pa5g40a0=0x22e6,0xc820,0xfb1c,0x844,0x2346,0xc5aa,0xfbd2,0x0,0x227c,0xcc82,0xf9c4,0x0,"
	"0x225d,0xcba8,0xfa6e,0x0,0x2207,0xc966,0xfbb7,0x0\0"
	"pa5g80a0=0x2344,0xbf25,0x0,0xac6,0x23c0,0xbdc7,0x0,0x0,0x234e,0xc0e6,0xffff,0x9b0,0x2310,"
	"0xc16a,0x0,0x835,0x22b3,0xc13a,0x0,0x0\0"
	"rxgains2gelnagaina0=4\0"
	"rxgains2gtrisoa0=7\0"
	"rxgains2gtrelnabypa0=1\0"
	"rxgains5gelnagaina0=4\0"
	"rxgains5gtrisoa0=7\0"
	"rxgains5gtrelnabypa0=1\0"
	"pa2g20ccka0=0x1dc8,0xfb13,0xe8fe,0x0\0"
	"pa5g160a0=0x234a,0xc071,0x0,0x1935,0x22db,0xcce7,0xfb55,0x1fab,0x2348,0xc360,0x0,0x210a,"
	"0x227f,0xc360,0x0,0x210a\0"
	"pa5gexta0=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext40a0=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext80a0=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext160a0=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,"
	"0xffff,0xffff\0"
	"maxp2ga1=108\0"
	"maxp5gb4a1=100\0"
	"pa2ga1=0x1d0a,0xec65,0xf0ac,0xcf6\0"
	"pa2g40a1=0x1d5f,0xf2ec,0xeceb,0xe04\0"
	"maxp5gb0a1=100\0"
	"maxp5gb1a1=100\0"
	"maxp5gb2a1=100\0"
	"maxp5gb3a1=100\0"
	"pa5ga1=0x223b,0xbf49,0x0,0x0,0x227c,0xbf2f,0x0,0x0,0x2291,0xbf6b,0x0,0x0,0x2280,0xc03f,"
	"0x0,0x0,0x2210,0xc099,0x0,0x0\0"
	"pa5g40a1=0x22f9,0xc456,0xfd0a,0xee3,0x23ad,0xc44e,0xfbfe,0x0,0x22d0,0xca54,0xfa2e,0x0,"
	"0x22d3,0xc810,0xfb61,0x0,0x229d,0xc6d6,0xfc41,0x0\0"
	"pa5g80a1=0x23ae,0xbd6c,0x0,0x0,0x23e3,0xbd94,0x0,0x0,0x23c9,0xbe39,0x0,0x0,0x2323,0xbf97,"
	"0x0,0x8bd,0x2363,0xbf4e,0x0,0x0\0"
	"rxgains2gelnagaina1=4\0"
	"rxgains2gtrisoa1=7\0"
	"rxgains2gtrelnabypa1=1\0"
	"rxgains5gelnagaina1=4\0"
	"rxgains5gtrisoa1=7\0"
	"rxgains5gtrelnabypa1=1\0"
	"pa2g20ccka1=0x1da9,0xfe92,0xe6f5,0x0\0"
	"pa5g160a1=0x2399,0xbf1c,0x0,0xdd0,0x2371,0xc76f,0xfde0,0x242e,0x2388,0xc2d2,0xfe84,0xc30,"
	"0x22f1,0xc2d2,0xfe84,0xc30\0"
	"pa5gexta1=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext40a1=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext80a1=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext160a1=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,"
	"0xffff,0xffff\0"
	"maxp2ga2=108\0"
	"maxp5gb4a2=100\0"
	"pa2ga2=0x1dad,0xead1,0xf17b,0x857\0"
	"pa2g40a2=0x1cb7,0xfd7c,0xe80c,0x0\0"
	"maxp5gb0a2=100\0"
	"maxp5gb1a2=100\0"
	"maxp5gb2a2=100\0"
	"maxp5gb3a2=100\0"
	"pa5ga2=0x229b,0xbefd,0x0,0x0,0x22db,0xbe81,0x0,0x0,0x22b5,0xbefc,0x0,0x0,0x225d,0xbf9d,"
	"0x0,0x0,0x21da,0xc0cc,0x0,0x0\0"
	"pa5g40a2=0x239b,0xc268,0xfdc2,0x1188,0x23b5,0xc2db,0xfd50,0xa39,0x231d,0xc663,0xfba9,0x0,"
	"0x23ad,0xc180,0xfe86,0x953,0x239b,0xc026,0xffd5,0x12b3\0"
	"pa5g80a2=0x2418,0xbcea,0x0,0x0,0x2412,0xbcd4,0x0,0x0,0x23f2,0xbd94,0x0,0x0,0x2380,0xbe25,"
	"0x0,0x0,0x2332,0xbec5,0x0,0x0\0"
	"rxgains2gelnagaina2=4\0"
	"rxgains2gtrisoa2=7\0"
	"rxgains2gtrelnabypa2=1\0"
	"rxgains5gelnagaina2=4\0"
	"rxgains5gtrisoa2=7\0"
	"rxgains5gtrelnabypa2=1\0"
	"pa2g20ccka2=0x1dc3,0xf7f7,0xea7e,0x0\0"
	"pa5g160a2=0x23ef,0xbed7,0x0,0x11f6,0x220a,0xcbf5,0xfcc9,0x246c,0x237f,0xc036,0xfffe,"
	"0x1770,0x231c,0xc036,0xfffe,0x1770\0"
	"pa5gexta2=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext40a2=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext80a2=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext160a2=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,"
	"0xffff,0xffff\0"
	"maxp2ga3=108\0"
	"maxp5gb4a3=100\0"
	"pa2ga3=0x1e6b,0xe643,0xf401,0xeae\0"
	"pa2g40a3=0x1e99,0xf084,0xee82,0xb88\0"
	"maxp5gb0a3=100\0"
	"maxp5gb1a3=100\0"
	"maxp5gb2a3=100\0"
	"maxp5gb3a3=100\0"
	"pa5ga3=0x2322,0xbf46,0x0,0x0,0x2364,0xbeef,0x0,0x0,0x2369,0xbf5d,0x0,0x0,0x229b,0xc0d7,"
	"0xfffe,0x0,0x2230,0xc1d0,0x0,0x0\0"
	"pa5g40a3=0x22b0,0xcbc1,0xf92b,0x4a7,0x241e,0xc707,0xfaed,0x0,0x23ee,0xc64d,0xfbc4,0x0,"
	"0x240b,0xc311,0xfded,0xa17,0x23f6,0xbfad,0xffff,0xb91\0"
	"pa5g80a3=0x23f4,0xbeee,0x0,0xdbf,0x248f,0xbcec,0x0,0x0,0x2493,0xbdb6,0x0,0x0,0x242e,"
	"0xbe61,0x0,0x0,0x23c4,0xbf0c,0x0,0x0\0"
	"rxgains2gelnagaina3=4\0"
	"rxgains2gtrisoa3=7\0"
	"rxgains2gtrelnabypa3=1\0"
	"rxgains5gelnagaina3=4\0"
	"rxgains5gtrisoa3=7\0"
	"rxgains5gtrelnabypa3=1\0"
	"pa2g20ccka3=0x1e1f,0xf493,0xebac,0x0\0"
	"pa5g160a3=0x2413,0xc0c4,0x0,0x1f51,0x223e,0xcb79,0xfc72,0x2340,0x2476,0xbfc2,0xff71,"
	"0x3f9,0x23d0,0xbfc2,0xff71,0x3f9\0"
	"pa5gexta3=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext40a3=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext80a3=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext160a3=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,"
	"0xffff,0xffff\0"
	"END\0";

static char BCMATTACHDATA(defaultsromvars_6712)[] =
	"sromrev=20\0"
	"boardrev=0x1101\0"
	"boardflags=0x10001000\0"
	"boardflags2=0x0\0"
	"boardtype=0xa36\0"
	"devid=0x6712\0"
#if defined(BCMQT) && defined(BCMQT_PHYLESS)
	/* Temporary use phyrev133 and radioid20712 (6726B0 used) instead of
	 * phyrev 156 and radioid30732 to bypass phy assertions
	 */
	"phy_qt_radioid=0x50e8\0"
	"phy_qt_phyrev=0x85\0"
#endif /* BCMQT && BCMQT_PHYLESS */
	"subvid=0x14e4\0"
	"boardflags3=0x0\0"
	"boardnum=9999\0"
	"macaddr=00:90:4c:3d:83:18\0"
	"ccode=0x0\0"
	"regrev=0\0"
	"aa2g=3\0"
	"aa5g=3\0"
	"aa6g=3\0"
	"agbg0=0\0"
	"agbg1=0\0"
	"agbg2=0\0"
	"aga0=0\0"
	"aga1=0\0"
	"aga2=0\0"
	"txchain=3\0"
	"rxchain=3\0"
	"antswitch=0\0"
	"tssiposslope2g=1\0"
	"epagain2g=0\0"
	"pdgain2g=0\0"
	"tworangetssi2g=0\0"
	"papdcap2g=0\0"
	"femctrl=2\0"
	"tssiposslope5g=1\0"
	"epagain5g=0\0"
	"pdgain5g=0\0"
	"tworangetssi5g=0\0"
	"papdcap5g=0\0"
	"tssiposslope6g=1\0"
	"epagain6g=0\0"
	"pdgain6g=0\0"
	"tworangetssi6g=0\0"
	"papdcap6g=0\0"
	/* 6G multi-element PA/power calibration tables (maxp6g*, pa6g*,
	 * rpcal6g*, tssifloor6g, mcsbw206g*po, subband6gver) are intentionally
	 * left unpopulated here, consistent with the other blank-OTP default
	 * blocks in this file (none of them ship 6G PA cal data either). Real
	 * lab-measured 6G calibration must come from the board's own SROM/OTP
	 * once a 6G-configured 6712 unit exists.
	 * sar6g/txidxcap6g are placed here rather than beside their 2G/5G
	 * counterparts further down only to keep this edit anchored uniquely;
	 * key order is irrelevant to the NVRAM parser.
	 */
	"sar6g=15\0"
	"txidxcap6g=0\0"
	"gainctrlsph=0\0"
	"tempthresh=110\0"
	"tempoffset=255\0"
	"rawtempsense=0x20\0"
	"measpower=0x0\0"
	"tempsense_slope=0xff\0"
	"tempcorrx=0x3f\0"
	"tempsense_option=0x3\0"
	"xtalfreq=80000\0"
	"pa5gbw4080a1=0x0,0x739c,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0\0"
	"phycal_tempdelta=40\0"
	"temps_period=10\0"
	"temps_hysteresis=5\0"
	"measpower1=0x0\0"
	"measpower2=0x0\0"
	"tssifloor2g=0x1c\0"
	"tssifloor5g=0x0,0x300,0x35a,0x35a\0"
	"pdoffset2g40ma0=0\0"
	"pdoffset2g40ma1=0\0"
	"pdoffset2g40ma2=0\0"
	"pdoffset2g40mvalid=0\0"
	"pdoffset40ma0=0\0"
	"pdoffset40ma1=0\0"
	"pdoffset40ma2=0\0"
	"pdoffset80ma0=65535\0"
	"pdoffset80ma1=0\0"
	"pdoffset80ma2=0\0"
	"subband5gver=0x5\0"
	"paparambwver=0\0"
	"rx5ggainwar=0\0"
	"pa5gbw4080a0=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x14a5\0"
	"pa5gbw40a0=0x0,0x0,0x0,0x2020,0x3820,0x2020,0x3820,0x0,0x0,0x0,0x0,0x0\0"
	"pa5gbw80a0=0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x0,0x14a5\0"
	"cckbw202gpo=8738\0"
	"cckbw20ul2gpo=8738\0"
	"mcsbw202gpo=3433731650\0"
	"mcsbw402gpo=3433731650\0"
	"dot11agofdmhrbw202gpo=43686\0"
	"ofdmlrbw202gpo=8770\0"
	"mcsbw205glpo=2558944322\0"
	"mcsbw405glpo=2575721538\0"
	"mcsbw805glpo=2844156994\0"
	"mcsbw205gmpo=2558944322\0"
	"mcsbw405gmpo=2558944322\0"
	"mcsbw805gmpo=2844156994\0"
	"mcsbw205ghpo=2288411714\0"
	"mcsbw405ghpo=2288411714\0"
	"mcsbw805ghpo=2826331202\0"
	"mcslr5glpo=0\0"
	"mcslr5gmpo=0\0"
	"mcslr5ghpo=0\0"
	"sb20in40hrpo=0\0"
	"sb20in80and160hr5glpo=0\0"
	"sb40and80hr5glpo=0\0"
	"sb20in80and160hr5gmpo=0\0"
	"sb40and80hr5gmpo=0\0"
	"sb20in80and160hr5ghpo=0\0"
	"sb40and80hr5ghpo=0\0"
	"sb20in40lrpo=0\0"
	"sb20in80and160lr5glpo=0\0"
	"sb40and80lr5glpo=0\0"
	"sb20in80and160lr5gmpo=0\0"
	"sb40and80lr5gmpo=0\0"
	"sb20in80and160lr5ghpo=0\0"
	"sb40and80lr5ghpo=0\0"
	"dot11agduphrpo=14\0"
	"dot11agduplrpo=0\0"
	"sar2g=18\0"
	"sar5g=15\0"
	"noiselvl2ga0=31\0"
	"noiselvl2ga1=31\0"
	"noiselvl2ga2=31\0"
	"noiselvl5ga0=31,31,31,31\0"
	"noiselvl5ga1=31,31,31,31\0"
	"noiselvl5ga2=31,31,31,31\0"
	"eu_edthresh2g=255\0"
	"eu_edthresh5g=255\0"
	"rxgainerr2ga0=8\0"
	"rxgainerr2ga1=0\0"
	"rxgainerr2ga2=4\0"
	"rxgainerr5ga0=4,8,6,10\0"
	"rxgainerr5ga1=0,30,30,26\0"
	"rxgainerr5ga2=2,0,2,30\0"
	"rpcal2g=0\0"
	"rpcal5gb0=0\0"
	"rpcal5gb1=0\0"
	"rpcal5gb2=0\0"
	"rpcal5gb3=0\0"
	"txidxcap2g=0\0"
	"txidxcap5g=0\0"
	"pdoffsetcckma0=0\0"
	"pdoffsetcckma1=0\0"
	"pdoffsetcckma2=0\0"
	"boardflags4=0x12230008\0"
	"pdoffsetcck=165\0"
	"pdoffset20in40m5gb0=27482\0"
	"pdoffset20in40m5gb1=27482\0"
	"pdoffset20in40m5gb2=27482\0"
	"pdoffset20in40m5gb3=27482\0"
	"pdoffset20in40m5gb4=27482\0"
	"pdoffset40in80m5gb0=0\0"
	"pdoffset40in80m5gb1=0\0"
	"pdoffset40in80m5gb2=0\0"
	"pdoffset40in80m5gb3=0\0"
	"pdoffset40in80m5gb4=0\0"
	"pdoffset20in80m5gb0=27482\0"
	"pdoffset20in80m5gb1=27482\0"
	"pdoffset20in80m5gb2=27482\0"
	"pdoffset20in80m5gb3=27482\0"
	"pdoffset20in80m5gb4=29530\0"
	"mcsbw205gx1po=2288411714\0"
	"mcsbw405gx1po=2288411714\0"
	"mcsbw805gx1po=2825282626\0"
	"mcsbw205gx2po=2825282626\0"
	"mcsbw405gx2po=2825282626\0"
	"mcsbw805gx2po=2825282626\0"
	"sb20in80and160hr5gx1po=0\0"
	"sb20in80and160lr5gx1po=0\0"
	"sb40and80hr5gx1po=0\0"
	"sb20in80and160hr5gx2po=0\0"
	"sb20in80and160lr5gx2po=0\0"
	"sb40and80hr5gx2po=0\0"
	"rxgains5gmelnagaina0=0\0"
	"rxgains5gmelnagaina1=0\0"
	"rxgains5gmelnagaina2=0\0"
	"rxgains5gmtrisoa0=0\0"
	"rxgains5gmtrisoa1=0\0"
	"rxgains5gmtrisoa2=0\0"
	"rxgains5gmtrelnabypa0=0\0"
	"rxgains5gmtrelnabypa1=0\0"
	"rxgains5gmtrelnabypa2=0\0"
	"rxgains5ghelnagaina0=7\0"
	"rxgains5ghelnagaina1=7\0"
	"rxgains5ghelnagaina2=7\0"
	"rxgains5ghtrisoa0=15\0"
	"rxgains5ghtrisoa1=15\0"
	"rxgains5ghtrisoa2=15\0"
	"rxgains5ghtrelnabypa0=1\0"
	"rxgains5ghtrelnabypa1=1\0"
	"rxgains5ghtrelnabypa2=1\0"
	"gpdn=0x0\0"
	"rpcal2gcore3=0\0"
	"rpcal5gb0core3=0\0"
	"rpcal5gb1core3=0\0"
	"rpcal5gb2core3=0\0"
	"rpcal5gb3core3=0\0"
	"sw_txchain_mask=15\0"
	"sw_rxchain_mask=15\0"
	"agbg3=0\0"
	"aga3=0\0"
	"noiselvl2ga3=31\0"
	"noiselvl5ga3=31,31,31,31\0"
	"rxgainerr2ga3=28\0"
	"rxgainerr5ga3=28,26,0,26\0"
	"rxgains5gmelnagaina3=0\0"
	"rxgains5gmtrisoa3=0\0"
	"rxgains5gmtrelnabypa3=0\0"
	"rxgains5ghelnagaina3=7\0"
	"rxgains5ghtrisoa3=15\0"
	"rxgains5ghtrelnabypa3=1\0"
	"wb_rxattn=0x0\0"
	"wb_tia_gain_mode=0x0\0"
	"wb_txbuf_offset=0x0\0"
	"peak_psd_limit_6G2G=0x0\0"
	"peak_psd_limit_5G0=0x0\0"
	"peak_psd_limit_5G1=0x0\0"
	"peak_psd_limit_5G2=0x0\0"
	"pdoffset20in40m5gb5=65535\0"
	"pdoffset20in40m5gb6=65535\0"
	"pdoffset20in80m5gb5=65535\0"
	"pdoffset20in80m5gb6=65535\0"
	"pdoffset40in80m5gb5=65535\0"
	"pdoffset40in80m5gb6=65535\0"
	"pdoffset20in40m5gcore3_2=65535\0"
	"pdoffset20in80m5gcore3_2=65535\0"
	"pdoffset40in80m5gcore3_2=65535\0"
	"pdoffset20in160m5gc4=65535\0"
	"pdoffset20in160m5gc5=65535\0"
	"pdoffset20in160m5gc6=65535\0"
	"pdoffset20in160m5gcore3_2=65535\0"
	"pdoffset40in160m5gc4=65535\0"
	"pdoffset40in160m5gc5=65535\0"
	"pdoffset40in160m5gc6=65535\0"
	"pdoffset40in160m5gcore3_2=65535\0"
	"pdoffset80in160m5gc4=65535\0"
	"pdoffset80in160m5gc5=65535\0"
	"pdoffset80in160m5gc6=65535\0"
	"pdoffset80in160m5gcore3_2=65535\0"
	"maxp5gb5a0=255\0"
	"maxp5gb6a0=255\0"
	"maxp5gb5a1=255\0"
	"maxp5gb6a1=255\0"
	"maxp5gb5a2=255\0"
	"maxp5gb6a2=255\0"
	"maxp5gb5a3=255\0"
	"maxp5gb6a3=255\0"
	"rxgains6gband0elnagaina0=7\0"
	"rxgains6gband0elnagaina1=7\0"
	"rxgains6gband0elnagaina2=7\0"
	"rxgains6gband0elnagaina3=7\0"
	"rxgains6gband0trisoa0=15\0"
	"rxgains6gband0trisoa1=15\0"
	"rxgains6gband0trisoa2=15\0"
	"rxgains6gband0trisoa3=15\0"
	"rxgains6gband0trelnabypa0=1\0"
	"rxgains6gband0trelnabypa1=1\0"
	"rxgains6gband0trelnabypa2=1\0"
	"rxgains6gband0trelnabypa3=1\0"
	"rxgains6gband1elnagaina0=7\0"
	"rxgains6gband1elnagaina1=7\0"
	"rxgains6gband1elnagaina2=7\0"
	"rxgains6gband1elnagaina3=7\0"
	"rxgains6gband1trisoa0=15\0"
	"rxgains6gband1trisoa1=15\0"
	"rxgains6gband1trisoa2=15\0"
	"rxgains6gband1trisoa3=15\0"
	"rxgains6gband1trelnabypa0=1\0"
	"rxgains6gband1trelnabypa1=1\0"
	"rxgains6gband1trelnabypa2=1\0"
	"rxgains6gband1trelnabypa3=1\0"
	"rxgains6gband2elnagaina0=7\0"
	"rxgains6gband2elnagaina1=7\0"
	"rxgains6gband2elnagaina2=7\0"
	"rxgains6gband2elnagaina3=7\0"
	"rxgains6gband2trisoa0=15\0"
	"rxgains6gband2trisoa1=15\0"
	"rxgains6gband2trisoa2=15\0"
	"rxgains6gband2trisoa3=15\0"
	"rxgains6gband2trelnabypa0=1\0"
	"rxgains6gband2trelnabypa1=1\0"
	"rxgains6gband2trelnabypa2=1\0"
	"rxgains6gband2trelnabypa3=1\0"
	"rxgains6gband3elnagaina0=7\0"
	"rxgains6gband3elnagaina1=7\0"
	"rxgains6gband3elnagaina2=7\0"
	"rxgains6gband3elnagaina3=7\0"
	"rxgains6gband3trisoa0=15\0"
	"rxgains6gband3trisoa1=15\0"
	"rxgains6gband3trisoa2=15\0"
	"rxgains6gband3trisoa3=15\0"
	"rxgains6gband3trelnabypa0=1\0"
	"rxgains6gband3trelnabypa1=1\0"
	"rxgains6gband3trelnabypa2=1\0"
	"rxgains6gband3trelnabypa3=1\0"
	"rxgains6gband4elnagaina0=7\0"
	"rxgains6gband4elnagaina1=7\0"
	"rxgains6gband4elnagaina2=7\0"
	"rxgains6gband4elnagaina3=7\0"
	"rxgains6gband4trisoa0=15\0"
	"rxgains6gband4trisoa1=15\0"
	"rxgains6gband4trisoa2=15\0"
	"rxgains6gband4trisoa3=15\0"
	"rxgains6gband4trelnabypa0=1\0"
	"rxgains6gband4trelnabypa1=1\0"
	"rxgains6gband4trelnabypa2=1\0"
	"rxgains6gband4trelnabypa3=1\0"
	"rxgains6gband5elnagaina0=7\0"
	"rxgains6gband5elnagaina1=7\0"
	"rxgains6gband5elnagaina2=7\0"
	"rxgains6gband5elnagaina3=7\0"
	"rxgains6gband5trisoa0=15\0"
	"rxgains6gband5trisoa1=15\0"
	"rxgains6gband5trisoa2=15\0"
	"rxgains6gband5trisoa3=15\0"
	"rxgains6gband5trelnabypa0=1\0"
	"rxgains6gband5trelnabypa1=1\0"
	"rxgains6gband5trelnabypa2=1\0"
	"rxgains6gband5trelnabypa3=1\0"
	"rxgains6gband6elnagaina0=7\0"
	"rxgains6gband6elnagaina1=7\0"
	"rxgains6gband6elnagaina2=7\0"
	"rxgains6gband6elnagaina3=7\0"
	"rxgains6gband6trisoa0=15\0"
	"rxgains6gband6trisoa1=15\0"
	"rxgains6gband6trisoa2=15\0"
	"rxgains6gband6trisoa3=15\0"
	"rxgains6gband6trelnabypa0=1\0"
	"rxgains6gband6trelnabypa1=1\0"
	"rxgains6gband6trelnabypa2=1\0"
	"rxgains6gband6trelnabypa3=1\0"
	"rxgainerr6ga0=63,63,63,63,63,63,63\0"
	"rxgainerr6ga1=31,31,31,31,31,31,31\0"
	"rxgainerr6ga2=31,31,31,31,31,31,31\0"
	"rxgainerr6ga3=31,31,31,31,31,31,31\0"
	"pdoffset20in40m5gcore3=27482\0"
	"pdoffset20in40m5gcore3_1=858\0"
	"pdoffset20in80m5gcore3=27485\0"
	"pdoffset20in80m5gcore3_1=922\0"
	"pdoffset40in80m5gcore3=0\0"
	"pdoffset40in80m5gcore3_1=0\0"
	"pdoffset20in40m2g=29596\0"
	"pdoffset20in40m2gcore3=28\0"
	"pdoffsetcck20m=5285\0"
	"pdoffsetcckch14=0\0"
	"mcs1024qam2gpo=65278\0"
	"mcs1024qam5glpo=4006399180\0"
	"mcs1024qam5gmpo=4006399180\0"
	"mcs1024qam5ghpo=13421772\0"
	"mcs1024qam5gx1po=13421772\0"
	"mcs1024qam5gx2po=0\0"
	"mcsbw1605glpo=3397936742\0"
	"mcsbw1605gmpo=3397936196\0"
	"mcsbw1605ghpo=3397936196\0"
	"mcsbw1605gx1po=3397936196\0"
	"mcsbw1605gx2po=3433718852\0"
	"mcs8poexp=0\0"
	"mcs9poexp=0\0"
	"mcs10poexp=941629472\0"
	"mcs11poexp=941629472\0"
	"cckbw202gpodelta=0\0"
	"sb20in40hrlrpox=0\0"
	"mcslr5gx1po=0\0"
	"mcslr5gx2po=0\0"
	"mcslr5gx3po=65535\0"
	"mcslr5gx4po=65535\0"
	"mcsbw205gx3po=4294967295\0"
	"mcsbw405gx3po=4294967295\0"
	"mcsbw805gx3po=4294967295\0"
	"mcsbw205gx4po=4294967295\0"
	"mcsbw405gx4po=4294967295\0"
	"mcsbw805gx4po=4294967295\0"
	"sb20in80and160hr5gx3po=65535\0"
	"sb40and80hr5gx3po=65535\0"
	"sb20in80and160lr5gx3po=65535\0"
	"sb20in80and160hr5gx4po=65535\0"
	"sb40and80hr5gx4po=65535\0"
	"sb20in80and160lr5gx4po=65535\0"
	"mcsbw1605gx3po=0\0"
	"mcsbw1605gx4po=0\0"
	"mcs1024qam5gx3po=4294967295\0"
	"mcs1024qam5gx4po=4294967295\0"
	"sb40and80lr5gx1po=0\0"
	"sb40and80lr5gx2po=0\0"
	"sb40and80lr5gx3po=65535\0"
	"sb40and80lr5gx4po=65535\0"
	"swctrlmap4_cfg=1793\0"
	"swctrlmap4_TX2g_fem3to0=26214\0"
	"swctrlmap4_RX2g_fem3to0=4369\0"
	"swctrlmap4_RXmid2g_fem3to0=17476\0"
	"swctrlmap4_RXByp2g_fem3to0=13107\0"
	"swctrlmap4_misc2g_fem3to0=0\0"
	"swctrlmap4_TX5g_fem3to0=26214\0"
	"swctrlmap4_RX5g_fem3to0=4369\0"
	"swctrlmap4_RXmid5g_fem3to0=17476\0"
	"swctrlmap4_RXByp5g_fem3to0=13107\0"
	"swctrlmap4_misc5g_fem3to0=0\0"
	"swctrlmap4_TX2g_fem7to4=0\0"
	"swctrlmap4_RX2g_fem7to4=0\0"
	"swctrlmap4_RXByp2g_fem7to4=0\0"
	"swctrlmap4_misc2g_fem7to4=0\0"
	"swctrlmap4_TX5g_fem7to4=0\0"
	"swctrlmap4_RX5g_fem7to4=0\0"
	"swctrlmap4_RXByp5g_fem7to4=0\0"
	"swctrlmap4_misc5g_fem7to4=0\0"
	"rxmid2g_elnagain=13107\0"
	"rxmid5g_elnagain=13107\0"
	"papd_swctrl=65535\0"
	"papd_swctrl_5g6g=65535\0"
	"papd_swctrlmap_fem2g=65535\0"
	"papd_swctrlmap_fem5g=65535\0"
	"papd_swctrlmap_fem6g=65535\0"
	"papd_swctrlmap_femlp2g=65535\0"
	"papd_swctrlmap_femlp5g=65535\0"
	"papd_swctrlmap_femlp6g=65535\0"
	"pdoffset20in160m5gc0=31710\0"
	"pdoffset20in160m5gc1=31710\0"
	"pdoffset20in160m5gc2=29628\0"
	"pdoffset20in160m5gc3=29628\0"
	"pdoffset20in160m5gcore3=924\0"
	"pdoffset20in160m5gcore3_1=924\0"
	"pdoffset40in160m5gc0=4294\0"
	"pdoffset40in160m5gc1=4294\0"
	"pdoffset40in160m5gc2=2178\0"
	"pdoffset40in160m5gc3=2178\0"
	"pdoffset40in160m5gcore3=98\0"
	"pdoffset40in160m5gcore3_1=0\0"
	"pdoffset80in160m5gc0=30750\0"
	"pdoffset80in160m5gc1=30750\0"
	"pdoffset80in160m5gc2=30750\0"
	"pdoffset80in160m5gc3=30750\0"
	"pdoffset80in160m5gcore3=924\0"
	"pdoffset80in160m5gcore3_1=924\0"
	"low_adc_rate_en=1\0"
	"ppr_backoff_2g=3\0"
	"ppr_backoff_5g=3\0"
	"dssf_dis_ch138=1\0"
	"olpc_2g_th=10\0"
	"olpc_5g_th=10\0"
	"coex_gpioctrl_0=65535\0"
	"coex_gpioctrl_1=65535\0"
	"coex_gpioctrl_2=65535\0"
	"coex_gpioctrl_3=65535\0"
	"ru106ppr_2g_0=38741\0"
	"ru106ppr_2g_1=15788\0"
	"ru106ppr_2g_2=17968\0"
	"ru242ppr_2g_0=38485\0"
	"ru242ppr_2g_1=15787\0"
	"ru242ppr_2g_2=16912\0"
	"ru106ppr_5g_0=38741\0"
	"ru106ppr_5g_1=15788\0"
	"ru106ppr_5g_2=17968\0"
	"ru242ppr_5g_0=38485\0"
	"ru242ppr_5g_1=15787\0"
	"ru242ppr_5g_2=16912\0"
	"ru484ppr_5g_0=38741\0"
	"ru484ppr_5g_1=15788\0"
	"ru484ppr_5g_2=17968\0"
	"ru996ppr_5g_0=38485\0"
	"ru996ppr_5g_1=15787\0"
	"ru996ppr_5g_2=16912\0"
	"txs_shaper_en_2g=1\0"
	"txs_shaper_en_5g=1\0"
	"txs_shaper_en_6g=1\0"
	"txs_shaper_bypass=0\0"
	"txs_chan_rate_en=103\0"
	"txs_shaper_dis_2g_nonbndg=1\0"
	"txs_shaper_dis_5g_nonbndg=1\0"
	"txs_shaper_en_unii3=1\0"
	"txs_shaper_en_unii4=1\0"
	"subband_ed_adj=65535\0"
	"avsflags=0xffff\0"
	"hwrssioffset_cmn_2g_0=15\0"
	"hwrssioffset_trt_2g_0=15\0"
	"hwrssioffset_cmn_2g_1=15\0"
	"hwrssioffset_trt_2g_1=15\0"
	"hwrssioffset_cmn_2g_2=15\0"
	"hwrssioffset_trt_2g_2=15\0"
	"hwrssioffset_cmn_2g_3=15\0"
	"hwrssioffset_trt_2g_3=15\0"
	"hwrssioffset_cmn_5g_6g_0=15,15,15,15,15,15,15\0"
	"hwrssioffset_cmn_5g_6g_1=15,15,15,15,15,15,15\0"
	"hwrssioffset_cmn_5g_6g_2=15,15,15,15,15,15,15\0"
	"hwrssioffset_cmn_5g_6g_3=15,15,15,15,15,15,15\0"
	"hwrssioffset_trt_5g_6g_0=15,15,15,15,15,15,15\0"
	"hwrssioffset_trt_5g_6g_1=15,15,15,15,15,15,15\0"
	"hwrssioffset_trt_5g_6g_2=15,15,15,15,15,15,15\0"
	"hwrssioffset_trt_5g_6g_3=15,15,15,15,15,15,15\0"
	"maxp2ga0=108\0"
	"maxp5gb4a0=100\0"
	"pa2ga0=0x1d2c,0xeaad,0xf1bd,0xc21\0"
	"pa2g40a0=0x1c68,0xfca6,0xe855,0x0\0"
	"maxp5gb0a0=100\0"
	"maxp5gb1a0=100\0"
	"maxp5gb2a0=100\0"
	"maxp5gb3a0=100\0"
	"pa5ga0=0x22ab,0xbf39,0x0,0x0,0x22fd,0xbef1,0x0,0x0,0x227d,0xc18e,0x0,0x0,0x223f,0xc1b2,"
	"0xffff,0x6b,0x21cd,0xc260,0x0,0x0\0"
	"pa5g40a0=0x22e6,0xc820,0xfb1c,0x844,0x2346,0xc5aa,0xfbd2,0x0,0x227c,0xcc82,0xf9c4,0x0,"
	"0x225d,0xcba8,0xfa6e,0x0,0x2207,0xc966,0xfbb7,0x0\0"
	"pa5g80a0=0x2344,0xbf25,0x0,0xac6,0x23c0,0xbdc7,0x0,0x0,0x234e,0xc0e6,0xffff,0x9b0,0x2310,"
	"0xc16a,0x0,0x835,0x22b3,0xc13a,0x0,0x0\0"
	"rxgains2gelnagaina0=4\0"
	"rxgains2gtrisoa0=7\0"
	"rxgains2gtrelnabypa0=1\0"
	"rxgains5gelnagaina0=4\0"
	"rxgains5gtrisoa0=7\0"
	"rxgains5gtrelnabypa0=1\0"
	"pa2g20ccka0=0x1dc8,0xfb13,0xe8fe,0x0\0"
	"pa5g160a0=0x234a,0xc071,0x0,0x1935,0x22db,0xcce7,0xfb55,0x1fab,0x2348,0xc360,0x0,0x210a,"
	"0x227f,0xc360,0x0,0x210a\0"
	"pa5gexta0=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext40a0=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext80a0=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext160a0=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,"
	"0xffff,0xffff\0"
	"maxp2ga1=108\0"
	"maxp5gb4a1=100\0"
	"pa2ga1=0x1d0a,0xec65,0xf0ac,0xcf6\0"
	"pa2g40a1=0x1d5f,0xf2ec,0xeceb,0xe04\0"
	"maxp5gb0a1=100\0"
	"maxp5gb1a1=100\0"
	"maxp5gb2a1=100\0"
	"maxp5gb3a1=100\0"
	"pa5ga1=0x223b,0xbf49,0x0,0x0,0x227c,0xbf2f,0x0,0x0,0x2291,0xbf6b,0x0,0x0,0x2280,0xc03f,"
	"0x0,0x0,0x2210,0xc099,0x0,0x0\0"
	"pa5g40a1=0x22f9,0xc456,0xfd0a,0xee3,0x23ad,0xc44e,0xfbfe,0x0,0x22d0,0xca54,0xfa2e,0x0,"
	"0x22d3,0xc810,0xfb61,0x0,0x229d,0xc6d6,0xfc41,0x0\0"
	"pa5g80a1=0x23ae,0xbd6c,0x0,0x0,0x23e3,0xbd94,0x0,0x0,0x23c9,0xbe39,0x0,0x0,0x2323,0xbf97,"
	"0x0,0x8bd,0x2363,0xbf4e,0x0,0x0\0"
	"rxgains2gelnagaina1=4\0"
	"rxgains2gtrisoa1=7\0"
	"rxgains2gtrelnabypa1=1\0"
	"rxgains5gelnagaina1=4\0"
	"rxgains5gtrisoa1=7\0"
	"rxgains5gtrelnabypa1=1\0"
	"pa2g20ccka1=0x1da9,0xfe92,0xe6f5,0x0\0"
	"pa5g160a1=0x2399,0xbf1c,0x0,0xdd0,0x2371,0xc76f,0xfde0,0x242e,0x2388,0xc2d2,0xfe84,0xc30,"
	"0x22f1,0xc2d2,0xfe84,0xc30\0"
	"pa5gexta1=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext40a1=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext80a1=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext160a1=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,"
	"0xffff,0xffff\0"
	"maxp2ga2=108\0"
	"maxp5gb4a2=100\0"
	"pa2ga2=0x1dad,0xead1,0xf17b,0x857\0"
	"pa2g40a2=0x1cb7,0xfd7c,0xe80c,0x0\0"
	"maxp5gb0a2=100\0"
	"maxp5gb1a2=100\0"
	"maxp5gb2a2=100\0"
	"maxp5gb3a2=100\0"
	"pa5ga2=0x229b,0xbefd,0x0,0x0,0x22db,0xbe81,0x0,0x0,0x22b5,0xbefc,0x0,0x0,0x225d,0xbf9d,"
	"0x0,0x0,0x21da,0xc0cc,0x0,0x0\0"
	"pa5g40a2=0x239b,0xc268,0xfdc2,0x1188,0x23b5,0xc2db,0xfd50,0xa39,0x231d,0xc663,0xfba9,0x0,"
	"0x23ad,0xc180,0xfe86,0x953,0x239b,0xc026,0xffd5,0x12b3\0"
	"pa5g80a2=0x2418,0xbcea,0x0,0x0,0x2412,0xbcd4,0x0,0x0,0x23f2,0xbd94,0x0,0x0,0x2380,0xbe25,"
	"0x0,0x0,0x2332,0xbec5,0x0,0x0\0"
	"rxgains2gelnagaina2=4\0"
	"rxgains2gtrisoa2=7\0"
	"rxgains2gtrelnabypa2=1\0"
	"rxgains5gelnagaina2=4\0"
	"rxgains5gtrisoa2=7\0"
	"rxgains5gtrelnabypa2=1\0"
	"pa2g20ccka2=0x1dc3,0xf7f7,0xea7e,0x0\0"
	"pa5g160a2=0x23ef,0xbed7,0x0,0x11f6,0x220a,0xcbf5,0xfcc9,0x246c,0x237f,0xc036,0xfffe,"
	"0x1770,0x231c,0xc036,0xfffe,0x1770\0"
	"pa5gexta2=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext40a2=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext80a2=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext160a2=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,"
	"0xffff,0xffff\0"
	"maxp2ga3=108\0"
	"maxp5gb4a3=100\0"
	"pa2ga3=0x1e6b,0xe643,0xf401,0xeae\0"
	"pa2g40a3=0x1e99,0xf084,0xee82,0xb88\0"
	"maxp5gb0a3=100\0"
	"maxp5gb1a3=100\0"
	"maxp5gb2a3=100\0"
	"maxp5gb3a3=100\0"
	"pa5ga3=0x2322,0xbf46,0x0,0x0,0x2364,0xbeef,0x0,0x0,0x2369,0xbf5d,0x0,0x0,0x229b,0xc0d7,"
	"0xfffe,0x0,0x2230,0xc1d0,0x0,0x0\0"
	"pa5g40a3=0x22b0,0xcbc1,0xf92b,0x4a7,0x241e,0xc707,0xfaed,0x0,0x23ee,0xc64d,0xfbc4,0x0,"
	"0x240b,0xc311,0xfded,0xa17,0x23f6,0xbfad,0xffff,0xb91\0"
	"pa5g80a3=0x23f4,0xbeee,0x0,0xdbf,0x248f,0xbcec,0x0,0x0,0x2493,0xbdb6,0x0,0x0,0x242e,"
	"0xbe61,0x0,0x0,0x23c4,0xbf0c,0x0,0x0\0"
	"rxgains2gelnagaina3=4\0"
	"rxgains2gtrisoa3=7\0"
	"rxgains2gtrelnabypa3=1\0"
	"rxgains5gelnagaina3=4\0"
	"rxgains5gtrisoa3=7\0"
	"rxgains5gtrelnabypa3=1\0"
	"pa2g20ccka3=0x1e1f,0xf493,0xebac,0x0\0"
	"pa5g160a3=0x2413,0xc0c4,0x0,0x1f51,0x223e,0xcb79,0xfc72,0x2340,0x2476,0xbfc2,0xff71,"
	"0x3f9,0x23d0,0xbfc2,0xff71,0x3f9\0"
	"pa5gexta3=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext40a3=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext80a3=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff\0"
	"pa5gext160a3=0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,"
	"0xffff,0xffff\0"
	"END\0";

#endif
#endif /* !defined(BCMDONGLEHOST) */

/* It must end with pattern of "END" */

/**
 * @return The length in [bytes] of a string of concatenated name/value nvram pairs.
 */
uint
BCMATTACHFN(srom_vars_len)(char *vars, int vars_len)
{
	uint pos = 0;
	uint len;
	char *s;
	char *emark = "END";
	uint emark_len = strlen(emark) + 1;

#if (defined(CMWIFI) && defined(BCMEXTNVM))
	ASSERT(vars_len < MAXSZ_NVRAM_VARS);
#else
	ASSERT(vars_len < VARS_MAX);
#endif /* (defined(CMWIFI) && defined(BCMEXTNVM)) */

	for (s = vars; s && *s;) {
		if (strcmp(s, emark) == 0)
			break;

		len = strlen(s);
		s += strlen(s) + 1;
		pos += len + 1;
		/* BS_ERROR(("len %d vars[pos] %s\n", pos, s)); */
		if (pos >= (vars_len - emark_len)) {
			return 0;
		}
	}

	return pos + emark_len;	/* include the "END\0" */
}

#if !defined(BCMDONGLEHOST)
/** Initialization of varbuf structure */
void
BCMATTACHFN(varbuf_init)(varbuf_t *b, char *buf, uint size)
{
	b->size = size;
	b->base = b->buf = buf;
}

/** append a null terminated var=value string */
int
BCMATTACHFN(varbuf_append)(varbuf_t *b, const char *fmt, ...)
{
	va_list ap;
	int r;
	size_t len;
	char *s;

	if (b->size < 2)
	  return 0;

	va_start(ap, fmt);
	r = vsnprintf(b->buf, b->size, fmt, ap);
	va_end(ap);

	/* C99 snprintf behavior returns r >= size on overflow,
	 * others return -1 on overflow.
	 * All return -1 on format error.
	 * We need to leave room for 2 null terminations, one for the current var
	 * string, and one for final null of the var table. So check that the
	 * strlen written, r, leaves room for 2 chars.
	 */
	if ((r == -1) || (r > (int)(b->size - 2))) {
		b->size = 0;
		return 0;
	}

	/* Remove any earlier occurrence of the same variable */
	if ((s = strchr(b->buf, '=')) != NULL) {
		len = (size_t)(s - b->buf);
		for (s = b->base; s < b->buf;) {
			if ((bcmp(s, b->buf, len) == 0) && s[len] == '=') {
				len = strlen(s) + 1;
				memmove(s, (s + len), ((b->buf + r + 1) - (s + len)));
				b->buf -= len;
				b->size += (unsigned int)len;
				break;
			}

			while (*s++)
				;
		}
	}

	/* skip over this string's null termination */
	r++;
	b->size -= r;
	b->buf += r;

	return r;
}

/**
 * Initialize local vars from the right source for this platform. Called from siutils.c.
 *
 * @param[out] vars pointer to a to-be created pointer area for nvram variable name/value pairs.
 *             Some callers of this function set 'vars' to NULL, in that case this function will
 *             prematurely return.
 *
 * @return    0 on success, nonzero on error.
 *
 * Prerequisites:
 * - The CC core has been selected
 */
int
BCMATTACHFN(srom_var_init)(si_t *sih, enum bustype_e bustype, void *curmap, osl_t *osh,
	char **vars, uint *count)
{
#ifdef BCMBUSTYPE
	ASSERT(bustype == BUSTYPE(bustype));
#endif
	BCM_REFERENCE(osh);

	if (vars == NULL || count == NULL)
		return (0);

	*vars = NULL;
	*count = 0;

	switch (BUSTYPE(bustype)) {
	case SI_BUS:
#if defined(DSLCPE) && defined(DSLCPE_WOMBO)
		ASSERT(curmap != NULL);
		return initvars_srom_pci(sih, curmap, vars, count);
#endif /* defined(DSLCPE) && defined(DSLCPE_WOMBO) */
	/* deliberate fall through */
	case JTAG_BUS:
#ifdef BCMPCIEDEV
		if (BCMPCIEDEV_ENAB()) {
			int ret = BCME_NOTFOUND;

#ifdef BCMPCIEDEV_SROM_FORMAT
			ret = initvars_srom_pci(sih, curmap, vars, count);
#endif
			if (ret != BCME_OK) {
				/* Nothing readable on this device: fall back to the built-in
				 * defaults rather than failing si_doattach().
				 */
				*vars = NULL;
				*count = 0;
			}

			return BCME_OK;
		} else
#endif /* BCMPCIEDEV */
		{
#if defined(ATE_BUILD) || defined(BCMPCIEDEV) || defined(RTE_TEST)
			/* ATE does not need the srom; a PCIe full dongle gets its nvram from
			 * the host instead. Nothing to read here either way.
			 */
			return BCME_OK;
#else /* !BCMPCIEDEV */
			return initvars_si(sih, vars, count);
#endif /* PCIEDEV */
		}
	case PCI_BUS: {
		ASSERT(curmap != NULL);
		if (curmap == NULL)
			return (-1);

		return initvars_srom_pci(sih, curmap, vars, count);
	}

	default:
#ifdef ATE_BUILD
		/* Skip the process of srom for ATE since it is not needed */
		return 0;
#endif /* ATE_BUILD */
		ASSERT(0);
	}

	return (-1);
}
#endif /* !defined(BCMDONGLEHOST) */

/** support only 16-bit word read from srom */
int
srom_read(si_t *sih, enum bustype_e bustype, void *curmap, osl_t *osh,
          uint byteoff, uint nbytes, uint16 *buf, bool check_crc)
{
	uint off, nw;

#ifdef BCMBUSTYPE
	ASSERT(bustype == BUSTYPE(bustype));
#endif

	/* check input - 16-bit access only */
	if (byteoff & 1 || nbytes & 1 || (byteoff + nbytes) > SROM_MAX)
		return 1;

	off = byteoff / 2;
	nw = nbytes / 2;

#ifdef BCMPCIEDEV
	if ((BUSTYPE(bustype) == SI_BUS) &&
	    (BCM6726_CHIP(sih->chip) ||
	     BCM6718_CHIP(sih->chip) ||
	     BCM6719_CHIP(sih->chip))) {
		/* building firmware for chips with a PCIe interface and internal SI bus */
#else
	if (BUSTYPE(bustype) == PCI_BUS) {
#endif /* BCMPCIEDEV */
		if (!curmap)
			return 1;

		if (si_is_sprom_available(sih)) {
			uint16 *shadow;

			shadow = (uint16 *)srom_offset(sih, curmap);
			if (shadow == NULL)
				return 1;

			if (sprom_read_pci(osh, sih, shadow, off, buf, nw, check_crc))
				return 1;
		}
#if !defined(BCMDONGLEHOST) && (defined(BCMNVRAMW) || defined(BCMNVRAMR))
		else {
			if (otp_read_pci(osh, sih, buf, nbytes))
				return 1;
		}
#endif /* !BCMDONGLEHOST && (BCMNVRAMW||BCMNVRAMR) */
	} else if (BUSTYPE(bustype) == SI_BUS) {
		return 1;
	} else {
		return 1;
	}

	return 0;
} /* srom_read */

#if defined(WLTEST) || defined(DHD_SPROM) || defined(BCMDBG)
/** support only 16-bit word write into srom */
int
srom_write(si_t *sih, enum bustype_e bustype, void *curmap, osl_t *osh,
           uint byteoff, uint nbytes, uint16 *buf)
{
	uint i, nw, crc_range;
	uint16 *old, *new;
	uint8 crc;
	int rc = 1;

#ifdef BCMBUSTYPE
	ASSERT(bustype == BUSTYPE(bustype));
#endif
	ASSERT(sih->sprom_bus != SPROM_BUS_NO_SPROM);

	/* freed in same function */
	old = MALLOC_NOPERSIST(osh, SROM_MAXW * sizeof(uint16));
	new = MALLOC_NOPERSIST(osh, SROM_MAXW * sizeof(uint16));

	if (old == NULL || new == NULL)
		goto done;

	/* check input - 16-bit access only. use byteoff 0x55aa to indicate
	 * srclear
	 */
	if ((byteoff != 0x55aa) && ((byteoff & 1) || (nbytes & 1)))
		goto done;

	if ((byteoff != 0x55aa) && ((byteoff + nbytes) > SROM_MAX))
		goto done;
	else {
		crc_range = srom_size(sih, osh);
	}

	nw = crc_range / 2;
	/* read first small number words from srom, then adjust the length, read all */
	if (srom_read(sih, bustype, curmap, osh, 0, crc_range, old, FALSE))
		goto done;

	BS_ERROR(("%s: old[SROM4_SIGN] 0x%x, old[SROM8_SIGN] 0x%x\n",
	          __FUNCTION__, old[SROM4_SIGN], old[SROM8_SIGN]));
	/* Deal with blank srom */
	if (old[0] == 0xffff) {
		/* Do nothing to blank srom when it's srclear */
		if (byteoff == 0x55aa) {
			rc = 0;
			goto done;
		}

		/* see if the input buffer is valid SROM image or not */
		if (buf[SROM11_SIGN] == SROM11_SIGNATURE) {
			BS_ERROR(("%s: buf[SROM11_SIGN] 0x%x\n",
				__FUNCTION__, buf[SROM11_SIGN]));

			/* block invalid buffer size */
			if (nbytes < SROM11_WORDS * 2) {
				rc = BCME_BUFTOOSHORT;
				goto done;
			} else if (nbytes > SROM11_WORDS * 2) {
				rc = BCME_BUFTOOLONG;
				goto done;
			}

			nw = SROM11_WORDS;

		} else if (buf[SROM12_SIGN] == SROM12_SIGNATURE) {
			BS_ERROR(("%s: buf[SROM12_SIGN] 0x%x\n",
				__FUNCTION__, buf[SROM12_SIGN]));

			/* block invalid buffer size */
			if (nbytes < SROM12_WORDS * 2) {
				rc = BCME_BUFTOOSHORT;
				goto done;
			} else if (nbytes > SROM12_WORDS * 2) {
				rc = BCME_BUFTOOLONG;
				goto done;
			}

			nw = SROM12_WORDS;

		} else if (buf[SROM13_SIGN] == SROM13_SIGNATURE) {
			BS_ERROR(("%s: buf[SROM13_SIGN] 0x%x\n",
				__FUNCTION__, buf[SROM13_SIGN]));

			/* block invalid buffer size */
			if (nbytes < SROM13_WORDS * 2) {
				rc = BCME_BUFTOOSHORT;
				goto done;
			} else if (nbytes > SROM13_WORDS * 2) {
				rc = BCME_BUFTOOLONG;
				goto done;
			}

			nw = SROM13_WORDS;

		} else if (buf[SROM16_SIGN] == SROM16_SIGNATURE) {
			BS_ERROR(("%s: buf[SROM16_SIGN] 0x%x\n",
				__FUNCTION__, buf[SROM16_SIGN]));

			/* block invalid buffer size */
			if (nbytes < SROM16_WORDS * 2) {
				rc = BCME_BUFTOOSHORT;
				goto done;
			} else if (nbytes > SROM16_WORDS * 2) {
				rc = BCME_BUFTOOLONG;
				goto done;
			}

			nw = SROM16_WORDS;

		} else if (buf[SROM17_SIGN] == SROM17_SIGNATURE) {
			BS_ERROR(("%s: buf[SROM17_SIGN] 0x%x\n",
				__FUNCTION__, buf[SROM17_SIGN]));

			/* block invalid buffer size */
			if (nbytes < SROM17_WORDS * 2) {
				rc = BCME_BUFTOOSHORT;
				goto done;
			} else if (nbytes > SROM17_WORDS * 2) {
				rc = BCME_BUFTOOLONG;
				goto done;
			}

			nw = SROM17_WORDS;

		} else if (buf[SROM18_SIGN] == SROM18_SIGNATURE) {
			BS_ERROR(("%s: buf[SROM18_SIGN] 0x%x\n",
				__FUNCTION__, buf[SROM18_SIGN]));

			/* nbytes can be < SROM18 bytes since host limits transfer chunk size
			 * to 1518 Bytes
			 */
			if (nbytes > SROM18_WORDS * 2) {
				rc = BCME_BUFTOOLONG;
				goto done;
			}

			nw = SROM18_WORDS;
		} else if (buf[SROM19_SIGN] == SROM19_SIGNATURE) {
			BS_ERROR(("%s: buf[SROM19_SIGN] 0x%x\n", __FUNCTION__, buf[SROM19_SIGN]));
			/* nbytes can be < SROM19 bytes since host limits transfer chunk size
			 * to 1518 Bytes
			 */
			if (nbytes > SROM19_WORDS * sizeof(uint16)) {
				rc = BCME_BUFTOOLONG;
				goto done;
			}

			nw = SROM19_WORDS;
		} else if (buf[SROM20_SIGN] == SROM20_SIGNATURE) {
			BS_ERROR(("%s: buf[SROM20_SIGN] 0x%x\n", __FUNCTION__, buf[SROM20_SIGN]));
			/* nbytes can be < SROM20 bytes since host limits transfer chunk size
			 * to 1518 Bytes
			 */
			if (nbytes > SROM20_WORDS * sizeof(uint16)) {
				rc = BCME_BUFTOOLONG;
				goto done;
			}

			nw = SROM20_WORDS;
		} else if (buf[SROM11_SIGN] == SROM15_SIGNATURE) {
			BS_ERROR(("%s: buf[SROM15_SIGN] 0x%x\n",
				__FUNCTION__, buf[SROM11_SIGN]));
			 /* nbytes can be < SROM15 bytes since host limits transfer chunk size
			 * to 1518 Bytes
			 */
			 if (nbytes > SROM15_WORDS * 2) {
				rc = BCME_BUFTOOLONG;
				goto done;
			}
			nw = SROM15_WORDS;
		} else if ((buf[SROM4_SIGN] == SROM4_SIGNATURE) ||
			(buf[SROM8_SIGN] == SROM4_SIGNATURE)) {
			BS_ERROR(("%s: buf[SROM4_SIGN] 0x%x, buf[SROM8_SIGN] 0x%x\n",
				__FUNCTION__, buf[SROM4_SIGN], buf[SROM8_SIGN]));

			/* block invalid buffer size */
			if (nbytes < SROM4_WORDS * 2) {
				rc = BCME_BUFTOOSHORT;
				goto done;
			} else if (nbytes > SROM4_WORDS * 2) {
				rc = BCME_BUFTOOLONG;
				goto done;
			}

			nw = SROM4_WORDS;
		} else if (nbytes == SROM_WORDS * 2){ /* the other possible SROM format */
			BS_ERROR(("%s: Not SROM4 or SROM8.\n", __FUNCTION__));

			nw = SROM_WORDS;
		} else {
			BS_ERROR(("%s: Invalid input file signature\n", __FUNCTION__));
			rc = BCME_BADARG;
			goto done;
		}
		crc_range = nw * 2;
		if (srom_read(sih, bustype, curmap, osh, 0, crc_range, old, FALSE)) {
			goto done;
		}
	} else if (old[SROM20_SIGN] == SROM20_SIGNATURE) {
		nw = SROM20_WORDS;
		crc_range = nw * sizeof(uint16);
		if (srom_read(sih, bustype, curmap, osh, 0, crc_range, old, FALSE)) {
			goto done;
		}
	} else if (old[SROM19_SIGN] == SROM19_SIGNATURE) {
		nw = SROM19_WORDS;
		crc_range = nw * sizeof(uint16);
		if (srom_read(sih, bustype, curmap, osh, 0, crc_range, old, FALSE)) {
			goto done;
		}
	} else if (old[SROM18_SIGN] == SROM18_SIGNATURE) {
		nw = SROM18_WORDS;
		crc_range = nw * 2;
		if (srom_read(sih, bustype, curmap, osh, 0, crc_range, old, FALSE)) {
			goto done;
		}
	} else if (old[SROM17_SIGN] == SROM17_SIGNATURE) {
		nw = SROM17_WORDS;
		crc_range = nw * 2;
		if (srom_read(sih, bustype, curmap, osh, 0, crc_range, old, FALSE)) {
			goto done;
		}
	} else if (old[SROM16_SIGN] == SROM16_SIGNATURE) {
		nw = SROM16_WORDS;
		crc_range = nw * 2;
		if (srom_read(sih, bustype, curmap, osh, 0, crc_range, old, FALSE)) {
			goto done;
		}
	} else if (old[SROM15_SIGN] == SROM15_SIGNATURE) {
		nw = SROM15_WORDS;
		crc_range = nw * 2;
		if (srom_read(sih, bustype, curmap, osh, 0, crc_range, old, FALSE)) {
			goto done;
		}
	} else if (old[SROM13_SIGN] == SROM13_SIGNATURE) {
		nw = SROM13_WORDS;
		crc_range = nw * 2;
		if (srom_read(sih, bustype, curmap, osh, 0, crc_range, old, FALSE)) {
			goto done;
		}
	} else if (old[SROM12_SIGN] == SROM12_SIGNATURE) {
		nw = SROM12_WORDS;
		crc_range = nw * 2;
		if (srom_read(sih, bustype, curmap, osh, 0, crc_range, old, FALSE)) {
			goto done;
		}
	} else if (old[SROM11_SIGN] == SROM11_SIGNATURE) {
		nw = SROM11_WORDS;
		crc_range = nw * 2;
		if (srom_read(sih, bustype, curmap, osh, 0, crc_range, old, FALSE)) {
			goto done;
		}
	} else if ((old[SROM4_SIGN] == SROM4_SIGNATURE) ||
	           (old[SROM8_SIGN] == SROM4_SIGNATURE)) {
		nw = SROM4_WORDS;
		crc_range = nw * 2;
		if (srom_read(sih, bustype, curmap, osh, 0, crc_range, old, FALSE)) {
			goto done;
		}
	} else {
		/* Assert that we have already read enough for sromrev 2 */
		ASSERT(crc_range >= SROM_WORDS * 2);
		nw = SROM_WORDS;
		crc_range = nw * 2;
	}

	if (byteoff == 0x55aa) {
		/* Erase request */
		crc_range = 0;
		memset((void *)new, 0xff, nw * 2);
	} else {
		/* Copy old contents */
		bcopy((void *)old, (void *)new, nw * 2);
		/* make changes */
		bcopy((void *)buf, (void *)&new[byteoff / 2], nbytes);
	}

	if (crc_range) {
		/* calculate crc */
		htol16_buf(new, crc_range);
		crc = ~hndcrc8((uint8 *)new, crc_range - 1, CRC8_INIT_VALUE);
		ltoh16_buf(new, crc_range);
		new[nw - 1] = (crc << 8) | (new[nw - 1] & 0xff);
	}

#ifdef BCMPCIEDEV
	if ((BUSTYPE(bustype) == SI_BUS) &&
	    (BCM6726_CHIP(sih->chip) ||
	     BCM6718_CHIP(sih->chip) ||
	     BCM6719_CHIP(sih->chip))) {
#else
	if (BUSTYPE(bustype) == PCI_BUS) {
#endif /* BCMPCIEDEV */
		chipcregs_t *ccregs = NULL;

		if (BCM6726_CHIP(sih->chip) ||
		    BCM6711_CHIP(sih->chip) ||
		    BCM6718_CHIP(sih->chip) ||
		    BCM6719_CHIP(sih->chip) ||
		    BCM6712_CHIP(sih->chip)) {
			si_srom_clk_set(sih); /* corrects srom clock frequency */
		}

		/* enable writes to the SPROM */
#if !defined(DSLCPE) && !defined(DSLCPE_WOMBO)
		if (BUSTYPE(sih->bustype) == SI_BUS) {
			ccregs = (chipcregs_t *)(uintptr)SI_ENUM_BASE_PA(sih);
		} else
#endif /* !DSLCPE && !DSLCPE_WOMBO */
		{
			ccregs =
				(chipcregs_t *)((uint8 *)curmap + PCI_16KB0_CCREGS_OFFSET);
		}

		SROM_HW_SPIN_LOCK(sih);

		(void)srom_cc_cmd(sih, osh, ccregs, SPROM_OP_WRLOCK, 0, FALSE);

		bcm_mdelay(WRITE_ENABLE_DELAY);
		/* write srom */
		for (i = 0; i < nw; i++) {
			if (old[i] != new[i]) {
				if ((sih->cccaps & CC_CAP_SROM) == 0) {
					/* No srom support in this chip */
					BS_ERROR(("srom_write, invalid srom, skip\n"));
				} else {
					(void)srom_cc_cmd(sih, osh, ccregs, SPROM_OP_WR, i, new[i]);
				}
				bcm_mdelay(WRITE_WORD_DELAY);
			}
		}

		/* disable writes to the SPROM */
		(void)srom_cc_cmd(sih, osh, ccregs, SPROM_OP_WRLOCK, 0, TRUE);
	} else if (BUSTYPE(bustype) == SI_BUS) {
		goto done;
	} else {
		goto done;
	}

	bcm_mdelay(WRITE_ENABLE_DELAY);
	rc = 0;

done:

	SROM_HW_SPIN_UNLOCK(sih);

	if (old != NULL)
		MFREE(osh, old, SROM_MAXW * sizeof(uint16));
	if (new != NULL)
		MFREE(osh, new, SROM_MAXW * sizeof(uint16));

	return rc;
} /* srom_write */

/** support only 16-bit word write into srom */
int
srom_write_short(si_t *sih, enum bustype_e bustype, void *curmap, osl_t *osh,
                 uint byteoff, uint16 value)
{
	int rc = 1;

#ifdef BCMBUSTYPE
	ASSERT(bustype == BUSTYPE(bustype));
#endif

	if (byteoff & 1)
		goto done;

#ifdef BCMPCIEDEV
	if ((BUSTYPE(bustype) == SI_BUS) &&
	    (BCM6726_CHIP(sih->chip) ||
	     BCM6718_CHIP(sih->chip) ||
	     BCM6719_CHIP(sih->chip))) {
#else
	if (BUSTYPE(bustype) == PCI_BUS) {
#endif /* BCMPCIEDEV */
		void *ccregs = NULL;

		if (BCM6726_CHIP(sih->chip) ||
		    BCM6711_CHIP(sih->chip) ||
		    BCM6718_CHIP(sih->chip) ||
		    BCM6719_CHIP(sih->chip) ||
		    BCM6712_CHIP(sih->chip)) {
			si_srom_clk_set(sih); /* corrects srom clock frequency */
		}

		/* enable writes to the SPROM */
#if !defined(DSLCPE) && !defined(DSLCPE_WOMBO)
		if (BUSTYPE(sih->bustype) == SI_BUS)
			ccregs = (void *)(uintptr)SI_ENUM_BASE_PA(sih);
		else
#endif /* !DSLCPE && !DSLCPE_WOMBO */
			ccregs = (void *)((uint8 *)curmap + PCI_16KB0_CCREGS_OFFSET);

		SROM_HW_SPIN_LOCK(sih);

		(void)srom_cc_cmd(sih, osh, ccregs, SPROM_OP_WRLOCK, 0, FALSE);

		bcm_mdelay(WRITE_ENABLE_DELAY);
		/* write srom */
		if ((sih->cccaps & CC_CAP_SROM) == 0) {
			/* No srom support in this chip */
			BS_ERROR(("srom_write, invalid srom, skip\n"));
		} else {
			(void)srom_cc_cmd(sih, osh, ccregs, SPROM_OP_WR, byteoff / 2, value);
		}

		bcm_mdelay(WRITE_WORD_DELAY);

		/* disable writes to the SPROM */
		(void)srom_cc_cmd(sih, osh, ccregs, SPROM_OP_WRLOCK, 0, TRUE);
	} else if (BUSTYPE(bustype) == SI_BUS) {
		goto done;
	} else {
		goto done;
	}

	bcm_mdelay(WRITE_ENABLE_DELAY);
	rc = 0;

done:

	SROM_HW_SPIN_UNLOCK(sih);

	return rc;
} /* srom_write_short */

#endif

#if !defined(BCMDONGLEHOST)
/* Number of bootloader TCAM patch pairs. Referenced by hndtcam/hndarm/siutils. */
uint8 patch_pair = 0;
#endif /* !defined(BCMDONGLEHOST) */

/**
 * Read/write/unlock uWire SPROM
 */
static uint16
srom_cc_cmd_uwire(si_t *sih, osl_t *osh, chipcregs_t *cc, enum sprom_op_e op,
                  uint wordoff, uint16 data)
{
	uint wait_cnt = 1000;
	uint32 byteoff = 0;
	uint32 sprom_size = 0;				/**< in [bytes] */
	uint32 cmd;

	BCM_REFERENCE(sih);
	byteoff = wordoff * 2;
	switch (op) {
	case SPROM_OP_RD:
		cmd = UWIRE_OP_READ;
		break;
	case SPROM_OP_WR:
		cmd = UWIRE_OP_WRITE;
		break;
	case SPROM_OP_WRLOCK:
		switch (data) {
		case FALSE:
			cmd = UWIRE_OP_WREN;
			break;
		case TRUE:
			cmd = UWIRE_OP_WRDIS;
			break;
		default:
			ASSERT(0);
			return 0xffff;
		}
		break;
	default:
		ASSERT(0);
		return 0xffff;
	}

	sprom_size = ((R_REG(osh, &cc->sromcontrol) & UWIRE_SIZE_MASK) >> UWIRE_SIZE_SHIFT);
	if (sprom_size == UWIRE_SIZE_8192BITS) {
		sprom_size = 8192;
	} else if (sprom_size == UWIRE_SIZE_2048BITS) {
		sprom_size = 2048;
	} else if (sprom_size == UWIRE_SIZE_512BITS) {
		sprom_size = 512;
	} else if (sprom_size == UWIRE_SIZE_128BITS) {
		sprom_size = 128;
	} else {
		ASSERT(0);
		return 0xffff;
	}

	if (byteoff >= sprom_size) {
		return 0xffff;
	}

	if ((cmd == UWIRE_OP_READ) || (cmd == UWIRE_OP_WRITE)) {
		W_REG(osh, &cc->chipcontrol, (byteoff & SROM16K_BANK_SEL_MASK) >>
			SROM16K_BANK_SHFT_MASK);
		W_REG(osh, &cc->sromaddress, (byteoff  & SROM16K_ADDR_SEL_MASK));
		if (cmd == UWIRE_OP_WRITE) {
			W_REG(osh, &cc->sromdata, (uint32)data);
		}
	}

	W_REG(osh, &cc->sromcontrol, UWIRE_START | cmd);

	while (wait_cnt--) {
		if ((R_REG(osh, &cc->sromcontrol) & UWIRE_BUSY) == 0)
			break;
	}

	if (!wait_cnt) {
		BS_ERROR(("%s: Command 0x%x timed out\n", __FUNCTION__, cmd));
		return 0xffff;
	}

	if (cmd == UWIRE_OP_READ) {
		return (uint16)R_REG(osh, &cc->sromdata);
	} else {
		return 0xffff;
	}
} /* srom_cc_cmd_uwire */

/**
 * Read/write/unlock SPI SPROM
 */
static uint16
srom_cc_cmd_spi(si_t *sih, osl_t *osh, chipcregs_t *cc, enum sprom_op_e op,
                  uint wordoff, uint16 data)
{
	uint32 ctrl = 0;
	uint32 cmd;
	uint32 sprom_size = 0;				/**< in [bytes] */
	uint16 byteoff = 0;
	uint wait_cnt = 1000;

	ctrl = R_REG(osh, &cc->sprom_spi_ctrl);
	if (!(ctrl & SPROM_SPICTL_SPROM_PRESENT) ||
	    (ctrl & (SPROM_SPICTL_OTP_SEL | SPROM_SPICTL_START_BUSY))) {
		ASSERT(ctrl & SPROM_SPICTL_SPROM_PRESENT);
		ASSERT((ctrl & SPROM_SPICTL_OTP_SEL) == 0);
		ASSERT((ctrl & SPROM_SPICTL_START_BUSY) == 0);
		BS_ERROR(("%s %x fail\n", __FUNCTION__, ctrl));
		return 0xFFFF;
	}

	switch (op) {
	case SPROM_OP_WRLOCK:
		switch (data) {
		case FALSE:
			cmd = SPROM_SPI_CMD_WREN;
			break;
		case TRUE:
			cmd = SPROM_SPI_CMD_WRDIS;
			break;
		default:
			ASSERT(0);
			return 0xffff;
		}
		break;
	case SPROM_OP_RD:
		cmd = SPROM_SPI_CMD_READ;
		break;
	case SPROM_OP_WR:
		cmd = SPROM_SPI_CMD_WRITE;
		break;
	default:
		ASSERT(0);
		return 0xffff;
	}

	if (cmd == SPROM_SPI_CMD_READ || cmd == SPROM_SPI_CMD_WRITE) {
		switch ((R_REG(osh, &cc->sprom_spi_ctrl) & SPROM_SPICTL_SPROM_SIZE_MASK) >>
		        SPROM_SPICTL_SPROM_SIZE_SHIFT) {
		case SPROM_SPI_SZ_RSVD:
			sprom_size = 4096;
			break;
		case SPROM_SPI_SZ_16KBITS:
			sprom_size = 16384;
			break;
		case SPROM_SPI_SZ_32KBITS:
			sprom_size = 32768;
			break;
		case SPROM_SPI_SZ_64KBITS:
			sprom_size = 65536;
			break;
		default:
			ASSERT(0);
			return 0xFFFF;
		}

		if ((R_REG(osh, &cc->sprom_spi_ctrl) & SPROM_SPICTL_ADDR_SIZE) == 0) {
			sprom_size = MIN(sprom_size, 4096);
		}

		sprom_size /= NBBY; /* from [bits] to [bytes] */
		byteoff = wordoff * sizeof(uint16);
		if (byteoff >= sprom_size) {
			return 0xFFFF;
		}

		W_REG(osh, &cc->sprom_spi_addr, byteoff);
		if (cmd == SPROM_SPI_CMD_WRITE) {
			W_REG(osh, &cc->sprom_spi_data, (uint32)data);
		}
	}

	ctrl &= ~(SPROM_SPICTL_SPI_CMD_MASK | SPROM_SPICTL_SPI_DATASZ_MASK);
	ctrl |= (cmd << SPROM_SPICTL_SPI_CMD_SHIFT);
	ctrl |= (SPROM_SPI_ACCESS_SZ_2B << SPROM_SPICTL_SPI_DATASZ_SHIFT);
	W_REG(osh, &cc->sprom_spi_ctrl, SPROM_SPICTL_START_BUSY | ctrl);
	while (wait_cnt--) {
		if ((R_REG(osh, &cc->sprom_spi_ctrl) & SPROM_SPICTL_START_BUSY) == 0) {
			break;
		}
	}

	if (wait_cnt == 0) {
		BS_ERROR(("%s: Command 0x%x timed out\n", __FUNCTION__, ctrl));
		return 0xFFFF;
	}

	if (cmd == SPROM_SPI_CMD_READ) {
		return (R_REG(osh, &cc->sprom_spi_data) & 0xFFFF);
	}

	return 0xFFFF;
} /* srom_cc_cmd_spi */

/**
 * Read/write/unlock SPI or uWire SPROM
 */
static uint16
srom_cc_cmd(si_t *sih, osl_t *osh, chipcregs_t *cc, enum sprom_op_e op,
            uint wordoff, uint16 data)
{
	switch (sih->sprom_bus) {
	case SPROM_BUS_UWIRE:
		return srom_cc_cmd_uwire(sih, osh, cc, op, wordoff, data);
	case SPROM_BUS_SPI:
		if (op == SPROM_OP_WR) {
			/* Set write enable for each write transaction is necessary */
			srom_cc_cmd_spi(sih, osh, cc, SPROM_OP_WRLOCK, 0, FALSE);
		}
		return srom_cc_cmd_spi(sih, osh, cc, op, wordoff, data);
		break;
	default:
		ASSERT(0);
		break;
	}

	return 0xFFFF;
} /* srom_cc_cmd */

#define CC_SROM_SHADOW_WSIZE	512	/* 0x800 - 0xC00 */

int
sprom_read_pci(osl_t *osh, si_t *sih, uint16 *shadow, uint wordoff, uint16 *buf, uint nwords,
	bool check_crc)
{
	int err = 0;
	uint i;
	void *ccregs = NULL;
	uint32 sprom_size = 0;					/**< in [bytes] */
	uint32 sprom_num_words;					/**< # of 16 bits words */
	chipcregs_t *cc;

	if (BCM6726_CHIP(sih->chip) ||
	    BCM6711_CHIP(sih->chip) ||
	    BCM6718_CHIP(sih->chip) ||
	    BCM6719_CHIP(sih->chip) ||
	    BCM6712_CHIP(sih->chip)) {
		si_srom_clk_set(sih); /* corrects srom clock frequency */
	}

	SROM_HW_SPIN_LOCK(sih);

	ccregs = (void *)((uint8 *)shadow - CC_SROM_OTP);
	cc = (chipcregs_t *)ccregs;
	sprom_size = ((R_REG(osh, &cc->sromcontrol) & UWIRE_SIZE_MASK) >> UWIRE_SIZE_SHIFT);
	if (sprom_size == UWIRE_SIZE_8192BITS)
		sprom_size = 8192;
	else if (sprom_size == UWIRE_SIZE_2048BITS)
		sprom_size = 2048;
	else if (sprom_size == UWIRE_SIZE_512BITS)
		sprom_size = 512;
	else if (sprom_size == UWIRE_SIZE_128BITS)
		sprom_size = 128;
	else {
		ASSERT(0);
		sprom_size = 0;
	}

	sprom_num_words = sprom_size / 2;

	/* read the sprom */
	for (i = 0; i < nwords; i++) {
		if (ISSIM_ENAB(sih)) {
			/* use indirect since direct is too slow on QT */
			/* Also enable indirect access with 4365 for SROMREV13 */
			if ((sih->cccaps & CC_CAP_SROM) == 0) {
				err = 1;
				goto error;
			}

			buf[i] = srom_cc_cmd(sih, osh, ccregs, SPROM_OP_RD, wordoff + i, 0);
		} else {
			if (ISSIM_ENAB(sih)) {
				buf[i] = R_REG(osh, &shadow[wordoff + i]);
			}

			if ((wordoff + i) >= sprom_num_words) {
				buf[i] = 0xffff;
			} else if (((wordoff + i) >= CC_SROM_SHADOW_WSIZE) ||
#ifndef DONGLEBUILD
					/*
					 * In NIC mode, the read needs to be done in indirect mode.
					 * A direct read can take over 60,000 cycles which can cause
					 * the UBUS transaction ID to roll over if there are 256
					 * other requests that come in in the meantime. This hangs
					 * the bus at bootup.
					 */
					TRUE) {
#else
					FALSE) {
#endif
				/* Srom shadow region in chipcommon is only 512 words
				 * use indirect access for Srom beyond 512 words
				 */
				buf[i] = srom_cc_cmd(sih, osh, ccregs, SPROM_OP_RD,
				                     wordoff + i, 0);
			} else {
				buf[i] = R_REG(osh, &shadow[wordoff + i]);
			}
		}

		if (i == SROM13_SIGN) {
			if ((buf[SROM13_SIGN] !=  SROM13_SIGNATURE) && (nwords == SROM13_WORDS)) {
				err = 1;
				goto error;
			}
		}
	}

	/* bypass crc checking for simulation to allow srom hack */
	if (ISSIM_ENAB(sih)) {
		goto error;
	}

	if (check_crc) {
		if (buf[0] == 0xffff) {
			/* The hardware thinks that an srom that starts with 0xffff
			 * is blank, regardless of the rest of the content, so declare
			 * it bad.
			 */
			BS_ERROR(("%s: buf[0] = 0x%x, returning bad-crc\n", __FUNCTION__, buf[0]));
			err = 1;
			goto error;
		}

		/* fixup the endianness so crc8 will pass */
		htol16_buf(buf, nwords * 2);
		if (hndcrc8((uint8 *)buf, nwords * 2, CRC8_INIT_VALUE) != CRC8_GOOD_VALUE) {
			/* DBG only pci always read srom4 first, then srom8/9 */
			/* BS_ERROR(("%s: bad crc\n", __FUNCTION__)); */
			err = 1;
		}

		/* now correct the endianness of the byte array */
		ltoh16_buf(buf, nwords * 2);
	}

error:

	SROM_HW_SPIN_UNLOCK(sih);

	return err;
} /* sprom_read_pci */

#if !defined(BCMDONGLEHOST)
#if defined(BCMNVRAMW) || defined(BCMNVRAMR)
static int
BCMSROMATTACHFN(otp_read_pci)(osl_t *osh, si_t *sih, uint16 *buf, uint bufsz)
{
	uint8 *otp;
	uint sz = OTP_SZ_MAX / 2; /* size in words */
	int err = 0;

	if (bufsz > OTP_SZ_MAX) {
		return BCME_ERROR;
	}

	/* freed in same function */
	if ((otp = MALLOC_NOPERSIST(osh, OTP_SZ_MAX)) == NULL) {
		return BCME_ERROR;
	}

	bzero(otp, OTP_SZ_MAX);

	err = otp_read_region(sih, OTP_HW_RGN, (uint16 *)otp, &sz);

	if (err) {
		MFREE(osh, otp, OTP_SZ_MAX);
		return err;
	}

	bcopy(otp, buf, bufsz);

	/* Check CRC */
	if (((uint16 *)otp)[0] == 0xffff) {
		/* The hardware thinks that an srom that starts with 0xffff
		 * is blank, regardless of the rest of the content, so declare
		 * it bad.
		 */
		BS_ERROR(("%s: otp[0] = 0x%x, returning bad-crc\n",
		          __FUNCTION__, ((uint16 *)otp)[0]));
		MFREE(osh, otp, OTP_SZ_MAX);
		return 1;
	}

	/* fixup the endianness so crc8 will pass */
	htol16_buf(otp, OTP_SZ_MAX);
	if (hndcrc8(otp, SROM4_WORDS * 2, CRC8_INIT_VALUE) != CRC8_GOOD_VALUE &&
		hndcrc8(otp, SROM10_WORDS * 2, CRC8_INIT_VALUE) != CRC8_GOOD_VALUE &&
		hndcrc8(otp, SROM11_WORDS * 2, CRC8_INIT_VALUE) != CRC8_GOOD_VALUE &&
		hndcrc8(otp, SROM12_WORDS * 2, CRC8_INIT_VALUE) != CRC8_GOOD_VALUE &&
		hndcrc8(otp, SROM13_WORDS * 2, CRC8_INIT_VALUE) != CRC8_GOOD_VALUE &&
		hndcrc8(otp, SROM18_WORDS * 2, CRC8_INIT_VALUE) != CRC8_GOOD_VALUE) {
		BS_ERROR(("%s: bad crc\n", __FUNCTION__));
		err = 1;
	}

	MFREE(osh, otp, OTP_SZ_MAX);

	return err;
} /* otp_read_pci */
#endif /* defined(BCMNVRAMW) || defined(BCMNVRAMR) */
#endif /* !defined(BCMDONGLEHOST) */

int
srom_otp_write_region_crc(si_t *sih, uint nbytes, uint16* buf16, bool write)
{
#if defined(WLTEST) || defined(BCMDBG)
	int err = 0, crc = 0;
#if !defined(BCMDONGLEHOST)
	uint8 *buf8;

	/* Check nbytes is not odd or too big */
	if ((nbytes & 1) || (nbytes > SROM_MAX))
		return 1;

	/* block invalid buffer size */
	if (nbytes < SROM4_WORDS * 2)
		return BCME_BUFTOOSHORT;
	else if (nbytes > SROM20_WORDS * 2)
		return BCME_BUFTOOLONG;

	/* Verify signatures */
	if (!((buf16[SROM4_SIGN] == SROM4_SIGNATURE) ||
		(buf16[SROM8_SIGN] == SROM4_SIGNATURE) ||
		(buf16[SROM10_SIGN] == SROM4_SIGNATURE) ||
		(buf16[SROM11_SIGN] == SROM11_SIGNATURE) ||
		(buf16[SROM12_SIGN] == SROM12_SIGNATURE) ||
		(buf16[SROM13_SIGN] == SROM13_SIGNATURE) ||
		(buf16[SROM18_SIGN] == SROM18_SIGNATURE) ||
		(buf16[SROM19_SIGN] == SROM19_SIGNATURE) ||
		(buf16[SROM20_SIGN] == SROM20_SIGNATURE))) {
		BS_ERROR(("%s: wrong signature SROM4_SIGN %x SROM8_SIGN %x SROM10_SIGN %x\n",
			__FUNCTION__, buf16[SROM4_SIGN], buf16[SROM8_SIGN], buf16[SROM10_SIGN]));
		return BCME_ERROR;
	}

	/* Check CRC */
	if (buf16[0] == 0xffff) {
		/* The hardware thinks that an srom that starts with 0xffff
		 * is blank, regardless of the rest of the content, so declare
		 * it bad.
		 */
		BS_ERROR(("%s: invalid buf16[0] = 0x%x\n", __FUNCTION__, buf16[0]));
		goto out;
	}

	buf8 = (uint8*)buf16;
	/* fixup the endianness and then calculate crc */
	htol16_buf(buf8, nbytes);
	crc = ~hndcrc8(buf8, nbytes - 1, CRC8_INIT_VALUE);
	/* now correct the endianness of the byte array */
	ltoh16_buf(buf8, nbytes);
	if (nbytes == SROM20_WORDS * 2)
		buf16[SROM20_CRCREV] = (crc << 8) | (buf16[SROM20_CRCREV] & 0xff);
	else if (nbytes == SROM19_WORDS * 2)
		buf16[SROM19_CRCREV] = (crc << 8) | (buf16[SROM19_CRCREV] & 0xff);
	else if (nbytes == SROM18_WORDS * 2)
		buf16[SROM18_CRCREV] = (crc << 8) | (buf16[SROM18_CRCREV] & 0xff);
	else if (nbytes == SROM13_WORDS * 2)
		buf16[SROM13_CRCREV] = (crc << 8) | (buf16[SROM13_CRCREV] & 0xff);
	else if (nbytes == SROM12_WORDS * 2)
		buf16[SROM12_CRCREV] = (crc << 8) | (buf16[SROM12_CRCREV] & 0xff);
	else if (nbytes == SROM11_WORDS * 2)
		buf16[SROM11_CRCREV] = (crc << 8) | (buf16[SROM11_CRCREV] & 0xff);
	else if (nbytes == SROM10_WORDS * 2)
		buf16[SROM10_CRCREV] = (crc << 8) | (buf16[SROM10_CRCREV] & 0xff);
	else
		buf16[SROM4_CRCREV] = (crc << 8) | (buf16[SROM4_CRCREV] & 0xff);

#ifdef BCMNVRAMW
	/* Write the CRC back */
	if (write)
		err = otp_write_region(sih, OTP_HW_RGN, buf16, nbytes/2, 0);
#endif /* BCMNVRAMW */

out:
#endif /* !defined(BCMDONGLEHOST) */
	return write ? err : crc;
#else
	BCM_REFERENCE(sih);
	BCM_REFERENCE(nbytes);
	BCM_REFERENCE(buf16);
	BCM_REFERENCE(write);
	return 0;
#endif
} /* srom_otp_write_region_crc */

#if !defined(BCMDONGLEHOST)
/**
 * Create variable table from memory.
 * Return 0 on success, nonzero on error.
 */
static int
BCMATTACHFN(initvars_table)(osl_t *osh, char *start, char *end, char **vars, uint *count)
{
	int c = (int)(end - start);

	/* do it only when there is more than just the null string */
	if (c > 1) {
		char *vp = MALLOC_NOPERSIST(osh, c);
		ASSERT(vp != NULL);
		if (!vp)
			return BCME_NOMEM;
		bcopy(start, vp, c);
		*vars = vp;
		*count = c;
	} else {
		*vars = NULL;
		*count = 0;
	}

	return 0;
}

int
BCMATTACHFN(dbushost_initvars_flash)(si_t *sih, osl_t *osh, char **base, uint len)
{
	return initvars_only_prefixed(sih, osh, base, len);
}

/**
 * Copies a subset of all nvram variables from a source (which can be flash, or an external nvram
 * store (such as scm on a router) to a caller-allocated buffer. Assumes that every nvram variable
 * in this source is prefixed, either with a 'long' or 'compact' prefix. Only nvram variables
 * whoes prefix matches the current device/slice are copied into the caller-allocated buffer.
 *
 *
 * @param[inout] base  Caller allocated buffer that will contain the filtered nvram variable/value
 *                     pairs. At function exit, the *base pointer has been moved forward to point at
 *                     the end of the buffer.
 *
 * @return       0 on success, nonzero on error.
 *
 * Prerequisites:
 * - The CC core has been selected
 */
static int
BCMATTACHFN(initvars_only_prefixed)(si_t *sih, osl_t *osh, char **base, uint len)
{
	char *vp = *base;
	char *flash; /** temporary malloc'ed buffer */
	int err;
	char *s;
	uint l, dl, copy_len;
	char devpath[SI_DEVPATH_BUFSZ], devpath_pcie[SI_DEVPATH_BUFSZ];
	char compact_prefix[SI_DEVPATH_BUFSZ] = {0};
	int path_len, compact_len, devid_len, pcie_path_len;

	/* allocate memory and read in flash */
	/* freed in same function */
	if (!(flash = MALLOC_NOPERSIST(osh, MAX_NVRAM_SPACE)))
		return BCME_NOMEM;

	if ((err = nvram_getall(flash, MAX_NVRAM_SPACE))) {
		goto exit;
	}

	/* create legacy devpath prefix */
	si_devpath(sih, devpath, sizeof(devpath));
	path_len = strlen(devpath);

	if (BUSTYPE(sih->bustype) == PCI_BUS) {
		si_devpath_pcie(sih, devpath_pcie, sizeof(devpath_pcie));
		pcie_path_len = strlen(devpath_pcie);
	} else {
		pcie_path_len = 0;
	}

	/* create compact devpath prefix (eg '0:varname=...' instead of 'sb/0/varname=...') */
	si_compact_devpathvar(sih, compact_prefix, sizeof(compact_prefix), "devid");

	/* compact_prefix now is 'xx:devid, eat ending 'devid' */
	/* to be 'xx:' */
	devid_len = strlen("devid");
	compact_len = strlen(compact_prefix);
	if (compact_len > devid_len) {
		compact_prefix[compact_len - devid_len] = '\0';
		compact_len -= devid_len;
	}
	else
		compact_len = 0;

	/* make sure strlen never reads beyond the buffer */
	flash[MAX_NVRAM_SPACE - 1] = 0;

	/* grab vars with the <devpath> prefix or <compact_prefix> prefix in name */
	for (s = flash; (s < flash + MAX_NVRAM_SPACE) && *s; s += l + 1) {
		l = strlen(s);

		if (strncmp(s, devpath, path_len) == 0)
			dl = path_len; /* nvram variable uses 'long' prefix */
		else if (pcie_path_len && strncmp(s, devpath_pcie, pcie_path_len) == 0)
			dl = pcie_path_len;
		else if (compact_len && strncmp(s, compact_prefix, compact_len) == 0)
			dl = compact_len; /* nvram variable uses 'compact' prefix */
		else
			continue; /* skip non-matching nvram variable */

		/* is there enough room to copy? */
		copy_len = l - dl + 1;
		if (len < copy_len) {
			err = BCME_BUFTOOSHORT;
			goto exit;
		}

		/* no prefix, just the name=value */
		strscpy(vp, &s[dl], copy_len);
		vp += copy_len;
		len -= copy_len;
	}

	if (s >= flash + MAX_NVRAM_SPACE) {
		BS_ERROR(("Nvram was not terminated with double zeroes.\n"));
	}

	/* add null string as terminator */
	if (len < 1) {
		err = BCME_BUFTOOSHORT;
		goto exit;
	}
	*vp++ = '\0';

	*base = vp;

exit:
	MFREE(osh, flash, MAX_NVRAM_SPACE);
	return err;
} /* initvars_only_prefixed */
#endif /* !defined(BCMDONGLEHOST) */

#if !defined(BCMPCIEDEV_ENABLED) && !defined(BCMDONGLEHOST)
/**
 * Initialize nonvolatile variable table from an nvram source (like flash, or external nvram).
 * Return 0 on success, nonzero on error.
 *
 * Prerequisites:
 * - The CC core has been selected
 */
int
BCMATTACHFN(initvars_si)(si_t *sih, char **vars, uint *count)
{
	osl_t *osh = si_osh(sih);
	char *vp, *base;
	int err;

	ASSERT(vars != NULL);
	ASSERT(count != NULL);

	/* freed in same function */
	base = vp = MALLOC_NOPERSIST(osh, MAXSZ_NVRAM_VARS);
	ASSERT(vp != NULL);
	if (!vp)
		return BCME_NOMEM;

	if ((err = initvars_only_prefixed(sih, osh, &vp, MAXSZ_NVRAM_VARS)) == 0) {
		err = initvars_table(osh, base, vp, vars, count);
	}

	MFREE(osh, base, MAXSZ_NVRAM_VARS);

	return err;
}
#endif	/* !BCMPCIEDEV_ENABLED && !BCMDONGLEHOST */

#if !defined(BCMDONGLEHOST)

/** returns position of rightmost bit that was set in caller supplied mask */
static uint
mask_shift(uint16 mask)
{
	uint i;
	for (i = 0; i < (sizeof(mask) << 3); i ++) {
		if (mask & (1 << i))
			return i;
	}
	ASSERT(mask);
	return 0;
}

static uint
mask_width(uint16 mask)
{
	int i;
	for (i = (sizeof(mask) << 3) - 1; i >= 0; i --) {
		if (mask & (1 << i))
			return (uint)(i - mask_shift(mask) + 1);
	}
	ASSERT(mask);
	return 0;
}

#if defined(BCMDBG_ASSERT)
static bool
mask_valid(uint16 mask)
{
	uint shift = mask_shift(mask);
	uint width = mask_width(mask);
	return mask == ((~0u << shift) & ~(~0u << (shift + width)));
}
#endif

/**
 * Parses caller supplied SROM contents into name=value pairs. Global array pci_sromvars[] contains
 * the link between a word offset in SROM and the corresponding NVRAM variable name.
 *
 * @param[in]  srom  Points at the SROM word array. This word array
 *                   starts at the PCIe header in SPROM.
 * @param[in]  off   Specifies the offset of the first word 'srom' points to, which should
 *                   be either 0 or SROM3_SWRG_OFF (full SROM or software region).
 * @param[out] b     The name/value pairs are written into this called provided buffer.
 */
void
BCMATTACHFN(_initvars_srom_pci)(si_t *sih, uint8 sromrev, uint16 *srom, uint off, varbuf_t *b)
{
	uint16 w;
	uint32 val;
	const sromvar_t *srv;
	uint width;
	uint flags;
	varbuf_t s1_vars;
	varbuf_t *vars = b;
	char *s1_vars_buf = NULL;
	osl_t *osh = si_osh(sih);
	uint32 sr = (1 << sromrev);
	bool in_array = FALSE;
	static char array_temp[256];
	uint array_curr = 0;
	const char* array_name = NULL;
	uint pcie_inc = 0;

	s1_vars_buf = MALLOC_NOPERSIST(osh, MAXSZ_NVRAM_VARS);

	ASSERT(s1_vars_buf != NULL);
	if (!s1_vars_buf) {
		return;
	}
	/* init s1 vars buffer */
	varbuf_init(&s1_vars, s1_vars_buf, MAXSZ_NVRAM_VARS);
	bzero(s1_vars_buf, MAXSZ_NVRAM_VARS);

	varbuf_append(vars, "sromrev=%d", sromrev);
#if !defined(SROM15_MEMOPT) && !defined(SROM17_MEMOPT)
	if (sromrev == 15)
		srv = pci_srom15vars;
	else if (sromrev == 16)
		srv = pci_srom16vars;
	else if (sromrev == 17)
		srv = pci_srom17vars;
	else
		srv = pci_sromvars;
#else
#if defined(SROM15_MEMOPT)
	srv = pci_srom15vars;
#endif /* defined(SROM15_MEMOPT) */
#if defined(SROM17_MEMOPT)
	srv = pci_srom17vars;
#endif /* defined(SROM17_MEMOPT) */
#endif /* !defined(SROM15_MEMOPT) && !defined(SROM17_MEMOPT) */

	for (; srv->name != NULL; srv ++) {
		const char *name;
		static bool in_array2 = FALSE;
		static char array_temp2[256];
		static uint array_curr2 = 0;
		static const char* array_name2 = NULL;

		if ((srv->revmask & sr) == 0)
		    continue;

		if (sromrev >= 18) {
			/*
			 * SROM18 is extension version of SROM13. PCIE portion of SROM18 increase
			 * to 112 words from 64 words, so the body portion of SROM18 need to be
			 * offset with (112 - 64). SROM19 has same offset
			 */
			if (srv->off < SROM13_PCIE_WORDS) {
				if (srv->off == SROM_DEVID_PCIE) {
					/* Adjust devid's offset for sromrev 18 */
					pcie_inc = SROM18_PCIE_INC;
				} else {
					pcie_inc = 0;
				}
			} else {
				/* Adjust srom body portion's offset for sromrev 18 */
				pcie_inc = SROM18_PCIE_INC;
			}
		} else {
			pcie_inc = 0;
		}

		if ((srv->off + pcie_inc) < off)
			continue;

		/* Reroute the slice 1 vars into slice 1 buffer */
		if (!strncmp(srv->name, SROM20_S1_PREFIX, SROM20_S1_PREFIX_LEN)) {
			vars = &s1_vars;
		} else {
			vars = b;
		}

		flags = srv->flags;
		name = srv->name;

		/* This entry is for mfgc only. Don't generate param for it, */
		if (flags & SRFL_NOVAR)
			continue;

		if (flags & SRFL_ETHADDR) {
			char eabuf[ETHER_ADDR_STR_LEN];
			struct ether_addr ea;

			ea.octet[0] = (srom[srv->off + pcie_inc - off] >> 8) & 0xff;
			ea.octet[1] = srom[srv->off + pcie_inc - off] & 0xff;
			ea.octet[2] = (srom[srv->off + pcie_inc + 1 - off] >> 8) & 0xff;
			ea.octet[3] = srom[srv->off + pcie_inc + 1 - off] & 0xff;
			ea.octet[4] = (srom[srv->off + pcie_inc + 2 - off] >> 8) & 0xff;
			ea.octet[5] = srom[srv->off + pcie_inc + 2 - off] & 0xff;
			bcm_ether_ntoa(&ea, eabuf);

			varbuf_append(vars, "%s=%s", name, eabuf);
		} else {
			ASSERT(mask_valid(srv->mask));
			ASSERT(mask_width(srv->mask));

			/* Start of an array */
			if (sromrev >= 10 && (srv->flags & SRFL_ARRAY) && !in_array2) {
				array_curr2 = 0;
				array_name2 = (const char*)srv->name;
				memset((void*)array_temp2, 0, sizeof(array_temp2));
				in_array2 = TRUE;
			}

			w = srom[srv->off + pcie_inc - off];
			val = (w & srv->mask) >> mask_shift(srv->mask);
			width = mask_width(srv->mask);

			while (srv->flags & SRFL_MORE) {
				srv ++;
				ASSERT(srv->name != NULL);

				if (((srv->off + pcie_inc) == 0) || ((srv->off + pcie_inc) < off))
					continue;

				ASSERT(mask_valid(srv->mask));
				ASSERT(mask_width(srv->mask));

				w = srom[srv->off + pcie_inc - off];
				val += ((w & srv->mask) >> mask_shift(srv->mask)) << width;
				width += mask_width(srv->mask);
			}

			if ((flags & SRFL_NOFFS) && ((int)val == (1 << width) - 1))
				continue;

			/* Array support starts in sromrev 10. Skip arrays for sromrev <= 9 */
			if (sromrev <= 9 && srv->flags & SRFL_ARRAY) {
				while (srv->flags & SRFL_ARRAY)
					srv ++;
				srv ++;
			}

			if (in_array2) {
				int ret;

				if (flags & SRFL_PRHEX) {
					ret = snprintf(array_temp2 + array_curr2,
						sizeof(array_temp2) - array_curr2, "0x%x,", val);
				} else if ((flags & SRFL_PRSIGN) &&
					(val & (1 << (width - 1)))) {
					ret = snprintf(array_temp2 + array_curr2,
						sizeof(array_temp2) - array_curr2, "%d,",
						(int)(val | (~0u << width)));
				} else {
					ret = snprintf(array_temp2 + array_curr2,
						sizeof(array_temp2) - array_curr2, "%u,", val);
				}

				if (ret > 0) {
					array_curr2 += ret;
				} else {
					BS_ERROR(("%s: array %s parsing error. buffer too short.\n",
						__FUNCTION__, array_name2));
					ASSERT(0);

					/* buffer too small, skip this param */
					while (srv->flags & SRFL_ARRAY)
						srv ++;
					srv ++;
					in_array2 = FALSE;
					continue;
				}

				if (!(srv->flags & SRFL_ARRAY)) { /* Array ends */
					/* Remove the last ',' */
					array_temp2[array_curr2-1] = '\0';
					in_array2 = FALSE;
					varbuf_append(vars, "%s=%s", array_name2, array_temp2);
				}
			} else if (flags & SRFL_CCODE) {
				if (val == 0)
					varbuf_append(vars, "ccode=");
				else
					varbuf_append(vars, "ccode=%c%c", (val >> 8), (val & 0xff));
			} else if (flags & SRFL_LEDDC) {
				/* LED Powersave duty cycle has to be scaled:
				*(oncount >> 24) (offcount >> 8)
				*/
				uint32 w32 = (((val >> 8) & 0xff) << 24) | /* oncount */
					     (((val & 0xff)) << 8); /* offcount */
				varbuf_append(vars, "leddc=%d", w32);
			} else if (flags & SRFL_PRHEX) {
				varbuf_append(vars, "%s=0x%x", name, val);
			} else if ((flags & SRFL_PRSIGN) && (val & (1 << (width - 1)))) {
				varbuf_append(vars, "%s=%d", name, (int)(val | (~0u << width)));
			} else {
				varbuf_append(vars, "%s=%u", name, val);
			}
		}
	}

	/* Override the value from s1_vars if it's slice 1 interface */
	if (OSL_SLICE(osh) == 1) {
		char *strptr = s1_vars.base;
		uint16 strsz = 0;

		/* append/override s1_vars into main buffer */
		while ((strsz = strlen(strptr)) > 0 && strptr < s1_vars.buf) {
			/* stripe the 's1_' prefix */
			varbuf_append(b, "%s", (strptr + SROM20_S1_PREFIX_LEN));
			strptr += (strsz + 1);
		}
	}

	if (s1_vars_buf) {
		MFREE(osh, s1_vars_buf, MAXSZ_NVRAM_VARS);
	}

	if (sromrev >= 4 && sromrev != 16) {
		/* Do per-path variables */
		uint p, pb, psz, path_num;
		uint bw160_shift = 0;
		uint bw160_antoff = 0;

		if ((sromrev == 17) || (sromrev == 15)) {
			pb = psz = 0;
			path_num = 0;
		} else if (sromrev >= 18) {
			pb = SROM18_PATH0;
			psz = SROM18_PATH1 - SROM18_PATH0;
			path_num = MAX_PATH_SROM_18;
		} else if (sromrev >= 13) {
			pb = SROM13_PATH0;
			psz = SROM13_PATH1 - SROM13_PATH0;
			path_num = MAX_PATH_SROM_13;
		} else if (sromrev >= 12) {
			pb = SROM12_PATH0;
			psz = SROM12_PATH1 - SROM12_PATH0;
			path_num = MAX_PATH_SROM_12;
		} else if (sromrev >= 11) {
			pb = SROM11_PATH0;
			psz = SROM11_PATH1 - SROM11_PATH0;
			path_num = MAX_PATH_SROM_11;
		} else if (sromrev >= 8) {
			pb = SROM8_PATH0;
			psz = SROM8_PATH1 - SROM8_PATH0;
			path_num = MAX_PATH_SROM;
		} else {
			pb = SROM4_PATH0;
			psz = SROM4_PATH1 - SROM4_PATH0;
			path_num = MAX_PATH_SROM;
		}

		for (p = 0; p < path_num; p++) {
			for (srv = perpath_pci_sromvars; srv->name != NULL; srv ++) {

				if ((srv->revmask & sr) == 0)
					continue;

				if (pb + srv->off < off)
					continue;

				/* This entry is for mfgc only. Don't generate param for it, */
				if (srv->flags & SRFL_NOVAR)
					continue;

				/* Start of an array */
				if (sromrev >= 10 && (srv->flags & SRFL_ARRAY) && !in_array) {
					array_curr = 0;
					array_name = (const char*)srv->name;
					memset((void*)array_temp, 0, sizeof(array_temp));
					in_array = TRUE;
				}

				if (sromrev >= 18 && (srv->off > LEGACY_PA_OFFSET_END) &&
					(srv->off < SROM18_PA_OFFSET_END)) {
					/* 2G20CCK and BW160 PA offset */
					if (p == 1) {	/* a1 */
						bw160_shift = SROM18_PATH1 - SROM18_PATH0;
					} else if (p == 2) {	/* a2 */
						bw160_shift = SROM18_PATH2 - SROM18_PATH0;
					} else if (p == 3) {	/* a3 */
						bw160_shift = SROM18_PATH3 - SROM18_PATH0;
					} else {	/* a0 */
						bw160_shift = 0;
					}
					if ((srv->off >= SROM18_5GB5_PA)) {
						bw160_antoff = (p * SROM18_6GEXT_PA_OFFSET_ANT);
					} else {
						bw160_antoff = (p * SROM18_PA_OFFSET_ANT);
					}
				} else if (sromrev >= 19 && (srv->off >= SROM18_PA_OFFSET_END)) {
					if (p == 1) {	/* a1 */
						bw160_shift = SROM18_PATH1 - SROM18_PATH0;
					} else if (p == 2) {	/* a2 */
						bw160_shift = SROM18_PATH2 - SROM18_PATH0;
					} else if (p == 3) {	/* a3 */
						bw160_shift = SROM18_PATH3 - SROM18_PATH0;
					} else {	/* a0 */
						bw160_shift = 0;
					}
					bw160_antoff = (p * SROM19_6G_PA_OFFSET_ANT);
				} else {
					bw160_shift = 0;
					bw160_antoff = 0;
				}

				ASSERT(pb + srv->off - off - bw160_shift + bw160_antoff > 0);
				w = srom[pb + srv->off - off - bw160_shift + bw160_antoff];

				ASSERT(mask_valid(srv->mask));
				val = (w & srv->mask) >> mask_shift(srv->mask);
				width = mask_width(srv->mask);

				flags = srv->flags;

				/* Cheating: no per-path var is more than 1 word */

				if ((srv->flags & SRFL_NOFFS) && ((int)val == (1 << width) - 1))
					continue;

				if (in_array) {
					int ret;

					if (flags & SRFL_PRHEX) {
						ret = snprintf(array_temp + array_curr,
						  sizeof(array_temp) - array_curr, "0x%x,", val);
					} else if ((flags & SRFL_PRSIGN) &&
						(val & (1 << (width - 1)))) {
						ret = snprintf(array_temp + array_curr,
							sizeof(array_temp) - array_curr, "%d,",
							(int)(val | (~0u << width)));
					} else {
						ret = snprintf(array_temp + array_curr,
						  sizeof(array_temp) - array_curr, "%u,", val);
					}

					if (ret > 0) {
						array_curr += ret;
					} else {
						BS_ERROR(
						("%s: array %s parsing error. buffer too short.\n",
						__FUNCTION__, array_name));
						ASSERT(0);

						/* buffer too small, skip this param */
						while (srv->flags & SRFL_ARRAY)
							srv ++;
						srv ++;
						in_array = FALSE;
						continue;
					}

					if (!(srv->flags & SRFL_ARRAY)) { /* Array ends */
						/* Remove the last ',' */
						array_temp[array_curr-1] = '\0';
						in_array = FALSE;
						varbuf_append(b, "%s%d=%s",
							array_name, p, array_temp);
					}
				} else if (srv->flags & SRFL_PRHEX)
					varbuf_append(b, "%s%d=0x%x", srv->name, p, val);
				else
					varbuf_append(b, "%s%d=%d", srv->name, p, val);
			}

			if (sromrev >= 13 && (p == (MAX_PATH_SROM_13 - 2))) {
				psz = SROM13_PATH3 - SROM13_PATH2;
			}

			pb += psz;
		}
	} /* per path variables */
} /* _initvars_srom_pci */

int
BCMATTACHFN(get_srom_pci_caldata_size)(uint32 sromrev)
{
	uint32 caldata_size;

	switch (sromrev) {
		case 15:
			caldata_size = (SROM15_CALDATA_WORDS * 2);
			break;
		case 17:
			caldata_size = (SROM17_CALDATA_WORDS * 2);
			break;
		default:
			caldata_size = 0;
			break;
	}

	return caldata_size;
}

uint32
BCMATTACHFN(get_srom_size)(uint32 sromrev)
{
	uint32 size;

	switch (sromrev) {
		case 15:
			size = (SROM15_WORDS * 2);
			break;
		case 17:
			size = (SROM17_WORDS * 2);
			break;
		default:
			size = 0;
			break;
	}

	return size;
}

int
BCMATTACHFN(_initvars_srom_pci_caldata)(si_t *sih, uint16 *srom, uint32 sromrev)
{
	int err = BCME_ERROR;

	if (si_is_sprom_available(sih)) {
		uint32 caldata_size;

		caldata_size = get_srom_pci_caldata_size(sromrev);
		memcpy(srom, caldata_array, caldata_size);
		err = BCME_OK;
	}

	return err;
}

#if defined(BCMHOSTVARS)
/**
 * If no OTP nor SPROM nvrams could be found, then as a last resort for early chip development,
 * in-driver default nvram values can be used.
 */
static void
BCMATTACHFN(initvars_defaultsrom)(si_t *sih, char *vp)
{
	if (BCM6726_CHIP(sih->chip)) {
		defvarslen = srom_vars_len(defaultsromvars_6726, sizeof(defaultsromvars_6726));
		bcopy(defaultsromvars_6726, vp, defvarslen);
	} else if (BCM6711_CHIP(sih->chip)) {
		defvarslen = srom_vars_len(defaultsromvars_6711, sizeof(defaultsromvars_6711));
		bcopy(defaultsromvars_6711, vp, defvarslen);
	} else if (BCM6718_CHIP(sih->chip)) {
		defvarslen = srom_vars_len(defaultsromvars_6718, sizeof(defaultsromvars_6718));
		bcopy(defaultsromvars_6718, vp, defvarslen);
	} else if (BCM6712_CHIP(sih->chip)) {
		defvarslen = srom_vars_len(defaultsromvars_6712, sizeof(defaultsromvars_6712));
		bcopy(defaultsromvars_6712, vp, defvarslen);
	} else if (BCM6719_CHIP(sih->chip)) {
		defvarslen = srom_vars_len(defaultsromvars_6719, sizeof(defaultsromvars_6719));
		bcopy(defaultsromvars_6719, vp, defvarslen);
	} else {
		defvarslen = srom_vars_len(defaultsromvars_wltest, sizeof(defaultsromvars_wltest));
		bcopy(defaultsromvars_wltest, vp, defvarslen);
	}
}
#endif

/**
 * Initialize nonvolatile variable table from sprom, or OTP when SPROM is not available, or
 * optionally a set of 'defaultsromvars' (compiled-in) variables when both OTP and SPROM bear no
 * contents.
 *
 * On success, a buffer containing var/val pairs is allocated and returned in params vars and count.
 *
 * Return 0 on success, nonzero on error.
 *
 * Prerequisites:
 * - The CC core has been selected
 */
int
BCMATTACHFN(initvars_srom_pci)(si_t *sih, void *curmap, char **vars, uint *count)
{
	uint16 *srom;			/**< srom words, starting with the PCIe header */
	uint16 *sromwindow;
	uint8 sromrev = 0;
	uint32 sr;
	varbuf_t b;
	char *vp, *base = NULL;
#if !defined(BCMDONGLEHOST) && defined(CMWIFI) && defined(BCMEXTNVM)
	char *sromvars_map = NULL;
#if defined(BCMHOSTVARS_OVERRIDE_SROM) && !defined(DONGLEBUILD)
	char *_vars = NULL;
	uint _varsz = 0;
#endif /* BCMHOSTVARS_OVERRIDE_SROM */
#endif /* !defined(BCMDONGLEHOST) && defined(CMWIFI) && defined(BCMEXTNVM) */
	osl_t *osh = si_osh(sih);
	bool flash = FALSE;
	int err = 0;

	/*
	 * Apply CRC over SROM content regardless SROM is present or not, and use variable
	 * <devpath>sromrev's existance in flash to decide if we should return an error when CRC
	 * fails or read SROM variables from flash.
	 */

	/* freed in same function */
	srom = MALLOC_NOPERSIST(osh, SROM_MAX);
	ASSERT(srom != NULL);
	if (!srom)
		return -2;

	sromwindow = (uint16 *)srom_offset(sih, curmap);
	if (si_is_sprom_available(sih)) {
		if (ISSIM_ENAB(sih) &&
		    (BCM6711_CHIP(sih->chip) ||
		     BCM6726_CHIP(sih->chip) ||
		     BCM6718_CHIP(sih->chip) ||
		     BCM6712_CHIP(sih->chip) ||
		     BCM6719_CHIP(sih->chip))) {
			/* Skip srom read in Veloce to save time */
			BS_ERROR(("skip srom read in Veloce development\n"));
			err = 1;
		} else {
			err = sprom_read_pci(osh, sih, sromwindow, 0, srom, SROM_SIGN_MINWORDS + 1,
				FALSE);
		}

		if (err == 0) {
			if (srom[SROM20_SIGN] == SROM20_SIGNATURE) {
				err = sprom_read_pci(osh, sih, sromwindow,
						0, srom, SROM20_WORDS, TRUE);
				sromrev = srom[SROM20_CRCREV] & 0xff;
			} else if (srom[SROM19_SIGN] == SROM19_SIGNATURE) {
				err = sprom_read_pci(osh, sih, sromwindow,
						0, srom, SROM19_WORDS, TRUE);
				sromrev = srom[SROM19_CRCREV] & 0xff;
			} else if (srom[SROM18_SIGN] == SROM18_SIGNATURE) {
				err = sprom_read_pci(osh, sih, sromwindow,
						0, srom, SROM18_WORDS, TRUE);
				sromrev = srom[SROM18_CRCREV] & 0xff;
			} else if (srom[SROM17_SIGN] == SROM17_SIGNATURE) {
				err = sprom_read_pci(osh, sih, sromwindow,
					0, srom, SROM17_WORDS, TRUE);
				sromrev = srom[SROM17_CRCREV] & 0xff;
			} else if (srom[SROM16_SIGN] == SROM16_SIGNATURE) {
				err = sprom_read_pci(osh, sih, sromwindow,
						0, srom, SROM16_WORDS, TRUE);
				sromrev = srom[SROM16_CRCREV] & 0xff;
			} else if (srom[SROM15_SIGN] == SROM15_SIGNATURE) { /* srom 15  */
				err = sprom_read_pci(osh, sih, sromwindow,
						0, srom, SROM15_WORDS, TRUE);
				sromrev = srom[SROM15_CRCREV] & 0xff;
			} else if (srom[SROM11_SIGN] == SROM13_SIGNATURE) {
				err = sprom_read_pci(osh, sih, sromwindow,
						0, srom, SROM13_WORDS, TRUE);
				sromrev = srom[SROM13_CRCREV] & 0xff;
			} else if (srom[SROM11_SIGN] == SROM12_SIGNATURE) {
				err = sprom_read_pci(osh, sih, sromwindow,
						0, srom, SROM12_WORDS, TRUE);
				sromrev = srom[SROM12_CRCREV] & 0xff;
			} else if (srom[SROM11_SIGN] == SROM11_SIGNATURE) {
				err = sprom_read_pci(osh, sih, sromwindow,
						0, srom, SROM11_WORDS, TRUE);
				sromrev = srom[SROM11_CRCREV] & 0xff;
			} else  if ((srom[SROM4_SIGN] == SROM4_SIGNATURE) || /* srom 4  */
				(srom[SROM8_SIGN] == SROM4_SIGNATURE)) { /* srom 8,9  */
				err = sprom_read_pci(osh, sih, sromwindow,
						0, srom, SROM4_WORDS, TRUE);
				sromrev = srom[SROM4_CRCREV] & 0xff;
			} else {
				err = sprom_read_pci(osh, sih, sromwindow, 0,
						srom, SROM_WORDS, TRUE);
				if (err == 0) {
					/* srom is good and is rev < 4 */
					/* top word of sprom contains version and crc8 */
					sromrev = srom[SROM_CRCREV] & 0xff;
					/* bcm4401 sroms misprogrammed */
					if (sromrev == 0x10)
						sromrev = 1;
				}
			}

			if (err) {
				BS_ERROR(("srom read failed\n"));
			}
		} else {
			BS_ERROR(("srom read failed\n"));
		}
	}
#if defined(BCMNVRAMW) || defined(BCMNVRAMR)
	/* Use OTP if SPROM not available */
	else if ((err = otp_read_pci(osh, sih, srom, SROM_MAX)) == 0) {
		/* OTP only contain SROM rev8/rev9/rev10/Rev11/rev12/rev13/rev18 for now */
		ASSERT(srom[SROM19_SIGN] != SROM19_SIGNATURE);  /* SROM19 is too  large for OTP */
		ASSERT(srom[SROM20_SIGN] != SROM20_SIGNATURE);  /* SROM20 is too  large for OTP */
		if (srom[SROM18_SIGN] == SROM18_SIGNATURE)
			sromrev = srom[SROM18_CRCREV] & 0xff;
		else if (srom[SROM13_SIGN] == SROM13_SIGNATURE)
			sromrev = srom[SROM13_CRCREV] & 0xff;
		else if (srom[SROM12_SIGN] == SROM12_SIGNATURE)
			sromrev = srom[SROM12_CRCREV] & 0xff;
		else if (srom[SROM11_SIGN] == SROM11_SIGNATURE)
			sromrev = srom[SROM11_CRCREV] & 0xff;
		else if (srom[SROM10_SIGN] == SROM10_SIGNATURE)
			sromrev = srom[SROM10_CRCREV] & 0xff;
		else
			sromrev = srom[SROM4_CRCREV] & 0xff;
	}
#endif /* defined(BCMNVRAMW) || defined(BCMNVRAMR) */
	else {
		err = 1;
		BS_ERROR(("Neither SPROM nor OTP has valid image\n"));
	}

	BS_ERROR(("srom rev:%d\n", sromrev));

#if !defined(BCMDONGLEHOST) && defined(CMWIFI) && defined(BCMEXTNVM)
	if (err || (sromrev == 0)) {
		BS_ERROR(("wl:srom/otp not programmed, using external nvram file\n"));
		sromvars_map = (char *)MALLOCZ_NOPERSIST(osh, MAXSZ_NVRAM_VARS);
		if (sromvars_map == NULL) {
			BS_ERROR(("wl: Failed to allocate memory\n"));
			err = -2;
			goto errout;
		}

		/* read from vars file */
		if (cmwifi_sromvars_map(sih, sih->chip,
			(void *)sromvars_map, MAXSZ_NVRAM_VARS-1) == BCME_OK) {
			unsigned int len;
			base = vp = (char *)sromvars_map;
			len = srom_vars_len((char *)sromvars_map, MAXSZ_NVRAM_VARS - 1);
			vp += len;
			*vp++ = '\0';
			goto varsdone;
		}
	}
#endif /* !defined(BCMDONGLEHOST) && defined(CMWIFI) && defined(BCMEXTNVM) */

	/* We want internal/wltest driver to come up with default sromvars so we can
	 * program a blank SPROM/OTP.
	 */
	if (err || sromrev == 0) {
		char *value;
#if defined(BCMHOSTVARS)
		uint32 val;
#endif

		if ((value = si_getdevpathvar(sih, "sromrev"))) {
			sromrev = (uint8)bcm_strtoul(value, NULL, 0);
			flash = TRUE;
			goto varscont;
		}

		BS_ERROR(("%s, SROM CRC Error\n", __FUNCTION__));

#if !defined(DONGLEBUILD) || defined(BCMPCIEDEV_SROM_FORMAT)
		/* NIC build or PCIe FD using SROM format shouldn't load driver
		 * default when external nvram exists.
		 */
		if ((value = getvar(NULL, "sromrev"))) {
			BS_ERROR(("%s, Using external nvram\n", __FUNCTION__));
			err = 0;
			goto errout;
		}
#endif /* !DONGLEBUILD || BCMPCIEDEV_SROM_FORMAT */

/* BCMHOSTVARS is enabled only if WLTEST is enabled or BCMEXTNVM is enabled */
#if defined(BCMHOSTVARS)
		val = OSL_PCI_READ_CONFIG(osh, PCI_SPROM_CONTROL, sizeof(uint32));
		if ((si_is_sprom_available(sih) && srom[0] == 0xffff) ||
#ifdef BCMQT
			(si_is_sprom_available(sih) && sromrev == 0) ||
#endif
			(val & SPROM_OTPIN_USE)) {
			vp = base = mfgsromvars;

			if (defvarslen == 0) {
				BS_ERROR(("No nvm file, use generic default (for programming"
					" SPROM/OTP only)\n"));
				initvars_defaultsrom(sih, vp);
			} else {
				BS_ERROR(("Use nvm file as default\n"));
			}

			vp += defvarslen;
			/* add final null terminator */
			*vp++ = '\0';

			BS_ERROR(("Used %d bytes of defaultsromvars\n", defvarslen));
			goto varsdone;
		} else if (BCM6726_CHIP(sih->chip) ||
			   BCM6711_CHIP(sih->chip) ||
			   BCM6718_CHIP(sih->chip) ||
			   BCM6712_CHIP(sih->chip) ||
			   BCM6719_CHIP(sih->chip)) {

			base = vp = mfgsromvars;

			BS_ERROR(("BOOT w/o SPROM or OTP\n"));

			if (defvarslen == 0) {
				BS_ERROR(("Use generic default SROM.\n"));
				initvars_defaultsrom(sih, vp);
			}
			vp += defvarslen;
			*vp++ = '\0';
			goto varsdone;
		} else
#endif
		{
			err = -1;
			goto errout;
		}
	}

varscont:
	/* Bitmask for the sromrev */
	sr = 1 << sromrev;
	if ((sr & VALID_SROMREV) == 0) {
		BS_ERROR(("Invalid SROM rev %d\n", sromrev));
		err = -2;
		goto errout;
	}

	ASSERT(vars != NULL);
	ASSERT(count != NULL);

	/* freed in same function */
	base = vp = MALLOC_NOPERSIST(osh, MAXSZ_NVRAM_VARS);
	ASSERT(vp != NULL);
	if (!vp) {
		err = -2;
		goto errout;
	}

	/* read variables from flash */
	if (flash) {
		if ((err = initvars_only_prefixed(sih, osh, &vp, MAXSZ_NVRAM_VARS)))
			goto errout;
		goto varsdone;
	}

	varbuf_init(&b, base, MAXSZ_NVRAM_VARS);

	/* parse SROM into name=value pairs. */
	_initvars_srom_pci(sih, sromrev, srom, 0, &b);

#if defined(BCMHOSTVARS_OVERRIDE_SROM) && !defined(BCMDONGLEHOST)
#if !defined(DONGLEBUILD)

	/* NIC driver read _vars from the provision file */
	_vars = (char *)MALLOCZ_NOPERSIST(osh, MAXSZ_NVRAM_VARS);
	if (cmwifi_sromvars_map(sih, sih->chip,
		(void *)_vars, MAXSZ_NVRAM_VARS-1) == BCME_OK) {
		_varsz =  srom_vars_len((char *)_vars, MAXSZ_NVRAM_VARS - 1);
	}
#endif /* !DONGLEBUILD */
	if ((_varsz != 0) && (_vars != NULL)) {
		int i = 0, off = 0, len;

		BS_ERROR(("%s: override SROM by provisioned vars from host(size %d).\n",
			__FUNCTION__, _varsz));
		for (; (len = strlen(_vars + off)) > 0 && (off < _varsz); off += len + 1, i++) {
			varbuf_append(&b, "%s", _vars + off);
		}
		BS_ERROR(("%s: overrode SROM by %d host vars.\n", __FUNCTION__, i));
	}
#endif /* BCMHOSTVARS_OVERRIDE_SROM && !defined(BCMDONGLEHOST) */

	/* final nullbyte terminator */
	ASSERT(b.size >= 1);
	vp = b.buf;
#if !defined(DONGLEBUILD)
	if (!flash_nvram_present(sih, osh, &vp)) {
		*vp++ = '\0';
	}
#else
	*vp++ = '\0';
#endif

	ASSERT((vp - base) <= MAXSZ_NVRAM_VARS);

varsdone:
	err = initvars_table(osh, base, vp, vars, count); /* allocates buffer in 'vars' */

errout:
/* BCMHOSTVARS are enabled only if WLTEST is enabled or BCMEXTNVM is enabled */
#if defined(BCMHOSTVARS)
	if (base && (base != mfgsromvars))
#else
	if (base)
#endif
		MFREE(osh, base, MAXSZ_NVRAM_VARS);

	MFREE(osh, srom, SROM_MAX);

#if defined(BCMHOSTVARS_OVERRIDE_SROM) && !defined(DONGLEBUILD)
	if (_vars)
		MFREE(osh, _vars, MAXSZ_NVRAM_VARS);
#endif /*!defined(DONGLEBUILD) */
	return err;
} /* initvars_srom_pci */

#if !defined(DONGLEBUILD)
/**
 * For OTP/SROM + nvram on NIC mode driver
 * If prefixed nvram variable exist on FLASH
 * Remove prefix and append nvram variable to vars
 * Finally nvram variable will be appended to wlc->pub->vars
 */
static bool
BCMATTACHFN(flash_nvram_present)(si_t *sih, osl_t *osh, char **vars)
{
	char *value;
	uint32 sr;
	uint8 sromrev = 0;

	if ((value = si_getdevpathvar(sih, "sromrev"))) {
		sromrev = (uint8)bcm_strtoul(value, NULL, 0);
		sr = 1 << sromrev;
		if ((sr & VALID_SROMREV) != 0) {
			if ((initvars_only_prefixed(sih, osh, vars, MAXSZ_NVRAM_VARS)) == BCME_OK) {
				return TRUE;
			}
		}
	}
	return FALSE;
}
#endif /* !DONGLEBUILD */
#endif /* !defined(BCMDONGLEHOST) */

/** Return a fixed sprom size of 258 [bytes] */
uint
srom_size(si_t *sih, osl_t *osh)
{
	uint size = 0;

	size = (SROM16_SIGN + 1) * sizeof(uint16); /* must big enough for SROM16 */

	return size;
}

void
BCMATTACHFN(srom_var_deinit)(si_t *sih)
{
	BCM_REFERENCE(sih);
}

enum nvram_line_devpath_type_e
srom_get_nvram_line_devpath_type(const char *nvram_line)
{
	if (strlen(nvram_line) < 2) {
		return NVRAM_DEVPATH_NONE;
	}

	if (strncmp(nvram_line, DEVPATH_SB, sizeof(DEVPATH_SB) - 1) == 0) {
		return NVRAM_DEVPATH_SB;
	}

	if (strncmp(nvram_line, DEVPATH_PCIE, sizeof(DEVPATH_PCIE) - 1) == 0) {
		return NVRAM_DEVPATH_PCIE;
	}

	/**
	 * With compact devpaths, the nvram file contains a line such as:
	 *    devpath0=pci/1/1/
	 * Following that, there can be multiple lines that reference that devpath, like:
	 *    0:venid=0x14e4
	 *    0:tri2g=0x0
	 */
	if (nvram_line[0] >= '0' && nvram_line[0] <= '9' && nvram_line[1] == ':') {
		return TRUE;
	}

	return NVRAM_DEVPATH_NONE;
}
