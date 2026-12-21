# Bootchart Integration - Installation Guide

## Overview

This package provides bootchart2 integration for BCM embedded systems to measure boot time and identify performance bottlenecks.

## Package Contents

### New Files

| File | Description |
|------|-------------|
| `hostTools/bootchart/pybootchartgui_all.py` | Python script for detailed timeline html |
| `hostTools/bootchart/INSTALL.md` | Documentation |
| `userspace/gpl/apps/busybox/patches/001-bootchartd-stop-condition.patch` | Stop condition for bootchartd |
| `targets/fs.src/etc/bootchartd.conf` | Runtime configuration |

### Modified Files

| File | Changes |
|------|---------|
| `userspace/gpl/apps/busybox/bcm_config.d/10bcm.conf` | Enable bootchartd, tar |
| `userspace/gpl/apps/busybox/Makefile` | Apply patches automatically |
| `targets/buildFS` | Create bootchartd symlink |

## Usage


### Stop Conditions

Bootchartd will automatically stop when:

1. **ICMP ping received** - First ping request on any Ethernet port triggers stop
2. **Marker file** - Create `/tmp/bootchart_stop` or `/var/run/bootchart_stop`
3. **Timeout** - Default 2 minutes if no stop condition met, only works with Login mode
4. **Login** - Login complete

### Enable Bootchart on Target

#### In U-Boot console:
Stop mode remains Login if no argument is specified after init=/sbin/bootchartd

```bash
setenv bootargs_append init=/sbin/bootchartd [icmp|marker]
saveenv
reset
```

#### In Linux console: 

Use this to begin logging when the system is already running. After `start`, give either a stop mode (`login`, `icmp`, or `marker`) or a program to run; 
Stop mode remains Login if the first argument after start is a program path (other than the three stop keywords) or if no argument is specified

```bash
bootchartd start [icmp|marker]
```

### Collect Bootchart Data

After boot completes, on target:

```bash
ls -la /var/log/bootlog.tgz
```

### Analyze on Host

```bash
# Copy from target
scp root@<target-ip>:/var/log/bootlog.tgz .

# Generate detailed html file
./pybootchartgui_all.py bootlog.tgz report.html
```

### Disable Bootchart

In U-Boot:

```bash
setenv bootargs_append
saveenv
reset
```

## Output Files

| File | Description |
|------|-------------|
| `report.html` | Full process timeline (all 150+ processes) |

## Requirements

- Python 3.x on host
