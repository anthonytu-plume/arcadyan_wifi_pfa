/***********************************************************************
 *
 *  Copyright (c) 2004-2010  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:standard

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
 * <:copyright-BRCM:2004:proprietary:standard
 *
 *    Copyright (c) 2004 Broadcom Corporation
 *    All Rights Reserved
 *
 *  This program is the proprietary software of Broadcom Corporation and/or its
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
 * :>
 *
************************************************************************/

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <time.h>
#include <sys/time.h>
#include <sys/types.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <errno.h>
#include <asm/param.h>
#include <fcntl.h>
#include <linux/mii.h>
#include <linux/if_vlan.h>
#include <linux/sockios.h>
#include <sys/types.h>
#include <ctype.h>
#include "bcm/bcmswapitypes.h"
#include "ethctl.h"
#include "bcmnet.h"
#include "ethctl_api.h"
#include "macsec_api.h"

#define ARRAY_SIZE(a) (sizeof(a)/sizeof(a[0]))
static struct ethswctl_data _ethswctl, *ethswctl = &_ethswctl;
static struct ethswctl_data _ethswctl2, *ethswctl2 = &_ethswctl2;

static char *print_speed(int speed, int full_duplex)
{
    static char buf[32];
    snprintf(buf, sizeof(buf), "%d%s%s%s",
        speed>=1000? speed/1000:speed, (speed%1000)==500? ".5":"",
        speed>=1000? "G":"M", full_duplex? "FD": "HD");

    return buf;
}

static inline unsigned long int ethctl_strtoul(const char *str, char **endptr, int base)
{
    /*
        errorno is used by multiple library functions.
        strtoul() only set errno when there is an error.
        Need to clear errno before calling strtoul() to ensure error check is valid.
    */
    errno = 0;
    return strtoul(str, endptr, base);
}

static char *phy_cap_to_string(int phyCap)
{
    static char buf[256];
    int middle = 0;
    int cnt = 0;
    buf[0] = 0;
    if (phyCap & PHY_CAP_100000) cnt += snprintf(buf + cnt, sizeof(buf) - cnt, "%s100GFD", middle++? ":":"");
    if (phyCap & PHY_CAP_50000) cnt += snprintf(buf + cnt, sizeof(buf) - cnt , "%s50GFD", middle++? ":":"");
    if (phyCap & PHY_CAP_25000) cnt += snprintf(buf + cnt, sizeof(buf) - cnt, "%s25GFD", middle++? ":":"");
    if (phyCap & PHY_CAP_10000) cnt += snprintf(buf + cnt, sizeof(buf) -cnt, "%s10GFD", middle++? ":":"");
    if (phyCap & PHY_CAP_5000) cnt += snprintf(buf + cnt, sizeof(buf) -cnt, "%s5GFD", middle++? ":":"");
    if (phyCap & PHY_CAP_2500) cnt += snprintf(buf + cnt, sizeof(buf) -cnt, "%s2.5GFD", middle++? ":":"");
    if (phyCap & PHY_CAP_1000_FULL) cnt += snprintf(buf + cnt, sizeof(buf) -cnt, "%s1GFD", middle++? ":":"");
    if (phyCap & PHY_CAP_1000_HALF) cnt += snprintf(buf + cnt, sizeof(buf) -cnt, "%s1GHD", middle++?":":"");
    if (phyCap & PHY_CAP_100_FULL) cnt += snprintf(buf + cnt, sizeof(buf) -cnt, "%s100MFD", middle++?":":"");
    if (phyCap & PHY_CAP_100_HALF) cnt += snprintf(buf + cnt, sizeof(buf) -cnt, "%s100MHD", middle++?":":"");
    if (phyCap & PHY_CAP_10_FULL) cnt += snprintf(buf + cnt, sizeof(buf) -cnt, "%s10MFD", middle++?":":"");
    if (phyCap & PHY_CAP_10_HALF) cnt += snprintf(buf + cnt, sizeof(buf) -cnt, "%s10MHD", middle++?":":"");
    return buf;
}

static int hexstring_a2n(const char *str, unsigned char *buf, int blen)
{
    int cnt = 0;
    char *endptr;

    if (strlen(str) % 2)
        return -1;
    while (cnt < blen && strlen(str) > 1) {
        unsigned int tmp;
        char tmpstr[3];

        strncpy(tmpstr, str, 2);
        tmpstr[2] = '\0';
        tmp = ethctl_strtoul(tmpstr, &endptr, 16);
        if (errno != 0 || tmp > 0xFF || *endptr != '\0')
            return -1;
        buf[cnt++] = tmp;
        str += 2;
    }
    return 0;
}

static char *phy_speed_mode_string(int config_speed_mode)
{
    static char buf[64] = {0};
    static char *phy_mode_string[] = {
        [INTER_PHY_TYPE_AUTO]    = "Auto",
        [INTER_PHY_TYPE_100BASE_FX] = "100Base-FX",
        [INTER_PHY_TYPE_1000BASE_X] = "1000Base-X",
        [INTER_PHY_TYPE_1GBASE_X]   = "1GBase-X",

        [INTER_PHY_TYPE_1GBASE_R]   = "1GBase-R",
        [INTER_PHY_TYPE_2P5GBASE_X] = "2.5GBase-X",
        [INTER_PHY_TYPE_2P5GBASE_R] = "2.5GBase-R",
        [INTER_PHY_TYPE_2500BASE_X] = "2500Base-X",

        [INTER_PHY_TYPE_2P5GIDLE]   = "2.5GIdle",
        [INTER_PHY_TYPE_5GBASE_R]   = "5GBase-R",
        [INTER_PHY_TYPE_5GBASE_X]   = "5GBase-X",
        [INTER_PHY_TYPE_5000BASE_X] = "5000Base-X",

        [INTER_PHY_TYPE_5GIDLE]     = "5GIdel",
        [INTER_PHY_TYPE_10GBASE_R]  = "10GBase-R",
        [INTER_PHY_TYPE_10GBASE_X]  = "10GBase-X",
        [INTER_PHY_TYPE_SGMII]      = "SGMII",

        [INTER_PHY_TYPE_USXGMII]    = "USXGMII",
        [INTER_PHY_TYPE_SXGMII]      = "SXGMII",
        [INTER_PHY_TYPE_USXGMII_MP]    = "USXGMII_M",
        [INTER_PHY_TYPE_MULTI_SPEED_AN] = "MultiSpeedAN",
    };

    if (config_speed_mode >= (int) ARRAY_SIZE(phy_mode_string))
        config_speed_mode = INTER_PHY_TYPE_AUTO;

    strncpy(buf, phy_mode_string[config_speed_mode], sizeof(buf)-1);
    buf[sizeof(buf)-1] = '\0';
    return buf;
}

static void show_speed_setting(int skfd, struct ifreq *ifr, int sub_port)
{
    struct ethctl_data *ethctl = ifr->ifr_data;
    int is_serdes = (ethctl->flags & ETHCTL_FLAG_ANY_SERDES) > 0;

    ifr->ifr_data = ethswctl;
    bcm_get_link_speed(skfd, ifr, sub_port);

    /* We are interested in speeds, so remove all non speed flags */
    ethswctl->advPhyCaps &= PHY_CAP_PURE_SPEED_AN_CAPS;
    ethswctl->phyCap &= PHY_CAP_PURE_SPEED_AN_CAPS;

    printf("    %s: %s\n", is_serdes? "Serdes Auto Speed Detection": "PHY Auto-Negotiation Configuration",
        ethswctl->advPhyCaps & PHY_CAP_AUTONEG ? "Enabled" :  "Disabled");

    printf("    %s: ", is_serdes? "Serdes Detecting Speeds": "PHY Advertising Speeds");
    if (ethswctl->advPhyCaps != 0 && ethswctl->advPhyCaps != PHY_CAP_AUTONEG &&
        (ethswctl->advPhyCaps & PHY_CAP_PURE_SPEED_CAPS) != (ethswctl->phyCap & PHY_CAP_PURE_SPEED_CAPS))
        printf("%s\n", phy_cap_to_string(ethswctl->advPhyCaps));
    else
        printf("Full Hardware Capable Speeds.\n");

    printf("    %s Speed Capabilities: %s\n", is_serdes? "Serdes":"PHY", phy_cap_to_string(ethswctl->phyCap));

    if (ethswctl->config_speed_mode != INTER_PHY_TYPE_AUTO)
        printf("    PHY Configured Speed Mode: %s\n", phy_speed_mode_string(ethswctl->config_speed_mode));

    printf("    PHY Auto Negotiation: %s\n", ethswctl->config_an_enable == PHY_CFG_AN_OFF? "Off": "On");
    if (ethswctl->cfgAnOffSpeedMbps)
    {
        if (ethswctl->config_an_enable == PHY_CFG_AN_OFF)
            printf("    AN Off Configured Speed:  %s\n", print_speed(ethswctl->cfgAnOffSpeedMbps, ethswctl->cfgAnOffFullDuplex));
        else
            printf("    Configured Speed When AN is Off:  %s\n", print_speed(ethswctl->cfgAnOffSpeedMbps, ethswctl->cfgAnOffFullDuplex));
    }
            
    if (ethswctl->link)
    {
        if (ethswctl->advPhyCaps & PHY_CAP_AUTONEG)
        {
            if (ethswctl->lpPhyCaps)
                printf("    Link Partner Adversting Speeds: %s\n", phy_cap_to_string(ethswctl->lpPhyCaps));
            else
                printf("    Link Partner's AN is Disabled.\n");
        }
        printf("    Link is Up at Speed: %s\n", print_speed(ethswctl->speed, ethswctl->duplex));
    }
    else
        printf("    Link is Down.\n");

    ifr->ifr_data = ethctl;
}

static char *safe_strtok(char *str, char *tok, char **save_ptr)
{
    static char *bf = 0;
    if (str) {
        bf = realloc(bf, strlen(str) + 1);
        strcpy(bf, str);
        str = bf;
    }
    /* coverity[leaked_storage] */
    return strtok_r(str, tok, save_ptr);
}

static char *strstr_case(char *str, char *tok)
{
    char *tk = malloc(strlen(tok) + 1);
    char *st = malloc(strlen(str) + 1);
    char *c;

    snprintf(tk, strlen(tok) + 1, "%s", tok);
    snprintf(st, strlen(str) + 1, "%s", str);

    for (c=tk; *c; c++)
        *c = toupper(*c);

    for (c=st; *c; c++)
        *c = toupper(*c);

    c = strstr(st, tk);
    if (c)
        c = str + (c - st);

    free(tk);
    free(st);

    return c;
}

