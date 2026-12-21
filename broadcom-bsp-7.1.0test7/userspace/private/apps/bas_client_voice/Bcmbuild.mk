EXE := rdd_client_voice

all install: conditional_build

# Provides a standard way for SMD to start and stop applications, by linking EID with executable name
# Implementation of this mechanism is generic to many apps and BAS clients, and is in make.common
EID_FILE = eid_bcm_bas_client_voice.txt

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common


ARCH=$(PROFILE_ARCH)
EXE_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/bin
LIB_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/public/lib

ALLOWED_INCLUDE_PATHS := -I. \
                         -I$(BUILD_DIR)/userspace/public/include  \
                         -I$(BUILD_DIR)/userspace/public/include/$(OALDIR) \
                         -I$(BUILD_DIR)/userspace/private/include  \
                         -I$(BUILD_DIR)/userspace/private/include/$(OALDIR) \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BCM_FSBUILD_DIR)/private/include \
                         -I$(BCM_FSBUILD_DIR)/bcmdrivers/include

ALLOWED_LIB_DIRS      := /lib:/private/lib:/public/lib

# Remove all mdm_cbk_* and bcm_*_hal libs from CMS_CORE_LIBS.  The local
# Makefile will specify which mdm_cbk and hal libs it needs.
MDM_CORE_LIBS := $(patsubst -lmdm_cbk_%,,$(CMS_CORE_LIBS))
MDM_CORE_LIBS := $(patsubst -lbcm_%_hal,,$(MDM_CORE_LIBS))

export CMS_COMMON_LIBS MDM_CORE_LIBS

LIBS :=
ifneq ($(strip $(BUILD_BRCM_BDK)),)
   LIBS += -lbcm_comp_md -lmdm_cli
endif

export ARCH LIBS CFLAGS BCM_LD_FLAGS BCM_RPATH_LINK_OPTION BCM_LIB_PATH
export BCM_FSBUILD_DIR EXE_INSTALL_DIR CMS_COMMON_LIBS EXE

export LINUX_VER_STR TOOLCHAIN_PREFIX LIB_INSTALL_DIR


# Final location of EXE for system image.  Only the BRCM build system needs to
# know about this.
FINAL_EXE_INSTALL_DIR := $(INSTALL_DIR)/bin

BAS_SERVICES_LIB_DIR  := $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)/services


ifneq ($(strip $(BUILD_BAS2)),)
ifneq ($(strip $(BRCM_VOICE_SUPPORT)),)
conditional_build: generic_eid_file_install
	mkdir -p objs
	$(MAKE) -C objs -f ../Makefile install
	mkdir -p $(FINAL_EXE_INSTALL_DIR)
	cp -p $(EXE_INSTALL_DIR)/$(EXE) $(FINAL_EXE_INSTALL_DIR)
else
conditional_build:
	@echo "skipping $(EXE) (voice not configured)"
endif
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
