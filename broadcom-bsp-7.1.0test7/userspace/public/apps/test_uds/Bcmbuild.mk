EXE := obuspa

all install: conditional_build


CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common


ARCH=$(PROFILE_ARCH)
EXE_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/bin
LIB_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/public/lib

ALLOWED_INCLUDE_PATHS := -I. \
                         -I$(BCM_FSBUILD_DIR)/public/include  \
                         -I$(BCM_FSBUILD_DIR)/public/lib/include

ALLOWED_LIB_DIRS      := /lib:/private/lib:/public/lib:/lib/public
LIB_RPATH        = $(BCM_FSBUILD_DIR)$(subst :,:$(BCM_FSBUILD_DIR),$(ALLOWED_LIB_DIRS))

COMPILE_FLAGS :=

export ARCH BCM_LD_FLAGS BCM_FSBUILD_DIR BCM_RPATH_LINK_OPTION BCM_LIB_PATH
export EXE_INSTALL_DIR LIB_RPATH ALLOWED_INCLUDE_PATHS CMS_COMMON_LIBS EXE
export BUILD_LIBCURL_WITH_SSL BUILD_LIBCURL_WITH_HTTP2
export BUILD_WEB_SOCKETS BUILD_BRCM_OPENWRT COMPILE_FLAGS

export LINUX_VER_STR TOOLCHAIN_PREFIX
export PKG_CONFIG=$(if $(wildcard $(TOOLCHAIN_TOP)/$(TOOLCHAIN_USR_DIR)/bin/pkg-config),$(TOOLCHAIN_TOP)/$(TOOLCHAIN_USR_DIR)/bin/pkg-config,pkg-config)
export PKG_CONFIG_LIBDIR=$(LIB_INSTALL_DIR)
export PKG_CONFIG_PATH=$(LIB_INSTALL_DIR)/pkgconfig

# Final location of EXE for system image.  Only the BRCM build system needs to
# know about this.
FINAL_EXE_INSTALL_DIR := $(INSTALL_DIR)/bin

EEDIRS = $(sort $(dir $(wildcard */)))

.PHONY: test_uds cleanobj cleantest_uds clean distclean

ifneq ($(strip $(BUILD_USP)),)
ifneq ($(strip $(BUILD_OBUSPA)),)
ifneq ($(strip $(BUILD_OPEN_PLATFORM)),)
conditional_build:
	$(MAKE) -f Bcmbuild.mk test_uds
else
conditional_build:
	@echo "test_uds is built only if obuspa AND Openplatform are built"
endif
else ifneq ($(strip $(BCM_COND_HAVE_OBUSPA)),)
conditional_build:
	@echo "$(EXE) will be provided externally (not built by BDK build system)"
else
conditional_build:
	@echo "skipping $(EXE) (not configured)"
endif
else ifneq ($(strip $(BCM_COND_HAVE_OBUSPA)),)
conditional_build:
	@echo "$(EXE) will be provided externally (not built by BDK build system)"
else
conditional_build:
	@echo "skipping $(EXE) (not configured)"
endif

test_uds: BINARYNAME := test_uds
test_uds: OPSPKG_INFO := $(BINARYNAME)$(BEEP_PKT_INFO_SUFIX)
test_uds: OPSPKG_MANIFEST := $(BINARYNAME).manifest
test_uds:
	$(MAKE) -f Makefile install
	mkdir -p $(FINAL_EXE_INSTALL_DIR)
	mkdir -p ./tmppkg/bin
	mkdir -p ./tmppkg/etc/apparmor.d
	cp -p $(EXE)/$(EXE) ./tmppkg/bin/$(BINARYNAME)
	$(STRIP) ./tmppkg/bin/$(BINARYNAME)
	cp ./EE_OPS_HOSTEE/disallow-curl ./tmppkg/etc/apparmor.d/
	tar zcf $(BINARYNAME)$(BEEP_TAR_GZ_SUFIX) -C ./tmppkg .
	rm -rf ./tmppkg

	for d in ${EEDIRS}; do \
		echo "Working on ee dir $$d ...";\
		if [ -a $$d/$(OPSPKG_INFO) ]; then \
			echo "pkginfo.txt file: $$d/$(OPSPKG_INFO)";\
			if [ -a $$d/$(OPSPKG_MANIFEST) ]; then \
				echo "pkg manifest file: $$d/$(OPSPKG_MANIFEST)";\
				cp -fav $$d/$(OPSPKG_MANIFEST) .;\
				$(HOSTTOOLS_DIR)/beep/beepPkgBuilder -f $$d/$(OPSPKG_INFO);\
				rm -f $(OPSPKG_MANIFEST);\
			fi;\
		fi;\
	done

	mv -f  $(BEEP_TAR_GZ_PREFIX)*$(BINARYNAME)*$(BEEP_TAR_GZ_SUFIX) $(USERSPACE_DL_MODULES_BEEP_DIR)
	rm -f $(BINARYNAME)$(BEEP_TAR_GZ_SUFIX)

cleanobj:
	$(MAKE) -f Makefile clean

cleantest_uds: BINARYNAME := test_uds
cleantest_uds: cleanobj
	rm -f $(USERSPACE_DL_MODULES_BEEP_DIR)/$(BEEP_TAR_GZ_PREFIX)*$(BINARYNAME)*$(BEEP_TAR_GZ_SUFIX)

clean: cleantest_uds

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

shell:
	bash -i
