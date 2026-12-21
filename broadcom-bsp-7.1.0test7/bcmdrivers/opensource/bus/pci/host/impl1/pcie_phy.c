/*
   Copyright (c) 2025 Broadcom
   All Rights Reserved

   <:label-BRCM:2025:DUAL/GPL:standard

   Unless you and Broadcom execute a separate written software license
   agreement governing use of this software, this software is licensed
   to you under the terms of the GNU General Public License version 2
   (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
   with the following added to such license:

   As a special exception, the copyright holders of this software give
   you permission to link this software with independent modules, and
   to copy and distribute the resulting executable under terms of your
   choice, provided that you also meet, for each linked independent
   module, the terms and conditions of the license of that module.
   An independent module is a module which is not derived from this
   software.  The special exception does not apply to any modifications
   of the software.

   Not withstanding the above, under no circumstances may you combine
   this software in any way with any other Broadcom software provided
   under a license other than the GPL, without Broadcom's express prior
   written consent.

   :>
 */
#include <linux/device.h>
#include <linux/firmware.h>
#include <linux/iopoll.h>
#include <linux/mfd/syscon.h>
#include <linux/module.h>
#include <linux/phy.h>
#include <linux/phy/phy.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>
#include <linux/of_device.h>
#include <linux/bitfield.h>
#include <linux/pci.h>
#include <linux/fs.h>
#include <linux/slab.h>
#include <linux/uaccess.h>

#include <pmc_core_api.h>
#include "pcie_hcd.h"
#include "pcie-bcm963xx.h"
#include "pcie_phy.h"
#include "pcie_phy_dev.h"

/*
 * +-----------------------------------------------------
 *  Defines
 * +-----------------------------------------------------
 */
/* Misc constants and masks */
#define PMI_RETRY                           3
#define PMI_OP_CMPL_RETRY                   30
#define PMI_DEV_ID                          1
#define MDIO_PORT_ID                        0
#define MDIO_ADDR_REG                       0x1F

/* pram interface */
#define SERDES_PRAM_INTF_ENABLE             SERDES_PRAM_CTRL_INTF_EN
#define SERDES_PRAM_INTF_DISABLE            0

#define SERDES_PONCODE_DEF                  0xA

#define PCIE_PHY_READ_SLEEP_USECS           100
#define PCIE_PHY_READ_TIMEOUT_USECS         5000


/* microcode */
#define UC_CMD_CALC_CRC                     20
#define UC_CMD_READY_TIMEOUT                100
#define UC_DSC_READY_FOR_CMD                0x80

/* External ucode image file format */
#define EXT_UC_IMG_HDR_MAGIC                0xdeafc0ed
#define EXT_UC_IMG_HDR_SIZE_MAX             4000
#define EXT_UC_IMG_CRC_TOKEN                "%^IMAGE_CRC"
#define EXT_UC_IMG_VER_TOKEN                "%^VERSION"
#define EXT_UC_IMG_SIZE_TOKEN               "%^IMAGE_SIZE"

/*
 * +-----------------------------------------------------
 *  Macros
 * +-----------------------------------------------------
 */
#define pcie_phy_read_poll_timeout(phc, reg, val, cond)               \
	read_poll_timeout_atomic(pcie_hcd_read_reg, val, cond,            \
	    PCIE_PHY_READ_SLEEP_USECS, PCIE_PHY_READ_TIMEOUT_USECS,       \
	    false, phc, reg);

/*
 * Call external phy device operation if exists, otherwise call internal phy
 * device operation
 */
#define PCIE_PHY_OPS(op)                                    \
static int noinline pcie_phy_ops_##op(struct pcie_phy *phydev)     \
{                                                           \
	int rc = 0;                                             \
	if (phydev->ext_phy && (phydev->ext_phy->ops)->op) {    \
	    rc = phy_##op(phydev->ext_phy);                     \
	} else if ((phydev->ops)->op) {                         \
	    rc = (phydev->ops)->op(phydev);                     \
	}                                                       \
	return rc;                                              \
}

PCIE_PHY_OPS(init);
PCIE_PHY_OPS(exit);
PCIE_PHY_OPS(power_on);
PCIE_PHY_OPS(power_off);

/*
 * +-----------------------------------------------------
 *  Structures
 * +-----------------------------------------------------
 */
/*
 * VTMON code to rescal PONCODE table entry
 * @poncode:  . Rescal PONCODE
 * @vcode:      VTMON Code
 */
struct rescal_entry {
	u16 vcode;
	u8 poncode;
};

/*
 * VTMON code to rescal PONCODE table
 * @rev:     Serdes Revision
 * @ver:     Table Version
 * @def:     Default value
 * @rcal_v2: Use V2 version of rescal API
 * @entry:   entry Arrays
 */
struct rescal_table {
	int rev;
	int ver;
	int def;
	int rcal_v2;
	struct rescal_entry entry[RESCAL_VAL_MAX + 1];
};

/*
 * PHY Ucode Version
 */
union phy_uc_ver {
	u16 data;
	struct {
	    u16 rc:4;     /* bit 0-3 */
	    u16 patch:4;  /* bit 4-7 */
	    u16 minor:4;  /* bit 8-11 */
	    u16 major:4;  /* bit 12-15 */
	};
};

/*
 * PHY Ucode image control block
 * @ucode:       Pointer to ucode image (built-in or dynamically allocated)
 * @size:        Size of ucode image
 * @crc:         CRC value
 * @version:     Version string (from external file, or built-in constant)
 * @is_external: Flag indicating if using external ucode
 * @usage_count: Reference count for external ucode
 */
struct phy_uc_image {
	const u8 *ucode;
	size_t   size;
	u32      crc;
	char     version[32];
	bool     is_external;
	int      usage_count;
};

/*
 * External Ucode Image File Header
 * @magic:    Magic number (0xdeafc0ed)
 * @hdr_size: Size of header (excluding magic and size fields)
 * @uc_size:  Size of ucode image
 */
struct ext_uc_file_hdr {
	u32 magic;
	u32 hdr_size;
	u32 uc_size;
};


/*
 * +-----------------------------------------------------
 *  Local Function prototype
 * +-----------------------------------------------------
 */
static int pcie_phy_merlin_power_on(struct pcie_phy *phy);
static int pcie_phy_merlin_power_off(struct pcie_phy *phy);
static int pcie_phy_merlin_config(struct pcie_phy *phy_dev);
static int pcie_phy_merlin_init(struct pcie_phy *phy);
static int pcie_phy_merlin_exit(struct pcie_phy *phy);
static int pcie_phy_merlin8_init(struct pcie_phy *phy);
static int pcie_phy_merlin7_init(struct pcie_phy *phy);

static u32 pmi_prepare_addr_reg(u16 reg, u16 block, u16 lane, u16 lane_offset,
	u16 cast);
static s32 pmi_read_compare(struct pcie_hc_core *phc, u16 reg, u16 block,
	u16 lane, u16 lane_offset, u16 cast, u16 cmp, u16 retry);

/*
 * +-----------------------------------------------------
 *  external Function prototype
 * +-----------------------------------------------------
 */
/* External NVRAM variable for ucode path */
extern char pcie_phy_ucode_path[];

/*
 * +-----------------------------------------------------
 *  Global variables
 * +-----------------------------------------------------
 */
static char pcie_phy_serdes_name[PCIE_PHY_SERDES_MAX][SERDES_NAME_LEN_MAX] = {
	"Viper", "BlackShark", "Merlin8", "Merlin8-ext", "Merlin7", "Merlin7-ext"
};

static char pcie_phy_serdes_name_na[SERDES_NAME_LEN_MAX] = "N/A";

/* Shared Merlin8 ucode information (initialized with built-in values) */
static struct phy_uc_image merlin_pcieg3_uc_image = {
	.ucode = merlin_pcieg3_ucode_image,
	.size = MERLIN_PCIEG3_UCODE_IMAGE_SIZE,
	.crc = MERLIN_PCIEG3_UCODE_IMAGE_CRC,
	.version = MERLIN_PCIEG3_UCODE_IMAGE_VERSION,
	.is_external = false,
	.usage_count = 0
};

static char pcie_phy_process_name[PCIE_PHY_PROCESS_MAX][SERDES_NAME_LEN_MAX] = {
	"28HPM", "16FFC", "8NM", "7NM"
};

static char pcie_phy_freq_name[PCIE_PHY_FREQ_MAX][SERDES_NAME_LEN_MAX] = {
	"50MHz", "80MHz"
};

/* merlin8 (external phy) device oeprations */
const struct pcie_phy_ops pcie_phy_merlin8_ext_ops = {
	.init = pcie_phy_merlin8_init,
	.exit = pcie_phy_merlin_exit,
	.power_on = NULL,
	.power_off = NULL,
};

/* merlin8 device oeprations */
const struct pcie_phy_ops pcie_phy_merlin8_ops = {
	.init = pcie_phy_merlin8_init,
	.exit = pcie_phy_merlin_exit,
	.power_on = pcie_phy_merlin_power_on,
	.power_off = pcie_phy_merlin_power_off,
};

/* merlin7 (external phy) device oeprations */
const struct pcie_phy_ops pcie_phy_merlin7_ext_ops = {
	.init = pcie_phy_merlin7_init,
	.exit = pcie_phy_merlin_exit,
	.power_on = NULL,
	.power_off = NULL,
};

/* merlin7 device oeprations */
const struct pcie_phy_ops pcie_phy_merlin7_ops = {
	.init = pcie_phy_merlin7_init,
	.exit = pcie_phy_merlin_exit,
	.power_on = pcie_phy_merlin_power_on,
	.power_off = pcie_phy_merlin_power_off,
};


/* phy serdes device oeprations table */
struct pcie_phy pcie_phy_devs[PCIE_PHY_SERDES_MAX] = {
	{ .serdes = PCIE_PHY_VIPER,       .ops = NULL, },
	{ .serdes = PCIE_PHY_BLACKSHARK,  .ops = NULL, },
	{ .serdes = PCIE_PHY_MERLIN8,     .ops = &pcie_phy_merlin8_ops, },
	{ .serdes = PCIE_PHY_MERLIN8_EXT, .ops = &pcie_phy_merlin8_ext_ops, },
	{ .serdes = PCIE_PHY_MERLIN7,     .ops = &pcie_phy_merlin7_ops, },
	{ .serdes = PCIE_PHY_MERLIN7_EXT, .ops = &pcie_phy_merlin7_ext_ops, },
};

/*
 * 68375 A0 Variation table provided by PHY team based on the following
 *  parameters
 *
 * PCIE_AVDD0P75    0.75
 * RREF             4530
 * LSB              0.00087890625
 * R                2400
 * Parasitic        0.021
 */
