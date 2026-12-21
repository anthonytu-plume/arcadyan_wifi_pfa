EXE := rdd_xdsl

all install: conditional_build

EID_FILE = eid_bcm_bas_xdsl.txt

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
                         -I$(BCM_FSBUILD_DIR)/bcmdrivers/include \
                         -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD) \
                         -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD)

ALLOWED_LIB_DIRS      := /lib:/private/lib:/public/lib

export ARCH CFLAGS BCM_LD_FLAGS BCM_FSBUILD_DIR BCM_LIB_PATH BCM_RPATH_LINK_OPTION CMS_LIB_RPATH
export EXE_INSTALL_DIR CMS_COMMON_LIBS EXE

export LINUX_VER_STR TOOLCHAIN_PREFIX LIB_INSTALL_DIR


# Final location of EXE for system image.  Only the BRCM build system needs to
# know about this.
FINAL_EXE_INSTALL_DIR := $(INSTALL_DIR)/bin

BAS_SERVICES_LIB_DIR  := $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)/services


ifneq ($(strip $(BUILD_BRCM_BASE_SHELL)),)
conditional_build:
	@echo "skipping $(EXE) (not supported in baseshell build)"
else
ifneq ($(strip $(BUILD_DSL)),)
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
else
conditional_build:
	@echo "skipping $(EXE) (not configured)"
endif
endif

clean: generic_eid_file_clean
	rm -f $(FINAL_EXE_INSTALL_DIR)/$(EXE)
	if [ -d objs ]; then \
		$(MAKE) -C objs -f ../Makefile clean; \
		rm -rf objs; \
	fi

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

shell:
	bash -i
