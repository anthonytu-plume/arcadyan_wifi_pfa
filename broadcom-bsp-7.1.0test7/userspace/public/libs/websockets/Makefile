VER := 5.0.0
SRC := $(LIB)-$(VER).tar.gz
PATCH := $(LIB)-$(VER).patch
CFLAGS += -Wno-sign-conversion

HEADERS := lws_config.h libwebsockets.h

ifneq ($(strip $(BUILD_IPV6)),)
LWS_WITH_IPV6 := ON
else
LWS_WITH_IPV6 := OFF
endif

check_cmake: $(SRC)
	@if [ ! -e $(LIB)/Makefile ]; then \
	    echo "Untarring original $(SRC) source and cmake"; \
		mkdir -p $(LIB); \
		( cd $(LIB); tar --strip-components=1 --exclude='minimal-examples' -xzf ../$(SRC); \
		cd ../; patch -p1 -b -s -d $(LIB) <$(PATCH); cd $(LIB);\
		cmake \
		-DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
		-DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_RANLIB=$(RANLIB) \
		-DCMAKE_STRIP=$(STRIP) \
		-DCMAKE_NM:FILEPATH=$(NM) \
		-DCMAKE_OBJCOPY:FILEPATH=$(OBJCOPY) \
		-DCMAKE_OBJDUMP=$(OBJDUMP) \
		-DCMAKE_LINKER:FILEPATH=$(word 1,$(LD)) \
		-DCMAKE_AR:FILEPATH=$(AR) \
		-DCMAKE_FIND_ROOT_PATH:PATH="$(ROOT_PATH)" \
		-DCMAKE_PREFIX_PATH:PATH="$(PREFIX)" \
		-DCMAKE_INSTALL_PREFIX:PATH=$(PREFIX) \
		-DCMAKE_INSTALL_LIBDIR=$(LIB_INSTALL_DIR) \
		-DLWS_WITH_IPV6=$(LWS_WITH_IPV6) \
		-DLWS_WITH_SHARED=ON \
		-DLWS_WITH_STATIC=OFF \
		-DLWS_WITHOUT_TESTAPPS=ON \
		-DLWS_WITHOUT_TEST_CLIENT=ON -DLWS_WITHOUT_TEST_PING=ON \
		-DLWS_WITHOUT_TEST_SERVER=ON -DLWS_WITHOUT_TEST_SERVER_EXTPOLL=ON \
		-DLWS_HAVE_HMAC_CTX_new=ON -DLWS_HAVE_EVP_MD_CTX_free=ON \
		-DLWS_HAVE_ECDSA_SIG_set0=ON -DLWS_HAVE_BN_bn2binpad=ON \
		-DLWS_WITH_SSL=ON -DLWS_WITH_EXTERNAL_POLL=ON \
		-DLWS_WITH_HTTP_DIGEST_AUTH=OFF -DLWS_WITH_GENCRYPTO=ON \
		-DLWS_WITH_HTTP3=OFF -DLWS_WITH_GNUTLS=OFF \
		-DLWS_WITH_LIBCAP=OFF \
		-DOPENSSL_LIBRARIES="$(LIB_INSTALL_DIR)/libssl.so;$(LIB_INSTALL_DIR)/libcrypto.so" \
		-DOPENSSL_INCLUDE_DIRS="$(INCLUDE_DIR)" \
		-DLWS_OPENSSL_LIBRARIES="$(LIB_INSTALL_DIR)/libssl.so;$(LIB_INSTALL_DIR)/libcrypto.so" \
		-DLWS_OPENSSL_INCLUDE_DIRS="$(INCLUDE_DIR)" ); \
	fi

install: check_cmake
	if [ ! -d $(LIB)/.libs ]; then \
		$(MAKE) -C $(LIB)/lib; \
	    $(MAKE) -C $(LIB) install; \
	fi;

clean:
	rm -f $(LIB_INSTALL_DIR)/$(LIB)*
	rm -f $(LIB_INSTALL_DIR)/pkgconfig/$(LIB)*
	rm -rf $(LIB_INSTALL_DIR)/cmake/$(LIB)
	rm -f $(addprefix $(HEADER_INSTALL_DIR)/,$(HEADERS))
	rm -rf $(HEADER_INSTALL_DIR)/$(LIB)
	rm -rf $(LIB)
