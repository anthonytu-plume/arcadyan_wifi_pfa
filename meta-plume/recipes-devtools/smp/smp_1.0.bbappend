# meta-plume override for the upstream smp (SMP IRQ affinity / flow-offload
# tuning) recipe.

FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# CORE-2730: force the software flowtable fast path by default (instead of
# MediaTek mtk_ppe hardware offload) so Device.IP.Interface.Stats resumes
# tracking traffic. Interim fix pending a longer-term solution.
SRC_URI:append = " file://CORE-2730-disable-hw-offload.patch"

# CORE-2713: add SW_OFFLOAD knob (mirrors HW_OFFLOAD): with SW_OFFLOAD=0
# no nft/iptables flow offload rules are installed at all.
SRC_URI:append = " file://CORE-2713-add-sw-offload-knob.patch"

# CORE-2713: flip the effective SW_OFFLOAD default to 0 - the software
# fast path bypasses brlan0 and the IP stack, freezing
# Device.IP.Interface / bridge statistics. Interim fix pending a
# longer-term solution.
SRC_URI:append = " file://CORE-2713-disable-sw-offload.patch"
