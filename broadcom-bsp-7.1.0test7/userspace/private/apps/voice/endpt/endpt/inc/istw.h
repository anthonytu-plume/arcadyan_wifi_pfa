/****************************************************************************
*
* <:copyright-BRCM:2016:DUAL/GPL:voice
* 
*    Copyright (c) 2016 Broadcom 
*    All Rights Reserved
* 
* Unless you and Broadcom execute a separate written software license
* agreement governing use of this software, this software is licensed
* to you under the terms of the GNU General Public License version 2
* (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
* with the following added to such license:
* 
*    As a special exception, the copyright holders of this software give
*    you permission to link this software with independent modules, and
*    to copy and distribute the resulting executable under terms of your
*    choice, provided that you also meet, for each linked independent
*    module, the terms and conditions of the license of that module.
*    An independent module is a module which is not derived from this
*    software.  The special exception does not apply to any modifications
*    of the software.
* 
* Not withstanding the above, under no circumstances may you combine
* this software in any way with any other Broadcom software provided
* under a license other than the GPL, without Broadcom's express prior
* written consent.
* 
* :>
*
****************************************************************************/
#ifndef ISTW_H
#define ISTW_H

/* --- Constants and Types ----------------------------------------------- */
#define IDLE_TIMEOUT_MS      4000

#define VHD_GLOBAL_ID        0xC0FFEE
#define HDSP_RM_HANDLE       0x2222

enum ISTW_EVENT
{
   ISTW_GENERIC_EVT,
   ISTW_FORCED_ACTIVE,
   ISTW_SIGNALLING,
};

/* --- Function Declarations --------------------------------------------- */
void vrgEndptIstwInit(void);
void vrgEndptProcessIdle(void);
void istwEvent(int vhd, enum ISTW_EVENT evt, int val);
void istwPrintState(void);


#endif /* ISTW_H */
