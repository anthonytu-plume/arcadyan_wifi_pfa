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
    echo "Example: $0 add veip0.2 2021::/64 3091:1:2::/64"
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
    # Add rules (-I)
    run ip6tables -t mangle -I POSTROUTING -s "$INSIDE_PREFIX" -o "$WANIF" -j SNPT --src-pfx "$INSIDE_PREFIX" --dst-pfx "$OUTSIDE_PREFIX" 2>/dev/null
    run ip6tables -t mangle -I PREROUTING  -d "$OUTSIDE_PREFIX" -i "$WANIF" -j DNPT --src-pfx "$OUTSIDE_PREFIX" --dst-pfx "$INSIDE_PREFIX" 2>/dev/null
    echo "NPTv6 rules added successfully."
    
elif [ "$ACTION" = "del" ]; then
    # Delete rules (-D)
    run ip6tables -t mangle -D POSTROUTING -s "$INSIDE_PREFIX" -o "$WANIF" -j SNPT --src-pfx "$INSIDE_PREFIX" --dst-pfx "$OUTSIDE_PREFIX" 2>/dev/null
    run ip6tables -t mangle -D PREROUTING  -d "$OUTSIDE_PREFIX" -i "$WANIF" -j DNPT --src-pfx "$OUTSIDE_PREFIX" --dst-pfx "$INSIDE_PREFIX" 2>/dev/null
    echo "NPTv6 rules deleted successfully."
    
else
    echo "Error: Unknown action '$ACTION'. Please use 'add' or 'del'."
    exit 1
fi