static struct rescal_table rescal_table_rev11 = {
	.rev = 0x11, .ver = 0, .def = 9, .rcal_v2 = 0,
	.entry = {
	    /*
	     *  R         Compensate Measured     Convert     ADC   ADC    PON CODE
	     *  variation                         to          Code  Code
	     *  (%)       (%)        V            LSB         (DEC) (HEX)
	     */
	    { /* 0.233  -0.233  0.5122925221  582.8750474  583  */ 0x247, 0b0000},
	    { /* 0.194  -0.194  0.5045708186  574.0894648  574  */ 0x23E, 0b0001},
	    { /* 0.156  -0.156  0.4972591982  565.7704656  566  */ 0x236, 0b0010},
	    { /* 0.121  -0.121  0.4907025122  558.3104139  558  */ 0x22E, 0b0011},
	    { /* 0.088  -0.088  0.4846706555  551.4475013  551  */ 0x227, 0b0100},
	    { /* 0.057  -0.057  0.4791324854  545.1462945  545  */ 0x221, 0b0101},
	    { /* 0.028  -0.028  0.4740603252  539.3753034  539  */ 0x21B, 0b0110},
	    { /* 0.000   0.000  0.4692597403  533.9133045  534  */ 0x216, 0b0111},
	    { /* -0.026  0.026  0.4648846748  528.9354522  529  */ 0x211, 0b1000},
	    { /* -0.051  0.051  0.4607508933  524.2321275  524  */ 0x20C, 0b1001},
	    { /* -0.075  0.075  0.4568481013  519.7916174  520  */ 0x208, 0b1010},
	    { /* -0.098  0.098  0.4531668062  515.6031218  516  */ 0x204, 0b1011},
	    { /* -0.11   0.11   0.4512685571  513.4433361  513  */ 0x201, 0b1100},
	    { /* -0.14   0.14   0.4465887696  508.1187779  508  */ 0x1FC, 0b1101},
	    { /* -0.159  0.159  0.4436725751  504.8007965  505  */ 0x1F9, 0b1110},
	    { /* -0.178  0.178  0.4407925298  501.523945   502  */ 0x1F6, 0b1111}
	}
};

/*
 * 68375 B0 Variation table (ver1) provided by PHY team based on the following
 *  parameters
 *
 * PCIE_AVDD0P75    0.75
 * RREF             4530
 * LSB              0.000878906
 * R                2400
 * Parasitic        0
 */
static struct rescal_table rescal_table_rev21_ver1 = {
	.rev = 0x21, .ver = 1, .def = 9, .rcal_v2 = 0,
	.entry = {
	    /*
	     *  R         Compensate Measured     Convert     ADC   ADC    PON CODE
	     *  variation                         to          Code  Code
	     *  (%)       (%)        V            LSB         (DEC) (HEX)
	     */
	    { /* 0.233  -0.233  0.533292522   606.7683807  607  */ 0x25F, 0b0000},
	    { /* 0.194  -0.194  0.525570819   597.9827981  598  */ 0x256, 0b0001},
	    { /* 0.156  -0.156  0.518259198   589.6637989  590  */ 0x24E, 0b0010},
	    { /* 0.121  -0.121  0.511702512   582.2037472  582  */ 0x246, 0b0011},
	    { /* 0.088  -0.088  0.505670655   575.3408347  575  */ 0x23F, 0b0100},
	    { /* 0.057  -0.057  0.500132485   569.0396279  569  */ 0x239, 0b0101},
	    { /* 0.028  -0.028  0.495060325   563.2686367  563  */ 0x233, 0b0110},
	    { /* 0.000   0.000  0.49025974    557.8066378  558  */ 0x22E, 0b0111},
	    { /* -0.026  0.026  0.485884675   552.8287855  553  */ 0x229, 0b1000},
	    { /* -0.051  0.051  0.481750893   548.1254608  548  */ 0x224, 0b1001},
	    { /* -0.075  0.075  0.477848101   543.6849508  544  */ 0x220, 0b1010},
	    { /* -0.098  0.098  0.474166806   539.4964551  539  */ 0x21B, 0b1011},
	    { /* -0.11   0.11   0.472268557   537.3366694  537  */ 0x219, 0b1100},
	    { /* -0.14   0.14   0.46758877    532.0121112  532  */ 0x214, 0b1101},
	    { /* -0.159  0.159  0.464672575   528.6941299  529  */ 0x211, 0b1110},
	    { /* -0.178  0.178  0.46179253    525.4172783  525  */ 0x20D, 0b1111}
	}
};

/*
 * 68375 B0 Variation table (ver2) provided by PHY team based on the following
 *  parameters
 *
 * PCIE_AVDD0P75    0.75
 * RREF             4530
 * LSB              0.0011090088
 * R                2400
 * Parasitic        0
 */
static struct rescal_table rescal_table_rev21_ver2 = {
	.rev = 0x21, .ver = 2, .def = 9, .rcal_v2 = 1,
	.entry = {
	    /*
	     *  R         Compensate Measured     Convert     ADC   ADC    PON CODE
	     *  variation                         to          Code  Code
	     *  (%)       (%)        V            LSB         (DEC) (HEX)
	     */
	    { /* 0.233    -0.233    0.5332925221 480.8731251 481 */ 0x1E1, 0b0000 },
	    { /* 0.194    -0.194    0.5255708186 473.9104179 474 */ 0x1DA, 0b0001 },
	    { /* 0.156    -0.156    0.5182591982 467.3174851 467 */ 0x1D3, 0b0010 },
	    { /* 0.121    -0.121    0.5117025122 461.4052812 461 */ 0x1CD, 0b0011 },
	    { /* 0.088    -0.088    0.5056706555 455.9663192 456 */ 0x1C8, 0b0100 },
	    { /* 0.057    -0.057    0.5001324854 450.9725174 451 */ 0x1C3, 0b0101 },
	    { /* 0.028    -0.028    0.4950603252 446.3989196 446 */ 0x1BE, 0b0110 },
	    { /* 0        0         0.4902597403 442.0702028 442 */ 0x1BA, 0b0111 },
	    { /* -0.026   0.026     0.4858846748 438.1251795 438 */ 0x1B6, 0b1000 },
	    { /* -0.051   0.051     0.4817508933 434.3977235 434 */ 0x1B2, 0b1001 },
	    { /* -0.075   0.075     0.4778481013 430.8785521 431 */ 0x1AF, 0b1010 },
	    { /* -0.098   0.098     0.4741668062 427.5591058 428 */ 0x1AC, 0b1011 },
	    { /* -0.11    0.11      0.4722685571 425.8474430 426 */ 0x1AA, 0b1100 },
	    { /* -0.14    0.14      0.4675887696 421.6276500 422 */ 0x1A6, 0b1101 },
	    { /* -0.159   0.159     0.4646725751 418.9980996 419 */ 0x1A3, 0b1110 },
	    { /* -0.178   0.178     0.4617925298 416.4011452 416 */ 0x1A0, 0b1111 }
	}
};

/*
 * 68375 B0 Variation table (ver3) provided by PHY team based on the following
 *  parameters
 *
 * PCIE_AVDD0P75    0.75
 * RREF             4530
 * LSB              0.0011090088
 * R                2400
 * Parasitic        0
 */
static struct rescal_table rescal_table_rev21_ver3 = {
	.rev = 0x21, .ver = 3, .def = 9, .rcal_v2 = 1,
	.entry = {
	    /*
	     *  R         Compensate Measured     Convert     ADC   ADC    PON CODE
	     *  variation                         to          Code  Code
	     *  (%)       (%)        V            LSB         (DEC) (HEX)
	     */
	    { /* 0.233    -0.233    0.5332925221 480.8731251 481 */ 0x1E1, 0b0010 },
	    { /* 0.194    -0.194    0.5255708186 473.9104179 474 */ 0x1DA, 0b0011 },
	    { /* 0.156    -0.156    0.5182591982 467.3174851 467 */ 0x1D3, 0b0100 },
	    { /* 0.121    -0.121    0.5117025122 461.4052812 461 */ 0x1CD, 0b0101 },
	    { /* 0.088    -0.088    0.5056706555 455.9663192 456 */ 0x1C8, 0b0101 },
	    { /* 0.057    -0.057    0.5001324854 450.9725174 451 */ 0x1C3, 0b0101 },
	    { /* 0.028    -0.028    0.4950603252 446.3989196 446 */ 0x1BE, 0b0110 },
	    { /* 0        0         0.4902597403 442.0702028 442 */ 0x1BA, 0b0111 },
	    { /* -0.026   0.026     0.4858846748 438.1251795 438 */ 0x1B6, 0b0111 },
	    { /* -0.051   0.051     0.4817508933 434.3977235 434 */ 0x1B2, 0b0111 },
	    { /* -0.075   0.075     0.4778481013 430.8785521 431 */ 0x1AF, 0b1000 },
	    { /* -0.098   0.098     0.4741668062 427.5591058 428 */ 0x1AC, 0b1001 },
	    { /* -0.11    0.11      0.4722685571 425.8474430 426 */ 0x1AA, 0b1010 },
	    { /* -0.14    0.14      0.4675887696 421.6276500 422 */ 0x1A6, 0b1010 },
	    { /* -0.159   0.159     0.4646725751 418.9980996 419 */ 0x1A3, 0b1011 },
	    { /* -0.178   0.178     0.4617925298 416.4011452 416 */ 0x1A0, 0b1011 }
	}
};

/*
 * rescal table list
 */
static struct rescal_table *rescal_tables[] = {
	&rescal_table_rev11,
	&rescal_table_rev21_ver1,
	&rescal_table_rev21_ver2,
	&rescal_table_rev21_ver3,
};

/*
 * +-----------------------------------------------------
 *  Local inline functions
 * +-----------------------------------------------------
 */

/* Find the rescal table for a given serdes rev and table version */
static inline struct rescal_table *find_rescal_table(int rev, int ver) {
	int i;

	for (i = 0; i < ARRAY_SIZE(rescal_tables); i++) {
	    if ((rescal_tables[i]->rev == rev) && (rescal_tables[i]->ver == ver)) {
	        return rescal_tables[i];
	    }
	}

	return NULL;
}

/* Write bitmask (read, clear, write) of phy register */
static inline int pcie_phy_write_bmask(struct pcie_hc_core *phc, u16 lane,
	u16 reg, u16 data, u16 mask) {
	u16 block = (reg >> 4) & 0xFFF;
	u16 val;

	/* Read the register */
	reg &= 0x000F;
	pcie_phy_pmi_read(phc, reg, block, lane, 0, 0, &val);

	/* Update the masked bits */
	val &= ~mask;
	val |= (data & mask);

	/* Write back the new value */
	return pcie_phy_pmi_write(phc, reg, block, lane, 0, 0, val);
}

/*
 * +-----------------------------------------------------
 *  Local Functions
 * +-----------------------------------------------------
 */
/*
 * Function pmi_prepare_addr_reg (reg, block, lane, lane_offset, cast)
 *
 *   Parameters:
 *    reg  ... PHY register corresponding to the given block
 *    block... PHY register block
 *    lane ... Lane number (0,1)
 *    lane_offset... 0 (always) as #lane never exceeds 1
 *    cast ... Unicast (0) broadcast (0xF)
 *
 *   Description:
 *    return PMI_ADDRESS_REG value to be written based on input paramters
 *
 *   Return: register value to be written
 */
