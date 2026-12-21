# File: bcmdrivers/broadcom/char/tcpspdtest/impl1/Makefile
#
# Makefile for the BCM63xx Tcp Speed Test driver.
#

ifneq ($(strip $(CONFIG_BRCM_QEMU)),)
ifeq ($(strip $(CONFIG_BCM_QEMU_SIM)),)
# dont include speedtest in emulator
# we hack it here as BCM_SPDTEST is still needed in other parts of the code to allow manual speedtest run
CONFIG_BCM_SPDTEST = "n"
endif
endif

$(info CONFIG_BCM_SPDTEST is $(CONFIG_BCM_SPDTEST))

obj-$(CONFIG_BCM_SPDTEST) += bcm_tcpspdtest.o
bcm_tcpspdtest-objs += tcpspdtest.o tcp_engine.o sock_mgr.o prtcl.o genl_msgs.o tcp_buff_pool.o

ifneq ($(strip $(CONFIG_BCM_XRDP)),)
bcm_tcpspdtest-objs += rnr_engine.o udp_engine.o
endif

# Uncomment to enable profiling (code coverage / hot-spot location / branch statistics)
#GCOV_PROFILE := y

ccflags-y += $(INC_RDP_FLAGS)
ccflags-y += -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)
ccflags-y += -Werror -Wfatal-errors

-include $(TOPDIR)/Rules.make

clean:
	rm -f core *.ko *.o *.a *.s


# Makefile trick: breaking the following into two rules allows
# the "%.o : %.c" rule (defined earlier by kbuild), to take precidence

%.o : %.o_tmp
	$(Q)touch $(@D)/.$(@F).cmd
	$(Q)mv $< $@

%.o_tmp : %.$(BRCM_CHIP).o_saved
	@echo "Using $<"
	$(Q)cp $< $@

