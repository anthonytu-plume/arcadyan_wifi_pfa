# Neo BDK QoS Global Test
　

---

## Test Environment
- **Module**: `tr181-qos-brcm` (full version)
- **Object**: `QoS` (root data model object)

## Prerequisites
```bash
# Check if module is running
ps | grep tr181-qos-brcm

# Verify UBUS global object is available
ubus list | grep -w QoS
```

---

## Test Steps

### 1. Clear Configuration
Remove any leftover `tr181-qos-brcm` configuration from previous test runs and reboot to a clean state, ensuring this test is not affected by prior test iterations.

```bash
rm -rf /data/config/tr181-qos-brcm*; reboot
```
*(Wait for device reboot and boot verification before proceeding to the next step.)*

---

### 2. Retrieve Default Global Parameters
Query the global QoS object to verify all standard parameters, default values, and read-only attributes are correctly initialized.
```bash
ubus-cli QoS.?
```
**Expected Output:**
```json
{
        "QoS.": {
                "Enable": true,
                "DefaultDSCPMark": -1,
                "MaxQueueEntries": 1000000,
                "MaxClassificationEntries": 256,
                "MaxShaperEntries": 64,
                "MaxPolicerEntries": 256,
                "QueueNumberOfEntries": 130,
                "ClassificationNumberOfEntries": 0,
                "ShaperNumberOfEntries": 0,
                "PolicerNumberOfEntries": 0,
                "QueueStatsNumberOfEntries": 0
        }
}
```
*Note: `QueueNumberOfEntries` might vary based on your platform's pre-configured default queues, but other counts should reflect active instances.*

---

### 3. Verify Static Default DSCP Mark (EF / 46)
Configure `DefaultDSCPMark` to EF class (value `46`) and verify that firewall marking rules are dynamically injected.

```bash
# Step 1: Set DefaultDSCPMark to 46
ubus-cli QoS.DefaultDSCPMark=46

# Step 2: Verify parameter update via UBUS
ubus-cli QoS.?

# Step 3: Verify nftables rules have been injected
nft list ruleset | grep -i dscp
```
**Expected Output:**
- `DefaultDSCPMark` equals `46`.
- `nft` output contains global DSCP marking rules on `Postrouting` chains with comment `"QosDefaultDscp"`:
  ```text
  ip dscp set ef comment "QosDefaultDscp"
  ip6 dscp set ef comment "QosDefaultDscp"
  ```
- *Note*: `nft list ruleset | grep -i dscp` also always prints the platform's static `vtag-ftos` helper chain (VLAN PCP → DSCP class-selector mapping rules), regardless of `DefaultDSCPMark` value. This chain is pre-existing base platform infrastructure, not created/removed by `tr181-qos-brcm`; it is only conditionally `jump`ed into when `DefaultDSCPMark=-2` (AUTO_MARK). Its rules appearing in this grep output is expected and not an error.

---

### 4. Verify Default DSCP Mark - AUTO_MARK (-2)
Configure `DefaultDSCPMark` to `AUTO_MARK` (value `-2`) to trigger dynamic 802.1q priority-to-DSCP mapping rules.

```bash
# Step 1: Set DefaultDSCPMark to -2
ubus-cli QoS.DefaultDSCPMark=-2

# Step 2: Verify nftables rules have been replaced
nft list ruleset | grep -i dscp
```
**Expected Output:**
- `DefaultDSCPMark` equals `-2`.
- `nft` contains the mapping of VLAN PCP (0-7) to IP / IPv6 DSCP classes with comment `"QosDefaultAutoDscp"`.

---

### 5. Verify DSCP Rule Removal (Reset to -1)
Reset `DefaultDSCPMark` back to `-1` to ensure all default firewall marking rules are cleanly deconfigured.

```bash
# Step 1: Set DefaultDSCPMark to -1
ubus-cli QoS.DefaultDSCPMark=-1

# Step 2: Verify nftables rules have been removed
nft list ruleset | grep -i dscp
```
**Expected Output:**
- `DefaultDSCPMark` equals `-1`.
- Any rules with comment `"QosDefaultDscp"` or `"QosDefaultAutoDscp"` are cleanly removed from the `nftables` ruleset.

---

### 6. Verify Instance Counter Synchronization
Verify that creating and deleting sub-objects correctly increments and decrements the dynamic `*NumberOfEntries` counters.

#### Part A: Classification Counters
```bash
# Step 1: Add a classification instance
ubus-cli "QoS.Classification.+{
    Enable=false,
    Alias=\"global-test-class\",
    Interface=\"eth4\"
}"

# Step 2: Verify ClassificationNumberOfEntries has incremented
ubus-cli QoS.?
```
**Expected Output:**
- `ClassificationNumberOfEntries` equals `1`.

#### Part B: Clean up Classification
```bash
# Step 3: Remove the classification instance
ubus-cli QoS.Classification.global-test-class.-

# Step 4: Verify ClassificationNumberOfEntries has decremented back to 0
ubus-cli QoS.?
```
**Expected Output:**
- `ClassificationNumberOfEntries` equals `0`.

---

### 7. Verify Persistent Settings Across Reboot
Verify that QoS state changes (e.g. enabling a non-default parameter value) survive a reboot.

```bash
# Step 1: Configure DefaultDSCPMark to 46
ubus-cli QoS.DefaultDSCPMark=46

# Step 2: Reboot device
reboot
```
*(Wait for device reboot and boot verification...)*

```bash
# Step 3: Verify settings post-reboot
ubus-cli QoS.?
nft list ruleset | grep -i dscp
```
**Expected Output:**
- `DefaultDSCPMark` is still `46`.
- `nft` ruleset persists the `"QosDefaultDscp"` rules.

**Clean-up:** Reset to `-1` to restore default state.
```bash
ubus-cli QoS.DefaultDSCPMark=-1
```
---

## Troubleshooting Guide
- **Rules still exist after setting to `-1`**: Verify that `tr181-qos-brcm` successfully processes `UNCONFIG` events in `_qos_evt_changed` by cleanly retrieving the previous value from the event data payload.
- **Counter does not increment**: Ensure that instances are added through correct UBUS `/ ODL` interfaces. Internal array states might not update if bypass methods are used.
