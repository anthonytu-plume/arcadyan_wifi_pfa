# Makefile for bcm arm cpuidle driver

obj-$(CONFIG_BCM_ARM_CPUIDLE) += bcm_arm_cpuidle.o

ccflags-y += -Werror -Wfatal-errors

-include $(TOPDIR)/Rules.make

clean:
	rm -f *.o *.a *.s
