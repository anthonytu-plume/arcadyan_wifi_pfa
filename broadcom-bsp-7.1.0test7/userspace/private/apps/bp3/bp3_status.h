/*
  <:copyright-BRCM:2019:proprietary:standard
  
     Copyright (c) 2019 Broadcom 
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

#ifndef BSEAV_TOOLS_BP3_BP3_STATUS_H_
#define BSEAV_TOOLS_BP3_BP3_STATUS_H_

#define BP3_CHECK_ERROR(rc, fmt, ...) \
  if (rc) { \
      BP3_PRINTF("Error: " fmt, ##__VA_ARGS__); \
      goto leave; \
   }
#define CHECK_ERROR_RESP(rc, fmt, ...) \
    BP3_CHECK_ERROR(rc, fmt, ##__VA_ARGS__) \
    else { \
      curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response_code); \
      /* HTTP reponse codes are : 3XX - redirection response, 4XX - client error response, 5XX - server error response.
         We are not responding to redirection responses, thus we treat them as errors */ \
      BP3_CHECK_ERROR((response_code >= 300), fmt, ##__VA_ARGS__) \
    }
#define CMP_CHIP_TYPE(securityCode, part) ((securityCode & 0x03FFC000) == (uint32_t)((part[0] - 'A' + 1) << 20 | (part[1] - 'A' + 1) << 14))
#define CHIP_TYPE_CHAR1(securityCode) ('A' + ((securityCode >> 20) & 0x3f) - 1)
#define CHIP_TYPE_CHAR2(securityCode) ('A' + ((securityCode >> 14) & 0x3f) - 1)
#define BP3_REQUIRED(familyId) ( ((familyId >> 16) == 0x7268 && (familyId & 0xFF) >= 0x10) \
    || ((familyId >> 16) == 0x7271 && (familyId & 0xFF) >= 0x10) \
    || ((familyId >> 16) == 0x7260 && (familyId & 0xFF) >= 0x10) )

#define CHECK_ERROR2(str, rc, fmt, ...) \
  if (rc) { \
      BP3_PRINTF2(str, "Error: " fmt, ##__VA_ARGS__); \
      goto leave; \
   }

#define BP3_PRINTF2(str, fmt, ...) do { \
    int _c, _l = 0; \
    _c = snprintf(NULL, 0, fmt, ##__VA_ARGS__); \
    if (str == NULL) str = (char*) malloc((_c + 1) * sizeof(char)); \
    else { \
      _l = strlen(str); \
      str = realloc(str, (_l + _c + 1) * sizeof(char)); \
    } \
    sprintf(str + _l, fmt, ##__VA_ARGS__); \
  } while (0)

#ifdef CATCH_OUTPUT
static char *output = NULL;
#define BP3_PRINTF(fmt, ...) do { \
    int _c, _l = 0; \
    _c = printf(fmt, ##__VA_ARGS__); \
    if (output == NULL) output = (char*) malloc((_c + 1) * sizeof(char)); \
    else { \
      _l = strlen(output); \
      output = realloc(output, (_l + _c + 1) * sizeof(char)); \
    } \
    sprintf(output + _l, fmt, ##__VA_ARGS__); \
  } while (0)
#define FREE_OUTPUT do { if (output == NULL) free(output); output = NULL; } while (0);
#else
#define BP3_PRINTF(fmt, ...) printf(fmt, ##__VA_ARGS__)
#define FREE_OUTPUT
#endif

#define COUNT(array) ((int) (sizeof(array)/sizeof((array)[0])))

#define IS_BP3_PRODUCTION_PART(bondOption) (((bondOption) == 0) || (((bondOption) >= 50) && ((bondOption) <= 59)))

#endif /* BSEAV_TOOLS_BP3_BP3_STATUS_H_ */
