# Neo BDK QoS QueueStats Test
　

---

## Test Environment
- **Module**: `tr181-qos-brcm` (full version)  
- **Interface**: `eth4` (egress physical interface name)
- **CPE IP Address**: Dynamic IP address assigned by the WAN DHCP Server on `eth4` / `eth4.1`.
- **WAN Server IP Address**: Static/fixed IP of `192.168.123.1` (used as ping destination; also runs an `iperf3` server on port `5201` for the congestion scenario below).
- **Queue**: Reference link pointing to `Device.QoS.Queue.eth4-queue1.`
- **QID Mapping**: tmctl qid is directly derived as `X_BROADCOM_COM_QueueId - 1`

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

### 1. Create Monitored Queue Instance
Create a standard QoS Queue first so that `QueueStats` can resolve its configuration dynamically:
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

### 2. Create QueueStats Instance
Create a `QueueStats` instance referencing the newly created Queue using the standard `Queue` reference path:
```bash
ubus-cli "QoS.QueueStats.+{
    Enable=true,
    Queue=\"Device.QoS.Queue.eth4-queue1.\",
    Interface=\"eth4\",
    Alias=\"eth4-qstats1\"
}"
```

### 3. Verify Creation and Parameter Resolution
Read the created `QueueStats` instance to verify that parameters are correctly configured:
```bash
ubus-cli QoS.QueueStats.eth4-qstats1.?
```
**Expected Output:**
```json
{
        "QoS.QueueStats.eth4-qstats1.": {
                "Enable": true,
                "Status": "Enabled",
                "Queue": "Device.QoS.Queue.eth4-queue1.",
                "Interface": "eth4",
                "Alias": "eth4-qstats1"
        }
}
```

### 4. Verify Initial Statistics
Verify that `QueueStats` can retrieve initialized metrics from tmctl:
```bash
ubus-cli QoS.QueueStats.eth4-qstats1.?
```
**Expected Output contains metrics:**
```json
{
        "QoS.QueueStats.eth4-qstats1.": {
                "OutputPackets": 0,
                "OutputBytes": 0,
                "DroppedPackets": 0,
                "DroppedBytes": 0,
                "QueueOccupancyPackets": 0,
                "QueueOccupancyPercentage": 0
        }
}
```
*Note*: on a live device (not a freshly-reset idle lab bench), `OutputPackets`/`OutputBytes` may already be non-zero at this point due to background traffic (ARP, link management, control-plane protocol messages, etc.) that was transmitted through hardware qid 0 before this instance was created. Cross-check with `tmctl getqstats --devtype 0 --if eth4 --qid 0` — as long as the `ubus-cli` values match the `tmctl` hardware register 1:1, this is expected/correct behavior, not a defect. `DroppedPackets`/`DroppedBytes` are expected to remain `0` at this stage regardless.

### 5. Send Traffic & Verify Dynamic Statistics
Send some ICMP ping traffic from the CPE console to the WAN Server `192.168.123.1` (using WAN sub-interface `eth4.1` for routing) to trigger packet transmissions on the queue:
```bash
ping -I eth4.1 -c 5 192.168.123.1
```

Retrieve statistics from both UBUS and low-level hardware registers, and verify they match:
1. **Query via tmctl**:
```bash
tmctl getqstats --devtype 0 --if eth4 --qid 0
```
**Example Output:**
```text
    txPackets:      7
    txBytes:        1094
    droppedPackets: 0
    droppedBytes:   0
ret code = 0.
```

2. **Query via UBUS**:
```bash
ubus-cli QoS.QueueStats.eth4-qstats1.?
```
**Expected Output (matches tmctl output):**
```json
{
        "QoS.QueueStats.eth4-qstats1.": {
                "OutputPackets": 7,
                "OutputBytes": 1094,
                "DroppedPackets": 0,
                "DroppedBytes": 0,
                "QueueOccupancyPackets": 0,
                "QueueOccupancyPercentage": 0
        }
}
```

### 6. Create Port Shaper to Induce Congestion
Reuse the port-shaping method from `05-shaper-test.md` to cap the entire `eth4` egress port at `10000` kbps (10 Mbps), so that traffic exceeding this rate has to queue or drop instead of flowing unrestricted:
```bash
ubus-cli "QoS.Shaper.+{
    Enable=true,
    Interface=\"eth4\",
    ShapingRate=10000,
    ShapingBurstSize=3000,
    Alias=\"eth4-shaper-qstats\"
}"
```

