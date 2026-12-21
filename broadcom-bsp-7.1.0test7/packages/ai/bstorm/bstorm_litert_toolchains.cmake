# CMake toolchain file for the aarch64 cross-toolchain used to build the
# 968375GO_WLAN_WL25DX_BVOICE(SER) profiles in this bca-commengine checkout
# (/opt/toolchains/crosstools-aarch64-gcc-13.4-linux-6.18-glibc-2.41-binutils-2.44,
# a buildroot-generated toolchain -- binaries are prefixed
# "aarch64-buildroot-linux-gnu-", not the "aarch64-linux-*" naming used by
# Broadcom's own stbgcc toolchains).
#
# Pass -Dtoolchain=<dir> pointing at the toolchain's "usr" directory, i.e.
# exactly the $(TOOLCHAIN) value make.toolchain exports for USER_ARCH=aarch64
# in this tree. Optionally pass -Dtoolchain_prefix=<prefix> (binary prefix,
# e.g. $(TOOLCHAIN_BIN_PREFIX)) and -Dtoolchain_sysroot=<dir>
# (e.g. $(TOOLCHAIN_SYSROOT)) for toolchains not using the buildroot naming.

if(BSTORM_TOOLCHAIN_CMAKE_INCLUDED OR CMAKE_PROJECT_NAME STREQUAL CMAKE_TRY_COMPILE)
  return()
endif()
set(BSTORM_TOOLCHAIN_CMAKE_INCLUDED true)

if(NOT DEFINED toolchain)
  message(FATAL_ERROR "missing -D toolchain=<toolchain location> command line option")
endif()

if(NOT DEFINED BRCM_ARCH)
  set(BRCM_ARCH "aarch64" CACHE STRING "" FORCE)
endif()

if(NOT DEFINED toolchain_prefix)
  set(toolchain_prefix "aarch64-buildroot-linux-gnu")
endif()

if(NOT DEFINED toolchain_sysroot)
  set(toolchain_sysroot "${toolchain}/${toolchain_prefix}/sysroot")
endif()

list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES BRCM_ARCH toolchain toolchain_prefix toolchain_sysroot)

set(CMAKE_SYSTEM_NAME Linux)
if(BRCM_ARCH STREQUAL "aarch64")
  set(CMAKE_SYSTEM_PROCESSOR aarch64)
  set(CMAKE_SYSROOT ${toolchain_sysroot})
  set(CMAKE_C_COMPILER ${toolchain}/bin/${toolchain_prefix}-gcc)
  set(CMAKE_CXX_COMPILER ${toolchain}/bin/${toolchain_prefix}-g++)
else()
  message(FATAL_ERROR "Specified architecture is not supported by this toolchain file: ${BRCM_ARCH}")
endif()

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
