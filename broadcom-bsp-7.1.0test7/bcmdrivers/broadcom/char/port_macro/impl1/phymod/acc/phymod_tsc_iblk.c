/*
 * Broadcom SDK
 * Copyright (c) 2026 Broadcom Limited
 * Broadcom Proprietary and Confidential. All rights reserved
 */

#include <phymod/acc/phymod_tsc_iblk.h>
#include <phymod/phymod_debug.h>

/**************************************************************************
 ******************** TSC Address Encoding ********************************
 *************************************************************************/
/*
 * TSCD - PM4x25D
 * All registers in PCS are 16-bit wide with 32-bit address.
 * All registers in PMD are 32-bit wide with 16-bit address.
 * The D5 16-bit address is extended to 32-bits to match PCS addressing scheme.
 *
 * The 32-bit TSC address is subdivided as follows:
 *   Bits 15:0 - This field contains the 16-bit register address.
 *   Bits 18:16 - AER mode
 *      0: Port 0 - single lane (Logical Lane 0)
 *      1: Port 1 - single lane (Logical Lane 1)
 *      2: Port 2 - single lane (Logical Lane 2)
 *      3: Port 3 - single lane (Logical Lane 3)
 *      4: Port 0 - dual lane (Logical Lanes 0 and 1)
 *      5: Port 2 - dual lane (Logical Lanes 2 and 3)
 *      6: Port 0 - quad lane (Logical Lanes 0, 1, 2, and 3)
 *      7: NONE - no lanes are assigned to this port
 *
 *   Bits 23:19 - Port ID - The TSCD5 has 4 ports.
 *      Port 0 ID = prtad_strap_dst
 *      Port 1 ID = prtad_strap_dst + 1
 *      Port 2 ID = prtad_strap_dst + 2
 *      Port 3 ID = prtad_strap_dst + 3
 *   Bits 31:27 - Device ID
 *      0 - for PCS;
 *      1 - for PMD
 */


/*
 * Some bus drivers can handle both clause 22 and clause 45 access, so
 * we use this bit to request clause 45 access.
 */
#define FORCE_CL45      0x20
#define LANE_IS_MEMBER(_lnmap, _ln) (((_lnmap) & (0x1 << (_ln))) ? 1 : 0)
#define LANE_MAX 16 /* QSGMII has multi-core, support more than 4 lanes */

/* TSCBH has 8 lanes, lower 4 lanes belong to MPP0 and upper 4 lanes belong to MPP1 */
#define TSCBH_LANE_IS_MPP1(_ln) (_ln > 3 ? 1: 0)

/* TSCO each PML  has 4 lanes, lower 2 lanes belong to MPP0 and upper 2 lanes belong to MPP1 */
#define TSCO_LANE_IS_MPP1(_ln) (_ln > 1 ? 1: 0)

/*
 * Bus driver needs the bit-19 to be set in the register address
 * for TSCJ PMD Register accesses.
 */
#define TSCJ_REG_PMD_DEVICE (0x00080000)

/*
 * Handling TSCD PMD ANCIL register encoding into AER.
 * Why is it needed, historically, in the 32-bits of register address
 * The LSB 16-bits indicate the actual TSC register address and
 * the MSB contains the AER information.
 * For TSCD PMD ANCIL register addressed have the bit position 25 set.
 * The current iblk read and write logics ignore the upper 16-bits
 * and overwrite with the AER encoding.
 * To indicate the that the register address belongs to ANCIL block
 * bit position 9 must be set in the 16-bits of AER.
 */
#define PHYMOD_TSCD_ANCIL_REG_OFFSET 25
#define PHYMOD_TSCD_AER_ANCIL_BIT_OFFSET 9

#define PHYMOD_TSCD_AER_ANCIL_INFO_SET(_aer, _addr)              \
    do {                                                         \
        if (_addr & (0x1 << PHYMOD_TSCD_ANCIL_REG_OFFSET)) {     \
            _aer |= (1 << PHYMOD_TSCD_AER_ANCIL_BIT_OFFSET);     \
        }                                                        \
    } while (0)

int
phymod_tsc_iblk_read(const phymod_access_t *pa, uint32_t addr, uint32_t *data)
{
    int lane, ioerr = 0;
    uint32_t devad = (addr >> 16) & 0xf;
    uint32_t blkaddr, regaddr;
    uint32_t lane_map;
    uint32_t aer, add;
    phymod_bus_t* bus;
    uint8_t pll_index = 0;

    add = addr ;

    /* Work around for ARM compiler error [-Werror=unused-but-set-variable] */
    if ( add == 0 ) {
        add = addr;
    }

    if (pa == NULL) {
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd add=%x pa=null\n", add));
        return -1;
    }

    bus = PHYMOD_ACC_BUS(pa);
    pll_index = PHYMOD_ACC_PLLIDX(pa) & 0x3;

    /* Do not attempt to read write-only registers */
    if (addr & PHYMOD_REG_ACC_TSC_IBLK_WR_ONLY) {
        *data = 0;
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd add=%x WO=1\n", add));
        return 0;
    }

    /* Determine which lane to read from */
    lane = 0;
    if (addr & PHYMOD_REG_ACC_AER_IBLK_FORCE_LANE) {
        /* Forcing lane overrides default behavior */
        lane = (addr >> PHYMOD_REG_ACCESS_FLAGS_SHIFT) & 0x7;
    } else {
        /* Use first lane in lane map by default */
        lane_map = PHYMOD_ACC_LANE_MASK(pa);
        if (lane_map & 0x1) {
            lane = 0;
        } else if (lane_map & 0x2) {
            lane = 1;
        } else if (lane_map & 0x4) {
            lane = 2;
        } else if (lane_map & 0x8) {
            lane = 3;
        } else if (lane_map & 0x10 && PHYMOD_ACC_F_DUAL_CORE_GET(pa)) {
            lane = 0;
        } else if (lane_map & 0x20 && PHYMOD_ACC_F_DUAL_CORE_GET(pa)) {
            lane = 1;
        } else if (lane_map & 0x40 && PHYMOD_ACC_F_DUAL_CORE_GET(pa)) {
            lane = 2;
        } else if (lane_map & 0x80 && PHYMOD_ACC_F_DUAL_CORE_GET(pa)) {
            lane = 3;
        } else if (lane_map & 0xfff0) {
            lane = -1;
            while (lane_map) {
                lane++;
                lane_map >>= 1;
            }
        }
    }

    /* Use default DEVAD if none specified */
    if(((pa->devad & PHYMOD_ACC_DEVAD_0_OVERRIDE_MASK) != 0) && (devad == 0)) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    /* Force DEVAD if want special address */
    } else if(pa->devad & PHYMOD_ACC_DEVAD_FORCE_MASK) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    }

    /* Encode address extension */
    aer = lane | (devad << 11) | (pll_index << 8);

    /* Mask raw register value */
    addr &= 0xffff;

    /* If bus driver supports lane control, then we are done */
    if (PHYMOD_BUS_CAP_LANE_CTRL_GET(bus)) {
        ioerr += PHYMOD_BUS_READ(pa, addr | (aer << 16), data);
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd sbus add=%x aer=%x adr=%x lm=%0x rtn=%0d d=%x\n",
                                add, aer, addr, pa->lane_mask, ioerr, *data));
        return ioerr;
    }

    /* Use clause 45 access if supported */
    if (PHYMOD_ACC_F_CLAUSE45_GET(pa)) {
        devad |= FORCE_CL45;
        ioerr += PHYMOD_BUS_WRITE(pa, 0xffde | (devad << 16), aer);
        ioerr += PHYMOD_BUS_READ(pa, addr | (devad << 16), data);
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd cl45 add=%x dev=%x aer=%x adr=%x lm=%0x rtn=%0d d=%x\n",
                                add, devad, aer, addr, pa->lane_mask, ioerr, *data));
        return ioerr;
    }

    /* Write address extension register */
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1f, 0xffd0);
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1e, aer);

    /* Select block */
    blkaddr = addr & 0xfff0;
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1f, blkaddr);

    /* Read register value */
    regaddr = addr & 0xf;
    if (addr & 0x8000) {
        regaddr |= 0x10;
    }
    ioerr += PHYMOD_BUS_READ(pa, regaddr, data);
    PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd cl22 add=%x aer=%x blk=%x adr=%x reg=%x lm=%0d rtn=%0d d=%x\n",
                            add, aer, blkaddr, addr, regaddr, pa->lane_mask, ioerr, *data));
    return ioerr;
}



int
phymod_tscbh_iblk_read(const phymod_access_t *pa, uint32_t addr, uint32_t *data)
{
    int ioerr = 0;
    uint32_t devad = (addr >> 16) & 0xf;
    uint32_t blkaddr, regaddr;
    uint32_t lane_map, lane;
    uint32_t aer, add;
    phymod_bus_t* bus;
    uint8_t pll_index = 0, mpp_sel = 0;

    add = addr ;

    /* Work around for ARM compiler error [-Werror=unused-but-set-variable] */
    if ( add == 0 ) {
        add = addr;
    }

    if (pa == NULL) {
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd add=%x pa=null\n", add));
        return -1;
    }

    bus = PHYMOD_ACC_BUS(pa);
    pll_index = PHYMOD_ACC_PLLIDX(pa) & 0x3;

    /* Do not attempt to read write-only registers */
    if (addr & PHYMOD_REG_ACC_TSC_IBLK_WR_ONLY) {
        *data = 0;
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd add=%x WO=1\n", add));
        return 0;
    }

    /* Determine which lane to read from */
    lane = 0;
    if (addr & PHYMOD_REG_ACC_AER_IBLK_FORCE_LANE) {
        /* Forcing lane overrides default behavior */
        lane = (addr >> PHYMOD_REG_ACCESS_FLAGS_SHIFT) & 0x7;
    } else {
        /* Use first lane in lane map by default */
        lane_map = PHYMOD_ACC_LANE_MASK(pa);
        if (lane_map & 0x1) {
            lane = 0;
        } else if (lane_map & 0x2) {
            lane = 1;
        } else if (lane_map & 0x4) {
            lane = 2;
        } else if (lane_map & 0x8) {
            lane = 3;
        } else if (lane_map & 0x10) {
            lane = 4;
        } else if (lane_map & 0x20) {
            lane = 5;
        } else if (lane_map & 0x40) {
            lane = 6;
        } else if (lane_map & 0x80) {
            lane = 7;
        }
    }

    /* Use default DEVAD if none specified */
    if(((pa->devad & PHYMOD_ACC_DEVAD_0_OVERRIDE_MASK) != 0) && (devad == 0)) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    /* Force DEVAD if want special address */
    } else if(pa->devad & PHYMOD_ACC_DEVAD_FORCE_MASK) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    }

    /* Encode address extension based on if pcs or PMD */
    if (devad) {
    /* PMD device read */
        aer = lane | (devad << 11) | (pll_index << 8);
    } else {
    /* PCS device */
        if (TSCBH_LANE_IS_MPP1(lane)) {
            mpp_sel = PHYMOD_TSCBH_IBLK_MPP_1;
        } else {
            mpp_sel = PHYMOD_TSCBH_IBLK_MPP_0;
        }
        aer = (lane % 4) | (mpp_sel << PHYMOD_TSCBH_IBLK_MPP_SHIFT);
    }

    /* Mask raw register value */
    addr &= 0xffff;

    /* If bus driver supports lane control, then we are done */
    if (PHYMOD_BUS_CAP_LANE_CTRL_GET(bus)) {
        ioerr += PHYMOD_BUS_READ(pa, addr | (aer << 16), data);
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd sbus serdes_addr=0x%x aer=0x%x adr=0x%x rtn=%0d d=0x%x\n",
                                pa->addr, aer, addr, ioerr, *data));
        return ioerr;
    }

    /* Use clause 45 access if supported */
    if (PHYMOD_ACC_F_CLAUSE45_GET(pa)) {
        devad |= FORCE_CL45;
        ioerr += PHYMOD_BUS_WRITE(pa, 0xffde | (devad << 16), aer);
        ioerr += PHYMOD_BUS_READ(pa, addr | (devad << 16), data);
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd cl45 add=%x dev=%x aer=%x adr=%x lm=%0x rtn=%0d d=%x\n",
                                add, devad, aer, addr, pa->lane_mask, ioerr, *data));
        return ioerr;
    }

    /* Write address extension register */
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1f, 0xffd0);
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1e, aer);

    /* Select block */
    blkaddr = addr & 0xfff0;
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1f, blkaddr);

    /* Read register value */
    regaddr = addr & 0xf;
    if (addr & 0x8000) {
        regaddr |= 0x10;
    }
    ioerr += PHYMOD_BUS_READ(pa, regaddr, data);
    PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd cl22 add=%x aer=%x blk=%x adr=%x reg=%x lm=%0d rtn=%0d d=%x\n",
                            add, aer, blkaddr, addr, regaddr, pa->lane_mask, ioerr, *data));
    return ioerr;
}

