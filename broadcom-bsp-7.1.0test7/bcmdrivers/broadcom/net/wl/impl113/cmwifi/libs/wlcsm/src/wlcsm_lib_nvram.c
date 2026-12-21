/*
 * Wlcsm library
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
 * $Id: $
 *
 */

/**
 *	@file	 wlcsm_lib_nvram.c
 *	@brief	 wlcsm nvram related functions
 *
 *	wlcsm nvram acts as middleware between user application and
 *	nvram storage in kernel.Nvram item value change is closely
 *	monitored in a seperated thread and broadcasted to user applications
 *	which are using nvram middleware. User application register its hook
 *	to respond to nvram varibble changes.It is Application's sole responsibility
 *	to react to the change.Nvram middle ware has no knowldge of App's intersts.
 *
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <asm/types.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <bcmnvram.h>
#include <linux/netlink.h>
#include <linux/in.h>
#include <linux/if.h>
#include <errno.h>
#include  <pthread.h>
#include <sys/time.h>
#include  <sys/prctl.h>
#include  <stdarg.h>
#include "wlcsm_linux.h"
#include "wlcsm_lib_api.h"
#include "wlcsm_lib_netlink.h"
#include "wlcsm_lib_nvram.h"
#ifdef WLCSM_DEBUG
unsigned int g_WLCSM_TRACE_LEVEL=1;
#endif

extern char *__progname;			/* The application name */
#define NVRAM_UNSET_FREE_TUPLE		1	/* Free the tuple instead of setting to "*DEL*" */
#define WLCSM_NVRAM_TLS_POOL_SIZE	4	/* Number of rotating thread-local return buffers
						 *in wlcsm_nvram_get()
						*/

#define f_WLCSM_FIND_LOCAL_NVRAM(name,tuple,index) \
	do { \
		int i=_hash(name);\
		*(index)=i;\
		for(tuple=wlcsm_local_nvram_hash[i];tuple&&strcmp(tuple->name,name);tuple=tuple->next) { } \
	} while(0)

#define ROOM_AVAILABLE(p,n,v) (strlen(v)<=strlen(p->value)) /**< check if the memory of pointer p has enough room to hold name and value pair */

/* Number of nvram set count. */
static int nvram_set_count = 0;

WLCSM_EVENT_HOOK_FUNC g_WLCSM_EVENT_HOOKS[WLCSM_EVT_LAST];	/**< specic event hook as some apps only intersted in specific event */
WLCSM_EVENT_HOOK_GENERICFUNC  g_WLCSM_EVENT_GENERIC_HOOK=NULL;	/**< generic hook for listening to all wlcsm events */

/* Recursive mutex: all netlink socket access (nvram get/set/getall/unset and
 * wlcsm_print) must be serialized under a single lock.  Two separate mutexes
 * would allow a print send/recv and an nvram send/recv to interleave on the
 * shared sock_nl because there is no sequence correlation on the messages.
 * A recursive type is required because WLCSM_TRACE -> wlcsm_print is called
 * from within existing critical sections that already hold this mutex. */
pthread_mutex_t g_WLCSM_NVRAM_MUTEX = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP;

/* WLCSM_NVRAM_CHANGE_HOOK_FUNC wlcsm_nvram_change_notifier=NULL; 	**< hook for specific nvram change event  */

static struct nvram_tuple * wlcsm_local_nvram_hash[32] = { NULL }; /**< hashtable for local nvram cache  */

typedef struct t_wlcsm_trace_match {
    char name[16];
    unsigned char level;
} t_WLCSM_TRACE_MATCH;

t_WLCSM_TRACE_MATCH trace_matches[]= {
    { "clr", WLCSM_TRACE_NONE  },
    { "dbg", WLCSM_TRACE_DBG  },
    { "err", WLCSM_TRACE_ERR  },
    { "log", WLCSM_TRACE_LOG  },
    { "func", WLCSM_TRACE_FUNC  },
    { "pkt", WLCSM_TRACE_PKT  }
};

/*the following definition is from wldef.h*/
#define WL_MID_SIZE_MAX  32
#define WL_SSID_SIZE_MAX 48
#define WL_WEP_KEY_SIZE_MAX WL_MID_SIZE_MAX
#define WL_WPA_PSK_SIZE_MAX  72  /* max 64 hex or 63 char */
#define WL_UUID_SIZE_MAX  40

