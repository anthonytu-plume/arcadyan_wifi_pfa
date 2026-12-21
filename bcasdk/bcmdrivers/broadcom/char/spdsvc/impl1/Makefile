# File: bcmdrivers/broadcom/char/spdsvc/impl1/Makefile
#
# Makefile for the BCM63xx Speed Service driver.
#
ifneq ($(strip $(CONFIG_BRCM_QEMU)),)
ifeq ($(strip $(CONFIG_BCM_QEMU_SIM)),)
# dont include speedtest in emulator
# we hack it here as BCM_SPDTEST is still needed in other parts of the code to allow manual speedtest run
CONFIG_BCM_SPDSVC = "n"
endif
endif


obj-$(CONFIG_BCM_SPDSVC) += bcm_spdsvc.o
bcm_spdsvc-objs += spdsvc.o spdsvc_cpu.o
bcm_spdsvc-objs += spdsvc_procfs.o
bcm_spdsvc-objs += spdsvc_tr471_offload.o spdsvc_tr471.o

#ccflags-y += -DTR471_TIME_DATA_DEBUG

ifneq ($(strip $(CONFIG_BCM_RDPA)),)
bcm_spdsvc-objs += spdsvc_runner.o
ccflags-y += -DSPDSVC_HW

ccflags-y += -I$(INC_RDPA_MW_PATH) $(INC_RDP_FLAGS)
endif

ifneq ($(strip $(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)),)
bcm_spdsvc-objs += spdsvc_crossbow.o
ccflags-y += -DSPDSVC_HW
else
ifneq ($(strip $(CONFIG_BCM_ARCHER)),)
bcm_spdsvc-objs += spdsvc_archer.o
ccflags-y += -DSPDSVC_HW
endif
endif

ifneq ($(strip $(CONFIG_BCM_XRDP) $(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)),)
ccflags-y += -DCC_TR471_HW_OFFLOAD_SUPPORT
endif

ccflags-y += -I$(obj)
ccflags-y += -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)
ccflags-y += -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD)
ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/char/spdsvc/impl1
ccflags-y += $(EXTRA_INCLUDES)
ccflags-y += -Werror -Wall

-include $(TOPDIR)/Rules.make

clean:
	rm -f core *.o *.a *.s .*.cmd *.ko

# Makefile trick: breaking the following into two rules allows
# the "%.o : %.c" rule (defined earlier by kbuild), to take precedence

%.o : %.o_tmp
	$(Q)touch $(@D)/.$(@F).cmd
	$(Q)mv $< $@

%.o_tmp : %.$(CONFIG_BCM_CHIP_NUMBER).o_saved
	@echo "Using $<"
	$(Q)cp $< $@

