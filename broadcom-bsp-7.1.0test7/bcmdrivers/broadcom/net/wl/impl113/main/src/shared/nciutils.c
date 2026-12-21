/*
 * Misc utility routines for accessing chip-specific features
 * of the BOOKER NCI (non coherent interconnect) based Broadcom chips.
 * Note: this file is used for both dongle and DHD builds.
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
 * $Id: $
 */

#include <typedefs.h>
#include <bcmdefs.h>
#include <sbchipc.h>
#include <pcicfg.h>
#include <pcie_core.h>
#include <hndsoc.h>
#include "siutils_priv.h"
#include <nci.h>
#include <bcmdevs.h>
#include <oobr_regs.h>
#include <bcmutils.h>
#include <hndgic.h>
#include <bcm_pcie_bar.h>
#include <bcm_uma.h>

/* AXI NI wrappers: AMNI/ASNI layout and embedded IDM; AXI error path constants */

#define IDM_ERRSTATUS_ILLEGAL_ADDR_DECODE	13
#define IDM_ERRSTATUS_SLAVE_ERROR_RESP		18
#define IDM_ERRSTATUS_INTERNAL_TIMEOUT		20

#define IDM_ERRSTATUS_ERROR_VALID		(1u << 30)
#define IDM_ERRSTATUS_ERR_ADDR_VALID		(1u << 31)
#define IDM_ERRSTATUS_UNCORRECTED_ERR		(1u << 29)
#define IDM_ERRSTATUS_SECOND_ERR		(1u << 27)
#define IDM_ERRSTATUS_MISC_ERROR		(1u << 26)
#define IDM_ERRSTATUS_ERROR_CODE_MASK		0xff

#define IDM_ERRCTLR_ENABLE			(1u << 0)
#define IDM_ERRCTLR_BUS			(1u << 1)
#define IDM_ERRCTLR_UE			(1u << 2)

static const char *nci_axi_err_str[] = {
	"AXI Decode Err",
	"AXI Slave Err",
	"AXI Timeout"
};

#define NCI_TYPE_STR_DECODE_ERR		0
#define NCI_TYPE_STR_SLAVE_ERR		1
#define NCI_TYPE_STR_TIMEOUT		2

#define NI_IDM_RESET_ENTRY		0x1
#define NCI_SPINWAIT_TIMEOUT		(500 * 10)

#define IDM_RESET_ACC_IRQ_MASK		(1 << 0)	/* Error interrupt when wrapper in reset */
#define IDM_ERR_IRQ_MASK		(1 << 2)	/* Error detection event mask */
#define IDM_TD_IRQ_MASK			(1 << 3)	/* Timeout detection event mask */

typedef volatile struct idm_regs {
	uint32 idm_device_id;
	uint32 idm_config;
	uint32 idm_errctlr;
	uint32 PAD[1];
	uint32 idm_errstatus;
	uint32 idm_erraddr_lsb;
	uint32 idm_erraddr_msb;
	uint32 PAD[3];
	uint32 idm_errmisc0;
	uint32 idm_errmisc1;
	uint32 idm_access_control;
	uint32 idm_access_status;
	uint32 idm_access_readid;
	uint32 idm_access_writeid;
	uint32 idm_reset_control;
	uint32 idm_reset_status;
	uint32 idm_reset_readid;
	uint32 idm_reset_writeid;
	uint32 idm_timeout_control;
	uint32 idm_timeout_value;
	uint32 idm_interrupt_status;
	uint32 idm_interrupt_mask;
	uint32 idm_errstatus_ns;
	uint32 idm_erraddr_lsb_ns;
	uint32 idm_erraddr_msb_ns;
	uint32 PAD[3];
	uint32 idm_errmisc0_ns;
	uint32 idm_errmisc1_ns;
	uint32 PAD[1];
	uint32 idm_access_status_ns;
	uint32 idm_access_readid_ns;
	uint32 idm_access_writeid_ns;
	uint32 PAD[1];
	uint32 idm_reset_status_ns;
	uint32 idm_reset_readid_ns;
	uint32 idm_reset_writeid_ns;
	uint32 PAD[2];
	uint32 idm_interrupt_status_ns;
	uint32 idm_interrupt_mask_ns;
} idm_regs_t;

typedef volatile struct asni_regs {
	uint32 node_type;
	uint32 node_info;
	uint32 secr_acc;
	uint32 pmusela;
	uint32 pmuselb;
	uint32 PAD[11];
	uint32 node_feat;
	uint32 bursplt;
	uint32 addr_remap;
	uint32 PAD[13];
	uint32 sildbg;
	uint32 qosctl;
	uint32 wdatthrs;
	uint32 arqosovr;
	uint32 awqosovr;
	uint32 atqosot;
	uint32 arqosot;
	uint32 awqosot;
	uint32 axqosot;
	uint32 qosrdpk;
	uint32 qosrdbur;
	uint32 qosrdavg;
	uint32 qoswrpk;
	uint32 qoswrbur;
	uint32 qoswravg;
	uint32 qoscompk;
	uint32 qoscombur;
	uint32 qoscomavg;
	uint32 qosrbbqv;
	uint32 qoswrbqv;
	uint32 qoscombqv;
	uint32 PAD[11];
	idm_regs_t ni;
} asni_regs_t;

typedef volatile struct amni_regs {
	uint32 node_type;
	uint32 node_info;
	uint32 secr_acc;
	uint32 pmusela;
	uint32 pmuselb;
	uint32 PAD[11];
	uint32 node_feat;
	uint32 PAD[15];
	uint32 sildbg;
	uint32 qosacc;
	uint32 PAD[26];
	uint32 interrupt_status;
	uint32 interrupt_mask;
	uint32 interrupt_status_ns;
	uint32 interrupt_mask_ns;
	idm_regs_t ni;
} amni_regs_t;

typedef struct nci_error_container {
	uint32 error_log_status;
	uint32 errlog_lo;
	uint32 errlog_hi;
	uint32 errlog_id;
	uint32 errlog_trans_sts;
	uint32 idm_access_status;
	uint32 idm_access_readid;
	uint32 idm_access_writeid;
	uint32 idm_reset_status;
	uint32 idm_interrupt_status;
	uint32 wrapper_addr;
} nci_error_container_t;

typedef struct nci_error_logger_container {
	void *osh;
	uint32 wrapper;
	volatile idm_regs_t *idm_regs;
	nci_error_container_t *error_cont;
	uint32 error_sts;
	uint16 err_type;
	bool is_master;
	bool is_secure;
	void *sih;
} nci_error_logger_container_t;

#define NCI_BAD_INDEX			-1		/* Bad Index */
#define NCI_EROM_SCAN_MAP_MAX_BYTES	0x4000U		/* Max bytes mapped for EROM1/EROM2 scan */

#define OOBR_BASE_MASK			0x00001FFF	/* Mask to get Base address of OOBR */
#define EROM1_BASE_MASK			0x00000FFF	/* Mask to get Base address of EROM1 */
/* Core Info */
#define COREINFO_COREID_MASK		0x00000FFF	/* Bit-11 to 0 */
#define COREINFO_REV_MASK		0x000FF000	/* Core Rev Mask */
#define COREINFO_REV_SHIFT		12		/* Bit-12 */
#define COREINFO_MFG_MASK		0x00F00000	/* Core Mfg Mask */
#define COREINFO_MFG_SHIFT		20		/* Bit-20 */
#define COREINFO_BPID_MASK		0x07000000	/* 26-24 Gives Backplane ID */
#define COREINFO_BPID_SHIFT		24		/* Bit:26-24 */
#define COREINFO_BPID_FIELD2_MASK	0x10000000	/* Backplaneid[3] = core_info[28] */
#define COREINFO_BPID_FIELD2_SHIFT	28		/* Bit:28 */
#define COREINFO_ISBP_MASK		0x08000000	/* Is Backplane or Bridge */
#define COREINFO_ISBP_SHIFT		27		/* Bit:27 */

/* Interface Config */
#define IC_IFACECNT_MASK		0x0000F000	/* No of Interface Descriptor Mask */
#define IC_IFACECNT_SHIFT		12		/* Bit-12 */
#define IC_IFACEOFFSET_MASK		0x00000FFF	/* OFFSET for 1st Interface Descriptor */

/* Interface Descriptor Masks */
#define ID_NODEPTR_MASK			0xFFFFFFF8	/* Master/Slave Network Interface Addr */
#define ID_NODETYPE_MASK		0x00000007	/* 0:Booker 1:IDM 1-0xf:Reserved */
#define ID_WORDOFFSET_MASK		0xF0000000	/* WordOffset to next Iface Desc in EROM2 */
#define ID_WORDOFFSET_SHIFT		28		/* WordOffset bits 31-28 */
#define ID_CORETYPE_MASK		0x08000000	/* CORE belongs to OOBR(0) or EROM(1) */
#define ID_CORETYPE_SHIFT		27		/* Bit-27 */
#define ID_MI_MASK			0x04000000	/* 0: Slave Interface, 1:Master Interface */
#define ID_MI_SHIFT			26		/* Bit-26 */
#define ID_NADDR_MASK			0x03000000	/* No of Slave Address Regions */
#define ID_NADDR_SHIFT			24		/* Bit:25-24 */
#define ID_BPID_MASK			0x00F00000	/* Give Backplane ID */
#define ID_BPID_SHIFT			20		/* Bit:20-23 */
#define ID_COREINFOPTR_MASK		0x00001FFF	/* OOBR or EROM Offset */
#define ID_ENDMARKER			0xFFFFFFFF	/* End of EROM Part 2 */

/* Slave Port Address Descriptor Masks */
#define SLAVEPORT_BASE_ADDR_MASK	0xFFFFFF00	/* Bits 31:8 is the base address */
#define SLAVEPORT_BOUND_ADDR_MASK	0x00000040	/* Addr is not 2^n and with bound addr */
#define SLAVEPORT_BOUND_ADDR_SHIFT	6		/* Bit-6 */
#define SLAVEPORT_64BIT_ADDR_MASK	0x00000020	/* 64-bit base and bound fields */
#define SLAVEPORT_64BIT_ADDR_SHIFT	5		/* Bit-5 */
#define SLAVEPORT_ADDR_SIZE_MASK	0x0000001F	/* Address Size mask */
#define SLAVEPORT_ADDR_TYPE_BOUND	0x1		/* Bound Addr */
#define SLAVEPORT_ADDR_TYPE_64		0x2		/* 64-Bit Addr */
#define SLAVEPORT_ADDR_MIN_SHIFT	0x8
#define SLAVEPORT_ADDR_SIZE(adesc)	(1u << ((adesc & SLAVEPORT_ADDR_SIZE_MASK) + \
			SLAVEPORT_ADDR_MIN_SHIFT))

#define NCI_DEFAULT_CORE_UNIT		(0)

#define GET_OOBR_BASE(erom2base)	((erom2base) & ~OOBR_BASE_MASK)
#define GET_EROM1_BASE(erom2base)	((erom2base) & ~EROM1_BASE_MASK)
#define CORE_ID(core_info)		((core_info) & COREINFO_COREID_MASK)
#define GET_INFACECNT(iface_cfg)	(((iface_cfg) & IC_IFACECNT_MASK) >> IC_IFACECNT_SHIFT)
#define GET_NODEPTR(iface_desc_0)	((iface_desc_0) & ID_NODEPTR_MASK)
#define GET_NODETYPE(iface_desc_0)	((iface_desc_0) & ID_NODETYPE_MASK)
#define GET_WORDOFFSET(iface_desc_1)	(((iface_desc_1) & ID_WORDOFFSET_MASK) \
					>> ID_WORDOFFSET_SHIFT)
#define IS_MASTER(iface_desc_1)		(((iface_desc_1) & ID_MI_MASK) >> ID_MI_SHIFT)
#define GET_CORETYPE(iface_desc_1)	(((iface_desc_1) & ID_CORETYPE_MASK) >> ID_CORETYPE_SHIFT)
#define NCI_CORETYPE_OOBR		(0)	/* DMP in OOBR */
#define NCI_CORETYPE_EROM		(1)	/* DMP in EROM1 (below EROM2) */
#define GET_NUM_ADDR_REG(iface_desc_1)	(((iface_desc_1) & ID_NADDR_MASK) >> ID_NADDR_SHIFT)
#define GET_COREOFFSET(iface_desc_1)	((iface_desc_1) & ID_COREINFOPTR_MASK)
#define ADDR_SIZE(sz)			((1u << ((sz) + 8u)) - 1u)

#define CORE_REV(core_info)		((core_info) & COREINFO_REV_MASK) >> COREINFO_REV_SHIFT
#define CORE_MFG(core_info)		((core_info) & COREINFO_MFG_MASK) >> COREINFO_MFG_SHIFT

/* BITs [2-0] is from core_info[26:24] & BIT[3] is from core_info[28] */
#define COREINFO_BPID(core_info)	((((core_info) & COREINFO_BPID_MASK) >> \
						COREINFO_BPID_SHIFT) | \
						((((core_info) & COREINFO_BPID_FIELD2_MASK) >> \
						COREINFO_BPID_FIELD2_SHIFT) << 3u))

#define IS_BACKPLANE(core_info)		(((core_info) & COREINFO_ISBP_MASK) >> COREINFO_ISBP_SHIFT)
#define ID_BPID(iface_desc_1)		(((iface_desc_1) & ID_BPID_MASK) >> ID_BPID_SHIFT)
#define IS_BACKPLANE_ID_SAME(core_info, iface_desc_1) \
					(COREINFO_BPID((core_info)) == ID_BPID((iface_desc_1)))

#define NCI_IS_INTERFACE_ERR_DUMP_ENAB(ifdesc) \
	((ifdesc)->node_type == NODE_TYPE_BOOKER && ((ifdesc)->node_ptr))

#define NCI_WORD_SIZE			(4)
#define OOBR_CORE_SIZE			OOBR_CORE_REG_STRIDE
#define OOBR_CORE0_OFFSET		OOBR_CORE_REG0_OFF
#define OOBR_COREINFO_OFFSET		(OFFSETOF(oobr_core_reg_t, dmp.coreinfo))

#define NCI_ADDR2NUM(addr)		((uintptr)(addr))
#define NCI_ADD_NUM(addr, size)		(NCI_ADDR2NUM(addr) + (size))
#define NCI_SUB_NUM(addr, size)		(NCI_ADDR2NUM(addr) - (size))
#ifdef DONGLEBUILD
#define NCI_ADD_ADDR(addr, size)	((uint32*)REG_MAP(NCI_ADD_NUM((addr), (size)), 0))
#define NCI_SUB_ADDR(addr, size)	((uint32*)REG_MAP(NCI_SUB_NUM((addr), (size)), 0))
#else /* !DONGLEBUILD */
#define NCI_ADD_ADDR(addr, size)	((uint32*)(NCI_ADD_NUM((addr), (size))))
#define NCI_SUB_ADDR(addr, size)	((uint32*)(NCI_SUB_NUM((addr), (size))))
#endif /* DONGLEBUILD */
#define NCI_INC_ADDR(addr, size)	((addr) = NCI_ADD_ADDR((addr), (size)))
#define NCI_DEC_ADDR(addr, size)	((addr) = NCI_SUB_ADDR((addr), (size)))

#define NODE_TYPE_BOOKER		0x0
#define NODE_TYPE_NIC400		0x1

/* Core's Backplane ID's */
#define BP_BOOKER			0x0
#define BP_WL_PMNI			0x2
#define BP_SCAN_PMNI			0x7
#define BP_SAQM_PMNI			0x8

/* BOOKER NCI LOG LEVEL */
#define NCI_LOG_LEVEL_ERROR		0x1
#define NCI_LOG_LEVEL_TRACE		0x2
#define NCI_LOG_LEVEL_INFO		0x4
#define NCI_LOG_LEVEL_PRINT		0x8

#ifndef NCI_DEFAULT_LOG_LEVEL
#define NCI_DEFAULT_LOG_LEVEL	(NCI_LOG_LEVEL_ERROR | NCI_LOG_LEVEL_PRINT)
#endif /* NCI_DEFAULT_LOG_LEVEL */

