/*
    Copyright 2024 Broadcom Corporation

    <:label-BRCM:2024:DUAL/GPL:standard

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

#include <asm/barrier.h>
#include "pon_drv_hw_acc.h"
#include "pon_drv_serdes_util.h"

void onu_rx_tx_pol_inv(int port, int __ARG0, int __ARG1, int __ARG2)
{
    uint32_t rx_inv = __ARG0;
    uint32_t tx_inv = __ARG1;
    uint32_t lbe_inv = __ARG2;
    uint32_t reg_data;

    print_log("pa_comment: sgb_msg_ral_sequence: BEGIN onu_rx_tx_pol_inv port:%d rx_inv:%d tx_inv:%d lbe_inv:%d\n",
              port, rx_inv, tx_inv, lbe_inv);

    //#######################################
    // call_msg: ..\..\ONU\Common\Merlin_WAN__SerDes\MSG\General\onu_rx_tx_pol_inv
    // Polarity Control for PON RX, TX, LBE signals
    // Set the required polarity for these interfaces
    // 0 = Normal, 1 = Inverted Polarity
    // MOV __ARG0,rx_inv
    // MOV __ARG1,tx_inv
    // MOV __ARG2,lbe_inv
    //#######################################

    // Synchronously set LBE invert in WAN_TOP_MISC_3 (0x8010404c bit 1).
    // This guarantees the SerDes LBE pad line is already driving idle-off (high)
    // before bcmsfp switches pinctrl from GPIO to SerDes function.
    // MOV lbe_inv,@(0x8010404c{0x1}<<1)
    reg_data = epon_read32("0x8010404c ", 0x8010404c);
    reg_data = set_reg_field(reg_data,
                             0x00000002,
                             1,
                             1,
                             lbe_inv);
    epon_write32("0x8010404c ", 0x8010404c, reg_data);

    // Synchronously set SerDes PMD RX data polarity invert
    // MOV rx_inv,@(0x801c434c{0x1})
    reg_data = epon_read32("0x801c434c ", 0x801c434c);
    reg_data = set_reg_field(reg_data,
                             0x00000001,
                             1,
                             0,
                             rx_inv);
    epon_write32("0x801c434c ", 0x801c434c, reg_data);

    // Synchronously set SerDes PMD TX data polarity invert
    // MOV tx_inv,@(0x801c438c{0x1})
    reg_data = epon_read32("0x801c438c ", 0x801c438c);
    reg_data = set_reg_field(reg_data,
                             0x00000001,
                             1,
                             0,
                             tx_inv);
    epon_write32("0x801c438c ", 0x801c438c, reg_data);

    wmb();

    print_log("pa_comment: sgb_msg_ral_sequence: END onu_rx_tx_pol_inv port:%d\n", port);
}
