/*
   Copyright (c) 2026 Broadcom Corporation
   All Rights Reserved

    <:label-BRCM:2026:DUAL/GPL:standard

    Unless you and Broadcom execute a separate written software license
    agreement governing use of this software, this software is licensed
    to you under the terms of the GNU General Public License version 2
    (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
    with the following added to such license:

       As a special exception, the copyright holders of this software give
       you permission to link this software with independent modules, and
       to copy and distribute the resulting executable under terms of your
       choice, provided that you also meet, for each linked independent
       module, the terms and conditions of the license of that module.
       An independent module is a module which is not derived from this
       software.  The special exception does not apply to any modifications
       of the software.

    Not withstanding the above, under no circumstances may you combine
    this software in any way with any other Broadcom software provided
    under a license other than the GPL, without Broadcom's express prior
    written consent.

:>
*/
#include "drivers_xxv_onu_ag.h"
#include "drv_xxv_onu_wan_mprs0_ag.h"
#include "drv_xxv_onu_wan_pcs0_ag.h"
#include "drv_xxv_onu_wan_xxvif_ag.h"
#include "drv_xxv_onu_xxv_epn_ag.h"
#include "drv_xxv_onu_xxv_onu_top_ag.h"
#include "drv_xxv_onu_array_ag.h"

typedef struct {
    bdmf_error_t (*set) (uint32_t portdata);  /* set callback */
    bdmf_error_t (*get) (uint32_t *portdata); /* get callback */
}AG_DRV_WAN_XXVIF_PORT_DATA_OP_T; /* ag_drv_wan_xxvif_port_data operation table */

static AG_DRV_WAN_XXVIF_PORT_DATA_OP_T ag_drv_wan_xxvif_port_data_op[] =
{
#define WAN_XXVIF_PORT_DATA_SET(x) ag_drv_wan_xxvif_port_data_##x##_set
#define WAN_XXVIF_PORT_DATA_GET(x) ag_drv_wan_xxvif_port_data_##x##_get
#define WAN_XXVIF_PORT_DATA_OP(x) [x]   = {.set=WAN_XXVIF_PORT_DATA_SET(x), .get=WAN_XXVIF_PORT_DATA_GET(x)}

    WAN_XXVIF_PORT_DATA_OP(0),
    WAN_XXVIF_PORT_DATA_OP(1),
    WAN_XXVIF_PORT_DATA_OP(2),
    WAN_XXVIF_PORT_DATA_OP(3),
    WAN_XXVIF_PORT_DATA_OP(4),
    WAN_XXVIF_PORT_DATA_OP(5),
    WAN_XXVIF_PORT_DATA_OP(6),
    WAN_XXVIF_PORT_DATA_OP(7),
    WAN_XXVIF_PORT_DATA_OP(8),
    WAN_XXVIF_PORT_DATA_OP(9),
    WAN_XXVIF_PORT_DATA_OP(10),
};

bdmf_error_t ag_drv_wan_xxvif_port_data_set(uint8_t port_idx, uint32_t portdata)
{
#ifdef VALIDATE_PARMS
    if((port_idx >= 11))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif
    return ag_drv_wan_xxvif_port_data_op[port_idx].set(portdata);
}

bdmf_error_t ag_drv_wan_xxvif_port_data_get(uint8_t port_idx, uint32_t *portdata)
{
#ifdef VALIDATE_PARMS
    if(!portdata)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((port_idx >= 11))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif
    return ag_drv_wan_xxvif_port_data_op[port_idx].get(portdata);
}

typedef struct {
    bdmf_error_t (*set) (uint32_t cfgp2psci_lo);  /* set callback */
    bdmf_error_t (*get) (uint32_t *cfgp2psci_lo); /* get callback */
}AG_DRV_WAN_XXVIF_P2P_AE_SCI_LO_OP_T; /* ag_drv_wan_xxvif_p2p_ae_sci_lo operation table */

