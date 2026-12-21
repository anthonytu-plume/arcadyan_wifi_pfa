# bcm_linkd - Broadcom Link Event Daemon
　
## Overview

A lightweight userspace daemon that monitors Ethernet link state changes and performs userspace tasks in response. Initial implementation focuses on adjusting egress queue sizes based on negotiated link speed to mitigate bufferbloat, but the framework is extensible for other link-related tasks in the future.

## Problem Statement

- Need a cross-platform userspace daemon to handle link state change events
- Initial use case: queue sizes configured based on maximum port capability cause bufferbloat at lower speeds
- No unified solution that works on BDK, RDK, prplOS, OpenWrt

## Solution

`bcm_linkd` listens for Netlink `RTM_NEWLINK` events and performs configured tasks. Initial implementation adjusts queue sizes using `tmctl` API with configurable JSON profile.

## Platform Support

Currently, `bcm_linkd` is only enabled on XRDP platforms (`BCM_PON_XRDP` or `BCM_DSL_XRDP`). These platforms feature higher Ethernet speeds (2.5G/5G/10G) where dynamic queue size adjustment provides significant bufferbloat mitigation benefits. Additionally, the XRDP traffic management hardware supports runtime queue size reconfiguration, making this solution effective.

## Architecture

```mermaid
flowchart TD
    A[bcm_linkd starts] --> B[Load config or use defaults]
    B --> C[Scan all interfaces]
    C --> W{In Whitelist?}
    W -->|Yes| D{Link up?}
    W -->|No| F[Skip]
    D -->|Yes| E{PHY supported?}
    D -->|No| F
    E -->|Yes| G[Set queue size based on speed]
    E -->|No| F
    G --> H[Next interface]
    F --> H
    H --> I[Enter event loop]
    
    I --> J[Wait for RTM_NEWLINK]
    J --> K{In Whitelist & Link up?}
    K -->|Yes| L{PHY supported?}
    K -->|No| J
    L -->|Yes| M[Set queue size based on speed]
    L -->|No| J
    M --> J
```

## Execution Flow

### Startup Initialization

```mermaid
sequenceDiagram
    participant L as bcm_linkd
    participant C as Config/Defaults
    participant S as /sys/class/net/
    participant P as ETHSWPHYMODE ioctl
    participant T as tmctl API

    L->>C: Load config file or use tmctl defaults
    L->>S: Scan /sys/class/net/*
    loop For each interface
        alt Interface in Whitelist (e.g. eth*)
            L->>S: Read carrier (link status)
            alt Link is UP
                L->>P: get_phy_speed(ifname)
                alt PHY supported
                    P-->>L: speed=1000
                    L->>C: tmctl_getPriorityQueueSize(ETH, 1000, qid)
                    C-->>L: 682
                    L->>T: tmctl_setQueueSize(ifname, qid, 682)
                else PHY not supported (silent error)
                    P-->>L: error
                    L->>L: Skip this interface
                end
            else Link is DOWN
                L->>L: Skip this interface
            end
        else Not in Whitelist
            L->>L: Skip virtual/unsupported interface
        end
    end
    L->>L: Enter event loop
```

### Runtime Event Handling

```mermaid
sequenceDiagram
    participant K as Kernel
    participant L as bcm_linkd
    participant C as Config/Defaults
    participant P as ETHSWPHYMODE ioctl
    participant T as tmctl API

    K->>L: RTM_NEWLINK (eth0 link up)
    L->>L: Check Whitelist (eth0 matches)
    L->>P: get_phy_speed(eth0)
    P-->>L: speed=1000, duplex=full
    L->>C: tmctl_getPriorityQueueSize(ETH, 1000, qid)
    C-->>L: queue_size=682
    loop For each queue (0-7)
        L->>T: tmctl_setQueueSize(ETH, "eth0", qid, 682)
    end
```

## Speed-Queue Mapping

### Configuration File

Uses `tmctl` existing JSON profile mechanism for consistency.

**Config File Path**: `/var/bcm_linkd_qprofiles.json` (default, can be overridden via `-c` option)

