include lib/libfdt/libfdt.mk
include drivers/arm/gic/v2/gicv2.mk

PLAT_INCLUDES		:=	-Iinclude/plat/arm/common/		\
				-Iinclude/plat/common/			\
				-Iinclude/plat/arm/common/aarch64/	\
				-Iplat/bcm/include			\
				-Iplat/bcm/include/bcm963xx		\
				-Iplat/bcm/drivers			\
				-Iplat/bcm/drivers/include		\
				-Iinclude/drivers/			\
				-Iinclude/drivers/arm/			\
				-Iinclude/common/			\
				-Iinclude/common/tbbr			\
				-Iinclude/lib/				\
				-Iinclude/lib/psci/			\
				-Iinclude/bl31/

ifeq ($(strip $(KERNEL_ARCH)),arm)
PLAT_BL_COMMON_SOURCES	:=	${GICV2_SOURCES}				\
				drivers/arm/pl011/aarch32/pl011_console.S	\
				drivers/delay_timer/delay_timer.c		\
				drivers/delay_timer/generic_delay_timer.c 	\
				lib/xlat_tables/xlat_tables_common.c		\
				lib/xlat_tables/aarch32/xlat_tables.c		\
				plat/common/plat_gicv2.c                        \
				plat/common/plat_psci_common.c			\
				plat/common/aarch32/platform_mp_stack.S		\
				plat/bcm/aarch32/plat_helpers.S			\
				plat/arm/common/aarch32/arm_helpers.S		\
				plat/arm/common/arm_common.c			\
				plat/bcm/brcm_bl32_setup.c			\
				plat/bcm/brcm_pm.c				\
				plat/bcm/topology.c				\
				plat/bcm/drivers/pmc_drv.c			\
				plat/bcm/drivers/pmc_cpu_core.c			\
				plat/bcm/sp_min/src/opteed_main.c		\
				plat/bcm/aarch32/opteed_helper.S

else
PLAT_BL_COMMON_SOURCES	= plat/bcm/brcm_pm.c

SDEI_SUPPORT		:= 1

ifeq ($(SDEI_SUPPORT),1)
INIT_UNUSED_NS_EL2	:= 1
EL3_EXCEPTION_HANDLING 	:= 1
GICV2_G0_FOR_EL3 	:= 1
endif

ifeq ($(strip $(BRCM_CHIP)), $(filter $(strip $(BRCM_CHIP)),68880 6837 68375 68565 68850))
ERRATA_A55_1530923	:= 1
# Cortex-A55 sits in a DynamIQ cluster, which enters and exits coherency
# in hardware.
HW_ASSISTED_COHERENCY	:= 1
BL31_SOURCES		+=	lib/cpus/aarch64/cortex_a55.S
else
ERRATA_A53_819472	:= 0
ERRATA_A53_824069	:= 0
ERRATA_A53_826319	:= 0
ERRATA_A53_827319	:= 0
ERRATA_A53_835769	:= 1
ERRATA_A53_843419	:= 1
ERRATA_A53_1530924	:= 1
# Cortex-A53 is pre-DynamIQ: coherency entry/exit is managed in software, so
# TF-A must keep the bakery locks and the power-down cache maintenance that
# HW_ASSISTED_COHERENCY would otherwise optimise away.
HW_ASSISTED_COHERENCY	:= 0
BL31_SOURCES		+=	lib/cpus/aarch64/cortex_a53.S
endif

ifeq ($(strip $(BRCM_CHIP)), $(filter $(strip $(BRCM_CHIP)),68880 6837 68375 68565 68850 68565B0))
PLAT_BL_COMMON_SOURCES  +=	plat/bcm/drivers/console_8250.c
else
PLAT_BL_COMMON_SOURCES  +=	drivers/arm/pl011/aarch64/pl011_console.S
endif

ifeq ($(strip $(BRCM_CHIP)), $(filter $(strip $(BRCM_CHIP)),68880 6837 68375 68565 68850 68565B0))
USE_COHERENT_MEM	:= 0
BL31_SOURCES		+=	lib/xlat_tables_v2/xlat_tables_context.c \
				lib/xlat_tables_v2/xlat_tables_core.c \
				lib/xlat_tables_v2/xlat_tables_utils.c \
				lib/xlat_tables_v2/aarch64/xlat_tables_arch.c \
				lib/xlat_tables_v2/aarch64/enable_mmu.S \
				plat/bcm/itc_rpc/ba_svc.c \
				plat/bcm/itc_rpc/dqm_lite.c \
				plat/bcm/itc_rpc/itc_msg_q.c \
				plat/bcm/itc_rpc/itc_rpc.c

PLAT_INCLUDES		+=	-Iplat/bcm/itc_rpc/include
include				lib/xlat_tables_v2/xlat_tables.mk
else
BL31_SOURCES		+=	plat/bcm/drivers/pmc_drv.c		\
				plat/bcm/drivers/pmc_cpu_core.c	\
				lib/xlat_tables/xlat_tables_common.c	\
				lib/xlat_tables/aarch64/xlat_tables.c
endif

BL31_SOURCES		+=	${GICV2_SOURCES} \
				plat/common/plat_gicv2.c                \
				plat/common/plat_psci_common.c		\
				plat/bcm/topology.c			\
				plat/bcm/aarch64/plat_helpers.S		\
				plat/bcm/brcm_bl31_setup.c		\
				plat/bcm/bcm_gic.c			\
				plat/arm/common/arm_common.c		\
				drivers/delay_timer/delay_timer.c	\
				drivers/delay_timer/generic_delay_timer.c
endif

ifeq ($(strip $(RNG_HW)),1)
TRNG_SUPPORT := 1
$(eval $(call add_define,HW_RNG_SUPPORT))
PLAT_BL_COMMON_SOURCES  += plat/bcm/brcm_rng_setup.c
ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_6775_6776_6766_6765_6764_63146_6813_4918_),)
PLAT_BL_COMMON_SOURCES  += plat/bcm/drivers/rng/trng.c
else
PLAT_BL_COMMON_SOURCES  += plat/bcm/drivers/rng/rng.c
endif
endif

ifeq ($(strip $(RNG_SMC)),1)
TRNG_SUPPORT := 1
PLAT_BL_COMMON_SOURCES  += plat/bcm/brcm_rng_setup.c
PLAT_BL_COMMON_SOURCES  += plat/bcm/drivers/rng/smc_rng.c
endif

override WARMBOOT_ENABLE_DCACHE_EARLY	:=	1
override PROGRAMMABLE_RESET_ADDRESS	:=	1

BL32_RAM_LOCATION	:=	tdram
ifeq (${BL32_RAM_LOCATION}, tsram)
  BL32_RAM_LOCATION_ID = SEC_SRAM_ID
else ifeq (${BL32_RAM_LOCATION}, tdram)
  BL32_RAM_LOCATION_ID = SEC_DRAM_ID
else
  $(error "Unsupported BL32_RAM_LOCATION value")
endif

# Process flags
$(eval $(call add_define,BL32_RAM_LOCATION_ID))
$(eval $(call add_define,PLATFORM_FLAVOR_${BRCM_CHIP}))
$(eval $(call add_define,_BCM9${BRCM_CHIP}_))
ifeq ($(strip $(KERNEL_ARCH)),arm)
$(eval $(call add_define,AARCH32))
endif

ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_68880_6837_68375_68850_68565_68565B0_),)
$(eval $(call add_define,CONFIG_BRCM_SMC_BASED))
endif

ifeq ($(strip $(CONFIG_BRCM_SMC_SIZE)),32)
 $(eval $(call add_define,CONFIG_BRCM_SMC_SIZE_32M))
else ifeq ($(strip $(CONFIG_BRCM_SMC_SIZE)),24) 
 $(eval $(call add_define,CONFIG_BRCM_SMC_SIZE_24M))
else ifeq ($(strip $(CONFIG_BRCM_SMC_SIZE)),16) 
 $(eval $(call add_define,CONFIG_BRCM_SMC_SIZE_16M))
else ifeq ($(strip $(CONFIG_BRCM_SMC_SIZE)),8) 
 $(eval $(call add_define,CONFIG_BRCM_SMC_SIZE_8M))
endif

ifeq ($(strip $(BCM_OPTEE)),y)
$(eval $(call add_define,SPD_OPTEE))
endif

TF_LDFLAGS		+=	-z noexecstack
