
LIB = libffi-3.7.1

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
FFIINCLUDEDIR=$(PREFIX)/include
FFILIBDIR=$(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)

all dynamic install: conditional_build

# The next line is a hint to to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

include $(BUILD_DIR)/make.common

BCM_BLT_LIB=$(shell $(CC) $(BCM_LD_FLAGS) -print-multi-os-directory)
BCM_LIBS_BIN=$(PREFIX)/lib/$(BCM_BLT_LIB)
BCM_BUILD_LIBS=$(PREFIX)/lib

ifneq ($(strip $(BUILD_FFI)),)
conditional_build: build
else
conditional_build: 
	@echo "skipping $(LIB) (not configured)"
endif

check_untar_configure: sanity_check
	@if [ ! -e $(LIB)/Makefile ]; then \
	echo "Untarring original $(LIB) source and configure"; \
	(tar zxf $(LIB).tar.gz 2> /dev/null || true); \
	(cd $(LIB); ./configure --host=$(TOOLCHAIN_PREFIX) \
        --prefix=$(PREFIX) $(BCM_BLT32_FLAGS) --enable-static=no --enable-shared=yes --enable-silent-rules); \
	fi

build: check_untar_configure
	$(MAKE) -C $(LIB) LIBTOOL='$(MLIBTOOL) --enable-shared $$(abs_top_builddir)/libtool' MAKEOVERRIDES='$${-*-command-variables-*-}'
	$(MAKE) -C $(LIB) LIBTOOL='$(MLIBTOOL) --enable-shared $$(abs_top_builddir)/libtool' MAKEOVERRIDES='$${-*-command-variables-*-}' install
	mkdir -p  $(FFILIBDIR)
	cp -d $(BCM_LIBS_BIN)/libffi.so* $(FFILIBDIR)
	mkdir -p  $(BCM_BUILD_LIBS)
	@if [ ! -e $(BCM_BUILD_LIBS)/libffi.so ]; then \
	cp -d $(BCM_LIBS_BIN)/libffi.so* $(BCM_BUILD_LIBS); \
	fi

clean:
	-[ ! -e $(LIB) ] || $(MAKE) -C $(LIB) uninstall
	rm -rf $(LIB)
	rm -f $(FFILIBDIR)/libffi*
	rm -f $(BCM_BUILD_LIBS)/libffi*

.PHONY: build check_untar_configure sanity_check conditional_build

