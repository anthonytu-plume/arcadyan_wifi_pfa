/***********************************************************************
 *
 *  Copyright (c) 2007 Broadcom
 *  All Rights Reserved
 *
 *  <:label-BRCM:2011:proprietary:gpon
 *
 *   This program is the proprietary software of Broadcom and/or its
 *   licensors, and may only be used, duplicated, modified or distributed pursuant
 *   to the terms and conditions of a separate, written license agreement executed
 *   between you and Broadcom (an "Authorized License").  Except as set forth in
 *   an Authorized License, Broadcom grants no license (express or implied), right
 *   to use, or waiver of any kind with respect to the Software, and Broadcom
 *   expressly reserves all rights in and to the Software and all intellectual
 *   property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *   NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *   BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *   Except as expressly set forth in the Authorized License,
 *
 *   1. This program, including its structure, sequence and organization,
 *      constitutes the valuable trade secrets of Broadcom, and you shall use
 *      all reasonable efforts to protect the confidentiality thereof, and to
 *      use this information only in connection with your use of Broadcom
 *      integrated circuit products.
 *
 *   2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *      AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *      WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *      RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *      ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *      FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *      COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *      TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *      PERFORMANCE OF THE SOFTWARE.
 *
 *   3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *      ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *      INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *      WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *      IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *      OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *      SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *      SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *      LIMITED REMEDY.
 *  :>
 *
 ************************************************************************/

/*****************************************************************************
*    Description:
*
*      OMCI CLI command implementation.
*
*****************************************************************************/


#ifdef DMP_X_ITU_ORG_GPON_1 /* aka SUPPORT_OMCI */

/* ---- Include Files ----------------------------------------------------- */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>

#include "cms.h"
#include "cms_log.h"
#include "cms_util.h"
#include "cms_core.h"
#include "cms_msg.h"

#include "prctl.h"

#include "omcicust_defs.h"
#include "omcicfg_defs.h"
#include "ponsys_api.h"
#include "ethswctl_api.h"


/* ---- Private Constants and Types --------------------------------------- */

#define CLIAPP_LOCK_TIMEOUT 6000 /* ms */

#define MAX_OPTS 12

#define ETH_PORT_TYPE_RG     "rg"
#define ETH_PORT_TYPE_ONT    "ont"
#define ETH_PORT_TYPE_RG_ONT "rgont"

#define GPON_TCONT_ALL 0xffff


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

extern void rutOmci_printPorts(void);


/* ---- Private Variables ------------------------------------------------- */

extern void *cliPrvtMsgHandle;

static const char omciusage[] = "\nUsage:\n";

static const char omciHelpSummary[] =
"Usage: omci <command> or omci <command> --help\n\n"
"OMCI MIB or behavior configuration:\n"
"        omci bridge        OMCI bridge setting\n"
"        omci eth           OMCI MIB ETH port mode (sfu|rg) and instances setting\n"
"        omci mcast         OMCI multicast setting\n"
"        omci misc          OMCI miscellaneous settings\n"
"        omci promiscmode   OMCI response result code option\n"
"        omci tcont         OMCI MIB T-CONT ME instances setting\n"
"        omci tmoption      Traffic management configuration options\n"
#if defined(DMP_X_ITU_ORG_VOICE_1)
"        omci voice         OMCI MIB voice model options\n"
#endif /* DMP_X_ITU_ORG_VOICE_1 */
#if defined(OMCI_RAW_MSG_SUPPORT)
"        omci rawmode       Accepting and relaying OMCI raw messages via WEB UI\n"
#endif /* OMCI_RAW_MSG_SUPPORT */
"        omci unipathmode   OMCI data model parsing option\n";

static const char omcitcontfmt[] =
"        omci tcont --portmax <0..%d> --startid <0..65535>\n"
"        omci tcont --tcontid <0..%d|all> --policy <sp|wrr> [--maxqnum <0..%d>\n"
"                   --maxspqnum <0..%d>]\n"
"        omci tcont --schedulernum <0..%d>\n"
"                     number of schedulers between PQ and T-CONT\n"
"        omci tcont --qinit <on|off>\n"
"                     on: init queues when the T-CONT is set\n"
"                     off: init queue when the queue is used by a GEM port\n"
"        omci tcont --allocidInit <255|65535>\n"
"        omci tcont --status\n";

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
static const char omciethhgufmt[] =
"        omci eth --startid <0..65535> --veip <0|1>\n"
"        omci eth --port <0..%d|ifname> --type <rg|ont|rgont>\n";
#else
static const char omciethsfufmt[] =
"        omci eth --flexid --mode <on|off>\n"
"        omci eth --flexid --portid <0..%d|ifname> --meid <0..65535>\n";
#endif   /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

static const char omciethfmt[] =
"        omci eth --portmax <0..%d>\n"
"        omci eth --slotid --fe <0..255> --ge <0..255> --xge <0..255>\n"
"        omci eth --show\n";

static const char omciunipathmode[] =
"        omci unipathmode --help\n\
        omci unipathmode --status\n\
        omci unipathmode --mode <on|off>\n";

static const char omcipromiscmode[] =
"        omci promiscmode --help\n\
        omci promiscmode --status\n\
        omci promiscmode --mode <on|off>\n";

#if defined(OMCI_RAW_MSG_SUPPORT)
static const char omcirawmode[] =
"        omci rawmode --help\n\
        omci rawmode --status\n\
        omci rawmode --mode <on|off>\n";
#endif /* OMCI_RAW_MSG_SUPPORT */

static const char omcitmoption[] =
"        omci tmoption --help\n"
"        omci tmoption --status\n"
"        omci tmoption --usmode <0(priority)|1(rate)|2(priority and rate)>\n"
"        omci tmoption --dsqueue <0(skip)|1(deprecated)|2(extended pbit)>\n"
"        omci tmoption --flexmode <val>\n"
"                        val: QoS configuration flexibility in ONU2-G ME\n";

static const char omcibridge[] =
"        omci bridge --help\n\
        omci bridge --status\n\
        omci bridge --lanbrgname <\"name\">\n\
        omci bridge --fwdmask <0..65535>\n";

static const char omcimisc[] =
"        omci misc --help\n"
"        omci misc --status\n"
"        omci misc --extvlandefault <0(disable)|1(us)|2(ds)|3(both)>\n"
"        omci misc --extvlansort <0(disable)|1(onfilter)>\n"
"        omci misc --extvlandsmode <255(disable)|<0..8>\n"
"        omci misc --omccversion <hex> (default 0)\n"
#if defined(OMCI_DEBUG_PSK_SUPPORT)
"        omci misc --psk <secret(32 chars)>\n"
#endif /* OMCI_DEBUG_PSK_SUPPORT */
"        omci misc --extmsg <on|off>\n"
"                    Enable/disble extended message set\n"
"        omci misc --mapperdsmode <on|off>\n"
"                    Enable/disble 802.1p mapper ds mode\n";

#if defined(DMP_X_ITU_ORG_VOICE_1)
static const char omcivoice[] =
"        omci voice --help\n\
        omci voice --status\n\
        omci voice --model <0(omci path)|1(ip path)\n";
#endif   // DMP_X_ITU_ORG_VOICE_1

static const char omcimcast[] =
"        omci mcast --help\n\
        omci mcast --status\n\
        omci mcast --hostctrl <on|off>\n\
        omci mcast --joinfwd <on|off>\n";


/* ---- Functions --------------------------------------------------------- */

/***************************************************************************
 * Function Name: cmdOmciTcontGenHelp
 * Description  : Generate and print help information about the T-CONT
 ***************************************************************************/
static void cmdOmciTcontGenHelp(void)
{
    char tcontHelp[BUFLEN_1024];
    UINT32 tcontIdMax = get_rdpa_user_num_tconts() - 1;

    snprintf(tcontHelp, sizeof(tcontHelp), omcitcontfmt,
      get_rdpa_user_num_tconts(), tcontIdMax,
      OMCI_PHY_US_PQ_MAX, OMCI_PHY_US_PQ_MAX, OMCI_PHY_US_TS_MAX);
    printf("%s%s", omciusage, tcontHelp);
}

/***************************************************************************
 * Function Name: cmdOmciEthGenHelp
 * Description  : Generate and print help information about ETH ports.
 ***************************************************************************/
static void cmdOmciEthGenHelp(void)
{
#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
    char ethHguHelp[BUFLEN_1024];
    char ethHelp[BUFLEN_1024];

    snprintf(ethHguHelp, sizeof(ethHguHelp), omciethhgufmt,
      OMCI_HGU_ETH_PORT_MAX - 1);
    snprintf(ethHelp, sizeof(ethHelp), omciethfmt, OMCI_HGU_ETH_PORT_MAX);
    printf("%s%s%s", omciusage, ethHguHelp, ethHelp);
#else
    char ethSfuHelp[BUFLEN_1024];
    char ethHelp[BUFLEN_1024];

    snprintf(ethSfuHelp, sizeof(ethSfuHelp), omciethsfufmt,
      OMCI_PHY_ETH_PORT_MAX - 1);
    snprintf(ethHelp, sizeof(ethHelp), omciethfmt, OMCI_PHY_ETH_PORT_MAX);
    printf("%s%s%s", omciusage, ethSfuHelp, ethHelp);
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
}

/***************************************************************************
 * Function Name: cmdOmciHelp
 * Description  : Prints help information about the OMCI commands
 ***************************************************************************/
static void cmdOmciHelp(char *help)
{
    if (help == NULL || strcasecmp(help, "--help") == 0)
    {
        printf("%s",  omciHelpSummary);
    }
    else if (strcasecmp(help, "bridge") == 0)
    {
        printf("%s%s", omciusage, omcibridge);
    }
    else if (strcasecmp(help, "eth") == 0)
    {
        cmdOmciEthGenHelp();
    }
    else if (strcasecmp(help, "mcast") == 0)
    {
        printf("%s%s", omciusage, omcimcast);
    }
    else if (strcasecmp(help, "misc") == 0)
    {
        printf("%s%s", omciusage, omcimisc);
    }
    else if (strcasecmp(help, "promiscmode") == 0)
    {
        printf("%s%s", omciusage, omcipromiscmode);
    }
#if defined(OMCI_RAW_MSG_SUPPORT)
    else if (strcasecmp(help, "rawmode") == 0)
    {
        printf("%s%s", omciusage, omcirawmode);
    }
#endif /* OMCI_RAW_MSG_SUPPORT */
    else if (strcasecmp(help, "tcont") == 0)
    {
        cmdOmciTcontGenHelp();
    }
    else if (strcasecmp(help, "tmoption") == 0)
    {
        printf("%s%s", omciusage, omcitmoption);
    }
    else if (strcasecmp(help, "unipathmode") == 0)
    {
        printf("%s%s", omciusage, omciunipathmode);
    }
#if defined(DMP_X_ITU_ORG_VOICE_1)
    else if (strcasecmp(help, "voice") == 0)
    {
        printf("%s%s", omciusage, omcivoice);
    }
#endif
}

