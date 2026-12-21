/*
 * WLMNGR related definitions and API prototypes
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
 */

 /**
 *  @file  wlcsm_lib_wlmngr.h
 *  @brief WLMNGR related definisions and API prototypes
 *
 */

#ifndef __WLCSM_WLMNGR_H__
#define __WLCSM_WLMNGR_H__
/** NOTE, THE ORDER OF THE COMMANDS SHOULD BE COHERENT TO THE HANDLER ARRAY
 * * ASSIGNEMENT
 * * ~~~
 * *    static MNGR_CMD_HANDLER g_mngr_cmd_handlers[]= {
 * *            _wlmngr_handle_wlcsm_cmd_restart,
 * *    };
 * * ~~~
 * *  so far there is only one command
 * **/
#ifndef BUILD_RDKWIFI
typedef enum {
	WLCSM_MNGR_CMD_RESTART = 1,		/**< applicaiton request wlmngr to restart */
	WLCSM_MNGR_CMD_UPDATE_STALIST,		/**< applicaiton request wlmngr to update it STA lists- from wlevt*/
	WLCSM_MNGR_CMD_VALIDATE_DM_VAR,		/**< applicaiton request wlmngr to validate dm var which in oid object*/
	WLCSM_MNGR_CMD_GET_DM_VAR,		/**< applicaiton request wlmngr to get dm var which in oid object*/
	WLCSM_MNGR_CMD_SET_DM_VAR,		/**< applicaiton request wlmngr to set dm var which in oid object*/
	WLCSM_MNGR_CMD_REG_DM_EVENT,		/**< register/deregister event to dm*/
	WLCSM_MNGR_CMD_START_SECURITY_DAEMONS,	/**< application request wlmngr to start security deamons */
	WLCSM_MNGR_CMD_STOP_SECURITY_DAEMONS,	/**< application request wlmngr to stop security deamons */
	WLCSM_MNGR_CMD_SAVE_NVRAM,		/**< application request wlmngr to save NVRAM */
	WLCSM_MNGR_CMD_WIFI_HAL_STARTED,	/**< application request wlmngr to indicate RDKB wifi hal started */
	WLCSM_MNGR_CMD_RESTART_ACSD,		/**< application request to restart ACSD */
	WLCSM_MNGR_CMD_LAST,
} WLCSM_MNGR_CMD;
#else
typedef enum {
    WLCSM_MNGR_CMD_VALIDATE_DM_VAR=1,   /**< applicaiton request wlmngr to validate dm var which in oid object*/
    WLCSM_MNGR_CMD_GET_DM_VAR,          /**< applicaiton request wlmngr to get dm var which in oid object*/
    WLCSM_MNGR_CMD_SET_DM_VAR,          /**< applicaiton request wlmngr to set dm var which in oid object*/
    WLCSM_MNGR_CMD_UPDATE_STALIST,      /**< applicaiton request wlmngr to update it STA lists- from wlevt*/
    WLCSM_MNGR_CMD_LOCK_DELIMITER,      /**< delimiter to seperate cmd needs lock in setvar or not */
    WLCSM_MNGR_CMD_RESTART,             /**< applicaiton request wlmngr to restart */

    WLCSM_MNGR_CMD_REG_DM_EVENT,        /**< register/deregister event to dm*/
    WLCSM_MNGR_CMD_DMSETDBGLEVEL,       /**< dm set debug level*/
    WLCSM_MNGR_CMD_NETHOTPLUG,          /**< NETwork hotplug event*/
    WLCSM_MNGR_CMD_HALT_RESTART,        /**< halt restart until it is commanded to resume*/
    WLCSM_MNGR_CMD_RESUME_RESTART,      /**< resume normal wl restart routine */

    WLCSM_MNGR_CMD_START_SECURITY_DAEMONS,  /**< application request wlmngr to start security deamons */
    WLCSM_MNGR_CMD_STOP_SECURITY_DAEMONS,   /**< application request wlmngr to stop security deamons */
    WLCSM_MNGR_CMD_SAVE_NVRAM,              /**< application request wlmngr to save NVRAM */
    WLCSM_MNGR_CMD_WIFI_HAL_STARTED,        /**< application request wlmngr to indicate RDKB wifi hal started */
    WLCSM_MNGR_CMD_RESTART_ACSD,            /**< application request to restart ACSD */
    WLCSM_MNGR_CMD_LAST,
} WLCSM_MNGR_CMD;
#endif /*  BUILD_RDKWIFI */

