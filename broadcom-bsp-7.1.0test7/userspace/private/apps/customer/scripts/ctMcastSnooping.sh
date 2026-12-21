#!/bin/sh

# Check the number of arguments
if [ "$#" -ne 1 ]; then
    echo "Usage: $0 <enable|disable>"
    exit 1
fi

action="$1"
conf_file="/var/mcpd.conf"

# Check if the configuration file exists
if [ ! -f "$conf_file" ]; then
    echo "Error: Configuration file $conf_file not found."
    exit 1
fi

if [ "$action" = "enable" ]; then
    # When snooping is enabled, we disable flooding (set to 0)
    sed -i 's/^igmp-flood-enable.*/igmp-flood-enable 0/' "$conf_file"
    sed -i 's/^mld-flood-enable.*/mld-flood-enable 0/' "$conf_file"
    echo "Mcast snooping enabled (flood-enable set to 0)."
    
elif [ "$action" = "disable" ]; then
    # When snooping is disabled, we enable flooding (set to 1)
    sed -i 's/^igmp-flood-enable.*/igmp-flood-enable 1/' "$conf_file"
    sed -i 's/^mld-flood-enable.*/mld-flood-enable 1/' "$conf_file"
    echo "Mcast snooping disabled (flood-enable set to 1)."
    
else
    echo "Error: Argument must be 'enable' or 'disable'."
    exit 1
fi

# Reload mcpd configuration to apply changes
echo "Executing: mcpctl reload"
mcpctl reload