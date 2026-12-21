#!/bin/sh
# usage: gen_emmc_linux_raw_img_prpl.sh uboot_fit kernel_fit rootfs_bin linux_raw_img


die() { echo "$*" >&2; exit 2; }  # complain to STDERR and exit with error
needs_arg() { if [ -z "$OPTARG" ]; then die "No arg for --$OPT option"; fi; }

while getopts r:b:-: OPT; do
  # support long options: https://stackoverflow.com/a/28466267/519360
  if [ "$OPT" = "-" ]; then   # long option: reformulate OPT and OPTARG
    OPT="${OPTARG%%=*}"       # extract long option name
    OPTARG="${OPTARG#$OPT}"   # extract long option argument (may be empty)
    OPTARG="${OPTARG#=}"      # if long option argument, remove assigning `=`
  fi
  case "$OPT" in
    b | boot )     needs_arg; bootmb="$OPTARG" ;;
    r | root )     needs_arg; rootmb="$OPTARG" ;;
    ??* )          die "Illegal option --$OPT" ;;  # bad long option
    ? )            exit 2 ;;  # bad short option (error reported via getopts)
  esac
done
shift $((OPTIND-1)) # remove parsed options and args from $@ list

uboot_fit=$1;
kernel_fit=$2;
rootfs_bin=$3;
linux_raw_img=$4;

# Partition sizes in MB. Tweak these to get different partition sizes for your implementation
mfgdata_len_mb=1;
data_len_mb=100;
defaults_len_mb=20;
overhead_len_mb=10;

# Calculate lengths in MB
uboot_len=`stat -c%s $uboot_fit`;
kernel_len=`stat -c%s $kernel_fit`;
rootfs_len=`stat -c%s $rootfs_bin`;
uboot_len_mb=`expr $uboot_len / 1048576 + $overhead_len_mb`;
kernel_len_mb=`expr $kernel_len / 1048576 + $overhead_len_mb`;
rootfs_len_mb=`expr $rootfs_len / 1048576 + $overhead_len_mb`;

if [ -n "$bootmb" ]
then
  uboot_len_mb=$bootmb
fi

if [ -n "$rootmb" ]
then
  rootfs_len_mb=$rootmb
fi

# Partition offsets in MB. No metadata partitions - active/inactive pairs for
# uboot/kernel/rootfs instead, each pair sized identically to its role.
mfgdata_offs_mb=1;
uboot_active_offs_mb=`expr $mfgdata_offs_mb + $mfgdata_len_mb + 1`;
uboot_inactive_offs_mb=`expr $uboot_active_offs_mb + $uboot_len_mb + 1`;
kernel_active_offs_mb=`expr $uboot_inactive_offs_mb + $uboot_len_mb + 1`;
kernel_inactive_offs_mb=`expr $kernel_active_offs_mb + $kernel_len_mb + 1`;
rootfs_active_offs_mb=`expr $kernel_inactive_offs_mb + $kernel_len_mb + 1`;
rootfs_inactive_offs_mb=`expr $rootfs_active_offs_mb + $rootfs_len_mb + 1`;

# Calculate total and truncated image lengths
trunc_len_mb=`expr $rootfs_inactive_offs_mb + $rootfs_len_mb + 1`;
tot_len_mb=`expr $trunc_len_mb + $rootfs_len_mb + $uboot_len_mb + $kernel_len_mb + $data_len_mb + $defaults_len_mb + $overhead_len_mb`;

#echo "$uboot_active_offs_mb $uboot_inactive_offs_mb $kernel_active_offs_mb $kernel_inactive_offs_mb $rootfs_active_offs_mb $rootfs_inactive_offs_mb $tot_len_mb $trunc_len_mb";

# Generate temp full userdata image
rm -f ${linux_raw_img}.temp
dd if=/dev/zero of=${linux_raw_img}.temp bs=1M count=$tot_len_mb;

# Create partitions on full binary
sgdisk -a 512 \
  -n 1:${mfgdata_offs_mb}MiB:+${mfgdata_len_mb}MiB -c 1:mfgdata \
  -n 2:${uboot_active_offs_mb}MiB:+${uboot_len_mb}MiB -c 2:u-boot-active \
  -n 3:${uboot_inactive_offs_mb}MiB:+${uboot_len_mb}MiB -c 3:u-boot-inactive \
  -n 4:${kernel_active_offs_mb}MiB:+${kernel_len_mb}MiB -c 4:kernel-active \
  -n 5:${kernel_inactive_offs_mb}MiB:+${kernel_len_mb}MiB -c 5:kernel-inactive \
  -n 6:${rootfs_active_offs_mb}MiB:+${rootfs_len_mb}MiB -c 6:rootfs-active \
  -n 7:${rootfs_inactive_offs_mb}MiB:+${rootfs_len_mb}MiB -c 7:rootfs-inactive \
  -n 8::+${data_len_mb}MiB -c 8:data \
  -n 9::+${defaults_len_mb}MiB -c 9:defaults \
  ${linux_raw_img}.temp;

# Copy over uboot (active slot only - inactive stays empty until first update)
dd if=$uboot_fit of=${linux_raw_img}.temp bs=1MiB seek=${uboot_active_offs_mb} conv=notrunc;

# Copy over kernel (active slot only)
dd if=$kernel_fit of=${linux_raw_img}.temp bs=1MiB seek=${kernel_active_offs_mb} conv=notrunc;

# Copy over rootfs (active slot only)
dd if=$rootfs_bin of=${linux_raw_img}.temp bs=1MiB seek=${rootfs_active_offs_mb} conv=notrunc;

# Get truncated userdata
rm -f ${linux_raw_img}
dd if=${linux_raw_img}.temp of=${linux_raw_img} bs=1MiB count=${trunc_len_mb} conv=notrunc;
rm -f ${linux_raw_img}.temp
