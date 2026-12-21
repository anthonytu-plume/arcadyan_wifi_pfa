/***********************************************************************
 *
 *  Copyright (c) 2020  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:standard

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


#include <string.h>
#include <stdlib.h>

#include "lock.h"

/* ============  Global Var  ============ */

/* ============  Function  ============ */


int Lock_Container_init(Lock_Container_p lock_p)
{
	if (lock_p)
	{
		pthread_mutexattr_t attr;

		memset((void*)lock_p, 0x00, sizeof(Lock_Container));

		/* initialize the mutex */
		if (pthread_mutexattr_init(&attr)) {
			ERROR("error initializing mutex attributes");
			return RET_FAIL;
		}
		pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
		pthread_mutexattr_setprotocol(&attr, PTHREAD_PRIO_INHERIT);

		lock_p->owner = -1;

		if (pthread_mutex_init(&(lock_p->lock), &attr))
			ERROR("error initializing global mutex");

		pthread_mutexattr_destroy(&attr);

		return RET_OK;
	}

	return RET_FAIL;
}


int Lock_Container_Acquire(Lock_Container_p lock_p)
{
	if (lock_p)
	{
		pthread_mutex_lock(&(lock_p->lock));

		lock_p->owner = util_gettid();

		return RET_OK;
	}

	return RET_FAIL;
}

#if 0
int Lock_Container_Acquire_timeout(Lock_Container_p lock_p, int timeout)
{
	if (lock_p)
	{
		if (pthread_mutex_trylock(&(lock_p->lock)))
		{

		}

		lock_p->owner = util_gettid();

		return RET_OK;
	}

	return RET_FAIL;
}
#endif /* TBD */

int Lock_Container_Release(Lock_Container_p lock_p)
{
	if (lock_p)
	{
		/*
		 * CID 120777: (#2 of 2): Data race condition (MISSING_LOCK)
		 * missing_lock: Accessing lock_p->owner without holding lock Lock_Container.lock.
		 * Elsewhere, Lock_Container.owner is written to with Lock_Container.lock
		 * held 1 out of 3 times (1 of these accesses strongly imply that it is necessary).
		 *
		 * It's false positive. We can't call pthread_mutex_lock() to protect the read of
		 * owner because we're supposed to already own the lock (this is a Release
		 * function). The design assumes that the caller has already acquired the lock
		 * via Lock_Container_Acquire() before calling Lock_Container_Release()
		 */
		/* coverity[missing_lock] */
		lock_p->owner = -1;
		pthread_mutex_unlock(&(lock_p->lock));

		return RET_OK;
	}

	return RET_FAIL;
}
