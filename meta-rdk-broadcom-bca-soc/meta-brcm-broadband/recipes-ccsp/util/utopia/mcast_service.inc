#######################################################################
#   Copyright [2022] [Broadcom]
#######################################################################
mcast_service_start(){
    echo "Start mcast $1 service"
    if pidof mcpd > /dev/null 2>&1; then
        echo "mcpd is running, reload $1"
        if [ "$1" = "ipv4" ]; then
            mcpctl reloadipv4
        else
            mcpctl reloadipv6
        fi
    else
        (/bin/mcpd&)
    fi
}

mcast_service_stop(){
    echo "$1 connection state down"
}
