SRC := c-ares-1.34.6
LIB := libcares


CFLAGS += -w
export CFLAGS

check_config: $(SRC).tar.gz
	@if [ ! -e $(LIB)/Makefile ]; then \
	    echo "Untarring original $(SRC) source and configure"; \
		mkdir -p $(LIB); \
		( cd $(LIB); tar --strip-components=1 -xzf ../$(SRC).tar.gz; \
		./configure --prefix=$(BCM_FSBUILD_DIR)/public --host=$(TOOLCHAIN_PREFIX) --enable-silent-rules $(BCM_BLT32_FLAGS) $(BLT32_CXXFLAGS) --without-random --disable-tests ); \
	fi

install: check_config
	if [ ! -d $(LIB)/src/lib/.libs ]; then \
		$(MAKE) -C $(LIB) install; \
	fi;

clean:
	[ ! -d $(LIB) ] || $(MAKE) -C $(LIB) clean
	rm -rf $(LIB)
