IMAGE_GEN_DEBUGFS = "0"

### preferred providers
PREFERRED_PROVIDER_libevent = "libevent"
DISTRO_FEATURES_append = " parodus"
DISTRO_FEATURES_append = " ledmgr"
DISTRO_FEATURES_append = " build_rne"
#DISTRO_FEATURES_append = " rdk-oss-ssa"
DISTRO_FEATURES_append = " ctrlm"
DISTRO_FEATURES_append = " ctrlm_voice_sdk"

# Disable Thunder Security
DISTRO_FEATURES_append = " thunder_security_disable"

DISTRO_FEATURES_append = " enable_icrypto_openssl"
DISTRO_FEATURES_remove = "netflix_cryptanium"

# Disable bluetooth and bluez5
DISTRO_FEATURES_remove = "bluetooth"
DISTRO_FEATURES_remove = "bluez5"

# Disable RDK's SNMP daemon because it conflicts with the MTA's version.  The
# long term solution is to make RDK's SNMP daemon bind to a different interface
# than the MTA's.  This is RDK's responsibility.
DISTRO_FEATURES_remove = "snmppa"

### preferred versions

# Broadcom specify iperf3 version to support speedtest
# The iperf3 PREFERRED_VERSION has been specified in
# ./meta-rdk/conf/distro/rdk.conf
# Here use forcevariable override
PREFERRED_VERSION_iperf3_kirkstone:forcevariable = "3.12"
# Broadcom specify cmake-native to support bstorm build
PREFERRED_VERSION_cmake-native_kirkstone:forcevariable = "3.27.4"

### others
ENABLE_UART = "1"

# RDKBDEV-298 : Add USP Agent support using OBUSPA
DISTRO_FEATURES_append = " usppa"


DISTRO_FEATURES_append_broadband = " ipv6"
DISTRO_FEATURES_append_broadband = " webconfig_bin"

DISTRO_FEATURES_append = " rdkb_power_manager"
DISTRO_FEATURES_append = " rdkb_gpon_manager"
DISTRO_FEATURES_append = " rdkb_wan_manager"
DISTRO_FEATURES_append = " rdkb_vlan_manager"
DISTRO_FEATURES_append = " rdkb_voice_manager_dmltr104_v2"
DISTRO_FEATURES_append = " rdkb_xdsl_ppp_manager"
DISTRO_FEATURES_append = " fwupgrade_manager"

#2026q2
DISTRO_FEATURES_append = " dhcp_manager "
DISTRO_FEATURES_append = " rdkb_configurable_wan_interface"
#Enable remote debugger
DISTRO_FEATURES_append = " rrd"
DISTRO_FEATURES_append = " no_utopia_mcast"

# CcspPandMSsp does not start dhcpv6c_dbg_thrd which handles
# dibbler-client messages if dhcp_manager is enabled.
# Do not enable dhcp_manager until it is mature.
# DISTRO_FEATURES_append = " dhcp_manager"

DISTRO_FEATURES_append = " CPUPROCANALYZER_BROADBAND"
# Fix MeshAgent build errors
DISTRO_FEATURES_append_broadband = " WanFailOverSupportEnable"

# REFPLTB-1775: Sky team's fix for erouter0 IP issue
DISTRO_FEATURES_append_broadband = " RbusBuildFlagEnable"

DISTRO_FEATURES_append_broadband = " WanManagerUnificationEnable"

# RDKBDEV-50: Adding DSLite Functionality and related TR-181 DataModel Parameters
DISTRO_FEATURES_append = " dslite"
DISTRO_FEATURES_append = " nat46"

# RDKBDEV-73 : Dynamic DNS : Standardization based on broadband-forum.
DISTRO_FEATURES_append = " ddns_broadband"

# RDKBDEV-83 : Device Gateway Association using Managed Device
DISTRO_FEATURES_append = " device_gateway_association"

# Fix ccsp-dhcp-mgr compilation error: missing libnet.h
DISTRO_FEATURES_append = " core-net-lib"

# To disable MoCA
DISTRO_FEATURES_append = " no_moca_support"
# SWBCACPE-59736: Fix libxml2-native patch error
DISTRO_FEATURES_NATIVE_append_kirkstone = " kirkstone"

SESSIONMGR_WS_RPC_ENABLE = "1"

# Optimize ELF segment alignment to 4KB to reduce memory footprint and disk space
BRCM_PAGE_SIZE_LDFLAGS = "-Wl,-z,max-page-size=4096 -Wl,-z,common-page-size=4096"
TARGET_LDFLAGS_append = " ${BRCM_PAGE_SIZE_LDFLAGS}"
