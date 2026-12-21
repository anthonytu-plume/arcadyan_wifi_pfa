/*
 * NVRAM variable manipulation (common)
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 * NVRAM emulation interface
 *
 */

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <typedefs.h>
#include <bcmendian.h>
#include <bcmnvram.h>
#include <bcmutils.h>

/* for file locking */
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/file.h>                           /* For flock() */

#include "wlcsm_linux.h"
#include "nvram_api.h"                          /* Exposed APIs */
#include "nvram_ext.h"

#ifdef UNFNVRAM
#include "nvram_common.h"
#include "nvram_hash.h"
#elif defined(DSLCPE_WLCSM_EXT)
#include <wlcsm_lib_api.h>
#include <wlcsm_lib_hspot.h>
#else /* DSLCPE_WLCSM_EXT */
#define LOCK_FILE	"/var/nvram.lock"
#define MAX_LOCK_WAIT	10

/* for mmap */
#include <sys/mman.h>
#define NVRAM_FILE	"/var/nvram"
#define NVRAM_FILE_FLASH	"/data/nvram"
/*Macro Definitions*/
#define _MALLOC_(x) 		calloc(x, sizeof(char))
#define _MFREE_(buf, size) 	free(buf)

/*the following definition is from wldef.h*/
#define WL_MID_SIZE_MAX  32
#define WL_SSID_SIZE_MAX 48
#define WL_WEP_KEY_SIZE_MAX WL_MID_SIZE_MAX
#define WL_WPA_PSK_SIZE_MAX  72  // max 64 hex or 63 char
#define WL_UUID_SIZE_MAX  40

#define WL_DEFAULT_VALUE_SIZE_MAX  128
#define WL_DEFAULT_NAME_SIZE_MAX  20
#define WL_WDS_SIZE_MAX  80
#define WL_MACFLT_NUM 32
#define WL_SINGLEMAC_SIZE 18
#define FILE_NAME_SIZE 128

#ifdef PASSPOINT_R2_SUPPORT
#include <nvram_hspot.h>
#endif /* PASSPOINT_R2_SUPPORT */

/* internal structure */
struct nvram_header nv_header = { 0x48534C46, 0x14, 0x52565344, 0, 0xffffffff };
static struct nvram_tuple * nvram_hash[32] = { NULL };
static int    nvram_inited=0;
static pid_t  mypid =0;
static char   pidFileName[128];

/*Differennt Nvram variable has different value length. To keep the Hash table static and sequence,
when one nvrma variable is inserted into hash table, the location will not dynamic change.
This structure is used to keep nvram name and value length*/
/* When new nvram variable is defined and max length is more than WL_DEFAULT_VALUE_SIZE_MAX,
the name and max length should be added into var_len_tab*/

struct   nvram_var_len_table {
    char *name;
    unsigned int  max_len;
};

