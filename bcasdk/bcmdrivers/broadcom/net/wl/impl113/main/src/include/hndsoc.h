/*
 * Broadcom HND chip & on-chip-interconnect-related definitions.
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
 * $Id: hndsoc.h 879993 2026-10-05 08:09:12Z $
 */

#ifndef	_HNDSOC_H
#define	_HNDSOC_H

/* Include the soci specific files */
#include <sbconfig.h>
#include <aidmp.h>

/*
 * SOC Interconnect Address Map.
 * All regions may not exist on all chips.
 */
#define SI_SDRAM_BASE		0x00000000	/* Physical SDRAM */
#define SI_PCI_MEM		0x08000000	/* Host Mode sb2pcitranslation0 (64 MB) */
#define SI_PCI_MEM_SZ		(64 * 1024 * 1024)
#define SI_PCI_CFG		0x0c000000	/* Host Mode sb2pcitranslation1 (64 MB) */
#define	SI_SDRAM_SWAPPED	0x10000000	/* Byteswapped Physical SDRAM */
#define SI_SDRAM_R2		0x80000000	/* Region 2 for sdram (512 MB) */

#ifndef SI_ENUM_BASE_DEFAULT
#define SI_ENUM_BASE_DEFAULT		0x18000000	/* Enumeration space base */
#endif

#define SI_ENUM_BASE_BP_POV_2x2AX_PA	0x84000000	/**< 2x2 ax core specific phys addr */
#define SI_ENUM_BASE_BP_2x2AX		SI_ENUM_BASE_BP_POV_2x2AX_PA /* to-be-obsoleted macro */

#define SI_ENUM_BASE_BP_POV_2x2BE_PA	0x90000000	/**< 2x2 be core specific phys addr */

#ifndef SI_WRAP_BASE_DEFAULT
#define SI_WRAP_BASE_DEFAULT		0x18100000	/* Wrapper space base */
#endif

#if defined(BCMQT) && (BCMQT == VEL_COREONLY_SIM)
/* Veloce simulation of WLAN slice(s) only */
#define DUALSLICE_DEV_A_PHYS_ADDR     0xFC000000 /**< 1st wlan embedded dev addr, cpu perspective */
#define DUALSLICE_DEV_B_PHYS_ADDR     0xFD000000 /**< 2nd wlan embedded dev addr, cpu perspective */
#define DUALSLICE_11BEDEV_A_PHYS_ADDR 0xE8000000 /**< 1st wlan embedded dev addr, cpu perspective */
#define DUALSLICE_11BEDEV_B_PHYS_ADDR 0xD8000000 /**< 2nd wlan embedded dev addr, cpu perspective */
#define TRISLICE_11BNDEV_C_PHYS_ADDR_V 0xC8000000 /**< 3rd wlan embedded dev addr cpu perspective */
#else /* BCMQT && (BCMQT == VEL_COREONLY_SIM) */
#define DUALSLICE_DEV_A_PHYS_ADDR     0x85000000 /**< 1st wlan embedded dev addr, cpu perspective */
#define DUALSLICE_DEV_B_PHYS_ADDR     0x86000000 /**< 2nd wlan embedded dev addr, cpu perspective */
#define DUALSLICE_11BEDEV_A_PHYS_ADDR 0x90000000 /**< 1st wlan embedded dev addr, cpu perspective */
#define DUALSLICE_11BEDEV_B_PHYS_ADDR 0x98000000 /**< 2nd wlan embedded dev addr, cpu perspective */
#endif /* BCMQT && (BCMQT == VEL_COREONLY_SIM) */
#define DUAL_11BEDEV_OTHERSLICE_PHYSADDR 0x98000000    /**< other core from this core perspective */

/* in 6775 we have 3 slices, so we need to define the embedded dev addr for each slice */
#define TRISLICE_11BNDEV_A_PHYS_ADDR  0x90000000 /**< 1st wlan embedded dev addr core perspective */
#define TRISLICE_11BNDEV_B_PHYS_ADDR  0x98000000 /**< 2nd wlan embedded dev addr core perspective */
#define TRISLICE_11BNDEV_C_PHYS_ADDR  0xA0000000 /**< 3rd wlan embedded dev addr core perspective */

#if defined(BCMQT) && (BCMQT == VEL_COREONLY_SIM)
/**
 * 6775 tri-slice Veloce: Map CPU address to UBUS address for inter-slice communication.
 * In Veloce, host sees 0xE8/0xD8/0xC8, but cores use UBUS addresses 0x90/0x98/0xA0.
 * On real chip, host address equals UBUS address.
 */
