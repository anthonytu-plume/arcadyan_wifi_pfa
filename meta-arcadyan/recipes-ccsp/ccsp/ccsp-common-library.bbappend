# Strip a leading "0x" from CONFIG_VENDOR_ID so ManufacturerOUI is 6 hex digits (TR-181 string(6)).
fix_vendor_oui() {
    f="${D}${includedir}/ccsp/ccsp_vendor.h"
    if [ -f "$f" ]; then
        sed -i -E 's/(CONFIG_VENDOR_ID ")0[xX]/\1/' "$f"
    fi
}
do_install[postfuncs] += "fix_vendor_oui"

