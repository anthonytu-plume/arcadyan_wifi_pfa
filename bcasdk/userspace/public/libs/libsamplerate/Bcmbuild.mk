APP = libsamplerate-0.2.2

all dynamic install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

ifneq ($(strip $(BUILD_ALSA_SUPPORT)),)
  conditional_build:
	  @echo "Making $(APP)"
	  $(MAKE) -f Makefile install
	  cp -d $(BCM_FSBUILD_DIR)/public/lib/libsamplerate*.so* $(INSTALL_DIR)/lib/
else
  conditional_build:
	  @echo "$(APP) not configured. Skipping."
endif

clean:
	$(MAKE) -f Makefile clean
	rm -rf $(INSTALL_DIR)/lib/libsamplerate*.so*

distclean: clean

bcm_dorel_distclean: distclean