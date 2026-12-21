# Neo BDK QoS Classification Test
　

---

## Test Environment
- **Module**: tr181-qos-brcm (full version)  
- **Interface**: eth4 (direct interface name)
- **Target Queue**: QoS.Queue.eth4-queue1 (pre-configured)

**Environment note:** On boards where WAN is registered as VLAN sub-interface `eth4.1`, a bare
`Interface="eth4"` resolves as a LAN-side interface, so ingress classification rules land in
`bridge br_nat Prerouting` with comment `QosBrIngressClass<N>` rather than `ip ip_mangle Prerouting` /
`QosRoIngressClass<N>`. This is expected, WAN-registration-driven behavior in `qos_classification.c`
(`qos_util_is_wan_interface()`), not a functional defect. All chain/comment references below have been
updated to match this environment.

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

### 1. Create a Target Queue (Dependency)
Classification usually binds to a queue. Let's create an egress queue `QoS.Queue.eth4-queue1` first:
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

### 2. Create Classification Instance
```bash
ubus-cli "QoS.Classification.+{
    Enable=false,
    Interface=\"eth4\",
    Protocol=17,
    DestPort=5001,
    DSCPMark=46,
    Order=100,
    X_BROADCOM_COM_ClassKey=100,
    X_BROADCOM_COM_ClassQueue=\"Device.QoS.Queue.eth4-queue1\",
    Alias=\"UDP-EF\"
}"
```

### 3. Verify Creation
```bash
ubus-cli QoS.Classification.UDP-EF.?
```
**Expected Output:**
```json
{
        "QoS.Classification.UDP-EF.": {
                "Interface": "eth4",
                "Protocol": 17,
                "DestPort": 5001,
                "DSCPMark": 46,
                "Order": 100,
                "X_BROADCOM_COM_ClassKey": 100,
                "X_BROADCOM_COM_ClassQueue": "Device.QoS.Queue.eth4-queue1",
                "Status": "Disabled",
                "Enable": false,
                "Alias": "UDP-EF"
                ...
        }
}
```

### 4. Enable Classification
```bash
ubus-cli QoS.Classification.UDP-EF.Enable=true
```

### 5. Verify Netfilter Config & Status
```bash
ubus-cli QoS.Classification.UDP-EF.?
# Expected: "Status" is "Enabled"
```

Verify that the rule is successfully applied to nftables Prerouting chain:
```bash
nft list ruleset | grep 5001
# Expected nftables matching rule containing:
# iifname "eth4" ip protocol udp udp dport 5001 meta mark set meta mark | 0x00032000 counter packets 0 bytes 0 accept comment "QosBrIngressClass100"
# Note: since Protocol=17 (UDP) is set, the implementation emits an explicit "ip protocol udp" match
# alongside a protocol-aware "udp dport" match, rather than the generic transport-header "th dport" match.
# nft's canonical display keeps the "ip protocol udp" term rather than folding it away.
```

### 6. Create a Second Classification to Verify Rule Ordering
```bash
ubus-cli "QoS.Classification.+{
    Enable=true,
    Interface=\"eth4\",
    Protocol=6,
    DestPort=80,
    DSCPMark=10,
    Order=50,
    X_BROADCOM_COM_ClassKey=50,
    X_BROADCOM_COM_ClassQueue=\"Device.QoS.Queue.eth4-queue1\",
    Alias=\"TCP-HTTP\"
}"
```

Because `TCP-HTTP` (Order=50) has a lower Order than `UDP-EF` (Order=100), the HTTP rule should be inserted BEFORE the UDP-EF rule in the nftables chain.

Verify order in nftables Prerouting chain:
```bash
nft -a list chain bridge br_nat Prerouting
```
**Expected Output:**
The rule with `dport 80` (HTTP) should appear *before* the rule with `dport 5001` (UDP) in the output (higher in the list).

### 7. Modify Parameters (Order & DSCPMark)
Change `UDP-EF` Order to `20` so that it moves to the top (executed first):
```bash
ubus-cli "QoS.Classification.UDP-EF.{Order=20, DSCPMark=40}"
```

Verify updated order and parameter:
1. Check UBUS:
```bash
ubus-cli QoS.Classification.UDP-EF.?
# Expected: "Order" is 20, "DSCPMark" is 40
```

2. Check nftables Prerouting chain:
```bash
nft -a list chain bridge br_nat Prerouting
```
**Expected Output:**
The rule with `dport 5001` (UDP) should now appear *before* the rule with `dport 80` (HTTP).

3. Check DSCPMark action in bridge egress:
```bash
nft list ruleset | grep QosBrEgressMark100
```
**Expected Output (matches updated DSCPMark = 40, which is 0x28 in hex):**
`ip dscp set cs5 counter continue`
Note: `nft` displays well-known DSCP values using their named class (`cs5` = `0x28` = decimal `40`) rather than raw hex.

