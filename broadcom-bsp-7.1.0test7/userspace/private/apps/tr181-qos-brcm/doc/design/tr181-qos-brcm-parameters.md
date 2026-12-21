# Neo BDK TR-181 QoS ODL Parameter Definitions & Validation Constraints
　
This document lists all definitions, parameters, and constraints of the Neo BDK QoS ODL module. Each table includes the parameter name, data type, default value, attributes, and validation constraints.

---

## 1. Global Object: `QoS`
Defined in `tr181-qos-brcm_definition.odl`. This acts as the global control object for the QoS service.

| Parameter | Type | Default | Attributes | Description & Constraints |
| :--- | :--- | :--- | :--- | :--- |
| **Enable** | `bool` | `true` | %persistent | Enables or disables the global QoS module. |
| **DefaultDSCPMark** | `int32` | `-1` | %persistent | Global default DSCP mark value. `-1` means no change; `-2` (AUTO_MARK) automatically derives DSCP from the 802.1p priority instead of a fixed value; `0-63` applies that fixed DSCP value. |
| **MaxQueueEntries** | `uint32` | `1000000` | %read-only | Maximum supported Queue instances. |
| **MaxClassificationEntries** | `uint32` | `256` | %read-only | Maximum supported Classification instances. |
| **MaxShaperEntries** | `uint32` | `64` | %read-only | Maximum supported Shaper instances. |
| **MaxPolicerEntries** | `uint32` | `256` | %read-only | Maximum supported Policer instances. |
| **QueueNumberOfEntries** | `uint32` | `0` | %read-only | Number of configured Queue instances. |
| **ClassificationNumberOfEntries** | `uint32` | `0` | %read-only | Number of configured Classification instances. |
| **ShaperNumberOfEntries** | `uint32` | `0` | %read-only | Number of configured Shaper instances. |
| **PolicerNumberOfEntries** | `uint32` | `0` | %read-only | Number of configured Policer instances. |
| **QueueStatsNumberOfEntries** | `uint32` | `0` | %read-only | Number of configured QueueStats instances. |

---

## 2. Classification Object: `QoS.Classification.{i}.`
Defined in `tr181-qos-brcm-classification.odl`. Manages multi-dimensional L2/L3/L4 packet criteria matching and actions.

