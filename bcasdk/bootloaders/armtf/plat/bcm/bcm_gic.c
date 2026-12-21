/*
<:copyright-BRCM:2012:DUAL/GPL:standard 

   Copyright (c) 2012 Broadcom 
   All Rights Reserved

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

#include <assert.h>
#include <bl_common.h>
#include <gicv2.h>
#include <interrupt_mgmt.h>
#include <platform.h>
#include <mmio.h>

extern bool plat_sdei_interrupt(unsigned int id);

bool sdei_interrupt(unsigned int id)
{
#if SDEI_SUPPORT
	if (plat_sdei_interrupt(id))
		return true;
#endif
	return false;

}

int plat_ic_is_ppi(unsigned int id)
{
	/* coverity[unsigned_compare] : MIN_SGI_ID can later be changed to a non-zero value */
	return (id >= MIN_SGI_ID) && (id < MIN_SPI_ID);
}

uint32_t plat_ic_get_pending_interrupt_id(void)
{
	return gicv2_get_pending_interrupt_id();
}

static int bcm_gic_clear_pending_g1_int(void)
{
	unsigned int intr_raw;
	unsigned int intr = PENDING_G1_INTID;
	int i = 0;
	int j = 0;
	while (intr == PENDING_G1_INTID) {
		/* get group1 int id */
		intr_raw = plat_ic_get_pending_interrupt_id();

		if (plat_ic_is_sgi(intr_raw)) {
			/* Write a '1' to the SGI clear pending register */
			mmio_write_8(GICD_BASE + GICD_CPENDSGIR + intr_raw, 0xFF);
			dsbishst();
			j++;
		} else {
			/* disable and clr group1 int */
			plat_ic_disable_interrupt(intr_raw);
			plat_ic_clear_interrupt_pending(intr_raw);
			i++;
		}

		/* get next pending interrupt */
		intr_raw = plat_ic_acknowledge_interrupt();
		intr = (intr_raw & INT_ID_MASK);
		if (i > 10 || j > 10)		
			break;
	}

	/* If we still have a pending G1 int, error out */
	if (intr == PENDING_G1_INTID) {
		intr_raw = plat_ic_get_pending_interrupt_id();
		ERROR("Unable to clear pending group1 interrupt id 0x%x! Tries %d,%d\n", intr_raw, i, j);
	}

	return intr;
}

unsigned int plat_ic_get_interrupt_id(unsigned int raw)
{
	unsigned int id = (raw & INT_ID_MASK);

	if (id == PENDING_G1_INTID) {
		id = bcm_gic_clear_pending_g1_int();
	}

	if (id == GIC_SPURIOUS_INTERRUPT)
		id = INTR_ID_UNAVAILABLE;

	return id;
}

uint32_t plat_ic_get_pending_interrupt_type(void)
{
  	unsigned int id = gicv2_get_pending_interrupt_id();

	/* Since we are using GICv2, secure interrupts that
	   are bind with SDEI should be intercepted at EL3(ATF)
	   else should be intercepted by OPTEE
	*/
	if (sdei_interrupt(id))
	  	return INTR_TYPE_EL3;
	else
		return INTR_TYPE_S_EL1;
}

uint32_t plat_ic_acknowledge_interrupt(void)
{
	return gicv2_acknowledge_interrupt();
}

uint32_t plat_ic_get_interrupt_type(uint32_t id)
{
	uint32_t group;

	group = gicv2_get_interrupt_group(id);

	/* Since we are using GICv2, assume secure interrupts
	   that are bind with SDEI are EL3 interrupts for
	   ATF to handle
	*/
	if (!group) {
		if (sdei_interrupt(id))
			return INTR_TYPE_EL3;
		else
		  	return INTR_TYPE_S_EL1;
	}
	else {
		return INTR_TYPE_NS;
	}

}

void plat_ic_end_of_interrupt(uint32_t id)
{
	gicv2_end_of_interrupt(id);
}

uint32_t plat_interrupt_type_to_line(uint32_t type,
				uint32_t security_state)
{
	assert(type == INTR_TYPE_S_EL1 ||
	       type == INTR_TYPE_EL3 ||
	       type == INTR_TYPE_NS);

	assert(sec_state_is_valid(security_state));

	/* Non-secure interrupts are signalled on the IRQ line always */
	if (type == INTR_TYPE_NS)
		return __builtin_ctz(SCR_IRQ_BIT);

	/*
	 * Secure interrupts are signalled using the IRQ line if the FIQ_EN
	 * bit is not set else they are signalled using the FIQ line.
	 */
	if (gicv2_is_fiq_enabled())
		return __builtin_ctz(SCR_FIQ_BIT);
	else
		return __builtin_ctz(SCR_IRQ_BIT);
}

