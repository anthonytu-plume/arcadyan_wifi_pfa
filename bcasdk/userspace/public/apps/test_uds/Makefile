VER := 11.0.6
PKG := ../obuspa/obuspa-$(VER)
SRC_DIR := obuspa
BINARY_DIR := src/vendor
PREFIX := obuspa-

CPPFLAGS += $(ALLOWED_INCLUDE_PATHS) $(COMPILE_FLAGS)
LDFLAGS += $(BCM_RPATH_LINK_OPTION) $(BCM_LIB_PATH)

PATCH_VENDORDEFS := $(SRC_DIR)_vendordefs.patch
PATCH_CORE := $(SRC_DIR)_core.patch
VENDOR_HEADER := $(SRC_DIR)/src/vendor/vendor_defs.h
VENDOR_AM := vendor.am.new
PATCH_TEST_UDS := $(SRC_DIR)_test_uds.patch

ifeq ($(strip $(BUILD_LIBCURL_WITH_SSL)),y)
BCM_BLT32_FLAGS += CPPFLAGS="$(CPPFLAGS)" LDFLAGS="$(LDFLAGS)"
endif


check_config: $(PKG).tar.gz Makefile
	@if [ ! -e $(SRC_DIR)/Makefile.am ]; then \
        echo "Untarring original $(EXE) source and configure"; \
        mkdir -p $(SRC_DIR); \
        ( cd $(SRC_DIR); tar --exclude .git --exclude .gitignore --strip-components=1 --skip-old-files -xzf ../$(PKG).tar.gz; \
        cd ..; \
        if [ ! -e $(SRC_DIR)/Makefile.am.orig ]; then \
            patch -p1 -b -s -d $(EXE) <$(PATCH_CORE); \
            patch -b $(VENDOR_HEADER) -i $(PATCH_VENDORDEFS); \
        fi; \
        cd $(SRC_DIR); \
        mkdir -p m4; \
        autoreconf --force --install ); \
        (cd $(SRC_DIR); \
        ./configure --enable-coap=no --enable-mqtt=no --enable-websockets=no --enable-bulkdata=no --prefix=$(BCM_FSBUILD_DIR)/ --host=$(TOOLCHAIN_PREFIX) $(BCM_BLT32_FLAGS)); \
    fi;
	@if ! grep -q 'TEST_UDS_ENDPOINTID' $(SRC_DIR)/src/vendor/test_uds.c 2>/dev/null; then \
        echo "Re-seeding test_uds.c from the pristine example and reapplying $(PATCH_TEST_UDS)"; \
        cp $(SRC_DIR)/examples/test_uds/test_uds.c $(SRC_DIR)/src/vendor/test_uds.c; \
        patch -b $(SRC_DIR)/src/vendor/test_uds.c -i $(PATCH_TEST_UDS); \
    fi;
	@if ! grep -q 'test_uds\.c' $(SRC_DIR)/src/vendor/vendor.am 2>/dev/null; then \
        echo "Re-seeding vendor.am (missing, or reverted to the pristine vendor.c/vendor_factory_reset_example.c content)"; \
        cp $(VENDOR_AM) $(SRC_DIR)/src/vendor/vendor.am; \
    fi;

install: check_config clean_vendor
	@echo "Building test_uds with COMPILE_FLAGS: $(COMPILE_FLAGS)"
	$(MAKE) -C $(SRC_DIR) -j$(shell nproc 2>/dev/null || echo 4) CPPFLAGS="$(CPPFLAGS)"

# Clean vendor objects to force rebuild with different flags
clean_vendor:
	@if [ -e $(SRC_DIR)/Makefile ]; then \
		echo "Cleaning vendor objects for rebuild"; \
		rm -f $(SRC_DIR)/src/vendor/*.o; \
		rm -f $(SRC_DIR)/src/vendor/.deps/*.Tpo; \
		rm -f $(SRC_DIR)/obuspa; \
	fi

# Full clean - removes entire build
clean:
	@if [ -e $(SRC_DIR)/Makefile.am ]; then \
	    rm -rf $(SRC_DIR)/aboutcode; \
	    rm -rf $(SRC_DIR)/autom4te.cache; \
	    rm -rf $(SRC_DIR)/m4; \
	    rm -rf $(SRC_DIR)/examples; \
	    rm -rf $(SRC_DIR)/src/core; \
	    rm -rf $(SRC_DIR)/src/include; \
	    rm -rf $(SRC_DIR)/src/libjson; \
	    rm -rf $(SRC_DIR)/src/protobuf-c; \
	    rm -f $(SRC_DIR)/src/vendor/*.o; \
	    rm -f $(SRC_DIR)/src/vendor/*.orig; \
	    rm -f $(SRC_DIR)/src/vendor/*.am; \
	    rm -f $(SRC_DIR)/src/vendor/vendor_defs.*; \
	    rm -f $(SRC_DIR)/$(EXE); \
	    rm -f $(SRC_DIR)/* 2> /dev/null || true; \
	fi;

