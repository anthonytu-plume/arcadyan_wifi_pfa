LIB = libamxp
VERSION = 2.12.1
LIB_NAME = $(LIB)-v$(VERSION)

PATCHES_DIR = $(shell pwd)/patches
PATCHES_APPLIED_MARKER = $(shell pwd)/.patches_applied

extract_and_patch: $(LIB_NAME).tar.gz
	@if [ ! -e $(LIB)/makefile -a ! -e $(LIB)/Makefile ]; then \
	    echo "Untarring original $(LIB_NAME) source and configure"; \
		mkdir -p $(LIB); \
		( cd $(LIB); tar --strip-components=1 -xzf ../$(LIB_NAME).tar.gz ); \
	fi
	@if [ -d "$(PATCHES_DIR)" ] && [ ! -f "$(PATCHES_APPLIED_MARKER)" ]; then \
		echo "Applying libamxp patches..."; \
		for p in $(PATCHES_DIR)/*.patch; do \
			if [ -f "$$p" ]; then \
				echo "Applying patch: $$p"; \
				patch -p1 -d $(LIB) < "$$p" || exit 1; \
			fi; \
		done; \
		touch "$(PATCHES_APPLIED_MARKER)"; \
	fi

install: extract_and_patch
	$(MAKE) -C $(LIB) VERSION=$(VERSION) install

clean:
	-[ ! -e $(LIB)/makefile -a ! -e $(LIB)/Makefile ] || $(MAKE) -C $(LIB) uninstall
	rm -rf $(LIB) $(PATCHES_APPLIED_MARKER)
	if [ -n "$(HEADER_INSTALL_DIR)" ]; then rm -rf $(HEADER_INSTALL_DIR)/amxp; fi

