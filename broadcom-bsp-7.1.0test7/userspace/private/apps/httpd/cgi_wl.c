/*
* <:copyright-BRCM:2011:proprietary:standard
* 
*    Copyright (c) 2011 Broadcom 
*    All Rights Reserved
* 
*  This program is the proprietary software of Broadcom and/or its
*  licensors, and may only be used, duplicated, modified or distributed pursuant
*  to the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied), right
*  to use, or waiver of any kind with respect to the Software, and Broadcom
*  expressly reserves all rights in and to the Software and all intellectual
*  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
* 
*  Except as expressly set forth in the Authorized License,
* 
*  1. This program, including its structure, sequence and organization,
*     constitutes the valuable trade secrets of Broadcom, and you shall use
*     all reasonable efforts to protect the confidentiality thereof, and to
*     use this information only in connection with your use of Broadcom
*     integrated circuit products.
* 
*  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*     PERFORMANCE OF THE SOFTWARE.
* 
*  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*     LIMITED REMEDY.
:>
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <ctype.h>

#include "httpd.h"
#include "cgi_main.h"
#include "cgi_wl.h"

#include <bcmnvram.h>

#include "cms.h"
#include "cms_log.h"
#include "cms_util.h"
#include "cms_core.h"
#include "cms_msg.h"
#include "cms_dal.h"

#ifdef SUPPORT_WLAN_VISUALIZATION
#include <vis_gui.h>
#endif

void wlParseSetUrl(char *path)
{
    char *query = strchr(path, '?');
    char *name, *value, *next;

    if (query) {
        for (value = ++query; value; value = next) {
            name = strsep(&value, "=");
            if (name) {
                next = value;
                value = strsep(&next, "&");
                if (!value) {
                    value = next;
                    next = NULL;
                }
                cgiUrlDecode(value);
            } else
                next = NULL;
        }
    }
}


void do_wl_status_get(char *path, FILE *fs)
{
    if(nvram_get("_wlrestart_"))
        fputs("0",fs);
    else
        fputs("1",fs);
}

void do_wl_cgi(char *path, FILE *fs)
{
    char filename[WEB_BUF_SIZE_MAX];
    char* query = NULL;
    char* ext = NULL;
    char *beginPtr=NULL;
    int offset=0;
    char tmpBuf[BUFLEN_64];
#ifdef SUPPORT_QUICKSETUP
    int doQuickSetup = FALSE;
#endif

    cmsLog_debug("Enter: path=%s", path);

    query = strchr(path, '?');

    cgiGetValueByName(query, "sessionKey", tmpBuf);
    cgiUrlDecode(tmpBuf);
    cgiSetVar("sessionKey", tmpBuf);

    if ( query != NULL ) {
        wlParseSetUrl(path);
    }

    filename[0] = '\0';

    /*
     * path begins with /webs/; find the offset in case it is prefixed
     * with additional path components.
     */
    beginPtr = strstr(path, "/webs/");
    if (beginPtr == NULL) {
        cmsLog_error("Could not find /webs/ prefix in path %s", path);
        /* we could not find the expected /webs prefix, complain but still
         * use it as is.
         */
        beginPtr = path;
    }
    offset = beginPtr - path;

    ext = strchr(&(path[offset]), '.');
    if ( ext != NULL ) {
        *ext = '\0';
        strncpy(filename, &(path[offset]), sizeof(filename)-1);
        filename[sizeof(filename)-1] = '\0';       
        cmsLog_debug("filename=%s", filename);

#ifdef SUPPORT_QUICKSETUP
        if ( cmsUtl_strcmp(filename, "/webs/quicksetup") == 0 ) {
            doQuickSetup = TRUE;
        }
#endif

        cmsUtl_strcat(filename, ".html");

#ifdef SUPPORT_QUICKSETUP
        if(doQuickSetup == TRUE) {
            glbWlRestartNeeded = TRUE;
            do_ej("/webs/quicksetuptestsucc.html", fs);
            return;
        }
#endif

        do_ej(filename, fs);
    }
}


#ifdef SUPPORT_WIFIWAN

/* XXX TODO: most of the code in this section is data model independent.
 * However, there is a little bit which is TR98 specific.  Need to break that out.
 */
