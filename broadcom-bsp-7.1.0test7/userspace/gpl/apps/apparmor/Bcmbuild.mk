APP := apparmor-v5.0.2

all install: conditional_build 


CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

export CFLAGS APP

ifneq ($(strip $(BUILD_APPARMOR)),)
conditional_build:
	$(MAKE) -f Makefile install
	cp -P $(BCM_FSBUILD_DIR)/gpl/lib/libapparmor.so* $(BCM_FSINSTALL_DIR)/lib/.
	mkdir -p $(BCM_FSINSTALL_DIR)/usr/bin
	mkdir -p $(BCM_FSINSTALL_DIR)/usr/sbin
	mkdir -p $(BCM_FSINSTALL_DIR)/sbin
	cp -p $(BCM_FSBUILD_DIR)/gpl/usr/bin/aa-* $(BCM_FSINSTALL_DIR)/usr/bin/.
	cp -p $(BCM_FSBUILD_DIR)/gpl/usr/sbin/aa-status $(BCM_FSINSTALL_DIR)/usr/sbin/.
	cp -p $(BCM_FSBUILD_DIR)/gpl/sbin/apparmor_parser $(BCM_FSINSTALL_DIR)/sbin/.
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/apparmor
	cp -p $(BCM_FSBUILD_DIR)/gpl/etc/apparmor/parser.conf $(BCM_FSINSTALL_DIR)/etc/apparmor/.
ifeq ($(strip $(BUILD_LXC)),y)
	rm -rf $(INSTALL_DIR)/etc/apparmor.d
	ln -s /var/apparmor.d $(INSTALL_DIR)/etc/apparmor.d
endif
else
conditional_build:
	@echo "skipping $(APP) (not configured)"
endif


clean:
	rm -rf $(INSTALL_DIR)/etc/apparmor
	rm -rf $(INSTALL_DIR)/etc/apparmor.d
	rm -rf $(INSTALL_DIR)/etc/lxcapparmor.d
	rm -rf $(INSTALL_DIR)/lib/apparmor
	rm -rf $(INSTALL_DIR)/var/lib/apparmor
	rm -f $(INSTALL_DIR)/lib/libapparmor.*
	-$(MAKE) -f Makefile clean

shell:
	bash -i
