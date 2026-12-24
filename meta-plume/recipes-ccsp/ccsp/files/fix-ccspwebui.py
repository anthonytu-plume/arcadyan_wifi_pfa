#!/usr/bin/env python3
# CORE-1953: Patch CcspWebUI.sh and CcspWebUI.service to stop console spam
# and the associated systemd restart loop.
#
# CcspWebUI.sh fixes:
#   1. Use BusyBox-compatible `ps` instead of `ps aux`.
#   2. Clear the stale /tmp/webgui.lock before each webgui.sh invocation
#      so the daemon doesn't get stuck in a restart loop.
#   3. Replace the bare `echo "Lighttpd process was already running"` with
#      a `logger -t CcspWebUI ...` call so the message lands in syslog
#      only, never on the console.
#
# CcspWebUI.service fixes:
#   1. Drop `+console` from StandardOutput so service output goes to
#      syslog only.
#   2. Change `Restart=always` to `Restart=on-failure` so that a clean
#      exit (which happens when lighttpd is already running) does not
#      trigger a tight systemd restart loop replaying messages to the
#      console / syslog every few seconds.
#
# Idempotent: for each (old, new) substitution we accept three states:
#   - `new` already present AND `old` absent: the file is already in the
#     desired state; skip.
#   - `old` present (regardless of whether `new` also appears): substitute,
#     so a half-patched file caused by an earlier failure converges.
#   - neither present: hard-fail the task — the upstream file has drifted
#     in a way our patch no longer recognizes, and silently shipping the
#     unmodified file would re-introduce the bug.
#
# Validates argv and exits non-zero on misuse / I/O errors so the bitbake
# task fails loudly instead of installing a half-patched file.
import sys

# (path-suffix-match, [(old, new), ...]) — the path-suffix-match decides
# which substitution set applies, so a single invocation can patch both
# the script and the unit file (or just one of them).
RULES = {
    'CcspWebUI.sh': [
        ('ps aux | grep lighttpd',
         'ps | grep lighttpd'),
        ('        /bin/sh /etc/webgui.sh',
         '        rm -f /tmp/webgui.lock\n        /bin/sh /etc/webgui.sh'),
        ('        echo "Lighttpd process was already running"',
         '        logger -t CcspWebUI "Lighttpd process was already running"'),
    ],
    # NOTE: service-file rules include the trailing newline on purpose:
    # the new pattern (e.g. "StandardOutput=syslog") would otherwise match
    # as a substring of the old pattern ("StandardOutput=syslog+console"),
    # making the idempotency check spuriously skip the substitution.
    'CcspWebUI.service': [
        ('StandardOutput=syslog+console\n',
         'StandardOutput=syslog\n'),
        ('Restart=always\n',
         'Restart=on-failure\n'),
    ],
}


def patch_file(path):
    subs = None
    for suffix, rules in RULES.items():
        if path.endswith(suffix):
            subs = rules
            break
    if subs is None:
        sys.stderr.write(
            "fix-ccspwebui.py: no rules for %s (expected one of: %s)\n"
            % (path, ", ".join(RULES.keys())))
        sys.exit(2)

    with open(path) as f:
        src = f.read()

    missing = []
    for old, new in subs:
        if new in src and old not in src:
            # Already in the desired state.
            continue
        if old in src:
            src = src.replace(old, new)
            continue
        missing.append((old, new))

    if missing:
        sys.stderr.write(
            "fix-ccspwebui.py: neither old nor new pattern found in %s:\n"
            % path)
        for old, new in missing:
            sys.stderr.write("  - old: %r\n" % old)
            sys.stderr.write("    new: %r\n" % new)
        sys.exit(1)

    with open(path, 'w') as f:
        f.write(src)
    print("Fixed: " + path)


if len(sys.argv) < 2:
    sys.stderr.write(
        "usage: fix-ccspwebui.py <path-to-CcspWebUI.sh|.service> [...]\n")
    sys.exit(2)

for p in sys.argv[1:]:
    patch_file(p)
