# Settings that make the RDK tree work with a stock kirkstone bitbake.
# Pulled in from build-*/conf/local.conf with:  require conf/arcadyan.inc

# RDK files use the bare 'kirkstone' override (VAR:kirkstone). Only the long
# CMF_GIT_BRANCH name is in OVERRIDES by default.
OVERRIDES .= ":kirkstone"
DISTRO_FEATURES:append = " kirkstone"

# Containers have no gpg; a global commit.gpgsign=true breaks do_patch (git commit).
export GIT_CONFIG_COUNT = "1"
export GIT_CONFIG_KEY_0 = "commit.gpgsign"
export GIT_CONFIG_VALUE_0 = "false"
ASSUME_PROVIDED:remove = "tar-native"
EXTRANATIVEPATH += "tar-native"
PACKAGE_DEPENDS += "tar-native"
