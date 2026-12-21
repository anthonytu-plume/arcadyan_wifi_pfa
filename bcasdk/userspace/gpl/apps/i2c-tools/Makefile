# Makefile to build i2c tools
#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
# You do not need to modify this part.
#
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

.PHONY: all dynamic install
all dynamic install:

include $(BUILD_DIR)/make.common

APP = i2c-tools-4.4

ifneq ($(strip $(BRCM_DRIVER_I2C)),)

  all dynamic install: conditional_build

  .PHONY: check_untar_patch_configure
  check_untar_patch_configure: sanity_check
	if [ ! -e $(APP)/Makefile.in ]; then \
	  echo "Untarring source and overrides..."; \
	  (tar xfz $(APP).tar.gz 2> /dev/null || true); \
	fi

  .PHONY: conditional_build
  conditional_build: check_untar_patch_configure
	@echo "Making $(APP)"
	$(strip $(MAKE) -C $(APP) BUILD_DYNAMIC_LIB=1 BUILD_STATIC_LIB=0 \
          install PREFIX=$(INSTALL_DIR) INSTALL="$(INSTALL)" mandir=$(BCM_FSBUILD_DIR))

  .PHONY: bcm_dorel_distclean
  bcm_dorel_distclean: distclean

  # NOTE: make clean from within app does not do a proper job, so wiping out
  # entire directory to ensure consistency.
  .PHONY: clean
  clean:
	@if [ -e $(APP)/Makefile ]; then \
	  $(MAKE) -C $(APP) clean; \
	fi
	rm -rf $(APP)

  # The next line is a hint to our release scripts
  # GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
  .PHONY: distclean
  distclean: clean

  bcm_dorel_distclean: distclean

else

  .PHONY: bcm_dorel_distclean distclean clean
  all dynamic install bcm_dorel_distclean distclean clean:
	@echo "i2c-tools not configured. Skipping."

endif  # BRCM_DRIVER_I2C
