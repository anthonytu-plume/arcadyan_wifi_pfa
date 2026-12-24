#!/usr/bin/env python3
# CORE-1953: Silence stray debug fprintf(stderr, ...) calls in Utopia's
# firewall.c that spam every iptables-rebuild cycle straight to the
# serial console.
#
# The upstream code already has a proper debug macro:
#
#     #ifdef FW_DEBUG
#     #define FIREWALL_DEBUG(x) firewall_log(x);
#     #else
#     #define FIREWALL_DEBUG(x)
#     #endif
#
# but a couple of `fprintf(stderr, ...)` lines slipped in and bypass it.
# We rewrite them to use FIREWALL_DEBUG so they:
#   - disappear from stderr (and therefore from the serial console),
#   - get routed to firewall_log when FW_DEBUG is enabled at build time,
#   - match the existing convention in this file.
#
# Idempotent: for each substitution we accept three states:
#   - `new` already present: nothing to do.
#   - `old` present: substitute.
#   - neither: hard-fail so the task fails loudly instead of silently
#     installing a still-noisy firewall binary.
import sys

if len(sys.argv) != 2:
    sys.stderr.write("usage: fix-firewall-debug.py <path-to-firewall.c>\n")
    sys.exit(2)

path = sys.argv[1]
with open(path) as f:
    src = f.read()

# Each substitution is independent and idempotent: applied only if `old`
# is present, skipped if `new` is already present, hard-fail otherwise.
SUBS = [
    # 1) Silence the bare fprintf(stderr, ...) debug spam.
    #    Both occurrences (RDKB_EXTENDER_ENABLED and the #else branch)
    #    are identical — a single literal substitution handles both.
    (
        'fprintf(stderr, "-- prepare_enabled_ipv4_firewall '
        'isWanServiceReady=%d\\n", isWanServiceReady);',
        'FIREWALL_DEBUG("-- prepare_enabled_ipv4_firewall '
        'isWanServiceReady=%d\\n" COMMA isWanServiceReady);',
    ),
    # 2) Guard the BananaPi-R4 mac_filter.sh invocation. The script is
    #    only produced by macfilter_init() in the wifi HAL, which is
    #    currently disabled, so every firewall rebuild prints:
    #        /bin/sh: /tmp/mac_filter.sh: No such file or directory
    #    Use an access(X_OK) check to skip the exec when the file is
    #    absent — preserves behaviour when macfilter_init() is
    #    re-enabled in the future, while staying quiet today.
    (
        '#ifdef _PLATFORM_BANANAPI_R4_\n'
        '       /* Apply Mac Filtering rules */\n'
        '       v_secure_system("/bin/sh -c /tmp/mac_filter.sh");\n'
        '   #endif',
        '#ifdef _PLATFORM_BANANAPI_R4_\n'
        '       /* Apply Mac Filtering rules (only if HAL produced the\n'
        '          script; macfilter_init() is currently disabled) */\n'
        '       if (access("/tmp/mac_filter.sh", X_OK) == 0)\n'
        '           v_secure_system("/bin/sh -c /tmp/mac_filter.sh");\n'
        '   #endif',
    ),
]

missing = []
for old, new in SUBS:
    if new in src and old not in src:
        continue  # already applied
    if old in src:
        src = src.replace(old, new)
        continue
    missing.append((old, new))

if missing:
    sys.stderr.write(
        "fix-firewall-debug.py: neither old nor new pattern found in %s:\n"
        % path)
    for old, new in missing:
        sys.stderr.write("  - old: %r\n" % old)
        sys.stderr.write("    new: %r\n" % new)
    sys.exit(1)
with open(path, 'w') as f:
    f.write(src)
print("Fixed: " + path)
