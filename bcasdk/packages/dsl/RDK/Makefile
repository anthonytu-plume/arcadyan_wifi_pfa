default: all


json_hal_server_dsl:
	$(MAKE) -C $@ -f Bcmbuild.mk

cutest_json_hal_client_dsl: json_hal_server_dsl
	$(MAKE) -C $@ -f Bcmbuild.mk


# List all apps here, they will ensure libs are built.
all: json_hal_server_dsl cutest_json_hal_client_dsl


clean:
	$(MAKE) -C json_hal_server_dsl -f Bcmbuild.mk $@
	$(MAKE) -C cutest_json_hal_client_dsl -f Bcmbuild.mk $@


CONSUMER_RELEASE_BINARYONLY_PREPARE:
	$(MAKE) -C json_hal_server_dsl -f Bcmbuild.mk $@
	$(MAKE) -C cutest_json_hal_client_dsl -f Bcmbuild.mk $@


.PHONY: json_hal_server_dsl cutest_json_hal_client_dsl