uint32 nci_log_level = NCI_DEFAULT_LOG_LEVEL;

#if defined(BCMDBG)
#define NCI_ERROR(args) do { \
		if (nci_log_level & NCI_LOG_LEVEL_ERROR) { printf args; } \
	} while (0u)
#define NCI_TRACE(args) do { \
		if (nci_log_level & NCI_LOG_LEVEL_TRACE) { printf args; } \
	} while (0u)
#define NCI_INFO(args)  do { \
		if (nci_log_level & NCI_LOG_LEVEL_INFO) { printf args; } \
	} while (0u)
#define NCI_PRINT(args) do { \
		if (nci_log_level & NCI_LOG_LEVEL_PRINT) { printf args; } \
	} while (0u)
#else
#define NCI_ERROR(args)
#define NCI_TRACE(args)
#define NCI_INFO(args)
#define NCI_PRINT(args)
#endif /* BCMDBG */

#define NCI_EROM_WORD_SIZEOF		4
#define NCI_REGS_PER_CORE		2

#define NCI_EROM1_LEN(erom2base)	(erom2base - GET_EROM1_BASE(erom2base))
#define NCI_NONOOBR_CORES(erom2base)	NCI_EROM1_LEN(erom2base) \
						/(NCI_REGS_PER_CORE * NCI_EROM_WORD_SIZEOF)

typedef struct slave_port {
	uint32		adesc;		/**< Address Descriptor 0 */
	uint32		addrl;		/**< Lower Base */
	uint32		addrh;		/**< Upper Base */
	uint32		extaddrl;	/**< Lower Bound */
	uint32		extaddrh;	/**< Ubber Bound */
} slave_port_t;

typedef struct interface_desc {
	slave_port_t	*sp;		/**< Slave Port Addr 0-3 */

	uint32		iface_desc_0;	/**< Interface-0 Descriptor Word0 */
	/* If Node Type 0-Booker xMNI/xSNI address. If Node Type 1-DMP wrapper Address */
	uint32		node_ptr;	/**< Core's Node pointer */

	uint32		iface_desc_1;	/**< Interface Descriptor Word1 */
	uint8		num_addr_reg;	/**< Number of Slave Port Addr (Valid only if master=0) */

	uint8           oobr_core : 1;	/**< 1:OOBR 0:NON-OOBR */
	uint8		master : 1;	/**< 1:Master 0:Slave */
	uint8		is_booker : 1;	/**< 1:TRUE 0:FALSE */
	uint8		is_nic400 : 1;	/**< 1:TRUE 0:FALSE */
	uint8		is_pmni : 1;	/**< APB/PMNI 1:TRUE 0:FALSE */
	uint8		is_axi : 1;	/**< 1:TRUE 0:FALSE */
	uint8		is_shared_pmni : 1;	/**< Set if PMNI is shared */
	uint8		is_shared_mac2 : 1;	/**< Set if it is shared MAC2 interface */

	uint8		node_type;	/**< 0:Booker , 1:IDM Wrapper, 2-0xf: Reserved */
} interface_desc_t;

typedef struct nci_cores {
	void		*regs;
	/* 2:0-Node type (0-booker,1-IDM Wrapper) 31:3-Interconnect register space */
	interface_desc_t *desc;		/**< Interface & Address Descriptors */
	/*
	 * 11:0-CoreID, 19:12-RevID 23:20-MFG 26:24-Backplane ID if
	 * bit 27 is 1 (Core is Backplane or Bridge )
	 */
	uint32		coreinfo;	/**< CoreInfo of each core */
	/*
	 * 11:0 - Offosewt of 1st Interface desc in EROM 15:12 - No.
	 * of interfaces attachedto this core
	 */
	uint32		iface_cfg;	/**< Interface config Reg */
	uint32		dmp_regs_off;	/**< WA offset of dmp_reg_t block */
	uint32		coreid;		/**< id of each core */
	uint8		coreunit;	/**< Unit differentiate same coreids */
	uint8		iface_cnt;	/**< no of Interface connected to each core */
	uint8		domain;		/**< power domain number, 0xff means its in AAON domain */
	uint8		PAD;
} nci_cores_t;

typedef struct nci_info {
	void		*osh;		/**< osl os handle */
	nci_cores_t	*cores;		/**< Cores Parsed */
	uint32		cc_erom2base;	/**< Base of EROM2 from ChipCommon */
	uma_window_t	*erom1_window;	/**< EROM1 region (DMP for non-OOBR cores) */
	uma_window_t	*erom2_window;	/**< EROM2 window */
	uma_window_t	*oobr_window;	/**< OOBR window */
	uint16		bustype;	/**< SI_BUS, PCI_BUS */
	uint8		max_cores;	/**< # Max cores indicated by Register */
	uint8		num_cores;	/**< # discovered cores */
	uint8		refcnt;		/**< Allocation reference count  */
	uint8		scan_done;	/**< Set to TRUE when erom scan is done. */
	uint8		ooba2spi_shift; /**< Shift bits of ooba to spi */
	uint8		PAD;
	uint32		exp_next_oobr_offset;
} nci_info_t;

#ifdef _RTE_
static nci_info_t *knci_info = NULL;
#endif /* _RTE_ */

/*
 * Description : This function will search for a CORE with matching 'core_id' and mismatching
 * 'wordoffset', if found then increments 'coreunit' by 1.
 */
/* TODO: Need to understand this. */
static int
BCMATTACHFN(nci_get_coreunit)(nci_cores_t *cores, uint32 numcores, uint core_id,
	uint32 iface_desc_1)
{
	uint32 core_idx;
	uint32 coreunit = NCI_DEFAULT_CORE_UNIT;

	for (core_idx = 0u; core_idx < numcores; core_idx++) {
		if ((cores[core_idx].coreid == core_id) &&
			(!cores[core_idx].desc ||
			(GET_COREOFFSET(cores[core_idx].desc->iface_desc_1) !=
			GET_COREOFFSET(iface_desc_1)))) {
			coreunit = cores[core_idx].coreunit + 1;
		}
	}

	return coreunit;
}

/*
 * OOBR Region
	+-------------------------------+
	+				+
	+	OOBR with EROM Data	+
	+				+
	+-------------------------------+
	+				+
	+	EROM1			+
	+				+
	+-------------------------------+  --> ChipCommon.EROMBASE
	+				+
	+	EROM2			+
	+				+
	+-------------------------------+
*/

/**
 * Read OOBR capability registers; fill total core and interrupt limits.
 *
 * @param sih		SI handle.
 * @param max_cores	Total cores (non-OOBR + OOBR).
 * @param max_intrs	Max interrupts from capability fields.
 * @return		TRUE on success.
 */
static bool
BCMATTACHFN(nci_read_capabilities)(si_t *sih, uint *max_cores, uint *max_intrs)
{
	nci_info_t *nci = SI_INFO(sih)->nci_info;
	uint32 num_nonoobr_cores, num_oobr_cores, num_oobr_intrs;
	uint32 cap[2];

	num_nonoobr_cores = NCI_NONOOBR_CORES(nci->cc_erom2base);
	if (num_nonoobr_cores == 0) {
		NCI_ERROR(("%s: Invalid Number of non-OOBR cores %d\n",
			__FUNCTION__, num_nonoobr_cores));
		return FALSE;
	}

	uma_read_na(nci->oobr_window, oobr_reg_t, capability, cap, sizeof(cap));

	num_oobr_cores = cap[0] & OOBR_CAP_CORECNT_MASK;
	if (num_oobr_cores == 0) {
		NCI_ERROR(("%s: Invalid Number of OOBR cores %d\n",
			__FUNCTION__, num_oobr_cores));
		return FALSE;
	}
	ASSERT(num_oobr_cores <= OOBR_CAP_CORECNT_MAX);

	num_oobr_intrs = BCM_GBF(cap[0], OOBR_CAP_MAX_INT2CORE_3_0);
	num_oobr_intrs += (BCM_GBF(cap[1], OOBR_CAP2_MAX_INT2CORE_4) <<
		OOBR_CAP_MAX_INT2CORE_3_0_BITS);

	NCI_ERROR(("%s: cores %d interrupts %d\n",
		__FUNCTION__, num_oobr_cores + num_nonoobr_cores, num_oobr_intrs));

	*max_cores = num_oobr_cores + num_nonoobr_cores;
	*max_intrs = num_oobr_intrs;
	return TRUE;
}

/**
 * Initialize NCI
 *
 * @param sih		SI handle.
 * @param cc		ChipCommon registers.
 * @param bustype	Bus type.
 * @return		nci_info_t on success, NULL on failure.
 */
void*
BCMATTACHFN(nci_init)(si_t *sih, chipcregs_t *cc, uint bustype)
{
	si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci;
	uint total_cores = 0, max_intrs = 0;

	sii->numcores = 0;

	if (bustype != SI_BUS && bustype != PCI_BUS) {
		NCI_ERROR(("%s: invalid bustype %u\n", __FUNCTION__, bustype));
		ASSERT(0);
		return NULL;
	}

#ifdef _RTE_
	if (knci_info) {
		knci_info->refcnt++;
		NCI_ERROR(("%s: nci=0x%p end\n", __FUNCTION__, knci_info));
		return knci_info;
	}
#endif /* _RTE_ */

	nci = MALLOCZ(sii->osh, sizeof(nci_info_t));
	if (nci == NULL) {
		NCI_ERROR(("%s: MALLOCZ nci_info_t failed\n", __FUNCTION__));
		return NULL;
	}
	sii->nci_info = nci;

	nci->osh = sii->osh;
	nci->bustype = bustype;
	nci->refcnt++;

	nci->cc_erom2base = GET_NODEPTR(R_REG(nci->osh, &cc->eromptr));
	if (nci->osh && (OSL_SLICE(nci->osh) == 1)) {
		nci->cc_erom2base |= SI_SLICE1_ADDR_OFFSET;
	}

	if (nci->bustype == PCI_BUS) {
		/* On PCIe, the current wrapper is the next core after the CC. */
		sii->curwrap = (void *)((uintptr)cc + SI_CORE_SIZE);
	}

	/* Create a UMA window for accessing the OOBR core registers */
	nci->oobr_window = uma_window_create_ex(nci->osh,
		GET_OOBR_BASE(nci->cc_erom2base),
		OOBR_CORE0_OFFSET + OOBR_CAP_CORECNT_MAX * OOBR_CORE_SIZE, sizeof(uint32),
		UMA_CHANNEL(0), UMA_SUBCHANNEL_ANY, UMA_WINDOW_FLAG_PCIE_USE_SHARED_BAR,
		oobr_reg_t, "NCI_OOBR");
	if (nci->oobr_window == NULL) {
		ASSERT(0);
		goto fail;
	}

	nci_read_capabilities(sih, &total_cores, &max_intrs);
	if (total_cores == 0 || max_intrs == 0) {
		NCI_ERROR(("%s: nci_read_capabilities failed\n", __FUNCTION__));
		goto fail;
	}
	nci->max_cores = total_cores;

	/* Only dongle needs ooba to spi shift */
#if defined(DONGLEBUILD_MULTISLICE)
	ASSERT(max_intrs > SI_NUM_CMN_INTR);
	max_intrs -= SI_NUM_CMN_INTR;
	ASSERT(!(max_intrs % 2)); // MULTISLICE
	if (nci->osh && (OSL_SLICE(nci->osh) == 1)) {
		nci->ooba2spi_shift = (max_intrs >> 1); // MULTISLICE
	} else {
		nci->ooba2spi_shift = 0;
	}
#endif

	NCI_PRINT(("%s: nci->max_cores %d nci->ooba2spi_shift %d\n", __FUNCTION__,
		nci->max_cores, nci->ooba2spi_shift));

	nci->cores = MALLOCZ(nci->osh, sizeof(nci_cores_t) * nci->max_cores);
	if (nci->cores == NULL) {
		NCI_ERROR(("%s: MALLOCZ cores failed\n", __FUNCTION__));
		goto fail;
	}

#ifdef _RTE_
	knci_info = nci;
#endif /* _RTE_ */

	return nci;

fail:
	nci_uninit(nci);
	return NULL;
}

/**
 * Uninitialize NCI
 *
 * @param ctx		nci_info_t pointer.
 */
void
BCMATTACHFN(nci_uninit)(void *ctx)
{
	nci_info_t *nci = (nci_info_t *)ctx;
	uint8 core_idx, desc_idx;
	interface_desc_t *desc;
	nci_cores_t *cores;
	slave_port_t *sp;
	if (nci == NULL) {
		return;
	}

	nci->refcnt--;

#ifdef _RTE_
	if (nci->refcnt != 0) {
		return;
	}
#endif /* _RTE_ */

	cores = nci->cores;
	if (cores == NULL) {
		goto end;
	}

	for (core_idx = 0; core_idx < nci->num_cores; core_idx++) {
		desc = cores[core_idx].desc;
		if (desc == NULL) {
			continue;
		}

		for (desc_idx = 0; desc_idx < cores[core_idx].iface_cnt; desc_idx++) {
			sp = desc[desc_idx].sp;
			if (sp) {
				MFREE(nci->osh, sp, (sizeof(*sp) * desc[desc_idx].num_addr_reg));
			}
		}
		MFREE(nci->osh, desc, (sizeof(*desc) * cores[core_idx].iface_cnt));
	}
	MFREE(nci->osh, cores, sizeof(*cores) * nci->max_cores);

end:
	if (nci->oobr_window != NULL) {
		uma_window_destroy(nci->oobr_window);
	}
	if (nci->erom1_window != NULL) {
		uma_window_destroy(nci->erom1_window);
	}
	if (nci->erom2_window != NULL) {
		uma_window_destroy(nci->erom2_window);
	}

#ifdef _RTE_
	knci_info = NULL;
#endif /* _RTE_ */

	MFREE(nci->osh, nci, sizeof(*nci));
}

/**
 * Function : nci_save_iface1_reg
 * Description : Interface1 Descriptor is obtained from the Reg and saved in
 * Internal data structures 'nci->cores'.
 *
 * @paramter[in]
 * @desc : Descriptor of Core which needs to be updated with obtained Interface1 Descriptor.
 * @iface_desc_1 : Obtained Interface1 Descriptor.
 *
 * Return : Void
 */
static void
BCMATTACHFN(nci_save_iface1_reg)(si_t *sih, interface_desc_t *desc, uint32 iface_desc_1,
	uint32 erom2_wa)
{
	si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	uint8 bpid, apb_start, apb_end;

	/*
	 * From EROM Interface_Desc_1->coretype == 0:OOBR 1:NON-OOBR.
	 * For coding convenience we will save this in negated form
	 * i.e. 1:OOBR 0:NON-OOBR
	 */
	desc->oobr_core = (GET_CORETYPE(iface_desc_1) == NCI_CORETYPE_OOBR);

	desc->master = IS_MASTER(iface_desc_1);

	desc->iface_desc_1 = iface_desc_1;
	desc->num_addr_reg = GET_NUM_ADDR_REG(iface_desc_1);
	if (desc->master) {
		if (desc->num_addr_reg) {
			NCI_ERROR(("%s: Master NODEPTR Addresses is not zero "
				"i.e. %d\n", __FUNCTION__, GET_NUM_ADDR_REG(iface_desc_1)));
			ASSERT(0);
		}
	} else {
		/* SLAVE 'NumAddressRegion' one less than actual slave ports, so increment by 1
		 * if WORDOFFSET bigger then 1.
		 * In the last slave descriptor, WORDOFFSET is 0 and NUM_ADDR_REG is 0,
		 * increment by 1 if the next dword is not ID_ENDMARKER (0xFFFFFFFF).
		 */
		if (GET_WORDOFFSET(desc->iface_desc_1) > 1) {
			desc->num_addr_reg++;
		} else if (GET_WORDOFFSET(desc->iface_desc_1) == 0) {
			uint32 adesc = uma_read32_wa(nci->erom2_window, erom2_wa);
			if (adesc != ID_ENDMARKER) {
				desc->num_addr_reg++;
			}
		}
	}

	bpid = ID_BPID(desc->iface_desc_1);
	desc->is_booker = 0;
	desc->is_nic400 = 0;
	desc->is_pmni = 0;
	desc->is_axi = 0;
	desc->is_shared_mac2 = 0;

	apb_start = BP_WL_PMNI;
	apb_end = BP_SAQM_PMNI;

	if (bpid == BP_BOOKER) {
		desc->is_axi = 1;
		desc->is_booker = 1;
	}

	if (bpid == BP_SCAN_PMNI) {
		desc->is_axi = 1;
		desc->is_booker = 1;
		desc->is_shared_mac2 = 1;
	}

	if (!desc->master && ((bpid >= apb_start) && (bpid <= apb_end))) {
		desc->is_pmni = 1;
	}

	NCI_INFO(("\t%s: %s InterfaceDesc:%#x WordOffset=%#x "
		"NoAddrReg=%#x %s_Offset=%#x BackplaneID=%u\n",
		__FUNCTION__, desc->master?"Master":"Slave", desc->iface_desc_1,
		GET_WORDOFFSET(desc->iface_desc_1),
		desc->num_addr_reg, desc->oobr_core?"OOBR":"EROM1",
		GET_COREOFFSET(desc->iface_desc_1),
		(uint)bpid));
}

