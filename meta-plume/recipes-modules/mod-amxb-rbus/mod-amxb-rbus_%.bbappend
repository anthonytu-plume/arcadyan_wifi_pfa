FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# rbusConfig_Get() is a private symbol of the SoftAtHome / prpl-foundation
# fork of librbus. rdkcentral/rbus (which RDK-B uses, see
# meta-rdk/recipes-common/rbus/rbus.bb) does not export, and never has
# exported, this symbol. As shipped, every amxb data-model verb (get, set,
# add, del, describe, invoke, get_supported_dm, get_instances, has) crashes
# the consumer with:
#
#   symbol lookup error: /usr/bin/mods/amxb/mod-amxb-rbus.so:
#                        undefined symbol: rbusConfig_Get
#
# That symbol-lookup failure kills LCM Cthulhu on boot. Stub rbusConfig_Get() locally
# so amxb_rbus_set_timeout() becomes a no-op; rbus's per-handle default
# timeouts apply (see src/rbus/rbus_handle.c in rdkcentral/rbus).
SRC_URI:append = " file://0001-stub-rbusConfig_Get.patch"
