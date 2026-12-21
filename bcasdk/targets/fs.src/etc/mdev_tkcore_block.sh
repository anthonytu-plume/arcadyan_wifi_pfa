#!/bin/sh
source /etc/profile

PROG=$(basename $0)
SYSFS_DEVPATH="/sys/class/${2}/${1}"
SYSFS_TKCORE_STORAGE="/sys/module/tkcore/parameters/store"
SYSFS_TKCORE_MMCDEV="/sys/module/tkcore/parameters/mmcdev"
SYSFS_TKCORE_VFBIODEV="/sys/module/tkcore/parameters/vfbiodev"

# tinykcore active
if [ ! -e $SYSFS_TKORE_STORAGE ]; then
	exit
fi

# bail out early if not interested in block devices
if [ ! -e $SYSFS_TKCORE_MMCDEV -a ! -e $SYSFS_TKCORE_VFBIODEV ]; then
    exit
fi

tkcore_volname=$(cat $SYSFS_TKCORE_STORAGE)

case "$ACTION" in
    "add")
        if [ ! -z $(echo ${1} | grep "flash-") ]; then
            # tinykcore setup for VFBIO support?
            if [ ! -e $SYSFS_TKCORE_VFBIODEV ]; then
                exit
            fi
            vfbio_volname=$(grep DEVNAME ${SYSFS_DEVPATH}/uevent)
            vfbio_volname=${vfbio_volname#DEVNAME=flash-}
            if [ "$vfbio_volname" != "$tkcore_volname" ]; then
                exit
            fi
            echo ${1} > $SYSFS_TKCORE_VFBIODEV
            exit
        elif [ ! -z $(echo ${1} | grep "mmcblk") ]; then
            # tinykcore setup for MMC support?
            if [ ! -e $SYSFS_TKCORE_MMCDEV ]; then
	            exit
            fi

            mmc_volname=$(grep PARTNAME ${SYSFS_DEVPATH}/uevent)
            mmc_volname=${mmc_volname#PARTNAME=}
            if [ "$mmc_volname" != "$tkcore_volname" ]; then
            	exit
            fi
            echo ${1} > $SYSFS_TKCORE_MMCDEV
        fi
        ;;
    "remove")
        ;;
esac
