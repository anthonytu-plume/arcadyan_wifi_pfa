LIB := libvorbis

all dynamic install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

FINAL_LIB_INSTALL_DIR := $(INSTALL_DIR)/lib

ifeq ($(strip $(BUILD_DLNA)),y)
conditional_build:
	$(MAKE) -f Makefile install
	mkdir -p $(FINAL_LIB_INSTALL_DIR)
	cp -fav $(BCM_FSBUILD_DIR)/public/lib/libvorbis*.so* $(FINAL_LIB_INSTALL_DIR)
else
conditional_build:
	@echo "skipping $(LIB) (BUILD_DLNA not set)"
endif

clean:
	rm -f $(FINAL_LIB_INSTALL_DIR)/libvorbis*.so*
	-$(MAKE) -f Makefile clean

distclean: clean

bcm_dorel_distclean: distclean

shell:
	bash -i
