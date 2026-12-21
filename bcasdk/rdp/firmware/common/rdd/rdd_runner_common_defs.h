/*
    <:copyright-BRCM:2014:DUAL/GPL:standard
    
       Copyright (c) 2014 Broadcom 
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

#ifndef _RDD_RUNNER_COMMON_DEFS_H_
#define _RDD_RUNNER_COMMON_DEFS_H_

/* Some platforms have WAN1 between WAN0 and CPU0.
 * RDD_WAN0_VPORT/RDD_WAN1_VPORT should be defined in rdd_runner_proj_defs.h */
#if defined(BCM6856) || defined(BCM63146)
#define RDD_CPU0_VPORT       (RDD_WAN1_VPORT + 1)
#else
#define RDD_CPU0_VPORT       (RDD_WAN0_VPORT + 1)
#endif
#define RDD_CPU_VPORT_FIRST  RDD_CPU0_VPORT
#define RDD_CPU1_VPORT       (RDD_CPU_VPORT_FIRST + 1)  /* ID_13 */
#define RDD_CPU2_VPORT       (RDD_CPU_VPORT_FIRST + 2)  /* ID_14 */
#define RDD_GDX_VPORT        RDD_CPU2_VPORT
#define RDD_CPU3_VPORT       (RDD_CPU_VPORT_FIRST + 3)  /* ID_15 */
#define RDD_SPU_VPORT        RDD_CPU3_VPORT 
#define RDD_CPU4_VPORT       (RDD_CPU_VPORT_FIRST + 4)  /* ID_16 */
#define RDD_CPU_CNTRL_VPORT  RDD_CPU4_VPORT
#define RDD_CPU5_VPORT       (RDD_CPU_VPORT_FIRST + 5)  /* ID_17 */
#define RDD_CPU_MIRROR_VPORT  RDD_CPU5_VPORT
#define RDD_CPU6_VPORT       (RDD_CPU_VPORT_FIRST + 6)  /* ID_18 */
#define RDD_WLAN0_VPORT      RDD_CPU6_VPORT
#define RDD_CPU7_VPORT       (RDD_CPU_VPORT_FIRST + 7)  /* ID_19 */
#define RDD_WLAN1_VPORT      RDD_CPU7_VPORT
#define RDD_CPU8_VPORT       (RDD_CPU_VPORT_FIRST + 8)  /* ID_20 */
#define RDD_WLAN2_VPORT      RDD_CPU8_VPORT

#if defined(CONFIG_RNR_4RADIOS)
#define RDD_CPU9_VPORT       (RDD_CPU_VPORT_FIRST + 9)  /* ID_21 */
#define RDD_WLAN3_VPORT      RDD_CPU9_VPORT
#define RDD_CPU_VPORT_LAST   RDD_CPU9_VPORT
#else
#define RDD_CPU_VPORT_LAST   RDD_CPU8_VPORT
#endif
#define RDD_BOND0_VPORT      (RDD_CPU_VPORT_LAST + 1) 
#define RDD_BOND1_VPORT      (RDD_CPU_VPORT_LAST + 2)

#define RDD_VPORT_MAX RDD_BOND1_VPORT

#if defined(RDD_CPU9_VPORT)
#define RDD_CPU_VPORT_MASK ((1 << RDD_CPU0_VPORT) | (1 << RDD_CPU1_VPORT) | (1 << RDD_CPU2_VPORT) | \
    (1 << RDD_CPU3_VPORT) | (1 << RDD_CPU4_VPORT) | (1 << RDD_CPU5_VPORT) | (1 << RDD_CPU6_VPORT) | \
    (1 << RDD_CPU7_VPORT) | (1 << RDD_CPU8_VPORT) | (1 << RDD_CPU9_VPORT))
#elif defined(RDD_CPU8_VPORT)
#define RDD_CPU_VPORT_MASK ((1 << RDD_CPU0_VPORT) | (1 << RDD_CPU1_VPORT) | (1 << RDD_CPU2_VPORT) | \
    (1 << RDD_CPU3_VPORT) | (1 << RDD_CPU4_VPORT) | (1 << RDD_CPU5_VPORT) | (1 << RDD_CPU6_VPORT) | \
    (1 << RDD_CPU7_VPORT) | (1 << RDD_CPU8_VPORT))
#elif defined(RDD_CPU7_VPORT)
#define RDD_CPU_VPORT_MASK ((1 << RDD_CPU0_VPORT) | (1 << RDD_CPU1_VPORT) | (1 << RDD_CPU2_VPORT) | \
    (1 << RDD_CPU3_VPORT) | (1 << RDD_CPU4_VPORT) | (1 << RDD_CPU5_VPORT) | (1 << RDD_CPU6_VPORT) | \
    (1 << RDD_CPU7_VPORT))
#else
#define RDD_CPU_VPORT_MASK ((1 << RDD_CPU0_VPORT) | (1 << RDD_CPU1_VPORT) | (1 << RDD_CPU2_VPORT) | \
    (1 << RDD_CPU3_VPORT) | (1 << RDD_CPU4_VPORT) | (1 << RDD_CPU5_VPORT) | (1 << RDD_CPU6_VPORT))
#endif
#define RDD_VPORT_ID(id) (1 << id)
#if defined(RDD_WLAN3_VPORT)
#define RDD_WLAN_VPORT_MASK ((1 << RDD_WLAN0_VPORT) | (1 << RDD_WLAN1_VPORT) | (1 << RDD_WLAN2_VPORT) | (1 << RDD_WLAN3_VPORT))
#define MAX_WLAN_VPORT RDD_WLAN3_VPORT
#elif defined(RDD_WLAN2_VPORT)
#define RDD_WLAN_VPORT_MASK ((1 << RDD_WLAN0_VPORT) | (1 << RDD_WLAN1_VPORT) | (1 << RDD_WLAN2_VPORT))
#define MAX_WLAN_VPORT RDD_WLAN2_VPORT
#else
#define RDD_WLAN_VPORT_MASK ((1 << RDD_WLAN0_VPORT) | (1 << RDD_WLAN1_VPORT))
#define MAX_WLAN_VPORT RDD_WLAN1_VPORT
#endif

#endif /* _RDD_RUNNER_COMMON_DEFS_H_ */
