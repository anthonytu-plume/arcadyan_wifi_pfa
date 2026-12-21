
all dynamic install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

UNTAR_COMPLETE_FILE = .bcm_untar_complete

APP_VERSION = 4.12.0
APP = syslog-ng-$(APP_VERSION)
SYSLOG_RELEASE = $(shell echo $(APP_VERSION) | cut -d. -f1,2)

PREFIX = $(BCM_FSBUILD_DIR)/gpl

CONFIGURE_ARGS :=  \
	--disable-afsnmp \
	--disable-tcp-wrapper \
	--disable-spoof-source \
	--disable-sql \
	--disable-linux-caps \
	--with-jsonc=system \
	--enable-cpp=no \
	--enable-json=yes \
	--disable-http \
	--disable-smtp \
	--disable-mqtt \
	--disable-redis \
	--disable-dependency-tracking \
	--disable-python \
	--disable-geoip2 \
	--disable-java \
	--disable-java-modules \
	--with-librabbitmq-client=no \
	--with-mongoc=no


export CFLAGS LDFLAGS

CFLAGS=-I$(BCM_FSBUILD_DIR)/public/include -I$(BCM_FSBUILD_DIR)/public/include/json-c
LDFLAGS+=-L$(BCM_FSBUILD_DIR)/gpl/lib -L$(BCM_FSBUILD_DIR)/public/lib -ljson-c -lssl -lcrypto -lpcre2-8
# Set correct module path prefix
ifeq ($(USER_ARCH),aarch64)
BCM_LIB_SUFFIX=/lib64
else
BCM_LIB_SUFFIX=/lib
endif

ifeq ($(strip $(BCM_COND_HAVE_PRPL_LIBS)),)
ifneq ($(strip $(BUILD_SYSLOGNG)),)
$(APP)/$(UNTAR_COMPLETE_FILE): $(APP).tar.gz
	tar xzf $(APP).tar.gz 2> /dev/null
	@echo "$(APP) is untarred"
	touch $(APP)/$(UNTAR_COMPLETE_FILE)
	patch -p1 -b -s -d$(APP) < remove_rpath.patch


