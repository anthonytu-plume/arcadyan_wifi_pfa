
all dynamic install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

UNTAR_COMPLETE_FILE = .bcm_untar_complete
CONFIG_COMPLETE_FILE = bcm_config_complete

APP = iperf-3.20
EXE = iperf3



ifneq ($(strip $(BUILD_SPDTEST)),)
CFLAGS=-DCONFIG_BCM_SPDTEST -DCONFIG_BCM9$(strip $(BRCM_CHIP)) -I$(BCM_FSBUILD_DIR)/public/include -I$(BUILD_DIR)/bcmdrivers/opensource/include/bcm963xx/
LDFLAGS=-L$(BCM_FSBUILD_DIR)/public/lib
LIBS= -lbcm_spdt -lbdmf -lbcm_util -lgen_util -lsys_util
ifneq ($(strip $(BUILD_BRCM_OPENWRT)),)
EXE := bcm_iperf3
endif
else
# openwrt has its own iperf3. Don't need build it if no spdtest
ifneq ($(strip $(BUILD_BRCM_OPENWRT)),)
undefine BUILD_IPERFV3
BCM_COND_HAVE_IPERFV3 := y
endif
#Prevent flags leftovers 
CFLAGS=
LDFLAGS=
LIBS=
endif

ALLOWED_INCLUDE_PATHS := -I$(BCM_FSBUILD_DIR)/kernel/$(USER_ARCH)/include
CFLAGS += -DHAVE_TCP_DISCARD

BCM_HOST := $(TOOLCHAIN_PREFIX)
LDFLAGS += -lm -L$(BCM_FSBUILD_DIR)/public/lib
LDFLAGS += $(LIBS_CC_C++) 

PACKAGE_NAME = iPerf3
BEEPPKG_INFO = $(PACKAGE_NAME)$(BEEP_PKT_INFO_SUFIX)
BEEP_TAR_GZ = $(BEEP_TAR_GZ_PREFIX)$(PACKAGE_NAME)$(BEEP_TAR_GZ_SUFIX)
BEEP_MANIFEST_SUFIX=.manifest
BEEPPKG_MANIFEST=$(PACKAGE_NAME)$(BEEP_MANIFEST_SUFIX)
EEDIRS = $(sort $(dir $(wildcard */)))
LDFLAGS += -L$(INSTALL_DIR)/lib/public -L$(INSTALL_DIR)/lib

ifneq ($(strip $(BUILD_BEEP_IPERFV3)),)
ALLOWED_INCLUDE_PATHS += -I$(BCM_FSBUILD_DIR)/public/include
CFLAGS += -I$(BCM_FSBUILD_DIR)/public/lib/glib-2.0/include -I$(BCM_FSBUILD_DIR)/public/include/glib-2.0
CFLAGS += -I$(BCM_FSBUILD_DIR)/public/include/gio-unix-2.0
LIBS += -lexpat
LIBS += -lgio-2.0 -lglib-2.0 -lgmodule-2.0 -lgobject-2.0 -lgthread-2.0 -lz -lffi -ldbus-1 -lpcre2-8
endif

CFLAGS += $(ALLOWED_INCLUDE_PATHS)

BCM_BLT32_FLAGS := CFLAGS="$(CFLAGS)" CPPFLAGS="$(CPPFLAGS)" LDFLAGS="$(LDFLAGS)"

ifneq ($(strip $(BUILD_BEEP_IPERFV3)),)
conditional_build: $(BEEP_TAR_GZ)
else
ifneq ($(strip $(BUILD_IPERFV3)),)
$(APP)/$(UNTAR_COMPLETE_FILE): $(APP).tar.gz Makefile
	rm -rf $(APP)
	tar xkf $(APP).tar.gz 2> /dev/null || true
	@echo "Applying patches to $(APP)"
	patch -p1 -b -s -d$(APP) < $(APP).patch
	patch -p1 -b -s -d$(APP) < remove_rpath.patch
	@echo "$(APP) is untarred"
	touch $(APP)/$(UNTAR_COMPLETE_FILE)

$(APP)/$(CONFIG_COMPLETE_FILE): $(APP)/$(UNTAR_COMPLETE_FILE) 
	(cd $(APP); ./configure \
        --host=$(BCM_HOST) \
        --target=$(TOOLCHAIN_PREFIX) \
        --enable-silent-rules \
        --enable-shared=no --enable-static=yes $(BCM_BLT32_FLAGS) LIBS="$(LIBS)" );
	@echo "$(APP) is configured"
	touch $(APP)/$(CONFIG_COMPLETE_FILE)

conditional_build: $(APP)/$(CONFIG_COMPLETE_FILE) sanity_check
	$(MAKE) -C $(APP) LIBTOOL="$(MLIBTOOL) --enable-static $(CURR_DIR)/$(APP)/libtool"
	$(MLIBTOOL) --enable-static $(CURR_DIR)/$(APP)/libtool --mode=install install -m 755 $(APP)/src/iperf3 $(INSTALL_DIR)/bin/$(EXE)

else ifneq ($(strip $(BCM_COND_HAVE_IPERFV3)),)
conditional_build:
	@echo "$(APP) will be provided externally (not built by BDK build system)"
else
conditional_build: sanity_check
	@echo "skipping iperf (not configured)"
endif
endif





check_patch_file: $(APP)_BEEP.patch

