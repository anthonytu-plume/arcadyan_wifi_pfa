#!/bin/sh

# list of SATA/AHCI and usb modules (watch out depends)
# in targets/fs.src/etc/init.d/bcm-base-drivers.list
mod='btusbdrv uas usb-storage usblp xhci-plat-hcd xhci-hcd '
mod=$mod'ohci-platform ohci-pci ohci-hcd ehci-platform ehci-pci ehci-hcd usbcore usb-common '
mod=$mod'bcm_bca_usb bcm_bca_sata '
mod=$mod'ahci_platform libahci_platform ahci libahci libata '

usage() {
	cat <<EOF >&2
Usage: $(basename "$0") COMMAND [OPTION]

Disk / USB / SATA module helpers (see bcm-base-drivers.sh for module paths).

Commands:
  suspend          Unmount /dev/sd*, remove SCSI devices, unload modules.
  resume           Load modules from /etc/init.d/bcm-base-drivers.sh (skip if loaded).
  resume usb2only  Same as resume, but load bcm_bca_usb with usb3_enable=0 (USB2-only).
  modules          List which of the tracked modules are currently loaded.

Options:
  -h, --help, help Show this message.

Examples:
  $(basename "$0") suspend
  $(basename "$0") resume
  $(basename "$0") resume usb2only
EOF
}

error_unknown_command() {
	echo "disk.sh: unknown or misspelled command: '$1'" >&2
	echo "disk.sh: expected one of: suspend, resume, modules, help" >&2
	echo "disk.sh: try: $(basename "$0") help" >&2
	exit 1
}

case $1 in
""|-h|--help|help)
	usage
	exit 0
	;;
suspend)
	if [ -n "$2" ]; then
		echo "disk.sh: suspend takes no extra arguments (got: '$2')" >&2
		usage
		exit 1
	fi
	grep ^/dev/sd /proc/mounts | while read d r t o; do
		umount $r || umount -f $r
	done
	while read h s c c i i l l; do
		case $h in Host:)
		echo scsi remove-single-device ${s#scsi} $c $i $l > /proc/scsi/scsi ;;
		esac
	done < /proc/scsi/scsi
	success=0
	for m in ${mod//-/_}; do
		grep -e"^\<$m\>" /proc/modules && rmmod -w $m && { echo $m removed; success=1; }
	done
	[ "$success" -eq 1 ] && exit 0
	;;
resume)
	case "$2" in
	""|usb2only)
		:
		;;
	*)
		echo "disk.sh: invalid option for resume: '$2'" >&2
		echo "disk.sh: valid usage: $(basename "$0") resume [usb2only]" >&2
		exit 1
		;;
	esac
	if [ -n "$3" ]; then
		echo "disk.sh: too many arguments after resume (got: '$3' ...)" >&2
		echo "disk.sh: valid usage: $(basename "$0") resume [usb2only]" >&2
		exit 1
	fi
	grep -e${mod// /.ko -e}KERNELVER= /etc/init.d/bcm-base-drivers.sh | while read i f; do
		m=${f##*/} && m=${m%.ko} && m=${m//-/_};
		if grep -e"^\<$m\>" /proc/modules; then
			echo $m already loaded;
		else
			if [ "$m" = "bcm_bca_usb" ] && [ "$2" = "usb2only" ]; then
				$i $f usb3_enable=0 && echo $m inserted with usb3_enable=0;
			else
				$i $f && echo $m inserted;
			fi
		fi
	done
	;;
modules)
	if [ -n "$2" ]; then
		echo "disk.sh: modules takes no extra arguments (got: '$2')" >&2
		usage
		exit 1
	fi
	for m in ${mod//-/_}; do grep -e"^\<$m\>" /proc/modules; done
	;;
*)
	error_unknown_command "$1"
	;;
esac
