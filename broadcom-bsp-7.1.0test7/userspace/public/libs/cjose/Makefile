APP = cjose
VERSION = 0.6.2.7
APP_NAME = $(APP)-$(VERSION)

check_config: $(APP_NAME).tar.gz
	@if [ ! -e $(APP)/Makefile ]; then \
	    echo "Untarring original $(APP_NAME) source and configure"; \
		mkdir -p $(APP); \
		( cd $(APP); tar --strip-components=1 -xzf ../$(APP_NAME).tar.gz; \
		./configure --prefix=$(BCM_FSBUILD_DIR)/public --host=$(TOOLCHAIN_PREFIX) \
		--enable-silent-rules \
		--disable-doxygen-doc \
		$(BCM_BLT32_FLAGS) ); \
	fi

install: check_config
	$(MAKE) -C $(APP) LIBTOOL="$(MLIBTOOL) $(CURDIR)/$(APP)/libtool" install;

clean:
	-[ ! -e $(APP)/Makefile ] || $(MAKE) -C $(APP) uninstall
	rm -rf $(APP)

