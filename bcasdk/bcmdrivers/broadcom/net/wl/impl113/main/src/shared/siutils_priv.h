/*
 * Include file private to the SOC Interconnect support files.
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
 * $Id: siutils_priv.h 879640 2026-09-26 07:42:39Z $
 */

#ifndef	_siutils_priv_h_
#define	_siutils_priv_h_

#include <hndsoc.h>
#include <bcm_pcie_bar.h>
#include <bcm_uma.h>

#if defined(BCMDBG_ERR) && defined(ERR_USE_LOG_EVENT)
#define	SI_ERROR(args)	EVENT_LOG_COMPACT_CAST_PAREN_ARGS(EVENT_LOG_TAG_SI_ERROR, args)
#elif defined(BCMDBG_ERR) || defined(SI_ERROR_ENFORCE)
#define	SI_ERROR(args)	printf args
#else
#define	SI_ERROR(args)
#endif	/* BCMDBG_ERR */

#define	SI_PRINT(args)	printf args

#ifdef BCMDBG
#define	SI_MSG(args)	printf args
#else
#define	SI_MSG(args)
#endif	/* BCMDBG */

#ifdef BCMDBG_SI
#define	SI_VMSG(args)	printf args
#else
#define	SI_VMSG(args)
#endif

#define	IS_SIM(chippkg)	((chippkg == HDLSIM_PKG_ID) || (chippkg == HWSIM_PKG_ID))

/* Generic interrupt bit mask definitions */
enum bcm_int_reg_idx {
	BCM_INT_REG_IDX_0 = 0,
	BCM_INT_REG_IDX_1 = 1,
	BCM_INT_REG_IDX_2 = 2,
#if defined(WLC_BMAC_DMA_DESCERR)
	BCM_INT_REG_IDX_3 = 3,
#endif /* WLC_BMAC_DMA_DESCERR */
	BCM_INT_REGS_NUM
};

typedef uint32 (*si_intrsoff_t)(void *intr_arg);
typedef void (*si_intrsrestore_t)(void *intr_arg, uint32 arg);
typedef bool (*si_intrsenabled_t)(void *intr_arg);

#define SI_GPIO_MAX		16

typedef struct gci_gpio_item {
	void			*arg;
	uint8			gci_gpio;
	uint8			status;
	gci_gpio_handler_t	handler;
	struct gci_gpio_item	*next;
} gci_gpio_item_t;

enum ai_wrapper_e {
	AI_SLAVE_WRAPPER  = 0,
	AI_MASTER_WRAPPER = 1
};

typedef struct axi_wrapper {
	uint32  mfg;
	uint32  cid;
	uint32  rev;
	enum ai_wrapper_e type;
	uint32  pa;			/**< physical address */
} axi_wrapper_t;

#define SI_MAX_AXI_WRAPPERS		32
#define AI_REG_READ_TIMEOUT		300	/* in msec */
#define AI_MAX_WRAPPERS_PERCORE		(3 + 2)	/* d11 core: 3m, 2s */

/** contains information about a single core */
typedef struct si_core_info {
	volatile void	*regs;	/**< other regs virtual addr */
	uint	coreid;		/**< id of each core */
	uint32	coresba_pa;	/**< backplane physical address of each core */
	void	*regs2;		/**< virtual addr of each core 2nd register set (usbh20) */
	uint32	coresba2_pa;	/**< phys address of each core 2nd register set */
	uint32	coresba_size;	/**< backplane address space size */
	uint32	coresba2_size;	/**< second address space size */
	struct {
		void	*va;		/**< virtual address */
		axi_wrapper_t *axi;	/**< contains information on this wrapper */
	} wrappers[AI_MAX_WRAPPERS_PERCORE];
	uint32	cia;		/**< erom cia entry for each core */
	uint32	cib;		/**< erom cia entry for each core */
	uint32  csp2ba_pa;	/**< Second slave port base phys addr 0 */
	uint32  csp2ba_size;	/**< Second slave port addr space size */
} si_core_info_t;

