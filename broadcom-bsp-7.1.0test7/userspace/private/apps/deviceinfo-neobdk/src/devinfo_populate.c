/***********************************************************************
 *
 *
<:copyright-BRCM:2026:proprietary:standard

   Copyright (c) 2026 Broadcom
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
 *
 ************************************************************************/


#include <amxc/amxc_macros.h>
#include <amxc/amxc.h>
#include <amxp/amxp.h>
#include <amxo/amxo.h>

#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>
#include <amxd/amxd_object_event.h>
#include <amxd/amxd_transaction.h>
#include <amxd/amxd_action.h>

#include "devinfo_populate.h"
#include "devinfo_probe.h"
#include "devinfo_main.h"

#include "sysutil.h"



#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#define BUFLEN 32

void devinfo_populate_processor() {

	
	amxd_dm_t *dm = devinfo_get_dm();

	amxc_var_t v_architecture;
	amxc_var_t v_alias;
	amxd_trans_t transaction;

	amxc_var_init(&v_architecture);
	amxc_var_init(&v_alias);

	amxd_trans_init(&transaction);
	amxd_trans_set_attr(&transaction, amxd_tattr_change_ro, true);


	/* find the template object DeviceInfo.Processor[], retrive handler */
	amxd_object_t *pObj=
		amxd_object_findf(amxd_dm_get_root(dm),"DeviceInfo.Processor");

	if (!pObj) goto exit;

	unsigned int cpu_index, cpu_num;
	UINT32 freq;
	char tmpbuf[BUFLEN]; /* BUFLEN should be 32 as it's described in sysutil.h */

	cpu_num = sysUtil_getNumCpuThreads();

	for (cpu_index=0; cpu_index < cpu_num; cpu_index++) {

		amxd_trans_select_object(&transaction, pObj);
		amxd_trans_add_inst(&transaction, 0, NULL);

		snprintf(tmpbuf, BUFLEN, "cpu-%d",cpu_index); 
		amxc_var_set(cstring_t, &v_alias, tmpbuf);
		amxd_trans_set_param(&transaction, "Alias", &v_alias);
		if (sysUtil_getCpuInfo(cpu_index, &freq, tmpbuf) !=
		    BCMRET_SUCCESS) 
			continue;
		amxc_var_set(cstring_t, &v_architecture, tmpbuf);
		amxd_trans_set_param(&transaction, "Architecture", &v_architecture);
	}

	if(amxd_trans_apply(&transaction, dm) != amxd_status_ok)
		goto exit;

exit:
	amxd_trans_clean(&transaction);
	amxc_var_clean(&v_alias);
	amxc_var_clean(&v_architecture);
}

