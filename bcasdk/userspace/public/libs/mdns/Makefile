VER := 1.4.3
SRC := $(LIB)-$(VER).tar.gz

HEADERS := mdns.h

PATCH_MDNS  := mdns.patch
MDNS_H_FILE := $(LIB)/mdns.h

check_cmake: $(SRC)
	@if [ ! -e $(LIB)/Makefile ]; then \
		echo "Untarring original $(SRC) source and cmake"; \
		mkdir -p $(LIB); \
		( cd $(LIB); tar --strip-components=1 -xzf ../$(SRC); \
		cd ..; \
		patch -b $(MDNS_H_FILE) -i $(PATCH_MDNS); \
		patch -d $(LIB) -p 1 < 2e0deec.patch; \
		cd $(LIB); \
		cmake \
		-DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
		-DMDNS_BUILD_EXAMPLE="" \
		-DCMAKE_CROSSCOMPILING=TRUE \
		-DCMAKE_INSTALL_LIBDIR=$(LIB_INSTALL_DIR) \
		-DCMAKE_INSTALL_INCLUDEDIR=$(HEADER_INSTALL_DIR) \
		-DCMAKE_INSTALL_SO_NO_EXE=1 \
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
		-DCMAKE_INSTALL_PREFIX:PATH=$(PREFIX) ); \
	fi

install: check_cmake
	if [ ! -d $(LIB)/Makefile ]; then \
		$(MAKE) -C $(LIB); \
		$(MAKE) -C $(LIB) install; \
	fi;

clean:
	rm -rf $(CURR_DIR)/$(LIB)
	rm -rf $(BCM_FSBUILD_DIR)/public/share/cmake/$(LIB)
	rm -f $(addprefix $(HEADER_INSTALL_DIR)/,$(HEADERS))
