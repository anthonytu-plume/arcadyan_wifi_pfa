PLATFORM_FLAVOR ?= 63158

CFG_TEE_CORE_LOG_LEVEL = 1

$(call force,CFG_TEE_CORE_USER_MEM_DEBUG,0)
$(call force,CFG_SECURE_TIME_SOURCE_CNTPCT,y)

ifneq ($(findstring _$(strip $(PLATFORM_FLAVOR))_,_6846_6766_6764_6776_),)
include core/arch/arm/cpu/cortex-a7.mk
endif

ifneq ($(findstring _$(strip $(PLATFORM_FLAVOR))_,_63158_6858_6856_63146_4918_6813_6888_68880_68850_68375_6837_6765_6775_68565_),)
include core/arch/arm/cpu/cortex-armv8-0.mk
$(call force,CFG_ARM64_core,y)
CROSS_COMPILE64 = $(CROSS_COMPILE)
endif

ifneq ($(findstring gcc-10, $(CROSS_COMPILE)),)
ifeq ($(CFG_ARM64_core),y)
TOOL_FLAGS = -mno-outline-atomics
endif
endif

AFLAGS += -DOPTEE_BUILD -DMBEDTLS_HKDF_C -Wno-cast-function-type -Wno-implicit-fallthrough $(TOOL_FLAGS)
CFLAGS += -DOPTEE_BUILD -DMBEDTLS_HKDF_C -Wno-cast-function-type -Wno-implicit-fallthrough $(TOOL_FLAGS)

platform-cflags-generic += -I../../../bootloaders/armtf/plat/bcm/include/bcm963xx
core-platform-cppflags  += -I../../../bootloaders/armtf/plat/bcm/include/bcm963xx

platform-cflags-debug-info = -gdwarf-2
platform-aflags-debug-info = -gdwarf-2

ifeq ($(platform-flavor-armv8),1)
$(call force,CFG_WITH_ARM_TRUSTED_FW,y)
endif

$(call force,CFG_GENERIC_BOOT,y)
$(call force,CFG_GIC,y)
$(call force,CFG_PM_STUBS,y)
ifeq ($(strip $(PLATFORM_FLAVOR)), $(filter $(strip $(PLATFORM_FLAVOR)),68880 68850 68375 6837 68565))
$(call force,CFG_8250_UART,y)
else
$(call force,CFG_BCM_UART,y)
endif

ifeq ($(CFG_ARM64_core),y)
$(call force,CFG_CORE_ARM64_PA_BITS,36)
ta-targets += ta_arm64
supported-ta-targets = ta_arm64
CFLAGS += -DCONFIG_ARM64
else
ta-targets = ta_arm32
supported-ta-targets = ta_arm32
$(call force,CFG_ARM32_core,y)
$(call force,CFG_PSCI_ARM32,y)
$(call force,CFG_CORE_DYN_SHM,n)
endif
$(call force,CFG_WITH_LPAE,y)
$(call force,CFG_TA_ASLR,y)
$(call force,CFG_CORE_ASLR,y)
$(call force,CFG_WITH_STACK_CANARIES,y)
$(call force,CFG_WITH_STATS,y)


$(call force,CFG_SM_NO_CYCLE_COUNTING,n)

ifneq (,$(filter 1,$(RNG_HW) $(RNG_SMC)))
$(call force,CFG_WITH_SOFTWARE_PRNG,n)
$(call force,CFG_ARM_SMCCC_TRNG,y)
endif

$(call force,CFG_PL011,y)
$(call force,CFG_DT,y)
#$(call force,DEBUG,1)
$(call force,CFG_CC_OPT_LEVEL,3)
$(call force,CFG_REE_FS,y)
$(call force,CFG_RPMB_FS,n)
$(call force,CFG_CORE_RESERVED_SHM,y)
$(call force,CFG_TEE_CORE_DEBUG,n)
ifneq ($(findstring _$(strip $(PLATFORM_FLAVOR))_,_68880_68850_68375_6837_68565_),)
ifneq ($(strip $(CONFIG_BRCM_SMC_SIZE)),)
  arm64-platform-cppflags += -DCONFIG_BRCM_SMC_SIZE_$(strip $(CONFIG_BRCM_SMC_SIZE))M
  $(call force,CFG_TZDRAM_START,$(shell printf '0x%08X' $$(($(strip $(CONFIG_BRCM_SMC_SIZE)) * 0x100000))))
endif
arm64-platform-cppflags += -DCONFIG_BRCM_SMC_BASED
else
$(call force,CFG_TZDRAM_START,0x00100000)
endif
$(call force,CFG_TZDRAM_SIZE, 0x00500000)
$(call force,CFG_DTB_MAX_SIZE,0x00100000)

ifneq ($(strip $(TA_ENC_KEY)),)
$(call force,CFG_ENCRYPT_TA,y)
endif

ifeq ($(strip $(SECURE_BOOT)),y)
CFLAGS += -DSECURE_BOOT
# Refuse to verify TAs with the in-tree example public key once secure boot is
# enabled, unless this is a smoke-test build.
ifeq ($(strip $(IS_SMOKE_BUILD)),)
ifneq ($(filter plat/plat-bca/%,$(strip $(TA_PUB_KEY))),)
$(error TA_PUBLIC_KEY ("$(TA_PUB_KEY)") must provide a customized public key)
endif
endif
endif

ifeq ($(strip $(TA_PUB_KEY)),plat/plat-bca/)
TA_PUBLIC_KEY=../plat/plat-bca/unknown_pub_key.pem
else
TA_PUBLIC_KEY=../$(TA_PUB_KEY)
endif
