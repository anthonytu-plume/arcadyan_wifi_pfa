#!/bin/sh

# This script is a command-line alternative to the web configuration for IPTV Multicast VLAN.
# It replaces the functionality triggered by the following web UI request:
# http://192.168.3.75/ctc/ctiptvvlan.cmd?conName=7_INTERNET_B_VID_1513&mcVlan=200
# 
# It configures Linux 'tc' (Traffic Control) flower rules to properly handle 
# multicast VLAN translation or stripping for specific WAN interfaces.

# Default variables
DEBUG=0
ARGS=""
CONF_FILE="/var/mcpd.conf"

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

# Check the number of arguments
if [ "$#" -lt 1 ]; then
    echo "Usage: $0 <add|del|enable|disable> [wanIf] [mcastVlan] [-d|--debug]"
    echo "  add    : Configure mcpd-mcast-vlan on the corresponding interface with the new mcastVlan."
    echo "  del    : Restore mcpd-mcast-vlan on the corresponding interface to its default unicast VLAN."
    echo "  enable : Configure mcpd-mcast-vlan using the interface's unicast VLAN."
    echo "  disable: Clear mcpd-mcast-vlan configuration in mcpd."
    echo "Example: $0 add veip0.1 200"
    echo "         $0 enable"
    exit 1
fi

action="$1"

# The priority here corresponds to IPTV_VID_CHNAGE_RULE_PRI in the original C code
PRI=6000 

if [ "$action" = "enable" ] || [ "$action" = "disable" ]; then
    # These actions do not need wanIf and mcastVlan
    :
else
    if [ "$#" -lt 3 ]; then
        echo "Usage: $0 <add|del> <wanIf> <mcastVlan> [-d|--debug]"
        exit 1
    fi
    wanIf="$2"
    mcastVlan="$3"

    # Get the corresponding lower_dev path
    # Example: /sys/class/net/veip0.1/lower_veip0.v.100
    lower_path=""
    for p in /sys/class/net/"$wanIf"/lower_*; do
        if [ -e "$p" ] || [ -L "$p" ]; then
            lower_path="$p"
            break
        fi
    done

    if [ -z "$lower_path" ]; then
        echo "Error: lower_dev for $wanIf not found"
        exit 1
    fi

    # Extract the filename, e.g., lower_veip0.v.100
    lower_dev_full="${lower_path##*/}"

    # Remove the "lower_" prefix to get something like veip0.v.100 or veip0
    lower_no_prefix=${lower_dev_full#lower_}

    rxIfName="$wanIf"

    # Separate l2IfName and rxIfVlan
    case "$lower_no_prefix" in
        *.v.*)
            # Extract the part before .v., e.g., veip0.v.100 -> veip0
            l2IfName="${lower_no_prefix%%.v.*}"
            # Extract the number after .v., e.g., veip0.v.100 -> 100
            rxIfVlan="${lower_no_prefix##*.v.}"
            ;;
        *)
            # In case it doesn't contain .v., l2IfName is directly the name without the prefix
            l2IfName="$lower_no_prefix"
            rxIfVlan="-1"
            ;;
    esac
fi

# Custom run function to echo command if debug is on
run() {
    if [ "$DEBUG" -eq 1 ]; then
        echo "[DEBUG] Running: $@"
    fi
    "$@"
}

# Helper function to extract VLAN ID from a network interface
get_vlan_from_iface() {
    local iface="$1"
    local lower_path=""
    for p in /sys/class/net/"$iface"/lower_*; do
        if [ -e "$p" ] || [ -L "$p" ]; then
            lower_path="$p"
            break
        fi
    done
    
    if [ -n "$lower_path" ]; then
        local lower_dev_full="${lower_path##*/}"
        local lower_no_prefix="${lower_dev_full#lower_}"
        case "$lower_no_prefix" in
            *.v.*) echo "${lower_no_prefix##*.v.}" ;;
        esac
    fi
}

