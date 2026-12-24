FILESEXTRAPATHS:prepend := "${THISDIR}/files/hal-wifi-generic:"

SRC_URI:append:bananapi4-rdk-broadband = " file://CORE-2520-banana-pi-radio-stats.patch file://0002-six-ghz-radio-stats.patch"
SRC_URI:append:bananapi4-rdk-broadband-ap-extender = " file://CORE-2520-banana-pi-radio-stats.patch file://0002-six-ghz-radio-stats.patch"
