# BitBake download mirror configuration.
# Sources are served from dl_mirror/ via PREMIRRORS.
# See manifests/dl-mirror.xml for the repo project.

PREMIRRORS:prepend = " \
    https?://.*/.*  file://${TOPDIR}/../../dl_mirror/downloads/ \n \
    http://.*/.*    file://${TOPDIR}/../../dl_mirror/downloads/ \n \
    ftp://.*/.*     file://${TOPDIR}/../../dl_mirror/downloads/ \n \
    git://.*/.*     file://${TOPDIR}/../../dl_mirror/downloads/ \n \
    gitsm://.*/.*   file://${TOPDIR}/../../dl_mirror/downloads/ \n \
    "

BB_GIT_SHALLOW = "1"
BB_GIT_SHALLOW_DEPTH = "1"
BB_GENERATE_SHALLOW_TARBALLS = "1"

# Recipes that run `git describe` during configure and are incompatible
# with shallow clones — must have full git history available.
BB_GIT_SHALLOW:pn-gn = "0"
BB_GIT_SHALLOW:pn-gn-native = "0"
BB_GIT_SHALLOW:pn-barton = "0"
