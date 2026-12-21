# Neo BDK QoS: tr181-qos-brcm Architecture
　

---

## 1. Overview

`tr181-qos-brcm` is the standalone, Ambiorix-based QoS module for Neo BDK. It migrates all QoS functionality from the legacy BDK QoS into a modular, ODL-defined service. It manages schedulers, shapers, queues, classifications, policers, and queue statistics across Ethernet, DSL, PON, and WiFi interfaces.

### 1.1 Design Goals

* **Complete QoS Migration**: Fully decouples QoS logic from legacy BDK QoS.
* **Pure Ambiorix Architecture**: Utilizes ODL-based data models and communicates via UBUS.
* **Hardware Queue Control**: Integrates with `tmctl` for hardware-level queue, shaper, and statistics management.
* **Pluggable Netfilter/TC Backend**: Supports `nftables`, `ebtables`, `iptables`, and `tc` (Traffic Control) for classification, rate-limiting, and software policing.
* **Unified Interface**: Provides a consistent management layer for Ethernet, DSL, PON, and WiFi queues.

---

## 2. System Architecture

### 2.1 Neo BDK QoS Architecture

```mermaid
flowchart TB
    subgraph QoSNeo["tr181-qos-brcm"]
        subgraph DataModel["Data Model Layer"]
            QoSODL[("[ODL]<br/>QoS")]
            QueueODL[("[ODL]<br/>QoS.Queue")]
            ClassODL[("[ODL]<br/>QoS.Classification")]
            ShaperODL[("[ODL]<br/>QoS.Shaper")]
            PolicerODL[("[ODL]<br/>QoS.Policer")]
            QueueStatsODL[("[ODL]<br/>QoS.QueueStats")]
        end
        
        subgraph CallbackLayer["Callback & Management Layer"]
            QueueCB["Queue Manager<br/>(qos_queue.c)"]
            ClassCB["Classification & WMM<br/>(qos_classification.c)"]
            ShaperCB["Shaper Manager<br/>(qos_shaper.c)"]
            PolicerCB["Policer Manager<br/>(qos_policer.c)"]
            QueueStatsCB["QueueStats Manager<br/>(qos_queuestats.c)"]
        end
        
        subgraph HAL["Hardware Abstraction Layer"]
            TmctlWrap["tmctl Wrapper<br/>(qos_tmctl.c)"]
            NfBackend["Netfilter Backend<br/>(qos_netfilter.c)"]
        end
        
        subgraph HW["Hardware / Linux Kernel Interface"]
            Tmctl["tmctl"]
            NFTables["nftables"]
            EBTables["ebtables"]
            IPTables["iptables"]
            TC["tc (Traffic Control)"]
        end
    end
    
    subgraph External["External Access"]
        direction LR
        WebGUI["WebGUI"] ~~~ CWMP["CWMP"] ~~~ CLI["UBUS CLI"] ~~~ tr181wifi["tr181-wifi"] ~~~ OtherModules["Other Neo BDK modules"]
    end

    External -->|"UBUS"| DataModel
    
    QueueODL --> QueueCB
    ClassODL --> ClassCB
    ShaperODL --> ShaperCB
    PolicerODL --> PolicerCB
    QueueStatsODL --> QueueStatsCB
    
    QueueCB --> TmctlWrap
    ShaperCB --> TmctlWrap
    QueueStatsCB --> TmctlWrap
    TmctlWrap --> Tmctl
    
    ClassCB --> NfBackend
    PolicerCB --> NfBackend
    NfBackend --> NFTables
    NfBackend --> EBTables
    NfBackend --> IPTables
    NfBackend --> TC

    classDef odlStyle fill:#f0f4e8,stroke:#8fa876,stroke-width:2px,color:#4a5d3a
    classDef cbStyle fill:#faf5eb,stroke:#c9a962,stroke-width:2px,color:#6b5a2f
    classDef halStyle fill:#f5eef8,stroke:#9b7bb0,stroke-width:2px,color:#5a4366
    classDef hwStyle fill:#f8f0f0,stroke:#b08a8a,stroke-width:2px,color:#5c4444
    classDef extStyle fill:#e0f2f7,stroke:#6ba3b8,stroke-width:2px,color:#2d5468

    class QoSODL,QueueODL,ClassODL,ShaperODL,PolicerODL,QueueStatsODL odlStyle
    class QueueCB,ClassCB,ShaperCB,PolicerCB,QueueStatsCB cbStyle
    class TmctlWrap,NfBackend halStyle
    class Tmctl,NFTables,EBTables,IPTables,TC hwStyle
    class WebGUI,CWMP,CLI,tr181wifi,OtherModules extStyle
```

