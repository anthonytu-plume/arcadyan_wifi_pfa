default: all


# libs
mdm2_dsl:
	$(MAKE) -C $@ -f Bcmbuild.mk

mdm_cbk_dsl:
	$(MAKE) -C $@ -f Bcmbuild.mk

bcm_generic_dsl_hal: mdm_cbk_dsl
	$(MAKE) -C $@ -f Bcmbuild.mk

# apps
dsl_md: mdm2_dsl mdm_cbk_dsl bcm_generic_dsl_hal
	$(MAKE) -C $@ -f Bcmbuild.mk

dsl_mdmcli: mdm2_dsl mdm_cbk_dsl
	$(MAKE) -C $@ -f Bcmbuild.mk

dsl_ssk: mdm2_dsl mdm_cbk_dsl
	$(MAKE) -C $@ -f Bcmbuild.mk

cutest_generic_dsl_hal: dsl_ssk bcm_generic_dsl_hal
	$(MAKE) -C $@ -f Bcmbuild.mk


# List all apps here, they will ensure libs are built.
all: dsl_md dsl_mdmcli dsl_ssk cutest_generic_dsl_hal


clean:
	$(MAKE) -C mdm2_dsl -f Bcmbuild.mk $@
	$(MAKE) -C mdm_cbk_dsl -f Bcmbuild.mk $@
	$(MAKE) -C bcm_generic_dsl_hal -f Bcmbuild.mk $@
	$(MAKE) -C dsl_md -f Bcmbuild.mk $@
	$(MAKE) -C dsl_mdmcli -f Bcmbuild.mk $@
	$(MAKE) -C dsl_ssk -f Bcmbuild.mk $@
	$(MAKE) -C cutest_generic_dsl_hal -f Bcmbuild.mk $@

CONSUMER_RELEASE_BINARYONLY_PREPARE:
	$(MAKE) -C mdm2_dsl -f Bcmbuild.mk $@
	$(MAKE) -C mdm_cbk_dsl -f Bcmbuild.mk $@
	$(MAKE) -C bcm_generic_dsl_hal -f Bcmbuild.mk $@
	$(MAKE) -C dsl_md -f Bcmbuild.mk $@
	$(MAKE) -C dsl_mdmcli -f Bcmbuild.mk $@
	$(MAKE) -C dsl_ssk -f Bcmbuild.mk $@
	$(MAKE) -C cutest_generic_dsl_hal -f Bcmbuild.mk $@


.PHONY: mdm2_dsl mdm_cbk_dsl bcm_generic_dsl_hal
.PHONY: dsl_md dsl_mdmcli dsl_ssk cutest_generic_dsl_hal
