#!/bin/sh -xe

blksize=$1
tmpdir=$(mktemp -d /tmp/image_encrypt_XXXXX)

echo "blksize = [$blksize], tmpdir = [$tmpdir]"

cp obj/binaries/rootfs.squashfs $tmpdir/rootfs.img
cp build/scripts/encrypt_verity_rootfs.sh $tmpdir

docker build -f build/scripts/Dockerfile.rootfs_enc -t rootfs_enc .
docker run --rm --privileged -v /tmp:/tmp -v /dev:/dev rootfs_enc \
    $tmpdir/encrypt_verity_rootfs.sh $blksize $tmpdir

cp $tmpdir/rootfs.enc \
    $tmpdir/rootfs_key.bin \
    $tmpdir/dm.txt \
    $tmpdir/verity_verify.cmd \
    $tmpdir/verity_verify.out \
    obj/binaries

rm -rf $tmpdir