static u32 pmi_prepare_addr_reg(u16 reg, u16 block, u16 lane, u16 lane_offset,
	u16 cast)
{
	u32 pmi_addr;

	pmi_addr = RC_DL_SERDES_PMI_ADDR_REG_ADDR(reg) |
	            RC_DL_SERDES_PMI_ADDR_BLOCK_ADDR(block) |
	            RC_DL_SERDES_PMI_ADDR_LANE_NUM(lane) |
	            RC_DL_SERDES_PMI_ADDR_LANE_OFFSET(lane_offset) |
	            RC_DL_SERDES_PMI_ADDR_UNICAST_BCAST(cast) |
	            RC_DL_SERDES_PMI_ADDR_DEV_ID(PMI_DEV_ID);

	return pmi_addr;
}

/*
 * Function pcie_phy_pmi_write (phc, reg, block, lane, lane_offset, cast, data)
 *
 *   Parameters:
 *    phc  ... Pointer to PCI host controller data structure
 *    reg  ... PHY register corresponding to the given block
 *    block... PHY register block
 *    lane ... Lane number (0,1)
 *    lane_offset... 0 (always) as #lane never exceeds 1
 *    cast ... unicast (0) broadcast (0xF)
 *    data ... data value to be written to the register
 *
 *   Description:
 *    Write PHY register contents using PMI interface
 *
 *   Return: 0 - on success, -ve on failure
 */
int pcie_phy_pmi_write(struct pcie_hc_core *phc, u16 reg, u16 block, u16 lane,
	u16 lane_offset, u16 cast, u16 data)
{
	int rc;
	u32 pmi_addr, pmi_cmd, pmi_data;

	pmi_addr = pmi_prepare_addr_reg(reg, block, lane, lane_offset, cast);

	/* Serdes PMI address cycle */
	pcie_hcd_write_reg(pmi_addr, phc, RC_DL_SERDES_PMI_ADDR_REG);

	/* Serdes PMI write command cycle */
	pmi_cmd = data;
	pmi_cmd |= RC_DL_SERDES_PMI_WDATA_WCMD;
	pcie_hcd_write_reg(pmi_cmd, phc, RC_DL_SERDES_PMI_WDATA_REG);

	/* Poll for the write complete */
	rc = pcie_phy_read_poll_timeout(phc, RC_DL_SERDES_PMI_WDATA_REG, pmi_data,
	                ((pmi_data & RC_DL_SERDES_PMI_WDATA_WCMD) == 0));
	if (rc) {
	    HCD_ERROR_RL("Phy [%d] pmi write(0x%x,0x%x,0x%x) error: %d\n",
	        phc->info.id, block, reg, data, rc);
	} else {
	    HCD_LOG_MDIO("Phy [%d]  pmi_write(0x%x, 0x%x, 0x%x, 0x%x, 0x%x)\n",
	        phc->info.id, block, reg, lane, cast, data);
	}

	return rc;
}

/*
 * Function pcie_phy_pmi_read (phc, reg, block, lane, lane_offset, cast, data)
 *
 *   Parameters:
 *    phc  ... Pointer to PCI host controller data structure
 *    reg  ... PHY register corresponding to the given block
 *    block... PHY register block
 *    lane ... Lane number (0,1)
 *    lane_offset... 0 (always) as #lane never exceeds 1
 *    cast ... unicast (0) broadcast (0xF)
 *    data ... pointer to the location where read information is stored
 *
 *   Description:
 *     Read PHY register contents using PMI interface
 *
 *   Return: 0 - on success, -ve on failure
 */
int pcie_phy_pmi_read(struct pcie_hc_core *phc, u16 reg, u16 block, u16 lane,
	u16 lane_offset, u16 cast, u16 *data)
{
	int rc;
	u32 pmi_addr, pmi_cmd, pmi_data;

	pmi_addr = pmi_prepare_addr_reg(reg, block, lane, lane_offset, cast);

	/* Serdes PMI address cycle */
	pcie_hcd_write_reg(pmi_addr, phc, RC_DL_SERDES_PMI_ADDR_REG);

	/* Serdes PMI command cycle */
	pmi_cmd = RC_DL_SERDES_PMI_WDATA_RCMD;
	pcie_hcd_write_reg(pmi_cmd, phc, RC_DL_SERDES_PMI_WDATA_REG);
	rc = pcie_phy_read_poll_timeout(phc, RC_DL_SERDES_PMI_WDATA_REG, pmi_data,
	                ((pmi_data & RC_DL_SERDES_PMI_WDATA_WCMD) == 0));
	if (rc)
	    goto err_pmi_read;

	/* Serdes PMI read cycle */
	rc = pcie_phy_read_poll_timeout(phc, RC_DL_SERDES_PMI_RDATA_REG, pmi_data,
	                (pmi_data & RC_DL_SERDES_PMI_RDATA_VALID));
	if (rc)
	    goto err_pmi_read;

	*data = (u16)(pmi_data & RC_DL_SERDES_PMI_RDATA_DATA_MASK);

	HCD_LOG_MDIO("Phy [%d]  pmi_read(0x%x, 0x%x, 0x%x, 0x%x) = 0x%x\n",
	    phc->info.id, block, reg, lane, cast, *data);


	return rc;

err_pmi_read:
	*data = 0xdead;
	HCD_ERROR_RL("Phy [%d] pmi read(0x%x, 0x%x) error: %d\n", phc->info.id,
	    block, reg, rc);

	return rc;
}

/*
 * Function pmi_read_compare (phc, reg, block, lane, lane_offset, cast, cmp,
 *                            retry)
 *
 *   Parameters:
 *    phc   ... Pointer to PCIe host controller data structure
 *    reg   ... PHY register corresponding to the given block
 *    block ... PHY register block
 *    lane  ... Lane number (0,1)
 *    lane_offset... 0 (always) as #lane never exceeds 1
 *    cast  ... Unicast (0) broadcast (0xF)
 *    cmp   ... Register value to compare against
 *    retry ... Number of read retries on comparison failure
 *
 *   Description:
 *    Read the register for matching value until the specified number of retries
 *
 *   Return: 0 - on success, -ve on failure
 */
static s32 pmi_read_compare(struct pcie_hc_core *phc, u16 reg, u16 block,
	u16 lane, u16 lane_offset, u16 cast, u16 cmp, u16 retry)
{
	u16 data;
	s32 result = 0;

	HCD_FN_ENT();
	do {
	    result = pcie_phy_pmi_read(phc, reg, block, lane, lane_offset,
	                cast, &data);
	    if (result != 0) {
	        HCD_ERROR("Phy [%d] %s error: %d\n", phc->info.id, __func__,
	            result);
	        return result;
	    }

	    if (data & cmp)
	        break;
	    udelay(10);
	} while (--retry);

	result = result || !(data & cmp);

	if (result != 0) {
	    HCD_ERROR("Phy [%d] %s error: %d, data 0x%x, cmp 0x%x\n",
	        phc->info.id, __func__, result, data, cmp);
	}

	HCD_FN_EXT();
	return result;
}

/*
 * Function get_rescal_poncode (phc)
 *
 *   Parameters:
 *    phc   ... Pointer to PCIe host controller data structure
 *
 *   Description:
 *    Read VTMON code and covnvert it to Rescal PONCODE
 *
 *   Return: rescal poncode
 */
static u8 get_rescal_poncode(struct pcie_hc_core *phc)
{
	struct pcie_phy *phy_dev = &phc->phy_dev;
	struct rescal_table *rescal_table = NULL;
	u8 poncode = RESCAL_VAL_INV;
	u16 vcode, curr_diff = USHRT_MAX;
	int tmon = 0, temp = 0;
	int vmon = 0, i = 0;

	HCD_FN_ENT();

	/*
	 * Check if user has set phy_rescal override value
	 * (RESCAL_VAL_INV means not set)
	 */
	if (phc->cfg.phy_rescal <= RESCAL_VAL_MAX) {
	    poncode = phc->cfg.phy_rescal;
	    HCD_LOG("Phy [%d] using phy_rescal override => PONCODE [0x%x]\n",
	        phc->info.id, poncode);
	    HCD_FN_RET_VAL(poncode);
	}

	/* Select rescal table */
	{
	    int ver;
	    int rev = phy_dev->revid2;

	    ver = (rev == 0x11) ? 0 : HCD_GET_NIBBLE(phc->cfg.phy_rescal, 1);
	    if ((rev == 0x21) && ((ver < 1) || (ver > 3))) {
	        ver = 3; /* default */
	    }

	    rescal_table = find_rescal_table(rev, ver);
	}

	/* Try to get PMC resistor calibration value first */
	if (rescal_table) {
	    int rc;

	    if (rescal_table->rcal_v2) {
	        rc = GetRCalSetting_1UM_VERT_V2(&vmon, &tmon);

	        if (rc != kPMC_NO_ERROR) {
	            /*
	             * V2 rescal API unavailable/failed on this SoC; fall back to
	             * the V1 API and the equivalent ver1 table for this rev.
	             */
	            HCD_WARN("Phy [%d] RESCAL V2 failed (rc %d), falling back to "
	                "V1 / ver1 table\n", phc->info.id, rc);

	            tmon = 0;
	            rescal_table = find_rescal_table(rescal_table->rev, 1);
	            rc = GetRCalSetting_1UM_VERT(&vmon);
	        }
	    } else {
	        rc = GetRCalSetting_1UM_VERT(&vmon);
	    }

	    if ((rc != kPMC_NO_ERROR) || (rescal_table == NULL)) {
	         /* SoC does not support ResCal */
	         HCD_FN_RET_VAL(poncode);
	    }

	    if (rescal_table->ver == 3) {
	        /*
	         * Convert tmon to temparature in milli degree celcius
	         * T = (418.67 - 0.5086 * o_ADC_data)(degC)
	         * T(milli) = (418670 - (5086 * o_ADC_data)/10) (degC)
	         */
	        temp = 418670 - ((5086 * tmon) / 10);
	        HCD_LOG("Phy [%d] TMON [0x%x] => TEMP [%d.%03d degC]\n",
	            phc->info.id, tmon, temp/1000, temp%1000);
	    }
	    HCD_INFO("Phy [%d] RESCAL Rev:%x Ver:%d VMON [0x%x], TMON [0x%x]\n",
	        phc->info.id, rescal_table->rev, rescal_table->ver, vmon, tmon);

	    /* Use table suggested default value first */
	    poncode = rescal_table->def;
	} else {
	    HCD_ERROR("Phy [%d] Unable to determine rescal table\n", phc->info.id);
	    HCD_FN_RET_VAL(poncode);
	}

	/*  Use fixed poncode of "1001" if temperature is 60C or above */
	if ((rescal_table->ver == 3) && (temp >= 60000)) {
	    HCD_ERROR("Phy [%d] temp [%d] > 60C, using default poncode [%d]\n",
	        phc->info.id, temp, poncode);
	    HCD_FN_RET_VAL(poncode);
	}

	vcode = (u16)vmon;
	if ((vcode > rescal_table->entry[0].vcode) ||
	    (vcode < rescal_table->entry[RESCAL_VAL_MAX].vcode)) {
	    HCD_ERROR("Phy [%d] vmon code [0x%x] out of range [0x%x - 0x%x]\n",
	        phc->info.id, vcode, rescal_table->entry[0].vcode,
	        rescal_table->entry[RESCAL_VAL_MAX].vcode);
	}

	/* Convert vcode to poncode based on the lookup table */
	for (i = 0; i <= RESCAL_VAL_MAX; i++) {
	    s32 diff = abs(rescal_table->entry[i].vcode - vcode);

	    if (diff < curr_diff) {
	        curr_diff = diff;
	        poncode = rescal_table->entry[i].poncode;
	    }
	}

	HCD_LOG("Phy [%d] RESCAL Rev:%x Ver:%d VCODE [0x%x] => PONCODE [0x%x]\n",
	    phc->info.id, rescal_table->rev, rescal_table->ver, vcode, poncode);

	HCD_FN_RET_VAL(poncode);
}