**Format** (JSON, same as tmctl `/data/tmctl/qprofiles.json`):
```json
{
  "profiles": [
    {
      "link_speeds": [
        {
          "link_speed": 10,
          "devices_queue_sizes": [
            {
              "device_type": 0,
              "priority_queues": [
                { "queue_size": 256 }
              ]
            }
          ]
        },
        {
          "link_speed": 1000,
          "devices_queue_sizes": [
            {
              "device_type": 0,
              "priority_queues": [
                { "queue_size": 1024 }
              ]
            }
          ]
        }
      ]
    }
  ]
}
```

**Note:** If only Q0 is defined, Q1-Q7 will automatically use Q0's value (fallback behavior).

**JSON Keys** (defined in `tmctl_api.c`):
| Key | Description |
|-----|-------------|
| `profiles` | Top-level array of profiles |
| `link_speeds` | Array of speed configurations |
| `link_speed` | Speed value (10, 100, 1000, 2500, 5000, 10000) |
| `devices_queue_sizes` | Array of device-specific queue configs |
| `device_type` | Device type enum (0=ETH, 1=GPON, 2=EPON, etc.) |
| `priority_queues` | Array of queue sizes per priority |
| `queue_size` | Queue size in packets |

**API Usage**:
```c
// Load config (custom path)
tmctl_loadQsizeConfig("/var/bcm_linkd_qprofiles.json", profile_idx);

// Lookup queue size
int qsize = tmctl_getPriorityQueueSize(TMCTL_DEV_ETH, speed, qid);

// Apply queue size
tmctl_setQueueSize(TMCTL_DEV_ETH, &tmIf, qid, qsize);
```

**Behavior**:

```mermaid
flowchart TD
    A[bcm_linkd starts] --> B{-c option specified?}
    B -->|Yes| C[Load specified file]
    C --> D{Load OK?}
    D -->|Yes| E[Use custom config]
    D -->|No| F[Exit with error]
    
    B -->|No| G[Try /var/bcm_linkd_qprofiles.json]
    G --> H{File exists and valid?}
    H -->|Yes| I[Use file config]
    H -->|No| J[Use tmctl_getPriorityQueueSize defaults]
    
    E --> K[Run daemon]
    I --> K
    J --> K
    
    L[SIGHUP received] --> B
```

**Summary**:
| Condition | Behavior |
|-----------|----------|
| `-c <file>` specified, file valid | Use specified config |
| `-c <file>` specified, file invalid/missing | **Exit with error** |
| No `-c`, default config exists and valid | Use default config |
| No `-c`, default config missing/invalid | Use `tmctl_getPriorityQueueSize()` built-in defaults |

- Config reload via `SIGHUP` signal (re-runs the above logic)

**Note**: `/var` is typically a tmpfs. For persistent config across reboot, the init script can copy from `/data`.

## Key Features

1. **Netlink-based** - Event-driven using poll() for efficient waiting
2. **Extensible** - Framework for handling various link-related userspace tasks
3. **Flexible config** - Custom JSON file via `-c`, default path, or built-in defaults
4. **Startup initialization** - Processes already-up interfaces on daemon start
5. **Cross-platform** - Works on BDK, RDK, prplOS, OpenWrt
6. **Lightweight** - Single process, minimal resource usage
7. **Runtime reload** - SIGHUP to reload config without restart
8. **tmctl compatible** - Uses existing tmctl API for queue management

## File Structure

```
userspace/private/apps/bcm_linkd/
├── bcm_linkd.c              # Main daemon
├── scripts/
│   └── bcm_linkd.sh         # init.d script (start/stop/restart/reload)
├── Makefile                 # Top-level makefile
├── Makefile.fullsrc         # Compilation rules
├── autodetect               # Build dependency detection
├── BcmManifest.yaml         # Software manifest
├── README.md                # Design document
└── TESTPLAN.md              # Test plan

Installed to:
├── /bin/bcm_linkd                      # Daemon binary
├── /etc/init.d/bcm_linkd.sh            # Init script
├── /etc/rc3.d/S70bcm_linkd -> ../init.d/bcm_linkd.sh   # Start symlink
└── /etc/rc3.d/K30bcm_linkd -> ../init.d/bcm_linkd.sh   # Stop symlink

/var/
└── bcm_linkd_qprofiles.json            # Optional runtime config (JSON, tmpfs)
```

## Startup Mechanism

Uses rc3.d + init.d script (same pattern as smd, ssk). This approach is cross-platform compatible - prplOS/OpenWrt can wrap with procd, RDK can wrap with systemd if needed.

