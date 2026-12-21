
libjansson: conditional_build 

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

APP = jansson
VERSION = 2.15.1
APP_NAME = $(APP)-$(VERSION)




export LINUX_VER_STR TOOLCHAIN_PREFIX


ifneq ($(strip $(BUILD_LIBJANSSON)),)
conditional_build: all
else ifneq ($(strip $(BCM_COND_HAVE_LIBJANSSON)),)
conditional_build:
	@echo "$(APP) will be provided externally (not built by BDK build system)"
else
conditional_build:
	@echo "skipping $(APP) (not configured)"
endif

CFLAGS += -Wno-stringop-overflow

$(APP_NAME)/configure:
	(tar xkfz $(APP_NAME).tar.gz 2> /dev/null || true)
	cd $(APP_NAME); autoreconf -i -f

check_config: $(APP_NAME)/Makefile

$(APP_NAME)/Makefile: $(APP_NAME)/configure
	cd $(APP_NAME);./configure --host=$(TOOLCHAIN_PREFIX) \
		--prefix=$(BCM_FSBUILD_DIR)/public/ \
		--enable-silent-rules \
		CFLAGS="$(CFLAGS)"

all: check_config
	mkdir -p $(INSTALL_DIR)/lib/
	cd $(APP_NAME) ; $(MAKE) LIBTOOL="$(MLIBTOOL) $(CURR_DIR)/$(APP_NAME)/libtool"
	cd $(APP_NAME) ; $(MAKE) LIBTOOL="$(MLIBTOOL) $(CURR_DIR)/$(APP_NAME)/libtool" install
	cp -d $(BCM_FSBUILD_DIR)/public/lib/libjansson*.so* $(INSTALL_DIR)/lib/
	$(STRIP) $(INSTALL_DIR)/lib/libjansson*.so*

clean:
	rm -f $(INSTALL_DIR)/lib/libjansson*.so*
	-[ ! -e $(APP_NAME)/Makefile ] || ($(MAKE) -C $(APP_NAME) uninstall)
	rm -rf $(APP_NAME)


bcm_dorel_distclean: distclean

distclean: clean

shell:
	bash -i