#define WLCSM_MNGR_RESTART_SAVEDM    (1)
#define WLCSM_MNGR_RESTART_NOSAVEDM  (0)

typedef enum {
    WLCSM_MNGR_RESTART_HTTPD,		/**< restart coming from HTTPD */
    WLCSM_MNGR_RESTART_NVRAM,		/**< restart coming from NVRAM */
    WLCSM_MNGR_RESTART_FROM_MDM,	/**< beyond this are MDM changed for restart */
    WLCSM_MNGR_RESTART_TR69C,		/**< restart coming from TR69C */
    WLCSM_MNGR_RESTART_MDM,		/**< restart coming from  MDM */
} WLCMS_MNGR_RESTART_ENUM;

/** DM related event   */
typedef enum {
    /*  NOTE: have to start from 0, DO NOT CHANGE IT!!! */
    WLCSM_DM_MNGR_EVENT_STAS_CHANGED = 0, /**<  when associated device number changes */
    WLCSM_DM_MNGR_EVENT_OBJ_MODIFIED, /**< when any parameter get changed */
    WLCSM_DM_MNGR_EVENT_LAST
} WLCSM_DM_MNGR_EVENT;

/* sub_idx format whne it is in cmd [0-7]sub_idx cmd[8-15]command, [16-23]source[optional] */
#define WLCSM_MNGR_CMD_GET_IDX(idx)                             ((idx) & 0xf)
#define WLCSM_MNGR_CMD_SET_IDX(target,idx)                      (target) = (((target) & (~0xf)) | idx)

#define WLCSM_MNGR_CMD_GET_AP_IDX(idx)                          ((idx >> 4) & 0xf)
#define WLCSM_MNGR_CMD_SET_AP_IDX(target,idx)                   (target) = (((target) & (~0xf0)) | (idx << 4))

#define WLCSM_MNGR_CMD_GET_CMD(idx)                             ((idx >> 8) & 0xff)
#define WLCSM_MNGR_CMD_SET_CMD(target,idx)                      (target) = (((target) & (~0xff00)) | (idx << 8))

#define WLCSM_MNGR_CMD_GET_SOURCE(idx)                          ((idx >> 16) & 0xff)
#define WLCSM_MNGR_CMD_SET_SOURCE(target,idx)                   (target) = (((target) & (~0xff0000)) | (idx << 16))

#define WLCSM_MNGR_CMD_GET_WAIT(idx)                            (idx & 0x1000000)
#define WLCSM_MNGR_CMD_SET_WAIT(target)                         (target) = ((target) | (1 << 24))

#define WLCSM_MNGR_CMD_GET_SAVEDM(idx)                          (idx & 0x2000000)
#define WLCSM_MNGR_CMD_SET_SAVEDM(target)                       (target) = ((target) | (1 << 25))

#define WLCSM_MNGR_CMD_GET_RESET_RADIO(idx)                     (idx & 0x4000000)
#define WLCSM_MNGR_CMD_SET_RESET_RADIO(target)                  (target) = ((target) | (1 << 26))

#define WLCSM_MNGR_CMD_GET_RESET_AP(idx)                        (idx & 0x8000000)
#define WLCSM_MNGR_CMD_SET_RESET_AP(target)                     (target) = ((target) | (1 << 27))

/*************************************************************//**
 * @brief calling wl restart from other applications
 *
 * This API is used when other applications change the configuraiton and
 * need a wireless reconfiguration to restart. it will call this API.
 **************************************************************/
int wlcsm_mngr_restart(unsigned int radio_idx, unsigned int source, int savedm, int wait);

/*************************************************************//**
 * @brief calling wl restart from other applications
 *
 * This API is used when other applications intend to reset the specified radio
 * to its default configurations.
 **************************************************************/
int wlcsm_mngr_reset_radio(unsigned int radio_idx, unsigned int source);

/*************************************************************//**
 * @brief calling wl restart from other applications
 *
 * This API is used when other applications intend to reset the specified ap
 * to its default configurations.
 **************************************************************/
