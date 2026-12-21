default: all


# libs
# fdt depends on yaml, but that dependency is in userspace/common/base/autodetect
fdt:
	$(MAKE) -C $@ -f Bcmbuild.mk

sys_util:
	$(MAKE) -C $@ -f Bcmbuild.mk

gen_util:
	$(MAKE) -C $@ -f Bcmbuild.mk

bcm_util: sys_util gen_util
	$(MAKE) -C $@ -f Bcmbuild.mk

ethswctl: gen_util
	$(MAKE) -C $@ -f Bcmbuild.mk

libbcm_boardctl: libbcm_flashutil_headers_install bcm_util
	$(MAKE) -C $@ -f Bcmbuild.mk

libbcm_flashutil_headers_install:
	$(MAKE) -C  libbcm_flashutil -f Bcmbuild.mk headers_install

libbcm_flashutil: libbcm_boardctl fdt
	$(MAKE) -C $@ -f Bcmbuild.mk

cms_util: bcm_util libbcm_boardctl libbcm_flashutil
	$(MAKE) -C $@ -f Bcmbuild.mk

cms_msg: cms_util
	$(MAKE) -C $@ -f Bcmbuild.mk

framework_cli: bcm_util
	$(MAKE) -C $@ -f Bcmbuild.mk

nanoxml: cms_util
	$(MAKE) -C $@ -f Bcmbuild.mk

cutest:
	$(MAKE) -C $@ -f Bcmbuild.mk

.PHONY: libbcm_boardctl libbcm_flashutil bcm_util cms_msg cms_util cutest
.PHONY: fdt framework_cli nanoxml gen_util sys_util ethswctl


# apps
bcm_boot_launcher: bcm_util
	$(MAKE) -C $@ -f Bcmbuild.mk

bcm_flashutil: libbcm_flashutil
	$(MAKE) -C $@ -f Bcmbuild.mk

scratchpadctl: bcm_util bcm_flashutil
	$(MAKE) -C $@ -f Bcmbuild.mk

send_cms_msg: cms_msg cms_util
	$(MAKE) -C $@ -f Bcmbuild.mk
	
cutest_gen_util: cutest gen_util bcm_util
	$(MAKE) -C $@ -f Bcmbuild.mk

cutest_cms_util: cutest cms_util
	$(MAKE) -C $@ -f Bcmbuild.mk

.PHONY: bcm_bootlauncher bcm_flashutil scratchpadctl send_cms_msg
.PHONY: cutest_gen_util cutest_cms_util


# List all apps here, they will ensure libs are built.
# framework_cli and cms_msg are libs, but since nothing depends on them
# here, list them so they get built.
all: bcm_boot_launcher bcm_flashutil scratchpadctl send_cms_msg \
     framework_cli cms_msg nanoxml cutest_gen_util cutest_cms_util ethswctl


# For clean and binaryonly_prepare from the top, just call all directories
clean CONSUMER_RELEASE_BINARYONLY_PREPARE:
	$(MAKE) -C bcm_boot_launcher -f Bcmbuild.mk $@
	$(MAKE) -C bcm_flashutil -f Bcmbuild.mk $@
	$(MAKE) -C bcm_util -f Bcmbuild.mk $@
	$(MAKE) -C cms_msg -f Bcmbuild.mk $@
	$(MAKE) -C cms_util -f Bcmbuild.mk $@
	$(MAKE) -C cutest -f Bcmbuild.mk $@
	$(MAKE) -C cutest_gen_util -f Bcmbuild.mk $@
	$(MAKE) -C cutest_cms_util -f Bcmbuild.mk $@
	$(MAKE) -C ethswctl -f Bcmbuild.mk $@
	$(MAKE) -C fdt -f Bcmbuild.mk $@
	$(MAKE) -C framework_cli -f Bcmbuild.mk $@
	$(MAKE) -C gen_util -f Bcmbuild.mk $@
	$(MAKE) -C libbcm_boardctl -f Bcmbuild.mk $@
	$(MAKE) -C libbcm_flashutil -f Bcmbuild.mk $@
	$(MAKE) -C nanoxml -f Bcmbuild.mk $@
	$(MAKE) -C scratchpadctl -f Bcmbuild.mk $@
	$(MAKE) -C send_cms_msg -f Bcmbuild.mk $@
	$(MAKE) -C sys_util -f Bcmbuild.mk $@