/**
 * Function : nci_save_slaveport_addr
 * Description : All Slave Port Addr of Interface Descriptor are saved.
 *
 * @paramter[in]
 * @nci : This is 'nci_info_t' data structure, where all EROM parsed Cores are saved
 * @desc : Current Interface Descriptor.
 * @erom2_wa : Window offset in EROM2 to first address descriptor dword.
 *
 * Return : Next EROM2 window offset after slave port descriptors. On allocation failure, 0.
 */

static uint32
BCMATTACHFN(nci_save_slaveport_addr)(nci_info_t *nci, interface_desc_t *desc, uint32 erom2_wa)
{
	slave_port_t *sp;
	uint32 adesc;
	uint32 sz;
	uint32 addr_idx;

	/* Allocate 'NumAddressRegion' of Slave Port */
	if ((desc->sp = (slave_port_t *)MALLOCZ(
		nci->osh, (sizeof(*sp) * desc->num_addr_reg))) == NULL) {
		NCI_ERROR(("\t%s: Memory Allocation failed for Slave Port\n", __FUNCTION__));
		return 0;
	}

	sp = desc->sp;
	/* Slave Port Addrs Desc */
	for (addr_idx = 0; addr_idx < desc->num_addr_reg; addr_idx++) {
		adesc = uma_read32_wa(nci->erom2_window, erom2_wa);
		erom2_wa += NCI_WORD_SIZE;
		sp[addr_idx].adesc = adesc;

		sp[addr_idx].addrl = adesc & SLAVEPORT_BASE_ADDR_MASK;
		if (adesc & SLAVEPORT_64BIT_ADDR_MASK) {
			sp[addr_idx].addrh = uma_read32_wa(nci->erom2_window, erom2_wa);
			erom2_wa += NCI_WORD_SIZE;
			sp[addr_idx].extaddrl = uma_read32_wa(nci->erom2_window, erom2_wa);
			erom2_wa += NCI_WORD_SIZE;
			sp[addr_idx].extaddrh = uma_read32_wa(nci->erom2_window, erom2_wa);
			erom2_wa += NCI_WORD_SIZE;
			NCI_TRACE(("\t%s: SlavePortAddr[%#x]:0x%08x al=0x%08x "
				"ah=0x%08x extal=0x%08x extah=0x%08x\n", __FUNCTION__,
				addr_idx, adesc,
				sp[addr_idx].addrl, sp[addr_idx].addrh, sp[addr_idx].extaddrl,
				sp[addr_idx].extaddrh));
			}
		else if (adesc & SLAVEPORT_BOUND_ADDR_MASK) {
			sp[addr_idx].addrh = uma_read32_wa(nci->erom2_window, erom2_wa);
			erom2_wa += NCI_WORD_SIZE;
			NCI_TRACE(("\t%s: SlavePortAddr[%#x]:0x%08x al=0x%08x "
				"ah=0x%08x\n", __FUNCTION__, addr_idx, adesc, sp[addr_idx].addrl,
				sp[addr_idx].addrh));
		} else {
			sz = adesc & SLAVEPORT_ADDR_SIZE_MASK;
			sp[addr_idx].addrh = sp[addr_idx].addrl + ADDR_SIZE(sz);
			NCI_TRACE(("\t%s: SlavePortAddr[%#x]:0x%08x al=0x%08x "
				"ah=0x%08x sz=0x%08x\n", __FUNCTION__,
				addr_idx, adesc, sp[addr_idx].addrl,
				sp[addr_idx].addrh, sz));
		}
	}

	return erom2_wa;
}

#if defined(BCMDBG)

typedef struct hnd_core_name_s {
	char	*name;
	uint32	id;
} hnd_core_name_t;
static hnd_core_name_t hnd_core_name[] = {
	{"APB_BRIDGE",	APB_BRIDGE_ID},		/* APB Bridge 0, 1, etc. */
	{"NODEV",	NODEV_CORE_ID},		/* Invalid coreid */
	{"CC",		CC_CORE_ID},		/* chipcommon core */
	{"ILINE20",	ILINE20_CORE_ID},	/* iline20 core */
	{"SRAM",	SRAM_CORE_ID},		/* sram core */
	{"SDRAM",	SDRAM_CORE_ID},		/* sdram core */
	{"PCI",		PCI_CORE_ID},		/* pci core */
	{"ENET",	ENET_CORE_ID},		/* enet mac core */
	{"CODEC",	CODEC_CORE_ID},		/* v90 codec core */
	{"USB",		USB_CORE_ID},		/* usb 1.1 host/device core */
	{"ADSL",	ADSL_CORE_ID},		/* ADSL core */
	{"ILINE100",	ILINE100_CORE_ID},	/* iline100 core */
	{"IPSEC",	IPSEC_CORE_ID},		/* ipsec core */
	{"UTOPIA",	UTOPIA_CORE_ID},	/* utopia core */
	{"PCMCIA",	PCMCIA_CORE_ID},	/* pcmcia core */
	{"SOCRAM",	SOCRAM_CORE_ID},	/* internal memory core */
	{"MEMC",	MEMC_CORE_ID},		/* memc sdram core */
	{"OFDM",	OFDM_CORE_ID},		/* OFDM phy core */
	{"EXTIF",	EXTIF_CORE_ID},		/* external interface core */
	{"D11",		D11_CORE_ID},		/* 802.11 MAC core */
	{"APHY",	APHY_CORE_ID},		/* 802.11a phy core */
	{"BPHY",	BPHY_CORE_ID},		/* 802.11b phy core */
	{"GPHY",	GPHY_CORE_ID},		/* 802.11g phy core */
	{"USB11H",	USB11H_CORE_ID},	/* usb 1.1 host core */
	{"USB11D",	USB11D_CORE_ID},	/* usb 1.1 device core */
	{"USB20H",	USB20H_CORE_ID},	/* usb 2.0 host core */
	{"USB20D",	USB20D_CORE_ID},	/* usb 2.0 device core */
	{"SDIOH",	SDIOH_CORE_ID},		/* sdio host core */
	{"ROBO",	ROBO_CORE_ID},		/* roboswitch core */
	{"ATA100",	ATA100_CORE_ID},	/* parallel ATA core */
	{"SATAXOR",	SATAXOR_CORE_ID},	/* serial ATA & XOR DMA core */
	{"GIGETH",	GIGETH_CORE_ID},	/* gigabit ethernet core */
	{"PCIE",	PCIE_CORE_ID},		/* pci express core */
	{"NPHY",	NPHY_CORE_ID},		/* 802.11n 2x2 phy core */
	{"SRAMC",	SRAMC_CORE_ID},		/* SRAM controller core */
	{"MINIMAC",	MINIMAC_CORE_ID},	/* MINI MAC/phy core */
	{"ARM11",	ARM11_CORE_ID},		/* ARM 1176 core */
	{"LPPHY",	LPPHY_CORE_ID},		/* 802.11a/b/g phy core */
	{"PMU",		PMU_CORE_ID},		/* PMU core */
	{"SSNPHY",	SSNPHY_CORE_ID},	/* 802.11n single-stream phy core */
	{"SDIOD",	SDIOD_CORE_ID},		/* SDIO device core */
	{"HTPHY",	HTPHY_CORE_ID},		/* 802.11n 4x4 phy core */
	{"GMAC",	GMAC_CORE_ID},		/* Gigabit MAC core */
	{"DMEMC",	DMEMC_CORE_ID},		/* DDR1/2 memory controller core */
	{"PCIERC",	PCIERC_CORE_ID},	/* PCIE Root Complex core */
	{"OCP",		OCP_CORE_ID},		/* OCP2OCP bridge core */
	{"SC",		SC_CORE_ID},		/* shared common core */
	{"AHB",		AHB_CORE_ID},		/* OCP2AHB bridge core */
	{"SPIH",	SPIH_CORE_ID},		/* SPI host core */
	{"I2S",		I2S_CORE_ID},		/* I2S core */
	{"DMEMS",	DMEMS_CORE_ID},		/* SDR/DDR1 memory controller core */
	{"SHIM",	DEF_SHIM_COMP},		/* SHIM component in ubus/6362 */
	{"ACPHY",	ACPHY_CORE_ID},		/* Dot11 ACPHY */
	{"PCIE2",	PCIE2_CORE_ID},		/* pci express Gen2 core */
	{"USB30D",	USB30D_CORE_ID},	/* usb 3.0 device core */
	{"GCI",		GCI_CORE_ID},		/* GCI Core */
	{"SR",		SR_CORE_ID},		/* SR_CORE ID */
	{"M2MDMA",	M2MDMA_CORE_ID},	/* memory to memory dma */
	{"CMEM",	CMEM_CORE_ID},		/* CNDS DDR2/3 memory controller */
	{"ARMCA7",	ARMCA7_CORE_ID},	/* ARM CA7 CPU */
	{"SYSMEM",	SYSMEM_CORE_ID},	/* System memory core */
	{"HUB",		HUB_CORE_ID},		/* Hub core ID */
	{"HWA",		HWA_CORE_ID},		/* HWA core ID */
	{"AVS",		AVS_CORE_ID},		/* AVS core ID */
	{"MLC",		MLC_CORE_ID},		/* MLC core ID */
	{"EIB",		EIB_CORE_ID},		/* EIB core ID */
	{"ARMCA53",	ARMCA53_CORE_ID},	/* ARM CA53 CPU */
	{"CCI400",	CCI400_CORE_ID},	/* CCI-400 */
	{"CCI500",	CCI500_CORE_ID},	/* CCI-500 */
	{"RADIODIG",	RADIODIG_CORE_ID},
	{"GPIO_TRACE",	GPIO_TRACE_CORE_ID},
	{"HND_OOBR",	HND_OOBR_CORE_ID},	/* Hnd oob router core ID */
	{"APB_BRIDGE",	APB_BRIDGE_CORE_ID},	/* APB bridge core ID */
	{"AXI",		AXI_CORE_ID},		/* AXI/GPV core ID */
	{"EROM",	EROM_CORE_ID},		/* EROM core ID */
	{"OOB_ROUTER",	OOB_ROUTER_CORE_ID},	/* OOB router core ID */
	{"GIC400",	GIC400_CORE_ID},	/* External GIC400 core ID */
	{"DEF_AI_COMP",	DEF_AI_COMP},		/* Default component */
	{"NS_PCIEG2",	NS_PCIEG2_CORE_ID},	/* PCIE Gen 2 core */
	{"NS_DMA",	NS_DMA_CORE_ID},	/* DMA core */
	{"NS_SDIO3",	NS_SDIO3_CORE_ID},	/* SDIO3 core */
	{"NS_USB20",	NS_USB20_CORE_ID},	/* USB2.0 core */
	{"NS_USB30",	NS_USB30_CORE_ID},	/* USB3.0 core */
	{"NS_A9JTAG",	NS_A9JTAG_CORE_ID},	/* ARM Cortex A9 JTAG core */
	{"NS_DDR23",	NS_DDR23_CORE_ID},	/* Denali DDR2/DDR3 memory controller */
	{"NS_ROM",	NS_ROM_CORE_ID},	/* ROM core */
	{"NS_NAND",	NS_NAND_CORE_ID},	/* NAND flash controller core */
	{"NS_QSPI",	NS_QSPI_CORE_ID},	/* SPI flash controller core */
	{"NS_CCB",	NS_CCB_CORE_ID},	/* ChipcommonB core */
	{"NS_SOCRAM",	NS_SOCRAM_CORE_ID},	/* internal memory core */
	{"ARMCA9",	ARMCA9_CORE_ID},	/* ARM Cortex A9 core (ihost) */
	{"AMEMC",	AMEMC_CORE_ID},		/* ARM Cortex A9 core (ihost) */
	{"ALTA",	ALTA_CORE_ID},		/* DDR1/2 memory controller core */
	{"DDR23_PHY",	DDR23_PHY_CORE_ID},	/* I2S core */
	{NULL,		0x0}
};

static char *
nci_initial_parse_core_name(uint32 coreid)
{
       hnd_core_name_t *core_entry = hnd_core_name;

       for (core_entry = hnd_core_name; core_entry->name; core_entry++) {
               if (core_entry->id == coreid)
                       return core_entry->name;
       }

       return "UNK";
}
#endif

static void
BCMATTACHFN(nci_check_extra_core)(nci_info_t *nci, uint32 erom2_wa_iface1, uint32 *core_idx)
{
	uint32 iface_desc_1;
	nci_cores_t *core;
	uint32 dmp_regs_off = 0;
	uint coreid;
	uint32 offset;
	uint32 core_widx;
	dmp_reg_min_t dmp;

	iface_desc_1 = uma_read32_wa(nci->erom2_window, erom2_wa_iface1);

	/* Get EROM1/OOBR Pointer based on CoreType */
	if (GET_CORETYPE(iface_desc_1) == NCI_CORETYPE_EROM) {
		return;
	}

	offset = GET_COREOFFSET(iface_desc_1);
	if (nci->exp_next_oobr_offset == offset) {
		nci->exp_next_oobr_offset += OOBR_CORE_SIZE;
		return;
	}

	NCI_ERROR(("%s: Parsing core w/o EROM entry off:0x%x exp_off:0x%x\n",
		__FUNCTION__, offset, nci->exp_next_oobr_offset));

	do {
		if (!GOODIDX(nci->num_cores, nci->max_cores)) {
			NCI_ERROR(("%s: core table full (num_cores %u max_cores %u)\n",
				__FUNCTION__, nci->num_cores, nci->max_cores));
			ASSERT(0);
			return;
		}

		core_widx = (nci->exp_next_oobr_offset - OOBR_CORE0_OFFSET -
			OOBR_COREINFO_OFFSET) / OOBR_CORE_SIZE;
		dmp_regs_off = OOBR_WA_CORE_REG(core_widx, dmp);
		uma_read_wa(nci->oobr_window, dmp_regs_off, &dmp, sizeof(dmp));

		*core_idx = nci->num_cores;
		core = &nci->cores[*core_idx];

		if (CORE_ID(dmp.coreinfo) < 0xFF) {
			coreid = CORE_ID(dmp.coreinfo) | EROM_VENDOR_BRCM;
		} else {
			coreid = CORE_ID(dmp.coreinfo);
		}

		/* Get coreunit from previous cores i.e. num_cores */
		core->coreunit = 0;

		core->coreid = coreid;

		/* Increment the num_cores once proper coreunit is known */
		nci->num_cores++;
		ASSERT(nci->num_cores <= nci->max_cores);

		NCI_ERROR(("%s: core_idx:%d OOBR wa %#x\n",
			__FUNCTION__, *core_idx, nci->exp_next_oobr_offset));

		/* Core Info Register */
		core->coreinfo = dmp.coreinfo;

		/* Save dmp_reg_t block base; same semantics as nci_initial_parse. */
		core->dmp_regs_off = dmp_regs_off;

		NCI_ERROR(("%s: COREINFO:%#x CId:%#x CUnit=%#x CRev=%#x"
			"CMfg=%#x (%s)\n", __FUNCTION__, core->coreinfo, core->coreid,
			core->coreunit, CORE_REV(core->coreinfo), CORE_MFG(core->coreinfo),
			nci_initial_parse_core_name(core->coreid)));

		/* Interface Config Register */
		core->iface_cfg = dmp.iface_cfg;
		core->iface_cnt = GET_INFACECNT(dmp.iface_cfg);
		core->desc = NULL;

		NCI_ERROR(("%s: IFACE_CFG:%#x IfaceCnt=%#x IfaceOffset=%#x\n",
			__FUNCTION__, dmp.iface_cfg, core->iface_cnt,
			dmp.iface_cfg & IC_IFACEOFFSET_MASK));

		nci->exp_next_oobr_offset += OOBR_CORE_SIZE;
	} while (nci->exp_next_oobr_offset < offset);
}

