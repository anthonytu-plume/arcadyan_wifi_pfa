/*
 * Copyright (c) 2015-2016, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <arch.h>
#include <arch_helpers.h>
#include <assert.h>
#include <bl_common.h>
#include <debug.h>
#include <mmio.h>
#include <plat_arm.h>
#include <platform.h>
#include <gicv2.h>
#include <string.h>
#include <generic_delay_timer.h>
#include <delay_timer.h>
#include <drivers/arm/pl011.h>
#include <drivers/console.h>
#if defined PLATFORM_USING_SMC
#include <itc_rpc.h>
#include <ba_svc.h>
#endif
#if SDEI_SUPPORT
#include <bl31/ehf.h>
#include <platform_def.h>
#include <services/sdei.h>
#include <bl31/interrupt_mgmt.h>
#include <lib/mmio.h>
#include <drivers/arm/gicv2.h>
#endif
#include <libfdt.h>

#define BL31_END (uintptr_t)(&__BL31_END__)

#define MAP_BL31_TOTAL			MAP_REGION_FLAT(			\
						BL31_BASE,			\
						BL31_END - BL31_BASE,		\
						MT_MEMORY | MT_RW | MT_SECURE)

#define ARM_MAP_BL_RO			MAP_REGION_FLAT(			\
						BL_CODE_BASE,			\
						BL_CODE_END - BL_CODE_BASE,	\
						MT_CODE | MT_SECURE)

#define ARM_MAP_BL_COHERENT_RAM		MAP_REGION_FLAT(			\
						BL_COHERENT_RAM_BASE,		\
						BL_COHERENT_RAM_END		\
							- BL_COHERENT_RAM_BASE, \
						MT_DEVICE | MT_RW | MT_SECURE)

#if defined (PLATFORM_FLAVOR_68375) || defined(PLATFORM_FLAVOR_68565) || defined(PLATFORM_FLAVOR_68565B0) || defined(PLATFORM_FLAVOR_68850)
#define MAP_SOTP_EXCHANGE_AREA	  MAP_REGION_FLAT(			\
						SOTP_EXCHANGE_AREA_ADDR_START,			\
						PAGE_SIZE,		\
						MT_DEVICE | MT_RW | MT_SECURE)
#endif

extern void console_8250_register(uintptr_t baseaddr, console_t *console);
/*
 * Placeholder variables for copying the arguments that have been passed to
 * BL31 from BL2.
 */
static entry_point_info_t bl32_image_ep_info;
static entry_point_info_t bl33_image_ep_info;
static uintptr_t ns_entry_point;
static console_t console;
#if SDEI_SUPPORT
static uint32_t sdei_entry_start = 1;
static uint32_t sdei_entry_end = 1;
#endif
uint32_t psci_secondary_entry = 1;
uint32_t psci_cpu_resume = 1;

#define DEVICE_BASE  0x80000000
#define DEVICE_SIZE  0x00010000

