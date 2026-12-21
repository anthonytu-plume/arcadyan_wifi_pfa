#!/bin/sh
##########################################################################
# If not stated otherwise in this file or this component's Licenses.txt
# file the following copyright and licenses apply:
#
# Copyright 2018 RDK Management
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
# http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
##########################################################################

##########################################################################
#   Copyright [2018] [Cisco Systems, Inc.]
#
#   Licensed under the Apache License, Version 2.0 (the "License");
#   you may not use this file except in compliance with the License.
#   You may obtain a copy of the License at
#
#       http://www.apache.org/licenses/LICENSE-2.0
#
#   Unless required by applicable law or agreed to in writing, software
#   distributed under the License is distributed on an "AS IS" BASIS,
#   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
#   See the License for the specific language governing permissions and
#   limitations under the License.
#########################################################################

source /etc/utopia/service.d/hostname_functions.sh
source /etc/utopia/service.d/ulog_functions.sh
source /etc/utopia/service.d/event_handler_functions.sh

SERVICE_NAME="bridge"

POSTD_START_FILE="/tmp/.postd_started"

#Separate routing table used to ensure that responses from the web UI go directly to the LAN interface, not out erouter0
BRIDGE_MODE_TABLE=69

#--------------------------------------------------------------
# Enslave a physical or virtual interface to a bridge
#
# Takes parameters :
#   $1  : the name of the interface to enslave
#   $2  : the name of the interface to enslave it to
#--------------------------------------------------------------
enslave_a_interface() {
   ip link set "$1" up
   ip link set "$1" allmulticast on
   brctl addif "$2" "$1"  2> /dev/null
}

#--------------------------------------------------------------
# service_init
#--------------------------------------------------------------
service_init ()
{
    # Get all provisioning data
    # Figure out the names and addresses of the lan interface
    #
    # SYSCFG_lan_ethernet_physical_ifnames is the physical ethernet interfaces that
    # will be part of the lan
    #
    # SYSCFG_lan_wl_physical_ifnames is the names of each wireless interface as known
    # to the operating system

    SYSCFG_FAILED='false'
    FOO=`utctx_cmd get bridge_mode lan_ifname cmdiag_ifname lan_ethernet_physical_ifnames lan_wl_physical_ifnames wan_physical_ifname lan_ipaddr lan_netmask bridge_default_gateway bridge_nameserver1 bridge_nameserver2 bridge_nameserver3 bridge_domain hostname`
    eval "$FOO"
    if [ $SYSCFG_FAILED = 'true' ] ; then
       ulog bridge status "$PID utctx failed to get some configuration data"
       ulog bridge status "$PID BRIDGE CANNOT BE CONTROLLED"
       exit
    fi

    if [ -z "$SYSCFG_hostname" ] ; then
       SYSCFG_hostname="Utopia"
    fi

    LAN_IFNAMES="$SYSCFG_lan_ethernet_physical_ifnames"

    # if we are using wireless interfafes then add them
    if [ -n "$SYSCFG_lan_wl_physical_ifnames" ] ; then
       LAN_IFNAMES="$LAN_IFNAMES $SYSCFG_lan_wl_physical_ifnames"
    fi
}

#Create a virtual lan0 management interface and connect it to the bride
#Also prevent this interface from sending any packets to the DOCSIS bridge
virtual_interface()
{
    echo "Inside virtual_interface $1"
    if [ "$1" = "enable" ] ; then
        ip link add name "$SYSCFG_cmdiag_ifname" type veth peer name l"$SYSCFG_cmdiag_ifname"
        ifconfig l"$SYSCFG_cmdiag_ifname" promisc up
        ifconfig "$SYSCFG_cmdiag_ifname" "$SYSCFG_lan_ipaddr" netmask "$SYSCFG_lan_netmask" up
        virtual_interface_ebtables_rules enable
    else
        ifconfig "$SYSCFG_cmdiag_ifname" down 2> /dev/null
        ifconfig l"$SYSCFG_cmdiag_ifname" down 2> /dev/null
        ip link del "$SYSCFG_cmdiag_ifname" 2> /dev/null
        virtual_interface_ebtables_rules disable
    fi
}