/**
 * @paramter[in]
 * @nci : This is 'nci_info_t' data structure, where all EROM parsed Cores are saved.
 * @erom2_wa_iface1 : EROM2 window offset of interface descriptor word 1.
 * @core_idx : New core index needs to be populated in this pointer.
 *
 * Return : On Success, this function returns 'core' where CoreInfo & Interface Config are saved.
 */
static nci_cores_t*
BCMATTACHFN(nci_initial_parse)(nci_info_t *nci, uint32 erom2_wa_iface1, uint32 *core_idx)
{
	uint32 iface_desc_1;
	nci_cores_t *core;
	uint coreid;
	uint32 core_offset;
	dmp_reg_min_t dmp;

	iface_desc_1 = uma_read32_wa(nci->erom2_window, erom2_wa_iface1);

	/*
	 * DMP location (see ID_CORETYPE_MASK): coretype 0 => OOBR, 1 => EROM (below EROM2).
	 * core_offset is offset within that region (ID_COREINFOPTR_MASK). EROM1 sits immediately
	 * below cc_erom2base when NCI_EROM1_LEN > 0 (erom1_window). If that span is empty,
	 * EROM1 base matches EROM2 base; read DMP through erom2_window at core_offset.
	 */
	core_offset = GET_COREOFFSET(iface_desc_1);
	if (GET_CORETYPE(iface_desc_1) == NCI_CORETYPE_OOBR) {
		uma_read_wa(nci->oobr_window, core_offset, &dmp, sizeof(dmp));
	} else {
		if (nci->erom1_window != NULL) {
			uma_read_wa(nci->erom1_window, core_offset, &dmp, sizeof(dmp));
		} else {
			uma_read_wa(nci->erom2_window, core_offset, &dmp, sizeof(dmp));
		}
	}

	*core_idx = nci->num_cores;
	core = &nci->cores[*core_idx];

	if (CORE_ID(dmp.coreinfo) < 0xFF) {
		coreid = CORE_ID(dmp.coreinfo) | EROM_VENDOR_BRCM;
	} else {
		coreid = CORE_ID(dmp.coreinfo);
	}

	/* Get coreunit from previous cores i.e. num_cores */
	core->coreunit = nci_get_coreunit(nci->cores, nci->num_cores,
		coreid, iface_desc_1);

	core->coreid = coreid;

	/* Increment the num_cores once proper coreunit is known */
	nci->num_cores++;

	NCI_TRACE(("\n\n%s: core_idx:%d %s off %#x\n",
		__FUNCTION__, *core_idx,
		(GET_CORETYPE(iface_desc_1) == NCI_CORETYPE_EROM) ? "EROM1" : "OOBR",
		GET_COREOFFSET(iface_desc_1)));

	/* Core Info Register */
	core->coreinfo = dmp.coreinfo;

	/* dmp_reg_t block base; dmpctrl/dmpstatus via OFFSETOF from dmp_regs_off. */
	core->dmp_regs_off = core_offset;

	NCI_INFO(("\t%s: COREINFO:%#x CId:%#x CUnit=%#x CRev=%#x CMfg=%#x\n", __FUNCTION__,
		core->coreinfo, core->coreid, core->coreunit, CORE_REV(core->coreinfo),
		CORE_MFG(core->coreinfo)));

	/* Interface Config Register */
	core->iface_cfg = dmp.iface_cfg;
	core->iface_cnt = GET_INFACECNT(dmp.iface_cfg);

	NCI_TRACE(("\t%s: INTERFACE_CFG:%#x IfaceCnt=%#x IfaceOffset=%#x\n",
		__FUNCTION__, dmp.iface_cfg, core->iface_cnt,
		dmp.iface_cfg & IC_IFACEOFFSET_MASK));

	return core;
}

#define NCI_MAX_APB_COUNT 10

static void
BCMATTACHFN(nci_update_shared_pmni_iface)(nci_info_t *nci)
{
	nci_cores_t *core;
	int iface_idx, coreidx;
	uint32 node_ptr_list[NCI_MAX_APB_COUNT];
	uint8 node_ptr_shared[NCI_MAX_APB_COUNT];
	uint node_idx = 0;

	bzero(node_ptr_list, sizeof(uint32) * NCI_MAX_APB_COUNT);
	bzero(node_ptr_shared, sizeof(uint8) * NCI_MAX_APB_COUNT);

	for (coreidx = 0; coreidx < nci->max_cores; coreidx++) {
		core = &nci->cores[coreidx];

		for (iface_idx = core->iface_cnt-1; iface_idx >= 0; iface_idx--) {
			if (core->desc[iface_idx].is_pmni && core->desc[iface_idx].node_ptr) {
				uint k;
				for (k = 0; k < node_idx; k++) {
					if (node_ptr_list[k] == core->desc[iface_idx].node_ptr) {
						core->desc[iface_idx].is_shared_pmni = 1;
						node_ptr_shared[k] = 1;
						break;
					}
				}
				/* This node_ptr is not present in the local list, add it. */
				if (k == node_idx) {
					node_ptr_list[node_idx++] = core->desc[iface_idx].node_ptr;
				}

				if (node_idx >= NCI_MAX_APB_COUNT) {
					OSL_SYS_HALT();
				}
			}
		}
	}

	for (coreidx = 0; coreidx < nci->max_cores; coreidx++) {
		core = &nci->cores[coreidx];

		for (iface_idx = core->iface_cnt-1; iface_idx >= 0; iface_idx--) {
			if (core->desc[iface_idx].is_pmni &&
				!core->desc[iface_idx].is_shared_pmni) {
				uint k;
				for (k = 0; k < node_idx; k++) {
					if (node_ptr_list[k] == core->desc[iface_idx].node_ptr) {
						if (node_ptr_shared[k]) {
							core->desc[iface_idx].is_shared_pmni = 1;
							break;
						}
					}
				}
			}
		}
	}

}

#ifdef HNDGIC
#ifdef __ARM_ARCH_7A__
/* Read ARM configuration to update gicd_spisr
 * Required for chip 6726 which does not have GIC
 * core but uses HNDGIC to work with more than 8 isr
 */
static void
nci_scan_set_gicd_spisr_arm(si_info_t *sii)
{
	uint32 periphbase;
	asm volatile("mrc p15,4,%0,c15,c0,0 @ Read Configuration Base Address Register"
		: "=&r" (periphbase) : : "cc");
	sii->gicd_spisr = periphbase;
	sii->gicd_spisr += MPCORE_GIC_DIST_OFF + GIC_DIST_SPISR0;

	return;
}
#endif /* __ARM_ARCH_7A__ */

static void
nci_scan_set_gicd_spisr(si_info_t *sii, si_core_info_t *cores_info)
{
#ifdef __ARM_ARCH_7A__
	if (BCM6718_CHIP(sii->pub.chip) || BCM6719_CHIP(sii->pub.chip)) {
		/* 6726 does not use external GIC.
		 * we should read arm coprocessor to update gicd_spisr
		 */
		nci_scan_set_gicd_spisr_arm(sii);
		return;
	}
#endif /* __ARM_ARCH_7A__ */
}
#endif /* HNDGIC */

/**
 * Parse EROM for BOOKER NCI and populate core data in the SI NCI state.
 *
 * @param sih	SI handle.
 * @return	Discovered core count, or 0 on failure.
 */
uint
BCMATTACHFN(nci_scan)(si_t *sih)
{
	si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = (nci_info_t *)sii->nci_info;
	uint32 cur_iface_desc_1_wa;
	nci_cores_t *core;
	interface_desc_t *desc;
	uint32 wordoffset = 0;
	uint32 iface_desc_0;
	uint32 iface_desc_1;
	uint32 erom2_wa;
	uint8 iface_idx;
	uint32 core_idx;
	uint32 erom1_sz, erom2_sz, erom2_pa, erom1_pa;

	/* If scan was finished already */
	if (nci->scan_done) {
		return nci->num_cores;
	}

	nci->num_cores = 0;

	erom2_pa = nci->cc_erom2base;
	erom1_pa = GET_EROM1_BASE(nci->cc_erom2base);
	erom1_sz = NCI_EROM1_LEN(nci->cc_erom2base);
	erom2_sz = NCI_EROM_SCAN_MAP_MAX_BYTES;

	if (erom1_sz > 0) {
		nci->erom1_window = uma_window_create_ex(nci->osh,
			erom1_pa, erom1_sz, sizeof(uint32),
			UMA_CHANNEL(0), UMA_SUBCHANNEL_ANY, UMA_WINDOW_FLAG_PCIE_USE_SHARED_BAR,
			NULL, "NCI_EROM1");
		if (nci->erom1_window == NULL) {
			NCI_ERROR(("%s: EROM1 UMA window create failed\n", __FUNCTION__));
			ASSERT(0);
			nci->num_cores = 0;
			goto exit;
		}
	}

	nci->erom2_window = uma_window_create_ex(nci->osh, erom2_pa, erom2_sz, sizeof(uint32),
		UMA_CHANNEL(0), UMA_SUBCHANNEL_ANY, UMA_WINDOW_FLAG_PCIE_USE_SHARED_BAR,
		NULL, "NCI_EROM2");
	if (nci->erom2_window == NULL) {
		NCI_ERROR(("%s: EROM2 UMA window create failed\n", __FUNCTION__));
		ASSERT(0);
		nci->num_cores = 0;
		goto exit;
	}

	NCI_ERROR(("%s: EROM2 first dword 0x%x\n", __FUNCTION__,
		uma_read32_wa(nci->erom2_window, 0)));
	erom2_wa = 0;
	sii->axi_num_wrappers = 0;
	nci->exp_next_oobr_offset = OOBR_CORE0_OFFSET + OOBR_COREINFO_OFFSET;

	NCI_ERROR(("%s: nci->exp_next_oobr_offset 0x%x\n", __FUNCTION__,
		nci->exp_next_oobr_offset));
	while (TRUE) {
		iface_desc_0 = uma_read32_wa(nci->erom2_window, erom2_wa);
		if (iface_desc_0 == ID_ENDMARKER) {
			NCI_ERROR(("\n%s: Reached end of EROM2 with total cores=%d\n",
				__FUNCTION__, nci->num_cores));
			break;
		}

		/* Window offset of iface_desc_1 */
		cur_iface_desc_1_wa = erom2_wa + NCI_WORD_SIZE;

		nci_check_extra_core(nci, cur_iface_desc_1_wa, &core_idx);
		/* Get CoreInfo, InterfaceCfg, CoreIdx */
		core = nci_initial_parse(nci, cur_iface_desc_1_wa, &core_idx);
		core->desc = (interface_desc_t *)MALLOCZ(
			nci->osh, (sizeof(*(core->desc)) * core->iface_cnt));
		if (core->desc == NULL) {
			NCI_ERROR(("%s: Mem Alloc failed for Iface and Addr "
				"Descriptor\n", __FUNCTION__));
			ASSERT(0);
			nci->num_cores = 0;
			goto exit;
		}
		for (iface_idx = 0; iface_idx < core->iface_cnt; iface_idx++) {
			desc = &core->desc[iface_idx];

			iface_desc_0 = uma_read32_wa(nci->erom2_window, erom2_wa);
			erom2_wa += NCI_WORD_SIZE;
			iface_desc_1 = uma_read32_wa(nci->erom2_window, erom2_wa);
			/* In general the SOCI_NCI routines return the APB address when
			 * spidx is slave port 0 and return AXI slave base address when
			 * spidx is slave port 1.
			 *
			 * During the EROM parsing, the ACPHY core only has single slave
			 * port address info which has the AXI slave memory attribute,
			 * means you need to use nci_get_axi_addr function to retrieve it
			 * with (spidx == CORE_SLAVE_PORT_1).
			 *
			 * The old chips use SOCI_AI routines don't have the AXI slave
			 * memory attribute, it saves this single slave port address info
			 * to the coresba_pa and retrieve it by using spidx CORE_SLAVE_PORT_0
			 *
			 * This difference between SOCI_NCI and SOCI_AI also effect the return
			 * value of nci_setcore(), in SOCI_NCI it return NULL and causes the caller
			 * run to unexcepted condition.
			 *
			 * Add BP_WL_PMNI attribute as a SW WAR here.
			 */
			if ((core->coreid == ACPHY_CORE_ID) && (iface_idx == 1)) {
				iface_desc_1 &= ~(ID_BPID_MASK);
				iface_desc_1 |= (BP_WL_PMNI << ID_BPID_SHIFT);
			}
			erom2_wa += NCI_WORD_SIZE;

			/* Interface Descriptor Register */
			nci_save_iface1_reg(sih, desc, iface_desc_1, erom2_wa);
			if (desc->master && desc->num_addr_reg) {
				NCI_ERROR(("%s: master iface has addr regions core_idx %u "
					"iface_idx %u\n", __FUNCTION__,
					(uint)core_idx, (uint)iface_idx));
				ASSERT(0);
				nci->num_cores = 0;
				goto exit;
			}

			wordoffset = GET_WORDOFFSET(iface_desc_1);

			/* NodePointer Register */
			desc->iface_desc_0 = iface_desc_0;
			desc->node_ptr = GET_NODEPTR(iface_desc_0);
			desc->node_type = GET_NODETYPE(iface_desc_0);

			NCI_INFO(("%s: %s NodePointer:%#x Type=%s NODEPTR=%#x\n",
				__FUNCTION__, desc->master?"Master":"Slave", desc->iface_desc_0,
				desc->node_type?"NIC-400":"BOOKER", desc->node_ptr));

			/* Slave Port Addresses */
			if (!desc->master && desc->num_addr_reg) {
				erom2_wa = nci_save_slaveport_addr(nci, desc, erom2_wa);
				if (erom2_wa == 0) {
					NCI_ERROR(("%s: Invalid EROM2 walk core_idx %u "
						"iface_idx %u\n",
						__FUNCTION__, (uint)core_idx, (uint)iface_idx));
					ASSERT(0);
					nci->num_cores = 0;
					goto exit;
				}
			}

			/* Current loop ends with next iface_desc_0 */
		}

		if (wordoffset == 0) {
			NCI_INFO(("\n%s: EROM PARSING found END 'wordoffset=%#x' "
				"with total cores=%d\n", __FUNCTION__,
				wordoffset, nci->num_cores));
			break;
		}
	}

	nci_update_shared_pmni_iface(nci);
	nci->scan_done = TRUE;

	/* Mirror NCI core IDs into si_core_info_t so generic SI paths (e.g. si_corelist) work. */
	{
		uint32 ci;

		for (ci = 0; ci < nci->num_cores; ci++) {
			sii->cores_info[ci].coreid = nci->cores[ci].coreid;
		}
	}

#ifdef HNDGIC
	if (BCM6718_CHIP(sih->chip) || BCM6719_CHIP(sih->chip)) {
		nci_scan_set_gicd_spisr(sii, sii->cores_info);
	}
#endif /* HNDGIC */

exit:
	if (nci->erom1_window != NULL) {
		uma_window_destroy(nci->erom1_window);
		nci->erom1_window = NULL;
	}
	if (nci->erom2_window != NULL) {
		uma_window_destroy(nci->erom2_window);
		nci->erom2_window = NULL;
	}

	return nci->num_cores;
}

