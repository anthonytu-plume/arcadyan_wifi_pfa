#!/bin/sh
# Automatic SSH setup for QEMU simulation
# Works for both BDK and non-BDK profiles
# User: support / Password: support

# Runtime QEMU detection
if ! ls /etc/*QEMUSIM* >/dev/null 2>&1; then
    exit 0  # Not QEMU, exit silently
fi

echo "QEMU environment detected - configuring SSH access"

# Configure SSH interface
# virtio-net.sh ensures virtio_net1 is always eth_ssh (SSH interface) based on MAC
SSH_IFACE="virtio_net1"
SSH_IP="10.0.3.15"

if ip link show $SSH_IFACE >/dev/null 2>&1; then
    ip link set $SSH_IFACE up
    ip addr add ${SSH_IP}/24 dev $SSH_IFACE 2>/dev/null
    echo "SSH interface: $SSH_IFACE = $SSH_IP"
fi

# Ensure 'support' user exists (for non-BDK profiles)
if ! grep -q "^support:" /etc/passwd 2>/dev/null; then
    echo 'support:$1$BvKOXocl$EauLcWUlBwtmIKDlrGaQo0:0:0:Technical Support:/:/bin/sh' >> /etc/passwd
fi

# Start sshd if not already running (BDK: CMS starts it)
if ! ps | grep -q "[s]shd"; then
    /bin/sshd
    echo "sshd started"
fi

echo "SSH: support@$SSH_IP (password: support)"