### 2.2 Component Responsibilities

| Component | Responsibility |
|-----------|----------------|
| **Data Model Layer** | Modular ODL-based TR-181 Device.QoS namespace (8 ODL files, plus a factory-defaults ODL). |
| **Callback & Management Layer** | Processes action and event callbacks for data model operations. |
| **Hardware Abstraction Layer** | Hardware abstraction for `tmctl`, Netfilter (`nftables`/`ebtables`/`iptables`), and `tc`. |

---

## 3. Data Model Design

### 3.1 TR-181 QoS Objects

```mermaid
classDiagram
    class DeviceQoS {
        +Enable : bool
        +DefaultDSCPMark : int
        +MaxQueueEntries : uint
        +MaxClassificationEntries : uint
        +MaxShaperEntries : uint
        +MaxPolicerEntries : uint
        +ClassificationNumberOfEntries : uint
        +QueueNumberOfEntries : uint
        +ShaperNumberOfEntries : uint
        +PolicerNumberOfEntries : uint
        +QueueStatsNumberOfEntries : uint
    }
    
    class QoSQueue {
        +Enable : bool
        +Status : string
        +Interface : string
        +Precedence : uint
        +Weight : uint
        +SchedulerAlgorithm : string
        +ShapingRate : int
        +ShapingBurstSize : uint
        +AssuredRate : int
        +X_BROADCOM_COM_QueueId : uint
        +X_BROADCOM_COM_DslLatency : int
        +X_BROADCOM_COM_PtmPriority : int
    }
    
    class QoSClassification {
        +Enable : bool
        +Status : string
        +Order : int
        +Interface : string
        +DestIP : string
        +DestMask : string
        +SourceIP : string
        +SourceMask : string
        +Protocol : int
        +DestPort : int
        +SourcePort : int
        +DSCPCheck : int
        +DSCPMark : int
        +EthernetPriorityMark : int
        +Policer : string
        +X_BROADCOM_COM_ClassKey : uint
        +X_BROADCOM_COM_ClassQueue : string
        +X_BROADCOM_COM_EgressInterface : string
        +X_BROADCOM_COM_VlanIdTag : int
        +X_BROADCOM_COM_ClassRate : int
    }
    
    class QoSShaper {
        +Enable : bool
        +Status : string
        +Interface : string
        +ShapingRate : int
        +ShapingBurstSize : uint
    }
    
    class QoSPolicer {
        +Enable : bool
        +CommittedRate : uint
        +CommittedBurstSize : uint
        +ExcessBurstSize : uint
        +PeakRate : uint
        +PeakBurstSize : uint
        +MeterType : string
        +ConformingAction : string
        +PartialConformingAction : string
        +NonConformingAction : string
    }
    
    class QoSQueueStats {
        +Enable : bool
        +Status : string
        +Queue : string
        +Interface : string
        +OutputPackets : uint
        +OutputBytes : uint
        +DroppedPackets : uint
        +DroppedBytes : uint
        +QueueOccupancyPackets : uint
        +QueueOccupancyPercentage : uint
    }
    
    DeviceQoS "1" --> "*" QoSQueue
    DeviceQoS "1" --> "*" QoSClassification
    DeviceQoS "1" --> "*" QoSShaper
    DeviceQoS "1" --> "*" QoSPolicer
    DeviceQoS "1" --> "*" QoSQueueStats
    QoSClassification --> QoSQueue : references via X_BROADCOM_COM_ClassQueue
    QoSClassification --> QoSPolicer : references via Policer
    QoSQueueStats --> QoSQueue : references via Queue
```

---

## 4. Implementation Design

### 4.1 Source Code Structure

