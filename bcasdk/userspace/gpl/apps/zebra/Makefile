VER := 10.6.2
PKG := frr-$(VER)
APP := frr

# Pick the newest version-suffixed python3.X that ships a -config tool (the
# -config presence implies the dev/embed environment is installed), so we do not
# trust the unversioned python3-config, which on some hosts (RHEL LSF nodes) is
# pinned by alternatives to an old platform python (3.6).
# NOTE: inside a $(shell ...) VARIABLE ASSIGNMENT, make parses '#' as a comment
# and will swallow the closing ')', causing "unterminated call to function
# 'shell': missing ')'". Keep sed delimiters as '|' (not '#') here.
PY_VER_NAME := $(shell ls /usr/bin/python3.[0-9]*-config /usr/local/bin/python3.[0-9]*-config 2>/dev/null | sed 's|.*/||' | sed 's/-config//' | grep -xE 'python3\.[0-9]+' | sort -t. -k2 -n -r | uniq | head -n 1)
REAL_PYTHON := $(if $(PY_VER_NAME),$(shell which $(PY_VER_NAME) 2>/dev/null),)
PYTHON ?= $(if $(REAL_PYTHON),$(REAL_PYTHON),$(shell which python3 2>/dev/null))

BCM_BLT32_FLAGS += --localstatedir=/var --sysconfdir=/etc
BCM_BLT32_FLAGS += --disable-vtysh --disable-doc --disable-bgpd --disable-ripngd
BCM_BLT32_FLAGS += --disable-ospfd --disable-ospf6d --disable-nhrpd --disable-watchfrr
BCM_BLT32_FLAGS += --disable-isisd --disable-pimd --disable-bgp-announce --disable-ospfapi
BCM_BLT32_FLAGS += --disable-ldpd --disable-eigrpd --disable-babeld --disable-pbrd --disable-vrrpd --disable-sharpd --disable-staticd --disable-bfdd --disable-fabricd
BCM_BLT32_FLAGS += --disable-pim6d --disable-pathd --disable-mgmtd --disable-protobuf --disable-backtrace --disable-capabilities
BCM_BLT32_FLAGS += --enable-user=admin --enable-group=root

build_libyang: libyang-3.13.6.tar.gz
	@if [ ! -e $(BCM_FSBUILD_DIR)/public/lib/libyang.so ]; then \
		echo "Building libyang dependency..."; \
		rm -rf libyang; \
		mkdir -p libyang; \
		( cd libyang && tar --strip-components=1 -xzf ../libyang-3.13.6.tar.gz && \
		  sed -i 's/cmake_minimum_required(VERSION 3.0.2)/cmake_minimum_required(VERSION 3.5)/g' CMakeModules/uninstall.cmake && \
		  mkdir -p build && cd build && \
		  cmake .. -DCMAKE_C_COMPILER="$(firstword $(CC))" \
		           -DCMAKE_C_FLAGS="$(wordlist 2,$(words $(CC)),$(CC))" \
		           -DCMAKE_CXX_COMPILER="$(firstword $(CXX))" \
		           -DCMAKE_CXX_FLAGS="$(wordlist 2,$(words $(CXX)),$(CXX))" \
		           -DCMAKE_INSTALL_LIBDIR=lib \
		           -DCMAKE_INSTALL_PREFIX=$(BCM_FSBUILD_DIR)/public \
		           -DCMAKE_PREFIX_PATH=$(BCM_FSBUILD_DIR)/public \
		           -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
		           -DCMAKE_DISABLE_FIND_PACKAGE_XXHash=TRUE \
		           -DCMAKE_BUILD_TYPE=MinSizeRel \
		           -DENABLE_LYD_PRIV=ON -DENABLE_BUILD_TESTS=OFF -DENABLE_VALGRIND_TESTS=OFF && \
		  $(MAKE) -j$$(nproc) && $(MAKE) install ); \
	fi

check_config: $(PKG).tar.gz build_libyang
	@if [ -d $(APP) ] && [ -f $(APP)/build/Makefile ] && [ -n "$(BCM_FSBUILD_DIR)" ] && ! grep -q "$(BCM_FSBUILD_DIR)" $(APP)/build/Makefile 2>/dev/null; then \
		echo "Profile changed, cleaning $(APP)..."; \
		rm -rf $(APP); \
	fi
	@if [ ! -e $(APP)/build/$@ ]; then \
	    rm -rf $(APP); \
	    echo "Untarring original $(APP) source and configure"; \
		mkdir -p $(APP); \
		( cd $(APP); tar --strip-components=1 -xzf ../$(PKG).tar.gz; \
		  if [ ! -e ./configure ]; then \
		    echo "Running bootstrap.sh to generate configure..."; \
		    ./bootstrap.sh; \
		  fi; \
		  echo "*********************Applying patches to $(APP)"; \
		  patch -p1 -b -s < ../patch.$(APP)_cross; \
		  echo "Building clippy using native toolchain..."; \
		  mkdir -p build-clippy && cd build-clippy && \
		  CC=gcc CXX=g++ LD=ld AR=ar AS=as RANLIB=ranlib STRIP=strip CFLAGS="" CXXFLAGS="" LDFLAGS="" CPPFLAGS="" PYTHON=$(PYTHON) ../configure --enable-clippy-only && \
		  $(MAKE) clippy-only ); \
		echo "*********************Configuring target $(APP)"; \
		mkdir -p $(APP)/build; \
		( cd $(APP)/build; \
		  PKG_CONFIG_LIBDIR=$(BCM_FSBUILD_DIR)/public/lib/pkgconfig PKG_CONFIG_PATH="" PYTHON=$(PYTHON) ../configure --prefix=$(BCM_FSBUILD_DIR) --enable-silent-rules \
		  --host=$(TOOLCHAIN_PREFIX) --with-clippy=../build-clippy/lib/clippy $(BCM_BLT32_FLAGS) CFLAGS="-I$(BCM_FSBUILD_DIR)/public/include \
		  -ffunction-sections -fdata-sections $(CFLAGS)" CPPFLAGS="-I$(BCM_FSBUILD_DIR)/public/include $(CPPFLAGS)" LDFLAGS="-L$(BCM_FSBUILD_DIR)/public/lib \
		  -L$(BCM_FSBUILD_DIR)/private/lib -Wl,-rpath-link,$(BCM_FSBUILD_DIR)/public/lib -Wl,--gc-sections $(BCM_LD_FLAGS)" && \
		  touch $@ ); \
	fi

install: check_config
	if [ ! -d $(APP)/build/.libs ]; then \
		$(MAKE) -j$$(nproc) -C $(APP)/build; \
	    $(MAKE) -C $(APP)/build install-exec; \
	fi;

clean:
	-[ ! -e $(APP)/build/Makefile ] || $(MAKE) -C $(APP)/build uninstall
	@if [ -e libyang/CMakeModules/uninstall.cmake ]; then \
		sed -i 's/cmake_minimum_required(VERSION 3.0.2)/cmake_minimum_required(VERSION 3.5)/g' libyang/CMakeModules/uninstall.cmake; \
	fi
	-[ ! -e libyang/build/Makefile ] || $(MAKE) -C libyang/build uninstall
	rm -rf libyang $(APP)