/***************************************************************************
 * Function Name: cmdOmciTcontMaxNum
 * Description  : configure maximum number of TConts and the first TCont
 *                managed entity ID.
 ***************************************************************************/
static CmsRet cmdOmciTcontMaxNum(UINT32 tcontNumMax, UINT32 startId)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    // Attempt to lock MDM.
    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) ==
      CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void *)&obj)) == CMSRET_SUCCESS)
        {
            obj->numberOfTConts = tcontNumMax;
            obj->tcontManagedEntityId = startId;

            cmsObj_set(obj, &iidStack);
            cmsObj_free((void **)&obj);

            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciTcontQinit
 * Description  : configure upstream priority queue init options.
 ***************************************************************************/
static CmsRet cmdOmciTcontQinit(UBOOL8 flag)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    // Attempt to lock MDM.
    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) ==
      CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void *)&obj)) == CMSRET_SUCCESS)
        {
            obj->queueInit = flag;

            cmsObj_set(obj, &iidStack);
            cmsObj_free((void **)&obj);

            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciTcontAllocIdInit
 * Description  : configure alloc-id init value.
 ***************************************************************************/
static CmsRet cmdOmciTcontAllocIdInit(UINT16 initValue)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    // Attempt to lock MDM.
    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) ==
      CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void *)&obj)) == CMSRET_SUCCESS)
        {
            obj->allocIdInitValue = initValue;

            cmsObj_set(obj, &iidStack);
            cmsObj_free((void **)&obj);

            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciTcontTrafficSchedulers
 * Description  : enable T-CONT QoS with Traffic Schedulers
 ***************************************************************************/
static CmsRet cmdOmciTcontTrafficSchedulers(UINT32 tsNumPerTcont)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    // Attempt to lock MDM.
    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) ==
      CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void *)&obj)) == CMSRET_SUCCESS)
        {
            obj->trafficSchedulers = tsNumPerTcont;

            cmsObj_set(obj, &iidStack);
            cmsObj_free((void **)&obj);

            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciTcontPolicy
 * Description  : configure scheduling policy of TCont.
 ***************************************************************************/
static CmsRet cmdOmciTcontPolicy(UINT32 tcontId, UINT32 policy, UINT32 maxQnum,
  UINT32 maxSpQnum)
{
    CmsRet ret;
    UINT8 *tcontPoliciesBufP = NULL;
    UINT32 tcontPoliciesBufLen;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;
    char *hexStr = NULL;

    // Attempt to lock MDM.
    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) ==
      CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void *)&obj)) == CMSRET_SUCCESS)
        {
            ret = cmsUtl_hexStringToBinaryBuf(obj->tcontPolicies,
              &tcontPoliciesBufP, &tcontPoliciesBufLen);
            if (ret != CMSRET_SUCCESS)
            {
               cmsObj_free((void **)&obj);
               cmsLck_releaseLock();
               CMSMEM_FREE_BUF_AND_NULL_PTR(tcontPoliciesBufP);
               cmsLog_error("Could not convert HEXBINARY "
                 "omciSys.tcontPolicies, ret = %d", ret);
               return ret;
            }

            omciSetTcontPolicy(tcontPoliciesBufP, tcontId, policy);
            omciSetTcontPrioQueuesNum(tcontPoliciesBufP, tcontId, maxQnum);
            omciSetTcontSpQueuesNum(tcontPoliciesBufP, tcontId, maxSpQnum);

            if ((ret = cmsUtl_binaryBufToHexString(tcontPoliciesBufP,
              tcontPoliciesBufLen, &hexStr)) == CMSRET_SUCCESS)
            {
                CMSMEM_REPLACE_STRING_FLAGS(obj->tcontPolicies, hexStr, 0);
            }
            else
            {
                cmsLog_error("Could not convert BINARY to HEXBINARY "
                  "omciSys.tcontPolicies, ret = %d", ret);
            }

            CMSMEM_FREE_BUF_AND_NULL_PTR(hexStr);

            cmsObj_set(obj, &iidStack);
            cmsObj_free((void **)&obj);

            cmsMgm_saveConfigToFlash();

            cmsMem_free(tcontPoliciesBufP);
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciTcontPolicyAll
 * Description  : configure scheduling policy of all T-CONTs.
 ***************************************************************************/
static void cmdOmciTcontPolicyAll(UINT32 policy, UINT32 maxQnum,
  UINT32 maxSpQnum)
{
    UINT32 tcontId;

    for (tcontId = 0; tcontId < get_rdpa_user_num_tconts(); tcontId++)
    {
        cmdOmciTcontPolicy(tcontId, policy, maxQnum, maxSpQnum);
    }
}

/***************************************************************************
 * Function Name: cmdOmciTcontStatus
 * Description  : Display T-CONT configuration status.
 ***************************************************************************/
static CmsRet cmdOmciTcontStatus(void)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;
    UINT32 tcontIdx = 0;
    UINT32 policy = OMCI_TCONT_POL_POLICY_SP;
    UINT32 maxQnum = 0;
    UINT32 maxSpQnum = 0;
    UINT8 *tcontPoliciesBufP = NULL;
    UINT32 tcontPoliciesBufLen;

    // Attempt to lock MDM.
    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) !=
      CMSRET_SUCCESS)
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
        return ret;
    }

    if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
      (void *)&obj)) == CMSRET_SUCCESS)
    {
        printf("\n========= T-CONT config status =========\n\n");
        printf("  Number of T-CONTs: %d\n",
          obj->numberOfTConts);
        printf("  Starting ME id   : 0x%04x\n",
          obj->tcontManagedEntityId);
        printf("  Queue init mode  : %s\n",
          (obj->queueInit)? "on" : "off");
        printf("  AllocId init value  : 0x%x\n",
          obj->allocIdInitValue);
        printf("  Number of schedulers between PQ and T-CONT: %d\n",
          obj->trafficSchedulers);

        ret = cmsUtl_hexStringToBinaryBuf(obj->tcontPolicies,
          &tcontPoliciesBufP, &tcontPoliciesBufLen);
        if (ret == CMSRET_SUCCESS)
        {
            if (tcontPoliciesBufLen != get_rdpa_user_num_tconts() * sizeof(UINT16))
            {
                printf(" T-CONT policy not configured, policy size %d does "
                  "not match T-CONT number %d * 2\n",
                  tcontPoliciesBufLen, obj->numberOfTConts);
            }
            else
            {
                printf("  T-CONT (index, policy, total queue #, SP queue #)\n");
                for (tcontIdx = 0; tcontIdx < get_rdpa_user_num_tconts(); tcontIdx++)
                {
                    policy = omciGetTcontPolicy(tcontPoliciesBufP, tcontIdx);
                    maxQnum = omciGetTcontPrioQueuesNum(tcontPoliciesBufP,
                      tcontIdx);
                    maxSpQnum = omciGetTcontSpQueuesNum(tcontPoliciesBufP,
                      tcontIdx);
                    printf("  (%2d, %3s, %2d, %2d)", tcontIdx,
                      (policy == OMCI_TCONT_POL_POLICY_SP) ? "sp" :
                      (policy == OMCI_TCONT_POL_POLICY_WRR) ? "wrr" : "wfq",
                      maxQnum, maxSpQnum);
                    if (((tcontIdx + 1) % 3) == 0)
                    {
                        printf("\n");
                    }
                }
                printf("\n\n");
            }
        }
        else
        {
            cmsLog_error("Could not convert HEXBINARY "
              "omciSys.tcontPolicies, ret = %d", ret);
        }

        CMSMEM_FREE_BUF_AND_NULL_PTR(tcontPoliciesBufP);
        cmsObj_free((void**)&obj);
    }

    cmsLck_releaseLock();

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciTcontHandler
 * Description  : T-CONT configuration command handler.
 ***************************************************************************/
