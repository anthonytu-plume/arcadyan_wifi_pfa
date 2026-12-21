/***********************************************************************
 *
 *  Copyright (c) 2006-2024  Broadcom Ltd.
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:standard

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

#ifdef DMP_DEVICE2_BASELINE_1

#include <fcntl.h>
#include <sys/file.h>

#include "rut2_ethlag.h"
#include "rut_qos.h"
#include "rut2_bridging.h"
#include "rut_wan.h"
#include "rut_lan.h"
#include "genutil_validate.h"

/*!\file rut2_ethlagteam.c
 * \brief This file contains Ethernet LAG team objects utility functions.
 *
 */

static void teamdRun(const char *ifName, UBOOL8 add)
{
   char cmd[BUFLEN_256] = {0};

   if (add)
       snprintf(cmd, sizeof(cmd), "teamd -g -f /var/%s.conf -d", ifName);
   else
       snprintf(cmd, sizeof(cmd), "teamd -g -k -t %s", ifName);

   cmsLog_debug("\nRunning cmd: %s\n", cmd);
   rut_doSystemAction(__FUNCTION__, cmd); 

   if (!add)
   {
       /* delete the conf file when removing the team interface */
       snprintf(cmd, sizeof(cmd), "rm -f /var/%s.conf", ifName);
       cmsLog_debug("\nRunning cmd: %s\n", cmd);
       rut_doSystemAction(__FUNCTION__, cmd); 
   }
}

static void rutEthLagTeam_enableInterface(const char *ifName)
{
   teamdRun(ifName, TRUE);

   /* set Lag interface up */
   rutEthLag_enableInterface(ifName);
}

static void rutEthLagTeam_disableInterface(const char *ifName)
{
   /* Make sure team interface is up before removing it. */
   if (rut_checkInterfaceUp(ifName) == FALSE)
       rutEthLag_enableInterface(ifName);

   teamdRun(ifName, FALSE);
}

static CmsRet parseTxHashString(const char *txHash, char *outStr)
{
    char *tmpTxHas = NULL, *ptr, *saveTxHash = NULL;
    int wrote = 0, offset = 0, maxlen = BUFLEN_256;

    cmsLog_debug("Entered, txHash %s\n", txHash ? txHash : "(null)");
    
    /* Check for both NULL and empty string - use default "eth" if not specified */
    if (!txHash || txHash[0] == '\0')
    {
        cmsLog_notice("tx hash wasn't specified. Using eth as default");
        snprintf(outStr, maxlen, "[\"eth\"]");
        return CMSRET_SUCCESS;
    }

    tmpTxHas = cmsMem_strdup(txHash);
    if (!tmpTxHas)
    {
        cmsLog_error("Memory allocation failure");
        return CMSRET_RESOURCE_EXCEEDED;
    }

    ptr = strtok_r(tmpTxHas, ",", &saveTxHash);
    if (!ptr)
    {
        cmsLog_notice("tx hash wasn't specified. Using eth as default");
        snprintf(outStr, maxlen, "[\"eth\"]");
        cmsMem_free(tmpTxHas);
        return CMSRET_SUCCESS;
    }

    wrote = snprintf(outStr + offset, maxlen, "[\"%s\"",  ptr);
    offset += wrote;

    ptr = strtok_r(NULL, ",", &saveTxHash);
    while (ptr)
    {
        wrote = snprintf(outStr + offset, maxlen - offset, ", \"%s\"",  ptr);
        offset += wrote;
        ptr = strtok_r(NULL, ",", &saveTxHash);
    }
    cmsMem_free(tmpTxHas);
    snprintf(outStr + offset, maxlen - offset, "]");

    return CMSRET_SUCCESS;
}

