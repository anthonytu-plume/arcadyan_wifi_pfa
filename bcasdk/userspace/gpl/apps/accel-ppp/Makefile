

all dynamic install: conditional_build

#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
# You do not need to modify this part.
#
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

# Source tarball (place in this directory; same pattern as wireguard-tools).
APPSOURCE = accel-ppp-1.14.0.tar.gz
APPDIR = accel-ppp-1.14.0
OBJS_DIR = $(CURR_DIR)/objs/$(PROFILE_ARCH)

# accel-ppp install path: lib vs lib/aarch64 (Broadcom image layout)
ACCEL_LIB_SUFFIX = $(BCM_INSTALL_SUFFIX_DIR)

BCM_OPENSSL_PATH = $(BCM_FSBUILD_DIR)/public
PUBLIC_INC = $(BCM_FSBUILD_DIR)/public/include
PUBLIC_LIB = $(BCM_FSBUILD_DIR)/public/lib$(BCM_INSTALL_SUFFIX_DIR)
CMAKE_PREFIX_PATH = $(BCM_OPENSSL_PATH)
ifneq ($(strip $(TOOLCHAIN_SYSROOT)),)
CMAKE_PREFIX_PATH := $(CMAKE_PREFIX_PATH);$(TOOLCHAIN_SYSROOT)/usr
endif
# Staged headers/libs (pcre2 from public/libs/pcre2 installs under public/)
CMAKE_INCLUDE_PATH = $(PUBLIC_INC)
CMAKE_LIBRARY_PATH = $(PUBLIC_LIB);$(BCM_FSBUILD_DIR)/public/lib;$(BCM_FSBUILD_DIR)/public/lib64
# find_library() does not add -L; link needs explicit search paths (crypto/ssl/pcre2 from public staging).
ACCEL_LINK_DIRS = -L$(PUBLIC_LIB) -L$(BCM_FSBUILD_DIR)/public/lib -L$(BCM_FSBUILD_DIR)/public/lib64
ACCEL_LINK_RPATH = -Wl,-rpath-link,$(PUBLIC_LIB) -Wl,-rpath-link,$(BCM_FSBUILD_DIR)/public/lib -Wl,-rpath-link,$(BCM_FSBUILD_DIR)/public/lib64
ACCEL_CMAKE_LDFLAGS = $(LDFLAGS) $(ACCEL_LINK_DIRS) $(ACCEL_LINK_RPATH)

# Optional out-of-tree pptp.ko (most BSPs already ship pptp in kernel).
ACCEL_BUILD_PPTP_DRIVER ?= OFF

export CXX CC CFLAGS CXXFLAGS LDFLAGS

.PHONY: conditional_build check_untar_patch_configure clean distclean bcm_dorel_distclean

ifeq ($(strip $(BUILD_ACCEL_PPTPNS)),y)

check_untar_patch_configure: sanity_check
	@if [ ! -f "$(PUBLIC_INC)/pcre2.h" ]; then \
		echo "accel-ppp needs pcre2 headers under $(PUBLIC_INC) (enable BUILD_LIBPCRE2 and build public/libs/pcre2)."; \
		exit 1; \
	fi
	@if [ ! -f ./$(APPDIR)/CMakeLists.txt ]; then \
		rm -rf $(APPDIR); \
		(tar xzf $(APPSOURCE) 2>/dev/null || true); \
		if [ -f ./$(APPDIR).patch ]; then \
			echo "Applying $(APPDIR).patch ..."; \
			patch -p0 -b -s < $(APPDIR).patch || exit $$?; \
		fi; \
	fi
	@if [ ! -f ./$(APPDIR)/CMakeLists.txt ]; then \
		echo "missing $(APPSOURCE) in $(CURR_DIR)"; exit 1; \
	fi
	@mkdir -p $(OBJS_DIR)
	@if [ ! -f $(OBJS_DIR)/Makefile ]; then \
		cd $(OBJS_DIR) && cmake -G "Unix Makefiles" \
			-DCMAKE_INSTALL_PREFIX=/ \
			-DCMAKE_INSTALL_SYSCONFDIR=etc \
			-DCMAKE_INSTALL_LOCALSTATEDIR=var \
			-DCMAKE_BUILD_TYPE=Release \
			-DCMAKE_SYSTEM_NAME=Linux \
			-DCMAKE_C_COMPILER="$(firstword $(CC))" \
			-DCMAKE_CXX_COMPILER="$(firstword $(CXX))" \
			$(if $(TOOLCHAIN_SYSROOT),-DCMAKE_SYSROOT="$(TOOLCHAIN_SYSROOT)",) \
			-DOPENSSL_ROOT_DIR="$(BCM_OPENSSL_PATH)" \
			-DCMAKE_INCLUDE_PATH="$(CMAKE_INCLUDE_PATH)" \
			-DCMAKE_LIBRARY_PATH="$(CMAKE_LIBRARY_PATH)" \
			-DCMAKE_C_FLAGS="$(CFLAGS) -I$(PUBLIC_INC)" \
			-DCMAKE_EXE_LINKER_FLAGS="$(ACCEL_CMAKE_LDFLAGS)" \
			-DCMAKE_SHARED_LINKER_FLAGS="$(ACCEL_CMAKE_LDFLAGS)" \
			-DCMAKE_MODULE_LINKER_FLAGS="$(ACCEL_CMAKE_LDFLAGS)" \
			-DCMAKE_PREFIX_PATH="$(CMAKE_PREFIX_PATH)" \
			-DCMAKE_FIND_ROOT_PATH="$(CMAKE_PREFIX_PATH)" \
			-DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER \
			-DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=BOTH \
			-DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=BOTH \
			-DLIB_SUFFIX=$(ACCEL_LIB_SUFFIX) \
			-DSHAPER=FALSE \
			-DRADIUS=FALSE \
			-DLOG_PGSQL=FALSE \
			-DNETSNMP=FALSE \
			-DBUILD_PPTP_DRIVER=$(ACCEL_BUILD_PPTP_DRIVER) \
			$(if $(filter ON,$(ACCEL_BUILD_PPTP_DRIVER)),-DKDIR=$(KERNEL_DIR),) \
			-DIGNORE_GIT=TRUE \
			$(CMAKE_EXTRA) \
			$(CURR_DIR)/$(APPDIR); \
	fi
	@echo "accel-ppp configure done ($(OBJS_DIR))"

conditional_build: check_untar_patch_configure
	$(MAKE) -C $(OBJS_DIR)
	$(MAKE) -C $(OBJS_DIR) install DESTDIR=$(INSTALL_DIR)
	mkdir -p $(INSTALL_DIR)/bin $(INSTALL_DIR)/etc
	ln -sf ../sbin/accel-pppd $(INSTALL_DIR)/bin/accel-pppd
	$(STRIP) $(INSTALL_DIR)/sbin/accel-pppd 2>/dev/null || true
	$(STRIP) $(INSTALL_DIR)/bin/accel-cmd 2>/dev/null || true
	@echo "accel-pppd installed under $(INSTALL_DIR)/sbin"

else
conditional_build: sanity_check
	@echo "skipping $(APPDIR) (not configured)"
endif

clean:
	rm -rf $(APPDIR) objs build

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

bcm_dorel_distclean: distclean
