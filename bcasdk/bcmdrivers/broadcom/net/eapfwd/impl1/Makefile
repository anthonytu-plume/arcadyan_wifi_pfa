#
# Makefile for eapfwd module
#

eapfwd-objs   := bcm_eapfwd.o

ifeq ($(strip $(BUILD_HND_NIC)),)
ccflags-y += -DBCM_EAPFWD_DHD
endif # BUILD_HND_NIC

ifneq ($(strip $(CONFIG_BCM_PKTFWD_SPC)),)
ccflags-y += -DBCM_PKTFWD_SPC
endif # CONFIG_BCM_PKTFWD_SPC

ifneq ($(strip $(CONFIG_BCM_PKTFWD)),)
ccflags-y += -DBCM_PKTFWD

ifneq ($(strip $(CONFIG_BCM_EAPFWD)),)
ccflags-y += -DBCM_EAPFWD -DBCM_NBUFF_PKT

# Enable credit based Host Flow Control for NIC mode
ifneq ($(strip $(CONFIG_BCM_PKTFWD_FLCTL)),)
ccflags-y += -DBCM_PKTFWD_FLCTL
endif
endif # CONFIG_BCM_EAPFWD
endif # CONFIG_BCM_PKTFWD

obj-$(CONFIG_BCM_EAPFWD) += eapfwd.o

ccflags-y += -I. -I$(src)/../include/
ccflags-y += -I$(src)/../../wl/bcm9$(BRCM_CHIP)/main/src/include
ccflags-y += -I$(src)/../../wl/shared/impl1/
ccflags-y += -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD)
ccflags-y += -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)

ccflags-y += -Werror -Wall -Wfatal-errors

clean:
	rm -f core *.ko *.o *.a *.s