/*
 * Function pcie_phy_init_uc_image (phc)
 *
 *   Parameters:
 *    phc   ... Pointer to PCIe host controller data structure
 *
 *   Description:
 *    Load and validate external Merlin8 ucode from binary file
 *    Binary format:
 *      - magic number (4 bytes): 0xdeafc0ed
 *      - header size (4 bytes): size of header (not exceeding 4000)
 *      - ucode size (4 bytes): size of ucode image
 *      - header (variable): space-separated param/value tuples
 *        Required: %^IMAGE_CRC <value>
 *        Optional: %^VERSION <string>
 *      - ucode image (variable): actual ucode data
 *
 *   Return: 0 - on success, -ve on failure
 */
static int pcie_phy_init_uc_image(struct pcie_hc_core *phc)
{
	struct phy_uc_image *uc_image = &merlin_pcieg3_uc_image;
	const char *filepath;
	struct file *fp = NULL;
	loff_t pos = 0;
	struct ext_uc_file_hdr file_hdr;
	char *hdr_buf = NULL;
	u8 *ucode_buf = NULL;
	int ret = -EINVAL;
	char *token, *param_str;
	u32 image_crc = 0;
	char version_str[32] = {0};
	bool crc_found = false;

	HCD_FN_ENT();

	/* merlinX phy uses ucode here */
	if (PCIE_PHY_SERDES(phc) < PCIE_PHY_MERLIN8) {
	    HCD_FN_EXT();
	    return 0;
	}

	/* Check external/internal ucode is already initialized */
	if ((uc_image->usage_count++ > 0) || (uc_image->is_external == true) ||
	     (strlen(pcie_phy_ucode_path) <= 0)) {
	    HCD_FN_EXT();
	    return 0;
	}

	/* Load external ucode for the first core if path is specified */
	filepath = pcie_phy_ucode_path;
	HCD_INFO("ucode file : %s\n", pcie_phy_ucode_path);

	/* Open the file */
	fp = filp_open(filepath, O_RDONLY, 0);
	if (IS_ERR(fp)) {
	    HCD_LOG("failed to open ucode file [%s]: %ld\n",
	        filepath, PTR_ERR(fp));
	    ret = PTR_ERR(fp);
	    goto cleanup;
	}

	/* Read header (magic, hdr_size, uc_size) */
	ret = kernel_read(fp, (char *)&file_hdr, sizeof(file_hdr), &pos);
	if (ret != sizeof(file_hdr)) {
	    HCD_ERROR("failed to read ucode file header\n");
	    ret = -EIO;
	    goto cleanup;
	}

	HCD_INFO("ucode file_hdr: [0x%08x 0x%08x 0x%08x]\n",
	    file_hdr.magic, file_hdr.hdr_size, file_hdr.uc_size);

	/* Validate magic number */
	if (file_hdr.magic != EXT_UC_IMG_HDR_MAGIC) {
	    HCD_ERROR("invalid magic number 0x%x (expected 0x%x)\n",
	        file_hdr.magic, EXT_UC_IMG_HDR_MAGIC);
	    ret = -EINVAL;
	    goto cleanup;
	}

	/* Validate header size */
	if (file_hdr.hdr_size == 0 || file_hdr.hdr_size > EXT_UC_IMG_HDR_SIZE_MAX) {
	    HCD_ERROR("invalid header size %u (max %u)\n",
	        file_hdr.hdr_size, EXT_UC_IMG_HDR_SIZE_MAX);
	    ret = -EINVAL;
	    goto cleanup;
	}

	/* Validate ucode size */
	if (file_hdr.uc_size == 0) {
	    HCD_ERROR("invalid ucode size %u\n", file_hdr.uc_size);
	    ret = -EINVAL;
	    goto cleanup;
	}

	/* Allocate buffer for header */
	hdr_buf = kzalloc(file_hdr.hdr_size + 1, GFP_KERNEL);
	if (!hdr_buf) {
	    HCD_ERROR("failed to allocate header buffer\n");
	    ret = -ENOMEM;
	    goto cleanup;
	}

	/* Read header */
	ret = kernel_read(fp, hdr_buf, file_hdr.hdr_size, &pos);
	if (ret != file_hdr.hdr_size) {
	    HCD_ERROR("failed to read header\n");
	    ret = -EIO;
	    goto cleanup;
	}
	hdr_buf[file_hdr.hdr_size] = '\0';

	/* Parse header for IMAGE_CRC and VERSION parameters */
	param_str = hdr_buf;
	while (param_str < (hdr_buf + file_hdr.hdr_size)) {
	    if (*param_str == '\0') {
	        param_str++;
	        continue;
	    }

	    if (strncmp(param_str, EXT_UC_IMG_CRC_TOKEN,
	        strlen(EXT_UC_IMG_CRC_TOKEN)) == 0) {
	        /* Include ' ' seperating parameter adn value */
	        token = param_str + strlen(EXT_UC_IMG_CRC_TOKEN) + 1;
	        if (kstrtouint(token, 0, &image_crc) == 0) {
	            crc_found = true;
	        }
	    } else if (strncmp(param_str, EXT_UC_IMG_VER_TOKEN,
	                strlen(EXT_UC_IMG_VER_TOKEN)) == 0) {
	        /* Include ' ' seperating parameter adn value */
	        token = param_str + strlen(EXT_UC_IMG_VER_TOKEN) + 1;
	        strscpy(version_str, token, sizeof(version_str));
	    }
	    param_str += strlen(param_str) + 1;
	}

	if (!crc_found) {
	    HCD_ERROR("IMAGE_CRC not found in header\n");
	    ret = -EINVAL;
	    goto cleanup;
	}

	/* Allocate buffer for ucode image */
	ucode_buf = kzalloc(file_hdr.uc_size, GFP_KERNEL);
	if (!ucode_buf) {
	    HCD_ERROR("failed to allocate ucode buffer\n");
	    ret = -ENOMEM;
	    goto cleanup;
	}

	/* Read ucode image */
	ret = kernel_read(fp, ucode_buf, file_hdr.uc_size, &pos);
	if (ret != file_hdr.uc_size) {
	    HCD_ERROR("failed to read ucode image\n");
	    ret = -EIO;
	    goto cleanup;
	}

	/* Success - update ucode structure */
	uc_image->ucode = ucode_buf;
	uc_image->size = file_hdr.uc_size;
	uc_image->crc = image_crc;
	if (strlen(version_str) > 0) {
	    strscpy(uc_image->version, version_str, sizeof(uc_image->version));
	} else {
	    /* If VERSION not found in header, use "external" as placeholder */
	    strscpy(uc_image->version, "external", sizeof(uc_image->version));
	}
	uc_image->is_external = true;
	ucode_buf = NULL; /* Prevent cleanup from freeing */
	HCD_LOG("Using external ucode: file=%s size=%zu, crc=0x%x, version=%s\n",
	    pcie_phy_ucode_path, uc_image->size, uc_image->crc, uc_image->version);

	ret = 0;

cleanup:
	if (hdr_buf)
	    kfree(hdr_buf);
	if (ucode_buf)
	    kfree(ucode_buf);
	if (fp && !IS_ERR(fp))
	    filp_close(fp, NULL);

	HCD_FN_RET_VAL(ret);
}

/*
 * Function pcie_phy_fini_uc_image (phc)
 *
 *   Parameters:
 *    phc   ... Pointer to PCIe host controller data structure
 *
 *   Description:
 *    Free dynamically allocated external ucode image and reset to built-in
 *
 *   Return: None
 */
static void pcie_phy_fini_uc_image(struct pcie_hc_core *phc)
{
	struct phy_uc_image *uc_image = &merlin_pcieg3_uc_image;

	HCD_FN_ENT();

	/* Decrement usage count and free external ucode if last user */
	if (uc_image->usage_count == 0) {
	    HCD_FN_EXT();
	    return;
	}

	uc_image->usage_count--;
	if ((uc_image->usage_count == 0) && (uc_image->is_external == true)) {

	    HCD_LOG("Core [%d] freeing external ucode\n", phc->info.id);
	    kfree(uc_image->ucode);

	    /* Reset to built-in values */
	    uc_image->ucode = merlin_pcieg3_ucode_image;
	    uc_image->size = MERLIN_PCIEG3_UCODE_IMAGE_SIZE;
	    uc_image->crc = MERLIN_PCIEG3_UCODE_IMAGE_CRC;
	    strscpy(uc_image->version, MERLIN_PCIEG3_UCODE_IMAGE_VERSION,
	            sizeof(uc_image->version));
	    uc_image->is_external = false;
	}

	HCD_FN_EXT();
}

/*
 * +-----------------------------------------------------
 *  Merlin8 PHY device functions
 * +-----------------------------------------------------
 */
/*
 * Function merlin_enable_tx_dcc (phc, enable)
 *
 *   Parameters:
 *    phc   ... Pointer to PCIe host controller data structure
 *    enable ... flag to enable (1) or disable (0)
 *
 *   Description:
 *    enable/disable tx dcc
 *
 *   Return: 0 - on success, -ve on failure
 */
static int merlin_enable_tx_dcc(struct pcie_hc_core *phc, u16 enable)
{
	int lane;
	s32 result;
	u16 data;

	HCD_FN_ENT();

	for (lane = 0; lane < phc->res.link_width; lane++) {
	    result = pcie_phy_pmi_read(phc, REG_TX_CTRL_2, BLK_AMS8_TX, lane,
	                0, 0, &data);
	    if (result)
	        return result;

	    data = (data & ~TX_CTRL_2_DCC_EN) | (enable << TX_CTRL_2_DCC_EN_SHIFT);
	    result = pcie_phy_pmi_write(phc, REG_TX_CTRL_2, BLK_AMS8_TX, lane,
	                0, 0, data);
	    if (result)
	        return result;
	}

	HCD_FN_EXT();
	return result;
}

/*
 * Function merlin_init_microcontroller (phc)
 *
 *   Parameters:
 *    phc   ... Pointer to PCIe host controller data structure
 *
 *   Description:
 *    Initialize PHY microcontroller
 *
 *   Return: 0 - on success, -ve on failure
 */