static int et_cmd_media_type_op(int skfd, struct ifreq *ifr, cmd_t *cmd, char** argv)
{
    int phy_id = 0, sub_port = -1, err;
    int set = 0;
    struct ethctl_data *ethctl = ifr->ifr_data;
    char *endp;
    char *tok;
    char *saveptr = NULL;
    int speeds = 0;

    ifr->ifr_data = ethswctl2;
    bcm_get_link_speed(skfd, ifr, sub_port);

    ethswctl->config_speed_mode = ethswctl2->config_speed_mode;
    ethswctl->speed = ethswctl2->speed;
    ethswctl->duplex = ethswctl2->duplex;
    ethswctl->cfgAnOffSpeedMbps = ethswctl2->cfgAnOffSpeedMbps;
    ethswctl->cfgAnOffFullDuplex = ethswctl2->cfgAnOffFullDuplex;
    ethswctl->config_an_enable = ethswctl2->config_an_enable;
    ethswctl->advPhyCaps = ethswctl2->advPhyCaps;
    ethswctl->ret_val = 0;

    {   /* Scan AN first to determine the speed configuration type */
        char **_argv = argv;
        for(argv += 3; *argv; argv++) {

            if (strcasecmp(*argv, "an") == 0) {
                *argv = "";
                if(*(++argv) == 0)
                    goto error_help;
                if (!strcasecmp(*argv, "Off")) {
                    ethswctl->config_an_enable = PHY_CFG_AN_OFF;
                    ethswctl->advPhyCaps &= ~PHY_CAP_AUTONEG;
                } else if (!strcasecmp(*argv, "On")) {
                    ethswctl->config_an_enable = PHY_CFG_AN_ON;
                    ethswctl->advPhyCaps |= PHY_CAP_AUTONEG;
                } else if (!strcasecmp(*argv, "Auto")) {
                    ethswctl->config_an_enable = PHY_CFG_AN_AUTO;
                    ethswctl->advPhyCaps |= PHY_CAP_AUTONEG;
                } else
                    goto error_help;
                *argv = "";

            }
            else if (strcasecmp(*argv, "auto") == 0) {
                ethswctl->config_an_enable = PHY_CFG_AN_AUTO;
                ethswctl->config_speed_mode = INTER_PHY_TYPE_AUTO;
                ethswctl->advPhyCaps = PHY_CAP_AUTONEG;
                *argv = "";
            }
        }
        argv = _argv;
    }

    for(argv += 3; *argv; argv++) {
        int caps_cleared = 0;
        if (!strcasecmp(*argv, "port")) {
            if (*(++argv) == NULL) goto error_help;
            sub_port = ethctl_strtoul(*argv, &endp, 0);
            if (errno || *endp)
                goto error_help;
        }
        else {
#define DELIMIT ",;:|"
            /* old "10FD|10HD|100FD|100HD|1000FD|1000HD|2500FD|5000FD|10000FD", are
                Deprecated but just still supported silently, the new set will
                match capability symbol returned from hardware in the command display to avoid confusion */
            if (strcspn(*argv, DELIMIT) != strlen(*argv) &&
                (strcasestr(*argv, "Base") || strcasestr(*argv, "GMII") || strcasestr(*argv, "idle"))) {
                fprintf(stderr, "ERROR: Multi XFI Modes Or Mix With Speed Not Allowed.\n");
                goto error_help;
            }

            for(tok = safe_strtok(*argv, DELIMIT, &saveptr);tok; tok=safe_strtok(0, DELIMIT, &saveptr)) {
                if (strstr_case("1000FD|1000HD|2500FD|5000FD|10000FD|25000FD|50000FD|100000FD|"
                    "1GFD|1GHD|2.5GFD|5GFD|10GFD|25GFD|50GFD|100GFD", tok) && ethswctl->config_an_enable == PHY_CFG_AN_OFF) {
                    fprintf(stderr, "ERROR: speed %s requests AN to be enabled.\n", tok);
                    goto error_help;
                }


                if (strstr_case("10FD|10HD|100FD|100HD|1000FD|1000HD|2500FD|5000FD|10000FD|25000FD|50000FD|100000FD|"
                    "10MFD|10MHD|100MFD|100MHD|1GFD|1GHD|2.5GFD|5GFD|10GFD|25GFD|50GFD|100GFD", tok)) {
                    if (ethswctl->config_an_enable != PHY_CFG_AN_OFF && (!caps_cleared)) { 
                        ethswctl->advPhyCaps &= ~PHY_CAP_PURE_SPEED_CAPS;
                        caps_cleared = 1;
                    }

                    if (++speeds > 1 && ethswctl->config_an_enable == PHY_CFG_AN_OFF) {
                        fprintf(stderr, "ERROR: multi speeds configuration requests AN to be enabled.\n");
                        goto error_help;
                    }
                }

                if (strcasecmp(tok, "10FD") == 0 || strcasecmp(tok, "10MFD") == 0) {
                    if (!(ethswctl->advPhyCaps & PHY_CAP_AUTONEG)) {
                        ethswctl->cfgAnOffSpeedMbps = 10;
                        ethswctl->cfgAnOffFullDuplex = 1;
                    }
                    else
                        ethswctl->advPhyCaps |= PHY_CAP_10_FULL;
                } else if (strcasecmp(tok, "10HD") == 0 || strcasecmp(tok, "10MHD") == 0) {
                    if (!(ethswctl->advPhyCaps & PHY_CAP_AUTONEG)) {
                        ethswctl->cfgAnOffSpeedMbps = 10;
                        ethswctl->cfgAnOffFullDuplex = 0;
                    }
                    else
                        ethswctl->advPhyCaps |= PHY_CAP_10_HALF;
                } else if (strcasecmp(tok, "100FD") == 0 || strcasecmp(tok, "100MFD") == 0) {
                    if (!(ethswctl->advPhyCaps & PHY_CAP_AUTONEG)) {
                        ethswctl->cfgAnOffSpeedMbps = 100;
                        ethswctl->cfgAnOffFullDuplex = 1;
                    }
                    else
                        ethswctl->advPhyCaps |= PHY_CAP_100_FULL;
                } else if (strcasecmp(tok, "100HD") == 0 || strcasecmp(tok, "100MHD") == 0) {
                    if (!(ethswctl->advPhyCaps & PHY_CAP_AUTONEG)) {
                        ethswctl->cfgAnOffSpeedMbps = 100;
                        ethswctl->cfgAnOffFullDuplex = 0;
                    }
                    else
                        ethswctl->advPhyCaps |= PHY_CAP_100_HALF;
                } else if (strcasecmp(tok, "1000FD") == 0 || strcasecmp(tok, "1GFD") == 0)
                    ethswctl->advPhyCaps |= PHY_CAP_1000_FULL;
                else if (strcasecmp(tok, "1000HD") == 0 || strcasecmp(tok, "1GHD") == 0)
                    ethswctl->advPhyCaps |= PHY_CAP_1000_HALF;
                else if (strcasecmp(tok, "2500FD") == 0 || strcasecmp(tok, "2.5GFD") == 0)
                    ethswctl->advPhyCaps |= PHY_CAP_2500;
                else if (strcasecmp(tok, "5000FD") == 0 || strcasecmp(tok, "5GFD") == 0)
                    ethswctl->advPhyCaps |= PHY_CAP_5000;
                else if (strcasecmp(tok, "10000FD") == 0 || strcasecmp(tok, "10GFD") == 0)
                    ethswctl->advPhyCaps |= PHY_CAP_10000;
                else if (strcasecmp(tok, "25000FD") == 0 || strcasecmp(tok, "25GFD") == 0)
                    ethswctl->advPhyCaps |= PHY_CAP_25000;
                else if (strcasecmp(tok, "50000FD") == 0 || strcasecmp(tok, "50GFD") == 0)
                    ethswctl->advPhyCaps |= PHY_CAP_50000;
                else if (strcasecmp(tok, "100000FD") == 0 || strcasecmp(tok, "100GFD") == 0)
                    ethswctl->advPhyCaps |= PHY_CAP_100000;
                else if (!strcasecmp(*argv, "100Base-FX"))
                    ethswctl->config_speed_mode = INTER_PHY_TYPE_100BASE_FX;
                else if (!strcasecmp(*argv, "1000Base-X"))
                    ethswctl->config_speed_mode = INTER_PHY_TYPE_1000BASE_X;
                else if (!strcasecmp(*argv, "1GBase-X"))
                    ethswctl->config_speed_mode = INTER_PHY_TYPE_1GBASE_X;
                else if (!strcasecmp(*argv, "1GBase-R"))
                    ethswctl->config_speed_mode = INTER_PHY_TYPE_1GBASE_R;
                else if (!strcasecmp(*argv, "2.5GBase-X"))
                    ethswctl->config_speed_mode = INTER_PHY_TYPE_2P5GBASE_X;
                else if (!strcasecmp(*argv, "2.5GBase-R"))
                    ethswctl->config_speed_mode = INTER_PHY_TYPE_2P5GBASE_R;
                else if (!strcasecmp(*argv, "2500Base-X"))
                    ethswctl->config_speed_mode = INTER_PHY_TYPE_2500BASE_X;
                else if (!strcasecmp(*argv, "2.5GIdle"))
                    ethswctl->config_speed_mode = INTER_PHY_TYPE_2P5GIDLE;
                else if (!strcasecmp(*argv, "5GBase-R"))
                    ethswctl->config_speed_mode = INTER_PHY_TYPE_5GBASE_R;
                else if (!strcasecmp(*argv, "5GBase-X"))
                    ethswctl->config_speed_mode = INTER_PHY_TYPE_5GBASE_X;
                else if (!strcasecmp(*argv, "5000Base-X"))
                    ethswctl->config_speed_mode = INTER_PHY_TYPE_5000BASE_X;
                else if (!strcasecmp(*argv, "5GIdle"))
                    ethswctl->config_speed_mode = INTER_PHY_TYPE_5GIDLE;
                else if (!strcasecmp(*argv, "10GBase-R"))
                    ethswctl->config_speed_mode = INTER_PHY_TYPE_10GBASE_R;
                else if (!strcasecmp(*argv, "SGMII"))
                    ethswctl->config_speed_mode = INTER_PHY_TYPE_SGMII;
                else if (!strcasecmp(*argv, "SXGMII"))
                    ethswctl->config_speed_mode = INTER_PHY_TYPE_SXGMII;
                else if (!strcasecmp(*argv, "USXGMII"))
                    ethswctl->config_speed_mode = INTER_PHY_TYPE_USXGMII;
                else if (!strcasecmp(*argv, "USXGMII_M"))
                    ethswctl->config_speed_mode = INTER_PHY_TYPE_USXGMII_MP;
                else if (!strcasecmp(*argv, "SXGMII"))
                    ethswctl->config_speed_mode = INTER_PHY_TYPE_SXGMII;
                else if (!strcasecmp(*argv, "MultiSpeedAN"))
                    ethswctl->config_speed_mode = INTER_PHY_TYPE_MULTI_SPEED_AN;
                else {
                    fprintf(stderr, "Wrong Token: %s\n", *argv);
                    goto error_help;
                }
            }
        }

        if (ethswctl->cfgAnOffSpeedMbps == 0 && ethswctl->config_speed_mode == INTER_PHY_TYPE_AUTO && 
            ethswctl->config_an_enable == PHY_CFG_AN_OFF) {
            fprintf(stderr, "Error: AN off needs to specify a valid speed\n");
            goto error_help;
        }
        set = 1;
    }

    if ((ethswctl->advPhyCaps & PHY_CAP_PURE_SPEED_CAPS) != (ethswctl2->advPhyCaps & PHY_CAP_PURE_SPEED_CAPS) && 
        (ethswctl->config_speed_mode != INTER_PHY_TYPE_AUTO && ethswctl->config_speed_mode != ethswctl2->config_speed_mode)) {
        fprintf(stderr, "ERROR: Mix of XFI Mode and Speed Not Allowed.\n");
        goto error_help;
    }

    if ((phy_id = et_get_phyid(skfd, ifr, sub_port)) < 0)
        goto error_help;

    if (set) {
        ethswctl->op = ETHSWPHYMODE;
        ethswctl->type = TYPE_SET;
        ethswctl->addressing_flag = ETHSW_ADDRESSING_DEV;
        if (sub_port != -1) {
            ethswctl->sub_unit = -1; /* Set sub_unit to -1 so that main unit of dev will be used */
            ethswctl->sub_port = sub_port;
            ethswctl->addressing_flag |= ETHSW_ADDRESSING_SUBPORT;
        }

        ifr->ifr_data = ethswctl;
        if((err = ioctl(skfd, SIOCETHSWCTLOPS, ifr))) {
            ifr->ifr_data = ethctl;
            switch (ethswctl->ret_val) {
                case RET_ERR_NOT_SUPPORTED:
                    fprintf(stderr, "Configuration Parameter Not Supported.\n");
                    break;
                default:
                    fprintf(stderr, "ioctl command return error %d!\n", err);
            }
            return -1;
        }
        ifr->ifr_data = ethctl;

    }
    show_speed_setting(skfd, ifr, sub_port);
    return 0;

error_help:
    ifr->ifr_data = ethctl;
    command_help(cmd);
    return -1;
}

static int et_cmd_phy_reset_op(int skfd, struct ifreq *ifr, cmd_t *cmd, char** argv)
{
    int phy_id = 0, sub_port = -1;
    struct ethctl_data *ethctl = ifr->ifr_data;
    char *endp;
    int err;

    if (argv[3] && !strcmp(argv[3], "port")) {
        if (argv[4] == NULL) return -1;
        sub_port = ethctl_strtoul(argv[4], &endp, 0);
        if (errno || *endp)
        {
            command_help(cmd);
            return -1;
        }
    }

    sub_port |= ETHCTL_SUBPORT_CASCADE_ENDPHY;
    if ((phy_id = et_get_phyid(skfd, ifr, sub_port)) == -1) {
        command_help(cmd);
        return -1;
    }
    sub_port = ETHCTL_SUBPORT_GET_SUBPORT(sub_port);

    ethswctl->op = ETHSWPHYRESET;
    ethswctl->addressing_flag = ETHSW_ADDRESSING_DEV;
    ifr->ifr_data = ethswctl;

    err = ioctl(skfd, SIOCETHSWCTLOPS, ifr);
    ifr->ifr_data = ethctl;

    show_speed_setting(skfd, ifr, sub_port);
    return err;
}

static int et_cmd_phy_crossbar_op(int skfd, struct ifreq *ifr, cmd_t *cmd, char** argv)
{
    int err, sub_port = -1;
    int sub_port_map;
    struct ethctl_data *ethctl = ifr->ifr_data;
    char *endp;

    if (argv[3] && !strcmp(argv[3], "port")) {
        if (argv[4] == NULL) return -1;
        sub_port = ethctl_strtoul(argv[4], &endp, 0);
        if (errno || *endp)
        {
            command_help(cmd);
            return -1;
        }
    }

    if (strcmp(ifr->ifr_name, "bcmsw")==0) {    // list all interface phy mapping
LIST_PHY_MAPPING:
        ethctl->op = ETHMOVESUBPORT;
        memset(ethctl->ifname, 0, IFNAMSIZ); // initally no ifname
        while (ioctl(skfd, SIOCETHCTLOPS, ifr) == 0) {
            sub_port_map = ethctl->ret_val;

            if (sub_port_map == 0) {
                printf("%s: on crossbar without phy endpoint\n", ethctl->ifname);
            } else {
                int i;
                printf("%s: on crossbar with phy endpoint: ", ethctl->ifname);
                for (i = 0; i < 32; i ++)
                    if (sub_port_map & (1UL << i))
                        printf("%d ", i);
                printf("\n");
            }
        }
        return 0;
    }

    sub_port_map = 0;
    ifr->ifr_data = (char*)&sub_port_map;
    if (ioctl(skfd, SIOCGQUERYNUMPORTS, ifr) != 0) {
        ifr->ifr_data = ethctl;
        printf("%s: not connected to crossbar!\n", ifr->ifr_name);
        strcpy(ifr->ifr_name, "bcmsw");
        goto LIST_PHY_MAPPING;
    }
    ifr->ifr_data = ethctl;

    if (sub_port == -1) { // get operation
        if (sub_port_map == 0) {
            printf("%s: on crossbar without phy endpoint\n", ifr->ifr_name);
        } else {
            int i;
            printf("%s: on crossbar with phy endpoint: ", ifr->ifr_name);
            for (i = 0; i < 32; i ++)
                if (sub_port_map & (1UL << i))
                    printf("%d ", i);
            printf("\n");
        }
        return 0;
    }

    // move operation
    if (sub_port_map & (1UL << sub_port)) {
        printf("%s: already connected to phy endpoint %d\n", ifr->ifr_name, sub_port);
        return 0;
    }

    ethctl->op = ETHMOVESUBPORT;
    ethctl->sub_port = sub_port;
    err = ioctl(skfd, SIOCETHCTLOPS, ifr);

    if (err) {
        fprintf(stderr, "command return error!\n");
        return err;
    } else {
        switch (ethctl->ret_val) {
            case ETHCTL_RET_OK:                 printf("PHY endpoint %d moved from %s to %s\n", sub_port, ethctl->ifname, ifr->ifr_name); break;
            case ETHMOVESUBPORT_RET_INVALID_EP: fprintf(stderr, "PHY endpoint %d not valid or not defined in boardparam\n", sub_port); break;
            case ETHMOVESUBPORT_RET_SRCDEV_UP:  fprintf(stderr, "PHY endpoint %d source interface %s needs to be ifconfig down\n", sub_port, ethctl->ifname); break;
            case ETHMOVESUBPORT_RET_DSTDEV_UP:  fprintf(stderr, "PHY endpoint %d destination interface %s needs to be ifconfig down\n", sub_port, ifr->ifr_name); break;
            case ETHMOVESUBPORT_RET_MAC2MAC:    fprintf(stderr, "PHY endpoint %d is MAC to MAC connection (can't be moved)\n", sub_port); break;
            case ETHMOVESUBPORT_RET_NOT_MOVEABLE:fprintf(stderr, "PHY endpoint %d is not moveable\n", sub_port); break;
            default:                            fprintf(stderr, "Unknown error %d\n", ethctl->ret_val);
        }
    }

    return err;
}

static int et_cmd_mii_op(int skfd, struct ifreq *ifr, cmd_t *cmd, char** argv)
{
    int phy_id;
    int set = 0;
    int val = 0;
    int reg = -1;
    int sub_port = -1;
    char *endp;

    for(argv += 3; *argv; argv++) {
        if (!strcmp(*argv, "port")) {
            if (*(++argv) == NULL) goto error;
            sub_port = ethctl_strtoul(*argv, &endp, 0);
        }
        else {
            if(reg == -1) {
                reg = ethctl_strtoul(*argv, &endp, 0);
                if (*argv == endp || (reg < 0) || (reg > 31))
                    goto error;
            }
            else {
                val = ethctl_strtoul(*argv, &endp, 0);
                set = 1;
            }
        }
        if (errno || *endp)
            goto error;
    }

    if ((phy_id = et_get_phyid(skfd, ifr, sub_port)) == -1)
        goto error;

    if (set)
        mdio_write(skfd, ifr, phy_id, reg, val);
    val = mdio_read(skfd, ifr, phy_id, reg);
    printf("mii (phy addr 0x%x) register %d is 0x%04x\n", phy_id, reg, val);
    return 0;
error:
    command_help(cmd);
    return -1;
}

static char *read_cmd(char *cmd)
{
    FILE *fp;
    static char buf[256];
    size_t len;

    fp = popen(cmd, "r");
    if (fp == NULL)
        return "Unknown";
    len = fread(buf, 1, sizeof(buf)-1, fp);
    pclose(fp);

    if (len == 0)
        return "Unknown";

    buf[len-1] = 0; /* Remove end return */
    return buf;
}

