/***********************************************************************
 *
 * Copyright (c) 2006-2007  Broadcom Corporation
 * All Rights Reserved
 *
 * <:label-BRCM:2006-2007:DUAL/GPL:standard
 * 
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 * 
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 * 
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 * 
 * :>
 *
 ************************************************************************/

#ifndef __CMS_MSG_MODSW_H__
#define __CMS_MSG_MODSW_H__

#include "cms.h"
#include "cms_msg.h"
#include "cms_params.h"


/*!\file cms_msg_modsw.h
 * \brief defines for Modular Sofware Functionality.
 *
 * Modular Software messages are from             0x10002500-0x100025ff
 *
 */


/*!\enum CmsModSwMsgType
 * \brief  Enumeration of possible message types
 *
 */
typedef enum 
{
   CMS_MSG_REQUEST_DU_STATE_CHANGE              = 0x10002500, /**< request Deployment Unit state change */
   CMS_MSG_REQUEST_EU_STATE_CHANGE              = 0x10002501, /**< request Execution Unit state change */
   CMS_MSG_GET_FILE_FROM_SERVER                 = 0x10002502, /**< get file from file server */
   CMS_MSG_PUT_FILE_TO_SERVER                   = 0x10002503, /**< put file on file server */

   CMS_MSG_RESPONSE_DU_STATE_CHANGE             = 0x10002507, /**< response Deployment Unit state change */
   CMS_MSG_EU_BOOTUP_SETUP                      = 0x10002508, /**< EU bootup notification */

   CMS_MSG_START_EE                             = 0x10002510, /**< start this execution env */
   CMS_MSG_STOP_EE                              = 0x10002511, /**< stop this execution env */
   CMS_MSG_RESTART_EE                           = 0x10002512, /**< request EE restart command */
   CMS_MSG_RESTART_EU                           = 0x10002513, /**< request EU restart command */
   CMS_MSG_REQUEST_EE_SHUTDOWN                  = 0x10002514, /**< request Execution Environment shutdown */
   CMS_MSG_RESPONSE_EE_SHUTDOWN                 = 0x10002515, /**< response Execution Environment shutdown */
   CMS_MSG_REQUEST_PREINSTALL_EE_CHANGE         = 0x10002516, /**< request change operation to preinstall Execution Environment */
   CMS_MSG_EE_RESTARTED_EVENT                   = 0x10002517, /**< EE restarted event */
   CMS_MSG_EE_MODIFY_CONSTRAINTS                = 0x10002518, /**< EE modify constraint event */

   CMS_MSG_EXT_EU_CLIENT_PRIVILEGE_CHANGE       = 0x10002520, /**< tell pmd EU extension client privilege is changed */
   CMS_MSG_GET_EU_DISK_SPACE_IN_USE             = 0x10002521, /**< ask pmd to return the disk space in use by an EU */
   CMS_MSG_REQUEST_EU_STATUS                    = 0x10002522, /**< ask ee manager to return the status and statistics of an EU */
   CMS_MSG_BOOTUP_START_BAS                     = 0x10002523, /**< start bas EU at bootup */
   CMS_MSG_BOOTUP_START_BAS_CLIENT              = 0x10002524, /**< start bas client EU at bootup */
   CMS_MSG_DU_MAX_EXCEED_EVENT                  = 0x10002525, /**< exceed DU max number event */
   CMS_MSG_RESET_EU_RETRYCOUNT                  = 0x10002526, /**< reset EU's autoRestart retryCount */

   CMS_MSG_LINMOSD_NEWFILE                      = 0x10002560, /**< tell linmosd to process a new file */

   CMS_MSG_CONTAINER_STATUS_REFRESH             = 0x10002570, /**< request to refresh container status */
   CMS_MSG_CONTAINER_OOM_EVENT                  = 0x10002571, /**< container out-of-memory event notification */
   CMS_MSG_EU_STATE_CHANGE_EVENT                = 0x10002572, /**< EU state change event notification */
   CMS_MSG_LCM_RESTOREDEFAULT                   = 0x10002573, /**< restore default and clean up all installed packages */

   CMS_MSG_LCM_TEST_METHOD_ECHO                 = 0x100025A0, /**< LCM Test suite master's echo method */
   CMS_MSG_LCM_TEST_METHOD_PING                 = 0x100025A1, /**< LCM Test suite master's ping method */
   CMS_MSG_LCM_TEST_METHOD_PINGDIAG             = 0x100025A2, /**< LCM Test suite master's ping diag method */
   CMS_MSG_LCM_TEST_METHOD_MEMORY               = 0x100025A3, /**< LCM Test suite master's steal memory method. Pass memory size in wordData */
   CMS_MSG_LCM_TEST_METHOD_FLASH                = 0x100025A4, /**< LCM Test suite master's steal flash method. Pass flash size in wordData */
   CMS_MSG_LCM_TEST_METHOD_CREATEDEV            = 0x100025A5, /**< LCM Test suite master's create device method */
   CMS_MSG_LCM_TEST_METHOD_WRITEDEV             = 0x100025A6, /**< LCM Test suite master's write to device method */
   CMS_MSG_LCM_TEST_METHOD_READDEV              = 0x100025A7, /**< LCM Test suite master's read from device method */
   CMS_MSG_LCM_TEST_METHOD_CRASH                = 0x100025A8, /**< LCM Test suite master's crash method */
   CMS_MSG_LCM_TEST_METHOD_DOMATH               = 0x100025A9, /**< LCM Test suite master's do computation method */
   CMS_MSG_LCM_TEST_METHOD_STOPMATH             = 0x100025AA, /**< LCM Test suite master's stop computation method */
   CMS_MSG_LCM_TEST_METHOD_STARTCPUDEMO         = 0x100025AB, /**< LCM Test suite master's start cpu demo method. Pass demo duration (millisecond) in wordData */
   CMS_MSG_LCM_TEST_METHOD_GETCPUDEMO           = 0x100025AC, /**< LCM Test suite master's get cpu demo result method. unsigned long long cnt[2] will be returned. cnt[0] is lcmRobot and cnt[1] is lcmSuperRobot */
   CMS_MSG_LCM_TEST_METHOD_GETMEMORYRESULT      = 0x100025AD, /**< LCM Test suite master's get steal memory result method. Refer to MemoryResultEntry_t for return parameters */
   CMS_MSG_LCM_TEST_METHOD_FLASH2               = 0x100025AE, /**< LCM Test suite master's steal flash version 2 method. Pass flash size in wordData */
   CMS_MSG_LCM_TEST_METHOD_GETFLASHRESULT       = 0x100025AF, /**< LCM Test suite master's get steal flash result method */
   CMS_MSG_LCM_TEST_METHOD_CLEANTEST            = 0x100025B0, /**< LCM Test suite master's cleanup test result method */
   CMS_MSG_LCM_TEST_METHOD_FREERESOURCE         = 0x100025B1, /**< LCM Test suite master's free up resource method */
   CMS_MSG_LCM_TEST_ROBOT_CONSUME_MEMORY        = 0x100025B2, /**< LCM Test suite robot update memory consumption */
   CMS_MSG_LCM_TEST_ROBOT_CONSUME_FLASH         = 0x100025B3, /**< LCM Test suite robot update flash consumption */
   CMS_MSG_LCM_TEST_ROBOT_CONSUME_COMPUTATION   = 0x100025B4, /**< LCM Test suite robot update doMath computation count */
   CMS_MSG_LCM_TEST_ROBOT_GET_COMPUTATION_CNT   = 0x100025B5, /**< LCM Test suite robot returns current doMath computation count (unsigned long long)*/
   CMS_MSG_LCM_GET_TBL_FROM_DB_REQUEST          = 0x100025C0, /**< Request LCM EE, DU, EU tables from the LCM_MD database */
} CmsModSwMsgType;



