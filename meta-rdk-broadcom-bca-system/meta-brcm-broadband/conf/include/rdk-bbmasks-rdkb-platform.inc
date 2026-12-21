BBMASK .= "|meta-rdk/recipes-support/base64"

BBMASK .= "|meta-rdk/recipes-common/rdkversion/"
BBMASK .= "|meta-cmf/recipes-common/rdkversion/"

BBMASK .= "|meta-rdk-broadband/recipes-ccsp/ccsp/ccsp-moca.bb"


BBMASK .= "|meta-rdk/recipes-common/rtremote/"
BBMASK .= "|meta-cmf/recipes-connectivity/bluetooth/bluetooth-mgr_git.bbappend"
BBMASK .= "|meta-cmf/recipes-extended/asbluetoothrcu/asbluetoothrcu.bbappend"
BBMASK .= "|meta-cmf/recipes-extended/smartmon/"
BBMASK .= "|meta-cmf/recipes-support/omi/"
BBMASK .= "|meta-cmf/recipes-support/libdacjwt/"
BBMASK .= "|meta-cmf/recipes-support/libkwk-rdk/"
BBMASK .= "|meta-cmf/recipes-support/libmntfsimg/"

BBMASK += "meta-rdk-broadband/recipes-rdkb/tdkb/tdk-b\.bb"