```
userspace/private/apps/tr181-qos-brcm/
├── BcmManifest.yaml                      # BDK manifest
├── Bcmbuild.mk                           # BDK build configuration
├── Makefile                              # Development makefile
├── Makefile.fullsrc                      # Full source build rules
├── autodetect                            # BDK modular build conditions
├── src/
│   ├── qos_main.c                        # Main entry point, event subscription
│   ├── qos_queue.c                       # Queue management, default auto-creation
│   ├── qos_classification.c              # Classification management & WMM marking
│   ├── qos_shaper.c                      # Shaper management
│   ├── qos_policer.c                     # Policer management
│   ├── qos_queuestats.c                  # Queue statistics
│   ├── qos_tmctl.c                       # tmctl wrapper
│   ├── qos_netfilter.c                   # Netfilter/tc backend
│   └── qos_utils.c                       # Data model utilities
├── include_priv/
│   ├── qos_queue.h                       # Queue declarations
│   ├── qos_classification.h              # Classification declarations
│   ├── qos_shaper.h                      # Shaper declarations
│   ├── qos_policer.h                     # Policer declarations
│   ├── qos_queuestats.h                  # QueueStats declarations
│   ├── qos_tmctl.h                       # tmctl wrapper API
│   ├── qos_netfilter.h                   # Netfilter backend API + SKBMARK macros
│   └── qos_utils.h                       # Data model utility API
├── odl/
│   ├── tr181-qos-brcm.odl                # Main entry
│   ├── tr181-qos-brcm_mapping.odl        # Proxy mapping: Device.QoS → QoS
│   ├── tr181-qos-brcm_definition.odl     # Root QoS object
│   ├── tr181-qos-brcm-queue.odl          # Queue object
│   ├── tr181-qos-brcm-classification.odl # Classification object
│   ├── tr181-qos-brcm-shaper.odl         # Shaper object
│   ├── tr181-qos-brcm-policer.odl        # Policer object
│   ├── tr181-qos-brcm-queuestats.odl     # QueueStats object
│   └── defaults.d/
│       └── tr181-qos-brcm_defaults.odl   # Fallback defaults when no saved config exists
├── doc/
│   ├── design/                           # Architecture & parameter design docs
│   └── testplan/                         # Per-module test plans
└── scripts/
    └── tr181-qos-brcm.sh                 # Start/stop script
```

### 4.2 Module Architecture

* **qos-main** (`qos_main.c`): Plugin entry point. Handles startup/shutdown and subscribes to physical/link-layer status events (XTM, PON, Ethernet).
* **qos-queue** (`qos_queue.c`): Manages Queue instances, triggers `tmctl` configuration, and handles default Ethernet queue auto-creation.
* **qos-classification** (`qos_classification.c`): Manages classification rules, handles the 5-phase reconfiguration flow, and installs wildcard WMM rules.
* **qos-shaper** (`qos_shaper.c`): Manages Port Shaper instances on Ethernet interfaces.
* **qos-policer** (`qos_policer.c`): Manages traffic policing (HW policing via `tmctl` or SW policing via `tc dsmark`).
* **qos-queuestats** (`qos_queuestats.c`): Collects queue statistics via `tmctl`.
* **qos-tmctl** (`qos_tmctl.c`): Wrapper around the Broadcom `tmctl` library, compiled in via the `SUPPORT_TMCTL` build flag.
* **qos-netfilter** (`qos_netfilter.c`): Low-level backend implementing Netfilter rules, default policies, VLAN tagging, rate-limiting, and software policing.
* **qos-utils** (`qos_utils.c`): Data model helper functions (e.g., path-to-interface resolution).

### 4.3 WiFi Integration

* **Queue Management**: `tr181-wifi` dynamically creates WiFi Queue instances in the `tr181-qos-brcm` namespace via UBUS. The lifecycle of these queues is managed by the WiFi stack.
* **WMM Marking**: Handled using **wildcard interface matching** (`wl+`), eliminating the need to subscribe to individual `WiFi.SSID` events.

---

## 5. Core Workflows

### 5.1 Queue Configuration Flow

```mermaid
sequenceDiagram
    participant Client as WebGUI/CWMP
    participant ODL as ODL Data Model
    participant CB as Queue Callbacks
    participant TM as qos_tmctl.c
    participant HW as tmctl library

    Client->>ODL: Create/Modify Queue
    ODL->>CB: action callback (add/set)
    CB->>CB: Validate parameters
    CB->>TM: qos_tm_queue_config()
    TM->>HW: tmctl_portTmInit() / tmctl_setQueueCfg()
    HW-->>TM: Result
    TM-->>CB: Status code
    CB->>ODL: Update Status
    ODL-->>Client: Success/Failure
```

### 5.2 Ethernet Queue Auto-Creation