/** Data body for CMS_MSG_REQUEST_DU_STATE_CHANGE message type.
 *
 */
typedef struct
{
   char operation[BUFLEN_32];   /**< Required: Install, Update, Uninstall, install_at_bootup */
   char URL[BUFLEN_1024]; /**< Optional: Location of DU to be installed/update */
   char UUID[BUFLEN_40];    /**< Required: Unique ID to describe DU,36 bytes */
   char username[BUFLEN_256]; /**< Optional username for file server */
   char password[BUFLEN_256]; /**< Optional password for file server */
   char execEnvFullPath[BUFLEN_256]; /**< Required for install: FullPath to the Exec Env */
   char version[BUFLEN_32]; /**< Optional: Version of DU */
   char requiredRoles[BUFLEN_1024]; /**< Optional: the roles required by this command. This param
                                        is only applicable to USP  */
   char optionalRoles[BUFLEN_1024]; /**< Optional: the additional roles required by this command.
                                        It is only applicable to USP */
   UINT16 reqId;               /**< Optional: track req number */
   UBOOL8 privileged;               /**< Privileged */
   char registerTrustPaths[BUFLEN_1024];  /**< Optional: registerTrustPaths */
} DUrequestStateChangedMsgBody;



/*!\Software modules operation defines
 */
