# Neo BDK QoS Queue Test
　

---

## Test Environment
- **Module**: `tr181-qos-brcm` (full version)  
- **Interface**: `eth4` (direct interface name)
- **QueueId**: `X_BROADCOM_COM_QueueId` (1-8) parameter controls tmctl qid (0-7) mapping

---

## Prerequisites
```bash
# Check module running
ps | grep tr181-qos-brcm

# Verify UBUS objects
ubus list | grep -i qos

# Start Debug Log
killall -9 tail; tail -f /tmp/tr181-qos-brcm.log &
```

---

## Test Steps

### 1. Create Queue
```bash
ubus-cli "QoS.Queue.+{
    Enable=false,
    Interface=\"eth4\",
    Precedence=8,
    Weight=0,
    SchedulerAlgorithm=\"SP\",
    ShapingRate=-1,
    X_BROADCOM_COM_QueueId=1,
    Alias=\"eth4-queue1\"
}"
```

### 2. Verify Creation
```bash
ubus-cli QoS.Queue.eth4-queue1.?
```
**Expected Output:**
```json
{
        "QoS.Queue.eth4-queue1.": {
                "SchedulerAlgorithm": "SP",
                "X_BROADCOM_COM_QueueId": 1,
                "Interface": "eth4",
                "Status": "Disabled",
                "ShapingRate": -1,
                "Weight": 0,
                "Precedence": 8,
                "Enable": false,
                "Alias": "eth4-queue1"
        }
}
```

### 3. Enable Queue
```bash
ubus-cli QoS.Queue.eth4-queue1.Enable=true
```

### 4. Verify Hardware Config
```bash
tmctl getqcfg --devtype 0 --if eth4 --qid 0
# Expected: priority=0, weight=0, schedMode=1 (SP), shaper=(0, 0, 0)
# Note: tmctl qid is 0-based (X_BROADCOM_COM_QueueId - 1)
```

### 5. Modify Parameters (Scheduler & ShapingRate)
Configure WRR Scheduling, Weight, and limit ShapingRate to `10000` kbps:
```bash
ubus-cli "QoS.Queue.eth4-queue1.{SchedulerAlgorithm=\"WRR\", Weight=50, ShapingRate=10000}"
```

### 6. Verify Config (Datamodel)
```bash
ubus-cli QoS.Queue.eth4-queue1.?
```
**Expected Output:**
```json
{
        "QoS.Queue.eth4-queue1.": {
                "SchedulerAlgorithm": "WRR",
                "Weight": 50,
                "ShapingRate": 10000,
                "Status": "Enabled",
                "Enable": true,
                "Alias": "eth4-queue1"
        }
}
```

### 7. Verify Hardware Config (Shaping Rate)
```bash
tmctl getqcfg --devtype 0 --if eth4 --qid 0
```
**Expected Output:**
- `schedMode`: `2` (WRR)
- `weight`: `50`
- `shaper`: `(10000, 0, 0)` (this driver/chip passes the configured rate through without quantization)
- `priority`: `-1` (reads back as `-1`, not `0`, once in `WRR` mode)

### 8. Verify ShapingRate Reset to -1
Set `ShapingRate` back to `-1` to ensure hardware shaper limit is disabled (`0` at tmctl):
```bash
ubus-cli QoS.Queue.eth4-queue1.ShapingRate=-1
```
Verify hardware shaper is back to zero:
```bash
tmctl getqcfg --devtype 0 --if eth4 --qid 0
# Expected: shaper=(0, 0, 0)
```

Now restore the `ShapingRate` to `10000` to prepare for the reboot persistence test:
```bash
ubus-cli QoS.Queue.eth4-queue1.ShapingRate=10000
```

### 9. Reboot Device
```bash
reboot
```

### 10. Verify Config After Reboot
```bash
ubus-cli QoS.Queue.eth4-queue1.?
# Expected: "ShapingRate" is 10000, "SchedulerAlgorithm" is "WRR", "Weight" is 50
```

### 11. Verify Hardware Config After Reboot
```bash
tmctl getqcfg --devtype 0 --if eth4 --qid 0
# Expected: priority=-1, weight=50, schedMode=2 (WRR), shaper=(10000, 0, 0)
```

