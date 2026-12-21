# Neo BDK QoS Policer Test
　

---

## Test Environment
- **Module**: `tr181-qos-brcm` (full version)
- **Test Target**: `QoS.Policer` UBUS implementation & `tmctl` integration
- **Reference Check**: `QoS.Classification` connection

---

## Prerequisites
```bash
# Check if the module is running
ps | grep tr181-qos-brcm

# Verify UBUS objects for Policer & Classification
ubus list | grep -E "QoS.Policer|QoS.Classification"

# Start Debug Log to trace tmctl / amxd callbacks
killall -9 tail; tail -f /tmp/tr181-qos-brcm.log &
```

---

## Test Steps

### 1. Create Policer (Disabled)
Create an initial Policer instance in the `Disabled` state, with metering mode set to `SimpleTokenBucket`.
```bash
ubus-cli "QoS.Policer.+{
    Enable=false,
    CommittedRate=5000,
    CommittedBurstSize=10000,
    MeterType=\"SimpleTokenBucket\",
    Alias=\"test-policer-1\"
}"
```
Note: `CommittedBurstSize` must be greater than 1518B (the hardware minimum burst size); a value such as
`1500` fails at the RDD/BDMF layer (`policer_rdd_update: Committed burst size must be larger than 1518B`)
and leaves `Status="Error"`, even though the ODL `+` call itself reports success.

### 2. Verify Initial State
Retrieve and verify the parameters of Policer `test-policer-1`.
```bash
ubus-cli QoS.Policer.test-policer-1.?
```
**Expected Output:**
```json
{
        "QoS.Policer.test-policer-1.": {
                "MeterType": "SimpleTokenBucket",
                "CommittedBurstSize": 10000,
                "Status": "Disabled",
                "ExcessBurstSize": 0,
                "PeakRate": 0,
                "CommittedRate": 5000,
                "NonConformingAction": "Drop",
                "ConformingAction": "Null",
                "PeakBurstSize": 0,
                "Enable": false,
                "PartialConformingAction": "Drop",
                "Alias": "test-policer-1"
        }
}
```

### 3. Enable Policer & Verify Hardware Mapping
Enable Policer `test-policer-1` to trigger `tmctl_createPolicer`.
```bash
ubus-cli QoS.Policer.test-policer-1.Enable=true
```
1. Verify that the Status changes to `Enabled`:
```bash
ubus-cli QoS.Policer.test-policer-1.?
```
**Expected Output:**
```json
{
        "QoS.Policer.test-policer-1.": {
                "Status": "Enabled",
                "Enable": true,
                ...
        }
}
```

2. Inspect `/tmp/tr181-qos-brcm.log` to confirm the policer was created (actual log message: `[qos-policer] Policer <N> created (rate=<CommittedRate>)`, not a literal `tmctl_createPolicer` string).

### 4. Modify Parameters (Switch to Three Color mode)
Change the `MeterType` to `SingleRateThreeColor` and modify rates and burst configurations:
```bash
ubus-cli "QoS.Policer.test-policer-1.{MeterType=\"SingleRateThreeColor\", CommittedRate=8000, CommittedBurstSize=15000, ExcessBurstSize=20000}"
```
1. Verify that the datamodel has been updated:
```bash
ubus-cli QoS.Policer.test-policer-1.?
```
**Expected Output:**
```json
{
        "QoS.Policer.test-policer-1.": {
                "MeterType": "SingleRateThreeColor",
                "CommittedRate": 8000,
                "CommittedBurstSize": 15000,
                "ExcessBurstSize": 20000,
                "Status": "Enabled",
                "Enable": true,
                ...
        }
}
```

2. Inspect `/tmp/tr181-qos-brcm.log` to verify the policer was modified (actual log message: `[qos-policer] Policer <N> modified (rate=<CommittedRate>)`, not a literal `tmctl_modifyPolicer` string).

---

## Policer Deletion with Cascade Delete Test

This section tests the cascade delete behaviour: when a Policer is deleted, any Classification instance that references it is automatically deleted as well.