**init.d script** (`scripts/bcm_linkd.sh`):
```bash
#!/bin/sh
#
# bcm_linkd - Broadcom Link Event Daemon init script
#
case "$1" in
    start)
        if killall -0 bcm_linkd 2>/dev/null; then
            echo "bcm_linkd is already running"
        else
            echo "Starting bcm_linkd..."
            /bin/bcm_linkd &
        fi
        ;;
    stop)
        echo "Stopping bcm_linkd..."
        killall bcm_linkd 2>/dev/null || echo "bcm_linkd was not running"
        ;;
    restart)
        $0 stop
        sleep 1
        $0 start
        ;;
    reload)
        echo "Reloading bcm_linkd configuration..."
        killall -HUP bcm_linkd 2>/dev/null || echo "bcm_linkd is not running"
        ;;
    *)
        echo "Usage: $0 {start|stop|restart|reload}"
        exit 1
        ;;
esac
```

**Makefile install target**:
```makefile
conditional_start:
	mkdir -p $(EXT_DEVICEFS_DIR)/etc/init.d
	mkdir -p $(EXT_DEVICEFS_DIR)/etc/rc3.d
	install -p scripts/bcm_linkd.sh $(EXT_DEVICEFS_DIR)/etc/init.d
	(cd $(EXT_DEVICEFS_DIR)/etc/rc3.d; ln -s ../init.d/bcm_linkd.sh S70bcm_linkd)
	(cd $(EXT_DEVICEFS_DIR)/etc/rc3.d; ln -s ../init.d/bcm_linkd.sh K30bcm_linkd)
```

## Comparison with Alternatives

| Aspect | bcm_linkd | Ethernet Driver |
|--------|-----------|---------------|
| Efficiency | Good | Best |
| Cross-platform | Yes | Yes |
| Configurable | Yes (JSON or defaults) | No |
| Debug/Maintain | Easy | Moderate |
| Resource overhead | 1 process | None |

## Command Line Interface

```
Usage: bcm_linkd [-c <config_file>] [-v] [-h]

Options:
  -c <file>   Path to JSON config file (default: /var/bcm_linkd_qprofiles.json)
  -v          Verbose output (show debug messages)
  -h          Show help message

Examples:
  bcm_linkd                           # Use default config path
  bcm_linkd -c /data/my_qprofile.json # Use custom config path
  bcm_linkd -v                        # Verbose mode with debug output
```

## Runtime Operations

| Operation | Method |
|-----------|--------|
| Start daemon | `bcm_linkd &` or init script |
| Start with verbose | `bcm_linkd -v &` |
| Start with custom config | `bcm_linkd -c /data/custom.json` |
| Stop daemon | `killall bcm_linkd` |
| Reload config | `killall -HUP bcm_linkd` |
| Check status | `ps \| grep bcm_linkd` |

## Considerations

1. **Coordination with OMCI** - bcm_linkd sets defaults; OMCI can override afterward
2. **Platform scope** - All platforms with tmctl support
3. **Config file location** - `/var/bcm_linkd_qprofiles.json` (tmpfs, writable)
4. **Management system integration** - BDK/RDK/prplOS management system decides whether to start bcm_linkd and provides the JSON config content
5. **JSON format** - Same format as tmctl's `/data/tmctl/qprofiles.json` for consistency
6. **Interface filtering (Whitelist Mechanism)**:
   - A whitelist (e.g., `eth`) is explicitly enforced before any processing.
   - This protects virtual interfaces (like `6rd`/`sit1`, `lo`, `ppp0`, PON) from receiving invalid hardware ioctls (`SIOCETHSWCTLOPS`), which could otherwise cause undefined behavior or driver errors.
   - Only whitelisted physical interfaces are probed for speed. `tmctl_setQueueSize()` failures are logged and skipped (non-fatal, e.g., WAN-side eth without TM).

## Dependencies

- Linux Netlink (standard)
- `tmctl_api` library:
  - `tmctl_loadQsizeConfig()` - load JSON config
  - `tmctl_getPriorityQueueSize()` - lookup queue size by speed
  - `tmctl_setQueueSize()` - apply queue config
- `ethswctl_api.h` for `ETHSWPHYMODE` ioctl definitions (link speed query)
- `libjson-c` (for JSON parsing, already used by tmctl)