conditional_build: $(APP)/$(UNTAR_COMPLETE_FILE) sanity_check
	cd $(APP); \
	export PKG_CONFIG_LIBDIR=$(PREFIX)/lib:$(PREFIX)/../public/lib; \
	export PKG_CONFIG_PATH=$(PREFIX)/lib/pkgconfig:$(BCM_FSBUILD_DIR)/public/lib/pkgconfig; \
	echo " $(APP) is configuring ";\
	./configure --host=$(TOOLCHAIN_PREFIX) --prefix=/ --enable-silent-rules --with-module-path=$(BCM_LIB_SUFFIX)/syslog-ng --exec-prefix=/ --bindir=/bin --sbindir=/sbin --sysconfdir=/etc --localstatedir=/var --datadir=/usr/share --mandir=/usr/man --infodir=/usr/info $(CONFIGURE_ARGS); \
	$(MAKE) -C lib/ivykis; \
	$(MAKE) LIBTOOL="$(MLIBTOOL) --enable-shared $(CURR_DIR)/$(APP)/libtool"; \
	echo "Fixing .la files paths before install..."; \
	$(MAKE) DESTDIR=$(PREFIX) LIBTOOL="$(MLIBTOOL) --enable-shared $(CURR_DIR)/$(APP)/libtool" install
	rm -rf $(PREFIX)/lib/syslog-ng/*.la
	rm -rf $(PREFIX)/lib/syslog-ng/loggen/*.la
	test -z $(INSTALL_DIR)/sbin || mkdir -p $(INSTALL_DIR)/sbin
	cp -f $(PREFIX)/sbin/syslog* $(INSTALL_DIR)/sbin
	test -z $(INSTALL_DIR)/lib/gpl || mkdir -p $(INSTALL_DIR)/lib/gpl
	cp -r -f $(PREFIX)/lib/syslog-ng $(INSTALL_DIR)/lib/gpl
	# Remove static module archives left by earlier builds from both staging trees.
	find $(PREFIX)/lib/syslog-ng $(INSTALL_DIR)/lib/gpl/syslog-ng \
		-name '*.a' -delete
	cp -f $(PREFIX)/lib/libsyslog-ng-$(SYSLOG_RELEASE).so.0 $(INSTALL_DIR)/lib/gpl
	cp -f $(PREFIX)/lib/libsyslog-ng-$(SYSLOG_RELEASE).so.0.0.0 $(INSTALL_DIR)/lib/gpl
	cp -f $(PREFIX)/lib/libsyslog-ng.so $(INSTALL_DIR)/lib/gpl
	cp -f $(PREFIX)/lib/libsecret-storage.so $(INSTALL_DIR)/lib/gpl
	cp -f $(PREFIX)/lib/libevtlog.so $(INSTALL_DIR)/lib/gpl
	cp -f $(PREFIX)/lib/libloggen_plugin.so $(INSTALL_DIR)/lib/gpl
	cp -f $(PREFIX)/lib/libloggen_helper.so $(INSTALL_DIR)/lib/gpl
	cp -f $(PREFIX)/lib/libevtlog-$(SYSLOG_RELEASE).so.0 $(INSTALL_DIR)/lib/gpl
	cp -f $(PREFIX)/lib/libsecret-storage.so.0 $(INSTALL_DIR)/lib/gpl
	cp -f $(PREFIX)/lib/libloggen_helper-$(SYSLOG_RELEASE).so.0 $(INSTALL_DIR)/lib/gpl
	cp -f $(PREFIX)/lib/libloggen_plugin-$(SYSLOG_RELEASE).so.0 $(INSTALL_DIR)/lib/gpl
	mkdir -p $(INSTALL_DIR)/usr/share/syslog-ng/include
	mkdir -p $(INSTALL_DIR)/etc/syslog-ng.d
	touch $(INSTALL_DIR)/etc/syslog-ng.d/.keep
	cp -r $(PREFIX)/usr/share/syslog-ng/include/scl $(INSTALL_DIR)/usr/share/syslog-ng/include/
	cp -r $(PREFIX)/usr/share/syslog-ng/smart-multi-line.fsm $(INSTALL_DIR)/usr/share/syslog-ng/
else  #ifneq ($(strip $(BUILD_SYSLOGNG)),)
conditional_build: sanity_check
	@echo "skipping $(APP) (not configured)"
endif
else  #ifeq ($(strip $(BCM_COND_HAVE_PRPL_LIBS)),)
conditional_build: sanity_check
	@echo "$(APP) will be provided externally (not built by BDK build system)"
endif

clean:
	rm -rf $(APP)
	rm -rf $(PREFIX)/lib/libsyslog-ng*
	rm -rf $(PREFIX)/lib/libevtlog*
	rm -rf $(PREFIX)/lib/libsecret-storage*
	rm -rf $(PREFIX)/lib/libloggen*
	rm -rf $(PREFIX)/lib/syslog-ng
	rm -rf $(PREFIX)/sbin/syslog*
	rm -rf $(PREFIX)/usr/share/syslog-ng
	rm -rf $(INSTALL_DIR)/sbin/syslog*
	rm -rf $(INSTALL_DIR)/lib/gpl/syslog-ng
	rm -rf $(INSTALL_DIR)/lib/gpl/libsyslog-ng*
	rm -rf $(INSTALL_DIR)/lib/gpl/libevtlog*
	rm -rf $(INSTALL_DIR)/lib/gpl/libsecret-storage*
	rm -rf $(INSTALL_DIR)/lib/gpl/libloggen*
	rm -rf $(INSTALL_DIR)/usr/share/syslog-ng
	rm -rf $(INSTALL_DIR)/etc/syslog-ng.d
	
# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

shell:
	bash