/*
 * Switch to 'coreidx', issue a single arbitrary 32bit register mask & set operation,
 * switch back to the original core, and return the new value.
 */
uint
nci_corereg(const si_t *sih, uint coreidx, uint regoff, uint mask, uint val)
{
	uint origidx = 0;
	volatile uint32 *r = NULL;
	uint w;
	bool fast = FALSE;
	si_info_t *sii;
	nci_info_t *nci;
	nci_cores_t *cores_info;

	ASSERT(sih != NULL);
	ASSERT(regoff < SI_CORE_SIZE);
	ASSERT((val & ~mask) == 0);

	sii = SI_INFO(sih);
	ASSERT(sii != NULL);

	nci = sii->nci_info;
	ASSERT(nci != NULL);

	if (!GOODIDX(coreidx, nci->num_cores)) {
		ASSERT(0);
		return 0;
	}

	cores_info = &nci->cores[coreidx];

	NCI_TRACE(("%s coreidx %u coreid 0x%x regoff 0x%x mask 0x%x val 0x%x\n",
		__FUNCTION__, coreidx, cores_info->coreid, regoff, mask, val));

	if (BUSTYPE(sih->bustype) == SI_BUS) {
		/* If internal bus, we can always get at everything */
		uint32 curmap = nci_get_curmap(sih, nci, coreidx);
		BCM_REFERENCE(curmap);

		fast = TRUE;
		/* map if does not exist */
		if (!cores_info->regs) {
			cores_info->regs = REG_MAP(curmap, SI_CORE_SIZE);
			ASSERT(GOODREGS(cores_info->regs));
		}
		r = (volatile uint32 *)((volatile uchar *)cores_info->regs + regoff);
	} else if (BUSTYPE(sih->bustype) == PCI_BUS) {
		/* If pci/pcie, we can get at pci/pcie regs and on newer cores to chipc */

		ASSERT(regoff < SI_CORE_SIZE);

		if (cores_info->coreid == CC_CORE_ID) {
			/* Chipc registers are mapped at 12KB */
			fast = TRUE;
			r = (volatile uint32 *)((volatile char *)sii->curmap +
				PCI_16KB0_CCREGS_OFFSET + regoff);
		} else if (sii->pub.buscoreidx == coreidx) {
			/* pci registers are at offset 8KB. 4KB large window. */
			fast = TRUE;
			r = (volatile uint32 *)((volatile char *)sii->curmap +
				PCI_16KB0_PCIREGS_OFFSET + regoff);
		}
	}

	if (!fast) {
		/* save current core index */
		origidx = si_coreidx(&sii->pub);

		/* switch core */
		r = (volatile uint32*)((volatile uchar*)nci_setcoreidx(&sii->pub, coreidx) +
			regoff);
	}
	ASSERT(r != NULL);

	/* mask and set */
	if (mask || val) {
		w = (R_REG(sii->osh, r) & ~mask) | val;
		W_REG(sii->osh, r, w);
	}

	/* readback */
	w = R_REG(sii->osh, r);

	if (!fast) {
		/* restore core index */
		if (origidx != coreidx) {
			nci_setcoreidx(&sii->pub, origidx);
		}
	}
	return (w);
}

/*
 * If there is no need for fiddling with interrupts or core switches (typically silicon
 * back plane registers, pci registers and chipcommon registers), this function
 * returns the register offset on this core to a mapped address. This address can
 * be used for W_REG/R_REG directly.
 *
 * For accessing registers that would need a core switch, this function will return
 * NULL.
 */
volatile uint32 *
nci_corereg_addr(si_t *sih, uint coreidx, uint regoff)
{
	volatile uint32 *r = NULL;
	bool fast = FALSE;
	si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	nci_cores_t *cores_info = &nci->cores[coreidx];

	NCI_TRACE(("%s coreidx %u regoff %u\n", __FUNCTION__, coreidx, regoff));

	ASSERT(GOODIDX(coreidx, nci->num_cores));
	ASSERT(regoff < SI_CORE_SIZE);

	if (coreidx >= SI_MAXCORES) {
		return 0;
	}

	if (BUSTYPE(sih->bustype) == SI_BUS) {
		uint32 curmap = nci_get_curmap(sih, nci, coreidx);
		BCM_REFERENCE(curmap);

		/* If internal bus, we can always get at everything */
		fast = TRUE;
		/* map if does not exist */
		if (!cores_info->regs) {
			cores_info->regs = REG_MAP(curmap, SI_CORE_SIZE);
			ASSERT(GOODREGS(cores_info->regs));
		}
		r = (volatile uint32 *)((volatile uchar *)cores_info->regs + regoff);

	} else if (BUSTYPE(sih->bustype) == PCI_BUS) {
		/* If pci/pcie, we can get at pci/pcie regs and on newer cores to chipc */
		if (cores_info->coreid == CC_CORE_ID) {
			/* Chipc registers are mapped at 12KB */
			fast = TRUE;
			r = (volatile uint32 *)((volatile char *)sii->curmap +
				PCI_16KB0_CCREGS_OFFSET + regoff);
		} else if (sii->pub.buscoreidx == coreidx) {
			/* pci registers are at 8KB */
			fast = TRUE;
			r = (volatile uint32 *)((volatile char *)sii->curmap +
				PCI_16KB0_PCIREGS_OFFSET + regoff);
		}
	}

	if (!fast) {
		ASSERT(sii->curidx == coreidx);
		r = (volatile uint32*) ((volatile uchar*)sii->curmap + regoff);
	}

	return (r);
}

uint
nci_findcoreidx(const si_t *sih, uint coreid, uint coreunit)
{
	si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	uint core_idx;

	NCI_TRACE(("%s coreid 0x%x coreunit %u\n", __FUNCTION__, coreid, coreunit));
	for (core_idx = 0; core_idx < nci->num_cores; core_idx++) {
		if ((nci->cores[core_idx].coreid == coreid) &&
			(nci->cores[core_idx].coreunit == coreunit)) {
			return core_idx;
		}
	}
	return BADIDX;
}

/**
 * Return how many coreunits of coreid the EROM scan discovered, or 0 if none.
 * Unlike nci_findcoreidx(), which locates one unit and returns its index, this
 * counts matching cores, so it is usable for "how many instances does this chip
 * have" tests. Only meaningful once the scan has completed.
 *
 * NCI is not universal: socitype is read from the chipid register, and AI/NAI/
 * DVTBUS chips are scanned by ai_scan() into sii->cores_info[] instead. Callers
 * outside the SOCI_NCI paths must therefore use si_numcoreunits(), which
 * dispatches on socitype, rather than calling this directly.
 */
uint
nci_numcoreunits(const si_t *sih, uint coreid)
{
	si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	uint core_idx;
	uint found = 0;

	for (core_idx = 0; core_idx < nci->num_cores; core_idx++) {
		if (nci->cores[core_idx].coreid == coreid) {
			found++;
		}
	}

	NCI_TRACE(("%s coreid 0x%x found %u\n", __FUNCTION__, coreid, found));

	return found;
}

static bool
_nci_is_shared_core(const nci_cores_t *core_info)
{
	bool is_shared = FALSE;

	switch (core_info->coreid) {
		case CC_CORE_ID:
		case PCIE2_CORE_ID:
		case PMU_CORE_ID:
		case AVS_CORE_ID:
		case HND_OOBR_CORE_ID:
			is_shared = TRUE;
			break;
		case SYSMEM_CORE_ID:
			if (core_info->coreunit == 0) {
				is_shared = TRUE;
			}
			break;
		default:
			break;
	}

	return is_shared;
}

/**
 * Apply slice1 address offset for shared cores on multislice WLAN chips.
 * Single place for the condition so APB and AXI address paths stay consistent.
 */
static uint32
nci_apply_slice1_offset(const si_t *sih, nci_info_t *nci,
	const nci_cores_t *core_info, uint32 addr)
{
	if (nci->osh && (OSL_SLICE(nci->osh) == 1) &&
	    MULTISLICE_WLAN_CHIP(sih->chip) && _nci_is_shared_core(core_info)) {
		addr |= SI_SLICE1_ADDR_OFFSET;
	}
	return addr;
}

static uint32
_nci_get_curmap(nci_info_t *nci, uint coreidx, uint slave_port_idx, uint base_idx)
{
	/* TODO: Is handling of 64 bit addressing required */
	NCI_TRACE(("%s coreidx %u slave_port_idx %u base_idx %u\n", __FUNCTION__, coreidx,
		slave_port_idx, base_idx));
	return nci->cores[coreidx].desc[slave_port_idx].sp[base_idx].addrl;
}

/* Get the interface descriptor which is connected to APB and return its address */
uint32
nci_get_curmap(const si_t *sih, nci_info_t *nci, uint coreidx)
{
	const nci_cores_t *core_info = &nci->cores[coreidx];
	uint32 iface_idx;

	NCI_TRACE(("%s coreidx %u\n", __FUNCTION__, coreidx));
	for (iface_idx = 0; iface_idx < core_info->iface_cnt; iface_idx++) {

		NCI_TRACE(("%s iface_idx %u BP_ID %u master %u\n", __FUNCTION__, iface_idx,
			ID_BPID(core_info->desc[iface_idx].iface_desc_1),
			IS_MASTER(core_info->desc[iface_idx].iface_desc_1)));

		/* If core is a Backplane or Bridge, then its slave port
		 * will give Core Registers.
		 */
		if (!IS_MASTER(core_info->desc[iface_idx].iface_desc_1) &&
			(IS_BACKPLANE(core_info->coreinfo) || core_info->desc[iface_idx].is_pmni)) {

			uint32 curmap = nci_apply_slice1_offset(sih, nci, core_info,
				_nci_get_curmap(nci, coreidx, iface_idx, 0));

			NCI_TRACE(("%s slice %d coreidx %u coreid 0x%x "
				"coreunit %u curmap 0x%x\n", __FUNCTION__, OSL_SLICE(nci->osh),
				coreidx, core_info->coreid,
				core_info->coreunit, curmap));
			return curmap;
		}
	}

	/* no valid slave port address is found */
	return 0;
}

static uint32
_nci_get_curwrap(nci_info_t *nci, uint coreidx, uint wrapper_idx)
{
	return nci->cores[coreidx].desc[wrapper_idx].node_ptr;
}

static uint32
nci_get_curwrap(nci_info_t *nci, uint coreidx, uint wrapper_idx)
{
	nci_cores_t *core_info = &nci->cores[coreidx];
	uint32 iface_idx;
	NCI_TRACE(("%s coreidx %u\n", __FUNCTION__, coreidx));

	/* If wrapper_idx is more than iface_cnt, then return the first booker i/f wrapper */
	if (wrapper_idx > core_info->iface_cnt) {
		ASSERT(wrapper_idx == ID32_INVALID);
	}

	for (iface_idx = 0; iface_idx < core_info->iface_cnt; iface_idx++) {
		NCI_TRACE(("%s iface_idx %u BP_ID %u master %u\n",
			__FUNCTION__, iface_idx, ID_BPID(core_info->desc[iface_idx].iface_desc_1),
			IS_MASTER(core_info->desc[iface_idx].iface_desc_1)));
		if (wrapper_idx == iface_idx || ((wrapper_idx == ID32_INVALID) &&
			(core_info->desc[iface_idx].is_booker ||
			core_info->desc[iface_idx].is_nic400))) {
			return _nci_get_curwrap(nci, coreidx, iface_idx);
		}
	}

	/* no valid master wrapper found */
	return 0;
}

static void
_nci_setcoreidx_pcie_bus(const si_t *sih, volatile void **regs, uint32 curmap, uint32 curwrap)
{
	si_info_t *sii = SI_INFO(sih);

	*regs = sii->curmap;
	/* point bar0 window */
	pcie_bar_window_set(sii->osh, PCIE_BAR(0), PCIE_BAR_WINDOW(0), curmap, PCIE_BAR_ATTR_NONE);
	// TODO: why curwrap is zero i.e no master wrapper
	if (curwrap != 0) {
		pcie_bar_window_set(sii->osh, PCIE_BAR(0), PCIE_BAR_WINDOW(1), curwrap,
			PCIE_BAR_ATTR_NONE);
	}
}

static volatile void *
_nci_setcoreidx(const si_t *sih, uint coreidx, uint wrapper_idx)
{
	si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	nci_cores_t *cores_info = &nci->cores[coreidx];
	uint32 curmap, curwrap;
	volatile void *regs = NULL;

	NCI_TRACE(("%s coreidx %d\n", __FUNCTION__, coreidx));
	if (!GOODIDX(coreidx, nci->num_cores)) {
		NCI_ERROR(("%s: coreidx %d num_cores %d\n", __FUNCTION__, coreidx, nci->num_cores));
		return (NULL);
	}
	curmap = nci_get_curmap(sih, nci, coreidx);
	curwrap = nci_get_curwrap(nci, coreidx, wrapper_idx);

	switch (BUSTYPE(sih->bustype)) {
	case SI_BUS:
		/* map if does not exist */
		if (!cores_info->regs) {
			cores_info->regs = REG_MAP(curmap, SI_CORE_SIZE);
		}
		sii->curmap = regs = cores_info->regs;
		sii->curwrap = REG_MAP(curwrap, SI_CORE_SIZE);
		break;

	case PCI_BUS:
		_nci_setcoreidx_pcie_bus(sih, &regs, curmap, curwrap);
		break;

	default:
		NCI_ERROR(("%s: invalid bustype %d\n", __FUNCTION__, BUSTYPE(sih->bustype)));
		break;
	}
	sii->curidx = coreidx;
	return regs;
}

/* Set the curwrap to first booker interface's wrapper */
volatile void *
nci_setcoreidx(const si_t *sih, uint coreidx)
{
	return _nci_setcoreidx(sih, coreidx, ID32_INVALID);
}

/* Set the curwrap to wrapper idx provided by caller */
volatile void *
nci_setcoreidx_wrap(const si_t *sih, uint coreidx, uint wrapper_idx)
{
	return _nci_setcoreidx(sih, coreidx, wrapper_idx);
}

volatile void *
nci_setcore(si_t *sih, uint coreid, uint coreunit)
{
	si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	uint core_idx;

	NCI_INFO(("%s coreid %u coreunit %u\n", __FUNCTION__, coreid, coreunit));
	core_idx = nci_findcoreidx(sih, coreid, coreunit);

	if (!GOODIDX(core_idx, nci->num_cores)) {
		return (NULL);
	}
	return nci_setcoreidx(sih, core_idx);
}

/* Get the value of the register at offset "offset" of currently configured core */
uint
nci_get_wrap_reg(const si_t *sih, uint32 offset, uint32 mask, uint32 val)
{
	const si_info_t *sii = SI_INFO(sih);
	uint32 *addr = (uint32 *) ((uintptr)(sii->curwrap) + offset);
	NCI_TRACE(("%s offset %u mask %u val %u\n", __FUNCTION__, offset, mask, val));

	if (mask || val) {
		uint32 w = R_REG(sii->osh, addr);
		w &= ~mask;
		w |= val;
		W_REG(sii->osh, addr, w);
	}
	return (R_REG(sii->osh, addr));
}

uint
nci_corevendor(const si_t *sih)
{
	const si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;

	NCI_TRACE(("%s coreidx %u\n", __FUNCTION__, sii->curidx));
	return (nci->cores[sii->curidx].coreinfo & COREINFO_MFG_MASK) >> COREINFO_MFG_SHIFT;
}

uint
nci_corerev(const si_t *sih)
{
	const si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	uint coreidx = sii->curidx;

	NCI_TRACE(("%s coreidx %u\n", __FUNCTION__, coreidx));

	return (nci->cores[coreidx].coreinfo & COREINFO_REV_MASK) >> COREINFO_REV_SHIFT;
}

uint
nci_corerev_minor(const si_t *sih)
{
	return (nci_core_sflags(sih, 0, 0) >> SISF_MINORREV_D11_SHIFT) &
			SISF_MINORREV_D11_MASK;
}

uint
nci_coreid(const si_t *sih, uint coreidx)
{
	const si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;

	NCI_TRACE(("%s coreidx %u\n", __FUNCTION__, coreidx));
	return nci->cores[coreidx].coreid;
}

