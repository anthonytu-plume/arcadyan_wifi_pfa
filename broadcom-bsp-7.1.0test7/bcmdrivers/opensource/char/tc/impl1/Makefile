#
# Makefile for the tc module
#

bcm_tc-objs   := tc_drv.o tc_ingress.o tc_egress.o tc_mirror.o runner.o runner_policer.o runner_meter.o
obj-$(CONFIG_BCM_TC) += bcm_tc.o

ifneq ($(strip $(BUILD_EPON_DPOE_OAM)),)
ccflags-y += -DTC_EPON_DPOE_OAM_CONFIG
endif

ccflags-y += -I. -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD) -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD)
ccflags-y += $(EXTRA_CFLAGS_RDPA) $(INC_RDP_FLAGS)

ccflags-y += -I$(INC_BRCMDRIVER_PRIV_PATH)/bcm963xx
ccflags-y += $(EXTRA_INCLUDES) $(INC_RDP_FLAGS)
ccflags-y += -Werror -Wall

clean:
	rm -f core *.ko *.o *.a *.s