const mmap_region_t plat_arm_mmap[] = {
  MAP_REGION_FLAT(DEVICE_BASE,  DEVICE_SIZE, MT_DEVICE | MT_RW | MT_SECURE),
  MAP_REGION_FLAT(GICD_BASE,    DEVICE_SIZE, MT_DEVICE | MT_RW | MT_SECURE),
  MAP_REGION_FLAT(UART0_BASE,   UART0_SIZE,  MT_DEVICE | MT_RW | MT_SECURE),
#if defined(BIUCFG_BASE)
  MAP_REGION_FLAT(BIUCFG_BASE,  BIUCFG_SIZE, MT_DEVICE | MT_RW | MT_SECURE),
#elif defined(BIUCTRL_BASE)
  MAP_REGION_FLAT(BIUCTRL_BASE, BIUCTRL_SIZE, MT_DEVICE | MT_RW | MT_SECURE),
#endif
  MAP_REGION_FLAT(BOOTLUT_BASE, BOOTLUT_SIZE, MT_DEVICE | MT_RW | MT_SECURE),
#if defined(WDTIMR0_BASE)
  MAP_REGION_FLAT(WDTIMR_BASE,  WDTIMR_SIZE,  MT_DEVICE | MT_RW | MT_SECURE),
#endif
#if defined (PMC_BASE)
  MAP_REGION_FLAT(PMC_BASE,     PMC_SIZE,    MT_DEVICE | MT_RW | MT_SECURE),
#endif
#if defined (SMC_BASE)
  MAP_REGION_FLAT(SMC_BASE,     SMC_SIZE,    MT_DEVICE | MT_RW | MT_SECURE),
#endif
#if defined (RNG_BASE) && (RNG_BASE != UART0_BASE)
  MAP_REGION_FLAT(RNG_BASE,     RNG_SIZE,    MT_DEVICE | MT_RW | MT_SECURE),
#endif
#if defined (TRNG_BASE)
  MAP_REGION_FLAT(TRNG_BASE,    TRNG_SIZE,    MT_DEVICE | MT_RW | MT_SECURE),
#endif
  {0}
};


/* Customized BRCM specific PSCI call handler */
#define CTMR_CTRL_STMR_WRITE 0x80000000
#define CTMR_CTRL_READ       0x40000000
#define STMR_EN_REG          0x81061030

const uint32_t valid_ctmr_addrs[] = {
    0x81061008,
    0x8106100C,
    0x81061030,
    0x81061080,
    0x81061084,
    0x81061088,
    0x8106108C,
    0x81061090,
    0x81061094,
    0x81061098,
    0x8106109C,
};

bool is_valid_ctmr_addr(uint32_t addr)
{
    int i;

    for (i = 0; i < ARRAY_SIZE(valid_ctmr_addrs); i++) {
        if (valid_ctmr_addrs[i] == addr)
            return true;
    }
    return false;
}



unsigned long psci_brcm_system_control (unsigned long x1, unsigned long x2, unsigned long x3, unsigned long x4)
{
	unsigned long ret = 0;

	switch((uint32_t)x1){
	case CTMR_CTRL_STMR_WRITE:
#if defined(PLATFORM_FLAVOR_68375) || defined(PLATFORM_FLAVOR_68565) || defined(PLATFORM_FLAVOR_68565B0)
	  ret = ba_svc_write_ctmr_reg(STMR_EN_REG, x2);
#elif defined (PLATFORM_FLAVOR_6765) || defined (PLATFORM_FLAVOR_4918) || defined (PLATFORM_FLAVOR_6775)
	  *(volatile uint32_t*)STMR_EN_REG = (uint32_t)x2;
#endif
	  break;
	case CTMR_CTRL_READ:
#if defined(PLATFORM_FLAVOR_68375) || defined(PLATFORM_FLAVOR_68565) || defined(PLATFORM_FLAVOR_68565B0)
	  ret = ba_svc_read_ctmr_reg(x2);
#elif defined (PLATFORM_FLAVOR_6765) || defined (PLATFORM_FLAVOR_4918) || defined (PLATFORM_FLAVOR_6775)
	  if (!is_valid_ctmr_addr(x2))
	  	return -1UL;

	  ret = *(volatile uint32_t*)x2;
#endif
	  break;

	default:
		return -1UL;
	}
	return ret;
}

/*******************************************************************************
 * Return a pointer to the 'entry_point_info' structure of the next image for the
 * security state specified. BL33 corresponds to the non-secure image type
 * while BL32 corresponds to the secure image type. A NULL pointer is returned
 * if the image does not exist.
 ******************************************************************************/
entry_point_info_t *bl31_plat_get_next_image_ep_info(uint32_t type)
{
	entry_point_info_t *next_image_info;

	assert(sec_state_is_valid(type));
	next_image_info = (type == NON_SECURE)
			? &bl33_image_ep_info : &bl32_image_ep_info;
	/*
	 * None of the images on the ARM development platforms can have 0x0
	 * as the entrypoint
	 */
	if (next_image_info->pc)
		return next_image_info;
	else
		return NULL;
}

