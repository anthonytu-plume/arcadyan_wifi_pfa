APP = amx-cli
VERSION = 0.6.0
APP_NAME = $(APP)-v$(VERSION)

check_config: $(APP_NAME).tar.gz
	@if [ ! -e $(APP)/makefile ]; then \
	    echo "Untarring original $(APP_NAME) source and configure"; \
		mkdir -p $(APP); \
		( cd $(APP); tar --strip-components=1 -xzf ../$(APP_NAME).tar.gz ); \
	fi

install: check_config
	$(MAKE) -C $(APP) VERSION=$(VERSION) install

clean:
	-[ ! -e $(APP)/makefile ] || $(MAKE) -C $(APP) clean
	rm -rf $(APP)

