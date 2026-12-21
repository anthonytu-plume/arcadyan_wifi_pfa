#ifndef PKTRUNNER_ARCH_H
#define PKTRUNNER_ARCH_H

#include <rdpa_api.h>
#include <rdpa_flow_idx_pool.h>

#define CC_PKTRUNNER_WLAN

#ifndef CONFIG_BCM_ARCHER
#include "bcm_rdp_arch.h"
#endif /* CONFIG_BCM_ARCHER */

#define SIM_SET_LOG_LEVEL() do {\
    bcmLog_setLogLevel(BCM_LOG_ID_PKTRUNNER, BCM_LOG_LEVEL_DEBUG); \
    bcm_print("Initialized Runner Protocol Layer in SIMULATION MODE\n"); \
} while (0)

#if defined(RDP_ARCH_SIM)
#include "pktrunner_rdpa_sim.h"
#include "rdpa_blog.h"

#define fhwPktRunnerAddHostMac NULL
#define fhwPktRunnerDelHostMac NULL

#define disp_pool_alloc(X) kmalloc(X, GFP_KERNEL)
#define finish_init() SIM_SET_LOG_LEVEL()

static inline rdpa_traffic_dir dpiqos_dir(void *rx_dev_p) { return rdpa_dir_ds; }
#define lan2lan_dir rdpa_dir_us
#define debug_gdx_port(B)

#define CC_PKTRUNNER_MCAST

#define runnerHost_construct()
#define runnerHost_destruct()

#elif defined(RDP_ARCH_BOARD) || defined(CONFIG_BCM_ARCHER) || defined (RDP_ARCH_QEMU_SIM)
#include <linux/vmalloc.h>
#include <linux/module.h>
#include <linux/bcm_log.h>
#include <linux/blog.h>
#include <net/ipv6.h>
#include <bcmdpi.h>
#include <bcmtypes.h>
#include <linux/bcm_netdevice.h>
#include "clk_rst.h"
#include "bcmxtmcfg.h"
#if defined(CC_PKTRUNNER_WLAN)
#include "bcm_wlan_defs.h"
#endif
#include "linux/bcm_skb_defines.h"
#include <port_platform.h>
#include "pktrunner_host_common.h"
#define fhwPktRunnerAddHostMac pktrunner_system_add_host_mac
#define fhwPktRunnerDelHostMac pktrunner_system_delete_host_mac

#define disp_pool_alloc(X) vmalloc(X)
#if defined(CONFIG_BCM_PMC)
#define finish_init() do { \
    unsigned int rdp_freq; \
    get_rdp_freq(&rdp_freq); \
    bcm_print("Initialized Runner Protocol Layer (%u)\n", rdp_freq); \
    } while (0)
#else /* CONFIG_BCM_PMC */
#define finish_init() SIM_SET_LOG_LEVEL()
#endif /* CONFIG_BCM_PMC */

static inline rdpa_traffic_dir dpiqos_dir(void *rx_dev_p) {
    struct net_device *dev = rx_dev_p;
    return is_netdev_wan(dev) ? rdpa_dir_ds : rdpa_dir_us;
}

#define lan2lan_dir rdpa_dir_ds
#define debug_gdx_port(B) __logDebug("ucast: gdx_tx: port: %s\n", BLOG_RX_DEV_NAME(B))

#if !defined(WL4908_EAP)
#define CC_PKTRUNNER_MCAST
#endif

extern int __init runnerHost_construct(void);
extern void __exit runnerHost_destruct(void);

#else /* no RDP arch */
#error "no arch defined"
#endif /* RDP_ARCH_SIM */

#endif /* PKTRUNNER_ARCH_H */
