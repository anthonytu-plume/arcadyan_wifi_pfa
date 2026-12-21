EXES   := ethoamd ethoamctl

all install: conditional_build

ifeq ($(BCM_MODULAR_BUILD),)
  # Old way: infer location of make.common based on pwd.
  CURR_DIR := $(shell pwd)
  BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
  BUILD_DIR:=$(word 1, $(BUILD_DIR))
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
                         -I$(BCM_FSBUILD_DIR)/public/include

ALLOWED_LIB_DIRS := /lib:/private/lib:/public/lib:/public/lib64:/public/lib32

export CFLAGS BCM_LD_FLAGS
export BCM_FSBUILD_DIR EXE_INSTALL_DIR EXES

# Final location of the executables for the system image.  Only the BRCM build
# system needs to know about this.
FINAL_EXE_INSTALL_DIR := $(INSTALL_DIR)/bin

ifeq ($(strip $(DESKTOP_LINUX)),y)
conditional_build:
	@echo "skipping ethoam (not supported in desktop build)"
else

ifneq ($(strip $(BUILD_ETHOAM)),)

conditional_build:
	mkdir -p objs
	$(MAKE) -C objs -f ../Makefile install
	mkdir -p $(FINAL_EXE_INSTALL_DIR)
	for e in $(EXES); do cp -p $(EXE_INSTALL_DIR)/$$e $(FINAL_EXE_INSTALL_DIR); done

else

conditional_build:
	@echo "Skipping ethoam (not configured)"

endif

endif


clean:
	for e in $(EXES); do rm -f $(FINAL_EXE_INSTALL_DIR)/$$e; done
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