static int merlin_init_microcontroller(struct pcie_hc_core *phc)
{
	s32 result;

	HCD_FN_ENT();

	/* Enable the clk to the microcontroller: set 'micro_master_clk_en' */
	result = pcie_phy_pmi_write(phc, REG_CLOCK_CONTROL0, BLK_MICRO_A_COM,
	            0, 0, 0, 1);
	if (result)
	    return result;

	/* De-assert the rst to the microcontroller: set 'micro_master_rstb' */
	result = pcie_phy_pmi_write(phc, REG_RESET_CONTROL0, BLK_MICRO_A_COM,
	            0, 0, 0, 1);

	/* Assert the rst to the microcontroller: set 'micro_master_rstb' */
	result = pcie_phy_pmi_write(phc, REG_RESET_CONTROL0, BLK_MICRO_A_COM,
	            0, 0, 0, 0);

	/* De-assert the rst to the microcontroller: set 'micro_master_rstb' */
	result = pcie_phy_pmi_write(phc, REG_RESET_CONTROL0, BLK_MICRO_A_COM,
	            0, 0, 0, 1);

	HCD_FN_EXT();
	return result;
}

/*
 * Function merlin_zero_pram_mem (phc)
 *
 *   Parameters:
 *    phc   ... Pointer to PCIe host controller data structure
 *
 *   Description:
 *    Zero out PRAM memories (including data and code)
 *
 *   Return: 0 - on success, -ve on failure
 */
static int merlin_zero_pram_mem(struct pcie_hc_core *phc)
{
	s32 result;

	HCD_FN_ENT();

	result = pcie_phy_pmi_write(phc, REG_AHB_CONTROL0, BLK_MICRO_A_COM,
	            0, 0, 0, 0x0100);
	if (result)
	    return result;

	result = pmi_read_compare(phc, REG_AHB_STATUS0, BLK_MICRO_A_COM, 0,
	            0, 0, BIT(0), PMI_OP_CMPL_RETRY);
	if (result)
	    return result;

	result = pcie_phy_pmi_write(phc, REG_AHB_CONTROL0, BLK_MICRO_A_COM,
	            0, 0, 0, 0x0200);
	if (result)
	    return result;

	result = pmi_read_compare(phc, REG_AHB_STATUS0, BLK_MICRO_A_COM, 0,
	            0, 0, BIT(0), PMI_OP_CMPL_RETRY);
	if (result)
	    return result;

	result = pcie_phy_pmi_write(phc, REG_AHB_CONTROL0, BLK_MICRO_A_COM,
	            0, 0, 0, 0);
	HCD_FN_EXT();

	return result;
}

/*
 * Function merlin_enable_pram_intf (phc)
 *
 *   Parameters:
 *    phc   ... Pointer to PCIe host controller data structure
 *
 *   Description:
 *    Enable interface to PRAM (called before ucode download)
 *
 *   Return: 0 - on success, -ve on failure
 */
static int merlin_enable_pram_intf(struct pcie_hc_core *phc)
{
	s32 result;

	HCD_FN_ENT();

	/* Initialize PRAM with all zeros */
	result = merlin_zero_pram_mem(phc);
	if (result)
	    return result;

	/* Initialize WRADDR to 0 */
	result = pcie_phy_pmi_write(phc, REG_PRAMIF_AHB_WRADDR_LSW,
	            BLK_MICRO_A_COM, 0, 0, 0, 0x0000);
	result = pcie_phy_pmi_write(phc, REG_PRAMIF_AHB_WRADDR_MSW,
	            BLK_MICRO_A_COM, 0, 0, 0, 0x0000);

	/* De-assert the rst to the pRAM I/F: set 'micro_pram_if_rstb' */
	result = pcie_phy_pmi_write(phc, REG_RESET_CONTROL0, BLK_MICRO_A_COM,
	            0, 0, 0, 0x9);
	if (result)
	    return result;

	/* Enable external pRAM I/F: set 'micro_pramif_en' to '1' */
	result = pcie_phy_pmi_write(phc, REG_PRAMIF_CONTROL0, BLK_MICRO_A_COM,
	            0, 0, 0, 0x1);
	if (result)
	    return result;

	/* Enable PCIe Serdes PRAM_DATA/PRAM_STATUS: set SERDES_PRAM_INTF_EN */
	pcie_hcd_write_reg(SERDES_PRAM_INTF_ENABLE, phc, SERDES_PRAM_CTRL_REG);

	HCD_FN_EXT();
	return result;
}

/*
 * Function merlin_disable_pram_intf (phc)
 *
 *   Parameters:
 *    phc   ... Pointer to PCIe host controller data structure
 *
 *   Description:
 *    Disable Interface to PRAM (called after ucode download)
 *
 *   Return: 0 - on success, -ve on failure
 */
static int merlin_disable_pram_intf(struct pcie_hc_core *phc)
{
	s32 result;

	HCD_FN_ENT();

	/* Disable PCIe Serdes PRAM_DATA/PRAM_STATUS */
	pcie_hcd_write_reg(SERDES_PRAM_INTF_DISABLE, phc, SERDES_PRAM_CTRL_REG);

	/* Disable external pRAM I/F: set 'micro_pramif_en' to '0' */
	result = pcie_phy_pmi_write(phc, REG_PRAMIF_CONTROL0, BLK_MICRO_A_COM,
	            0, 0, 0, 0x0);

	HCD_FN_EXT();
	return result;
}

/*
 * Function merlin_load_pram_microcode (phc, image, size)
 *
 *   Parameters:
 *    phc   ... Pointer to PCIe host controller data structure
 *    image ... ucode image location
 *    size  ... size of ucode
 *
 *   Description:
 *    Download ucode to PRAM memory
 *
 *   Return: None
 */
static void merlin_load_pram_microcode(struct pcie_hc_core *phc,
	const u8 *image, size_t size)
{
	size_t num_words = size / sizeof(uint32_t);
	size_t num_bytes = size % sizeof(uint32_t);
	const u32 *ucode = (const u32 *)image;
	size_t i;

	HCD_FN_ENT();

	/* write program microcode image */
	for (i = 0; i < num_words; i++)
	    pcie_hcd_write_reg(ucode[i], phc, SERDES_PRAM_DATA_REG);

	/* write the last word padded with '0' if it exists in the image */
	if (num_bytes) {
	    u32 tmp = 0;

	    memcpy((u8 *)&tmp, image + (num_words * sizeof(u32)),
	            num_bytes);
	    pcie_hcd_write_reg(tmp, phc, SERDES_PRAM_DATA_REG);
	}

	usleep_range(500, 1500);

	HCD_FN_EXT();
	return;
}

/*
 * Function merlin_execute_pram_microcode (phc)
 *
 *   Parameters:
 *    phc   ... Pointer to PCIe host controller data structure
 *
 *   Description:
 *    Execute the microcode (to be called after download)
 *
 *   Return: 0 - on success, -ve on failure
 */
static int merlin_execute_pram_microcode(struct pcie_hc_core *phc)
{
	s32 result;
	u32 data;

	HCD_FN_ENT();

	/*
	 * Assert the rst to the microcontroller subsystem and PRAM interface:
	 * set 'micro_master_rstb' and micro_pram_if_rstb' to '0'
	 */
	result = pcie_phy_pmi_write(phc, REG_RESET_CONTROL0, BLK_MICRO_A_COM,
	            0, 0, 0, 0x0);
	if (result)
	    return result;

	/*
	 * Enable the clk to the microcontroller: set 'micro_master_clk_en' to
	 * '1' and 'micro_core_clk_en' to '1'
	 */
	result = pcie_phy_pmi_write(phc, REG_CLOCK_CONTROL0, BLK_MICRO_A_COM,
	            0, 0, 0, 0x3);
	if (result)
	    return result;

	/*
	 * De-assert the rst to the microcontroller: set 'microo_master_rstb'
	 * to 1
	 */
	result = pcie_phy_pmi_write(phc, REG_RESET_CONTROL0, BLK_MICRO_A_COM,
	            0, 0, 0, 0x0001);
	if (result)
	    return result;

	/*
	 * De-assert the rst to the microcontroller: set 'micro_core_rstb'
	 * to '1'
	 */
	result = pcie_phy_pmi_write(phc, REG_RESET_CONTROL0, BLK_MICRO_A_COM,
	            0, 0, 0, 0x3);
	if (result)
	    return result;

	/* Check SERDES_PRAM_STATUS_PROGRAMMING_DONE here or in load? */
	result = pcie_phy_read_poll_timeout(phc, SERDES_PRAM_STATUS_REG, data,
	                (data & SERDES_PRAM_STATUS_PROGRAMMING_DONE));

	HCD_FN_EXT();
	return result;
}

/*
 * Function merlin_verify_microcode_crc (phc, uc_size, expected_crc)
 *
 *   Parameters:
 *    phc          ... Pointer to PCIe host controller data structure
 *    uc_size   ... Size of ucode image
 *    expected_crc ... Expected CRC value
 *
 *   Description:
 *    Calculate CRC and check if it matches expected CRC
 *
 *   Return: 0 - on success, -ve on failure
 */
static int merlin_verify_microcode_crc(struct pcie_hc_core *phc,
	size_t uc_size, u32 expected_crc)
{
	int result = -1;
	u16 val;
	u16 timeout = 1000;

	HCD_FN_ENT();

	/* Check if ucode is ready for command */
	do {
	    pcie_phy_pmi_read(phc, REG_DSC_UC_CTRL, BLK_DSC_A, 0, 0, 0, &val);
	    udelay(10);
	} while (timeout-- && !(val & UC_DSC_READY_FOR_CMD));

	if (val & UC_DSC_READY_FOR_CMD) {
	    /* Send CRC Calculate command with size to ucode */
	    pcie_phy_pmi_write(phc, REG_DSC_SCRATCH, BLK_DSC_A, 0, 0, 0,
	        (u16)uc_size);

	    pcie_phy_pmi_write(phc, REG_DSC_UC_CTRL, BLK_DSC_A, 0, 0, 0,
	        UC_CMD_CALC_CRC);

	    /* Check if ucode is finished and ready for next command */
	    do {
	        pcie_phy_pmi_read(phc, REG_DSC_UC_CTRL, BLK_DSC_A, 0, 0, 0, &val);
	        udelay(100);
	    } while (timeout-- && !(val & UC_DSC_READY_FOR_CMD));

	    if (val & UC_DSC_READY_FOR_CMD) {
	        /* Read ucode CRC */
	        pcie_phy_pmi_read(phc, REG_DSC_SCRATCH, BLK_DSC_A, 0, 0, 0, &val);
	        if (val == expected_crc) {
	            result = 0;
	        } else {
	            HCD_ERROR("Phy [%d] CRC exp [0x%x] != CRC ucode [0x%x]\n",
	                phc->info.id, expected_crc, val);
	        }
	    } else {
	        HCD_ERROR("Phy [%d] not ready for next command\n", phc->info.id);
	    }
	} else {
	    HCD_ERROR("Phy [%d] not ready for CRC command\n", phc->info.id);
	}

	HCD_FN_EXT();
	return result;
}

/*
 * Function merlin_read_microcode_version (phc, ver)
 *
 *   Parameters:
 *    phc   ... Pointer to PCIe host controller data structure
 *    data  ... Pointer to location where version information to be written
 *
 *   Description:
 *    Read merlin8 PHY micro code version
 *
 *   Return: 0 - on success, -ve on failure
 */