void cmdOmciTcontHandler(SINT32 argc, char *argv[])
{
    if (argv[1] == NULL)
    {
        cmdOmciHelp("tcont");
    }
    else if (strcasecmp(argv[1], "--portmax") == 0)
    {
        if ((argc != 5) || (argv[2] == NULL) || (argv[3] == NULL) ||
          (argv[4] == NULL))
        {
            cmsLog_error("Tcont: Missing arguments\n");
            cmdOmciHelp("tcont");
        }
        else if (strcasecmp(argv[3], "--startid") != 0)
        {
            cmsLog_error("Tcont: Invalid argument '%s'\n", argv[3]);
            cmdOmciHelp("tcont");
        }
        else
        {
            UINT32 tcontNumMax = strtoul(argv[2], (char **)NULL, 0);
            UINT32 startId = strtoul(argv[4], (char **)NULL, 0);

            if (tcontNumMax > get_rdpa_user_num_tconts())
            {
                cmsLog_error("Tcont: Invalid argument, tcontNum %d, max %d",
                  tcontNumMax, get_rdpa_user_num_tconts());
                return;
            }

            if (startId >= INVALID_MEID)
            {
                cmsLog_error("Tcont: Invalid argument, startId %d, max 0x%x",
                  startId, INVALID_MEID);
                return;
            }

            cmdOmciTcontMaxNum(tcontNumMax, startId);
        }
    }
    else if (strcasecmp(argv[1], "--tcontid") == 0)
    {
        UINT32 tcontId = 0;
        UINT32 policy = OMCI_TCONT_POL_POLICY_SP;
        UINT32 maxQnum = 0;
        UINT32 maxSpQnum = 0;

        if ((argc != 5) && (argc != 9))
        {
            cmsLog_error("Tcont: Missing or invalid arguments\n");
            cmdOmciHelp("tcont");
            return;
        }

        /* argc >= 5 */
        if ((argv[2] == NULL) || (argv[3] == NULL) || (argv[4] == NULL))
        {
            cmsLog_error("Tcont: Missing arguments\n");
            cmdOmciHelp("tcont");
            return;
        }
        else if (strcasecmp(argv[3], "--policy") != 0)
        {
            cmsLog_error("Tcont: Invalid argument '%s'\n", argv[3]);
            cmdOmciHelp("tcont");
            return;
        }
        else if (strcasecmp(argv[4], "sp") != 0 &&
          strcasecmp(argv[4], "wrr") != 0)
        {
            cmsLog_error("Tcont: Invalid argument '%s'\n", argv[4]);
            cmdOmciHelp("tcont");
            return;
        }

        if (strcasecmp(argv[2], "all") == 0)
        {
            tcontId = GPON_TCONT_ALL;
        }
        else
        {
            tcontId = strtoul(argv[2], (char **)NULL, 0);
            if (tcontId >= get_rdpa_user_num_tconts())
            {
                cmsLog_error("Tcont: Invalid argument, tcontIdx %d, max %d",
                  tcontId, get_rdpa_user_num_tconts() - 1);
                 return;
            }
        }

        if (strcasecmp(argv[4], "wrr") == 0)
        {
            policy = OMCI_TCONT_POL_POLICY_WRR;
        }

        if (argc == 5)
        {
            if (tcontId == GPON_TCONT_ALL)
            {
                cmdOmciTcontPolicyAll(policy, OMCI_DFLT_PQ_PER_TCONT, 0);
            }
            else
            {
                cmdOmciTcontPolicy(tcontId, policy, OMCI_DFLT_PQ_PER_TCONT, 0);
            }
            return;
        }

        /* argc == 9 */
        if (strcasecmp(argv[5], "--maxqnum") != 0)
        {
            cmsLog_error("Tcont: Invalid argument '%s'\n", argv[5]);
            cmdOmciHelp("tcont");
            return;
        }
        else if (strcasecmp(argv[7], "--maxspqnum") != 0)
        {
            cmsLog_error("Tcont: Invalid argument '%s'\n", argv[7]);
            cmdOmciHelp("tcont");
            return;
        }

        maxQnum = strtoul(argv[6], (char **)NULL, 0);
        maxSpQnum = strtoul(argv[8], (char **)NULL, 0);
        if ((maxQnum > OMCI_PHY_US_PQ_MAX) || (maxSpQnum > OMCI_PHY_US_PQ_MAX))
        {
            cmsLog_error("Tcont: Invalid argument, maxQnum %d or maxSpQnum %d, "
              "max %d\n", maxQnum, maxSpQnum, OMCI_PHY_US_PQ_MAX);
            return;
        }

        if (tcontId == GPON_TCONT_ALL)
        {
            cmdOmciTcontPolicyAll(policy, maxQnum, maxSpQnum);
        }
        else
        {
            cmdOmciTcontPolicy(tcontId, policy, maxQnum, maxSpQnum);
        }
    }
    else if (strcasecmp(argv[1], "--qinit") == 0)
    {
        if ((argc != 3) || (argv[2] == NULL))
        {
            cmsLog_error("Tcont: Missing arguments\n");
            cmdOmciHelp("tcont");
        }
        else if (strcasecmp(argv[2], "on") != 0 &&
          strcasecmp(argv[2], "off") != 0)
        {
            cmsLog_error("Tcont: Invalid argument '%s'\n", argv[2]);
            cmdOmciHelp("tcont");
        }
        else
        {
            UBOOL8 flag = FALSE;

            if (strcasecmp(argv[2], "on") == 0)
            {
                flag = TRUE;
            }

            cmdOmciTcontQinit(flag);
        }
    }
    else if (strcasecmp(argv[1], "--allocidInit") == 0)
    {
        if ((argc != 3) || (argv[2] == NULL))
        {
            cmsLog_error("Tcont: Missing arguments\n");
            cmdOmciHelp("tcont");
        }
        else if (strcasecmp(argv[2], "255") == 0)
        {
            cmdOmciTcontAllocIdInit(0xFF);
        }
        else if (strcasecmp(argv[2], "65535") == 0)
        {
            cmdOmciTcontAllocIdInit(0xFFFF);
        }
        else
        {
            cmsLog_error("Tcont: Invalid argument '%s'\n", argv[2]);
            cmdOmciHelp("tcont");
        }
    }
    else if (strcasecmp(argv[1], "--schedulernum") == 0)
    {
        if ((argc != 3) || (argv[2] == NULL))
        {
            cmsLog_error("Tcont: Missing arguments\n");
            cmdOmciHelp("tcont");
        }
        else
        {
            UINT32 tschdPerTcont = strtoul(argv[2], (char **)NULL, 0);

            if (tschdPerTcont > OMCI_PHY_US_TS_MAX)
            {
                cmsLog_error("Tcont: Invalid argument %d, max %d\n",
                  tschdPerTcont, OMCI_PHY_US_TS_MAX);
                return;
            }

            cmdOmciTcontTrafficSchedulers(tschdPerTcont);
        }
    }
    else if (strcasecmp(argv[1], "--status") == 0)
    {
        cmdOmciTcontStatus();
    }
    else
    {
        cmsLog_error("Tcont: Invalid argument '%s'\n", argv[1]);
        cmdOmciHelp("tcont");
    }
}

/***************************************************************************
 * Function Name: cmdOmciEthMaxNum
 * Description  : configure maximum number of Ethernet ports.
 ***************************************************************************/
static void cmdOmciEthMaxNum(char *ethmaxStr)
{
    UINT32 portMax = 0;
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    portMax = strtoul(ethmaxStr, (char**)NULL, 0);
    if (portMax > OMCI_PHY_ETH_PORT_MAX)
    {
        cmsLog_error("Ethernet: Invalid argument, max %d",
          OMCI_PHY_ETH_PORT_MAX);
        return;
    }

    ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT);
    if (ret != CMSRET_SUCCESS)
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
        return;
    }

    if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
      (void *)&obj)) == CMSRET_SUCCESS)
    {
        obj->numberOfEthernetPorts = portMax;
        cmsObj_set(obj, &iidStack);
        cmsObj_free((void**)&obj);

        cmsMgm_saveConfigToFlash();
    }

    cmsLck_releaseLock();
}

/***************************************************************************
 * Function Name: cmdOmciEthFlexMeIdModeConfig
 * Description  : configure PPTP ETH UNI flexible ME id mode.
 ***************************************************************************/
static void cmdOmciEthFlexMeIdModeConfig(char *flexIdModeStr)
{
    UBOOL8 flexMeIdMode = FALSE;
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if (strcasecmp(flexIdModeStr, "on") == 0)
    {
        flexMeIdMode = TRUE;
    }

    ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT);
    if (ret != CMSRET_SUCCESS)
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
        return;
    }

    if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
      (void*)&obj)) == CMSRET_SUCCESS)
    {
        obj->ethUniFlexIdMode = flexMeIdMode;
        cmsObj_set(obj, &iidStack);
        cmsObj_free((void**)&obj);

        cmsMgm_saveConfigToFlash();
    }

    cmsLck_releaseLock();
}

/***************************************************************************
 * Function Name: cmdOmciEthFlexMeIdConfig
 * Description  : configure PPTP ETH UNI flexible ME id.
 ***************************************************************************/
static void cmdOmciEthFlexMeIdConfig(char *portIdxStr, char *meIdStr)
{
    UINT32 portIdx = 0;
    UINT32 meId = 0;
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;
    UBOOL8 foundByIfName = FALSE;
    UINT32 i = 0;
    UINT32 numPorts = 0;

    meId = strtoul(meIdStr, (char**)NULL, 0);
    if (meId >= INVALID_MEID)
    {
        cmsLog_error("Ethernet: Invalid argument, meId %d", meId);
        return;
    }

    ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT);
    if (ret != CMSRET_SUCCESS)
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
        return;
    }

    if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
      (void*)&obj)) == CMSRET_SUCCESS)
    {
        numPorts = obj->numberOfEthernetPorts;

        for (i = 0; i < numPorts; i++)
        {
            char *ifName = bcm_enet_util_get_lan_port_name(i);
            if (ifName != NULL && cmsUtl_strcmp(portIdxStr, ifName) == 0)
            {
                portIdx = i;
                foundByIfName = TRUE;
                break;
            }
        }

        if (!foundByIfName)
        {
            char *endptr = NULL;

            portIdx = strtoul(portIdxStr, &endptr, 0);
            if (endptr == portIdxStr || *endptr != '\0')
            {
                cmsLog_error("Ethernet: Invalid argument, portIdxStr '%s'",
                  portIdxStr);
                cmsObj_free((void**)&obj);
                cmsLck_releaseLock();
                return;
            }
        }

        if (portIdx >= numPorts)
        {
            if (numPorts == 0)
            {
                cmsLog_error("Ethernet: Invalid argument, portIdx %d, "
                  "no Ethernet ports configured", portIdx);
            }
            else
            {
                cmsLog_error("Ethernet: Invalid argument, portIdx %d, max %d",
                  portIdx, numPorts - 1);
            }
            cmsObj_free((void**)&obj);
            cmsLck_releaseLock();
            return;
        }

        switch (portIdx)
        {
            case 0:
                obj->ethernetManagedEntityId1 = meId;
                break;
            case 1:
                obj->ethernetManagedEntityId2 = meId;
                break;
            case 2:
                obj->ethernetManagedEntityId3 = meId;
                break;
            case 3:
                obj->ethernetManagedEntityId4 = meId;
                break;
            case 4:
                obj->ethernetManagedEntityId5 = meId;
                break;
            case 5:
                obj->ethernetManagedEntityId6 = meId;
                break;
            case 6:
                obj->ethernetManagedEntityId7 = meId;
                break;
            case 7:
                obj->ethernetManagedEntityId8 = meId;
                break;
            default:
                cmsLog_error("Ethernet: Invalid argument, portIdx %d"
                  "max %d for flexid mode",
                  portIdx, 8);
                break;
        }

        cmsObj_set(obj, &iidStack);
        cmsObj_free((void**)&obj);

        cmsMgm_saveConfigToFlash();
    }

    cmsLck_releaseLock();
}

/***************************************************************************
 * Function Name: cmdOmciEthSlotIdConfig
 * Description  : configure PPTP ETH UNI slot id.
 ***************************************************************************/
