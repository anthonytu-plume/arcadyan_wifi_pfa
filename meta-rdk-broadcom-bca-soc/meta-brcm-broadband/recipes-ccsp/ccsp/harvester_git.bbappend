# Consumer SDK: libHarvesterSsp.so.0.0.0 links against libhal_wifi.so (from
# hal-wifi-broadcom), which itself has unresolved references to proprietary WiFi
# libs absent from the consumer sysroot.  libhal_wifi.so is installed by
# hal-wifi-broadcom from a .shipped binary; the dependency is satisfied at runtime
# on any WiFi-enabled device.  Skip file-rdeps QA for consumer builds.
INSANE_SKIP:${PN} += "${@'file-rdeps' if d.getVar('BCASDK_CONSUMER') else ''}"
