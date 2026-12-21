EXE := rdd
RG_CLIENT := rgclient
LIB_BAS_CLIENT := librdd-client.so
LIB_SENTINEL := libsentinel.so
WIFI_CLIENT := rdd_wifi
WIFI_HAL := wifi_hal_test

all install: conditional_build

EID_FILE = eid_bcm_basd.txt

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common


ARCH=$(PROFILE_ARCH)
EXE_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/bin
LIB_PRIVATE_DIR       := $(BCM_FSBUILD_DIR)/private/lib
LIB_PUBLIC_DIR        := $(BCM_FSBUILD_DIR)/public/lib

ALLOWED_INCLUDE_PATHS := -I. \
                         -I$(BUILD_DIR)/userspace/public/include  \
                         -I$(BUILD_DIR)/userspace/public/include/$(OALDIR) \
                         -I$(BUILD_DIR)/userspace/private/include  \
                         -I$(BUILD_DIR)/userspace/private/include/$(OALDIR) \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BCM_FSBUILD_DIR)/private/include \
                         -I$(BCM_FSBUILD_DIR)/bcmdrivers/include

HEADER_INSTALL_DIR    := $(BCM_FSBUILD_DIR)/private/include

ALLOWED_LIB_DIRS      := /lib:/private/lib:/public/lib:/lib/public
LIB_RPATH        = $(BCM_FSBUILD_DIR)$(subst :,:$(BCM_FSBUILD_DIR),$(ALLOWED_LIB_DIRS))

export ARCH CFLAGS BCM_LD_FLAGS BCM_FSBUILD_DIR CMS_OPTION_RPATH CMS_LIB_RPATH CMS_LIB_PATH
export EXE_INSTALL_DIR LIB_RPATH HEADER_INSTALL_DIR CMS_COMMON_LIBS EXE
export BUILD_LIBCURL_WITH_SSL BUILD_LIBCURL_WITH_HTTP2
export BUILD_GENCFG_TOOLS
export LIB_BAS_CLIENT RG_CLIENT LIB_SENTINEL WIFI_CLIENT WIFI_HAL

export LINUX_VER_STR TOOLCHAIN_PREFIX LIB_PRIVATE_DIR LIB_PUBLIC_DIR
export PKG_CONFIG=$(if $(wildcard $(TOOLCHAIN_TOP)/$(TOOLCHAIN_USR_DIR)/bin/pkg-config),$(TOOLCHAIN_TOP)/$(TOOLCHAIN_USR_DIR)/bin/pkg-config,pkg-config)
export PKG_CONFIG_LIBDIR=$(LIB_PRIVATE_DIR)
export PKG_CONFIG_PATH=$(LIB_PRIVATE_DIR)/pkgconfig

# Final location of EXE for system image.  Only the BRCM build system needs to
# know about this.
FINAL_EXE_INSTALL_DIR := $(INSTALL_DIR)/bin
FINAL_LIB_INSTALL_DIR := $(INSTALL_DIR)/lib

BAS_SERVICES_LIB_DIR  := $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)/services

BAS_ETC_DIR   := $(INSTALL_DIR)/etc/bas
BAS_REAL_DIR   := /data/bas


#####################################################
# BAS2 does not need any configuration file locally #
#####################################################

PACKAGE_NAME = rdd
OPSPKG_INFO = $(PACKAGE_NAME)$(BEEP_PKT_INFO_SUFIX)
OPS_TAR_GZ = $(BEEP_TAR_GZ_PREFIX)$(PACKAGE_NAME)$(BEEP_TAR_GZ_SUFIX)
OPS_MANIFEST_SUFIX=.manifest
OPSPKG_MANIFEST=$(PACKAGE_NAME)$(OPS_MANIFEST_SUFIX)

RGCLIENT_PACKAGE_NAME = rgclient
RGCLIENT_OPSPKG_INFO = $(RGCLIENT_PACKAGE_NAME)$(BEEP_PKT_INFO_SUFIX)
RGCLIENT_OPSPKG_MANIFEST=$(RGCLIENT_PACKAGE_NAME)$(OPS_MANIFEST_SUFIX)