static void cmdOmciEthSlotIdConfig(char *feSlotIdStr, char *geSlotIdStr,
  char *xgeSlotIdStr)
{
    UINT32 feSlotId = RESERVED_SLOTID;
    UINT32 geSlotId = RESERVED_SLOTID;
    UINT32 xgeSlotId = RESERVED_SLOTID;
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    feSlotId = strtoul(feSlotIdStr, (char**)NULL, 0);
    geSlotId = strtoul(geSlotIdStr, (char**)NULL, 0);
    xgeSlotId = strtoul(xgeSlotIdStr, (char**)NULL, 0);

    if ((feSlotId > RESERVED_SLOTID) || (geSlotId > RESERVED_SLOTID) ||
      (xgeSlotId > RESERVED_SLOTID))
    {
        cmsLog_error("Ethernet: Invalid argument, feSlotId %d, geSlotId %d, "
          "xgeSlotId %d, max %d",
          feSlotId, geSlotId, xgeSlotId, RESERVED_SLOTID);
        return;
    }

    ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT);
    if (ret != CMSRET_SUCCESS)
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
        return;
    }

    if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
      (void*)&obj)) == CMSRET_SUCCESS)
    {
        obj->ethUniFeSlotId = feSlotId;
        obj->ethUniGbeSlotId = geSlotId;
        obj->ethUni10GSlotId = xgeSlotId;

        cmsObj_set(obj, &iidStack);
        cmsObj_free((void**)&obj);

        cmsMgm_saveConfigToFlash();
    }

    cmsLck_releaseLock();
}

/***************************************************************************
 * Function Name: cmdOmciEthPortStatus
 * Description  : Show ETH UNI config status.
 ***************************************************************************/
static void cmdOmciEthPortStatus(void)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT))
      != CMSRET_SUCCESS)
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
        return;
    }

    if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
      (void*)&obj)) == CMSRET_SUCCESS)
    {
        printf("   Number of Ethernet ports: %d\n",
          obj->numberOfEthernetPorts);
        printf("   Ethernet UNI slot id      (FE:%d, GE:%d, XGE:%d)\n",
          obj->ethUniFeSlotId, obj->ethUniGbeSlotId, obj->ethUni10GSlotId);

#ifndef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
        switch (obj->ethUniFlexIdMode)
        {
            case 1:
                printf("   Flexible ME id mode is on\n");
                break;
            case 0:
                printf("   Flexible ME id mode is off\n");
                break;
            default:
                printf("   Flexible ME id mode %d is invalid\n",
                  obj->ethUniFlexIdMode);
                break;
        }

        printf("   Ethernet UNI ME id config (1:%d, 2:%d, 3:%d, 4:%d)\n"
               "                             (5:%d, 6:%d, 7:%d, 8:%d)\n",
          obj->ethernetManagedEntityId1, obj->ethernetManagedEntityId2,
          obj->ethernetManagedEntityId3, obj->ethernetManagedEntityId4,
          obj->ethernetManagedEntityId5, obj->ethernetManagedEntityId6,
          obj->ethernetManagedEntityId7, obj->ethernetManagedEntityId8);
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
        printf("   PPTP_ETH_UNI0 as VEIP: %d, VEIP ME id: %d\n",
          obj->veipPptpUni0, obj->veipManagedEntityId1);

        rutOmci_printPorts();
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

        cmsObj_free((void**)&obj);
    }

    cmsLck_releaseLock();
}

/***************************************************************************
 * Function Name: cmdOmciEthVeip
 * Description  : configure PPTP_ETH_UNI0 as VEIP mode.
 ***************************************************************************/
#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
static void cmdOmciEthVeip(char *startid, char *veip)
{
    UINT32 startId = 0;
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    startId = strtoul(startid, (char **)NULL, 0);
    if (startId >= INVALID_MEID)
    {
        cmsLog_error("Ethernet: Invalid argument, startId %d, max 0x%x",
          startId, INVALID_MEID);
        return;
    }

    // Attempt to lock MDM.
    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) == CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void*)&obj)) == CMSRET_SUCCESS)
        {
            if (!strcmp(veip, "1"))
            {
                //1st eth port as veip
                obj->veipPptpUni0 = 1;
                obj->veipManagedEntityId1 = startId;
            }
            else
            {
                obj->veipPptpUni0 = 0;
                obj->veipManagedEntityId1 = OMCI_FIRST_VEIP_MEID;
            }
            cmsObj_set(obj, &iidStack);
            cmsObj_free((void**)&obj);

            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }
}

/***************************************************************************
 * Function Name: cmdOmciEthPortTypeShow
 * Description  : show port type (rg, ont, or rgont) for all ethernet ports.
 ***************************************************************************/
static void cmdOmciEthPortTypeShow(void)
{
    CmsRet ret = CMSRET_INVALID_ARGUMENTS;

    // Attempt to lock MDM.
    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) == CMSRET_SUCCESS)
    {
        rutOmci_printPorts();
        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }
}

/***************************************************************************
 * Function Name: cmdOmciEthPortTypeConfig
 * Description  : configure (rg, ont, or rgont) type for the given ETH port.
 ***************************************************************************/
static void cmdOmciEthPortTypeConfig(char *ethPort, char *type)
{
    UINT32 port = 0;
    OmciEthPortType portType = OMCI_ETH_PORT_TYPE_NONE;
    OmciEthPortType_t eth;
    CmsRet ret = CMSRET_INVALID_ARGUMENTS;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;
    UBOOL8 foundByIfName = FALSE;
    UINT32 i = 0;
    UINT32 numPorts = 0;

    if (strcmp(type, ETH_PORT_TYPE_RG) == 0)
        portType = OMCI_ETH_PORT_TYPE_RG;
    else if (strcmp(type, ETH_PORT_TYPE_ONT) == 0)
        portType = OMCI_ETH_PORT_TYPE_ONT;
    else
        portType = OMCI_ETH_PORT_TYPE_RG_ONT;

    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) == CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void *)&obj)) == CMSRET_SUCCESS)
        {
            numPorts = obj->numberOfEthernetPorts;

            /* First, check if ethPort matches a LAN interface name (e.g. "eth2"). */
            for (i = 0; i < numPorts; i++)
            {
                char *ifName = bcm_enet_util_get_lan_port_name(i);
                if (ifName != NULL && cmsUtl_strcmp(ethPort, ifName) == 0)
                {
                    port = i;
                    foundByIfName = TRUE;
                    break;
                }
            }

            if (!foundByIfName)
            {
                char *endptr = NULL;

                /* Fall back to numeric port index for backward compatibility. */
                port = strtoul(ethPort, &endptr, 0);
                if (endptr == ethPort || *endptr != '\0')
                {
                    cmsLog_error("Ethernet port (%s) is invalid", ethPort);
                    cmsObj_free((void **)&obj);
                    cmsLck_releaseLock();
                    return;
                }
            }

            if (port >= numPorts)
            {
                if (numPorts == 0)
                {
                    cmsLog_error("Ethernet port (%s) is invalid, "
                      "no Ethernet ports configured", ethPort);
                }
                else
                {
                    cmsLog_error("Ethernet port (%s) is out of range <0..%u>",
                      ethPort, (numPorts - 1));
                }
                cmsObj_free((void **)&obj);
                cmsLck_releaseLock();
                return;
            }

            eth.types.all = obj->ethernetTypes;
            omciSetEthPortType(eth.types.all, port, portType);

            obj->ethernetTypes = eth.types.all;

            cmsObj_set(obj, &iidStack);
            cmsObj_free((void **)&obj);

            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();

        cmdOmciEthPortTypeShow();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }
}

#endif   /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

/***************************************************************************
 * Function Name: cmdOmciEthHandler
 * Description  : ETH command handler.
 ***************************************************************************/
void cmdOmciEthHandler(SINT32 argc, char *argv[])
{
    if (argv[1] == NULL)
    {
        cmdOmciHelp("eth");
    }
#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
    else if (strcasecmp(argv[1], "--startid") == 0)
    {
        if ((argc < 5) || (argv[2] == NULL) || (argv[3] == NULL) ||
          (argv[4] == NULL))
        {
            cmsLog_error("Ethernet: Missing arguments\n");
            cmdOmciHelp("eth");
        }
        else if (strcasecmp(argv[3], "--veip") != 0)
        {
            cmsLog_error("Ethernet: Invalid argument '%s'\n", argv[3]);
            cmdOmciHelp("eth");
        }

        cmdOmciEthVeip(argv[2], argv[4]);
    }
    else if (strcasecmp(argv[1], "--port") == 0)
    {
        if ((argc < 5) || (argv[2] == NULL) || (argv[3] == NULL) ||
          (argv[4] == NULL))
        {
            cmsLog_error("Ethernet: Missing arguments\n");
            cmdOmciHelp("eth");
        }
        else if (strcasecmp(argv[3], "--type") != 0)
        {
            cmsLog_error("Ethernet: Invalid argument '%s'\n", argv[3]);
            cmdOmciHelp("eth");
        }
        else if (strcasecmp(argv[4], ETH_PORT_TYPE_RG_ONT) != 0 &&
          strcasecmp(argv[4], ETH_PORT_TYPE_RG) != 0 &&
          strcasecmp(argv[4], ETH_PORT_TYPE_ONT) != 0)
        {
            cmsLog_error("Ethernet: Invalid argument '%s'\n", argv[4]);
            cmdOmciHelp("eth");
        }
        else
        {
            cmdOmciEthPortTypeConfig(argv[2], argv[4]);
        }
    }
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
    else if (strcasecmp(argv[1], "--portmax") == 0)
    {
        if ((argc != 3) || (argv[2] == NULL))
        {
            cmsLog_error("Ethernet: Missing arguments\n");
            cmdOmciHelp("eth");
        }
        else
        {
            cmdOmciEthMaxNum(argv[2]);
        }
    }
    else if (strcasecmp(argv[1], "--flexid") == 0)
    {
        if ((argc < 4) || (argv[2] == NULL) || (argv[3] == NULL))
        {
            cmsLog_error("Ethernet: Missing arguments\n");
            cmdOmciHelp("eth");
        }
        else if (strcasecmp(argv[2], "--mode") == 0)
        {
            if (strcasecmp(argv[3], "on") != 0 &&
              strcasecmp(argv[3], "off") != 0)
            {
                cmsLog_error("Ethernet: Invalid argument '%s'\n", argv[3]);
                cmdOmciHelp("eth");
            }
            else
            {
                cmdOmciEthFlexMeIdModeConfig(argv[3]);
            }
        }
        else if (strcasecmp(argv[2], "--portid") == 0)
        {
            if ((argc < 6) || (argv[2] == NULL) || (argv[3] == NULL) ||
              (argv[4] == NULL) || (argv[5] == NULL))
            {
                cmsLog_error("Ethernet: Missing arguments\n");
                cmdOmciHelp("eth");
            }
            else if (strcasecmp(argv[4], "--meid") != 0)
            {
                cmsLog_error("Ethernet: Invalid argument '%s'\n", argv[3]);
                cmdOmciHelp("eth");
            }
            else
            {
                cmdOmciEthFlexMeIdConfig(argv[3], argv[5]);
            }
        }
    }
    else if (strcasecmp(argv[1], "--slotid") == 0)
    {
        if ((argc < 8) || (argv[2] == NULL) || (argv[3] == NULL) ||
          (argv[4] == NULL) || (argv[5] == NULL) ||
          (argv[6] == NULL) || (argv[7] == NULL))
        {
            cmsLog_error("Ethernet: Missing arguments\n");
            cmdOmciHelp("eth");
        }
        else if ((strcasecmp(argv[2], "--fe") != 0) ||
          (strcasecmp(argv[4], "--ge") != 0) ||
          (strcasecmp(argv[6], "--xge") != 0))
        {
            cmsLog_error("Ethernet: Invalid argument '%s'\n", argv[3]);
            cmdOmciHelp("eth");
        }
        else
        {
            cmdOmciEthSlotIdConfig(argv[3], argv[5], argv[7]);
        }
    }
    else if (strcasecmp(argv[1], "--show") == 0)
    {
        cmdOmciEthPortStatus();
    }
    else
    {
        cmsLog_error("Ethernet: Invalid argument '%s'\n", argv[1]);
        cmdOmciHelp("eth");
    }
}

