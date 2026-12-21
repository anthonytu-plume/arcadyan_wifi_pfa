#!/bin/sh
IS_RDK_BUILD=RDK_BUILD_HOLDER
IS_WRT_BUILD=WRT_BUILD_HOLDER
IS_BCMSMESH_BUILD=BCMSMESH_BUILD_HOLDER
IS_BASESHELL_BUILD=BASESHELL_BUILD_HOLDER
source /etc/profile

dev_name=$1
br_name="br0"

# Determine default bridge name based on build type
if [ -n "$IS_WRT_BUILD" ]; then
    br_name="br-lan"
fi

# Debug logging (uncomment for troubleshooting)
# echo "$(date) mdev_wl.sh: dev=$dev_name action=$ACTION" >> /tmp/hotplug.log

#
# Detect the IPC mechanism available:
#   1. RDK: use bcm_dwds_hot_plug.sh
#   2. CMS/BDK/BDK_OPENWRT: use send_cms_msg (requires wlssk)
#   3. Native_OpenWrt_BCMSMESH: use ubus (requires wlssk)
#   4. BASE_SHELL: no wlssk, no send_cms_msg - handle WDS directly
#
detect_ipc_method() {
    if [ -n "$IS_RDK_BUILD" ]; then
        echo "rdk"
    elif [ -x "/bin/send_cms_msg" ]; then
        echo "cms"
    elif [ -n "$IS_BCMSMESH_BUILD" ] && { [ -x "/usr/bin/ubus" ] || [ -x "/bin/ubus" ]; }; then
        echo "ubus"
    elif [ -n "$IS_BASESHELL_BUILD" ]; then
        echo "baseshell"
    else
        echo "none"
    fi
}

#
# Notify wlssk via CMS messaging (CMS/BDK/BDK+OPENWRT builds)
#
notify_cms() {
    local action=$1

    # Below definitions should be synced with
    # userspace/public/libs/cms_util/cms_eid.h and userspace/public/libs/cms_msg/cms_msg.h
    EID_WLSSK=89
    CMS_MSG_WLAN_CHANGED=0x10000300

    # Determine if BDK (wifi_md running) or classic CMS
    if pidof "wifi_md" > /dev/null 2>&1; then
        send_msg_cmd="send_cms_msg -e -c wifi $CMS_MSG_WLAN_CHANGED $EID_WLSSK"
    else
        send_msg_cmd="send_cms_msg -e $CMS_MSG_WLAN_CHANGED $EID_WLSSK"
    fi

    $send_msg_cmd -D "Hotplug $dev_name $action"
    # echo "$send_msg_cmd -D Hotplug $dev_name $action" >> /tmp/hotplug.log
}

#
# Notify wlssk via ubus (Native_OpenWrt+BCMSMESH builds)
#
notify_ubus() {
    local action=$1

    ubus call wlssk.hotplug notify "{\"ifname\":\"$dev_name\",\"action\":\"$action\"}" 2>/dev/null
    # echo "ubus call wlssk.hotplug notify ifname=$dev_name action=$action" >> /tmp/hotplug.log
}

#
# Handle WDS interface add event - bring up and configure
# This is done in the script for faster response (before wlssk processes the event)
#
handle_wds_add() {
    if [ -z "${dev_name##wds*}" ]; then
        ifconfig $dev_name up 2>/dev/null
        if [ -e "/sys/devices/virtual/net/$br_name" ]; then
            brctl stp $br_name on 2>/dev/null
            brctl addif $br_name $dev_name 2>/dev/null
            bcm_sendarp -s $br_name -d $br_name 2>/dev/null
            # echo "WDS $dev_name: added to $br_name, enabled STP" >> /tmp/hotplug.log
        fi
    fi
}

# ============== Main ==============

IPC_METHOD=$(detect_ipc_method)

case "$IPC_METHOD" in
    "rdk")
        # RDK build - use dedicated RDK script
        ACTION=$ACTION INTERFACE=$dev_name /etc/init.d/bcm_dwds_hot_plug.sh net
        ;;

    "cms")
        # CMS/BDK/BDK_OPENWRT build - use CMS messaging
        # Check if wlssk is running
        pidof "wlssk" > /dev/null 2>&1
        if [ "$?" != "0" ]; then
            # echo "The wlssk is not running." >> /tmp/hotplug.log
            exit 1
        fi

        case "$ACTION" in
            "add"|"register"|"pwrup")
                notify_cms "$ACTION"
                handle_wds_add
                ;;
            "remove"|"pwrdn")
                notify_cms "$ACTION"
                ;;
        esac
        ;;

    "ubus")
        # Native_OpenWrt_BCMSMESH build - use ubus
        # Check if wlssk is running
        pidof "wlssk" > /dev/null 2>&1
        if [ "$?" != "0" ]; then
            # echo "The wlssk is not running." >> /tmp/hotplug.log
            exit 1
        fi

        case "$ACTION" in
            "add"|"register"|"pwrup")
                notify_ubus "$ACTION"
                handle_wds_add
                ;;
            "remove"|"pwrdn")
                notify_ubus "$ACTION"
                ;;
        esac
        ;;

    "baseshell")
        # BASE_SHELL build - no wlssk, no CMS, handle WDS add directly
        case "$ACTION" in
            "add"|"register"|"pwrup")
                handle_wds_add
                ;;
        esac
        ;;

    *)
        # No IPC mechanism available
        # echo "mdev_wl.sh: No IPC method available" >> /tmp/hotplug.log
        exit 1
        ;;
esac

exit 0
