#!/bin/sh

# ==========================================
# Script Name: ctPortBind.sh
# Description: Port binding for bridge/route modes on Broadcom ONT/Routers
# ==========================================

usage() {
    echo "Usage: $0 <action_type> <parameters> [-d|--debug]"
    echo "Action types:"
    echo "  bind    <wan_if> <lan_if_list> <service_type | gateway_ip/prefix>"
    echo "  unbind  <wan_if> <lan_if_list>"
    echo ""
    echo "Options:"
    echo "  -d, --debug : (Optional) Print all underlying network configuration commands"
    echo ""
    echo "Service Types (for bridge mode):"
    echo "  internet : Standard internet bridge"
    echo "  other    : Custom service bridge"
    echo ""
    echo "Examples:"
    echo "  $0 bind veip0.1 eth1,eth2 internet"
    echo "  $0 bind veip0.1 eth1 other"
    echo "  $0 unbind veip0.1 eth1,eth2"
    echo "  $0 bind veip0.1 eth1,eth2 20.20.20.2/24 -d"
    echo ""
    echo "Notes:"
    echo "  - unbind : Auto-detects mode and parameters."
    echo "  - bind   : Requires <service_type> (bridge) or <gateway_ip/prefix> (route)."
    echo "  - lan_if_list : Comma-separated list of LAN interfaces (e.g., eth1,eth2)."
    exit 1
}

# ==========================================
# Debug Wrapper & Argument Parsing
# ==========================================
DEBUG_MODE=0
ARGS=""

# Parse arguments to extract -d or --debug anywhere in the argument list
for arg in "$@"; do
    if [ "$arg" = "-d" ] || [ "$arg" = "--debug" ]; then
        DEBUG_MODE=1
    else
        ARGS="$ARGS $arg"
    fi
done

# Re-set positional parameters excluding the debug flag
eval set -- $ARGS

if [ "$DEBUG_MODE" -eq 1 ]; then
    echo "=== DEBUG MODE ENABLED (Config Commands Only) ==="
fi

if [ $# -lt 3 ]; then
    usage
fi

# Function to execute and optionally print configuration commands
run() {
    [ "$DEBUG_MODE" -eq 1 ] && echo "[DEBUG] + $*"
    "$@"
}

# ==========================================
# Readonly Macro Definitions (Constants)
# ==========================================
readonly BCM_TC_IF_ETYPE_ARP=11
readonly BCM_TC_CHAIN_ID_IC_INGRESS_FILTER=1
readonly BCM_TC_CHAIN_ID_IC_PRIMARY=3

readonly WEB_ACCESS_IC_RULE_PRI=25
readonly LOCAL_WEB_RULE_PRI=5000

readonly SKBMARK_POLICY_RTNG_POS=29
readonly SKBMARK_PORT_POS=24

readonly WEB_ACCESS_SKB_MARK_PORT=0x5A
readonly WEB_ACCESS_SKB_MARK=$(printf "0x%x" $(( WEB_ACCESS_SKB_MARK_PORT << SKBMARK_PORT_POS )))
readonly WEB_ACCESS_SKB_MARK_MASK="0xff000000"
readonly FWMARK_MASK="0xe0000000"

readonly RT_TABLE_BASE=200
readonly RT_TABLE_MAX=8
# ==========================================

# Global Variables
INPUT_ACTION=$1
WAN_IF=$2
LAN_IF_LIST=$3
PARAM3=$4

LAN_IFS=$(echo "$LAN_IF_LIST" | tr ',' ' ')

# Validate WAN_IF
case "$WAN_IF" in
    veip0*) ;;
    *)
        echo "Error: <wan_if> must start with 'veip0' (found: $WAN_IF)" >&2
        exit 1
        ;;
esac

