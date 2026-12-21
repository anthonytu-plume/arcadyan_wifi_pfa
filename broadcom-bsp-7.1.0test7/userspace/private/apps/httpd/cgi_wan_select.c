/***********************************************************************
 *
 *  Copyright (c) 2008-2010  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2011:proprietary:standard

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

#include "httpd.h"
#include "cgi_main.h"
#include <board.h>

#if defined(CONFIG_BCM96858) || defined(CONFIG_BCM96856) || \
    defined(CONFIG_BCM96888) || \
	defined(CONFIG_BCM96813) || defined(CONFIG_BCM968880) || \
	defined(CONFIG_BCM96837) || defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0) || \
	defined(CONFIG_BCM968850)
#define TENG
#endif

#if defined(CONFIG_BCM968850)
#define SUPPORT_25GS
#define SUPPORT_HSP
#endif

#if defined(CONFIG_BCM96846) || defined(CONFIG_BCM96856) || \
    defined(CONFIG_BCM96858) || defined(CONFIG_BCM96888) || \
    defined(CONFIG_BCM96837) || defined(CONFIG_BCM968880)
#define SUPPORT_GBE
#endif

static int group_max =
#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
    2
#else
    0
#endif
;

#define SHUTDOWN_WANCONF "wanconf -d"
#define RESTART_WANCONF  "wanconf -f"
#define SET_WAN_PAR_WANCONF "wanconf -t %s -s %s"
#define SET_WAN_TYPE_NONE "wanconf -t NONE"
#define SET_WAN_GROUP "wanconf -g %d"

static char *types[] = {
    "None",
    "Auto detect",
#ifdef SUPPORT_GBE
    "GBE",
#endif
#ifdef SUPPORT_HSP
    "HSP",
#endif
#ifdef SUPPORT_25GS
    "25GS-PON",
#endif
#ifdef TENG
    "XGS-PON",
    "NGPON2",
    "XGPON",
#endif
    "GPON",
    "EPON",
};

/* Must be in the order of 'types' */
static char *types_scratchpad[] = {
    RDPA_WAN_TYPE_VALUE_NONE,
    RDPA_WAN_TYPE_VALUE_AUTO,
#ifdef SUPPORT_GBE
    RDPA_WAN_TYPE_VALUE_GBE,
#endif
#ifdef SUPPORT_HSP
    RDPA_WAN_TYPE_VALUE_HSP,
#endif
#ifdef SUPPORT_25GS
    RDPA_WAN_TYPE_VALUE_25GS,
#endif
#ifdef TENG
    RDPA_WAN_TYPE_VALUE_XGS,
    RDPA_WAN_TYPE_VALUE_NGPON2,
    RDPA_WAN_TYPE_VALUE_XGPON1,
#endif
    RDPA_WAN_TYPE_VALUE_GPON,
    RDPA_WAN_TYPE_VALUE_EPON,
};

/* Must be in the order of 'types' */
static char *rates_supported[][10] = {
    { 0 },                 /* RDPA_WAN_TYPE_VALUE_NONE, */
    { 0 },                 /* RDPA_WAN_TYPE_VALUE_AUTO, */
#ifdef SUPPORT_GBE
    {                      /* RDPA_WAN_TYPE_VALUE_GBE, */
#ifdef TENG
     "1010",
#endif
     "0101", 0},
#endif
#ifdef SUPPORT_HSP
    {"5050", "5025", 0},   /* RDPA_WAN_TYPE_VALUE_HSP, */
#endif
#ifdef SUPPORT_25GS
    {"2525", 0},           /* RDPA_WAN_TYPE_VALUE_25GS, */
#endif
#ifdef TENG
    {"1010", 0},           /* RDPA_WAN_TYPE_VALUE_XGS, */
    {"1010", "1025", 0},   /* RDPA_WAN_TYPE_VALUE_NGPON2, */
    {"1025", 0},           /* RDPA_WAN_TYPE_VALUE_XGPON1, */
#endif
    
    {"2510", 0},           /* RDPA_WAN_TYPE_VALUE_GPON, */

    {                      /* RDPA_WAN_TYPE_VALUE_EPON, */
#ifdef TENG
    "1010", "1001",
#endif
     "0201", "0101", 0},
};

char *rate_str_to_nice_str(char *rate_str)
{
    if (!cmsUtl_strcmp("5050", rate_str))
        return "50/50";

    if (!cmsUtl_strcmp("5025", rate_str))
        return "50/25";

    if (!cmsUtl_strcmp("2525", rate_str))
        return "25/25";

    if (!cmsUtl_strcmp("1010", rate_str))
        return "10/10";

    if (!cmsUtl_strcmp("1001", rate_str))
        return "10/1";

    if (!cmsUtl_strcmp("1025", rate_str))
        return "10/2.5";

    if (!cmsUtl_strcmp("2510", rate_str))
        return "2.5/1";

    if (!cmsUtl_strcmp("0101", rate_str))
        return "1/1";

    if (!cmsUtl_strcmp("0201", rate_str))
        return "2/1";

    return rate_str;
}

