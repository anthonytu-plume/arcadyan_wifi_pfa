#!/bin/sh

removeAllUpperDevice() {
    for file in /sys/class/net/$1/*
    do
        FileName=$(basename $file)
        if [ ${FileName:0:6} = "upper_" ]; then
            DeviceName=$(echo $FileName | awk -F"_" '{print $2}')
            is_bcm_vlan=$(bcmnetdev getflags $DeviceName |awk -F": " '{if($1=="is_vlan") print $2}')
            if [ $is_bcm_vlan == "1" ]; then
                echo Deleting $DeviceName...
                vlanctl --if-delete $DeviceName > /dev/null
            fi
        fi
    done
}


case "$1" in
    start)
        /usr/bin/json_hal_server_gpon /etc/rdk/conf/gpon_manager_wan_unify_conf.json &
        exit 0
        ;;
    stop)
        removeAllUpperDevice veip0
        kill -9 `pidof /usr/bin/json_hal_server_gpon`
        exit 0
        ;;
esac
