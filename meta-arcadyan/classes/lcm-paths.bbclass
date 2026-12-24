# lcm-paths.bbclass
#
# prpl LCM (cthulhu / rlyeh / celephais / syslog-ng-lcm) ships configuration
# that hard-codes storage below /lcm. The rootfs is a read-only squashfs, so
# /lcm cannot be a real directory, and a /lcm -> /data/lcm symlink does NOT
# work: cthulhu extracts layers with libarchive ARCHIVE_EXTRACT_SECURE_SYMLINKS
# and refuses any destination path that passes through a symlink
# ("Cannot extract through symlink").
#
# This class rewrites the hard-coded "/lcm" prefix to ${LCM_PATH_PREFIX}
# (default /data/lcm) in the installed config files of the image.
# It is written in Python on purpose: bitbake's shell parser (pysh) cannot
# parse constructs such as $(( ... )).
#
# Usage (local.conf):   IMAGE_CLASSES += "lcm-paths"

LCM_PATH_PREFIX ?= "/data/lcm"
# directories of the image rootfs scanned for config files (space separated)
LCM_PATH_FIX_DIRS ?= "${sysconfdir}/amx ${sysconfdir}/syslog-ng ${sysconfdir}/syslog-ng.d"

python lcm_fix_paths() {
    import os, re

    rootfs = d.getVar('IMAGE_ROOTFS')
    prefix = d.getVar('LCM_PATH_PREFIX')
    dirs = (d.getVar('LCM_PATH_FIX_DIRS') or '').split()
    # "/lcm" at line start or after whitespace, '=', '"' or "'"
    # ("/data/lcm", "/usr/share/lcm" etc. are not touched)
    pat = re.compile(rb"(^|[\s=\"'])/lcm", re.M)
    repl = rb"\1" + prefix.encode()

    changed = []
    for rel in dirs:
        top = rootfs + rel
        if not os.path.isdir(top):
            continue
        for base, subdirs, files in os.walk(top):
            for name in files:
                path = os.path.join(base, name)
                if os.path.islink(path) or not os.path.isfile(path):
                    continue
                with open(path, 'rb') as f:
                    data = f.read()
                if b'\0' in data:          # skip binary files
                    continue
                new, n = pat.subn(repl, data)
                if n:
                    with open(path, 'wb') as f:
                        f.write(new)
                    changed.append(path[len(rootfs):])
                    bb.note("lcm-paths: rewrote /lcm -> %s in %s (%d)" % (prefix, path[len(rootfs):], n))
    if not changed:
        bb.warn("lcm-paths: no file with a /lcm path found (LCM_PATH_FIX_DIRS=%s)" % ' '.join(dirs))
}

ROOTFS_POSTPROCESS_COMMAND:append = " lcm_fix_paths;"

# ---------------------------------------------------------------------------
# TEST ONLY: switch off rlyeh's certificate / signature verification by default,
# so a test registry with a self-signed certificate and unsigned images works
# without manual steps after every boot. Do NOT enable this for production images.
#
#   local.conf:  LCM_RLYEH_CERT_VERIFY = "0"    (default "1": file untouched)
#                LCM_RLYEH_SIG_VERIFY  = "0"    (default "1": file untouched)
#
# CertificateVerification is a read-only parameter, it can only be changed in
# /etc/amx/rlyeh/rlyeh_defaults.odl. Rlyeh.sv(Enable=false) at run time still works.
LCM_RLYEH_CERT_VERIFY ?= "1"
LCM_RLYEH_SIG_VERIFY ?= "1"
LCM_RLYEH_DEFAULTS_ODL ?= "${sysconfdir}/amx/rlyeh/rlyeh_defaults.odl"

python lcm_rlyeh_verify() {
    import re

    cert = d.getVar('LCM_RLYEH_CERT_VERIFY')
    sig = d.getVar('LCM_RLYEH_SIG_VERIFY')
    if cert != '0' and sig != '0':
        return
    path = d.getVar('IMAGE_ROOTFS') + d.getVar('LCM_RLYEH_DEFAULTS_ODL')
    try:
        with open(path) as f:
            text = f.read()
    except OSError:
        bb.warn("lcm-paths: %s not found, rlyeh verification settings not changed" % path)
        return

    def off(name, text):
        # "Name = 1" -> "Name = 0",  "Name = true" -> "Name = false"
        new, n = re.subn(r'(\b%s\s*=\s*)1\b' % name, r'\g<1>0', text)
        if n == 0:
            new, n = re.subn(r'(\b%s\s*=\s*)true\b' % name, r'\g<1>false', text)
        if n == 0:
            bb.warn("lcm-paths: could not find '%s = 1|true' in %s" % (name, path))
        else:
            bb.warn("lcm-paths: %s switched OFF in rlyeh_defaults.odl (TEST IMAGE, not for production)" % name)
        return new

    if cert == '0':
        text = off('CertificateVerification', text)
    if sig == '0':
        text = off('SignatureVerification', text)
    with open(path, 'w') as f:
        f.write(text)
}

ROOTFS_POSTPROCESS_COMMAND:append = " lcm_rlyeh_verify;"

