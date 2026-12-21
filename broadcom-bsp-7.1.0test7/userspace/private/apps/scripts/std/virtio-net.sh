# Rename virtio-net interfaces to consistent names
# Linux enumerates virtio devices in REVERSE order of QEMU declaration:
#   - eth0 = last declared device = eth10 backend (br0/web) -> virtio_net0
#   - eth1 = first declared device = eth_ssh backend (SSH)  -> virtio_net1
ip link set eth0 name virtio_net0
ip link set eth1 name virtio_net1
