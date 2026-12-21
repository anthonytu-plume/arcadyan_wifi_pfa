#!/bin/sh -xe

blksize=$1
tmpdir=$2

echo "blksize = [$blksize] tmpdir [$tmpdir]"

cd $tmpdir

dd if=/dev/random of=rootfs_key.bin bs=1 count=32

echo "Encrypt rootfs: start"
st=$(stat -c "%s" rootfs.img)
siz=$(( st / 1024 + 4 ))
dd if=/dev/zero of=rootfs.enc bs=1024 count=0 seek=$siz

loop=`losetup --show -f rootfs.enc`
echo "Got [$loop]"

maptmp="tmp_${tmpdir##*/}"
cryptsetup -d rootfs_key.bin -s 256 -c aes-xts-plain64 create $maptmp $loop
dd if=rootfs.img of=/dev/mapper/$maptmp

dmsetup table --showkeys $maptmp > dm.txt
dmsetup remove $maptmp
losetup -d $loop
echo "Encrypt rootfs: done"

echo "veritysetup: start"
elen=$(stat -c "%s" rootfs.enc)
echo "elen = [$elen]"
veritysetup format --data-block-size=$blksize --hash-block-size=$blksize --hash-offset=$elen rootfs.enc rootfs.enc > verity.out

get_verity_out_param ()
{
    sed -n "s/^$1:[[:space:]]*//p" verity.out
}

dblocks=$(get_verity_out_param "Data blocks")
root_hash=$(get_verity_out_param "Root hash")
salt=$(get_verity_out_param "Salt")
hashstart=$(($dblocks + 1))
numsect=$((($dblocks*$blksize)/512));

echo "dblocks = [$dblocks], root_hash = [$root_hash], salt = [$salt], hashstart = [$hashstart], numsect = [$numsect]"

dm=$(cat dm.txt | awk '{ $(NF-1)="/dev/dm-0"; print }')
echo "dm = [$dm]"
mapper="/dev/dm-1:lroot,,,ro, 0 $numsect verity 1 %DEVICE% %DEVICE% $blksize $blksize $dblocks $hashstart sha256 $root_hash $salt 1 check_at_most_once ; lroot2,,,ro,$dm"
echo "mapper = [$mapper]"
echo "$mapper" > dm.txt

vercmd="veritysetup verify --hash-offset=$elen rootfs.enc rootfs.enc $root_hash $salt --debug"
echo $vercmd > verity_verify.cmd
$vercmd > verity_verify.out

echo "veritysetup: done"