# Validate LAN_IF_LIST
for lan in $LAN_IFS; do
    # 1. Prevent overlapping names
    case "$lan" in
        veip*)
            echo "Error: <lan_if_list> cannot contain VEIP interfaces (found: $lan)" >&2
            exit 1
            ;;
        br*)
            echo "Error: <lan_if_list> cannot contain bridge interfaces (found: $lan)" >&2
            exit 1
            ;;
    esac
    
    # 2. Prevent typos by checking if the interface actually exists in the OS
    if [ ! -d "/sys/class/net/$lan" ] && [ "$DEBUG_MODE" -eq 0 ]; then
        echo "Warning: LAN interface '$lan' does not seem to exist in the system." >&2
    fi
done

# ==========================================
# Helper Functions
# ==========================================

# Initialize common variables required by all actions
init_common_vars() {
    IDX=$(echo "$WAN_IF" | grep -oE '[0-9]+$')
    if [ -z "$IDX" ]; then
        echo "Error: Cannot extract index from $WAN_IF" >&2
        exit 1
    fi
    
    # Unified FWMARK calculation for both Bridge and Route modes
    FWMARK=$(printf "0x%x" $(( IDX << SKBMARK_POLICY_RTNG_POS )))
    
    BRIDGE_IF="br${IDX}"
}

init_lan_vars() {
    VFRWD_IF="${LAN_IF}.d"
}

# Dynamically fetch br0 IP and its Hex value
get_br0_ip_info() {
    BR0_IP=$(ip -4 addr show dev br0 2>/dev/null | awk '/inet / {print $2}' | cut -d/ -f1 | head -n 1)
    if [ -z "$BR0_IP" ]; then
        BR0_IP=$(ifconfig br0 2>/dev/null | awk '/inet / {print $2}' | sed 's/addr://' | head -n 1)
    fi
    
    if [ -n "$BR0_IP" ]; then
        BR0_IP_HEX=$(printf "0x%02x%02x%02x%02x" $(echo "$BR0_IP" | tr '.' ' '))
    else
        BR0_IP_HEX=""
    fi
}

# Calculate true Subnet Network Address (e.g., 20.20.20.2 + 24 -> 20.20.20.0/24)
calc_subnet() {
    local ip=$1
    local prefix=$2
    
    local a=$(echo "$ip" | cut -d. -f1)
    local b=$(echo "$ip" | cut -d. -f2)
    local c=$(echo "$ip" | cut -d. -f3)
    local d=$(echo "$ip" | cut -d. -f4)
    
    local p=$prefix
    local m1=0 m2=0 m3=0 m4=0
    
    [ $p -ge 8 ] && { m1=255; p=$((p - 8)); } || { m1=$(( (255 << (8 - p)) & 255 )); p=0; }
    [ $p -ge 8 ] && { m2=255; p=$((p - 8)); } || { m2=$(( (255 << (8 - p)) & 255 )); p=0; }
    [ $p -ge 8 ] && { m3=255; p=$((p - 8)); } || { m3=$(( (255 << (8 - p)) & 255 )); p=0; }
    [ $p -ge 8 ] && { m4=255; p=$((p - 8)); } || { m4=$(( (255 << (8 - p)) & 255 )); p=0; }

    echo "$((a & m1)).$((b & m2)).$((c & m3)).$((d & m4))/$prefix"
}

# Find or allocate a routing table ID
get_routing_table_id() {
    local route_dir="/var/iproute2"
    local route_file="${route_dir}/rt_tables"
    local route_prefix="pr_"
    
    # Remove "." from WAN_IF for matching, ensuring "veip0.1" matches "pr_veip01"
    local clean_wan_if=$(echo "$WAN_IF" | sed 's/\.//g')
    local target_rule="${route_prefix}${clean_wan_if}"

    [ ! -d "$route_dir" ] && mkdir -p "$route_dir" 2>/dev/null
    
    if [ ! -f "$route_file" ]; then
        local i=0
        while [ $i -lt $RT_TABLE_MAX ]; do
            echo "$((RT_TABLE_BASE + i)) ${route_prefix}veip0$((i+1))" >> "$route_file"
            i=$((i+1))
        done
    fi

    local table_idx=0
    while IFS= read -r str_line || [ -n "$str_line" ]; do
        [ $table_idx -ge $RT_TABLE_MAX ] && break
        case "$str_line" in
            *"$target_rule"*) break ;;
        esac
        table_idx=$((table_idx + 1))
    done < "$route_file"
    
    TABLE_ID=$((RT_TABLE_BASE + table_idx))
}

