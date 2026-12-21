# IPTVDIAG - IPTV Diagnostics Tool Design Summary

## Overview

IPTVDIAG is a utility for injecting and verifying IGMP/MLD multicast control packets on Broadcom PON platforms. It supports both TC redirect and RDPA-based packet injection methods, with comprehensive verification of multicast state across multiple system components.

## Architecture

```
+------------------+     +------------------+     +------------------+
|   iptvdiag.c     |     |   tc_inject.c    |     |   rdpa_inject.c  |
|   (Main/CLI)     |---->|   (TC Redirect)  |     |   (RDPA/BLOG)    |
+------------------+     +------------------+     +------------------+
         |                        |                        |
         v                        v                        v
+------------------+     +------------------+     +------------------+
|    util.c        |     |   Network Stack  |     |   RDPA/Runner    |
|   (Utilities)    |     |                  |     |                  |
+------------------+     +------------------+     +------------------+
         |
         v
+------------------+
|    verify.c      |
| (Verification)   |
+------------------+
```

## Source Files

| File | Description |
|------|-------------|
| `iptvdiag.c` | Main entry point, CLI argument parsing, command dispatch |
| `iptvdiag.h` | Header file with structures, constants, and function prototypes |
| `util.c` | Utility functions (checksums, interface info, MAC generation) |
| `tc_inject.c` | TC redirect-based packet injection |
| `rdpa_inject.c` | RDPA-based packet injection (enables BLOG acceleration) |
| `verify.c` | Post-injection verification across multiple system components |

## Supported Commands

| Command | Description |
|---------|-------------|
| `igmp-join` | Send IGMPv2 Membership Report (join) |
| `igmp-leave` | Send IGMPv2 Leave Group message |
| `iptv` | Send IPTV UDP data stream |
| `dump` | Dump current multicast state (no injection) |
| `version` | Show version information |
| `help` | Display usage information |

## Injection Methods

### TC Redirect Method (default)
- Creates a dummy interface (`iptvdiag0`)
- Uses TC mirred action to redirect packets to target interface ingress
- Works on all platforms
- Packets are processed by the network stack

### RDPA Method (`-R` flag)
- Uses RDPA `send_packet` API via bdmf shell
- Enables BLOG flow acceleration
- Required for proper multicast flow creation on PON platforms
- Supports WAN flow specification (`-W` flag)

## Verification System

The verification system checks multicast state consistency across multiple system components after IGMP join/leave operations.

### Join Verification (`verify_igmp_join`)

Verifies that a multicast group was properly registered:

| Component | What is Checked |
|-----------|-----------------|
| **[mcpctl]** | Group exists with correct reporter IP and interface |
| **[fcache]** | Client entry exists for the tx_dev |
| **[igmp_snooping]** | Entry exists with correct bridge, device, and reporter |
| **[mcast_whitelist]** | Group is registered in RDPA whitelist |

### Leave Verification (`verify_igmp_leave`)

Verifies that a multicast client/group was properly removed:

| Component | Condition | Expected State |
|-----------|-----------|----------------|
| **[mcpctl]** | Always | Our reporter IP removed (others may remain) |
| **[fcache]** | `same_iface_reporters == 0` | Client entry removed |
| **[fcache]** | `same_iface_reporters > 0` | SKIP (entry persists) |
| **[igmp_snooping]** | Always | Our reporter entry removed |
| **[mcast_whitelist]** | `mcpctl_reporters == 0` | Group removed |
| **[mcast_whitelist]** | `mcpctl_reporters > 0` | SKIP (group persists) |
| **[mcast/iptv]** | `mcpctl_reporters == 0` | No flows exist |
| **[mcast/iptv]** | `master_flow && same_iface == 0` | Our client flow removed |
| **[mcast/iptv]** | `master_flow && same_iface > 0` | SKIP (client persists) |
| **[mcast/iptv]** | `!master_flow` | SKIP (nothing to check) |

### Packet Capture Verification

When output interface is specified (`-o` flag), tcpdump monitors for IGMP packets:

- Captures both tagged and untagged IGMP packets
- For Leave messages: matches on IGMP payload group address (since dst IP is 224.0.0.2)
- Reports VLAN tag presence and ID