#define TRISLICE_HOST_TO_UBUS_ADDR(host_addr) \
	(((host_addr) == DUALSLICE_11BEDEV_A_PHYS_ADDR) ? TRISLICE_11BNDEV_A_PHYS_ADDR : \
	 ((host_addr) == DUALSLICE_11BEDEV_B_PHYS_ADDR) ? TRISLICE_11BNDEV_B_PHYS_ADDR : \
	 ((host_addr) == TRISLICE_11BNDEV_C_PHYS_ADDR_V) ? TRISLICE_11BNDEV_C_PHYS_ADDR : \
	 (host_addr))
#else /* BCMQT && (BCMQT == VEL_COREONLY_SIM) */
/* On real chip, host address equals UBUS address. */
#define TRISLICE_HOST_TO_UBUS_ADDR(host_addr) (host_addr)
#endif /* BCMQT && (BCMQT == VEL_COREONLY_SIM) */

/* these 2 define's will be removed when references in PHYSW code have been updated */
#define BCM47622_DEV_A_PHYS_ADDR DUALSLICE_DEV_A_PHYS_ADDR
#define BCM47622_DEV_B_PHYS_ADDR DUALSLICE_DEV_B_PHYS_ADDR

/** new(er) chips started locating their chipc core at a different BP address than 0x1800_0000 */
#ifdef DONGLEBUILD
// firmware is always compiled for a particular chip
#define SI_ENUM_BASE_PA(sih) \
	(((sih) && (OSL_SLICE(si_osh(sih)) == 1)) ? \
	(SI_ENUM_BASE_DEFAULT | SI_SLICE1_ADDR_OFFSET) : SI_ENUM_BASE_DEFAULT)
#define SI_WRAP_BASE(sih)	SI_WRAP_BASE_DEFAULT
/** returns physical addr of chipcommon wrapper from the AXI backplane (eg, BME) point of view */
#define SI_ENUM_BASE_BP_POV_PA(sih)	SI_ENUM_BASE_PA(sih)
#define SI_WRAP_BASE_BP(sih)	SI_WRAP_BASE(sih)
#define SI_SLICE0_ENUM_BASE_PA(sih)	SI_ENUM_BASE_DEFAULT
#else
/*
 * NIC and DHD driver binaries should support both old(er) and new(er) chips at the same time.
 * SI_ENUM_BASE_PA() returns a host physical (so not a host logical) address.
 */
/** returns physical addr of chipcommon core from host CPU perspective */
#define SI_ENUM_BASE_PA(sih)	((sih)->enum_base_pa)
/** returns physical addr of chipcommon wrapper from host CPU perspective */
#define SI_WRAP_BASE(sih)	(SI_ENUM_BASE_PA(sih) + 0x00100000)
/* SI_ENUM_BASE_BP_POV_PA() and SI_WRAP_BASE_BP() were introduced for the 2x2 ax core. These cores
 * are embedded in chips with a UBUS backplane, and only support NIC driver mode. Address
 * translation takes place in the host CPU -> WLAN core direction, which explains the need for these
 * macro's.
 */
/** returns physical addr of chipcommon core from AXI backplane (eg, BME) point-of-view */
#define SI_ENUM_BASE_BP_POV_PA(sih)	((sih)->enum_base_bp_pov_pa)
/** returns physical addr of chipcommon wrapper from the backplane (eg, BME) point-of-view */
#define SI_WRAP_BASE_BP(sih)	(SI_ENUM_BASE_BP_POV_PA(sih) + 0x00100000)
#define SI_SLICE0_ENUM_BASE_PA(sih)	(SI_ENUM_BASE_PA(sih) & ~SI_SLICE1_ADDR_OFFSET)
#endif /* DONGLEBUILD */

/**< SI_ENUM_BASE_BP() is an to-be-obsoleted name still used by several components */
#define SI_ENUM_BASE_BP(sih)	SI_ENUM_BASE_BP_POV_PA(sih)

/** returns virtual address of chipcommon core */
#define SI_ENUM_BASE_VA(sih)	((sih)->enum_base_va)

/* Delta between CPU and AXI/Backplane physical address spaces */
#define SI_CPU_AXI_ADDR_DELTA(sih) \
	(SI_ENUM_BASE_PA(sih) - SI_ENUM_BASE_BP_POV_PA(sih))

