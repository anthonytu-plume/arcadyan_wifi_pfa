# Makefile to build PPPD

#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
# You do not need to modify this part.
#
all dynamic install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common
COPTS = -O2 -pipe -w -g
INCLUDE_DIRS= -I../include \
              -I$(KERNEL_LINKS_DIR) \
              -I$(BCM_FSBUILD_DIR)/bcmdrivers/include \
              -I$(BCM_FSBUILD_DIR)/shared/opensource/include/$(BRCM_BOARD) \
              -I$(BCM_FSBUILD_DIR)/include \
              -I$(BCM_FSBUILD_DIR)/public/include \
	          -I$(INC_INSTALL_KERNEL_HDR_PATH)/include
CFLAGS+= $(COPTS) $(COMPILE_FLAGS) $(INCLUDE_DIRS)
CFLAGS+=-I$(TOOLCHAIN)/include
CFLAGS+= $(BCM_CFLAGS)
LDFLAGS+=-L$(BCM_FSBUILD_DIR)/public/lib\ -L$(BCM_FSBUILD_DIR)/gpl/lib
PREFIX =
APPVER = 2.5.2
APPSOURCE = ppp-$(APPVER).tar.gz
APPDIR = ppp-$(APPVER)
APPNAME = pppd
# Optional: OpenWrt-derived pptp.so plugin (applied only when BUILD_ACCEL_PPTP=y)
PPP_PPTP_PATCH := ppp-$(APPVER).pptp.patch
DESTDIR = $(CURR_DIR)/install
BCM_PCAP_PATH = $(BCM_FSBUILD_DIR)/public
BCM_OPENSSL_PATH = $(BCM_FSBUILD_DIR)/public  
BCM_PPPD_PATH_VARRUN = /var/run 
LIBS = -lrt 
LIBS += -L$(INSTALL_DIR)/lib

# PPTP client plugin path (align with pppd.h LIB_PPTP_PATH: 64-bit targets use lib64)
ifneq ($(filter aarch64 x86_64 mips64,$(strip $(USER_ARCH))),)
PPTP_SO_LIBDIR := lib64
else
PPTP_SO_LIBDIR := lib
endif

ifneq ($(strip $(BUILD_BRCM_CMS)),)
LIBS 	+= -lcms_msg $(CMS_COMMON_LIBS) $(BCM_FLASH_LIBS)
CFLAGS 	+= $(CMS_COMPILE_FLAGS)
endif

ifneq ($(strip $(BUILD_BRCM_BDK)),)
LIBS 	+= -lcms_msg $(CMS_COMMON_LIBS) $(BCM_FLASH_LIBS)
CFLAGS 	+= $(CMS_COMPILE_FLAGS)
endif	 

ifneq ($(strip $(BUILD_NF_TABLES)),) 
CFLAGS += -DSUPPORT_NF_TABLES 
endif 

CXX := $(CC)

# this app is very very old and uses an internal glibc header
# (sys/cdefs.h) which defines the __P macro for portable
# function prototypes for pre-C90 code. When we're compiling
# with MUSL, just define __P(args) as 'args' on the command
# line.
ifeq ($(BRCM_GLIBC),)
BCM_CFLAGS += -D__P\(args\)=args
endif

export CXX CFLAGS CXXFLAGS LDFLAGS CC USERSPACE_PUBLIC_LIBS_DIR INSTALL_DIR DESTDIR 
export CMS_COMMON_LIBS LIBS 
export BCM_CFLAGS
export INC_INSTALL_KERNEL_HDR_PATH
export KERNEL_DIR KERNEL_LINKS_DIR KERNEL_INCLUDE_LINK_NAME KERNEL_INCLUDE_LINK

clean_build:
	$(MAKE) -C $(CURR_DIR)/$(APPDIR)/pppd clean

clean:
	@if [ -e ./$(APPDIR)/$(APPNAME)/Makefile ]; then \
	rm -rf install ; \
	fi ; \
	if [ -d $(APPDIR) ]; then \
	rm -rf $(APPDIR) ; \
	fi ; \
	if [ -e ./pppd.version ]; then \
	rm -f pppd.version ; \
	fi

#.PHONY: check_untar_patch_configure conditional_build

# Patches: ppp-$(APPVER).patch (always when BUILD_PPPD=y); ppp-$(APPVER).pptp.patch when BUILD_ACCEL_PPTP=y.
# PPTP client plugin is built/installed only when BUILD_ACCEL_PPTP=y (OpenWrt-derived plugin in-tree).
# Toggling BUILD_ACCEL_PPTP on an already-patched tree requires 'make clean' in this directory.

