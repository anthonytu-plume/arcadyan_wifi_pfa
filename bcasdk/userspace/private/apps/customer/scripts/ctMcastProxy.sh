#!/bin/sh

# 1. Check the number of arguments
if [ "$#" -lt 2 ]; then
    echo "Usage: $0 <add|del> <wanIf> [ipv4|ipv6|all]"
    echo "Example: $0 add veip0.1 all"
    exit 1
fi

action="$1"
wanIf="$2"
ipver="$3"

# Validate action
if [ "$action" != "add" ] && [ "$action" != "del" ]; then
    echo "Error: Invalid action '$action'. Must be 'add' or 'del'." >&2
    exit 1
fi

# If the third argument is not provided, default to 'all'
if [ -z "$ipver" ]; then
    ipver="all"
elif [ "$ipver" != "ipv4" ] && [ "$ipver" != "ipv6" ] && [ "$ipver" != "all" ]; then
    echo "Error: Invalid IP version '$ipver'. Must be 'ipv4', 'ipv6', or 'all'." >&2
    exit 1
fi

conf_file="/var/mcpd.conf"
if [ ! -f "$conf_file" ]; then
    echo "Error: Configuration file $conf_file not found."
    exit 1
fi

# 2. Determine if wanIf is a Bridge WAN or Route WAN
# Check if there is a record of this interface as a bridge port in /sys/class/net
is_bridge_wan=0
if ls /sys/class/net/*/brif/"$wanIf" >/dev/null 2>&1 || [ -d "/sys/class/net/$wanIf/brport" ]; then
    is_bridge_wan=1
fi

# A helper function to append/delete a specific interface from a configuration line
update_config_key() {
    local key="$1"
    local iface="$2"
    local act="$3"
    
    # If the key does not exist in the configuration file, return directly
    if ! grep -q "^$key" "$conf_file"; then
        return
    fi
    
    # Read the current configuration line
    local current_line=$(grep "^$key" "$conf_file" | head -n 1)
    
    # Remove the key name at the beginning, the rest is the interface list
    local current_val=${current_line#$key}
    
    local new_val=""
    local found=0
    
    # Loop through each space-separated interface using shell word splitting 
    # to avoid compatibility issues with advanced regex
    for item in $current_val; do
        if [ "$item" = "$iface" ]; then
            found=1
        else
            new_val="$new_val $item"
        fi
    done
    
    if [ "$act" = "add" ]; then
        if [ "$found" -eq 0 ]; then
            # If not found, append it to the end
            new_val="$new_val $iface"
        fi
    elif [ "$act" = "del" ]; then
        if [ "$found" -eq 0 ]; then
            # If deleting but it doesn't exist, do nothing
            return
        fi
    else
        echo "Error: action must be 'add' or 'del'"
        exit 1
    fi
    
    # Remove the leading space (if any)
    new_val=${new_val# }
    
    # Write the updated value back to the configuration file
    if [ -z "$new_val" ]; then
        sed -i "s/^$key.*/$key/" "$conf_file"
    else
        sed -i "s/^$key.*/$key $new_val/" "$conf_file"
    fi
}

# 3. Modify the configuration based on wanIf type and IP version
if [ "$is_bridge_wan" -eq 1 ]; then
    echo "Detected $wanIf as Bridge WAN."
    
    if [ "$ipver" = "ipv4" ] || [ "$ipver" = "all" ]; then
        update_config_key "igmp-mcast-interfaces" "$wanIf" "$action"
    fi
    
    if [ "$ipver" = "ipv6" ] || [ "$ipver" = "all" ]; then
        update_config_key "mld-mcast-interfaces" "$wanIf" "$action"
    fi
    
else
    echo "Detected $wanIf as Route WAN."
    
    if [ "$ipver" = "ipv4" ] || [ "$ipver" = "all" ]; then
        update_config_key "igmp-mcast-interfaces" "$wanIf" "$action"
        update_config_key "igmp-proxy-interfaces" "$wanIf" "$action"
    fi
    
    if [ "$ipver" = "ipv6" ] || [ "$ipver" = "all" ]; then
        update_config_key "mld-mcast-interfaces" "$wanIf" "$action"
        update_config_key "mld-proxy-interfaces" "$wanIf" "$action"
    fi
fi

# 4. Reload mcpd configuration to take effect
echo "Executing: mcpctl reload"
mcpctl reload