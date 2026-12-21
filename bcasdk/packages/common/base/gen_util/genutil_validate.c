/***********************************************************************
 *
 *  Copyright (c) 2026  Broadcom Corporation
 *  All Rights Reserved
 *
 * <:label-BRCM:2026:DUAL/GPL:standard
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

#include <string.h>
#include <stdbool.h>
#include "genutil_validate.h"

static bool isDecimalDigit(char c)
{
    return (c >= '0' && c <= '9');
}

static bool isAlphabet(char c)
{
    return ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'));
}

static bool isHexDigit(char c)
{
    return (isDecimalDigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'));
}

static bool isInAllowed(char c, const char *allowed)
{
    if (allowed == NULL) {
        return false;
    }
    while (*allowed) {
        if (c == *allowed) {
            return true;
        }
        allowed++;
    }
    return false;
}

bool genutil_validateCmdArg(const char *str)
{
    if (str == NULL || *str == '\0') {
        return false;
    }

    const char *allowed = "._-";
    const char *p = str;
    while (*p) {
        char c = *p++;
        if (!(isAlphabet(c) || isDecimalDigit(c) || isInAllowed(c, allowed))) {
            return false;
        }
    }

    return true;
}

bool genutil_validateUrlParam(const char *param)
{
    if (param == NULL) {
        return true;
    }

    if (*param == '\0') {
        return false;
    }

    const char *allowed = ".-_:/@[]";
    const char *p = param;
    while (*p) {
        char c = *p++;
        if (!(isAlphabet(c) || isDecimalDigit(c) || isInAllowed(c, allowed))) {
            return false;
        }
    }

    return true;
}

bool genutil_validatePassword(const char *param)
{
    if (param == NULL) {
        return true;
    }

    if (*param == '\0') {
        return false;
    }

    const char *allowed = ".-_:/@!#$*?=&+^%~|";
    const char *p = param;
    while (*p) {
        char c = *p++;
        if (!(isAlphabet(c) || isDecimalDigit(c) || isInAllowed(c, allowed))) {
            return false;
        }
    }

    return true;
}

bool genutil_validateIpAddress(const char *ip_addr)
{
    if (!ip_addr || *ip_addr == '\0') {
        return false;
    }

    const char *allowed = ":./";
    const char *p = ip_addr;
    int slash_count = 0;

    while (*p) {
        char c = *p++;
        if (c == '/') {
            slash_count++;
            if (slash_count > 1) {
                return false;
            }
        } else if (!(isHexDigit(c) || isInAllowed(c, allowed))) {
            return false;
        }
    }

    return true;
}

bool genutil_validateIfname(const char *ifname)
{
    if ((NULL == ifname) || (*ifname == '\0')) {
        return false;
    }

    const char *allowed = "._-:@";
    const char *p = ifname;
    size_t len = 0;
    while (*p) {
        char c = *p++;
        len++;
        if (!(isAlphabet(c) || isDecimalDigit(c) || isInAllowed(c, allowed))) {
            return false;
        }
    }

    if (len > 15) {
        return false;
    }

    return true;
}

bool genutil_validateIfnameList(const char *ifname_list)
{
    if ((NULL == ifname_list) || (*ifname_list == '\0')) {
        return false;
    }

    const char *allowed = "._-:@ |";
    const char *p = ifname_list;
    while (*p) {
        char c = *p++;
        if (!(isAlphabet(c) || isDecimalDigit(c) || isInAllowed(c, allowed))) {
            return false;
        }
    }

    return true;
}

bool genutil_validateServerAddress(const char *addr)
{
    if ((NULL == addr) || (*addr == '\0')) {
        return false;
    }

    const char *allowed = ".:-";
    const char *p = addr;
    while (*p) {
        char c = *p++;
        if (!(isAlphabet(c) || isDecimalDigit(c) || isInAllowed(c, allowed))) {
            return false;
        }
    }

    return true;
}
bool genutil_validateMacAddress(const char *mac)
{
    int i = 0;
    int s = 0;

    if (mac == NULL || *mac == '\0') {
        return false;
    }

    while (*mac) {
        if (isHexDigit(*mac)) {
            i++;
        } else if (*mac == ':') {
            if (i == 0 || i / 2 - 1 != s)
                break;
            ++s;
        } else {
            return false;
        }
        ++mac;
    }
    return (i == 12 && s == 5);
}

bool genutil_validateFilename(const char *filename)
{
    if ((NULL == filename) || (*filename == '\0')) {
        return false;
    }

    // Check first character: reject if starts with '.' or '-' to prevent hidden files or option flags
    if (filename[0] == '.' || filename[0] == '-') {
        return false;
    }

    const char *allowed = "._-";
    const char *p = filename;
    while (*p) {
        char c = *p++;
        if (!(isAlphabet(c) || isDecimalDigit(c) || isInAllowed(c, allowed))) {
            return false;
        }
    }

    return true;
}

bool genutil_validateFilePath(const char *filepath)
{
    if ((NULL == filepath) || (*filepath == '\0')) {
        return false;
    }

    // Check first character: reject if starts with '.' or '-' to prevent hidden files or option flags
    if (filepath[0] == '.' || filepath[0] == '-') {
        return false;
    }

    const char *allowed = "._/-";
    const char *p = filepath;
    while (*p) {
        char c = *p++;
        if (!(isAlphabet(c) || isDecimalDigit(c) || isInAllowed(c, allowed))) {
            return false;
        }
    }

    // Prevent directory traversal: reject paths with ".."
    if (strstr(filepath, "..")) {
        return false;
    }

    return true;
}

bool genutil_validateShellSafe(const char *str)
{
    if (str == NULL) {
        return true;
    }

    if (strpbrk(str, "[]`$&|;<>(){}\\\"'\n\r\t *?") != NULL) {
        return false;
    }

    return true;
}

bool genutil_validateShellSafeRelaxed(const char *str)
{
    if (str == NULL) {
        return true;
    }

    if (strpbrk(str, "`$&|;<>()\\\"'\n\r\t") != NULL) {
        return false;
    }

    return true;
}

bool genutil_validateTimeHHMM(const char *time_str)
{
    if (time_str == NULL || strlen(time_str) != 5 || time_str[2] != ':') {
        return false;
    }

    // Check that all characters except the colon are digits
    for (int i = 0; i < 5; i++) {
        if (i == 2) continue;
        if (!isDecimalDigit(time_str[i])) {
            return false;
        }
    }

    // Parse hour and minute
    int hour = (time_str[0] - '0') * 10 + (time_str[1] - '0');
    int min = (time_str[3] - '0') * 10 + (time_str[4] - '0');

    if (hour < 0 || hour > 23 || min < 0 || min > 59) {
        return false;
    }

    return true;
}

bool genutil_validateUsername(const char *username)
{
    if (username == NULL || *username == '\0') {
        return false;
    }

    const char *allowed = "_-";
    const char *p = username;
    while (*p) {
        char c = *p++;
        if (!(isAlphabet(c) || isDecimalDigit(c) || isInAllowed(c, allowed))) {
            return false;
        }
    }

    return true;
}

bool genutil_validateConfigValueSafe(const char *str)
{
    if (str == NULL) {
        return true;
    }

    const char *p = str;
    while (*p) {
        unsigned char c = (unsigned char)*p++;
        if (c < 0x20 || c > 0x7e || c == '[' || c == ']' || c == '=') {
            return false;
        }
    }

    return true;
}
