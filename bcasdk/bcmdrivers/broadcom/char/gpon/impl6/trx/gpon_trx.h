#ifndef _GPON_PMD_H
#define _GPON_PMD_H

#include <pmd_ind.h>

int trx_init(void);
void trx_uninit(void);

void trx_rogue_onu_trx_insert_set_cb(void (*detect_cb)(void), int (*remove_cb)(void));

/* Stack allowed to call below API only after trx_init is called */
int trx_long_o3_preamble(void);
void trx_optics_rx_control(int enable);
int trx_is_present(void);
int trx_cage_has_txsd(void);
int trx_module_has_txsd(void);
int trx_module_txsd_polarity(int *txsd_polarity_active_low);
int trx_xfp_read_channel(int direction_tx);
int trx_xfp_write_channel(int direction_tx, int channel);

#endif