/*nvram variable vs max length table*/
struct nvram_var_len_table var_len_tab[] =
{
#ifdef NVRAM_PREFIX_PARSE
        {"ssid",     WL_SSID_SIZE_MAX+1},
        {"uuid",    WL_UUID_SIZE_MAX+1},
#else
        {"wsc_ssid",     WL_SSID_SIZE_MAX+1},
        {"wsc_uuid",    WL_UUID_SIZE_MAX+1},
        {"wps_ssid",     WL_SSID_SIZE_MAX+1},
        {"wps_uuid",    WL_UUID_SIZE_MAX+1},
#endif /* NVRAM_PREFIX_PARSE */
        {"radius_key",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
        {"wpa_psk",    WL_WPA_PSK_SIZE_MAX+1},
        {"key1",          WL_MID_SIZE_MAX+1 },
        {"key2",          WL_MID_SIZE_MAX+1 },
        {"key3",          WL_MID_SIZE_MAX+1 },
        {"key4",          WL_MID_SIZE_MAX+1 },
        {"wds",            WL_WDS_SIZE_MAX },
        {"maclist",        WL_SINGLEMAC_SIZE * WL_MACFLT_NUM },
#ifdef NVRAM_PREFIX_PARSE
        {"ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
#else
        {"lan_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
        {"lan1_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
        {"lan2_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
        {"lan3_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
        {"lan4_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
        {"br0_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
        {"br1_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
        {"br2_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
        {"br3_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
#endif /* NVRAM_PREFIX_PARSE */
        {"vifs",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
#ifdef PASSPOINT_R2_SUPPORT
	{"osu_icons",		WL_PASSPOINT_R2_SIZE_128_MAX },
	{"osu_uri",		WL_PASSPOINT_R2_SIZE_128_MAX },
	{"domainlist",		WL_PASSPOINT_R2_SIZE_320_MAX },
	{"netauthlist",		WL_PASSPOINT_R2_SIZE_320_MAX },
	{"oplist",		WL_PASSPOINT_R2_SIZE_128_MAX },
	{"osu_frndname",	WL_PASSPOINT_R2_SIZE_128_MAX },
	{"ouilist",		WL_PASSPOINT_R2_SIZE_128_MAX },
	{"homeqlist",		WL_PASSPOINT_R2_SIZE_128_MAX },
	{"realmlist",		WL_PASSPOINT_R2_SIZE_128_MAX },
	{"venuelist",		WL_PASSPOINT_R2_SIZE_320_MAX },
	{"3gpplist",		WL_PASSPOINT_R2_SIZE_128_MAX },
	{"osu_servdesc",	WL_PASSPOINT_R2_SIZE_128_MAX },
	{"concaplist",		WL_PASSPOINT_R2_SIZE_128_MAX },
	{"qosmapie",		WL_PASSPOINT_R2_SIZE_128_MAX },
#endif /* PASSPOINT_R2_SUPPORT */
#ifdef CMWIFI
        {"toa-sta",            64 },
#endif /* CMWIFI */
	{"acs_pref_chans",    WL_DEFAULT_VALUE_SIZE_MAX * 8},
	{"acs_excl_chans",    WL_DEFAULT_VALUE_SIZE_MAX * 8},
/*This nvram variavle is used for debug*/
        {"wldbg",            1024 },
};

#define VAR_LEN_COUNT (sizeof(var_len_tab) /sizeof(struct nvram_var_len_table))
#ifdef CMWIFI
static char *WL_MATCH_NAMES[]= { "wl_","wl0_","wl1_","wl2_",
	"wl0.1_","wl0.2_","wl0.3_","wl0.4_","wl0.5_","wl0.6_","wl0.7_",
	"wl1.1_","wl1.2_","wl1.3_","wl1.4_","wl1.5_","wl1.6_","wl1.7_",
	"wl2.1_","wl2.2_","wl2.3_","wl2.4_","wl2.5_","wl2.6_","wl2.7_",NULL
};
#endif /* CMWIFI */

#ifdef NVRAM_PREFIX_PARSE
/* defines the nvram prefix structure */
struct   prefix_table {
    char *name;
};

/* Defines nvram variable needing to filter out following prefix.
   Such as wl1.0_ssid, will be filtered to be ssid.

   This is a simple Pattern/Syntax mapping case.
   More complicate mapping could be implemented if necessary
 */
struct prefix_table prefix_tab[] =
{
	{"wl"},
	{"br"},
	{"lan"},
	{"eth"},
	{"usb"},
	{"wsc"},
	{"wps"},
};

#define PREFIX_CNT (sizeof(prefix_tab) /sizeof(struct prefix_table))
#endif /* NVRAM_PREFIX_PARSE */

#ifdef PASSPOINT_R2_SUPPORT
t_NVRAM_NAMES_SET hspot_nvram_conf_vars =
{
    "wl0",
    {
    {"interface", NVRAM_VAR_STRING, "wl0"},
    {"hs_reset", NVRAM_VAR_INT, "0"},
    {"proxy_arp", NVRAM_VAR_INT, "1"},

    {"ip_add_type_avail", NVRAM_VAR_INT, "1"},
    {"conn_cap", NVRAM_VAR_INT, "1"},
    {"domain_list", NVRAM_VAR_STRING, "wifi.org"},
    {"nai_realm_list", NVRAM_VAR_INT, "1"},
    {"net_auth_type", NVRAM_VAR_INT, "1"},
    {"oper_name", NVRAM_VAR_INT, "1"},

	{ "hsflag",NVRAM_VAR_INT,		"1aa0"},	/* Passpoint Flags */
	{ "hs2cap",NVRAM_VAR_INT,		"1"},	/* Passpoint Realese 2 (1), Realese 1 (0) radio */
	{ "opercls",NVRAM_VAR_INT,		"3"},	/* Operating Class */
	{ "anonai",NVRAM_VAR_STRING,		"anonymous.com"},	/* Anonymous NAI */
	{ "wanmetrics",NVRAM_VAR_STRING,	"1:0:0=2500>384=0>0=0"}, /* WAN Metrics */
	{ "oplist",NVRAM_VAR_STRING,		"Wi-Fi Alliance!eng|"
	"\x57\x69\x2d\x46\x69\xe8\x81\x94\xe7\x9b\x9f!chi" }, /* Operator Friendly Name List */
	{ "homeqlist",NVRAM_VAR_STRING,	"mail.example.com:rfc4282"}, /* NAIHomeRealmQueryList */
	{ "osu_ssid",NVRAM_VAR_STRING,	"OSU"}, /* OSU SSID */
	{ "osu_frndname",NVRAM_VAR_STRING,"SP Red Test Only!eng|"
	"\x53\x50\x20\xEB\xB9\xA8\xEA\xB0\x95\x20\xED\x85\x8C"
	"\xEC\x8A\xA4\xED\x8A\xB8\x20\xEC\xA0\x84\xEC\x9A\xA9!kor"}, /* OSU Friendly Name */
	{ "osu_uri",NVRAM_VAR_STRING,
	"https://osu-server.r2-testbed.wi-fi.org/"}, /* OSU Server URI */
	{ "osu_nai",NVRAM_VAR_STRING,		""}, /* OSU NAI */
	{ "osu_method",NVRAM_VAR_STRING,	"1"}, /* OSU Method */
	{ "osu_icons",NVRAM_VAR_STRING, 	"icon_red_zxx.png+icon_red_eng.png"}, /* OSU Icons */
	{ "osu_servdesc",NVRAM_VAR_STRING, "Free service for test purpose!eng|"
	"\xED\x85\x8C\xEC\x8A\xA4\xED\x8A\xB8\x20\xEB\xAA\xA9"
	"\xEC\xA0\x81\xEC\x9C\xBC\xEB\xA1\x9C\x20\xEB\xAC\xB4"
	"\xEB\xA3\x8C\x20\xEC\x84\x9C\xEB\xB9\x84\xEC\x8A\xA4!kor"}, /* OSU Serv Desc */
	{ "concaplist",NVRAM_VAR_STRING,	"1:0:0;6:20:1;6:22:0;" "6:80:1;6:443:1;6:1723:0;6:5060:0;" "17:500:1;17:5060:0;17:4500:1;50:0:1"}, /* Connection Capability List */
	{ "qosmapie",NVRAM_VAR_STRING, "35021606+8,15;0,7;255,255;16,31;32,39;255,255;40,47;255,255" },	/* QoS Map IE */
	{ "qosmapie_en",NVRAM_VAR_INT,	"0"},	/* QoS Map IE Status */
	{ "gascbdel",NVRAM_VAR_INT,	"0"},	/* GAS CB Delay */
	{ "iwnettype",NVRAM_VAR_INT,	"2"},	/* Select Access Network Type */
	{ "hessid",NVRAM_VAR_STRING,		"50:6F:9A:00:11:22"},	/* Interworking HESSID */
	{ "ipv4addr",NVRAM_VAR_INT,	"3"},	/* Select IPV4 Address Type Availability */
	{ "ipv6addr",NVRAM_VAR_INT,	"0"},	/* Select IPV6 Address Type Availability */
	{ "netauthlist",NVRAM_VAR_STRING, "accepttc=+" "httpred=https://tandc-server.wi-fi.org"},	/* Network Authentication Type List */
	{ "venuegrp",NVRAM_VAR_INT,	"2"},	/* Venue Group */
	{ "venuetype",NVRAM_VAR_INT,	"8"},	/* Venue Type  */
	{ "venuelist",NVRAM_VAR_STRING,
	"57692D466920416C6C69616E63650A"
	"3239383920436F7070657220526F61640A"
	"53616E746120436C6172612C2043412039"
	"353035312C2055534121656E677C"
	"57692D4669E88194E79B9FE5AE9EE9AA8CE5AEA40A"
	"E4BA8CE4B99DE585ABE4B99DE5B9B4E5BA93E69F8FE8B7AF0A"
	"E59CA3E5858BE68B89E68B892C20E58AA0E588A9E7A68FE5B0"
	"BCE4BA9A39353035312C20E7BE8EE59BBD21636869"},	/* Venue Name List */
	{ "ouilist",NVRAM_VAR_STRING,		"506F9A:1;001BC504BD:1"},	/* Roaming Consortium List */
	{ "3gpplist",NVRAM_VAR_STRING,	""},	/* 3GPP Cellular Network Information List */
	{ "domainlist",NVRAM_VAR_STRING,	""},	/* Domain Name List */
	{ "realmlist",NVRAM_VAR_STRING, "mail.example.com+0+21=2,4#5,7?""cisco.com+0+21=2,4#5,7?"
	"wi-fi.org+0+21=2,4#5,7;13=5,6?"
	"example.com+0+13=5,6"},	/* NAI Realm List */

        {NULL, NVRAM_VAR_STRING, "0"}
    }
};

/* Local Function declaration */
char *prefix_match(char *name);
#endif /* PASSPOINT_R2_SUPPORT */

char * _nvram_get(const char *name);
int _nvram_set(const char *name, const char *value);
// int _nvram_unset(const char *name);
int _nvram_getall(char *buf, int count);
int _nvram_commit(struct nvram_header *header);
int _nvram_init(void);
void _nvram_exit(void);
int nvram_getall(char *buf, int count);
int _nvram_refresh(const char *name, const char *value);

static int _lock();
static int _unlock();
static int _nvram_lock();
static int _nvram_unlock();
static void* _nvram_mmap_alloc(int size);
static void* _nvram_mmap_free(void *va, int size);

//#define BCMDBG 1

/* Debug-related definition */

#define DBG_NVRAM_SET		0x00000001
#define DBG_NVRAM_GET		0x00000002
#define DBG_NVRAM_GETALL 	0x00000004
#define DBG_NVRAM_UNSET 	0x00000008
#define DBG_NVRAM_COMMIT 	0x00000010
#define DBG_NVRAM_UPDATE 	0x00000020
#define DBG_NVRAM_INFO	 	0x00000040
#define DBG_NVRAM_ERROR 	0x00000080

#ifdef BCMDBG
static int debug_nvram_level =0xfffffff;

#define DBG_SET(fmt, arg...) \
        do { if (debug_nvram_level & DBG_NVRAM_SET) \
                printf("%s@%d: "fmt , __FUNCTION__ , __LINE__, ##arg); } while(0)

#define DBG_GET(fmt, arg...) \
        do { if (debug_nvram_level & DBG_NVRAM_GET) \
                printf("%s@%d: "fmt , __FUNCTION__ , __LINE__,##arg); } while(0)

#define DBG_GETALL(fmt, arg...) \
        do { if (debug_nvram_level & DBG_NVRAM_GETALL) \
                printf("%s@%d: "fmt , __FUNCTION__ , __LINE__,##arg); } while(0)

#define DBG_UNSET(fmt, arg...) \
        do { if (debug_nvram_level & DBG_NVRAM_UNSET) \
                printf("%s@%d: "fmt , __FUNCTION__ , __LINE__,##arg); } while(0)

#define DBG_COMMIT(fmt, arg...) \
        do { if (debug_nvram_level & DBG_NVRAM_COMMIT) \
                printf("%s@%d: "fmt , __FUNCTION__ , __LINE__,##arg); } while(0)

#define DBG_UPDATE(fmt, arg...) \
        do { if (debug_nvram_level & DBG_NVRAM_UPDATE) \
                printf("%s@%d: "fmt , __FUNCTION__ , __LINE__, ##arg); } while(0)

#define DBG_INFO(fmt, arg...) \
        do { if (debug_nvram_level & DBG_NVRAM_INFO) \
                printf("%s@%d: "fmt , __FUNCTION__ , __LINE__, ##arg); } while(0)

#define DBG_ERROR(fmt, arg...) \
        do { if (debug_nvram_level & DBG_NVRAM_ERROR) \
                printf("%s@%d: "fmt , __FUNCTION__ , __LINE__, ##arg); } while(0)

#else
#define DBG_SET(fmt, arg...)
#define DBG_GET(fmt, arg...)
#define DBG_GETALL(fmt, arg...)
#define DBG_UNSET(fmt, arg...)
#define DBG_COMMIT(fmt, arg...)
#define DBG_UPDATE(fmt, arg...)
#define DBG_INFO(fmt, arg...)
#define DBG_ERROR(fmt, arg...)
#endif /* BCMDBG */

#ifdef PASSPOINT_R2_SUPPORT
char *prefix_match(char *name)
{
    int i=0;
    for ( i=0; WL_MATCH_NAMES[i]; i++ ) {
        if(!strncmp(name,WL_MATCH_NAMES[i],strlen(WL_MATCH_NAMES[i]))) {
            break;
        }
    }
    return WL_MATCH_NAMES[i];
}
int is_hspot_var( char *name )
{
	int index=0;
	char *prefix=prefix_match(name);
	if(prefix) {
		char *var_name=hspot_nvram_conf_vars.vars[index++].name;
		name+=strlen(prefix);
		while(var_name) {
            if(!strncmp(name,var_name,strlen(var_name))) {
				return 1;

            }
			var_name=hspot_nvram_conf_vars.vars[index++].name;
		}
	}
	return 0;
}
void hspot_nvram_default(char *prefix,char b_overwrite)
{
    int index=0;
    char *var_value=NULL;
    char temp_name[128];
    t_NVRAM_VAR  var= hspot_nvram_conf_vars.vars[index++];
    while(var.name) {
        sprintf(temp_name,"%s%s",prefix,var.name);
        var_value=nvram_get(temp_name);
        if(b_overwrite || !var_value)
            nvram_set(temp_name,var.value);
        var= hspot_nvram_conf_vars.vars[index++];
    }
    return;
}

int hspot_var_isdefault( char *name )
{

    int index=0;
#ifndef CMWIFI
    char *value;
#endif /* CMWIFI */
    char *prefix=prefix_match(name);
    if(prefix) {
        char *var_name=hspot_nvram_conf_vars.vars[index++].name;
        name+=strlen(prefix);
        while(var_name) {
            if(!strncmp(name,var_name,strlen(var_name))) {
                if(strlen(name)>strlen(var_name)+1) {
                    if( !strcmp(hspot_nvram_conf_vars.vars[index-1].value,name+strlen(var_name)+1)) {
                        return 1;
                    } else {
                        break;
                    }
                }
				else{//nvram parameter is empty .ex:wlx_3gpplist=
					if(!strcmp(hspot_nvram_conf_vars.vars[index-1].value,"")){
						return 1;
					}
				}
            }
            var_name=hspot_nvram_conf_vars.vars[index++].name;
        }
    }
    return 0;
}

#endif /* PASSPOINT_R2_SUPPORT */

/*Check nvram variable and return itsmax  value length*/
static unsigned int check_var(char *name)
{
     int idx =0;
     char short_name[64];
#ifdef NVRAM_PREFIX_PARSE
     int cnt = 0;
#endif /* NVRAM_PREFIX_PARSE */
     DBG_INFO("Check_var name=[%s]\n", name );
     memset(short_name, 0, sizeof(short_name));

#ifdef NVRAM_PREFIX_PARSE
/* Remove the Prefix defined in prefix_tab[]. such as, from wl0_ssid to ssid */
     DBG_INFO ( "prefix_tab cnt=%d", PREFIX_CNT );

     strncpy(short_name, name, sizeof(short_name) );
     for (cnt=0; cnt<PREFIX_CNT; cnt++) {
	 	if (!strncmp(name, prefix_tab[cnt].name, strlen(prefix_tab[cnt].name))) {
			/* Skip the chars between prefix_tab[cnt] and "_" */
			for (idx=strlen(prefix_tab[cnt].name); name[idx] !='\0' && name[idx]!='_'; idx++)
				;
			if (name[idx] == '_')
			        strncpy(short_name, name+idx+1, sizeof(short_name));
	 	}
     }

     DBG_INFO("name=[%s] short_name=[%s]\n", name, short_name );

#else /* NVRAM_PREFIX_PARSE */
     if ( !strncmp(name, "wl_", 3) ) {
        strncpy(short_name, name+3, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
     else if ( !strncmp(name, "wl0_", 4) ) {
     strncpy( short_name, name+4, sizeof(short_name) );
        DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
     else if ( !strncmp(name, "wl1_", 4) ) {
     strncpy( short_name, name+4, sizeof(short_name) );
        DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
#ifdef CMWIFI
     else if ( !strncmp(name, "wl2_", 4) ) {
     strncpy( short_name, name+4, sizeof(short_name) );
        DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
#endif /* CMWIFI */
     else if ( !strncmp(name, "wl0.1_", 6) ) {
        strncpy(short_name, name+6, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
     else if ( !strncmp(name, "wl0.2_", 6) ) {
        strncpy(short_name, name+6, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
     else if ( !strncmp(name, "wl0.3_", 6) ) {
        strncpy(short_name, name+6, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
#ifdef CMWIFI
     else if ( !strncmp(name, "wl0.4_", 6) ) {
        strncpy(short_name, name+6, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
     else if ( !strncmp(name, "wl0.5_", 6) ) {
        strncpy(short_name, name+6, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
     else if ( !strncmp(name, "wl0.6_", 6) ) {
        strncpy(short_name, name+6, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
     else if ( !strncmp(name, "wl0.7_", 6) ) {
        strncpy(short_name, name+6, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
#endif /* CMWIFI */
     else if ( !strncmp(name, "wl1.1_", 6) ) {
        strncpy(short_name, name+6, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
     else if ( !strncmp(name, "wl1.2_", 6) ) {
        strncpy(short_name, name+6, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
     else if ( !strncmp(name, "wl1.3_", 6) ) {
        strncpy(short_name, name+6, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
#ifdef CMWIFI
     else if ( !strncmp(name, "wl1.4_", 6) ) {
        strncpy(short_name, name+6, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
     else if ( !strncmp(name, "wl1.5_", 6) ) {
        strncpy(short_name, name+6, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
     else if ( !strncmp(name, "wl1.6_", 6) ) {
        strncpy(short_name, name+6, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
     else if ( !strncmp(name, "wl1.7_", 6) ) {
        strncpy(short_name, name+6, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
     else if ( !strncmp(name, "wl2.1_", 6) ) {
        strncpy(short_name, name+6, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
     else if ( !strncmp(name, "wl2.2_", 6) ) {
        strncpy(short_name, name+6, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
     else if ( !strncmp(name, "wl2.3_", 6) ) {
        strncpy(short_name, name+6, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
     else if ( !strncmp(name, "wl2.4_", 6) ) {
        strncpy(short_name, name+6, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
     else if ( !strncmp(name, "wl2.5_", 6) ) {
        strncpy(short_name, name+6, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
     else if ( !strncmp(name, "wl2.6_", 6) ) {
        strncpy(short_name, name+6, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
     else if ( !strncmp(name, "wl2.7_", 6) ) {
        strncpy(short_name, name+6, sizeof(short_name));
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
     else if ( !strncmp(name, "toa-sta", 7) ) {
        strncpy(short_name, name, sizeof("toa-sta") - 1);
           DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
     }
#endif /* CMWIFI */
     else {
        strncpy(short_name, name, sizeof(short_name) );
     }
#endif /* NVRAM_PREFIX_PARSE */

     for ( idx=0; idx < VAR_LEN_COUNT && var_len_tab[idx].name[0] !='\0'; idx++ ) {
         if ( !strcmp( var_len_tab[idx].name, short_name) ) {
            DBG_INFO("[%s] Max Len [%d]\n", name, var_len_tab[idx].max_len );
            return var_len_tab[idx].max_len;
         }
     }

     DBG_INFO("[%s] Default Max Len [%d]\n", name, WL_DEFAULT_VALUE_SIZE_MAX );
     return WL_DEFAULT_VALUE_SIZE_MAX;
}

static int writePidFile(void)
{
	FILE *fp_pid = NULL;
	int   pid_file = -1;
	char *buf;
	char *file_buf;
	int   err = 0;
	pid_t pid;

	buf = (char *)malloc(FILE_NAME_SIZE*sizeof(char));
	if (buf == NULL) {
		DBG_ERROR("couldn't alocate buf\n");
		return(-1);
	}
	file_buf = (char *)malloc(FILE_NAME_SIZE*sizeof(char));
	if (file_buf == NULL) {
		DBG_ERROR("couldn't alocate file_buf\n");
		err = -1;
		goto err_exit;
	}
	/*
	 * In order to obtain the name of the pid
	 * we check /proc/<pid>/stat
	 * open if now
	*/
	pid = getpid();
	sprintf(buf, "/proc/%d/cmdline", pid);
	fp_pid=fopen(buf, "r");
	if (fp_pid == NULL) {
		DBG_ERROR("Couldnt open cmdline file in /proc, did it die, quit?\n");
		err = -1;
		goto err_exit;
	}

	/*
	 * Read the first line from the state file
	 * and put it in file_buf
	 */
	fgets(file_buf, FILE_NAME_SIZE, fp_pid);
	memset((void *)pidFileName, '\0', FILE_NAME_SIZE);
	/* create the name of the file /var/<processname>.pid */
	/* Only put the first 127 bytes in, because pidFileName has 128 total */
	snprintf(pidFileName, (FILE_NAME_SIZE-1), "/var/%s.%d", file_buf, pid);
	/* create the process id name file */
	pid_file = open(pidFileName,O_WRONLY|O_CREAT|O_EXCL,0644);
	if (pid_file < 0 && errno == EEXIST) {
		DBG_ERROR("%s already exists\n", pidFileName);
		err = -1;
		goto err_exit;
	} else if (pid_file < 0){
		DBG_ERROR("unexpected error checking lock");
		err = -1;
		goto err_exit;
	}

	err_exit:
	if (buf)
		free(buf);
	if (file_buf)
		free(file_buf);
	if (fp_pid)
		fclose(fp_pid);
	if (pid_file >= 0)
		close(pid_file);
	return err;
}

static int _lock()
{
	int    fd;
	struct stat    buffer;
	struct timeval present;

	fd = open(LOCK_FILE,O_WRONLY|O_CREAT|O_EXCL,0644);
	if (fd < 0 && errno == EEXIST) {
		DBG_INFO("%s is already locked\n",LOCK_FILE);
		/*
		 * Check if the LOCK_FILE exists
		 * if it does, check the time of last modification
		 * If it's older than 15 seconds, remove it and
		 * return 0. If it couldn't create the lock file
		 * for any other reason return 0. In case
		 * of successful creation create a processname.pid file
		 */
		if (stat(LOCK_FILE, &buffer) == 0) {
			gettimeofday(&present, NULL);
			if (present.tv_sec - buffer.st_mtime >= 15) {
				DBG_ERROR("LOCK_FILE older than 15 seconds, remove it\n");
				if (unlink(LOCK_FILE) < 0) {
					DBG_ERROR("cannot remove lock file");
				}
			}
		}

		return 0;
	} else if (fd < 0){
		DBG_ERROR("unexpected error checking lock");
		return 0;
	}
	DBG_INFO(" nvram : %s created\n", LOCK_FILE);
	close(fd);
	if (writePidFile() < 0) {
		DBG_ERROR("Couldn't write PidFile!");
	}
	return 1;
}

static int _unlock()
{
	if (unlink(LOCK_FILE) < 0) {
		DBG_ERROR("cannot remove lock file");
		return 0;
	}
	if (unlink(pidFileName) < 0) {
		DBG_ERROR("cannot remove lock file");
		return 0;
	}
	DBG_INFO(" nvram : %s deleted\n",LOCK_FILE);
	return 1;
}

static int _nvram_lock()
{
	int i=0;

	while (i++ < MAX_LOCK_WAIT) {
		if(_lock())
			return 1;
		else
			usleep(500000);
	}
	return 0;
}
/*nvram file unlock*/
static int _nvram_unlock()
{
	int i=0;

	while (i++ < MAX_LOCK_WAIT) {
		if(_unlock())
			return 1;
		else
			usleep(500000);
	}
	return 0;
}

/*nvrma file memory mapping*/
static void * _nvram_mmap_alloc(int size)
{
	int fd;
	void *va=NULL;

	if((fd = open(NVRAM_FILE, O_CREAT|O_SYNC|O_RDWR, 0644)) < 0) {
		DBG_ERROR(" nvram: file open error");
		return 0;
	}

	ftruncate(fd,size);

	va = mmap(0, size, PROT_READ|PROT_WRITE, MAP_SHARED|MAP_LOCKED, fd, 0);
	if(va == ((caddr_t) - 1)) {
		DBG_ERROR(" nvram: mmap errorr");
      close(fd);
		return 0;
	}
	DBG_INFO("va obtained=0x%x\n",(uint32)va);
	DBG_INFO("va %d bytes\n",((struct nvram_header*)va)->len);
	close(fd);
	return va;

}

/*Release nvrma file memory mapping*/
static void * _nvram_mmap_free(void *va, int size)
{
	int fd;

	if((fd = open(NVRAM_FILE, O_SYNC|O_RDWR, 0644)) < 0) {
		perror(" nvram: _nvram_mmap_free file open error");
		return 0;
	}
	/*flush*/
	DBG_INFO("close file with %d bytes\n",((struct nvram_header*)va)->len);
	ftruncate(fd,((struct nvram_header*)va)->len);
	msync((caddr_t)va, ((struct nvram_header*)va)->len,MS_SYNC);
	munmap((caddr_t)va, size);
	close(fd);
	return NULL;
}

static int _nvram_read(void *buf)
{
        uint32 *src, *dst;
        uint i;
	int ret=0;

        if (!nv_header.magic)
                return -19; /* -ENODEV */

        src = (uint32 *) &nv_header;
        dst = (uint32 *) buf;

	if(((struct nvram_header *)dst)->magic == NVRAM_MAGIC && ((struct nvram_header *)dst)->len != sizeof(struct nvram_header)){
		/* nvram exists */
		DBG_INFO("nvram exist, len=%d\n",nv_header.len);
		nv_header.len = ((struct nvram_header *)dst)->len;
             if(nv_header.config_refresh != ((struct nvram_header *)dst)->config_refresh){
			DBG_INFO("revision changed=%d\n",nv_header.config_refresh);
			ret = 0; //1; /*need merge*/
		}else{
			DBG_INFO("revision NOT changed=%d\n",nv_header.config_refresh);
			ret = 0; //2; /*no change*/
		}
	}else {
		/* nvram is empty */
		DBG_INFO("nvram empty\n");
		nv_header.len = sizeof(struct nvram_header);
		nv_header.config_refresh = mypid; //put pid here to specify who write nvram last
	        for (i = 0; i < sizeof(struct nvram_header); i += 4)
        	        *dst++ = *src++;

        	for (; i < nv_header.len && i < NVRAM_SPACE; i += 4) {
                	*dst++ = ltoh32(*src++);
		}
		ret = 0;
	}

        return ret;
}

/*Tuple allocation*/
static struct nvram_tuple * _nvram_realloc(struct nvram_tuple *t, const char *name, const char *value)
{
    int len;

    len = check_var( (char *)name );  // return the max value size

        if (!(t = _MALLOC_(sizeof(struct nvram_tuple) + strlen(name) + 1 + len + 1))) {
        DBG_ERROR ( "malloc failed\n");
                return NULL;

    }

    memset( &t[1], 0, strlen(name)+1+len+1 );
    /* Copy name and value to tuple*/
    t->name = (char *) &t[1];
    strcpy(t->name, name);
    t->value = t->name + strlen(name) + 1;

    /* Here: Check value size not larger than sizeof(value) */
    if ( value && strlen(value) > len ) {
        DBG_ERROR("%s@%d %s is too large than allocated size[%d]\n", __FUNCTION__, __LINE__, value, len );
        strncpy(t->value, value, len);
    }
    else
        strcpy(t->value, value?:"");

    return t;
}

/*Tuple free */
static void _nvram_free(struct nvram_tuple *t)
{
	if (t) {
        	_MFREE_(t, sizeof(struct nvram_tuple) + strlen(t->name) + 1 + check_var( (char *)name ) + 1);
	}
}

/* Free all tuples. Should be locked. */
static void nvram_free(void)
{
	uint i;
	struct nvram_tuple *t, *next;

	DBG_INFO("nvram_free:hashtable, ");
	/* Free hash table */
	for (i = 0; i < ARRAYSIZE(nvram_hash); i++) {
		for (t = nvram_hash[i]; t; t = next) {
			next = t->next;
			_nvram_free(t);
		}
		nvram_hash[i] = NULL;
	}
}

/* hash Function*/
static INLINE uint hash(const char *s)
{
	uint hash = 0;

	while (*s) {
		hash = 31 * hash + *s++;
	}

	return hash;
}

/* (Re)initialize the hash table. */
static int nvram_rehash(struct nvram_header *header)
{
	char *name, *value, *end, *eq;

	/* Parse and set "name=value\0 ... \0\0" */
	name = (char *) &header[1];
	end = (char *) header + NVRAM_SPACE - 2;
	end[0] = end[1] = '\0';
	for (; *name; name = value + strlen(value) + 1) {
		if (!(eq = strchr(name, '=')))
			break;
		*eq = '\0';
		value = eq + 1;
		_nvram_set(name, value);
		*eq = '=';
	}

	return 0;
}

/* (Re) merge the hash table. */
/* For conflict items, use the one in hash table, not from nvram. */
static int _nvram_update(struct nvram_header *header)
{
	char *name, *value, *end, *eq;

       DBG_UPDATE("_nvram_update: revision=%d mypid=%d\n", header->config_refresh, mypid);

	if(  header->config_refresh == mypid ){		/*nothing changed*/
		DBG_UPDATE("nothing to update revision=%d\n", mypid);
		return 0;
	}

	/* read nvram and Parse/Set "name=value\0 ... \0\0" */
	name = (char *) &header[1];
	end = (char *) header + NVRAM_SPACE - 2;
	end[0] = end[1] = '\0';
	for (; *name; name = value + strlen(value) + 1) {
		if (!(eq = strchr(name, '=')))
			break;
		*eq = '\0';
		value= eq + 1;

		/*Put tuple to hash table*/
		_nvram_set(name, value);
		*eq = '=';
	}
/*
Update revision.
System is very busy without this patch, because nvram_get doesn't update the revision.
It causes hash table to be updated every nvram_get.
*/
#ifdef CMWIFI
	_nvram_commit(header);
#endif /* CMWIFI */
	return 0;
}

/* Get the value of an NVRAM variable from harsh table. */
char * _nvram_get(const char *name)
{
	uint i;
	struct nvram_tuple *t; //, *next;
	char *value= NULL;

	if (!name)
		return NULL;

	/* Hash the name */
	i = hash(name) % ARRAYSIZE(nvram_hash);

	/* Find the associated tuple in the hash table */
	for (t = nvram_hash[i]; t && strcmp(t->name, name); t = t->next) {
		;
	}

	value = t ? t->value : NULL;

	if ( value && !strncmp(value, "*DEL*", 5 ) ) // check if this is the deleted var
	{
		value = NULL;
	}

	return value;
}

/* Set the value to harsh table */
int _nvram_set(const char *name, const char *value)
{
	uint i;
	int len;
	struct nvram_tuple *t, *u, **prev;

	DBG_SET("<== _nvram_set [%s]=[%s]\n", name, value?:"NULL");
	/* Hash the name */
	i = hash(name) % ARRAYSIZE(nvram_hash);

	/* Find the associated tuple in the hash table */
	for (prev = &nvram_hash[i], t = *prev; t && strcmp(t->name, name); prev = &t->next, t = *prev) {
		;
	}

	if ( t != NULL && !strcmp(t->name, name) ) { //found the tuple
		      DBG_SET("<== _nvram_set Found [%s]\n", name );
		len = check_var( (char *)name );  // return the max value size

		/* Here: Check value size not larger than sizeof(value) */
		if ( value && strlen(value) > len ) {
			DBG_ERROR("%s@%d %s is too large than allocated size[%d]\n", __FUNCTION__, __LINE__, value, len );
			strncpy(t->value, value, len);
		}
		else
			strcpy( t->value, value?:"" );
	}
	else { // this is a new tuple
	      DBG_SET("<== _nvram_set Not Found [%s]\n", name );
		if (!(u = _nvram_realloc(t, name, value))) {
			DBG_ERROR("no memory\n");
			return -12; /* -ENOMEM */
		}
		DBG_SET("after _nvram_realloc u=%x\n", (uint32)u);

		/* Add new tuple to the hash table */
		u->next = nvram_hash[i];
		nvram_hash[i] = u;
	}
	return 0;
}

/* Get all NVRAM variables from harsh table. */
int _nvram_getall(char *buf, int count)
{
	uint i;
	struct nvram_tuple *t;
	int len = 0;

	bzero(buf, count);

	/* Write name=value\0 ... \0\0 */
	for (i = 0; i < ARRAYSIZE(nvram_hash); i++) {
		for (t = nvram_hash[i]; t; t = t->next) {
			if ((count - len) > (strlen(t->name) + 1 + strlen(t->value) + 1))
				len += sprintf(buf + len, "%s=%s", t->name, t->value) + 1;
			else
				break;
		}
	}

	return 0;
}

/* Regenerate NVRAM. */
int _nvram_commit(struct nvram_header *header)
{
	char *ptr, *end;
	int i;
	struct nvram_tuple *t;

	/* Regenerate header */
	header->magic = NVRAM_MAGIC;

	/* Clear data area */
	ptr = (char *) header + sizeof(struct nvram_header);
	bzero(ptr, NVRAM_SPACE - sizeof(struct nvram_header));

	/* Leave space for a double NUL at the end */
	end = (char *) header + NVRAM_SPACE - 2;

	/* Write out all tuples */
	for (i = 0; i < ARRAYSIZE(nvram_hash); i++) {
		for (t = nvram_hash[i]; t; t = t->next) {
			if ((ptr + strlen(t->name) + 1 + strlen(t->value) + 1) > end)
				break;
			ptr += sprintf(ptr, "%s=%s", t->name, t->value) + 1;
			DBG_COMMIT("_nvram_commit writing %s=%s \n", t->name, t->value);
		}
	}

	/* End with a double NUL */
	ptr += 2;

	/* Set new length */
	header->len = ROUNDUP(ptr - (char *) header, 4);

	/* Set new revision, steal config_refresh for indication  */
	header->config_refresh= mypid; //(++nv_header.config_refresh);
	DBG_COMMIT("new revision=%d\n",mypid );
	DBG_COMMIT("header->len=%d\n",header->len);

	return i;

}

/* Initialize hash table. */
int _nvram_init(void)
{
	struct nvram_header *header;
	int ret;
	char cp_command[100];
	/* If /data/nvram exists and /var/nvram does not exist => first time init, copy the persistant nvram to /var */
	if ((access(NVRAM_FILE_FLASH, F_OK) != -1) && (access(NVRAM_FILE, F_OK) == -1)){
		sprintf(cp_command, "cp %s %s", NVRAM_FILE_FLASH, NVRAM_FILE);
		system(cp_command);
	}

	if (!(header = (struct nvram_header *) _nvram_mmap_alloc(NVRAM_SPACE))) {
		DBG_ERROR("nvram_init: out of memory\n");

		return -12; /* -ENOMEM */
	}

	if ((ret = _nvram_read(header)) == 0 &&
	    header->magic == NVRAM_MAGIC){
	    	/*empty*/
		nvram_rehash(header);
	}

	_nvram_mmap_free(header, NVRAM_SPACE);

	nvram_inited=1;
	mypid = getpid();
	return ret;
}

/* Free hash table. */
void _nvram_exit(void)
{
	nvram_free();
}

void nvram_uninit(void)
{
    if(!_nvram_lock())
	    return;
    _nvram_exit();
    _nvram_unlock();
    return;
}
#endif /* DSLCPE_WLCSM_EXT */

extern char *__progname;                    /* The application name */

/* Load the nvram in "name=value\n" format from a text file */
#define DEF_NVRAM_TEXT_FILE			"/usr/local/etc/wlan/default_nvram.txt"

int
nvram_load_text_file(char *filename)
{
	char *name, *val;
	FILE *fp;
	char pair[WLCSM_NAMEVALUEPAIR_MAX];

	if (filename == NULL) {
		filename = DEF_NVRAM_TEXT_FILE;
	}

	fp = fopen(filename, "r");
	if (fp == NULL) {
		fprintf(stderr, "%s: open file %s error\n", __FUNCTION__, filename);
		return -1;
	}

	while (fgets(pair, sizeof(pair), fp)) {
		name = pair;

		/* Skip leading ' ', '\t', '\r'  and '\n' */
		while (*name == ' ' || *name == '\t' || *name == '\r' || *name == '\n')
			name++;

		/* Ignore empty line or comment */
		if (*name == '\0' || *name == '#')
			continue;

		/* Treat '\r' just like '\n' as string termination */
		val = strchr(name, '\r');
		if (val)
			*val = '\0';
		val = strchr(name, '\n');
		if (val)
			*val = '\0';

		/* Find the value, which contains all chars after "=" */
		val = strchr(name, '=');
		if (val) {
			*val++ = '\0';
			nvram_set(name, val);
		} else {
			fprintf(stderr, "%s: Invalid nvram [%s]\n", __FUNCTION__, pair);
		}
	}
	fclose(fp);
	return 0;
}

/* Save the nvram data in the "LENname=value" format */
static int
nvram_save_data_file(char *filename, int encrypt)
{
	FILE *fp;
	int lfd, total = 0;
	unsigned int outputLen;
	char *buf, *buf_tmp, *name, *pOutput_buf = NULL;
	char pair[MAX_NVRAM_PAIR_SIZE];

	/* Acquire the temp file lock */
	lfd = open(DEF_TMP_NVRAM_LOCK_FILE, O_RDONLY | O_CREAT | O_CLOEXEC, S_IRUSR | S_IRGRP | S_IROTH);
	/* Calling open might fail(EPERM) with O_CREAT if user is root and the file owned by non-root.
	 * Retry without O_CREAT before reporting failure. */
	if (lfd < 0) {
		lfd = open(DEF_TMP_NVRAM_LOCK_FILE, O_RDONLY | O_CLOEXEC);
	}

	if (lfd < 0) {
		fprintf(stderr, "%s: \"%s\" failed to open %s!\n",
			__FUNCTION__, __progname, DEF_TMP_NVRAM_LOCK_FILE);
		return -1;
	}
	if (flock(lfd, LOCK_EX) < 0) {
		fprintf(stderr, "%s: \"%s\" failed to lock %s!\n",
			__FUNCTION__, __progname, DEF_TMP_NVRAM_LOCK_FILE);
		return -2;
	} else {
		fprintf(stderr, "%s: \"%s\" locks %s!\n",
			__FUNCTION__, __progname, DEF_TMP_NVRAM_LOCK_FILE);
	}

	buf = malloc(MAX_NVRAM_SPACE);
	buf_tmp = malloc(MAX_NVRAM_SPACE);
	if ((buf == NULL) || (buf_tmp == NULL)) {
		if (buf)
			free(buf);
		if (buf_tmp)
			free(buf_tmp);
		fprintf(stderr, "%s: \"%s\" unlocks %s!\n",
			__FUNCTION__, __progname, DEF_TMP_NVRAM_LOCK_FILE);
		flock(lfd, LOCK_UN);
		close(lfd);
		fprintf(stderr, "%s: buf alloc failed!\n", __FUNCTION__);
		return -3;
	}

	memset(buf_tmp, 0, MAX_NVRAM_SPACE);
	if (nvram_getall(buf_tmp, MAX_NVRAM_SPACE) != WLCSM_SUCCESS) {
		free(buf);
		free(buf_tmp);
		fprintf(stderr, "%s: \"%s\" unlocks %s!\n",
			__FUNCTION__, __progname, DEF_TMP_NVRAM_LOCK_FILE);
		flock(lfd, LOCK_UN);
		close(lfd);
		fprintf(stderr, "%s: nvram_getall() failed!\n", __FUNCTION__);
		return -4;
	}

	memset(buf, 0, MAX_NVRAM_SPACE);
	strcat(buf, "FFFF");
	total += strlen("FFFF");
	for (name = buf_tmp; *name; name += strlen(name) + 1) {
		/* Convert "nvram=value" to "LENname=value" format */
		total += snprintf(pair, sizeof(pair), "%03X%s", strlen(name), name);
		if (total >= MAX_NVRAM_SPACE)
			break;
		strcat(buf, pair);
	}
	free(buf_tmp);
	if (total >= MAX_NVRAM_SPACE) {
		free(buf);
		fprintf(stderr, "%s: \"%s\" unlocks %s!\n",
			__FUNCTION__, __progname, DEF_TMP_NVRAM_LOCK_FILE);
		flock(lfd, LOCK_UN);
		close(lfd);
		fprintf(stderr, "%s: total %d > max nvram %d size!\n",
			__FUNCTION__, total, MAX_NVRAM_SPACE);
		return -5;
	}

	pOutput_buf = buf;
	outputLen = strlen(buf);
#ifdef RDKB_NVRAM_ENC
	if (encrypt) {
		if (NvramSecurityEncryptBuffer(buf, outputLen, &pOutput_buf, &outputLen) != 0) {
			free(buf);
			fprintf(stderr, "%s: \"%s\" unlocks %s!\n",
				__FUNCTION__, __progname, DEF_TMP_NVRAM_LOCK_FILE);
			flock(lfd, LOCK_UN);
			close(lfd);
			fprintf(stderr, "%s: NvramSecurityEncryptBuffer failed!\n", __FUNCTION__);
			return -6;
		}
		free(buf);
	}
#endif /* RDKB_NVRAM_ENC */

	if (filename == NULL) {
		filename = DEF_DATA_NVRAM_FILE;
	}
	fp = fopen(DEF_DATA_NVRAM_TMP_FILE, "w");
	if (fp != NULL) {
		/* fprintf(stderr,"%s:%d Save /data/nvram len[%d] \n",__FUNCTION__,__LINE__,outputLen); */
		fwrite(pOutput_buf, 1, outputLen, fp);
		fclose(fp);
	}
	/* Rename the current filename to DEF_DATA_NVRAM_BAK_FILE */
	if (rename(filename, DEF_DATA_NVRAM_BAK_FILE) < 0) {
		fprintf(stderr, "%s: Fail to rename %s to %s.\n",
			__FUNCTION__, filename, DEF_DATA_NVRAM_BAK_FILE);
	}

	/* Rename the current DEF_DATA_NVRAM_TMP_FILE to current filename */
	if (rename(DEF_DATA_NVRAM_TMP_FILE, filename) < 0) {
		fprintf(stderr, "%s: Fail to rename %s to %s.\n",
			__FUNCTION__, DEF_DATA_NVRAM_TMP_FILE, filename);
	}
	sync();

	/* Free the buffer */
	free(pOutput_buf);

	fprintf(stderr, "%s: \"%s\" unlocks %s!\n",
		__FUNCTION__, __progname, DEF_TMP_NVRAM_LOCK_FILE);
	flock(lfd, LOCK_UN);
	close(lfd);
	return 0;
}

int
nvram_force_commit(void)
{
	/* Always commit regardless of nvram_set_count */
	if (nvram_save_data_file(NULL, NVRAM_ENCRYPT) < 0) {
		fprintf(stderr, "%s: nvram_save_data_file() failed!\n", __FUNCTION__);
		return -1;
	}

	nvram_set_count_clear();	/* Clear only upon success */
	return 0;
}

/* Global Functions */
int
nvram_commit(void)
{
#if defined(UNFNVRAM) || defined(PHASE1_SEPARATE_NVRAM)
	if (nvram_kcommit_reqd() <= 0) {
		nvram_set_count_clear();
		return 0;
	}

	if (nvram_force_commit() < 0) {
		fprintf(stderr, "%s: failed!\n", __FUNCTION__);
		return -1;
	}

	nvram_kcommit_reqd_clear();
	return 0;
#elif defined(DSLCPE_WLCSM_EXT)
	return wlcsm_nvram_commit();
#else
	/* Copy the nvram to persistant memory on nvram commit */
	char cp_command[100];
	sprintf(cp_command, "cp %s %s", NVRAM_FILE, NVRAM_FILE_FLASH);
	system(cp_command);
	return 0;
#endif /* DSLCPE_WLCSM_EXT */
}

#ifdef UNFNVRAM
/* Rename the original netlink_ functions in unfnvram to avoid potential duplicate symbols in other libs */
#define RENAME(n)			unfnvram_##n

#define netlink_init			RENAME(netlink_init)
#define netlink_deinit			RENAME(netlink_deinit)
#define netlink_free			RENAME(netlink_free)
#define netlink_send_mesg		RENAME(netlink_send_mesg)
#define netlink_recv_mesg		RENAME(netlink_recv_mesg)
#define netlink_send_recv_mesg		RENAME(netlink_send_recv_mesg)
#define netlink_lock			RENAME(netlink_lock)
#define netlink_unlock			RENAME(netlink_unlock)

/* From nvram_netlink.h in unfnvram */
extern int netlink_init(void);
extern void netlink_deinit(void);
extern int netlink_send_mesg(int msg_type, char *buf, int len);
extern t_WLCSM_MSG_HDR *netlink_recv_mesg(char *to_buf);
extern int netlink_send_recv_mesg(int msg_type, char *ibuf, int ilen, char *obuf, int *olen);
extern void netlink_lock(void);
extern void netlink_unlock(void);
#else
extern int wlcsm_netlink_send_mesg(int msg_type, char *buf, int len);
extern t_WLCSM_MSG_HDR *wlcsm_mngr_recv_mesg(char *buf);

#define netlink_send_mesg			wlcsm_netlink_send_mesg
#define netlink_recv_mesg			wlcsm_mngr_recv_mesg
#define netlink_lock()
#define netlink_unlock()
#endif /* UNFNVRAM */

#ifdef UNFNVRAM
/* From nvram_api_nonCms.c in unfnvram */
static char *_nvram_kget(const char *name, int use_hash)
{
    int ret = -1;
    char value[MAX_NVRAM_VALUE_SIZE]={0};
    char *result = NULL;

    /* retrieve from RB-tree in kernel */
    ret = common_nvram_kernel_get(name, (char *)&value, sizeof(value));

    if (ret == 0)
    {
        if (use_hash)
        {
            nvram_hash_init();
            result = nvram_hash_get(name);
            if ((result == NULL) || (strcmp(result, (char *)&value) != 0))
            {
                nvram_hash_update(name, (char *)&value);
                result = nvram_hash_get(name);
            }
        }
        else
        {
            result = strdup((char *)&value);
        }
    }
    return result;
}

/* Check with the wlcsm in the kernel space whether any nvram variable has been changed */
int
nvram_kcommit_reqd(void)
{
	int commit_reqd = 0, len = sizeof(commit_reqd);
	int msg_type = WLCSM_MSG_NVRAM_COMMIT_REQD;

	if (netlink_send_recv_mesg(msg_type, NULL, 0, (char *)&commit_reqd, &len) != 0) {
		fprintf(stderr, "%s: failed to get commit reqd!\n", __FUNCTION__);
	}
	return commit_reqd;
}

/* Clear the commit required status in the wlcsm in kernel. */
int
nvram_kcommit_reqd_clear(void)
{
	int msg_type = WLCSM_MSG_NVRAM_COMMIT_REQD_CLEAR;
	int len = 0;

	if (netlink_send_recv_mesg(msg_type, NULL, 0, NULL, &len) != 0) {
		fprintf(stderr, "%s: failed to get commit reqd!\n", __FUNCTION__);
	}
	return 0;
}
#else
int
nvram_kcommit_reqd(void)
{
	int commit_reqd = 0;
	t_WLCSM_MSG_HDR *hdr;
	char temp_buf[m_MAX_BUF_SIZE];

	if (netlink_send_mesg(WLCSM_MSG_NVRAM_COMMIT_REQD, NULL, 0) != 0) {
		fprintf(stderr, "%s: failed to get commit reqd!\n", __FUNCTION__);
		return -1;
	}

	hdr = netlink_recv_mesg(temp_buf);
	if (hdr && hdr->type == WLCSM_MSG_NVRAM_COMMIT_REQD) {
		commit_reqd = *(int *)(hdr + 1);
	}
	return commit_reqd;
}

/* Clear the commit required status in the wlcsm in kernel. */
int
nvram_kcommit_reqd_clear(void)
{
	if (netlink_send_mesg(WLCSM_MSG_NVRAM_COMMIT_REQD_CLEAR, NULL, 0) != 0) {
		fprintf(stderr, "%s: failed to clear commit reqd!\n", __FUNCTION__);
		return -1;
	}
	return 0;
}

#endif /* UNFNVRAM */

char *nvram_get(const char *name)
{
#ifdef UNFNVRAM
	return _nvram_kget(name, TRUE);
#elif defined(DSLCPE_WLCSM_EXT)
	return wlcsm_nvram_get((char *)name);
#else
	char *ret=NULL;
	struct nvram_header *header;

	DBG_GET("==>nvram_get\n");

	if (!_nvram_lock())
		goto fail_get;

	if (!nvram_inited) {
		_nvram_init();
	} else {
		if (!(header = (struct nvram_header *) _nvram_mmap_alloc(NVRAM_SPACE))) {
			DBG_ERROR("nvram_commit: out of memory\n");
			_nvram_unlock();
			goto fail_get;
		}
		_nvram_update(header);
		_nvram_mmap_free(header, NVRAM_SPACE);
        }

	ret = _nvram_get(name);

	_nvram_unlock();

	DBG_GET("%s=%s\n",name, ret);
	DBG_GET("<==nvram_get\n");

	return ret;
 fail_get:
	return (char*)NULL;
#endif /* DSLCPE_WLCSM_EXT */
}

#define VALIDATE_BIT(bit, ret) do { if ((bit < 0) || (bit > 31)) return (ret); } while (0)

#define CODE_BUFF	16
#define HEX_BASE	16

char *
nvram_get_bitflag(const char *name, const int bit)
{
	VALIDATE_BIT(bit, NULL);
	char *ptr = nvram_get(name);
	unsigned long nvramvalue = 0;
	unsigned long bitflagvalue = 1;

	if (ptr) {
		bitflagvalue = bitflagvalue << bit;
		nvramvalue = strtoul(ptr, NULL, HEX_BASE);
		if (nvramvalue) {
			nvramvalue = nvramvalue & bitflagvalue;
		}
	}
	return ptr ? (nvramvalue ? "1" : "0") : NULL;
}

int
nvram_set_bitflag(const char *name, const int bit, const int value)
{
	VALIDATE_BIT(bit, -1);
	char nvram_val[CODE_BUFF];
	char *ptr = nvram_get(name);
	unsigned long nvramvalue = 0;
	unsigned long bitflagvalue = 1;

	memset(nvram_val, 0, sizeof(nvram_val));

	if (ptr) {
		bitflagvalue = bitflagvalue << bit;
		nvramvalue = strtoul(ptr, NULL, HEX_BASE);
		if (value) {
			nvramvalue |= bitflagvalue;
		} else {
			nvramvalue &= (~bitflagvalue);
		}
	}
	snprintf(nvram_val, sizeof(nvram_val)-1, "%lx", nvramvalue);
	return nvram_set(name, nvram_val);
}

#ifdef UNFNVRAM
int
_nvram_kset(const char *name, const char *value)
{
	int ret = common_nvram_kernel_set(name, value);

	if (ret == 0) {
		nvram_set_count_inc();
	} else
		fprintf(stderr, "%s: common_nvram_kernel_set() failed!\n", __FUNCTION__);
	return ret;
}
#endif /* UNFNVRAM */

/* Nvram variable set. */
extern int nvram_set_validate(const char *name,const char *value);
int nvram_set_novalidation(const char *name, const char *value);
int nvram_set(const char *name, const char *value) {
	nvram_set_validate(name, value);
	return nvram_set_novalidation(name, value);
}

int
nvram_set_novalidation(const char *name, const char *value)
{
#ifdef UNFNVRAM
	return _nvram_kset(name, value);
#elif defined(DSLCPE_WLCSM_EXT)
	return wlcsm_nvram_set((char *)name, (char *)value);
#else
	int ret=0;
	struct nvram_header *header;

	DBG_SET("===>nvram_set[%s]=[%s]\n", name, value?value:"NULL");

	if(!_nvram_lock()) {
		DBG_SET("lock failure");
		ret = -1;
		goto fail_set;
	}

	if(!nvram_inited){
		if (!(header = (struct nvram_header *) _nvram_mmap_alloc(NVRAM_SPACE))) {
			DBG_ERROR("nvram_init: out of memory\n");
			_nvram_unlock();
			return -12; /* -ENOMEM */
		}

		if ((ret = _nvram_read(header)) == 0 &&  header->magic == NVRAM_MAGIC){
				nvram_rehash(header);
		}

  	       ret=_nvram_set(name,value?:"");
		/*Do sync with with nvram*/
             ret = _nvram_commit(header);
      	      _nvram_mmap_free(header, NVRAM_SPACE);

		nvram_inited=1;
		mypid = getpid();
	}
	else {
        	if (!(header = (struct nvram_header *) _nvram_mmap_alloc(NVRAM_SPACE))) {
                	DBG_ERROR("nvram_commit: out of memory\n");
			ret = -1;
					_nvram_unlock();
                	goto fail_set;
        	}
        	_nvram_update(header);
   	      ret=_nvram_set(name,value?:"");

		/* Do sync with with nvram */
#ifdef CMWIFI
		_nvram_commit(header);
#else
		ret = _nvram_commit(header);
#endif /* CMWIFI */
		_nvram_mmap_free(header, NVRAM_SPACE);
	}
	_nvram_unlock();

fail_set:
	DBG_SET("<==nvram_set\n");
#ifdef CMWIFI
	return ret;
#else
        return -1;
#endif /* CMWIFI */
#endif /* DSLCPE_WLCSM_EXT */

}

#ifdef OLD_GETALL
int
_nvram_kgetall(char *buf, int count)
{
	int ret = -1, len = 0;
	t_WLCSM_MSG_HDR *hdr;
	char lenstr[8], temp_buf[m_MAX_BUF_SIZE];

	memset(buf, '\0', count);
	sprintf(lenstr, "%d", count);
	netlink_lock();
	if (netlink_send_mesg(WLCSM_MSG_NVRAM_GETALL, lenstr, strlen(lenstr) + 1) != 0) {
		fprintf(stderr, "%s: error in netlink_send_mesg!\n", __FUNCTION__);
		netlink_unlock();
		return ret;
	}

	while (1) {
		hdr = netlink_recv_mesg(temp_buf);

		if (hdr == NULL) {
			fprintf(stderr, "%s: netlink_recv_mesg() failed!\n", __FUNCTION__);
			break;

		}
		if (hdr->len == 0 || hdr->type == WLCSM_MSG_NVRAM_GETALL_ERR) {
			fprintf(stderr, "%s: error in len %d type %d!\n",
				__FUNCTION__, hdr->len, hdr->type);
			break;
		}
		if ((hdr->type == WLCSM_MSG_NVRAM_GETALL) ||
		     hdr->type == WLCSM_MSG_NVRAM_GETALL_DONE) {
			if ((count - len) > hdr->len) {
				memcpy(buf, (char *)(hdr + 1), hdr->len);
				buf += hdr->len;
				len += hdr->len;
			} else  {
				ret = WLCSM_SUCCESS;
				break;
			}

			if (hdr->type == WLCSM_MSG_NVRAM_GETALL_DONE) {
				ret = WLCSM_SUCCESS;
				break;
			}
		}
	}
	netlink_unlock();
	return ret;
}
#endif /* OLD_GETALL */

int nvram_getall(char *buf, int count)
{
#ifdef UNFNVRAM
#ifdef OLD_GETALL
	return _nvram_kgetall(buf, count);
#else
	return common_nvram_kernel_getall(buf, count);
#endif /* OLD_GETALL */
#elif defined(DSLCPE_WLCSM_EXT)
	return wlcsm_nvram_getall(buf,count);
#else
	int ret;
	struct nvram_header *header;

	DBG_GETALL("==>nvram_getall\n");
	if(!_nvram_lock())
		goto fail_getall;

	if (!nvram_inited) {
		_nvram_init();
	} else {
		if (!(header = (struct nvram_header *) _nvram_mmap_alloc(NVRAM_SPACE))) {
			DBG_ERROR("nvram_commit: out of memory\n");
			_nvram_unlock();
			goto fail_getall;
		}

		_nvram_update(header);
		_nvram_mmap_free(header, NVRAM_SPACE);
	}

	ret = _nvram_getall(buf, count);

	_nvram_unlock();

	DBG_GETALL("<==nvram_getall\n");
	return ret;

fail_getall:
	return -1;
#endif /* DSLCPE_WLCSM_EXT */
}

#ifdef UNFNVRAM
int
_nvram_kunset(char *name)
{
	int ret, buflen = strlen(name) + 1;
	char *buf = (char *)malloc(buflen);

	if (buf == NULL) {
		return WLCSM_GEN_ERR;
	}

	strcpy(buf, name);

	netlink_lock();
	ret = netlink_send_mesg(WLCSM_MSG_NVRAM_UNSET, (char *)buf, buflen);
	if (ret == WLCSM_SUCCESS) {
		char temp_buf[m_MAX_BUF_SIZE];
		t_WLCSM_MSG_HDR *hdr = netlink_recv_mesg(temp_buf);

		if (hdr != NULL && hdr->type == WLCSM_MSG_NVRAM_UNSET) {
			WLCSM_TRACE(WLCSM_TRACE_LOG, "%s/%s: nvram unset %s successful\n",
				__progname, __FUNCTION__, name);
			nvram_hash_unset(name);
			nvram_set_count_inc(); /* Count any changes, including unset */
		}
	}
	free(buf);
	netlink_unlock();
	return ret;
}
#endif /* UNFNVRAM */

int nvram_unset(const char *name)
{
#ifdef UNFNVRAM
	return _nvram_kunset((char *)name);
#elif defined(DSLCPE_WLCSM_EXT)
	return wlcsm_nvram_unset((char *)name);
#else
	int ret;

	DBG_UNSET("==>nvram_unset\n");
	/* nvram_unset just set a delete tag (*DEL*). No really deleted, to keep the hash table sequence*/
	ret = nvram_set( name, "*DEL*");
	DBG_UNSET("<==nvram_unset\n");
	return ret;
#endif /* DSLCPE_WLCSM_EXT */
}

void nvram_erase()
{
#ifndef DSLCPE_WLCSM_EXT
	printf("Erasing nvram ...\n");
	if (access(NVRAM_FILE_FLASH, F_OK) != -1 &&
		unlink(NVRAM_FILE_FLASH) < 0) {
		printf("*** Failed to delete file %s. Error: %s\n",
				NVRAM_FILE_FLASH, strerror(errno));
	}
#endif /* DSLCPE_WLCSM_EXT */
}

void __attribute__((constructor))
_libnvram_init(void)
{
#ifdef UNFNVRAM
	if (netlink_init() != 0)
		printf("%s: pid %d %s failed!\n", __progname, getpid(), __FUNCTION__);
#endif /* UNFNVRAM */
}

void __attribute__((destructor))
_libnvram_fini(void)
{
#ifdef UNFNVRAM
	netlink_deinit();
#endif /* UNFNVRAM */
}