int
phymod_tscbh_fe_gen2_iblk_read(const phymod_access_t *pa, uint32_t addr, uint32_t *data)
{
    int ioerr = 0;
    uint32_t devad = (addr >> 16) & 0xf;
    uint32_t blkaddr, regaddr;
    uint32_t lane_map, lane;
    uint32_t aer, add, count = 0;
    phymod_bus_t* bus;
    uint8_t pll_index = 0, mpp_sel = 0;
    phymod_access_t pa_copy;

    add = addr ;

    /* Work around for ARM compiler error [-Werror=unused-but-set-variable] */
    if ( add == 0 ) {
        add = addr;
    }

    if (pa == NULL) {
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd add=%x pa=null\n", add));
        return -1;
    }

    PHYMOD_MEMCPY(&pa_copy, pa, sizeof(pa_copy));

    bus = PHYMOD_ACC_BUS(&pa_copy);
    pll_index = PHYMOD_ACC_PLLIDX(&pa_copy) & 0x3;

    /* Use default DEVAD if none specified */
    if(((pa_copy.devad & PHYMOD_ACC_DEVAD_0_OVERRIDE_MASK) != 0) && (devad == 0)) {
        devad = (pa_copy.devad & PHYMOD_ACC_DEVAD_MASK);
    /* Force DEVAD if want special address */
    } else if(pa_copy.devad & PHYMOD_ACC_DEVAD_FORCE_MASK) {
        devad = (pa_copy.devad & PHYMOD_ACC_DEVAD_MASK);
    }

    /* PMD register access */
    if (devad) {
        /* debug message for displaying current PMD BLOCK and lane_asmk,
           for any given time, only one BLOCK should be set */
        PHYMOD_BIT_COUNT((pa->devad & (PHYMOD_ACC_DEVAD_LLANE_BLOCK_0 |
                                       PHYMOD_ACC_DEVAD_LLANE_BLOCK_1 |
                                       PHYMOD_ACC_DEVAD_LLANE_BLOCK_2 |
                                       PHYMOD_ACC_DEVAD_LLANE_BLOCK_3)), count);
        if (count > 1) {
            PHYMOD_DEBUG_WARN(("Warning: fe_gen2_iblk_rd, more than one DEVAD_LLANE_BLOCK is set, DEVAD=%x PMD lane_mask=0x%x\n",
                pa->devad, pa->lane_mask));
        }
        /* convert from 2-lane PMD logical lane mask to 8-lane PCS logical lane mask */
        if(pa->devad & PHYMOD_ACC_DEVAD_LLANE_BLOCK_0) {
            pa_copy.lane_mask = pa_copy.lane_mask << PHYMOD_BH_BLOCK0_PCS_LLANE_INDEX;
        } else if (pa->devad & PHYMOD_ACC_DEVAD_LLANE_BLOCK_1) {
            pa_copy.lane_mask = pa_copy.lane_mask << PHYMOD_BH_BLOCK1_PCS_LLANE_INDEX;
        } else if (pa->devad & PHYMOD_ACC_DEVAD_LLANE_BLOCK_2) {
            pa_copy.lane_mask = pa_copy.lane_mask << PHYMOD_BH_BLOCK2_PCS_LLANE_INDEX;
        } else if (pa->devad & PHYMOD_ACC_DEVAD_LLANE_BLOCK_3) {
            pa_copy.lane_mask = pa_copy.lane_mask << PHYMOD_BH_BLOCK3_PCS_LLANE_INDEX;
        }
        /* clear BLOCK flags */
        pa_copy.devad &= (~PHYMOD_ACC_DEVAD_LLANE_BLOCK_0);
        pa_copy.devad &= (~PHYMOD_ACC_DEVAD_LLANE_BLOCK_1);
        pa_copy.devad &= (~PHYMOD_ACC_DEVAD_LLANE_BLOCK_2);
        pa_copy.devad &= (~PHYMOD_ACC_DEVAD_LLANE_BLOCK_3);
    }

    /* Do not attempt to read write-only registers */
    if (addr & PHYMOD_REG_ACC_TSC_IBLK_WR_ONLY) {
        *data = 0;
        PHYMOD_VDBG(DBG_ACC_RD,&pa_copy,("iblk_rd add=%x WO=1\n", add));
        return 0;
    }

    /* Determine which lane to read from */
    lane = 0;
    if (addr & PHYMOD_REG_ACC_AER_IBLK_FORCE_LANE) {
        /* Forcing lane overrides default behavior */
        lane = (addr >> PHYMOD_REG_ACCESS_FLAGS_SHIFT) & 0x7;
    } else {
        /* Use first lane in lane map by default */
        lane_map = PHYMOD_ACC_LANE_MASK(&pa_copy);
        if (lane_map & 0x1) {
            lane = 0;
        } else if (lane_map & 0x2) {
            lane = 1;
        } else if (lane_map & 0x4) {
            lane = 2;
        } else if (lane_map & 0x8) {
            lane = 3;
        } else if (lane_map & 0x10) {
            lane = 4;
        } else if (lane_map & 0x20) {
            lane = 5;
        } else if (lane_map & 0x40) {
            lane = 6;
        } else if (lane_map & 0x80) {
            lane = 7;
        }
    }

    /* Encode address extension based on if pcs or PMD */
    if (devad) {
    /* PMD device read */
        aer = lane | (devad << 11) | (pll_index << 8);
    } else {
    /* PCS device */
        if (TSCBH_LANE_IS_MPP1(lane)) {
            mpp_sel = PHYMOD_TSCBH_IBLK_MPP_1;
        } else {
            mpp_sel = PHYMOD_TSCBH_IBLK_MPP_0;
        }
        aer = (lane % 4) | (mpp_sel << PHYMOD_TSCBH_IBLK_MPP_SHIFT);
    }

    /* Mask raw register value */
    addr &= 0xffff;

    /* If bus driver supports lane control, then we are done */
    if (PHYMOD_BUS_CAP_LANE_CTRL_GET(bus)) {
        ioerr += PHYMOD_BUS_READ(&pa_copy, addr | (aer << 16), data);
        PHYMOD_VDBG(DBG_ACC_RD,&pa_copy,("iblk_rd sbus serdes_addr=0x%x aer=0x%x adr=0x%x rtn=%0d d=0x%x\n",
                                pa_copy.addr, aer, addr, ioerr, *data));
        return ioerr;
    }

    /* Use clause 45 access if supported */
    if (PHYMOD_ACC_F_CLAUSE45_GET(&pa_copy)) {
        devad |= FORCE_CL45;
        ioerr += PHYMOD_BUS_WRITE(&pa_copy, 0xffde | (devad << 16), aer);
        ioerr += PHYMOD_BUS_READ(&pa_copy, addr | (devad << 16), data);
        PHYMOD_VDBG(DBG_ACC_RD,&pa_copy,("iblk_rd cl45 add=%x dev=%x aer=%x adr=%x lm=%0x rtn=%0d d=%x\n",
                                add, devad, aer, addr, pa_copy.lane_mask, ioerr, *data));
        return ioerr;
    }

    /* Write address extension register */
    ioerr += PHYMOD_BUS_WRITE(&pa_copy, 0x1f, 0xffd0);
    ioerr += PHYMOD_BUS_WRITE(&pa_copy, 0x1e, aer);

    /* Select block */
    blkaddr = addr & 0xfff0;
    ioerr += PHYMOD_BUS_WRITE(&pa_copy, 0x1f, blkaddr);

    /* Read register value */
    regaddr = addr & 0xf;
    if (addr & 0x8000) {
        regaddr |= 0x10;
    }
    ioerr += PHYMOD_BUS_READ(&pa_copy, regaddr, data);
    PHYMOD_VDBG(DBG_ACC_RD,&pa_copy,("iblk_rd cl22 add=%x aer=%x blk=%x adr=%x reg=%x lm=%0d rtn=%0d d=%x\n",
                            add, aer, blkaddr, addr, regaddr, pa_copy.lane_mask, ioerr, *data));
    return ioerr;
}

/* this function should be only be invoked to access 1 copy per MPP PCS register 
 * any PMD register access should be treated as error */
int
phymod_tsco1_iblk_read(const phymod_access_t *pa, uint32_t addr, uint32_t *data)
{
    int ioerr = 0;
    uint32_t devad = (addr >> 16) & 0xf;
    uint32_t blkaddr, regaddr;
    uint32_t lane_map, lane;
    uint32_t aer, add;
    phymod_bus_t* bus;
    uint8_t mpp_sel = 0;

    add = addr ;

    /* Work around for ARM compiler error [-Werror=unused-but-set-variable] */
    if ( add == 0 ) {
        add = addr;
    }

    if (pa == NULL) {
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd add=%x pa=null\n", add));
        return -1;
    }

    bus = PHYMOD_ACC_BUS(pa);

    /* Do not attempt to read write-only registers */
    if (addr & PHYMOD_REG_ACC_TSC_IBLK_WR_ONLY) {
        *data = 0;
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd add=%x WO=1\n", add));
        return 0;
    }

    /* Determine which lane to read from */
    lane = 0;
    if (addr & PHYMOD_REG_ACC_AER_IBLK_FORCE_LANE) {
        /* Forcing lane overrides default behavior */
        lane = (addr >> PHYMOD_REG_ACCESS_FLAGS_SHIFT) & 0x7;
    } else {
        /* Use first lane in lane map by default */
        lane_map = PHYMOD_ACC_LANE_MASK(pa);
        if (lane_map & 0x1) {
            lane = 0;
        } else if (lane_map & 0x2) {
            lane = 1;
        } else if (lane_map & 0x4) {
            lane = 2;
        } else if (lane_map & 0x8) {
            lane = 3;
        } else if (lane_map & 0x10) {
            lane = 0;
        } else if (lane_map & 0x20) {
            lane = 1;
        } else if (lane_map & 0x40) {
            lane = 2;
        } else if (lane_map & 0x80) {
            lane = 3;
        }
    }

    /* Use default DEVAD if none specified */
    if(((pa->devad & PHYMOD_ACC_DEVAD_0_OVERRIDE_MASK) != 0) && (devad == 0)) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    /* Force DEVAD if want special address */
    } else if(pa->devad & PHYMOD_ACC_DEVAD_FORCE_MASK) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    }

    /* Encode address extension based on if pcs or PMD */
    if (devad) {
        /*  invalid PMD device read */
        PHYMOD_VDBG(DBG_ACC_RD,pa,("invalid PMD register access add=%x \n", addr));
        return -1;
    } else {
    /* PCS device */
        if (TSCO_LANE_IS_MPP1(lane)) {
            mpp_sel = PHYMOD_TSCBH_IBLK_MPP_1;
        } else {
            mpp_sel = PHYMOD_TSCBH_IBLK_MPP_0;
        }
        /* since this is one copy register, so set the lane to 0 always */
        lane = 0;
        aer = (lane % 4) | (mpp_sel << PHYMOD_TSCBH_IBLK_MPP_SHIFT);
    }

    /* Mask raw register value */
    addr &= 0xffff;

    /* If bus driver supports lane control, then we are done */
    if (PHYMOD_BUS_CAP_LANE_CTRL_GET(bus)) {
        ioerr += PHYMOD_BUS_READ(pa, addr | (aer << 16), data);
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd sbus serdes_addr=0x%x aer=0x%x adr=0x%x  rtn=%0d d=0x%x\n",
                                pa->addr, aer, addr, ioerr, *data));
        return ioerr;
    }

    /* Use clause 45 access if supported */
    if (PHYMOD_ACC_F_CLAUSE45_GET(pa)) {
        devad |= FORCE_CL45;
        ioerr += PHYMOD_BUS_WRITE(pa, 0xffde | (devad << 16), aer);
        ioerr += PHYMOD_BUS_READ(pa, addr | (devad << 16), data);
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd cl45 add=%x dev=%x aer=%x adr=%x lm=%0x rtn=%0d d=%x\n",
                                add, devad, aer, addr, pa->lane_mask, ioerr, *data));
        return ioerr;
    }

    /* Write address extension register */
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1f, 0xffd0);
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1e, aer);

    /* Select block */
    blkaddr = addr & 0xfff0;
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1f, blkaddr);

    /* Read register value */
    regaddr = addr & 0xf;
    if (addr & 0x8000) {
        regaddr |= 0x10;
    }
    ioerr += PHYMOD_BUS_READ(pa, regaddr, data);
    PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd cl22 add=%x aer=%x blk=%x adr=%x reg=%x lm=%0d rtn=%0d d=%x\n",
                            add, aer, blkaddr, addr, regaddr, pa->lane_mask, ioerr, *data));
    return ioerr;
}