static void writeWifiWanCfgScript(FILE *fs, char *addLoc, char *removeLoc)
{

    /* write html header */
    fprintf(fs, "<html><head>\n");
    fprintf(fs, "<link rel=stylesheet href='stylemain.css' type='text/css'>\n");
    fprintf(fs, "<link rel=stylesheet href='colors.css' type='text/css'>\n");
    fprintf(fs, "<meta HTTP-EQUIV='Pragma' CONTENT='no-cache'>\n");

    /* show wl label of front/rear panel */
    fprintf(fs, "<script language='javascript' src='portName.js'></script>\n");
    fprintf(fs, "<script language='javascript'>\n");
    fprintf(fs, "<!-- hide\n\n");

    /*generate new session key in glbCurrSessionKey*/
    cgiGetCurrSessionKey(0,NULL,NULL);

    /* show wl label of front/rear panel */
    fprintf(fs, "var brdId = '%s';\n", glbWebVar.boardID);
    fprintf(fs, "var intfDisp = '';\n");
    fprintf(fs, "var brdIntf = '';\n");

    fprintf(fs, "function addClick() {\n");
    fprintf(fs, "   var code = 'location=\"' + '%s.html' + '\"';\n", addLoc);    /* for atm, cfgatm, ptm, cfgptm */
    fprintf(fs, "   eval(code);\n");
    fprintf(fs, "}\n\n");

    fprintf(fs, "function removeClick(rml) {\n");
    fprintf(fs, "   var lst = '';\n");
    fprintf(fs, "   if (rml.length > 0)\n");
    fprintf(fs, "      for (i = 0; i < rml.length; i++) {\n");
    fprintf(fs, "         if ( rml[i].checked == true )\n");
    fprintf(fs, "            lst += rml[i].value + ', ';\n");
    fprintf(fs, "      }\n");
    fprintf(fs, "   else if ( rml.checked == true )\n");
    fprintf(fs, "      lst = rml.value;\n");

    fprintf(fs, "   var loc = '%s.cmd?action=remove&rmLst=' + lst;\n\n", removeLoc); /* for atm, dslatm, ptm, dslptm */
    fprintf(fs, "   loc += '&sessionKey=%d';\n",glbCurrSessionKey);
    fprintf(fs, "   var code = 'location=\"' + loc + '\"';\n");
    fprintf(fs, "   eval(code);\n");
    fprintf(fs, "}\n\n");
    fprintf(fs, "// done hiding -->\n");
    fprintf(fs, "</script>\n");

    /* write body title */
    fprintf(fs, "<title></title>\n</head>\n<body>\n<blockquote>\n<form>\n");
    fprintf(fs, "<center>\n");
}

static void cgiWifiWanCfgView(FILE *fs)
{
    NameList *ifList = NULL;
    UBOOL8 isSet = FALSE;
    CmsRet ret;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

#if defined(DMP_X_BROADCOM_COM_DEV2_WIFIWAN_1)
    Dev2WifiSsidObject *ssidObj = NULL;
    Dev2BridgeObject *brObj = NULL;
    InstanceIdStack brIidStack;
    UBOOL8 found;

    /* write Java Script */
    writeWifiWanCfgScript(fs, "cfgwlwan", "wifiwan");
    /* write table */
    fprintf(fs, "<b>WiFi WAN Interface Configuration</b><br><br>\n");
    fprintf(fs, "Choose Add, or Remove to configure WiFi WAN interfaces.<br>\n");
    fprintf(fs, "Allow one WiFi as layer 2 wan interface.<br><br>\n");
    fprintf(fs, "<table border='1' cellpadding='4' cellspacing='0'>\n");
    /* write table header */
    fprintf(fs, "   <tr align='center'>\n");
    fprintf(fs, "      <td class='hd'>Interface/(Name)</td>\n");
    fprintf(fs, "      <td class='hd'>Proxy Bridge</td>\n");
    fprintf(fs, "      <td class='hd'>Remove</td>\n");
    fprintf(fs, "   </tr>\n");
    while ((ret = cmsObj_getNext(MDMOID_DEV2_WIFI_SSID, &iidStack, (void **)&ssidObj)) == CMSRET_SUCCESS)
    {
        if (ssidObj->enable == TRUE && ssidObj->upstream == TRUE)
        {
            found = FALSE;
            memset(&brIidStack, 0x0, sizeof(InstanceIdStack));
            /* Search for the corresponding proxy bridge */
            while (!found && 
                  (ret = cmsObj_getNext(MDMOID_DEV2_BRIDGE, &brIidStack, (void **)&brObj)) == CMSRET_SUCCESS)
            {
                if (brObj->X_BROADCOM_COM_Index == ssidObj->X_BROADCOM_COM_WlBrIndex)
                {
                    found = TRUE;
                    break;
                }
                cmsObj_free((void **)&brObj);
            }

            if (found)
            {
                fprintf(fs, "   <tr align='center'>\n");
                fprintf(fs, "      <td>%s</td>\n", ssidObj->name);
                fprintf(fs, "      <td>%s</td>\n", brObj->X_BROADCOM_COM_IfName);
                /* remove check box */
                fprintf(fs, "      <td align='center'><input type='checkbox' name='rml' value='%s'></td>\n",
                        ssidObj->name);
                fprintf(fs, "   </tr>\n");
                isSet = TRUE; /* set Wl layer2 wan interface already */
                cmsObj_free((void **)&brObj);
            }
        }
        cmsObj_free((void **)&ssidObj);
    }
#else
#error "TR181 must be enabled for WIFIWAN to work!"
#endif

    fprintf(fs, "</table><br>\n");

    /* check available Wl layer2 interface, if there is no iface, don't show add button */
    /* if (cmsDal_getAvailableL2WlIntf(&ifList) == CMSRET_SUCCESS && ifList != NULL)*/
    /* Only support one Wl layer2 interface */
    if (!isSet) {
        fprintf(fs, "<input type='button' onClick='addClick()' value='Add'>\n");
        cmsDal_freeNameList(ifList);
    }

    fprintf(fs, "<input type='button' onClick='removeClick(this.form.rml)' value='Remove'>\n");

    fprintf(fs, "</center>\n</form>\n</blockquote>\n</body>\n</html>\n");
    fflush(fs);
}