/* Convert an AXI/Backplane physical address to a CPU physical address */
#define SI_AXI_TO_CPU_ADDR_PA(sih, axi_addr_pa) \
	((axi_addr_pa) + SI_CPU_AXI_ADDR_DELTA(sih))

/* Convert a CPU physical address to an AXI/Backplane physical address */
#define SI_CPU_TO_AXI_ADDR_PA(sih, cpu_addr_pa) \
	((cpu_addr_pa) - SI_CPU_AXI_ADDR_DELTA(sih))

/* Convert a CPU physical address to virtual address using static enum_base mapping */
#if defined(DONGLEBUILD)
#define SI_PA_TO_VA(sih, addr_pa)	((volatile void*)(addr_pa))
#else /* !DONGLEBUILD */
#define SI_PA_TO_VA(sih, addr_pa)	si_pa_to_va((sih), (addr_pa))
#endif /* !DONGLEBUILD */

/* Convert a virtual address to CPU physical address using static enum_base mapping */
#if defined(DONGLEBUILD)
#define SI_VA_TO_PA(sih, addr_va)	((uint32)(uintptr)(addr_va))
#else /* !DONGLEBUILD */
#define SI_VA_TO_PA(sih, addr_va)	si_va_to_pa((sih), (addr_va))
#endif /* !DONGLEBUILD */

#define SI_CORE_SIZE		0x1000	/* each core gets 4Kbytes for registers */

#ifndef SI_MAXCORES
#ifdef _RTE_
#define	SI_MAXCORES		16	/* Max cores (this is arbitrary, for software
					 * convenience and could be changed if we
					 * make any larger chips
					 */
#else
#define	SI_MAXCORES		34	/* NorthStar has more cores */
#endif /* _RTE_ */
#endif /* SI_MAXCORES */

#define	SI_MAXBR		4	/* Max bridges (this is arbitrary, for software
					 * convenience and could be changed if we
					 * make any larger chips
					 */

#define	SI_FASTRAM		0x19000000	/* On-chip RAM on chips that also have DDR */
#define	SI_FASTRAM_SWAPPED	0x19800000

#define	SI_FLASH2		0x1c000000	/* Flash Region 2 (region 1 shadowed here) */
#define	SI_FLASH2_SZ		0x02000000	/* Size of Flash Region 2 */
#define	SI_FLASH1		0x1fc00000	/* MIPS Flash Region 1 */
#define	SI_FLASH1_SZ		0x00400000	/* MIPS Size of Flash Region 1 */
#define	SI_FLASH_WINDOW		0x01000000	/* Flash XIP Window */

#define SI_NS_NANDFLASH		0x1c000000	/* NorthStar NAND flash base */
#define SI_NS_NORFLASH		0x1e000000	/* NorthStar NOR flash base */
#define SI_NS_ROM		0xfffd0000	/* NorthStar ROM */
#define	SI_NS_FLASH_WINDOW	0x02000000	/* Flash XIP Window */

#define	SI_ARMCA7_ROM		0x00000000	/* ARM Cortex-A7 ROM */
#ifndef SI_ARMCA7_RAM
#define	SI_ARMCA7_RAM		0x00200000	/* ARM Cortex-A7 RAM */
#endif
#define	SI_ARMCA53_ROM		0x00000000	/* ARM Cortex-A53 ROM */
#define	SI_ARM_FLASH1		0xffff0000	/* ARM Flash Region 1 */
#define	SI_ARM_FLASH1_SZ	0x00010000	/* ARM Size of Flash Region 1 */
#define SI_CCI400_S3_CTL_OFFSET	0x00304000	/* CCI 400 S3 SNOOP Control register offset */
#define SI_CCI500_S1_CTL_OFFSET	0x00602000	/* CCI 500 S1 SNOOP Control register offset */

#define SI_SFLASH		0x14000000
#define SI_PCI_DMA		0x40000000	/* Client Mode sb2pcitranslation2 (1 GB) */
#define SI_PCI_DMA2		0x80000000	/* Client Mode sb2pcitranslation2 (1 GB) */
#define SI_PCI_DMA_SZ		0x40000000	/* Client Mode sb2pcitranslation2 size in bytes */
#define SI_PCIE_DMA_L32		0x00000000	/* PCIE Client Mode sb2pcitranslation2
						 * (2 ZettaBytes), low 32 bits
						 */
