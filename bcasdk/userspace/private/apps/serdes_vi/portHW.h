/*
  <:copyright-BRCM:2021:proprietary:standard
  
     Copyright (c) 2021 Broadcom 
     All Rights Reserved
  
   This program is the proprietary software of Broadcom and/or its
   licensors, and may only be used, duplicated, modified or distributed pursuant
   to the terms and conditions of a separate, written license agreement executed
   between you and Broadcom (an "Authorized License").  Except as set forth in
   an Authorized License, Broadcom grants no license (express or implied), right
   to use, or waiver of any kind with respect to the Software, and Broadcom
   expressly reserves all rights in and to the Software and all intellectual
   property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
   NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
   BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
  
   Except as expressly set forth in the Authorized License,
  
   1. This program, including its structure, sequence and organization,
      constitutes the valuable trade secrets of Broadcom, and you shall use
      all reasonable efforts to protect the confidentiality thereof, and to
      use this information only in connection with your use of Broadcom
      integrated circuit products.
  
   2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
      AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
      WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
      RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
      ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
      FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
      COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
      TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
      PERFORMANCE OF THE SOFTWARE.
  
   3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
      ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
      INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
      WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
      IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
      OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
      SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
      SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
      LIMITED REMEDY.
  :>
*/

/*******************************************************************************
* Copyright (C) 2018 Broadcom Ltd., All rights reserved.
*
*
* Filename:     portHW.h
*
* Description: PORTHW  The author neglected to write a description.
*
*******************************************************************************/
//#define TRACE_PRINT 1

#ifndef _PORTHW_INCLUDED
#define _PORTHW_INCLUDED

#include <stdint.h>
#include "configVM.h"


// ----------------------------------------------------------------
// PUBLIC API definition
// ----------------------------------------------------------------

uint32_t port_mem_read32(machineState *vm, uint32_t address);
void port_mem_write32(machineState *vm, uint32_t address, uint32_t data);

// ----------------------------------------------------------------
// Direct memory access functions (via /dev/brcmboard ioctl)
// These bypass any MDIO routing and access hardware directly
// ----------------------------------------------------------------
uint32_t port_direct_mem_read32(machineState *vm, uint32_t address);
void port_direct_mem_write32(machineState *vm, uint32_t address, uint32_t data);

// ----------------------------------------------------------------
// MDIO Register Access Functions (Clause 45 via /proc/serdes_wan/mdio)
// ----------------------------------------------------------------
#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
/*
 * Read MDIO Clause 45 register
 * 
 * @param vm           - Machine state (for consistency with port_ API)
 * @param encoded_addr - 32-bit encoded address (hardware memory mapped)
 *                       Range 1: 0x801B4400-0x801B4FFF → Dev 3
 *                       Range 2: 0x801C0C00-0x801C17FF → Dev 3
 *                       Range 3: 0x801C4000-0x801CFFFF → Dev 1
 * @return             - 16-bit register value, or 0xFFFF on error
 *                       (check port_mdio_get_last_error() for details)
 */
uint16_t port_mdio_read16(machineState *vm, uint32_t encoded_addr);

/*
 * Write MDIO Clause 45 register
 * 
 * @param vm           - Machine state (for consistency with port_ API)
 * @param encoded_addr - 32-bit encoded address (hardware memory mapped)
 * @param value        - 16-bit value to write
 */
void port_mdio_write16(machineState *vm, uint32_t encoded_addr, uint16_t value);

/*
 * Get last MDIO operation error code
 * 
 * @return - 0 on success, negative error code on failure
 *          Common errors:
 *          -1  : File access error
 *          -5  : I/O error (EIO)
 *          -22 : Invalid argument (EINVAL)
 *          -19 : PHY not initialized (ENODEV)
 */
int port_mdio_get_last_error(void);
#endif /* CONFIG_BCM968375 || CONFIG_BCM968565 */

void port_nanosleep(machineState *vm, uint32_t ns);
void port_markTimeStart(machineState * vm);
int port_checkForTimeout(machineState * vm);
void hexDumpBuf(unsigned char *buf, int size);

#endif				//_PORTHW_INCLUDED
