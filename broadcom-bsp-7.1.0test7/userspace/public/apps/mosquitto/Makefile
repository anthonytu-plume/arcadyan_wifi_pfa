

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


LDFLAGS += $(BCM_LD_FLAGS)

# Avoid warnings for this oss applications. 
CFLAGS+=-w 
export CFLAGS LDFLAGS

unexport CROSS_COMPILE

APP = mosquitto
VER = 2.1.2
APPV = $(APP)-$(VER)

.PHONY: check_untar_patch_configure conditional_build check_versions

ifneq ($(strip $(BUILD_MOSQUITTO)),)
conditional_build: $(APP)
else ifneq ($(strip $(BCM_COND_HAVE_MOSQUITTO)),)
conditional_build:
	@echo "$(APP) will be provided externally (not built by BDK build system)"
else 
conditional_build: sanity_check
	@echo "skipping $(APP) (not configured)"
endif

check_untar_patch_configure:
	if [ ! -d $(APPV) ]; then \
	tar xkfz $(APPV).tar.gz; \
	(cd $(APPV); patch -p1 < ../$(APPV).patch); \
	fi

$(APP): check_untar_patch_configure
	$(MAKE) -C ./$(APPV) DESTDIR=$(BCM_FSBUILD_DIR)/public WITH_CJSON=no WITH_TLS_PSK=no WITH_MEMORY_TRACKING=no WITH_EDITLINE=no WITH_HTTP_API=no WITH_SQLITE=no
	$(MAKE) -C ./$(APPV)/client install DESTDIR=$(BCM_FSBUILD_DIR)/public
	$(MAKE) -C ./$(APPV)/src install DESTDIR=$(BCM_FSBUILD_DIR)/public
	$(MAKE) -C ./$(APPV)/lib install DESTDIR=$(BCM_FSBUILD_DIR)/public
	$(INSTALL) -d $(BCM_FSBUILD_DIR)/public/include/mosquitto
	$(INSTALL) -m 644 ./$(APPV)/include/mosquitto/*.h $(BCM_FSBUILD_DIR)/public/include/mosquitto/.
	$(INSTALL) -m 644 ./$(APPV)/include/*.h $(BCM_FSBUILD_DIR)/public/include/.
	$(INSTALL) -m 755 $(BCM_FSBUILD_DIR)/public/bin/mosquitto*  $(INSTALL_DIR)/bin/.
	$(INSTALL) -m 755 $(BCM_FSBUILD_DIR)/public/sbin/mosquitto  $(INSTALL_DIR)/bin/mosquitto
	cp -d $(BCM_FSBUILD_DIR)/public/lib/libmosquitto* $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
	if [ -e ./$(APPV)/apps/mosquitto_passwd/mosquitto_passwd ];then install -m 755 ./$(APPV)/apps/mosquitto_passwd/mosquitto_passwd  $(INSTALL_DIR)/bin/mosquitto_passwd;fi;

clean:
	@if [ -d $(APPV) ]; then \
	$(MAKE) -C $(APPV)/client uninstall DESTDIR=$(BCM_FSBUILD_DIR)/public; \
	$(MAKE) -C $(APPV)/src uninstall DESTDIR=$(BCM_FSBUILD_DIR)/public; \
	$(MAKE) -C $(APPV)/lib uninstall DESTDIR=$(BCM_FSBUILD_DIR)/public; \
	$(MAKE) -C $(APPV) clean DESTDIR=$(BCM_FSBUILD_DIR)/public; \
	fi
	rm -f $(INSTALL_DIR)/bin/mosquitto*
	rm -f $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)/libmosquitto*
	rm -f $(BCM_FSBUILD_DIR)/public/include/mosquitto.h
	rm -f $(BCM_FSBUILD_DIR)/public/include/mosquitto_broker.h
	rm -f $(BCM_FSBUILD_DIR)/public/include/mosquitto_plugin.h
	rm -f $(BCM_FSBUILD_DIR)/public/include/mosquittopp.h
	rm -f $(BCM_FSBUILD_DIR)/public/include/mqtt_protocol.h
	rm -rf $(BCM_FSBUILD_DIR)/public/include/mosquitto
	rm -rf $(APPV)
