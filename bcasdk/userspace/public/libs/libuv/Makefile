SRC := libuv-v1.52.1
LIB_DIR := uv




check_config: $(SRC).tar.gz
	@if [ ! -e $(LIB_DIR)/Makefile ]; then \
	    echo "Untarring original $(SRC) source and configure"; \
		mkdir -p $(LIB_DIR); \
		( cd $(LIB_DIR); tar --strip-components=1 -xzf ../$(SRC).tar.gz; \
		./autogen.sh ; \
		./configure --prefix=$(BCM_FSBUILD_DIR)/public --host=$(TOOLCHAIN_PREFIX) $(BCM_BLT32_FLAGS) ); \
	fi

install: check_config
	if [ ! -d $(LIB_DIR)/.libs ]; then \
		$(MAKE) -C $(LIB_DIR)/lib; \
	    $(MAKE) -C $(LIB_DIR) install; \
	fi;

clean:
	rm -f $(LIB_INSTALL_DIR)/$(LIB).*
	rm -rf $(HEADER_INSTALL_DIR)/$(LIB_DIR)
	rm -rf $(LIB_DIR)
