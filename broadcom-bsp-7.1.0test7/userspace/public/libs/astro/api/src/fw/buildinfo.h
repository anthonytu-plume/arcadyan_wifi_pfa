/***********************************************************************
 *
 * Copyright (c) 2026 Broadcom
 * All Rights Reserved
 *
 * <:copyright-BRCM:2026:DUAL/GPL:standard
 * 
 *    Copyright (c) 2026 Broadcom
 *    All Rights Reserved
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

#ifndef BUILDINFO_H
# define BUILDINFO_H

#include <stdint.h>
#include "defines_fw.h"

typedef union {
    uint32_t all;
    struct{
        // Time in UTC
        uint32_t year:6;    // b[5:0]
        uint32_t month:4;   // b[9:6]
        uint32_t day:5;     // b[14:10]
        uint32_t hour:5;    // b[19:15]
        uint32_t min:6;     // b[25:20]
        uint32_t reserved:6;// b[31:26]
    };
} PACKED_ATTR BuildDate_t;

typedef union {
    uint32_t all;
    struct{
        uint8_t rev;
        uint8_t minor;
        uint8_t major;
        uint8_t reserved;
    };
} PACKED_ATTR BuildVersion_t;

typedef  struct {
  BuildVersion_t ver;        /* FW Version x.y.z in the format b[23:16]: x, b[15:8]: y, b[7:0]: z */
  BuildDate_t date;       /* Date in the format b[5:0]: day of month, b[9:6] month, b[14:10] year without century
                          b[19:15] hour, b[25:20] minute (time in UTC) */
  uint32_t build_id;   /* Random uint32_t */
  char     user[12];   /* Result of whoami */
  uint32_t git_commit; /* latest sha */
} PACKED_ATTR BuildInfo_t;

#endif