/***************************************************************************
 * Function Name: cmdOmciUniPathModeStatus
 * Description  : show current uni path mode configuration
 ***************************************************************************/
static CmsRet cmdOmciUniPathModeStatus(void)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    // Attempt to lock MDM.
    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) == CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void*)&obj)) == CMSRET_SUCCESS)
        {
            switch (obj->uniDataPathMode)
            {
            case 1:
                printf("   UNI data path mode is configured to on\n\n");
                break;
            case 0:
                printf("   UNI data path mode is configured to off\n\n");
                break;
            default:
                printf("   UNI data path mode %d is invalid \n\n",
                  obj->uniDataPathMode);
                break;
            }
            cmsObj_free((void **)&obj);
        }
        else
            cmsLog_error("Could not cmsObj_get OmciSystemObject, ret=%d", ret);

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciUniPathModeConfig
 * Description  : configure UNI data path mode:
 *                TRUE - check the UNI ports that MEs on their ANI-UNI path
 *                       have been updated.
 *                FALSE - check the whole OMCI MIB.
 ***************************************************************************/
static CmsRet cmdOmciPathModeConfig(UINT32 uniDataPathMode)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    // Attempt to lock MDM.
    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) == CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void*)&obj)) == CMSRET_SUCCESS)
        {
            obj->uniDataPathMode = uniDataPathMode;
            cmsObj_set(obj, &iidStack);
            cmsObj_free((void**)&obj);
            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    cmdOmciUniPathModeStatus();

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciPromiscModeStatus
 * Description  : show current Promisc mode configuration
 ***************************************************************************/
static CmsRet cmdOmciPromiscModeStatus(void)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    // Attempt to lock MDM.
    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) == CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void *)&obj)) == CMSRET_SUCCESS)
        {
            switch (obj->promiscMode)
            {
            case 0:
                printf("   Promisc mode is configured to off\n\n");
                break;
            case 1:
                printf("   Promisc mode is configured to on\n\n");
                break;
            default:
                printf("   Promisc mode is not configured yet\n\n");
                break;
            }
            cmsObj_free((void **)&obj);
        }
        else
            cmsLog_error("Could not cmsObj_get OmciSystemObject, ret=%d", ret);

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciPromiscModeConfig
 * Description  : configure OMCI promisc mode in DB.
 ***************************************************************************/
static CmsRet cmdOmciPromiscModeConfig(UBOOL8 promiscMode)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) ==
      CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void*)&obj)) == CMSRET_SUCCESS)
        {
            obj->promiscMode = promiscMode;

            cmsObj_set(obj, &iidStack);
            cmsObj_free((void**)&obj);

            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();

        cmdOmciPromiscModeStatus();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    return ret;
}

#if defined(OMCI_RAW_MSG_SUPPORT)
/***************************************************************************
 * Function Name: cmdOmciRawModeStatus
 * Description  : show current raw mode configuration
 ***************************************************************************/
static CmsRet cmdOmciRawModeStatus(void)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    // Attempt to lock MDM.
    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) == CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void *)&obj)) == CMSRET_SUCCESS)
        {
            if (obj->omciRawEnable == TRUE)
                printf("   OMCI raw is enabled - HTTPD should accept OMCI raw messages.\n\n");
            else
                printf("   OMCI raw is disabled - HTTPD should NOT accept OMCI raw messages.\n\n");
            cmsObj_free((void **)&obj);
        }
        else
            cmsLog_error("Could not cmsObj_get OmciSystemObject, ret=%d", ret);

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciRawModeConfig
 * Description  : configure raw mode:
 *                TRUE - allow OMCI raw messages be accepted by HTTPD.
 *                FALSE - disallow OMCI raw messages be accpeted by HTTPD.
 ***************************************************************************/
static CmsRet cmdOmciRawModeConfig(UBOOL8 rawMode)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    // Attempt to lock MDM.
    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) == CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void *)&obj)) == CMSRET_SUCCESS)
        {
            obj->omciRawEnable = rawMode;

            cmsObj_set(obj, &iidStack);
            cmsObj_free((void **)&obj);

            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    cmdOmciRawModeStatus();

    return ret;
}

#endif /* OMCI_RAW_MSG_SUPPORT */

/***************************************************************************
 * Function Name: cmdOmciTmOptionStatus
 * Description  : show current OMCI upstream traffic management option.
 ***************************************************************************/
static CmsRet cmdOmciTmOptionStatus(void)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) == CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0, (void*)&obj))
          == CMSRET_SUCCESS)
        {
            printf("   OMCI upstream traffic management option:\n");
            if (obj->trafficManagementOption == OMCI_TRAFFIC_MANAGEMENT_PRIO)
            {
                printf("    (0) Priority controlled upstream traffic.\n\n");
            }
            else if (obj->trafficManagementOption == OMCI_TRAFFIC_MANAGEMENT_RATE)
            {
                printf("    (1) Rate controlled upstream traffic.\n\n");
            }
            else if (obj->trafficManagementOption == OMCI_TRAFFIC_MANAGEMENT_PRIO_RATE)
            {
                printf("    (2) Priority and rate controlled.\n\n");
            }
            else
            {
                printf("    Invalid option.\n\n");
            }

            printf("   QoS action when the downstream queue in "
              "GEM port network CTP ME is invalid:\n");
            if (obj->dsInvalidQueueAction == OMCI_DS_INVALID_QUEUE_ACTION_NONE)
            {
                printf("    (0) Do not set queue.\n\n");
            }
            else if (obj->dsInvalidQueueAction == OMCI_DS_INVALID_QUEUE_ACTION_PBIT)
            {
                printf("    (1) Set queue ID = packet pbit (HGU).\n\n");
            }
            else if (obj->dsInvalidQueueAction == OMCI_DS_INVALID_QUEUE_ACTION_PBIT_EXT)
            {
                printf("    (2) Set queue ID = packet pbit (SFU and HGU).\n\n");
            }
            else
            {
                printf("    Invalid option.\n\n");
            }
            cmsObj_free((void **)&obj);
        }
        else
        {
            cmsLog_error("Could not cmsObj_get OmciSystemObject, ret=%d", ret);
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciTmOptionConfig
 * Description  : configure OMCI upstream traffic management option.
 ***************************************************************************/
static CmsRet cmdOmciTmOptionConfig(UINT32 tmOption)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) == CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0, (void*)&obj))
          == CMSRET_SUCCESS)
        {
            obj->trafficManagementOption = tmOption;
            cmsObj_set(obj, &iidStack);
            cmsObj_free((void**)&obj);
            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    cmdOmciTmOptionStatus();

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciDsQosConfig
 * Description  : configure OMCI downstream queue setting option.
 ***************************************************************************/
static CmsRet cmdOmciDsQosConfig(UINT32 qosAction)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) == CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void*)&obj)) == CMSRET_SUCCESS)
        {
            obj->dsInvalidQueueAction = qosAction;
            cmsObj_set(obj, &iidStack);
            cmsObj_free((void**)&obj);
            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    cmdOmciTmOptionStatus();

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciMcastHostctrlStatus
 * Description  : show current mcast host control mode configuration
 ***************************************************************************/
static CmsRet cmdOmciMcastHostctrlStatus(void)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    // Attempt to lock MDM.
    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) == CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0, (void *)&obj))
          == CMSRET_SUCCESS)
        {
            if (obj->mcastHostCtrlMode== TRUE)
                printf("   OMCI host controlled multicast is enabled.\n\n");
            else
                printf("   OMCI host controlled multicast is disabled.\n\n");
            cmsObj_free((void **)&obj);
        }
        else
            cmsLog_error("Could not cmsObj_get McastCfgObject, ret=%d", ret);

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciMcastHostctrlConfig
 * Description  : configure mcast mode:
 *                TRUE - Enable Host controlled multicast.
 *                FALSE - Disable Host controlled multicast.
 ***************************************************************************/
