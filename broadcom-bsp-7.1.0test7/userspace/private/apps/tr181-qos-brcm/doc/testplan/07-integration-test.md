# Neo BDK QoS Integration Test
　

> **Description**: This document defines the end-to-end integration test plans for Neo BDK QoS, demonstrating the joint operation of QoS Queue, Classification, Shaper, and QueueStats modules on the Broadcom platform.

---

## Test Environment
- **Module**: `tr181-qos-brcm` (full version)  
- **Interface**: `eth4` (egress physical interface name)
- **CPE IP Address**: Dynamic IP address assigned by the WAN DHCP Server on `eth4` / `eth4.1`.
- **WAN Server IP Address**: Static/fixed IP of `192.168.123.1` (running iperf3 server and responding to ICMP pings).

---

## Prerequisites
Before executing any integration test cases, verify that the QoS daemon is active and debug logging is running:
```bash
# Check if tr181-qos-brcm daemon is running
ps | grep tr181-qos-brcm

# Verify active QoS UBUS objects
ubus list | grep -i qos

# Set up debug log monitoring
killall -9 tail; tail -f /tmp/tr181-qos-brcm.log &
```

---

## Test Case 1: Iperf3 TCP Dport to Queue 2 with 10Mbps Shaping Rate & Queue Stats Verification

### 1. Purpose
Verify that specific TCP egress traffic destined for port `5201` (iperf3) is classified into `eth4`'s `Queue 2`, where its shaping rate is limited to 10Mbps (10000 kbps). Confirm that `QueueStats` successfully tracks the packet/byte counters and that `tmctl` hardware counters increment accordingly.

### 2. Integration Components
- **QoS.Queue.eth4-queue2**: Hardware Egress Queue with 10Mbps shaping limit.
- **QoS.Classification.TCP-Iperf3**: Filters TCP port 5201 traffic and assigns it to `Queue 2`.
- **QoS.QueueStats.eth4-q2-stats**: Monitors stats of `QoS.Queue.eth4-queue2` on interface `eth4`.

### 3. Step-by-Step Execution

#### Step 3.1: Create & Enable Egress Queue 2
Create egress Queue 2 on `eth4` with physical hardware Queue ID 2 and `ShapingRate` set to `10000` kbps:
```bash
ubus-cli "QoS.Queue.+{
    Enable=true,
    Interface=\"eth4\",
    Precedence=7,
    Weight=0,
    SchedulerAlgorithm=\"SP\",
    ShapingRate=10000,
    X_BROADCOM_COM_QueueId=2,
    Alias=\"eth4-queue2\"
}"
```

#### Step 3.2: Create & Enable Classification Rule for Iperf3
Create a classification instance to match TCP (`Protocol=6`) traffic with destination port `5201` and assign it to `Queue 2`:
```bash
ubus-cli "QoS.Classification.+{
    Enable=true,
    Interface=\"Local\",
    Protocol=6,
    DestPort=5201,
    Order=10,
    X_BROADCOM_COM_ClassKey=10,
    X_BROADCOM_COM_ClassQueue=\"Device.QoS.Queue.eth4-queue2\",
    Alias=\"TCP-Iperf3\"
}"
```

#### Step 3.3: Create & Enable QueueStats for Queue 2
Add a standalone QueueStats monitor bound to `Device.QoS.Queue.eth4-queue2.` on `eth4`:
```bash
ubus-cli "QoS.QueueStats.+{
    Enable=true,
    Interface=\"eth4\",
    Queue=\"Device.QoS.Queue.eth4-queue2.\",
    Alias=\"eth4-q2-stats\"
}"
```

#### Step 3.4: Verify Hardware and Software Configurations (Pre-Traffic)
1. **Verify Queue & Classification Data Model:**
   ```bash
   ubus-cli QoS.Queue.eth4-queue2.?
   ubus-cli QoS.Classification.TCP-Iperf3.?
   ubus-cli QoS.QueueStats.eth4-q2-stats.?
   ```
   *Expected Status: All objects must show `"Status": "Enabled"`.*

2. **Verify tmctl Queue Config:**
   ```bash
   tmctl getqcfg --devtype 0 --if eth4 --qid 1
   ```
   *Note: tmctl qid is 0-based. X_BROADCOM_COM_QueueId = 2 corresponds to qid = 1.*  
   *Expected: `schedMode` is `1` (SP), `shaper` is `(10000, 0, 0)` (rate passed through without quantization,
   consistent with `03-queue-test.md`).*

3. **Verify nftables Steering Rule:**
   ```bash
   nft list ruleset | grep 5201
   ```
   *Expected: Ruleset should contain matching rules steering TCP dport 5201 traffic to the corresponding flow/queue mark, on both the routed (`ip ip_mangle`) and bridged (`bridge br_filter`) paths:*
   ```text
   oifname "eth4*" tcp dport 5201 meta mark set meta mark | 0x00005000 counter packets 0 bytes 0 accept comment "QosRoLocalClass10"
   oifname "eth4*" ip protocol tcp tcp dport 5201 meta mark set meta mark | 0x00005000 counter packets 0 bytes 0 accept comment "QosBrLocalClass10"
   ```
   Note: `nft` canonicalizes the generic `th dport` match into the named `tcp dport` shorthand for display (see `02-classification-test.md` note on this behavior).

