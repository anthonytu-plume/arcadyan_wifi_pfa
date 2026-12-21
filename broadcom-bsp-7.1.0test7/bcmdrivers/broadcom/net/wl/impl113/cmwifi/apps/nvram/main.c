/*
 * Frontend command-line utility for Linux NVRAM layer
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
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <typedefs.h>
#include <bcmnvram.h>
#ifndef BUILD_NO_CMS
#include "cms.h"
#include "cms_util.h"
#include "cms_msg.h"
#include "cms_boardcmds.h"
#include "cms_boardioctl.h"
#endif
#include <ethernet.h>
//#ifdef DSLCPE_WLCSM_EXT
#include <wlcsm_lib_api.h>
#include <wlcsm_linux.h>
//#endif
#include "include/nvram_api.h"
#include "nvram_ext.h"

#ifdef BRCM_CMS_BUILD
#if defined(SUPPORT_DM_LEGACY98)
#define nvram_save_request_dmx(x)           nvram_save_request()
#elif defined(SUPPORT_DM_HYBRID)|| !defined(SUPPORT_WLMNGR2)
#define nvram_save_request_dmx(x)           nvram_save_request()
#elif defined(SUPPORT_DM_PURE181)
#define nvram_save_request_dmx(x)          nvram_save_request_dev2()
#elif defined(SUPPORT_DM_DETECT)
#define nvram_save_request_dmx(x)          (wlcsm_mngr_get_dmname((x)) ? \
                                          nvram_save_request_dev2() : \
                                          nvram_save_request())
#endif
#else
#define nvram_save_request_dmx(x)          nvram_save_request_dev2()
#endif

#ifdef CMWIFI

#ifdef BRCM_CMS_BUILD
#if defined(SUPPORT_DM_LEGACY98)
#define nvram_save_request2_dmx(x,y)           nvram_save_request2(y)
#elif defined(SUPPORT_DM_HYBRID)|| !defined(SUPPORT_WLMNGR2)
#define nvram_save_request2_dmx(x,y)           nvram_save_request2(y)
#elif defined(SUPPORT_DM_PURE181)
#define nvram_save_request2_dmx(x,y)          nvram_save_request_dev2()
#elif defined(SUPPORT_DM_DETECT)
#define nvram_save_request2_dmx(x,y)          (wlcsm_mngr_get_dmname((x)) ? \
                                          nvram_save_request_dev2() : \
                                          nvram_save_request2(y))
#endif /* SUPPORT_DM_DETECT */
#else
#define nvram_save_request2_dmx(x, y)          nvram_save_request_dev2()
#endif /* BRCM_CMS_BUILD */

#endif /* CMWIFI */

#if defined(CMWIFI) && !defined(PHASE2_SEPARATE_RC)
void nvram_save_request_dev2(void)
{
    /* when it is PURE 181 or DM selection, it will request wlan restart */
    WLCSM_TRACE(WLCSM_TRACE_DBG,"  181 restart \r\n" );

    wlcsm_mngr_restart(0,WLCSM_MNGR_RESTART_NVRAM,WLCSM_MNGR_RESTART_SAVEDM,0);
}
#endif /* CMWIFI && !PHASE2_SEPARATE_RC */

#ifndef PHASE1_SEPARATE_NVRAM
/* API for overwriting nvram content from backup, but no restart etc.  */
static void nvram_restore_config_default()
{
	char *val;
	char pair[256];
	FILE *ofp;
	char  *nvramconfdir= NULL;

	if(nvramconfdir) {
		snprintf(pair, sizeof(pair), "%s/%s",nvramconfdir,"nvramdefault.txt");
		ofp=fopen(pair,"r");
    } else
		ofp=fopen("/mnt/disk1_1/nvramdefault.txt","r");

	if(!ofp) {
		fprintf(stderr,"%s:%d open configuration file error \r\n",__FUNCTION__,__LINE__ );
		return;
	}
	while(fgets(pair, sizeof(pair), ofp)) {

		val=strchr(pair,'\n');
		if(val) *val='\0';
		val = strchr(pair, '=');
		if (val) {
			*val = '\0';
			val++;
			nvram_set(pair,val);
		} else
			fprintf(stderr,"%s:%d  Error ............... \r\n",__FUNCTION__,__LINE__);
	}
	fclose(ofp);
}
#endif /* PHASE1_SEPARATE_NVRAM */