| Parameter | Type | Default | Attributes | Description & Constraints |
| :--- | :--- | :--- | :--- | :--- |
| **Enable** | `bool` | `false` | %persistent | Enables or disables this classification rule. |
| **Status** | `string` | `"Disabled"`| %read-only | Current rule status. Allowed values: `"Enabled"`, `"Disabled"`, `"Error"`. |
| **Alias** | `string` | `""` | %persistent %unique %key | Unique alias for this instance. Max length 64 characters. |
| **Order** | `int32` | `0` | %persistent | Rule evaluation precedence. Lower values have higher priority and are placed earlier in netfilter chain. |
| **Interface** | `string` | `""` | %persistent | Ingress interface to match (e.g., `eth4`). Also accepts the special keywords `"Local"`, `"LAN"`, `"WAN"`, which bypass normal interface-name resolution. Max length 256 characters. |
| **EtherType** | `int32` | `-1` | %persistent | Ethernet frame type to match. -1 means unused. Common values: IPv4 (`0x0800`), IPv6 (`0x86DD`), 802.1Q (`0x8100`). |
| **EtherTypeExclude** | `bool` | `false` | %persistent | Negates the EtherType match if set to true. |
| **DestIP** | `string` | `""` | %persistent | Destination L3 IP address (supports IPv4/IPv6). Max length 45 characters. |
| **DestMask** | `string` | `""` | %persistent | Destination IP subnet mask. Max length 49 characters. |
| **DestIPExclude** | `bool` | `false` | %persistent | Negates the Destination L3 IP address match if set to true. |
| **SourceIP** | `string` | `""` | %persistent | Source L3 IP address (supports IPv4/IPv6). Max length 45 characters. |
| **SourceMask** | `string` | `""` | %persistent | Source IP subnet mask. Max length 49 characters. |
| **SourceIPExclude** | `bool` | `false` | %persistent | Negates the Source L3 IP address match if set to true. |
| **Protocol** | `int32` | `-1` | %persistent | IP Protocol type field to match (e.g., TCP `6`, UDP `17`, ICMPv6 `58`). -1 means unused. |
| **ProtocolExclude** | `bool` | `false` | %persistent | Negates the IP Protocol type match if set to true. |
| **ICMPv6Type** | `int32` | `-1` | %persistent | ICMPv6 Type to match (e.g., echo-request `128`). -1 means unused. |
| **ICMPv6Code** | `int32` | `-1` | %persistent | ICMPv6 Code to match. -1 means unused. |
| **ICMPv6TypeCodeExclude**| `bool` | `false` | %persistent | Negates the ICMPv6 Type and Code match if set to true. |
| **DestPort** | `int32` | `-1` | %persistent | Destination L4 Port. -1 means unused. |
| **DestPortRangeMax** | `int32` | `-1` | %persistent | Maximum destination L4 Port range boundary. Unused if -1. |
| **DestPortExclude** | `bool` | `false` | %persistent | Negates the Destination L4 Port match if set to true. |
| **SourcePort** | `int32` | `-1` | %persistent | Source L4 Port. -1 means unused. |
| **SourcePortRangeMax** | `int32` | `-1` | %persistent | Maximum source L4 Port range boundary. Unused if -1. |
| **SourcePortExclude** | `bool` | `false` | %persistent | Negates the Source L4 Port match if set to true. |
| **SourceMACAddress** | `string` | `""` | %persistent | Source L2 MAC address (17-char string, e.g., 00:11:22:33:44:55). |
| **SourceMACMask** | `string` | `""` | %persistent | Source MAC bitmask (17-char string, e.g., ff:ff:ff:ff:ff:ff). |
| **SourceMACExclude** | `bool` | `false` | %persistent | Negates the Source L2 MAC address match if set to true. |
| **DestMACAddress** | `string` | `""` | %persistent | Destination L2 MAC address (17-char string, e.g., 00:aa:bb:c0:dd:ee). |
| **DestMACMask** | `string` | `""` | %persistent | Destination MAC bitmask (17-char string, e.g., ff:ff:ff:ff:ff:ff). |
| **DestMACExclude** | `bool` | `false` | %persistent | Negates the Destination L2 MAC address match if set to true. |
| **DSCPCheck** | `int32` | `-1` | %persistent | Matches IP DSCP field values (0-63). Unused if -1. |
| **DSCPExclude** | `bool` | `false` | %persistent | Negates the IP DSCP match if set to true. |
| **DSCPMark** | `int32` | `-1` | %persistent | Remarks the packet's DSCP field with this value. `-1` means unchanged; `-2` (AUTO_MARK) derives DSCP from the 802.1p priority instead of a fixed value; `0-63` applies that fixed DSCP value upon match. |
| **EthernetPriorityCheck**| `int32` | `-1` | %persistent | Matches 802.1D/802.1Q Ethernet Priority (PCP 0-7). Unused if -1. |
| **EthernetPriorityExclude**| `bool`| `false` | %persistent | Negates the 802.1D/802.1Q Ethernet Priority match if set to true. |
| **EthernetPriorityMark** | `int32` | `-1` | %persistent | Remarks the packet's PCP value with this priority (0-7) upon match. Unchanged if -1. |
| **Policer**| `string`| `""`| %persistent | Bound Policer instance TR-181 path (e.g., "Device.QoS.Policer.1"). Empty means no traffic policing action. |
| **X_BROADCOM_COM_ClassKey**| `uint32`| `0` | %persistent | Broadcom proprietary unique integer index used to generate hardware Flow IDs. |
| **X_BROADCOM_COM_ClassQueue**| `string`| `""` | %persistent | Bound Queue instance TR-181 path (e.g., "Device.QoS.Queue.1"). Empty means no queue assignment. |
| **X_BROADCOM_COM_EgressInterface**| `string`| `""`| %persistent| Egress interface constraint. The rule is valid only for packets leaving this interface. Max length 256. |
| **X_BROADCOM_COM_VlanIdTag**| `int32`| `-1` | %persistent | Forced outbound VLAN ID tag. -1 means unchanged. |
| **X_BROADCOM_COM_ClassRate**| `int32` | `-1` | %persistent | Broadcom hardware classification rate limiting constraint, in kbps. -1 means unlimited. |