/* this function should be only be invoked to access 2 copy per MPP PCS register 
 * any PMD register access should be treated as error */
int
phymod_tsco2_iblk_read(const phymod_access_t *pa, uint32_t addr, uint32_t *data)
{
    int ioerr = 0;
    uint32_t devad = (addr >> 16) & 0xf;
    uint32_t blkaddr, regaddr;
    uint32_t lane_map, lane;
    uint32_t aer, add;
    phymod_bus_t* bus;
    uint8_t mpp_sel = 0;

    add = addr ;

    /* Work around for ARM compiler error [-Werror=unused-but-set-variable] */
    if ( add == 0 ) {
        add = addr;
    }

    if (pa == NULL) {
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd add=%x pa=null\n", add));
        return -1;
    }

    bus = PHYMOD_ACC_BUS(pa);

    /* Do not attempt to read write-only registers */
    if (addr & PHYMOD_REG_ACC_TSC_IBLK_WR_ONLY) {
        *data = 0;
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd add=%x WO=1\n", add));
        return 0;
    }

    /* Determine which lane to read from */
    lane = 0;
    if (addr & PHYMOD_REG_ACC_AER_IBLK_FORCE_LANE) {
        /* Forcing lane overrides default behavior */
        lane = (addr >> PHYMOD_REG_ACCESS_FLAGS_SHIFT) & 0x7;
    } else {
        /* Use first lane in lane map by default */
        lane_map = PHYMOD_ACC_LANE_MASK(pa);
        if (lane_map & 0x1) {
            lane = 0;
        } else if (lane_map & 0x2) {
            lane = 1;
        } else if (lane_map & 0x4) {
            lane = 2;
        } else if (lane_map & 0x8) {
            lane = 3;
        } else if (lane_map & 0x10) {
            lane = 0;
        } else if (lane_map & 0x20) {
            lane = 1;
        } else if (lane_map & 0x40) {
            lane = 2;
        } else if (lane_map & 0x80) {
            lane = 3;
        }
    }

    /* Use default DEVAD if none specified */
    if(((pa->devad & PHYMOD_ACC_DEVAD_0_OVERRIDE_MASK) != 0) && (devad == 0)) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    /* Force DEVAD if want special address */
    } else if(pa->devad & PHYMOD_ACC_DEVAD_FORCE_MASK) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    }

    /* Encode address extension based on if pcs or PMD */
    if (devad) {
        /*  invalid PMD device read */
        PHYMOD_VDBG(DBG_ACC_RD,pa,("invalid PMD register access add=%x \n", addr));
        return -1;
    } else {
    /* PCS device */
        if (TSCO_LANE_IS_MPP1(lane)) {
            mpp_sel = PHYMOD_TSCBH_IBLK_MPP_1;
        } else {
            mpp_sel = PHYMOD_TSCBH_IBLK_MPP_0;
        }
        /* since this is 2  copy register, so need to mod 2 */
        aer = (lane % 2) | (mpp_sel << PHYMOD_TSCBH_IBLK_MPP_SHIFT);
    }

    /* Mask raw register value */
    addr &= 0xffff;

    /* If bus driver supports lane control, then we are done */
    if (PHYMOD_BUS_CAP_LANE_CTRL_GET(bus)) {
        ioerr += PHYMOD_BUS_READ(pa, addr | (aer << 16), data);
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd sbus serdes_addr=0x%x aer=0x%x adr=0x%x  rtn=%0d d=0x%x\n",
                                pa->addr, aer, addr, ioerr, *data));
        return ioerr;
    }

    /* Use clause 45 access if supported */
    if (PHYMOD_ACC_F_CLAUSE45_GET(pa)) {
        devad |= FORCE_CL45;
        ioerr += PHYMOD_BUS_WRITE(pa, 0xffde | (devad << 16), aer);
        ioerr += PHYMOD_BUS_READ(pa, addr | (devad << 16), data);
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd cl45 add=%x dev=%x aer=%x adr=%x lm=%0x rtn=%0d d=%x\n",
                                add, devad, aer, addr, pa->lane_mask, ioerr, *data));
        return ioerr;
    }

    /* Write address extension register */
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1f, 0xffd0);
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1e, aer);

    /* Select block */
    blkaddr = addr & 0xfff0;
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1f, blkaddr);

    /* Read register value */
    regaddr = addr & 0xf;
    if (addr & 0x8000) {
        regaddr |= 0x10;
    }
    ioerr += PHYMOD_BUS_READ(pa, regaddr, data);
    PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd cl22 add=%x aer=%x blk=%x adr=%x reg=%x lm=%0d rtn=%0d d=%x\n",
                            add, aer, blkaddr, addr, regaddr, pa->lane_mask, ioerr, *data));
    return ioerr;
}

/* this function should be only be invoked to access 4 copy per MPP PCS register 
 * any PMD register access should be treated as error */
int
phymod_tsco4_iblk_read(const phymod_access_t *pa, uint32_t addr, uint32_t *data)
{
    int ioerr = 0;
    uint32_t devad = (addr >> 16) & 0xf;
    uint32_t blkaddr, regaddr;
    uint32_t lane_map, lane;
    uint32_t aer, add;
    phymod_bus_t* bus;
    uint8_t mpp_sel = 0, is_8_lane_port = 0;

    add = addr ;

    /* Work around for ARM compiler error [-Werror=unused-but-set-variable] */
    if ( add == 0 ) {
        add = addr;
    }

    if (pa == NULL) {
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd add=%x pa=null\n", add));
        return -1;
    }

    bus = PHYMOD_ACC_BUS(pa);

    /* Do not attempt to read write-only registers */
    if (addr & PHYMOD_REG_ACC_TSC_IBLK_WR_ONLY) {
        *data = 0;
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd add=%x WO=1\n", add));
        return 0;
    }

    /* Determine which lane to read from */
    lane = 0;
    if (addr & PHYMOD_REG_ACC_AER_IBLK_FORCE_LANE) {
        /* Forcing lane overrides default behavior */
        lane = (addr >> PHYMOD_REG_ACCESS_FLAGS_SHIFT) & 0x7;
    } else {
        /* Use first lane in lane map by default */
        /* for 4 copy register access, need to check if 8 lane port */
        lane_map = PHYMOD_ACC_LANE_MASK(pa);
        is_8_lane_port = PHYMOD_ACC_F_8_LANE_PORT_GET(pa);
        if (lane_map & 0x1) {
            lane = 0;
        } else if (lane_map & 0x2) {
            lane = 1;
        } else if (lane_map & 0x4) {
            lane = 2;
        } else if (lane_map & 0x8) {
            lane = 3;
        } else if (lane_map & 0x10) {
            /* check if it's 8 lane port */
            if (is_8_lane_port) {
                lane = 4;
            } else {
                lane = 0;
            }
        } else if (lane_map & 0x20) {
            /* check if it's 8 lane port */
            if (is_8_lane_port) {
                lane = 5;
            } else {
                lane = 1;
            }
        } else if (lane_map & 0x40) {
            if (is_8_lane_port) {
                lane = 6;
            } else {
                lane = 2;
            }
        } else if (lane_map & 0x80) {
            if (is_8_lane_port) {
                lane = 7;
            } else {
                lane = 3;
            }
        }
    }

    /* Use default DEVAD if none specified */
    if(((pa->devad & PHYMOD_ACC_DEVAD_0_OVERRIDE_MASK) != 0) && (devad == 0)) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    /* Force DEVAD if want special address */
    } else if(pa->devad & PHYMOD_ACC_DEVAD_FORCE_MASK) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    }

    /* Encode address extension based on if pcs or PMD */
    if (devad) {
        /*  invalid PMD device read */
        PHYMOD_VDBG(DBG_ACC_RD,pa,("invalid PMD register access add=%x \n", addr));
        return -1;
    } else {
    /* PCS device */
        /* below need to use tscbh MPP definition */
        if (TSCBH_LANE_IS_MPP1(lane)) {
            mpp_sel = PHYMOD_TSCBH_IBLK_MPP_1;
        } else {
            mpp_sel = PHYMOD_TSCBH_IBLK_MPP_0;
        }
        /* since this is 4 copy register, so need to do mod 4 */
        aer = (lane % 4) | (mpp_sel << PHYMOD_TSCBH_IBLK_MPP_SHIFT);
    }

    /* Mask raw register value */
    addr &= 0xffff;

    /* If bus driver supports lane control, then we are done */
    if (PHYMOD_BUS_CAP_LANE_CTRL_GET(bus)) {
        ioerr += PHYMOD_BUS_READ(pa, addr | (aer << 16), data);
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd sbus serdes_addr=0x%x aer=0x%x adr=0x%x rtn=%0d d=0x%x\n",
                                pa->addr, aer, addr, ioerr, *data));
        return ioerr;
    }

    /* Use clause 45 access if supported */
    if (PHYMOD_ACC_F_CLAUSE45_GET(pa)) {
        devad |= FORCE_CL45;
        ioerr += PHYMOD_BUS_WRITE(pa, 0xffde | (devad << 16), aer);
        ioerr += PHYMOD_BUS_READ(pa, addr | (devad << 16), data);
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd cl45 add=%x dev=%x aer=%x adr=%x lm=%0x rtn=%0d d=%x\n",
                                add, devad, aer, addr, pa->lane_mask, ioerr, *data));
        return ioerr;
    }

    /* Write address extension register */
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1f, 0xffd0);
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1e, aer);

    /* Select block */
    blkaddr = addr & 0xfff0;
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1f, blkaddr);

    /* Read register value */
    regaddr = addr & 0xf;
    if (addr & 0x8000) {
        regaddr |= 0x10;
    }
    ioerr += PHYMOD_BUS_READ(pa, regaddr, data);
    PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd cl22 add=%x aer=%x blk=%x adr=%x reg=%x lm=%0d rtn=%0d d=%x\n",
                            add, aer, blkaddr, addr, regaddr, pa->lane_mask, ioerr, *data));
    return ioerr;
}

/*
 * This function should be only be invoked to access Jupiter PMD register.
 * Any PCS register access should be treated as error.
 */
int
phymod_tscj_iblk_read(const phymod_access_t *pa, uint32_t addr, uint32_t *data)
{
    int ioerr = 0;
    uint32_t devad = (addr >> 16) & 0x1;
    uint32_t add;

    add = addr ;

    /* Work around for ARM compiler error [-Werror=unused-but-set-variable] */
    if ( add == 0 ) {
        add = addr;
    }

    if (pa == NULL) {
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd add=%x pa=null\n", add));
        return -1;
    }

    /* Encode address extension based on if pcs or PMD */
    if (!devad) {
        /*  invalid PCS device read */
        PHYMOD_VDBG(DBG_ACC_RD,pa,("invalid PCS register access add=%x \n", addr));
        return -1;
    }

    /* Clear devad in the address */
    addr &= ~(1 << 16);
    ioerr += PHYMOD_BUS_READ(pa, (addr | TSCJ_REG_PMD_DEVICE), data);
    PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd sbus serdes_addr=0x%x adr=0x%x rtn=%0d d=0x%x\n",
                pa->addr, addr, ioerr, *data));
    return ioerr;

}