```mermaid
sequenceDiagram
    participant IF as Interface Event
    participant QoS as tr181-qos-brcm
    participant ODL as ODL Data Model
    participant TM as qos_tmctl.c

    IF->>QoS: Ethernet interface up (UBUS event)
    QoS->>ODL: Check existing queues for interface
    alt No queues exist
        loop For each queue (1 to MAX_QUEUES)
            QoS->>ODL: Auto-create Queue instance
            ODL->>QoS: Instance created
            QoS->>QoS: Set default parameters (SP, precedence)
            QoS->>TM: qos_tm_queue_config()
        end
        QoS->>QoS: qos_class_reconfig_all()
    else Queues exist
        QoS->>TM: Configure existing queues
    end
```

### 5.3 Classification Reconfig Flow (5-Phase)

```mermaid
sequenceDiagram
    participant Trigger as Interface/Service Event
    participant QoS as tr181-qos-brcm
    participant ODL as Classification ODL
    participant NF as qos_netfilter.c

    Trigger->>QoS: Interface UP/DOWN or Service change
    
    Note over QoS: Phase 1: Unconfig all enabled
    QoS->>ODL: Iterate all classifications
    loop For each enabled classification
        QoS->>NF: Unconfigure Netfilter, TC, VLAN, SW Policer
        QoS->>ODL: Set Status = "Disabled"
    end
    
    Note over QoS: Phase 2: Reconfig eligible (Sorted by Order)
    QoS->>ODL: Sort and iterate classifications
    loop For each classification
        QoS->>QoS: Resolve queue and check eligibility
        alt Eligible
            QoS->>NF: Configure Netfilter, TC, VLAN, SW Policer
            QoS->>ODL: Set Status = "Enabled"
        end
    end
    
    Note over QoS: Phase 3: Default policies
    QoS->>NF: Apply system default policies (DNS, DHCP, etc.)
    
    Note over QoS: Phase 4: Default DSCP Mark
    QoS->>NF: Apply default DSCP mark rule
    
    Note over QoS: Phase 5: Flush flow cache
    QoS->>QoS: Flush flow cache (fcctl flush)
```

### 5.4 Port Shaper Configuration

```mermaid
sequenceDiagram
    participant Client as WebGUI/CWMP
    participant ODL as Shaper ODL
    participant CB as Shaper Callbacks
    participant TM as qos_tmctl.c

    Client->>ODL: Create/Modify Shaper
    ODL->>CB: action callback
    CB->>CB: Validate interface (Ethernet only)
    alt Enable shaper
        CB->>TM: qos_tm_port_shaper_config(rate, burst)
        TM-->>CB: Result
        CB->>ODL: Status = "Enabled"
    else Disable/Delete shaper
        CB->>TM: qos_tm_port_shaper_config(-1, burst)
        TM-->>CB: Result
        CB->>ODL: Status = "Disabled"
    end
```

### 5.5 Policer Architecture

```mermaid
flowchart TB
    subgraph PolicerConfig["Policer Configuration"]
        Meter["Meter Type<br/>(SimpleTokenBucket / SingleRate3Color / TwoRate3Color)"]
        Rates["Rate Parameters<br/>(CommittedRate, PeakRate, BurstSize)"]
        Actions["Actions<br/>(Conforming, PartialConforming, NonConforming)"]
    end
    
    subgraph Integration["Classification Integration"]
        Class["Classification Object"]
        Policer["Policer Reference"]
    end
    
    subgraph Enforcement["Traffic Enforcement"]
        Mark["Mark/Remark"]
        Drop["Drop"]
        Pass["Pass"]
    end

    Meter --> Rates
    Rates --> Actions
    Class --> Policer
    Policer --> Meter
    Actions --> Mark
    Actions --> Drop
    Actions --> Pass

    classDef configStyle fill:#e8f4f8,stroke:#5d9caa,stroke-width:2px,color:#2c5f6e
    classDef intStyle fill:#f0f4e8,stroke:#8fa876,stroke-width:2px,color:#4a5d3a
    classDef enfStyle fill:#faf5eb,stroke:#c9a962,stroke-width:2px,color:#6b5a2f

    class Meter,Rates,Actions configStyle
    class Class,Policer intStyle
    class Mark,Drop,Pass enfStyle
```

#### Dual Policer Implementation:
* **HW Policer**: Managed via `tmctl` library when hardware acceleration is supported.
* **SW Policer**: Implemented via `tc dsmark` and `ifb0` interface when hardware acceleration is unavailable.

> ⚠️ **CRITICAL WARNING (Hardware Acceleration Exclusion)**:
> In Broadcom platforms, once traffic enters a software-level rate-limiting or policing queue (such as `tc dsmark` on `ifb0` or `tc htb`), the corresponding network stream will **completely bypass the hardware acceleration engine** (Runner, Archer, or Hardware Forwarding Bypass). This forces all packets in that stream to be processed and forwarded by the CPU, causing a significant increase in CPU utilization and preventing the system from achieving gigabit line-rate throughput. Software-based policing and classification rate-limiting should only be used after evaluating their impact on CPU overhead and maximum throughput.

### 5.6 Queue Statistics Collection

```mermaid
sequenceDiagram
    participant Client as WebGUI/CWMP
    participant ODL as QueueStats ODL
    participant CB as Stats Callbacks
    participant TM as qos_tmctl.c
    participant HW as tmctl / tc

    Client->>ODL: Read QueueStats
    ODL->>CB: read callback
    CB->>CB: Get Queue ID & Interface name
    
    alt tmctl supported
        CB->>TM: qos_tm_get_queue_stats()
        TM->>HW: tmctl_getQueueStats()
        HW-->>TM: Statistics data
        TM-->>CB: Stats
    else tc supported
        CB->>HW: Get stats via tc
        HW-->>CB: Stats
    end
    
    CB->>ODL: Update stats fields (Packets, Bytes, Dropped)
    ODL-->>Client: Return statistics
```

---

## 6. Advanced Netfilter & Traffic Control Features

### 6.1 Default Policies

To protect control-plane traffic, the module automatically installs default prioritization rules in Netfilter:

| Service / Protocol | Match Criteria | Chain | Target Action |
|--------------------|----------------|-------|---------------|
| **DNS / DHCP relay** | UDP dport `{53, 67, 68}` | `ip_mangle` / `ip6_mangle` Output | SKBMARK → Highest Queue |
| **SNMP / RIP** | UDP sport `{161, 520}` | `ip_mangle` / `ip6_mangle` Output | SKBMARK → Highest Queue |
| **TR-069** | TCP sport `{30005}` | `ip_mangle` / `ip6_mangle` Output | SKBMARK → Highest Queue |
| **IGMP** (IPv4) | `ip protocol igmp` | `ip_mangle` Output | SKBMARK → Highest Queue |
| **MLD** (IPv6) | `icmpv6 type {mld-listener-query, mld-listener-report, mld-listener-reduction, mld2-listener-report}` | `ip6_mangle` Output | SKBMARK → Highest Queue |
| **ARP** | `ether type arp` (0x0806) | `bridge br_filter` Postrouting | SKBMARK → Highest Queue |

> **Note**: SNMP, RIP, and TR-069 are matched on **source** port (locally-originated replies/requests from the CPE), not destination port. The "Highest Queue" mark is `(XTM_QOS_LEVELS - 1)`, i.e. queue index 7.

### 6.2 Default DSCP Mark Policy

Handles `Device.QoS.DefaultDSCPMark` changes:
* **-1**: Disabled (no marking).
* **-2 (AUTO_MARK)**: Automatically maps 802.1q priority to DSCP.
* **0-63**: Applies a fixed DSCP value to all unmatched egress traffic.

### 6.3 Per-Classification Rate Limiting

When a classification rule specifies `X_BROADCOM_COM_ClassRate > 0`, the module dynamically configures a `tc` HTB (Hierarchical Token Bucket) class on the egress interface, mapping the classification's SKBMARK to the HTB class.

> ⚠️ **CRITICAL WARNING (Hardware Acceleration Exclusion)**:
> The `tc htb` path used here carries the same hardware-acceleration-bypass penalty described in section 5.5 — see that warning before enabling per-classification rate limiting.

---

## 7. WMM Marking (Wildcard Design)

The WMM implementation uses **wildcard interface matching** (`wl+`) in `ebtables` nat POSTROUTING instead of tracking individual SSID lifecycles.

```mermaid
flowchart LR
    subgraph WMM["WMM Wildcard Rules"]
        EBT["ebtables nat POSTROUTING"]
        WL["Output Interface: wl+"]
    end
    subgraph Actions["WMM Marking Action"]
        V4["IPv4 -> wmm-mark CONTINUE"]
        V6["IPv6 -> wmm-mark CONTINUE"]
        VLAN["802.1Q -> wmm-marktag vlan CONTINUE"]
    end
    EBT --> WL
    WL --> V4
    WL --> V6
    WL --> VLAN

    classDef wmmStyle fill:#e8f4f8,stroke:#5d9caa,stroke-width:2px,color:#2c5f6e
    classDef actStyle fill:#faf5eb,stroke:#c9a962,stroke-width:2px,color:#6b5a2f
    class EBT,WL wmmStyle
    class V4,V6,VLAN actStyle
```

### 7.1 Benefits of the Wildcard Approach

| Aspect | Per-SSID Tracking (Legacy BDK) | Wildcard (`wl+`) (Neo BDK) |
|--------|----------------------------|----------------------------|
| **Code Complexity** | ~400 lines | ~50 lines |
| **Event Subscription** | Required (`WiFi.SSID.`) | Not required |
| **WiFi Dependency** | High (must wait for WiFi stack) | None |
| **SSID Lifecycle** | Manual add/remove on SSID state changes | Automatic handling by kernel |
| **Rule Footprint** | $N\text{ SSIDs} \times 3\text{ rules}$ | Fixed 3 rules |
| **Startup Timing** | Deferred until WiFi is ready | Immediate during startup |

---

## 8. Event Subscription Strategy

The module subscribes to interface status events to dynamically manage queues and classification rules on state changes.

### 8.1 Event Subscriptions

| Event Source | Subscribed? | Triggered Action |
|--------------|-------------|------------------|
| **ATM.Link.Status** | ✅ YES | Configures DSL queues when link is up. |
| **PTM.Link.Status** | ✅ YES | Configures DSL queues when link is up. |
| **Optical.Interface.Status** | ✅ YES | Configures PON queues when link is up. |
| **Ethernet.Interface.Status** | ✅ YES | Triggers default queue auto-creation + reclassification. |
| **Ethernet.Link.Status** | ✅ YES | Triggers default queue auto-creation + reclassification. |
| **QoS. (dm:object-changed)** | ✅ YES | Handles `DefaultDSCPMark` changes. |
| **WiFi.SSID.Status** | ❌ NO | Not needed due to ebtables `wl+` wildcard rules. |
| **IP.Interface.Status** | ❌ NO | Netfilter rules can be installed regardless of L3 state. |

### 8.2 Event Architecture

```mermaid
flowchart TB
    subgraph External["External Events"]
        XTM["ATM.Link / PTM.Link<br/>Status Change"]
        PON["Optical.Interface<br/>Status Change"]
        ETH["Ethernet.Interface<br/>Ethernet.Link<br/>Status Change"]
    end

    subgraph QoSModule["tr181-qos-brcm"]
        EVT["Unified Event Handler<br/>qos_on_link_changed()"]
        QUEUE["Queue Manager<br/>(+ ensure_defaults)"]
        CLASS["Classification Manager<br/>(+ reconfig_all)"]
    end

    subgraph NoSubscription["No Subscription Needed"]
        WIFI["WiFi.SSID"]
        IP["IP.Interface"]
    end

    XTM -->|"Subscribe"| EVT
    PON -->|"Subscribe"| EVT
    ETH -->|"Subscribe"| EVT
    EVT -->|"Link Up"| QUEUE
    EVT -->|"Link Up"| CLASS
    
    WIFI -.->|"Not needed"| QoSModule
    IP -.->|"Not needed"| QoSModule

    classDef extStyle fill:#e8f4f8,stroke:#5d9caa,stroke-width:2px,color:#2c5f6e
    classDef qosStyle fill:#f0f4e8,stroke:#8fa876,stroke-width:2px,color:#4a5d3a
    classDef nosubStyle fill:#f8f0f0,stroke:#b08a8a,stroke-width:2px,color:#5c4444

    class XTM,PON,ETH extStyle
    class EVT,QUEUE,CLASS qosStyle
    class WIFI,IP nosubStyle
```

### 8.3 Comparison with Legacy BDK QoS Design

| Aspect | Legacy BDK | Neo BDK |
|--------|----------------------|----------------------------|
| **SSID Tracking** | Subscribes to and tracks each SSID. | Wildcard `wl+` rules (no subscription). |
| **L3 Service Events** | Subscribes to and triggers full reconfig. | Not needed. |
| **Reconfig Trigger** | Fragmented across multiple handlers. | Unified handler with a 5-phase flow. |
| **Startup Dependencies** | High (waits for multiple modules). | Minimal (immediate startup). |