# ==========================================
# Main Logic & Mode Detection
# ==========================================

if ! ifconfig "$WAN_IF" >/dev/null 2>&1 && ! ip link show dev "$WAN_IF" >/dev/null 2>&1; then
    echo "Error: WAN interface '$WAN_IF' does not exist." >&2
    exit 1
fi

WAN_HAS_IP=0
if ifconfig "$WAN_IF" 2>/dev/null | grep -q 'inet ' || ip -4 addr show dev "$WAN_IF" 2>/dev/null | grep -q 'inet '; then
    WAN_HAS_IP=1
fi

if [ "$INPUT_ACTION" = "bind" ]; then
    if [ -z "$PARAM3" ]; then
        echo "Error: Missing parameters for 'bind'. Please specify <service_type> or <gateway_ip/prefix>." >&2
        usage
    fi
    
    IS_GW_IP=0
    case "$PARAM3" in *.*.*.*) IS_GW_IP=1 ;; esac

    if [ "$WAN_HAS_IP" -eq 0 ]; then
        if [ "$IS_GW_IP" -eq 1 ]; then
            echo "Error: <wan_if> ($WAN_IF) is a bridge interface (no IP). The 3rd parameter must be a <service_type> (e.g., 'internet' or 'other'), not a gateway IP/prefix ($PARAM3)." >&2
            exit 1
        fi
        ACTION="bind_bridge"
    else
        if [ "$IS_GW_IP" -eq 0 ]; then
            echo "Error: <wan_if> ($WAN_IF) is a routed interface (has IP). The 3rd parameter must be a <gateway_ip/prefix>, not a service type ($PARAM3)." >&2
            exit 1
        fi
        ACTION="bind_route"
    fi
    [ "$DEBUG_MODE" -eq 1 ] || echo "Auto-detected mode: $ACTION"

elif [ "$INPUT_ACTION" = "unbind" ]; then
    if [ "$WAN_HAS_IP" -eq 1 ]; then
        ACTION="unbind_route"
    else
        ACTION="unbind_bridge"
    fi
    [ "$DEBUG_MODE" -eq 1 ] || echo "Auto-detected mode: $ACTION"
else
    ACTION="$INPUT_ACTION"
fi

init_common_vars