static CmsRet cmdOmciMcastHostctrlConfig(UBOOL8 mcastMode)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    // Attempt to lock MDM.
    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) == CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0, (void *)&obj))
          == CMSRET_SUCCESS)
        {
            obj->mcastHostCtrlMode = mcastMode;

            cmsObj_set(obj, &iidStack);
            cmsObj_free((void **)&obj);

            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    cmdOmciMcastHostctrlStatus();

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciVoiceModelSet
 * Description  : Set voice model (OMCI path or IP path).
 ***************************************************************************/
static CmsRet cmdOmciVoiceModelSet(UINT8 model)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT))
      == CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void*)&obj)) == CMSRET_SUCCESS)
        {
            obj->voiceModelOption = model;
            cmsObj_set(obj, &iidStack);
            cmsObj_free((void**)&obj);
            cmsMgm_saveConfigToFlash();
        }
        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret=%d", ret);
    }

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciVoiceModelGet
 * Description  : show current voice model configuration
 ***************************************************************************/
static CmsRet cmdOmciVoiceModelGet(void)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT))
      == CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void*)&obj)) == CMSRET_SUCCESS)
        {
            (obj->voiceModelOption == 0) ? \
              printf("   OMCI path.\n\n") : printf("   IP path.\n\n");
            cmsObj_free((void **)&obj);
        }
        else
        {
            cmsLog_error("cmsObj_get(OmciSystem) failed, ret=%d", ret);
        }
        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout() failed, ret=%d", ret);
    }

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciTmOptionHandler
 * Description  : TM option command handler.
 ***************************************************************************/
void cmdOmciTmOptionHandler(SINT32 argc __attribute__((unused)), char *argv[])
{
    if (argv[1] == NULL)
    {
        cmdOmciHelp("tmoption");
    }
    else if (strcasecmp(argv[1], "--help") == 0)
    {
        cmdOmciHelp("tmoption");
    }
    else if (strcasecmp(argv[1], "--status") == 0)
    {
        cmdOmciTmOptionStatus();
    }
    else if (strcasecmp(argv[1], "--usmode") == 0)
    {
        if (argv[2] == NULL)
        {
            cmsLog_error("TM option: Missing arguments\n");
            cmdOmciHelp("tmoption");
        }
        else
        {
            if (strcasecmp(argv[2], "0") == 0)
            {
                cmdOmciTmOptionConfig(0);
            }
            else if (strcasecmp(argv[2], "1") == 0)
            {
                cmdOmciTmOptionConfig(1);
            }
            else if (strcasecmp(argv[2], "2") == 0)
            {
                cmdOmciTmOptionConfig(2);
            }
            else
            {
                cmsLog_error("TM option: Invalid argument '%s'\n", argv[2]);
                cmdOmciHelp("tmoption");
            }
        }
    }
    else if (strcasecmp(argv[1], "--dsqueue") == 0)
    {
        if (argv[2] == NULL)
        {
            cmsLog_error("TM option: Missing arguments\n");
            cmdOmciHelp("tmoption");
        }
        else
        {
            if (strcasecmp(argv[2], "0") == 0)
            {
                cmdOmciDsQosConfig(0);
            }
            else if (strcasecmp(argv[2], "1") == 0)
            {
                cmdOmciDsQosConfig(1);
            }
            else if (strcasecmp(argv[2], "2") == 0)
            {
                cmdOmciDsQosConfig(2);
            }
            else
            {
                cmsLog_error("TM option: Invalid argument '%s'\n", argv[2]);
                cmdOmciHelp("tmoption");
            }
        }
    }
}

/***************************************************************************
 * Function Name: cmdOmciBridgeStatus
 * Description  : show current bridge setting.
 ***************************************************************************/
