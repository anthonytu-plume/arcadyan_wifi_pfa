/***********************************************************************
 *
 *  Copyright (c) 2019  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2014:proprietary:standard 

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

#ifndef __HEADER_BEEPKG__
#define __HEADER_BEEPKG__

#include "config.h"
#ifndef RUN_SIMULATION
#include "cms.h"
#endif


typedef enum _PkgType
{
   PKGTYPE_NORMAL = 0,
   PKGTYPE_EE, /*EE package, such bee*/
} PkgType;

typedef struct _EU
{
   char name[BUFLEN_32];
   char euid[BUFLEN_64];
   char status[BUFLEN_32];
   char version[BUFLEN_32];
   char description[BUFLEN_256];	
   char service_name[BUFLEN_256];
   char object_path[BUFLEN_256];  /*maybe more than one. splited by "&"*/
   /*resource limitation*/
   long maxMem;      /*unit KB*/
   int  maxFlash;
   int  maxCPU;
   unsigned int eeIdx;
} EU;

typedef struct _DU
{
   char name[BUFLEN_32];
   char status[BUFLEN_32];
   char version[BUFLEN_32];
   char vendor[BUFLEN_32]; 
   char description[BUFLEN_256];
   char *file;
   char *path;
   PkgType pkgType;
   char eeName[BUFLEN_32];
   char uuid[BUFLEN_64];
   char duid[BUFLEN_64];
   unsigned int eeIdx;
} DU;

typedef struct _EE
{
   /*Keep below 7 fields same name, size and 
   *sequence as that of DU
   */
   char name[BUFLEN_32];
   char status[BUFLEN_32];
   char version[BUFLEN_32];
   char vendor[BUFLEN_32];
   char description[BUFLEN_256];
   char *file;
   char *path;
   int index;
   int capbility;
} EE;


#endif
