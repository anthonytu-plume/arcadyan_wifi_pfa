#in SDK, the profile will set Curl to use http2. when prebuilding binaries with
#'do_consumer_release' the halfw binary is dependent on ngthttp2
PACKAGECONFIG:append = " nghttp2"

# nghttp2 PACKAGECONFIG does not set RDEPENDS on libcurl; tie libnghttp2 to libcurl for rootfs.
RDEPENDS:libcurl:append:class-target = "${@bb.utils.contains('PACKAGECONFIG', 'nghttp2', 'libnghttp2', '', d)}"
