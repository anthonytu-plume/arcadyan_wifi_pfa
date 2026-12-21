appdir := $(realpath $(dir $(lastword $(MAKEFILE_LIST))))

EXE := psi_monitor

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


ARCH                  := $(PROFILE_ARCH)
EXE_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/private/bin
ALLOWED_INCLUDE_PATHS := -I. \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BCM_FSBUILD_DIR)/private/include \
                         -I$(BUILD_DIR)/userspace/public/include  \
                         -I$(BUILD_DIR)/userspace/private/include


ALLOWED_LIB_DIRS := /lib:/private/lib:/public/lib

export ARCH CFLAGS BCM_LD_FLAGS BCM_RPATH_LINK_OPTION BCM_LIB_PATH
export INSTALL_DIR EXE_INSTALL_DIR


# Final location of EXE for system image.  Only the BRCM build system needs to
# know about this.
FINAL_EXE_INSTALL_DIR := $(INSTALL_DIR)/bin


# Include kernel config if available to detect CONFIG_PSI
-include $(KERNEL_DIR)/include/config/auto.conf
-include $(KERNEL_DIR)/.config

# Fallback check for CONFIG_PSI if not yet exported in Make variables
ifeq ($(CONFIG_PSI),)
  CONFIG_PSI := $(shell [ -f $(KERNEL_DIR)/.config ] && grep -q "^CONFIG_PSI=y" $(KERNEL_DIR)/.config && echo y)
endif

# Determine whether to build psi_monitor:
# 1. If BUILD_PSI_MONITOR is explicitly set to y/dynamic/1, build it.
# 2. If BUILD_PSI_MONITOR is explicitly disabled (n/0/no), skip it.
# 3. Otherwise (unspecified), automatically enable if kernel has CONFIG_PSI=y.
ifneq ($(filter y dynamic 1,$(BUILD_PSI_MONITOR)),)
  COND_BUILD_PSI_MONITOR := 1
else ifeq ($(filter n 0 no,$(BUILD_PSI_MONITOR)),)
  ifeq ($(CONFIG_PSI),y)
    COND_BUILD_PSI_MONITOR := 1
  endif
endif


# Check if psi_ctl source exists (only built for internal developer builds when source is present)
ifeq ($(wildcard $(appdir)/psi_ctl.c),)
BUILD_PSI_CTL := n
else
BUILD_PSI_CTL ?= y
endif
export BUILD_PSI_CTL

ifeq ($(strip $(COND_BUILD_PSI_MONITOR)),1)

conditional_build:
	mkdir -p objs
	$(MAKE) -C objs -f ../Makefile install
	mkdir -p $(FINAL_EXE_INSTALL_DIR)
	cp -p $(EXE_INSTALL_DIR)/psi_monitor $(FINAL_EXE_INSTALL_DIR)
ifneq ($(filter y 1,$(BUILD_PSI_CTL)),)
	cp -p $(EXE_INSTALL_DIR)/psi_ctl $(FINAL_EXE_INSTALL_DIR)
else
	rm -f $(FINAL_EXE_INSTALL_DIR)/psi_ctl
endif
	mkdir -p $(INSTALL_DIR)/etc
ifneq ($(strip $(BUILD_PRPL_FEEDS)),)
	install -p -m 644 psi_monitor.conf.prpl $(INSTALL_DIR)/etc/psi_monitor.conf
else
	install -p -m 644 psi_monitor.conf.example $(INSTALL_DIR)/etc/psi_monitor.conf
endif

else

conditional_build:
	@echo "Skipping $(EXE) (not configured)"

endif


clean:
	rm -f $(FINAL_EXE_INSTALL_DIR)/psi_monitor
	rm -f $(FINAL_EXE_INSTALL_DIR)/psi_ctl
	rm -f $(EXE_INSTALL_DIR)/psi_monitor
	rm -f $(EXE_INSTALL_DIR)/psi_ctl
	rm -f $(INSTALL_DIR)/etc/psi_monitor.conf
	-mkdir -p objs
	-$(MAKE) -C objs -f ../Makefile clean
	rm -rf objs


CONSUMER_RELEASE_BINARYONLY_PREPARE: delete_source

# apps do not need to support multi-arch
save_binaries:
ifneq ($(wildcard objs),)
	-$(MAKE) -C objs -f ../Makefile save_binaries
endif

delete_source: save_binaries
	-$(MAKE) -f Makefile delete_source
	rm -rf objs


shell:
	@echo "Entering makefile debug shell (type exit to exit) >>>"
	@bash -i
	@echo "exiting debug shell."
