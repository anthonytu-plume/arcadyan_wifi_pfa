# File: bcmdrivers/opensource/char/timer
#
# Makefile for the BCM963xx external timer driver

ext_timer-objs := bcm963xx_timer.o timer_proc.o

ifneq ($(strip $(CONFIG_BCM_TIMER)),)
ext_timer-objs += bcm_timer.o
endif

obj-$(CONFIG_BCM_EXT_TIMER) += ext_timer.o
obj-$(CONFIG_BCM96766)	+= timer_bcm63xx.o

ccflags-y += -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)
ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/char/archer/impl1
ccflags-y += -Werror -Wfatal-errors

# Define timer width based on platform
ccflags-y += -DTIMER_64BIT=1


-include $(TOPDIR)/Rules.make

clean:
	rm -f core *.o *.a *.s