/*******************************************************************************
 * Obtain ns entry point 
 ******************************************************************************/
uintptr_t plat_get_ns_image_entrypoint(void)
{
	return ns_entry_point;
}

/*******************************************************************************
 * Set ns-entry point
 ******************************************************************************/
void plat_set_ns_image_entrypoint(uintptr_t entry_point)
{
	ns_entry_point = entry_point;
}


struct atf_image_info {
	struct param_header h;
	uintptr_t image_base;   /* physical address of base of image */
	uint32_t image_size;    /* bytes read from image file */
};

struct atf_entry_point_info {
	struct param_header h;
	uintptr_t pc;
	uint32_t spsr;
	struct aapcs64_params args;
};

typedef struct bl31_params {
	param_header_t h;
	struct atf_image_info *bl31_image_info;
	struct atf_entry_point_info *bl32_ep_info;
	struct atf_image_info *bl32_image_info;
	struct atf_entry_point_info *bl33_ep_info;
	struct atf_image_info *bl33_image_info;
} bl31_params_t;

#if SDEI_SUPPORT
int get_sdei_entry_region(uintptr_t fdt_addr, uint32_t *sdei_start,
				  uint32_t *sdei_end)
{
	const void *fdt = (const void *)fdt_addr;
	const fdt32_t *prop;
	int offs;
	int len;
	uint32_t start;
	uint32_t end;

	if (fdt_addr == 0U) {
		ERROR("SDEI: no device tree address available\n");
		return -1;
	}

	if (fdt_check_header(fdt) != 0) {
		ERROR("SDEI: invalid device tree at 0x%lx\n",
		      (unsigned long)fdt_addr);
		return -1;
	}

	offs = fdt_node_offset_by_compatible(fdt, -1, "brcm,sdei-entry-region");
	if (offs < 0) {
		ERROR("SDEI: 'brcm,sdei-entry-region' node not found in device tree\n");
		return -1;
	}

	prop = fdt_getprop(fdt, offs, "sdei-entry-start", &len);
	if ((prop == NULL) || (len != (int)sizeof(*prop))) {
		ERROR("SDEI: missing/malformed 'sdei-entry-start' property\n");
		return -1;
	}
	start = fdt32_to_cpu(*prop);

	prop = fdt_getprop(fdt, offs, "sdei-entry-end", &len);
	if ((prop == NULL) || (len != (int)sizeof(*prop))) {
		ERROR("SDEI: missing/malformed 'sdei-entry-end' property\n");
		return -1;
	}
	end = fdt32_to_cpu(*prop);

	if (start > end) {
		ERROR("SDEI: entry region start (0x%x) > end (0x%x)\n",
		      start, end);
		return -1;
	}

	*sdei_start = start;
	*sdei_end = end;
	return 0;
}
#endif

int get_psci_entry_region(uintptr_t fdt_addr, uint32_t *psci_entry,
				  uint32_t *psci_resume)
{
	const void *fdt = (const void *)fdt_addr;
	const fdt32_t *prop;
	int offs;
	int len;
	uint32_t entry;
	uint32_t resume;

	if (fdt_addr == 0U) {
		ERROR("PSCI: no device tree address available\n");
		return -1;
	}

	if (fdt_check_header(fdt) != 0) {
		ERROR("PSCI: invalid device tree at 0x%lx\n",
		      (unsigned long)fdt_addr);
		return -1;
	}

	offs = fdt_node_offset_by_compatible(fdt, -1, "brcm,psci-entrypoints");
	if (offs < 0) {
		ERROR("PSCI: 'brcm,psci-entrypoints' node not found in device tree\n");
		return -1;
	}

	prop = fdt_getprop(fdt, offs, "psci-secondary-entry", &len);
	if ((prop == NULL) || (len != (int)sizeof(*prop))) {
		ERROR("PSCI: missing/malformed 'psci-secondary-entry' property\n");
		return -1;
	}
	entry = fdt32_to_cpu(*prop);

	prop = fdt_getprop(fdt, offs, "psci-cpu-resume", &len);
	if ((prop == NULL) || (len != (int)sizeof(*prop))) {
		ERROR("PSCI: missing/malformed 'psci-cpu-resume' property\n");
		return -1;
	}
	resume = fdt32_to_cpu(*prop);

	*psci_entry = entry;
	*psci_resume = resume;
	return 0;
}