### 8. Verify Class Rate limit (TC HTB Integration)
Modify `UDP-EF` to apply a specific limit of `5000` kbps:
```bash
ubus-cli QoS.Classification.UDP-EF.X_BROADCOM_COM_ClassRate=5000
```

Verify tc configuration on `eth4`:
```bash
tc class show dev eth4
# Expected tc class matching the class limit config
```

### 9. Verify Reboot Persistence (MDM & nftables Persistence)
Keep `UDP-EF` and `TCP-HTTP` configured and enabled.
1. Reboot the CPE:
```bash
reboot
```
Wait 60-90 seconds for the device to boot completely.

2. Verify UBUS Objects are restored and active:
```bash
ubus-cli QoS.Queue.eth4-queue1.?
# Expected: "Status" is "Enabled"

ubus-cli QoS.Classification.UDP-EF.?
# Expected: "Status" is "Enabled", "Order" is 20, "DSCPMark" is 40

ubus-cli QoS.Classification.TCP-HTTP.?
# Expected: "Status" is "Enabled", "Order" is 50, "DSCPMark" is 10
```

3. Verify nftables rules are successfully re-applied with the correct ordering:
```bash
nft -a list chain bridge br_nat Prerouting
```
**Expected Output:**
The rule for UDP 5001 (Order=20) must appear *before* the rule for TCP 80 (Order=50).
```text
table bridge br_nat {
        chain Prerouting { # handle 2
                type filter hook prerouting priority mangle; policy accept;
                iifname "eth4" ip protocol udp udp dport 5001 meta mark set meta mark | 0x00032000 counter packets 0 bytes 0 accept comment "QosBrIngressClass100" # handle 45
                iifname "eth4" ip protocol tcp tcp dport 80 meta mark set meta mark | 0x00019000 counter packets 0 bytes 0 accept comment "QosBrIngressClass50" # handle 46
        }
}
```
Note: as in Step 5/6, since Protocol is set (17=UDP, 6=TCP) the implementation emits an explicit `ip protocol udp`/`ip protocol tcp` match alongside a protocol-aware `udp dport`/`tcp dport` match, rather than the generic `th dport` match.

### 10. Delete Classification Instances
```bash
ubus-cli QoS.Classification.UDP-EF.-
ubus-cli QoS.Classification.TCP-HTTP.-
```

### 11. Verify Deletion
```bash
ubus-cli QoS.Classification.UDP-EF.?
# Expected: ERROR: get QoS.Classification.UDP-EF. failed (2 - object not found)

ubus-cli QoS.Classification.TCP-HTTP.?
# Expected: ERROR: get QoS.Classification.TCP-HTTP. failed (2 - object not found)
```

Verify nftables rules are completely cleaned up:
```bash
nft list ruleset | grep -E "QosBrIngressClass100|QosBrIngressClass50"
# Expected: Empty output (no matching rules)
# Note: a raw "grep -E '5001|80'" also matches unrelated hex mark values (e.g. 0x0007f800
# contains the substring "80"), so match on the classification comment tags instead.
```

Also delete the target queue:
```bash
ubus-cli QoS.Queue.eth4-queue1.-
```

### 12. Comprehensive Parameter Validation (All ODL Parameters)

This test covers all available parameters in the `QoS.Classification` ODL by configuring them across several specialized instances.

**Prerequisite:** Step 11 deleted `QoS.Queue.eth4-queue1`, but the instances below reference `Device.QoS.Queue.eth4-queue1` via `X_BROADCOM_COM_ClassQueue`. Recreate the queue first:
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

#### A. Create IPv4 Multi-Criterion Instance
Configure multiple L3/L4 properties, including ranges and exclusions (negation), on a single instance:

```bash
ubus-cli "QoS.Classification.+{
    Enable=true,
    Interface=\"eth4\",
    EtherType=2048,
    EtherTypeExclude=false,
    Protocol=17,
    ProtocolExclude=false,
    SourceIP=\"192.168.1.100\",
    SourceMask=\"255.255.255.255\",
    SourceIPExclude=true,
    DestIP=\"8.8.8.8\",
    DestMask=\"255.255.255.255\",
    DestIPExclude=false,
    SourcePort=10000,
    SourcePortRangeMax=10100,
    SourcePortExclude=false,
    DestPort=53,
    DestPortExclude=true,
    DSCPCheck=46,
    DSCPExclude=false,
    DSCPMark=40,
    Order=110,
    X_BROADCOM_COM_ClassKey=110,
    X_BROADCOM_COM_ClassQueue=\"Device.QoS.Queue.eth4-queue1\",
    Alias=\"IPv4-Comp\"
}"
```

