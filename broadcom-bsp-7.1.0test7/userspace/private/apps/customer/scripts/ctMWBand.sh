#!/bin/sh

# This script sets the Total Terminal Number Limit (MWBand mode 1).
# It uses nftables to restrict the maximum number of devices (source IPs).

DEBUG=0
ARGS=""

# Parse arguments to extract -d or --debug anywhere
for arg in "$@"; do
    if [ "$arg" = "-d" ] || [ "$arg" = "--debug" ]; then
        DEBUG=1
    else
        ARGS="$ARGS $arg"
    fi
done

eval set -- $ARGS

if [ "$#" -lt 2 ] || [ "$1" != "set" ]; then
    echo "Usage: $0 set <number> [-d|--debug]"
    echo "  <number> > 0 : Enable total terminal limit"
    echo "  <number> = 0 : Disable total terminal limit"
    echo "Example: $0 set 4"
    exit 1
fi

terminal_num="$2"

# Validate that terminal_num is a valid non-negative integer
if [ -n "$(echo "$terminal_num" | tr -d '0-9')" ]; then
    echo "Error: <number> must be a non-negative integer."
    exit 1
fi

# The nft command is always present in this system environment
NFT_CMD="nft"

run() {
    if [ "$DEBUG" -eq 1 ]; then
        echo "[DEBUG] Running: $@"
    fi
    eval "$@"
}

check_module() {
    # Typically nf_tables is compiled in or auto-loaded, 
    # but we can try to probe it just in case.
    if ! lsmod | grep -q "^nf_tables"; then
        run "modprobe nf_tables 2>/dev/null || insmod nf_tables.ko 2>/dev/null"
    fi
}

cleanup_old_rules() {
    # With nftables, we can use a dedicated table. 
    # Deleting the table cleans up everything (sets, chains, rules) cleanly and atomically.
    if $NFT_CMD list table ip ctMWBand >/dev/null 2>&1; then
        run "$NFT_CMD delete table ip ctMWBand"
    fi
}

apply_new_rules() {
    local num="$1"
    
    # We create an atomic configuration block for nftables.
    # Logic explanation:
    # 1. We create a set `ctclimit` bounded to a maximum size of `$num`. 
    # 2. Each entry expires after 5 minutes (300000ms), matching the C code.
    # 3. In the forward chain (priority -150 matches iptables mangle), we inspect br0 traffic.
    # 4. `update @ctclimit { ip saddr } accept` will:
    #    - Refresh the timeout if the IP is already in the set, and accept the packet.
    #    - Try to add the IP if it's new. If the set is full (size limit reached), the add fails, 
    #      the packet is NOT accepted, and evaluation continues to the next rule.
    # 5. `drop` will discard any packets that didn't make it into the set.
    
    local rules="table ip ctMWBand {
    set ctclimit {
        type ipv4_addr
        size $num
        flags dynamic, timeout
        timeout 5m
    }
    chain forward {
        type filter hook forward priority -150; policy accept;
        iifname \"br0\" update @ctclimit { ip saddr } counter accept
        iifname \"br0\" counter drop
    }
}"

    # In some busybox environments, echo multi-line output via pipe to `nft -f -` can cause
    # parsing issues or early truncation if `nft` expects EOF from stdin differently.
    # To be extremely safe and compatible across all environments, we write to a temporary file.
    local tmp_file="/tmp/ctMWBand_nft.conf"
    
    echo "$rules" > "$tmp_file"
    
    if [ "$DEBUG" -eq 1 ]; then
        echo "[DEBUG] Loading nftables rules via '$NFT_CMD -f $tmp_file':"
        cat "$tmp_file"
    fi
    
    # Load the rules atomically
    $NFT_CMD -f "$tmp_file"
    local ret=$?
    
    # Clean up the temp file
    rm -f "$tmp_file"
    
    if [ "$ret" -ne 0 ]; then
        echo "Error: Failed to apply nftables rules (Exit code: $ret)."
    fi
}

check_module

# 1. Always clean up the environment first
cleanup_old_rules

# 2. If the terminal number is greater than 0, apply the new limit rules
if [ "$terminal_num" -gt 0 ]; then
    apply_new_rules "$terminal_num"
fi

exit 0
