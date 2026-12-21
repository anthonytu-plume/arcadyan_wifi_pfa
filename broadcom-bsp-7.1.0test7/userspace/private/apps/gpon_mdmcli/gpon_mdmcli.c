/***********************************************************************
 *
 *
<:copyright-BRCM:2020:proprietary:gpon

   Copyright (c) 2020 Broadcom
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
 *
 ************************************************************************/

#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/time.h>
#include <errno.h>

#include "bcm_retcodes.h"
#include "cms_msg.h"
#include "cms_mdm.h"  // for UNINITIALIZED_SHM_ID
#include "cms_util.h"
#include "mdm_cli.h"
#include "bcm_ulog.h"
#include "bcm_comp_md.h"
#include "mdm_cli_gpon.h"


static CLI_CMD_ITEM cliCmdTableGpon[] = {
   { "omci", "OMCI config and debug commands",  processOmciCmd },
};

/* Static function prototypes. */
static SINT32 gpon_cli_main();


static void usage()
{
   printf("usage: gpon_mdmcli [-v num]\n");
   return;
}

int main(int argc, char **argv)
{
   SINT32 r, c, verbosity=0;
   UBOOL8 useConfiguredLogLevel=TRUE;
   BcmuLogLevel logLevel=BCMULOG_DEFAULT_LEVEL;
   SINT32 shmId=UNINITIALIZED_SHM_ID;
   void *cliMsgHandle=NULL;
   BcmRet ret;

   bcmuLog_notice("Entered: argv[0]=%s", argv[0]);

   /* parse command line args */
   while ((c = getopt(argc, argv, "v:")) != -1)
   {
      switch(c)
      {
      case 'v':
         verbosity = atoi(optarg);
         if (verbosity == 0)
         {
            logLevel = BCMULOG_LEVEL_ERR;
         }
         else if (verbosity == 1)
         {
            logLevel = BCMULOG_LEVEL_NOTICE;
         }
         else
         {
            logLevel = BCMULOG_LEVEL_DEBUG;
         }
         useConfiguredLogLevel = FALSE;
         break;

      default:
         usage();
         printf("%s: bad arguments, exit\n", argv[0]);
         exit(-1);
      }
   }

   // This call is needed to set the prompt in the CLI.
   if (compMd_launchedAsCli(argv[0]) != TRUE)
   {
      printf("%s: not launched as cli, exit\n", argv[0]);
      exit(-1);
   }

   if (useConfiguredLogLevel)
   {
      // TODO: read saved logLevel from MDM and set it.
   }
   else
   {
      bcmuLog_setLevel(logLevel);
   }

   ret = compMd_initCli(GPON_KEY_OFFSET, (void *) MDM_SHM_ATTACH_ADDR_GPON,
                        GPON_MSG_BUS, &cliMsgHandle, &shmId);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("gpon_cli init failed ret=%d", ret);
      exit(-1);
   }

   mdmCli_registerAppCmds(cliCmdTableGpon,
                          sizeof(cliCmdTableGpon)/sizeof(CLI_CMD_ITEM));

   r = gpon_cli_main();

   return r;
}


/** This is the main loop of the gpon CLI.
 */
SINT32 gpon_cli_main()
{
   printf("\n\nEntering gpon CLI:\n");
   while (mdmCli_keepLooping())
   {
      mdmCli_processCliInput();
   }
   return 0;
}
