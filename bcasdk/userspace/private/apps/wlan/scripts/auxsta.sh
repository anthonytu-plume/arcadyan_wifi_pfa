#!/bin/sh
#
# auxsta.sh - stage the WLAN AUX STA firmware/binaries from the
# read-only rootfs into /data and mark them executable.
#
# $ Copyright Broadcom $
#
# Called from wifi.sh, once per boot, when invoked as "dsps init" (the
# call bcm-wlan-drivers.sh makes right after the WLAN radios come up), as:
#   /etc/init.d/auxsta.sh
#

SRC_DIR=/etc/wlan/auxsta
DST_DIR=/data/auxsta

if [ ! -d "$SRC_DIR" ]; then
	echo "auxsta.sh: source folder $SRC_DIR not found, nothing to load"
	exit 1
fi

echo "auxsta.sh: copying $SRC_DIR to /data"
rm -rf "$DST_DIR"
if ! cp -rf "$SRC_DIR" /data; then
	echo "auxsta.sh: failed to copy $SRC_DIR to /data"
	exit 1
fi
sync

echo "auxsta.sh: setting execute permissions on $DST_DIR/aux_staload.sh"
chmod +x "$DST_DIR/aux_staload.sh"
sync

if [ ! -x "$DST_DIR/aux_staload.sh" ]; then
	echo "auxsta.sh: $DST_DIR/aux_staload.sh not found or not executable"
	exit 1
fi

cd "$DST_DIR" || exit 1
echo "auxsta.sh: launching $DST_DIR/aux_staload.sh"
sh ./aux_staload.sh
exit $?