static char *get_lan_ip(void)
{
    static const char *br_candidates[] = { "br0", "br-lan", "brlan0" };
    FILE *fp;
    char *p;
    static char buf[256];
    char *saveptr = NULL;
    size_t len;
    char *brname = NULL;
    char cmd[64];
    char path[64];
    int i;

    for (i = 0; i < (int)(sizeof(br_candidates)/sizeof(br_candidates[0])); i++)
    {
        snprintf(path, sizeof(path), "/sys/devices/virtual/net/%s", br_candidates[i]);
        if (access(path, F_OK) == 0)
        {
            brname = (char *)br_candidates[i];
            break;
        }
    }
    if (!brname)
        goto exit_unknown;

    snprintf(cmd, sizeof(cmd), "ifconfig %s", brname);
    fp = popen(cmd, "r");
    if (fp == NULL)
        goto exit_unknown;

    len = fread(buf, 1, sizeof(buf)-1, fp);
    pclose(fp);

    if (len == 0)
        goto exit_unknown;
    else
        buf[sizeof(buf)-1] = 0;

    p = strstr(buf, "br");
    if (p != NULL)
    {
      p = strstr(buf, "inet addr:");
      if(p != NULL)
      {
          p = strtok_r(p, ":", &saveptr);
          p = strtok_r(0, " ", &saveptr);
      }
      else
          goto exit_unknown;
    }

    return p;

exit_unknown:
    return "Unknown";
}

static char *get_soc_name(void)
{
    FILE *fp;
    char *p, *sp;
    static char buf[256];
    static char out[256];
    char *saveptr = NULL;
    size_t len;
    size_t plen;

    /* Sleep 100m to let prior printfs finish, to avoid prink mess from the following proc */
    usleep(100000);     
    fp = popen("cat /proc/socinfo", "r");
    if (fp == NULL)
        return "Unknown";
    len = fread(buf, 1, sizeof(buf)-1, fp);
    pclose(fp);

    if (len == 0)
        return "Unknown";
    else
        buf[sizeof(buf)-1] = 0;

    if(!(sp = strstr(buf, "SoC Name")))
        return "Unknown";

    strtok_r(sp, ":\n", &saveptr);
    p = strtok_r(0, ":\n", &saveptr);
    if (p == NULL)
        return "Unknown";
    plen = strlen(p);
    if (plen >= sizeof(out))
        return "Unknown";
    /* Copy the SoC token into out only; do not strncpy(..., sizeof(buf)-1) into buf,
     * since that pads the entire buffer with NULs and destroys strtok_r state in buf. */
    memcpy(out, p, plen);
    out[plen] = '\0';
    p = strtok_r(0, ":\n", &saveptr);
    p = strtok_r(0, ":\n", &saveptr);
    if (p == NULL)
        return "Unknown";
    if (strlen(p) + 1 + plen >= sizeof(out))
        return "Unknown";
    strcat(out, "_");
    strcat(out, p);

    return out;
}

static char *safe_strtok(char *str, char *tok, char** save_ptr);

/* Find a YAML key at the start of a line (or start of buffer) and return
   pointer to the value portion after the key.  Avoids partial matches such
   as "extraversion:" when searching for "version:". */
static char *yaml_find_key(const char *buf, const char *key)
{
    size_t klen = strlen(key);
    const char *p = buf;

    while ((p = strstr(p, key)) != NULL)
    {
        if (p == buf || p[-1] == '\n')
            return (char *)(p + klen);
        p += klen;
    }
    return NULL;
}

/* Extract the scalar value that follows a YAML key.  Handles optional
   single-quote wrapping and trims trailing whitespace / newlines.
   Writes into caller-supplied dst; returns 0 on success, -1 if key missing. */
static int yaml_get_value(const char *buf, const char *key, char *dst, int dstsz)
{
    char *val;
    int i, len;

    val = yaml_find_key(buf, key);
    if (!val)
        return -1;

    while (*val == ' ' || *val == '\t')
        val++;
    if (*val == '\'')
        val++;

    for (i = 0; i < dstsz - 1 && val[i] && val[i] != '\n' && val[i] != '\r' && val[i] != '\''; i++)
        dst[i] = val[i];
    dst[i] = 0;

    len = strlen(dst);
    while (len > 0 && (dst[len-1] == ' ' || dst[len-1] == '\t'))
        dst[--len] = 0;

    return 0;
}

void print_patch_version(void)
{
    FILE *fp = 0;
    char *buf = 0;
    char *pbuf = 0;
    int plen;
    int fsz;
    char *p;
    char val[256];

    if (!(fp = fopen("/etc/patch.version", "r")))
        goto end;

    fseek(fp, 0, SEEK_END);
    if ((fsz = ftell(fp)) <= 0)
        goto end;
    rewind(fp);

    if(!(buf = malloc(fsz + 4)))
        goto end;

    if(!(pbuf = malloc(fsz * 2 + 256)))
        goto end;

    buf[0] = pbuf[0] = 0;
    if (fread(buf, 1, fsz, fp) != (size_t)fsz)
        goto end;
    buf[fsz] = 0;

    sprintf(pbuf, "      patch.version : ");

    if (yaml_get_value(buf, "version:", val, sizeof(val)))
        goto end;
    strcat(pbuf, val);    /* If Coverity complains, put exception, since we allocate buffer of file size */

    if (!yaml_get_value(buf, "release:", val, sizeof(val)))
    {
        strcat(pbuf, ".");
        strcat(pbuf, val);
    }

    if (!yaml_get_value(buf, "extraversion:", val, sizeof(val)))
    {
        strcat(pbuf, ".");
        strcat(pbuf, val);
    }

    p = strstr(buf, "patches:");
    if (!p)
        goto print;

    for (plen = 0; (p = strstr(p, "chg:")); )
    {
        p += 4; /* advance past "chg:" */
        while (*p == ' ')
            p++;

        /* collect all CL tokens until end-of-line or closing brace */
        {
            char *line_end = p;
            char *line_start = p;
            char line_buf[512];
            char *token;
            
            /* find end of line or closing brace */
            while (*line_end && *line_end != '}' && *line_end != '#' && *line_end != '\n' && *line_end != '\r')
                line_end++;
            
            /* copy the line to a buffer for strtok_r() processing */
            int line_len = line_end - line_start;
            if (line_len >= (int)sizeof(line_buf))
                line_len = sizeof(line_buf) - 1;
            /* Use memcpy since we're copying a known length and null-terminating explicitly */
            memcpy(line_buf, line_start, line_len);
            line_buf[line_len] = '\0';
            
            /* use strtok_r() to parse tokens separated by space, comma, or tab */
            char *saveptr;
            token = strtok_r(line_buf, " ,\t", &saveptr);
            while (token != NULL)
            {
                if (strlen(token) > 0 && !strcasestr(token, "xx"))
                {
                    size_t current_len = strlen(pbuf);
                    size_t buf_size = fsz * 2 + 256;
                    size_t remaining = buf_size - current_len;
                    
                    if (plen == 0 || plen > 120)
                    {
                        if (remaining > 22) {  /* 22 = length of "\n                      " */
                            snprintf(pbuf + current_len, remaining, "\n                      ");
                            current_len = strlen(pbuf);
                            remaining = buf_size - current_len;
                        }
                        plen = 0;
                    }
                    if (plen && remaining > 2) {
                        snprintf(pbuf + current_len, remaining, "; ");
                        current_len = strlen(pbuf);
                        remaining = buf_size - current_len;
                    }
                    if (remaining > strlen(token)) {
                        snprintf(pbuf + current_len, remaining, "%s", token);
                    }
                    plen += strlen(token) + 2;
                }
                token = strtok_r(NULL, " ,\t", &saveptr);
            }
            
            /* advance p to end of processed line */
            p = line_end;
        }
    }

print:
    printf("%s\n", pbuf);
end:
    if (buf)
        free(buf);
    if (pbuf)
        free(pbuf);
    if (fp)
        fclose(fp);
    return;
}

static int et_cmd_phy_map(int skfd, struct ifreq *ifr, cmd_t *cmd __attribute__((unused)), char** argv __attribute__((unused)))
{
    int err;
    struct ethctl_data *ethctl = ifr->ifr_data;
    char curdir[256], *c;
    int i;

    ethctl->op = ETHPHYMAP;
    ethctl->ret_val = 0;

    ethctl->buf_size = 256;
    ethctl->buf = malloc(ethctl->buf_size);
    memset(ethctl->buf, 0, ethctl->buf_size);
    err = ioctl(skfd, SIOCETHCTLOPS, ifr);
    if (ethctl->ret_val || err)
        goto err;

    if (ethctl->buf_size < ethctl->val) {
        ethctl->buf_size = ethctl->val;
        ethctl->buf = realloc(ethctl->buf, ethctl->buf_size);
        err = ioctl(skfd, SIOCETHCTLOPS, ifr);
        if (ethctl->ret_val || err)
            goto err;
    }

    strncpy(curdir, CURDIR, sizeof(curdir));
    curdir[sizeof(curdir)-1] = 0;
    for (i=0; i<5; i++) {c=strrchr(curdir, '/'); if(c != NULL) *c = 0;};

    printf("           SoC Name : %s\n", get_soc_name());
    print_patch_version();
    printf("   Last Change List : %s\n", read_cmd("cat /etc/JENKINS_* 2>/dev/null"));
    printf("      Image Version : %s\n", read_cmd("cat /etc/image_version 2>/dev/null"));
    printf("      Built PROFILE : %s\n", BUILD_PROFILE);
    printf("         Build Host : %s\n", HOSTNAME);
    printf("          Build Dir : %s\n", curdir);
    printf("  Global Build Time : %s\n", read_cmd("cat /etc/build_time"));
    printf("  Kernel Build Time : %s\n", read_cmd("uname -srv"));
    printf("           Built by : %s\n", USER);
    printf("           Revision : %s\n", BUILD_TAG);
    printf("             LAN IP : %s\n", get_lan_ip());
    printf("%s", ethctl->buf);
    goto end;

err:
    fprintf(stderr, "command return error!\n");
end:
    free(ethctl->buf);
    return err|ethctl->ret_val;
}

#define STRTOUL_CHECK(v, s, ep) { \
    (v) = ethctl_strtoul((s), &(ep), 0); \
    if (errno || *(ep)) \
        goto print_error_and_return; \
}

#define VALUE_CHECK(s, v, lo, hi) { \
    if (v < lo || v > hi) { \
        fprintf(stderr, "Invalid " s " value %d; range: %d to %d\n", v, lo, hi); \
        goto print_error_and_return; \
    } \
}

static void et_cmd_parse_error(struct ethctl_data *ethctl, int *err)
{
    if (ethctl->ret_val || *err) {
        if (*err == 0) {
            switch (ethctl->ret_val) {
                case ETHCTL_ERROR_POWER_SAVING_DOWN:
                    fprintf(stderr, "Error: Device at address %d is in power down from power saving.\n", ethctl->phy_addr);
                    break;
                case ETHCTL_ERROR_POWER_ADMIN_DOWN:
                    fprintf(stderr, "Error: Device at address %d is in power down from administration.\n", ethctl->phy_addr);
                    break;
                case ETHCTL_ERROR_FUNCTION_NOT_SUPPORTED:
                    fprintf(stderr, "Device at address %d does not support the function.\n", ethctl->phy_addr);
                    break;
                default:
                    fprintf(stderr, "Command return error by device at address %d!\n", ethctl->phy_addr);
                    break;
            }
            *err = ethctl->ret_val;
        }
        else
            fprintf(stderr, "Command return error by device at address %d!\n", ethctl->phy_addr);
    }
}