static int
_tsc_iblk_write_lane(
    const phymod_access_t *pa,
    uint32_t lane,
    uint32_t addr,
    uint32_t data)
{
    int ioerr = 0;
    uint32_t devad = (addr >> 16) & 0xf;
    uint32_t blkaddr, regaddr;
    uint32_t aer, add;
    uint32_t wr_mask, rdata;
    phymod_bus_t* bus;
    uint32_t is_write_disabled;
    uint8_t pll_index = 0;
    uint32_t addr_copy = addr;

    add = addr ;
    /* Work around for ARM compiler error [-Werror=unused-but-set-variable] */
    if ( add == 0 ) {
        add = addr;
    }

    if (pa == NULL) {
        PHYMOD_VDBG(DBG_ACC_WR,pa,("iblk_wr add=%x pa=null\n", addr));
        return -1;
    }

    bus = PHYMOD_ACC_BUS(pa);
    pll_index = PHYMOD_ACC_PLLIDX(pa) & 0x3;

    if (PHYMOD_IS_WRITE_DISABLED(pa, &is_write_disabled) ==  0) {
        if (is_write_disabled) {
            return ioerr;
        }
    }

    /* Use default DEVAD if none specified */
    if(((pa->devad & PHYMOD_ACC_DEVAD_0_OVERRIDE_MASK) != 0) && (devad == 0)) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    /* Force DEVAD if want special address */
    } else if(pa->devad & PHYMOD_ACC_DEVAD_FORCE_MASK) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    }

    /* Check if write mask is specified */
    wr_mask = (data >> 16);
    if (wr_mask) {
        /* Read register if bus driver does not support write mask */
        if (PHYMOD_BUS_CAP_WR_MODIFY_GET(bus) == 0) {
            ioerr += phymod_tsc_iblk_read(pa, addr, &rdata);
            data = (rdata & ~wr_mask) | (data & wr_mask);
            data &= 0xffff;
        }
    }

    /* Encode address extension */
    aer = lane | (devad << 11) | (pll_index << 8);

    /* Handle TSCD PMD ANCIL register address encoding. */
    if (devad) {
        PHYMOD_TSCD_AER_ANCIL_INFO_SET(aer, addr_copy);
    }

    /* Mask raw register value */
    addr &= 0xffff;

    /* If bus driver supports lane control, then we are done */
    if (PHYMOD_BUS_CAP_LANE_CTRL_GET(bus)) {
        ioerr += PHYMOD_BUS_WRITE(pa, addr | (aer << 16), data);
        PHYMOD_VDBG(DBG_ACC_WR,pa,("iblk_wr sbus add=0x%x aer=0x%x adr=0x%x lm=0x%x rtn=%0d d=0x%x\n",
                                pa->addr, aer, addr, pa->lane_mask, ioerr, data));
        return ioerr;
    }

    /* Use clause 45 access if supported */
    if (PHYMOD_ACC_F_CLAUSE45_GET(pa)) {
        addr &= 0xffff;
        devad |= FORCE_CL45;
        ioerr += PHYMOD_BUS_WRITE(pa, 0xffde | (devad << 16), aer);
        ioerr += PHYMOD_BUS_WRITE(pa, addr | (devad << 16), data);
        PHYMOD_VDBG(DBG_ACC_WR,pa,("iblk_wr cl45 add=%x dev=%x aer=%x adr=%x lm=%0x rtn=%0d d=%x\n",
                                add, devad, aer, addr, pa->lane_mask, ioerr, data));
        return ioerr;
    }

    /* Write address extension register */
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1f, 0xffd0);
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1e, aer);

    /* Select block */
    blkaddr = addr & 0xfff0;
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1f, blkaddr);

    /* Write register value */
    regaddr = addr & 0xf;
    if (addr & 0x8000) {
        regaddr |= 0x10;
    }
    ioerr += PHYMOD_BUS_WRITE(pa, regaddr, data);
    PHYMOD_VDBG(DBG_ACC_WR,pa,("iblk_wr cl22 add=%x aer=%x blk=%x reg=%x adr=%x lm=%0x rtn=%0d d=%x\n",
                            addr, aer, blkaddr, regaddr, addr, pa->lane_mask, ioerr, data));
    return ioerr;
}

static int
_tscbh_iblk_write_lane(
    const phymod_access_t *pa,
    uint32_t lane,
    uint32_t addr,
    uint32_t data)
{
    int ioerr = 0;
    uint32_t devad = (addr >> 16) & 0xf;
    uint32_t blkaddr, regaddr;
    uint32_t aer, add;
    uint32_t wr_mask, rdata;
    phymod_bus_t* bus;
    uint32_t is_write_disabled;
    uint8_t pll_index = 0;

    add = addr ;

    /* Work around for ARM compiler error [-Werror=unused-but-set-variable] */
    if ( add == 0 ) {
        add = addr;
    }

    if (pa == NULL) {
        PHYMOD_VDBG(DBG_ACC_WR,pa,("iblk_wr add=%x pa=null\n", addr));
        return -1;
    }

    bus = PHYMOD_ACC_BUS(pa);
    pll_index = PHYMOD_ACC_PLLIDX(pa) & 0x3;

    if (PHYMOD_IS_WRITE_DISABLED(pa, &is_write_disabled) ==  0) {
        if (is_write_disabled) {
            return ioerr;
        }
    }

    /* Use default DEVAD if none specified */
    if(((pa->devad & PHYMOD_ACC_DEVAD_0_OVERRIDE_MASK) != 0) && (devad == 0)) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    /* Force DEVAD if want special address */
    } else if(pa->devad & PHYMOD_ACC_DEVAD_FORCE_MASK) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    }

    /* Check if write mask is specified */
    wr_mask = (data >> 16);
    if (wr_mask) {
        /* Read register if bus driver does not support write mask */
        if (PHYMOD_BUS_CAP_WR_MODIFY_GET(bus) == 0) {
            ioerr += phymod_tscbh_iblk_read(pa, addr, &rdata);
            data = (rdata & ~wr_mask) | (data & wr_mask);
            data &= 0xffff;
        }
    }

    /* Encode address extension based on if pcs or PMD */
    if (devad) { /* PMD */
        aer = lane | (devad << 11) | (pll_index << 8);
    } else {
        aer = lane | (devad << 11);
    }

    /* Mask raw register value */
    addr &= 0xffff;

    /* If bus driver supports lane control, then we are done */
    if (PHYMOD_BUS_CAP_LANE_CTRL_GET(bus)) {
        ioerr += PHYMOD_BUS_WRITE(pa, addr | (aer << 16), data);
        PHYMOD_VDBG(DBG_ACC_WR,pa,("iblk_wr sbus serdes_addr=0x%x aer=0x%x adr=0x%x rtn=%0d d=0x%x\n",
                                pa->addr, aer, addr, ioerr, data));
        return ioerr;
    }

    /* Use clause 45 access if supported */
    if (PHYMOD_ACC_F_CLAUSE45_GET(pa)) {
        addr &= 0xffff;
        devad |= FORCE_CL45;
        ioerr += PHYMOD_BUS_WRITE(pa, 0xffde | (devad << 16), aer);
        ioerr += PHYMOD_BUS_WRITE(pa, addr | (devad << 16), data);
        PHYMOD_VDBG(DBG_ACC_WR,pa,("iblk_wr cl45 add=%x dev=%x aer=%x adr=%x lm=%0x rtn=%0d d=%x\n",
                                add, devad, aer, addr, pa->lane_mask, ioerr, data));
        return ioerr;
    }

    /* Write address extension register */
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1f, 0xffd0);
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1e, aer);

    /* Select block */
    blkaddr = addr & 0xfff0;
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1f, blkaddr);

    /* Write register value */
    regaddr = addr & 0xf;
    if (addr & 0x8000) {
        regaddr |= 0x10;
    }
    ioerr += PHYMOD_BUS_WRITE(pa, regaddr, data);
    PHYMOD_VDBG(DBG_ACC_WR,pa,("iblk_wr cl22 add=%x aer=%x blk=%x reg=%x adr=%x lm=%0x rtn=%0d d=%x\n",
                            addr, aer, blkaddr, regaddr, addr, pa->lane_mask, ioerr, data));
    return ioerr;
}

int
phymod_tsc_iblk_write(const phymod_access_t *pa, uint32_t addr, uint32_t data)
{
    int ioerr = 0;
    uint32_t lane_map, hwlane, is_hwsupport = 1;

    hwlane = 0;
    if (addr & PHYMOD_REG_ACC_AER_IBLK_FORCE_LANE) {
        /* Forcing lane overrides default behavior */
        hwlane = (addr >> PHYMOD_REG_ACCESS_FLAGS_SHIFT) & 0x7;
        return _tsc_iblk_write_lane(pa, hwlane, addr, data);
    }
    lane_map = PHYMOD_ACC_LANE_MASK(pa) & 0xffff;
    switch (lane_map) {
        case 0x0:
            hwlane = 0x0;
            break;
        case 0x1:
            hwlane = 0x0;
            break;
        case 0x2:
            hwlane = 0x1;
            break;
        case 0x4:
            hwlane = 0x2;
            break;
        case 0x8:
            hwlane = 0x3;
            break;
        case 0xf:
            hwlane = PHYMOD_TSC_IBLK_BCAST;
            break;
        case 0x3:
            hwlane = PHYMOD_TSC_IBLK_MCAST01;
            break;
        case 0xc:
            hwlane = PHYMOD_TSC_IBLK_MCAST23;
            break;
        default:
            is_hwsupport = 0;
            hwlane = 0x0;
    }
    if (PHYMOD_ACC_F_DUAL_CORE_GET(pa) && ((lane_map & 0xf0) != 0)) {
        is_hwsupport = 1;
        switch (lane_map) {
        case 0x10:
            hwlane = 0x0;
            break;
        case 0x20:
            hwlane = 0x1;
            break;
        case 0x40:
            hwlane = 0x2;
            break;
        case 0x80:
            hwlane = 0x3;
            break;
         case 0xf0:
            hwlane = PHYMOD_TSC_IBLK_BCAST;
            break;
        case 0x30:
            hwlane = PHYMOD_TSC_IBLK_MCAST01;
            break;
        case 0xc0:
            hwlane = PHYMOD_TSC_IBLK_MCAST23;
            break;
        default:
            is_hwsupport = 0;
            hwlane = 0x0;
       }
    }

    /* for physim mode, registers could be written by one lane at a time. */
    if (PHYMOD_ACC_F_PHYSIM_GET(pa)) {
        is_hwsupport = 0;
    }

     /*
     * If the lane mask is supported by HW, i.e. a single lane or a
     * supported multicast combination (0x3, 0xC or 0xF), then program
     * directly by HW.
     */
    if (is_hwsupport) {
        return _tsc_iblk_write_lane(pa, hwlane, addr, data);
    }
     /*
     * If the lane mask is not supported directly by HW, e.g. 0x9, then
     * program one lane at a time.
     */
    for (hwlane = 0; hwlane < LANE_MAX; hwlane++) {
        if (LANE_IS_MEMBER(lane_map, hwlane)) {
            ioerr = _tsc_iblk_write_lane(pa, hwlane, addr, data);
            if (ioerr != 0) {
                return ioerr;
            }
        }
    }
    return ioerr;
}