virtual_interface_ebtables_rules ()
{
    CMDIAG_MAC=`cat /sys/class/net/"$SYSCFG_cmdiag_ifname"/address`
    for iface in eth0 erouter0; do
        if [ -e /sys/class/net/$iface/address ]; then
            EROUTER_MAC=$(cat /sys/class/net/$iface/address)
            [ -n "$EROUTER_MAC" ] && break
        fi
    done
    # Optional: handle the case where no MAC address was found
    if [ -z "$EROUTER_MAC" ]; then
        echo "No valid MAC address found for eth0, or erouter0."
    fi
    BRIDGE_NAME=$SYSCFG_lan_ifname
    LAN_IP=$SYSCFG_lan_ipaddr
    if [ "$1" = "enable" ] ; then
        ##Filter table
        #--------------------------------------------------------------------------------------
        #####Forward rules for virtual interface(Dont allow lan0 to send traffic to erouter0)
        #--------------------------------------------------------------------------------------

        ebtables -N BRIDGE_FORWARD_FILTER
        ebtables -F BRIDGE_FORWARD_FILTER 2> /dev/null
        ebtables -I FORWARD -j BRIDGE_FORWARD_FILTER
        ebtables -A BRIDGE_FORWARD_FILTER -s "$CMDIAG_MAC" -o erouter0 -j DROP
        ebtables -A BRIDGE_FORWARD_FILTER -j RETURN

        ##NAT TABLE
        #--------------------------------------------------------------------------------------
        ####Redirect traffic destined to lan0 IP to lan0 MAC address from brlan0(Prerouting rules)
        #--------------------------------------------------------------------------------------
        ebtables -t nat -N BRIDGE_REDIRECT
        ebtables -t nat -F BRIDGE_REDIRECT 2> /dev/null
        ebtables -t nat -I PREROUTING -j BRIDGE_REDIRECT
        ebtables -t nat -A BRIDGE_REDIRECT --logical-in "$BRIDGE_NAME" -p ipv4 --ip-dst "$LAN_IP" -j dnat --to-destination "$CMDIAG_MAC"
        ebtables -t nat -A BRIDGE_REDIRECT -j RETURN

        ###BROUTE TABLE
        #--------------------------------------------------------------------------------------
        #DROP target in this BROUTING chain actually broutes the frame(frame has to be routed)
        #--------------------------------------------------------------------------------------
        ebtables -t broute -A BROUTING -i erouter0 -d "$EROUTER_MAC" -j redirect --redirect-target DROP

    else
        ebtables -D FORWARD -j BRIDGE_FORWARD_FILTER 2> /dev/null
        ebtables -X BRIDGE_FORWARD_FILTER 2> /dev/null
        ebtables -t nat -D PREROUTING -j BRIDGE_REDIRECT 2> /dev/null
        ebtables -t nat -X BRIDGE_REDIRECT 2> /dev/null
    fi
}

wan_wait ()
{
    retry=0
    WAN_INTERFACE=erouter0
    if [ ! -f /tmp/wan_ip_assigned_to_erouter0 ]; then
        while [ "30" -ge "$retry" ]
        do
            sleep 1
            retry=`expr $retry + 1`
            #Make sure WAN interface has an IP address before mounting to brlan0
            WAN_IP=`ifconfig -a "$WAN_INTERFACE" | grep inet | grep -v inet6 | tr -s " " | cut -d ":" -f2 | cut -d " " -f1`
            if [ -n "$WAN_IP" ] ; then
               touch /tmp/wan_ip_assigned_to_erouter0
               break
            fi
        done
    fi
}

add_to_group()
{
    wan_wait

    bridge_dir="/sys/class/net/$SYSCFG_lan_ifname"
    lan_ethernet_ifname=`syscfg get lan_ethernet_physical_ifnames`

    if [  -d "$bridge_dir" ] ;then
        bridge_status=`cat /sys/class/net/"$SYSCFG_lan_ifname"/operstate`
        if [ "$bridge_status" = "down" ] ; then
           echo "brctl addbr $SYSCFG_lan_ifname"
           brctl addbr "$SYSCFG_lan_ifname"
           ip link set "$SYSCFG_lan_ifname" up
        fi
    else
        echo "brctl addbr $SYSCFG_lan_ifname"
        brctl addbr "$SYSCFG_lan_ifname"
        ip link set "$SYSCFG_lan_ifname" up
    fi

    IFS=' ' read -r -a lan_ethernet_ifname_array <<< "$lan_ethernet_ifname"
    for lan_ethernet_ifname_loop in "${lan_ethernet_ifname_array[@]}"
    do
        enslave_a_interface $lan_ethernet_ifname_loop $SYSCFG_lan_ifname
    done

    wan_if=`syscfg get wan_physical_ifname`

    enslave_a_interface l"$SYSCFG_cmdiag_ifname" $SYSCFG_lan_ifname
    enslave_a_interface $wan_if $SYSCFG_lan_ifname

    brctl delif "$SYSCFG_lan_ifname" wlan0 2> /dev/null
    brctl delif "$SYSCFG_lan_ifname" wlan1 2> /dev/null

    bridge_curr_status=`ifconfig -a "$SYSCFG_lan_ifname" | grep "inet addr" | cut -d ':' -f2 | cut -d ' ' -f1`
    if [ "$bridge_curr_status" != " " ]; then
        if [ "$SYSCFG_lan_netmask" = "255.255.255.0" ] ; then
            subnet=24
        elif [ "$SYSCFG_lan_netmask" = "255.0.0.0" ] ; then
            subnet=8
        else
            subnet=24
        fi
        ip addr del $SYSCFG_lan_ipaddr/$subnet dev $SYSCFG_lan_ifname
    fi
}

del_from_group()
{
    brctl addif "$SYSCFG_lan_ifname" wlan0 2> /dev/null
    brctl addif "$SYSCFG_lan_ifname" wlan1 2> /dev/null

    wan_if=`syscfg get wan_physical_ifname`
    brctl delif $SYSCFG_lan_ifname l"$SYSCFG_cmdiag_ifname" "$wan_if"
}

