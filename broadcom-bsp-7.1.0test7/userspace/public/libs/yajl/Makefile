APP := yajl-2.1.0
LIB := libyajl.so
TARBALL := yajl-2.1.0.tar.xz
UNTAR_FOLDER := yajl-2.1.0

all dynamic install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

CMAKE := cmake
CMAKE_TOOLCHAIN := toolchain.cmake

ifneq ($(strip $(BUILD_YAJL)),)
conditional_build: build/Makefile
	$(MAKE) -C build
	$(MAKE) -C build install
	mkdir -p $(INSTALL_DIR)/lib
	cp -d $(BCM_FSBUILD_DIR)/public/lib/$(LIB)* $(INSTALL_DIR)/lib/
	$(STRIP) $(INSTALL_DIR)/lib/$(LIB)*
else
conditional_build:
	@echo "skipping $(APP) (not configured)"
endif

$(UNTAR_FOLDER)/CMakeLists.txt: $(TARBALL)
	rm -rf $(UNTAR_FOLDER)
	tar xf $(TARBALL)
	# Apply patches if any
	if [ -e 010-CVE-2023-33460.patch ]; then \
		cd $(UNTAR_FOLDER) && patch -p1 < ../010-CVE-2023-33460.patch; \
	fi
	if [ -e 020-cmake-fixes.patch ]; then \
		cd $(UNTAR_FOLDER) && patch -p1 < ../020-cmake-fixes.patch; \
	fi
	touch $@

build/$(CMAKE_TOOLCHAIN): Makefile
	@mkdir -p $(dir $@)
	@echo "set(CMAKE_SYSTEM_NAME Linux)" > $@
	@echo "set(CMAKE_SYSTEM_PROCESSOR $(ARCH))" >> $@
	@echo "set(CMAKE_PROGRAM_PATH $(TOOLCHAIN_TOP)/$(TOOLCHAIN_USR_DIR)/bin)" >> $@
	@echo "set(CMAKE_C_COMPILER $(TOOLCHAIN_PREFIX)-gcc)" >> $@
	@echo "set(CMAKE_CXX_COMPILER $(TOOLCHAIN_PREFIX)-g++)" >> $@
	@echo "set(CMAKE_FIND_ROOT_PATH $(TOOLCHAIN_SYSROOT) $(INSTALL_DIR))" >> $@
	@echo "set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)" >> $@
	@echo "set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)" >> $@
	@echo "set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)" >> $@
	@echo "set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)" >> $@

build/Makefile: build/$(CMAKE_TOOLCHAIN) $(UNTAR_FOLDER)/CMakeLists.txt
	@mkdir -p $(dir $@)
	cd build && \
	$(CMAKE) ../$(UNTAR_FOLDER) \
		-DCMAKE_POLICY_VERSION_MINIMUM=3.10 \
		-DCMAKE_TOOLCHAIN_FILE=$(CMAKE_TOOLCHAIN) \
		-DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_INSTALL_PREFIX=$(BCM_FSBUILD_DIR)/public \
		-DBUILD_SHARED_LIBS=ON
	touch $@

clean:
	rm -rf build $(UNTAR_FOLDER)
	rm -f $(INSTALL_DIR)/lib/$(LIB)*

distclean: clean

shell:
	bash -i