Verify the nftables rule generated:
```bash
nft list ruleset | grep QosBrIngressClass110
```
**Expected Output contains:**
`iifname "eth4" ip protocol udp ip saddr != 192.168.1.100 ip daddr 8.8.8.8 udp sport 10000-10100 udp dport != 53 ip dscp ef`
Note: `nft list ruleset` canonicalizes redundant matches for display — `meta protocol 0x800` is dropped as implied by the `ip` match context, and `th sport/dport` is automatically simplified into the named `udp sport`/`udp dport` shorthand once the protocol is known. However, the explicit `ip protocol udp` match itself is retained in the display (verified directly: manually adding `meta protocol 0x800 ip protocol 17 th dport N` to this table is displayed back as `ip protocol udp ... udp dport N`, not just `udp dport N`). This is an nftables display behavior, not a functional difference — the compiled rule still matches the same packets. `ip dscp 0x2e` is likewise displayed as the named class `ef` (both = DSCP 46).

#### B. Create L2 MAC-address Classification Instance
Verify Ethernet-level MAC and MAC mask filtering (including exclusion):

```bash
ubus-cli "QoS.Classification.+{
    Enable=true,
    Interface=\"eth4\",
    SourceMACAddress=\"00:11:22:33:44:55\",
    SourceMACMask=\"ff:ff:ff:ff:ff:ff\",
    SourceMACExclude=false,
    DestMACAddress=\"00:aa:bb:cc:dd:ee\",
    DestMACExclude=true,
    Order=120,
    X_BROADCOM_COM_ClassKey=120,
    X_BROADCOM_COM_ClassQueue=\"Device.QoS.Queue.eth4-queue1\",
    Alias=\"L2-MAC\"
}"
```

Verify the nftables rule generated:
```bash
nft list ruleset | grep QosBrIngressClass120
```
**Expected Output contains:**
`iifname "eth4" ether saddr 00:11:22:33:44:55 ether daddr != 00:aa:bb:cc:dd:ee`

#### C. Create IPv6 + ICMPv6 Classification Instance
Verify IPv6 network filters and ICMPv6-specific parameters (type and code):

```bash
ubus-cli "QoS.Classification.+{
    Enable=true,
    Interface=\"eth4\",
    EtherType=34525,
    Protocol=58,
    ICMPv6Type=128,
    ICMPv6Code=0,
    ICMPv6TypeCodeExclude=false,
    Order=130,
    X_BROADCOM_COM_ClassKey=130,
    X_BROADCOM_COM_ClassQueue=\"Device.QoS.Queue.eth4-queue1\",
    Alias=\"IPv6-ICMP\"
}"
```

Verify the nftables rule generated:
```bash
nft list ruleset | grep QosBrIngressClass130
```
**Expected Output contains:**
`iifname "eth4" ip6 nexthdr ipv6-icmp icmpv6 type echo-request icmpv6 code 0`
Note: as with 12.A, `nft` canonicalizes the redundant `meta protocol 0x86dd` (EtherType=IPv6) match away for display since `icmpv6 type/code` already implies it, but the explicit `ip6 nexthdr ipv6-icmp` (Protocol=ICMPv6) match is retained in the display. `icmpv6 type 128` is displayed by its named form `echo-request`.

#### D. Create VLAN 802.1Q PCP Classification Instance
Verify matching on 802.1Q PCP priorities:

```bash
ubus-cli "QoS.Classification.+{
    Enable=true,
    Interface=\"eth4\",
    EtherType=33024,
    EthernetPriorityCheck=5,
    EthernetPriorityExclude=false,
    EthernetPriorityMark=4,
    Order=140,
    X_BROADCOM_COM_ClassKey=140,
    X_BROADCOM_COM_ClassQueue=\"Device.QoS.Queue.eth4-queue1\",
    Alias=\"VLAN-PCP\"
}"
```

Verify the nftables rule generated:
```bash
nft list ruleset | grep QosBrIngressClass140
```
**Expected Output contains:**
`vlan pcp 5`

#### E. Cleanup Comprehensive Test Instances
```bash
ubus-cli QoS.Classification.IPv4-Comp.-
ubus-cli QoS.Classification.L2-MAC.-
ubus-cli QoS.Classification.IPv6-ICMP.-
ubus-cli QoS.Classification.VLAN-PCP.-
```

Also delete the target queue created in the Step 12 prerequisite, so the module is left in a clean state:
```bash
ubus-cli QoS.Queue.eth4-queue1.-
```

> **Note**: cascade-delete behavior — a `Classification` being auto-deleted when the `Queue` or `Policer` it
> references is removed — is covered in the tests of the triggering object: see `03-queue-test.md` (Queue
> deletion) and `04-policer-test.md` (Policer deletion). It is intentionally not repeated here.

---

## Common Issues
- **Status stays "Disabled" after Enable=true**: Ensure the referenced `X_BROADCOM_COM_ClassQueue` path points to an *enabled* Queue instance.
- **Nftables rule is missing**: Verify that the ingress/egress interface names are resolved correctly to dynamic linux interfaces (e.g. `eth4`).
