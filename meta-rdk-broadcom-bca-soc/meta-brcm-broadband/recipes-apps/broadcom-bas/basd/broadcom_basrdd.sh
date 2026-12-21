#!/bin/sh

get_bastype() {
    local bastype

    # Get bastype from command output
    bastype="$(/bin/pspctl dump RdpaWanType 2>/dev/null)"

    # If empty, set default
    if [ -z "$bastype" ]; then
        bastype="rg-eth"
    elif echo "$bastype" | grep -qE 'GPON|XGS'; then
        bastype="rg-gpon"
    elif [ "$bastype" = "EPON" ]; then
        bastype="rg-epon"
    elif [ "$bastype" = "dsl" ]; then
        bastype="rg-dsl"
    else
        bastype="rg-eth"
    fi

    echo "$bastype"
}

get_baspurl() {
    local baspurl

    # Get baspurl from command output
    baspurl="$(syscfg get baspurl 2>/dev/null)"

    # If empty, set default
    if [ -z "$baspurl" ]; then
        baspurl="tcp://192.168.3.2:1883"
    fi
    echo "$baspurl"
}

get_basdbglevel() {
    local basdbglevel

    # Get basdbglevel from command output
    basdbglevel="$(syscfg get basdbglevel 2>/dev/null)"

    # If empty, set default
    if [ -z "$basdbglevel" ]; then
        basdbglevel="5"
    fi
    echo "$basdbglevel"
}

get_basdevid() {
    local basdevid

    # Get basdevid from command output
    basdevid="$(syscfg get basdevid 2>/dev/null)"
    # If empty, set default
    if [ -z "$basdevid" ]; then
        basdevid="$(cat /proc/environment/ethaddr 2>/dev/null)"
        if [ ! -z "$basdevid" ]; then
            # Remove ":"
            basdevid="${basdevid//:/}"
            # Lower format
            basdevid=$(printf '%s\n' "$basdevid" | awk '{print tolower($0)}')
        else
            basdevid="021018000000"
        fi
    fi
    echo "$basdevid"
}

case "$1" in
    start)
        echo "Starting basrdd applications..."
        mkdir -p /var/bas
        if [ ! -e /var/bas/bas.cache ]; then
            echo "" > /var/bas/bas.cache
        fi

        bastype=$(get_bastype)
        baspurl=$(get_baspurl)
        basdbglevel=$(get_basdbglevel)
        basdevid=$(get_basdevid)
        /bin/rdd run -d $basdbglevel -t $bastype -b $baspurl -i $basdevid -p /var/bas/bas.cache &
        sleep 1;
        /bin/rgclient &
        sleep 1;
        /usr/bin/rdd_rds -m 5 &
        ;;

    stop)
        killall rdd_rds 2> /dev/null
        killall rgclient 2> /dev/null
        killall rdd 2> /dev/null
        ;;

    *)
        echo "$0: unrecognized option $1"
        exit 1
        ;;
esac