/*
 * Performs soft reset of attached device.
 * Writes have the following effect:
 * 0b1 Request attached device to enter reset.
 * Write is ignored if it occurs before soft reset exit has occurred.
 *
 * 0b0 Request attached device to exit reset.
 * Write is ignored if it occurs before soft reset entry has occurred.
 *
 * Software can poll this register to determine whether soft reset entry or exit has occurred,
 * using the following values:
 * 0b1 Indicates that the device is in reset.
 * 0b0 Indicates that the device is not in reset.
 *
 *
 * Note
 * The register value updates to reflect a request for reset entry or reset exit,
 * but the update can only occur after required internal conditions are met.
 * Until these conditions are met, a read to the register returns the old value.
 * For example, outstanding transactions currently being handled must complete before
 * the register value updates.
 *
 * To ensure reset propagation within the device,
 * it is the responsibility of software to allow enough cycles after
 * soft reset assertion is reflected in the reset control register
 * before exiting soft reset by triggering a write of 0b0.
 * If this responsibility is not met, the behavior is undefined or unpredictable.
 *
 * When the register value is 0b1,
 * the external soft reset pin that connects to the attached AXI master or slave
 * device is asserted, using the correct polarity of the reset pin.
 * When the register value is 0b0, the external softreset
 * pin that connects to the attached AXI master or slave device is deasserted,
 * using the correct polarity of the reset pin.
 */

static void
nci_core_reset_iface(const si_t *sih, uint32 bits, uint32 resetbits, uint iface_idx, bool enable)
{
	const si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	amni_regs_t *amni = (amni_regs_t *)(uintptr)sii->curwrap;
	volatile uint32 reg_read;

	ASSERT(GOODREGS(sii->curwrap));

	NCI_TRACE(("%s amni %p\n", __FUNCTION__, amni));

	if (!enable) {
		/* Put core into reset */
		OR_REG(nci->osh, &amni->ni.idm_reset_control, NI_IDM_RESET_ENTRY);
		NCI_INFO(("%s coreid 0x%x.%d iface_idx %d wrapper 0x%x"
			" RESET_ENTRY\n", __FUNCTION__, nci->cores[sii->curidx].coreid,
			nci->cores[sii->curidx].coreunit, iface_idx,
			nci->cores[sii->curidx].desc[iface_idx].node_ptr));

		/* poll for the reset to happen or wait for NCI_SPINWAIT_TIMEOUT */
		SPINWAIT(((reg_read = R_REG(nci->osh, &amni->ni.idm_reset_control) &
			NI_IDM_RESET_ENTRY) != NI_IDM_RESET_ENTRY), NCI_SPINWAIT_TIMEOUT);
	} else {
		/* take core out of reset if enable is TRUE */
		AND_REG(nci->osh, &amni->ni.idm_reset_control, ~NI_IDM_RESET_ENTRY);

		NCI_INFO(("%s coreid 0x%x.%d iface_idx %d wrapper 0x%x "
			"RESET_EXIT\n", __FUNCTION__, nci->cores[sii->curidx].coreid,
			nci->cores[sii->curidx].coreunit, iface_idx,
			nci->cores[sii->curidx].desc[iface_idx].node_ptr));
		/* poll for the reset to happen or wait for NCI_SPINWAIT_TIMEOUT */
		SPINWAIT((reg_read = R_REG(nci->osh, &amni->ni.idm_reset_control) &
			NI_IDM_RESET_ENTRY), NCI_SPINWAIT_TIMEOUT);
	}
}

static bool
nci_core_is_ms_mac2_ports(si_t *sih, nci_cores_t *core, int32 iface_idx)
{
	bool is_shared_mac2 = FALSE;

	if (core->coreid == D11_CORE_ID) {
		if (core->desc[iface_idx].is_shared_mac2) {
			is_shared_mac2 = TRUE;
		} else if (CORE_REV(core->coreinfo) == 142) {
			uint32 wrapper_daddr = core->desc[iface_idx].node_ptr;

			if ((wrapper_daddr == SI_NI700_CFGNI_MAC_MASTER_I2_ADDR_REV142) ||
			    (wrapper_daddr == SI_NI700_CFGNI_MAC_SLAVE_I1_ADDR_REV142) ||
			    (wrapper_daddr == SI_NI700_CFGNI_MAC_SLAVE_I2_ADDR_REV142)) {
				is_shared_mac2 = TRUE;
			}
		}
	}

	return is_shared_mac2;
}

/* reset & re enable interfaces belong current core.
 * If enable is FALSE, it will keep the core disabled.
 */
static void
nci_core_reset_enable(si_t *sih, uint32 bits, uint32 resetbits, bool enable)
{
	const si_info_t *sii = SI_INFO(sih);
	int32 iface_idx = 0;
	nci_info_t *nci = sii->nci_info;
	nci_cores_t *core = &nci->cores[sii->curidx];
	uint32 dmp_mask = ~(SICF_FGC | SICF_CLOCK_EN);

	NCI_INFO(("%s coreid.unit 0x%x.%d bits=0x%x resetbits=0x%x enable %d\n",
		__FUNCTION__, core->coreid, core->coreunit, bits, resetbits, enable));

	/* Remove Clock enable and force gated clock ON before setting reset bit */
	nci_core_cflags(sih, SICF_FGC | SICF_CLOCK_EN, 0);

	OSL_DELAY(1);
	/* Set the core specific DMP flags */
	nci_core_cflags(sih, dmp_mask, bits | resetbits);

	/* If Wrapper is of NIC400, then call AI functionality */
	for (iface_idx = core->iface_cnt-1; iface_idx >= 0; iface_idx--) {
		if (core->desc[iface_idx].is_shared_pmni) {
			continue;
		}

		/* MAC2 master/slave ports only need to be reset once */
		if ((sih->mac2_ports_en == TRUE) &&
			nci_core_is_ms_mac2_ports(sih, core, iface_idx)) {
			continue;
		}

		nci_setcoreidx_wrap(sih, sii->curidx, iface_idx);
		nci_core_reset_iface(sih, bits, resetbits, iface_idx, FALSE);
	}

	/* Force the clock enable. */
	nci_core_cflags(sih, SICF_CLOCK_EN, SICF_CLOCK_EN);
	/* Set force clock gated ON. */
	nci_core_cflags(sih, SICF_FGC, SICF_FGC);

	OSL_DELAY(1);

	/* Remove Clock enable and force gated clock ON before taking core out of reset */
	nci_core_cflags(sih, SICF_FGC | SICF_CLOCK_EN, 0);

	if (enable) {
		for (iface_idx = core->iface_cnt-1; iface_idx >= 0; iface_idx--) {
			if (core->desc[iface_idx].is_shared_pmni ||
				core->desc[iface_idx].is_nic400) {
				continue;
			}

			/* MAC2 master/slave ports only need to be reset once */
			if ((sih->mac2_ports_en == TRUE) &&
				nci_core_is_ms_mac2_ports(sih, core, iface_idx)) {
				continue;
			}

			nci_setcoreidx_wrap(sih, sii->curidx, iface_idx);
			nci_core_reset_iface(sih, bits, resetbits, iface_idx, TRUE);
		}
		/* Force the clock enable. */
		nci_core_cflags(sih, SICF_CLOCK_EN, SICF_CLOCK_EN);
		/* Set force clock gated ON. */
		nci_core_cflags(sih, SICF_FGC, SICF_FGC);

		OSL_DELAY(1);

		/* Remove the force gated Clock */
		nci_core_cflags(sih, SICF_FGC, 0);

		if ((core->coreid == D11_CORE_ID) && (sih->mac2_ports_en == FALSE)) {
			sih->mac2_ports_en = TRUE;
		}
	}
}

/* reset and re-enable a core
 */
void
nci_core_reset(si_t *sih, uint32 bits, uint32 resetbits)
{
	nci_core_reset_enable(sih, bits, resetbits, TRUE);
}

static int
nci_find_first_wrapper_idx(nci_info_t *nci, uint32 coreidx)
{
	nci_cores_t *core_info = &nci->cores[coreidx];
	uint iface_idx;

	for (iface_idx = 0; iface_idx < core_info->iface_cnt; iface_idx++) {

		NCI_TRACE(("%s %u BP_ID %u master %u\n", __FUNCTION__, iface_idx,
			ID_BPID(core_info->desc[iface_idx].iface_desc_1),
			IS_MASTER(core_info->desc[iface_idx].iface_desc_1)));

		if (core_info->desc[iface_idx].is_booker || core_info->desc[iface_idx].is_nic400) {
			return iface_idx;
		}
	}

	/* no valid master wrapper found */
	return NCI_BAD_INDEX;
}

/* Disable the core.
 */
void
nci_core_disable(si_t *sih, uint32 bits)
{
	const si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	int iface_idx;

	iface_idx = nci_find_first_wrapper_idx(nci, sii->curidx);

	if (iface_idx == NCI_BAD_INDEX) {
		NCI_ERROR(("%s: First Wrapper is not found\n", __FUNCTION__));
		ASSERT(0);
		goto end;
	}

	nci_core_reset_enable(sih, bits, 0, FALSE);
end:
	return;
}

bool
nci_iscoreup(const si_t *sih)
{
	const si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	//nci_cores_t *core = &nci->cores[sii->curidx];
	amni_regs_t *amni = (amni_regs_t *)(uintptr)sii->curwrap;
	uint32 reset_ctrl;

	NCI_TRACE(("%s\n", __FUNCTION__));
	reset_ctrl = R_REG(nci->osh, &amni->ni.idm_reset_control) & NI_IDM_RESET_ENTRY;

	return (reset_ctrl == NI_IDM_RESET_ENTRY) ? FALSE : TRUE;
}

uint
nci_flag(si_t *sih)
{
	const si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	uint coreidx = sii->curidx;
	uint32 interrupt, flag;

	/* Note: In 6719 this function doesn't get oob_a[11] correctly for
	 * pciegen2_f1 (pcie -> armca7) because we use coreidx as a key without
	 * considering the PCIe function number.
	 * Since host driver doesn't need the oob_a[11] interrupt so that we are safe.
	 */

	interrupt = uma_read32_wa(nci->oobr_window, OOBR_WA_CORE_REG(coreidx, destsel[0]));
	flag = (interrupt & OOBR_INTR_EN) ? (interrupt & OOBR_INTR_NUM_MASK) : 0;

#if defined(DONGLEBUILD_MULTISLICE)
	/* Example on slice1:
	 * oob_a[0]  -> SPI[0]
	 * oob_a[1]  -> SPI[1]
	 * oob_a[10] -> SPI[2]
	 */
	if (nci->ooba2spi_shift && flag >= (nci->ooba2spi_shift + SI_NUM_CMN_INTR)) {
		flag -= nci->ooba2spi_shift;
	}
#endif /* DONGLEBUILD_MULTISLICE */

	return flag;
}

uint
nci_flag_alt(const si_t *sih)
{
	/* TODO: will be implemented if required for NCI */
	NCI_ERROR(("%s\n", __FUNCTION__));
	return 0;
}

void
BCMATTACHFN(nci_setint)(const si_t *sih, int siflag)
{
	BCM_REFERENCE(sih);
	BCM_REFERENCE(siflag);

	NCI_ERROR(("%s\n", __FUNCTION__));
	/* TODO: Figure out how to set interrupt mask in nci */
}

/* Return the number of address spaces in current core */
int
BCMATTACHFN(nci_numaddrspaces)(const si_t *sih)
{
	/* TODO: Either save it or parse the EROM on demand, currently hardcode 2 */
	BCM_REFERENCE(sih);

	return 2;
}

/* The value of wrap_pos should be greater than 0 */
/* wrapba, wrapba2 and wrapba3 */
uint32
_nci_get_nth_wrapper(const si_t *sih, int32 wrap_pos, bool master)
{
	const si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	const nci_cores_t *core_info = &nci->cores[sii->curidx];
	uint32 iface_idx;
	uint32 addr = 0;

	ASSERT(wrap_pos >= 0);
	if (wrap_pos < 0) {
		return addr;
	}

	NCI_TRACE(("%s coreidx %u\n", __FUNCTION__, sii->curidx));
	for (iface_idx = 0; iface_idx < core_info->iface_cnt; iface_idx++) {
		NCI_TRACE(("%s iface_idx %u BP_ID %u master %u\n",
			__FUNCTION__, iface_idx, ID_BPID(core_info->desc[iface_idx].iface_desc_1),
			IS_MASTER(core_info->desc[iface_idx].iface_desc_1)));
		/* hack for core idx 8, coreidx without APB Backplane ID */
		if ((!master && IS_MASTER(core_info->desc[iface_idx].iface_desc_1)) ||
			(master && !IS_MASTER(core_info->desc[iface_idx].iface_desc_1))) {
			continue;
		}
		/* TODO: Should the interface be only BOOKER or NIC is also fine. */
		if (GET_NODETYPE(core_info->desc[iface_idx].iface_desc_0) != NODE_TYPE_BOOKER) {
			continue;
		}
		/* Iterate till we do not get a wrapper at nth (wrap_pos) position */
		if (wrap_pos == 0) {
			break;
		}
		wrap_pos--;
	}
	if (iface_idx < core_info->iface_cnt) {
		addr = GET_NODEPTR(core_info->desc[iface_idx].iface_desc_0);
	}
	return addr;
}

/* Get slave port address of the 0th slave (csp2ba) */
uint32
nci_get_axi_addr(const si_t *sih, uint32 *size, uint32 baidx)
{
	const si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	const nci_cores_t *core_info = (const nci_cores_t *)&nci->cores[sii->curidx];
	uint32 iface_idx;
	uint32 addr = 0;

	NCI_TRACE(("%s coreidx %u\n", __FUNCTION__, sii->curidx));
	for (iface_idx = 0; iface_idx < core_info->iface_cnt; iface_idx++) {
		NCI_TRACE(("%s iface_idx %u BP_ID %u master %u\n",
			__FUNCTION__, iface_idx, ID_BPID(core_info->desc[iface_idx].iface_desc_1),
			IS_MASTER(core_info->desc[iface_idx].iface_desc_1)));

		if (core_info->desc[iface_idx].is_axi && !core_info->desc[iface_idx].master) {
			break;
		}
	}
	if (iface_idx < core_info->iface_cnt) {
		if ((core_info->desc[iface_idx].num_addr_reg > baidx) &&
			(core_info->desc[iface_idx].sp != NULL)) {
			addr = nci_apply_slice1_offset(sih, nci, core_info,
				core_info->desc[iface_idx].sp[baidx].addrl);
			if (size) {
				uint32 adesc = core_info->desc[iface_idx].sp[baidx].adesc;
				*size = SLAVEPORT_ADDR_SIZE(adesc);
			}
		 }
	}

	return addr;
}

/*
 * Returns the APB address of the current core. The baidx is the n'th address in APB interface.
 */
uint32
nci_get_core_baaddr(const si_t *sih, uint32 *size, int32 baidx)
{
	const si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	const nci_cores_t *core_info = (const nci_cores_t *)&nci->cores[sii->curidx];
	uint32 iface_idx;
	uint32 addr = 0;

	NCI_TRACE(("%s coreidx %u\n", __FUNCTION__, sii->curidx));
	for (iface_idx = 0; iface_idx < core_info->iface_cnt; iface_idx++) {

		NCI_TRACE(("%s iface_idx %u BP_ID %u master %u\n",
			__FUNCTION__, iface_idx, ID_BPID(core_info->desc[iface_idx].iface_desc_1),
			IS_MASTER(core_info->desc[iface_idx].iface_desc_1)));

		/* hack for core idx 8, coreidx without APB Backplane ID */
		if (IS_MASTER(core_info->desc[iface_idx].iface_desc_1)) {
			continue;
		}
		if (core_info->desc[iface_idx].is_pmni) {
			break;
		}
	}
	if (iface_idx < core_info->iface_cnt) {
		if ((core_info->desc[iface_idx].num_addr_reg > baidx) &&
			(core_info->desc[iface_idx].sp != NULL)) {
			addr = nci_apply_slice1_offset(sih, nci, core_info,
				core_info->desc[iface_idx].sp[baidx].addrl);
			if (size) {
				uint32 adesc = core_info->desc[iface_idx].sp[baidx].adesc;
				*size = SLAVEPORT_ADDR_SIZE(adesc);
			}
		 }
	}

	return addr;
}

