/***********************************************************************
 *
 *  Copyright (c) 2021  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2021:proprietary:standard 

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
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <ctype.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <arpa/inet.h>
/* header shared by kernel and user mode source */
#include <linux/bcm_colors.h>  
#include "bcmnet.h"
#include <bp3_license.h>
#include "genutil_bcmstdlib_s.h"
 
void show_usage(char * cmd)
{
	fprintf(stdout,
		CLRbold "%s utility" 
		"\nOptions:\n"

		"\t accel <netdev name> gdx-enable --dir <RX or TX or BOTH> --hw-accel<0|1> [--debug 0|1]  \n"
		"\t accel <netdev name> gdx-disable \n"
		"\t accel <netdev name> tc-egress <0|1> \n"
		"\t accel <netdev name> fc-tx-thread <0|1> \n"
		"\t accel <netdev name> disable-flow-learn <0|1> \n"
		"\t accel <netdev name> status \n"
		"\t devid dump\n"
		"\t getflags <netdev name>\n"
		"\t updateflag <netdev name> [--wan 0|1] \n"
		"\t--help\n\n",
		cmd);
}

int process_cmd_accel(int argc, char **argv, int fd)
{
	bcmnet_info_t info;
	unsigned int argval;
	int ret = -1;

	if (argc <= 3)
		goto wrong_params;

	memset(&info, 0, sizeof(info));

	char *if_name  = argv[2];
	char *sub_cmd = argv[3];

	strlcpy(info.if_name, if_name, IFNAMSIZ);

	if(strcmp(sub_cmd, "gdx-enable") == 0)
	{
		int dir_idx = -1;
		int accel_idx = -1;
		int dbg_idx = -1;
		int idx;

		if ((argc != 8) && (argc != 10))
			goto wrong_params;

		for (idx = 4; idx < argc; idx++)
		{
			if(strcmp(argv[idx], "--dir") == 0)
				dir_idx = idx + 1;
			else if (strcmp(argv[idx], "--hw-accel") == 0)
				accel_idx = idx + 1;
			else if (strcmp(argv[idx], "--debug") == 0)
				dbg_idx = idx + 1;
		}

		if (dir_idx == -1 || accel_idx == -1)
			goto wrong_params;

		/* Get direction */
		if (strcmp(argv[dir_idx], "RX") == 0)
			info.accel.gdx_rx = 1;
		else if (strcmp(argv[dir_idx], "TX") == 0)
			info.accel.gdx_tx = 1;
		else if (strcmp(argv[dir_idx], "BOTH") == 0)
		{
			info.accel.gdx_rx = 1;
			info.accel.gdx_tx = 1;
		}
		else
			goto wrong_params;

		/* Get hw_accel enable/disable */
		argval = (uint32_t)atoi(argv[accel_idx]);
		if ((argval == 0) || (argval == 1))
			info.accel.gdx_hw = argval;
		else
			goto wrong_params;

		/* Get debug enable/disable */
		if(dbg_idx != -1)
			info.accel.gdx_debug = (uint32_t)atoi(argv[dbg_idx]);
		else
			info.accel.gdx_debug = 0;

		//printf ("setting Generic accelerattion for dev=%s to  %u  debug=%u\n",
		//			info.if_name, info.genaccel.type, info.genaccel.debug);

		ret = ioctl(fd, BCMNET_IOCTL_SET_ACCEL_GDX, &info);
	}
	else if(strcmp(sub_cmd, "gdx-disable") == 0)
	{
		if ((argc != 4))
			goto wrong_params;
		info.accel.gdx_rx = 0;
		info.accel.gdx_tx = 0;
		info.accel.gdx_hw = 0;
		info.accel.gdx_debug = 0;

		ret = ioctl(fd, BCMNET_IOCTL_SET_ACCEL_GDX, &info);
	}
	else if(strcmp(sub_cmd, "status") == 0)
	{
		if ((argc != 4))
			goto wrong_params;

		ret = ioctl(fd, BCMNET_IOCTL_GET_ACCEL, &info);

		if( ret == 0)
		{
			char gdx_dir[10] = "None";

			if(info.accel.gdx_rx && info.accel.gdx_tx)
				strlcpy(gdx_dir, "BOTH", sizeof(gdx_dir));
			else if(info.accel.gdx_tx)
				strlcpy(gdx_dir, "TX", sizeof(gdx_dir));
			else if(info.accel.gdx_rx)
				strlcpy(gdx_dir, "RX", sizeof(gdx_dir));

			printf("Accel Status for dev=%s :\n", info.if_name);

			if(strcmp(gdx_dir, "None") == 0)
			{
				printf("\tGDX       : Disabled \n");
			}
			else
			{
				printf("\tGDX       : Enabled");
				printf("\tDir %s", gdx_dir);
				printf("\tHW-accel %s",info.accel.gdx_hw ? "Enabled":"Disabled");
				printf("\tDebug %s", info.accel.gdx_debug ? "Enabled":"Disabled");
				printf("\n");
			}

			printf("        TC Egress : %s \n",info.accel.tc_egress ? "Enabled":"Disabled");
			printf("     FC TX Thread : %s \n",info.accel.fc_tx_thread ? "Enabled":"Disabled");
			printf("       Flow Learn : %s \n",info.accel.disable_flow_learn ? "Disabled":"Enabled");
		}
	}
	else if(strcmp(sub_cmd, "tc-egress") == 0)
	{
		if ((argc != 5))
			goto wrong_params;

		argval = (uint32_t)atoi(argv[4]);

		if((argval == 0) || (argval == 1))
			info.accel.tc_egress = argval;
		else
			goto wrong_params;

		ret = ioctl(fd, BCMNET_IOCTL_SET_ACCEL_TC_EGRESS, &info);
	}
	else if(strcmp(sub_cmd, "fc-tx-thread") == 0)
	{
		if ((argc != 5))
			goto wrong_params;

		argval = (uint32_t)atoi(argv[4]);

		if((argval == 0) || (argval == 1))
			info.accel.fc_tx_thread = argval;
		else
			goto wrong_params;

		ret = ioctl(fd, BCMNET_IOCTL_SET_ACCEL_FC_TX_THREAD, &info);
	}
	else if(strcmp(sub_cmd, "disable-flow-learn") == 0)
	{
		if ((argc != 5))
			goto wrong_params;

		argval = (uint32_t)atoi(argv[4]);

		/* 1 = disable flow learning, 0 = enable (default) */
		if((argval == 0) || (argval == 1))
			info.accel.disable_flow_learn = argval;
		else
			goto wrong_params;

		ret = ioctl(fd, BCMNET_IOCTL_DISABLE_FLOW_LEARN, &info);
	}
	else
	{
		fprintf(stderr, CLRerr "%s: invalid sub_cmd %s\n" CLRnl, argv[0], sub_cmd);
		goto err;
	}

	return 0;
wrong_params:
	show_usage(argv[0]);
err:
	return -1;
}