---

## 3. Queue Object: `QoS.Queue.{i}.`
Defined in `tr181-qos-brcm-queue.odl`. Manages Broadcom physical/virtual egress queues bound to selected L2 interfaces.

| Parameter | Type | Default | Attributes | Description & Constraints |
| :--- | :--- | :--- | :--- | :--- |
| **Enable** | `bool` | `false` | %persistent | Enables or disables this hardware queue. |
| **Status** | `string` | `"Disabled"`| %read-only | Current runtime queue status. Options: `"Enabled"`, `"Disabled"`, `"Pending"` (link is down; queue is waiting to be configured on link-up), `"Error"`. |
| **Alias** | `string` | `""` | %persistent %unique %key | Unique alias for this queue instance. Max length 64 characters. |
| **Interface** | `string` | `""` | %persistent | Interface name to which this queue is attached (e.g., `eth4`). Max length 256 characters. |
| **Precedence** | `uint32` | `1` | %persistent | Queue dispatching priority precedence level. Usually, 1 represents the highest priority. |
| **Weight** | `uint32` | `0` | %persistent | Weight allocated to this queue when using WRR or WFQ scheduling algorithms. |
| **SchedulerAlgorithm** | `string` | `"SP"` | %persistent | Queue scheduling algorithm. Allowed values: `"SP"` (Strict Priority), `"WRR"`, `"WFQ"`. |
| **ShapingRate** | `int32` | `-1` | %persistent | Maximum queue rate limitation, in kbps. -1 means unlimited (disabled shaper). |
| **ShapingBurstSize** | `uint32` | `0` | %persistent | Maximum queue rate token bucket burst size, in bytes. |
| **AssuredRate** | `int32` | `-1` | %persistent | Guaranteed queue minimum bandwidth bit rate (assured rate), in kbps. Unrestricted if -1. |
| **X_BROADCOM_COM_QueueId** | `uint32` | `0` | %persistent | Attached Broadcom chip physical hardware queue ID (commonly 1 to 8). |
| **X_BROADCOM_COM_DslLatency**| `int32` | `0` | %persistent | DSL specific latency path binding (`0` for Path 0, `1` for Path 1). |
| **X_BROADCOM_COM_PtmPriority**| `int32` | `1` | %persistent | DSL PTM cell priority flag. |

---

## 4. Policer Object: `QoS.Policer.{i}.`
Defined in `tr181-qos-brcm-policer.odl`. Implements Token Bucket algorithm filtering to meter traffic speeds and drop or remark excess packets.