#ifndef BUILD_NO_CMS
#ifdef BRCM_CMS_BUILD

/* Send msg to wlmngr */
void nvram_save_request(void)
{
	CmsRet ret = CMSRET_INTERNAL_ERROR;
	static char buf[sizeof(CmsMsgHeader) + 32]={0};
	void *msgHandle=NULL;

	if ((ret = cmsMsg_initWithFlags(EID_WLNVRAM, 0, &msgHandle)) != CMSRET_SUCCESS)  {
		printf("could not initialize msg, ret=%d", ret);
		return;
	}

	sleep(1);

	CmsMsgHeader *msg=(CmsMsgHeader *) buf;
	snprintf((char *)(msg + 1), sizeof(buf), "Restart");

	msg->dataLength = 24;
	msg->type = CMS_MSG_WLAN_CHANGED;
	msg->src = EID_WLNVRAM;
	msg->dst = EID_WLMNGR;
	msg->flags_event = 1;
	msg->flags_request = 0;
	if ((ret = cmsMsg_send(msgHandle, msg)) != CMSRET_SUCCESS)
		printf("could not send msg to wlmngr. nvram is not saved. Err[%d]\n", ret);

	sleep(1);

	cmsMsg_cleanup(&msgHandle);
	return;
}

#ifdef CMWIFI
void nvram_save_request2(char *varValue)
{
	CmsRet ret = CMSRET_INTERNAL_ERROR;
	static char buf[sizeof(CmsMsgHeader) + 32]={0};
	char idBuf[8]={0};
	void *msgHandle=NULL;
	if ((ret = cmsMsg_initWithFlags(EID_WLNVRAM, 0, &msgHandle)) != CMSRET_SUCCESS)  {
		printf("could not initialize msg, ret=%d", ret);
		return;
	}

	sleep(1);

	CmsMsgHeader *msg=(CmsMsgHeader *) buf;
	snprintf((char *)(msg + 1), sizeof(buf), "Restart");
	sprintf(idBuf, ":%s", varValue);
	strcat((char *)(msg+1), idBuf);
	msg->dataLength = 24;
	msg->type = CMS_MSG_WLAN_CHANGED;
	msg->src = EID_WLNVRAM;
	msg->dst = EID_WLMNGR;
	msg->flags_event = 1;
	msg->flags_request = 0;
	if ((ret = cmsMsg_send(msgHandle, msg)) != CMSRET_SUCCESS)
		printf("could not send msg to wlmngr. nvram is not saved. Err[%d]\n", ret);

	sleep(1);

	cmsMsg_cleanup(&msgHandle);
	return;
}

#endif

/* nvram restore to send message over to wlmngr for handling cmds  */
void nvram_cmsmsg_request(char *cmd,char *tftpserver)
{
	CmsRet ret = CMSRET_INTERNAL_ERROR;
	static char buf[sizeof(CmsMsgHeader) + 32]={0};
	void *msgHandle=NULL;

	if ((ret = cmsMsg_initWithFlags(EID_WLNVRAM, 0, &msgHandle)) != CMSRET_SUCCESS)  {
		printf("could not initialize msg, ret=%d", ret);
		return;
	}

	sleep(1);

	CmsMsgHeader *msg=(CmsMsgHeader *) buf;

	if(tftpserver) {
		snprintf((char*)(msg+1), sizeof(buf), "%s %s",cmd,tftpserver);
		msg->dataLength =strlen(cmd)+2+strlen(tftpserver);
    } else {
		snprintf((char *)(msg + 1), sizeof(buf), cmd);
		msg->dataLength =strlen(cmd)+1 ;
	}

	msg->type = CMS_MSG_WLAN_CHANGED;
	msg->src = EID_WLNVRAM;
	msg->dst = EID_WLMNGR;
	msg->flags_event = 1;
	msg->flags_request = 0;

	if ((ret = cmsMsg_send(msgHandle, msg)) != CMSRET_SUCCESS)
		printf("could not send msg to wlmngr. nvram %s is not saved[%d]\n", cmd, ret);

	sleep(1);

	cmsMsg_cleanup(&msgHandle);
	return;
}