# ==========================================
# Execution Core
# ==========================================
case "$ACTION" in
    bind_bridge)
        SERVICE_TYPE=$PARAM3
        [ "$DEBUG_MODE" -eq 1 ] || echo "Executing bind_bridge: binding $LAN_IF_LIST to $WAN_IF ($SERVICE_TYPE)"

        if [ "$SERVICE_TYPE" = "internet" ] || [ "$SERVICE_TYPE" = "Internet" ]; then
            # Clean up duplicate/stale WAN rules first
            handle_fw1=$(nft -a list chain bridge br_filter Forward 2>/dev/null | awk "/.*$FWMARK.*oifname \\\"$WAN_IF\\\"/ {print \$NF}")
            for h in $handle_fw1; do run nft delete rule bridge br_filter Forward handle $h 2>/dev/null; done
            
            handle_fw2=$(nft -a list chain bridge br_filter Forward 2>/dev/null | awk "/oifname \"$WAN_IF\" meta l4proto ipv4 udp sport 68/ {print \$NF}")
            for h in $handle_fw2; do run nft delete rule bridge br_filter Forward handle $h 2>/dev/null; done

            # Insert WAN rules
            run nft insert rule bridge br_filter Forward meta mark and ${FWMARK_MASK} != ${FWMARK} oifname $WAN_IF counter drop
            run nft add rule bridge br_filter Forward oifname $WAN_IF meta l4proto ipv4 udp sport 68 counter drop 2>/dev/null
        else
            [ ! -d "/sys/class/net/$BRIDGE_IF" ] && run brctl addbr $BRIDGE_IF 2>/dev/null && run ifconfig $BRIDGE_IF up 2>/dev/null
            [ ! -e "/sys/class/net/$BRIDGE_IF/brif/$WAN_IF" ] && run brctl delif br0 $WAN_IF 2>/dev/null && run brctl addif $BRIDGE_IF $WAN_IF 2>/dev/null
        fi

        for LAN_IF in $LAN_IFS; do
            init_lan_vars
            if [ "$SERVICE_TYPE" = "internet" ] || [ "$SERVICE_TYPE" = "Internet" ]; then
                # Clean up existing rule for this LAN_IF to avoid duplicates
                handle_pre=$(nft -a list chain bridge br_filter Prerouting 2>/dev/null | awk "/iifname \\\"$LAN_IF\\\".*$FWMARK/ {print \$NF}")
                for h in $handle_pre; do run nft delete rule bridge br_filter Prerouting handle $h 2>/dev/null; done
                
                run nft insert rule bridge br_filter Prerouting iifname $LAN_IF meta mark set mark or $FWMARK counter continue
            else
                MAC_ADDR=$(ifconfig $BRIDGE_IF | grep -oE '([0-9A-Fa-f]{2}:){5}[0-9A-Fa-f]{2}' | head -n 1)

                run brctl delif br0 $LAN_IF 2>/dev/null
                run brctl addif $BRIDGE_IF $LAN_IF 2>/dev/null
                run ifconfig $LAN_IF 0.0.0.0 2>/dev/null
                run bcm_sendarp -s br0 -d $BRIDGE_IF 2>/dev/null
                run bcm_sendarp -s br0 -d $LAN_IF 2>/dev/null
                
                run ip link add link $LAN_IF name $VFRWD_IF type vfrwd 2>/dev/null
                run ifconfig $VFRWD_IF down 2>/dev/null
                run ifconfig $VFRWD_IF hw ether $MAC_ADDR 2>/dev/null
                run ip link set $VFRWD_IF multicast off 2>/dev/null
                run ifconfig $VFRWD_IF up 2>/dev/null
                run brctl addif br0 $VFRWD_IF 2>/dev/null
                
                run tc filter add dev $LAN_IF ingress pri $LOCAL_WEB_RULE_PRI u32 match mark $WEB_ACCESS_SKB_MARK $WEB_ACCESS_SKB_MARK_MASK action mirred egress redirect dev $VFRWD_IF 2>/dev/null
                
                get_br0_ip_info
                if [ -n "$BR0_IP" ]; then
                    run tc filter del dev $LAN_IF pri $BCM_TC_IF_ETYPE_ARP ingress chain $BCM_TC_CHAIN_ID_IC_INGRESS_FILTER protocol arp flower skip_sw action trap 2>/dev/null
                    run tc filter add dev $LAN_IF ingress pri $WEB_ACCESS_IC_RULE_PRI chain $BCM_TC_CHAIN_ID_IC_PRIMARY protocol ip flower dst_ip $BR0_IP skip_sw action rtrap 6 2>/dev/null
                    run tc filter add dev $LAN_IF ingress pri $((WEB_ACCESS_IC_RULE_PRI + 1)) chain $BCM_TC_CHAIN_ID_IC_PRIMARY protocol arp u32 match u32 $BR0_IP_HEX 0xffffffff at 24 skip_sw action rtrap 6 2>/dev/null
                fi
            fi
        done
        ;;

    unbind_bridge)
        [ "$DEBUG_MODE" -eq 1 ] || echo "Executing unbind_bridge: unbinding $LAN_IF_LIST from $WAN_IF"

        for LAN_IF in $LAN_IFS; do
            init_lan_vars
            if ifconfig "$VFRWD_IF" >/dev/null 2>&1 || ip link show "$VFRWD_IF" >/dev/null 2>&1; then
                SERVICE_TYPE="other"
            else
                SERVICE_TYPE="internet"
            fi

            if [ "$SERVICE_TYPE" = "internet" ]; then
                handle_prerouting=$(nft -a list chain bridge br_filter Prerouting 2>/dev/null | awk "/iifname \\\"$LAN_IF\\\".*$FWMARK/ {print \$NF}")
                for h in $handle_prerouting; do run nft delete rule bridge br_filter Prerouting handle $h 2>/dev/null; done
            else
                run tc filter del dev $LAN_IF ingress pri $LOCAL_WEB_RULE_PRI u32 match mark $WEB_ACCESS_SKB_MARK $WEB_ACCESS_SKB_MARK_MASK action mirred egress redirect dev $VFRWD_IF 2>/dev/null
                run ifconfig $VFRWD_IF down 2>/dev/null
                run brctl delif br0 $VFRWD_IF 2>/dev/null
                run ip link del link $LAN_IF name $VFRWD_IF 2>/dev/null
                
                get_br0_ip_info
                if [ -n "$BR0_IP" ]; then
                    run tc filter add dev $LAN_IF pri $BCM_TC_IF_ETYPE_ARP ingress chain $BCM_TC_CHAIN_ID_IC_INGRESS_FILTER protocol arp flower skip_sw action trap 2>/dev/null
                    run tc filter del dev $LAN_IF ingress pri $WEB_ACCESS_IC_RULE_PRI chain $BCM_TC_CHAIN_ID_IC_PRIMARY protocol ip flower dst_ip $BR0_IP skip_sw action rtrap 6 2>/dev/null
                    run tc filter del dev $LAN_IF ingress pri $((WEB_ACCESS_IC_RULE_PRI + 1)) chain $BCM_TC_CHAIN_ID_IC_PRIMARY protocol arp u32 match u32 $BR0_IP_HEX 0xffffffff at 24 skip_sw action rtrap 6 2>/dev/null
                fi
                
                run brctl delif $BRIDGE_IF $LAN_IF 2>/dev/null
                run brctl addif br0 $LAN_IF 2>/dev/null
                run bcm_sendarp -s br0 -d $BRIDGE_IF 2>/dev/null
                run bcm_sendarp -s br0 -d $LAN_IF 2>/dev/null
            fi
        done

        # Cleanup WAN-level bindings if no more LAN interfaces are bound
        # For internet bridge:
        remaining_lan=$(nft -a list chain bridge br_filter Prerouting 2>/dev/null | grep "$FWMARK")
        if [ -z "$remaining_lan" ]; then
            handle_forward1=$(nft -a list chain bridge br_filter Forward 2>/dev/null | awk "/.*$FWMARK.*oifname \\\"$WAN_IF\\\"/ {print \$NF}")
            for h in $handle_forward1; do run nft delete rule bridge br_filter Forward handle $h 2>/dev/null; done
            
            handle_forward2=$(nft -a list chain bridge br_filter Forward 2>/dev/null | awk "/oifname \"$WAN_IF\" meta l4proto ipv4 udp sport 68/ {print \$NF}")
            for h in $handle_forward2; do run nft delete rule bridge br_filter Forward handle $h 2>/dev/null; done
        fi

        # For other bridge:
        if [ -d "/sys/class/net/$BRIDGE_IF/brif" ]; then
            OTHER_IFS=$(ls /sys/class/net/$BRIDGE_IF/brif/ 2>/dev/null | grep -v "^$WAN_IF$")
            if [ -z "$OTHER_IFS" ]; then
                [ -e "/sys/class/net/$BRIDGE_IF/brif/$WAN_IF" ] && run brctl delif $BRIDGE_IF $WAN_IF 2>/dev/null && run brctl addif br0 $WAN_IF 2>/dev/null
            fi
        fi

        if [ -d "/sys/class/net/$BRIDGE_IF/brif" ]; then
            OTHER_IFS=$(ls /sys/class/net/$BRIDGE_IF/brif/ 2>/dev/null)
            if [ -z "$OTHER_IFS" ]; then
                run ifconfig $BRIDGE_IF down 2>/dev/null
                run brctl delbr $BRIDGE_IF 2>/dev/null
            fi
        fi
        ;;

    bind_route)
        GW_IP=$(echo "$PARAM3" | cut -d'/' -f1)
        PREFIX=$(echo "$PARAM3" | cut -d'/' -f2)
        
        if [ "$PREFIX" = "$PARAM3" ] || [ -z "$PREFIX" ]; then
            PREFIX=24
        fi
        
        SUBNET=$(calc_subnet "$GW_IP" "$PREFIX")
        get_routing_table_id

        [ "$DEBUG_MODE" -eq 1 ] || echo "Executing bind_route: binding $LAN_IF_LIST routing to $WAN_IF (GW: $GW_IP, Subnet: $SUBNET)"
        
        # Add WAN route rules (clean up duplicates first)
        while ip rule show 2>/dev/null | grep -q "fwmark ${FWMARK}/${FWMARK_MASK}"; do
            run ip rule del fwmark ${FWMARK}/${FWMARK_MASK} table $TABLE_ID 2>/dev/null
        done
        run ip rule add fwmark ${FWMARK}/${FWMARK_MASK} table $TABLE_ID 2>/dev/null
        
        run ip route flush table $TABLE_ID 2>/dev/null
        run ip route add $SUBNET dev $WAN_IF table $TABLE_ID 2>/dev/null
        run ip route add default via $GW_IP dev $WAN_IF table $TABLE_ID 2>/dev/null

        for LAN_IF in $LAN_IFS; do
            # Clean up existing rule for this LAN_IF to avoid duplicates
            handle_pre=$(nft -a list chain bridge br_filter Prerouting 2>/dev/null | awk "/iifname \\\"$LAN_IF\\\".*$FWMARK/ {print \$NF}")
            for h in $handle_pre; do run nft delete rule bridge br_filter Prerouting handle $h 2>/dev/null; done

            # Mark the packet for policy routing
            run nft insert rule bridge br_filter Prerouting iifname $LAN_IF meta mark set mark or $FWMARK counter continue 2>/dev/null
        done
        ;;

    unbind_route)
        get_routing_table_id
        GW_IP=$(ip route show table $TABLE_ID 2>/dev/null | grep default | awk '{print $3}')

        [ "$DEBUG_MODE" -eq 1 ] || echo "Executing unbind_route: unbinding $LAN_IF_LIST routing from $WAN_IF"
        
        for LAN_IF in $LAN_IFS; do
            handle_prerouting=$(nft -a list chain bridge br_filter Prerouting 2>/dev/null | awk "/iifname \\\"$LAN_IF\\\".*$FWMARK/ {print \$NF}")
            for h in $handle_prerouting; do run nft delete rule bridge br_filter Prerouting handle $h 2>/dev/null; done
        done

        # Cleanup WAN-level bindings if no more LAN interfaces are bound
        remaining_lan=$(nft -a list chain bridge br_filter Prerouting 2>/dev/null | grep "$FWMARK")
        if [ -z "$remaining_lan" ]; then
            while ip rule show 2>/dev/null | grep -q "fwmark ${FWMARK}/${FWMARK_MASK}"; do
                run ip rule del fwmark ${FWMARK}/${FWMARK_MASK} table $TABLE_ID 2>/dev/null
            done
            run ip route flush table "$TABLE_ID" 2>/dev/null
        fi
        ;;

    *)
        echo "Error: Unknown action type '$INPUT_ACTION'."
        echo "--------------------------------------------------"
        usage
        ;;
esac

exit 0