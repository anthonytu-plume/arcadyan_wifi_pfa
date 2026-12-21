#include <amxc/amxc.h>
#include <amxp/amxp_signal.h>
#include <amxp/amxp_slot.h>
#include <amxd/amxd_types.h>
#include <amxb/amxb.h>
#include <amxb/amxb_connect.h>
#include <amxb/amxb_operators.h>
#include "dal_amxbridge.h"

#include "bcm_ulog.h"

#include <assert.h>


#include "cms_log.h"

void *g_bus_ctx = NULL;
int s_ctx_owned = 0;

jmp_buf _buf;
int _exc;


int bus_connected(void)
{
    return (g_bus_ctx != NULL);
}

int init_bus_connection(void)
{
    int ret;

    g_bus_ctx = amxb_find_uri(BUS_URI);
    if (g_bus_ctx != NULL) {
        s_ctx_owned = 0;
        bcmuLog_notice("%s: Reusing existing UBUS connection", __FUNCTION__);
        return 0;
    } else {
      bcmuLog_notice("%s: Using my own UBUS connection", __FUNCTION__);
    }

    ret = amxb_be_load("/usr/bin/mods/amxb/mod-amxb-ubus.so");
    if (ret != 0) {
        cmsLog_error("amxb_be_load(mod-amxb-ubus.so) failed, ret=%d", ret);
        return -1;
    }

    ret = amxb_connect((amxb_bus_ctx_t **)&g_bus_ctx, BUS_URI);
    if (ret != AMXB_STATUS_OK) {
        cmsLog_error("amxb_connect(%s) failed, ret=%d", BUS_URI, ret);
        amxb_be_remove_all();
        return -1;
    }
    //after all
    s_ctx_owned = 1;

    cmsLog_notice("amxb bus connection established (%s)", BUS_URI);
    return 0;
}

void cleanup_bus_connection(void)
{
    if (g_bus_ctx != NULL && s_ctx_owned) {
        amxb_free((amxb_bus_ctx_t **)&g_bus_ctx);
        assert(g_bus_ctx == NULL);
        s_ctx_owned = 0;
    }
    g_bus_ctx = NULL;

    cmsLog_notice("amxb bus connection cleaned up");
}

