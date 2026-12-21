all dynamic install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

APP_VER=3.4
APP_BIN= libconfuse
APP = $(APP_BIN)-$(APP_VER)


ifneq ($(strip $(BUILD_DDNSD)),)
conditional_build: $(APP)
else
conditional_build:
	@echo "skipping $(APP_BIN) (not configured)"
endif

$(APP)/autogen.sh:
	mkdir -p $(APP)
	tar -xvzf $(APP).tar.gz --strip-components=1 -C $(APP)
	cd $(APP); ./autogen.sh

$(APP)/configure: $(APP)/autogen.sh
	cd $(APP)
	touch -c $(APP)/configure
	@echo "$(APP) is untarred"

$(APP)/Makefile: $(APP)/configure
	if [ -e $(APP) ]; then \
	    cd $(APP); \
	    export CFLAGS=$(CFLAGS_32); \
	    ./configure --host=$(TOOLCHAIN_PREFIX) --prefix=$(BCM_FSBUILD_DIR)/public/; \
	    cd ..; \
	fi;
	@echo "$(APP) is configured"

check_config: $(APP)/Makefile

$(APP): check_config
	$(MAKE) -C $(APP) 
	$(MAKE) -C $(APP) install
	mkdir -p $(INSTALL_DIR)/lib
	cp -d $(BCM_FSBUILD_DIR)/public/lib/libconfuse*.so* $(INSTALL_DIR)/lib/
	@echo "Done building $(APP)"

clean:
	rm -rf $(APP)

distclean: clean
