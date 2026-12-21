
RDEPENDS_packagegroup-rdk-ccsp-broadband:append = "\
    json-hal-server-dsl \
    ${@'' if d.getVar('BCASDK_CONSUMER') else 'cutest-json-hal-client-dsl'} \
    \
"
