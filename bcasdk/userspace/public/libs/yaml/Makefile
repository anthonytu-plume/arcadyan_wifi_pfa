SRC := yaml-0.2.5
LIB_DIR := yaml




check_config: $(SRC).tar.gz
	@if [ ! -e $(LIB_DIR)/Makefile ]; then \
	    echo "Untarring original $(SRC) source and configure"; \
		mkdir -p $(LIB_DIR); \
		( cd $(LIB_DIR); tar --strip-components=1 -xzf ../$(SRC).tar.gz; \
		./configure --prefix=$(BCM_FSBUILD_DIR)/public --enable-silent-rules --host=$(TOOLCHAIN_PREFIX) $(BCM_BLT32_FLAGS) ); \
	fi

install: check_config
	$(MAKE) -C $(LIB_DIR) install;

clean:
	-[ ! -e $(LIB_DIR)/Makefile ] || $(MAKE) -C $(LIB_DIR) uninstall
	rm -rf $(LIB_DIR)
