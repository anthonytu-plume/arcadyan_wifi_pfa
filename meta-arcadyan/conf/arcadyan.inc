# Settings that make the RDK tree build with a stock kirkstone bitbake.
# Pulled in from build-*/conf/local.conf with:  require conf/arcadyan.inc
# (a layer's conf/ dir is on BBPATH, so no path is needed)

# RDK files use the bare 'kirkstone' override (VAR:kirkstone). Only the long
# CMF_GIT_BRANCH name is in OVERRIDES by default.
OVERRIDES .= ":kirkstone"
DISTRO_FEATURES:append = " kirkstone"

# Host tar problem: Ubuntu 22.04 tar >= 1.34+dfsg-1ubuntu0.1.22.04.4 backports openat2, which the
# old pseudo in this tree does not wrap -> do_package fails with
#   "got *at() syscall for unknown directory" / "tar: ...: Cannot open: Bad address".
# Build Yocto's own tar (no openat2 patch) and use it for packaging.
ASSUME_PROVIDED:remove = "tar-native"
EXTRANATIVEPATH += "tar-native"
PACKAGE_DEPENDS += "tar-native"

# Containers have no gpg; a global commit.gpgsign=true in ~/.gitconfig breaks do_patch (git commit).
export GIT_CONFIG_COUNT = "1"
export GIT_CONFIG_KEY_0 = "commit.gpgsign"
export GIT_CONFIG_VALUE_0 = "false"