void cgiWanSelectCfg(char *query, FILE *fs) 
{
    char buf[BUFLEN_32] = "";
    char *type = "", *rate = "";
    int type_id, i;
    CmsRet ret = CMSRET_SUCCESS;
    int will_be_rebooted;
    int group = -1;

    cgiGetValueByName(query, "type", buf);
    type_id = atoi(buf);
    if (type_id >= 0 && type_id < (int)(sizeof(types)/sizeof(types[0])))
        type = types_scratchpad[type_id]; 
    else
    {
        ret = -1;
        goto Exit;
    }

    cgiGetValueByName(query, "rate", buf);
    i = atoi(buf);
    if (i >= 0 && i < (int)(sizeof(rates_supported[0])/sizeof(rates_supported[0][0])) && rates_supported[type_id][i])
        rate = rates_supported[type_id][i];
    else
    {
        ret = -1;
        goto Exit;
    }

    cgiGetValueByName(query, "reboot", buf);
    will_be_rebooted = atoi(buf);

    if (group_max)
    {
        cgiGetValueByName(query, "group", buf);
        group = atoi(buf);
    }

    if (!will_be_rebooted)
    {
        /*
         * wan type and wan rate will be set thru wanconf restart
         */
        if ( system(SHUTDOWN_WANCONF) == -1 )
        {
            cmsLog_error("system(%s) failed\n", SHUTDOWN_WANCONF);
        }
        sleep (1);

        if (!strncmp(type, RDPA_WAN_TYPE_VALUE_NONE, strlen(RDPA_WAN_TYPE_VALUE_NONE)))
        {
            if ( system(SET_WAN_TYPE_NONE) == -1 )
            {
                cmsLog_error("system(%s) failed\n", SET_WAN_TYPE_NONE);
            }
        }
        else
        {
            snprintf(buf, BUFLEN_32-1, SET_WAN_PAR_WANCONF, type, rate);
            if ( system(buf) == -1 )
            {
                cmsLog_error("system(%s) failed\n", buf);
            }

            if (group_max)
            {
                snprintf(buf, BUFLEN_32-1, SET_WAN_GROUP, group);
                if ( system(buf) == -1 )
                {
                    cmsLog_error("system(%s) failed\n", buf);
                }
            }
        }

        if ( system(RESTART_WANCONF) == -1 )
        {
            cmsLog_error("system(%s) failed\n", RESTART_WANCONF);
        }
        sleep (1);
    }
    else
    {
        /*
         * set scratchpad, after that ONU will be rebooted
         */
        snprintf(buf, BUFLEN_32-1, SET_WAN_PAR_WANCONF, type, rate);
        if ( system(buf) == -1 )
        {
            cmsLog_error("system(%s) failed\n", buf);
        }

        if (group_max)
        {
            snprintf(buf, BUFLEN_32-1, SET_WAN_GROUP, group);
            if ( system(buf) == -1 )
            {
                cmsLog_error("system(%s) failed\n", buf);
            }
        }
    }

Exit:
    cgiGetCurrSessionKey(0, NULL, NULL);
    fprintf(fs, "%d/%d", ret, glbCurrSessionKey);
    fflush(fs);
}

void cgiWanSelectData(int argc __attribute__((unused)), char **argv __attribute__((unused)), char *varValue)
{
    char buf[BUFLEN_32] = {0};
    char rate_selected[BUFLEN_32] = {0};
    char *wan_selected = "";
    char group_selected[BUFLEN_32] = "-1";
    char rates[400] = {0};
    int ret, i, r;
    size_t n = 0;

    for (i = 0; i < (int)(sizeof(types)/sizeof(types[0])); i++)
    {
        snprintf(buf, sizeof(buf), "'%s': [\n", types[i]);
        n = genutil_strlcat(rates, buf, sizeof(rates));
        if (n >= sizeof(rates))
        {
            cmsLog_error("buffer too short");
            break;
        }
        for (r = 0; rates_supported[i][r] != 0; r++)
        {
            snprintf(buf, sizeof(buf), "'%s', ", rate_str_to_nice_str(rates_supported[i][r]));
            n = genutil_strlcat(rates, buf, sizeof(rates));
            if (n >= sizeof(rates))
            {
                cmsLog_error("buffer too short");
                break;
            }
        }
        n = genutil_strlcat(rates, "],\n", sizeof(rates));
        if (n >= sizeof(rates))
        {
            cmsLog_error("buffer too short");
            break;
        }
    }

    memset(&buf, 0, sizeof(buf));
    ret = cmsPsp_get(RDPA_WAN_TYPE_PSP_KEY, buf, sizeof(buf)-1);
    if ((ret > 0) && (ret < (int)sizeof(buf)))
    {
        buf[ret] = '\0';
        for (i = 0; i < (int)(sizeof(types)/sizeof(types[0])); i++)
        {
            if (!cmsUtl_strcmp(types_scratchpad[i], buf))
                wan_selected = types[i];
        }
    }

    ret = cmsPsp_get(RDPA_WAN_RATE_PSP_KEY, buf, sizeof(buf)-1);
    if ((ret > 0) && (ret < (int)sizeof(buf)))
    {
        buf[ret] = '\0';
        cmsUtl_strlcpy(rate_selected, buf, ret);
    }

    if (group_max)
    {
        ret = cmsPsp_get(RDPA_WAN_PORT_GROUP_PSP_KEY, group_selected, sizeof(group_selected)-1);
        if ((ret > 0) && (ret < (int)sizeof(group_selected)))
            group_selected[ret] = '\0';
    }

    sprintf(varValue, "{"
        "rate_selected: '%s',"
        "wan_selected: '%s',"
        "group_selected: %s,"
        "group_max: %d,"
        "rates: {"
        "%s"
        "},"
        "}", rate_str_to_nice_str(rate_selected), wan_selected, group_selected, group_max, rates);
}

