#
# Makefile for the BCM63xx Speed Service GPL driver.
#
# PINE mmap RX batch budget (spdsvc_gpl.c) uses CONFIG_BCM968375 from Kconfig /
# autoconf.h (see linux/kconfig.h include in spdsvc_gpl.c).

obj-$(CONFIG_BCM_SPDSVC) += bcm_spdsvc_gpl.o
bcm_spdsvc_gpl-objs += spdsvc_gpl.o

ccflags-y += -I$(obj)
ccflags-y += -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)
ccflags-y += $(EXTRA_INCLUDES)
ccflags-y += -Werror -Wall

-include $(TOPDIR)/Rules.make

clean:
	rm -f core *.o *.a *.s .*.cmd *.ko

# Makefile trick: breaking the following into two rules allows
# the "%.o : %.c" rule (defined earlier by kbuild), to take precedence

%.o : %.o_tmp
	$(Q)mv $< $@

%.o_tmp : %.$(CONFIG_BCM_CHIP_NUMBER).o_saved
	@echo "Using $<"
	$(Q)cp $< $@

