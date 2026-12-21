default: all


# libs
bcm_ethsw_hal:
	$(MAKE) -C $@ -f Bcmbuild.mk

bcm_fwupgrade_hal:
	$(MAKE) -C $@ -f Bcmbuild.mk

bcm_platform_hal:
	$(MAKE) -C $@ -f Bcmbuild.mk

json_hal_server_glue:
	$(MAKE) -C $@ -f Bcmbuild.mk


.PHONY: bcm_ethsw_hal bcm_fwupgrade_hal bcm_platform_hal
.PHONY: json_hal_server_glue


# apps


# List all apps here, they will ensure libs are built.
# Since there are no apps that depend on these libs (yet), list them so they
# will get built.
all: bcm_ethsw_hal bcm_fwupgrade_hal bcm_platform_hal \
     json_hal_server_glue


# For clean and binaryonly_prepare from the top, just call all directories
clean CONSUMER_RELEASE_BINARYONLY_PREPARE:
	$(MAKE) -C bcm_ethsw_hal -f Bcmbuild.mk $@
	$(MAKE) -C bcm_fwupgrade_hal -f Bcmbuild.mk $@
	$(MAKE) -C bcm_platform_hal -f Bcmbuild.mk $@
	$(MAKE) -C json_hal_server_glue -f Bcmbuild.mk $@