## Key Data Structures

### iptvdiag_config_t
```c
typedef struct {
    cmd_type_t      cmd;                    // Command type
    char            interface[32];          // Input interface
    char            mcast_group[46];        // Multicast group address
    char            source_ip[46];          // Source/reporter IP
    uint16_t        udp_port;               // UDP port for data
    int             payload_size;           // Data payload size
    int             packet_count;           // Number of packets
    int             ttl;                    // IP TTL value
    int             verbose;                // Verbose output
    int             verify;                 // Auto-verify after injection
    char            output_if[32];          // Output interface for tcpdump
    uint16_t        vlan_id;                // VLAN ID (0 = untagged)
    inject_method_t inject_method;          // TC or RDPA
    int             wan_flow;               // WAN flow ID for RDPA
} iptvdiag_config_t;
```

## IGMP Packet Formats

### IGMPv2 Membership Report (Join)
- IP Destination: Multicast group address (e.g., 224.0.1.1)
- IGMP Type: 0x16
- IGMP Group: Target multicast group

### IGMPv2 Leave Group
- IP Destination: 224.0.0.2 (All Routers)
- IGMP Type: 0x17
- IGMP Group: Group being left

## Usage Examples

### Basic Join
```bash
iptvdiag igmp-join -i eth4 -g 224.0.1.1 -S 192.168.16.60
```

### Join with Verification and Output Monitoring
```bash
iptvdiag igmp-join -i eth4 -g 224.0.1.1 -S 192.168.16.60 -R -o epon0 -v
```

### Leave with Verification
```bash
iptvdiag igmp-leave -i eth4 -g 224.0.1.1 -S 192.168.16.60 -R -o epon0 -v
```

### Send IPTV Data
```bash
iptvdiag iptv -i eth4 -g 224.0.1.1 -p 1234 -c 100 -l 1400
```

## Command Line Options

| Option | Description |
|--------|-------------|
| `-i, --interface <name>` | Network interface to inject on (required) |
| `-g, --group <addr>` | Multicast group address (default: 239.1.1.1) |
| `-S, --src-ip <addr>` | Source IP for packets (reporter IP) |
| `-Q, --vlan <vid>` | Add VLAN tag (1-4094), untagged if not specified |
| `-o, --output-if <name>` | Expected output interface for tcpdump monitoring |
| `-R, --rdpa` | Use RDPA injection (enables BLOG/fcache accel) |
| `-W, --wan-flow <id>` | WAN flow ID for RDPA injection (used with -R) |
| `-p, --port <port>` | UDP destination port (default: 1234) |
| `-l, --length <bytes>` | Payload size in bytes (default: 188) |
| `-c, --count <num>` | Number of packets to send (default: 100) |
| `-t, --interval <ms>` | Interval between packets in ms (default: 10) |
| `-T, --ttl <ttl>` | IP TTL (default: 64) |
| `-m, --mac <mac>` | Source MAC address (xx:xx:xx:xx:xx:xx) |
| `-C, --continuous` | Send continuously (press Ctrl+C to stop) |
| `-v, --verify` | Auto-verify after IGMP join/leave injection |
| `-d, --dump-state` | Dump multicast state after injection |
| `-V, --verbose` | Enable verbose output |
| `-h, --help` | Show help message |

## Build Configuration

### autodetect
```
makeflags: dynamic
condition:
```

The empty `condition:` means the app is always built when included in the build.

### Dependencies
- Standard C library
- Linux networking headers
- RDPA/BDMF (for PON platforms with BCM_XRDP)

## Platform Support

- Broadcom PON platforms (GPON, EPON)
- Requires RDPA for full multicast acceleration verification
- TC redirect method available as fallback on all Linux platforms

## Error Handling

- All system calls are checked for errors
- Verification functions return distinct codes: PASS (0), FAIL (-1), SKIP (1)
- Comprehensive error messages with component identification
- Graceful handling of missing/unavailable components

## Future Enhancements

- IGMPv3 support (source-specific multicast)
- MLDv1/v2 support (IPv6 multicast)
- Batch operations (multiple joins/leaves)
- Performance metrics and timing analysis
