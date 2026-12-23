# Broadcom's curl bbappend enables nghttp2 for every variant, including curl-native.
# That creates: cmake-native -> curl-native -> nghttp2-native -> cmake-native.
# Keep nghttp2 for the target build only.
PACKAGECONFIG:remove:class-native = "nghttp2"
