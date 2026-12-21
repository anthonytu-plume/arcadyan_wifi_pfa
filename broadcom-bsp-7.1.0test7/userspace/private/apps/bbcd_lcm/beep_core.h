/***********************************************************************
 *
 *  Copyright (c) 2023  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:standard 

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

#ifndef __HEADER_BEE__
#define __HEADER_BEE__

#include "beepkg.h"
#include "config.h"

#define BIT_PROGRAM           0x01
#define BIT_SUPROGRAM         1 << 1
#define BIT_NONE              0
#define BIT_BOTH              (BIT_PROGRAM | BIT_SUPROGRAM)

#define DU_INSTALLED        (1)
#define DU_UNINSTLD         (2)

#define EU_STOPPED    (0)
#define EU_STARTED    (1)

#define EE_ACTIVE             (1)
#define EE_INACTIVE        (2)

#define SPLITTER_NAME    "|"

#define ERRMSG_EE_UNINSTALLED        ("has NOT been installed. Please install it in BEEP\\EE Life-Cycle\\Repository tab first")
#define ERRMSG_EE_INACTIVE                 ( "has been disabled. Please enable it first")

#define TYPE_INFO_EU          (1)
#define TYPE_INFO_DU          (2)

typedef enum _SupportedEE
{
   EE_MIN = 0, 
   EE_HOSTEE = EE_MIN,
   EE_BEE,
   EE_OPENWRT,
   EE_OSGI,
   EE_EXAMPLE,
   EE_EXAMPLE2,
   EE_EXAMPLE3,
   /*Add new if any*/
   EE_MAX = EE_EXAMPLE3,  /*Change this when new EE added*/
   EE_NBR,
   EE_INVALID = EE_NBR + 1,
}SupportedEE;

typedef enum _EECapbility
{
   /*EE can be uninstalled*/
   EE_SUPPORT_RMV =  (1<< 0),
   
   /*EE can be updated*/
   EE_SUPPORT_UGD =   (1<<1),
   
   /*EE supports launching EU in container. But if EE itself runs in 
   * container or not, please check eeContainerName. if EE's
   * container name is NULL, it means the EE has no container. for 
   * example, HOST_EE. but Docker or OSGi need to be define later
   */
   EE_SUPPORT_CONT = (1<<2),
}EECapbility;

typedef enum _Event
{ 
   EVTMIN = 0, 
   INSTALL = EVTMIN,
   UPDATE,
   UNINSTALL,
   STOP,
   START, 
   EVTMAX = START,
   EVTNBR,
}Event;

typedef enum _Object
{
   OBJMIN = 0,
   OBJEE = OBJMIN,
   OBJDU,
   OBJEU,
   OBJMAX = OBJEU,
   OBJNBR,
}Object;

/*Key in container info*/
#define KEY_MEM_USE           "Memory use:"
#define KEY_CNTR_STATE        "State:"
#define KEY_STATE_STOPPED     "STOPPED"
#define KEY_MSIZE_KB          "KiB"
#define KEY_MSIZE_MB          "MiB"
#define KEY_OVERLAY           "overlay"

#define NAME_PACKAGE          "lcmTestSuite"
#define NAME_MASTER           "lcmMaster"
#define NAME_ROBOT            "lcmRobot"
#define NAME_SPROBOT          "lcmSuperRobot"

typedef unsigned int (*f_get_result)   (unsigned long *val, unsigned long *suVal);
typedef unsigned int (*f_do_demo)   (unsigned int granulity);

typedef struct _DemoContext
{
   unsigned int current_demo;     /*DEMO_FLASH*/
   unsigned int duration;         /*seconds. the bbc client takes action/polls status every second*/
   unsigned int granularity;      /*unit: KB for flash and memory. for example 8KB to write each cycle. 0 for CPU*/
   unsigned int current_cycle;    /*current_cycle < duration*/
   
   f_get_result   get_result;
   f_do_demo   do_demo;
   
   EU *spMaster;       /*allocated it once*/
   EU *spRobot;
   EU *spSuperRobot;
   
   char *demo_method;      /*method name*/
   /*For flash: unit: KB; for memory: KiB; for CPU: computation count*/
   unsigned long val;
   unsigned long spval;
   bool bPreChkPassed;
   unsigned int curEE;
}DemoContext;

typedef struct _DemoEuStats
{
   char euid[BUFLEN_64];
   int  diskSpaceInUse;
   int  memoryInUse;
} DemoEuStats;

extern char *eeName[EE_NBR];
extern char *eeContainerName[EE_NBR] ;
extern char *euContainterPrefix[EE_NBR];
extern unsigned int eeCapability[EE_NBR];

/*Just keep it here. in case some day EE(now only HOST EE supports)
* has related signal to show event has happend, say, DU installed
*/
typedef enum _MonitorMethod
{
   MNT_SPD,  /*depending on if PMD or other EE supports this*/
   MNT_POLLING, /*now using polling only : (*/
}MonitorMethod;

