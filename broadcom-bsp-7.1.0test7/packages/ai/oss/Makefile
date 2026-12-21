#
# Top level Makefile for the packages/ai/oss subtree
# There is no BDK autodetect here.  All dependencies are manually coded here.
# tensorflow is used by the legacy TFLite flow; litert replaces it when
# BUILD_BCM_BSTORM_LITERT is set.  Future oss packages needed by
# the AI subsystem should be added here.
#

# The default target must come before make.common is included.
all: oss_pkgs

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

ifneq ($(strip $(BUILD_BCM_BSTORM_LITERT)),)
OSS_PKGS = litert
else
OSS_PKGS = tensorflow
endif

oss_pkgs: $(OSS_PKGS)
	@echo "====== done building: packages/ai/oss $(OSS_PKGS) ======"

tensorflow litert:
	$(MAKE) -C $@ -f Bcmbuild.mk install

.PHONY: all oss_pkgs tensorflow litert


clean:
	$(MAKE) -C tensorflow -f Bcmbuild.mk $@
	$(MAKE) -C litert -f Bcmbuild.mk $@

