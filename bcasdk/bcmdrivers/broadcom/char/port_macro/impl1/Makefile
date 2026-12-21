CUR_DIR := $(BRCMDRIVERS_DIR)/broadcom/char/port_macro/impl1

ifeq ($(strip $(BRCM_CHIP)),68850) # Redwood
    PM_CHIP=BCM68850_A0
ifeq "$(BRCM_PHY_DIAG_SERDES_ETH)" "y"
    PM_OBJS += pm_drv_pm10_diag_serdes.o
    ccflags-y += -DPHY_MERLIN7_PM10
endif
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
    ccflags-y += -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)/pmc
    ccflags-y += -DPHYMOD_INCLUDE_CUSTOM_CONFIG -DPHYMOD_SUPPORT
    ccflags-y += -Wframe-larger-than=4096 -Wno-error
    ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/phy

    PM_OBJS += mac_drv_pm10.o
    PM_OBJS += mac_drv_pm50.o
    PM_OBJS += phy_drv_pm10.o
    PM_OBJS += phy_drv_pm50.o
    PM_OBJS += pm_drv_os.o
    PM_OBJS += pm_drv_pm10_cfg.o
    PM_OBJS += pm_drv_pm50_cfg.o
    PM_OBJS += pm_drv_pm10_reg_access.o
    PM_OBJS += pm_drv_pm50_reg_access.o
    PM_OBJS += $(patsubst %.c, %.o, $(shell cd $(src) && find phymod -type f -name '*.c'))
    PM_OBJS += $(patsubst %.c, %.o, $(shell cd $(src) && find ag/$(PM_CHIP) -type f -name '*.c'))

ifneq ($(strip $(CONFIG_BCM_PTP_1588)),)
    PM_OBJS += pm_intr.o
endif
endif

obj-$(CONFIG_BCM_PORT_MACRO_DRV) += port_macro.o
port_macro-objs := port_macro_drv.o $(PM_OBJS)

-include $(TOPDIR)/Rules.make

# Makefile trick: breaking the following into two rules allows
# the "%.o : %.c" rule (defined earlier by kbuild), to take precidence
%.o : %.o_tmp
	$(Q)touch $(@D)/.$(@F).cmd
	$(Q)mv $< $@

%.o_tmp : %.$(BCMARCH).o_saved
	@echo "Using $<"
	$(Q)cp $< $@

.PHONY: clean