#endif
#endif

static void
usage(void)
{
#if !defined(BUILD_NO_CMS) && defined(BRCM_CMS_BUILD)
	fprintf(stderr, "usage: nvram [get name] [set name=value] [unset name] [show] [commit] [godefault] [save] [restore] [passpoint restart] [load -h]\n");
#else
	fprintf(stderr, "usage: nvram [get name] [set name=value] [unset name] [show] [commit] [passpoint restart] [load -h]\n");
#endif
#ifdef CMWIFI
	fprintf(stderr, "       cmd alias: nvram [kget name] [kset name=value] [kcommit]\n");
#endif /* CMWIFI */
	exit(0);
}

/* NVRAM utility */
int
main(int argc, char **argv)
{
#ifdef CMWIFI
	char *name, *value, buf[2*NVRAM_SPACE];
#else
	char *name, *value, buf[NVRAM_SPACE];
#endif /* CMWIFI */
	int size, ret = 0;

	/* Skip program name */
	--argc;
	++argv;

	if (!*argv)
		usage();

	/* Process the remaining arguments. */
	for (; *argv; argv++) {
		if (!strcmp(*argv, "get") ||
			!strcmp(*argv, "kget")) {
			if (*++argv) {
				if ((value = nvram_get(*argv)))
					puts(value);
			}
			else {
				usage();
				break;
			}
		}
		else if (!strcmp(*argv, "set") ||
				!strcmp(*argv, "kset") ) {
			if (*++argv) {
				strncpy(value = buf, *argv, sizeof(buf));
				name = strsep(&value, "=");
				/* Also support "nvram set name value" without "=" */
				if (value == NULL && ((value = *++argv) == NULL)) {
					fprintf(stderr, "nvram set name=value\n");
					exit(1);
				}
				ret = nvram_set(name, value);
			}
			else {
				usage();
				break;
			}
		}
		else if (!strcmp(*argv, "unset")) {
			if (*++argv){
				ret = nvram_unset(*argv);
			}
			else {
				usage();
				break;
			}
		}
		else if (!strcmp(*argv, "commit_reqd_clear")) {
			ret = nvram_kcommit_reqd_clear();
		}
		else if (!strcmp(*argv, "commit_reqd")) {
			int commit_reqd = nvram_kcommit_reqd();
			fprintf(stderr, "%d\n", commit_reqd);
		}
		else if (!strcmp(*argv, "commit") ||
				!strcmp(*argv, "kcommit")) {
			if (*++argv == NULL || strcmp(*argv, "force") != 0) {
				/* move argv back if not "commit force" */
				argv--;

				nvram_commit();
			} else {
				extern int nvram_force_commit(void);

				nvram_force_commit();
			}
#if defined(CMWIFI) && !defined(BUILD_NO_CMS)
			nvram_cmsmsg_request("rpcalcommit",*(++argv));
			nvram_cmsmsg_request("nvramcommit",*(++argv));
#endif /* CMWIFI && !BUILD_NO_CMS */
#ifdef CMWIFI
		} else if (!strcmp(*argv, "passpoint")) {
			if(*++argv && !strcmp(*argv, "restart")) {
#if !defined(PHASE2_SEPARATE_RC)
#ifdef SUPPORT_DM_DETECT
					char dmname[32];
#endif /* SUPPORT_DM_DETECT */

					if (*++argv)
						nvram_save_request2_dmx(dmname,(*argv));
					else
						nvram_save_request_dmx(dmname);
#else
					nvram_commit();
					system("rc restart");
#endif /* PHASE2_SEPARATE_RC */
			}
			else {
				usage();
				break;
			}
#endif /* CMWIFI */
		} else if (!strcmp(*argv, "load")) {
			ret = -1;

			if (*++argv == NULL) {
				/* Load the /data/nvram contents */
				ret = nvram_load_data_file(*argv, NULL, NVRAM_DECRYPT);
			} else {
				if (strcmp(*argv, "-t") == 0) {
					/* Load the text file */
					ret = nvram_load_text_file(*++argv);
				} else if (strcmp(*argv, "-h") == 0) {
					/* Print help */
					fprintf(stderr, "Usage: nvram load [[-d] data_nvram] [-t text_default]\n");
					fprintf(stderr, "Example: load the \"name=value\\n\" from text default files:\n");
					fprintf(stderr, "\tnvram load -t /etc/wlan/apps_default.txt\n");
					fprintf(stderr, "\tnvram load -t /etc/wlan/custom_default.txt\n");
					fprintf(stderr, "Load from the stored /data/nvram:\n");
					fprintf(stderr, "\tnvram load -d /data/nvram\n");
					fprintf(stderr, "\t(equivalent to \"nvram load /data/nvram\" or \"nvram load -d\" or \"nvram load\")\n");
					exit(1);
				} else {
					if (strcmp(*argv, "-d") == 0) {
						/* File name is given */
						argv++;
					}
					/* Load the data nvram contents */
					ret = nvram_load_data_file(*argv, NULL, NVRAM_DECRYPT);
				}
				argv++;
			}
			if (ret < 0) {
				fprintf(stderr, "nvram load failure(%d)!\n", ret);
				goto cleanup;
			}
		} else if (!strcmp(*argv, "decrypt")) {
			char *nvram_file, *key_file;
			extern int nvram_decrypt(char *datafile, char *keyfile);

			nvram_file = *++argv;
			key_file = *++argv;
			(void)nvram_decrypt(nvram_file, key_file);
		} else if (!strcmp(*argv, "resnvram")) {
			nvram_load_text_file(NULL);
			printf("restore only nvram  done!\r\n");
		}
#ifndef BUILD_NO_CMS
#ifdef BRCM_CMS_BUILD
		else if (!strcmp(*argv, "save")) {
			nvram_cmsmsg_request("SAVEDEFAULT",*(++argv));
			printf("save done!\r\n");
		} else if (!strcmp(*argv, "restore")) {
			nvram_cmsmsg_request("RESTORE",*(++argv));
			printf("restore done!\r\n");
		} else if (!strcmp(*argv, "godefault")) {
			nvram_erase();
			nvram_cmsmsg_request("MNGRRESTORE",*(++argv));
		}
#endif
#endif
		else if (!strcmp(*argv, "show") ||
			!strcmp(*argv, "dump") ||
			!strcmp(*argv, "getall")) {
			ret = nvram_getall(buf, sizeof(buf));
			for (name = buf; *name; name += strlen(name) + 1)
				puts(name);
			size = sizeof(struct nvram_header) + (int) name - (int) buf;
#ifdef CMWIFI
			fprintf(stderr, "size: %d bytes (%d left)\n", size, (2*NVRAM_SPACE) - size);
#else
			fprintf(stderr, "size: %d bytes (%d left)\n", size, NVRAM_SPACE - size);
#endif /* CMWIFI */
		}
		else {
			usage();
		}

		if (!*argv)
			break;
	}

cleanup:
	/* The netlink will be closed by library destructor */

	return ret;
}
