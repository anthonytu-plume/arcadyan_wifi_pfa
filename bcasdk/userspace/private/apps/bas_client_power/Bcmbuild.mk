EXE := rdd_power

all install: conditional_build

EID_FILE = eid_bcm_bas_power.txt

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

ifneq ($(strip $(BRCM_DRIVER_WIRELESS)),)
include $(BUILD_DIR)/make.wlan
endif


ARCH=$(PROFILE_ARCH)
EXE_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/bin
LIB_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/public/lib

ALLOWED_INCLUDE_PATHS := -I. \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BCM_FSBUILD_DIR)/private/include

ifneq ($(strip $(BRCM_DRIVER_WIRELESS)),)
ALLOWED_INCLUDE_PATHS += -I$(WIRELESS_DRIVER_PATH)/include \
                         -I$(WIRELESS_DRIVER_PATH)/shared/bcmwifi/include
endif

ALLOWED_LIB_DIRS      := /lib:/private/lib:/public/lib

export ARCH CFLAGS BCM_LD_FLAGS BCM_FSBUILD_DIR BCM_LIB_PATH BCM_RPATH_LINK_OPTION CMS_LIB_RPATH
export EXE_INSTALL_DIR CMS_COMMON_LIBS EXE

export LINUX_VER_STR TOOLCHAIN_PREFIX LIB_INSTALL_DIR


# Final location of EXE for system image.  Only the BRCM build system needs to
# know about this.
FINAL_EXE_INSTALL_DIR := $(INSTALL_DIR)/bin

BAS_SERVICES_LIB_DIR  := $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)/services


ifneq ($(strip $(BUILD_BAS2)),)
conditional_build: generic_eid_file_install
	mkdir -p objs
	$(MAKE) -C objs -f ../Makefile install
	mkdir -p $(FINAL_EXE_INSTALL_DIR)
	cp -p $(EXE_INSTALL_DIR)/$(EXE) $(FINAL_EXE_INSTALL_DIR)
else
conditional_build:
	@echo "skipping $(EXE) (not configured)"
endif

clean: generic_eid_file_clean
	rm -f $(FINAL_EXE_INSTALL_DIR)/$(EXE)
	-mkdir -p objs
	-$(MAKE) -C objs -f ../Makefile clean
	rm -rf objs

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

shell:
	bash -i