### 5. Create Classification and Link to Policer
1. Create a Classification instance with `Policer` referencing Policer instance `"Device.QoS.Policer.test-policer-1"`:
```bash
ubus-cli "QoS.Classification.+{
    Enable=true,
    Interface=\"eth4\",
    Policer=\"Device.QoS.Policer.test-policer-1\",
    Alias=\"class-link-policer\"
}"
```

2. Verify that the Classification is successfully created and references Policer `test-policer-1`:
```bash
ubus-cli QoS.Classification.class-link-policer.?
```
**Expected Output:**
```json
{
        "QoS.Classification.class-link-policer.": {
                "Interface": "eth4",
                "Policer": "Device.QoS.Policer.test-policer-1",
                "Enable": true,
                "Alias": "class-link-policer"
                ...
        }
}
```

### 6. Delete Policer (Cascade Delete)
Delete Policer `test-policer-1` directly while Classification `class-link-policer` still references it:
```bash
ubus-cli QoS.Policer.test-policer-1.-
```
**Expected Output:**
```text
# Command executes successfully with no error (retval contains "QoS.Policer.test-policer-1.")
```

Check `/tmp/tr181-qos-brcm.log` to confirm cascade deletion was triggered:
```text
qos-policer | Cascade-deleting classification <N> (policer_path=Device.QoS.Policer.test-policer-1) referencing removed policer index=<N>
qos-policer | Successfully cascade deleted classifications referencing policer <N>
```

### 7. Verify Cascade Deletion
1. Verify that Policer `test-policer-1` no longer exists:
```bash
ubus-cli QoS.Policer.test-policer-1.?
```
**Expected Output:**
```text
ERROR: get QoS.Policer.test-policer-1. failed (2 - object not found)
```

2. Verify that Classification `class-link-policer` was automatically deleted:
```bash
ubus-cli QoS.Classification.class-link-policer.?
```
**Expected Output:**
```text
ERROR: get QoS.Classification.class-link-policer. failed (2 - object not found)
```

3. Confirm from `/tmp/tr181-qos-brcm.log` that the deletion path ran (actual log shows the cascade-delete confirmation message plus the `nft`/`fcctl` cleanup commands; there is no literal `tmctl_deletePolicer` log string in this build).

---

## Reboot Persistence Test

This section tests if the Policer configuration persists across reboots (saved by the ODL `dm-save` mechanism to `/data/config/tr181-qos-brcm/odl/`) and is successfully reapplied to the hardware.

### 8. Set Up a Persistent Policer
Create and enable Policer `persistent-policer`, then reboot the device:
```bash
ubus-cli "QoS.Policer.+{
    Enable=true,
    CommittedRate=12000,
    CommittedBurstSize=25000,
    MeterType=\"SimpleTokenBucket\",
    Alias=\"persistent-policer\"
}"
```

Verify that its status is `Enabled`:
```bash
ubus-cli QoS.Policer.persistent-policer.?
# Expected: "Status" is "Enabled", "CommittedRate" is 12000
```

### 9. Reboot Device
```bash
reboot
```

### 10. Verify Policer Configuration Post-Reboot
Once the device is online again:
1. Query Policer `persistent-policer`:
```bash
ubus-cli QoS.Policer.persistent-policer.?
```
**Expected Output:**
```json
{
        "QoS.Policer.persistent-policer.": {
                "MeterType": "SimpleTokenBucket",
                "CommittedBurstSize": 25000,
                "Status": "Enabled",
                "CommittedRate": 12000,
                "Enable": true,
                "Alias": "persistent-policer"
                ...
        }
}
```

2. Check `/tmp/tr181-qos-brcm.log` to ensure the policer was recreated during startup initialization (actual log message: `[qos-policer] Policer <N> created (rate=<CommittedRate>)`, not a literal `tmctl_createPolicer` string).

---

## Clean Up Test Environment
Clean up the test instances:
```bash
ubus-cli QoS.Policer.persistent-policer.-
```

Note: `QoS.Classification.class-link-policer` was cascade-deleted in Step 6 and does not need manual cleanup.