#### Step 3.5: Run Iperf3 Traffic
Run the iperf3 client from the CPE console to transmit traffic to the WAN Server at `192.168.123.1`:
```bash
iperf3 -c 192.168.123.1 -p 5201 -t 10
```
*Expected Result: The measured bandwidth throughput should be capped at approximately **10 Mbps**. Observed range in practice: sender-side up to ~12.1 Mbps, receiver-side ~9.5-9.6 Mbps (TCP measurement variance over a shaped link); the receiver-side rate, which is the authoritative delivered-through-the-shaper measurement, is the reliable pass/fail signal and remains consistent with the 10Mbps cap being enforced.*

#### Step 3.6: Verify Statistics Accumulation (Post-Traffic)
1. **Query QueueStats via UBUS:**
   ```bash
   ubus-cli QoS.QueueStats.eth4-q2-stats.?
   ```
   *Expected: `OutputPackets` and `OutputBytes` fields must have significantly incremented.*

2. **Query Broadcom Hardware Queue Stats via tmctl:**
   ```bash
   tmctl getqstats --devtype 0 --if eth4 --qid 1
   ```
   *Expected: Hardware Tx Packet Counter must increase and match the volume generated by the iperf3 test.*

#### Step 3.7: Cleanup Configurations
```bash
ubus-cli QoS.Classification.TCP-Iperf3.-
ubus-cli QoS.QueueStats.eth4-q2-stats.-
ubus-cli QoS.Queue.eth4-queue2.-
```

---

## Test Case 2: Ping IP Protocol DSCP Mark to Queue 5 & ToS Verification

### 1. Purpose
Verify that ICMP (Protocol 1) egress ping packets are successfully classified into `eth4`'s `Queue 5`, and their DSCP field is marked with `16` (0x10, which corresponds to `0x40` in the 8-bit IPv4 ToS/DS byte). Confirm through packet inspection that the ToS byte is rewritten to `0x40` and that the traffic transits through physical Queue 5.

### 2. DSCP-ToS Byte Conversion Design Note
In the 8-bit IPv4 Type of Service (ToS) / Differentiated Services (DS) Field, the 6 most significant bits represent the DSCP value, and the 2 least significant bits are reserved for Explicit Congestion Notification (ECN).
**IPv4 ToS byte layout:**

| Bit 7 | Bit 6 | Bit 5 | Bit 4 | Bit 3 | Bit 2 | Bit 1 | Bit 0 |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| DSCP (6 bits) | DSCP | DSCP | DSCP | DSCP | DSCP | ECN (2 bits) | ECN |

- Expected ToS byte target: `0x40` (binary `0100 0000`).
- Extracting the 6 DSCP bits: `0100 00` (binary) = `16` (decimal, Hex `0x10`).
- Therefore, to achieve a ToS mark of `0x40`, the TR-181 **`DSCPMark` parameter must be configured as `16`**.

### 3. Integration Components
- **QoS.Queue.eth4-queue5**: Hardware Egress Queue 5 attached to `eth4`.
- **QoS.Classification.ICMP-DSCP-Mark**: Matches ICMP (`Protocol=1`) traffic, marks DSCP with `16`, and assigns it to `Queue 5`.
- **QoS.QueueStats.eth4-q5-stats**: Monitors stats of `QoS.Queue.eth4-queue5` on interface `eth4`.

### 4. Step-by-Step Execution

#### Step 4.1: Create & Enable Egress Queue 5
Create egress Queue 5 on `eth4` with physical hardware Queue ID 5 and shaping rate unlimited (`-1`):
```bash
ubus-cli "QoS.Queue.+{
    Enable=true,
    Interface=\"eth4\",
    Precedence=4,
    Weight=0,
    SchedulerAlgorithm=\"SP\",
    ShapingRate=-1,
    X_BROADCOM_COM_QueueId=5,
    Alias=\"eth4-queue5\"
}"
```

#### Step 4.2: Create & Enable Classification Rule for Ping DSCP Marking
Create classification instance to match ICMP (`Protocol=1`) packets on `eth4`, rewrite `DSCPMark` to `16`, and forward to `Queue 5`:
```bash
ubus-cli "QoS.Classification.+{
    Enable=true,
    Interface=\"Local\",
    Protocol=1,
    DSCPMark=16,
    Order=20,
    X_BROADCOM_COM_ClassKey=20,
    X_BROADCOM_COM_ClassQueue=\"Device.QoS.Queue.eth4-queue5\",
    Alias=\"ICMP-DSCP-Mark\"
}"
```

