default: all

name	:= $(lastword $(MAKEFILE_LIST))
mdir	:= $(realpath $(dir $(name)))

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

ARCH                       := $(PROFILE_ARCH)
TCAML_SRC                  := tcaml-src
TCAML_SRC_PATH             := $(mdir)/$(TCAML_SRC)
TCAML_RELEASE_INTERNAL_TAR := $(wildcard brcm_tcaml_v*.tgz)
TCAML_RELEASE_TAR_WILDCARD := brcm_tcaml_*.tgz
TCAML_RELEASE_TAR          := $(wildcard $(TCAML_RELEASE_TAR_WILDCARD))


ifneq ($(wildcard make.remote),)
# Get source code from git.  Used by Broadcom internal builds.
include make.remote
else ifneq ($(TCAML_RELEASE_INTERNAL_TAR),)
$(TCAML_SRC):
	mkdir -p $(TCAML_SRC)
	cd $(TCAML_SRC) && tar --strip-components=1 -z -x -f ../$(TCAML_RELEASE_INTERNAL_TAR)
else ifneq ($(TCAML_RELEASE_TAR),)
$(TCAML_SRC):
	mkdir -p $(TCAML_SRC)
	cd $(TCAML_SRC) && tar --strip-components=2 -z -x -f ../$(TCAML_RELEASE_TAR)
else
$(TCAML_SRC):
	tar xf $(wildcard mlmodel_*_tcaml_*.tgz)
	mkdir -p $(TCAML_SRC)
	cd $(TCAML_SRC) && tar --strip-components=2 -z -x -f ../$(TCAML_RELEASE_TAR_WILDCARD)
endif

export CHIP=$(BRCM_CHIP)
export ARCH CFLAGS CPPFLAGS TCAML_SRC TCAML_SRC_PATH mdir BUILD_TCAMLD INSTALL_DIR BUILD_DIR
export TCAML_GIT_SHA TCAML_GIT_REPO
export BUILD_SYSV_INIT EXE
export BUILD_TCAMLD_USES_BSTORM
export BUILD_TCAMLD_USES_RUNNER
export BUILD_TCAMLD_USES_TFLITE_BSTORM
export BUILD_TCAMLD_USES_RUNNER
export BUILD_BCM_CLASSIFY
export BUILD_DEC

# Backend mode is determined by the profile, independent of shipped assets.
BUILD_TCAMLD_USES_LITERT :=
ifneq ($(strip $(BUILD_BCM_BSTORM_LITERT)),)
ifneq ($(strip $(BUILD_TCAMLD)),)
BUILD_TCAMLD_USES_LITERT := y
TCAML_LITERT_DISPATCH_DIR := /$(EXTRALIBDIR_NAME)$(BCM_INSTALL_SUFFIX_DIR)
endif
endif
export BUILD_TCAMLD_USES_LITERT TCAML_LITERT_DISPATCH_DIR

.PHONY: git_clone

ifneq ($(strip $(BUILD_TCAMLD)),)

all install save_binaries: $(TCAML_SRC)

all install save_binaries clean:
	$(MAKE) $@ -f Bcmbuild-lib.mk
	$(MAKE) $@ -f Bcmbuild-app.mk

all-lib install-lib all-app install-app: $(TCAML_SRC)

all-lib install-lib clean-lib all-app install-app clean-app:
	@# deduce the make invocation by splitting target name according to -
	@# for example for all-lib : $(MAKE) all -f Bcmbuild-lib.mk
	$(MAKE) $(word 1, $(subst -, ,$@)) -f Bcmbuild-$(word 2, $(subst -, ,$@)).mk

# TODO: the logic for saving tcaml binaries might be outside of the standard SDK.  Unify logic.
save_binaries:
	-$(MAKE) -f Bcmbuild-lib.mk $@
	-$(MAKE) -f Bcmbuild-app.mk $@

else
all install clean all-lib install-lib clean-lib all-app install-app clean-app:
	@echo "Skipping $@ (not configured)"

save_binaries:
	@echo "Skipping $@ (not configured, no binaries to save)"
endif

CONSUMER_RELEASE_BINARYONLY_PREPARE: delete_source

delete_source: save_binaries
	-$(MAKE) -f Bcmbuild-lib.mk clean
	-$(MAKE) -f Bcmbuild-app.mk clean
	@rm -rf $(TCAML_SRC)
	@rm -f Makefile-lib.fullsrc Makefile-app.fullsrc make.remote $(TCAML_SRC_TARBALL)