static void phy_command_help(const cmd_t *cmd, char *token);
static int et_cmd_phy_op(int skfd, struct ifreq *ifr, cmd_t *cmd, char** argv)
{
    int err = 0, error = 0, phy_id = 0, phy_flag = 0, four_byte;
    unsigned int set = 0, get = 1, val = 0, reg = 0, r, i, dump = 0;
    struct ethctl_data *ethctl = ifr->ifr_data;
    char *tok = 0;
    char *endp;
    char *s;
    char *saveptr = NULL;
    int argc = 0;

    argv = argv+2;;
    tok = *argv;

    if(!*argv)
        goto print_error_and_return;

    if (strcmp(*argv, "ext") == 0) {
        phy_flag = ETHCTL_FLAG_ACCESS_EXT_PHY;
    } else if (strcmp(*argv, "int") == 0) {
        phy_flag = ETHCTL_FLAG_ACCESS_INT_PHY;
    } else if (strcmp(*argv, "extsw") == 0) { // phy connected to external switch
        phy_flag = ETHCTL_FLAG_ACCESS_EXTSW_PHY;
    } else if (strcmp(*argv, "i2c") == 0) { // phy connected through I2C bus
        phy_flag = ETHCTL_FLAG_ACCESS_I2C_PHY;
    } else if (strcmp(*argv, "eeprom") == 0) { // phy connected through I2C bus
        phy_flag = ETHCTL_FLAG_ACCESS_I2C_PHY_EEPROM;
    } else if (strcmp(*argv, "10gserdes") == 0) {
        phy_flag = ETHCTL_FLAG_ACCESS_10GSERDES;
    } else if (strcmp(*argv, "10gpcs") == 0) {
        phy_flag = ETHCTL_FLAG_ACCESS_10GPCS;
    } else if (strcmp(*argv, "serdespower") == 0) { // Serdes power saving mode
        phy_flag = ETHCTL_FLAG_ACCESS_SERDES_POWER_MODE;
    } else if (strcmp(*argv, "silent-start") == 0) { // Serdes power saving mode
        phy_flag = ETHCTL_FLAG_ACCESS_SILENT_START;
    } else if (strcmp(*argv, "polling-timer") == 0) { // Serdes power saving mode
        phy_flag = ETHCTL_FLAG_ACCESS_SERDES_TIMER;
    } else if (strcmp(*argv, "ext32") == 0) { // Extended 32bit register access.
        phy_flag = ETHCTL_FLAG_ACCESS_32BIT|ETHCTL_FLAG_ACCESS_EXT_PHY;
    } else if (strcmp(*argv, "tx-power") == 0) {
        phy_flag = ETHCTL_FLAG_ACCESS_TX_POWER;
    } else {
        goto print_error_and_return;
    }

    /* parse phy address */
    if(!*(++argv))
        goto print_error_and_return;
    STRTOUL_CHECK(phy_id, *argv, endp);
    VALUE_CHECK("PHY Address", phy_id, 0, 32);
    argv++;

    if (phy_flag == ETHCTL_FLAG_ACCESS_EXT_PHY ||
            phy_flag == ETHCTL_FLAG_ACCESS_INT_PHY ||
            phy_flag == ETHCTL_FLAG_ACCESS_I2C_PHY ||
            phy_flag == ETHCTL_FLAG_ACCESS_10GSERDES ||
            phy_flag == ETHCTL_FLAG_ACCESS_10GPCS) {
        /* parse register */
        if (*argv) {
            STRTOUL_CHECK(reg, *argv, endp);
            argv++;
            argc++;
        }

        /* parse value */
        if (*argv) {
            STRTOUL_CHECK(val, *argv, endp);
            set = 1;
            argv++;
            argc++;
        }
    }
    else if(phy_flag == ETHCTL_FLAG_ACCESS_SERDES_POWER_MODE) {
        if (*argv) {
            STRTOUL_CHECK(val, *argv, endp);
            /* coverity[unsigned_compare] */
            VALUE_CHECK("Power Mode", val, SERDES_NO_POWER_SAVING, SERDES_POWER_MODE_MAX-1);
            set = 1;
            argv++;
        }
    }
    else if (phy_flag == ETHCTL_FLAG_ACCESS_SILENT_START) {
        if (*argv) {
            if (!strcasecmp("enable", *argv))
                val = 1;
            else if (!strcasecmp(*argv, "disable"))
                val = 0;
            else
                goto print_error_and_return;
            set = 1;
            argv++;
        }
    } else if (phy_flag == ETHCTL_FLAG_ACCESS_SERDES_TIMER) {
        ethctl->short_tmr_ms = -1;
        ethctl->short_tmr_weight = -1;
        ethctl->long_tmr_ms = -1;
        ethctl->long_tmr_weight = -1;
        for (;*argv; argv++) {
            if (!strcmp("short-timer", *argv)) {
                argv++;
                if(!(s = strtok_r(*argv, ":", &saveptr)))
                    goto print_error_and_return;
                STRTOUL_CHECK(ethctl->short_tmr_ms, s, endp);
                if(!(s = strtok_r(0, ":", &saveptr)))
                    goto print_error_and_return;
                STRTOUL_CHECK(ethctl->short_tmr_weight, s, endp);
            }
            else if (!strcmp("long-timer", *argv)) {
                argv++;
                if(!(s = strtok_r(*argv, ":", &saveptr)))
                    goto print_error_and_return;
                STRTOUL_CHECK(ethctl->long_tmr_ms, s, endp);
                if(!(s = strtok_r(0, ":", &saveptr)))
                    goto print_error_and_return;
                STRTOUL_CHECK(ethctl->long_tmr_weight, s, endp);
            }
            else if (!strcmp("reset", *argv))
                val = 1;
            else
                goto print_error_and_return;
            set = 1;
        }
    } else if (phy_flag == ETHCTL_FLAG_ACCESS_TX_POWER) {
        if (*argv) {
            if (!strcasecmp("enable", *argv))
                val = 1;
            else if (!strcasecmp(*argv, "disable"))
                val = 0;
            else
                goto print_error_and_return;

            if(!(*++argv))
                goto print_error_and_return;

            STRTOUL_CHECK(ethctl->val2, *argv, endp);
#if !defined(BCM_PON)
            VALUE_CHECK("Power Level", ethctl->val2, 0, 7);
#endif
            set = 1;
            argv++;
        }                
    } else if (phy_flag == ETHCTL_FLAG_ACCESS_I2C_PHY_EEPROM) {
        char string[24];
        unsigned int start, end, str_cnt = 0;
        ethctl->phy_addr = phy_id;
        ethctl->flags = phy_flag;

        if (*argv == 0)
            goto print_error_and_return;
        STRTOUL_CHECK(ethctl->val, *argv, endp); argv++; argc++; /* parse eeprom address */

        if (*argv == 0)
            goto print_error_and_return;
        STRTOUL_CHECK(ethctl->phy_reg, *argv, endp); argv++; argc++; /* parse register */

        if (*argv == 0)
            goto print_error_and_return;
        STRTOUL_CHECK(ethctl->buf_size, *argv, endp); argv++; argc++; /* parse buffer size */

        if (!(ethctl->buf = malloc(ethctl->buf_size)))
            goto print_error_and_return;
        memset(ethctl->buf, 0, ethctl->buf_size);
        ethctl->op = ETHGETMIIREG;
        err = ioctl(skfd, SIOCETHCTLOPS, ifr);
        if (ethctl->ret_val || err) {
            fprintf(stderr, "command return error!\n");
            goto eeprom_error;
        }

        start = ethctl->phy_reg & (~0xf);
        end = (ethctl->phy_reg + ethctl->buf_size + 15) & (~0xf);
        printf("I2C SFP EEPROM Dump: Bus: %d; Address: 0x%02x; Register: 0x%04x; Length: %d\n", 
            ethctl->phy_addr, ethctl->val, ethctl->phy_reg, ethctl->buf_size);
        for (i=start; i<end; i++) {
            if ((i & 0xf) == 0) {
                string[0] = 0;
                str_cnt = 0;
                printf("%04x: ", i);
            }

            if (i < ethctl->phy_reg || i >= ethctl->phy_reg + ethctl->buf_size) {
                printf("   ");
                str_cnt += snprintf(string + str_cnt, sizeof(string) - str_cnt, "%s", " ");
            }
            else {
                printf("%02x ", ethctl->buf[i]);
                if (isprint(ethctl->buf[i]))
                {
                    str_cnt += snprintf(string + str_cnt, sizeof(string) - str_cnt, "%c", ethctl->buf[i]);
                }
                else
                {
                    str_cnt += snprintf(string + str_cnt, sizeof(string) - str_cnt,  "%s", ".");
                }

                if (((i+1) & 0xf) == 0x8) {
                    printf(" ");
                    str_cnt += snprintf(string + str_cnt, sizeof(string) - str_cnt, " ");
                }
            }

            if ((i+1) % 16 == 0)
                printf("  %s\n", string);
        }
eeprom_error:
        free(ethctl->buf);
        return err;
    }
    else
        goto print_error_and_return;


    for(;*argv; argv++) {
        /* parse no read back flag */
        if (strcmp(*argv, "no_read_back") == 0) {
            get = 0;
        } else if (strcmp(*argv, "-d") == 0) {
            dump = 1;
            get = 0;
            set = 0;
        } else
            goto print_error_and_return;
    }

    ethctl->phy_addr = phy_id;
    ethctl->phy_reg = reg;
    ethctl->flags = phy_flag;

    if (set) {
        ethctl->op = ETHSETMIIREG;
        ethctl->val = val;
        err = ioctl(skfd, SIOCETHCTLOPS, ifr);
        if (ethctl->ret_val || err) {
            et_cmd_parse_error(ethctl, &err);
            return err;
        }
        else
            printf("Command Set Successfully\n");
    }

    four_byte = ((reg > 0x200000) || (phy_flag & ETHCTL_FLAG_ACCESS_32BIT)) && !(phy_flag & (ETHCTL_FLAG_ACCESS_10GSERDES|ETHCTL_FLAG_ACCESS_10GPCS));
    if (get || dump) {
        for(r = reg, i=0; (dump && r < val) || (get && r == reg); r+=four_byte?4:1, i++)
        {
            ethctl->op = ETHGETMIIREG;
            ethctl->phy_reg = r;
            err = ioctl(skfd, SIOCETHCTLOPS, ifr);
            if (ethctl->ret_val || err) {
                et_cmd_parse_error(ethctl, &err);
                error |= err;
                break;
            }

            if(phy_flag == ETHCTL_FLAG_ACCESS_SERDES_POWER_MODE) {
                static char *mode[] = {
                    [SERDES_NO_POWER_SAVING] = "No Power Saving",
                    [SERDES_BASIC_POWER_SAVING] = "Basic Power Saving",
                    [SERDES_ADVANCED_POWER_SAVING] = "Advanced Power Saving",
                    [SERDES_FORCE_OFF] = "Device Power Forced Off",
                };
                printf("Serdes Power Saving Mode: %d-\"%s\"\n\n",
                        ethctl->val, mode[ethctl->val]);
                break;
            }

            if(phy_flag == ETHCTL_FLAG_ACCESS_SERDES_TIMER) {
                printf("Serdes at %d SFP Polling Time: short-timer: %d:%d, long_timer: %d:%d\n",
                    ethctl->phy_addr, ethctl->short_tmr_ms, ethctl->short_tmr_weight,
                    ethctl->long_tmr_ms, ethctl->long_tmr_weight);
                break;
            }

            if(phy_flag == ETHCTL_FLAG_ACCESS_SILENT_START) {
                int laser_bits = ethctl->val & ETHCTL_SILENT_START_LASER_MASK;
                ethctl->val &= ~ETHCTL_SILENT_START_LASER_MASK;
                printf("  Silent Start of Serdes at address %d: %s\n", ethctl->phy_addr, ethctl->val? "Enable": "Disable");
                if (laser_bits & ETHCTL_SILENT_START_LASER_BIT_VALID)
                    printf("    Laser Status: %s\n\n", laser_bits & ETHCTL_SILENT_START_LASER_ON? "On": "Off");

                break;
            }

            if(phy_flag == ETHCTL_FLAG_ACCESS_TX_POWER) {
                printf("Tx Power Adjustment at %d: %s; ", ethctl->phy_addr, ethctl->val? "Enabled": "Disabled");
                if (ethctl->val)
                    printf(" Power Level: 0x%x\n\n", ethctl->val2);
                break;
            }

            if (get) {
                if (reg < 0xffff) {
                    printf("mii register 0x%04x is ", reg);
                }
                else {
                    printf("mii register 0x%08x is ", reg);
                }

                if (four_byte)
                    printf("0x%08x\n", ethctl->val);
                else
                    printf("0x%04x\n", ethctl->val);
            }
            else {  // dump
                if ((i % 8) == 0) {
                    printf("\n");
                    printf("  %04x: ", r);
                }
                else if ((i%4) == 0) {
                    printf("  ");
                }
                if (four_byte)
                {
                    if (!err)
                        printf(" %08x", ethctl->val);
                    else
                        printf(" %8s", "###N/A##");
                }
                else {
                    if (!err)
                        printf("  %04x", ethctl->val);
                    else
                        printf("  %4s", "#N/A");
                }
            }
        }
        printf("\n");
    }

    return (err | error);

print_error_and_return:
    fprintf(stderr, "Invalid syntax\n");
    phy_command_help(cmd, tok);
    return -1;
}

static int et_cmd_phy_admin_op(int skfd, struct ifreq *ifr, cmd_t *cmd, char** argv)
{
    int ret = 0;
    const char *intf = argv[1];
    const char *sub_port = NULL;
    struct ethctl_data *ethctl = ifr->ifr_data;
    char *endp;

    ethctl->op = ETHGETPHYADMIN;
    ethctl->sub_port = -1;
    ethctl->phy_addr = 0;

    for (argv += 3; *argv; argv++) {
        if (!strcmp(*argv, "enable")) {
            ethctl->op = ETHSETPHYADMINENB;
            continue;
        }

        if (!strcmp(*argv, "disable")) {
            ethctl->op = ETHSETPHYADMINDIS;
            continue;
        }

        if (!strcmp(*argv, "port")) {
            sub_port = argv[1];
            if (!sub_port) {
                ret = -1;
                break;
            }
            ethctl->sub_port = (int) ethctl_strtoul(sub_port, &endp, 0);
            if (errno || *endp)
                ret = -1;
            break;
        }
    }

    if (ret) {
        command_help(cmd);
        return 1;
    }

    if (ethctl->sub_port != -1)
       ethctl->phy_addr = et_get_phyid(skfd, ifr, ethctl->sub_port);

    if (ethctl->phy_addr == (unsigned int)-1)
       return -1;

    ret = ioctl(skfd, SIOCETHCTLOPS, ifr);
    if (ret) {
        fprintf(stderr, "command error, op=%d ret=%d\n", ethctl->op, ret);
        return ret;
    }

    if (ethctl->op == ETHGETPHYADMIN) {
        printf("    Interface %s%s%s phy administrative status is %s.\n",
                intf, sub_port ? " port " : "", sub_port ? : "",
                ethctl->ret_val ? "enabled" : "disabled");
    }
    else
        printf("  Set successfully.\n");

    return 0;
}

static int et_cmd_phy_power_op(int skfd, struct ifreq *ifr, cmd_t *cmd, char** argv)
{
    int ret = 0;
    const char *intf = argv[1];
    const char *sub_port = NULL;
    struct ethctl_data *ethctl = ifr->ifr_data;
    char *endp;

    ethctl->op = ETHGETPHYPWR;
    ethctl->sub_port = -1;
    ethctl->phy_addr = 0;

    for (argv += 3; *argv; argv++) {
        if (!strcmp(*argv, "up")) {
            ethctl->op = ETHSETPHYPWRON;
            continue;
        }

        if (!strcmp(*argv, "down")) {
            ethctl->op = ETHSETPHYPWROFF;
            continue;
        }

        if (!strcmp(*argv, "port")) {
            sub_port = argv[1];
            if (!sub_port) {
                ret = -1;
                break;
            }
            ethctl->sub_port = (int) ethctl_strtoul(sub_port, &endp, 0);
            if (errno || *endp)
                ret = -1;
            break;
        }
    }

    if (ret) {
        command_help(cmd);
        return 1;
    }

    if (ethctl->sub_port != -1)
       ethctl->phy_addr = et_get_phyid(skfd, ifr, ethctl->sub_port);

    if (ethctl->phy_addr == (unsigned int)-1)
       return -1;

    if (ethctl->op != ETHGETPHYPWR) {
        int op = ethctl->op;
        ethctl->op = ETHGETPHYADMIN;
        ret = ioctl(skfd, SIOCETHCTLOPS, ifr);
        ethctl->op = op;
        if (!ethctl->ret_val) {
            fprintf(stderr, " The PHY is in administrative disabled, power setting is not valid.\n");
            return -1;
        }
    }
        
    ret = ioctl(skfd, SIOCETHCTLOPS, ifr);
    if (ret) {
        fprintf(stderr, "command error, op=%d ret=%d\n", ethctl->op, ret);
        return ret;
    }

    if (ethctl->op == ETHGETPHYPWR) {
        printf("    Interface %s%s%s phy power status is %s.\n",
                intf, sub_port ? " port " : "", sub_port ? : "",
                ethctl->ret_val ? "up" : "down");
    }
    else
        printf("  Set successfully.\n");

    return 0;
}

