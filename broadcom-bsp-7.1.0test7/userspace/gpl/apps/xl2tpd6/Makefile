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

APP = xl2tpd6-master

clean:
	@rm -rf $(APP) ;
	@rm -f $(INSTALL_DIR)/bin/xl2tpd6 ;

#.PHONY: check_untar_patch_configure conditional_build

ifneq ($(strip $(BUILD_L2TPAC)),)
check_untar_patch_configure: sanity_check
	@if [ ! -e $(APP)/README.md ]; then \
    	    echo "Unzipping original $(APP) source"; \
	    (unzip $(APP).zip > /dev/null || true); \
	    if [ -e ./$(APP)/Makefile ];then \
                cd $(APP) && patch -p1 -b -s < ../$(APP).patch; \
	        echo "configure and patch is done" ; \
	    fi; \
	 fi   

conditional_build: check_untar_patch_configure
	cd ./$(APP); $(MAKE) ; $(MAKE) install;
	mkdir -p $(INSTALL_DIR)/etc/xl2tpd6
	cp -f ./$(APP)/examples/xl2tpd.conf $(INSTALL_DIR)/etc/xl2tpd6/
	mkdir -p $(INSTALL_DIR)/etc/ppp/peers
	cp -f ./$(APP)/examples/ppp-options.xl2tpd $(INSTALL_DIR)/etc/ppp/peers/ppp-options.xl2tpd6
else	
conditional_build: sanity_check
	@echo "skipping $(APP) (not configured)"
endif