static CmsRet cmdOmciBridgeStatus(void)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT))
      == CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void*)&obj)) == CMSRET_SUCCESS)
        {
            printf("   Bridge forwarding mask: 0x%08x\n",
              obj->bridgeGroupFwdMask);
            printf("   Default LAN bridge (Gateway domain) name: %s\n",
              obj->defaultLanBrgName);
            cmsObj_free((void**)&obj);
        }
        else
        {
            cmsLog_error("Could not cmsObj_get OmciSystemObject, ret=%d", ret);
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciBridgeConfig
 * Description  : configure bridge forwarding mask.
 ***************************************************************************/
static CmsRet cmdOmciBridgeConfig(UINT16 mask)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) ==
      CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void*)&obj)) == CMSRET_SUCCESS)
        {
            obj->bridgeGroupFwdMask = mask;
            cmsObj_set(obj, &iidStack);
            cmsObj_free((void**)&obj);
            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    cmdOmciBridgeStatus();

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciLanBrgNameConfig
 * Description  : configure the default Gateway lan bridge name.
 ***************************************************************************/
static CmsRet cmdOmciLanBrgNameConfig(char *brgName)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) ==
      CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void*)&obj)) == CMSRET_SUCCESS)
        {
            CMSMEM_REPLACE_STRING(obj->defaultLanBrgName, brgName);
            cmsObj_set(obj, &iidStack);
            cmsObj_free((void**)&obj);
            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    cmdOmciBridgeStatus();

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciBridgeHandler
 * Description  : OMCI bridge command handler.
 ***************************************************************************/
void cmdOmciBridgeHandler(SINT32 argc __attribute__((unused)), char *argv[])
{
    if (argv[1] == NULL)
    {
        cmdOmciHelp("bridge");
    }
    else if (strcasecmp(argv[1], "--help") == 0)
    {
        cmdOmciHelp("bridge");
    }
    else if (strcasecmp(argv[1], "--status") == 0)
    {
        cmdOmciBridgeStatus();
    }
    else if (strcasecmp(argv[1], "--fwdmask") == 0)
    {
        UINT16 val0;

        if (argv[2] == NULL)
        {
            cmsLog_error("bridge: Missing arguments\n");
            cmdOmciHelp("bridge");
        }
        else
        {
            val0 = strtoul(argv[2], (char**)NULL, 0);
            cmdOmciBridgeConfig(val0);
        }
    }
    else if (strcasecmp(argv[1], "--lanbrgname") == 0)
    {
        char str[BUFLEN_128] = {0};

        if (argv[2] == NULL)
        {
            cmsLog_error("bridge: Missing arguments\n");
            cmdOmciHelp("bridge");
        }
        else
        {
            if (sscanf(argv[2], "\"%64[^\"]\"", str) == 1)
            {
                cmdOmciLanBrgNameConfig(str);
            }
            else
            {
                cmdOmciLanBrgNameConfig("");
            }
        }
    }
}

/***************************************************************************
 * Function Name: cmdOmciMiscStatus
 * Description  : show current miscellaneous setting.
 ***************************************************************************/
static CmsRet cmdOmciMiscStatus(void)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT))
      == CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void*)&obj)) == CMSRET_SUCCESS)
        {
            printf("   Extended VLAN default rule mode: ");
            if (obj->extVlanDefaultRuleEnable == OMCI_FLOW_UPSTREAM)
            {
                printf("Upstream enabled\n");
            }
            else if (obj->extVlanDefaultRuleEnable == OMCI_FLOW_DOWNSTREAM)
            {
                printf("Downstream enabled\n");
            }
            else if (obj->extVlanDefaultRuleEnable == OMCI_FLOW_BOTH)
            {
                printf("Upstream and downstream enabled\n");
            }
            else
            {
                printf("Upstream and downstream disabled %u\n",
                obj->extVlanDefaultRuleEnable);
            }

            printf("   Extended VLAN RxFrameVlanTagOperTable sorting mode: 0x%x\n",
              obj->extVlanSortMode);

            printf("   Extended VLAN downstream mode local setting: 0x%x\n",
              obj->localExtVlanDsMode);

            printf("   OMCC version: 0x%x\n", obj->omccVersion);

            printf("   Extended message set: ");
            if (obj->extMsgSetEnable == TRUE)
            {
                printf("enabled\n");
            }
            else
            {
                printf("disabled\n");
            }

            printf("   802.1p Mapper DS mode: ");
            if (obj->mapperDsMode == TRUE)
            {
                printf("Mapper DS mode enabled\n");
            }
            else
            {
                printf("Mapper DS mode disabled\n");
            }

#if defined(OMCI_DEBUG_PSK_SUPPORT)
            printf("   Pre-shared secret: ");
            if (strlen(obj->psk) == 0)
            {
                printf("NULL(len=0)\n");
            }
            else
            {
                printf("%s(len=%d)\n", obj->psk, (int)strlen(obj->psk));
            }
#endif /* OMCI_DEBUG_PSK_SUPPORT */

            cmsObj_free((void**)&obj);
        }
        else
        {
            cmsLog_error("Could not cmsObj_get OmciSystemObject, ret=%d", ret);
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciMiscExtVlanDefaultRuleConfig
 * Description  : configure Extended VLAN default rule enable mode.
 ***************************************************************************/
static CmsRet cmdOmciMiscExtVlanDefaultRuleConfig(UINT8 mode)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) ==
      CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack,
          0, (void*)&obj)) == CMSRET_SUCCESS)
        {
            obj->extVlanDefaultRuleEnable = mode;
            cmsObj_set(obj, &iidStack);
            cmsObj_free((void**)&obj);
            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    cmdOmciMiscStatus();

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciMiscExtVlanDefaultRuleHandler
 * Description  : OMCI miscellaneous EXT VLAN command handler.
 ***************************************************************************/
void cmdOmciMiscExtVlanDefaultRuleHandler(SINT32 argc __attribute__((unused)),
  char *argv[])
{
    UINT32 val = 0;

    if (argv[2] == NULL)
    {
        cmsLog_error("Misc: Missing arguments\n");
        cmdOmciHelp("misc");
    }
    else
    {
        val = strtoul(argv[2], (char**)NULL, 0);
        if (val > OMCI_FLOW_BOTH)
        {
            cmsLog_error("Misc: Invalid argument '%s'\n", argv[2]);
            cmdOmciHelp("misc");
        }
        else
        {
            cmdOmciMiscExtVlanDefaultRuleConfig(val);
        }
    }
}

/***************************************************************************
 * Function Name: cmdOmciMiscExtVlanRfvtoSortModeConfig
 * Description  : configure RxFrameVlanTagOperTable sorting mode.
 ***************************************************************************/
static CmsRet cmdOmciMiscExtVlanRfvtoSortModeConfig(UINT8 mode)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) ==
      CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack,
          0, (void*)&obj)) == CMSRET_SUCCESS)
        {
            obj->extVlanSortMode = mode;
            cmsObj_set(obj, &iidStack);
            cmsObj_free((void**)&obj);
            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    cmdOmciMiscStatus();

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciMiscExtVlanRfvtoSortModeHandler
 * Description  : OMCI miscellaneous EXT VLAN RxFrameVlanTagOperTable
 *                sorting command handler.
 ***************************************************************************/
void cmdOmciMiscExtVlanRfvtoSortModeHandler(SINT32 argc __attribute__((unused)),
  char *argv[])
{
    UINT32 val = 0;

    if (argv[2] == NULL)
    {
        cmsLog_error("Misc: Missing arguments\n");
        cmdOmciHelp("misc");
    }
    else
    {
        val = strtoul(argv[2], (char**)NULL, 0);
        if (val > OMCI_RFVTO_SORT_FILTER)
        {
            cmsLog_error("Misc: Invalid argument '%s'\n", argv[2]);
            cmdOmciHelp("misc");
        }
        else
        {
            cmdOmciMiscExtVlanRfvtoSortModeConfig(val);
        }
    }
}

/***************************************************************************
 * Function Name: cmdOmciMiscExtVlanDsModeConfig
 * Description  : configure local Extended VLAN downstream mode.
 ***************************************************************************/
static CmsRet cmdOmciMiscExtVlanDsModeConfig(UINT8 mode)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) ==
      CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack,
          0, (void*)&obj)) == CMSRET_SUCCESS)
        {
            obj->localExtVlanDsMode = mode;
            cmsObj_set(obj, &iidStack);
            cmsObj_free((void**)&obj);
            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    cmdOmciMiscStatus();

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciMiscExtVlanDsModeHandler
 * Description  : OMCI miscellaneous EXT VLAN command handler.
 ***************************************************************************/
void cmdOmciMiscExtVlanDsModeHandler(SINT32 argc __attribute__((unused)),
  char *argv[])
{
    UINT32 val = 0;

    if (argv[2] == NULL)
    {
        cmsLog_error("Misc: Missing arguments\n");
        cmdOmciHelp("misc");
    }
    else
    {
        val = strtoul(argv[2], (char**)NULL, 0);
        if (val > 0xff)
        {
            cmsLog_error("Misc: Invalid argument '%s'\n", argv[2]);
            cmdOmciHelp("misc");
        }
        else
        {
            cmdOmciMiscExtVlanDsModeConfig(val);
        }
    }
}

/***************************************************************************
 * Function Name: cmdOmciMiscOmccVersionConfig
 * Description  : configure omcc version.
 ***************************************************************************/
static CmsRet cmdOmciMiscOmccVersionConfig(UINT32 version)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) ==
      CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack,
          0, (void*)&obj)) == CMSRET_SUCCESS)
        {
            obj->omccVersion = version;
            cmsObj_set(obj, &iidStack);
            cmsObj_free((void**)&obj);
            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    cmdOmciMiscStatus();

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciMiscOmccVersionHandler
 * Description  : OMCC version set command handler.
 ***************************************************************************/
void cmdOmciMiscOmccVersionHandler(SINT32 argc __attribute__((unused)),
  char *argv[])
{
    char *argvP = NULL;
    UINT32 val = 0;

    if (argv[2] == NULL)
    {
        cmsLog_error("Misc: Missing arguments\n");
        cmdOmciHelp("misc");
    }
    else
    {
        argvP = argv[2];
        if ((argvP[0] == '0') && ((argvP[1] == 'x') || (argvP[1] == 'X')))
        {
            /* Argument in hex. */
            val = strtoul(&argvP[0], (char**)NULL, 16);
        }
        else
        {
            /* Argument in decimal. */
            val = strtoul(&argvP[0], (char**)NULL, 0);
        }

        cmdOmciMiscOmccVersionConfig(val);
    }
}

/***************************************************************************
 * Function Name: cmdOmciMiscExtMsgSetModeConfig
 * Description  : configure extended message set enable mode.
 ***************************************************************************/
static CmsRet cmdOmciMiscExtMsgSetModeConfig(UBOOL8 mode)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) ==
      CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack,
          0, (void*)&obj)) == CMSRET_SUCCESS)
        {
            obj->extMsgSetEnable = mode;
            cmsObj_set(obj, &iidStack);
            cmsObj_free((void**)&obj);
            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    cmdOmciMiscStatus();

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciMiscExtMsgSetHandler
 * Description  : OMCI extended message set command handler.
 ***************************************************************************/
void cmdOmciMiscExtMsgSetHandler(SINT32 argc __attribute__((unused)),
  char *argv[])
{
    if (argv[2] == NULL)
    {
        cmsLog_error("Misc: Missing arguments\n");
        cmdOmciHelp("misc");
    }
    else
    {
        if (strcasecmp(argv[2], "on") != 0 &&
          strcasecmp(argv[2], "off") != 0)
        {
            cmsLog_error("Misc: Invalid argument '%s'\n", argv[2]);
            cmdOmciHelp("misc");
        }
        else
        {
            if (strcasecmp(argv[2], "on") == 0)
            {
                cmdOmciMiscExtMsgSetModeConfig(TRUE);
            }
            else if (strcasecmp(argv[2], "off") == 0)
            {
                cmdOmciMiscExtMsgSetModeConfig(FALSE);
            }
        }
    }
}

/***************************************************************************
 * Function Name: cmdOmciMiscMapperDsModeConfig
 * Description  : configure 802.1p mapper ds enable mode.
 ***************************************************************************/
static CmsRet cmdOmciMiscMapperDsModeConfig(UBOOL8 mode)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) ==
      CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack,
          0, (void*)&obj)) == CMSRET_SUCCESS)
        {
            obj->mapperDsMode = mode;
            cmsObj_set(obj, &iidStack);
            cmsObj_free((void**)&obj);
            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    cmdOmciMiscStatus();

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciMiscMapperDsModeHandler
 * Description  : OMCI extended message set command handler.
 ***************************************************************************/
void cmdOmciMiscMapperDsModeHandler(SINT32 argc __attribute__((unused)),
  char *argv[])
{
    if (argv[2] == NULL)
    {
        cmsLog_error("Misc: Missing arguments\n");
        cmdOmciHelp("misc");
    }
    else
    {
        if (strcasecmp(argv[2], "on") != 0 &&
          strcasecmp(argv[2], "off") != 0)
        {
            cmsLog_error("Misc: Invalid argument '%s'\n", argv[2]);
            cmdOmciHelp("misc");
        }
        else
        {
            if (strcasecmp(argv[2], "on") == 0)
            {
                cmdOmciMiscMapperDsModeConfig(TRUE);
            }
            else if (strcasecmp(argv[2], "off") == 0)
            {
                cmdOmciMiscMapperDsModeConfig(FALSE);
            }
        }
    }
}

#if defined(OMCI_DEBUG_PSK_SUPPORT)

/***************************************************************************
 * Function Name: cmdOmciAuthPskConfig
 * Description  : configure pre-shared secret.
 ***************************************************************************/
static CmsRet cmdOmciAuthPskConfig(char *bufP)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) ==
      CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void*)&obj)) == CMSRET_SUCCESS)
        {
            CMSMEM_REPLACE_STRING(obj->psk, bufP);
            cmsObj_set(obj, &iidStack);
            cmsObj_free((void**)&obj);
            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciMiscPskHandler
 * Description  : OMCI authentication PSK command handler.
 ***************************************************************************/
void cmdOmciMiscPskHandler(SINT32 argc __attribute__((unused)), char *argv[])
{
    UINT8 *buf = NULL;
    UINT32 bufSize = 0;
    CmsRet ret = CMSRET_SUCCESS;

    if (argv[2] == NULL)
    {
        cmsLog_error("misc: Missing arguments\n");
        cmdOmciHelp("misc");
    }
    else
    {
        ret = cmsUtl_hexStringToBinaryBuf(argv[2], &buf, &bufSize);
        if ((ret == CMSRET_SUCCESS) && (bufSize == ONU_PSK_LEN))
        {
            cmdOmciAuthPskConfig(argv[2]);
        }
        else
        {
            cmsLog_error("Invalid hex string, ret=%d, bufsize=%d",
              ret, bufSize);
        }
        CMSMEM_FREE_BUF_AND_NULL_PTR(buf);
    }
}

#endif /* OMCI_DEBUG_PSK_SUPPORT */

/***************************************************************************
 * Function Name: cmdOmciMiscHandler
 * Description  : OMCI miscellaneous command handler.
 ***************************************************************************/
void cmdOmciMiscHandler(SINT32 argc, char *argv[])
{
    if (argv[1] == NULL)
    {
        cmdOmciHelp("misc");
    }
    else if (strcasecmp(argv[1], "--help") == 0)
    {
        cmdOmciHelp("misc");
    }
    else if (strcasecmp(argv[1], "--status") == 0)
    {
        cmdOmciMiscStatus();
    }
    else if (strcasecmp(argv[1], "--extvlandefault") == 0)
    {
        cmdOmciMiscExtVlanDefaultRuleHandler(argc, argv);
    }
    else if (strcasecmp(argv[1], "--extvlansort") == 0)
    {
        cmdOmciMiscExtVlanRfvtoSortModeHandler(argc, argv);
    }
    else if (strcasecmp(argv[1], "--extvlandsmode") == 0)
    {
        cmdOmciMiscExtVlanDsModeHandler(argc, argv);
    }
    else if (strcasecmp(argv[1], "--omccversion") == 0)
    {
        cmdOmciMiscOmccVersionHandler(argc, argv);
    }
    else if (strcasecmp(argv[1], "--extmsg") == 0)
    {
        cmdOmciMiscExtMsgSetHandler(argc, argv);
    }
    else if (strcasecmp(argv[1], "--mapperdsmode") == 0)
    {
        cmdOmciMiscMapperDsModeHandler(argc, argv);
    }
#if defined(OMCI_DEBUG_PSK_SUPPORT)
    else if (strcasecmp(argv[1], "--psk") == 0)
    {
        cmdOmciMiscPskHandler(argc, argv);
    }
#endif /* OMCI_DEBUG_PSK_SUPPORT */
}

/***************************************************************************
 * Function Name: cmdOmciVoiceHandler
 * Description  : Voice model command handler.
 ***************************************************************************/
void cmdOmciVoiceHandler(SINT32 argc, char **argv)
{
    UINT16 val0;

    if ((argc == 3) && (argv[1] != NULL) &&
      (strcasecmp(argv[1], "--model") == 0))
    {
        val0 = strtoul(argv[2], (char**)NULL, 0);
        if (val0 <= 1)
        {
            cmdOmciVoiceModelSet(val0);
        }
    }
    else if ((argc == 2) && (argv[1] != NULL) &&
      (strcasecmp(argv[1], "--status") == 0))
    {
        cmdOmciVoiceModelGet();
    }
    else
    {
        cmdOmciHelp("voice");
    }
}

/***************************************************************************
 * Function Name: cmdOmciJoinForceForwardStatus
 * Description  : show current upstream join force forwarding option.
 ***************************************************************************/
static CmsRet cmdOmciJoinForceForwardStatus(void)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT))
      == CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void*)&obj)) == CMSRET_SUCCESS)
        {
            printf("   Upstream join force forwarding option:\n");
            if (obj->joinForceForward == FALSE)
            {
                printf("    (0) Forwarding based on OMCI "
                       "'unauthorized join request behaviour' attribute.\n\n");
            }
            else
            {
                printf("    (1) Force forwarding.\n\n");
            }

            cmsObj_free((void**)&obj);
        }
        else
        {
            cmsLog_error("Could not cmsObj_get OmciSystemObject, ret=%d", ret);
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciJoinForceForwardConfig
 * Description  : configure upstream join mode:
 *                TRUE - force forwarding.
 *                FALSE - forwarding based on OMCI "unauthorized join
 *                  request behaviour" attribute.
 ***************************************************************************/
static CmsRet cmdOmciJoinForceForwardConfig(UBOOL8 mode)
{
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *obj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(CLIAPP_LOCK_TIMEOUT)) ==
      CMSRET_SUCCESS)
    {
        if ((ret = cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
          (void*)&obj)) == CMSRET_SUCCESS)
        {
            obj->joinForceForward = mode;
            cmsObj_set(obj, &iidStack);
            cmsObj_free((void**)&obj);
            cmsMgm_saveConfigToFlash();
        }

        cmsLck_releaseLock();
    }
    else
    {
        cmsLog_notice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    cmdOmciJoinForceForwardStatus();

    return ret;
}