ifneq ($(strip $(BUILD_PPPD)),)
check_untar_patch_configure: sanity_check
	if [ ! -e ./$(APPDIR)/$(APPNAME)/Makefile ]; then \
		echo "Untarring $(APPDIR) source and overrides..." ; \
		(tar xf $(APPSOURCE) || true) ; \
		if [ -f ./$(APPDIR).patch ]; then \
			patch -p0 -b -s < $(APPDIR).patch; \
		fi; \
		if [ "x$(strip $(BUILD_ACCEL_PPTP))" = "xy" ]; then \
			if [ ! -f ./$(PPP_PPTP_PATCH) ]; then echo "missing ./$(PPP_PPTP_PATCH) (BUILD_ACCEL_PPTP=y)"; exit 1; fi; \
			echo "Applying $(PPP_PPTP_PATCH) (PPTP client plugin)"; \
			patch -p0 -b -s < ./$(PPP_PPTP_PATCH) || exit $$?; \
			cd $(APPDIR) && autoreconf -fi && cd $(CURR_DIR); \
		fi; \
		if [ ! -e ./pppd.version ]; then \
		echo PPPD_VERSION = $(APPDIR) > ./pppd.version; \
		fi; \
		echo "Running configure..." ; \
		cd $(APPDIR); \
		(./configure \
		--host=$(TOOLCHAIN_PREFIX) --prefix=$(PREFIX) \
		--enable-silent-rules \
		--with-pcap=$(BCM_PCAP_PATH) --with-openssl=$(BCM_OPENSSL_PATH) --with-runtime-dir=$(BCM_PPPD_PATH_VARRUN) --with-logfile-dir=$(BCM_PPPD_PATH_VARRUN) \
		--enable-multilink \
		LIBS="$(LIBS)" CFLAGS="$(CFLAGS)" LDFLAGS="$(LDFLAGS)"); \
		cd $(CURR_DIR); \
		echo "configure and patch is done" ; \
	fi

conditional_build: check_untar_patch_configure
ifneq ($(strip $(BUILD_BRCM_CMS))$(strip $(BUILD_BRCM_BDK)),)
	# compile pppd	
	$(MAKE) -C $(CURR_DIR)/$(APPDIR)/$(APPNAME) LIBTOOL="$(MLIBTOOL) $(CURR_DIR)/$(APPDIR)/libtool" install
	# install pppd exec
	mkdir -p $(INSTALL_DIR)/bin
	install -m 755 $(CURR_DIR)/install/sbin/$(APPNAME) $(INSTALL_DIR)/bin
	$(STRIP) $(INSTALL_DIR)/bin/$(APPNAME)
	# compile pppd plugins, use install-data option to compile *.so of plugins only
	$(MAKE) -C $(CURR_DIR)/$(APPDIR)/$(APPNAME)/plugins install-data
	# pppoatm libs
	mkdir -p $(INSTALL_DIR)/lib
	$(INSTALL)  -m 755 $(CURR_DIR)/install/lib/$(APPNAME)/$(APPVER)/pppoatm.so $(INSTALL_DIR)/lib
	# pppol2tp libs
	mkdir -p $(INSTALL_DIR)/lib
	$(INSTALL)  -m 755 $(CURR_DIR)/install/lib/$(APPNAME)/$(APPVER)/pppol2tp.so $(INSTALL_DIR)/lib
	$(INSTALL)  -m 755 $(CURR_DIR)/install/lib/$(APPNAME)/$(APPVER)/openl2tp.so $(INSTALL_DIR)/lib
	# pppoe libs
	$(INSTALL)  -m 755 $(CURR_DIR)/install/lib/$(APPNAME)/$(APPVER)/pppoe.so $(INSTALL_DIR)/lib
	cd $(INSTALL_DIR)/lib ; rm -f rp-pppoe.so ; ln -s pppoe.so rp-pppoe.so ;
ifeq ($(strip $(BUILD_ACCEL_PPTP)),y)
	# pptp.so from in-tree OpenWrt-derived plugin (targets BUILD_ACCEL_PPTP=y); path matches LIB_PPTP_PATH
	mkdir -p $(INSTALL_DIR)/$(PPTP_SO_LIBDIR)
	$(INSTALL) -m 755 $(CURR_DIR)/install/lib/$(APPNAME)/$(APPVER)/pptp.so $(INSTALL_DIR)/$(PPTP_SO_LIBDIR)/pptp.so
endif
endif
else
conditional_build: sanity_check
	@echo "skipping $(APPDIR) (not configured)"
endif

bcm_dorel_distclean: clean
	find $(APPDIR) -name .git -or -name .gitignore  -print0 | xargs -0 rm -rf