/** misc si info needed by some of the routines */
typedef struct si_info {
	struct si_pub pub;		/**< back plane public state (must be first field) */

	void	*osh;			/**< osl os handle */

	uint	dev_coreid;		/**< the core provides driver functions */
	void	*intr_arg;		/**< interrupt callback function arg */
	si_intrsoff_t intrsoff_fn;	/**< turns chip interrupts off */
	si_intrsrestore_t intrsrestore_fn; /**< restore chip interrupts */
	si_intrsenabled_t intrsenabled_fn; /**< check if interrupts are enabled */

	void *pch;			/**< PCI/E core handle */

	char *vars;
	uint varsz;

	volatile void	*curmap;		/* current regs va */

	uint	curidx;			/**< current core index */
	uint	curwrpidx;		/**< current wrapper selected within the current core */
	uint	numcores;		/**< # discovered cores */

	void	*curwrap;		/**< current wrapper va */

	uint32	oob_router_pa;		/**< oob router registers for axi */

	si_core_info_t *cores_info;	/**< an array of cores */
	/* Store NVRAM data so that it is available after reclaim. */
	uint32	nvram_min_mask;
	uint32	nvram_max_mask;
	bool	min_mask_valid;
	bool	max_mask_valid;
	bool	device_removed;
	uint8	device_wake_opt;	/* device_wake GPIO number */
	gci_gpio_item_t	*gci_gpio_head;	/**< gci gpio interrupts head */
	uint	chipnew;		/**< new chip number */
	uint	num_br;			/**< # discovered bridges */
	uint32	br_wrapba_pa[SI_MAXBR];	/**< address of bridge controlling wrapper */
	uint32	xtalfreq;
	uint	axi_num_wrappers;
	axi_wrapper_t   * axi_wrapper;
	uint32	gicd_spisr;		/**< Shared Peripheral Interrupt Status Registers */
	void	*nci_info;
	bool	pcie_hw_is_spin_locked;
	uint8	hwa_coreunits_per_slice;	/**< cached; see MULTISLICE_HWA_CORE_NUM */
	uma_window_t	*cc_window;	/* UMA window for ChipCommon registers */
	uma_window_t	*pmu_window;	/* UMA window for PMU registers */
	uma_window_t	*pcie_window;	/* UMA window for PCIe registers */
	uma_window_t	*gci_window;	/* UMA window for GCI registers */
} si_info_t;

#define	SI_INFO(sih)	((si_info_t *)(uintptr)sih)

#define	GOODCOREADDR(x, b) (((x) >= (b)) && ((x) < ((b) + SI_MAXCORES * SI_CORE_SIZE)) && \
		ISALIGNED((x), SI_CORE_SIZE))
#define	GOODREGS(regs)	((regs) != NULL && ISALIGNED((uintptr)(regs), SI_CORE_SIZE))
#define BADCOREADDR	0
#define	GOODIDX(idx, maxcores)	(((uint)idx) < maxcores)
#define	NOREV		-1		/**< Invalid rev */

#define CCREGS(si) \
	(((si)->curmap == NULL) ? NULL : \
	    ((volatile char *)((si)->curmap) + PCI_16KB0_CCREGS_OFFSET))
#define PCIEREGS(si) (((volatile char *)((si)->curmap) + PCI_16KB0_PCIREGS_OFFSET))

/*
 * Macros to disable/restore function core(D11, ENET, ILINE20, etc) interrupts before/
 * after core switching to avoid invalid register accesss inside ISR.
 */
#define INTR_OFF(si, intr_val) \
	if ((si)->intrsoff_fn && (si)->cores_info[(si)->curidx].coreid == (si)->dev_coreid) { \
		intr_val = (*(si)->intrsoff_fn)((si)->intr_arg); }
#define INTR_RESTORE(si, intr_val) \
	if ((si)->intrsrestore_fn && (si)->cores_info[(si)->curidx].coreid == (si)->dev_coreid) { \
		(*(si)->intrsrestore_fn)((si)->intr_arg, intr_val); }

/* dynamic clock control defines */
#define	LPOMINFREQ		25000		/**< low power oscillator min */
#define	LPOMAXFREQ		43000		/**< low power oscillator max */
#define	XTALMINFREQ		19800000	/**< 20 MHz - 1% */
#define	XTALMAXFREQ		20200000	/**< 20 MHz + 1% */
#define	PCIMINFREQ		25000000	/**< 25 MHz */
#define	PCIMAXFREQ		34000000	/**< 33 MHz + fudge */

#define	ILP_DIV_5MHZ		0		/**< ILP = 5 MHz */
#define	ILP_DIV_1MHZ		4		/**< ILP = 1 MHz */

/* GPIO Based LED powersave defines */
#define DEFAULT_GPIO_ONTIME	10		/**< Default: 10% on */
#define DEFAULT_GPIO_OFFTIME	90		/**< Default: 10% on */

#ifndef DEFAULT_GPIOTIMERVAL
#define DEFAULT_GPIOTIMERVAL  ((DEFAULT_GPIO_ONTIME << GPIO_ONTIME_SHIFT) | DEFAULT_GPIO_OFFTIME)
#endif

struct osl_info;

