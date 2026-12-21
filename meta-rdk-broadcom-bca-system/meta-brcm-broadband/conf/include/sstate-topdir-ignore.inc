# coverity.bbclass (meta-cmf and meta-rdk) embeds ${TOPDIR} in do_compile_prepend/
# do_compile_append, guarded by "if COVERITY_REQUIRED == 1". bitbake's shell codeparser
# records ${TOPDIR} as a do_compile dependency regardless of that guard (it doesn't do
# reachability analysis), and TOPDIR is always build-<machine>/, so every recipe that
# inherits coverity -- and everything that DEPENDS on breakpad-wrapper -- gets a
# different, unshareable do_compile sstate signature on every MACHINE switch, even
# though COVERITY_REQUIRED defaults to "0" and this code never runs.
#
# Excluded only from do_compile's signature (vardepsexclude), not globally via
# BB_BASEHASH_IGNORE_VARS: other tasks -- do_populate_sdk_ext, do_populate_sdk,
# toolchain-scripts -- genuinely embed the live ${TOPDIR} value into generated eSDK
# installer content (e.g. TMPDIR:forcevariable, BBPATH), so their signatures must keep
# reacting to it. A global exclude would blind those tasks too and let sstate replay an
# installer built for the wrong TOPDIR. Scoping to do_compile matches upstream's own
# handling of this exact variable, e.g.
# openembedded-core/meta/classes/qemuboot.bbclass:
#   do_write_qemuboot_conf[vardepsexclude] += "TOPDIR"
do_compile[vardepsexclude] += "TOPDIR"
