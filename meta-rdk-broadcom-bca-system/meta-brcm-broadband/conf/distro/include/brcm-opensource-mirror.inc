# Default Broadcom opensource package mirror server configuration
OPENSOURCE_PACKAGE_MIRROR_SERVER = "https://arrakis.ams.broadcom.net/rdk-packages/opensource"
PREMIRRORS_prepend += "git://.*/.*   ${OPENSOURCE_PACKAGE_MIRROR_SERVER} \n"
PREMIRRORS_prepend += "ftp://.*/.*   ${OPENSOURCE_PACKAGE_MIRROR_SERVER} \n"
PREMIRRORS_prepend += "http://.*/.*  ${OPENSOURCE_PACKAGE_MIRROR_SERVER} \n"
PREMIRRORS_prepend += "https://.*/.* ${OPENSOURCE_PACKAGE_MIRROR_SERVER} \n"