typedef void (*Callback)(Event event, Object obj, void *data, unsigned int res);


typedef enum _MonitorStatus
{
   MONITOR_IDLE,
   MONITOR_BUSY,
}MonitorStatus;
 
typedef struct _Monitor
{
   int inited;
   Object object;
   int event;
   void *data;
   MonitorStatus status;
   int round;
   int maxDuration; /*max duration: unit: second*/
   int result;  /*0: catched what you monitor; 1: timeout; 2: unknown*/
   Callback callback;
}Monitor;

typedef struct _LinuxContainerInfo
{
   char id[BUFLEN_32];
   char status[BUFLEN_16];
   char pid[BUFLEN_16];
   char mem[BUFLEN_32];
   char cpu[BUFLEN_32];
   char nface[BUFLEN_16];
   char ipv4[BUFLEN_64];
   char ipv6[BUFLEN_128];
   char ports[BUFLEN_64];
   char rx[BUFLEN_32];
   char tx[BUFLEN_32];
}LinuxContainerInfo;

extern char *objName[OBJNBR];
extern char *eventName[EVTNBR];

void euInfoDestroy(void *eu);
void duInfoDestroy(void *du);
void eeInfoDestroy(void *data);

void euInfoDump(void *info);
void duInfoDump(void *info);

/*Check if EE specified by eeIdx installed or not
*  Param:
*     status(OUTPUT): carried returned status, DU_INSTALLED or DU_UNINSTLD
*  return: result code: 
*/
unsigned int isEEInstalled(unsigned int eeIdx, unsigned int *status);

/*Check if bee is active or not
*  Param:
*     status(OUTPUT): carried returned status, EE_ACTIVE or EE_INACTIVE
*  return: result code
*/
unsigned int isEEActive(unsigned int eeIdx, unsigned int *status);

/*Check if a beep package is installed or not
*  Param:
*     eeIdx(INPUT): index of EE, 0 for EE_HOSTEE
*     pkgName(INPUT): name of beep package. only package name as a key to specify the package
*     status(OUTPUT): DU_INSTALLED or DU_UNINSTLD
*  return: result code
*/
unsigned int isPkgInstalled(unsigned int eeIdx, const char *pkgName, unsigned int *status);

/*Get list of EU info
*  Param:
*     nameList(INPUT): list of EU name splitted by '|'. if it is empty, get all EU info; else get specified EU's info
*  return: GPtrArray * or NULL(failed to get)
*/
void * euInfoGet(unsigned int eeIdx, const char *nameList);
unsigned int euStateChange(unsigned int eeIdx, const char *euID, const char *euName, const char *euVer,  int action);


/*Get list of DU info
*  Param:
*     nameList(INPUT): list of EU name splitted by '|'. if NULL, get all installed DU; else, get DU specified by name list
*  return: GPtrArray * or NULL(failed to get)
*/
void * duInfoGet(unsigned int eeIdx, const char *nameList);

/*Free EU/DU info array get in euInfoGet or duInfoGet
*  Param:
*     infoList(INPUT): list of DU or EU info
*  return: result code
*/

/*Get list of installed EE info
*  Param:
*     nameList(INPUT): list of EE name splitted by '|'. return info of all EEs if with NULL
*  return: GPtrArray * or NULL(failed to get)
*/
void * eeInfoGet(const char *nameList);

unsigned int infoPut(void *infoList);

/*Dump EU/DU info array for debug
*  Param:
*     infoList(INPUT): list of DU or EU info
*  return: result code, always return RESULT_OK
*/
unsigned int infoDump(void *infoList, int type);

/*Install BEEP Du
*  param:
*     fileURL(INPUT): package to install
*     userName(INPUT)/password: user name and password of user account for repository server
*  return: result code
*/
unsigned int duInstall(unsigned int eeIdx, const char *fileURL, const char *userName, const char *password);

/*Uninstall BEEP Du
*  param:
*     uuid(INPUT): uuid of DU to uninstall
*     version(INPUT): version of du
*  return: result code
*/
unsigned int duUninstall(unsigned int eeIdx, const char *uuid, const char *version);

/*Update BEEP Du
*  param:
*     fileURL(INPUT): package to install
*     userName(INPUT)/password: user name and password of user account for repository server
*     pkgName(INPUT): to specify which package to update
*  return: result code
*/
unsigned int duUpdate(unsigned int eeIdx, const char *fileURL, const char *userName, 
      const char *password, 
      const char *pkgName);

unsigned int eeStateChange(EE *pE, const char *user, const char *pw, int action);
/*Enable/disable EE*/
unsigned int eeEnable(EE *pE, int action);

unsigned int notifEnable(Object obj, Event evt, void *data, int dataLen, Callback callback);

unsigned int notifDisable(void);

int get_container_info(const char *name, LinuxContainerInfo *info);

//unsigned int get_avl_flash(unsigned long *val, unsigned long *spval);

//unsigned int get_mem(unsigned long *val, unsigned long *suval);

#endif