static int merlin_read_microcode_version(struct pcie_hc_core *phc, u16 *data)
{
	s32 result;
	union phy_uc_ver *ver = (union phy_uc_ver*)data;

	HCD_FN_ENT();

	result = pmi_read_compare(phc, REG_COM_CTRL0, BLK_MICRO_INFO_COM,
	            0, 0, 0, GENMASK(15, 0), PMI_RETRY);
	if (result)
	    return result;

	result = pcie_phy_pmi_read(phc, REG_COM_CTRL0, BLK_MICRO_INFO_COM,
	            0, 0, 0, data);

	/* Adjust old releases to new version format mj.mn.patch.rc */
	if (ver->major == 0) {
	    ver->major = 1;
	    ver->patch = 0;
	    ver->rc = ver->minor;
	    ver->minor = 0;
	}

	HCD_FN_EXT();
	return result;
}

/*
 * Function pcie_phy_merlin_power_on (phy)
 *
 *   Parameters:
 *    phy   ... Pointer to PCI phy device data structure
 *
 *   Description:
 *    Power On PCIe phy device instance including download of firmware and
 *    necessary configuration of PHY
 *
 *   Return: 0 - on success, -ve on failure
 */
int pcie_phy_merlin_power_on(struct pcie_phy *phy_dev)
{
	struct phy_uc_image *uc_image = &merlin_pcieg3_uc_image;
	struct pcie_hc_core *phc;
	int result;
	union phy_uc_ver ver;
	int id;

	HCD_FN_ENT();

	phc = container_of(phy_dev, struct pcie_hc_core, phy_dev);
	id = phc->info.id;

	/* Read ucode version */
	result = pcie_phy_pmi_read(phc, REG_COM_CTRL0, BLK_MICRO_INFO_COM,
	            0, 0, 0, &ver.data);
	if (result) {
	    HCD_ERROR("Phy [%d] failed to get microcode version\n", phc->info.id);
	    return result;
	}

	HCD_INFO("Phy [%d] ucode version 0x%x\n", phc->info.id, ver.data);
	HCD_INFO("Phy [%d] downloading ucode %s\n", phc->info.id,
	    uc_image->version);

	/* Init uc */
	result = merlin_init_microcontroller(phc);
	if (result) {
	    HCD_ERROR("Phy [%d] failed to init microcontroller\n", id);
	    goto error;
	}
	HCD_INFO("Phy [%d] uc init success\n", id);

	/* Enable PRAM interface for ucode download */
	result = merlin_enable_pram_intf(phc);
	if (result) {
	    HCD_ERROR("Phy [%d] failed to enable pRAM interface\n", phc->info.id);
	    goto error;
	}
	HCD_INFO("Phy [%d] pram interface enable success\n", id);

	/* Load ucode through PRAM interface */
	merlin_load_pram_microcode(phc, uc_image->ucode, uc_image->size);
	HCD_INFO("Phy [%d] ucode download complete\n", id);

	/* Disable PRAM interface for ucode download */
	result = merlin_disable_pram_intf(phc);
	if (result) {
	    HCD_ERROR("Phy [%d] failed to disable pRAM interface\n", id);
	    goto error;
	}
	HCD_INFO("Phy [%d] pram interface disable success\n", id);

	/* Execute ucode */
	result = merlin_execute_pram_microcode(phc);
	if (result) {
	    HCD_ERROR("Phy [%d] failed to execute microcode\n", id);
	    goto error;
	}
	HCD_INFO("Phy [%d] execute ucode success\n", id);

	/* Verify CRC */
	result = merlin_verify_microcode_crc(phc, uc_image->size,
	    uc_image->crc);
	if (result) {
	    HCD_ERROR("Phy [%d] CRC verification failure\n", id);
	    goto error;
	}
	HCD_INFO("Phy [%d] ucode crc verification success\n", id);

	/* Read new ucode version */
	result = merlin_read_microcode_version(phc, &ver.data);
	if (result) {
	    HCD_ERROR("Phy [%d] failed to get microcode version\n", id);
	    goto error;
	}
	HCD_INFO("Phy [%d] Ucode Version: 0x%x\n", id, ver.data);

	snprintf(phc->phy_dev.serdes_name, SERDES_NAME_LEN_MAX, "%s-%04x(%s)",
	    PCIE_PHY_MERLIN_DEV, ver.data, uc_image->is_external ? "e" : "i");

	HCD_LOG("Phy [%d] %s ucode download Success\n", id,
	     phc->phy_dev.serdes_name);

	goto done;

error:
	HCD_LOG("Phy [%d] ucode %s download Failed\n", phc->info.id,
	    uc_image->version);

done:
	HCD_FN_EXT();
	return result;
}

/*
 * Function pcie_phy_merlin_power_off (phy)
 *
 *   Parameters:
 *    phy   ... Pointer to PCI phy device data structure
 *
 *   Description:
 *    Power Off PCIe phy device instance
 *
 *   Return: 0 - on success, -ve on failure
 */
int pcie_phy_merlin_power_off(struct pcie_phy *phy_dev)
{
	int result = 0;

	HCD_FN_ENT();

	HCD_FN_EXT();
	return result;
}

/*
 * Function pcie_phy_merlin_config (phy_dev)
 *
 *   Parameters:
 *    phy   ... Pointer to PCI phy device data structure
 *
 *   Description:
 *    Initialize PCIe phy device instance after ucode download
 *
 *   Return: 0 - on success, -ve on failure
 */
int pcie_phy_merlin_config(struct pcie_phy *phy_dev)
{
	struct pcie_hc_core *phc;

	HCD_FN_ENT();

	phc = container_of(phy_dev, struct pcie_hc_core, phy_dev);

	if (PCIE_PHY_PROCESS(phc) == PCIE_PHY_7NM) {
	    /*
	     * WAR:
	     *   to re-enable RC mode pll_sel=refclk as ucode is clearing this
	     *   AMS_COM_PLL_CTRL_4.ams_pll_test_sel=1
	     */
	    pcie_phy_write_bmask(phc, 0x00, 0xd0b4, 0x1000, 0x7000);
	    udelay(100);
	}

#ifdef MERLIN_PCIEG3_UCODE_TXPRESET_ADDR
	{
	    u32 eqctl;
	    u8 preset;

	    /*
	     * Update EP TxEqualization presets to ucode default value. User choice
	     * of TxEqualization settings will be applied later, if available
	     */
	    preset = merlin_pcieg3_ucode_image[MERLIN_PCIEG3_UCODE_TXPRESET_ADDR];
	    if (preset & 0x80) {
	        preset &= 0xF;
	    } else {
	        preset = 0x7;
	    }
	    eqctl = pcie_hcd_read_reg(phc, RC_CFG_PRIV1_PCIER_SECPCE_EQ_CONTROL_0);
	    eqctl &= ~0x0F000F00;
	    eqctl |= (preset << 8);
	    eqctl |= (preset << 24);
	    pcie_hcd_write_reg(eqctl, phc, RC_CFG_PRIV1_PCIER_SECPCE_EQ_CONTROL_0);
	    HCD_LOG("Core [%d] Equalization Control0 set to 0x%x\n", phc->info.id,
	        eqctl);
	}
#endif /* MERLIN_PCIEG3_UCODE_TXPRESET_ADDR */

	{
	    u32 data;

	    /* Switch to GEN3 Capable RC */
	    HCD_LOG("Core [%d] Switching to GEN3", phc->info.id);
	    phc->info.gen = PCIE_LINK_SPEED_GEN3;
	    data = pcie_hcd_read_reg(phc, RC_CFG_PRIV1_LINK_CAPABILITY_REG);
	    data &= ~RC_CFG_PRIV1_LINK_CAP_LINK_SPEED_MASK;
	    data |= (phc->info.gen & RC_CFG_PRIV1_LINK_CAP_LINK_SPEED_MASK);

	    pcie_hcd_write_reg(data, phc, RC_CFG_PRIV1_LINK_CAPABILITY_REG);

	    data = pcie_hcd_read_reg(phc, RC_CFG_PCIE_LINK_STATUS_CONTROL_2_REG);
	    data &= ~RC_CFG_PCIE_LINK_CTRL_TGT_LINK_SPEED_MASK;
	    data |= (phc->info.gen & RC_CFG_PCIE_LINK_CTRL_TGT_LINK_SPEED_MASK);
	    pcie_hcd_write_reg(data, phc, RC_CFG_PCIE_LINK_STATUS_CONTROL_2_REG);
	}

	HCD_FN_EXT();
	return 0;
}

/*
 * Function pcie_phy_merlin_init (phy)
 *
 *   Parameters:
 *    phy   ... Pointer to PCI phy device data structure
 *
 *   Description:
 *    Initialize common part of PCIe phy merlin device
 *
 *   Return: 0 - on success, -ve on failure
 */
int pcie_phy_merlin_init(struct pcie_phy *phy_dev)
{
	struct pcie_hc_core *phc;
	int result = 0;
	u8 poncode;
	u32 reg_val;

	HCD_FN_ENT();

	phc = container_of(phy_dev, struct pcie_hc_core, phy_dev);

	/* Read core revision */
	result = pcie_phy_pmi_read(phc, REG_REVID2, BLK_DIG_COM,
	            0, 0, 0, &phy_dev->revid2);
	if (result) {
	    HCD_ERROR("Phy [%d] failed to read serdes revid2\n", phc->info.id);
	    return result;
	}
	/* Extract only core_revid */
	phy_dev->revid2 >>= 8;

	result = pcie_phy_pmi_read(phc, REG_REVID1, BLK_DIG_COM,
	            0, 0, 0, &phy_dev->revid1);
	if (result) {
	    HCD_ERROR("Phy [%d] failed to read serdes revid1\n", phc->info.id);
	    return result;
	}
	/* Extract only revid_multiplicity */
	phy_dev->revid1 >>= 12;
	HCD_LOG("Phy [%d] found core_id 0x%02x with %d lanes\n", phc->info.id,
	    phy_dev->revid2, phy_dev->revid1);

	/* Configure rescal poncode */
	poncode = get_rescal_poncode(phc);
	if (poncode != RESCAL_VAL_INV) {
	    reg_val = poncode & MISC_HARD_RESCAL_PONCODE_MASK;
	    reg_val |= MISC_HARD_RESCAL_PONCODE_VALID;
	    pcie_hcd_write_reg(reg_val, phc, MISC_HARD_RESCAL_PONCODE_REG);
	}

	return result;
}

/*
 * Function pcie_phy_merlin_exit (phy)
 *
 *   Parameters:
 *    phy   ... Pointer to PCI phy device data structure
 *
 *   Description:
 *    de-initialize PCIe phy device instance
 *
 *   Return: 0 - on success, -ve on failure
 */
int pcie_phy_merlin_exit(struct pcie_phy *phy_dev)
{
	int rc = 0;

	HCD_FN_ENT();

	HCD_FN_EXT();
	return rc;
}

/*
 * +-----------------------------------------------------
 *  Merlin8 PHY device functions
 * +-----------------------------------------------------
 */
/*
 * Function pcie_phy_merlin8_init (phy)
 *
 *   Parameters:
 *    phy   ... Pointer to PCI phy device data structure
 *
 *   Description:
 *    Initialize PCIe phy device instance
 *
 *   Return: 0 - on success, -ve on failure
 */