int
phymod_tscbh_iblk_write(const phymod_access_t *pa, uint32_t addr, uint32_t data)
{
    int ioerr = 0;
    uint32_t devad = (addr >> 16) & 0xf;
    uint32_t lane_map, hwlane = 0, is_hwsupport = 1;
    uint32_t mpp_sel = 0, lane = 0;

    if (addr & PHYMOD_REG_ACC_AER_IBLK_FORCE_LANE) {
        /* Forcing lane overrides default behavior */
        hwlane = (addr >> PHYMOD_REG_ACCESS_FLAGS_SHIFT) & 0x7;
        return _tscbh_iblk_write_lane(pa, hwlane, addr, data);
    }
    lane_map = PHYMOD_ACC_LANE_MASK(pa) & 0xffff;

    /* need to use different lane for pcs or PMD device */
    if (devad) {
    /* for PMD device */
        switch (lane_map) {
            case 0x0:
                hwlane = 0x0;
                break;
            case 0x1:
                hwlane = 0x0;
                break;
            case 0x2:
                hwlane = 0x1;
                break;
            case 0x4:
                hwlane = 0x2;
                break;
            case 0x8:
                hwlane = 0x3;
                break;
            case 0x10:
                hwlane = 0x4;
                break;
            case 0x20:
                hwlane = 0x5;
                break;
            case 0x40:
                hwlane = 0x6;
                break;
            case 0x80:
                hwlane = 0x7;
                break;
            case 0xf:
                hwlane = PHYMOD_BH_IBLK_MCAST0123;
                break;
            case 0xf0:
                hwlane = PHYMOD_BH_IBLK_MCAST4567;
                break;
            case 0x3:
                hwlane = PHYMOD_BH_IBLK_MCAST01;
                break;
            case 0xc:
                hwlane = PHYMOD_BH_IBLK_MCAST23;
                break;
            case 0x30:
                hwlane = PHYMOD_BH_IBLK_MCAST45;
                break;
            case 0xc0:
                hwlane = PHYMOD_BH_IBLK_MCAST67;
                break;
            case 0xff:
                hwlane = PHYMOD_BH_IBLK_BCAST;
                break;
            default:
                is_hwsupport = 0;
                hwlane = 0x0;
        }
    } else {
        /* pcs device */
        switch (lane_map) {
            case 0x0:
                hwlane = 0x100;
                break;
            case 0x1:
                hwlane = 0x100;
                break;
            case 0x2:
                hwlane = 0x101;
                break;
            case 0x4:
                hwlane = 0x102;
                break;
            case 0x8:
                hwlane = 0x103;
                break;
            case 0x10:
                hwlane = 0x200;
                break;
            case 0x20:
                hwlane = 0x201;
                break;
            case 0x40:
                hwlane = 0x202;
                break;
            case 0x80:
                hwlane = 0x203;
                break;
            case 0xf:
                hwlane = PHYMOD_TSCBH_IBLK_MCAST0123;
                break;
            case 0xff:
                hwlane = PHYMOD_TSCBH_IBLK_BCAST;
                break;
            case 0x3:
                hwlane = PHYMOD_TSCBH_IBLK_MCAST01;
                break;
            case 0xc:
                hwlane = PHYMOD_TSCBH_IBLK_MCAST23;
                break;
            case 0x30:
                hwlane = PHYMOD_TSCBH_IBLK_MCAST45;
                break;
            case 0xc0:
                hwlane = PHYMOD_TSCBH_IBLK_MCAST67;
                break;
            case 0x5:
                hwlane = PHYMOD_TSCBH_IBLK_MCAST02;
                break;
            case 0x50:
                hwlane = PHYMOD_TSCBH_IBLK_MCAST46;
                break;
            default:
                is_hwsupport = 0;
                hwlane = 0x0;
        }
     }

    /*PM8x50_GEN4 xlport_mode can be accessed only by one lane at a time. */
    if (PHYMOD_ACC_F_DUAL_CORE_GET(pa)) {
        is_hwsupport = 0;
    }

    /* for physim mode, registers could be written by one lane at a time. */
    if (PHYMOD_ACC_F_PHYSIM_GET(pa)) {
        is_hwsupport = 0;
    }

     /*
     * If the lane mask is supported by HW, i.e. a single lane or a
     * supported multicast combination (0x3, 0xC or 0xF), then program
     * directly by HW.
     */
    if (is_hwsupport) {
        return _tscbh_iblk_write_lane(pa, hwlane, addr, data);
    }
     /*
     * PM8x50_GEN4 xlport_mode can be accessed only by one lane at a time.
     * If the lane mask is not supported directly by HW, e.g. 0x9, then
     * program one lane at a time.
     */
    for (lane = 0; lane < LANE_MAX; lane++) {
        if (LANE_IS_MEMBER(lane_map, lane)) {
            /* if pcs device, then nbeed to form aer lane */
            if (!devad) {
                if (TSCBH_LANE_IS_MPP1(lane)) {
                    mpp_sel = PHYMOD_TSCBH_IBLK_MPP_1;
                } else {
                    mpp_sel = PHYMOD_TSCBH_IBLK_MPP_0;
                }
                hwlane = (lane % 4) | (mpp_sel << PHYMOD_TSCBH_IBLK_MPP_SHIFT);
            } else {
                hwlane = lane;
            }
            ioerr = _tscbh_iblk_write_lane(pa, hwlane, addr, data);
            if (ioerr != 0) {
                return ioerr;
            }
        }
    }
    return ioerr;
}

int
phymod_tscbh_fe_gen2_iblk_write(const phymod_access_t *pa, uint32_t addr, uint32_t data)
{
    int ioerr = 0;
    uint32_t devad = (addr >> 16) & 0xf;
    uint32_t lane_map, hwlane = 0, is_hwsupport = 1;
    uint32_t mpp_sel = 0, lane = 0, count = 0;
    phymod_access_t pa_copy;

    PHYMOD_MEMCPY(&pa_copy, pa, sizeof(pa_copy));

    if (devad) {
        /* debug message for displaying current PMD BLOCK and lane_asmk,
           for any given time, only one BLOCK should be set */
        PHYMOD_BIT_COUNT((pa->devad & (PHYMOD_ACC_DEVAD_LLANE_BLOCK_0 |
                                       PHYMOD_ACC_DEVAD_LLANE_BLOCK_1 |
                                       PHYMOD_ACC_DEVAD_LLANE_BLOCK_2 |
                                       PHYMOD_ACC_DEVAD_LLANE_BLOCK_3)), count);
        if (count > 1) {
            PHYMOD_DEBUG_WARN(("Warning: fe_gen2_iblk_wr, more than one DEVAD_LLANE_BLOCK is set, DEVAD=%x PMD lane_mask=0x%x\n",
                pa->devad, pa->lane_mask));
        }
        /* convert from 2-lane PMD logical lane mask to 8-lane PCS logical lane mask */
        if(pa->devad & PHYMOD_ACC_DEVAD_LLANE_BLOCK_0) {
            pa_copy.lane_mask = pa_copy.lane_mask << PHYMOD_BH_BLOCK0_PCS_LLANE_INDEX;
        } else if (pa->devad & PHYMOD_ACC_DEVAD_LLANE_BLOCK_1) {
            pa_copy.lane_mask = pa_copy.lane_mask << PHYMOD_BH_BLOCK1_PCS_LLANE_INDEX;
        } else if (pa->devad & PHYMOD_ACC_DEVAD_LLANE_BLOCK_2) {
            pa_copy.lane_mask = pa_copy.lane_mask << PHYMOD_BH_BLOCK2_PCS_LLANE_INDEX;
        } else if (pa->devad & PHYMOD_ACC_DEVAD_LLANE_BLOCK_3) {
            pa_copy.lane_mask = pa_copy.lane_mask << PHYMOD_BH_BLOCK3_PCS_LLANE_INDEX;
        }
        /* clear BLOCK flags */
        pa_copy.devad &= (~PHYMOD_ACC_DEVAD_LLANE_BLOCK_0);
        pa_copy.devad &= (~PHYMOD_ACC_DEVAD_LLANE_BLOCK_1);
        pa_copy.devad &= (~PHYMOD_ACC_DEVAD_LLANE_BLOCK_2);
        pa_copy.devad &= (~PHYMOD_ACC_DEVAD_LLANE_BLOCK_3);
    }

    if (addr & PHYMOD_REG_ACC_AER_IBLK_FORCE_LANE) {
        /* Forcing lane overrides default behavior */
        hwlane = (addr >> PHYMOD_REG_ACCESS_FLAGS_SHIFT) & 0x7;
        return _tscbh_iblk_write_lane(&pa_copy, hwlane, addr, data);
    }
    lane_map = PHYMOD_ACC_LANE_MASK(&pa_copy) & 0xffff;

    /* need to use different lane for pcs or PMD device */
    if (devad) {
    /* for PMD device */
        switch (lane_map) {
            case 0x0:
                hwlane = 0x0;
                break;
            case 0x1:
                hwlane = 0x0;
                break;
            case 0x2:
                hwlane = 0x1;
                break;
            case 0x4:
                hwlane = 0x2;
                break;
            case 0x8:
                hwlane = 0x3;
                break;
            case 0x10:
                hwlane = 0x4;
                break;
            case 0x20:
                hwlane = 0x5;
                break;
            case 0x40:
                hwlane = 0x6;
                break;
            case 0x80:
                hwlane = 0x7;
                break;
            case 0xf:
                hwlane = PHYMOD_BH_IBLK_MCAST0123;
                break;
            case 0xf0:
                hwlane = PHYMOD_BH_IBLK_MCAST4567;
                break;
            case 0x3:
                hwlane = PHYMOD_BH_IBLK_MCAST01;
                break;
            case 0xc:
                hwlane = PHYMOD_BH_IBLK_MCAST23;
                break;
            case 0x30:
                hwlane = PHYMOD_BH_IBLK_MCAST45;
                break;
            case 0xc0:
                hwlane = PHYMOD_BH_IBLK_MCAST67;
                break;
            case 0xff:
                hwlane = PHYMOD_BH_IBLK_BCAST;
                break;
            default:
                is_hwsupport = 0;
                hwlane = 0x0;
        }
    } else {
        /* pcs device */
        switch (lane_map) {
            case 0x0:
                hwlane = 0x100;
                break;
            case 0x1:
                hwlane = 0x100;
                break;
            case 0x2:
                hwlane = 0x101;
                break;
            case 0x4:
                hwlane = 0x102;
                break;
            case 0x8:
                hwlane = 0x103;
                break;
            case 0x10:
                hwlane = 0x200;
                break;
            case 0x20:
                hwlane = 0x201;
                break;
            case 0x40:
                hwlane = 0x202;
                break;
            case 0x80:
                hwlane = 0x203;
                break;
            case 0xf:
                hwlane = PHYMOD_TSCBH_IBLK_MCAST0123;
                break;
            case 0xff:
                hwlane = PHYMOD_TSCBH_IBLK_BCAST;
                break;
            case 0x3:
                hwlane = PHYMOD_TSCBH_IBLK_MCAST01;
                break;
            case 0xc:
                hwlane = PHYMOD_TSCBH_IBLK_MCAST23;
                break;
            case 0x30:
                hwlane = PHYMOD_TSCBH_IBLK_MCAST45;
                break;
            case 0xc0:
                hwlane = PHYMOD_TSCBH_IBLK_MCAST67;
                break;
            case 0x5:
                hwlane = PHYMOD_TSCBH_IBLK_MCAST02;
                break;
            case 0x50:
                hwlane = PHYMOD_TSCBH_IBLK_MCAST46;
                break;
            default:
                is_hwsupport = 0;
                hwlane = 0x0;
        }
     }
     /*
     * If the lane mask is supported by HW, i.e. a single lane or a
     * supported multicast combination (0x3, 0xC or 0xF), then program
     * directly by HW.
     */
    if (is_hwsupport) {
        return _tscbh_iblk_write_lane(&pa_copy, hwlane, addr, data);
    }
     /*
     * If the lane mask is not supported directly by HW, e.g. 0x9, then
     * program one lane at a time.
     */
    for (lane = 0; lane < LANE_MAX; lane++) {
        if (LANE_IS_MEMBER(lane_map, lane)) {
            /* if pcs device, then nbeed to form aer lane */
            if (!devad) {
                if (TSCBH_LANE_IS_MPP1(lane)) {
                    mpp_sel = PHYMOD_TSCBH_IBLK_MPP_1;
                } else {
                    mpp_sel = PHYMOD_TSCBH_IBLK_MPP_0;
                }
                hwlane = (lane % 4) | (mpp_sel << PHYMOD_TSCBH_IBLK_MPP_SHIFT);
            } else {
                hwlane = lane;
            }
            ioerr = _tscbh_iblk_write_lane(&pa_copy, hwlane, addr, data);
            if (ioerr != 0) {
                return ioerr;
            }
        }
    }
    return ioerr;
}

/* this function should be only be invoked to access 1 copy per MPP PCS register 
 * any PMD register access should be treated as error */
