LIB = mod-ba-cli
VERSION = 0.17.0
LIB_NAME = $(LIB)-v$(VERSION)

check_config: $(LIB_NAME).tar.gz
	@if [ ! -e $(LIB)/makefile ]; then \
	    echo "Untarring original $(LIB_NAME) source and configure"; \
		mkdir -p $(LIB); \
		( cd $(LIB); tar --strip-components=1 -xzf ../$(LIB_NAME).tar.gz ); \
	fi

install: check_config
	$(MAKE) -C $(LIB) VERSION=$(VERSION) install

clean:
	-[ ! -e $(LIB)/makefile ] || $(MAKE) -C $(LIB) clean
	rm -rf $(LIB)


