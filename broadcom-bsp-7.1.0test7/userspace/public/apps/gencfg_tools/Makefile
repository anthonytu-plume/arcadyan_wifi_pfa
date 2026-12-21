
all dynamic install: conditional_build


#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
#

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

clean:
	rm -f $(INSTALL_DIR)/etc/init.d/gencfg_init.sh
	rm -f $(INSTALL_DIR)/etc/rc3.d/S80gencfg_init.sh
ifeq ($(BCM_PON),y)
	rm -f $(INSTALL_DIR)/etc/rc3.d/S90gencfg_pon.sh
endif	

ifneq ($(strip $(BUILD_GENCFG_TOOLS)),)

conditional_build: 
	mkdir -p $(INSTALL_DIR)/etc/init.d
	mkdir -p $(INSTALL_DIR)/etc/rc3.d
ifeq ($(BUILD_OPENSYNC),y)
ifeq ($(BCM_PON),y)
	install scripts/gencfg_pon.sh $(INSTALL_DIR)/etc/init.d
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S45gencfg_pon.sh ; ln -s ../init.d/gencfg_pon.sh S45gencfg_pon.sh)
else
	install scripts/osync_gencfg_init.sh $(INSTALL_DIR)/etc/init.d
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S45gencfg_init.sh ; ln -s ../init.d/osync_gencfg_init.sh S45gencfg_init.sh)
endif
else
	install scripts/gencfg_init.sh $(INSTALL_DIR)/etc/init.d
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S80gencfg_init.sh ; ln -s ../init.d/gencfg_init.sh S80gencfg_init.sh)
ifeq ($(BCM_PON),y)
	install scripts/gencfg_pon.sh $(INSTALL_DIR)/etc/init.d
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S90gencfg_pon.sh ; ln -s ../init.d/gencfg_pon.sh S90gencfg_pon.sh)
endif	
ifeq ($(BUILD_CPC),y)
	install scripts/gencfg_cpc.sh $(INSTALL_DIR)/etc/init.d
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S81gencfg_cpc.sh ; ln -s ../init.d/gencfg_cpc.sh S81gencfg_cpc.sh)
	rm -f $(INSTALL_DIR)/etc/init.d/ssl.sh
	install cpc/ssl.sh $(INSTALL_DIR)/etc/init.d
	rm -f $(INSTALL_DIR)/etc/group
	install cpc/group $(INSTALL_DIR)/etc
	rm -f $(INSTALL_DIR)/etc/gshadow
	install cpc/gshadow $(INSTALL_DIR)/etc
	rm -f $(INSTALL_DIR)/etc/inetd.conf
	install cpc/inetd.conf $(INSTALL_DIR)/etc
	rm -f $(INSTALL_DIR)/etc/passwd
	install cpc/passwd $(INSTALL_DIR)/etc
	rm -f $(INSTALL_DIR)/etc/passwd.static
	install cpc/passwd.static $(INSTALL_DIR)/etc
	rm -f $(INSTALL_DIR)/etc/securetty
	install cpc/securetty $(INSTALL_DIR)/etc
	rm -f $(INSTALL_DIR)/etc/shadow
	rm -f $(INSTALL_DIR)/etc/shadow-
	install cpc/shadow $(INSTALL_DIR)/etc
	install cpc/shadow- $(INSTALL_DIR)/etc
endif
endif	
else
conditional_build:
	@echo "Skipping GENCFG_TOOLS (not configured)"
endif

