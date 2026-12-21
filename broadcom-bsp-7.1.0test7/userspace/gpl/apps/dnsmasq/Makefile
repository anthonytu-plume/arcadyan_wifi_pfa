
all dynamic install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

UNTAR_COMPLETE_FILE = .bcm_untar_complete

APP = dnsmasq-2.93

ifneq ($(strip $(BUILD_BRCM_CMS))$(strip $(BUILD_BRCM_BDK)),)
ALLOWED_LIB_DIRS := /public/lib
LIBS = -lcms_util -lbcm_util -lgen_util
LOCAL_CFLAGS = -DBRCM_CMS_BDK_BUILD -I$(BCM_FSBUILD_DIR)/public/include
LOCAL_LDFLAGS = $(BCM_RPATH_LINK_OPTION) $(BCM_LIB_PATH) $(LIBS) $(BCM_LD_FLAGS)
else
LOCAL_CFLAGS =
LOCAL_LDFLAGS =
endif

export LOCAL_CFLAGS LOCAL_LDFLAGS


ifneq ($(strip $(BUILD_DNSMASQ)),)
$(APP)/$(UNTAR_COMPLETE_FILE): $(APP).tar.gz
	rm -rf $(APP)
	tar xvf $(APP).tar.gz 2> /dev/null && patch -p1 -b -d$(APP) < $(APP).patch || true
	@echo "$(APP) is untarred"
ifneq ($(strip $(BUILD_OPENSYNC)),)
	for i in opensync_patches/[0-9]*.patch ; do echo "Applying opensync patch $$i" ; patch -p1 -b -s -d$(APP) < $$i ; done
endif
	ln -sf ../../brcm_extensions/forward-extension.c $(APP)/src/forward-extension.c
	touch $(APP)/$(UNTAR_COMPLETE_FILE)

ifneq ($(strip $(BUILD_DNSMASQWITHDNSSEC)),)
conditional_build: $(APP)/$(UNTAR_COMPLETE_FILE) sanity_check
	export PKG_CONFIG_LIBDIR=$(BCM_FSBUILD_DIR)/public/lib:$(BCM_FSBUILD_DIR)/gpl/lib; \
	export PKG_CONFIG_PATH=$(BCM_FSBUILD_DIR)/public/lib/pkgconfig:$(BCM_FSBUILD_DIR)/gpl/lib/pkgconfig; \
	$(MAKE) -C $(APP) COPTS="-DHAVE_DNSSEC -DNO_GMP"
	mkdir -p $(INSTALL_DIR)/usr/sbin
	install -m 755 $(APP)/src/dnsmasq $(INSTALL_DIR)/usr/sbin/dnsmasq
else
conditional_build: $(APP)/$(UNTAR_COMPLETE_FILE) sanity_check
	$(MAKE) -C $(APP) -f Makefile
	mkdir -p $(INSTALL_DIR)/usr/sbin
	install -m 755 $(APP)/src/dnsmasq $(INSTALL_DIR)/usr/sbin/dnsmasq
endif
else
conditional_build: sanity_check
ifneq ($(strip $(BCM_COND_HAVE_DNSMASQ)),)
	@echo "$(APP) will be provided externally (not built by BDK build system)"
else
	@echo "skipping $(APP) (not configured)"
endif
endif

clean:
	rm -f $(INSTALL_DIR)/usr/sbin/dnsmasq
	rm -rf $(APP)

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

shell:
	bash

