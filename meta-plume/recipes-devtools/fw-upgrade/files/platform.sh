# /proc/device-tree/compatible is a NUL-separated list of strings; convert
# the NULs to newlines and take the first (most-specific) compatible so the
# case matches below are exact and not a concatenation of several strings.
board_name=$(tr '\0' '\n' < /proc/device-tree/compatible | head -n1)
. /lib/upgrade/nand.sh
. /lib/upgrade/mmc.sh
. /lib/upgrade/fit.sh

# BananaPi R4: SD-card single-slot upgrade.
# Writes fitImage + DTB to p3 (FAT/boot) and ext4 rootfs to p4.
#
# Single source of truth for the DTB basename: written at image-install
# time by the fw-upgrade bbappend, derived from KERNEL_DEVICETREE_mt7988_bpi4_sd.
# Fallback only covers the case where this file went missing on the running
# system; the recipe always installs it.
BPI_R4_DTB_NAME=$(cat /lib/upgrade/bpi-r4-dtb-name 2>/dev/null)
[ -z "${BPI_R4_DTB_NAME}" ] && BPI_R4_DTB_NAME="mt7988a-bananapi-bpi-r4.dtb"

bpi_r4_reboot_now() {
	echo 1 > /proc/sys/kernel/sysrq 2>/dev/null
	if echo b > /proc/sysrq-trigger 2>/dev/null; then
		sleep 5
	fi

	# In-memory BusyBox 'reboot' applet (no disk access required) and
	# the standalone /sbin/reboot binary both invoke reboot(2); they work
	# in the post-supivot ramfs because that ramfs is tmpfs and is not
	# affected by sysrq-u's read-only remount of the original filesystems.
	reboot -f 2>/dev/null || /sbin/reboot -f 2>/dev/null || \
		reboot 2>/dev/null || /sbin/reboot 2>/dev/null
	sleep 5

	# Last-ditch: kill PID 1.  On Linux, init dying causes a kernel
	# panic; with panic=N on the kernel cmdline (or a still-armed
	# hardware watchdog) the box will reset rather than wedge here.
	kill -KILL 1 2>/dev/null
	sleep 5
	return 1
}

