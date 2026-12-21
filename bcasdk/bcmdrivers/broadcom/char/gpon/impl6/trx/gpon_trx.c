
#include "bcm_OS_Deps.h"
#include <gpon_trx.h>
#include <rdpa_api.h>
#include "rdpa_gpon.h"
#include "rdpa_ag_gpon.h"
#include "trxbus.h"
#include <wan_drv.h>
#include "opticaldet.h"

#define bus_get wantop_bus_get
static int bus;

static void (*rogue_onu_trx_detect_cb)(void);
static int (*rogue_onu_trx_remove_cb)(void);

static int cage_has_txsd;
static int is_present;

static int trx_detect(int bus, void *opticaldet_desc)
{
    long v = 0;

    is_present = 1;
    trxbus_mon_read(bus, bcmsfp_mon_has_txsd, 0, &v);
    cage_has_txsd = v;

    if (rogue_onu_trx_detect_cb)
        rogue_onu_trx_detect_cb();

    return 0;
}

static int trx_remove(int bus)
{
    is_present = 0;

    if (rogue_onu_trx_remove_cb)
        rogue_onu_trx_remove_cb();

    return 0;
}

void trx_rogue_onu_trx_insert_set_cb(void (*detect_cb)(void), int (*remove_cb)(void))
{
    rogue_onu_trx_detect_cb = detect_cb;
    rogue_onu_trx_remove_cb = remove_cb;
}
EXPORT_SYMBOL(trx_rogue_onu_trx_insert_set_cb);

int trx_init(void)
{
    bus = bus_get();
    if (bus < 0)
    {
        printk("gpon_trx: Invalid bus: %d\n", bus);
        return -1;
    }

    trxbus_mon_write(bus, bcmsfp_mon_rx_enable, 0, 1);

    trxbus_register_mac(bus, 0, 0, trx_detect, trx_remove);

    return 0;
}
EXPORT_SYMBOL(trx_init);

void trx_uninit(void)
{
    trxbus_mac_rail_request(bus, 0);
    trxbus_unregister_mac(bus);
}
EXPORT_SYMBOL(trx_uninit);

int trx_is_present(void)
{
    return is_present;
}
EXPORT_SYMBOL(trx_is_present);

/**
 * @brief en/disables rx-power-gpio leg for tx pwr control gpio enabled boards 
 * and I2C respective en/disabling routine for others
 * @param enable 
 */
void trx_optics_rx_control(int enable)
{
    trxbus_mon_write(bus, bcmsfp_mon_rx_enable, 0, (long)enable);
}
EXPORT_SYMBOL(trx_optics_rx_control);

int trx_xfp_read_channel(int direction_tx)
{
    long v;
    enum bcmsfp_mon_attr op = direction_tx ? bcmsfp_mon_xfp_tx_channel : bcmsfp_mon_xfp_rx_channel;

    if (trxbus_mon_read(bus, op, 0, &v) < 0)
        return -1;

    return v;
}
EXPORT_SYMBOL(trx_xfp_read_channel);

int trx_xfp_write_channel(int direction_tx, int channel)
{
    long v = channel;
    enum bcmsfp_mon_attr op = direction_tx ? bcmsfp_mon_xfp_tx_channel : bcmsfp_mon_xfp_rx_channel;

    if (trxbus_mon_write(bus, op, 0, v) < 0)
        return -1;

    return v;
}
EXPORT_SYMBOL(trx_xfp_write_channel);

int trx_cage_has_txsd(void)
{
    return cage_has_txsd;
}
EXPORT_SYMBOL(trx_cage_has_txsd);

int trx_module_has_txsd(void)
{
    TRX_SIG_PRESENCE tx_sd_supported;

    if (trx_get_tx_sd_supported(bus, &tx_sd_supported) == OPTICALDET_SUCCESS)
        return tx_sd_supported == TRX_SIGNAL_SUPPORTED;

    return 0;
}
EXPORT_SYMBOL(trx_module_has_txsd);

int trx_module_txsd_polarity(int *txsd_polarity_active_low)
{
    TRX_SIG_ACTIVE_POLARITY tx_sd_polarity;

    if (trx_get_tx_sd_polarity(bus, &tx_sd_polarity))
        return -1;

    *txsd_polarity_active_low = tx_sd_polarity == TRX_ACTIVE_LOW;
    return 0;
}
EXPORT_SYMBOL(trx_module_txsd_polarity);

MODULE_LICENSE("Proprietary");
