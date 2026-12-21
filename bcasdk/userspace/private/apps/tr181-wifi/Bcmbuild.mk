COMPONENT := tr181-wifi
LIB := $(COMPONENT).so

all install: conditional_build


ifeq ($(BCM_MODULAR_BUILD),)
# Old way: infer location of make.common based on pwd.
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common
else
# New Modular Build way: EXT_BUILD_DIR must be set.
# Also point BUILD_DIR to EXT_BUILD_DIR
BUILD_DIR := $(EXT_BUILD_DIR)
include $(EXT_BUILD_DIR)/make.common
endif

include $(BUILD_DIR)/make.wlan

export WIRELESS_IMPL_PATH

# BRCM_SUPPORTS_MULTIARCH_BUILD
ARCH                  := $(PROFILE_ARCH)
LOCAL_BUILD_SUBDIR    := objs/$(ARCH)
LIB_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/public/lib$(BCM_INSTALL_SUFFIX_DIR)
HEADER_INSTALL_DIR    := $(BCM_FSBUILD_DIR)/public/include
ALLOWED_INCLUDE_PATHS := -I . \
                         -I $(BCM_FSBUILD_DIR)/public/include \
                         -I $(BCM_FSBUILD_DIR)/public/include/prplos \
                         -I $(BCM_FSBUILD_DIR)/private/include \
                         -I$(WIRELESS_IMPL_PATH)/main/components/proto/include \
                         -I$(WIRELESS_IMPL_PATH)/main/components/wlioctl/include \
                         -I$(WIRELESS_IMPL_PATH)/main/components/router/shared \
                         -I$(WIRELESS_IMPL_PATH)/main/src/include \
                         -I$(WIRELESS_IMPL_PATH)/main/src/shared/bcmwifi/include \
                         -I$(WIRELESS_IMPL_PATH)/sys/components/proto/include \
                         -I$(WIRELESS_IMPL_PATH)/sys/components/wlioctl/include \
                         -I$(WIRELESS_IMPL_PATH)/sys/src/include \
                         -I$(WIRELESS_IMPL_PATH)/sys/src/shared/bcmwifi/include \
                         -I$(WIRELESS_IMPL_PATH)/dhd/components/proto/include \
                         -I$(WIRELESS_IMPL_PATH)/dhd/components/wlioctl/include \
                         -I$(WIRELESS_IMPL_PATH)/dhd/components/shared \
                         -I$(WIRELESS_IMPL_PATH)/dhd/components/shared/proto \
                         -I$(WIRELESS_IMPL_PATH)/dhd/src/include \
                         -I$(WIRELESS_IMPL_PATH)/dhd/src/shared/bcmwifi/include

export ARCH BUILD_DIR CFLAGS LIB_INSTALL_DIR HEADER_INSTALL_DIR
export BCM_LIB_PATH CMS_LIB_PATH BCM_RPATH_LINK_OPTION
export BUILD_NEO_BDK BUILD_SMARTMESH_FOR_PRPL

# Final location of LIB for system image.  Only the BRCM build system needs to
# know about this.
FINAL_LIB_INSTALL_DIR := $(EXT_DEVICEFS_DIR)/usr/lib/amx/$(COMPONENT)/

ifneq ($(strip $(BUILD_BRCM_UNFWLCFG)),)
ifneq ($(strip $(BUILD_NEO_BDK))$(strip $(BUILD_SMARTMESH_FOR_PRPL)),)
COND_BUILD_TR181_WIFI := 1
endif
endif

ifneq ($(strip $(BUILD_BCM_WLAN_DPDCTL)),)
CFLAGS += -DBUILD_BCM_WLAN_DPDCTL
endif

ifeq ($(strip $(COND_BUILD_TR181_WIFI)),1)

conditional_build:
	echo "###### Building tr181-wifi ######"
	mkdir -p $(LOCAL_BUILD_SUBDIR)
	$(MAKE) -C $(LOCAL_BUILD_SUBDIR) -f $(CURDIR)/Makefile install
else
conditional_build:
	@echo "skipping $(LIB) (not configured)"
endif

clean:
	rm -f $(FINAL_LIB_INSTALL_DIR)/$(LIB)
	-mkdir -p $(LOCAL_BUILD_SUBDIR)
	-$(MAKE) -C $(LOCAL_BUILD_SUBDIR) -f $(CURDIR)/Makefile clean
	rm -rf objs

CONSUMER_RELEASE_BINARYONLY_PREPARE: delete_source

save_binaries:
ifneq ($(wildcard objs/$(ARCH)),)
	-$(MAKE) -C objs/$(ARCH) -f $(CURDIR)/Makefile ARCH=$(ARCH) save_binaries
endif

delete_source: save_binaries
	-$(MAKE) -f Makefile delete_source
	rm -rf objs

shell:
	@echo "Entering makefile debug shell (type exit to exit) >>>"
	@bash -i
	@echo "exiting debug shell."
