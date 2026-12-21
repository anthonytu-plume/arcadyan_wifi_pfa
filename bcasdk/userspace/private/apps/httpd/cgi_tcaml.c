/***********************************************************************
 *
 *  Copyright (c) 2024  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2011:proprietary:standard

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

#ifdef DMP_DEVICE2_BASELINE_1

#include <unistd.h>
#include <sys/stat.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include "cgi_tcaml.h"
#include "httpd.h"

static char *getTcamlCsvTable(char *p)
{
    FILE *fp;
    char line[1024];
    int is_header = 1;
    const char *csv_file = "/tmp/tcaml.summary.csv";
    
    if (access(csv_file, F_OK) != 0)
        return p;
    
    fp = fopen(csv_file, "r");
    if (!fp)
        return p;
    
    while (fgets(line, sizeof(line), fp)) {
        char *token;
        char *saveptr = NULL;
        int col_idx = 0;
        
        // Remove newline
        line[strcspn(line, "\r\n")] = 0;
        
        if (strlen(line) == 0)
            continue;
        
        p += sprintf(p, "<tr>");
        
        token = strtok_r(line, ",", &saveptr);
        while (token) {
            if (is_header) {
                p += sprintf(p, "<td><b>%s</b></td>", token);
            } else {
                // Second column (index 1) is total bytes - convert to MB
                if (col_idx == 1) {
                    UINT64 bytes = strtoull(token, NULL, 10);
                    UINT64 megabytes = bytes >> 20; // Divide by 1048576
                    p += sprintf(p, "<td>%llu MB</td>", (unsigned long long)megabytes);
                } else {
                    p += sprintf(p, "<td>%s</td>", token);
                }
            }
            token = strtok_r(NULL, ",", &saveptr);
            col_idx++;
        }
        
        p += sprintf(p, "</tr>");
        is_header = 0;
    }
    
    fclose(fp);
    
    return p;
}

void cgiGetTcamlStats(int argc __attribute__((unused)), char **argv __attribute__((unused)), char *varValue)
{
    getTcamlCsvTable(varValue);
    return;
}

static void cgiRedirectTcaml(FILE *fs)
{
    char path[BUFLEN_512] = {0};
    
    makePathToWebPage(path, sizeof(path), "statstcaml.html");
    do_ej(path, fs);
}

void cgiResetTcamlStats(char *query, FILE *fs)
{
    const char *clear_file = "/tmp/tcaml.summary.csv.clear";
    
    // Delete the .clear file if it exists
    if (access(clear_file, F_OK) == 0)
    {
        unlink(clear_file);
    }
    
    cgiRedirectTcaml(fs);
}
#endif
