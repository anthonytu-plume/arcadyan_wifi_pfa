#!/bin/bash
#this is used by developers to build openplat-lite feature in a firmware for xDSL/xPON platforms
# git directory is the directory git openplat-lite is built
# build_directory is the actually platform build root dir, i.e commengine/devel
# build profile is the build profile for the platform, i.e. 963xx_BAS2_LCM_BASESHELL

if [ $# -lt 3 ]; then
  echo "Usage: git_build_image.sh <git directory> <build directory> <profile>"
  exit 1
fi
SRC_DIR=$1
DST_DIR=$2
PROFILE=$3
SRC_FSINSTALL_BIN=$SRC_DIR/fs.install/bin
DST_FSINSTALL_BIN=$DST_DIR/targets/$PROFILE/fs.install/bin
mkdir -p $DST_FSINSTALL_BIN
cp -f $SRC_FSINSTALL_BIN/* $DST_FSINSTALL_BIN
SRC_FSINSTALL_LIB=$SRC_DIR/fs.install/lib
DST_FSINSTALL_LIB=$DST_DIR/targets/$PROFILE/fs.install/lib
mkdir -p $DST_FSINSTALL_LIB
cp -f $SRC_FSINSTALL_LIB/* $DST_FSINSTALL_LIB
cd $DST_DIR
make PROFILE=$PROFILE buildimage
