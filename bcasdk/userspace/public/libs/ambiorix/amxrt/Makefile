LIB = libamxrt
VERSION = 0.10.0
LIB_NAME = $(LIB)-v$(VERSION)

check_config: $(LIB_NAME).tar.gz
	@if [ ! -e $(LIB)/Makefile ]; then \
	    echo "Untarring original $(LIB_NAME) source and configure"; \
		mkdir -p $(LIB); \
		( cd $(LIB); tar --strip-components=1 -xzf ../$(LIB_NAME).tar.gz ); \
	fi

install: check_config
	$(MAKE) -C $(LIB) VERSION=$(VERSION) install

clean:
	-[ ! -e $(LIB)/Makefile ] || $(MAKE) -C $(LIB) uninstall
	rm -rf $(LIB)
	if [ -n "$(HEADER_INSTALL_DIR)" ]; then rm -rf $(HEADER_INSTALL_DIR)/amxrt; fi