WIFICLIENT_PACKAGE_NAME = rdd_wifi
WIFICLIENT_OPSPKG_INFO = $(WIFICLIENT_PACKAGE_NAME)$(BEEP_PKT_INFO_SUFIX)
WIFICLIENT_OPSPKG_MANIFEST=$(WIFICLIENT_PACKAGE_NAME)$(OPS_MANIFEST_SUFIX)

EEDIRS = $(sort $(dir $(wildcard */)))

ifneq ($(strip $(BUILD_BAS2))$(strip $(BUILD_RDD)),)
ifneq ($(strip $(BUILD_OPS_BAS)),)
conditional_build: $(OPS_TAR_GZ)
else
conditional_build: generic_eid_file_install
	$(MAKE) -f Makefile install  CURRENT_BUILD_BAS_VENDOR="RG"
	mkdir -p $(FINAL_EXE_INSTALL_DIR)
	cp -p $(EXE_INSTALL_DIR)/$(EXE) $(FINAL_EXE_INSTALL_DIR)
	cp -p $(EXE_INSTALL_DIR)/$(RG_CLIENT) $(FINAL_EXE_INSTALL_DIR)
	cp -p $(LIB_PRIVATE_DIR)/$(LIB_BAS_CLIENT) $(FINAL_LIB_INSTALL_DIR)
	cp -p $(LIB_PRIVATE_DIR)/$(LIB_SENTINEL) $(FINAL_LIB_INSTALL_DIR)
	ln -sf $(BAS_REAL_DIR) $(BAS_ETC_DIR)
	$(MAKE) -f Makefile install_wifi  CURRENT_BUILD_BAS_VENDOR="WIFI"
	cp -p $(EXE_INSTALL_DIR)/$(WIFI_CLIENT) $(FINAL_EXE_INSTALL_DIR)
	cp -p $(EXE_INSTALL_DIR)/$(WIFI_HAL) $(FINAL_EXE_INSTALL_DIR)
endif
else
conditional_build:
	@echo "skipping $(EXE) (not configured)"
endif

$(OPS_TAR_GZ): generic_eid_file_install
	$(MAKE) -f Makefile install  CURRENT_BUILD_BAS_VENDOR="RG"
	cp -p $(LIB_PRIVATE_DIR)/$(LIB_BAS_CLIENT) $(FINAL_LIB_INSTALL_DIR)
	cp -p $(LIB_PRIVATE_DIR)/$(LIB_SENTINEL) $(FINAL_LIB_INSTALL_DIR)
	ln -sf $(BAS_REAL_DIR) $(BAS_ETC_DIR)
	$(MAKE) -f Makefile install_wifi  CURRENT_BUILD_BAS_VENDOR="WIFI"
	cp -p $(EXE_INSTALL_DIR)/$(WIFI_CLIENT) $(FINAL_EXE_INSTALL_DIR)
	cp -p $(EXE_INSTALL_DIR)/$(WIFI_HAL) $(FINAL_EXE_INSTALL_DIR)
	mkdir -p ./tmppkg/bin
	install -p -t ./tmppkg/bin/  $(EXE_INSTALL_DIR)/$(EXE)
	$(STRIP) ./tmppkg/bin/$(EXE)
	cp -f startScript ./tmppkg/bin/
	tar zcf $(EXE)$(BEEP_TAR_GZ_SUFIX) -C ./tmppkg .
	rm -rf ./tmppkg
	mkdir -p ./tmppkg/bin
	install -p -t ./tmppkg/bin/  $(EXE_INSTALL_DIR)/$(RG_CLIENT)
	$(STRIP) ./tmppkg/bin/$(RG_CLIENT)
	tar zcf $(RG_CLIENT)$(BEEP_TAR_GZ_SUFIX) -C ./tmppkg .
	rm -rf ./tmppkg
