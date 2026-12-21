/*
<:copyright-BRCM:2025:DUAL/GPL:standard

   Copyright (c) 2025 Broadcom 
   All Rights Reserved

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

#ifndef _score_lib_h_
#define _score_lib_h_

#include <network.h>
#include <score_api.h>
#include <flowpace.h>

#ifdef __cplusplus
extern "C" {
#endif

struct score_packet_info {
    uint32_t tcp_seq_num;
    uint16_t tcp_win;
    uint8_t tcp_flags;
    uint8_t ttl;
    uint16_t l3_proto;  /* layer-3 protocol: IPv4, IPv6 */
    u_char *mac_ptr;    /* ptr to mac addresses */
    u_char *iph_ptr;    /* ptr to ip header */
    u_char *tlh_ptr;    /* ptr to transport level protocol header */
};

typedef struct{
    struct packet_info common_info;
    struct score_packet_info more_info;
}score_ids_entry_t;

typedef void (*score_ids_cb_t)(const score_ids_entry_t *data);

int score_hw_init(char* ifname, score_ids_cb_t pkt_func);
void score_hw_uninit();
int score_loop();
int score_breakloop();
void score_loglevel_set(uint16_t level);

#ifdef __cplusplus
}
#endif
#endif
