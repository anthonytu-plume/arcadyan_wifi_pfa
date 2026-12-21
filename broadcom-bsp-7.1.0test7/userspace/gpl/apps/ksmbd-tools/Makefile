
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

PREFIX = $(BCM_FSBUILD_DIR)/gpl

include $(BUILD_DIR)/make.common

UNTAR_COMPLETE_FILE = .untar_complete
CONFIG_ID_FILE = BRCM_CONFIG_ID_$(TOOLCHAIN_PREFIX)_$(LINUX_VER_STR)

APP_VER=3.5.7
APP_BASE = ksmbd-tools
APP = $(APP_BASE)-$(APP_VER)

.PHONY: conditional_build


ifneq ($(strip $(BUILD_SAMBA)),)
$(APP)/$(UNTAR_COMPLETE_FILE): $(APP).tar.gz
	rm -rf $(APP)
	tar zxvf $(APP).tar.gz
	@echo "$(APP) is untarred"
	patch -p1 -b -s -d$(APP) < ksmbd-tools.patch
	@echo "$(APP) is patched"
	touch $(APP)/$(UNTAR_COMPLETE_FILE)

$(APP)/$(CONFIG_ID_FILE): $(APP)/$(UNTAR_COMPLETE_FILE)
	(cd $(APP); \
	echo "$(APP_VER)" > .tarball-version; \
	./configure --host=$(TOOLCHAIN_PREFIX) --prefix=$(PREFIX) --enable-silent-rules --sysconfdir=/var --with-rundir=/var/run --with-gnu-ld \
	    PKG_CONFIG_LIBDIR=$(BCM_FSBUILD_DIR)/gpl/lib/:$(BCM_FSBUILD_DIR)/public/lib/ \
	    PKG_CONFIG_PATH=$(BCM_FSBUILD_DIR)/gpl/lib/pkgconfig:$(BCM_FSBUILD_DIR)/public/lib/pkgconfig \
	    GLIB_LIBS=-L$(BCM_FSBUILD_DIR)/public/lib/pkgconfig\ -lglib-2.0\ -lpcre2-8 \
	    CFLAGS=-s\ -Os\ -w ;)
	@echo "$(APP) is configured"
	rm -f $(APP)/$(CONFIG_ID_FILE)
	touch $(APP)/$(CONFIG_ID_FILE)

conditional_build: $(APP)/$(CONFIG_ID_FILE)
	$(MAKE) -C $(APP) V=1 LIBTOOL="$(MLIBTOOL) $(CURR_DIR)/$(APP)/libtool"
	$(MAKE) -C $(APP) LIBTOOL="$(MLIBTOOL) $(CURR_DIR)/$(APP)/libtool" install

	cp -a $(BCM_FSBUILD_DIR)/gpl/libexec/ksmbd.tools $(BCM_FSINSTALL_DIR)/bin
	ln -sf ksmbd.tools $(BCM_FSINSTALL_DIR)/bin/ksmbd.control
	ln -sf ksmbd.tools $(BCM_FSINSTALL_DIR)/bin/ksmbd.mountd
	ln -sf ksmbd.tools $(BCM_FSINSTALL_DIR)/bin/ksmbd.addshare
	ln -sf ksmbd.tools $(BCM_FSINSTALL_DIR)/bin/ksmbd.adduser
	$(INSTALL) -m 444 ksmbd.conf $(BCM_FSINSTALL_DIR)/etc/
	$(INSTALL) -m 777 K25ksmbd $(BCM_FSINSTALL_DIR)/etc/rc3.d/
	
	echo "Done building $(APP_BASE)"
else
conditional_build:
	@echo "skipping $(APP) (not configured)"
endif


# NOTE: make clean from within app does not do a proper job, so wiping out
# entire directory to ensure consistency.
clean:
	rm -f $(BCM_FSINSTALL_DIR)/bin/ksmbd.tools
	rm -f $(BCM_FSINSTALL_DIR)/bin/ksmbd.control
	rm -f $(BCM_FSINSTALL_DIR)/bin/ksmbd.mountd
	rm -f $(BCM_FSINSTALL_DIR)/bin/ksmbd.addshare
	rm -f $(BCM_FSINSTALL_DIR)/bin/ksmbd.adduser
	rm -f $(BCM_FSINSTALL_DIR)/etc/ksmbd.conf
	rm -f $(BCM_FSINSTALL_DIR)/etc/rc3.d/K25ksmbd
	-[ ! -e $(APP)/Makefile ] || $(MAKE) -C $(APP) uninstall clean distclean
	rm -rf $(APP)

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean



