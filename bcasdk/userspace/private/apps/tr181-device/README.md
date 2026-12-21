# InterfaceStack Management in BDK-1.5

## Overview

In BDK-1.5, `Device.InterfaceStack.` is maintained by **tr181-device**. This document describes the architecture, component interactions, and lifecycle management of InterfaceStack instances.

## Architecture

### Component Diagram

```
┌─────────────────────────────────────────────────────────────────────────────────┐
│                           BDK-1.5 InterfaceStack Architecture                   │
├─────────────────────────────────────────────────────────────────────────────────┤
│                                                                                 │
│  ┌─────────────────────────────────────────────────────────────────────────┐    │
│  │                     Device.InterfaceStack (tr181-device)                │    │
│  │                                                                         │    │
│  │   Owns the InterfaceStack data model object definition                  │    │
│  │   Instance lifecycle managed by each group via UBUS                     │    │
│  └─────────────────────────────────────────────────────────────────────────┘    │
│                              ▲                                                  │
│                              │ UBUS (amxb_add/amxb_del)                         │
│          ┌───────────────────┴───────────────────┐                              │
│          │                                       │                              │
│  ┌───────┴───────┐                       ┌───────┴───────┐                      │
│  │  WiFi Group   │                       │  DSL Group    │                      │
│  │               │                       │               │                      │
│  │ Index Range:  │                       │ Index Range:  │                      │
│  │ [900001-      │                       │ [800001-      │                      │
│  │  999999]      │                       │  899999]      │                      │
│  └───────────────┘                       └───────────────┘                      │
│                                                                                 │
└─────────────────────────────────────────────────────────────────────────────────┘
```

### Index Range Allocation

Each component group is assigned a dedicated index range for InterfaceStack instances.

> **Note**: This index range allocation follows the **legacy BDK style**. BDK-1.5 maintains this convention for compatibility during the transition stage to newer architectures.

| Group | Index Range | Description |
|-------|-------------|-------------|
| System Management | [1-499999] | System-level interfaces (IP, Bridging, etc.) |
| OpenPlat | [700001-799999] | Open platform objects |
| DSL | [800001-899999] | DSL-related interfaces |
| **WiFi** | **[900001-999999]** | WiFi interfaces (SSID, Radio) |

## Data Flow

### WiFi InterfaceStack Instance Creation

When WiFi interfaces are initialized, tr181-wifi creates InterfaceStack instances:

```
┌──────────────────────────────────────────────────────────────────────────────────┐
│                WiFi InterfaceStack Instance Creation Flow                         │
└──────────────────────────────────────────────────────────────────────────────────┘

  ┌─────────────┐                                 ┌──────────────┐
  │  tr181-wifi │                                 │  tr181-device│
  │  (ODL)      │                                 │  (ODL)       │
  └──────┬──────┘                                 └──────┬───────┘
         │                                               │
         │ 1. WiFi SSID initialized                      │
         │    (LowerLayers configured)                   │
         │                                               │
         │ 2. wifi_interfacestack_add()                  │
         │    - HigherLayer: Device.WiFi.SSID.{i}        │
         │    - LowerLayer: Device.WiFi.Radio.{i}        │
         │    - Index: 900001+                           │
         │──────────────────────────────────────────────>│
         │                                               │
         │                                               │ 3. Create instance
         │                                               │    Device.InterfaceStack.900001
         │                                               │
         │ 4. Success                                    │
         │<──────────────────────────────────────────────│
         │                                               │
  ┌──────┴──────┐                                 ┌──────┴───────┐
  │  tr181-wifi │                                 │  tr181-device│
  └─────────────┘                                 └──────────────┘
```

### Key Implementation (wifi_interfacestack.c)

```c
#ifdef BDK_15
static uint32_t next_interface_stack_index = 900001;

static inline uint32_t allocate_interface_stack_index(void)
{
    return next_interface_stack_index++;
}
#endif

int wifi_interfacestack_add(const char* higherlayer, const char* higherlayer_alias,
    const char* lowerlayer, const char* lowerlayer_alias)
{
    // ...
    uint32_t index = allocate_interface_stack_index();
    rc = amxb_add(bus_context, OBJECT_DEVICE_INTERFACESTACK, index, NULL, &args, &result, TIMEOUT_METHOD_CALL);
    // ...
}
```

### L2 Interface Event Flow

wlssk does NOT directly operate InterfaceStack. Instead, it sends L2 interface events which are processed by the system group:

### System Group Access to WiFi InterfaceStack

The system group (sysmgmt_md) can access WiFi InterfaceStack instances through wifi_md with the help of remote_objd:

### Remote Access Flow Sequence

```
  ┌───────────┐       ┌──────────────┐       ┌─────────┐       ┌──────────────┐
  │sysmgmt_md │       │remote_objd   │       │ wifi_md │       │ tr181-device │
  └─────┬─────┘       └──────┬───────┘       └────┬────┘       └──────┬───────┘
        │                    │                    │                   │
        │ 1. Request WiFi    │                    │                   │
        │    InterfaceStack  │                    │                   │
        │    [900001-999999] │                    │                   │
        │───────────────────>│                    │                   │
        │                    │                    │                   │
        │                    │ 2. Route request   │                   │
        │                    │    to WiFi group   │                   │
        │                    │───────────────────>│                   │
        │                    │                    │                   │
        │                    │                    │ 3. Query          │
        │                    │                    │    InterfaceStack │
        │                    │                    │    via UBUS       │
        │                    │                    │──────────────────>│
        │                    │                    │                   │
        │                    │                    │                   │ 4. Return
        │                    │                    │                   │    instances
        │                    │                    │<──────────────────│
        │                    │                    │                   │
        │                    │ 5. Return data     │                   │
        │                    │<───────────────────│                   │
        │                    │                    │                   │
        │ 6. Response with   │                    │                   │
        │    InterfaceStack  │                    │                   │
        │    instances       │                    │                   │
        │<───────────────────│                    │                   │
        │                    │                    │                   │
  ┌─────┴─────┐       ┌──────┴───────┐       ┌────┴────┐       ┌──────┴───────┐
  │sysmgmt_md │       │remote_objd   │       │ wifi_md │       │ tr181-device │
  └───────────┘       └──────────────┘       └─────────┘       └──────────────┘
```
## ODL Dependencies

### tr181-device.odl

tr181-device defines the InterfaceStack object:

```odl
%define {
    object Device {
        object InterfaceStack[] {
            counted with InterfaceStackNumberOfEntries;
            %unique %key string Alias;
            %read-only string HigherLayer;
            %read-only string LowerLayer;
            %read-only string HigherAlias;
            %read-only string LowerAlias;
        }
    }
}
```

### tr181-wifi.odl

tr181-wifi declares a dependency on InterfaceStack:

```odl
requires "Device.InterfaceStack.";
```

This ensures tr181-device is loaded before tr181-wifi.

## Key Design Points

1. **Centralized Definition, Distributed Lifecycle**: tr181-device owns the InterfaceStack data model, but each group manages instance lifecycle within its index range.

2. **WiFi Group Responsibility**: tr181-wifi directly adds/removes InterfaceStack instances for WiFi interfaces (SSID ↔ Radio relationships).

3. **wlssk Role**: wlssk does NOT operate InterfaceStack directly. It sends L2 interface events to the system group.

4. **Cross-Group Access**: sysmgmt_md can access WiFi InterfaceStack instances via wifi_md through remote_objd.

5. **Index Range Isolation**: Each group's instances are isolated by index range, preventing conflicts.

## Temporary Solution Notice

This architecture is a **temporary solution** for BDK-1.5 to enable:
- WiFi group (tr181-wifi) to manage its own InterfaceStack instances
- System group to access WiFi InterfaceStack via remote_objd
- Clean separation of concerns between groups

Future BDK versions may adopt a different architecture (e.g., centralized management or fully distributed with different mechanisms).

## References

- TR-181 Device:2 Data Model Specification
- `wifi_interfacestack.c` - WiFi InterfaceStack add/remove implementation
- `tr181-device_definition.odl` - InterfaceStack object definition
- `tr181-wifi.odl` - WiFi plugin configuration with InterfaceStack dependency
