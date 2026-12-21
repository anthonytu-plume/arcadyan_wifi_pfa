# Openplat-lite
## Overview
Openplat-lite has the portable sources to build the applications and
libraries that provides openplat features
## Prerequisites
To complete the instructions below, you first need to clone the Openplat
Lite source code repository:
```
git clone "ssh://<okta-id>@gerrit-bvg-scm.devops.broadcom.net:29418/SW/openplat-lite" && scp -p -P 29418 <okta-id>@gerrit-bvg-scm.devops.broadcom.net:hooks/commit-msg "openplat-lite/.git/hooks/" && (cd "openplat-lite" && git submodule update --init)
```
If you have not used this git server before, please follow the instructions at
https://gerrit-bvg-scm.devops.broadcom.net:8081/admin/repos/SW/openplat-lite
## Build
Environment variables in make.common are exported to underlying makefile
in openplat-lite applications and libraries. These are the variables
that need to be modified for the specific platform for openplat-lite
source to compile.
* The chip architecture
PROFILE_ARCH := armsfp
* All the toolchain variables are defined under Define Toolchain section. They need to be updated appropriately
TOOLCHAIN_TOP := /opt/toolchains/cached/crosstools-arm_softfp-gcc-10.3-linux-4.19-glibc-2.32-binutils-2.36.1
TOOLCHAIN := $(TOOLCHAIN_TOP)/usr
TOOLCHAIN_PREFIX := arm-buildroot-linux-gnueabi

* $(BUILD_DIR) is the root directory where openplat-lite is built.
It is defined in the underlying Bcmbuild.mk in openplat-lite applications
and libraries before importing make.common as following:
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common
* The root directory where libraries and shared header files are installed
BCM_FSBUILD_DIR   := $(BUILD_DIR)/fs.build
* This is where public libraries are installed (3rd party opensource,
Broadcom developed but release to customers in source)
FSBUILD_PUBLIC_LIB_DIR := $(BCM_FSBUILD_DIR)/public/lib
The openplat-lite build depends on the following opensource libraries.
They should be built separately and copied to FSBUILD_PUBLIC_LIB_DIR:
  - curl
  - cjson
  - expat
  - jsonc
  - libuv
  - nghttp2
  - openssl
  - paho.mqtt.c
  - sqlite
  - uriparser
  - websockets
* The opensource header files directory that build referring to
FSBUILD_PUBLIC_INC_DIR := $(BCM_FSBUILD_DIR)/public/include
The header files of the opensource libraries above should be copied to
FSBUILD_PUBLIC_INC_DIR
* The private (normally source are not released) libraries directory
that build referring to
FSBUILD_PRIVATE_LIB_DIR := $(BCM_FSBUILD_DIR)/private/lib
For example, bas-client source expects libas-client.so in FSBUILD_PRIVATE_LIB_DIR
* The Broadcom header files directory that build referring to
FSBUILD_PRIVATE_INC_DIR := $(BCM_FSBUILD_DIR)/private/include
For example, bas-client source expects bas header files in FSBUILD_PRIVATE_LIB_DIR
* The directory contains executable binaries after build is successful
FSINSTALL_BIN_DIR := $(BCM_FSINSTALL_DIR)/bin
* The directory contains libraries after build is successful
FSINSTALL_LIB_DIR := $(BCM_FSINSTALL_DIR)/lib
* The directory contains Openplat packages after build is successful
USERSPACE_DL_MODULES_BEEP_DIR := $(BUILD_DIR)/userspace/dlModules/beep
Note: prebuild_to_git.sh has the sample commands to perform the copy process above.
To build: make
To clean: make clean
After build is done successfully:
* The following Broadcom public libraries are stored at FSBUILD_PUBLIC_LIB_DIR
   - gen_util
   - sys_util
   - bcm_util
   - cms_util
   - cms_msg
* The following Broadcom private library is stored at FSBUILD_PRIVATE_LIB_DIR
   - beeputil
* the following BAS client applications are stored at FSBUILD_BIN_DIR
   - bas_client_openplat
   - bas_rds
   - bas_rg
   - bas_tr471
* The following Broadcom private applications are stored at FSBUILD_PRIVATE_BIN_DIR
   - bcm_msgd
   - lcm_md
   - lcm_oom
   - bbcd
* The pkg_OPS_HOSTEE_1.0_lcmTestSuite_1.0.tar.gz is stored at
  USERSPACE_DL_MODULES_BEEP_DIR. It contains the following applications:
   - lcmMaster
   - lcmRobot
   - lcmSuperRobot
