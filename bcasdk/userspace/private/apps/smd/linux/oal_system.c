/***********************************************************************
 *
 *  Copyright (c) 2006-2007  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2006:proprietary:standard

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
 *
 ************************************************************************/

#include "cms.h"
#include <fcntl.h>     /* for O_RDRW */
#include <sys/stat.h>  /* for mkdir */
#include <dirent.h>
#include <errno.h>
#include "cms_util.h"
#include "prctl.h"
#include "../oal.h"

/* declared in main.c */
extern UBOOL8 keepLooping;
extern SINT32 shmId;
extern SINT32 maxFd;




CmsRet oalSystem_init()
{
   CmsRet ret=CMSRET_SUCCESS;

   /* Set up signal handlers */

   signal(SIGPIPE, SIG_IGN);

   /*
    * Don't do this => signal(SIGCHLD, SIG_IGN); <==
    * because that will prevent smd's child processes from becoming zombies.
    * Smd wants the children to become zombies when they die so that it can
    * collect info about why they exited.  See discussion in man 2 waitpid.
    */

   /*
    * On the actual Gateway, block SIGINT because user might press control-c to
    * stop a ping command or something.
    */
   signal(SIGINT, SIG_IGN);

   /*
    * When busybox reboots, it will send a SIGTERM to all processes.
    * Smd should ignore it and stay alive so that other apps do not notice smd
    * is dead and print an error message.
    */
   signal(SIGTERM, SIG_IGN);

   /* calling "rtpolicy" to config the kthreads and apps that have already started */
   prctl_runCommandInShellBlocking("rtpolicy_bg auto ALL 2>&1");

   return ret;
}


void oalSystem_cleanup()
{
   return;
}