bpi_r4_do_upgrade() {
	local tar_file="$1"
	local board_dir rootfs_dev boot_dev dd_status root_status root_size rootfs_size
	local boot_mnt="/tmp/bpi_boot"
	local fit_tmp dtb_tmp fit_path dtb_path dtb_bak

	# The rootfs validation and rootfs-write steps below use 'set -o pipefail'
	# to detect a failing 'tar' in a 'tar | wc' / 'tar | dd' pipeline. If this
	# shell cannot enable pipefail, those gates would see only the second
	# stage's exit status and could treat a truncated/failed tar extraction as
	# success. Fail closed rather than risk flashing an incomplete rootfs.
	if ! ( set -o pipefail ) 2>/dev/null; then
		echo "sysupgrade: shell does not support 'set -o pipefail'; refusing to upgrade"
		return 1
	fi

	# Helper: print error, clean up temps, unmount boot, return failure.
	# Uses the surrounding function's locals (dynamic scope), matches the
	# manual cleanup tail that used to be duplicated after every step.
	_bail() {
		echo "sysupgrade: $1"
		rm -f "${fit_tmp}" "${dtb_tmp}" "${dtb_bak}"
		umount "${boot_mnt}" 2>/dev/null
		return 1
	}

	# Helper: extract a tar member from ${tar_file} into ${2}, validating
	# the result is non-empty.  Returns 0 on success.
	_extract() {
		local member="$1" out="$2"
		if ! tar -x -O -f "${tar_file}" "${board_dir}/${member}" 2>/dev/null > "${out}"; then
			echo "sysupgrade: ${member} extraction failed"
			return 1
		fi
		if [ ! -s "${out}" ]; then
			echo "sysupgrade: extracted ${member} is empty"
			return 1
		fi
		return 0
	}

	# Use GNU tar's --occurrence=1 + --wildcards for an early exit on the
	# first match instead of enumerating the whole archive.  Fall back to
	# the slower 'tar tf | grep' for tar implementations that don't have
	# those flags (BusyBox tar in the ramfs supports them in practice).
	board_dir=$(tar -t --occurrence=1 --wildcards -f "${tar_file}" 'sysupgrade-*/' 2>/dev/null | head -n1)
	[ -z "${board_dir}" ] && \
		board_dir=$(tar -t -f "${tar_file}" 2>/dev/null | grep -m1 '^sysupgrade-[^/]*/$')
	board_dir=${board_dir%/}
	if [ -z "${board_dir}" ]; then
		echo "sysupgrade: cannot find board directory in tarball"
		return 1
	fi
	echo "sysupgrade: board_dir=${board_dir}"

	rootfs_dev=$(blkid -t "PARTLABEL=rootfs_a" -o device 2>/dev/null)
	[ -z "${rootfs_dev}" ] && rootfs_dev=$(blkid -t "PARTLABEL=root" -o device 2>/dev/null)
	[ -z "${rootfs_dev}" ] && rootfs_dev=/dev/mmcblk0p4
	echo "sysupgrade: rootfs device=${rootfs_dev}"

	# Validate rootfs before changing p3.  platform_check_image() only checks
	# tar magic; a malformed archive with kernel/DTB but no root member must
	# not replace boot artifacts and then reboot into a mismatched rootfs.
	echo "sysupgrade: validating rootfs..."
	set -o pipefail
	root_size=$(tar -x -O -f "${tar_file}" "${board_dir}/root" 2>/dev/null | wc -c)
	root_status=$?
	set +o pipefail
	root_size=${root_size##* }
	if [ ${root_status} -ne 0 ] || [ -z "${root_size}" ] || [ "${root_size}" -eq 0 ]; then
		echo "sysupgrade: rootfs validation failed"
		return 1
	fi
	rootfs_size=$(blockdev --getsize64 "${rootfs_dev}" 2>/dev/null)
	if [ -z "${rootfs_size}" ] || [ "${root_size}" -gt "${rootfs_size}" ]; then
		echo "sysupgrade: rootfs image too large (${root_size} > ${rootfs_size:-unknown})"
		return 1
	fi
	echo "sysupgrade: rootfs size=${root_size} bytes"

	# Write fitImage + DTB to p3 (FAT boot partition) by mounting it directly.
	# vfat is built into the kernel so no module load is needed in the ramdisk.
	# Must be done BEFORE sysrq-u freezes filesystems.
	boot_dev=$(blkid -t "PARTLABEL=boot_a" -o device 2>/dev/null)
	[ -z "${boot_dev}" ] && boot_dev=/dev/mmcblk0p3
	mkdir -p "${boot_mnt}"
	if ! mount -t vfat "${boot_dev}" "${boot_mnt}" 2>/dev/null; then
		echo "sysupgrade: cannot mount ${boot_dev}; aborting"
		return 1
	fi

	# Write boot files via temp files, then rename on success.  Shell
	# redirection truncates the target before tar runs, so writing directly
	# to fitImage/DTB can destroy the old boot files if extraction fails.
	# Extract both files before installing either one so a missing/corrupt DTB
	# cannot leave a new kernel paired with the old DTB/rootfs.
	fit_path="${boot_mnt}/fitImage"
	dtb_path="${boot_mnt}/${BPI_R4_DTB_NAME}"
	fit_tmp="${fit_path}.tmp"
	dtb_tmp="${dtb_path}.tmp"
	dtb_bak="${dtb_path}.bak"
	rm -f "${fit_tmp}" "${dtb_tmp}" "${dtb_bak}"

	echo "sysupgrade: extracting fitImage..."
	_extract kernel "${fit_tmp}" || _bail "kernel extract failed" || return 1

	echo "sysupgrade: extracting DTB..."
	_extract dtb "${dtb_tmp}"    || _bail "DTB extract failed"    || return 1

	# Keep the DTB install rollbackable until fitImage has also been
	# installed.  Otherwise a fitImage rename failure could leave p3 with a
	# new DTB paired with the old kernel/rootfs.
	if [ -e "${dtb_path}" ]; then
		cp "${dtb_path}" "${dtb_bak}" || _bail "failed to back up current DTB" || return 1
	fi

	echo "sysupgrade: installing DTB to ${boot_dev}..."
	mv "${dtb_tmp}" "${dtb_path}" || _bail "failed to install DTB" || return 1

	echo "sysupgrade: installing fitImage to ${boot_dev}..."
	if ! mv "${fit_tmp}" "${fit_path}"; then
		echo "sysupgrade: failed to install fitImage; restoring DTB"
		if [ -e "${dtb_bak}" ]; then
			mv "${dtb_bak}" "${dtb_path}" || echo "sysupgrade: failed to restore previous DTB"
		else
			rm -f "${dtb_path}"
		fi
		_bail "fitImage install failed"
		return 1
	fi
	rm -f "${dtb_bak}"


	sync
	if ! umount "${boot_mnt}"; then
		echo "sysupgrade: failed to unmount ${boot_dev}; aborting"
		return 1
	fi

	# Freeze all filesystems before writing the rootfs block device.
	# sysrq-u remounts the running ext4 (at /mnt after pivot) read-only,
	# which stops the ext4 journal and prevents systemd from restarting
	# services that generate ext4 errors mid-write.  The raw block device
	# /dev/mmcblk0p4 remains writable because dd bypasses the VFS layer.
	echo "sysupgrade: freezing filesystems..."
	echo 1 > /proc/sys/kernel/sysrq
	echo u > /proc/sysrq-trigger
	sleep 1

	# Write ext4 rootfs to block device.
	# Plain dd (no oflag=direct): fills page cache quickly so dd exits in
	# seconds, well before any watchdog or systemd timeout.  sysrq-b below
	# flushes and reboots atomically before any process can corrupt the write.
	echo "sysupgrade: writing rootfs to ${rootfs_dev}..."
	set -o pipefail
	tar -x -O -f "${tar_file}" "${board_dir}/root" 2>/dev/null \
		| dd of="${rootfs_dev}" bs=1M 2>&1
	dd_status=$?
	set +o pipefail

	if [ ${dd_status} -ne 0 ]; then
		echo "sysupgrade: rootfs write failed with status ${dd_status}; rebooting"
		sync
		bpi_r4_reboot_now
		echo "sysupgrade: failed to reboot after rootfs write error"
		return 1
	fi

	echo "sysupgrade: upgrade completed — rebooting"
	sync
	bpi_r4_reboot_now
	echo "sysupgrade: failed to reboot after successful rootfs write"
	return 1
}

platform_do_upgrade() {
	local board=$board_name
	case "$board" in
	mediatek,mt7981-rfb|\
	mediatek,mt7987*|\
	mediatek,mt7988a-rfb)
		export_fitblk_bootdev
		case "$CI_METHOD" in
		emmc)
			mmc_do_upgrade "$1"
			;;
		default)
			default_do_upgrade "$1"
			;;
		ubi)
			CI_KERNPART="firmware"
			ubi_do_upgrade "$1"
			;;
		*)
			if grep "rootfs_data" /proc/mtd; then
				default_do_upgrade "$1"
			fi
			;;
		esac
		;;
	bananapi,bpi-r4*)
		bpi_r4_do_upgrade "$1"
		;;
	*)
		nand_do_upgrade "$1"
		;;
	esac
}

 PART_NAME=firmware

platform_check_image() {
	local board=$board_name
	local magic="$(get_magic_long "$1")"

	[ "$#" -gt 1 ] && return 1

	case "$board" in
	bananapi,bpi-r4*)
		# BananaPi R4 sysupgrade images are tar archives.
		magic="$(dd if="$1" bs=1 skip=257 count=5 2>/dev/null)"
		[ "$magic" != "ustar" ] && {
			echo "Invalid image type."
			return 1
		}
		return 0
		;;
	mediatek,mt7981-rfb|\
	mediatek,mt7987*|\
	mediatek,mt7988a-rfb|\
	bananapi,bpi-r3|\
	bananapi,bpi-r3-mini|\
	cmcc,rax3000m)
		[ "$magic" != "d00dfeed" ] && {
			echo "Invalid image type."
			return 1
		}
		return 0
		;;
	*)
		nand_do_platform_check "$board" "$1"
		return $?
		;;
	esac

	return 0
}