/* AMBA Interconnect exported externs */
extern uint ai_scan(si_t *sih, void *regs, uint devid);
extern bool ai_erom_in_oobr(si_info_t *sii, void *regs);
extern uint ai_flag(si_t *sih);
extern uint ai_flag_alt(si_t *sih);
extern void ai_setint(si_t *sih, int siflag);
extern uint ai_corevendor(si_t *sih);
extern uint ai_corerev(si_t *sih);
extern uint ai_corerev_minor(si_t *sih);
extern volatile uint32 *ai_corereg_addr(si_t *sih, uint coreidx, uint regoff);
extern bool ai_iscoreup(si_t *sih);
extern volatile void *ai_setcoreidx(si_t *sih, uint coreidx);
extern uint32 ai_core_cflags(si_t *sih, uint32 mask, uint32 val);
extern uint32 ai_core_sflags(si_t *sih, uint32 mask, uint32 val);
extern uint ai_corereg(si_t *sih, uint coreidx, uint regoff, uint mask, uint val);
extern void ai_core_reset(si_t *sih, uint32 bits, uint32 resetbits);
extern void ai_core_disable(si_t *sih, uint32 bits);
extern int ai_numaddrspaces(si_t *sih);
extern uint32 ai_addrspace(si_t *sih, uint spidx, uint baidx);
extern uint32 ai_addrspacesize(si_t *sih, uint spidx, uint baidx);
extern uint ai_wrap_reg(si_t *sih, uint32 offset, uint32 mask, uint32 val);
extern void ai_update_backplane_timeouts(si_t *sih, bool enable, uint32 timeout, uint32 cid);
extern uint32 ai_clear_backplane_to(si_t *sih);
extern uint ai_num_slaveports(si_t *sih, uint coreidx);

#if defined(AXI_TIMEOUTS)
extern uint32 ai_clear_backplane_to_per_core(si_t *sih, uint coreid, uint coreunit, void * wrap);
#endif /* AXI_TIMEOUTS */

#if defined(BCMDBG)
extern void ai_view(si_t *sih, bool verbose);
extern void ai_viewall(si_t *sih, bool verbose);
#endif

#if defined(BCMDBG) || defined(BCMDBG_PHYDUMP)
extern void ai_dump_erom(si_t *sih, struct bcmstrbuf *b, uint page);
extern void ai_dumpregs(si_t *sih, struct bcmstrbuf *b);
#endif

extern bool ai_check_enable_backplane_log(si_t *sih);
extern void ai_prevent_pcie_starvation(si_t *sih);

#ifndef SOCI_NCI_BUS
#define nci_uninit(a) do {} while (0)
#define nci_scan(a) (0)
#define nci_init(a, b, c) (NULL)
#define nci_dump_erom(a, b, c) do {} while (0)
#define nci_setcore(a, b, c) (NULL)
#define nci_setcoreidx(a, b) (NULL)
#define nci_setcoreidx_wrap(a, b, c) (NULL)
#define nci_findcoreidx(a, b, c) (0)
#define nci_numcoreunits(a, b) (0)
#define nci_corereg_addr(a, b, c) (NULL)
#define nci_corereg(a, b, c, d, e) (0)
#define nci_corerev_minor(a) (0)
#define nci_corerev(a) (0)
#define nci_corevendor(a) (0)
#define nci_get_wrap_reg(a, b, c, d) (0)
#define nci_core_reset(a, b, c) do {} while (0)
#define nci_core_disable(a, b) do {} while (0)
#define nci_iscoreup(a) (FALSE)
#define nci_coreid(a, b) (0)
#define nci_flag(a) (0)
#define nci_flag_alt(a) (0)
#define nci_setint(a, b) do {} while (0)
#define nci_numaddrspaces(a) (0)
#define nci_addrspace(a, b, c) (0)
#define nci_addrspacesize(a, b, c) (0)
#define nci_core_cflags(a, b, c) (0)
#define nci_core_cflags_wo(a, b, c) do {} while (0)
#define nci_core_sflags(a, b, c) (0)
#define nci_num_slaveports(a, b) (0)
#if defined(BCMDBG) || defined(BCMDBG_PHYDUMP)
#define nci_dumpregs(a, b) do {} while (0)
#endif
#if defined(BCMDBG)
#define nci_view(a, b) do {} while (0)
#define nci_viewall(a, b) do {} while (0)
#endif
#define nci_get_nth_wrapper(a, b) (0)
#define nci_get_nth_slave_wrapper(a, b) (0)
#define nci_get_axi_addr(a, b, c) (0)
#define nci_get_core_baaddr(a, b, c) (0)
#define nci_clear_backplane_to(a) (0)
#define nci_clear_backplane_to_per_core(a, b, c) (0)
#define nci_wrapper_get_last_error(a, b, c, d, e, f) do {} while (0)
#define nci_get_axi_timeout_reg() (0)
#define nci_update_backplane_timeouts(a, b, c, d)
#define nci_is_backplane_logs_enabled() (FALSE)
#define nci_get_curmap(a, b, c) (0)
#endif /* SOCI_NCI_BUS */

#endif	/* _siutils_priv_h_ */
