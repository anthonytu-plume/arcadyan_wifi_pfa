# Neo BDK QoS Shaper Test
　

---

## Test Environment
- **Module**: tr181-qos-brcm (full version)  
- **Interface**: eth4 (direct interface name or resolved fullpath)
- **Object**: QoS.Shaper (TR-181 standard port shaper)

## Prerequisites
```bash
# Check module running
ps | grep tr181-qos-brcm

# Verify UBUS objects
ubus list | grep -i qos

# Start Debug Log
killall -9 tail; tail -f /tmp/tr181-qos-brcm.log &
```

## Test Steps

### 1. Create Shaper
```bash
ubus-cli "QoS.Shaper.+{
    Enable=false,
    Interface=\"eth4\",
    ShapingRate=-1,
    ShapingBurstSize=0,
    Alias=\"eth4-shaper\"
}"
```

### 2. Verify Creation
```bash
ubus-cli QoS.Shaper.eth4-shaper.?
```
**Expected Output:**
```json
{
        "QoS.Shaper.eth4-shaper.": {
                "Interface": "eth4",
                "Status": "Disabled",
                "ShapingRate": -1,
                "ShapingBurstSize": 0,
                "Enable": false,
                "Alias": "eth4-shaper"
        }
}
```

### 3. Enable Shaper (Disable Shaping rate, limit = -1)
```bash
ubus-cli QoS.Shaper.eth4-shaper.Enable=true
```

### 4. Verify Hardware Config
```bash
tmctl getportshaper --devtype 0 --if eth4
```
**Expected Output:**
- `shaper`: `(0, 0, 0)` (Since ShapingRate is -1, shaper is disabled in hardware)

### 5. Modify ShapingRate and Burst Size
Limit `ShapingRate` to `10000` kbps (10 Mbps) and `ShapingBurstSize` to `3000` bytes:
```bash
ubus-cli "QoS.Shaper.eth4-shaper.{ShapingRate=10000, ShapingBurstSize=3000}"
```

### 6. Verify Config (Datamodel & Hardware)
1. **Query via UBUS**:
```bash
ubus-cli QoS.Shaper.eth4-shaper.?
```
**Expected Output:**
```json
{
        "QoS.Shaper.eth4-shaper.": {
                "Interface": "eth4",
                "Status": "Enabled",
                "ShapingRate": 10000,
                "ShapingBurstSize": 3000,
                "Enable": true,
                "Alias": "eth4-shaper"
        }
}
```

2. **Query via tmctl**:
```bash
tmctl getportshaper --devtype 0 --if eth4
```
**Expected Output:**
- `shaper`: `(10000, 0, 0)` — the rate is passed through without quantization; note `ShapingBurstSize=3000`
  is correctly passed to `tmctl_setPortShaper` (confirmed via `/tmp/tr181-qos-brcm.log`: `Port shaper
  CONFIG: eth4 rate=10000 kbps burst=3000 bytes`), but `tmctl getportshaper` always reads back burst as `0`
  on this platform — a HW/tmctl readback limitation specific to port-level (vs per-queue) shaping, not a
  configuration defect.

### 7. Reset ShapingRate to -1
Disable rate limiting by setting `ShapingRate` back to `-1`:
```bash
ubus-cli QoS.Shaper.eth4-shaper.ShapingRate=-1
```
Verify hardware shaper is reset to zero:
```bash
tmctl getportshaper --devtype 0 --if eth4
# Expected: shaper=(0, 0, 0)
```

Now restore the `ShapingRate` to `10000` to prepare for the reboot persistence test:
```bash
ubus-cli QoS.Shaper.eth4-shaper.ShapingRate=10000
```

### 8. Reboot Device
```bash
reboot
```

### 9. Verify Config After Reboot
```bash
ubus-cli QoS.Shaper.eth4-shaper.?
# Expected: "ShapingRate" is 10000, "ShapingBurstSize" is 3000, "Enable" is true

tmctl getportshaper --devtype 0 --if eth4
# Expected: shaper=(10000, 0, 0) (see the readback note in Step 6)
```

### 10. Delete Shaper
Clean up the Shaper instance and verify hardware is restored:
```bash
ubus-cli QoS.Shaper.eth4-shaper.-
```
Verify hardware shaper is restored to `(0, 0, 0)`:
```bash
tmctl getportshaper --devtype 0 --if eth4
# Expected: shaper=(0, 0, 0)
```