int
phymod_tsco1_iblk_write(const phymod_access_t *pa, uint32_t addr, uint32_t data)
{
    uint32_t devad = (addr >> 16) & 0xf;
    uint32_t lane_map, hwlane = 0, is_hwsupport = 1;

    if (addr & PHYMOD_REG_ACC_AER_IBLK_FORCE_LANE) {
        /* Forcing lane overrides default behavior */
        hwlane = (addr >> PHYMOD_REG_ACCESS_FLAGS_SHIFT) & 0x7;
        return _tscbh_iblk_write_lane(pa, hwlane, addr, data);
    }
    lane_map = PHYMOD_ACC_LANE_MASK(pa) & 0xffff;

    /* need to make sure this function is only for pcs device */
    if (devad) {
        /*  invalid PMD device read */
        PHYMOD_VDBG(DBG_ACC_WR,pa,("invalid PMD register access add=%x \n", addr));
        return -1;
    } else {
        /* pcs device */
        switch (lane_map) {
            case 0x0:
                hwlane = 0x100;
                break;
            case 0x1:
                hwlane = 0x100;
                break;
            case 0x2:
                hwlane = 0x100;
                break;
            case 0x4:
                hwlane = 0x200;
                break;
            case 0x8:
                hwlane = 0x200;
                break;
            case 0x10:
                hwlane = 0x100;
                break;
            case 0x20:
                hwlane = 0x100;
                break;
            case 0x40:
                hwlane = 0x200;
                break;
            case 0x80:
                hwlane = 0x200;
                break;
            case 0xf:
                hwlane = 0x100;
                break;
            case 0xf0:
                hwlane = 0x100;
                break;
            case 0xff:
                hwlane =  0x100;
                break;
            case 0x3:
                hwlane =  0x100;
                break;
            case 0xc:
                hwlane = 0x200;
                break;
            case 0x30:
                hwlane = 0x100;
                break;
            case 0xc0:
                hwlane = 0x200;
                break;
            default:
                is_hwsupport = 0;
                hwlane = 0x0;
        }
     }
     /*
     * If the lane mask is supported by HW, i.e. a single lane or a
     * supported multicast combination (0x3, 0xC or 0xF), then program
     * directly by HW.
     */
    if (is_hwsupport) {
        return _tscbh_iblk_write_lane(pa, hwlane, addr, data);
    } else {
        PHYMOD_VDBG(DBG_ACC_WR,pa,("invalid lane map=%x \n", lane_map));
        return -1;
    }
}

/* this function should be only be invoked to access 2 copy per MPP PCS register 
 * any PMD register access should be treated as error */
int
phymod_tsco2_iblk_write(const phymod_access_t *pa, uint32_t addr, uint32_t data)
{
    uint32_t devad = (addr >> 16) & 0xf;
    uint32_t lane_map, hwlane = 0, is_hwsupport = 1;

    if (addr & PHYMOD_REG_ACC_AER_IBLK_FORCE_LANE) {
        /* Forcing lane overrides default behavior */
        hwlane = (addr >> PHYMOD_REG_ACCESS_FLAGS_SHIFT) & 0x7;
        return _tscbh_iblk_write_lane(pa, hwlane, addr, data);
    }
    lane_map = PHYMOD_ACC_LANE_MASK(pa) & 0xffff;

    /* need to make sure this function is only for pcs device */
    if (devad) {
        /*  invalid PMD device read */
        PHYMOD_VDBG(DBG_ACC_WR,pa,("invalid PMD register access add=%x \n", addr));
        return -1;
    } else {
        /* pcs device */
        switch (lane_map) {
            case 0x0:
                hwlane = 0x100;
                break;
            case 0x1:
                hwlane = 0x100;
                break;
            case 0x2:
                hwlane = 0x101;
                break;
            case 0x4:
                hwlane = 0x200;
                break;
            case 0x8:
                hwlane = 0x201;
                break;
            case 0x10:
                hwlane = 0x100;
                break;
            case 0x20:
                hwlane = 0x101;
                break;
            case 0x40:
                hwlane = 0x200;
                break;
            case 0x80:
                hwlane = 0x201;
                break;
            case 0xf:
                hwlane =  0x100;
                break;
            case 0xf0:
                hwlane = 0x100;
                break;
            case 0xff:
                hwlane =  0x100;
                break;
            case 0x3:
                hwlane =  0x100;
                break;
            case 0xc:
                hwlane = 0x200;
                break;
            case 0x30:
                hwlane = 0x100;
                break;
            case 0xc0:
                hwlane = 0x200;
                break;
            default:
                is_hwsupport = 0;
                hwlane = 0x0;
        }
     }
     /*
     * If the lane mask is supported by HW, i.e. a single lane or a
     * supported multicast combination (0x3, 0xC or 0xF), then program
     * directly by HW.
     */
    if (is_hwsupport) {
        return _tscbh_iblk_write_lane(pa, hwlane, addr, data);
    } else {
        PHYMOD_VDBG(DBG_ACC_WR,pa,("invalid lane map=%x \n", lane_map));
        return -1;
    }
}

/* this function should be only be invoked to access 4 copy per MPP PCS register 
 * any PMD register access should be treated as error */
int
phymod_tsco4_iblk_write(const phymod_access_t *pa, uint32_t addr, uint32_t data)
{
    uint32_t devad = (addr >> 16) & 0xf;
    uint32_t lane_map, hwlane = 0, is_hwsupport = 1;
    uint8_t is_8_lane_port = 0;

    if (addr & PHYMOD_REG_ACC_AER_IBLK_FORCE_LANE) {
        /* Forcing lane overrides default behavior */
        hwlane = (addr >> PHYMOD_REG_ACCESS_FLAGS_SHIFT) & 0x7;
        return _tscbh_iblk_write_lane(pa, hwlane, addr, data);
    }
    lane_map = PHYMOD_ACC_LANE_MASK(pa) & 0xffff;
    is_8_lane_port = PHYMOD_ACC_F_8_LANE_PORT_GET(pa);
    /* Extract absolute lane_map. */
    lane_map &= 0xff;

    /* need to make sure this function is only for pcs device */
    if (devad) {
        /*  invalid PMD device read */
        PHYMOD_VDBG(DBG_ACC_WR,pa,("invalid PMD register access add=%x \n", addr));
        return -1;
    } else {
        /* pcs device */
        switch (lane_map) {
            case 0x0:
                hwlane = 0x100;
                break;
            case 0x1:
                hwlane = 0x100;
                break;
            case 0x2:
                hwlane = 0x101;
                break;
            case 0x4:
                hwlane = 0x102;
                break;
            case 0x8:
                hwlane = 0x103;
                break;
            case 0x10:
                /* need check if 8 lane port */
                if (is_8_lane_port) {
                    hwlane = 0x200;
                } else {
                    hwlane = 0x100;
                }
                break;
            case 0x20:
                if (is_8_lane_port) {
                    hwlane = 0x201;
                } else {
                    hwlane = 0x101;
                }
                break;
            case 0x40:
                if (is_8_lane_port) {
                    hwlane = 0x202;
                } else {
                    hwlane = 0x102;
                }
                break;
            case 0x80:
                if (is_8_lane_port) {
                    hwlane = 0x203;
                } else {
                    hwlane = 0x103;
                }
                break;
            case 0xf:
                hwlane = PHYMOD_TSCBH_IBLK_MCAST0123;
                break;
            case 0xf0:
                hwlane = PHYMOD_TSCBH_IBLK_MCAST0123;
                break;
            case 0xff:
                hwlane = PHYMOD_TSCBH_IBLK_BCAST;
                break;
            case 0x3:
                hwlane = PHYMOD_TSCBH_IBLK_MCAST01;
                break;
            case 0xc:
                hwlane = PHYMOD_TSCBH_IBLK_MCAST23;
                break;
            case 0x30:
                hwlane = PHYMOD_TSCBH_IBLK_MCAST01;
                break;
            case 0xc0:
                hwlane = PHYMOD_TSCBH_IBLK_MCAST23;
                break;
            default:
                is_hwsupport = 0;
                hwlane = 0x0;
        }
     }
     /*
     * If the lane mask is supported by HW, i.e. a single lane or a
     * supported multicast combination (0x3, 0xC or 0xF), then program
     * directly by HW.
     */
    if (is_hwsupport) {
        return _tscbh_iblk_write_lane(pa, hwlane, addr, data);
    } else {
        PHYMOD_VDBG(DBG_ACC_WR,pa,("invalid lane map=%x \n", lane_map));
        return -1;
    }
}

int
phymod_tscj_iblk_write(const phymod_access_t *pa, uint32_t addr, uint32_t data)
{
    int ioerr = 0;
    uint32_t devad = (addr >> 16) & 0x1;
    uint32_t add;
    uint32_t is_write_disabled;

    /* need to use different lane for pcs or PMD device */
    if (!devad) {
        /*  invalid PCS device write */
        PHYMOD_VDBG(DBG_ACC_RD,pa,("invalid PCS register access add=%x \n", addr));
        return -1;
    }

    add = addr ;
    /* Work around for ARM compiler error [-Werror=unused-but-set-variable] */
    if ( add == 0 ) {
        add = addr;
    }

    if (pa == NULL) {
        PHYMOD_VDBG(DBG_ACC_WR,pa,("iblk_wr add=%x pa=null\n", addr));
        return -1;
    }

    if (PHYMOD_IS_WRITE_DISABLED(pa, &is_write_disabled) ==  0) {
        if (is_write_disabled) {
            return ioerr;
        }
    }

    /* Clear devad in the address */
    addr &= ~(1 << 16);
    ioerr += PHYMOD_BUS_WRITE(pa, (addr | TSCJ_REG_PMD_DEVICE), data);
    PHYMOD_VDBG(DBG_ACC_WR,pa,("iblk_wr sbus serdes_addr=0x%x adr=0x%x rtn=%0d d=0x%x\n",
                pa->addr, addr, ioerr, data));
    return ioerr;
}

/*
 * The below read function is for reading the registers that are 32-bit wide.
 * The data is populated with the 32-bit value read from the hardware.
 */
int
phymod_tsc_iblk_read32(const phymod_access_t *pa, uint32_t addr, uint32_t *data)
{
    int lane, ioerr = 0;
    uint32_t devad = (addr >> 16) & 0xf;
    uint32_t lane_map;
    uint32_t aer, add;
    phymod_bus_t* bus;
    uint8_t pll_index = 0;
    uint32_t addr_copy = addr;

    add = addr ;

    /* Work around for ARM compiler error [-Werror=unused-but-set-variable] */
    if ( add == 0 ) {
        add = addr;
    }

    if (pa == NULL) {
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd add=%x pa=null\n", add));
        return -1;
    }

    bus = PHYMOD_ACC_BUS(pa);
    pll_index = PHYMOD_ACC_PLLIDX(pa) & 0x3;

    /* Do not attempt to read write-only registers */
    if (addr & PHYMOD_REG_ACC_TSC_IBLK_WR_ONLY) {
        *data = 0;
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd add=%x WO=1\n", add));
        return 0;
    }

    /* Determine which lane to read from */
    lane = 0;
    if (addr & PHYMOD_REG_ACC_AER_IBLK_FORCE_LANE) {
        /* Forcing lane overrides default behavior */
        lane = (addr >> PHYMOD_REG_ACCESS_FLAGS_SHIFT) & 0x7;
    } else {
        /* Use first lane in lane map by default */
        lane_map = PHYMOD_ACC_LANE_MASK(pa);
        if (lane_map & 0x1) {
            lane = 0;
        } else if (lane_map & 0x2) {
            lane = 1;
        } else if (lane_map & 0x4) {
            lane = 2;
        } else if (lane_map & 0x8) {
            lane = 3;
        } else if (lane_map & 0xfff0) {
            lane = -1;
            while (lane_map) {
                lane++;
                lane_map >>= 1;
            }
        }
    }

    /* Use default DEVAD if none specified */
    if(((pa->devad & PHYMOD_ACC_DEVAD_0_OVERRIDE_MASK) != 0) && (devad == 0)) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    /* Force DEVAD if want special address */
    } else if(pa->devad & PHYMOD_ACC_DEVAD_FORCE_MASK) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    }

    /* Encode address extension */
    aer = lane | (devad << 11) | (pll_index << 8);
    /* Handle TSCD PMD ANCIL register address encoding. */
    if (devad) {
        PHYMOD_TSCD_AER_ANCIL_INFO_SET(aer, addr_copy);
    }

    /* Mask raw register value */
    addr &= 0xffff;

    /* If bus driver supports lane control, then we are done */
    if (PHYMOD_BUS_CAP_LANE_CTRL_GET(bus)) {
        ioerr += PHYMOD_BUS_READ(pa, addr | (aer << 16), data);
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd sbus add=%x aer=%x adr=%x lm=%0x rtn=%0d d=%x\n",
                                add, aer, addr, pa->lane_mask, ioerr, *data));
        return ioerr;
    }

    return ioerr;
}

