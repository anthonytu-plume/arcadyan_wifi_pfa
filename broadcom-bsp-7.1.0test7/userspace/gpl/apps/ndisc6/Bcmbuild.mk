EXE := ndisc6

all install: conditional_build 


CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

EXE_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/sbin
FINAL_EXE_INSTALL_DIR := $(INSTALL_DIR)/bin

export CFLAGS


ifeq ($(strip $(BUILD_BRCM_OPENWRT)),)
ifneq ($(and $(strip $(BUILD_ANY_CMS_IPV6)),$(strip $(BUILD_PURE181_PROFILES))),)
conditional_build:
	$(MAKE) -f Makefile install
	mkdir -p $(FINAL_EXE_INSTALL_DIR)
	cp -p $(EXE_INSTALL_DIR)/$(EXE) $(FINAL_EXE_INSTALL_DIR)
else
conditional_build:
	@echo "skipping $(EXE) (not configured)"
endif
else
conditional_build:
	@echo "skipping $(EXE) (BUILD_BRCM_OPENWRT)"
endif


clean:
	rm -rf $(FINAL_EXE_INSTALL_DIR)/$(EXE)
	-$(MAKE) -f Makefile clean

shell:
	bash -i
