/*
  <:copyright-BRCM:2025:proprietary:standard
  
     Copyright (c) 2025 Broadcom 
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
*/

#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdint.h> /* for uint32_t */
#include <string.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <pthread.h>
#include <linux/if.h>
#include "bcmnet.h"
#include "eyescope.h"

#define EYESCOPE_LOCK_FILE	"/var/eyescope_lock"

static pthread_mutex_t scan_mutex = PTHREAD_MUTEX_INITIALIZER;

#ifdef EINTR
static int _file_lock(int fd, int op)
{
	int ret;

	do {
		ret = lockf(fd, op, 0);
	} while (ret < 0 && errno == EINTR);

	return ret;
}
#else
#define _file_lock(a,b) lockf(a,b,0)
#endif

static int file_lock(int fd)
{
	return _file_lock(fd, F_LOCK);
}

static int file_unlock(int fd)
{
	return _file_lock(fd, F_ULOCK);
}

static int eyescope_lock(void)
{
	int fd;
	int ret_file_lock = -1;
	int ret_mutex_lock = -1;

	if ((fd = open(EYESCOPE_LOCK_FILE, O_CREAT | O_RDWR, S_IRUSR | S_IWUSR)) == -1)
	{
		printf("failed to open lock file %s error %d", EYESCOPE_LOCK_FILE, errno);
		return -1;
	}

	ret_file_lock = file_lock(fd);
	if (ret_file_lock != 0)
		goto Error;

	ret_mutex_lock = pthread_mutex_lock(&scan_mutex);
	if (ret_mutex_lock != 0)
		goto Error;

	if (ret_file_lock == 0 && ret_mutex_lock == 0)
		return fd;

Error:
	if (ret_file_lock == 0)
		file_unlock(fd);
	if (ret_mutex_lock == 0)
		pthread_mutex_unlock(&scan_mutex);

	close(fd);
	return -1;
}

static int eyescope_unlock(int fd)
{
	int ret;

	ret = file_unlock(fd);
	pthread_mutex_unlock(&scan_mutex);
	close(fd);

	return ret;

}

int eyescope_free(eyescope_params_t *params)
{
	int x;

	if (params->eye == NULL)
		return 0;

	for (x = 0; x < params->x_size ; x++)
	{
		if ((params->eye)[x] != NULL)
		{
			free((params->eye)[x]);
			(params->eye)[x] = NULL;
		}
	}

	free(params->eye);
	params->eye = NULL;
	return 0;
}

static int sock_init(char *ifname, int *skfd, struct ifreq *ifr)
{
	int ret = -1;

	if ((*skfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
		goto Exit;

	if (ifname)
	{
		strncpy(ifr->ifr_name, ifname, sizeof(ifr->ifr_name)-1);
		ifr->ifr_name[sizeof(ifr->ifr_name)-1] = '\0';
	}
	else
		strcpy(ifr->ifr_name, "bcmsw");

	if (ioctl(*skfd, SIOCGIFINDEX, ifr) < 0)
		goto Exit;

	ret = 0;

Exit:

	return ret;
}

static uint32_t eye_buf[64][63];

static int scan_merlin_eye(void)
{
	int ret = -1;
	int skfd;
	struct ifreq ifr;
	struct ethctl_data ethctl;
	char *ifname = NULL;

	memset((void *)&ifr, 0, sizeof(struct ifreq));
	memset((void *)&ethctl, 0, sizeof(ethctl));

	if (sock_init(ifname, &skfd, &ifr) < 0)
		goto Exit;

	ethctl.op = ETHSCANEYE; 
	ethctl.sub_port = -1;
	ifr.ifr_data = (void *)&ethctl;

	ethctl.buf_size = 64 * 63 * sizeof(int);
	ethctl.buf = (char *)eye_buf;

	ret = ioctl(skfd, SIOCETHCTLOPS, &ifr);
	if (ret)
		goto Exit;

Exit:
	if (skfd >= 0)
		close(skfd);

	return ret;
}

static int eyescope_calc(eyescope_params_t *params)
{
	int x, y, x0, y0;
	int left = 0, right = 0;
	int top = 0, bottom = 0;
	int max_val = 18350080;

	params->x_size = 64;
	params->y_size = 63;
	x0 = params->x_size / 2;
	y0 = params->y_size / 2;

	params->eye = calloc(params->x_size, sizeof(*params->eye));
	if (!params->eye)
		return -ENOMEM;

	for (x = 0; x < params->x_size ; x++)
	{
		params->eye[x] = malloc(sizeof(*params->eye[x]) * params->y_size);
		if (!params->eye[x])
			return -ENOMEM;

		for (y = 0; y < params->y_size; y++)
		{
			if (eye_buf[x][y] == 0)
				(params->eye)[x][y] = 0;
			else
				(params->eye)[x][y] = (float)eye_buf[x][y] / max_val;
		}
	}

	/* from left to right (phase) */
	for (x = 0; x < params->x_size; x++)
	{
		if (left == 0 && (params->eye)[x][y0] == 0)
			left = x;

		if ((params->eye)[x][y0] == 0)
			right = x;
	}

	/* from bottom to top (voffset) */
	for (y = 0; y < params->y_size; y++)
	{
		if (bottom == 0 && (params->eye)[x0][y] == 0)
			bottom = y;

		if ((params->eye)[x0][y] == 0)
			top = y;
	}

	left = params->phase_start + left * params->phase_step;
	right = params->phase_start + right * params->phase_step;
	top = params->voffset_start + top * params->voffset_step;
	bottom = params->voffset_start + bottom * params->voffset_step;

	params->phase_start = params->phase_start / 64.0;
	params->phase_step = params->phase_step / 64.0;
	params->phase_end = params->phase_end / 64.0;
	params->left = left / 64.0;
	params->right = right / 64.0; 
	params->top = top;
	params->bottom = bottom;

	return 0;
}

int eyescope_scan(eyescope_params_t *params)
{
	int ret = 0;
	int lock_fd;

	lock_fd = eyescope_lock();
	if (lock_fd == -1)
	{
		fprintf(stderr, "\n\n\neyescope library is busy. try again later\n");
		return EXIT_FAILURE;
	}

	params->phase_start = -31;
	params->phase_step = 1;
	params->phase_end = 32;
	params->voffset_start = -202;
	params->voffset_step = 405 / 62.0;
	params->voffset_end = 203;

	ret = scan_merlin_eye();
	if (ret)
		goto Exit;

	ret = eyescope_calc(params);
	if (ret)
		goto Exit;
Exit:
	if (ret)
		eyescope_free(params);
	eyescope_unlock(lock_fd);

	return ret;
}
