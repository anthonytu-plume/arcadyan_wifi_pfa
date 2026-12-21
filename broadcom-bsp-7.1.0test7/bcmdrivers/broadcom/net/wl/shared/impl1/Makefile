#
# Makefile for the Broadcom WL shared Layer
#

-include $(WLAN_SHARED_DIR)/wifi_cfg_common.mk

wlshared-objs := wlshared_linux.o wl_br_d3lut.o wlan_rsvmem.o
ifneq ($(BUILD_HND_EAP_AP1),y)
wlshared-objs += dhd_br_d3lut.o
endif

ifneq ($(strip $(CONFIG_BCM_SCORE)),)
    ccflags-y    += -DBCM_WIFI_MAC_TLM 
    wlshared-objs += wl_wmt.o
endif # CONFIG_BCM_SCORE

ccflags-y += -I$(WLAN_SHARED_DIR)
ccflags-y += -I$(KERNEL_DIR)/include/linux
ccflags-y += -I$(KERNEL_DIR)/net/bridge
ccflags-y += -I$(BRCMDRIVERS_DIR)/broadcom/net/wl/bcm9$(BRCM_CHIP)/main/src/include
ccflags-y += -I$(BRCMDRIVERS_DIR)/broadcom/net/wl/bcm9$(BRCM_CHIP)/main/src/wl/config
ccflags-y += -I$(BRCMDRIVERS_DIR)/broadcom/include/bcm963xx

KBUILD_CFLAGS += -DBCMDRIVER

ifneq ($(strip $(CONFIG_BLOG)),)
    ccflags-y    += -DBCM_BLOG
endif

ifneq ($(strip $(CONFIG_BCM_PKTFWD)),)
    ccflags-y    += -DBCM_PKTFWD
endif

obj-$(CONFIG_BCM_WLAN) := wlshared.o

clean-files += wlshared_linux.o wlshared.o wl_br_d3lut.o wlan_rsvmem.o

ifneq ($(BUILD_HND_EAP_AP1),y)
clean-files += dhd_br_d3lut.o
endif
ifneq ($(strip $(CONFIG_BCM_SCORE)),)
    clean-files += wl_wmt.o
endif # CONFIG_BCM_SCORE
