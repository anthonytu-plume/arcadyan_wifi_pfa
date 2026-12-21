#
# Top level Makefile for the packages/ai/apps subtree
# There is no BDK autodetect here.  All dependencies are manually coded here.
#

# The default target must come before make.common is included.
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

# Must dynamically set APPS because in the customer release, voice_sqm might be missing.
APPS = bstorm_apps tcaml

VSQM_PRESENT := $(shell if [ -d voice_sqm ]; then echo "1"; fi)

ifeq ($(strip $(VSQM_PRESENT)),1)
APPS += voice_sqm
endif

BHOME_PRESENT := $(shell if [ -d bhome ]; then echo "1"; fi)

ifeq ($(strip $(BHOME_PRESENT)),1)
APPS += bhome
endif

BVOICE_PRESENT := $(shell if [ -d bvoice ]; then echo "1"; fi)

ifeq ($(strip $(BVOICE_PRESENT)),1)
APPS += bvoice
endif

# In menuconfig, BUILD_BCM_BSTORM is used to mean the entire AI subsystem.
# The apps sub-directory contains various apps controlled by various other
# config variables, but at this level, we still use BUILD_BCM_BSTORM (or
# BUILD_TCAMLD) to control the build.  Each app can make its own decision
# about whether to compile or not based on its own config variable.
# LiteRT replaces the legacy runtime. Only TCAML currently supports it.
ifneq ($(strip $(BUILD_BCM_BSTORM_LITERT)),)
APPS :=
ifneq ($(strip $(BUILD_TCAMLD)),)
APPS := tcaml
AI_APPS_ENABLED := y
endif
else
ifneq ($(strip $(BUILD_BCM_BSTORM))$(strip $(BUILD_TCAMLD)),)
AI_APPS_ENABLED := y
endif
endif

ifneq ($(AI_APPS_ENABLED),)
conditional_build: $(APPS)
	@echo "====== done building packages/ai/apps $(APPS) ======"
else
conditional_build:
	@echo "skipping packages/ai/apps (no supported apps configured)"
endif

$(APPS):
	$(MAKE) -C $@ -f Bcmbuild.mk install

.PHONY: conditional_build bstorm_apps tcaml voice_sqm bhome bvoice


clean CONSUMER_RELEASE_BINARYONLY_PREPARE:
	$(MAKE) -C bstorm_apps -f Bcmbuild.mk $@
	$(MAKE) -C tcaml -f Bcmbuild.mk $@
ifeq ($(strip $(VSQM_PRESENT)),1)
	$(MAKE) -C voice_sqm -f Bcmbuild.mk $@
endif
ifeq ($(strip $(BHOME_PRESENT)),1)
	$(MAKE) -C bhome -f Bcmbuild.mk $@
endif
ifeq ($(strip $(BVOICE_PRESENT)),1)
	$(MAKE) -C bvoice -f Bcmbuild.mk $@
endif
