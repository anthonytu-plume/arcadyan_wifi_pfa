
all dynamic install: conditional_build


ifeq ($(BCM_MODULAR_BUILD),)
# Old way: infer location of make.common based on pwd.
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common
else
# New Modular Build way: EXT_BUILD_DIR must be set.
# Also point BUILD_DIR to EXT_BUILD_DIR
BUILD_DIR := $(EXT_BUILD_DIR)
include $(EXT_BUILD_DIR)/make.common
endif


LIB_VER=1.32
LIB_BIN=libteam
LIB = $(LIB_BIN)-$(LIB_VER)
LIB_TAR = $(LIB).tar.gz

.PHONY: conditional_build check_versions

ifneq ($(strip $(BUILD_LIBTEAM)),)
conditional_build: $(LIB)
else
conditional_build:
	@echo "skipping $(LIB) (not configured)"
endif


# Depend on tar file
# Use $(LIB)/configure to mark tar progress is completed
$(LIB)/configure: $(LIB_TAR)
	if [ ! -e $(LIB) ]; then \
		mkdir -p $(LIB); cd $(LIB); \
		tar --strip-components=1 -xkf ../$(LIB_TAR); \
		cd ..; \
		echo "Applying patches to $(LIB)"; \
		patch -p1 -b -N -s -d $(LIB) < libteam.patch; \
	fi;
	@echo "$(LIB) is untarred"

# Depend on $(LIB)/configure so that tar progress should be done only once
$(LIB)/Makefile: $(LIB)/configure
	if [ -e $(LIB) ]; then \
		cd $(LIB); \
		export PKG_CONFIG=$(if $(wildcard $(TOOLCHAIN_TOP)/$(TOOLCHAIN_USR_DIR)/bin/pkg-config),$(TOOLCHAIN_TOP)/$(TOOLCHAIN_USR_DIR)/bin/pkg-config,pkg-config); \
		export PKG_CONFIG_LIBDIR=$(BCM_FSBUILD_DIR)/public/lib; \
		export PKG_CONFIG_PATH=$(BCM_FSBUILD_DIR)/public/lib/pkgconfig; \
		export LIBDAEMON_CFLAGS="-I$(BCM_FSBUILD_DIR)/public/include"; \
		export LIBDAEMON_LIBS="-L$(BCM_FSBUILD_DIR)/public/lib -ldaemon"; \
		export LIBNL_CFLAGS="-I$(BCM_FSBUILD_DIR)/public/include -I$(BCM_FSBUILD_DIR)/public/include/libnl3"; \
		export LIBNL_LIBS="-L$(BCM_FSBUILD_DIR)/public/lib -L$(BCM_FSBUILD_DIR)/public/lib/libnl3 -lnl-3 -lnl-genl-3 -lnl-cli-3 -lnl-route-3 -lnl-nf-3"; \
		export ac_cv_func_malloc_0_nonnull=yes; \
		./configure --host=$(TOOLCHAIN_PREFIX) --prefix=$(BCM_FSBUILD_DIR)/public/ \
		--target=$(TOOLCHAIN_PREFIX) --disable-dbus --sbindir=$(INSTALL_DIR)/bin; \
		cd ..; \
	fi;
	@echo "$(LIB) is configured"

# Depend on $(LIB)/Makefile so that configure progress should be done only once
check_config: $(LIB)/Makefile

# Depend on check_config so that make progress can continue where it is stopped before
$(LIB): check_config
	$(MAKE) -C $(LIB) ;
	$(MAKE) -C $(LIB) install ;
	cp -dp $(BCM_FSBUILD_DIR)/public/lib/$(LIB_BIN)*.so* $(INSTALL_DIR)/lib/public/
	cp -dp $(BCM_FSBUILD_DIR)/public/bin/team* $(INSTALL_DIR)/bin/
	cp -dp $(BCM_FSBUILD_DIR)/public/bin/bond2team $(INSTALL_DIR)/bin/
	@echo "Done building $(LIB)"
	


clean:
	-rm -f $(INSTALL_DIR)/lib/public/$(LIB_BIN)*.so*
	-rm -rf $(LIB)
	-rm -f $(INSTALL_DIR)/bin/team* $(INSTALL_DIR)/bin/bond2team


distclean:
	-rm -rf $(LIB)

bcm_dorel_distclean: distclean

shell:
	bash -i
