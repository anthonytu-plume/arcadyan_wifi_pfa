/*
<:copyright-BRCM:2020:DUAL/GPL:standard

   Copyright (c) 2020 Broadcom 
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

#ifndef _TCPSPDTEST_VERSION_
#define _TCPSPDTEST_VERSION_

#include <generated/compile.h>
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6,18,0))
#include <generated/utsversion.h>
#endif /* #if (LINUX_VERSION_CODE >= KERNEL_VERSION(6,18,0)) */

#define TCPSPDTEST_VERSION_MAJOR "$Change: 638251 $"  /* CL */
#define TCPSPDTEST_VERSION_EXT   ""  /* Extra version, empty by default, can be changed to any string for extra purpose(i.e. debug) */
#define TCPSPDTEST_VERSION_TIME  UTS_VERSION  /* use same one as Linux kernel */
#define TCPSPDTEST_VERSION_MINOR TCPSPDTEST_VERSION_EXT " " TCPSPDTEST_VERSION_TIME

#endif /* _TCPSPDTEST_VERSION_ */
