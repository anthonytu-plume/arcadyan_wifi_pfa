VER := 11.0.6
PKG := ../obuspa/obuspa-$(VER)
SRC_DIR := obuspa
BINARY_DIR := src/vendor
PREFIX := obuspa-

CPPFLAGS += $(ALLOWED_INCLUDE_PATHS) $(COMPILE_FLAGS)
LDFLAGS += $(BCM_RPATH_LINK_OPTION) $(BCM_LIB_PATH)

PATCH_VENDOR := $(SRC_DIR)_vendor.patch
PATCH_VENDORDEFS := $(SRC_DIR)_vendordefs.patch
PATCH_CORE := $(SRC_DIR)_core.patch
VENDOR_HEADER := $(SRC_DIR)/src/vendor/vendor_defs.h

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
            patch -p1 -b -s -d $(EXE) <$(PATCH_VENDOR); \
            patch -b $(VENDOR_HEADER) -i $(PATCH_VENDORDEFS); \
        fi; \
        if [ ! -e $(SRC_DIR)/src/vendor/vendor_controller.c ]; then \
            echo "obuspa_LDADD += src/vendor/obuspa-vendor.o" > $(SRC_DIR)/src/vendor/vendor.am; \
            echo -e "obuspa_LDADD += src/vendor/obuspa-vendor_controller.o" >> $(SRC_DIR)/src/vendor/vendor.am; \
            echo -e "obuspa_LDADD += src/vendor/obuspa-vendor_op_sync.o" >> $(SRC_DIR)/src/vendor/vendor.am; \
            echo -e "obuspa_LDADD += src/vendor/obuspa-vendor_op_async.o" >> $(SRC_DIR)/src/vendor/vendor.am; \
        fi; \
        cd $(SRC_DIR); \
        mkdir -p m4; \
        autoreconf --force --install ); \
        (cd $(SRC_DIR); \
        ./configure --enable-coap=no --enable-mqtt=no --enable-websockets=no --enable-bulkdata=no --prefix=$(BCM_FSBUILD_DIR)/ --host=$(TOOLCHAIN_PREFIX) $(BCM_BLT32_FLAGS)); \
    fi;

install_robot: check_config clean_vendor
	@echo "Building usprobot with COMPILE_FLAGS: $(COMPILE_FLAGS)"
	$(MAKE) -C $(SRC_DIR) -j$(shell nproc 2>/dev/null || echo 4) CPPFLAGS="$(CPPFLAGS)"
	@echo "Preserving usprobot binary"
	cp $(SRC_DIR)/$(EXE) $(SRC_DIR)/$(EXE)_robot

install_superrobot: check_config clean_vendor
	@echo "Building uspsuperrobot with COMPILE_FLAGS: $(COMPILE_FLAGS)"
	$(MAKE) -C $(SRC_DIR) -j$(shell nproc 2>/dev/null || echo 4) CPPFLAGS="$(CPPFLAGS)"
	@echo "Preserving uspsuperrobot binary"
	cp $(SRC_DIR)/$(EXE) $(SRC_DIR)/$(EXE)_superrobot

# Build both variants
install: install_robot install_superrobot

# Clean vendor objects to force rebuild with different flags
clean_vendor:
	@if [ -e $(SRC_DIR)/Makefile ]; then \
		echo "Cleaning vendor objects for rebuild"; \
		rm -f $(SRC_DIR)/src/vendor/*.o; \
		rm -f $(SRC_DIR)/src/vendor/.deps/*.Tpo; \
		rm -f $(SRC_DIR)/obuspa; \
	fi

# Full clean - removes entire build including variant-specific files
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
	    rm -rf $(SRC_DIR)/src/vendor_robot; \
	    rm -rf $(SRC_DIR)/src/vendor_superrobot; \
	    rm -f $(SRC_DIR)/src/vendor/*.o; \
	    rm -f $(SRC_DIR)/src/vendor/*_robot.o; \
	    rm -f $(SRC_DIR)/src/vendor/*_superrobot.o; \
	    rm -f $(SRC_DIR)/src/vendor/*.orig; \
	    rm -f $(SRC_DIR)/src/vendor/*.am; \
	    rm -f $(SRC_DIR)/src/vendor/CMakeLists.txt; \
	    rm -f $(SRC_DIR)/src/vendor/vendor_defs.*; \
	    rm -f $(SRC_DIR)/src/vendor/vendor_factory_reset_*; \
	    rm -f $(SRC_DIR)/$(EXE)_robot; \
	    rm -f $(SRC_DIR)/$(EXE)_superrobot; \
	    rm -f $(SRC_DIR)/* 2> /dev/null || true; \
	fi;