int wlcsm_mngr_reset_ap(unsigned int radio_idx, unsigned int ap_idx, unsigned int source);

/*************************************************************//**
 * @brief calling wlmngr to update its maintained STA lists
 *
 * This API is used when other application(mostly wlevt) noticed associated STA
 * changes, it will notifiy wlmngr to update the associated lists.
 **************************************************************/
int wlcsm_mngr_update_stalist(unsigned int radio_idx, unsigned int sub_idx, void *value, int len);

/*************************************************************//**
 * @brief calling wlmngr to run certian cmds
 *
 * This API is used for applications to send commands to wireless
 * lan manager,the result will returned in the value paramater.
 *
 **************************************************************/
int wlcsm_mngr_run_cmd(unsigned int radio_idx, unsigned int sub_idx, unsigned int source, WLCSM_MNGR_CMD cmd, char *value);

/*************************************************************//**
 * @brief setting wireless configuration parameters
 *
 * This API is used when other applications try to set wireless parameters values,certainly
 * based on the name of each parameters.
 *
 * TODO: provide a list of parameter names with description. [This can be genreated from TR181 data
 * model which new wlmngr is based on]
 **************************************************************/
int wlcsm_mngr_set(unsigned int radio_idx, unsigned int sub_idx, char *name, char *value);

/*************************************************************//**
 * @brief setting wireless configuration parameters by datamodel oid and offset
 *
 * This API is used when other applications try to set wireless parameters values,
 * based on the datamodel's oid and offset,this set will first do validation and set
 * return success(0) if ok, return error when validation fails
 *
 **************************************************************/
int wlcsm_mngr_dm_set(unsigned int radio_idx, unsigned int sub_idx, unsigned int oid, unsigned short offset, char *value);

/*************************************************************//**
 * @brief validate wireless configuration parameters by datamodel oid and offset
 *
 * This API is used when other applications try to validate wireless parameters values,
 * based on the datamodel's oid and offset,it won't change the value at all
 *
 **************************************************************/
int wlcsm_mngr_dm_validate(unsigned int radio_idx, unsigned int sub_idx, unsigned int oid, unsigned short offset, char *value);

/*************************************************************//**
 * @brief get wireless configuration parameters by datamodel oid and offset
 *
 * This API is used when other applications try to get wireless parameters values,
 * based on the datamodel's oid and offset,it won't change the value at all
 *
 * Note: There are some runtime information may not updated in DM, but it definitely
 * can be available from wlmngr, thus this API will be able to get the values.
 *
 **************************************************************/
char *wlcsm_mngr_dm_get(unsigned int radio_idx, unsigned int sub_idx, unsigned int oid, unsigned short offset, char *varValue);

/*************************************************************//**
 * @brief getting wireless configuration parameters
 *
 * This API is used when other applications try to retrive wireless parameters values,certainly
 * based on the name of each parameters.
 *
 **************************************************************/
char *wlcsm_mngr_get(unsigned int radio_idx, unsigned int sub_idx, char *name, char *varValue);
char *wlcsm_mngr_safe_get(unsigned int radio_idx, unsigned int sub_idx, char *name, char *varValue);

char *wlcsm_mngr_ext_get(unsigned int radio_idx, unsigned int sub_idx, char *name, char *value);

/*************************************************************//**
 * @brief  used to send cmd request to wlmngr,such as restart and request
 *
 * This API is used when other applications want to send request to wlmngr
 * for wireless related controls.
 *
 **************************************************************/
void *wlcsm_mngr_cmd(unsigned int radio_idx, unsigned int sub_idx, WLCSM_MNGR_CMD cmd, void *value);

/*************************************************************//**
 * @brief get to know the datamodel name
 *
 **************************************************************/
char *wlcsm_mngr_get_dmname(char *varValue);

/*************************************************************//**
 * @brief  used to enable/disable notification to dm module
 *
 * This API is used when an application tries to enable/disable DM notification
 * when some event happent, these events are defined in ::WLCSM_DM_MNGR_EVENT .
 *
 **************************************************************/
int wlcsm_mngr_dm_register_event(WLCSM_DM_MNGR_EVENT event, int to_reigster);
#endif /* __WLCSM_WLMNGR_H__ */