#define SI_PCIE_DMA_H32		0x80000000	/* PCIE Client Mode sb2pcitranslation2
						 * (2 ZettaBytes), high 32 bits
						 */

#define SI_NI700_CFGNI_OFFSET				0x200000

#define SI_NI700_CFGNI_OFFSET_START_REV142		0x1000
#define SI_NI700_CFGNI_OFFSET_START_REV143		0x20000
#define SI_NI700_CFGNI_OFFSET_START_REV151		0x1000
#define SI_NI700_CFGNI_OFFSET_START_REV152		0x1E000

#define SI_NI700_CFGNI_OFFSET_END_REV142		0x1FFFF
#define SI_NI700_CFGNI_OFFSET_END_REV143		0x35FFF
#define SI_NI700_CFGNI_OFFSET_END_REV151		0x1DFFF
#define SI_NI700_CFGNI_OFFSET_END_REV152		0x31FFF

#define SI_NI700_CFGNI_PHY_SLAVE_OFFSET_REV141		0x01C000
#define SI_NI700_CFGNI_PHY_SLAVE_OFFSET_REV142		0x01E000
#define SI_NI700_CFGNI_PHY_SLAVE_OFFSET_REV143		0x034000
#define SI_NI700_CFGNI_IDM_RESET_CONTROL		0x000140

#define SI_NI700_CFGNI_MAC_MASTER_I2_ADDR_REV142	0x2820d000
#define SI_NI700_CFGNI_MAC_SLAVE_I1_ADDR_REV142		0x28215000
#define SI_NI700_CFGNI_MAC_SLAVE_I2_ADDR_REV142		0x28216000

#define SI_NI700_CFGNI_ADDR_START(sih, corerev)  \
	(SI_SLICE0_ENUM_BASE_PA(sih) + SI_NI700_CFGNI_OFFSET + \
	((corerev) == 142 ? SI_NI700_CFGNI_OFFSET_START_REV142 : \
	(corerev) == 143 ? SI_NI700_CFGNI_OFFSET_START_REV143 : \
	(corerev) == 151 ? SI_NI700_CFGNI_OFFSET_START_REV151 : \
	SI_NI700_CFGNI_OFFSET_START_REV152))

#define SI_NI700_CFGNI_ADDR_END(sih, corerev) \
	(SI_SLICE0_ENUM_BASE_PA(sih) + SI_NI700_CFGNI_OFFSET + \
	((corerev) == 142 ? SI_NI700_CFGNI_OFFSET_END_REV142 : \
	(corerev) == 143 ? SI_NI700_CFGNI_OFFSET_END_REV143 : \
	(corerev) == 151 ? SI_NI700_CFGNI_OFFSET_END_REV151 : \
	SI_NI700_CFGNI_OFFSET_END_REV152))

#define SI_NI700_CFGNI_ADDR_IS_IN_RANGE(sih, corerev, addr) \
	((addr) >= SI_NI700_CFGNI_ADDR_START((sih), (corerev)) && \
	(addr) <= SI_NI700_CFGNI_ADDR_END((sih), (corerev)))

#define	UBUS_BRIDGE_ID		0x90

/* APB bridge code */
#define	APB_BRIDGE_ID		0x135		/* APB Bridge 0, 1, etc. */

