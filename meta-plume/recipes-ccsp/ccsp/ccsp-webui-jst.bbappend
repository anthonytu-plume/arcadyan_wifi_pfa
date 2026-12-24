# CORE-1953: Stop CcspWebUI from spamming the serial console.
#
# CcspWebUI.sh fixes:
#   1. Replace `ps aux` with BusyBox-compatible `ps`.
#   2. Clean stale /tmp/webgui.lock before calling webgui.sh so
#      Restart=always does not get stuck when previous instance was
#      killed mid-run.
#   3. Replace the bare `echo` on the "already running" path with
#      `logger -t CcspWebUI` so it never reaches the console.
#
# CcspWebUI.service fixes:
#   1. StandardOutput=syslog+console -> syslog (drop console sink).
#   2. Restart=always -> Restart=on-failure (a clean exit when lighttpd
#      is already up must not trigger an infinite restart loop).

FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SRC_URI:append = " file://fix-ccspwebui.py"

do_install:append () {
    python3 ${WORKDIR}/fix-ccspwebui.py \
        ${D}${base_libdir}/rdk/CcspWebUI.sh \
        ${D}${systemd_unitdir}/system/CcspWebUI.service
}
