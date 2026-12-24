FILESEXTRAPATHS:prepend := "${THISDIR}/files/rdk-wifi-halif:"
SRCREV_onewifi = "3574df11ad7da3ac5407afe5970e974be64e9c9b"


SRC_URI_onewifi += " file://CORE-1183-implement-gaps-in-ap-sta-metrics.patch"
SRC_URI_onewifi += " file://CORE-2489-halif-bsta-disallow-policy.patch"
