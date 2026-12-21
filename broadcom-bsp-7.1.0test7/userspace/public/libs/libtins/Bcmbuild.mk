Q	:= $(if $(filter 1 y,$(V)),,@)
libtins: conditional_build 

LIBTINS_TAR := libtins-master.tar.gz
APP = libtins

# BRCM_SUPPORTS_MULTIARCH_BUILD

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

LIB_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/public/lib

PREFIX                := $(BCM_FSBUILD_DIR)/public
ROOT_PATH             := $(BCM_FSBUILD_DIR);$(BCM_FSBUILD_DIR)/public

BCM_HOST := $(TOOLCHAIN_PREFIX)

export LINUX_VER_STR TOOLCHAIN_PREFIX


ifneq ($(strip $(BUILD_LIBTINS)),)
conditional_build: all
else
conditional_build:
	$(Q)echo "skipping $(APP) (not configured)"
endif

$(APP)/.untarred: $(LIBTINS_TAR)
	mkdir -p $(APP); cd $(APP); tar --strip-components=1 -xzf ../$(LIBTINS_TAR)
	$(Q)echo "$(LIBTINS_TAR) is untarred"
	touch $(APP)/.untarred

$(APP)/.patched: $(APP)/.untarred
	(cd $(APP); patch -p1 < ../$(APP).patch)
	$(Q)echo "$(APP) is patched"
	touch $(APP)/.patched

check_cmake: $(APP)/.patched
	$(Q)set -e; if [ ! -e $(APP)/Makefile ]; then \
	    echo "Untarring original $(LIBTINS_TAR) source and cmake"; \
		( cd $(APP); cmake \
		-DLIBTINS_ENABLE_CXX11=1 \
		-DLIBTINS_ENABLE_WPA2=0 \
		-DCROSS_COMPILING=1 \
		-DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY \
		-DCMAKE_FIND_ROOT_PATH="$(ROOT_PATH)" \
		-DCMAKE_PREFIX_PATH:PATH="$(PREFIX)" \
		-DCMAKE_INSTALL_LIBDIR=$(LIB_INSTALL_DIR) \
		-DCMAKE_INSTALL_PREFIX:PATH=$(PREFIX) ); \
	fi

all: check_cmake
	$(Q)set -e; if [ ! -d $(APP)/.libs ]; then \
		$(MAKE) -C $(APP); \
		$(MAKE) -C $(APP) install; \
	fi
	mkdir -p $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
	cp -d $(BCM_FSBUILD_DIR)/public/lib/libtins.so* $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)

clean:
	$(Q)rm -rf $(CURR_DIR)/$(APP)
	$(Q)rm -rf $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)/libtins.so*

bcm_dorel_distclean: distclean

distclean:

shell:
	bash -i