update_mcpd_vlan() {
    local act="$1"
    local iface="$2"
    local vlan="$3"
    
    if [ ! -f "$CONF_FILE" ]; then
        return
    fi
    
    local current_line=$(sed -n '/^mcpd-mcast-vlan/{p;q;}' "$CONF_FILE" 2>/dev/null)
    
    if [ -z "$current_line" ]; then
        return
    fi
    
    local current_val=${current_line#mcpd-mcast-vlan}
    local new_val=""
    local found=0
    
    # current_val contains multiple items, e.g. "veip0.1:100 veip0.2:200"
    for item in $current_val; do
        local item_iface="${item%%:*}"
        if [ "$item_iface" = "$iface" ]; then
            found=1
            if [ "$act" = "add" ] || [ "$act" = "del" ]; then
                if [ "$vlan" != "-1" ]; then
                    new_val="${new_val:+$new_val }$iface:$vlan"
                fi
            fi
        else
            new_val="${new_val:+$new_val }$item"
        fi
    done
    
    if [ "$act" = "add" ] && [ "$found" -eq 0 ]; then
        if [ "$vlan" != "-1" ]; then
            new_val="${new_val:+$new_val }$iface:$vlan"
        fi
    fi
    
    if [ -z "$new_val" ]; then
        sed -i "s/^mcpd-mcast-vlan.*/mcpd-mcast-vlan/" "$CONF_FILE" 2>/dev/null
    else
        sed -i "s/^mcpd-mcast-vlan.*/mcpd-mcast-vlan $new_val/" "$CONF_FILE" 2>/dev/null
    fi
}

# Helper to manage tc rules
manage_tc_rule() {
    local cmd_action="$1"
    
    if [ "$rxIfVlan" = "-1" ]; then
        run tc filter "$cmd_action" dev "$l2IfName" ingress pri "$PRI" protocol 802.1Q flower vlan_id "$mcastVlan" action vlan pop mirred egress redirect dev "$rxIfName"
    else
        run tc filter "$cmd_action" dev "$l2IfName" ingress pri "$PRI" protocol 802.1Q flower vlan_id "$mcastVlan" action vlan modify id "$rxIfVlan" pass
    fi
}

do_enable() {
    local igmp_ifs mld_ifs all_ifs i j is_dup mcast_vlan_str iface ifVlan

    # Remove existing block first
    sed -i '/^#Begin mcast vlan configuration/,/^#End mcast vlan configuration/d' "$CONF_FILE" 2>/dev/null
    
    # Extract interfaces from igmp-mcast-interfaces and mld-mcast-interfaces
    igmp_ifs=$(sed -n 's/^igmp-mcast-interfaces //p' "$CONF_FILE" 2>/dev/null)
    mld_ifs=$(sed -n 's/^mld-mcast-interfaces //p' "$CONF_FILE" 2>/dev/null)
    
    # Merge and deduplicate manually without using 'sort'
    all_ifs=""
    for i in $igmp_ifs $mld_ifs; do
        is_dup=0
        for j in $all_ifs; do
            if [ "$i" = "$j" ]; then
                is_dup=1
                break
            fi
        done
        if [ "$is_dup" -eq 0 ]; then
            all_ifs="$all_ifs $i"
        fi
    done
    
    mcast_vlan_str=""
    for iface in $all_ifs; do
        if [ -n "$iface" ]; then
            ifVlan=$(get_vlan_from_iface "$iface")
            if [ -n "$ifVlan" ]; then
                mcast_vlan_str="$mcast_vlan_str $iface:$ifVlan"
            fi
        fi
    done
    
    # Append the configuration block
    echo "#Begin mcast vlan configuration" >> "$CONF_FILE"
    echo "#" >> "$CONF_FILE"
    echo "mcpd-mcast-vlan$mcast_vlan_str" >> "$CONF_FILE"
    echo "#" >> "$CONF_FILE"
    echo "#End mcast vlan configuration" >> "$CONF_FILE"
}

# Construct and execute the tc command
if [ "$action" = "add" ]; then
    manage_tc_rule "add"
    
    # Check if mcpd-mcast-vlan exists, if not do enable first
    if ! grep -q "^mcpd-mcast-vlan" "$CONF_FILE" 2>/dev/null; then
        do_enable
    fi
    
    update_mcpd_vlan "add" "$wanIf" "$mcastVlan"
    run mcpctl reload
    
elif [ "$action" = "del" ]; then
    manage_tc_rule "del"
    update_mcpd_vlan "del" "$wanIf" "$rxIfVlan"
    run mcpctl reload

elif [ "$action" = "enable" ]; then
    do_enable
    run mcpctl reload
    
elif [ "$action" = "disable" ]; then
    sed -i '/^#Begin mcast vlan configuration/,/^#End mcast vlan configuration/d' "$CONF_FILE" 2>/dev/null
    run mcpctl reload

else
    echo "Error: action parameter must be 'add', 'del', 'enable' or 'disable'"
    exit 1
fi