/***************************************************************************
 * Function Name: cmdOmciMcastHandler
 * Description  : OMCI multicast command handler.
 ***************************************************************************/
void cmdOmciMcastHandler(SINT32 argc __attribute__((unused)), char *argv[])
{
    if (argv[1] == NULL)
    {
        cmdOmciHelp("mcast");
    }
    else if (strcasecmp(argv[1], "--help") == 0)
    {
        cmdOmciHelp("mcast");
    }
    else if (strcasecmp(argv[1], "--status") == 0)
    {
        cmdOmciMcastHostctrlStatus();
        cmdOmciJoinForceForwardStatus();
    }
    else if (strcasecmp(argv[1], "--hostctrl") == 0)
    {
        if (argv[2] == NULL)
        {
            cmsLog_error("Multicast: Missing arguments\n");
            cmdOmciHelp("mcast");
        }
        else
        {
            if (strcasecmp(argv[2], "on") != 0 &&
              strcasecmp(argv[2], "off") != 0)
            {
                cmsLog_error("Multicast: Invalid argument '%s'\n", argv[2]);
                cmdOmciHelp("mcast");
            }
            else
            {
                if (strcasecmp(argv[2], "on") == 0)
                {
                    cmdOmciMcastHostctrlConfig(TRUE);
                }
                else if (strcasecmp(argv[2], "off") == 0)
                {
                    cmdOmciMcastHostctrlConfig(FALSE);
                }
            }
        }
    }
    else if (strcasecmp(argv[1], "--joinfwd") == 0)
    {
        if (argv[2] == NULL)
        {
            cmsLog_error("Multicast: Missing arguments\n");
            cmdOmciHelp("mcast");
        }
        else
        {
            if (strcasecmp(argv[2], "on") != 0 &&
              strcasecmp(argv[2], "off") != 0)
            {
                cmsLog_error("Multicast: Invalid argument '%s'\n", argv[2]);
                cmdOmciHelp("mcast");
            }
            else
            {
                if (strcasecmp(argv[2], "on") == 0)
                {
                    cmdOmciJoinForceForwardConfig(TRUE);
                }
                else if (strcasecmp(argv[2], "off") == 0)
                {
                    cmdOmciJoinForceForwardConfig(FALSE);
                }
            }
        }
    }
}

/***************************************************************************
 * Function Name: processOmciCmd
 * Description  : Parses OMCI commands
 ***************************************************************************/
void processOmciCmd(char *cmdLine)
{
    SINT32 argc = 0;
    char *argv[MAX_OPTS]={NULL};
    char *last = NULL;
    char cmdLineNew[OMCI_DEBUG_MSG_DATA_LEN_MAX];

    cmsUtl_strncpy(cmdLineNew, cmdLine, OMCI_DEBUG_MSG_DATA_LEN_MAX);
    /* parse the command line and build the argument vector */
    argv[0] = strtok_r(cmdLine, " ", &last);

    if (argv[0] != NULL)
    {
        for (argc=1; argc<MAX_OPTS; ++argc)
        {
            argv[argc] = strtok_r(NULL, " ", &last);

            if (argv[argc] == NULL)
            {
                break;
            }

            cmsLog_debug("arg[%d]=%s", argc, argv[argc]);
        }
    }

    if (NULL == argv[0])
    {
        cmdOmciHelp(NULL);
    }
    else if (strcasecmp(argv[0], "--help") == 0)
    {
        cmdOmciHelp(argv[0]);
    }
#if defined(OMCI_RAW_MSG_SUPPORT)
    else if (strcasecmp(argv[0], "rawmode") == 0)
    {
        if (argv[1] == NULL)
            cmdOmciHelp("rawmode");
        else if (strcasecmp(argv[1], "--help") == 0)
            cmdOmciHelp("rawmode");
        else if (strcasecmp(argv[1], "--status") == 0)
            cmdOmciRawModeStatus();
        else if (strcasecmp(argv[1], "--mode") == 0)
        {
            if (argv[2] == NULL)
            {
                cmsLog_error("Raw mode: Missing arguments\n");
                cmdOmciHelp("rawmode");
            }
            else
            {
                if (strcasecmp(argv[2], "on") != 0 &&
                    strcasecmp(argv[2], "off") != 0)
                {
                    cmsLog_error("Raw mode: Invalid argument '%s'\n", argv[2]);
                    cmdOmciHelp("rawmode");
                }
                else
                {
                    if (strcasecmp(argv[2], "on") == 0)
                    {
                        cmdOmciRawModeConfig(TRUE);
                    }
                    else if (strcasecmp(argv[2], "off") == 0)
                    {
                        cmdOmciRawModeConfig(FALSE);
                    }
                }
            }
        }
    }
#endif /* OMCI_RAW_MSG_SUPPORT */
    else if (strcasecmp(argv[0], "bridge") == 0)
    {
        cmdOmciBridgeHandler(argc, argv);
    }
    else if (strcasecmp(argv[0], "eth") == 0)
    {
        cmdOmciEthHandler(argc, argv);
    }
    else if (strcasecmp(argv[0], "mcast") == 0)
    {
        cmdOmciMcastHandler(argc, argv);
    }
    else if (strcasecmp(argv[0], "misc") == 0)
    {
        cmdOmciMiscHandler(argc, argv);
    }
    else if (strcasecmp(argv[0], "promiscmode") == 0)
    {
        if (argv[1] == NULL)
            cmdOmciHelp("promiscmode");
        else if (strcasecmp(argv[1], "--help") == 0)
            cmdOmciHelp("promiscmode");
        else if (strcasecmp(argv[1], "--status") == 0)
            cmdOmciPromiscModeStatus();
        else if (strcasecmp(argv[1], "--mode") == 0)
        {
            if (argv[2] == NULL)
            {
                cmsLog_error("Promisc mode: Missing arguments\n");
                cmdOmciHelp("promiscmode");
            }
            else
            {
                if (strcasecmp(argv[2], "on") != 0 &&
                    strcasecmp(argv[2], "off") != 0)
                {
                    cmsLog_error("Promisc mode: Invalid argument '%s'\n", argv[2]);
                    cmdOmciHelp("promiscmode");
                }
                else
                {
                    if (strcasecmp(argv[2], "on") == 0)
                    {
                        cmdOmciPromiscModeConfig(1);
                    }
                    else if (strcasecmp(argv[2], "off") == 0)
                    {
                        cmdOmciPromiscModeConfig(0);
                    }
                }
            }
        }
    }
    else if (strcasecmp(argv[0], "tcont") == 0)
    {
        cmdOmciTcontHandler(argc, argv);
    }
    else if (strcasecmp(argv[0], "tmoption") == 0)
    {
        cmdOmciTmOptionHandler(argc, argv);
    }
    else if (strcasecmp(argv[0], "unipathmode") == 0)
    {
        if (argv[1] == NULL)
            cmdOmciHelp("unipathmode");
        else if (strcasecmp(argv[1], "--help") == 0)
            cmdOmciHelp("unipathmode");
        else if (strcasecmp(argv[1], "--status") == 0)
            cmdOmciUniPathModeStatus();
        else if (strcasecmp(argv[1], "--mode") == 0)
        {
            if (argv[2] == NULL)
            {
                cmsLog_error("UNI data path mode: Missing arguments\n");
                cmdOmciHelp("unipathmode");
            }
            else
            {
                if (strcasecmp(argv[2], "on") != 0 &&
                    strcasecmp(argv[2], "off") != 0)
                {
                    cmsLog_error("UNI data path mode: Invalid argument '%s'\n", argv[2]);
                    cmdOmciHelp("unipathmode");
                }
                else
                {
                    if (strcasecmp(argv[2], "on") == 0)
                    {
                        cmdOmciPathModeConfig(1);
                    }
                    else if (strcasecmp(argv[2], "off") == 0)
                    {
                        cmdOmciPathModeConfig(0);
                    }
                }
            }
        }
    }
#if defined(DMP_X_ITU_ORG_VOICE_1)
    else if (strcasecmp(argv[0], "voice") == 0)
    {
        cmdOmciVoiceHandler(argc, argv);
    }
#endif /* DMP_X_ITU_ORG_VOICE_1 */
    else
    {
        printf("Invalid OMCI CLI Command\n");
        cmdOmciHelp(NULL);
    }
}

#endif /* SUPPORT_OMCI */