static AG_DRV_WAN_XXVIF_P2P_AE_SCI_LO_OP_T ag_drv_wan_xxvif_p2p_ae_sci_lo_op[] =
{
#define WAN_XXVIF_P2P_AE_SCI_LO_SET(x) ag_drv_wan_xxvif_p2p_ae_sci_lo_##x##_set
#define WAN_XXVIF_P2P_AE_SCI_LO_GET(x) ag_drv_wan_xxvif_p2p_ae_sci_lo_##x##_get
#define WAN_XXVIF_P2P_AE_SCI_LO_OP(x) [x]   = {.set=WAN_XXVIF_P2P_AE_SCI_LO_SET(x), .get=WAN_XXVIF_P2P_AE_SCI_LO_GET(x)}

    WAN_XXVIF_P2P_AE_SCI_LO_OP(0),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(1),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(2),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(3),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(4),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(5),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(6),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(7),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(8),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(9),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(10),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(11),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(12),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(13),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(14),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(15),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(16),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(17),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(18),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(19),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(20),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(21),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(22),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(23),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(24),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(25),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(26),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(27),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(28),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(29),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(30),
    WAN_XXVIF_P2P_AE_SCI_LO_OP(31),
};

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_set(uint8_t link_idx, uint32_t cfgp2psci_lo)
{
#ifdef VALIDATE_PARMS
    if((link_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif
    return ag_drv_wan_xxvif_p2p_ae_sci_lo_op[link_idx].set(cfgp2psci_lo);
}       

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_lo_get(uint8_t link_idx, uint32_t *cfgp2psci_lo)
{
#ifdef VALIDATE_PARMS
    if((link_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif
    return ag_drv_wan_xxvif_p2p_ae_sci_lo_op[link_idx].get(cfgp2psci_lo);
}

typedef struct {
    bdmf_error_t (*set) (uint32_t cfgp2psci_hi);  /* set callback */
    bdmf_error_t (*get) (uint32_t *cfgp2psci_hi); /* get callback */
}AG_DRV_WAN_XXVIF_P2P_AE_SCI_HI_OP_T; /* ag_drv_wan_xxvif_p2p_ae_sci_hi operation table */

static AG_DRV_WAN_XXVIF_P2P_AE_SCI_HI_OP_T ag_drv_wan_xxvif_p2p_ae_sci_hi_op[] =
{
#define WAN_XXVIF_P2P_AE_SCI_HI_SET(x) ag_drv_wan_xxvif_p2p_ae_sci_hi_##x##_set
#define WAN_XXVIF_P2P_AE_SCI_HI_GET(x) ag_drv_wan_xxvif_p2p_ae_sci_hi_##x##_get
#define WAN_XXVIF_P2P_AE_SCI_HI_OP(x) [x]   = {.set=WAN_XXVIF_P2P_AE_SCI_HI_SET(x), .get=WAN_XXVIF_P2P_AE_SCI_HI_GET(x)}

    WAN_XXVIF_P2P_AE_SCI_HI_OP(0),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(1),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(2),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(3),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(4),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(5),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(6),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(7),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(8),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(9),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(10),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(11),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(12),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(13),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(14),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(15),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(16),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(17),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(18),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(19),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(20),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(21),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(22),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(23),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(24),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(25),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(26),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(27),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(28),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(29),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(30),
    WAN_XXVIF_P2P_AE_SCI_HI_OP(31),
};

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_set(uint8_t link_idx, uint32_t cfgp2psci_hi)
{
#ifdef VALIDATE_PARMS
    if((link_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif
    return ag_drv_wan_xxvif_p2p_ae_sci_hi_op[link_idx].set(cfgp2psci_hi);
}           

bdmf_error_t ag_drv_wan_xxvif_p2p_ae_sci_hi_get(uint8_t link_idx, uint32_t *cfgp2psci_hi)
{
#ifdef VALIDATE_PARMS
    if((link_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif
    return ag_drv_wan_xxvif_p2p_ae_sci_hi_op[link_idx].get(cfgp2psci_hi);
}

typedef struct {
    bdmf_error_t (*set) (uint32_t portdata);  /* set callback */
    bdmf_error_t (*get) (uint32_t *portdata); /* get callback */
}AG_DRV_WAN_MPRS0_XXV_DATA_PORT_OP_T; /* ag_drv_wan_mprs0_xxv_data_port operation table */

static AG_DRV_WAN_MPRS0_XXV_DATA_PORT_OP_T ag_drv_wan_mprs0_xxv_data_port_op[] =
{
#define WAN_MPRS0_XXV_DATA_PORT_SET(x) ag_drv_wan_mprs0_xxv_data_port_##x##_set
#define WAN_MPRS0_XXV_DATA_PORT_GET(x) ag_drv_wan_mprs0_xxv_data_port_##x##_get 
#define WAN_MPRS0_XXV_DATA_PORT_OP(x) [x]   = {.set=WAN_MPRS0_XXV_DATA_PORT_SET(x), .get=WAN_MPRS0_XXV_DATA_PORT_GET(x)}

    WAN_MPRS0_XXV_DATA_PORT_OP(0),
    WAN_MPRS0_XXV_DATA_PORT_OP(1),
    WAN_MPRS0_XXV_DATA_PORT_OP(2),
};

bdmf_error_t ag_drv_wan_mprs0_xxv_data_port_set(uint8_t port_idx, uint32_t portdata)
{
#ifdef VALIDATE_PARMS
    if((port_idx >= 3))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif
    return ag_drv_wan_mprs0_xxv_data_port_op[port_idx].set(portdata);
}

bdmf_error_t ag_drv_wan_mprs0_xxv_data_port_get(uint8_t port_idx, uint32_t *portdata)
{
#ifdef VALIDATE_PARMS
    if(!portdata)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((port_idx >= 3))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif
    return ag_drv_wan_mprs0_xxv_data_port_op[port_idx].get(portdata);
}