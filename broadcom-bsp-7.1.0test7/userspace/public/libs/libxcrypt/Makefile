APP      := libxcrypt-4.5.2
APP_TAR  := v4.5.2
APP_BASE := libcrypt
GCC15_PATCH := libxcrypt-4.5.2-gcc15.patch

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

PREFIX = $(BCM_FSBUILD_DIR)/public

.PHONY: check_config install clean distclean

check_config: $(APP_TAR).tar.gz
	@if [ ! -e $(APP)/config.log ]; then \
	    echo "Untarring original $(APP) source"; \
	    tar xkf $(APP_TAR).tar.gz 2> /dev/null || true; \
	    if [ "$(IS_GCC15_ABOVE)" = "1" ]; then \
	        echo "Applying GCC 15 patch to $(APP)"; \
	        patch -p1 -b -s -N -d $(APP) < $(GCC15_PATCH) || true; \
	    fi; \
	    echo "Configuring $(APP)"; \
	    cd $(APP); \
	    sed -i 's/LT_SYS_SYMBOL_USCORE/sys_symbol_underscore=no/' configure.ac; \
	    ./autogen.sh; \
	    ./configure --host=$(TOOLCHAIN_PREFIX) \
	    --prefix=$(PREFIX) \
	    --enable-silent-rules \
	    CFLAGS="-s -Os -Wno-strict-aliasing" || exit 1; \
	fi

install: check_config
	if [ ! -d $(APP)/lib/.libs ]; then \
	    cd $(APP); \
	    $(MAKE); \
	    $(MAKE) install; \
	    mkdir -p $(BCM_FSINSTALL_DIR)/lib; \
	    cp -af $(PREFIX)/lib/$(APP_BASE).so* $(BCM_FSINSTALL_DIR)/lib; \
	    echo "Done building $(APP_BASE)"; \
	fi

clean:
	rm -f $(BCM_FSINSTALL_DIR)/lib/$(APP_BASE).so*
	-[ ! -e $(APP)/Makefile ] || $(MAKE) -C $(APP) clean distclean
	rm -rf $(APP)

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean
