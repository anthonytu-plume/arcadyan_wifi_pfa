all default install: conditional_build

LTRACE_APP := ltrace
LTRACE_APP_VER := main
LTRACE_APP_TAR := $(LTRACE_APP)-$(LTRACE_APP_VER).tar.bz2
LTRACE_APP_DIR := $(LTRACE_APP)-$(LTRACE_APP_VER)

CURR_DIR := $(shell pwd)
BUILD_DIR := $(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR := $(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

ifneq ($(strip $(BUILD_LTRACE)),)
conditional_build: $(LTRACE_APP)
else
conditional_build:
	@echo "skipping $(LTRACE_APP) (not configured)"
endif

$(LTRACE_APP_DIR)/configure:
	@echo "Untarring source and overrides..."
	@tar jxvf $(LTRACE_APP_TAR) 2> /dev/null

$(LTRACE_APP_DIR)/Makefile: $(LTRACE_APP_DIR)/configure
	cd $(LTRACE_APP_DIR); \
	bash ./autogen.sh; \
	export PKG_CONFIG_PATH=$(BCM_FSBUILD_DIR)/gpl/lib/pkgconfig; \
	export PKG_CONFIG_LIBDIR=$(BCM_FSBUILD_DIR)/public/lib:$(BCM_FSBUILD_DIR)/gpl/lib; \
	./configure --host=$(TOOLCHAIN_PREFIX) --prefix=$(PREFIX) --without-libunwind;

$(LTRACE_APP): $(LTRACE_APP_DIR)/Makefile
	$(MAKE) -C $(LTRACE_APP_DIR)
	install -m 755  $(LTRACE_APP_DIR)/$(LTRACE_APP) $(INSTALL_DIR)/bin$(BCM_INSTALL_SUFFIX_DIR)

clean:
	-@rm -rf $(LTRACE_APP_DIR)
	-@rm -f $(INSTALL_DIR)/bin$(BCM_INSTALL_SUFFIX_DIR)/$(LTRACE_APP)

distclean:
	-rm -rf $(LTRACE_APP_DIR)
