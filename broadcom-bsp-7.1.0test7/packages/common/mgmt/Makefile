default: all


# libs
cms_qdm_headers:
	$(MAKE) -C $@ -f Bcmbuild.mk

# cms_core depends on a lot of libs, but that dependency is in userspace/common/mgmt/autodetect
# cms_core also needs the cms_qdm_headers, but libcms_qdm cannot be built until libcms_core is built.
cms_core: cms_qdm_headers
	$(MAKE) -C $@ -f Bcmbuild.mk

mdm_db: cms_core
	$(MAKE) -C $@ -f Bcmbuild.mk

cms_qdm: cms_core
	$(MAKE) -C $@ -f Bcmbuild.mk

mdm_cli: cms_qdm
	$(MAKE) -C $@ -f Bcmbuild.mk

bcm_comp_md: mdm_cli cms_qdm
	$(MAKE) -C $@ -f Bcmbuild.mk

bcm_generic_hal: cms_qdm
	$(MAKE) -C $@ -f Bcmbuild.mk

ssk_util: cms_qdm
	$(MAKE) -C $@ -f Bcmbuild.mk

libsys_directory: cms_qdm
	$(MAKE) -C $@ -f Bcmbuild.mk

bcm_zbus_intf:
	$(MAKE) -C $@ -f Bcmbuild.mk

bcm_zbus_mdm: bcm_zbus_intf cms_qdm bcm_generic_hal
	$(MAKE) -C $@ -f Bcmbuild.mk

bcm_dbus_intf: bcm_zbus_intf
	$(MAKE) -C $@ -f Bcmbuild.mk

bcm_dbus_mdm: bcm_dbus_intf bcm_zbus_mdm
	$(MAKE) -C $@ -f Bcmbuild.mk

bcm_ubus_intf: bcm_zbus_intf
	$(MAKE) -C $@ -f Bcmbuild.mk

bcm_ubus_mdm: bcm_ubus_intf bcm_zbus_mdm
	$(MAKE) -C $@ -f Bcmbuild.mk

.PHONY: cms_qdm_headers cms_core mdm_db cms_qdm mdm_cli bcm_comp_md bcm_generic_hal
.PHONY: ssk_util libsys_directory
.PHONY: bcm_zbus_intf bcm_zbus_mdm bcm_dbus_intf bcm_dbus_mdm bcm_ubus_intf bcm_ubus_mdm


# apps
bcm_msgd:
	$(MAKE) -C $@ -f Bcmbuild.mk

# Note: sys_directory does not link with libbcm_comp_md, but still requires header files provided by bcm_comp_md
sys_directory: libsys_directory bcm_ubus_intf bcm_dbus_intf bcm_comp_md
	$(MAKE) -C $@ -f Bcmbuild.mk

sysdir_notifier: sys_directory
	$(MAKE) -C $@ -f Bcmbuild.mk

sysdircli: sys_directory
	$(MAKE) -C $@ -f Bcmbuild.mk

sysdirctl: sys_directory
	$(MAKE) -C $@ -f Bcmbuild.mk

zbusctl: bcm_dbus_intf bcm_ubus_intf
	$(MAKE) -C $@ -f Bcmbuild.mk

.PHONY: bcm_msgd sys_directory sysdir_notifier sysdircli sysdirctl zbusctl


# List all apps here, they will ensure libs are built.
# cutest, framework_cli, and cms_msg are libs, but since nothing depends on them
# right now, list them here so that they get built
all: cms_qdm mdm_db mdm_cli bcm_generic_hal ssk_util bcm_ubus_mdm bcm_dbus_mdm \
     bcm_msgd sys_directory sysdir_notifier sysdircli sysdirctl zbusctl


# For clean and binaryonly_prepare from the top, just call all directories
clean CONSUMER_RELEASE_BINARYONLY_PREPARE:
	$(MAKE) -C bcm_comp_md -f Bcmbuild.mk $@
	$(MAKE) -C bcm_generic_hal -f Bcmbuild.mk $@
	$(MAKE) -C bcm_dbus_intf -f Bcmbuild.mk $@
	$(MAKE) -C bcm_dbus_mdm -f Bcmbuild.mk $@
	$(MAKE) -C bcm_ubus_intf -f Bcmbuild.mk $@
	$(MAKE) -C bcm_ubus_mdm -f Bcmbuild.mk $@
	$(MAKE) -C bcm_zbus_intf -f Bcmbuild.mk $@
	$(MAKE) -C bcm_zbus_mdm -f Bcmbuild.mk $@
	$(MAKE) -C bcm_msgd -f Bcmbuild.mk $@
	$(MAKE) -C cms_core -f Bcmbuild.mk $@
	$(MAKE) -C cms_qdm -f Bcmbuild.mk $@
	$(MAKE) -C cms_qdm_headers -f Bcmbuild.mk $@
	$(MAKE) -C libsys_directory -f Bcmbuild.mk $@
	$(MAKE) -C mdm_cli -f Bcmbuild.mk $@
	$(MAKE) -C mdm_db -f Bcmbuild.mk $@
	$(MAKE) -C ssk_util -f Bcmbuild.mk $@
	$(MAKE) -C sys_directory -f Bcmbuild.mk $@
	$(MAKE) -C sysdir_notifier -f Bcmbuild.mk $@
	$(MAKE) -C sysdircli -f Bcmbuild.mk $@
	$(MAKE) -C sysdirctl -f Bcmbuild.mk $@
	$(MAKE) -C zbusctl -f Bcmbuild.mk $@