#	mkdir -p ./tmppkg/bin
#	install -p -t ./tmppkg/bin/  $(EXE_INSTALL_DIR)/$(WIFI_CLIENT)
#	install -p -t ./tmppkg/bin/  $(EXE_INSTALL_DIR)/$(WIFI_HAL)
#	$(STRIP) ./tmppkg/bin/$(WIFI_CLIENT)
#	$(STRIP) ./tmppkg/bin/$(WIFI_HAL)
#	tar zcf $(WIFI_CLIENT)$(BEEP_TAR_GZ_SUFIX) -C ./tmppkg .
#	rm -rf ./tmppkg
	mkdir -p $(USERSPACE_DL_MODULES_BEEP_DIR)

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
		if [ -a $$d/$(RGCLIENT_OPSPKG_INFO) ]; then \
			echo "pkginfo.txt file: $$d/$(RGCLIENT_OPSPKG_INFO)";\
			if [ -a $$d/$(RGCLIENT_OPSPKG_MANIFEST) ]; then \
				echo "pkg manifest file: $$d/$(RGCLIENT_OPSPKG_MANIFEST)";\
				cp -fav $$d/$(RGCLIENT_OPSPKG_MANIFEST) .;\
				$(HOSTTOOLS_DIR)/beep/beepPkgBuilder -f $$d/$(RGCLIENT_OPSPKG_INFO);\
				rm -f $(RGCLIENT_OPSPKG_MANIFEST);\
			fi;\
		fi;\
	done

	mv -f  $(BEEP_TAR_GZ_PREFIX)*$(PACKAGE_NAME)*$(BEEP_TAR_GZ_SUFIX) $(USERSPACE_DL_MODULES_BEEP_DIR)
	mv -f  $(BEEP_TAR_GZ_PREFIX)*$(RGCLIENT_PACKAGE_NAME)*$(BEEP_TAR_GZ_SUFIX) $(USERSPACE_DL_MODULES_BEEP_DIR)
	rm -f $(EXE)$(BEEP_TAR_GZ_SUFIX)
	rm -f $(RG_CLIENT)$(BEEP_TAR_GZ_SUFIX)
#	rm -f $(WIFI_CLIENT)$(BEEP_TAR_GZ_SUFIX)


clean: generic_eid_file_clean
	rm -f $(FINAL_EXE_INSTALL_DIR)/$(EXE)
	rm -f $(FINAL_EXE_INSTALL_DIR)/$(RG_CLIENT)
	rm -f $(FINAL_EXE_INSTALL_DIR)/$(WIFI_CLIENT)
	rm -f $(FINAL_EXE_INSTALL_DIR)/$(WIFI_HAL)
	rm -f $(FINAL_LIB_INSTALL_DIR)/$(LIB_BAS_CLIENT)
	rm -f $(FINAL_LIB_INSTALL_DIR)/$(LIB_SENTINEL)
	rm -rf $(BAS_ETC_DIR)
	rm -f $(USERSPACE_DL_MODULES_BEEP_DIR)/$(BEEP_TAR_GZ_PREFIX)*_$(PACKAGE_NAME)_*$(BEEP_TAR_GZ_SUFIX) $(USERSPACE_DL_MODULES_BEEP_DIR)/Packages
	rm -f $(USERSPACE_DL_MODULES_BEEP_DIR)/$(BEEP_TAR_GZ_PREFIX)*_$(RGCLIENT_PACKAGE_NAME)_*$(BEEP_TAR_GZ_SUFIX) $(USERSPACE_DL_MODULES_BEEP_DIR)/Packages
	-$(MAKE) -f Makefile clean

CONSUMER_RELEASE_BINARYONLY_PREPARE: delete_source

save_binaries:
ifneq ($(wildcard bas/out.rg),)
	-$(MAKE) -f Makefile save_binaries
endif

delete_source: save_binaries
	-$(MAKE) -f Makefile delete_source

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

shell:
	bash -i
