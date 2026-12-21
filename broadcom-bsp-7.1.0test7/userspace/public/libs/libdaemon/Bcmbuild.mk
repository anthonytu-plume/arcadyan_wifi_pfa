
all dynamic install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

LIB_VER=0.14
LIB_BIN=libdaemon
LIB = $(LIB_BIN)-$(LIB_VER)
LIB_TAR = $(LIB).tar.gz

.PHONY: conditional_build check_versions

ifneq ($(strip $(BUILD_LIBDAEMON)),)
conditional_build: $(LIB)


AUTOCONFIG_POSTFIX_EXTRAS+=\
	ac_cv_func_getpgrp_void=no \
	ac_cv_func_setpgrp_void=yes \
	ac_cv_func_memcmp_working=yes \
	rb_cv_binary_elf=no \
	rb_cv_negative_time_t=no

# Depend on tar file
# Use $(LIB)/configure to mark tar progress is completed
$(LIB)/configure: $(LIB_TAR)
	if [ ! -e $(LIB) ]; then \
	    mkdir $(LIB); cd $(LIB); \
	    tar --strip-components=1 -xkf ../$(LIB_TAR); \
	    patch -p1 < ../$(LIB).patch; \
	    cd ..; \
	    touch -c $(LIB)/configure; \
	    echo "Applying patches to $(LIB)"; \
	fi;
	@echo "$(LIB) is untarred"

# Depend on $(LIB)/configure so that tar progress should be done only once
$(LIB)/Makefile: $(LIB)/configure
	if [ -e $(LIB) ]; then \
	    cd $(LIB); \
		export PKG_CONFIG_PATH=$(BCM_FSBUILD_DIR)/public/lib/pkgconfig; \
	    $(AUTOCONFIG_POSTFIX_EXTRAS) ./configure --host=$(TOOLCHAIN_PREFIX) --prefix=$(BCM_FSBUILD_DIR)/public/ \
	    --target=$(TOOLCHAIN_PREFIX) --sbindir=$(INSTALL_DIR)/bin; \
	    cd ..; \
	fi;
	@echo "$(LIB) is configured"

# Depend on $(LIB)/Makefile so that configure progress should be done only once
check_config: $(LIB)/Makefile

# Depend on check_config so that make progress can continue where it is stopped before
$(LIB): check_config
	$(MAKE) -C $(LIB) LIBTOOL="$(MLIBTOOL) $(CURR_DIR)/$(LIB)/libtool" ;
	$(MAKE) -C $(LIB) LIBTOOL="$(MLIBTOOL) $(CURR_DIR)/$(LIB)/libtool" install ;
	@cp -dp $(BCM_FSBUILD_DIR)/public/lib/libdaemon*.so* $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
	@echo "Done building $(LIB)"
	
else
conditional_build: sanity_check
	@echo "skipping $(LIB) (not configured)"
endif


clean:
	rm -f $(INSTALL_DIR)/bin/$(LIB_BIN)
	rm -rf $(LIB)

distclean: clean

bcm_dorel_distclean: distclean

shell:
	bash -i