/*
 * Returns APB/AXI SP address,
 * spidx - CORE_SLAVE_PORT_0 for APB and CORE_SLAVE_PORT_1 for AXI
 * baidx - Base address within slave port
 */
uint32
nci_addrspace(const si_t *sih, uint spidx, uint baidx)
{
	uint32 addr = 0;

	if (spidx == CORE_SLAVE_PORT_0) {
		/* Get APB address */
		addr = nci_get_core_baaddr(sih, NULL, baidx);
	} else if (spidx == CORE_SLAVE_PORT_1) {
		/* Get AXI slave base address */
		addr = nci_get_axi_addr(sih, NULL, baidx);
	}

	return addr;
}

/*
 * Returns APB/AXI SP address space size,
 * spidx - CORE_SLAVE_PORT_0 for APB and CORE_SLAVE_PORT_1 for AXI
 * baidx - Base address within slave port
 */
uint32
nci_addrspacesize(const si_t *sih, uint spidx, uint baidx)
{
	uint32 size = 0;

	if (spidx == CORE_SLAVE_PORT_0) {
		/* Get APB address space size */
		nci_get_core_baaddr(sih, &size, baidx);
	} else if (spidx == CORE_SLAVE_PORT_1) {
		/* Get AXI slave space size */
		nci_get_axi_addr(sih, &size, baidx);
	}

	return size;
}

uint32
nci_core_cflags(const si_t *sih, uint32 mask, uint32 val)
{
	const si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	nci_cores_t *core = &nci->cores[sii->curidx];
	uint32 dmpctrl_wa, dmpctrl_cur, dmpctrl_new;
	int iface_idx;

	ASSERT((val & ~mask) == 0);

	iface_idx = nci_find_first_wrapper_idx(nci, sii->curidx);

	if (iface_idx == NCI_BAD_INDEX) {
		NCI_ERROR(("%s: First Wrapper is not found\n", __FUNCTION__));
		ASSERT(0);
		return 0;
	}

	if (!core->desc[iface_idx].oobr_core) {
		return 0;
	}

	dmpctrl_wa = nci->cores[sii->curidx].dmp_regs_off + OFFSETOF(dmp_reg_t, dmpctrl);

	dmpctrl_cur = uma_read32_wa(nci->oobr_window, dmpctrl_wa);
	if (mask || val) {
		dmpctrl_new = (dmpctrl_cur & ~mask) | val;
		uma_write32_wa(nci->oobr_window, dmpctrl_wa, dmpctrl_new);
		(void)uma_spinwait32_eq_wa(nci->oobr_window, dmpctrl_wa, ~0u, dmpctrl_new,
			NCI_SPINWAIT_TIMEOUT, &dmpctrl_cur);
	}

	return dmpctrl_cur;
}

void
nci_core_cflags_wo(const si_t *sih, uint32 mask, uint32 val)
{
	const si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	nci_cores_t *core = &nci->cores[sii->curidx];
	int iface_idx;

	if (core->coreid == PMU_CORE_ID) {
		NCI_ERROR(("%s: Accessing PMU DMP register (ioctrl)\n", __FUNCTION__));
		return;
	}

	ASSERT((val & ~mask) == 0);

	iface_idx = nci_find_first_wrapper_idx(nci, sii->curidx);

	if (iface_idx == NCI_BAD_INDEX) {
		NCI_ERROR(("%s: First Wrapper is not found\n", __FUNCTION__));
		ASSERT(0);
		return;
	}

	if (!core->desc[iface_idx].oobr_core) {
		NCI_ERROR(("%s: coreidx=%d is non-OOBR\n", __FUNCTION__, sii->curidx));
		return;
	}

	if (mask || val) {
		uma_mask32_wa(nci->oobr_window,
			nci->cores[sii->curidx].dmp_regs_off +
			OFFSETOF(dmp_reg_t, dmpctrl),
			~mask, val);
	}
}

uint32
nci_core_sflags(const si_t *sih, uint32 mask, uint32 val)
{
	const si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	nci_cores_t *core = &nci->cores[sii->curidx];
	int iface_idx;
	uint32 dmpstatus_wa;

	if (core->coreid == PMU_CORE_ID) {
		NCI_ERROR(("%s: Accessing PMU DMP register (ioctrl)\n", __FUNCTION__));
		return 0;
	}

	ASSERT((val & ~mask) == 0);
	ASSERT((mask & ~SISF_CORE_BITS) == 0);

	iface_idx = nci_find_first_wrapper_idx(nci, sii->curidx);

	if (iface_idx == NCI_BAD_INDEX) {
		NCI_ERROR(("%s: First Wrapper is not found\n", __FUNCTION__));
		ASSERT(0);
		return 0;
	}

	if (!core->desc[iface_idx].oobr_core) {
		NCI_ERROR(("%s: coreidx=%d is non-OOBR\n", __FUNCTION__, sii->curidx));
		return 0;
	}

	dmpstatus_wa = nci->cores[sii->curidx].dmp_regs_off +
		OFFSETOF(dmp_reg_t, dmpstatus);

	if (mask || val) {
		uma_mask32_wa(nci->oobr_window, dmpstatus_wa, ~mask, val);
	}
	return uma_read32_wa(nci->oobr_window, dmpstatus_wa);
}

uint
nci_num_slaveports(const si_t *sih, uint coreidx)
{
	const si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	const nci_cores_t *core_info = (const nci_cores_t *)&nci->cores[coreidx];
	uint32 iface_idx;
	uint32 numports = 0;

	NCI_TRACE(("%s coreidx %u\n", __FUNCTION__, coreidx));
	for (iface_idx = 0; iface_idx < core_info->iface_cnt; iface_idx++) {
		NCI_TRACE(("%s iface_idx %u BP_ID %u master %u\n",
			__FUNCTION__, iface_idx, ID_BPID(core_info->desc[iface_idx].iface_desc_1),
			IS_MASTER(core_info->desc[iface_idx].iface_desc_1)));
		/* hack for core idx 8, coreidx without APB Backplane ID */
		if (IS_MASTER(core_info->desc[iface_idx].iface_desc_1)) {
			continue;
		}
		if (core_info->desc[iface_idx].is_pmni) {
			break;
		}
	}
	if (iface_idx < core_info->iface_cnt) {
		numports = core_info->desc[iface_idx].num_addr_reg;
	}

	return numports;
}

#if defined(BCMDBG) || defined(BCMDBG_PHYDUMP)
void
nci_dumpregs(const si_t *sih, struct bcmstrbuf *b)
{
	const si_info_t *sii = SI_INFO(sih);

	bcm_bprintf(b, "ChipNum:%x, ChipRev;%x, BusType:%x, BoardType:%x, BoardVendor:%x\n\n",
		sih->chip, sih->chiprev, sih->bustype, sih->boardtype, sih->boardvendor);
	BCM_REFERENCE(sii);
	/* TODO: Implement dump regs for nci. */
}
#endif

#if defined(BCMDBG)
static void
_nci_view(osl_t *osh, aidmp_t *ai, uint32 cid, uint32 addr, bool verbose)
{
	/* TODO: This is WIP and will be developed once the
	 * implementation is done based on the NCI.
	 */
}

void
nci_view(si_t *sih, bool verbose)
{
	const si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	const nci_cores_t *core_info = (const nci_cores_t *)nci->cores;
	osl_t *osh;
	/* TODO: We need to do the structure mapping correctly based on the BOOKER/NIC type */
	aidmp_t *ai;
	uint32 cid, addr;

	ai = sii->curwrap;
	osh = sii->osh;

	if ((core_info[sii->curidx].coreid) == PMU_CORE_ID) {
		SI_ERROR(("Cannot access pmu DMP\n"));
		return;
	}
	cid = core_info[sii->curidx].coreid;
	addr = nci_get_nth_wrapper(sih, 0);
	_nci_view(osh, ai, cid, addr, verbose);
}

void
nci_viewall(si_t *sih, bool verbose)
{
	const si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	const nci_cores_t *core_info = (const nci_cores_t *)nci->cores;
	osl_t *osh;
	aidmp_t *ai;
	uint32 cid, addr;
	uint i;

	osh = sii->osh;
	for (i = 0; i < sii->numcores; i++) {
		nci_setcoreidx(sih, i);

		if ((core_info[i].coreid) == PMU_CORE_ID) {
			SI_ERROR(("Skipping pmu DMP\n"));
			continue;
		}
		ai = sii->curwrap;
		cid = core_info[i].coreid;
		addr = nci_get_nth_wrapper(sih, 0);
		_nci_view(osh, ai, cid, addr, verbose);
	}
}

/**
 * Function : nci_dump_erom
 * Description : Function dumps EROM from inforamtion cores in 'nci_info_t' data structure.
 *
 * @paramter[in]
 * @nci : This is 'nci_info_t' data structure, where all EROM parsed Cores are saved.
 *
 * Return : void
 */
#define NUM_OF_CORE_PER_PAGE	10
void
nci_dump_erom(si_t *sih, struct bcmstrbuf *b, uint page)
{
	si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = (nci_info_t *)sii->nci_info;
	nci_cores_t *core;
	interface_desc_t *desc;
	slave_port_t *sp;
	uint32 core_idx, addr_idx, iface_idx;
	uint32 core_info;
	uint32 core_idx_start = 0, core_idx_end = 0xffff;

	if (page >= 1) {
		core_idx_end = page * NUM_OF_CORE_PER_PAGE;
		core_idx_start = core_idx_end - NUM_OF_CORE_PER_PAGE;
		core_idx_end--;
	}

	bcm_bprintf_ex(b, "\nnci_dump_erom: -- EROM Dump --\n");
	for (core_idx = 0; core_idx < nci->num_cores; core_idx++) {
		if (core_idx < core_idx_start || core_idx > core_idx_end)
			continue;

		core = &nci->cores[core_idx];

		/* Core Info Register */
		core_info = core->coreinfo;
		bcm_bprintf_ex(b, "core_idx=%d COREINFO:%#x CId:%#x CUnit:%#x "
			"CRev=%#x CMfg=%#x (%s)\n", core_idx, core_info,
			core->coreid, core->coreunit, CORE_REV(core_info),
			CORE_MFG(core_info), nci_initial_parse_core_name(core->coreid));

		/* Interface Config Register */
		bcm_bprintf_ex(b, "\tIfaceCfg=%#x IfaceCnt=%#x\n",
			core->iface_cfg, core->iface_cnt);

		for (iface_idx = 0; iface_idx < core->iface_cnt; iface_idx++) {
			desc = &core->desc[iface_idx];
			/* NodePointer Register */
			bcm_bprintf_ex(b, "\t%s iface_desc_0 Master=%#x "
				"MASTER_WRAP=%#x Type=%s\n", desc->master ? "Master" : "Slave",
				desc->iface_desc_0, desc->node_ptr,
				(desc->node_type) ? "NIC-400" : "BOOKER");

			/* Interface Descriptor Register */
			bcm_bprintf_ex(b, "\t%s InterfaceDesc:%#x WOffset=%#x "
				"NoAddrReg=%#x %s_Offset=%#x\n", desc->master ? "Master" : "Slave",
				desc->iface_desc_1, GET_WORDOFFSET(desc->iface_desc_1),
				desc->num_addr_reg, desc->oobr_core ? "OOBR" : "EROM1",
				GET_COREOFFSET(desc->iface_desc_1));

			/* Slave Port Addresses */
			sp = desc->sp;
			if (!sp) {
				continue;
			}
			for (addr_idx = 0; addr_idx < desc->num_addr_reg; addr_idx++) {
				if (sp[addr_idx].extaddrl) {
					bcm_bprintf_ex(b, "\t\tSlavePortAddr[%#x]: "
						"AddrDesc=%#x al=%#x ah=%#x  extal=%#x "
						"extah=%#x\n", addr_idx,
						sp[addr_idx].adesc, sp[addr_idx].addrl,
						sp[addr_idx].addrh, sp[addr_idx].extaddrl,
						sp[addr_idx].extaddrh);
				} else {
					bcm_bprintf_ex(b, "\t\tSlavePortAddr[%#x]: "
						"AddrDesc=%#x al=%#x ah=%#x\n", addr_idx,
						sp[addr_idx].adesc, sp[addr_idx].addrl,
						sp[addr_idx].addrh);
				}
			}
		}
	}

	bcm_bprintf_ex(b, "nci_dump_erom: -- EROM Dump end --\n");
	return;
}
#endif

uint32 last_axi_error_log_status = 0;
uint32 last_axi_error_core = 0;
uint32 last_axi_error_wrap = 0;
uint32 last_axi_errlog_lo = 0;
uint32 last_axi_errlog_hi = 0;
uint32 last_axi_errlog_id = 0;
uint32 last_axi_errlog_trans_sts = 0;

#if defined(AXI_TIMEOUTS) || defined(AXI_TIMEOUTS_NIC)

static bool
nci_skip_axi_timeout_for_core(const nci_cores_t *core)
{
	return IS_BACKPLANE(core->coreinfo);
}

#endif /* AXI_TIMEOUTS || AXI_TIMEOUTS_NIC */

/*
 * Clears BP timeout/error if set on all cores.
 */
uint32
nci_clear_backplane_to(si_t *sih)
{
	uint32 ret = 0;
#if defined(AXI_TIMEOUTS) || defined(AXI_TIMEOUTS_NIC)
	const si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	uint i;

	for (i = 0; i < nci->num_cores; i++) {
		if (nci_skip_axi_timeout_for_core(&nci->cores[i])) {
			continue;
		}

		ret |= nci_clear_backplane_to_per_core(sih, nci->cores[i].coreid,
			nci->cores[i].coreunit);
	}
#endif /* AXI_TIMEOUTS || AXI_TIMEOUTS_NIC */
	return ret;
}

#if defined(AXI_TIMEOUTS) || defined(AXI_TIMEOUTS_NIC)
static bool g_backplane_logs_enabled = FALSE;

/*
 * Enable/disable backplane timeouts. When enable is true, interrupt on AXI error/timeout will be
 * enable always.
 * When cid is zero, it will enable for all the available cores.
 */
void
nci_update_backplane_timeouts(const si_t *sih, bool enable, uint32 idm_timeout_value, uint32 cid)
{
	const si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;
	uint32 idm_errctlr, idm_interrupt_mask;
	uint i, iface_idx;
	nci_cores_t *core_info;
	volatile amni_regs_t *amni;

	if ((g_backplane_logs_enabled && enable) || (!enable && !g_backplane_logs_enabled)) {
		goto exit;
	}

	if (enable) {
		idm_errctlr = IDM_ERRCTLR_BUS | IDM_ERRCTLR_ENABLE | IDM_ERRCTLR_UE;
		g_backplane_logs_enabled = TRUE;
		idm_interrupt_mask = 0;
	} else {
		idm_timeout_value = 0;
		idm_errctlr = 0;
		idm_interrupt_mask = IDM_TD_IRQ_MASK | IDM_ERR_IRQ_MASK | IDM_RESET_ACC_IRQ_MASK;
		g_backplane_logs_enabled = FALSE;
	}
	for (i = 0; i < nci->num_cores; i++) {

		core_info = &nci->cores[i];
		if (nci_skip_axi_timeout_for_core(core_info)) {
			continue;
		}

		for (iface_idx = 0; iface_idx < core_info->iface_cnt; iface_idx++) {
			interface_desc_t *ifdesc = &core_info->desc[iface_idx];

			if (!NCI_IS_INTERFACE_ERR_DUMP_ENAB(ifdesc)) {
				continue;
			}
			/* use amni_regs_t for slave also. idm_regs is always fixed from wrapper */
			nci_setcoreidx_wrap(sih, i, iface_idx);
			amni = (volatile amni_regs_t *)(uintptr)sii->curwrap;
			W_REG(sii->osh, &amni->ni.idm_interrupt_mask, idm_interrupt_mask);
			W_REG(sii->osh, &amni->ni.idm_interrupt_mask_ns, idm_interrupt_mask);
			W_REG(sii->osh, &amni->ni.idm_errctlr, idm_errctlr);

			/* Don't enable AXI timeuts on ARM and  PCIE ASNI/master. This is to avoid
			 * ARM and PCIE ASNI getting into reset/recovery if timeout is detected.
			 */
			if (!(ifdesc->master &&
				(core_info->coreid == PCIE2_CORE_ID ||
#ifdef DONGLEBUILD
				core_info->coreid == ARM_CORE_ID ||
#endif
				FALSE))) {
				W_REG(sii->osh, &amni->ni.idm_timeout_control,
					enable ? 1 : 0);
				(void)R_REG(sii->osh, &amni->ni.idm_timeout_control);
				W_REG(sii->osh, &amni->ni.idm_timeout_value, idm_timeout_value);
			}
		}
	}

exit:
	return;
}

