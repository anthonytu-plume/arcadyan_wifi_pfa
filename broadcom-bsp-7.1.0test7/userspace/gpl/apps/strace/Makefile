
all dynamic install: conditional_build

#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
# You do not need to modify this part.
#
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

APP = strace-7.2

clean:
	[ ! -e $(APP)/Makefile ] || $(MAKE) -C $(APP) distclean
	rm -rf $(APP)

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean
	rm -rf $(APP)

#.PHONY: check_untar_patch_configure conditional_build


check_untar_patch_configure: sanity_check
	@if [ ! -e $(APP)/Makefile.in ]; then \
    	echo "Untarring original $(APP) source"; \
	    (tar xkf $(APP).tar.xz 2> /dev/null); \
	    (cd $(APP); ./configure --host=$(TOOLCHAIN_PREFIX) \
        --target=$(TOOLCHAIN_PREFIX) \
        --enable-silent-rules \
        --prefix=$(INSTALL_DIR) \
        --disable-mpers \
        --enable-bundled=yes \
        --sbindir=$(INSTALL_DIR)/bin);  \
        fi;

ifneq ($(strip $(BUILD_STRACE)),)

conditional_build: check_untar_patch_configure
	cd $(APP); $(MAKE) 
	install -m 755 $(APP)/src/strace  $(INSTALL_DIR)/bin/strace
else
conditional_build: sanity_check
	@echo "skipping $(APP) (not configured)"
endif
