/*
 * This file is to replace the JSON VLAN HAL APIs with lib APIs.
 * For untagged and vlan tagged virtual interfaces, vlanSubif_createVlanInterface
 * is used to create the interfaces and vlan_eth_hal_deleteInterface is used to
 * delete the interfaces.
 *
 */
#include <sys/types.h>
#include <ifaddrs.h>
#include <assert.h>

#include "secure_wrapper.h"
#include "vlan_eth_hal.h"
#include <syscfg/syscfg.h>

#include "vlan_subif.h"
#include "sysutil_net.h"

static int get_syscfg(const char *name)
{
    char out_value[32];
    if (!syscfg_get(NULL, name, out_value, sizeof(out_value)))
        return atoi(out_value);
    return 0;
}

int vlan_eth_hal_init()
{
    return RETURN_OK;
}

int vlan_eth_hal_createInterface(vlan_configuration_t *config)
{
    vlansubif_options_t vlan_subif_options = {
        .name = config->L3Interface,
        .pbit = 0,
        .tpid = config->TPId,
        .is_phyif_other_owned = 0,
        .service_type = VLANSUBIF_WAN_ROUTE
    };
    int bridge_mode = 0;

    /* get bridge_mode and change the service_type */
    bridge_mode = get_syscfg("bridge_mode");
    if (bridge_mode)
    {
        vlan_subif_options.service_type = VLANSUBIF_WAN_BRIDGE;
    }

    /* create virtual interface */
    vlanSubif_createVlanInterface(config->L2Interface, config->VLANId, &vlan_subif_options);
    v_secure_system("ip link set dev %s up", config->L3Interface);

    /* enslave the wan interface to brlan0 if this is bridge mode */
    if (bridge_mode)
    {
        v_secure_system("brctl addif brlan0 %s", config->L3Interface);
    }

    return RETURN_OK;
}

int vlan_eth_hal_setMarkings(vlan_configuration_t *config)
{
    return RETURN_OK;
}

int vlan_eth_hal_deleteInterface(char *ifname, int instanceNumber)
{
    if(sysUtl_interfaceExists(ifname))
    {
        v_secure_system("ip link set dev %s down", ifname);
        vlanSubif_deleteVlanInterface(ifname);
    }
    return RETURN_OK;
}