static int et_cmd_wol_enable_op(int skfd, struct ifreq *ifr, cmd_t *cmd __attribute__((unused)), char** argv)
{
    int ret = 0;
    const char *intf = argv[1];
    struct ethctl_data *ethctl = ifr->ifr_data;
    char *mac = ethctl->mac;
    char *psw = ethctl->psw;
    int rep = 0;
    int spd = 0;

    strncpy(ethctl->ifname, intf, sizeof(ethctl->ifname)-1);
    ethctl->ifname[sizeof(ethctl->ifname)-1] = '\0';

    for (argv += 3; *argv; argv++) {
        if (!strcmp(*argv, "mac")) {
            if (!argv[1] || (6 != sscanf(argv[1], "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx",
                    mac, mac+1, mac+2, mac+3, mac+4, mac+5))) {
                fprintf(stderr, "invalid mac <%s>\n", argv[1] ? :"");
                return -1;
            }
            ethctl->flags |= ETHCTL_FLAG_WAKE_MAC_SET;
            argv++;
            continue;
        }

        if (!strcmp(*argv, "psw")) {
            if (!argv[1] || (6 != sscanf(argv[1], "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx",
                psw, psw+1, psw+2, psw+3, psw+4, psw+5))) {
                fprintf(stderr, "invalid psw <%s>\n", argv[1] ? :"");
                return -1;
            }
            ethctl->flags |= ETHCTL_FLAG_WAKE_PSW_SET;
            argv++;
            continue;
        }

        if (!strcmp(*argv, "rep")) {
            if (!argv[1] || (1 != sscanf(argv[1], "%d", &rep))) {
                fprintf(stderr, "invalid rep <%s>\n", argv[1] ? :"");
                return -1;
            }
            ethctl->rep = rep;
            ethctl->flags |= ETHCTL_FLAG_WAKE_REP_SET;
            argv++;
            continue;
        }

        if (!strcmp(*argv, "spd")) {
            if (!argv[1] || (1 != sscanf(argv[1], "%d", &spd))) {
                fprintf(stderr, "invalid rep <%s>\n", argv[1] ? :"");
                return -1;
            }
            ethctl->spd = spd;
            ethctl->flags |= ETHCTL_FLAG_WAKE_SPD_SET;
            argv++;
            continue;
        }

	if (!strcmp(*argv, "sw")) {
            ethctl->flags |= ETHCTL_FLAG_WAKE_SW_SET;
            continue;
        }

        if (!strcmp(*argv, "int")) {
            ethctl->flags |= ETHCTL_FLAG_WAKE_INT_SET;
            continue;
        }

        if (!strcmp(*argv, "mpd")) {
            ethctl->flags |= ETHCTL_FLAG_WAKE_MPD_SET;
            continue;
        }

        if (!strcmp(*argv, "ard")) {
            ethctl->flags |= ETHCTL_FLAG_WAKE_ARD_SET;
            continue;
        }

        if (!strcmp(*argv, "lnk")) {
            ethctl->flags |= ETHCTL_FLAG_WAKE_LNK_SET;
            continue;
        }

	if (!strcmp(*argv, "rst")) {
            ethctl->flags |= ETHCTL_FLAG_WAKE_RST_SET;
            continue;
        }
    }

    ethctl->op = ETHPHYWAKEENABLE;
    ethctl->sub_port = -1;

    ret = ioctl(skfd, SIOCETHCTLOPS, ifr);
    if (ret) {
        fprintf(stderr, "command error, op=%d ret=%d\n", ethctl->op, ret);
        return ret;
    }

    printf("    Interface %s is waiting for a wake event\n", intf);

    return 0;
}

static int et_cmd_phy_eee_op(int skfd, struct ifreq *ifr, cmd_t *cmd, char** argv)
{
    int ret = 0;
    const char *intf = argv[1];
    const char *sub_port = NULL;
    struct ethctl_data *ethctl = ifr->ifr_data;
    char *endp;

    ethctl->op = ETHGETPHYEEE;
    ethctl->sub_port = -1;
    ethctl->phy_addr = 0;

    for (argv += 3; *argv; argv++) {
        if (!strcasecmp(*argv, "on")) {
            ethctl->op = ETHSETPHYEEEON;
            continue;
        }

        if (!strcasecmp(*argv, "off")) {
            ethctl->op = ETHSETPHYEEEOFF;
            continue;
        }

        if (!strcasecmp(*argv, "port")) {
            sub_port = argv[1];
            if (!sub_port) {
                ret = -1;
                break;
            }
            ethctl->sub_port = (int) ethctl_strtoul(sub_port, &endp, 0);
            if (errno || *endp)
                ret = -1;
            break;
        }

        if (!strcasecmp(*argv, "native"))
        {
            ethctl->val2 = 0 | ETHCTL_VAL_SET_FLAG;
            continue;
	    }

        if (!strcasecmp(*argv, "autogreeen"))
        {
            ethctl->val2 = 1 | ETHCTL_VAL_SET_FLAG;
            continue;
        }

        fprintf(stderr, "Unknown argument: %s\n", *argv);
        goto error;
    }

    if (ret)
        goto error;

    if (ethctl->sub_port != -1)
       ethctl->phy_addr = et_get_phyid(skfd, ifr, ethctl->sub_port);

    if (ethctl->phy_addr == (unsigned int)-1)
       return -1;

eee_get:
    ret = ioctl(skfd, SIOCETHCTLOPS, ifr);
    if (ret) {
        fprintf(stderr, "command error, op=%d ret=%d\n", ethctl->op, ret);
        if (ethctl->ret_val2 == -1)
            fprintf(stderr, "  The device does not support Autogreeen mode.\n");
        return ret;
    }

    if (ethctl->op == ETHGETPHYEEE && !(ethctl->val2 & ETHCTL_VAL_SET_FLAG)) {
        printf("    Interface %s%s%s local EEE configuration is %s at mode %s.\n",
                intf, sub_port ? " port " : "", sub_port ? : "",
                ethctl->ret_val ? "Enabled" : "Disabled",
                ethctl->ret_val2 ? "Autogreeen" : "Native");
    }
    else {
        printf("    Command set successfully.\n");
        ethctl->val2 &= ~ETHCTL_VAL_SET_FLAG;
        ethctl->op = ETHGETPHYEEE;
        goto eee_get;
    }

    return 0;
error:
    command_help(cmd);
    return ret;
}

static int et_cmd_phy_eee_resolution_op(int skfd, struct ifreq *ifr, cmd_t *cmd, char** argv)
{
    int ret = 0;
    const char *intf = argv[1];
    const char *sub_port = NULL;
    struct ethctl_data *ethctl = ifr->ifr_data;
    char *endp;

    ethctl->op = ETHGETPHYEEERESOLUTION;
    ethctl->sub_port = -1;
    ethctl->phy_addr = 0;

    for (argv += 3; *argv; argv++) {
        if (!strcmp(*argv, "port")) {
            sub_port = argv[1];
            if (!sub_port) {
                ret = -1;
                break;
            }
            ethctl->sub_port = (int) ethctl_strtoul(sub_port, &endp, 0);
            if (errno || *endp)
                ret = -1;
            break;
        }
    }

    if (ret) {
        command_help(cmd);
        return 1;
    }

    if (ethctl->sub_port != -1)
       ethctl->phy_addr = et_get_phyid(skfd, ifr, ethctl->sub_port);

    if (ethctl->phy_addr == (unsigned int)-1)
       return -1;

    ret = ioctl(skfd, SIOCETHCTLOPS, ifr);
    if (ret) {
        fprintf(stderr, "command error, op=%d ret=%d\n", ethctl->op, ret);
        return ret;
    }

    printf("    Interface %s%s%s phy EEE AN resolution status is %s at mode %s.\n",
                intf, sub_port ? " port " : "", sub_port ? : "",
                ethctl->ret_val ? "On" : "Off",
                ethctl->ret_val2 ? "Autogreeen" : "Native" );

    return 0;
}

static int et_cmd_phy_apd_op(int skfd, struct ifreq *ifr, cmd_t *cmd, char** argv)
{
    int ret = 0;
    const char *intf = argv[1];
    const char *sub_port = NULL;
    struct ethctl_data *ethctl = ifr->ifr_data;
    char *endp;

    ethctl->op = ETHGETPHYAPD;
    ethctl->sub_port = -1;
    ethctl->phy_addr = 0;

    for (argv += 3; *argv; argv++) {
        if (!strcmp(*argv, "on")) {
            ethctl->op = ETHSETPHYAPDON;
            continue;
        }

        if (!strcmp(*argv, "off")) {
            ethctl->op = ETHSETPHYAPDOFF;
            continue;
        }

        if (!strcmp(*argv, "port")) {
            sub_port = argv[1];
            if (!sub_port) {
                ret = -1;
                break;
            }
            ethctl->sub_port = (int) ethctl_strtoul(sub_port, &endp, 0);
            if (errno || *endp)
                ret = -1;
            break;
        }
    }

    if (ret) {
        command_help(cmd);
        return 1;
    }

    if (ethctl->sub_port != -1)
       ethctl->phy_addr = et_get_phyid(skfd, ifr, ethctl->sub_port);

    if (ethctl->phy_addr == (unsigned int)-1)
       return -1;

    ret = ioctl(skfd, SIOCETHCTLOPS, ifr);
    if (ret) {
        fprintf(stderr, "command error, op=%d ret=%d\n", ethctl->op, ret);
        return ret;
    }

    if (ethctl->op == ETHGETPHYAPD) {
        printf("    Interface %s%s%s local phy APD status is %s.\n",
                intf, sub_port ? " port " : "", sub_port ? : "",
                ethctl->ret_val ? "on" : "off");
    }

    return 0;
}


#define MAX_NUM_CHANNELS 4
/* Set/Get number of Tx IUDMA channels */
static int et_cmd_tx_iudma_op(int skfd, struct ifreq *ifr, cmd_t *cmd __attribute__((unused)),
                              char** argv)
{
    int err = -1;
    struct ethctl_data *ethctl = ifr->ifr_data;
    char *endp;

    if (argv[2]) {
        ethctl->num_channels = (int) ethctl_strtoul(argv[2], &endp, 0);
        if (errno || *endp || (ethctl->num_channels < 1) ||
            (ethctl->num_channels > MAX_NUM_CHANNELS)) {
            fprintf(stderr, "Invalid number of Tx IUDMA Channels \n");
        }
        ethctl->op = ETHSETNUMTXDMACHANNELS;
    } else {
        ethctl->op = ETHGETNUMTXDMACHANNELS;
    }

    err = ioctl(skfd, SIOCETHCTLOPS, ifr);

    if (err) {
        fprintf(stderr, "command return error!\n");
        return err;
    } else if (ethctl->op == ETHGETNUMTXDMACHANNELS) {
        printf("The number of Tx DMA channels: %d\n",
                ethctl->ret_val);
    }

    return err;
}

/* Set/Get number of Rx IUDMA channels */
static int et_cmd_rx_iudma_op(int skfd, struct ifreq *ifr, cmd_t *cmd __attribute__((unused)),
                              char** argv)
{
    int err = -1;
    struct ethctl_data *ethctl = ifr->ifr_data;
    char *endp;

    if (argv[2]) {
        ethctl->num_channels = (int) ethctl_strtoul(argv[2], &endp, 0);
        if (errno || *endp || (ethctl->num_channels < 1) ||
            (ethctl->num_channels > MAX_NUM_CHANNELS)) {
            fprintf(stderr, "Invalid number of Rx IUDMA Channels \n");
        }
        ethctl->op = ETHSETNUMRXDMACHANNELS;
    } else {
        ethctl->op = ETHGETNUMRXDMACHANNELS;
    }

    err = ioctl(skfd, SIOCETHCTLOPS, ifr);

    if (err) {
        fprintf(stderr, "command return error!\n");
        return err;
    } else if (ethctl->op == ETHGETNUMRXDMACHANNELS) {
        printf("The number of Rx DMA channels: %d\n",
                ethctl->ret_val);
    }

    return err;
}

/* Display software stats */
static int et_cmd_stats_op(int skfd, struct ifreq *ifr, cmd_t *cmd __attribute__((unused)),
                              char** argv __attribute__((unused)))
{
    int err = -1;
    struct ethctl_data *ethctl = ifr->ifr_data;

    ethctl->op = ETHGETSOFTWARESTATS;
    ethctl->ret_val = 0;

    ethctl->buf_size = 4096;
    ethctl->buf = malloc(ethctl->buf_size);
    ethctl->buf[0] = 0;

    err = ioctl(skfd, SIOCETHCTLOPS, ifr);

    if (err || ethctl->ret_val)
        fprintf(stderr, "command return error!\n");
    else
        printf("%s", ethctl->buf);

    free(ethctl->buf);
    return err|ethctl->ret_val;
}

/* Enable/Disable ethernet@wirespeed */
static int et_cmd_ethernet_at_wirespeed_op(int skfd, struct ifreq *ifr, cmd_t *cmd,
                              char** argv)
{
    int err = -1, sub_port = -1;
    struct ethctl_data *ethctl = ifr->ifr_data;
    char *endp;

    if (!argv[3]) {
        command_help(cmd);
        return 1;
    }

    if (argv[4] && !strcmp(argv[4], "port")) {
        if (argv[4] == NULL) return -1;
        sub_port = ethctl_strtoul(argv[5], &endp, 0);
        if (errno || *endp) {
            command_help(cmd);
            return 0;
        }
    }

    if (ethctl->flags & ETHCTL_FLAG_ANY_SERDES) {
        fprintf(stderr, "ethernet@wirespeed is not supported on SERDES interface\n");
        return 1;
    }

    if (strcmp(argv[3], "enable") == 0) {
        ethctl->op = ETHWIRESPEEDSET;
        ethctl->val = 1;
    } else
    if (strcmp(argv[3], "disable") == 0) {
        ethctl->op = ETHWIRESPEEDSET;
        ethctl->val = 0;
    } else
    if (strcmp(argv[3], "show") == 0) {
        ethctl->op = ETHWIRESPEEDGET;
    }

    ethctl->sub_port = sub_port;
    err = ioctl(skfd, SIOCETHCTLOPS, ifr);

    if (err) {
        fprintf(stderr, "command return error!\n");
        return err;
    }

    if (ethctl->ret_val)
        fprintf(stderr, "ethernet@wirespeed is enabled\n");
    else
        fprintf(stderr, "ethernet@wirespeed is disabled\n");

    return 0;
}