int pcie_phy_merlin8_init(struct pcie_phy *phy_dev)
{
	struct pcie_hc_core *phc;
	int result = 0;
	u32 reg_val;

	HCD_FN_ENT();

	phc = container_of(phy_dev, struct pcie_hc_core, phy_dev);

	/* Do common initialization */
	result = pcie_phy_merlin_init(phy_dev);
	if (result) {
	    HCD_ERROR("Phy [%d] failed to do initialization\n", phc->info.id);
	    HCD_FN_EXT();
	    return result;
	}

	/* Apply workarounds based on PHY core revision */
	/*
	 * WAR: Disable 'duty cycle correction circuit'
	 */
	 result = merlin_enable_tx_dcc(phc, 0);
	 if (result) {
	     HCD_ERROR("Phy [%d] failed to disable tx_dcc\n", phc->info.id);
	 }  else {
	     HCD_LOG("Phy [%d] Applied disable tx_dcc WAR for all lanes\n",
	         phc->info.id);
	 }

	/* BCM68375A0 */
	if (phy_dev->revid2 == 0x11) {
	    /*
	     * WAR: Switch Serdes CPU Clock to 100MHz to avoid
	     * uCode crash during Gen2 -> Gen3 transition
	     */
	    pcie_phy_pmi_write(phc, REG_BLK0_EXT_CTRL1, BLK0_PCIE_EXT,
	        0, 0, 0, 0x1);
	    HCD_LOG("Phy [%d] Applied 100MHz Serdes CPU Clock WAR\n",
	        phc->info.id);

	    /*
	     * Apply PLL configuration
	     */
	    pcie_phy_pmi_write(phc, REG_AMSCOM8_B_PLL_CTRL_0, BLK_AMSCOM8_B,
	        0, 0, 0, 0x1581);
	    pcie_phy_pmi_write(phc, REG_AMSCOM8_B_PLL_CTRL_1, BLK_AMSCOM8_B,
	        0, 0, 0, 0xe140);
	    pcie_phy_pmi_write(phc, REG_AMSCOM8_B_PLL_CTRL_4, BLK_AMSCOM8_B,
	        0, 0, 0, 0x6204);
	    pcie_phy_pmi_write(phc, REG_AMSCOM8_B_PLL_CTRL_5, BLK_AMSCOM8_B,
	        0, 0, 0, 0x090a);
	}

	/*
	 * Apply PLL configuration
	 */
	pcie_phy_pmi_write(phc, REG_AMSCOM8_A_PLL_CTRL_7, BLK_AMSCOM8_A,
	    0, 0, 0, 0x20);
	pcie_phy_pmi_write(phc, REG_AMSCOM8_A_PLL_CTRL_12, BLK_AMSCOM8_A,
	    0, 0, 0, 0xf6e0);
	pcie_phy_pmi_write(phc, REG_AMSCOM8_A_PLL_CTRL_13, BLK_AMSCOM8_A,
	    0, 0, 0, 0x400);
	pcie_phy_pmi_write(phc, REG_AMSCOM8_A_PLL_CTRL_14, BLK_AMSCOM8_A,
	    0, 0, 0, 0x4000);
	pcie_phy_pmi_write(phc, REG_AMSCOM8_B_PLL_CTRL_2, BLK_AMSCOM8_B,
	    0, 0, 0, 0xf000);
	pcie_phy_pmi_write(phc, REG_AMSCOM8_C_PLL_CTRL_3, BLK_AMSCOM8_C,
	    0, 0, 0, 0x4600);
	{
	    u16 val;

	    /*
	     * i_ssc_mode = 0
	     * i_ssc_step = 'h00EC
	     * i_ssc_limit = {6'b000000, 16'hE53F}
	     */
	    pcie_phy_pmi_read(phc, REG_AMSCOM8_A_PLL_CTRL_3, BLK_AMSCOM8_A,
	        0, 0, 0, &val);
	    val &= (~(1 << 14));
	    pcie_phy_pmi_write(phc, REG_AMSCOM8_A_PLL_CTRL_3, BLK_AMSCOM8_A,
	        0, 0, 0, val);
	    pcie_phy_pmi_write(phc, REG_AMSCOM8_A_PLL_CTRL_4, BLK_AMSCOM8_A,
	        0, 0, 0, 0x00ec);
	    pcie_phy_pmi_write(phc, REG_AMSCOM8_A_PLL_CTRL_5, BLK_AMSCOM8_A,
	        0, 0, 0, 0xe53f);
	    pcie_phy_pmi_read(phc, REG_AMSCOM8_A_PLL_CTRL_6, BLK_AMSCOM8_A,
	        0, 0, 0, &val);
	    val &= 0xffc0;
	    pcie_phy_pmi_write(phc, REG_AMSCOM8_A_PLL_CTRL_6, BLK_AMSCOM8_A,
	        0, 0, 0, val);
	    pcie_phy_pmi_write(phc, REG_AMSCOM8_B_PLL_CTRL_6, BLK_AMSCOM8_B,
	        0, 0, 0, 0x2c96);
	    pcie_phy_pmi_write(phc, REG_AMSCOM8_B_PLL_CTRL_7, BLK_AMSCOM8_B,
	        0, 0, 0, 0x6384);
	}

	/* In case if this is not set before powering on the LC PLL */
	reg_val = pcie_hcd_read_reg(phc, M8G3_PLL_PLL_CTRL_MISC2_REG);
	if ((reg_val & 0xFF000000) != 0xf6000000) {
	    reg_val &= 0x00FFFFFF;
	    reg_val |= 0xf6000000;
	    pcie_hcd_write_reg(reg_val, phc, M8G3_PLL_PLL_CTRL_MISC2_REG);
	}

	HCD_FN_EXT();

	return result;
}

/*
 * +-----------------------------------------------------
 *  Merlin7 PHY device functions
 * +-----------------------------------------------------
 */

/*
 * Function pcie_phy_merlin7_init (phy)
 *
 *   Parameters:
 *    phy   ... Pointer to PCI phy device data structure
 *
 *   Description:
 *    Initialize PCIe phy device instance
 *
 *   Return: 0 - on success, -ve on failure
 */
int pcie_phy_merlin7_init(struct pcie_phy *phy_dev)
{
	struct pcie_hc_core *phc;
	int result = 0;

	HCD_FN_ENT();

	phc = container_of(phy_dev, struct pcie_hc_core, phy_dev);

	/* Do common initialization */
	result = pcie_phy_merlin_init(phy_dev);
	if (result) {
	    HCD_ERROR("Phy [%d] failed to do initialization\n", phc->info.id);
	    return result;
	}

#if 0
	/* Apply workarounds based on PHY core revision */
	if (PCIE_PHY_SERDES(phc) == PCIE_PHY_MERLIN7) {
	    int num_lanes;
	    int i;

	    /*
	     * Assert micro reset and reset all micro registers (all non-status
	     * registers written to default value)
	     */
	    /* TOP_USER_CONTROL_0.uc_active = 0 */
	    pcie_phy_write_bmask(phc, 0x00, 0xd0f4, 0x0000, 0x8000);

	    /* Disable clocks to micro cores */
	    /* MICRO_A_reset_control0.micro_core_rstb = 0 */
	    /* MICRO_A_clock_control0.micro_core_clk_en = 0 */
	    pcie_phy_write_bmask(phc, 0x00, 0xD201, 0x0000, 0x0002);
	    pcie_phy_write_bmask(phc, 0x00, 0xD200, 0x0000, 0x0002);

	    /* Disable clock to microcontroller subsystem */
	    /* MICRO_A_clock_control0.micro_master_clk_en = 0 */
	    pcie_phy_write_bmask(phc, 0x00, 0xd200, 0x0000, 0x0001);

	    /* Reset all Merlin7 Micro registers */
	    pcie_phy_write_bmask(phc, 0x00, 0xD200, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD201, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD202, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD204, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD205, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD206, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD207, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD208, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD209, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD20A, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD20B, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD20C, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD20D, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD20E, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD211, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD212, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD213, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD214, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD215, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD216, 0x0007, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD217, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD218, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD219, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD21A, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD21B, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD220, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD221, 0x0000, 0xffff);
	    pcie_phy_write_bmask(phc, 0x00, 0xD224, 0x0000, 0xffff);

	    /* DATA/CODE RAM allocation */
	    pcie_phy_write_bmask(phc, 0x00, 0xD225, 0x8401, 0xffff);

	    /*
	     * mdio_brcst_port_addr is supposed to be reset to default 0x1f,
	     * but can't in fact. So has to be set explicitly.
	     */
	    /* MDIO_MMDSEL_AER_mdio_brcst_port_addr.mdio_brcst_port_addr = 0x1f */
	    pcie_phy_write_bmask(phc, 0x00, 0xffdc, 0x001f, 0x001f);

	    num_lanes = ((phy_dev->revid1 & 0xf000) >> 12);
	    for (i = 0; i < num_lanes; i++) {
	        /* LANE_CLK_RESET_N_POWERDOWN_CONTROL.rx_ln_dp_s_rstb = 0 */
	        pcie_phy_write_bmask(phc, i, 0xd181, 0x0000, 0x0001);

	        /* LANE_CLK_RESET_N_POWERDOWN_CONTROL.tx_ln_dp_s_rstb = 0 */
	        pcie_phy_write_bmask(phc, i, 0xd191, 0x0000, 0x0001);
	    }

	    udelay(10);
	    /* DIGCOM_TOP_USER_CONTROL_0.core_dp_s_rstb = 0 */
	    pcie_phy_write_bmask(phc, 0x00, 0xd0f4, 0x0000, 0x2000);

	    udelay(10);

	    /* Assert core reset */
	    pcie_phy_write_bmask(phc, 0x00, 0xd0f1, 0x0000, 0x0001);

	    /* Deassert core reset */
	    pcie_phy_write_bmask(phc, 0x00, 0xd0f1, 0x0001, 0x0001);
	}
#endif /* 0 */

	HCD_FN_EXT();

	return result;
}

/*
 * +-----------------------------------------------------
 *  External exported Functions
 * +-----------------------------------------------------
 */
/*
 *
 * Function pcie_phy_name (phc)
 *
 *
 *   Parameters:
 *    phc ... pointer to PCIe core HC data structure
 *
 *   Description:
 *    return the name of the pcie phy device
 *
 *   Return: +ve -  success, serdes index
 *           -ve  - failure
 */
char *pcie_phy_name(struct pcie_hc_core *phc)
{
	char *name = NULL;
	int serdes;

	HCD_FN_ENT();

	/* Use per-core name if it has been set (microcode loaded) */
	if (phc->phy_dev.serdes_name[0] != '\0') {
	    name = phc->phy_dev.serdes_name;
	} else {
	    /* Fall back to default name from global array */
	    serdes = PCIE_PHY_SERDES(phc);

	    if (serdes < PCIE_PHY_SERDES_MAX)
	        name = pcie_phy_serdes_name[serdes];
	    else
	        name = pcie_phy_serdes_name_na;
	}

	HCD_FN_EXT();
	return name;
}

/*
 *
 * Function pcie_phy_of_get_serdes (phc, np)
 *
 *
 *   Parameters:
 *    phc ... pointer to PCIe core HC data structure
 *    np  ... pointer to PCIe core device tree node
 *
 *   Description:
 *    Read device tree serdes information convert to sedes type
 *
 *   Return: +ve -  success, serdes index
 *           -ve  - failure
 */
