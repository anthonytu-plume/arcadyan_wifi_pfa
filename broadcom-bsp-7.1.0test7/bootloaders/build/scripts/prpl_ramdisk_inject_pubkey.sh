#!/bin/bash
#
# Usage: prpl_ramdisk_inject_pubkey.sh <initramfs.cpio.gz> <smd_public_key.pem> <rootfs_public_key.pem>
# Appends the keys to the given gzipped cpio archive in place.
#
set -e

initramfs=$1
smd_key=$2
rootfs_key=$3
kdf_key=$4
workdir=$(dirname $initramfs)/initramfs-build
rm -rf $workdir
stage=$workdir/files
mkdir -p $stage

echo "injecting SMD public key into initramfs"
mkdir -p $stage/security
cp $smd_key $stage/security/smd_pub.pem
cp $kdf_key $stage/security/key.hex

echo "injecting rootfs public key into initramfs"
mkdir -p $stage/etc/signature
cp $rootfs_key $stage/etc/signature/public.pem

cpio_file=$workdir/initramfs.cpio
gunzip -c $initramfs > $cpio_file
# cpio_file is relative to $stage here
(cd $stage && find . | cpio -A --quiet -H newc -o -R 0:0 --file ../initramfs.cpio)
gzip -9n -c $cpio_file > $initramfs

rm -rf $workdir