/* Show/Enable/Disable/Run Cable Diag */
static int et_cmd_cable_diag_op(int skfd, struct ifreq *ifr, cmd_t *cmd, char** argv)
{
    int sub_port = -1;
    int err, get_all;
    unsigned int i;
    static char *color[] ={"Brown", "Blue", "Green", "Orange"};
    static char *results[] = {"Good", "Open", "Intra Pair Short", "Inter Pair Short"};
    static char *cmdop[] = {"show", "enable", "disable", "run", "query"};
    char *endp;
    struct ethctl_data *ethctl = ifr->ifr_data;
    ethcd_t _ethcd, *ethcd = &_ethcd;

    get_all = !strcmp(argv[1], ETHERNET_ROOT_DEVICE_NAME);
    if (!get_all) {
        if (argv[4]) {
            if (!strcmp(argv[4], "port")) {
                sub_port = ethctl_strtoul(argv[5], &endp, 0);
                if (errno || *endp || (et_get_phyid(skfd, ifr, sub_port)) == -1) {
                    fprintf(stderr, "subport incorrect: %s\n", argv[5]);
                    return 1;
                }
            }
            else
                goto error;
        }
    }

    for (i=0; i<ARRAY_SIZE(cmdop); i++)
        if (strcasecmp(argv[3], cmdop[i]) == 0)
            break;

    memset(ethcd, 0, sizeof(*ethcd));
    if (i >= ARRAY_SIZE(cmdop))
        goto error;

    switch(i) {
        case 0:
            ethcd->op = ETHCD_GET;
            break;
        case 1:
            ethcd->op = ETHCD_SET;
            ethcd->value = 1;
            break;
        case 2:
            ethcd->op = ETHCD_SET;
            ethcd->value = 0;
            break;
        case 3:
            ethcd->op = ETHCD_RUN;
            break;
        case 4:
            ethcd->op = ETHCD_QUERY;
            break;
    }

    if(get_all)
        ethcd->flag |= ETHCD_FLAG_INTERFACE_NEXT;

    for(;;) {
        err = ethernet_cable_diagnostics(ifr->ifr_name, ethcd);
        ethctl->phy_addr = ethcd->phy_addr;
        if (err) {
            fprintf(stderr, "command return error!\n");
            return err;
        }

        if(get_all && !(ethcd->flag & ETHCD_FLAG_INTERFACE_NEXT)) {
            ethcd->return_value = ETHCD_NO_NEXT_IF;
            break;
        }

        printf("Interface %s: PHY address %d:\n", ethctl->ifname, ethctl->phy_addr);
        switch(ethcd->op) {
            case ETHCD_GET:
            case ETHCD_SET:
                printf("  Cable Diagnosis Auto Run is %s\n", ethcd->return_value ==ETHCD_AUTORUN_ENABLED? "Enabled":
                    ethcd->return_value == ETHCD_AUTORUN_DISABLED? "Disabled": "Not Supported");
                break;
            case ETHCD_RUN:
            case ETHCD_QUERY:
                switch (ethcd->cable_code) {
                    case ETHCD_STATUS_INVALID:
                        printf("No Valid Cable Diagnostics results.\n");
                        break;
                    case ETHCD_STATUS_GOOD_CONNECTED:
                        printf("  Connected Cable length: %d.%d meters(with +/-10 meter error).\n", ethcd->pair_len_cm[0]/100, ethcd->pair_len_cm[0]%100);
                        break;
                    case ETHCD_STATUS_NO_CABLE:
                        if((ethcd->pair_len_cm[0] + ethcd->pair_len_cm[1] +
                            ethcd->pair_len_cm[2] + ethcd->pair_len_cm[3]) == 0) {
                            printf("  No cable connected to the port.\n");
                        }
                        break;
                    case ETHCD_STATUS_GOOD_OPEN:
                        printf("  Open Cable length: %d.%d meters(with +/-10 meter error).\n", ethcd->pair_len_cm[0]/100, ethcd->pair_len_cm[0]%100);
                        break;
                    case ETHCD_STATUS_BAD_OPEN:
                            printf("  Cable Open at Pair Br:%d.%d Bl:%d.%d Gr:%d.%d Or:%d.%d meters\n",
                                ethcd->pair_len_cm[0]/100, ethcd->pair_len_cm[0]%100,
                                ethcd->pair_len_cm[1]/100, ethcd->pair_len_cm[1]%100,
                                ethcd->pair_len_cm[2]/100, ethcd->pair_len_cm[2]%100,
                                ethcd->pair_len_cm[3]/100, ethcd->pair_len_cm[3]%100);
                            printf("    Note: results have +/-10 meter error.\n");
                        break;
                        /* Fall through here for Open cable case */
                    case ETHCD_NOT_SUPPORTED:
                        printf("Cable Diagnostics Not Supported\n");
                        break;
                    case ETHCD_STATUS_MIXED_BAD:
                        for(i=0; i<4; i++)
                        {
                            if (ethcd->pair_code[i] == ETHCD_PAIR_UNKNOWN)
                            {
                                printf("  Pair %s: Cable Diagnostics Failed - Skipped\n", color[i]);
                                continue;
                            }

                            printf("  Pair %s is %s %s %d.%d meters\n", color[i],
                                results[ethcd->pair_code[i]],
                                ethcd->pair_code[i]==ETHCD_PAIR_OK? "with": "at",
                                ethcd->pair_len_cm[i]/100, ethcd->pair_len_cm[i]%100);
                        }
                        printf("    Note: results have +/-10 meter error.\n");
                        break;
                }

                if (ethcd->flag & ETHCD_FLAG_DATA_VALID)
                {
                    time_t ts = (time_t)ethcd->time_stamp;
                    printf("    Timestamp: %s\n", asctime(localtime(&ts)));
                }
                break;
        }

        if (!get_all)
            break;

        if(get_all)
        {
            strncpy(ifr->ifr_name, ethctl->ifname, sizeof(ifr->ifr_name));
            ifr->ifr_name[sizeof(ifr->ifr_name)-1] = '\0';
        }
    }

    return 0;
error:
    command_help(cmd);
    return -1;
}

static int parse_txfir_speed_idx(char *spd)
{
    char *str[] = {"all", "0", PHY_TXFIR_SPEED_STRING_ARRAY};
    unsigned int i;

    for (i=0; i<ARRAY_SIZE(str); i++)
        if (strcasecmp(spd, str[i]) == 0)
            return i;

    if (i >= ARRAY_SIZE(str))
        return -2;

    return i;
}

static int parse_txfir_speed_mbps(char *spd)
{
    int spd_mbps[] = {-1, 0, PHY_TXFIR_SPEED_MBPS};
    int i;
    i = parse_txfir_speed_idx(spd);
    return i<0? i: spd_mbps[i];
}

static int display_txfir_errors(int rc)
{
    /** TXFIR Error Codes Enum */
    enum srds_txfir_failcodes {
        ERR_CODE_TXFIR   = 1 << 8,
        ERR_CODE_TXFIR_PRE_INVALID         = ERR_CODE_TXFIR +   1,
        ERR_CODE_TXFIR_MAIN_INVALID        = ERR_CODE_TXFIR +   2,
        ERR_CODE_TXFIR_POST1_INVALID       = ERR_CODE_TXFIR +   4,
        ERR_CODE_TXFIR_POST2_INVALID       = ERR_CODE_TXFIR +   8,
        ERR_CODE_TXFIR_POST3_INVALID       = ERR_CODE_TXFIR +  16,
        ERR_CODE_TXFIR_V2_LIMIT            = ERR_CODE_TXFIR +  32,
        ERR_CODE_TXFIR_SUM_LIMIT           = ERR_CODE_TXFIR +  64,
        ERR_CODE_TXFIR_PRE_POST1_SUM_LIMIT = ERR_CODE_TXFIR + 128
    };

    if (rc <= 0)
        return 0;

    if (!(rc & ERR_CODE_TXFIR))
    {
        fprintf(stderr, "Invalid HFP Value\n");
        return 0;
    }

    rc &= ~ERR_CODE_TXFIR;
    fprintf(stderr, "Invalid Paramters: ");
    if (rc & ERR_CODE_TXFIR_PRE_INVALID)
        fprintf(stderr, "PreOutRange ");
    if (rc & ERR_CODE_TXFIR_MAIN_INVALID)
        fprintf(stderr, "MainOutRange ");
    if (rc & ERR_CODE_TXFIR_POST1_INVALID)
        fprintf(stderr, "Post1OutRange ");
    if (rc & ERR_CODE_TXFIR_POST2_INVALID)
        fprintf(stderr, "Post2OutRange ");
    if (rc & ERR_CODE_TXFIR_POST3_INVALID)
        fprintf(stderr, "Post3OutRange ");
    if (rc & ERR_CODE_TXFIR_V2_LIMIT)
        fprintf(stderr, "Main<RestSum ");
    if (rc & ERR_CODE_TXFIR_SUM_LIMIT)
        fprintf(stderr, "AllSum>Lmt ");
    if (rc & ERR_CODE_TXFIR_PRE_POST1_SUM_LIMIT)
        fprintf(stderr, "PrePost1Sum>Lmt ");

    fprintf(stderr, "\n");
    return 0;
}

static int et_cmd_txfir_op(int skfd, struct ifreq *ifr, cmd_t *cmd, char** argv)
{
    int err = 0, phy_id = 0;
    struct ethctl_data *ethctl = ifr->ifr_data;
    char *endp;
    int i;
    txfir_t *txfir = &ethctl->txfir;

    argv = argv+2;;

    if(!*argv)
        goto print_error_and_return;

    STRTOUL_CHECK(phy_id, *argv, endp);
    VALUE_CHECK("PHY Address", phy_id, 0, 32);
    argv++;

    ethctl->op = ETHCTLTXFIR;
    ethctl->phy_addr = phy_id;
    memset(txfir, 0, sizeof(*txfir));
    txfir->speed_mbps = -1;
    if(!*argv) {
        int speeds[] = {PHY_TXFIR_SPEED_MBPS};
get:
        if (txfir->speed_mbps == (unsigned int)-1) {
            unsigned int idx;
            for (idx=0; idx<ARRAY_SIZE(speeds); idx++) {
                txfir->speed_mbps =  speeds[idx];
                err = ioctl(skfd, SIOCETHCTLOPS, ifr);

                if (PHY_TXFIR_SET_DEFAULT(txfir))
                    printf("    Speed:%5dmbps; Default Values.\n", txfir->speed_mbps);
                else {
                    printf("    Speed:%5dmbps; Pre:%-6d; Main:%-6d; Post1:%-6d; Post2:%-6d;",
                            txfir->speed_mbps, txfir->pre, txfir->main, txfir->post1, txfir->post2);
                    if (txfir->hpf == (unsigned int)-1)
                        printf(" Hpf: Default\n");
                    else
                        printf(" Hpf: %6d\n", txfir->hpf);
                }

                if (txfir->pre_reg || txfir->main_reg || txfir->post1_reg || txfir->post2_reg || txfir->hpf_reg)
                    printf("          Register:  Pre:0x%04x; Main:0x%04x; Post1:0x%04x; Post2:0x%04x; Hpf:0x%04x\n",
                            txfir->pre_reg, txfir->main_reg, txfir->post1_reg, txfir->post2_reg, txfir->hpf_reg);
                usleep(100000);
            }
        }
        else {
                err = ioctl(skfd, SIOCETHCTLOPS, ifr);
                if (ethctl->ret_val == -1)
                    goto not_support;

                if ((ethctl->ret_val == -2) && txfir->speed_mbps == 0)
                    fprintf(stderr, "    The Serdes link is not up, please specify speed to set or get link up.\n");
                else {
                    if (PHY_TXFIR_SET_DEFAULT(txfir))
                        printf("    Speed:%5dmbps; Default Values.\n", txfir->speed_mbps);
                    else {
                        printf("    Speed:%5dmbps; Pre:%-6d; Main:%-6d; Post1:%-6d; Post2:%-6d;",
                                txfir->speed_mbps, txfir->pre, txfir->main, txfir->post1, txfir->post2);
                        if (txfir->hpf == (unsigned int)-1)
                            printf(" Hpf: Default\n");
                        else
                            printf(" Hpf: %6d\n", txfir->hpf);
                    }

                    if (txfir->pre_reg || txfir->main_reg || txfir->post1_reg || txfir->post2_reg || txfir->hpf_reg)
                        printf("          Register:  Pre:0x%04x; Main:0x%04x; Post1:0x%04x; Post2:0x%04x; Hpf:0x%04x\n",
                                txfir->pre_reg, txfir->main_reg, txfir->post1_reg, txfir->post2_reg, txfir->hpf_reg);
                }
                usleep(100000);
        }

    }
    else {
        for (i=0; i<5 && *argv; argv++, i++) {
            uint32 *v[] = {&txfir->speed_mbps, &txfir->pre, &txfir->main, &txfir->post1, &txfir->post2};

            if (i==0) {
                txfir->speed_mbps = parse_txfir_speed_mbps(*argv);
                if ((int)(txfir->speed_mbps) < 0)
                    goto print_error_and_return;
                continue;
            }

            STRTOUL_CHECK(*v[i], *argv, endp);
        }

        if (i==1)
            goto get;
        else if (i<5)
            goto print_error_and_return;

        ethctl->flags |= ETHCTL_SET;
        txfir->hpf = -1;
        if (*argv) {
            STRTOUL_CHECK(txfir->hpf, *argv, endp);
            argv++;
        }
        err = ioctl(skfd, SIOCETHCTLOPS, ifr);
        if (ethctl->ret_val == -1)
            goto not_support;

        if (ethctl->ret_val > 0)
        {
            display_txfir_errors(ethctl->ret_val);
            goto invalid_parameters;
        }

        printf("  Set Successfully.\n");
    }

    return err;

print_error_and_return:
    fprintf(stderr, "Invalid syntax\n");
    command_help(cmd);
    return -1;
not_support:
    fprintf(stderr, "Device does not support TXFIR setting.\n");
invalid_parameters:
    return -1;
}