/* core codes */
#define	NODEV_CORE_ID		0x700		/* Invalid coreid */
#define	CC_CORE_ID		0x800		/* chipcommon core */
#define	ILINE20_CORE_ID		0x801		/* iline20 core */
#define	SRAM_CORE_ID		0x802		/* sram core */
#define	SDRAM_CORE_ID		0x803		/* sdram core */
#define	PCI_CORE_ID		0x804		/* pci core */
#define	MIPS_CORE_ID		0x805		/* mips core */
#define	ENET_CORE_ID		0x806		/* enet mac core */
#define	CODEC_CORE_ID		0x807		/* v90 codec core */
#define	USB_CORE_ID		0x808		/* usb 1.1 host/device core */
#define	ADSL_CORE_ID		0x809		/* ADSL core */
#define	ILINE100_CORE_ID	0x80a		/* iline100 core */
#define	IPSEC_CORE_ID		0x80b		/* ipsec core */
#define	UTOPIA_CORE_ID		0x80c		/* utopia core */
#define	PCMCIA_CORE_ID		0x80d		/* pcmcia core */
#define	SOCRAM_CORE_ID		0x80e		/* internal memory core */
#define	MEMC_CORE_ID		0x80f		/* memc sdram core */
#define	OFDM_CORE_ID		0x810		/* OFDM phy core */
#define	EXTIF_CORE_ID		0x811		/* external interface core */
#define	D11_CORE_ID		0x812		/* 802.11 MAC core */
#define	APHY_CORE_ID		0x813		/* 802.11a phy core */
#define	BPHY_CORE_ID		0x814		/* 802.11b phy core */
#define	GPHY_CORE_ID		0x815		/* 802.11g phy core */
#define	MIPS33_CORE_ID		0x816		/* mips3302 core */
#define	USB11H_CORE_ID		0x817		/* usb 1.1 host core */
#define	USB11D_CORE_ID		0x818		/* usb 1.1 device core */
#define	USB20H_CORE_ID		0x819		/* usb 2.0 host core */
#define	USB20D_CORE_ID		0x81a		/* usb 2.0 device core */
#define	SDIOH_CORE_ID		0x81b		/* sdio host core */
#define	ROBO_CORE_ID		0x81c		/* roboswitch core */
#define	ATA100_CORE_ID		0x81d		/* parallel ATA core */
#define	SATAXOR_CORE_ID		0x81e		/* serial ATA & XOR DMA core */
#define	GIGETH_CORE_ID		0x81f		/* gigabit ethernet core */
#define	PCIE_CORE_ID		0x820		/* pci express core */
#define	NPHY_CORE_ID		0x821		/* 802.11n 2x2 phy core */
#define	SRAMC_CORE_ID		0x822		/* SRAM controller core */
#define	MINIMAC_CORE_ID		0x823		/* MINI MAC/phy core */
#define	ARM11_CORE_ID		0x824		/* ARM 1176 core */
#define	ARM7S_CORE_ID		0x825		/* ARM7tdmi-s core */
#define	LPPHY_CORE_ID		0x826		/* 802.11a/b/g phy core */
#define	PMU_CORE_ID		0x827		/* PMU core */
#define	SSNPHY_CORE_ID		0x828		/* 802.11n single-stream phy core */
#define	SDIOD_CORE_ID		0x829		/* SDIO device core */
#define	ARMCM3_CORE_ID		0x82a		/* ARM Cortex M3 core */
#define	HTPHY_CORE_ID		0x82b		/* 802.11n 4x4 phy core */
#define	MIPS74K_CORE_ID		0x82c		/* mips 74k core */
#define	GMAC_CORE_ID		0x82d		/* Gigabit MAC core */
#define	DMEMC_CORE_ID		0x82e		/* DDR1/2 memory controller core */
#define	PCIERC_CORE_ID		0x82f		/* PCIE Root Complex core */
#define	OCP_CORE_ID		0x830		/* OCP2OCP bridge core */
#define	SC_CORE_ID		0x831		/* shared common core */
#define	AHB_CORE_ID		0x832		/* OCP2AHB bridge core */
#define	SPIH_CORE_ID		0x833		/* SPI host core */
#define	I2S_CORE_ID		0x834		/* I2S core */
#define	DMEMS_CORE_ID		0x835		/* SDR/DDR1 memory controller core */
#define	DEF_SHIM_COMP		0x837		/* SHIM component in ubus/6362 */

#define ACPHY_CORE_ID		0x83b		/* Dot11 ACPHY */
#define PCIE2_CORE_ID		0x83c		/* pci express Gen2 core */
#define USB30D_CORE_ID		0x83d		/* usb 3.0 device core */
#define ARMCR4_CORE_ID		0x83e		/* ARM CR4 CPU */
#define GCI_CORE_ID		0x840		/* GCI Core */
#define SR_CORE_ID		0x841		/* SR_CORE ID */
#define M2MDMA_CORE_ID          0x844           /* memory to memory dma */
#define CMEM_CORE_ID		0x846		/* CNDS DDR2/3 memory controller */
#define ARMCA7_CORE_ID		0x847		/* ARM CA7 CPU */
#define SYSMEM_CORE_ID		0x849		/* System memory core */
#define HUB_CORE_ID		0x84b           /* Hub core ID */
#define HWA_CORE_ID		0x851		/* HWA core ID */
#define HWSPC_CORE_ID		HWA_CORE_ID	/* HWSPC core ID: the same as HWA */
#define AVS_CORE_ID		0x853		/* AVS core ID */
#define MLC_CORE_ID		0x895		/* MLC core ID */
#define EIB_CORE_ID		0x896		/* EIB core ID */

