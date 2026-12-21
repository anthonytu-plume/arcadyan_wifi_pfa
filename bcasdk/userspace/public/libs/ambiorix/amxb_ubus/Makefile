LIB = mod-amxb-ubus
VERSION = 3.11.1
PKG_NAME = amxb_ubus
PKG_SOURCE = $(PKG_NAME)-v$(VERSION).tar.gz

check_config: $(PKG_SOURCE)
	@if [ ! -e $(LIB)/Makefile ]; then \
	    echo "Untarring original $(PKG_NAME) source and configure"; \
		mkdir -p $(LIB); \
		( cd $(LIB); tar --strip-components=1 -xzf ../$(PKG_SOURCE) ); \
	fi

install: check_config
	$(MAKE) -C $(LIB) VERSION=$(VERSION) install

clean:
	-[ ! -e $(LIB)/Makefile ] || $(MAKE) -C $(LIB) uninstall
	rm -rf $(LIB)
	if [ -n "$(HEADER_INSTALL_DIR)" ]; then rm -rf $(HEADER_INSTALL_DIR)/amxb_be_ubus; fi