static int et_cmd_phy_macsec_op(int skfd __attribute__((unused)), struct ifreq *ifr, cmd_t *cmd, char** argv)
{
    int argv4 = -1;
    char *arg;

    arg = argv[3];

    if (strcmp(arg, "init") == 0)
    {
        macsec_api_settings_t settings = {0,0,0,0,0,0,0,0,1,0,0,0,1};
        return bcm_macsec_init(ifr->ifr_name, &settings);
    }

    if (!argv[4])
        goto error;

    argv4 = atoi(argv[4]);

    if ((strcmp(arg, "set_log_level") == 0))
        return bcm_macsec_set_log_level(ifr->ifr_name, argv4);
    else if ((strcmp(arg, "enable") == 0))
        return bcm_macsec_enable_disable(ifr->ifr_name, argv4);
    else if ((strcmp(arg, "vport_add") == 0) && argv[5])
        return bcm_macsec_vport_add(ifr->ifr_name, argv4, atoi(argv[5]));
    else if ((strcmp(arg, "vport_remove") == 0) && argv[5])
        return bcm_macsec_vport_remove(ifr->ifr_name, argv4, atoi(argv[5]));
    else if ((strcmp(arg, "sa_add") == 0) && argv[5] && argv[6] && argv[7] && argv[8] && argv[9] && argv[10])
    {
        macsec_api_sa_t sa_conf;
        int key_size = atoi(argv[10]);

        memset(&sa_conf, 0, sizeof(macsec_api_sa_t));

        if ((key_size != 16) && (key_size != 24) && (key_size != 32))
            goto error;

        sa_conf.key_size = key_size;
        hexstring_a2n(argv[7], sa_conf.sci, 8);
        hexstring_a2n(argv[8], sa_conf.key, key_size);
        hexstring_a2n(argv[9], sa_conf.hkey, 16);

        if (argv4)
        {
            sa_conf.action_type = MACSEC_SA_ACTION_INGRESS;
            sa_conf.params.ingress.freplay_protect = 0;
            sa_conf.params.ingress.validate_frames_tagged = MACSEC_FRAME_VALIDATE_STRICT;
            sa_conf.params.ingress.an = atoi(argv[6]);
            sa_conf.params.ingress.fallow_tagged = 1;
            sa_conf.params.ingress.seq_num_lo = 1;
        }
        else
        {
            sa_conf.action_type = MACSEC_SA_ACTION_EGRESS;
            sa_conf.params.egress.fprotect_frames = 1;
            sa_conf.params.egress.finclude_sci = 1;
            sa_conf.params.egress.fconf_protect = 1;
            sa_conf.params.egress.fallow_data_pkts = 1;
            sa_conf.params.egress.seq_num_lo = 0;
            sa_conf.params.egress.an = atoi(argv[6]);

        }

        return bcm_macsec_sa_add(ifr->ifr_name, argv4, atoi(argv[5]), atoi(argv[6]), &sa_conf);
    }
    else if ((strcmp(arg, "sa_chain") == 0) && argv[5] && argv[6] && argv[7] && argv[8] && argv[9] && argv[10])
    {
        macsec_api_sa_t sa_conf;
        int key_size = atoi(argv[10]);

        memset(&sa_conf, 0, sizeof(macsec_api_sa_t));

        if ((key_size != 16) && (key_size != 24) && (key_size != 32))
            goto error;

        sa_conf.key_size = key_size;
        hexstring_a2n(argv[7], sa_conf.sci, 8);
        hexstring_a2n(argv[8], sa_conf.key, key_size);
        hexstring_a2n(argv[9], sa_conf.hkey, key_size);

        if (argv4)
        {
            sa_conf.action_type = MACSEC_SA_ACTION_INGRESS;
            sa_conf.params.ingress.freplay_protect = 1;
            sa_conf.params.ingress.validate_frames_tagged = MACSEC_FRAME_VALIDATE_STRICT;
            sa_conf.params.ingress.an = atoi(argv[6]);
            sa_conf.params.ingress.fallow_tagged = 1;
            sa_conf.params.ingress.seq_num_lo = 1;
        }
        else
        {
            sa_conf.action_type = MACSEC_SA_ACTION_EGRESS;
            sa_conf.params.egress.fprotect_frames = 1;
            sa_conf.params.egress.finclude_sci = 1;
            sa_conf.params.egress.fconf_protect = 1;
            sa_conf.params.egress.fallow_data_pkts = 1;
            sa_conf.params.egress.seq_num_lo = 0;
            sa_conf.params.egress.an = atoi(argv[6]);

        }

        return bcm_macsec_sa_chain(ifr->ifr_name, argv4, atoi(argv[5]), atoi(argv[6]), &sa_conf);
    }
    else if ((strcmp(arg, "sa_switch") == 0) && argv[5] && argv[6])
        return bcm_macsec_sa_switch(ifr->ifr_name, argv4, atoi(argv[5]), atoi(argv[6]));
    else if ((strcmp(arg, "sa_remove") == 0) && argv[5] && argv[6])
        return bcm_macsec_sa_remove(ifr->ifr_name, argv4, atoi(argv[5]), atoi(argv[6]));
    else if ((strcmp(arg, "rule_add") == 0) && argv[5] && argv[6])
    {
        macsec_api_rule_t rule_conf;
        rule_conf.num_tags = 1;

        memset(&rule_conf, 0, sizeof(macsec_api_rule_t));

        return bcm_macsec_rule_add(ifr->ifr_name, argv4, atoi(argv[5]), atoi(argv[6]), &rule_conf);
    }
    else if ((strcmp(arg, "rule_remove") == 0) && argv[5] && argv[6])
        return bcm_macsec_rule_remove(ifr->ifr_name, argv4, atoi(argv[5]), atoi(argv[6]));
    else if ((strcmp(arg, "rule_enable") == 0) && argv[5] && argv[6])
        return bcm_macsec_rule_enable(ifr->ifr_name, argv4, atoi(argv[5]), atoi(argv[6]));
    else if (strcmp(arg, "vport_e_stat_get") == 0)
    {
        macsec_api_secy_e_stats stats;
        memset(&stats, 0, sizeof(macsec_api_secy_e_stats));
        bcm_macsec_vport_egress_stat_get(ifr->ifr_name, argv4, &stats);

        printf("MACsec: vPort Egress Statistics\n");
        printf("-------------------------------\n");
        printf("Octets:\n");
        printf("    OutOctetsUncontrolled    = %llu\n", (long long unsigned int)stats.OutOctetsUncontrolled.high << 32 | stats.OutOctetsUncontrolled.low);
        printf("    OutOctetsControlled      = %llu\n", (long long unsigned int)stats.OutOctetsControlled.high << 32 | stats.OutOctetsControlled.low);
        printf("    OutOctetsCommon          = %llu\n", (long long unsigned int)stats.OutOctetsCommon.high << 32 | stats.OutOctetsCommon.low);
        printf("Packets:\n");
        printf("    OutPktsTransformError    = %llu\n", (long long unsigned int)stats.OutPktsTransformError.high << 32 | stats.OutPktsTransformError.low);
        printf("    OutPktsControl           = %llu\n", (long long unsigned int)stats.OutPktsControl.high << 32 | stats.OutPktsControl.low);
        printf("    OutPktsUntagged          = %llu\n", (long long unsigned int)stats.OutPktsUntagged.high << 32 | stats.OutPktsUntagged.low);
        printf("    OutPktsUcastUncontrolled = %llu\n", (long long unsigned int)stats.OutPktsUnicastUncontrolled.high << 32 | stats.OutPktsUnicastUncontrolled.low);
        printf("    OutPktsMcastUncontrolled = %llu\n", (long long unsigned int)stats.OutPktsMulticastUncontrolled.high << 32 | stats.OutPktsMulticastUncontrolled.low);
        printf("    OutPktsBcastUncontrolled = %llu\n", (long long unsigned int)stats.OutPktsBroadcastUncontrolled.high << 32 | stats.OutPktsBroadcastUncontrolled.low);
        printf("    OutPktsUcastControlled   = %llu\n", (long long unsigned int)stats.OutPktsUnicastControlled.high << 32 | stats.OutPktsUnicastControlled.low);
        printf("    OutPktsMcastControlled   = %llu\n", (long long unsigned int)stats.OutPktsMulticastControlled.high << 32 | stats.OutPktsMulticastControlled.low);
        printf("    OutPktsBcastControlled   = %llu\n", (long long unsigned int)stats.OutPktsBroadcastControlled.high << 32 | stats.OutPktsBroadcastControlled.low);

        return 0;
    }
    else if (strcmp(arg, "vport_i_stat_get") == 0)
    {
        macsec_api_secy_i_stats stats;
        memset(&stats, 0, sizeof(macsec_api_secy_i_stats));
        bcm_macsec_vport_ingress_stat_get(ifr->ifr_name, argv4, &stats);

        printf("MACsec: vPort Ingress Statistics\n");
        printf("--------------------------------\n");
        printf("Octets:\n");
        printf("    InOctetsUncontrolled    = %llu\n", (long long unsigned int)stats.InOctetsUncontrolled.high << 32 | stats.InOctetsUncontrolled.low);
        printf("    InOctetsControlled      = %llu\n", (long long unsigned int)stats.InOctetsControlled.high << 32 | stats.InOctetsControlled.low);
        printf("Packets:\n");
        printf("    InPktsTransformError    = %llu\n", (long long unsigned int)stats.InPktsTransformError.high << 32 | stats.InPktsTransformError.low);
        printf("    InPktsControl           = %llu\n", (long long unsigned int)stats.InPktsControl.high << 32 | stats.InPktsControl.low);
        printf("    InPktsUntagged          = %llu\n", (long long unsigned int)stats.InPktsUntagged.high << 32 | stats.InPktsUntagged.low);
        printf("    InPktsNoTag             = %llu\n", (long long unsigned int)stats.InPktsNoTag.high << 32 | stats.InPktsNoTag.low);
        printf("    InPktsBadTag            = %llu\n", (long long unsigned int)stats.InPktsBadTag.high << 32 | stats.InPktsBadTag.low);
        printf("    InPktsNoSCI             = %llu\n", (long long unsigned int)stats.InPktsNoSCI.high << 32 | stats.InPktsNoSCI.low);
        printf("    InPktsUnknownSCI        = %llu\n", (long long unsigned int)stats.InPktsUnknownSCI.high << 32 | stats.InPktsUnknownSCI.low);
        printf("    InPktsTaggedCtrl        = %llu\n", (long long unsigned int)stats.InPktsTaggedCtrl.high << 32 | stats.InPktsTaggedCtrl.low);
        printf("    InPktsUcastUncontrolled = %llu\n", (long long unsigned int)stats.InPktsUnicastUncontrolled.high << 32 | stats.InPktsUnicastUncontrolled.low);
        printf("    InPktsMcastUncontrolled = %llu\n", (long long unsigned int)stats.InPktsMulticastUncontrolled.high << 32 | stats.InPktsMulticastUncontrolled.low);
        printf("    InPktsBcastUncontrolled = %llu\n", (long long unsigned int)stats.InPktsBroadcastUncontrolled.high << 32 | stats.InPktsBroadcastUncontrolled.low);
        printf("    InPktsUastControlled    = %llu\n", (long long unsigned int)stats.InPktsUnicastControlled.high << 32 | stats.InPktsUnicastControlled.low);
        printf("    InPktsMcastControlled   = %llu\n", (long long unsigned int)stats.InPktsMulticastControlled.high << 32 | stats.InPktsMulticastControlled.low);
        printf("    InPktsBcastControlled   = %llu\n", (long long unsigned int)stats.InPktsBroadcastControlled.high << 32 | stats.InPktsBroadcastControlled.low);

        return 0;
    }
    else if ((strcmp(arg, "tcam_stat_get") == 0) && argv[5])
    {
        macsec_api_secy_tcam_stats stats;
        memset(&stats, 0, sizeof(macsec_api_secy_tcam_stats));
        bcm_macsec_tcam_stat_get(ifr->ifr_name, argv4, atoi(argv[5]), &stats);

        printf("MACsec: TCAM Statistics\n");
        printf("-----------------------\n");
        printf("    tcam_hit = %llu\n", (long long unsigned int)stats.tcam_hit.high << 32 | stats.tcam_hit.low);

        return 0;
    }
    else if (strcmp(arg, "rxcam_stat_get") == 0)
    {
        macsec_api_secy_rxcam_stats stats;
        memset(&stats, 0, sizeof(macsec_api_secy_rxcam_stats));
        bcm_macsec_rxcam_stat_get(ifr->ifr_name, argv4, &stats);

        printf("MACsec: RXCAM Statistics\n");
        printf("------------------------\n");
        printf("    cam_hit = %llu\n", (long long unsigned int)stats.cam_hit.high << 32 | stats.cam_hit.low);

        return 0;
    }
    else if (strcmp(arg, "sa_e_stat_get") == 0)
    {
        macsec_api_secy_sa_e_stats stats;
        memset(&stats, 0, sizeof(macsec_api_secy_sa_e_stats));
        bcm_macsec_sa_egress_stat_get(ifr->ifr_name, argv4, &stats);

        printf("MACsec: SA Egress Statistics\n");
        printf("----------------------------\n");
        printf("Octets:\n");
        printf("    OutOctetsEncryptedProtected = %llu\n", (long long unsigned int)stats.OutOctetsEncryptedProtected.high << 32 | stats.OutOctetsEncryptedProtected.low);
        printf("Packets:\n");
        printf("    OutPktsEncryptedProtected   = %llu\n", (long long unsigned int)stats.OutPktsEncryptedProtected.high << 32 | stats.OutPktsEncryptedProtected.low);
        printf("    OutPktsTooLong              = %llu\n", (long long unsigned int)stats.OutPktsTooLong.high << 32 | stats.OutPktsTooLong.low);
        printf("    OutPktsSANotInUse           = %llu\n", (long long unsigned int)stats.OutPktsSANotInUse.high << 32 | stats.OutPktsSANotInUse.low);

        return 0;
    }
    else if (strcmp(arg, "sa_i_stat_get") == 0)
    {
        macsec_api_secy_sa_i_stats stats;
        memset(&stats, 0, sizeof(macsec_api_secy_sa_i_stats));
        bcm_macsec_sa_ingress_stat_get(ifr->ifr_name, argv4, &stats);

        printf("MACsec: SA Ingress Statistics\n");
        printf("-----------------------------\n");
        printf("Octets:\n");
        printf("    InOctetsDecrypted = %llu\n", (long long unsigned int)stats.InOctetsDecrypted.high << 32 | stats.InOctetsDecrypted.low);
        printf("    InOctetsValidated = %llu\n", (long long unsigned int)stats.InOctetsValidated.high << 32 | stats.InOctetsValidated.low);
        printf("Packets:\n");
        printf("    InPktsUnchecked   = %llu\n", (long long unsigned int)stats.InPktsUnchecked.high << 32 | stats.InPktsUnchecked.low);
        printf("    InPktsDelayed     = %llu\n", (long long unsigned int)stats.InPktsDelayed.high << 32 | stats.InPktsDelayed.low);
        printf("    InPktsLate        = %llu\n", (long long unsigned int)stats.InPktsLate.high << 32 | stats.InPktsLate.low);
        printf("    InPktsOK          = %llu\n", (long long unsigned int)stats.InPktsOK.high << 32 | stats.InPktsOK.low);
        printf("    InPktsInvalid     = %llu\n", (long long unsigned int)stats.InPktsInvalid.high << 32 | stats.InPktsInvalid.low);
        printf("    InPktsNotValid    = %llu\n", (long long unsigned int)stats.InPktsNotValid.high << 32 | stats.InPktsNotValid.low);
        printf("    InPktsNotUsingSA  = %llu\n", (long long unsigned int)stats.InPktsNotUsingSA.high << 32 | stats.InPktsNotUsingSA.low);
        printf("    InPktsUnusedSA    = %llu\n", (long long unsigned int)stats.InPktsUnusedSA.high << 32 | stats.InPktsUnusedSA.low);

        return 0;
    }
    else
        goto error;

error:
    command_help(cmd);
    return -1;
}

