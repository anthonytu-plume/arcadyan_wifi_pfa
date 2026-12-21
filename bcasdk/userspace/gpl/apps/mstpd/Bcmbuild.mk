all default install: conditional_build

MSTPD_APP := mstpd
MSTPCTL_APP := mstpctl
MSTPD_APP_VER := 0.2.0
MSTPD_APP_TAR := $(MSTPD_APP)-$(MSTPD_APP_VER).tar.gz
MSTPD_APP_DIR := $(MSTPD_APP)-$(MSTPD_APP_VER)

CURR_DIR := $(shell pwd)
BUILD_DIR := $(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR := $(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

ifneq ($(strip $(BUILD_MSTPD)),)
conditional_build: $(MSTPD_APP) $(MSTPCTL_APP)
else
conditional_build:
	@echo "skipping $(MSTPD_APP) (not configured)"
endif

$(MSTPD_APP_DIR)/configure.ac:
	@echo "Untarring source and overrides..."
	@tar xf $(MSTPD_APP_TAR) 2> /dev/null

$(MSTPD_APP_DIR)/configure: $(MSTPD_APP_DIR)/configure.ac
	@echo "Generating configure script..."
	cd $(MSTPD_APP_DIR); autoreconf -visf

$(MSTPD_APP_DIR)/Makefile: $(MSTPD_APP_DIR)/configure
	cd $(MSTPD_APP_DIR); \
	export PKG_CONFIG_PATH=$(BCM_FSBUILD_DIR)/public/lib/pkgconfig; \
	./configure \
		--prefix=$(BCM_FSBUILD_DIR) \
		--host=$(TOOLCHAIN_PREFIX) \
		--target=$(TOOLCHAIN_PREFIX) \
		--disable-devel \
		CFLAGS='$(APP_CFLAGS)' LDFLAGS='$(APP_LDFLAGS)' \
		;

$(MSTPD_APP): $(MSTPD_APP_DIR)/Makefile
	$(MAKE) -C $(MSTPD_APP_DIR)
	install -m 755 $(MSTPD_APP_DIR)/$(MSTPD_APP) $(INSTALL_DIR)/bin$(BCM_INSTALL_SUFFIX_DIR)

$(MSTPCTL_APP): $(MSTPD_APP)
	install -m 755 $(MSTPD_APP_DIR)/$(MSTPCTL_APP) $(INSTALL_DIR)/bin$(BCM_INSTALL_SUFFIX_DIR)

clean:
	-@rm -rf $(MSTPD_APP_DIR)
	-@rm -f $(INSTALL_DIR)/bin$(BCM_INSTALL_SUFFIX_DIR)/$(MSTPD_APP)
	-@rm -f $(INSTALL_DIR)/bin$(BCM_INSTALL_SUFFIX_DIR)/$(MSTPCTL_APP)

distclean:
	-rm -rf $(MSTPD_APP_DIR)
