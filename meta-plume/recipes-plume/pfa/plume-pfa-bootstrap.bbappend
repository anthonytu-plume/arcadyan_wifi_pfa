# Local development override:
# When PFA_BOOTSTRAP_SRC is set (e.g. PFA_BOOTSTRAP_SRC=$HOME/src/device-pfa-bootstrap),
# build directly from that source tree.

PFA_BOOTSTRAP_SRC ?= ""

python __anonymous () {
    import os

    src = d.getVar('PFA_BOOTSTRAP_SRC') or ""
    if not src:
        origenv = d.getVar('BB_ORIGENV', False)
        if origenv is not None:
            src = origenv.getVar('PFA_BOOTSTRAP_SRC') or ""

    if not src:
        return

    bb.note("PFA bootstrap local build enabled: %s" % src)

    d.setVarFlag('do_fetch', 'noexec', '1')
    d.setVarFlag('do_unpack', 'noexec', '1')
    d.setVarFlag('do_patch', 'noexec', '1')

    d.setVar('SRC_URI', '')
    d.delVar('SRCREV')

    d.setVar('S', src)
    d.setVar('B', os.path.join(d.getVar('WORKDIR'), "build"))
}