### 12. Delete Queue
```bash
ubus-cli QoS.Queue.eth4-queue1.-
```

### 13. Verify Deletion
```bash
ubus-cli QoS.Queue.eth4-queue1.?
# Expected: ERROR: get QoS.Queue.eth4-queue1. failed (2 - object not found)
```

*Note: On this platform, `tmctl getqcfg` for a deleted qid fails outright (`ret code = 108`) rather than
echoing stale register values. The ODL-level deletion (the actual `tr181-qos-brcm` contract, verified in
Step 13 above) is unaffected by this hardware query behavior.*

```bash
tmctl getqcfg --devtype 0 --if eth4 --qid 0
# Expected: tmctl: tmctl_getQueueCfg() failed, ret = 1. / ret code = 108.
```

---

### 14. Auto-deletion of Classification on Queue Deletion (Cascade Delete)

Verify that deleting a `Queue` automatically deletes any `Classification` instance referencing it (via
`X_BROADCOM_COM_ClassQueue`), while unrelated Classification instances remain untouched.

> **Note**: the equivalent cascade-delete triggered by deleting a **Policer** is covered in
> `04-policer-test.md` (Steps 5-7).

#### A. Set up test environment (Queue and two Classifications)
Step 12 already deleted `eth4-queue1`, so recreate it first:
```bash
ubus-cli "QoS.Queue.+{
    Enable=true,
    Interface=\"eth4\",
    Precedence=8,
    Weight=0,
    SchedulerAlgorithm=\"SP\",
    ShapingRate=-1,
    X_BROADCOM_COM_QueueId=1,
    Alias=\"eth4-queue1\"
}"
```

Create Classification `Class-Queue-Ref` referencing that Queue:
```bash
ubus-cli "QoS.Classification.+{
    Enable=true,
    Interface=\"eth4\",
    Protocol=17,
    DestPort=5001,
    DSCPMark=46,
    Order=100,
    X_BROADCOM_COM_ClassKey=100,
    X_BROADCOM_COM_ClassQueue=\"Device.QoS.Queue.eth4-queue1\",
    Alias=\"Class-Queue-Ref\"
}"
```

Create Classification `Class-No-Ref` as a control instance that references no Queue:
```bash
ubus-cli "QoS.Classification.+{
    Enable=true,
    Interface=\"eth4\",
    Protocol=6,
    DestPort=80,
    DSCPMark=10,
    Order=50,
    X_BROADCOM_COM_ClassKey=50,
    Alias=\"Class-No-Ref\"
}"
```

#### B. Verify Cascade Deletion upon Queue Deletion
1. Delete the Queue:
```bash
ubus-cli QoS.Queue.eth4-queue1.-
```

2. Verify that `Class-Queue-Ref` is automatically deleted:
```bash
ubus-cli QoS.Classification.Class-Queue-Ref.?
# Expected output: ERROR: get QoS.Classification.Class-Queue-Ref. failed (2 - object not found)
```

3. Confirm from `/tmp/tr181-qos-brcm.log` that the cascade ran:
```text
qos-queue | Cascade-deleting classification <N> (queue_path=Device.QoS.Queue.eth4-queue1) referencing removed queue index=<N>
qos-queue | Successfully cascade deleted classifications referencing queue <N>
```

4. Verify that the corresponding nftables rules are cleaned up:
```bash
nft list ruleset | grep QosBrIngressClass100
# Expected output: empty (no corresponding rules)
# Note: match on the classification comment tag rather than a raw "grep 5001", since
# short numeric strings also match unrelated hex mark values.
```

5. Verify that the control instance `Class-No-Ref` remains intact and unaffected:
```bash
ubus-cli QoS.Classification.Class-No-Ref.?
# Expected output: Detailed parameters of QoS.Classification.Class-No-Ref
```

#### C. Cleanup
```bash
ubus-cli QoS.Classification.Class-No-Ref.-
```
Note: `Class-Queue-Ref` was cascade-deleted in Step B and does not need manual cleanup.
