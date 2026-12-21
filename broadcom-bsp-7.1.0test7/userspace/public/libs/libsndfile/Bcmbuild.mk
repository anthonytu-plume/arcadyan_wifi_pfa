LIB = libsndfile-1.1.0

all install: conditional_build 

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

export INSTALL_DESTDIR=$(BCM_FSBUILD_DIR)/public

ifneq ($(strip $(BUILD_PIPEWIRE)),)
  conditional_build: 
	  @echo "Making $(LIB)"
	  $(MAKE) -f Makefile
	  mkdir -p $(BCM_FSINSTALL_DIR)/lib
	  cp -d $(BCM_FSBUILD_DIR)/public/lib/libsndfile.so* $(BCM_FSINSTALL_DIR)/lib/
else
  conditional_build:
	  @echo "$(LIB) not configured. Skipping."
endif

clean:
	$(MAKE) -f Makefile clean

fullclean:
	$(MAKE) -f Makefile fullclean

distclean: clean

bcm_dorel_distclean: distclean