| Parameter | Type | Default | Attributes | Description & Constraints |
| :--- | :--- | :--- | :--- | :--- |
| **Enable** | `bool` | `false` | %persistent | Enables or disables this traffic policer. |
| **Status** | `string` | `"Disabled"`| %read-only | Policer active status. Options: `"Enabled"`, `"Disabled"`, `"Error"`. |
| **Alias** | `string` | `""` | %persistent %unique %key | Unique alias for this Policer instance. Max length 64 characters. |
| **CommittedRate** | `uint32` | `0` | %persistent | Committed Information Rate (CIR), in kbps. |
| **CommittedBurstSize** | `uint32` | `0` | %persistent | Committed Burst Size (CBS), in bytes. |
| **ExcessBurstSize** | `uint32` | `0` | %persistent | Excess Burst Size (EBS), in bytes. |
| **PeakRate** | `uint32` | `0` | %persistent | Peak Information Rate (PIR), in kbps. |
| **PeakBurstSize** | `uint32` | `0` | %persistent | Peak Burst Size (PBS), in bytes. |
| **MeterType** | `string` | `"SimpleTokenBucket"`| %persistent | Bandwidth metering algorithm. Options: `"SimpleTokenBucket"`, `"SingleRateThreeColor"`, `"TwoRateThreeColor"`. |
| **ConformingAction** | `string` | `"Null"` | %persistent | Processing action for traffic within CIR. Options: `"Null"`, `"Drop"`, `"Mark"`. |
| **PartialConformingAction**| `string` | `"Drop"` | %persistent | Processing action for traffic exceeding CIR but under PIR. Options: `"Null"`, `"Drop"`, `"Mark"`. |
| **NonConformingAction** | `string` | `"Drop"` | %persistent | Processing action for traffic exceeding PIR (non-conforming). Default is `"Drop"`. |

---

## 5. Shaper Object: `QoS.Shaper.{i}.`
Defined in `tr181-qos-brcm-shaper.odl`. Manages total outbound traffic speed shaping on specific interfaces.

| Parameter | Type | Default | Attributes | Description & Constraints |
| :--- | :--- | :--- | :--- | :--- |
| **Enable** | `bool` | `false` | %persistent | Enables or disables this interface shaper. |
| **Status** | `string` | `"Disabled"`| %read-only | Current active status: `"Enabled"`, `"Disabled"`, `"Error"`. |
| **Alias** | `string` | `""` | %persistent %unique %key | Unique alias for this Shaper instance. Max length 64 characters. |
| **Interface** | `string` | `""` | %persistent | Target interface to shape (e.g., `eth4`, `wan`). Max length 256 characters. |
| **ShapingRate** | `int32` | `-1` | %persistent | Shaped rate limit, in kbps. -1 means unlimited. |
| **ShapingBurstSize** | `uint32` | `0` | %persistent | Maximum burst size allowed by the shaper, in bytes. |

---

## 6. Queue Stats Object: `QoS.QueueStats.{i}.`
Defined in `tr181-qos-brcm-queuestats.odl`. Provides TR-181 standard multi-instance queue performance counters monitoring.

| Parameter | Type | Default | Attributes | Description & Constraints |
| :--- | :--- | :--- | :--- | :--- |
| **Enable** | `bool` | `false` | %persistent | Enables or disables this standalone queue statistics monitor. |
| **Status** | `string` | `"Disabled"`| %read-only | Statistics monitor status. Options: `"Enabled"`, `"Disabled"`, `"Error"`. |
| **Alias** | `string` | `""` | %persistent %unique %key | Unique alias for this stats instance. Max length 64. |
| **Queue** | `string` | `""` | %persistent | Full object path of the monitored `QoS.Queue.{i}.` (e.g., `Device.QoS.Queue.1.`). Max length 256. |
| **Interface** | `string` | `""` | %persistent | Outbound interface name attached to the monitored queue (e.g., `eth4`). Max length 256. |
| **OutputPackets** | `uint64` | `0` | %read-only | Cumulative successfully sent packets. |
| **OutputBytes** | `uint64` | `0` | %read-only | Cumulative successfully sent bytes. |
| **DroppedPackets** | `uint64` | `0` | %read-only | Cumulative dropped packets. |
| **DroppedBytes** | `uint64` | `0` | %read-only | Cumulative dropped bytes. |
| **QueueOccupancyPackets**| `uint32` | `0` | %read-only | Current queue packet depth. |
| **QueueOccupancyPercentage**| `uint32`| `0` | %read-only | Current queue usage percentage. |