---

## 9. Classification Order Management

Classification rules have an `Order` parameter that determines rule priority. Lower Order values have higher priority.

### 9.1 Netfilter Rule Ordering

Rule ordering is critical in Netfilter. The backend ensures rules are appended in the following order:

```mermaid
flowchart TB
    subgraph RuleOrder["Netfilter Rule Order (Top to Bottom)"]
        direction TB
        R1["1. User Classifications (Sorted by Order ASC, Key ASC)"]
        R2["2. WLAN Default Policy"]
        R3["3. Default DSCP Mark"]
        R4["4. System Default Policy<br/>(DNS, DHCP, TR-069, etc.)"]
    end

    R1 --> R2
    R2 --> R3
    R3 --> R4

    classDef ruleStyle fill:#f0f4e8,stroke:#8fa876,stroke-width:2px,color:#4a5d3a
    class R1,R2,R3,R4 ruleStyle
```

---

## 10. Dependencies & Error Handling

### 10.1 Library Dependencies

* **libamxc**: Ambiorix basic container library.
* **libamxp**: Ambiorix pattern/signal library.
* **libamxd**: Ambiorix data model management library.
* **libamxo**: Ambiorix ODL parser library.
* **libamxb**: Ambiorix bus/UBUS abstraction library.
* **libsahtrace**: SAH trace logging utility.
* **libtmctl**: Broadcom Traffic Management Control library (compiled in via the `SUPPORT_TMCTL` build flag).

### 10.2 Error Handling System

The module defines a unified error code system (`qos_ret_t`) mapping parameters, state, hardware, and Netfilter backend errors:

* **Parameter Errors**: `QOS_ERR_INVALID_PARAM`, `QOS_ERR_INVALID_INTERFACE`, etc.
* **State Errors**: `QOS_ERR_INTERFACE_NOT_UP`, `QOS_ERR_QUEUE_NOT_FOUND`, etc.
* **Hardware Errors**: `QOS_ERR_TMCTL_INIT_FAILED`, `QOS_ERR_TMCTL_QUEUE_FAILED`, etc.
* **Netfilter Errors**: `QOS_ERR_NETFILTER_FAILED`, `QOS_ERR_NFTABLES_FAILED`, etc.

### 10.3 Diagnostics & Logging (libsahtrace)

The module integrates with `libsahtrace` to provide structured, zone-based logging for easy debugging and system integration testing. The following trace zones are defined:

| Trace Zone | Description |
| :--- | :--- |
| `qos-main` | Plugin lifecycle, startup/shutdown, and event subscriptions. |
| `qos-queue` | Queue creation, deletion, configuration, and default queue auto-creation. |
| `qos-class` | Classification rule parsing, sorting, and 5-phase reconfiguration. |
| `qos-shaper` | Port shaper configuration on Ethernet interfaces. |
| `qos-policer` | Hardware and software traffic policing rules. |
| `qos-stats` | Queue statistics collection and UBUS read callbacks. |
| `qos-hal` | Low-level Netfilter, TC, and tmctl wrapper operations. |
| `qos-utils` | Path-to-interface resolution and data model helpers. |

Developers can adjust trace levels (e.g., `Error`, `Warning`, `Info`, `Debug`) per zone to isolate issues during integration.

---

## 11. Known Limitations & Future Work

### 11.1 Interface Stack Not Available Yet

The Interface Stack (`Ethernet.Interface.`, `Ethernet.Link.`, `IP.Interface.`) has no Ambiorix/UBUS
provider on the target platform yet. Since this module resolves all interfaces through those objects,
the following are blocked until the provider exists:

* **TR-181 path → Linux ifname** (e.g. `Device.Ethernet.Interface.1` → `eth4`): needs the `Name` parameter.
* **WAN interface detection**: needs `IP.Interface.X_BROADCOM_COM_Upstream` and `LowerLayers`.
* **Ethernet link events**: no provider means no subscription, so default Ethernet queues are never
  auto-created (section 5.2).

All three fail gracefully (returning "not found" / `false`) instead of erroring out.

**Future work**: once the Interface Stack is available, also align default queue creation with interface
creation rather than only a `Status` transition to `"Up"`, so interfaces already up at startup are covered.

---

## 12. References

* `tr181-qos-brcm-parameters.md`: ODL parameter definitions and validation limits.
* Broadband Forum TR-181 Issue 2 Amendment 20: Standard data model specification.
