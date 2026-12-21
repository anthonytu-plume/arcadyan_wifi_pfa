

all dynamic install: conditional_build

#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
# You do not need to modify this part.
#
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

APP = rng-tools-6.17


.PHONY: check_untar_patch_configure conditional_build check_versions

ifneq ($(strip $(BUILD_RNG_TOOLS)),)
conditional_build: $(APP)

else
conditional_build: sanity_check
	@echo "skipping $(APP) (not configured)"

endif

check_untar_config: sanity_check
	@if [ ! -e $(APP) ]; then \
	echo "Untarring original $(APP) source"; \
	(tar xkfz $(APP).tar.gz 2> /dev/null || true); \
	cd $(APP); ./autogen.sh; \
	export CFLAGS=-std=gnu99; \
	export PKG_CONFIG_LIBDIR=$(BCM_FSBUILD_DIR)/public/lib:$(BCM_FSBUILD_DIR)/gpl/lib; \
	export PKG_CONFIG_PATH=$(BCM_FSBUILD_DIR)/public/lib/pkgconfig:$(BCM_FSBUILD_DIR)/gpl/lib/pkgconfig; \
	./configure --host=$(TOOLCHAIN_PREFIX) --without-pkcs11 --without-rtlsdr --without-nistbeacon --without-qrypt \
	--target=$(TOOLCHAIN_PREFIX) \
	--prefix=$(BCM_FSBUILD_DIR)/gpl \
	--sbindir=$(BCM_FSBUILD_DIR)/gpl/bin; \
	fi;
	
$(APP): check_untar_config
	cd $(APP); $(MAKE);
	mkdir -p $(INSTALL_DIR)/bin
	install -m 755 $(APP)/rngtest  $(INSTALL_DIR)/bin/rngtest

clean:
	[ ! -d $(APP) ] || $(MAKE) -C $(APP) clean
	rm -rf $(APP)

