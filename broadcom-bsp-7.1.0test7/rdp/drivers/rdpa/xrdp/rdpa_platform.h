/*
   Copyright (c) 2014 Broadcom
   All Rights Reserved

    <:label-BRCM:2014:DUAL/GPL:standard
    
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
#ifndef RDPA_PLATFORM_H_
#define RDPA_PLATFORM_H_

#ifndef RDP_SIM
#include "bcm_OS_Deps.h"
#endif

#if defined(BCM6888)
#define CLK_GATE_BBH_TX_VAL    10 
#define CLK_GATE_BBH_RX_VAL    1 
#define CLK_GATE_DISP_VAL      15
#define CLK_GATE_DMA_VAL       2 
#define CLK_GATE_PSRAM_VAL     4
#define CLK_GATE_SBPM_VAL      6
#define CLK_GATE_QM_VAL        20 
#define CLK_GATE_CNPL_VAL      15
#define CLK_GATE_TCAM_HASH_VAL 5
#define CLK_GATE_FPM_VAL       7 
#define CLK_GATE_RUNNER_VAL    2 

#elif defined(BCM6885) || defined(BCM33943)
#define CLK_GATE_BBH_TX_VAL    10
#define CLK_GATE_BBH_RX_VAL    8
#define CLK_GATE_DISP_VAL      15
#define CLK_GATE_DMA_VAL       2
#define CLK_GATE_PSRAM_VAL     12
#define CLK_GATE_SBPM_VAL      15
#define CLK_GATE_CNPL_VAL      15
#define CLK_GATE_TCAM_HASH_VAL 5
#define CLK_GATE_FPM_VAL       7
#define CLK_GATE_GSU_VAL       9
#define CLK_GATE_RUNNER_VAL    2

#else
#define CLK_GATE_BBH_TX_VAL    0xC8
#define CLK_GATE_BBH_RX_VAL    0xC8
#define CLK_GATE_DISP_VAL      0xC8
#define CLK_GATE_DMA_VAL       0xC8
#define CLK_GATE_PSRAM_VAL     0xC8
#define CLK_GATE_SBPM_VAL      0xC8
#define CLK_GATE_QM_VAL        0xC8
#define CLK_GATE_CNPL_VAL      0xC8
#define CLK_GATE_TCAM_HASH_VAL 0xC8
#define CLK_GATE_FPM_VAL       0xC8
#define CLK_GATE_RUNNER_VAL    0xC8
#endif


#endif /* RDPA_PLATFORM_H_ */
