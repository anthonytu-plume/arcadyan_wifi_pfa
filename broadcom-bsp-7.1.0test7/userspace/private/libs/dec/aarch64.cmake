# the name of the target operating system
SET(CMAKE_SYSTEM_NAME Linux)
SET(BAS_HOST aarch64-linux)
SET(BAS_HOST_ARCH arm64)
SET(CMAKE_SYSTEM_PROCESSOR aarch64)

# which C and C++ compiler to use
SET(CMAKE_C_COMPILER   /opt/toolchains/crosstools-aarch64-gcc-13.2-linux-5.15-glibc-2.38-binutils-2.41/usr/bin/aarch64-buildroot-linux-gnu-gcc)
SET(CMAKE_CXX_COMPILER /opt/toolchains/crosstools-aarch64-gcc-13.2-linux-5.15-glibc-2.38-binutils-2.41/usr/bin/aarch64-buildroot-linux-gnu-g++)
SET(CMAKE_AR /opt/toolchains/crosstools-aarch64-gcc-13.2-linux-5.15-glibc-2.38-binutils-2.41/usr/bin/aarch64-buildroot-linux-gnu-ar)

# adjust the default behaviour of the FIND_XXX() commands:
# search headers and libraries in the target environment, search
# programs in the host environment
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY BOTH)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE BOTH)

add_compile_options(
  -MMD
  -MP
  -pipe
)
