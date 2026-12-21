#
# In most cases, you only need to modify this first section.
#

all: build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

CROSS := $(CROSS_COMPILE)
export CROSS

APP := mtd-utils-2.3.1
APP_TARBALL := $(APP).tar.gz

CFLAGS += -Wno-error=unused-parameter

# Avoid warnings for this oss applications.
CFLAGS+=-w
export CFLAGS

$(APP)/configure: $(APP_TARBALL)
	@if [ ! -e ./$(APP)/Makefile ];then \
	tar zxvf $(APP_TARBALL) 2> /dev/null || true; \
	cd $(APP); \
	patch -p1 -b -s -f < ../pre-autoreconf.patch || true; \
	autoreconf --force --install; \
	patch -p1 -b -s -f < ../$(APP).patch || true; \
	fi
	@echo "$(APP) is untarred and patched!"

$(APP)/Makefile: $(APP)/configure
	cd $(APP);\
	./configure \
		--enable-silent-rules \
		--without-ubifs \
		--without-lzo \
		--without-jffs \
		--without-tests \
		--prefix $(CURR_DIR)/$(APP)/opt \
		--host $(TOOLCHAIN_PREFIX)

ifeq ($(strip $(BUILD_MTDUTILS)),y)
build: $(APP)/Makefile
	$(MAKE) -C $(APP)
	$(MAKE) -C $(APP) install
	cp `find $(APP)/opt/ -type f -perm -700` $(INSTALL_DIR)/bin/
else
build:
	@echo "Skipping nand utils  (not configured)"
endif

clean: 
	rm -rf $(APP)/opt
	-[ ! -e $(APP)/Makefile ] || $(MAKE) -C $(APP) distclean
	-rm -rf $(APP)

# Shell target permits creating an interacive shell for debugging
shell:
	bash -i



