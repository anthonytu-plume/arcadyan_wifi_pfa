#!/bin/sh

# Run on an EasyMesh gateway before, during, or after a WPS onboarding window:
#   validate-dedicated-wps-onboarding-vaps.sh pre
#   validate-dedicated-wps-onboarding-vaps.sh active
#   validate-dedicated-wps-onboarding-vaps.sh expired

set -u

phase="${1:-pre}"
pass=0
fail=0

ok() { echo "PASS: $*"; pass=$((pass + 1)); }
bad() { echo "FAIL: $*"; fail=$((fail + 1)); }

dmget() {
    dmcli eRT getv "$1" 2>/dev/null | awk '
        /value:/ {
            line = $0
            sub(/^.*value:[[:space:]]*/, "", line)
            sub(/[[:space:]].*$/, "", line)
            print line
            exit
        }
    '
}

expect_bool() {
    path="$1"
    expected="$2"
    value=$(dmget "$path")
    case "$value:$expected" in
        true:true|1:true|false:false|0:false) ok "$path=$value" ;;
        *) bad "$path expected $expected, got '${value:-missing}'" ;;
    esac
}

case "$phase" in
    pre|expired) expected=false ;;
    active) expected=true ;;
    *) echo "Usage: $0 pre|active|expired"; exit 2 ;;
esac

for instance in 5 6; do
    expect_bool "Device.WiFi.AccessPoint.${instance}.Enable" "$expected"
    expect_bool "Device.WiFi.SSID.${instance}.Enable" "$expected"
    expect_bool "Device.WiFi.AccessPoint.${instance}.WPS.Enable" "$expected"

    security=$(dmget "Device.WiFi.AccessPoint.${instance}.Security.ModeEnabled")
    case "$security" in
        *WPA2-Personal*) ok "AP.${instance} uses WPA2-Personal" ;;
        *) bad "AP.${instance} security is '${security:-missing}'" ;;
    esac
done

for instance_ssid in "5:onboarding_2G" "6:onboarding_5G"; do
    instance=${instance_ssid%%:*}
    expected_ssid=${instance_ssid#*:}
    actual_ssid=$(dmget "Device.WiFi.SSID.${instance}.SSID")
    [ "$actual_ssid" = "$expected_ssid" ] &&
        ok "SSID.${instance} is $expected_ssid" ||
        bad "SSID.${instance} expected $expected_ssid, got '${actual_ssid:-missing}'"
done

for interface in wifi0.4 wifi1.4; do
    if iw dev "$interface" info >/dev/null 2>&1; then
        ok "$interface exists"
    else
        bad "$interface is missing"
        continue
    fi

    state=$(ip -br link show "$interface" 2>/dev/null | awk '{ print $2 }')
    if [ "$phase" = active ]; then
        [ "$state" = UP ] && ok "$interface is UP" || bad "$interface is $state"
    else
        [ "$state" = DOWN ] && ok "$interface is DOWN" || bad "$interface is $state"
    fi
done

private2=$(dmget "Device.WiFi.AccessPoint.1.Security.ModeEnabled")
private5=$(dmget "Device.WiFi.AccessPoint.2.Security.ModeEnabled")
echo "Private VAP security: AP.1=$private2 AP.2=$private5"
for instance in 1 2 17; do
    private_ssid=$(dmget "Device.WiFi.SSID.${instance}.SSID")
    [ "$private_ssid" = "private_ssid" ] &&
        ok "private SSID.${instance} unchanged" ||
        bad "private SSID.${instance} changed to '${private_ssid:-missing}'"
done

if [ "$phase" = active ]; then
    echo "Capture Beacon/Probe Response frames and verify WPS IE + PushButton on wifi0.4/wifi1.4."
fi

echo "RESULT: pass=$pass fail=$fail phase=$phase"
[ "$fail" -eq 0 ]
