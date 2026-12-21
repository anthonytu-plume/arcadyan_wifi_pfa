/*
  <:copyright-BRCM:2024:proprietary:standard

  Copyright (c) 2024 Broadcom 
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

/*
*******************************************************************************
*
* File Name  : archer_gdx.h
*
* Description: Archer GDX Rx Interface API
*
*              Provides the accelerator side of the GDX (Generic Device
*              Acceleration) binding for SoCs that use the Archer datapath
*              instead of the Crossbow Full Offload datapath. See
*              crossbow/crossbow_gdx.c for the Crossbow equivalent.
*
*              GDX Rx only: packets received on a Generic Device are injected
*              into the Archer classifier. GDX Tx is not supported.
*
*******************************************************************************
*/

#ifndef __ARCHER_GDX_H_INCLUDED__
#define __ARCHER_GDX_H_INCLUDED__

#if defined(CONFIG_BCM_GDX_HW) && defined(CONFIG_BLOG)

/* The GDX socket is a virtual ingress on the ACQ PHY, which it shares with
   WLAN (SYSPORT_RSB_PHY_GDX and SYSPORT_RSB_PHY_WLAN both alias
   SYSPORT_RSB_PHY_ACQ). WLAN consumes ports 0 .. SYSPORT_FLOW_WLAN_PORTS_MAX-1
   as radio indices, so GDX takes the next one to keep the classifier tuple
   unambiguous. Requires sysport_classifier.h.
   Note: sysport_rsb_flow_header_t.ingress_port is 3 bits wide. */
#define ARCHER_GDX_INGRESS_PORT   SYSPORT_FLOW_WLAN_PORTS_MAX

void archer_gdx_stats(void);

int archer_gdx_construct(void);

#else /* !(CONFIG_BCM_GDX_HW && CONFIG_BLOG) */

#define archer_gdx_stats()

static inline int archer_gdx_construct(void) { return 0; }

#endif /* CONFIG_BCM_GDX_HW && CONFIG_BLOG */

#endif  /* defined(__ARCHER_GDX_H_INCLUDED__) */