/*******************************************************************************
 * Perform any BL31 early platform setup common to ARM standard platforms.
 * Here is an opportunity to copy parameters passed by the calling EL (S-EL1
 * in BL2 & S-EL3 in BL1) before they are lost (potentially). This needs to be
 * done before the MMU is initialized so that the memory layout can be used
 * while creating page tables. BL2 has flushed this information to memory, so
 * we are guaranteed to pick up good data.
 ******************************************************************************/
void arm_bl31_early_platform_setup(void *param0, uintptr_t dtb_from_bl2, uintptr_t arg2, void * arg43)
{
	bl31_params_t *from_bl2 = (bl31_params_t *)param0;

#ifdef BL32_BASE
	/* Populate entry point information for BL32 */
	SET_PARAM_HEAD(&bl32_image_ep_info,
				PARAM_EP,
				VERSION_1,
				0);
	SET_SECURITY_STATE(bl32_image_ep_info.h.attr, SECURE);
	bl32_image_ep_info.pc = BL32_BASE;
	bl32_image_ep_info.spsr = arm_get_spsr_for_bl32_entry();
	/* Provide boot parameters to OPTEE */
	memset(&bl32_image_ep_info.args, 0, sizeof(aapcs64_params_t));
	bl32_image_ep_info.args.arg0 = MODE_RW_64;
	bl32_image_ep_info.args.arg3 = (u_register_t)dtb_from_bl2;
#endif /* BL32_BASE */

	/* Populate entry point information for BL33 */
	SET_PARAM_HEAD(&bl33_image_ep_info,
				PARAM_EP,
				VERSION_1,
				0);

	/* Configure ns entry point */
	plat_set_ns_image_entrypoint(from_bl2->bl33_ep_info->pc);

	/*
	 * Tell BL31 where the non-trusted software image
	 * is located and the entry state information
	 */
	bl33_image_ep_info.pc = plat_get_ns_image_entrypoint();

	bl33_image_ep_info.spsr = arm_get_spsr_for_bl33_entry();
	SET_SECURITY_STATE(bl33_image_ep_info.h.attr, NON_SECURE);

	/*
	* Provide Linux DTB address
	*/
	bl33_image_ep_info.args.arg0 = (u_register_t)from_bl2;
	bl33_image_ep_info.args.arg1 = (u_register_t)plat_get_ns_image_entrypoint();

	/*
	 * Get SDEI entry address
	 */
#if SDEI_SUPPORT
	sdei_entry_start = 0;
	sdei_entry_end = 0;
	get_sdei_entry_region(dtb_from_bl2, &sdei_entry_start, &sdei_entry_end);
#endif
	psci_secondary_entry = 0;
	psci_cpu_resume = 0;
	get_psci_entry_region(dtb_from_bl2, &psci_secondary_entry, &psci_cpu_resume);
}

void bl31_early_platform_setup2(u_register_t arg0, u_register_t arg1, u_register_t arg2,
                                u_register_t arg3)
{
	arm_bl31_early_platform_setup((void*)arg0, (uintptr_t)arg1, arg2, (void*)arg3);
}