/* per https://confluence.broadcom.net/display/WLAN/BCM6717+A0+Backplane+Architecture */
#define ARMCA53_CORE_ID		0x898		/* ARM CA53 CPU */
#define CCI400_CORE_ID          0x420		/* CCI-400 */
#define CCI500_CORE_ID          0x422		/* CCI-500 */
#define RADIODIG_CORE_ID        0x84a
#define GPIO_TRACE_CORE_ID      0x854

#define EROM_VENDOR_BRCM        0x800
#define HND_OOBR_CORE_ID        0x85c           /* Hnd oob router core ID */

#define APB_BRIDGE_CORE_ID	0x135		/* APB bridge core ID */
#define AXI_CORE_ID		0x301		/* AXI/GPV core ID */
#define EROM_CORE_ID		0x366		/* EROM core ID */
#define OOB_ROUTER_CORE_ID	0x367		/* OOB router core ID */
#define GIC400_CORE_ID		0x377		/* External GIC400 core ID */
#define DEF_AI_COMP		0xfff		/* Default component, in ai chips it maps all
						 * unused address ranges
						 */

#define NS_PCIEG2_CORE_ID	0x501		/* PCIE Gen 2 core */
#define NS_DMA_CORE_ID		0x502		/* DMA core */
#define NS_SDIO3_CORE_ID	0x503		/* SDIO3 core */
#define NS_USB20_CORE_ID	0x504		/* USB2.0 core */
#define NS_USB30_CORE_ID	0x505		/* USB3.0 core */
#define NS_A9JTAG_CORE_ID	0x506		/* ARM Cortex A9 JTAG core */
#define NS_DDR23_CORE_ID	0x507		/* Denali DDR2/DDR3 memory controller */
#define NS_ROM_CORE_ID		0x508		/* ROM core */
#define NS_NAND_CORE_ID		0x509		/* NAND flash controller core */
#define NS_QSPI_CORE_ID		0x50a		/* SPI flash controller core */
#define NS_CCB_CORE_ID		0x50b		/* ChipcommonB core */
#define NS_SOCRAM_CORE_ID	0x50e		/* internal memory core */
#define	ARMCA9_CORE_ID		0x510		/* ARM Cortex A9 core (ihost) */
#define	NS_IHOST_CORE_ID	ARMCA9_CORE_ID	/* ARM Cortex A9 core (ihost) */
#define AMEMC_CORE_ID		0x52e		/* DDR1/2 memory controller core */
#define ALTA_CORE_ID		0x534		/* I2S core */
#define DDR23_PHY_CORE_ID	0x5dd

#define SI_PCI1_MEM     0x40000000  /* Host Mode sb2pcitranslation0 (64 MB) */
#define SI_PCI1_CFG     0x44000000  /* Host Mode sb2pcitranslation1 (64 MB) */
#define SI_PCIE1_DMA_H32		0xc0000000	/* PCIE Client Mode sb2pcitranslation2
						 * (2 ZettaBytes), high 32 bits
						 */
#define NS_PCIEG2_CORE_REV_B0	0x7		/* NS-B0 PCIE Gen 2 core rev */

/* There are TWO constants on all HND chips: SI_ENUM_BASE_DEFAULT above,
 * and chipcommon being the first core:
 */
#define	SI_CC_IDX		0
/* SOC Interconnect types (aka chip types) */
#define	SOCI_SB			0
#define	SOCI_AI			1
#define	SOCI_UBUS		2
#define	SOCI_NAI		3
#define SOCI_DVTBUS		4 /* BCM7XXX Digital Video Tech bus */
#define SOCI_NCI                6 /* NCI (non coherent interconnect) i.e. BOOKER */

/* Common core control flags */
#define	SICF_BIST_EN		0x8000
#define	SICF_PME_EN		0x4000
#define	SICF_CORE_BITS		0x3ffc
#define	SICF_FGC		0x0002
#define	SICF_EIB_EN		SICF_FGC
#define	SICF_CLOCK_EN		0x0001

/* Common core status flags */
#define	SISF_BIST_DONE		0x8000
#define	SISF_BIST_ERROR		0x4000
#define	SISF_GATED_CLK		0x2000
#define	SISF_DMA64		0x1000
#define	SISF_CORE_BITS		0x0fff