#define WL_DEFAULT_VALUE_SIZE_MAX  128
#define WL_DEFAULT_NAME_SIZE_MAX  20
#define WL_WDS_SIZE_MAX  80
#define WL_MACFLT_NUM 32
#define WL_SINGLEMAC_SIZE 18
/* internal structure */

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
struct nvram_var_len_table wlcsm_var_len_tab[] = {
    {"wsc_ssid",     WL_SSID_SIZE_MAX+1},
    {"wsc_uuid",    WL_UUID_SIZE_MAX+1},
    {"wps_ssid",     WL_SSID_SIZE_MAX+1},
    {"wps_uuid",    WL_UUID_SIZE_MAX+1},
    {"radius_key",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
    {"wpa_psk",    WL_WPA_PSK_SIZE_MAX+1},
    {"key1",          WL_MID_SIZE_MAX+1 },
    {"key2",          WL_MID_SIZE_MAX+1 },
    {"key3",          WL_MID_SIZE_MAX+1 },
    {"key4",          WL_MID_SIZE_MAX+1 },
    {"wds",            WL_WDS_SIZE_MAX },
    {"maclist",        WL_SINGLEMAC_SIZE * WL_MACFLT_NUM },
    {"lan_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
    {"lan1_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
    {"lan2_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
    {"lan3_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
    {"lan4_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
    {"br0_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
    {"br1_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
    {"br2_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
    {"br3_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
    {"wldbg",           1024 },
#ifdef CMWIFI
    {"osu_icons",       WL_PASSPOINT_R2_SIZE_128_MAX },
    {"osu_uri", 		WL_PASSPOINT_R2_SIZE_128_MAX },
    {"domainlist",      WL_PASSPOINT_R2_SIZE_320_MAX },
    {"netauthlist",     WL_PASSPOINT_R2_SIZE_320_MAX },
    {"oplist",          WL_PASSPOINT_R2_SIZE_128_MAX },
    {"osu_frndname",    WL_PASSPOINT_R2_SIZE_128_MAX },
    {"ouilist",    		WL_PASSPOINT_R2_SIZE_128_MAX },
    {"homeqlist",		WL_PASSPOINT_R2_SIZE_128_MAX},
#else
    {"osu_frndname",    51 },
    {"osu_icons",       36 },
    {"osu_uri",         64 },
    {"netauthlist",     48 },
    {"oplist",          36 },
#endif
    {"realmlist",       WL_PASSPOINT_R2_SIZE_128_MAX },
    {"venuelist",       WL_PASSPOINT_R2_SIZE_320_MAX },
    {"3gpplist",       	WL_PASSPOINT_R2_SIZE_128_MAX},
    {"osu_servdesc",   	WL_PASSPOINT_R2_SIZE_128_MAX},
    {"concaplist",   	WL_PASSPOINT_R2_SIZE_128_MAX},
    {"qosmapie",   		WL_PASSPOINT_R2_SIZE_128_MAX},
    {"toa-sta-1",    WL_DEFAULT_VALUE_SIZE_MAX * 2},
    {"toa-sta-2",    WL_DEFAULT_VALUE_SIZE_MAX * 2},
    {"toa-sta-3",    WL_DEFAULT_VALUE_SIZE_MAX * 2},
    {"toa-sta-4",    WL_DEFAULT_VALUE_SIZE_MAX * 2},
    {"acs_pref_chans",    WL_DEFAULT_VALUE_SIZE_MAX * 8},
    {"acs_excl_chans",    WL_DEFAULT_VALUE_SIZE_MAX * 8},
#ifdef CMWIFI
    {"vifs",            WL_DEFAULT_VALUE_SIZE_MAX * 3},
    {"radarthrs",		WL_DEFAULT_VALUE_SIZE_MAX * 4},
#endif
    {"acs_channel_weights",    WL_DEFAULT_VALUE_SIZE_MAX * 2},
};

#define VAR_LEN_COUNT (sizeof(wlcsm_var_len_tab) /sizeof(struct nvram_var_len_table))
static char *g_WL_MATCH_NAMES[]= { "wl_","wl0_","wl1_",
#ifndef CMWIFI
                                   "wl0.1_","wl0.2_","wl0.3_",
                                   "wl1.1_","wl1.2_","wl1.3_",NULL
#else
									"wl2_",
                                   "wl0.1_","wl0.2_","wl0.3_","wl0.4_","wl0.5_","wl0.6_","wl0.7_",
                                   "wl1.1_","wl1.2_","wl1.3_","wl1.4_","wl1.5_","wl1.6_","wl1.7_",
                                   "wl2.1_","wl2.2_","wl2.3_","wl2.4_","wl2.5_","wl2.6_","wl2.7_",NULL
#endif
                                 };

/*Check nvram variable and return itsmax  value length*/
static int var_maxlen(char *name,uint32 len)
{
    int idx =0,i=0;
    char short_name[64];

    WLCSM_TRACE(WLCSM_TRACE_LOG,"Check_var name=[%s]\n", name );
    memset(short_name, 0, sizeof(short_name));

    for ( i=0; g_WL_MATCH_NAMES[i]; i++ ) {
        if(!strncmp(name,g_WL_MATCH_NAMES[i],strlen(g_WL_MATCH_NAMES[i]))) {
            snprintf(short_name, sizeof(short_name), "%s", name+strlen(g_WL_MATCH_NAMES[i]));
            break;
        }
    }

    if(!g_WL_MATCH_NAMES[i]) {
        snprintf(short_name, sizeof(short_name), "%s", name );
    }
    for ( idx=0; idx < VAR_LEN_COUNT && wlcsm_var_len_tab[idx].name[0] !='\0'; idx++ ) {
        if ( !strcmp( wlcsm_var_len_tab[idx].name, short_name) ) {
            WLCSM_TRACE(WLCSM_TRACE_LOG, "[%s] Max Len [%d]\n", name, wlcsm_var_len_tab[idx].max_len );
#ifdef CMWIFI
			if(len>wlcsm_var_len_tab[idx].max_len){
				fprintf(stderr,"!!!!!!wl variable:%s's value size:%d is bigger than allowed size:%d!!! \r\n",
					name,len,wlcsm_var_len_tab[idx].max_len);
			}
#endif
            return wlcsm_var_len_tab[idx].max_len;
        }
    }

    if(len>WL_DEFAULT_VALUE_SIZE_MAX)
        fprintf(stderr,"!!!!!!wl variable:%s's value size:%d is bigger than allowed size:%d!!! \r\n",
                name,len,WL_DEFAULT_VALUE_SIZE_MAX);
    return WL_DEFAULT_VALUE_SIZE_MAX;
}

static inline unsigned int _hash(char *s)
{
    unsigned int hash = 0;
    while (*s) {
        hash = 31 * hash + *s++;
    }
    return hash% ARRAYSIZE(wlcsm_local_nvram_hash);
}

#ifdef NVRAM_UNSET_FREE_TUPLE
/*
 * Search and free the nvram tuple in the staging hash table in the application.
 */
static inline void
_local_unset_nvram(struct nvram_tuple *tuple)
{
	int index;
	struct nvram_tuple *prev = NULL, *curr;

	index = _hash(tuple->name);
	for (curr = wlcsm_local_nvram_hash[index]; curr != NULL; curr = curr->next) {
		if (curr == tuple) {
			if (prev == NULL) {
				wlcsm_local_nvram_hash[index] = curr->next;
			} else {
				prev->next = curr->next;
			}
			break;
		}
		prev = curr;
	}
	if (curr == NULL) {
		fprintf(stderr, "%s: tuple(%s) not found in hash %d!\n",
			__FUNCTION__, tuple->name, index);
	}
	free(tuple);
}
#endif /* NVRAM_UNSET_FREE_TUPLE */

static struct nvram_tuple *_nvram_local_new(char *name, char *value) {
    int len, namelen, maxlen;
    struct nvram_tuple *t;
    int index=_hash(name);

    namelen = strlen(name);
    len = value ? strlen(value) : 0;
    maxlen = var_maxlen(name, len);

    if (!value || len > maxlen)
        value = "*DEL*";
    len = namelen + 1 + maxlen + 1;

    if (!(t = _MALLOC_(sizeof(struct nvram_tuple) +len))) {
        WLCSM_TRACE(WLCSM_TRACE_LOG,"---:%s:%d  Relocated failed name:%s,value:%s\r\n",__FUNCTION__,__LINE__,name,value );
        return NULL;
    }

    memset( &t[1], 0, len );
    t->name = (char *) &t[1];
    strncpy(t->name, name, namelen + 1);
    t->value = t->name + namelen + 1;
    strncpy(t->value, value, maxlen);
    t->value[maxlen] = '\0';

    t->next=wlcsm_local_nvram_hash[index];
    wlcsm_local_nvram_hash[index]=t;

    WLCSM_TRACE(WLCSM_TRACE_LOG,"---:%s:%d  t pointer:%p \r\n",__FUNCTION__,__LINE__,t );
    return t;
}

static inline void  _nvram_change_notifciation(char *name, char *value,char *tuplevalue)
{

    if(g_WLCSM_EVENT_GENERIC_HOOK||g_WLCSM_EVENT_HOOKS[WLCSM_EVT_NVRAM_CHANGED]) {

        pthread_mutex_unlock(&g_WLCSM_NVRAM_MUTEX);

        WLCSM_TRACE(WLCSM_TRACE_LOG,"----:%s:%d  notify the other process about nvram change \r\n",__FUNCTION__,__LINE__ );

        if(g_WLCSM_EVENT_GENERIC_HOOK)
            g_WLCSM_EVENT_GENERIC_HOOK(WLCSM_EVT_NVRAM_CHANGED,name,value,tuplevalue);

        if(g_WLCSM_EVENT_HOOKS[WLCSM_EVT_NVRAM_CHANGED])
            g_WLCSM_EVENT_HOOKS[WLCSM_EVT_NVRAM_CHANGED](name,value,tuplevalue);

        pthread_mutex_lock(&g_WLCSM_NVRAM_MUTEX);

    }
}

static int _nvram_local_update(struct nvram_tuple *tuple,char *name, char *value)
{

    /* only update if the value is different,value should not be NULL when set or update,check beforehand*/
    if(strcmp(value,tuple->value)) {

        WLCSM_TRACE(WLCSM_TRACE_LOG,"---:%s:%d  update on the original meme place\r\n",__FUNCTION__,__LINE__ );
        if(strlen(value)>var_maxlen(name,strlen(value))) value="";
        memset(tuple->value,0,strlen(tuple->value)+1);
        strcpy(tuple->value,value);

    }
    return WLCSM_SUCCESS;
}

int wlcsm_nvram_commit_reqd(void)
{
	fprintf(stderr, "%s: %d changed!\n", __FUNCTION__, nvram_set_count);
	return nvram_set_count ? 1 : 0;
}

int wlcsm_nvram_commit (void)
{
	if (nvram_set_count) {
		system("nvram commit");
		nvram_set_count = 0;
	}
	return WLCSM_SUCCESS;
}

/*
 * Walk through and dump the staged nvram tuples within an application.
 */
void
wlcsm_nvram_stage_dump(void)
{
	uint i;
	struct nvram_tuple *t;

	/* Walk through to dump the staging hash table */
	pthread_mutex_lock(&g_WLCSM_NVRAM_MUTEX);
	for (i = 0; i < ARRAYSIZE(wlcsm_local_nvram_hash); i++) {
		for (t = wlcsm_local_nvram_hash[i]; t != NULL; t = t->next) {
			fprintf(stderr, "### %s/%s: hash %3d %s=%s ###\n",
				__progname, __FUNCTION__, i, t->name, t->value);
		}
	}
	pthread_mutex_unlock(&g_WLCSM_NVRAM_MUTEX);
}

int
wlcsm_nvram_unset(char *name)
{
#ifndef NVRAM_UNSET_FREE_TUPLE
	return wlcsm_nvram_set(name, "*DEL*");
#else
	int ret, buflen = strlen(name) + 1;
	char *buf = (char *)malloc(buflen);

	if (buf == NULL) {
		return WLCSM_GEN_ERR;
	}

	strcpy(buf, name);

	{
		char temp_buf[WLCSM_MNGR_VARVALUE_MAX];
		t_WLCSM_MSG_HDR *hdr = NULL;

		pthread_mutex_lock(&g_WLCSM_NVRAM_MUTEX);
		ret = wlcsm_netlink_send_mesg(WLCSM_MSG_NVRAM_UNSET, (char *)buf, buflen);
		if (ret == WLCSM_SUCCESS)
			hdr = wlcsm_unicast_recv_mesg(temp_buf);
		pthread_mutex_unlock(&g_WLCSM_NVRAM_MUTEX);

		if (hdr != NULL && hdr->type == WLCSM_MSG_NVRAM_UNSET) {
			WLCSM_TRACE(WLCSM_TRACE_LOG, "%s/%s: nvram unset %s successful\n", __progname, __FUNCTION__, name);
			nvram_set_count++; /* Count any changes, including unset */
			ret = wlcsm_nvram_local_update(name, NULL);
		}
	}
	free(buf);
	return ret;
#endif /* NVRAM_UNSET_FREE_TUPLE */
}

void wlcsm_register_event_hook(t_WLCSM_EVENT_TYPE type,WLCSM_EVENT_HOOK_FUNC hook)
{
    wlcsm_init();
    g_WLCSM_EVENT_HOOKS[type]=hook;
}

void wlcsm_register_event_generic_hook(WLCSM_EVENT_HOOK_GENERICFUNC hook)
{
    wlcsm_init();
    g_WLCSM_EVENT_GENERIC_HOOK=hook;
}

void wlcsm_nvram_commit_update()
{
    if(g_WLCSM_EVENT_GENERIC_HOOK)
        g_WLCSM_EVENT_GENERIC_HOOK(WLCSM_EVT_NVRAM_COMMITTED);
    if(g_WLCSM_EVENT_HOOKS[WLCSM_EVT_NVRAM_COMMITTED])
        g_WLCSM_EVENT_HOOKS[WLCSM_EVT_NVRAM_COMMITTED](NULL,NULL,NULL);
}

int wlcsm_nvram_local_update(char *name, char *value)
{
    int ret=WLCSM_SUCCESS;
    struct nvram_tuple *tuple=NULL;
    int index=0;

    pthread_mutex_lock(&g_WLCSM_NVRAM_MUTEX);
    f_WLCSM_FIND_LOCAL_NVRAM(name,tuple,&index);

    if(tuple) {

        WLCSM_TRACE(WLCSM_TRACE_LOG," found local tuple:name:%s,value:%s,invalue:%s \r\n",tuple->name, tuple->value ,value);

#ifdef NVRAM_UNSET_FREE_TUPLE
	if (value == NULL) {
		/* Free the local staging nvram tuple for unset operation */
		_local_unset_nvram(tuple);
		pthread_mutex_unlock(&g_WLCSM_NVRAM_MUTEX);
		return ret;
	}
#endif /* NVRAM_UNSET_FREE_TUPLE */

        if( (value && tuple->value && !strcmp(value,tuple->value)) || (!value && !(tuple->value)) || (!value && !strcmp(tuple->value,"*DEL*"))) {
            /* if the value is already the same, then nothing need to be done */
            pthread_mutex_unlock(&g_WLCSM_NVRAM_MUTEX);
            return ret;
        } else {

            int len=strlen(tuple->value)+1;
            char *tuplevalue=(char *)_MALLOC_(len);
            strcpy(tuplevalue,tuple->value);

            if(value==NULL) value="*DEL*";
            ret=_nvram_local_update(tuple,name,value);

            _nvram_change_notifciation(name,value,tuplevalue);
            if (tuplevalue) {
                _MFREE_(tuplevalue);
                tuplevalue = NULL;
            }

        }
    }

    pthread_mutex_unlock(&g_WLCSM_NVRAM_MUTEX);
    return ret;
}

int wlcsm_nvram_set(char *name, char*value)
{

    char temp_buf[WLCSM_MNGR_VARVALUE_MAX];
    struct nvram_tuple *tuple=NULL;
    int index=0;

    if(!value) value="*DEL*";

    pthread_mutex_lock(&g_WLCSM_NVRAM_MUTEX);

    f_WLCSM_FIND_LOCAL_NVRAM(name,tuple,&index);

    if(tuple) {

        WLCSM_TRACE(WLCSM_TRACE_LOG," found local tuple:name:%s,value:%s,invalue:%s \r\n",tuple->name, tuple->value ,value);

        if( (value && tuple->value && !strcmp(value,tuple->value)) || (!value && !(tuple->value)) || (!value && !strcmp(tuple->value,"*DEL*"))) {
            /* if the value is already the same, then nothing need to be done */
            if(g_WLCSM_IS_DAEMON==m_AS_DAEMON) {
                pthread_mutex_unlock(&g_WLCSM_NVRAM_MUTEX);
                return WLCSM_SUCCESS;
            }
        } else {
			if(_nvram_local_update(tuple,name,value)==WLCSM_GEN_ERR) {
				pthread_mutex_unlock(&g_WLCSM_NVRAM_MUTEX);
				return WLCSM_GEN_ERR;
			}
        }
    } else{
		if(_nvram_local_new(name,value)==NULL) {
			pthread_mutex_unlock(&g_WLCSM_NVRAM_MUTEX);
			return WLCSM_GEN_ERR;
        }

    }
    pthread_mutex_unlock(&g_WLCSM_NVRAM_MUTEX);

    {
        int buflen=_get_valuepair_total_len(name,value,0);
        t_WLCSM_NAME_VALUEPAIR *buf=wlcsm_get_namevalue_buf(name,value,0);
        if(buf!=NULL) {
            t_WLCSM_MSG_HDR *hdr = NULL;
            pthread_mutex_lock(&g_WLCSM_NVRAM_MUTEX);
            if(wlcsm_netlink_send_mesg(WLCSM_MSG_NVRAM_SET,(char *)buf,buflen)== WLCSM_SUCCESS) {
                hdr=wlcsm_unicast_recv_mesg(temp_buf);
            }
            pthread_mutex_unlock(&g_WLCSM_NVRAM_MUTEX);
            {
                if(hdr!=NULL && hdr->type==WLCSM_MSG_NVRAM_SET) {
                    WLCSM_TRACE(WLCSM_TRACE_LOG, "nvram set successful\n");
                    if(buf) {
                        free(buf);
                        buf = NULL;
                    }
                    nvram_set_count++;
                    return WLCSM_SUCCESS;
                }
            }
            if(buf) {
                free(buf);
                buf = NULL;
            }
        }
    }

    WLCSM_TRACE(WLCSM_TRACE_LOG, "nvram set failed\n");
    return WLCSM_GEN_ERR;
}

char *wlcsm_nvram_get (char *name )
{
    struct nvram_tuple *tuple=NULL;
    int index=0;
    char b_is_in_local=0;

    char temp_buf[WLCSM_MNGR_VARVALUE_MAX];
    pthread_mutex_lock(&g_WLCSM_NVRAM_MUTEX);

    f_WLCSM_FIND_LOCAL_NVRAM(name,tuple,&index);

    if(tuple!=NULL) {
        b_is_in_local=1;
        WLCSM_TRACE(WLCSM_TRACE_LOG,"---:%s:%d  existing nvram in local \r\n",__FUNCTION__,__LINE__ );
    }

    pthread_mutex_unlock(&g_WLCSM_NVRAM_MUTEX);

    /* when there is no update daemon or not find in local, go to kernel for the value */
    if(g_WLCSM_IS_DAEMON==m_NOTAS_DAEMON || !b_is_in_local) {
        t_WLCSM_MSG_HDR *hdr = NULL;

        WLCSM_TRACE(WLCSM_TRACE_LOG,"---:%s:%d  not existing nvram in local \r\n",__FUNCTION__,__LINE__ );
        pthread_mutex_lock(&g_WLCSM_NVRAM_MUTEX);
        if(wlcsm_netlink_send_mesg(WLCSM_MSG_NVRAM_GET,(char *)name,strlen(name)+1)== WLCSM_SUCCESS)
            hdr=wlcsm_unicast_recv_mesg(temp_buf);
        pthread_mutex_unlock(&g_WLCSM_NVRAM_MUTEX);

        if(hdr!=NULL && hdr->type==WLCSM_MSG_NVRAM_GET && hdr->len) {
           char *value=VALUEPAIR_VALUE((t_WLCSM_NAME_VALUEPAIR *)(hdr+1));
           if(value) {
              /* set the local value as the global buffer may be overwritten */
              pthread_mutex_lock(&g_WLCSM_NVRAM_MUTEX);
              /* Re-look up tuple under the mutex-the pointer captured before the
               * first unlock is stale; a concurrent free may have run in the interim. */
              f_WLCSM_FIND_LOCAL_NVRAM(name,tuple,&index);
              if (tuple!=NULL) {
                 _nvram_local_update(tuple,name,value);
              } else {
                  tuple=_nvram_local_new(name,value);
              }
              pthread_mutex_unlock(&g_WLCSM_NVRAM_MUTEX);
           }
        }
    }
    /* Re-validate tuple under the mutex before the final dereference to close the
     * UAF window between the last unlock and the return. */
    pthread_mutex_lock(&g_WLCSM_NVRAM_MUTEX);
    f_WLCSM_FIND_LOCAL_NVRAM(name,tuple,&index);
    if (tuple && strncmp(tuple->value,"*DEL*",5)) {
        /* Copy tuple->value into a slot from a rotating thread-local pool while
         * still holding the mutex.  This closes the post-return UAF: tuple->value,
         * name, and the struct header all reside in a single malloc'd block
        */
        static __thread char tls_pool[WLCSM_NVRAM_TLS_POOL_SIZE][WLCSM_MNGR_VARVALUE_MAX];
        static __thread uint32 tls_idx = 0;
        size_t vlen = strlen(tuple->value);
        char *buf = tls_pool[tls_idx % WLCSM_NVRAM_TLS_POOL_SIZE];
        tls_idx++;
        if (vlen >= WLCSM_MNGR_VARVALUE_MAX)
                vlen = WLCSM_MNGR_VARVALUE_MAX - 1;
        memcpy(buf, tuple->value, vlen);
        buf[vlen] = '\0';
        pthread_mutex_unlock(&g_WLCSM_NVRAM_MUTEX);
        return buf;
    }
    pthread_mutex_unlock(&g_WLCSM_NVRAM_MUTEX);
    return NULL;
}

int wlcsm_nvram_getall(char *buf, int count)
{
    int ret=WLCSM_GEN_ERR;
    t_WLCSM_MSG_HDR *hdr;
    char lenstr[8];
    int len=0;
    char temp_buf[WLCSM_MNGR_VARVALUE_MAX];
    int trace_no_data=0;

    memset(buf,'\0',count);
    sprintf(lenstr,"%d",count);
    pthread_mutex_lock(&g_WLCSM_NVRAM_MUTEX);
    if(wlcsm_netlink_send_mesg(WLCSM_MSG_NVRAM_GETALL,lenstr,strlen(lenstr)+1)== WLCSM_SUCCESS) {
        while(1) {

            hdr=wlcsm_unicast_recv_mesg(temp_buf);

            if(!hdr || hdr->len==0) {
                trace_no_data=1;
                break;

            }

            if((hdr->type==WLCSM_MSG_NVRAM_GETALL)||hdr->type==WLCSM_MSG_NVRAM_GETALL_DONE) {

                if((count-len)>=hdr->len) {
                    memcpy(buf,(char *)(hdr+1),hdr->len);
                    buf+=hdr->len;
                    len+=hdr->len;

                } else  {
                    ret=WLCSM_SUCCESS;
                    break;
                }

                if(hdr->type==WLCSM_MSG_NVRAM_GETALL_DONE) {
                    ret=WLCSM_SUCCESS;
                    break;
                }
            }
        }
    }
    pthread_mutex_unlock(&g_WLCSM_NVRAM_MUTEX);
    if(trace_no_data)
        WLCSM_TRACE(WLCSM_TRACE_LOG,"----:%s:%d Did not recevie anything?????  \r\n",__FUNCTION__,__LINE__ );
    return ret;
}
void wlcsm_nvram_release_all(void)
{
    uint i;
    struct nvram_tuple *t, *next;
    /* Free hash table */
    pthread_mutex_lock(&g_WLCSM_NVRAM_MUTEX);
    for (i = 0; i < ARRAYSIZE(wlcsm_local_nvram_hash); i++) {
        for (t = wlcsm_local_nvram_hash[i]; t; t = next) {
            next = t->next;
            free(t);
            t = NULL;
        }
        wlcsm_local_nvram_hash[i] = NULL;
    }
    pthread_mutex_unlock(&g_WLCSM_NVRAM_MUTEX);
}

char *wlcsm_prefix_match(char *name)
{
    int i=0;
    for ( i=0; g_WL_MATCH_NAMES[i]; i++ ) {
        if(!strncmp(name,g_WL_MATCH_NAMES[i],strlen(g_WL_MATCH_NAMES[i]))) {
            break;
        }
    }
    return g_WL_MATCH_NAMES[i];
}

char *wlcsm_nvram_name_parser(char *name,unsigned int *idx, unsigned int *ssid_idx)
{

    if(name) {
        char *nvram_name=strstr(name,"_");
        if(nvram_name) {
            int ret=sscanf(name,"wl%d.%d",idx,ssid_idx);
            if(ret) {
                if(ret==1) *ssid_idx=0;
                return (char *)(nvram_name+1);
            }
        }
    }
    *idx=0;
    *ssid_idx=0;
    return NULL;
}

#ifdef WLCSM_DEBUG
void wlcsm_set_trace(unsigned int level)
{
    g_WLCSM_TRACE_LEVEL = level;
}

void wlcsm_print(const char *fmt, ...)
{
    char msg[WLCSM_MNGR_VARVALUE_MAX]= {'\0'};
    char recv_hdr[WLCSM_MNGR_VARVALUE_MAX];
    va_list args;
    int n=0;
    va_start(args,fmt);
    n=vsnprintf(msg,1024,fmt,args);
    va_end(args);

    if(n>0 && n<1024) {
        pthread_mutex_lock(&g_WLCSM_NVRAM_MUTEX);
        int ok = wlcsm_netlink_send_mesg(WLCSM_MSG_DEBUG_LOGMESSAGE,msg,n+1);
        t_WLCSM_MSG_HDR *hdr = (ok == WLCSM_SUCCESS) ? wlcsm_unicast_recv_mesg(recv_hdr) : NULL;
        pthread_mutex_unlock(&g_WLCSM_NVRAM_MUTEX);
        if(hdr && hdr->type==WLCSM_MSG_DEBUG_LOGMESSAGE && (hdr->len>1))
            return;
        else
            fprintf(stderr,"%s", msg);
    }
}

/* default for userspace, otherwize put k ahead, example
 * k+err
 * k-err
 * kclr
 * no+- is to set */
int wlcsm_set_trace_level(char *tl)
{
    char setuser=0;
    char addaction=0;
    char temp_buf[WLCSM_MNGR_VARVALUE_MAX];
    if(tl[0]=='+'||tl[0]=='-'||tl[0]=='u') setuser=1;
    if(tl[0]=='u'||tl[0]=='k') tl++;
    if(tl[0]=='+') {
        addaction=2;
        tl++;
    } else if(tl[0]=='-') {
        addaction=1;
    tl++;
    }
    unsigned int i=0;
    unsigned int tracelevel=0;
    for(; i<sizeof(trace_matches)/sizeof(t_WLCSM_TRACE_MATCH); i++) {

        if (!strcmp(trace_matches[i].name,tl)) {
            tracelevel= trace_matches[i].level;
            break;
        }
    }
        if(setuser) {
        if(addaction==2)  g_WLCSM_TRACE_LEVEL|=tracelevel;
        else if(addaction==1)
            g_WLCSM_TRACE_LEVEL &= (~tracelevel);
            else
            g_WLCSM_TRACE_LEVEL=tracelevel;
        } else {
        tracelevel|= (addaction<<30);
        pthread_mutex_lock(&g_WLCSM_NVRAM_MUTEX);
            if(wlcsm_netlink_send_mesg(WLCSM_MSG_NVRAM_SETTRACE,(char *)&tracelevel,sizeof(unsigned int))== WLCSM_SUCCESS) {
                t_WLCSM_MSG_HDR *hdr=wlcsm_unicast_recv_mesg(temp_buf);
                pthread_mutex_unlock(&g_WLCSM_NVRAM_MUTEX);
                if(hdr!=NULL && hdr->type==WLCSM_MSG_NVRAM_SETTRACE)
                    WLCSM_TRACE(WLCSM_TRACE_LOG, "trace set successful\n");
            return 0;
            }
        pthread_mutex_unlock(&g_WLCSM_NVRAM_MUTEX);
        }
   return -1;
}
#endif

int timeval_subtract(struct timeval *result, struct timeval *t2, struct timeval *t1)
{
    long int diff = (t2->tv_usec + 1000000 * t2->tv_sec) - (t1->tv_usec + 1000000 * t1->tv_sec);
    result->tv_sec = diff / 1000000;
    result->tv_usec = diff % 1000000;

    return (diff<0);
}

void timeval_print(struct timeval *tv)
{
    char buffer[30];
    time_t curtime;

    printf("%ld.%06ld", tv->tv_sec, tv->tv_usec);
    curtime = tv->tv_sec;
    strftime(buffer, 30, "%m-%d-%Y  %T", localtime(&curtime));
    printf(" = %s.%06ld\n", buffer, tv->tv_usec);
}