int pcie_phy_of_get_serdes(struct pcie_hc_core *phc, struct device_node *np)
{
	const char *np_serdes;
	char *serdes;
	int index;

	HCD_FN_ENT();

	index = of_property_read_string(np, "brcm,serdes", &np_serdes);
	if (index == 0) {
	    for (index = 0; index < PCIE_PHY_SERDES_MAX; index++) {
	        serdes = pcie_phy_serdes_name[index];
	        if ((strlen(serdes) == strlen(np_serdes)) &&
	            (strcasecmp(serdes, np_serdes) == 0))
	            break;
	    }

	    if (index >= PCIE_PHY_SERDES_MAX)
	        index = -ENODATA;
	}

	HCD_FN_EXT();
	return index;
}

/*
 *
 * Function pcie_phy_start (phc)
 *
 *
 *   Parameters:
 *    phc ... Pointer to PCIe core HC data structure
 *
 *   Description:
 *     Start the PHY with firmware download if needed
 *
 *   Return: 0 - on success, -ve on failure
 */
int pcie_phy_start(struct pcie_hc_core *phc)
{
	struct pcie_phy *phy_dev = &phc->phy_dev;
	int rc;
	HCD_FN_ENT();

	if (!phy_dev->ops) {
	    HCD_FN_EXT();
	    return 0;
	}

	/* Initialize the PHY */
	rc = pcie_phy_ops_init(phy_dev);
	if (rc) {
	    HCD_ERROR("Core [%d] failed to initialize PCIe PHY err: %d\n",
	        phc->info.id, rc);
	    return rc;
	}

	/* Check if user has disabled ucode download */
	if (phc->cfg.phy_ucode_disable) {
	    HCD_LOG("Phy [%d] skip ucode download due to configuration\n",
	        phc->info.id);
	    return rc;
	}

	/* Power On the PHY */
	rc = pcie_phy_ops_power_on(phy_dev);
	if (rc) {
	    HCD_ERROR("Core [%d] failed to power on PCIe PHY\n", phc->info.id);
	    pcie_phy_ops_exit(phy_dev);
	} else {
	    /* Post ucode configuration */
	    pcie_phy_merlin_config(phy_dev);
	}

	HCD_FN_EXT();
	return rc;
}

/*
 *
 * Function pcie_phy_stop (phc)
 *
 *
 *   Parameters:
 *    phc ... Pointer to PCIe core HC data structure
 *
 *   Description:
 *     Stop the PHY
 *
 *   Return: 0 - on success, -ve on failure
 */
int pcie_phy_stop(struct pcie_hc_core *phc)
{
	struct pcie_phy *phy_dev = &phc->phy_dev;
	int rc = 0;

	HCD_FN_ENT();

	if (!phy_dev->ops) {
	    HCD_FN_EXT();
	    return 0;
	}

	/* Power Off the PHY */
	rc = pcie_phy_ops_power_off(phy_dev);
	if (rc) {
	    HCD_ERROR("Core [%d] failed to power off PCIe PHY\n", phc->info.id);
	}

	rc = pcie_phy_ops_exit(phy_dev);
	if (rc) {
	    HCD_ERROR("Core [%d] failed to de-initialize PCIe PHY err: %d\n",
	        phc->info.id, rc);
	}

	HCD_FN_EXT();
	return rc;
}

/*
 * Function pcie_phy_probe (phc)
 *
 *   Parameters:
 *    phc  ... Pointer to PCI host controller data structure
 *
 *   Description:
 *     Determine the serdes type and initialize phy instance and its operations
 *     based on the serdes type
 *
 *   Return: 0 - on success, -ve on failure
 */
int pcie_phy_probe(struct pcie_hc_core *phc)
{
	struct pcie_phy *phy_dev;
	struct phy *ext_phy = NULL;

	HCD_FN_ENT();

	/* Determine the serdes type based on revision */
	if (phc->cfg.serdes == PCIE_PHY_INV) {
	    /* All early cores are Viper gen2 */
	    PCIE_PHY_SERDES(phc) = PCIE_PHY_VIPER;
	    if ((phc->info.rev > 0x402) && (phc->info.rev <= 0x408)) {
	        if (phc->info.gen == PCIE_LINK_SPEED_GEN3) {
	            /* Gen3 until 4.08 are Black shark */
	            PCIE_PHY_SERDES(phc) = PCIE_PHY_BLACKSHARK;
	        }
	    } else if (phc->info.rev >= 0x409) {
	        /* 4.09, is Merlin 8 gen3, 4.10 is Merlin8 or Merlin7 gen3 */
	        PCIE_PHY_SERDES(phc) = PCIE_PHY_MERLIN;
	    }
	} else {
	    /* User specified the serdes type */
	    PCIE_PHY_SERDES(phc) = phc->cfg.serdes;
	}

	/* So far until 4.02, all SoC's are 28nm, and all are GEN2 ports */
	if (PCIE_PHY_SERDES(phc) == PCIE_PHY_VIPER) {
	    if (phc->info.rev <= 0x402) {
	        PCIE_PHY_PROCESS(phc) = PCIE_PHY_28HPM;
	        PCIE_PHY_FREQUENCY(phc) = PCIE_PHY_REFCLK_50MHZ;
	    } else {
	        PCIE_PHY_PROCESS(phc) = PCIE_PHY_16FFC;

	        if (phc->info.rev < 0x408) {
	            PCIE_PHY_FREQUENCY(phc) = PCIE_PHY_REFCLK_50MHZ;
	        } else {
	            /* Currently: BCM96764, need to use chip_id/rev later */
	            PCIE_PHY_FREQUENCY(phc) = PCIE_PHY_REFCLK_80MHZ;
	        }
	    }
	} else if (PCIE_PHY_SERDES(phc) == PCIE_PHY_BLACKSHARK) {
	    uint32 xtal_freq, rddata;

	    PCIE_PHY_PROCESS(phc) = PCIE_PHY_16FFC;

	    /*
	     * xtal freq = (100 * PDIV * MDIV)/NDIV
	     *
	     * Where PDIV = 1, MDIV = 0x40, NDIV from PLL_LOOP_NDIV_INT
	     */
	    rddata = pcie_hcd_read_reg(phc, G3_PLL_PLL_LOOP_FREQ_REG);
	    rddata &= G3_PLL_PLL_LOOP_FREQ_NDIV_INT_MASK;
	    xtal_freq = (0x40 * 100)/rddata;
	    if (xtal_freq == 80) {
	        PCIE_PHY_FREQUENCY(phc) = PCIE_PHY_XTAL_80MHZ;
	    } else {
	        PCIE_PHY_FREQUENCY(phc) = PCIE_PHY_XTAL_50MHZ;
	    }
	} else if (PCIE_PHY_SERDES(phc) == PCIE_PHY_MERLIN) {
	    PCIE_PHY_PROCESS(phc) = PCIE_PHY_MERLIN_PROCESS;
	    PCIE_PHY_FREQUENCY(phc) = PCIE_PHY_REFCLK_50MHZ; /* Unknown */
	} else if (PCIE_PHY_SERDES(phc) == PCIE_PHY_MERLIN_EXT) {
	    int rc = 0;
	    struct device_node *np;

	    PCIE_PHY_PROCESS(phc) = PCIE_PHY_MERLIN_PROCESS;
	    PCIE_PHY_FREQUENCY(phc) = PCIE_PHY_REFCLK_50MHZ; /* unknown */

	    /*
	     * Quirk: merlin8 pcieg3 external phy is not device tree based
	     * Use non-dt based phy driver search
	     */
	    np = phc->pdev->dev.of_node;
	    phc->pdev->dev.of_node = NULL;
	    ext_phy = devm_phy_get(&phc->pdev->dev, PCIE_PHY_MERLIN_EXT_DEV);
	    phc->pdev->dev.of_node = np;

	    if (IS_ERR(ext_phy)) {
	        HCD_ERROR("Core [%d] Failed to get external phy rc [%ld]\n",
	            phc->info.id, PTR_ERR(ext_phy));
	        rc = IS_ERR(ext_phy);
	    } else {
	        HCD_LOG("Core [%d] Found external phy [%s]\n",
	            phc->info.id, dev_name(&ext_phy->dev));
	    }

	    /* Fall back to internal merlin8 if external merlin8 is not avaibale */
	    if (rc != 0) {
	        HCD_ERROR("Core [%d] %s Failed, rc = %d switching to %s\n",
	            phc->info.id, pcie_phy_serdes_name[PCIE_PHY_MERLIN_EXT],
	            rc, pcie_phy_serdes_name[PCIE_PHY_MERLIN]);
	        ext_phy = NULL;
	        PCIE_PHY_SERDES(phc) = PCIE_PHY_MERLIN;
	    }
	} else {
	    HCD_ERROR("Core [%d] unknown Serdes\n", phc->info.id);
	    return -ENODEV;
	}

	phy_dev = &phc->phy_dev;
	phy_dev->ops = pcie_phy_devs[PCIE_PHY_SERDES(phc)].ops;
	phy_dev->ext_phy = ext_phy;

	/* Initialize per-core serdes name from global array */
	if (PCIE_PHY_SERDES(phc) < PCIE_PHY_SERDES_MAX) {
	    strscpy(phy_dev->serdes_name,
	        pcie_phy_serdes_name[PCIE_PHY_SERDES(phc)],
	        SERDES_NAME_LEN_MAX);
	} else {
	    strscpy(phy_dev->serdes_name, pcie_phy_serdes_name_na,
	        SERDES_NAME_LEN_MAX);
	}

	HCD_LOG("Core [%d] using %s %s%s%s Serdes\n", phc->info.id,
	    pcie_phy_serdes_name[PCIE_PHY_SERDES(phc)],
	    pcie_phy_process_name[PCIE_PHY_PROCESS(phc)],
	    ((PCIE_PHY_SERDES(phc) == PCIE_PHY_VIPER) ? ", RefClk : " :
	    ((PCIE_PHY_SERDES(phc) == PCIE_PHY_BLACKSHARK) ? ", Xtal : " : "")),
	    (PCIE_PHY_SERDES(phc) >= PCIE_PHY_MERLIN8) ? "" :
	    pcie_phy_freq_name[PCIE_PHY_FREQUENCY(phc)]);

	if (pcie_phy_init_uc_image(phc) != 0) {
	    HCD_ERROR("Core [%d] ext ucode image failed, continue with built-in\n",
	        phc->info.id);
	}


	HCD_FN_EXT();
	return 0;
}

/*
 * Function pcie_phy_remove (phc)
 *
 *   Parameters:
 *    phc  ... Pointer to PCI host controller data structure
 *
 *   Description:
 *    Remove pcie phy device resources and detach the phy instance
 *
 *   Return: 0 - on success, -ve on failure
 */
int pcie_phy_remove(struct pcie_hc_core *phc)
{
	HCD_FN_ENT();

	pcie_phy_fini_uc_image(phc);

	PCIE_PHY_SERDES(phc) = PCIE_PHY_INV;
	phc->phy_dev.ops = NULL;

	HCD_FN_EXT();
	return 0;
}
