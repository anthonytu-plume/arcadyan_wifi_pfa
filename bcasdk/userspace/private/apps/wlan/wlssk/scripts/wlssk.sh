#!/bin/sh

# Initialize nftables bridge tables (br_filter for qosmgmtd, br_nat for ieee1905)
# expected by Broadcom wireless daemons in BASESHELL builds.
init_nft_br_filter() {
	# Load required netfilter kernel modules
	modprobe nfnetlink
	modprobe nf_tables
	modprobe nft_meta_bridge
	modprobe nft_reject_bridge
	modprobe nf_conntrack_bridge
	modprobe nft_scs
	modprobe nft_mscs
	modprobe nft_qosmap

	# Setup bridge br_filter table and base chains for qosmgmtd
	if ! nft list table bridge br_filter >/dev/null 2>&1; then
		echo "wlssk: Creating nftables bridge br_filter table and base chains"
		nft add table bridge br_filter
		nft 'add chain bridge br_filter Input { type filter hook input priority filter; policy accept; }'
		nft 'add chain bridge br_filter Forward { type filter hook forward priority filter; policy accept; }'
		nft 'add chain bridge br_filter Output { type filter hook output priority filter; policy accept; }'
		nft 'add chain bridge br_filter Prerouting { type filter hook prerouting priority filter; policy accept; }'
		nft 'add chain bridge br_filter Postrouting { type filter hook postrouting priority filter; policy accept; }'
	fi

	# Setup bridge br_nat table and base chain for ieee1905 broute rules
	if ! nft list table bridge br_nat >/dev/null 2>&1; then
		echo "wlssk: Creating nftables bridge br_nat table and base chain"
		nft add table bridge br_nat
		nft 'add chain bridge br_nat Prerouting { type filter hook prerouting priority dstnat; policy accept; }'
	fi
}

case "$1" in
	start)
		init_nft_br_filter
		[ -e /bin/wlssk ] && wlssk&
		exit 0
		;;

	stop)
		killall wlssk
		sleep 1
		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;

esac