/* Norstar core status flags */
#define SISF_NS_BOOTDEV_MASK	0x0003	/* ROM core */
#define SISF_NS_BOOTDEV_NOR	0x0000	/* ROM core */
#define SISF_NS_BOOTDEV_NAND	0x0001	/* ROM core */
#define SISF_NS_BOOTDEV_ROM	0x0002	/* ROM core */
#define SISF_NS_BOOTDEV_OFFLOAD	0x0003	/* ROM core */
#define SISF_NS_SKUVEC_MASK	0x000c	/* ROM core */

/* dot11 core-specific status flags */
#define	SISF_MINORREV_D11_SHIFT	16
#define	SISF_MINORREV_D11_MASK	0xF

/* A register that is common to all cores to
 * communicate w/PMU regarding clock control.
 */
#define SI_CLK_CTL_ST		0x1e0		/* clock control and status */
#define SI_PWR_CTL_ST		0x1e8		/* For memory clock gating */

/* clk_ctl_st register */
#define	CCS_FORCEALP		0x00000001	/* force ALP request */
#define	CCS_FORCEHT		0x00000002	/* force HT request */
#define	CCS_FORCEILP		0x00000004	/* force ILP request */
#define	CCS_ALPAREQ		0x00000008	/* ALP Avail Request */
#define	CCS_HTAREQ		0x00000010	/* HT Avail Request */
#define	CCS_FORCEHWREQOFF	0x00000020	/* Force HW Clock Request Off */
#define CCS_HQCLKREQ		0x00000040	/* HQ Clock Required */
#define CCS_USBCLKREQ		0x00000100	/* USB Clock Req */
#define CCS_SECICLKREQ		0x00000100	/* SECI Clock Req */
#define CCS_ARMFASTCLOCKREQ	0x00000100	/* ARM CA7 fast clock request */
#define CCS_SFLASH_CLKREQ	0x00000200	/* Sflash clk request */
#define CCS_AVBCLKREQ		0x00000400	/* AVB Clock enable request */
#define CCS_ERSRC_REQ_MASK	0x00000700	/* external resource requests */
#define CCS_ERSRC_REQ_SHIFT	8
#define	CCS_ALPAVAIL		0x00010000	/* ALP is available */
#define	CCS_HTAVAIL		0x00020000	/* HT is available */
#define CCS_BP_ON_ALP		0x00040000	/* RO: Backplane is running on ALP clock */
#define CCS_BP_ON_HT		0x00080000	/* RO: Backplane is running on HT clock */
#define CCS_ARMFASTCLOCKSTATUS	0x01000000	/* Fast CPU clock is running */
#define CCS_ERSRC_STS_MASK	0x07000000	/* external resource status */
#define CCS_ERSRC_STS_SHIFT	24
#define CCS_SECI_AVAIL		0x01000000	/* RO: SECI is available  */

/* Not really related to SOC Interconnect, but a couple of software
 * conventions for the use the flash space:
 */

/* Minumum amount of flash we support */
#define FLASH_MIN		0x00020000	/* Minimum flash size */

/* A boot/binary may have an embedded block that describes its size  */
#define	BISZ_OFFSET		0x3e0		/* At this offset into the binary */
#define	BISZ_MAGIC		0x4249535a	/* Marked with this value: 'BISZ' */
#define	BISZ_MAGIC_IDX		0		/* Word 0: magic */
#define	BISZ_TXTST_IDX		1		/*	1: text start */
#define	BISZ_TXTEND_IDX		2		/*	2: text end */
#define	BISZ_DATAST_IDX		3		/*	3: data start */
#define	BISZ_DATAEND_IDX	4		/*	4: data end */
#define	BISZ_BSSST_IDX		5		/*	5: bss start */
#define	BISZ_BSSEND_IDX		6		/*	6: bss end */
#define BISZ_SIZE		7		/* descriptor size in 32-bit integers */

/* Boot/Kernel related defintion and functions */
#define	SOC_BOOTDEV_ROM		0x00000001
#define	SOC_BOOTDEV_PFLASH	0x00000002
#define	SOC_BOOTDEV_SFLASH	0x00000004
#define	SOC_BOOTDEV_NANDFLASH	0x00000008

#define	SOC_KNLDEV_NORFLASH	0x00000002
#define	SOC_KNLDEV_NANDFLASH	0x00000004

#define PMU_BASE_OFFSET	0x00012000	/* PMU offset is changed for ccrev >= 56 */