build_beep: check_patch_file
	if [ ! -e $(APP)_beep ]; then \
	    mkdir $(APP)_beep; cd $(APP)_beep; \
	    tar --strip-components=1 -xkf ../$(APP).tar.gz; \
	    cd ..; \
	fi
	if [ ! -e ./$(APP)_beep/Makefile ];then \
	patch -p1 -b -s -d $(APP)_beep <$(APP).patch; \
	patch -p1 -b -s -d $(APP)_beep <$(APP)_BEEP.patch; \
	cd ./$(APP)_beep; ./configure \
        --host=$(BCM_HOST) \
        --target=$(TOOLCHAIN_PREFIX) \
        --enable-silent-rules \
        --enable-shared=no --enable-static=yes \
        CFLAGS="$(CFLAGS)" LDFLAGS="$(LDFLAGS)" LIBS="$(LIBS)" ; \
	fi
	echo "configure is done"
	$(MAKE) -C ./$(APP)_beep LIBTOOL="$(MLIBTOOL) --enable-static $(CURR_DIR)/$(APP)_beep/libtool" --eval=.NOTPARALLEL: srcdir=./ builddir=./

$(BEEP_TAR_GZ): build_beep
	mkdir -p ./pkg/bin
	mkdir -p ./pkg/etc/apparmor.d
	$(MLIBTOOL) --enable-static $(CURR_DIR)/$(APP)_beep/libtool --mode=install install -m 755 ./$(APP)_beep/src/iperf3 ./pkg//bin/$(PACKAGE_NAME)
	cp -fav ./EE_OPS_HOSTEE/disallow-fcctl ./pkg/etc/apparmor.d/
	$(STRIP) ./pkg//bin/$(PACKAGE_NAME)
	tar zcf $(PACKAGE_NAME)$(BEEP_TAR_GZ_SUFIX) -C ./pkg .
	mkdir -p $(USERSPACE_DL_MODULES_BEEP_DIR)

	for d in ${EEDIRS}; do \
	   #echo "Working on ee dir $$d ...";\
	   if [ -a $$d/$(BEEPPKG_INFO) ]; then \
	     echo "pkginfo.txt file: $$d/$(BEEPPKG_INFO)";\
	         if [ -a $$d/$(BEEPPKG_MANIFEST) ]; then \
	   echo "pkg manifest file: $$d/$(BEEPPKG_MANIFEST)";\
	   cp -fav $$d/$(BEEPPKG_MANIFEST) .;\
	   $(HOSTTOOLS_DIR)/beep/beepPkgBuilder -f $$d/$(BEEPPKG_INFO) -a sha256;\
	   rm -f $(BEEPPKG_MANIFEST);\
	 fi;\
	   fi;\
	done        

	mv -f  $(BEEP_TAR_GZ_PREFIX)*$(PACKAGE_NAME)*$(BEEP_TAR_GZ_SUFIX) $(USERSPACE_DL_MODULES_BEEP_DIR)
	rm -rf ./pkg
	rm -f $(PACKAGE_NAME)$(BEEP_TAR_GZ_SUFIX)

PATCH_ORIG_DIR = orig
PATCH_MOD_DIR = modified

# Recompute $(APP).patch from the changes present in the live $(APP)/ tree,
# without touching $(APP)/ itself. We extract two pristine copies of the
# tarball: "orig" stays untouched, "modified" gets overlaid file-by-file with
# whatever exists at the same relative path in $(APP)/. Since only files that
# were part of the original tarball get overlaid, build artifacts (binaries,
# .o files, configure output, etc.) that only exist in $(APP)/ are ignored.
# The live tree also has remove_rpath.patch applied on top of $(APP).patch;
# that patch is reverse-applied to "modified" before diffing so its changes
# don't leak into the regenerated $(APP).patch.
build_patch:
	rm -rf $(PATCH_ORIG_DIR) $(PATCH_MOD_DIR)
	mkdir -p $(PATCH_ORIG_DIR) $(PATCH_MOD_DIR)
	tar xzf $(APP).tar.gz -C $(PATCH_ORIG_DIR) --strip-components=1
	tar xzf $(APP).tar.gz -C $(PATCH_MOD_DIR) --strip-components=1
	@echo "Overlaying live sources from $(APP)/ onto $(PATCH_MOD_DIR)/"
	@cd $(PATCH_MOD_DIR) && find . -type f | while read -r f; do \
		if [ -f "../$(APP)/$$f" ]; then \
			cp -f "../$(APP)/$$f" "$$f"; \
		fi; \
	done
	@echo "Reversing remove_rpath.patch out of $(PATCH_MOD_DIR)/ so it is excluded from $(APP).patch"
	patch -p1 -R -s -d $(PATCH_MOD_DIR) < remove_rpath.patch
	rm -f $(APP).patch.new
	diff -rupN -x .git -x '*.orig' -x '*.o' -x '*.Po' -x '\.deps*' -x iperf3 -x '*.lo' -x '*.orig' -x iperf_config.h -x 'libiperf.*' -x t_timer -x Makefile -x stamp-h1 -x t_units -x t_uuid -x version.h $(PATCH_ORIG_DIR) $(PATCH_MOD_DIR) > $(APP).patch.new; \
	status=$$?; \
	if [ $$status -gt 1 ]; then \
		echo "diff failed"; rm -f $(APP).patch.new; exit 1; \
	fi
	mv -f $(APP).patch.new $(APP).patch
	rm -rf $(PATCH_ORIG_DIR) $(PATCH_MOD_DIR)
	@echo "$(APP).patch regenerated from $(APP)/"

clean:
	rm -f $(INSTALL_DIR)/bin/iperf3
	rm -rf $(APP)
	rm -rf $(APP)_beep
	rm -rf $(PATCH_ORIG_DIR) $(PATCH_MOD_DIR)

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

shell:
	bash