#### Step 4.3: Create & Enable QueueStats for Queue 5
Add a QueueStats monitor bound to `Device.QoS.Queue.eth4-queue5.` on `eth4`:
```bash
ubus-cli "QoS.QueueStats.+{
    Enable=true,
    Interface=\"eth4\",
    Queue=\"Device.QoS.Queue.eth4-queue5.\",
    Alias=\"eth4-q5-stats\"
}"
```

#### Step 4.4: Verify Hardware and Software Configurations (Pre-Traffic)
1. **Verify Queue & Classification Data Model:**
   ```bash
   ubus-cli QoS.Queue.eth4-queue5.?
   ubus-cli QoS.Classification.ICMP-DSCP-Mark.?
   ubus-cli QoS.QueueStats.eth4-q5-stats.?
   ```
   *Expected Status: All objects must show `"Status": "Enabled"`.*

2. **Verify tmctl Queue Config:**
   ```bash
   tmctl getqcfg --devtype 0 --if eth4 --qid 4
   ```
   *Note: tmctl qid is 0-based. X_BROADCOM_COM_QueueId = 5 corresponds to qid = 4.*  
   *Expected: `schedMode` is `1` (SP), `shaper` is `(0, 0, 0)` (unlimited).*

3. **Verify nftables DSCP Marking Rule (Routed Egress):**
   ```bash
   nft list ruleset | grep QosRoEgressMark20
   nft list chain ip ip_mangle QosRoEgressMark20
   ```
   *Expected: The `QosRoEgressMark20` chain (in table `ip ip_mangle`) sets DSCP to `cs2` (the named form of `0x10` = decimal `16`):*
   ```text
   chain QosRoEgressMark20 {
           meta mark set meta mark & 0xfff807e0 meta mark set meta mark | 0x0000a004 counter packets 0 bytes 0 continue
           ip dscp set cs2 counter packets 0 bytes 0 continue
           counter packets 0 bytes 0 accept
   }
   ```

4. **Verify nftables Queue Steering Rule (Output) — priority check for the `nft_build_match()` IP-version-inference fix:**
   ```bash
   nft list ruleset | grep QosRoLocalClass20
   ```
   *Expected: Output steering rule sets mark for Queue 5 and, since `Protocol=1` is the only L3/L4 criterion configured (no `EtherType`, no ports), must still carry a protocol match rather than matching all egress traffic:*
   ```text
   oifname "eth4*" ip protocol icmp meta mark set meta mark | 0x0000a000 counter packets 0 bytes 0 accept comment "QosRoLocalClass20"
   ```
   Note: `nft` displays `ip protocol 1` by its named form `ip protocol icmp`.

#### Step 4.5: Run Ping Traffic
From the CPE console, ping the WAN Server `192.168.123.1` (using WAN sub-interface `eth4.1` for routing):
```bash
ping -I eth4.1 -c 10 192.168.123.1
```

#### Step 4.6: Verify ToS Mark & Statistics (Post-Traffic)
1. **Packet Capture Inspection:**
   Run tcpdump on the CPE or capture interface `eth4` to inspect the ICMP request/reply packets:
   ```bash
   tcpdump -i eth4 -vv icmp
   ```
   *Expected Output: The captured ICMP packets must show `tos 0x40` (or `dscp CS2` which corresponds to CS2 / 16 / 0x10).*
   ```text
   16:42:01.123456 IP (tos 0x40, ttl 64, id 12345, offset 0, flags [DF], proto ICMP (1), length 84)
       [CPE Dynamic IP] > 192.168.123.1: ICMP echo request, id 1, seq 1, length 64
   ```

2. **Query QueueStats via UBUS:**
   ```bash
   ubus-cli QoS.QueueStats.eth4-q5-stats.?
   ```
   *Expected: `OutputPackets` and `OutputBytes` fields must have incremented by at least 10 packets.*

3. **Query Broadcom Hardware Queue Stats via tmctl:**
   ```bash
   tmctl getqstats --devtype 0 --if eth4 --qid 4
   ```
   *Expected: Tx Packet Counter on physical qid 4 must increase accordingly.*

#### Step 4.7: Cleanup Configurations
```bash
ubus-cli QoS.Classification.ICMP-DSCP-Mark.-
ubus-cli QoS.QueueStats.eth4-q5-stats.-
ubus-cli QoS.Queue.eth4-queue5.-
```

---

## Troubleshooting & Common Diagnostics
- **Traffic does not hit Queue Stats:**
  - Verify that the network bridge (or firewall) is not bypassing routing hooks. Check connection tracking (`conntrack`) settings.
  - Verify that the `Interface` name configured in ODL exactly matches the physical/logical Linux interface (`eth4`).
- **DSCP marking fails to appear on Egress:**
  - Ensure that the bridge-nf-call-iptables kernel flags are enabled if bridging traffic:
    ```bash
    sysctl -a | grep bridge-nf-call
    ```
  - Inspect the full `nft list ruleset` to verify that there are no conflicting rules higher in precedence that are accepting packets before DSCPMark is applied.
