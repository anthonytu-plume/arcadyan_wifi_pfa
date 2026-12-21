# Consumer SDK: GPON HAL server and unit test sources are not in the sanitized SDK
RDEPENDS_packagegroup-rdk-ccsp-broadband:append = "\
    rdkgponmanager \
    ${@'' if d.getVar('BCASDK_CONSUMER') else 'json-hal-server-gpon'} \
    ${@'' if d.getVar('BCASDK_CONSUMER') else 'cutest-json-hal-client-gpon'} \
    \
"

