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

if [ "$#" -lt 1 ]; then
    echo "Usage: $0 <OvsEnable|OvsDisable> [WanIf] [LanIfList] [ControllerIp:ControllerPort] [-d|--debug]"
    echo "Enable Example: $0 OvsEnable veip0.1 eth1,eth2,eth3 1.1.1.1:6653 -d"
    echo "Disable Example: $0 OvsDisable --debug"
    exit 1
fi

# Custom run function to echo command if debug is on
run() {
    if [ "$DEBUG" -eq 1 ]; then
        echo "[DEBUG] Running: $@"
    fi
    "$@"
}

ACTION=$1
OVS_PROTO=99      # Custom route protocol ID for OVS routes
OVS_PREF=32000    # Custom IP rule preference for OVS rules
OVS_START_SCRIPT="/etc/openvswitch/scripts/startopenVS.sh"
OVS_STOP_SCRIPT="/etc/openvswitch/scripts/stopopenVS.sh"

# Custom firewall chains to isolate OVS rules easily without parsing/guessing
OVS_IPT_CHAIN="OVS_FORWARD"
OVS_EBT_BROUTE="OVS_BROUTING"
OVS_EBT_FILTER="OVS_FORWARD"

# ======================= OvsDisable Logic =======================
if [ "$ACTION" = "OvsDisable" ]; then
    echo "Executing OvsDisable..."

    # 1. Remove OVS specifically tagged routes (proto 99)
    ip -4 route show table all | grep "proto $OVS_PROTO" | while read -r route_line; do
        dest=$(echo "$route_line" | awk '{print $1}')
        table_id=$(echo "$route_line" | awk '{for(i=1;i<=NF;i++) if($i=="table") print $(i+1)}')
        [ -z "$table_id" ] && table_id="main"
        run ip -4 route del $dest table $table_id 2>/dev/null
    done

    ip -6 route show table all | grep "proto $OVS_PROTO" | while read -r route_line; do
        dest=$(echo "$route_line" | awk '{print $1}')
        table_id=$(echo "$route_line" | awk '{for(i=1;i<=NF;i++) if($i=="table") print $(i+1)}')
        [ -z "$table_id" ] && table_id="main"
        run ip -6 route del $dest table $table_id 2>/dev/null
    done

    # 2. Remove OVS specifically tagged IP rules (loop until empty)
    while ip -4 rule show | grep -q "^$OVS_PREF:"; do
        run ip -4 rule del pref $OVS_PREF 2>/dev/null
    done
    while ip -6 rule show | grep -q "^$OVS_PREF:"; do
        run ip -6 rule del pref $OVS_PREF 2>/dev/null
    done

    # 3. Clean up OVS iptables chain and references
    if iptables -t mangle -L $OVS_IPT_CHAIN >/dev/null 2>&1; then
        iptables-save -t mangle | grep " -j $OVS_IPT_CHAIN" | sed 's/^-A/-D/' | while read -r cmd; do
            run iptables -t mangle $cmd 2>/dev/null
        done
        run iptables -t mangle -F $OVS_IPT_CHAIN 2>/dev/null
        run iptables -t mangle -X $OVS_IPT_CHAIN 2>/dev/null
    fi

    if ip6tables -t mangle -L $OVS_IPT_CHAIN >/dev/null 2>&1; then
        ip6tables-save -t mangle | grep " -j $OVS_IPT_CHAIN" | sed 's/^-A/-D/' | while read -r cmd; do
            run ip6tables -t mangle $cmd 2>/dev/null
        done
        run ip6tables -t mangle -F $OVS_IPT_CHAIN 2>/dev/null
        run ip6tables -t mangle -X $OVS_IPT_CHAIN 2>/dev/null
    fi

    # 4. Clean up ebtables custom chains
    if ebtables -t broute -L $OVS_EBT_BROUTE >/dev/null 2>&1; then
        while run ebtables -t broute -D BROUTING -j $OVS_EBT_BROUTE 2>/dev/null; do :; done
        run ebtables -t broute -F $OVS_EBT_BROUTE 2>/dev/null
        run ebtables -t broute -X $OVS_EBT_BROUTE 2>/dev/null
    fi

    if ebtables -t filter -L $OVS_EBT_FILTER >/dev/null 2>&1; then
        while run ebtables -t filter -D FORWARD -j $OVS_EBT_FILTER 2>/dev/null; do :; done
        run ebtables -t filter -F $OVS_EBT_FILTER 2>/dev/null
        run ebtables -t filter -X $OVS_EBT_FILTER 2>/dev/null
    fi

    # Legacy ebtables cleanup (in case of leftovers from old scripts lacking custom chains)
    if command -v ebtables-save >/dev/null 2>&1; then
        ebtables-save -t broute | grep "interlink" | sed 's/^-A/-D/' | while read -r cmd; do
            run ebtables -t broute $cmd 2>/dev/null
        done
        ebtables-save -t filter | grep "interlink" | sed 's/^-A/-D/' | while read -r cmd; do
            run ebtables -t filter $cmd 2>/dev/null
        done
    else
        ebtables -t broute -L BROUTING | grep "interlink" | while read -r rule; do
            MAC_ADDR=$(echo "$rule" | grep -o -E '([[:xdigit:]]{1,2}:){5}[[:xdigit:]]{1,2}' | head -n 1)
            if [ -n "$MAC_ADDR" ]; then
                while run ebtables -t broute -D BROUTING -i interlink --src "$MAC_ADDR" -j DROP 2>/dev/null; do :; done
                while run ebtables -t broute -D BROUTING -i interlink -s "$MAC_ADDR" -j DROP 2>/dev/null; do :; done
            fi
        done
        while run ebtables -t filter -D FORWARD -i eth+ -o interlink -j DROP 2>/dev/null; do :; done
        while run ebtables -t filter -D FORWARD -i interlink -o eth+ -j DROP 2>/dev/null; do :; done
        while run ebtables -t filter -D FORWARD -i wl+ -o interlink -j DROP 2>/dev/null; do :; done
        while run ebtables -t filter -D FORWARD -i interlink -o wl+ -j DROP 2>/dev/null; do :; done
    fi

    # Record ports attached to brsdn before deleting it, so we can restore them to br0
    OVS_PORTS=""
    if [ -x "/bin/ovs-vsctl" ]; then
        OVS_PORTS=$(/bin/ovs-vsctl list-ports brsdn 2>/dev/null)
    fi

    # 5. Destroy the entire brsdn bridge (removes all attached ports and flows)
    echo "Deleting bridge brsdn along with all its ports and flows..."
    run /bin/ovs-vsctl --if-exists del-br brsdn

    # 6. Restore physical/virtual ports back to br0
    # Note: Route-type WANs were never added to brsdn, so they won't appear in $OVS_PORTS
    # and safely won't be added to br0 here. Only LAN ports (and Bridge-type WANs) are restored.
    for port in $OVS_PORTS; do
        # Exclude internal OVS ports like interlink and dynamic map_port_X
        if [ "$port" != "interlink" ] && ! echo "$port" | grep -q "^map_port_"; then
            echo "Restoring port $port to br0..."
            run brctl addif br0 "$port" 2>/dev/null
        fi
    done

    # 7. Execute system OVS stop script to kill daemons
    if [ -x "$OVS_STOP_SCRIPT" ]; then
        echo "Executing system OVS stop script..."
        run "$OVS_STOP_SCRIPT"
    fi

    echo "OvsDisable operations completed."
    exit 0
fi

# ======================= OvsEnable Logic =======================
if [ "$#" -lt 3 ]; then
    echo "Error: OvsEnable requires WanIf and LanIfList parameters."
    echo "Enable Example: $0 OvsEnable veip0.1 eth1,eth2 1.1.1.1:6653"
    exit 1
fi

WAN_IF=$2
LAN_IF_LIST=$3
CONTROLLER_ARG=$4

# Parse Controller IP and Port (default port 6653 if omitted)
if [ -n "$CONTROLLER_ARG" ]; then
    if echo "$CONTROLLER_ARG" | grep -q ":"; then
        CONTROLLER_IP=$(echo "$CONTROLLER_ARG" | cut -d: -f1)
        CONTROLLER_PORT=$(echo "$CONTROLLER_ARG" | cut -d: -f2)
    else
        CONTROLLER_IP="$CONTROLLER_ARG"
        CONTROLLER_PORT="6653"
    fi
fi

# Check if WAN interface is part of a bridge (Layer 2 WAN)
is_bridge_wan() {
    local iface=$1
    if [ -e "/sys/class/net/$iface/brport" ] || [ -e "/sys/class/net/$iface/master" ]; then
        return 0
    fi
    if command -v brctl >/dev/null 2>&1; then
        if brctl show | grep -q -w "$iface"; then
            return 0
        fi
    fi
    return 1 
}

# Fetch MAC and IPv4 info from br0
get_bridge_info() {
    ORIG_BRIDGE="br0"
    
    if [ ! -d "/sys/class/net/$ORIG_BRIDGE" ]; then
        echo "Error: Bridge $ORIG_BRIDGE does not exist."
        exit 1
    fi

    MAC_ADDR=$(cat /sys/class/net/"$ORIG_BRIDGE"/address)
    if [ -z "$MAC_ADDR" ]; then
        MAC_ADDR=$(ifconfig "$ORIG_BRIDGE" | grep -o -E '([[:xdigit:]]{1,2}:){5}[[:xdigit:]]{1,2}' | head -n 1)
    fi

    WAN_IPV4=$(ip -4 addr show dev "$ORIG_BRIDGE" | grep -w inet | awk '{print $2}' | cut -d/ -f1 | head -n 1)
}

# Helper function to remove an interface from its current Linux bridge
remove_from_bridge() {
    local iface=$1
    local orig_br=""
    
    if [ -e "/sys/class/net/$iface/brport/bridge" ]; then
        # Use ls -l and awk instead of readlink/basename to ensure compatibility with embedded BusyBox
        orig_br=$(ls -l "/sys/class/net/$iface/brport/bridge" | awk -F'/' '{print $NF}')
    elif [ -e "/sys/class/net/$iface/master" ]; then
        orig_br=$(ls -l "/sys/class/net/$iface/master" | awk -F'/' '{print $NF}')
    elif command -v brctl >/dev/null 2>&1; then
        orig_br=$(brctl show | awk 'NF>1 && $1 !~ /^[0-9]/ {br=$1} $NF=="'"$iface"'" {print br}')
    fi

    if [ -n "$orig_br" ]; then
        echo "Removing $iface from Linux bridge $orig_br..."
        run brctl delif "$orig_br" "$iface" 2>/dev/null
    fi
}

# Helper function to set up custom ebtables chains safely
setup_ebtables_rules() {
    local mac=$1
    
    # 1. Broute custom chain
    run ebtables -t broute -N $OVS_EBT_BROUTE 2>/dev/null
    run ebtables -t broute -F $OVS_EBT_BROUTE 2>/dev/null
    while run ebtables -t broute -D BROUTING -j $OVS_EBT_BROUTE 2>/dev/null; do :; done
    run ebtables -t broute -I BROUTING -j $OVS_EBT_BROUTE
    
    run ebtables -t broute -A $OVS_EBT_BROUTE -i interlink --src "$mac" -j DROP

    # 2. Filter custom chain
    run ebtables -t filter -N $OVS_EBT_FILTER 2>/dev/null
    run ebtables -t filter -F $OVS_EBT_FILTER 2>/dev/null
    while run ebtables -t filter -D FORWARD -j $OVS_EBT_FILTER 2>/dev/null; do :; done
    run ebtables -t filter -I FORWARD -j $OVS_EBT_FILTER

    run ebtables -t filter -A $OVS_EBT_FILTER -i eth+ -o interlink -j DROP
    run ebtables -t filter -A $OVS_EBT_FILTER -i interlink -o eth+ -j DROP
    run ebtables -t filter -A $OVS_EBT_FILTER -i wl+ -o interlink -j DROP
    run ebtables -t filter -A $OVS_EBT_FILTER -i interlink -o wl+ -j DROP
}

if [ "$ACTION" = "OvsEnable" ]; then
    KERNEL_VER=$(uname -r)

    # 1. Load required kernel modules
    for mod in nf_defrag_ipv4 nf_defrag_ipv6 nf_conntrack xt_conntrack nf_nat nf_nat_ipv4 nf_nat_ipv6 gre; do
        if command -v modprobe >/dev/null 2>&1; then
            if [ "$mod" = "nf_conntrack" ]; then
                run modprobe "$mod" nf_conntrack_helper=1 2>/dev/null
            else
                run modprobe "$mod" 2>/dev/null
            fi
        else
            [ "$mod" = "nf_conntrack" ] && EXTRA_ARG="nf_conntrack_helper=1" || EXTRA_ARG=""
            find /lib/modules/"$KERNEL_VER" -name "$mod.ko" | while read -r mod_path; do
                run insmod "$mod_path" $EXTRA_ARG 2>/dev/null
                break
            done
        fi
    done

    # Execute system OVS start script (which also creates brsdn)
    if [ -x "$OVS_START_SCRIPT" ]; then
        echo "Executing system OVS start script..."
        run "$OVS_START_SCRIPT"
    else
        echo "Warning: $OVS_START_SCRIPT not found or not executable. Falling back to manual bridge creation."
        run /bin/ovs-vsctl --may-exist add-br brsdn
    fi

    # 2. Branch configuration based on WAN type
    if is_bridge_wan "$WAN_IF"; then
        echo "Executing OVS Setup for Bridge WAN: $WAN_IF, LAN List: $LAN_IF_LIST, Controller: $CONTROLLER_IP:$CONTROLLER_PORT"

        # For Bridge WAN, fetch only MAC address
        MAC_ADDR=$(cat /sys/class/net/br0/address 2>/dev/null)
        [ -z "$MAC_ADDR" ] && MAC_ADDR=$(ifconfig br0 | grep -o -E '([[:xdigit:]]{1,2}:){5}[[:xdigit:]]{1,2}' | head -n 1)

        if [ -z "$MAC_ADDR" ]; then
            echo "Error: Cannot determine MAC address for br0"
            exit 1
        fi

        # Setup interlink
        run /bin/ovs-vsctl --may-exist add-port brsdn interlink -- set interface interlink type=internal
        run ifconfig interlink up
        run brctl addif br0 interlink

        # Use helper function for Ebtables Custom Chains
        setup_ebtables_rules "$MAC_ADDR"

        # Add WAN interface directly as an L2 port
        remove_from_bridge "$WAN_IF"
        run /bin/ovs-vsctl --may-exist add-port brsdn "$WAN_IF"

        # Configure Controller
        run /bin/ovs-vsctl set-controller brsdn tcp:"${CONTROLLER_IP}":"${CONTROLLER_PORT}"
        run /bin/ovs-vsctl set-fail-mode brsdn secure

        run ovs-ofctl add-flow brsdn priority=0,in_port=interlink,actions=output:NORMAL

        # Add LAN ports and simplified L2 flows
        LAN_IFS=$(echo "$LAN_IF_LIST" | tr ',' ' ')
        for lan_if in $LAN_IFS; do
            echo "Adding Layer 2 OVS Flow for port: $lan_if"
            remove_from_bridge "$lan_if"
            run /bin/ovs-vsctl --may-exist add-port brsdn "$lan_if"
            run ovs-ofctl add-flow brsdn priority=0,in_port="$lan_if",actions=output:interlink
        done

    else
        # ======================= Normal NAT/Routed WAN Configuration =======================
        echo "Executing OVS Setup for Routed WAN: $WAN_IF, LAN List: $LAN_IF_LIST, Controller: $CONTROLLER_IP:$CONTROLLER_PORT"

        get_bridge_info

        # Extract index for MAP_PORT
        IDX=$(echo "$WAN_IF" | grep -o '[0-9]\+$')
        if [ -z "$IDX" ]; then
            IDX=1
        fi
        MAP_PORT="map_port_$IDX"
        echo "Using MAP_PORT: $MAP_PORT based on WAN_IF: $WAN_IF"

        # Fatal error check
        if [ -z "$MAC_ADDR" ] || [ -z "$WAN_IPV4" ]; then
            echo "Error: Fatal failure, missing MAC_ADDR ($MAC_ADDR) or WAN_IPV4 ($WAN_IPV4) on br0."
            exit 1
        fi

        # Setup interlink
        run /bin/ovs-vsctl --may-exist add-port brsdn interlink -- set interface interlink type=internal
        run ifconfig interlink up
        run brctl addif br0 interlink

        # Use helper function for Ebtables Custom Chains
        setup_ebtables_rules "$MAC_ADDR"

        # Disable IPv6 and setup MAP_PORT
        run sh -c "echo 1 > /proc/sys/net/ipv6/conf/brsdn/disable_ipv6"
        run /bin/ovs-vsctl --may-exist add-port brsdn "$MAP_PORT" -- set interface "$MAP_PORT" type=internal
        run ifconfig "$MAP_PORT" up
        run ifconfig "$MAP_PORT" hw ether "$MAC_ADDR" up
        run ifconfig "$MAP_PORT" "$WAN_IPV4"

        # Safely clone IPv6
        ip -6 addr show dev "br0" | grep -w inet6 | grep -v "inet6 fe80" | awk '{print $2}' | while read ipv6_addr; do
            run ip -6 addr add "$ipv6_addr" dev "$MAP_PORT" 2>/dev/null
        done

        # Add IP routes and policy rules
        run ip route add 0/0 dev "$WAN_IF" table 2 proto $OVS_PROTO
        run ip -6 route add 0::0/0 dev "$WAN_IF" table 2 proto $OVS_PROTO
        run ip rule add dev "$MAP_PORT" table 2 pref $OVS_PREF
        run ip -6 rule add dev "$MAP_PORT" table 2 pref $OVS_PREF
        
        run ip route add 0/0 dev "$MAP_PORT" table 3 proto $OVS_PROTO
        run ip -6 route add 0::0/0 dev "$MAP_PORT" table 3 proto $OVS_PROTO
        run ip rule add dev "$WAN_IF" table 3 pref $OVS_PREF
        run ip -6 rule add dev "$WAN_IF" table 3 pref $OVS_PREF

        # Add iptables isolation rules safely using custom chains
        run iptables -t mangle -N $OVS_IPT_CHAIN 2>/dev/null
        run iptables -t mangle -F $OVS_IPT_CHAIN 2>/dev/null
        while run iptables -t mangle -D FORWARD -j $OVS_IPT_CHAIN 2>/dev/null; do :; done
        run iptables -t mangle -I FORWARD -j $OVS_IPT_CHAIN
        
        run iptables -t mangle -A $OVS_IPT_CHAIN -i br0 -o "$WAN_IF" -j DROP
        run iptables -t mangle -A $OVS_IPT_CHAIN -o br0 -i "$WAN_IF" -j DROP

        run ip6tables -t mangle -N $OVS_IPT_CHAIN 2>/dev/null
        run ip6tables -t mangle -F $OVS_IPT_CHAIN 2>/dev/null
        while run ip6tables -t mangle -D FORWARD -j $OVS_IPT_CHAIN 2>/dev/null; do :; done
        run ip6tables -t mangle -I FORWARD -j $OVS_IPT_CHAIN
        
        run ip6tables -t mangle -A $OVS_IPT_CHAIN -i br0 -o "$WAN_IF" -j DROP
        run ip6tables -t mangle -A $OVS_IPT_CHAIN -o br0 -i "$WAN_IF" -j DROP

        # Configure Controller
        run /bin/ovs-vsctl set-controller brsdn tcp:"${CONTROLLER_IP}":"${CONTROLLER_PORT}"
        run /bin/ovs-vsctl set-fail-mode brsdn secure
        run ovs-ofctl add-flow brsdn priority=0,in_port=interlink,actions=output:NORMAL

        # Add LAN ports and Layer 3/NAT flows
        LAN_IFS=$(echo "$LAN_IF_LIST" | tr ',' ' ')
        for lan_if in $LAN_IFS; do
            echo "Adding Layer 3/NAT OVS Flows for port: $lan_if"
            remove_from_bridge "$lan_if"
            run /bin/ovs-vsctl --may-exist add-port brsdn "$lan_if"
            run ovs-ofctl add-flow brsdn priority=1,arp,in_port="$lan_if",arp_tpa="$WAN_IPV4",arp_op=1,actions=output:interlink
            run ovs-ofctl add-flow brsdn priority=1,arp,in_port="$lan_if",arp_tpa="$WAN_IPV4",arp_op=2,actions=output:interlink,"$MAP_PORT"
            run ovs-ofctl add-flow brsdn priority=0,in_port="$lan_if",actions=output:interlink
        done
    fi

    echo "OvsEnable operations completed."
else
    echo "Unknown action: $ACTION. Supported actions: OvsEnable, OvsDisable"
    exit 1
fi