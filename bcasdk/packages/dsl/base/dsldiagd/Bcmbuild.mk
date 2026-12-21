EXE := dsldiagd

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
# install directly to fs.install
EXE_INSTALL_DIR       := $(BCM_FSINSTALL_DIR)/bin
ALLOWED_INCLUDE_PATHS := -I. \
                         -I$(BCM_FSBUILD_DIR)/include \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BCM_FSBUILD_DIR)/private/include \
                         -I$(BCM_FSBUILD_DIR)/bcmdrivers/include

ALLOWED_LIB_DIRS := /lib:/private/lib:/public/lib

export BUILD_DSL BUILD_BEEP_DSLDIAGD BUILD_BRCM_CMS CMS_ACTION_LOG BUILD_ETHSWCTL
export ARCH CFLAGS BCM_LD_FLAGS BCM_RPATH_LINK_OPTION BCM_LIB_PATH
export EXE_INSTALL_DIR

# Ensure ethswctl is built first if enabled
ETHSWCTL_DEP :=
ifneq ($(strip $(BUILD_ETHSWCTL)),)
ETHSWCTL_DEP := ethswctl_check
endif


# ================== Begin BEEP stuff =====================================
#
# TODO: move all BEEP stuff to a separate directory, with a dependson: private/apps/dsldiagd

PACKAGE_NAME = dsldiagd
BEEPPKG_INFO = $(PACKAGE_NAME)$(BEEP_PKT_INFO_SUFIX)
BEEP_TAR_GZ = $(BEEP_TAR_GZ_PREFIX)$(PACKAGE_NAME)$(BEEP_TAR_GZ_SUFIX)
BEEP_MANIFEST_SUFIX=.manifest
BEEPPKG_MANIFEST=$(PACKAGE_NAME)$(BEEP_MANIFEST_SUFIX)
EEDIRS = $(sort $(dir $(wildcard */)))

ifeq ($(strip $(PROFILE_ARCH)),aarch64)
LIBDIR_NAME = lib64
else
LIBDIR_NAME = lib
endif

$(BEEP_TAR_GZ): build_exe
	mkdir -p ./pkg/bin
	mkdir -p ./pkg/lib
	mkdir -p ./pkg/$(LIBDIR_NAME)
	ln -sf busybox route 
	mv route ./pkg/bin 
	cp objs/$(EXE) .
	install -m 755 $(EXE) ./pkg/bin
	$(STRIP) ./pkg/bin/$(EXE)
	cp -f $(BCM_FSINSTALL_DIR)/lib/libxdslctl.so ./pkg/$(LIBDIR_NAME)
	tar zcf $(EXE)$(BEEP_TAR_GZ_SUFIX) -C ./pkg .
	rm -rf ./pkg
	mkdir -p $(USERSPACE_DL_MODULES_BEEP_DIR)

	for d in ${EEDIRS}; do \
	   #echo "Working on ee dir $$d ...";\
	   if [ -a $$d/$(BEEPPKG_INFO) ]; then \
	     echo "pkginfo.txt file: $$d/$(BEEPPKG_INFO)";\
		 if [ -a $$d/$(BEEPPKG_MANIFEST) ]; then \
           echo "pkg manifest file: $$d/$(BEEPPKG_MANIFEST)";\
           cp -fav $$d/$(BEEPPKG_MANIFEST) .;\
           $(HOSTTOOLS_DIR)/beep/beepPkgBuilder -f $$d/$(BEEPPKG_INFO);\
           rm -f $(BEEPPKG_MANIFEST);\
         fi;\
	   fi;\
    done
    
	mv -f  $(BEEP_TAR_GZ_PREFIX)*$(PACKAGE_NAME)*$(BEEP_TAR_GZ_SUFIX) $(USERSPACE_DL_MODULES_BEEP_DIR)
	rm -f $(EXE)$(BEEP_TAR_GZ_SUFIX)
	rm -f $(EXE)

# ============  End BEEP stuff=============================================


ifneq ($(strip $(BUILD_BEEP_DSLDIAGD)),)
conditional_build: $(BEEP_TAR_GZ)
else
ifneq ($(strip $(BUILD_DSLDIAGD)),)
conditional_build: build_exe
else
conditional_build:
	@echo "skipping $(EXE) (not configured)"
endif
endif


build_exe: $(ETHSWCTL_DEP)
	mkdir -p objs
	$(MAKE) -C objs -f ../Makefile install

ethswctl_check:
	@if [ ! -f "$(BCM_FSBUILD_DIR)/private/lib$(BCM_INSTALL_SUFFIX_DIR)/libethswctl.so" ]; then \
		echo "Building required dependency: ethswctl..."; \
		$(MAKE) -C $(BCM_PKGDIR)/common/base/ethswctl || exit 1; \
	fi


clean:
	-mkdir -p objs
	-$(MAKE) -C objs -f ../Makefile clean
	rm -rf objs
	rm -f $(USERSPACE_DL_MODULES_BEEP_DIR)/$(BEEP_TAR_GZ_PREFIX)*$(PACKAGE_NAME)*$(BEEP_TAR_GZ_SUFIX) $(USERSPACE_DL_MODULES_BEEP_DIR)/Packages


CONSUMER_RELEASE_BINARYONLY_PREPARE: binaryonly_prepare

binaryonly_prepare:
	mkdir -p objs
	-$(MAKE) -C objs -f ../Makefile binaryonly_prepare
	rm -rf objs


shell:
	@echo "Entering makefile debug shell (type exit to exit) >>>"
	@bash -i
	@echo "exiting debug shell."


.PHONY: all install conditional_build build_exe clean binaryonly_prepare shell ethswctl_check
