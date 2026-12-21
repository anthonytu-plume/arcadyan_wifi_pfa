#!/bin/sh
#############################################################################
#
# udev_storage.sh - Wrapper to bridge udev and mdev_storage.sh
#
# Purpose: Translates udev environment to mdev-compatible environment
#          and calls the original mdev_storage.sh script unchanged.
#
# Called by: udev rule 50-storage.rules
# Environment provided by udev:
#   - DEVNAME=/dev/sda1 (full device path)
#   - DEVPATH=/devices/pci0000:00/... (sysfs path)
#   - SUBSYSTEM=block
#   - STORAGE_ACTION=add|remove (set by udev rule via ENV{})
#
# Portions of this code may have been modified by generative ai.
#############################################################################

# Set up PATH for udev context (udev runs with minimal environment)
# This ensures we can find umount, mount, fuser, lsof, etc.
export PATH="/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin"

# Try to enable debug logging (fail silently if not possible)
# Comment out the next line to disable debug logging in production
#if [ -w /tmp ] || [ -w /var/log ]; then
#    exec >> /tmp/udev_storage_debug.log 2>&1 || exec >> /var/log/udev_storage.log 2>&1 || true
#fi
echo "=== udev_storage.sh called at $(date) ==="
echo "PATH=$PATH"
echo "Running as: $(id)"

# Extract device name from DEVNAME (e.g., /dev/sda1 -> sda1)
if [ -n "$DEVNAME" ]; then
    dev_name="${DEVNAME##*/}"
else
    # Fallback: try to construct from DEVPATH
    if [ -n "$DEVPATH" ]; then
        dev_name="${DEVPATH##*/}"
    else
        # Last resort: check kernel name from udev
        dev_name="$KERNEL"
    fi
fi

# Validate we have a device name
if [ -z "$dev_name" ]; then
    echo "ERROR: No device name available from udev"
    echo "DEVNAME=$DEVNAME, DEVPATH=$DEVPATH, KERNEL=$KERNEL"
    exit 1
fi

ACTION=$1

echo "Device: $dev_name"
echo "Action: $ACTION"
echo "DEVNAME: $DEVNAME"
echo "DEVPATH: $DEVPATH"
echo "KERNEL: $KERNEL"
echo "SUBSYSTEM: $SUBSYSTEM"
echo "STORAGE_ACTION: $STORAGE_ACTION"
echo "DEVTYPE: $DEVTYPE"
echo "ID_FS_TYPE: $ID_FS_TYPE"


# Export mdev-compatible environment variables
# This makes mdev_storage.sh work without any modifications
export ACTION
export MDEV="$dev_name"
export SUBSYSTEM="${SUBSYSTEM:-block}"

# Call the original mdev_storage.sh script
# Pass device name as $1 (required by mdev_storage.sh)
# The script will use $ACTION from the exported environment
if [ ! -x /etc/mdev_storage.sh ]; then
    echo "ERROR: /etc/mdev_storage.sh not found or not executable"
    ls -la /etc/mdev_storage.sh
    exit 1
fi

# mdev executes scripts with the working directory set to /dev
# We must emulate this so relative path checks (like [ -e sda1 ]) work correctly
cd /dev || true

# RACE CONDITION FIX & OPTIMIZATION:
# If this is a raw disk (e.g., sda) and the kernel detected partitions in sysfs,
# we don't need to call mdev_storage.sh at all. The only relevant operation
# mdev_storage.sh performs for a partitioned raw disk is setting read_ahead_kb.
# Just handle it here.
if [ "$ACTION" = "add" ] && echo "$dev_name" | grep -qE "^sd[a-z]$"; then
    if ls -d /sys/block/$dev_name/${dev_name}[1-9]* >/dev/null 2>&1; then
        echo 1024 > "/sys/block/$dev_name/queue/read_ahead_kb" 2>/dev/null || true
        exit 0
    fi
fi

/etc/mdev_storage.sh "$dev_name"
rc=$?
echo "mdev_storage.sh returned: $rc"


echo "=== End ==="
echo ""

exit $rc