#define PLATFORM_G1S_PROPS(grp)						\
	INTR_PROP_DESC(BRCM_IRQ_SEC_SGI_0, GIC_HIGHEST_SEC_PRIORITY,	\
					   grp, GIC_INTR_CFG_LEVEL),	\
	INTR_PROP_DESC(BRCM_IRQ_SEC_SGI_1, GIC_HIGHEST_SEC_PRIORITY,	\
					   grp, GIC_INTR_CFG_LEVEL),	\
	INTR_PROP_DESC(BRCM_IRQ_SEC_SGI_2, GIC_HIGHEST_SEC_PRIORITY,	\
					   grp, GIC_INTR_CFG_LEVEL),	\
	INTR_PROP_DESC(BRCM_IRQ_SEC_SGI_3, GIC_HIGHEST_SEC_PRIORITY,	\
					   grp, GIC_INTR_CFG_LEVEL),	\
	INTR_PROP_DESC(BRCM_IRQ_SEC_SGI_4, GIC_HIGHEST_SEC_PRIORITY,	\
					   grp, GIC_INTR_CFG_LEVEL),	\
	INTR_PROP_DESC(BRCM_IRQ_SEC_SGI_5, GIC_HIGHEST_SEC_PRIORITY,	\
					   grp, GIC_INTR_CFG_LEVEL),	\
	INTR_PROP_DESC(BRCM_IRQ_SEC_SGI_6, GIC_HIGHEST_SEC_PRIORITY,	\
					   grp, GIC_INTR_CFG_LEVEL),	\
	INTR_PROP_DESC(BRCM_IRQ_SEC_SGI_7, GIC_HIGHEST_SEC_PRIORITY,	\
					   grp, GIC_INTR_CFG_LEVEL)


static const interrupt_prop_t irq_sec_array[] = {
	PLATFORM_G1S_PROPS(GICV2_INTR_GROUP0)
};

static unsigned int target_mask_array[PLATFORM_CORE_COUNT] =  {0x1, 0x2, 0x4, 0x8};

static const struct gicv2_driver_data plat_gicv2_driver_data = {
	.gicd_base = GICD_BASE,
	.gicc_base = GICC_BASE,
	.interrupt_props = irq_sec_array,
	.interrupt_props_num = ARRAY_SIZE(irq_sec_array),
	.target_masks = target_mask_array,
	.target_masks_num = ARRAY_SIZE(target_mask_array),
};

/*******************************************************************************
 * Perform any BL31 platform setup common to ARM standard platforms
 ******************************************************************************/
void arm_bl31_platform_setup(void)
{
	/* Initialize the gic cpu and distributor interfaces */
	gicv2_driver_init(&plat_gicv2_driver_data);
	gicv2_distif_init();
	gicv2_pcpu_distif_init();
	gicv2_cpuif_enable();
}

/*******************************************************************************
 * Perform any BL31 platform runtime setup prior to BL31 exit common to ARM
 * standard platforms
 ******************************************************************************/
void arm_bl31_plat_runtime_setup(void)
{
	/* Initialize the runtime functions */
}

void bl31_platform_setup(void)
{
	arm_bl31_platform_setup();
#if defined PLATFORM_USING_SMC
	rpc_init();
	rpc_tunnel_init(RPC_TUNNEL_ARMTF_SMC_SEC, true);
	/* CFG_ATF_AREA_ADDR of size CFG_ATF_AREA_SIZE is protected by default */
#if defined SPD_OPTEE
	ba_svc_enable_ddr_range_sec(CFG_OPTEE_AREA_ADDR, CFG_OPTEE_CORE_SIZE);
#endif
#endif
}

void bl31_plat_runtime_setup(void)
{
	arm_bl31_plat_runtime_setup();
}

/*******************************************************************************
 * Perform the very early platform specific architectural setup shared between
 * ARM standard platforms. This only does basic initialization. Later
 * architectural setup (bl31_arch_setup()) does not do anything platform
 * specific.
 ******************************************************************************/
