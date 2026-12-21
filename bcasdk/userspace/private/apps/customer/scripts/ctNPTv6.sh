#!/bin/sh

# Default variables
DEBUG=0
ARGS=""

# Parse arguments to extract -d or --debug anywhere in the argument list
for arg in "$@"; do
    if [ "$arg" = "-d" ] || [ "$arg" = "--debug" ]; then
        DEBUG=1
    else
        ARGS="$ARGS $arg"
    fi
done

# Re-set positional parameters excluding the debug flag
eval set -- $ARGS

# Check argument count
if [ "$#" -lt 4 ]; then
    echo "Usage: $0 <add|del> <Wanif> <InsidePrefix> <OutsidePrefix> [-d|--debug]"
    echo "Example: $0 add veip0.1 2021::/64 3091:1:2::/64"
    exit 1
fi

ACTION=$1
WANIF=$2
INSIDE_PREFIX=$3
OUTSIDE_PREFIX=$4

# Custom run function to echo command if debug is on
run() {
    if [ "$DEBUG" -eq 1 ]; then
        echo "[DEBUG] Running: $@"
    fi
    "$@"
}

# Execute rule updates
if [ "$ACTION" = "add" ]; then
    # Add rules (insert)
    run nft insert rule ip6 ip6_mangle Postrouting oifname "$WANIF" ip6 saddr "$INSIDE_PREFIX" counter bcmnpt snpt src-pfx "$INSIDE_PREFIX" dst-pfx "$OUTSIDE_PREFIX" 2>/dev/null
    run nft insert rule ip6 ip6_mangle Prerouting iifname "$WANIF" ip6 daddr "$OUTSIDE_PREFIX" counter bcmnpt dnpt src-pfx "$OUTSIDE_PREFIX" dst-pfx "$INSIDE_PREFIX" 2>/dev/null
    echo "NPTv6 rules added successfully."
    
elif [ "$ACTION" = "del" ]; then
    # Delete rules (delete)
    # nftables requires handle to delete rules reliably when counters are present
    handle_post=$(nft -a list chain ip6 ip6_mangle Postrouting 2>/dev/null | grep "oifname \"$WANIF\"" | grep "ip6 saddr $INSIDE_PREFIX" | grep "bcmnpt snpt src-pfx $INSIDE_PREFIX dst-pfx $OUTSIDE_PREFIX" | awk '{print $NF}')
    for h in $handle_post; do run nft delete rule ip6 ip6_mangle Postrouting handle $h 2>/dev/null; done
    
    handle_pre=$(nft -a list chain ip6 ip6_mangle Prerouting 2>/dev/null | grep "iifname \"$WANIF\"" | grep "ip6 daddr $OUTSIDE_PREFIX" | grep "bcmnpt dnpt src-pfx $OUTSIDE_PREFIX dst-pfx $INSIDE_PREFIX" | awk '{print $NF}')
    for h in $handle_pre; do run nft delete rule ip6 ip6_mangle Prerouting handle $h 2>/dev/null; done
    
    echo "NPTv6 rules deleted successfully."
    
else
    echo "Error: Unknown action '$ACTION'. Please use 'add' or 'del'."
    exit 1
fi
