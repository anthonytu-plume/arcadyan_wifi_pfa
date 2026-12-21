#include "ru.h"

/******************************************************************************
 * Chip: XRDP_
 ******************************************************************************/
const ru_block_rec *RU_ALL_BLOCKS[] =
{
    &QM_BLOCK,
    &DQM_TOKEN_FIFO_BLOCK,
    &DQM_BLOCK,
    &FPM_BLOCK,
    &RNR_MEM_BLOCK,
    &RNR_INST_BLOCK,
    &RNR_CNTXT_BLOCK,
    &RNR_PRED_BLOCK,
    &RNR_REGS_BLOCK,
    &RNR_QUAD_BLOCK,
    &DSPTCHR_BLOCK,
    &BBH_TX_BLOCK,
    &BBH_RX_BLOCK,
    &UBUS_MSTR_BLOCK,
    &UBUS_SLV_BLOCK,
    &SBPM_BLOCK,
    &DMA_BLOCK,
    &PSRAM1_BLOCK,
    &PSRAM_BLOCK,
    &UNIMAC_RDP_BLOCK,
    &UNIMAC_MISC_BLOCK,
    &XLIF0_RX_IF_BLOCK,
    &XLIF0_RX_FLOW_CONTROL_BLOCK,
    &XLIF0_TX_IF_BLOCK,
    &XLIF0_TX_FLOW_CONTROL_BLOCK,
    &XLIF0_DEBUG_BUS_BLOCK,
    &XLIF0_EEE_BLOCK,
    &XLIF0_Q_OFF_BLOCK,
    &XLIF0_LAN_TO_PORT_MAP_BLOCK,
    &XLIF1_RX_IF_BLOCK,
    &XLIF1_RX_FLOW_CONTROL_BLOCK,
    &XLIF1_TX_IF_BLOCK,
    &XLIF1_TX_FLOW_CONTROL_BLOCK,
    &XLIF1_DEBUG_BUS_BLOCK,
    &XLIF1_EEE_BLOCK,
    &XLIF1_Q_OFF_BLOCK,
    &XLIF1_LAN_TO_PORT_MAP_BLOCK,
    &TCAM_BLOCK,
    &HASH_BLOCK,
    &BAC_IF_BLOCK,
    &CNPL_BLOCK,
    &NATC_ENG_BLOCK,
    &NATC_CTRS_BLOCK,
    &NATC_DDR_CFG_BLOCK,
    &NATC_BLOCK,
    &NATC_TBL_BLOCK,
    &NATC_KEY_BLOCK,
    &NATC_INDIR_BLOCK,
    NULL
};

/* End of file XRDP_.c */
