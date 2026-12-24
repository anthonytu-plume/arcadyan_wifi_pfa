FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# Fix the `usp` CLI DB auto-detection. Upstream meta-rdk-broadband split
# obuspa into its own recipe, so RDK-B images now ship BOTH a standalone
# `obuspa` binary and the `UspPa` wrapper. The upstream device-pfa-profiles
# `usp` helper probes `obuspa` first and assumes it means prplOS
# (/etc/obuspa.db), so on RDK-B `usp get` failed with
# "no DB found on: /etc/obuspa.db" while the agent actually runs off
# /nvram/usp-pa.db. Ship a corrected `usp` that prefers UspPa (RDK-B).
SRC_URI:append = " file://usp"

# Absolute path to the override kept for the PFA_PROFILES_SRC local-build
# path below, which clears SRC_URI so file://usp is never fetched into
# ${WORKDIR}. := expands ${THISDIR} at parse time into a usable path.
USP_OVERRIDE_SCRIPT := "${THISDIR}/files/usp"

do_install:append() {
    install -d ${D}${bindir}
    if [ -f "${WORKDIR}/usp" ]; then
        install -m 0755 ${WORKDIR}/usp ${D}${bindir}/usp
    else
        # PFA_PROFILES_SRC local build cleared SRC_URI; use the layer copy.
        install -m 0755 ${USP_OVERRIDE_SCRIPT} ${D}${bindir}/usp
    fi
}

# Local development override:
# When PFA_PROFILES_SRC is set (e.g. PFA_PROFILES_SRC=$HOME/src/device-pfa-profiles),
# build directly from that source tree.

PFA_PROFILES_SRC ?= ""

python __anonymous () {
    import os

    src = d.getVar('PFA_PROFILES_SRC') or ""
    if not src:
        origenv = d.getVar('BB_ORIGENV', False)
        if origenv is not None:
            src = origenv.getVar('PFA_PROFILES_SRC') or ""

    if not src:
        return

    bb.note("PFA profiles local build enabled: %s" % src)

    d.setVarFlag('do_fetch', 'noexec', '1')
    d.setVarFlag('do_unpack', 'noexec', '1')
    d.setVarFlag('do_patch', 'noexec', '1')

    d.setVar('SRC_URI', '')
    d.delVar('SRCREV')

    d.setVar('S', src)
    d.setVar('B', os.path.join(d.getVar('WORKDIR'), "build"))
}
