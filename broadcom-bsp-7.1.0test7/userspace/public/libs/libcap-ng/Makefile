APP := libcap-ng-0.8.3
LIB := libcap-ng.so

all dynamic install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

ifneq ($(strip $(BUILD_LIBCAP_NG)),)
conditional_build: build_and_install
else
conditional_build:
	@echo "skipping $(APP) (not configured)"
endif

$(APP)/Makefile: $(APP).tar.gz Makefile
	rm -rf $(APP)
	mkdir -p $(APP)
	cd $(APP) && tar --strip-components=1 -xzf ../$(APP).tar.gz
	cd $(APP) && ./configure --host=$(TOOLCHAIN_PREFIX) --prefix=$(BCM_FSBUILD_DIR)/public --enable-silent-rules --disable-nls --without-python --without-python3
	touch $@

build_and_install: $(APP)/Makefile
	$(MAKE) -C $(APP) LIBTOOL="$(MLIBTOOL) $(CURR_DIR)/$(APP)/libtool"
	$(MAKE) -C $(APP) LIBTOOL="$(MLIBTOOL) $(CURR_DIR)/$(APP)/libtool" install
	mkdir -p $(INSTALL_DIR)/lib
	cp -d $(BCM_FSBUILD_DIR)/public/lib/$(LIB)* $(INSTALL_DIR)/lib/
	$(STRIP) $(INSTALL_DIR)/lib/$(LIB)*

clean:
	rm -rf $(APP)
	rm -f $(INSTALL_DIR)/lib/$(LIB)*

distclean: clean

shell:
	bash -i