void arm_bl31_plat_arch_setup(void)
{
	mmap_region_t bl_regions[] = {
		MAP_BL31_TOTAL,
		ARM_MAP_BL_RO,
#if USE_COHERENT_MEM
		ARM_MAP_BL_COHERENT_RAM,
#endif
#if defined (PLATFORM_FLAVOR_68375) || defined(PLATFORM_FLAVOR_68565) || defined(PLATFORM_FLAVOR_68850) || defined(PLATFORM_FLAVOR_68565B0)
		MAP_SOTP_EXCHANGE_AREA,
#endif
		{0}
	};

	setup_page_tables(bl_regions, plat_arm_get_mmap());

	generic_delay_timer_init();

	enable_mmu_el3(0);
}

void bl31_plat_arch_setup(void)
{
	arm_bl31_plat_arch_setup();

#if defined (PLATFORM_FLAVOR_68880) || defined (PLATFORM_FLAVOR_6837) || defined (PLATFORM_FLAVOR_68375) || defined (PLATFORM_FLAVOR_68850) || defined(PLATFORM_FLAVOR_68565) || defined(PLATFORM_FLAVOR_68565B0)
	console_8250_register(UART0_BASE, &console);
#else
	console_pl011_register(UART0_BASE, UART0_CLOCK, UART0_BAUD, &console);
#endif
}

unsigned int plat_get_syscnt_freq2(void)
{
	return SYS_COUNTER_FREQ_IN_TICKS;
}

#if SDEI_SUPPORT

ehf_pri_desc_t bcm_exceptions[] = {
	/* Critical priority SDEI */
	EHF_PRI_DESC(PLAT_PRI_BITS, PLAT_SDEI_CRITICAL_PRI),

	/* Normal priority SDEI */
  	EHF_PRI_DESC(PLAT_PRI_BITS, PLAT_SDEI_NORMAL_PRI)
};

/* Plug in ARM exceptions to Exception Handling Framework. */
EHF_REGISTER_PRIORITIES(bcm_exceptions, ARRAY_SIZE(bcm_exceptions), PLAT_PRI_BITS);


uintptr_t get_linux_image_offset(void)
{
	uintptr_t offset = 0;

#if defined(CONFIG_BRCM_SMC_BASED)
    #if defined(SPD_OPTEE)
	offset += CFG_OPTEE_AREA_ADDR + CFG_OPTEE_AREA_SIZE + 0x100000;
    #else
	offset += CFG_SMCOS_AREA_SIZE;
    #endif
#else
    #if defined(SPD_OPTEE)
	offset += CFG_OPTEE_AREA_ADDR + CFG_OPTEE_AREA_SIZE;
    #else
	offset += 0x200000;
    #endif
#endif
	return offset;
}

int arm_validate_ns_entrypoint(uintptr_t sdei_entrypoint)
{
#if SDEI_SUPPORT
	uintptr_t offset = get_linux_image_offset();
	uintptr_t sdei_start = 0;
	uintptr_t sdei_end = 0;

	if (!(sdei_entry_start && sdei_entry_end)) {
		ERROR("SDEI entry address is not configured\n");
		return -1;
	}

	sdei_start = sdei_entry_start + offset;
	sdei_end   = sdei_entry_end + offset;

  	if (sdei_entrypoint >= sdei_start && sdei_entrypoint <= sdei_end)
	    	return 0;
	else
		return -1;
#else
	return 0;
#endif
}

/* Private event mappings */
static sdei_ev_map_t bcm_sdei_private[] = {
	SDEI_DEFINE_EVENT_0(PLAT_SDEI_SGI_PRIVATE),
};

/* Shared event mappings */
static sdei_ev_map_t bcm_sdei_shared[] = {
	SDEI_SHARED_EVENT(3000, SDEI_DYN_IRQ, SDEI_MAPF_DYNAMIC),
	SDEI_SHARED_EVENT(3001, SDEI_DYN_IRQ, SDEI_MAPF_DYNAMIC),
	SDEI_SHARED_EVENT(3002, SDEI_DYN_IRQ, SDEI_MAPF_DYNAMIC),
	SDEI_SHARED_EVENT(3003, SDEI_DYN_IRQ, SDEI_MAPF_DYNAMIC),
	SDEI_SHARED_EVENT(3004, SDEI_DYN_IRQ, SDEI_MAPF_DYNAMIC)
};

