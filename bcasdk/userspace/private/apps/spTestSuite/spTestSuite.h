/***********************************************************************
 *
 *  Copyright (c) 2019  Broadcom 
 *  All Rights Reserved
 *
<:label-BRCM:2019:proprietary:standard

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

#ifndef __SPTESTSUITE_H__
#define __SPTESTSUITE_H__

#define SP_UNIQUE_NS       "com.broadcom."
#define SP_UNIQUE_NS_PATH  "/com/broadcom/"
#define SPROBOT_BUS_NAME   SP_UNIQUE_NS"spRobot"
#define SPROBOT_OBJ_PATH   SP_UNIQUE_NS_PATH"spRobot"
#define SPROBOT_INTERFACE  SP_UNIQUE_NS"spRobot"
#define SPROBOT_INTERFACE_XML_STRING  "<interface name='"SPROBOT_INTERFACE"'>"

#define SP_SUPER_ROBOT_BUS_NAME   SP_UNIQUE_NS"spSuperRobot"
#define SP_SUPER_ROBOT_OBJ_PATH   SP_UNIQUE_NS_PATH"spSuperRobot"
#define SP_SUPER_ROBOT_INTERFACE  SP_UNIQUE_NS"spSuperRobot"
#define SP_SUPER_ROBOT_INTERFACE_XML_STRING  "<interface name='"SP_SUPER_ROBOT_INTERFACE"'>"

#define SPMASTER_BUS_NAME  SP_UNIQUE_NS"spMaster"
#define SPMASTER_OBJ_PATH  SP_UNIQUE_NS_PATH"spMaster"
#define SPMASTER_INTERFACE SP_UNIQUE_NS"spMaster"
#define SPMASTER_INTERFACE_XML_STRING  "<interface name='"SPMASTER_INTERFACE"'>"

#define SPTEST_DELAY 50

#define PING       0x0001
#define CRASH      0x0002
#define TERMINATE  0x0004
#define STEAL_M    0x0008
#define STEAL_F  0x0010
#define STEAL_F_V2 0x0020
#define DO_MATH    0x0040
#define STOP_MATH  0x0080
#define PINGDIAG   0x0100

#define SPROBOT_TEST_FILE "testfile"
#define DEFAULT_CORE_DUMP_FILE "core"

#define SIGNAL_SPROBOT_COMPUTATION_DONE  "RobotComputationDone"
#define SIGNAL_SPROBOT_MEMORY_CONSUME  "RobotMemoryConsume"
#define SIGNAL_SPROBOT_FLASH_CONSUME  "RobotFlashConsume"
#define SIGNAL_SPROBOT_CURL_ERROR_LOG  "RobotCurlErrorLog"
#define SIGNAL_SPROBOT_UNAME  "RobotUname"

#endif //__SPTESTSUITE_H__