/*
 * The below write function is for writing to registers that are 32-bit wide.
 * The data holds the value and does not have a mask.
 */
int
phymod_tsc_iblk_write32(const phymod_access_t *pa, uint32_t addr, uint32_t data)
{
    int ioerr = 0;
    uint32_t lane_map, hwlane, is_hwsupport = 1;

    hwlane = 0;
    if (addr & PHYMOD_REG_ACC_AER_IBLK_FORCE_LANE) {
        /* Forcing lane overrides default behavior */
        hwlane = (addr >> PHYMOD_REG_ACCESS_FLAGS_SHIFT) & 0x7;
        return _tsc_iblk_write_lane(pa, hwlane, addr, data);
    }

    lane_map = PHYMOD_ACC_LANE_MASK(pa) & 0xffff;
    switch (lane_map) {
        case 0x1:
            hwlane = 0x0;
            break;
        case 0x2:
            hwlane = 0x1;
            break;
        case 0x4:
            hwlane = 0x2;
            break;
        case 0x8:
            hwlane = 0x3;
            break;
        case 0xf:
            hwlane = PHYMOD_TSC_IBLK_BCAST;
            break;
        case 0x3:
            hwlane = PHYMOD_TSC_IBLK_MCAST01;
            break;
        case 0xc:
            hwlane = PHYMOD_TSC_IBLK_MCAST23;
            break;
        default:
            is_hwsupport = 0;
            hwlane = 0x0;
    }

    /* for physim mode, registers could be written by one lane at a time. */
    if (PHYMOD_ACC_F_PHYSIM_GET(pa)) {
        is_hwsupport = 0;
    }

     /*
     * If the lane mask is supported by HW, i.e. a single lane or a
     * supported multicast combination (0x3, 0xC or 0xF), then program
     * directly by HW.
     */
    if (is_hwsupport) {
        return _tsc_iblk_write_lane(pa, hwlane, addr, data);
    }
     /*
     * If the lane mask is not supported directly by HW, e.g. 0x9, then
     * program one lane at a time.
     */
    for (hwlane = 0; hwlane < LANE_MAX; hwlane++) {
        if (LANE_IS_MEMBER(lane_map, hwlane)) {
            ioerr = _tsc_iblk_write_lane(pa, hwlane, addr, data);
            if (ioerr != 0) {
                return ioerr;
            }
        }
    }
    return ioerr;
}

/*
 * This read function is used to access 32-bit wide registers.
 * The data is populated with the 32-bit value read from the hardware.
 */
int
phymod_tsc_t5_iblk_read32(const phymod_access_t *pa, uint32_t addr, uint32_t *data)
{
    int ioerr = 0;
    uint32_t devad = (addr >> 16) & 0xf;
    uint32_t lane_map, lane;
    uint32_t aer, add;
    phymod_bus_t* bus;
    uint8_t pll_index = 0;

    add = addr;

    /* Work around for ARM compiler error [-Werror=unused-but-set-variable] */
    if (add == 0 ) {
        add = addr;
    }

    if (pa == NULL) {
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd add=%x pa=null\n", add));
        return -1;
    }

    bus = PHYMOD_ACC_BUS(pa);
    pll_index = PHYMOD_ACC_PLLIDX(pa) & 0x3;

    /* Do not attempt to read write-only registers */
    if (addr & PHYMOD_REG_ACC_TSC_IBLK_WR_ONLY) {
        *data = 0;
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd add=%x WO=1\n", add));
        return 0;
    }

    /* Determine which lane to read from */
    lane = 0;
    if (addr & PHYMOD_REG_ACC_AER_IBLK_FORCE_LANE) {
        /* Forcing lane overrides default behavior */
        lane = (addr >> PHYMOD_REG_ACCESS_FLAGS_SHIFT) & 0x7;
    } else {
        /* Use first lane in lane map by default */
        lane_map = PHYMOD_ACC_LANE_MASK(pa);
        if (lane_map & 0x1) {
            lane = 0;
        } else if (lane_map & 0x2) {
            lane = 1;
        } else if (lane_map & 0x4) {
            lane = 2;
        } else if (lane_map & 0x8) {
            lane = 3;
        } else if (lane_map & 0x10) {
            lane = 4;
        } else if (lane_map & 0x20) {
            lane = 5;
        } else if (lane_map & 0x40) {
            lane = 6;
        } else if (lane_map & 0x80) {
            lane = 7;
        }
    }

    /* Use default DEVAD if none specified */
    if(((pa->devad & PHYMOD_ACC_DEVAD_0_OVERRIDE_MASK) != 0) && (devad == 0)) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    /* Force DEVAD if want special address */
    } else if(pa->devad & PHYMOD_ACC_DEVAD_FORCE_MASK) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    }

    /* Encode address extension */
    aer = lane | (devad << 11) | (pll_index << 8);

    /* Mask raw register value */
    addr &= 0xffff;

    /* If bus driver supports lane control, then we are done */
    if (PHYMOD_BUS_CAP_LANE_CTRL_GET(bus)) {
        ioerr += PHYMOD_BUS_READ(pa, addr | (aer << 16), data);
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd sbus add=%x aer=%x adr=%x lm=%0x rtn=%0d d=%x\n",
                                add, aer, addr, pa->lane_mask, ioerr, *data));
        return ioerr;
    }

    return ioerr;
}

/*
 * This write function is used for writing data to 32-bit wide registers.
 * tsc_addr[27] == trigger PMD register access
 * tsc_addr[23:16] == 0xFF (broadcast mode)
 * tsc_addr[23:16] == 0..7 (PMD lane access)
 */
int
phymod_tsc_t5_iblk_write32(const phymod_access_t *pa, uint32_t addr, uint32_t data)
{
    int ioerr = 0;
    uint32_t lane_map, hwlane, is_hwsupport = 1, lane = 0;

    hwlane = 0;
    if (addr & PHYMOD_REG_ACC_AER_IBLK_FORCE_LANE) {
        /* Forcing lane overrides default behavior */
        hwlane = (addr >> PHYMOD_REG_ACCESS_FLAGS_SHIFT) & 0x7;
        return _tsc_iblk_write_lane(pa, hwlane, addr, data);
    }
    lane_map = PHYMOD_ACC_LANE_MASK(pa) & 0xffff;
    switch (lane_map) {
        case 0x1:
            hwlane = 0x0;
            break;
        case 0x2:
            hwlane = 0x1;
            break;
        case 0x4:
            hwlane = 0x2;
            break;
        case 0x8:
            hwlane = 0x3;
            break;
        case 0x10:
            hwlane = 0x4;
            break;
        case 0x20:
             hwlane = 0x5;
             break;
        case 0x40:
             hwlane = 0x6;
             break;
        case 0x80:
             hwlane = 0x7;
             break;
        case 0xff:
             hwlane = PHYMOD_BH_IBLK_BCAST;
             break;
        default:
            is_hwsupport = 0;
            hwlane = 0x0;
    }

    /* for physim mode, registers could be written by one lane at a time. */
    if (PHYMOD_ACC_F_PHYSIM_GET(pa)) {
        is_hwsupport = 0;
    }

    /*
     * T5 only supports unicast (single lane) and broadcast.
     * when lane map is supported, then encode address extension
     * and program HW.
     */
    if (is_hwsupport) {
        return _tscbh_iblk_write_lane(pa, hwlane, addr, data);
    }

    /*
     * T5 doesn't support multicast.
     * If the lane_map is not listed above, then program one lane at a time.
     */
    for (lane = 0; lane < LANE_MAX; lane++) {
        if (LANE_IS_MEMBER(lane_map, lane)) {
             hwlane = lane;
             ioerr = _tscbh_iblk_write_lane(pa, hwlane, addr, data);
        }
        if (ioerr) {
            return ioerr;
        }
    }

    return ioerr;
}

/*
 * This read function is used to access 32-bit wide registers.
 * The data is populated with the 32-bit value read from the hardware.
 */
int
phymod_tsc_t3_iblk_read32(const phymod_access_t *pa, uint32_t addr, uint32_t *data)
{
    int ioerr = 0;
    uint32_t devad = (addr >> 16) & 0xf;
    uint32_t lane_map, lane = 0;
    uint32_t aer, add;
    phymod_bus_t* bus;
    uint8_t pll_index = 0;

    add = addr;

    /* Work around for ARM compiler error [-Werror=unused-but-set-variable] */
    if (add == 0 ) {
        add = addr;
    }

    if (pa == NULL) {
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd add=%x pa=null\n", add));
        return -1;
    }

    bus = PHYMOD_ACC_BUS(pa);
    pll_index = PHYMOD_ACC_PLLIDX(pa) & 0x3;

    /* Do not attempt to read write-only registers */
    if (addr & PHYMOD_REG_ACC_TSC_IBLK_WR_ONLY) {
        *data = 0;
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd add=%x WO=1\n", add));
        return 0;
    }

    /* Determine which lane to read from */
    lane = 0;
    if (addr & PHYMOD_REG_ACC_AER_IBLK_FORCE_LANE) {
        /* Forcing lane overrides default behavior */
        lane = (addr >> PHYMOD_REG_ACCESS_FLAGS_SHIFT) & 0x7;
    } else {
        /* Use first lane in lane map by default */
        lane_map = PHYMOD_ACC_LANE_MASK(pa);
        if (lane_map & 0x1) {
            lane = 0;
        } else if (lane_map & 0x2) {
            lane = 1;
        } else if (lane_map & 0x4) {
            lane = 2;
        } else if (lane_map & 0x8) {
            lane = 3;
        }
    }

    /* Use default DEVAD if none specified */
    if(((pa->devad & PHYMOD_ACC_DEVAD_0_OVERRIDE_MASK) != 0) && (devad == 0)) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    /* Force DEVAD if want special address */
    } else if(pa->devad & PHYMOD_ACC_DEVAD_FORCE_MASK) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    }

    /* Encode address extension */
    aer = lane | (devad << 11) | (pll_index << 8);

    /* Mask raw register value */
    addr &= 0xffff;

    /* If bus driver supports lane control, then we are done */
    if (PHYMOD_BUS_CAP_LANE_CTRL_GET(bus)) {
        ioerr += PHYMOD_BUS_READ(pa, addr | (aer << 16), data);
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd sbus add=%x aer=%x adr=%x lm=%0x rtn=%0d d=%x\n",
                                add, aer, addr, pa->lane_mask, ioerr, *data));
        return ioerr;
    }

    return ioerr;
}

/*
 * This write function is used for writing data to 32-bit wide registers.
 * tsc_addr[27] == 1 trigger PMD register access
 * tsc_addr[23:16] == 0xFF (broadcast mode)
 * tsc_addr[23:16] == 0..3 (PMD lane access)
 */
