#!/bin/sh
source /etc/profile

case "$ACTION" in
    "add")
        echo "mdev_tc: detected PLUG of $1"
        echo "$1 len ${#1}"
        matched=0
        if [ `expr "$1" : 'eth[0-9]\+'` = ${#1} -a -x "/sys/devices/virtual/net/$1" ]; then
            matched=1
            tc qdisc add dev $1 clsact
            lans=`ethswctl -c getlanall | awk -F ":" '{print $2}' | tr "," "\n"`
            # tc chain id 1~4 are reserved for tc rules of IC,
            # Keep in sync with bcmdrivers/opensource/include/bcm963xx/bcm_tc.h
            if [ -z "`echo $lans|grep $1`" ]; then
                echo "Add GBE tc Ingress Filter rules for $1"
                tc filter add dev $1 ingress prio 1 chain 1 matchall skip_sw action rtrap dhcp
                tc filter add dev $1 ingress prio 9 chain 1 matchall skip_sw action rtrap etype_pppoe_d
                tc filter add dev $1 ingress prio 10 chain 1 matchall skip_sw action rtrap etype_pppoe_s
            else
                echo "Add LAN tc Ingress Filter rules for $1"
                tc filter add dev $1 ingress prio 1 chain 1 matchall skip_sw action rtrap dhcp
                tc filter add dev $1 ingress prio 2 chain 1 matchall skip_sw action rtrap igmp
                tc filter add dev $1 ingress prio 3 chain 1 matchall skip_sw action rtrap mld
                tc filter add dev $1 ingress prio 10 chain 1 matchall skip_sw action rtrap etype_pppoe_s
                tc filter add dev $1 ingress prio 11 chain 1 matchall skip_sw action rtrap etype_arp
                tc filter add dev $1 ingress prio 13 chain 1 matchall skip_sw action rtrap etype_cfm
                tc filter add dev $1 ingress prio 19 chain 1 matchall skip_sw action rtrap mcast
                tc filter add dev $1 ingress prio 20 chain 1 matchall skip_sw action rtrap bcast
                tc filter add dev $1 ingress prio 21 chain 1 matchall skip_sw action rtrap hdr_err
                tc filter add dev $1 ingress prio 24 chain 1 matchall skip_sw action rtrap mcast_control
                cat /proc/config.gz | gunzip | grep -q CONFIG_BCM_PTP_1588
                rc=$?
                if [ ${rc} -eq 0 ]; then
                    # Add PTP 1588 rules
                    tc filter add dev $1 ingress prio 14 chain 1 matchall skip_sw action rtrap etype_ptp_1588
                    tc filter add dev $1 ingress prio 15 chain 1 matchall skip_sw action rtrap l4_ptp_1588
                fi
            fi
        fi
        if [ `expr match "$1" 'gpondef'` = ${#1} -o `expr "$1" : 'epon'` -ne 0 ]; then
            echo "Add WAN tc Ingress Filter rules for $1"
            tc qdisc add dev $1 clsact
            sleep 1
            tc filter add dev $1 ingress prio 10 chain 1 matchall skip_sw action rtrap etype_pppoe_s
            tc filter add dev $1 ingress prio 11 chain 1 matchall skip_sw action rtrap etype_arp
            tc filter add dev $1 ingress prio 20 chain 1 matchall skip_sw action rtrap bcast
            tc filter add dev $1 ingress prio 21 chain 1 matchall skip_sw action rtrap hdr_err
        fi
        if [ `expr match "$1" 'wl[0-9]\+'` = ${#1} ]; then
            matched=1
            echo "Add WLAN tc Ingress Filter rules for $1"
            tc qdisc add dev $1 clsact
            tc filter add dev $1 ingress prio 1 chain 1 matchall skip_sw action rtrap dhcp
            tc filter add dev $1 ingress prio 2 chain 1 matchall skip_sw action rtrap igmp
            tc filter add dev $1 ingress prio 3 chain 1 matchall skip_sw action rtrap mld
            tc filter add dev $1 ingress prio 10 chain 1 matchall skip_sw action rtrap etype_pppoe_s
            tc filter add dev $1 ingress prio 11 chain 1 matchall skip_sw action rtrap etype_arp
            tc filter add dev $1 ingress prio 13 chain 1 matchall skip_sw action rtrap etype_cfm
            tc filter add dev $1 ingress prio 19 chain 1 matchall skip_sw action rtrap mcast
            tc filter add dev $1 ingress prio 20 chain 1 matchall skip_sw action rtrap bcast
            tc filter add dev $1 ingress prio 21 chain 1 matchall skip_sw action rtrap hdr_err
            tc filter add dev $1 ingress prio 24 chain 1 matchall skip_sw action rtrap mcast_control
        fi
        if [ "$matched" -eq 1 ]; then
            if [ ! -f /var/devid ]; then
                cp /proc/environment/ethaddr /var/devid
                ip link set dummy0 up
            fi
            tc filter add dev $1 ingress protocol 0x88b5 prio 8 chain 1 matchall skip_sw action rtrap etype_def_0
            tc filter add dev $1 ingress pri 8 u32 match u16 0x88b5 0xffff at -2 action loopdetect action continue
            tc filter add dev $1 egress pri 9 u32 match u16 0x88b5 0xffff at -2 action loopdetect
        fi
        ;;
    "remove")
        echo "mdev_tc: detected UNPLUG of $1"
        ;;
esac