#define SW_MODULES_OPERATION_INSTALL              "install"
#define SW_MODULES_OPERATION_UNINSTALL            "uninstall"
#define SW_MODULES_OPERATION_UPDATE               "update"
#define SW_MODULES_OPERATION_START                "start"
#define SW_MODULES_OPERATION_STOP                 "stop"
#define SW_MODULES_OPERATION_INSTALL_AT_BOOTUP    "installBootup"
#define SW_MODULES_OPERATION_START_AT_BOOTUP      "startBootup"
#define SW_MODULES_OPERATION_LB                   "LB"
#define SW_MODULES_OPERATION_UPDATE_PRIVILEGE     "updatePrivilege"
#define SW_MODULES_OPERATION_DELETE_PRIVILEGE     "deletePrivilege"


/** Data body for CMS_MSG_RESPONSE_DU_STATE_CHANGE message type.
 *
 */
typedef struct
{
   char operation[BUFLEN_32];     /**< Install, Update, Uninstall, install_at_bootup */
   char URL[BUFLEN_1024];         /**< Location of DU to be installed/update */
   char UUID[BUFLEN_40];          /**< Unique ID to describe DU,36 bytes */
   char DUlist[BUFLEN_256];       /**< list of comma seperated DU bundle ID */
   char version[BUFLEN_32];       /**< Version of DU */
   char currentState[BUFLEN_32];  /**< Current state (Installed, Uninstalled, Failed) of DU */
   UBOOL8 resolved;               /**< Resolved */
   char EUlist[BUFLEN_1024];      /**< list of comma seperated EU bundle ID */
   char startTime[BUFLEN_64];	  /**< X_BROADCOM_COM_startTime */
   char completeTime[BUFLEN_64];  /**< X_BROADCOM_COM_completeTime */
   int faultCode;
   UINT16 reqId;
   char uspEndpointId[BUFLEN_64];
} DUresponseStateChangedMsgBody;


/** Data body for CMS_MSG_REQUEST_EU_STATE_CHANGE message type.
 *
 */
typedef struct
{
   char operation[BUFLEN_32];   /**< Install, Update, Uninstall */
   char name[BUFLEN_32];        /**< Name of EU */
   char euid[BUFLEN_64];        /**< EUID of EU */
   char version[BUFLEN_64];     /**< EU version */
} EUrequestStateChangedMsgBody;


/** Data body for CMS_MSG_REQUEST_EU_STATUS message type.
 *
 */
typedef struct
{
   char eeBusInfo[MAX_MDM_SINGLE_FULLPATH_BUFLEN];  /**< Execution Environment Bus Info */
   char execEnvLabel[BUFLEN_64];                /**< Execution Environment Label */
} EUstatusRequestMsgBody;


/** Data body for CMS_MSG_REQUEST_EU_STATUS message reply.
 *
 */
