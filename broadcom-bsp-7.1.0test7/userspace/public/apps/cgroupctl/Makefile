
all install:
	mkdir -p $(BCM_FSINSTALL_DIR)/cgroups/cputree
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/init.d
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/rc3.d
	install -p -m 555 -t $(BCM_FSINSTALL_DIR)/etc/init.d scripts/cgroups.sh
	(cd $(BCM_FSINSTALL_DIR)/etc/rc3.d; rm -f S27cgroups; ln -s ../init.d/cgroups.sh S27cgroups)
	@if [ -e scripts/cgroups.conf.custom ]; then \
	  echo Using custom cgroups.conf; \
	  install scripts/cgroups.conf.custom $(BCM_FSINSTALL_DIR)/etc/cgroups.conf; \
	else \
	  install scripts/cgroups.conf $(BCM_FSINSTALL_DIR)/etc/cgroups.conf; \
	fi

clean:
	rm -f $(BCM_FSINSTALL_DIR)/etc/init.d/cgroups.sh
	rm -f $(BCM_FSINSTALL_DIR)/etc/rc3.d/S27cgroups

