RDEPENDS_packagegroup-rdk-ccsp-broadband:remove = "ccsp-moca"
RDEPENDS_packagegroup-rdk-ccsp-broadband:remove = "ccsp-moca-ccsp"
RDEPENDS_packagegroup-rdk-ccsp-broadband:remove = "sys-resource"

# REFPLTB-250 so far, rpi is not using ccsp-hotspot-kmod,temporarily removed this pkg due to kernel update
RDEPENDS_packagegroup-rdk-ccsp-broadband:remove = "ccsp-hotspot-kmod"

RDEPENDS:packagegroup-rdk-ccsp-broadband:remove = "ccsp-cm-agent-ccsp"
RDEPENDS:packagegroup-rdk-ccsp-broadband:remove = "ccsp-cm-agent"
RDEPENDS:packagegroup-rdk-ccsp-broadband:remove = "ccsp-epon-agent"

# MTA/voice HAL: now built from a pre-built .shipped binary for consumer too
# (see hal-mta-generic_git.bbappend + do_consumer_release voice-forced build).
# hal-mta / ccsp-mta-agent / ccsp-mta-agent-ccsp stay in the rootfs for both
# full SDK and consumer SDK builds.


# Consumer SDK: cutest-* unit test sources and json-hal-server-voice are not in the sanitized SDK
RDEPENDS_packagegroup-rdk-ccsp-broadband:append = "\
    rdk-logger \
    libseshat \
    notify-comp \
    start-parodus \
    json-hal-lib \
    json-hal-server-glue \
    ${@'' if d.getVar('BCASDK_CONSUMER') else 'cutest-platform-hal'} \
    ${@'' if d.getVar('BCASDK_CONSUMER') else 'cutest-ethsw-hal'} \
    ${@'' if d.getVar('BCASDK_CONSUMER') else 'cutest-vlan-hal'} \
    ${@'' if d.getVar('BCASDK_CONSUMER') else 'cutest-fwupgrade-hal'} \
    ${@bb.utils.contains('BRCM_VOICE_ENABLE', 'y', 'json-hal-server-voice', '', d) if not d.getVar('BCASDK_CONSUMER') else ''} \
    ${@bb.utils.contains('BRCM_VOICE_ENABLE', 'y', 'cutest-json-hal-client-voice', '', d) if not d.getVar('BCASDK_CONSUMER') else ''} \
    ${@bb.utils.contains('BRCM_VOICE_ENABLE', 'y', 'cutest-voice-hal', '', d) if not d.getVar('BCASDK_CONSUMER') else ''} \
"
# Include lanmanager
RDEPENDS_packagegroup-rdk-ccsp-broadband:append = " lanmanager "

# Set GWPROVAPP
GWPROVAPP = "${@bb.utils.contains("DISTRO_FEATURES", "rdkb_wan_manager", "", "ccsp-gwprovapp-ethwan", d)}"

# Include cpuprocanalyzer
RDEPENDS_packagegroup-rdk-ccsp-broadband:append = " ${@bb.utils.contains('DISTRO_FEATURES', 'CPUPROCANALYZER_BROADBAND', 'cpuprocanalyzer', ' ', d)} "
