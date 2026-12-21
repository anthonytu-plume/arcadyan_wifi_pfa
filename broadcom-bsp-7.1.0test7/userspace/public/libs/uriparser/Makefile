SRC := uriparser-1.0.2
LIB := liburiparser
LIB_DIR := uriparser

# remove ld "--sysroot=" if musl (not GLIBC)
ifeq ($(strip $(BRCM_GLIBC)),)
LD_CMAKE := $(firstword $(LD))
else
LD_CMAKE := $(LD)
endif
	
HEADERS = UriBase.h UriDefsAnsi.h UriDefsConfig.h UriDefsUnicode.h Uri.h UriIp4.h

check_cmake: $(SRC).tar.gz
	@if [ ! -e $(LIB_DIR)/Makefile ]; then \
	    echo "Untarring original $(SRC) source and cmake"; \
		mkdir -p $(LIB_DIR); \
		( cd $(LIB_DIR); tar --strip-components=1 -xzf ../$(SRC).tar.gz; \
		patch -b < ../uriparser_cmake.patch; \
		cmake \
		-DURIPARSER_BUILD_TESTS=OFF \
		-DURIPARSER_BUILD_DOCS=OFF \
		-DURIPARSER_BUILD_TOOLS=OFF \
		-DCMAKE_RANLIB=$(RANLIB) \
		-DCMAKE_STRIP=$(STRIP) \
		-DCMAKE_NM:FILEPATH=$(NM) \
		-DCMAKE_OBJCOPY:FILEPATH=$(OBJCOPY) \
		-DCMAKE_OBJDUMP=$(OBJDUMP) \
		-DCMAKE_LINKER:FILEPATH="$(LD_CMAKE)" \
		-DCMAKE_AR:FILEPATH=$(AR) \
		-DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY \
		-DCMAKE_FIND_ROOT_PATH:PATH="$(ROOT_PATH)" \
		-DCMAKE_PREFIX_PATH:PATH="$(PREFIX)" \
		-DCMAKE_INSTALL_LIBDIR=$(LIB_INSTALL_DIR) \
		-DCMAKE_INSTALL_PREFIX:PATH=$(PREFIX) ); \
	fi

install: check_cmake
	if [ ! -d $(LIB_DIR)/.libs ]; then \
		$(MAKE) -C $(LIB_DIR)/lib; \
	    $(MAKE) -C $(LIB_DIR) install; \
	fi

clean:
	rm -f $(LIB_INSTALL_DIR)/$(LIB).so*
	rm -rf $(HEADER_INSTALL_DIR)/$(LIB_DIR)
	rm -rf $(LIB_DIR)
