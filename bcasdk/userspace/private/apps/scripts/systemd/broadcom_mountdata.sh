#!/bin/sh

source __DATA_MOUNT_INSTALL_PATH__/mount-data.inc

# remount SRC_DIR as tmpfs, and keep initial files in it
dir_remount()
{
    SRC_DIR="$1"
    SIZE="$2"
    TMP_DIR="/tmp/`basename $SRC_DIR`_tmp"
    cp -a $SRC_DIR $TMP_DIR
    mount -t tmpfs -o size=$SIZE tmpfs $SRC_DIR
    cp -a $TMP_DIR/* $SRC_DIR
    rm -rf $TMP_DIR
}
dir_remount "/var" "30%"
dir_remount "/opt" "10%"
dir_remount "/home" "10%"
dir_remount "/minidumps" "10%"

echo ">>>>> Mounting /data partition start <<<<<"
mount -t tmpfs -o size=128k,mode=0755 tmpfs /mnt
mount_data
echo ">>>>> Mounting /data partition end<<<<<"

# create dst dir for "/nvram -> /data/rdkb_nvram"
mkdir -p /data/rdkb_nvram
touch /data/rdkb_nvram/rbus_support