int process_cmd_devid(int argc, char **argv, int fd)
{
	int ret = -1;


	char *sub_cmd = argv[2];

	if(strcmp(sub_cmd, "dump") == 0)
	{
		ret = ioctl(fd, BCMNET_IOCTL_DUMP_NETDEV_DEVID, NULL);
	}
	else
	{
		fprintf(stderr, CLRerr "%s: invalid sub_cmd %s\n" CLRnl, argv[0], sub_cmd);
		ret = -1;
	}
	return ret;
}

int process_cmd_getflags(int argc, char **argv, int fd)
{
	int ret = -1;
	char *if_name  = argv[2];
	bcmnet_info_t info;

	strlcpy(info.if_name, if_name, IFNAMSIZ);

	ret = ioctl(fd, BCMNET_IOCTL_GET_EXT_FLAGS, &info);
	if (ret == 0)
	{
		printf("is_wan: %d\n", info.st_ext_flags.flag_val.is_wan);
		printf("is_ppp: %d\n", info.st_ext_flags.flag_val.is_ppp);
		printf("is_hw_fdb: %d\n", info.st_ext_flags.flag_val.is_hw_fdb);
		printf("is_hw_switch: %d\n", info.st_ext_flags.flag_val.is_hw_switch);
		printf("is_wlan: %d\n", info.st_ext_flags.flag_val.is_wlan);
		printf("is_bcm_dev: %d\n", info.st_ext_flags.flag_val.is_bcm_dev);
	}
	else
	{
		fprintf(stderr, CLRerr "%s: can not get flags of %s\n" CLRnl, argv[0], if_name);
		goto err;
	}
	return 0;
err:
	return -1;
}