int
phymod_tsc_t3_iblk_write32(const phymod_access_t *pa, uint32_t addr, uint32_t data)
{
    int ioerr = 0;
    uint32_t lane_map, hwlane, is_hwsupport = 1, lane = 0;

    hwlane = 0;
    if (addr & PHYMOD_REG_ACC_AER_IBLK_FORCE_LANE) {
        /* Forcing lane overrides default behavior */
        hwlane = (addr >> PHYMOD_REG_ACCESS_FLAGS_SHIFT) & 0x7;
        return _tsc_iblk_write_lane(pa, hwlane, addr, data);
    }
    lane_map = PHYMOD_ACC_LANE_MASK(pa) & 0xffff;
    switch (lane_map) {
        case 0x1:
            hwlane = 0x0;
            break;
        case 0x2:
            hwlane = 0x1;
            break;
        case 0x4:
            hwlane = 0x2;
            break;
        case 0x8:
            hwlane = 0x3;
            break;
        case 0xf:
            hwlane = PHYMOD_BH_IBLK_BCAST;
            break;
        default:
            is_hwsupport = 0;
            hwlane = 0x0;
    }

    /* for physim mode, registers could be written by one lane at a time. */
    if (PHYMOD_ACC_F_PHYSIM_GET(pa)) {
        is_hwsupport = 0;
    }

    /*
     * T3 only supports unicast (single lane) and broadcast.
     * when lane_map is supported, then encode address extension
     * and program HW.
     */
    if (is_hwsupport) {
        return _tscbh_iblk_write_lane(pa, hwlane, addr, data);
    }

    /*
     * T3 doesn't support multicast.
     * If the lane_map is not listed above, then program one lane at a time
     */
    for (lane = 0; lane < LANE_MAX; lane++) {
        if (LANE_IS_MEMBER(lane_map, lane)) {
             hwlane = lane;
             ioerr = _tscbh_iblk_write_lane(pa, hwlane, addr, data);
        }
        if (ioerr) {
            return ioerr;
        }
    }

    return ioerr;
}


int
phymod_uscf_iblk_read(const phymod_access_t *pa, uint32_t addr, uint32_t *data)
{
    int ioerr = 0;
    uint32_t devad = (addr >> 16) & 0xf;
    uint32_t blkaddr, regaddr;
    uint32_t lane_map, lane;
    uint32_t aer, add;
    phymod_bus_t* bus;
    uint8_t pll_index = 0;

    add = addr ;

    /* Work around for ARM compiler error [-Werror=unused-but-set-variable] */
    if ( add == 0 ) {
        add = addr;
    }

    if (pa == NULL) {
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd add=%x pa=null\n", add));
        return -1;
    }

    bus = PHYMOD_ACC_BUS(pa);
    pll_index = PHYMOD_ACC_PLLIDX(pa) & 0x3;

    /* Do not attempt to read write-only registers */
    if (addr & PHYMOD_REG_ACC_TSC_IBLK_WR_ONLY) {
        *data = 0;
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd add=%x WO=1\n", add));
        return 0;
    }

    /* Determine which lane to read from */
    lane = 0;
    if (addr & PHYMOD_REG_ACC_AER_IBLK_FORCE_LANE) {
        /* Forcing lane overrides default behavior */
        lane = (addr >> PHYMOD_REG_ACCESS_FLAGS_SHIFT) & 0x7;
    } else {
        /* Use first lane in lane map by default */
        lane_map = PHYMOD_ACC_LANE_MASK(pa);
        /* need to use different lane for pcs or PMD device */
        switch (lane_map) {
            case 0x1:
            case 0x2:
            case 0x4:
            case 0x8:
                lane = 0x0;
                break;
            case 0x10:
            case 0x20:
            case 0x40:
            case 0x80:
                lane = 0x1;
                break;
            case 0x100:
            case 0x200:
            case 0x400:
            case 0x800:
                lane = 0x2;
                break;
            case 0x1000:
            case 0x2000:
            case 0x4000:
            case 0x8000:
                lane = 0x3;
                break;
            default:
                lane = 0x0;
                break;
        }

        /* PCS HW lane always use 0 */
        if (devad == 0 && !PHYMOD_ACC_F_PHYSIM_GET(pa)) {
            PHYMOD_VDBG(DBG_ACC_RD,pa,("PCS HW lane always use 0\n"));
            lane = 0;
        }
    }

    /* Use default DEVAD if none specified */
    if(((pa->devad & PHYMOD_ACC_DEVAD_0_OVERRIDE_MASK) != 0) && (devad == 0)) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    /* Force DEVAD if want special address */
    } else if(pa->devad & PHYMOD_ACC_DEVAD_FORCE_MASK) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    }

    /* Encode address extension */
    aer = lane | (devad << 11) | (pll_index << 8);

    /* Mask raw register value */
    addr &= 0xffff;

    /* If bus driver supports lane control, then we are done */
    if (PHYMOD_BUS_CAP_LANE_CTRL_GET(bus)) {
        ioerr += PHYMOD_BUS_READ(pa, addr | (aer << 16), data);
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd sbus add=%x aer=%x adr=%x lm=%0x rtn=%0d d=%x\n",
                                add, aer, addr, pa->lane_mask, ioerr, *data));
        return ioerr;
    }

    /* Use clause 45 access if supported */
    if (PHYMOD_ACC_F_CLAUSE45_GET(pa)) {
        devad |= FORCE_CL45;
        ioerr += PHYMOD_BUS_WRITE(pa, 0xffde | (devad << 16), aer);
        ioerr += PHYMOD_BUS_READ(pa, addr | (devad << 16), data);
        PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd cl45 add=%x dev=%x aer=%x adr=%x lm=%0x rtn=%0d d=%x\n",
                                add, devad, aer, addr, pa->lane_mask, ioerr, *data));
        return ioerr;
    }

    /* Write address extension register */
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1f, 0xffd0);
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1e, aer);

    /* Select block */
    blkaddr = addr & 0xfff0;
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1f, blkaddr);

    /* Read register value */
    regaddr = addr & 0xf;
    if (addr & 0x8000) {
        regaddr |= 0x10;
    }
    ioerr += PHYMOD_BUS_READ(pa, regaddr, data);
    PHYMOD_VDBG(DBG_ACC_RD,pa,("iblk_rd cl22 add=%x aer=%x blk=%x adr=%x reg=%x lm=%0d rtn=%0d d=%x\n",
                            add, aer, blkaddr, addr, regaddr, pa->lane_mask, ioerr, *data));
    return ioerr;
}

static int
_uscf_iblk_write_lane(
    const phymod_access_t *pa,
    uint32_t lane,
    uint32_t addr,
    uint32_t data)
{
    int ioerr = 0;
    uint32_t devad = (addr >> 16) & 0xf;
    uint32_t blkaddr, regaddr;
    uint32_t aer, add;
    uint32_t wr_mask, rdata;
    phymod_bus_t* bus;
    uint32_t is_write_disabled;
    uint8_t pll_index = 0;

    add = addr ;
    /* Work around for ARM compiler error [-Werror=unused-but-set-variable] */
    if ( add == 0 ) {
        add = addr;
    }

    if (pa == NULL) {
        PHYMOD_VDBG(DBG_ACC_WR,pa,("iblk_wr add=%x pa=null\n", addr));
        return -1;
    }

    bus = PHYMOD_ACC_BUS(pa);
    pll_index = PHYMOD_ACC_PLLIDX(pa) & 0x3;

    if (PHYMOD_IS_WRITE_DISABLED(pa, &is_write_disabled) ==  0) {
        if (is_write_disabled) {
            return ioerr;
        }
    }

    /* Use default DEVAD if none specified */
    if(((pa->devad & PHYMOD_ACC_DEVAD_0_OVERRIDE_MASK) != 0) && (devad == 0)) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    /* Force DEVAD if want special address */
    } else if(pa->devad & PHYMOD_ACC_DEVAD_FORCE_MASK) {
        devad = (pa->devad & PHYMOD_ACC_DEVAD_MASK);
    }

    /* Check if write mask is specified */
    wr_mask = (data >> 16);
    if (wr_mask) {
        /* Read register if bus driver does not support write mask */
        if (PHYMOD_BUS_CAP_WR_MODIFY_GET(bus) == 0) {
            ioerr += phymod_uscf_iblk_read(pa, addr, &rdata);
            data = (rdata & ~wr_mask) | (data & wr_mask);
            data &= 0xffff;
        }
    }

    /* Encode address extension */
    aer = lane | (devad << 11) | (pll_index << 8);

    /* Mask raw register value */
    addr &= 0xffff;

    /* If bus driver supports lane control, then we are done */
    if (PHYMOD_BUS_CAP_LANE_CTRL_GET(bus)) {
        ioerr += PHYMOD_BUS_WRITE(pa, addr | (aer << 16), data);
        PHYMOD_VDBG(DBG_ACC_WR,pa,("iblk_wr sbus add=0x%x aer=0x%x adr=0x%x lm=0x%x rtn=%0d d=0x%x\n",
                                pa->addr, aer, addr, pa->lane_mask, ioerr, data));
        return ioerr;
    }

    /* Use clause 45 access if supported */
    if (PHYMOD_ACC_F_CLAUSE45_GET(pa)) {
        addr &= 0xffff;
        devad |= FORCE_CL45;
        ioerr += PHYMOD_BUS_WRITE(pa, 0xffde | (devad << 16), aer);
        ioerr += PHYMOD_BUS_WRITE(pa, addr | (devad << 16), data);
        PHYMOD_VDBG(DBG_ACC_WR,pa,("iblk_wr cl45 add=%x dev=%x aer=%x adr=%x lm=%0x rtn=%0d d=%x\n",
                                add, devad, aer, addr, pa->lane_mask, ioerr, data));
        return ioerr;
    }

    /* Write address extension register */
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1f, 0xffd0);
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1e, aer);

    /* Select block */
    blkaddr = addr & 0xfff0;
    ioerr += PHYMOD_BUS_WRITE(pa, 0x1f, blkaddr);

    /* Write register value */
    regaddr = addr & 0xf;
    if (addr & 0x8000) {
        regaddr |= 0x10;
    }
    ioerr += PHYMOD_BUS_WRITE(pa, regaddr, data);
    PHYMOD_VDBG(DBG_ACC_WR,pa,("iblk_wr cl22 add=%x aer=%x blk=%x reg=%x adr=%x lm=%0x rtn=%0d d=%x\n",
                            addr, aer, blkaddr, regaddr, addr, pa->lane_mask, ioerr, data));
    return ioerr;
}

int
phymod_uscf_iblk_write(const phymod_access_t *pa, uint32_t addr, uint32_t data)
{
    int ioerr = 0;
    uint32_t devad = (addr >> 16) & 0xf;
    uint32_t lane_map, hwlane, is_hwsupport = 1;

    hwlane = 0;
    if (addr & PHYMOD_REG_ACC_AER_IBLK_FORCE_LANE) {
        /* Forcing lane overrides default behavior */
        hwlane = (addr >> PHYMOD_REG_ACCESS_FLAGS_SHIFT) & 0x7;
        return _uscf_iblk_write_lane(pa, hwlane, addr, data);
    }

    lane_map = PHYMOD_ACC_LANE_MASK(pa) & 0xffff;

    /* need to use different lane for pcs or PMD device */
    switch (lane_map) {
        case 0x1:
        case 0x2:
        case 0x4:
        case 0x8:
            hwlane = 0x0;
            break;
        case 0x10:
        case 0x20:
        case 0x40:
        case 0x80:
            hwlane = 0x1;
            break;
        case 0x100:
        case 0x200:
        case 0x400:
        case 0x800:
            hwlane = 0x2;
            break;
        case 0x1000:
        case 0x2000:
        case 0x4000:
        case 0x8000:
            hwlane = 0x3;
            break;
        default:
            is_hwsupport = 0;
            hwlane = 0x0;
            break;
    }

    /* PCS HW lane always use 0 */
    if (devad == 0 && !PHYMOD_ACC_F_PHYSIM_GET(pa)) {
        PHYMOD_VDBG(DBG_ACC_WR,pa,("PCS HW lane always use 0\n"));
        hwlane = 0;
    }

     /*
     * If the lane mask is supported by HW, i.e. a single lane or a
     * supported multicast combination (0x3, 0xC or 0xF), then program
     * directly by HW.
     */
    if (is_hwsupport) {
        return _uscf_iblk_write_lane(pa, hwlane, addr, data);
    }
     /*
     * If the lane mask is not supported directly by HW, e.g. 0x9, then
     * program one lane at a time.
     */
    for (hwlane = 0; hwlane < LANE_MAX; hwlane++) {
        if (LANE_IS_MEMBER(lane_map, hwlane)) {
            ioerr = _uscf_iblk_write_lane(pa, hwlane, addr, data);
            if (ioerr != 0) {
                return ioerr;
            }
        }
    }

    return ioerr;
}