bool
nci_is_backplane_logs_enabled(void)
{
	return g_backplane_logs_enabled;
}

/* Getting the last AXI error. Need enhancement when multiple wrappers set error. */
void
nci_wrapper_get_last_error(const si_t *sih, uint32 *error_status, uint32 *core,
	uint32 *lo, uint32 *hi, uint32 *id)
{
	*error_status = last_axi_error_log_status;
	*core = last_axi_error_core;
	*lo = last_axi_errlog_lo;
	*hi = last_axi_errlog_hi;
	*id = last_axi_errlog_id;
}

/* Function to check whether AXI timeout has been registered on a core */
uint32
nci_get_axi_timeout_reg(void)
{
	return (GOODREGS((void*)(uintptr)last_axi_errlog_lo) ? last_axi_errlog_lo : 0);
}
#endif /* AXI_TIMEOUTS || AXI_TIMEOUTS_NIC */

/**
 * Helper for logging parsed errors.
 * @param[in,out]  cont  See documentation for struct nci_error_logger_container. This fills the
 *                       last_errors container.
 */
static void
nci_error_logger(nci_error_logger_container_t *cont)
{
	void *osh = cont->osh;
	volatile idm_regs_t *idm_regs = cont->idm_regs;

	cont->error_cont->error_log_status = cont->error_sts;
	if (cont->is_secure) {
		cont->error_cont->errlog_lo = R_REG(osh, &idm_regs->idm_erraddr_lsb);
		cont->error_cont->errlog_hi = R_REG(osh, &idm_regs->idm_erraddr_msb);
		cont->error_cont->errlog_id = R_REG(osh, &idm_regs->idm_errmisc0);
		cont->error_cont->errlog_trans_sts = R_REG(osh, &idm_regs->idm_errmisc1);
		cont->error_cont->idm_access_status = idm_regs->idm_access_status;
		cont->error_cont->idm_access_readid = idm_regs->idm_access_readid;
		cont->error_cont->idm_access_writeid = idm_regs->idm_access_writeid;
		cont->error_cont->idm_reset_status = idm_regs->idm_reset_status;
		cont->error_cont->idm_interrupt_status = idm_regs->idm_interrupt_status;
	} else {
		cont->error_cont->errlog_lo = R_REG(osh, &idm_regs->idm_erraddr_lsb_ns);
		cont->error_cont->errlog_hi = R_REG(osh, &idm_regs->idm_erraddr_msb_ns);
		cont->error_cont->errlog_id = R_REG(osh, &idm_regs->idm_errmisc0_ns);
		cont->error_cont->errlog_trans_sts = R_REG(osh, &idm_regs->idm_errmisc1_ns);
		cont->error_cont->idm_access_status = idm_regs->idm_access_status_ns;
		cont->error_cont->idm_access_readid = idm_regs->idm_access_readid_ns;
		cont->error_cont->idm_access_writeid = idm_regs->idm_access_writeid_ns;
		cont->error_cont->idm_reset_status = idm_regs->idm_reset_status_ns;
		cont->error_cont->idm_interrupt_status = idm_regs->idm_interrupt_status_ns;
	}

	printf("%s on wrapper 0x%x: %sSecure %s\n",
		nci_axi_err_str[cont->err_type],
		cont->wrapper,
		(cont->is_secure ? "" : "Non-"),
		(cont->is_master ? "master (ASNI)" : "slave (xMNI)"));
	printf("errorstatus 0x%x addr MSB 0x%x LSB 0x%x\n",
		cont->error_sts,
		cont->error_cont->errlog_hi,
		cont->error_cont->errlog_lo);
	printf("errmisc0 0x%x errmisc1 0x%x\n",
		cont->error_cont->errlog_id,
		cont->error_cont->errlog_trans_sts);
	printf("access_status 0x%x access_control 0x%x interrupt_status 0x%x\n",
		R_REG(osh, &cont->error_cont->idm_access_status),
		R_REG(osh, &idm_regs->idm_access_control),
		R_REG(osh, &cont->error_cont->idm_interrupt_status));
	printf("access_readid 0x%x access_writeid 0x%x reset_control 0x%x "
		"reset_status 0x%x\n",
		R_REG(osh, &cont->error_cont->idm_access_readid),
		R_REG(osh, &cont->error_cont->idm_access_writeid),
		R_REG(osh, &idm_regs->idm_reset_control),
		R_REG(osh, &cont->error_cont->idm_reset_status));
}

/**
 * Helper for reading nci errors from a wrapper.
 * @param[in]      osh         OS handle for register operations, which is NULL for dongles using
 *                             vlsi_data to replace the EROM.
 * @param[in]      wrapper     Pointer whose value is the AXI wrapper address to query for errors.
 * @param[in]      is_master   True if this is a master(amni) wrapper, false otherwise.
 * @param[in,out]  error_cont  A container to store error information if it is found.
 * @return                     The value of the error if one was found, 0u otherwise.
 */
static uint32
nci_error_helper(void *osh, void *wrapper, bool is_master,
	nci_error_container_t *error_cont, uint32 wrapper_daddr)
{
	uint32 error_clr;
	uint32 reg_read;
	uint32 ret = 0u;
	uint err_type = 0u;
	uint err_type_ns = 0u;
	bool internal_timeout = FALSE;
	volatile idm_regs_t *idm_regs = is_master ?
		&((amni_regs_t *)wrapper)->ni :
		&((asni_regs_t *)wrapper)->ni;
	uint32 error_sts = R_REG(osh, &idm_regs->idm_errstatus);
	uint32 error_sts_ns = R_REG(osh, &idm_regs->idm_errstatus_ns);

	if ((error_sts & IDM_ERRSTATUS_ERROR_VALID) == 0u &&
		(error_sts_ns & IDM_ERRSTATUS_ERROR_VALID) == 0u) {
		/* No error */
		goto end;
	}

	error_cont->wrapper_addr = wrapper_daddr;

	switch (error_sts & IDM_ERRSTATUS_ERROR_CODE_MASK) {
		case IDM_ERRSTATUS_ILLEGAL_ADDR_DECODE:
			ret |= AXI_WRAP_STS_DECODE_ERR;
			err_type = NCI_TYPE_STR_DECODE_ERR;
			break;
		case IDM_ERRSTATUS_SLAVE_ERROR_RESP:
			ret |= AXI_WRAP_STS_SLAVE_ERR;
			err_type = NCI_TYPE_STR_SLAVE_ERR;
			break;
		case IDM_ERRSTATUS_INTERNAL_TIMEOUT:
			ret |= AXI_WRAP_STS_TIMEOUT;
			internal_timeout = TRUE;
			err_type = NCI_TYPE_STR_TIMEOUT;
			break;
	}
	switch (error_sts_ns & IDM_ERRSTATUS_ERROR_CODE_MASK) {
		case IDM_ERRSTATUS_ILLEGAL_ADDR_DECODE:
			ret |= (AXI_WRAP_STS_DECODE_ERR << AXI_WRAP_STS_NONSECURE_SHIFT);
			err_type_ns = NCI_TYPE_STR_DECODE_ERR;
			break;
		case IDM_ERRSTATUS_SLAVE_ERROR_RESP:
			ret |= (AXI_WRAP_STS_SLAVE_ERR << AXI_WRAP_STS_NONSECURE_SHIFT);
			err_type_ns = NCI_TYPE_STR_SLAVE_ERR;
			break;
		case IDM_ERRSTATUS_INTERNAL_TIMEOUT:
			ret |= (AXI_WRAP_STS_TIMEOUT << AXI_WRAP_STS_NONSECURE_SHIFT);
			err_type_ns = NCI_TYPE_STR_TIMEOUT;
			internal_timeout = TRUE;
			break;
	}

	if (error_sts & IDM_ERRSTATUS_ERROR_VALID) {
		nci_error_logger_container_t logger_container = {
			.osh = osh,
			.wrapper = wrapper_daddr,
			.idm_regs = idm_regs,
			.error_cont = error_cont,
			.error_sts = error_sts,
			.err_type = err_type,
			.is_master = is_master,
			.is_secure = TRUE,
		};
		nci_error_logger(&logger_container);
	}

	if (error_sts_ns & IDM_ERRSTATUS_ERROR_VALID) {
		nci_error_logger_container_t logger_container = {
			.osh = osh,
			.wrapper = wrapper_daddr,
			.idm_regs = idm_regs,
			.error_cont = error_cont,
			.error_sts = error_sts_ns,
			.err_type = err_type_ns,
			.is_master = is_master,
			.is_secure = FALSE,
		};
		nci_error_logger(&logger_container);
	}

	/* We are in error handler. Disable error detection before clearing error. */
	W_REG(osh, &idm_regs->idm_errctlr, 0u);

	/* Clear the error. The below bits are write 1 to clear. */
	error_clr = error_sts & (IDM_ERRSTATUS_ERROR_VALID|IDM_ERRSTATUS_ERR_ADDR_VALID|
			IDM_ERRSTATUS_UNCORRECTED_ERR|IDM_ERRSTATUS_SECOND_ERR|
			IDM_ERRSTATUS_MISC_ERROR);
	if (error_clr) {
		uint32 int_status;
		W_REG(osh, &idm_regs->idm_errstatus, error_clr);
		/* Clear interrupt status */
		int_status = R_REG(osh, &idm_regs->idm_interrupt_status);
		W_REG(osh, &idm_regs->idm_interrupt_status, int_status);
#ifdef ATE_BUILD
		printf("Clearing error_clr 0x%x\n", error_clr);
		printf("Cleared error_sts 0x%x\n", R_REG(osh, &idm_regs->idm_errstatus));
		printf("int_status 0x%x\n", int_status);
#endif
	}
	/* Clear the ns error. The below bits are write 1 to clear. */
	error_clr = error_sts_ns & (IDM_ERRSTATUS_ERROR_VALID|IDM_ERRSTATUS_ERR_ADDR_VALID|
			IDM_ERRSTATUS_UNCORRECTED_ERR|IDM_ERRSTATUS_SECOND_ERR|
			IDM_ERRSTATUS_MISC_ERROR);

	if (error_clr) {
		uint32 int_status;
		W_REG(osh, &idm_regs->idm_errstatus_ns, error_clr);
		/* Clear interrupt status */
		int_status = R_REG(osh, &idm_regs->idm_interrupt_status_ns);
		W_REG(osh, &idm_regs->idm_interrupt_status_ns, int_status);
	}

	/* if its an internal timeout exit recovery mode */
	if (internal_timeout) {
		AND_REG(osh, &idm_regs->idm_reset_control, ~NI_IDM_RESET_ENTRY);
		/* Wait for the exit of recovery */
		SPINWAIT((reg_read = R_REG(osh, &idm_regs->idm_reset_control) &
			NI_IDM_RESET_ENTRY), NCI_SPINWAIT_TIMEOUT);
	}

	/* Enable back the error detection */
	W_REG(osh, &idm_regs->idm_errctlr,
		IDM_ERRCTLR_BUS | IDM_ERRCTLR_ENABLE | IDM_ERRCTLR_UE);

end:
	return ret;
}

/* Dumps and clear AXI error/timeout for a given wrapper if set. */
static uint32
nci_error_log_dump_and_clear(si_t *sih, uint32 coreidx, uint32 iface_idx,
	void *wrapper, bool is_master, uint32 wrapper_daddr)
{
	nci_error_container_t error_cont = {0};
	uint32 retval = nci_error_helper(SI_INFO(sih)->osh, wrapper, is_master,
		&error_cont, wrapper_daddr);
	if (retval) {
		last_axi_error_core = si_coreid(sih);
		last_axi_error_wrap = wrapper_daddr;
		last_axi_error_log_status = error_cont.error_log_status;
		last_axi_errlog_lo = error_cont.errlog_lo;
		last_axi_errlog_hi = error_cont.errlog_hi;
		last_axi_errlog_id = error_cont.errlog_id;
		last_axi_errlog_trans_sts = error_cont.errlog_trans_sts;
	}
	return retval;
}

/* API to clear the back plane timeout per core. */
uint32
nci_clear_backplane_to_per_core(si_t *sih, uint coreid, uint coreunit)
{
	const si_info_t *sii = SI_INFO(sih);
	nci_info_t *nci = sii->nci_info;

	int ret = AXI_WRAP_STS_NONE;
	void *wrapper;
	uint32 iface_idx;
	nci_cores_t *core_info;
	uint32 current_coreidx = si_coreidx(sih);
	uint32 target_coreidx = nci_findcoreidx(sih, coreid, coreunit);
	bool restore_core = FALSE;
	uint32 wrapper_daddr = 0;

	if (coreid && (target_coreidx != current_coreidx)) {

		nci_setcoreidx(sih, target_coreidx);

		if (si_coreidx(sih) != target_coreidx) {
			/* Unable to set the core */
			printf("%s: Set Core Failed: coreid:%x, unit:%d, target_coreidx:%d\n",
				__FUNCTION__, coreid, coreunit, target_coreidx);
			ret = AXI_WRAP_STS_SET_CORE_FAIL;
			goto end;
		}
		restore_core = TRUE;
	} else {
		/* Update CoreID to current Code ID */
		coreid = nci_coreid(sih, sii->curidx);
	}

	core_info = &nci->cores[target_coreidx];
	for (iface_idx = 0; iface_idx < core_info->iface_cnt; iface_idx++) {

		if (!NCI_IS_INTERFACE_ERR_DUMP_ENAB(&core_info->desc[iface_idx])) {
			continue;
		}

		wrapper_daddr = _nci_get_curwrap(nci, target_coreidx, iface_idx);

		if (BCM6719_CHIP(sih->chip) && (OSL_SLICE(si_osh(sih)) == 0)) {
			/* bcm6719_corerev[chiprev] */
			const uint32 bcm6719_corerev[3] = { 142, 142, 151 };
			uint32 corerev;

			ASSERT(CHIPREV(sih->chiprev) < 3);

			corerev = bcm6719_corerev[CHIPREV(sih->chiprev)];

			NCI_TRACE(("%s corerev %d wrapper_daddr 0x%x start 0x%x end 0x%x\n",
				__FUNCTION__, corerev, wrapper_daddr,
				SI_NI700_CFGNI_ADDR_START(sih, corerev),
				SI_NI700_CFGNI_ADDR_END(sih, corerev)));

			if (!SI_NI700_CFGNI_ADDR_IS_IN_RANGE(sih, corerev, wrapper_daddr)) {
				NCI_TRACE(("%s skip wrapper_daddr 0x%x\n",
					__FUNCTION__, wrapper_daddr));
				continue;
			}
		}

		nci_setcoreidx_wrap(sih, target_coreidx, iface_idx);
		wrapper = (void *)(uintptr)sii->curwrap;

		ret |= nci_error_log_dump_and_clear(sih, target_coreidx, iface_idx,
			wrapper, core_info->desc[iface_idx].master, wrapper_daddr);
	}
end:
	if (restore_core) {
		if (nci_setcoreidx(sih, current_coreidx) == NULL) {
			/* Unable to set the core */
			return ID32_INVALID;
		}
	}
	return ret;
}