/* MAC CPU Cluster CPU DBG register definitions */
/* register offsets */
#define CPU_DBG_RSTCTL		0x00
#define CPU_DBG_GLOBAL_CTL	0x04
#define CPU_DBG_DMA_CTL		0x08
#define CPU_DBG_TIMEOUT		0x0C
#define CPU0_DBG_WMASK		0x1C
#define CPU1_DBG_WMASK		0x3C
#define CPU2_DBG_WMASK		0x5C
#define CPU3_DBG_WMASK		0x7C
#define CPU4_DBG_WMASK		0x21C
#define CPU5_DBG_WMASK		0x23C
#define CPU6_DBG_WMASK		0x25C
#define CPU7_DBG_WMASK		0x27C
#define CPU_DBG_RD_CTL		0x90
#define CPU_DBG_HWEVT_MASK	0x94
#define CPU_DBG_RD0		0xA0
#define CPU_DBG_RD1		0xA4
#define CPU_DBG_RD2		0xA8
#define CPU_DBG_RD3		0xAC
#define CPU_DBG_STS0		0xB0
#define CPU_DBG_STS1		0xB4
#define CPU_DBG_STS2		0xB8
#define CPU_DBG_STS3		0xBC
#define CPU_DBG_STS4		0xC0
#define CPU_DBG_REGS_SKIP1_REV133	0x94	   // unused reg in rev 133
#define CPU_DBG_REGS_SKIP2_REV133	0x98	   // unused reg in rev 133
#define CPU_DBG_REGS_SKIP1_GT_REV140	0xB4
#define CPU_DBG_REGS_SKIP2_GT_REV140	0xB8
#define CPU_DBG_REGS_SKIP3_GT_REV140	0xBC
#define CPU_DBG_REGS_SKIP1_REV141	0xDC
#define CPU_DBG_REGS_SKIP2_REV141	0xE0
#define CPU_DBG_REGS_SKIP3_REV141	0xE4
#define CPU_DBG_REGS_SKIP4_REV141	0xE8
#define CPU_DBG_REGS_MAX		240	   // 1st WLAN MAC register max
#define CPU_DBG_REGS_MAX_REV141		252	   // register space size, revid > 140
#define CPU_DBG_REGS_OFFSET_EX		528	   // 2nd WLAN MAC regs offset
#define CPU_DBG_REGS_MAX_EX		668	   // 2nd WLAN MAC register max

/* Max number of 16-byte entries in CPU DBG memory (32k bytes total) */
#define DBGLOGMEM_ENTRY_CT	2048

#define CPU_DBG_GLOBAL_CTL_EN	(1 << 0)
#define CPU_DBG_GLOBAL_CTL_RDEN	(1 << 1)
#define CPU_DBG_GLOBAL_CTL_DMA	(1 << 2)
#define CPU_DBG_GLOBAL_CTL_MODE	(1 << 3)

#define CPU_DBG_DMA_CTL_TO_EN	(1 << 4)

#define CPU_DBG_STS4_WRAPAROUND	(1 << 31)

/* DMA header sequence number is 8 bits */
#define CPU_DBG_MAX_SEQNUM	0xff

/* msglevel bits in CPUx_DBG_WMASK registers */
#define CPU_DBG_MSGLEVEL_NBITS	4
#define CPU_DBG_MSGLEVEL_SHIFT	12
#define CPU_DBG_MSGLEVEL_MASK	BCM_MASK(CPU_DBG_MSGLEVEL)

/* pseudo-Id used for MAC/PHY hw events */
#define CPUC_ID_HWEVT	15

/* 6719 has 2 slices but only one does CPUDBG DMA (slice1 = 143/152) */
#define CPU_DBG_6719_NODMA_MACREV 143
#define CPU_DBG_6719C0_NODMA_MACREV 152
#define IS_CPU_DBG_6719_NODMA_MACREV(rev) \
	(((rev) == CPU_DBG_6719_NODMA_MACREV) || \
	 ((rev) == CPU_DBG_6719C0_NODMA_MACREV))

/* CPU DBG hw events */
#define PKTPROC_ST_MAX	32
#define PKTPROC_ST_MASK	(PKTPROC_ST_MAX - 1)
/* beginning bit for hw event signals */
#define HWEVT_SIG_START	6
#define HWEVT_SIG_END	31
#define HWEVT_SIG_MASK	~((1 << HWEVT_SIG_START) - 1)
#define HWEVT_MASK	(PKTPROC_ST_MASK | HWEVT_SIG_MASK)

#endif /* _HNDSOC_H */