typedef struct
{
   char status[BUFLEN_32];          /**< EU status: Idle, Starting, Active, Stopping */
   char execFaultCode[BUFLEN_32];   /**< Execution Fault Code: NoFault, FailureOnStart,
                                         FailureOnAutoStart, FailureOnStop,
                                         FailureWhileActive, DependencyFailure,
                                         UnStartable */
   char execFaultMsg[BUFLEN_256];   /**< Execution Fault Message */
   SINT32 diskSpaceInUse;           /**< Disk space in use by EU */
   SINT32 memoryInUse;              /**< Memory in use by EU */
   SINT32 retcode;                  /**< BcmRet code */
} EUstatusReplyMsgBody;


/** Data body for CMS_MSG_EXT_EU_CLIENT_PRIVILEGE_CHANGE message type.
 *
 */
typedef struct
{
   char operation[BUFLEN_32];                   /**< Install, Update, Uninstall */
   char username[BUFLEN_32+1];                  /**< username of EU */
   char fullPath[MAX_MDM_SINGLE_FULLPATH_BUFLEN];   /**< CMS full path of EU */
} ExtEuClientPrivilegeChangedMsgBody;


/** Data body for CMS_MSG_REQUEST_EU_STATE_CHANGE message type.
 *
 */
typedef struct
{
   char euName[BUFLEN_32];        /**< Name of EU */
   char euid[BUFLEN_64];          /**< EUID of EU */
   char username[BUFLEN_32+1];    /**< username of EU */
   char duName[BUFLEN_32];        /**< Name of DU */
} EUBootupNotificationMsgBody;


/** Data body for CMS_MSG_REQUEST_EE_SHUTDOWN message type.
 *
 */
typedef struct
{
   char operation[BUFLEN_32];   /**< Update, Uninstall */
   char fullPath[BUFLEN_256];   /**< Required for update or uninstall: FullPath to the Exec Env */
   char appName[BUFLEN_32];     /**< Required for update: EE application name to be updated */
   int faultCode;               /**< Return error code */
} EErequestShutdownMsgBody;


/** Data body for CMS_MSG_START_EE message type.
 *
 */
typedef struct
{
   char fullPath[BUFLEN_256];   /**< FullPath to the Exec Env */
} EErequestStartMsgBody;


/** Data body for CMS_MSG_STOP_EE message type.
 *
 */
typedef struct
{
   char fullPath[BUFLEN_256];   /**< FullPath to the Exec Env */
} EErequestStopMsgBody;


typedef enum 
{
   EE_RESTART_NONE     = 0,
   EE_RESTART_NO_FORCE = 1,
   EE_RESTART_FORCE    = 2,
   EE_RESTART_MAX
} EERestartFlagType;


/** Data body for CMS_MSG_RESTART_EE message type.
 *
 */
typedef struct
{
   char alias[BUFLEN_64];
   UBOOL8 force;
} EERestartCommandMsgBody;


/** Data body for CMS_MSG_EE_RESTARTED_EVENT message type.
 *
 */
typedef struct
{
   char fullPath[BUFLEN_256];        /**< FullPath to the Exec Env */
   char restartTime[BUFLEN_64];     /**< The time at which the restart was initiated */
   char restartReason[BUFLEN_256];  /**< The parameter of Restart() command */
} EERestartedEventBody;


/** Data body for CMS_MSG_EE_MODIFY_CONSTRAINTS message type.
 *
 */
typedef struct
{
   char fullPath[BUFLEN_256];        /**< FullPath to the Exec Env */
   int diskSpace;                    /**< old AllocatedDiskSpace */
   int memory;                       /**< old AllocatedMemory */
   int cpuPercent;                   /**< old AllocatedCPUPercent */
} EEModifyConstraintCmdBody;


/** Data body for CMS_MSG_RESTART_EU message type.
 *
 */
typedef struct
{
   char euid[BUFLEN_64];
} EURestartCommandMsgBody;


/** Data body for CMS_MSG_RESET_EU_RETRYCOUNT message type.
 *
 */
typedef struct
{
   char euid[BUFLEN_64];
} EUResetRetryCountMsgBody;