Verify the hardware port shaper is active:
```bash
tmctl getportshaper --devtype 0 --if eth4
```
**Expected Output:**
- `shaper`: `(10000, 0, 0)` — rate passed through without quantization; burst reads back as `0` on this
  platform (see the readback note in `05-shaper-test.md` Step 6), which does not affect the shaping
  behavior exercised by this test.

### 7. Generate Sustained Traffic Exceeding the Port Shaping Rate
Launch an `iperf3` client in the background for 30 seconds. Since the LAN/WAN link between the CPE and the WAN Server is faster than the 10 Mbps port cap set in Step 6, the excess traffic has to queue (and potentially drop) at the `eth4` hardware queue:
```bash
iperf3 -c 192.168.123.1 -p 5201 -t 30 & IPERF_PID=$!
```
*Note*: capture the job's PID in `IPERF_PID` so Step 9 can wait on it specifically. If a background `tail -f /tmp/tr181-qos-brcm.log &` job from Prerequisites is still running in the same shell session, a bare `wait` (no argument) in Step 9 will block forever waiting on that job too, not just `iperf3`.

### 8. Sample DroppedPackets / DroppedBytes During the Congestion Window
While the background `iperf3` job from Step 7 is still running, sample the queue counters **at least 5 times, roughly every 5 seconds** (covering the full 30-second window), from both `tmctl` and `ubus-cli`:
```bash
tmctl getqstats --devtype 0 --if eth4 --qid 0
ubus-cli QoS.QueueStats.eth4-qstats1.?
```

Record `OutputPackets`/`OutputBytes` and `DroppedPackets`/`DroppedBytes` at each sample point.

**Expected Result:**
- `OutputPackets` / `OutputBytes` must increase significantly between samples, confirming the `iperf3` traffic is actually routed through `eth4-queue1` (qid 0).
- `DroppedPackets` / `DroppedBytes` may increase above the `0` baseline once the hardware queue buffer fills faster than the 10 Mbps shaper can drain it. Because `iperf3` here runs over TCP (congestion-controlled), the TCP stack may back off in response to the induced delay/loss before the hardware buffer actually overflows — so a result of `DroppedPackets=0`/`DroppedBytes=0` for the whole window is also an acceptable, valid observation (record it as-is; do not treat it as a test failure). If a deterministic non-zero drop count is needed, rerun Step 7 with a UDP flood exceeding the cap instead (e.g. `iperf3 -c 192.168.123.1 -p 5201 -u -b 50M -t 30 &`), since UDP does not back off on loss.
- `ubus-cli` values must match the corresponding `tmctl` values at each sample point.

### 9. Wait for Iperf3 Completion & Verify Final Cumulative Counters
Wait for the background `iperf3` job from Step 7 to finish, then take one last reading:
```bash
wait "$IPERF_PID"
tmctl getqstats --devtype 0 --if eth4 --qid 0
ubus-cli QoS.QueueStats.eth4-qstats1.?
```
*Note*: use `wait "$IPERF_PID"` (the PID captured in Step 7), not a bare `wait`. A bare `wait` waits on *all* background jobs in the shell session — if the Prerequisites' `tail -f /tmp/tr181-qos-brcm.log &` is still running, a bare `wait` will hang indefinitely and require `Ctrl+C` to recover.
**Expected Result:** `OutputPackets`/`OutputBytes`/`DroppedPackets`/`DroppedBytes` are cumulative counters — none of them should decrease relative to the last sample taken in Step 8.

### 10. Cleanup Port Shaper
Remove the port shaper created in Step 6 so it does not affect subsequent test plans:
```bash
ubus-cli QoS.Shaper.eth4-shaper-qstats.-
```
Verify hardware shaper is restored to `(0, 0, 0)`:
```bash
tmctl getportshaper --devtype 0 --if eth4
# Expected: shaper=(0, 0, 0)
```

### 11. Delete QueueStats
```bash
ubus-cli QoS.QueueStats.eth4-qstats1.-
```

### 12. Verify QueueStats Deletion
```bash
ubus-cli QoS.QueueStats.eth4-qstats1.?
```
**Expected Output:**
```text
ERROR: get QoS.QueueStats.eth4-qstats1. failed (2 - object not found)
```

### 13. Delete Queue
```bash
ubus-cli QoS.Queue.eth4-queue1.-
```
