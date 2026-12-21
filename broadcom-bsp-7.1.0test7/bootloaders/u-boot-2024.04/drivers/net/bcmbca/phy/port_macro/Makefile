CUR_DIR := $(srctree)/drivers/net/bcmbca/phy/port_macro
BRCM_CHIP := $(patsubst "bcm%",%,$(CONFIG_SYS_SOC))

ifeq ($(strip $(BRCM_CHIP)),68850) # Redwood
    PM_CHIP=BCM68850_A0
endif

ifneq ($(strip $(PM_CHIP)),)
    ccflags-y += -include linux/types.h -include linux/printk.h
    ccflags-y += -include $(CUR_DIR)/pm_drv_defs.h
    ccflags-y += -I$(CUR_DIR)
    ccflags-y += -I$(CUR_DIR)/..
    ccflags-y += -I$(CUR_DIR)/ag/ru
    ccflags-y += -I$(CUR_DIR)/ag/$(PM_CHIP)
    ccflags-y += -I$(CUR_DIR)/phymod
    ccflags-y += -I$(CUR_DIR)/phymod/chip
    ccflags-y += -I$(CUR_DIR)/phymod/chip/merlin7/tier1
    ccflags-y += -I$(CUR_DIR)/phymod/chip/blackhawk7_l8p2/tier1
    ccflags-y += -I$(CUR_DIR)/phymod/include
    ccflags-y += -I$(srctree)/arch/$(ARCH)/mach-bcmbca/pmc
    ccflags-y += -DPHYMOD_INCLUDE_CUSTOM_CONFIG -DPHYMOD_SUPPORT
    ccflags-y += -Wframe-larger-than=4096 -Wno-error
    ccflags-y += -DCONFIG_BCM9$(BRCM_CHIP)

    obj-y += pm_drv_init.o
    obj-y += pm_drv_phymod.o
    obj-y += pm_drv_pm10_cfg.o
    obj-y += pm_drv_pm50_cfg.o
    obj-y += pm_drv_pm10_reg_access.o
    obj-y += pm_drv_pm50_reg_access.o
    obj-y += $(patsubst %.c, %.o, $(shell cd $(CUR_DIR) && find ag/$(PM_CHIP) -type f -name '*.c'))

$(obj)/pm_drv_phymod.o: phymod_build_hook

.PHONY: phymod_build_hook
phymod_build_hook:
	$(Q)$(MAKE) $(build)=drivers/net/bcmbca/phy/port_macro/phymod
endif
