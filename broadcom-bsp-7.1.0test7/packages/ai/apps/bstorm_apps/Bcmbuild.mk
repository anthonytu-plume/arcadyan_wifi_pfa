all install: conditional_build

ifeq ($(BCM_MODULAR_BUILD),)
  # Old way: infer location of make.common based on pwd.
  CURR_DIR := $(shell pwd)
  BUILD_DIR:=$(subst /packages, /packages,$(CURR_DIR))
  BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
  include $(BUILD_DIR)/make.common
else
  # New Modular Build way: EXT_BUILD_DIR must be set.
  # Also point BUILD_DIR to EXT_BUILD_DIR
  BUILD_DIR := $(EXT_BUILD_DIR)
  include $(EXT_BUILD_DIR)/make.common
endif

ARCH=$(PROFILE_ARCH)
EXE_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/bin
LIB_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/private/lib$(BCM_INSTALL_SUFFIX_DIR)

ALLOWED_INCLUDE_PATHS := -I. \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BCM_FSBUILD_DIR)/private/include \
                         -I$(BCM_FSBUILD_DIR)/bcmdrivers/include \
                         -I$(INC_BRCMSHARED_PUB_PATH)/$(BRCM_BOARD)

ALLOWED_LIB_DIRS      := /lib:/private/lib:/public/lib:/public/lib/tensorflow
PATH:=$(shell realpath ../../../../hostTools/ninja):$(PATH) 
export ARCH USER_ARCH CFLAGS BCM_LD_FLAGS BCM_FSBUILD_DIR CMS_OPTION_RPATH CMS_LIB_RPATH BCM_LIB_PATH CMS_LIB_PATH PATH
export EXE_INSTALL_DIR CMS_COMMON_LIBS BUILD_BCMIPC
export LINUX_VER_STR TOOLCHAIN_PREFIX LIB_INSTALL_DIR

FINAL_EXE_INSTALL_DIR := $(BCM_FSINSTALL_DIR)/bin
BAS_SERVICES_LIB_DIR  := $(BCM_FSINSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)/services
BUILD_BML_DIR         := rbb_bml
RELEASE_FILE          := $(shell echo *.tgz)

export FINAL_EXE_INSTALL_DIR BAS_SERVICES_LIB_DIR BUILD_BML_DIR RELEASE_FILE


ifneq ($(strip $(BUILD_BCM_BML)),)
ifneq ($(strip $(BUILD_BCM_BSTORM)),)
conditional_build:
	$(MAKE) -f Makefile install
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/init.d
	$(INSTALL) -p -m 755 bml.sh $(BCM_FSINSTALL_DIR)/etc/init.d
	(cd $(BCM_FSINSTALL_DIR)/etc/rc3.d; rm -f S89bml; ln -s ../init.d/bml.sh S89bml)
else
conditional_build:
	@echo "skipping BML (bstorm not configured)"
endif
else
conditional_build:
	@echo "skipping BML (not configured)"
endif

clean:
	-$(MAKE) -f Makefile $@

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean
	rm -rf rbb_bml.tar.gz
	rm -rf $(BUILD_BML_DIR)

CONSUMER_RELEASE_BINARYONLY_PREPARE: delete_source

save_binaries:
	$(MAKE) -f Makefile $@

delete_source: save_binaries
	-$(MAKE) -f Makefile clean
	-$(MAKE) -f Makefile $@

shell:
	@echo "Entering makefile debug shell (type exit to exit) >>>"
	@bash -i
	@echo "exiting debug shell."