filter_local_traffic()
{
     if [ "$1" = "enable" ] ; then
        ebtables -N BRIDGE_OUTPUT_FILTER
        ebtables -F BRIDGE_OUTPUT_FILTER 2> /dev/null
        ebtables -I OUTPUT -j BRIDGE_OUTPUT_FILTER

        ebtables -A BRIDGE_OUTPUT_FILTER --logical-out "$SYSCFG_lan_ifname" -j DROP
        ebtables -A BRIDGE_OUTPUT_FILTER -o erouter0 -j DROP

        #Return from filter chain
        ebtables -A BRIDGE_OUTPUT_FILTER -j RETURN
     else
        ebtables -D OUTPUT -j BRIDGE_OUTPUT_FILTER
        ebtables -X BRIDGE_OUTPUT_FILTER
     fi
}


routing_rules(){
    if [ "$1" = "enable" ] ; then
        #Send responses from $SYSCFG_lan_ifname IP to a separate bridge mode route table
        ip rule add from "$SYSCFG_lan_ipaddr" lookup $BRIDGE_MODE_TABLE
        ip route add table $BRIDGE_MODE_TABLE default dev "$SYSCFG_cmdiag_ifname"

    else
        ip rule del from "$SYSCFG_lan_ipaddr" lookup $BRIDGE_MODE_TABLE
        ip route flush table $BRIDGE_MODE_TABLE
    fi
}

block_bridge(){
    ebtables -A FORWARD -i erouter0 -j DROP
}

#Unblock bridged traffic through erouter0
unblock_bridge(){
    ebtables -D FORWARD -i erouter0 -j DROP
}

# start mcast service for bridge
start_bridge_mcast() {
    # change mcpd.conf
    cp /etc/utopia/mcast/mcpd_bridge.conf /var/mcpd.conf
    # restart mcpd
    mcpctl reload
}
start_router_mcast() {
    # change mcpd.conf
    cp /etc/utopia/mcast/mcpd.conf /var/mcpd.conf
    # restart mcpd
    mcpctl reload
}
#--------------------------------------------------------------
# service_start
#--------------------------------------------------------------
service_start ()
{
    wait_till_end_state ${SERVICE_NAME}
    STATUS=`sysevent get ${SERVICE_NAME}-status`
    echo "sysevent get ${SERVICE_NAME}-status $STATUS"
    if [ "started" != "$STATUS" ] ; then
        sysevent set ${SERVICE_NAME}-errinfo
        sysevent set ${SERVICE_NAME}-status starting

        block_bridge
        #create lan0 interface and write ebtable rules
        virtual_interface enable
        routing_rules enable
        add_to_group
        filter_local_traffic enable
        unblock_bridge

        conntrack -F 2> /dev/null
        start_bridge_mcast

        prepare_hostname
        if [  -f /tmp/wifi_initialized ];then
            sysevent set ${SERVICE_NAME}-errinfo
            sysevent set ${SERVICE_NAME}-status started
        else
            sleep 60
            sysevent set ${SERVICE_NAME}-errinfo
            sysevent set ${SERVICE_NAME}-status started
        fi

    fi
}

#--------------------------------------------------------------
# service_stop
#--------------------------------------------------------------
service_stop ()
{
    wait_till_end_state ${SERVICE_NAME}

    sysevent set ${SERVICE_NAME}-errinfo
    sysevent set ${SERVICE_NAME}-status stopping

    block_bridge
    del_from_group
    #Disconnect management interface
    virtual_interface disable
    filter_local_traffic disable
    routing_rules disable
    unblock_bridge

    conntrack -F 2> /dev/null
    start_router_mcast
    sysevent set ${SERVICE_NAME}-errinfo
    sysevent set ${SERVICE_NAME}-status stopped
}

#------------------------------------------------------------------
# ENTRY
#------------------------------------------------------------------

INSTANCE=`sysevent get primary_lan_l2net`
LAN_NETMASK=`syscfg get lan_netmask`

service_init
echo "service_bridge.sh called with $1 $2" > /dev/console
case "$1" in
    "${SERVICE_NAME}-start")
        firewall firewall-stop
        service_start
        if [ ! -f "$POSTD_START_FILE" ];
        then
            touch $POSTD_START_FILE
            execute_dir /etc/utopia/post.d/
        fi
        #gw_lan_refresh
        sysevent set firewall-restart
        ;;
    "${SERVICE_NAME}-stop")
        service_stop
        if [ ! -f "$POSTD_START_FILE" ];
        then
            touch $POSTD_START_FILE
            execute_dir /etc/utopia/post.d/
        fi
        #gw_lan_refresh
        sysevent set firewall-restart

      ;;
    "${SERVICE_NAME}-restart")
        sysevent set lan-restarting 1
        service_stop
        service_start
        sysevent set lan-restarting 0
        ;;
    *)
        echo "Usage: service-${SERVICE_NAME} [ ${SERVICE_NAME}-start | ${SERVICE_NAME}-stop | ${SERVICE_NAME}-restart]" > /dev/console
        exit 3
        ;;
esac