static CmsRet rutEthTeam_configInterface(const _Dev2EthLAGObject *obj)
{
    char basedir[CMS_MAX_FULLPATH_LENGTH]={0};
    char txHash[BUFLEN_256]={0};
    char configFilePath[BUFLEN_32]={0};
    FILE *fp = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    snprintf(configFilePath, sizeof(configFilePath), "/var/%s.conf", obj->name);

    if ((ret = cmsUtl_getRunTimePath(configFilePath, basedir, sizeof(basedir))) != CMSRET_SUCCESS)
    {
        cmsLog_error("could not form rootdir, ret=%d", ret);
        return ret;
    }

    if ((ret = parseTxHashString(obj->X_BROADCOM_COM_TxHash, txHash)) != CMSRET_SUCCESS)
    {
        cmsLog_error("tx_hash parsing failed, ret=%d", ret);
        return ret;
    }

    fp = fopen(basedir, "a");
    if (fp == NULL)
    {
        cmsLog_error("can't open %s error = %d\n", basedir, errno);
        return -1;
    }
    if (flock(fileno(fp), LOCK_EX))
    {
        cmsLog_error("can't get file lock for mcpd.conf error = %d\n", errno);
        fclose(fp);
        return -1;
    }
    /* use truncate and rewind here instead of fopen(path, "a+" because of file locking? */
    if (0 != ftruncate(fileno(fp), 0))
    {
        cmsLog_error("ftruncate failed, errno=%d", errno);
        fclose(fp);
        return -1;
    }
    rewind(fp);

    /* Create teamd.conf file */
    fprintf(fp, "{\n");
    fprintf(fp, "        \"device\":               \"%s\",\n", obj->name);
    fprintf(fp, "        \"runner\": {\n");
    fprintf(fp, "                \"name\": \"%s\",\n", obj->X_BROADCOM_COM_Mode);
    if (!cmsUtl_strcmp(obj->X_BROADCOM_COM_Mode, "lacp"))
        fprintf(fp, "                \"fast_rate\": true,\n");
    if (obj->X_BROADCOM_COM_enblDynamic)
    {
        fprintf(fp, "                \"tx_hash\": %s,\n", txHash);
        fprintf(fp, "                \"tx_balancer\": {\n");
        fprintf(fp, "                        \"name\": \"basic\",\n");
        fprintf(fp, "                        \"balancing_interval\": %d\n", obj->X_BROADCOM_COM_balanceInterval);
        fprintf(fp, "                 }\n");
    }
    else
    {
        fprintf(fp, "                \"tx_hash\": %s\n", txHash);
    }
    fprintf(fp, "        },\n");
    fprintf(fp, "        \"ports\":           {\"%s\": {}, \"%s\": {}}\n", obj->X_BROADCOM_COM_EthIfName1,
        obj->X_BROADCOM_COM_EthIfName2);
    fprintf(fp, "}\n");

    fclose(fp);

    return ret;
}

void rutEthLag_configEthIntfOnLagIntf(const char *ethLagName, char *ethIfName, UBOOL8 add)
{
   if (!genutil_validateIfname(ethLagName) || !genutil_validateIfname(ethIfName))
   {
      cmsLog_error("Invalid interface name, ethLagName='%s', ethIfName='%s'", ethLagName, ethIfName);
      return;
   }

   cmsLog_debug("Entered. ethLagName %s, ethIfName %s, add %d\n", ethLagName, ethIfName, add);


   /* always bring down eth port before add/del to EthLag */
   rutEthLag_disableInterface(ethIfName);

   if (add)
   {
       if (qdmIntf_isLayer2IntfNameUpstreamLocked(ethIfName))
       {
           cmsLog_debug("WAN ethr %s -not in the bridge so skip", ethIfName);
       }  
       else
       {
           /* for team device physical interface must be down before adding it */
           rutEthLag_disableInterface(ethIfName);

           /* remove eth interface from bridge port */
#if defined(DMP_DEVICE2_BRIDGE_1)
           rutBridge_deleteIntfNameFromBridge_dev2(ethIfName);
#endif
       }
   }
   else
   {
       /* for team device physical interface must be up before removing it */
       rutEthLag_enableInterface(ethIfName);
   }   
}

void rutEthLag_configInterface(const _Dev2EthLAGObject *obj, UBOOL8 add)
{
    if (add)
    {

        rutEthTeam_configInterface(obj);

        /* remove from bridge first and then add to ethLag */
        rutEthLag_configEthIntfOnLagIntf(obj->name, obj->X_BROADCOM_COM_EthIfName1, add);
        rutEthLag_configEthIntfOnLagIntf(obj->name, obj->X_BROADCOM_COM_EthIfName2, add);

        /* enable ethLag object  */
        rutEthLagTeam_enableInterface(obj->name);
    }
    else
    {
        /* for team - disable the ethLag interface before unload */
        rutEthLagTeam_disableInterface(obj->name);

        /* for delete (!add), move the eth port back from ethLag to bridge */
        rutEthLag_configEthIntfOnLagIntf(obj->name, obj->X_BROADCOM_COM_EthIfName1, add);
        rutEthLag_configEthIntfOnLagIntf(obj->name, obj->X_BROADCOM_COM_EthIfName2, add);   
        rutEthLag_configEthIntfOnBridge("br0", obj->X_BROADCOM_COM_EthIfName1, !add);
        rutEthLag_configEthIntfOnBridge("br0", obj->X_BROADCOM_COM_EthIfName2, !add);
    }

    return;
}

UBOOL8 systemEthLagIntfs(char *bond0Intf, SINT32 bond0IntfStrLen, char *bond1Intf, SINT32 bond1IntfStrLen)
{

   cmsUtl_strncpy(bond0Intf, DEFAULT_ETHLAG_0, bond0IntfStrLen);
   cmsUtl_strncpy(bond1Intf, DEFAULT_ETHLAG_1, bond1IntfStrLen);   

   return TRUE;
}   

void rutEthLag_loadModule(struct utsname kernel)
{
        char cmd[BUFLEN_1024];

        snprintf(cmd, sizeof(cmd)-1, "insmod /lib/modules/%s/kernel/drivers/net/team/team.ko", kernel.release);
        rut_doSystemAction("insertBondingModule", cmd);
        snprintf(cmd, sizeof(cmd)-1, "insmod /lib/modules/%s/kernel/drivers/net/team/team_mode_loadbalance.ko",
            kernel.release);
        rut_doSystemAction("insertTeamModule", cmd);
}

#endif /* DMP_DEVICE2_BASELINE_1 */