/** Data body for CMS_MSG_GET_EU_DISK_SPACE_IN_USE message type.
 *
 */
typedef struct
{
   char euDir[BUFLEN_128];    /**< EU directory. e.g. "/du/cwmp-1/app_cwmpd" */
} EUdiskSpaceInUseMsgBody;

/** Data body for CMS_MSG_GET_EU_DISK_SPACE_IN_USE message reply.
 *
 */
typedef struct
{
   SINT32 diskSpaceInUse;  /**< disk space in use by EU */
} EUdiskSpaceInUseReplyBody;

/** Data body for CMS_MSG_GET_EE_AVAILABLE_DISK_SPACE message reply.
 *
 */
typedef struct
{
   SINT32 availableDiskSpace; /**< EE available disk space */
} EEavailableDiskSpaceReplyBody;


/** Data body for CMS_MSG_CONTAINER_OOM_EVENT message type.
 *
 */
typedef struct
{
   char containerName[BUFLEN_64];
} ContainerOomEventMsgBody;


/** Data body for CMS_MSG_DU_MAX_EXCEED_EVENT message type.
 *
 */
typedef struct
{
   SINT32 duMaxNum;
} DUExceedEventMsgBody;



/** Preinstall message defines. 
 *
 */
typedef enum 
{
   // last one from above CmsModSwMsgType 
  //  CMS_MSG_PREINSTALLED_DU                      = 0x10002560
    
   CMS_MSG_PREINSTALLED_DU       = 0x10002590,  /**< tell EE to preinstall the DUs */
} CmsModSwMsgPreinstallType;

/** Data body for CMS_MSG_PREINSTALL_DU message type.
 *
 */
typedef struct
{
   char preinstalTarballDir[BUFLEN_1024]; /**< Required for preinstall: FullPath to the DU tarball */
} PreinstallDuMsgBody;


/** Data body for CMS_MSG_EU_STATE_CHANGE_EVENT message type.
 *
 */
typedef struct
{
   char name[BUFLEN_32];    /**< name of EU */
   char reason[BUFLEN_32];  /**< reason of the state change */
   char time[BUFLEN_32];    /**< time of the state change */
} EuStateChangedMsgBody;


/** Data body for CMS_MSG_LCM_TEST_METHOD_GETMEMORYRESULT message type.
 * Return message body will have an integer to indicate number of entries
 * and followed by the entry information
 *
 */
typedef struct
{
   char name[BUFLEN_32];   /**< consumer's name */
   unsigned long bytes;    /**< total consumed memory size */
} MemoryResultEntry_t;


typedef struct {
   char id[BUFLEN_64];
   char name[BUFLEN_64];
   char status[BUFLEN_32];
   char pid[BUFLEN_32];
   char cpu_use[BUFLEN_64];
   char mem_use[BUFLEN_64];
   char interface[BUFLEN_32];
   char ipv4_addrs[BUFLEN_256+BUFLEN_4];
   char ports[BUFLEN_64];
   char byte_sent[BUFLEN_64];
   char byte_received[BUFLEN_64];
} CONTAINER_INFO, *PCONTAINER_INFO;

typedef struct
{
   char eeContainer[BUFLEN_64];
   char euContainer[BUFLEN_64];
} ContainerStatusMsgBody;

typedef struct
{
   CmsRet ret;
   CONTAINER_INFO info;
} ContainerStatusReplyBody;

/* currently, all tables are returned regardless of what the table name is */
typedef struct
{
   char tableName[BUFLEN_64]; /* LCM_TBL_NAME_* defined in lcmDatabase.h */
} LcmGetTblFromDbRequest;

/* This structure is followed by an array of EE, DU, and EU tables in this exact order */
typedef struct
{
   UINT32 numberOfEEentries;  /* number of EE entries in the table of the response*/
   UINT32 numberOfDUentries;  /* number of DU entries in the table of the response*/
   UINT32 numberOfEUentries;  /* number of EU entries in the table of the response*/   
} LcmGetTblFromDbResponse;

#endif /* __CMS_MSG_MODSW_H__ */