static const struct command commands[] = {
    { 0, "media-type", et_cmd_media_type_op,
      ": Set/Get media type\n"
      "  ethctl <interface> media-type [option] [port <sub_port#>] [an <On|Off|Auto>]\n"
      /* We deprecated old string to avoid confusion difference between set and get,
        but still accept them silently in the code to keep backward compatible */
      "    [option]: <Auto:10GFD:5GFD:2.5GFD:1GFD:1GHD:100MFD:100MHD:10MFD:10MHD>\n"
      "              To Set Multi Speeds: \"2.5GFD:1GFD\"; Auto: All Capable Speeds.\n"
      "              <100Base-FX>, <1000Base-X>, <1GBase-X>, <1GBase-R>,\n"
      "              <2.5GBase-X>, <2.5GBase-R>, <2500Base-X>, <2.5GIdleStuffing>,\n"
      "              <5GBase-R>, <5GBase-X>, <5000Base-X>, <5GIdleStuffing>,\n"
      "              <10GBase-R>, <SGMII>, <USXGMII>, <USXGMII_M>, <SXGMII>, <MultiSpeedAN>\n"
      "         Note: Multi Speeds Allowed While Only Single XFI Mode Allowed. Speed/XFI Mix Not Allowed\n"
      "    port <sub_port#>: required if <interface> has Crossbar or Trunk port underneath\n"
      "    an <On|Off|Auto>; No Option Means <Auto>\n"
    },
    { 0, "phy-reset", et_cmd_phy_reset_op,
      ": Soft reset the transceiver\n"
      "  ethctl <interface> phy-reset [port <sub_port#>]\n"
      "    [port <sub_port#>]: required if <interface> has Crossbar or Trunk port underneath\n"
    },
    { 0, "phy-crossbar", et_cmd_phy_crossbar_op,
      ": Get/Move <interface> crossbar phys\n"
      "  ethctl <interface> phy-crossbar [port <sub_port#>]\n"
      "    [port <sub_port#>]: assign <sub_port#> to <interface>\n"
      "  ethctl bcmsw phy-crossbar: list all port phy mapping\n"
    },
    { 1, "reg", et_cmd_mii_op,
      ": Set/Get port mii register\n"
      "  ethctl <interface> reg <[0-31]> [0xhhhh] [port <sub_port#>]\n"
      "    [port <sub_port#>]: required if <interface> has Crossbar or Trunk port underneath\n"
    },
    { 0, "phy-admin", et_cmd_phy_admin_op,
      ": PHY adminstration control [enable|disable]\n"
      "  ethctl <interface> phy-admin [<enable|disable>] [port <sub_port#>]\n"
      "    [port <sub_port#>]: required if <interface> has Crossbar or Trunk port underneath\n"
    },
    { 0, "phy-power", et_cmd_phy_power_op,
      ": PHY power [up|down]\n"
      "  ethctl <interface> phy-power [<up|down>] [port <sub_port#>]\n"
      "    [port <sub_port#>]: required if <interface> has Crossbar or Trunk port underneath\n"
    },
    { 0, "wol-enable", et_cmd_wol_enable_op,
      ": Put interface into Wake-on-Lan mode after powering off the whole system\n"
      "  ethctl <interface> wol-enable [sw] [int] [mpd] [ard] [rst] [lnk] [spd <xyz>] [mac <xx:yy:zz:aa:bb:cc>] [psw <xx:yy:zz:aa:bb:cc>] [rep <xyz>]\n"
      "    [sw]:  detection of wake signal is done in the switch\n"
      "    [int]: detection of wake signal is done in the MAC\n"
      "                               default is detection in the PHY\n"
      "    [mpd]: wake signal is magic packet detection\n"
      "    [ard]: wake signal is ARP packet detection\n"
      "    [rst]: reset on wake from deep sleep\n"
      "    [lnk]: wake signal is link up event\n"
      "    [spd <xyz>]: speed to set the PHY to\n"
      "                               default is speed unchanged\n"
      "    [mac <xx:yy:zz:aa:bb:cc>]: mac repeated in the Wake-on-Lan Magic Packet\n"
      "                               default is the current interface's dev mac\n"
      "    [psw <xx:yy:zz:aa:bb:cc>]: password following the Wake-on-Lan Magic Packet\n"
      "                               default is not configuring a password\n"
      "    [rep <xyz>]: number of repetitions required for the Wake-on-Lan Magic Packet\n"
      "                               default is 16 repetitions\n"
    },
    { 0, "eee", et_cmd_phy_eee_op,
      ": Get/Set local phy EEE (Energy Efficient Ethernet) status/<on|off> and mode.\n"
      "  ethctl <interface> eee [<on|off>] [port <sub_port#>] [<native|autogreeen>]\n"
      "    [port <sub_port#>]: required if <interface> has Crossbar or Trunk port underneath\n"
    },
    { 0, "eee-resolution", et_cmd_phy_eee_resolution_op,
      ": Get phy EEE (Energy Efficient Ethernet) resolution status\n"
      "  ethctl <interface> eee-resolution [port <sub_port#>]\n"
      "    [port <sub_port#>]: required if <interface> has Crossbar or Trunk port underneath\n"
    },
    { 0, "apd", et_cmd_phy_apd_op,
      ": Get/Set local phy APD (Auto Power Down) status/<on|off>\n"
      "  ethctl <interface> apd [<on|off>] [port <sub_port#>]\n"
      "    [port <sub_port#>]: required if <interface> has Crossbar or Trunk port underneath\n"
    },
    { 0, "stats", et_cmd_stats_op,
      ": Display software stats\n"
      "  ethctl <interface> stats"
    },
    { 1, "ethernet@wirespeed", et_cmd_ethernet_at_wirespeed_op,
      ": Enable/Disable ethernet@wirespeed\n"
      "  ethctl <interface> ethernet@wirespeed <show|enable|disable> [port <sub_port#>]\n"
      "    [port <sub_port#>]: required if <interface> has Crossbar or Trunk port underneath\n"
    },
    { 1, "cable-diag", et_cmd_cable_diag_op,
      ": Enable/Disable/Run PHY Cable Diagnosis Function\n"
      "  ethctl <interface> cable-diag <show|enable|disable|run> [port <sub_port#>]\n"
      "    <interface>: Individual or \""ETHERNET_ROOT_DEVICE_NAME"\" for all interfaces.\n"
      "    [port <sub_port#>]: PHY port under an interface with Crossbar or Trunk port.\n"
      "                        If it's omitted, all sub_ports will be listed.\n"
      "    show: Display current Cable Diagnosis Setting.\n"
      "    enable/diable: Enable/Diable Auto Cable Diag function in driver during the link changes.\n"
      "    run: Run specific port Cable Diag function once manually.\n"
    },
    { 1, "phy-macsec", et_cmd_phy_macsec_op,
      ": PHY macsec operations\n"
      "  ethctl <interface> phy-macsec set_log_level <level>\n"
      "  ethctl <interface> phy-macsec init\n"
      "  ethctl <interface> phy-macsec enable <0|1>\n"
      "  ethctl <interface> phy-macsec vport_add <direction> <sc_index>\n"
      "  ethctl <interface> phy-macsec vport_remove <direction> <sc_index>\n"
      "  ethctl <interface> phy-macsec sa_add <direction> <sc_index> <sa_index> <sci> <key> <hkey> <key_size>\n"
      "  ethctl <interface> phy-macsec sa_remove <direction> <sc_index> <sa_index>\n"
      "  ethctl <interface> phy-macsec rule_add <direction> <sc_index> <rule_index>\n"
      "  ethctl <interface> phy-macsec rule_remove <direction> <sc_index> <rule_index>\n"
      "  ethctl <interface> phy-macsec rule_enable <direction> <rule_index> <0|1>\n"
      "  ethctl <interface> phy-macsec vport_e_stat_get <sc_index>\n"
      "  ethctl <interface> phy-macsec vport_i_stat_get <sc_index>\n"
      "  ethctl <interface> phy-macsec tcam_stat_get <direction> <rule_index>\n"
      "  ethctl <interface> phy-macsec rxcam_stat_get <sa_index>\n"
      "  ethctl <interface> phy-macsec sa_i_stat_get <sa_index>\n"
      "  ethctl <interface> phy-macsec sa_e_stat_get <sa_index>\n"
      "     <level>: 0=error, 1=info, 2=debug\n"
      "     <direction>: 0=Egress, 1=Ingress\n"
      "     <sc_index>: int\n"
      "     <sa_index>: int\n"
      "     <rule_index>: int\n"
      "     <sci>: 8 bytes in hex\n"
      "     <key>: AES key in hex\n"
      "     <hkey>: in hex\n"
      "     <key_size>: AES key length in bytes <16/24/32>\n"
    },

};

cmd_t *command_lookup(const char *cmd)
{
    unsigned int i;

    for (i = 0; i < ARRAY_SIZE(commands); i++) {
        if (!strcmp(cmd, commands[i].name))
            return (cmd_t *)&commands[i];
    }

    return NULL;
}

/* These commands don't require interface to be specified */
static const struct command common_commands[] = {
    { 1, "txfir", et_cmd_txfir_op,
      "  ethctl txfir <phy_addr> [speed] [pre] [main] [post1] [post2] [hpf]\n"
      "    The current set of values will displayed if no parameters are given\n"
      "    [speed]: 0: Current speed when link is up. If link not up, error returned\n"
      "             1G:   For 1000Base-X, 1GBase-X and SGMII\n"
      "             2.5G: For 2500Base-X, 2.5GBase-X etc Mode with 2.5G Base Baud Rate.\n"
      "             5G:   For 5GBase-R etc Mode with 5G Base Baud Rate.\n"
      "             10G:  For 10GBase-R, USGMII-S, USGMII-M, Mode with 10G Base Baud Rate.\n"
      "             all:  For All Speeds.\n"
      "    if only [hpf] is omitted, driver will set it automatically.\n"
      "    value format: <val>: single value setting\n"
      "    ethctl txfir <phy_addr> <speed> 0 0 0 0 0: Set the values of <speed> to default sets:\n"
      "    ethctl txfir <phy_addr> all 0 0 0 0: Set the values of all to default sets:\n"
      "    ethctl txfir <phy_addr>: List values of all speeds:\n"
    },
    { 0, "tx_iudma", et_cmd_tx_iudma_op,
      ": Set/Get number of Tx iuDMA channels\n"
      "  ethctl tx_iudma <[1-4]>"
    },
    { 0, "rx_iudma", et_cmd_rx_iudma_op,
      ": Set/Get number of Rx iuDMA channels\n"
      "  ethctl rx_iudma <[1-4]>\n"
    },
    { 3, "phy", et_cmd_phy_op,
      ": PHY Access \n"
      "  ethctl phy <int|ext|extsw|ext32|i2c|eeprom> <bus_num|phy_addr> <reg> [<value|reg2> [no_read_back]] [-d]\n"
      "      <reg>: 0-0x1f: CL22 IEEE register; 0x20-0xffff: Broadcom Extended Registers.\n"
      "             0x1,0000-0x1f,ffff: CL45 IEEE Register, DeviceAddress + 2 byte Registers.\n"
      "             0x20,0000-0xffff,ffff: Broadcom PHY 32bit address.\n"
      "      <ext32>: Force to access Broadcom phy 32bit address.\n"
      "      <bus_num>: I2C Bus Number: \n"
      "      <eeprom> <bus_num> <addr> <register> <len>: I2C SFP EEPROM dump"
#if defined(CONFIG_BCM963158)
      " 0: 10GAE SFP Module; 1: 2.5G Serdes SFP Module\n"
#else
      " 0: 2.5G SFP Module\n"
#endif
      "  ethctl phy serdespower <phy_addr> [<power_mode>]\n"
      "      [<power_mode>]: 0 - No Power Saving - for Loopback, PRBS testing, Extenal Device Connection\n"
      "                      1 - Basic Power Saving - Power down before SFP module inserted; default mode\n"
      "                      2 - Advanced Power Saving - Power down before link up\n"
      "                      3 - Device Forced Power Off\n"
      "  ethctl phy 10gserdes 0 <reg> [<value|reg2>] [-d]\n"
      "  ethctl phy 10gpcs 0 <reg> [<value|reg2>] [-d]\n"
      "      Read/Write 10G Serdes/PCS registers\n"
      "      <reg>: 10G AE register address including higher 16bits total 32bits\n"
      "         Higher 16 Bit definitions:\n"
      "             DEVID_0:0x0000, DEVID_1: 0x0800; PLL_0: 0x0000, PLL_1: 0x0100\n"
      "             LANE_0-3: 0x0000-0x0003, LANE_BRDCST: 0x00FF\n"
      "      -d: Dump registers started from <reg> to <reg2>.\n"
      "  ethctl phy silent-start <phy_addr> [<enable|disable>]\n"
      "  ethctl phy polling-timer <phy_addr> [reset] [short-timer <short-timer-ms:weight>] [long-timer <long-timer-ms:weight>]\n"
      "     Get/Set SFP link up polling timer.\n"
      "     short-timer-ms: short timer in millisecond.\n"
      "     long-timer-ms : long timer in millisecond.\n"
      "     weight: when both short/long timers are set, the weight of polling times interleaved.\n"
      "     reset: reset timer to factory default value.\n"
      "  ethctl phy tx-power <phy_addr> [<enable|disable>] [<Transmition Power>]\n"
      "     Get/Set XGPHY Tx Power Adjustment\n"
    },
    { 0, "phy-map", et_cmd_phy_map,
      ": Display PHY to Kernel Net Device mapping information\n"
      "  ethctl phy-map\n"
    },
};


cmd_t *common_command_lookup(const char *cmd)
{
    unsigned int i;

    for (i = 0; i < ARRAY_SIZE(common_commands); i++) {
        if (!strcmp(cmd, common_commands[i].name))
            return (cmd_t *)&common_commands[i];
    }

    return NULL;
}

void command_help(const cmd_t *cmd)
{
    fprintf(stderr, "  %s\n\n", cmd->help);
}

static void command_help_command(const struct command *cmd, int hflag)
{
    char *str, *_str;
    char *s;
    char *cmt = 0;
    char *saveptr = NULL;

    if (hflag) {
        fprintf(stderr, "%s:\n", cmd->name);
        fprintf(stderr, "%s\n", cmd->help);
        return;
    }

    if(!(str = _str = malloc(strlen(cmd->help) + 8))) {
        fprintf(stderr, "Malloc failed\n");
        return;
    }

    strcpy(str, cmd->help);
    for(;;)
    {
        s = strtok_r(str, "\n", &saveptr);
        str = 0;
        if (s == 0)
            break;
        for (; isspace(*s); s++);
        if (s[0] == ':') {
            cmt = s;
            continue;
        }
        if (strstr(s, "ethctl") != s)
            continue;
        fprintf(stderr, "  %s # %s\n", s, cmt? cmt + 1: "");
        // cmt = 0;    /* Just display comment once for all command list in this group */
    }
    free(_str);
}

static int command_help_cmds(char *argv, const struct command *cmd, int cmd_size, char *str, int hflag)
{
    int i, m = 0;

    if (argv)
        for (i = 0; i < cmd_size; i++)
            if (strstr(cmd[i].name, argv))
            m++;

    if (argv && m == 0) fprintf(stderr, "Not valid parameter %s\n", argv);
    if (m || !argv) fprintf(stderr, "%s\n\n", str);
    if (m == 1) hflag = 1;
    for (i = 0; i < cmd_size; i++)
        if (m == 0 || strstr(cmd[i].name, argv))
            command_help_command((cmd+i), hflag);
    fprintf(stderr, "\n");
    return m;
}

static void phy_command_help(const cmd_t *cmd, char *token)
{
    char buf[1024], *h, *h2, *tk;
    int len;
    char *saveptr = NULL;

    if (token == NULL)
        return command_help(cmd);

    for(h = (char *)strstr(cmd->help, "ethctl phy"); h; h=h2) {
        h2 = (char *)strstr(h+1, "ethctl phy");
        tk = safe_strtok(h, " ", &saveptr);
        tk = safe_strtok(NULL, " ", &saveptr);
        tk = safe_strtok(NULL, " ", &saveptr);

        if (strstr(tk, token)) {
            if (h2)
                len = (h2-h) < (int)sizeof(buf)? (h2-h): (int)sizeof(buf)-1;
            else
                len = strlen(h) < (int)sizeof(buf)? strlen(h): (int)sizeof(buf)-1;

            memcpy(buf, h, len);
            buf[len-1]=0;

            fprintf(stderr, " %s\n", buf);
        }
        h = h2;
    }
}

void command_helpall(char *argv, int hflag)
{
    char *s;
    int rc;

    s = "Interface specific commands:\n"
        "Usage: ethctl <interface> <command> [arguments...]\n"
        "Use -h|--help to get details of each command.";
    rc = command_help_cmds(argv, commands, ARRAY_SIZE(commands), s, hflag);

    if (!rc) {
        s = "Common commands:\n"
            "Usage: ethctl <command> [arguments...]\n"
            "Use -h|--help to get details of each command.";
        command_help_cmds(argv, common_commands, ARRAY_SIZE(common_commands), s, hflag);
    }
}


