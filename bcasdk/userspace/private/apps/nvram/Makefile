default:all

.NOTPARALLEL:

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
WLAN_DIR:=$(BUILD_DIR)/userspace/private/apps/wlan
include $(BUILD_DIR)/make.common

all install: rdkwifi 
	$(MAKE) -C $(WLAN_DIR)/nvram all 

distclean clean: unfnvram_clean
	$(MAKE) -C $(WLAN_DIR)/nvram clean 

ifneq ($(strip $(BUILD_BRCM_UNFWLCFG)),)
unfnvram:
	$(MAKE) -C $(WLAN_DIR)/unfnvram all 
unfnvram_clean:
	$(MAKE) -C $(WLAN_DIR)/unfnvram clean
else
unfnvram unfnvram_clean:
	$(info "nothing need to do")
endif

rdkwifi: unfnvram
ifneq ($(strip $(BUILD_RDKWIFI)),)
	$(MAKE) -C $(BUILD_DIR)/userspace/private/libs/wlcsm rdkwifi_lib
endif
