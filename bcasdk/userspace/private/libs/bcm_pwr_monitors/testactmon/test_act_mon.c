/***********************************************************************
 *
 *  Copyright (c) 2024  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:standard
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
#include "act_mon_common.h"

/************** E X T E R N  F U N C T I O N S *************/

/***************** T Y P E S  D E F I N I T I O N S ***************/

/************* F O R W A R D  D E C L A R A T I O N S *************/
/***** C A L L B A C K S ******/
static void *monitor(void *in);
static idlepwrd_status_t start_async_monitor(void *in);
static idlepwrd_status_t stop_async_monitor();
static bcm_system_act_state_t get_test_state();

/******* H E L P E R S ********/

/************** S T A T I C & G L O B A L  D A T A ****************/
/**
 * @brief
 */
static ipc_data_t local_data = {
    .tid = (pthread_t)-1,
    .pib = 
    {
        .id = -1,
    },
    .state = _BSPS_ACTIVE,
};
/**************************** A P I ******************************/
/**
 * @brief Main & single library method which returns a structure of API callbacks
 * @param argc 
 * @param argv 
 * @param in_data 
 * @return activity_func_set_t* 
 */
activity_func_set_t *bcm_activity_init(int argc, char **argv, void **in)
{

    activity_func_set_t *fs = NULL;

    print_log(TRACE, "Start");

    static activity_func_set_t api = {
        .start = start_async_monitor,
        .stop = stop_async_monitor,
        .get_state = get_test_state,
    };
    fs = &api;
    set_publisher_info_block(&local_data.pib, &(*((ipc_data_t **)in))->pib);

    print_log(TRACE, "End");

    return fs;
}
/********************** C A L L B A C K S ************************/
/**
 * @brief
 * @param in
 * @return void*
 */
static void *monitor(void *in)
{

    int mon_time = 3;

    print_log(TRACE, );

    for (; TRUE == g_data.do_run; sleep(mon_time))
    {
        switch (local_data.pib.get_mon_state(local_data.pib.id))
        {
        case _BSPS_ACTIVE:
        {
            print_log(TRACE, "To idle + sleep 10 secs");
            local_data.pib.notify(_BSPS_IDLE, local_data.pib.id, __SHORT__FILE__NAME__);
            mon_time = 10;
        }
        break;
        case _BSPS_IDLE:
        {
            print_log(TRACE, "To active + sleep 3 secs");
            mon_time = 3;
            local_data.pib.notify(_BSPS_ACTIVE, local_data.pib.id, __SHORT__FILE__NAME__);
        }
        break;
        default:
            print_log(TRACE, );
            break;
        }
    }
    print_log(TRACE, );
    return NULL;
}
/**
 * @brief 
 * @param in 
 * @return idlepwrd_status_t 
 */
static idlepwrd_status_t start_async_monitor(void *in __attribute__ ((unused)))
{
    return start_generic_async_mon(&local_data, monitor);
}
/**/
static idlepwrd_status_t stop_async_monitor()
{
    idlepwrd_status_t ips;
    print_log(DBG, "Start");
    ips = (0 != euthanise_thread(&local_data.tid)) ? _IPDSS_ERROR : _IPDSS_OK;
    print_log(DBG, "End %s", GET_PWR_STATE_STATUS_DESC(ips));
    return ips;
}
/**
 * @brief Get the test state object
 * @return bcm_system_act_state_t
 */
static bcm_system_act_state_t get_test_state()
{

    return (TRUE == g_data.do_run) ? local_data.pib.get_mon_state(local_data.pib.id) : _BSPS_TERMINATE;
}
/**************************** H E L P E R S ***********************/