int process_cmd_updateflag(int argc, char **argv, int fd)
{
	int ret = -1;
	int value_idx = -1;
	int value = 0;
	char *if_name  = argv[2];
	bcmnet_info_t info;
	int argnum;

	strlcpy(info.if_name, if_name, IFNAMSIZ);

	if (argc < 5)
	{
		fprintf(stderr,CLRerr "Invalid argument\n");
		goto err;
	}

	ret = ioctl(fd, BCMNET_IOCTL_GET_EXT_FLAGS, &info);
	if (ret != 0)
	{
		fprintf(stderr,CLRerr "Failed to get current ext flags");
		goto err;
	}

	for (argnum = 3; argnum < argc; argnum++)
	{
		if (strcmp(argv[argnum], "--wan") == 0)
		{
			/* Incrementing argnum to value_idx, next incrementing in for
			 * statement will refer the next option if any */
			value_idx = ++argnum;
			value = atoi(argv[value_idx]);
			if ((value == 0) || (value == 1))
				info.st_ext_flags.flag_val.is_wan = value;
			else
			{
				fprintf(stderr,CLRerr "Invalid value\n");
				goto err;
			}
		}
		else 
		{
			fprintf(stderr,CLRerr "Cannot update this flag %s\n",argv[argnum]);
			goto err;
		}
	}

	ret = ioctl(fd, BCMNET_IOCTL_UPDATE_FLAG, &info);
	
	if (ret)
	{
		fprintf(stderr, CLRerr "%s: can not set flags of %s\n" CLRnl, argv[0], if_name);
		goto err;
	}
	return 0;
err:
	return -1;
}

int main(int argc, char **argv)
{
	char * cmd = NULL;
	int ret = -1, fd = -1;

	if (argc == 1) {
		show_usage(argv[0]);
		return 0;
	}


	cmd = argv[1];

	/* Open bcmnet character device using /dev pathname */
	if ((fd = open(BCMNET_DRV_DEVICE_NAME, O_RDWR)) == -1) {
		fprintf(stderr, CLRerr "%s: open <%s> error no %d\n" CLRnl,
				argv[0], BCMNET_DRV_DEVICE_NAME, errno);
		exit(1);
	}

	/* Process command line and issue IOCTL request to opened character dev */
	if ((argc < 3))
		goto wrong_params;

	if (strcmp(cmd, "accel") == 0)
		ret = process_cmd_accel(argc, argv, fd);
	else if (strcmp(cmd, "devid") == 0)
		ret = process_cmd_devid(argc, argv, fd);
	else if (strcmp(cmd, "getflags") == 0)
		ret = process_cmd_getflags(argc, argv, fd);
	else if (strcmp(cmd, "updateflag") == 0)
		ret = process_cmd_updateflag(argc, argv, fd);
	else
	{
		fprintf(stderr, CLRerr "%s: invalid cmd %s\n" CLRnl, argv[0], cmd);
		goto wrong_params;
	}

	if (ret != 0)
	{
		fprintf(stderr, CLRerr "%s: ioctl failed ret<%d>\n" CLRnl, argv[0], ret);
		goto err;
	}


	close(fd);                     /* close the character device */
	return 0;

wrong_params:
	show_usage(argv[0]);           /* display help */
err:
	close(fd);
	return -1;
}
