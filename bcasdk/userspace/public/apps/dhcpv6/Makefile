APP := dhcpv6


THIS_PLATFORM=$(shell uname -m)-linux-gnu

PATCH_COMPLETE_FILE = .patch_complete
UNTAR_COMPLETE_FILE = .untar_complete
CONFIG_ID_FILE = BRCM_CONFIG_ID_$(TOOLCHAIN_PREFIX)_$(LINUX_VER_STR)

$(APP)/$(UNTAR_COMPLETE_FILE): $(APP).tar.bz2
	rm -rf $(APP)
	mkdir -p $(APP)
	tar --strip-components=1 -xjf $(APP).tar.bz2 -C $(APP)
	@echo "$(APP) is untarred"
	touch $(APP)/$(UNTAR_COMPLETE_FILE)

$(APP)/$(PATCH_COMPLETE_FILE): $(APP)/$(UNTAR_COMPLETE_FILE)
	# Applying patches
	for i in patches/[0-9]*.patch ; do patch -p1 -b -s -d$(APP) < $$i ; done
	touch -t `date -d "2 seconds ago" +%Y%m%d%H%M.%S` $(APP)/cfparse.y
	@echo "$(APP) is patched"
	touch $(APP)/$(PATCH_COMPLETE_FILE)

$(APP)/$(CONFIG_ID_FILE): $(APP)/$(PATCH_COMPLETE_FILE)
	(cd $(APP); \
		./configure --build=$(THIS_PLATFORM) --host=$(TOOLCHAIN_PREFIX) --prefix=$(BCM_FSBUILD_DIR) \
		--sysconfdir=/etc --with-localdbdir=/var \
		ac_cv_func_setpgrp_void=yes ac_cv_func_strlcat=yes ac_cv_func_strlcpy=yes ; )
	@echo "$(APP) is configured"
	rm -f $(APP)/$(CONFIG_ID_FILE)
	touch $(APP)/$(CONFIG_ID_FILE)

build: $(APP)/$(CONFIG_ID_FILE)
	# avoid running bison twice in parallel
	$(MAKE) -C $(APP) cfparse.c
	$(MAKE) -C $(APP)

install: build
	$(MAKE) -C $(APP) install

clean:
	@if [ -e $(APP)/Makefile ]; then \
		cd $(APP); $(MAKE) uninstall ; \
	fi
	rm -rf $(APP)

# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean
