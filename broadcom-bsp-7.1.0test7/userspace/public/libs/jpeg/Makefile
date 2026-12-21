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

PREFIX = $(BCM_FSBUILD_DIR)/public

include $(BUILD_DIR)/make.common

ifeq ($(strip $(BRCM_USER_SSP)),y)
CFLAGS+=$(SSP_MIN_COMPILER_OPTS)
LDFLAGS+=-L$(INSTALL_DIR)/lib $(SSP_LIBS) 
endif

APP = jpeg-10
LIB = libjpeg.so.10.0.0
INS_LIB = libjpeg.so.10

.PHONY: check_untar_patch_configure conditional_build check_versions

ifneq ($(strip $(BUILD_DLNA)),)
conditional_build: 
	@if [ ! -e $(APP)/Makefile ]; then \
	   tar zxvf $(APP).tar.gz; \
	   cd $(APP); \
	   ./configure --host=$(TOOLCHAIN_PREFIX) --prefix=$(PREFIX) --enable-silent-rules $(BCM_BLT32_FLAGS); \
	   cd ..; \
	fi; \
	$(MAKE) -C $(APP) ; \
	$(MAKE) -C $(APP) install ; \
	test -z $(INSTALL_DIR)/lib || mkdir -p $(INSTALL_DIR)/lib ;  \
	cp -a $(PREFIX)/lib/$(LIB) $(INSTALL_DIR)/lib/$(INS_LIB); \
	echo "Done building $(APP)"
else
conditional_build: sanity_check
	@echo "skipping $(APP) (not configured)"
endif

# NOTE: make clean from within app does not do a proper job, so wiping out
# entire directory to ensure consistency.
clean:
	rm -f $(INSTALL_DIR)/lib/$(INS_LIB)
	-[ ! -e $(APP)/Makefile ] || $(MAKE) -C $(APP) distclean

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean
	rm -rf $(APP)
	
bcm_dorel_distclean: distclean