/* Export ARM SDEI events */
REGISTER_SDEI_MAP(bcm_sdei_private, bcm_sdei_shared);


#define for_each_mapping_type(_i, _mapping) \
	for ((_i) = 0, (_mapping) = &sdei_global_mappings[(_i)]; \
			(_i) < SDEI_MAP_IDX_MAX_; \
			(_i)++, (_mapping) = &sdei_global_mappings[(_i)])

#define iterate_mapping(_mapping, _i, _map) \
	for ((_map) = (_mapping)->map, (_i) = 0; \
			(_i) < (_mapping)->num_maps; \
			(_i)++, (_map)++)

#if defined (PLATFORM_FLAVOR_68880) || defined (PLATFORM_FLAVOR_6837) || defined (PLATFORM_FLAVOR_68375) || \
	defined (PLATFORM_FLAVOR_68850) || defined(PLATFORM_FLAVOR_68565) || defined(PLATFORM_FLAVOR_68565B0)
unsigned char wake_intr[PLATFORM_CORE_COUNT];
#else
static unsigned char wake_intr[PLATFORM_CORE_COUNT];
#endif
unsigned int plat_wd_intr = -1;

void plat_sdei_setup(void)
{
	const sdei_mapping_t *mapping;
	sdei_ev_map_t *map;
	unsigned int i, j;

#if defined (PLATFORM_FLAVOR_68880) || defined (PLATFORM_FLAVOR_6837) || defined (PLATFORM_FLAVOR_68375) || \
	defined (PLATFORM_FLAVOR_68850) || defined(PLATFORM_FLAVOR_68565) || defined(PLATFORM_FLAVOR_68565B0)
	memset(wake_intr, 0, sizeof(wake_intr));
	//CPU0 already running
	wake_intr[0] = 1;
#else
	memset(wake_intr, 1, sizeof(wake_intr));
#endif
	for_each_mapping_type(i, mapping) {
		iterate_mapping(mapping, j, map) {
		  	if (mapping->map == bcm_sdei_private)
			  	NOTICE("SDEI Private Event %4d:intr_%d\n", map->ev_num, map->intr);
			else
			  	NOTICE("SDEI Shared  Event %d\n", map->ev_num);
		}
	}
}

bool plat_sdei_interrupt(unsigned int intr_num)
{
  	const sdei_mapping_t *mapping;
  	sdei_ev_map_t *map;
	unsigned int i, j;

	/* Return "true" if interrupt is bind with SDEI */
	for_each_mapping_type(i, mapping) {
		iterate_mapping(mapping, j, map) {
		  	if (map->intr == intr_num)
				return true;
		}
	}

	return false;
}

void plat_sdei_process_wake_event(unsigned int intr)
{
	static int wd_fired = 0;
	unsigned int cur_core, mpidr;
	int core;

	if (intr == plat_wd_intr)
		wd_fired = 1;

	if (!wd_fired)
	  	return;

	cur_core = plat_my_core_pos();
	wake_intr[cur_core] = 0;

	for (core = PLATFORM_CORE_COUNT - 1; core >= 0; core--) {
		mdelay(10);

	  	if (wake_intr[core]) {
#if defined (PLATFORM_FLAVOR_68880) || defined (PLATFORM_FLAVOR_6837) || defined (PLATFORM_FLAVOR_68375) || defined (PLATFORM_FLAVOR_68850) || defined(PLATFORM_FLAVOR_68565) //Cortex-a55
			mpidr = core << MPIDR_AFF1_SHIFT;
#else //Coretex-a53
			mpidr = core;
#endif
			plat_ic_set_spi_routing(intr, INTR_ROUTING_MODE_PE, mpidr);
			plat_ic_set_interrupt_pending(intr);
			return;
		}
	}
}
#endif
