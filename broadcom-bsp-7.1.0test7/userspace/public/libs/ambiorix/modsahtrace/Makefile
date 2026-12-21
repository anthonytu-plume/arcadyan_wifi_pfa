LIB = mod-sahtrace
VERSION = 1.2.2
LIB_NAME = $(LIB)-v$(VERSION)

check_config: $(LIB_NAME).tar.gz
	@if [ ! -e $(LIB)/makefile ]; then \
	    echo "Untarring original $(LIB_NAME) source and configure"; \
		mkdir -p $(LIB); \
		( cd $(LIB); tar --strip-components=1 -xzf ../$(LIB_NAME).tar.gz ); \
	fi

install: check_config
	$(MAKE) -C $(LIB) install DEST=$(BCM_FSBUILD_DIR)/public;

clean:
	-[ ! -e $(LIB)/makefile ] || $(MAKE) -C $(LIB) clean
	rm -rf $(LIB)

