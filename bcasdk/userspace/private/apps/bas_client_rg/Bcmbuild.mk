EXE    := rdd_rg

EID_FILE = eid_bcm_bas_rg_bdk.txt

all install: conditional_build


CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common


ARCH                  := $(PROFILE_ARCH)
EXE_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/private/bin
ALLOWED_INCLUDE_PATHS := -I. \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BUILD_DIR)/userspace/public/include/$(OALDIR) \
                         -I$(BUILD_DIR)/userspace/private/include  \
                         -I$(BUILD_DIR)/userspace/private/include/$(OALDIR) \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BCM_FSBUILD_DIR)/private/include \
                         -I$(BCM_FSBUILD_DIR)/bcmdrivers/include

ALLOWED_LIB_DIRS := /lib:/private/lib:/public/lib


# Remove all mdm_cbk_* and bcm_*_hal libs from CMS_CORE_LIBS.  The local
# Makefile will specify which mdm_cbk and hal libs it needs.
MDM_CORE_LIBS := $(patsubst -lmdm_cbk_%,,$(CMS_CORE_LIBS))
MDM_CORE_LIBS := $(patsubst -lbcm_%_hal,,$(MDM_CORE_LIBS))

export CMS_COMMON_LIBS MDM_CORE_LIBS

export ARCH CFLAGS BCM_LD_FLAGS BCM_RPATH_LINK_OPTION BCM_LIB_PATH
export BCM_FSBUILD_DIR EXE_INSTALL_DIR CMS_COMMON_LIBS EXE
export BUILD_BDK_SYSTEM_MANAGEMENT BUILD_DBUS

export LINUX_VER_STR TOOLCHAIN_PREFIX LIB_INSTALL_DIR


# Final location of EXE for system image.  Only the BRCM build system needs to
# know about this.
FINAL_EXE_INSTALL_DIR := $(INSTALL_DIR)/bin

BAS_SERVICES_LIB_DIR  := $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)/services

PACKAGE_NAME = rdd_rg
OPSPKG_INFO = $(PACKAGE_NAME)$(BEEP_PKT_INFO_SUFIX)
OPS_TAR_GZ = $(BEEP_TAR_GZ_PREFIX)$(PACKAGE_NAME)$(BEEP_TAR_GZ_SUFIX)
OPS_MANIFEST_SUFIX=.manifest
OPSPKG_MANIFEST=$(PACKAGE_NAME)$(OPS_MANIFEST_SUFIX)

EEDIRS = $(sort $(dir $(wildcard */)))

ifneq ($(strip $(BUILD_DBUS)),)
ifneq ($(strip $(BUILD_DISTRIBUTED_MDM)),)
COND_BUILD_BCM_DBUS_MDM := 1
endif
endif

# When we do a Openwrt+BDK build, BUILD_UBUS is not defined, but UBus is built on the Openwrt side.
# We need to indicate to the the BDK system that UBus is in use.  (bcm_zbus_intf needs this)
# These variables are set in build/Bcmwrt.mk
# BCM_COND_HAVE_UBUS=y
# BCM_COND_HAVE_LIBUBOX=y
ifneq ($(strip $(BUILD_UBUS))$(strip $(BCM_COND_HAVE_UBUS)),)
ifneq ($(strip $(BUILD_DISTRIBUTED_MDM)),)
COND_BUILD_BCM_UBUS_MDM := 1
endif
endif

ifneq ($(strip $(BUILD_BAS2)),)
ifneq ($(strip $(COND_BUILD_BCM_DBUS_MDM))$(strip $(COND_BUILD_BCM_UBUS_MDM)),)
ifneq ($(strip $(BUILD_BDK_SYSTEM_MANAGEMENT)),)
ifneq ($(strip $(BUILD_OPS_BAS)),)
conditional_build: $(OPS_TAR_GZ)
else
conditional_build: generic_eid_file_install
	mkdir -p objs
	$(MAKE) -C objs -f ../Makefile install
	mkdir -p $(FINAL_EXE_INSTALL_DIR)
	cp -p $(EXE_INSTALL_DIR)/$(EXE) $(FINAL_EXE_INSTALL_DIR)
endif
else
conditional_build:
	@echo "skipping $(EXE) (not configured)"
endif
else
conditional_build:
	@echo "skipping $(EXE) (not configured)"
endif
else
conditional_build:
	@echo "skipping $(EXE) (not configured)"
endif

$(OPS_TAR_GZ): generic_eid_file_install
	mkdir -p objs
	$(MAKE) -C objs -f ../Makefile install
	mkdir -p ./tmppkg/bin
	install -p -t ./tmppkg/bin/  $(EXE_INSTALL_DIR)/$(EXE)
	$(STRIP) ./tmppkg/bin/$(EXE)
	tar zcf $(EXE)$(BEEP_TAR_GZ_SUFIX) -C ./tmppkg .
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

	mv -f  $(BEEP_TAR_GZ_PREFIX)*$(PACKAGE_NAME)*$(BEEP_TAR_GZ_SUFIX) $(USERSPACE_DL_MODULES_BEEP_DIR)
	rm -f $(EXE)$(BEEP_TAR_GZ_SUFIX)


clean: generic_eid_file_clean
	rm -f $(FINAL_EXE_INSTALL_DIR)/$(EXE)
	rm -f $(USERSPACE_DL_MODULES_BEEP_DIR)/$(BEEP_TAR_GZ_PREFIX)*_$(PACKAGE_NAME)_*$(BEEP_TAR_GZ_SUFIX) $(USERSPACE_DL_MODULES_BEEP_DIR)/Packages
	-mkdir -p objs
	-$(MAKE) -C objs -f ../Makefile clean
	rm -rf objs

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

shell:
	bash -i
