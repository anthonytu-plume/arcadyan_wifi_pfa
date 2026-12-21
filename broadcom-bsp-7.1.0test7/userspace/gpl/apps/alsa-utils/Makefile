# Makefile to build alsa-utility
#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
# You do not need to modify this part.
#
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

all dynamic install:

include $(BUILD_DIR)/make.common

APP = alsa-utils-1.2.6

ifneq ($(strip $(BUILD_ALSA_SUPPORT)),)

check_untar_patch_configure: sanity_check
	if [ ! -e $(APP)/Makefile.in ]; then \
		echo "Untarring source and overrides..." ; \
		(tar xfj $(APP).tar.bz2 2> /dev/null || true) ; \
		cp patch/init_sysdeps.c $(APP)/alsactl; \
		cp ./configure $(APP); \
		cd $(APP); \
		./configure --host=${TOOLCHAIN_PREFIX} --prefix= --enable-silent-rules --enable-alsa-topology=no --disable-alsamixer --disable-alsaconf --disable-bat --with-curses=ncursesw --disable-xmlto CFLAGS="-I$(BCM_FSBUILD_DIR)/public/include/" LDFLAGS="-L$(BCM_FSBUILD_DIR)/public/lib/" --with-asound-state-dir=/tmp/lib/alsa ; \
	fi

conditional_build: check_untar_patch_configure
	@echo "Making $(APP)"
	@cd $(APP); \
	$(MAKE); \
	$(MAKE) install DESTDIR=$(INSTALL_DIR)

else

conditional_build:
	@echo "alsa-utility not configured. Skipping."

endif

all dynamic install: conditional_build

# NOTE: make clean from within app does not do a proper job, so wiping out
# entire directory to ensure consistency.
clean:
	@echo "Cleaning $(APP)"
	@rm -rf $(APP)

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

bcm_dorel_distclean: distclean