static CmsRet cgiWifiWanAdd(char *query, FILE *fs)
{
    char connectionMode[BUFLEN_8];

    cgiGetValueByName(query, "ifname",  glbWebVar.wanL2IfName);
    cgiGetValueByName(query, "connMode",  connectionMode);
    glbWebVar.connMode = atoi(connectionMode);
#ifdef DMP_X_BROADCOM_COM_DEV2_WIFIWAN_1
    cgiGetValueByName(query, "brname",  glbWebVar.brName);
    if (strncmp(glbWebVar.brName, "br", 2) != 0)
    {
        cmsLog_error("invalid brName[%s]", glbWebVar.brName);
        return CMSRET_INVALID_PARAM_VALUE;
    }
#endif

    if (dalWifiWan_addWlInterface(&glbWebVar) != CMSRET_SUCCESS) {
        do_ej("/webs/wifiwanadderr.html", fs);
        return CMSRET_INTERNAL_ERROR;
    } else {
        cmsLog_debug("dalWifiWan_addWlWanInterface ok.");
        /*
         * Wl add was successful, tell handle_request to save the config
         * before releasing the lock.
         */
        glbSaveConfigNeeded = TRUE;
    }

    return CMSRET_SUCCESS;

}

static CmsRet cgiWifiWanRemove(char *query, FILE *fs)
{
    char *pToken = NULL, *pLast = NULL;
    char lst[BUFLEN_1024];
    CmsRet ret=CMSRET_SUCCESS;

    cgiGetValueByName(query, "rmLst", lst);
    pToken = strtok_r(lst, ", ", &pLast);

    while (pToken != NULL) {
        if (strlen(pToken) >= sizeof(glbWebVar.wanL2IfName)) {
            cmsLog_error("rmLst token too long for wanL2IfName: %s", pToken);
            ret = CMSRET_INVALID_PARAM_VALUE;
            return ret;
        }
        cmsUtl_strcpy(glbWebVar.wanL2IfName, pToken);

        if ((ret = dalWifiWan_deleteWlInterface(&glbWebVar)) == CMSRET_REQUEST_DENIED) {
            do_ej("/webs/wifiwandelerr.html", fs);
            return ret;
        } else if (ret != CMSRET_SUCCESS) {
            cmsLog_error("dalWifiWan_deleteWlInterface failed for  failed for %s (ret=%d)", glbWebVar.wanL2IfName, ret);
            return ret;
        }

        pToken = strtok_r(NULL, ", ", &pLast);

    } /* end of while loop over list of connections to delete */

    /*
     * Whether or not there were errors during the delete,
     * save our config.
     */
    glbSaveConfigNeeded = TRUE;

    return ret;
}

void cgiWifiWanCfg(char *query, FILE *fs)
{
    char action[BUFLEN_256];

    cgiGetValueByName(query, "action", action);
    if (cmsUtl_strcmp(action, "add") == 0) {
        if (cgiWifiWanAdd(query, fs) != CMSRET_SUCCESS) {
            return;
        }
    } else if (cmsUtl_strcmp(action, "remove") == 0) {
        if (cgiWifiWanRemove(query, fs) != CMSRET_SUCCESS) {
            return;
        }
    }

    /* for WiFi WAN Interface display */
    cgiWifiWanCfgView(fs);
}

void cgiGetAvailableL2WlIntf(int argc __attribute__((unused)), char **argv __attribute__((unused)), char *varValue)
{
    NameList *nl, *ifList = NULL;
    int first = 1;

    varValue[0] = '\0';
    if (dalWifiWan_getAvailableL2WlIntf(&ifList) != CMSRET_SUCCESS || ifList == NULL) {
        cmsLog_error("Failed to get wlan interface list!");
        return;
    }

    nl = ifList;
    while (nl != NULL) {
        if (!first)
            cmsUtl_strcat(varValue,"|");
        else
            first = 0;
        cmsUtl_strcat(varValue, nl->name);
        nl = nl->next;
    }
    cmsDal_freeNameList(ifList);
    cmsLog_debug("wlan interface list=%s", varValue);
}
#endif /* SUPPORT_WIFIWAN */


