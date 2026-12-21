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

#ifndef __GENUTIL_VALIDATE_H__
#define __GENUTIL_VALIDATE_H__

#include <stdbool.h>

/**
 * Validates a command argument (like an identifier or connection name) to prevent
 * command injection. It ensures the string only contains safe, allowed characters:
 * letters, numbers, '.', '_', '-'. Space and semi-colon are strictly rejected.
 *
 * @param str (IN) The command argument to validate.
 *
 * @return true if valid, false if invalid.
 */
bool genutil_validateCmdArg(const char *str);

/**
 * Validates a URL parameter (like URL, username, password) to make sure it only contains
 * allowed characters: letters, numbers, '.', '-', '_', ':', '/', '@'.
 *
 * @param param (IN) The parameter to validate.
 *
 * @return true if valid, false if invalid.
 */
bool genutil_validateUrlParam(const char *param);

/**
 * Validates a password parameter to make sure it only contains
 * allowed characters: letters, numbers, '.', '-', '_', ':', '/', '@', '!', '#', '$', '*', '?', '=', '&', '+', '^', '%', '~', '|'.
 *
 * @param param (IN) The parameter to validate.
 *
 * @return true if valid, false if invalid.
 */
bool genutil_validatePassword(const char *param);

/**
 * Validates an IP address to make sure it only contains
 * allowed characters: hex digits, ':', '.'.
 *
 * @param ip_addr (IN) The IP address to validate.
 *
 * @return true if valid, false if invalid.
 */
bool genutil_validateIpAddress(const char *ip_addr);

/**
 * Validates a MAC address string in xx:xx:xx:xx:xx:xx form.
 * Accepts only hex digits and ':' separators in the exact EUI-48 layout,
 * rejecting any shell metacharacters that could enable command injection.
 *
 * @param mac (IN) The MAC address string to validate.
 *
 * @return true if valid, false if invalid or NULL.
 */
bool genutil_validateMacAddress(const char *mac);

/**
 * Validates a single filename or directory name (no path separators).
 * Allowed characters: letters, numbers, '.', '_', '-'.
 * Rejects names starting with '.' or '-' to prevent hidden files and option flags.
 *
 * @param filename (IN) The filename or directory name to validate.
 *
 * @return true if valid, false if invalid.
 */
bool genutil_validateFilename(const char *filename);

/**
 * Validates a file path to make sure it only contains
 * allowed characters: letters, numbers, '.', '_', '/', '-', and no ".." for traversal.
 *
 * @param filepath (IN) The file path to validate.
 *
 * @return true if valid, false if invalid.
 */
bool genutil_validateFilePath(const char *filepath);

/**
 * Validates an interface name to make sure it only contains
 * allowed characters: letters, numbers, '.', '_', '-', ':'.
 * Also checks that the length is <= 15.
 *
 * @param ifname (IN) The interface name to validate.
 *
 * @return true if valid, false if invalid.
 */
bool genutil_validateIfname(const char *ifname);

/**
 * Validates a list of interface names to make sure it only contains
 * allowed characters: letters, numbers, '.', '_', '-', ':', ' ', '|'.
 *
 * @param ifname_list (IN) The interface name list to validate.
 *
 * @return true if valid, false if invalid.
 */
bool genutil_validateIfnameList(const char *ifname_list);

/**
 * Validates a server address (hostname, IPv4, or IPv6) to make sure it only contains
 * allowed characters: letters, numbers, '.', '-', ':'.
 *
 * @param addr (IN) The server address to validate.
 *
 * @return true if valid, false if invalid.
 */
bool genutil_validateServerAddress(const char *addr);

/**
 * Validates a string to ensure it contains no shell metacharacters, wildcards,
 * brackets, quotes, or whitespace to prevent command injection.
 *
 * @param str (IN) The string to validate.
 *
 * @return true if safe, false if it contains any shell metacharacters.
 */
bool genutil_validateShellSafe(const char *str);

/**
 * Validates a string to ensure it contains no dangerous shell metacharacters
 * (such as ;, |, &, $, backtick, parentheses, quotes, backslash, newline, carriage return, tab)
 * to prevent command injection, while allowing spaces, wildcards, and brackets.
 *
 * @param str (IN) The string to validate.
 *
 * @return true if safe, false if it contains dangerous shell metacharacters.
 */
bool genutil_validateShellSafeRelaxed(const char *str);

/**
 * Validates a time string in HH:MM format (24-hour clock).
 * Ensures correct syntax and logical bounds (00-23 for hours, 00-59 for minutes).
 *
 * @param time_str (IN) The time string to validate.
 * @return true if valid, false if invalid or NULL.
 */
bool genutil_validateTimeHHMM(const char *time_str);

/**
 * Validates a username parameter to make sure it only contains
 * allowed characters: letters, numbers, '_', '-'.
 *
 * @param username (IN) The username to validate.
 *
 * @return true if valid, false if invalid or NULL.
 */
bool genutil_validateUsername(const char *username);

/**
 * Validates a string to ensure it is safe for use as a value inside configuration files
 * (e.g., INI, OpenSSL, or key-value config files) to prevent configuration injection.
 * Ensures the string only contains printable ASCII characters (0x20-0x7e)
 * and does not contain configuration metacharacters '[', ']', or '='.
 *
 * @param str (IN) The string to validate.
 *
 * @return true if valid, false if invalid.
 */
bool genutil_validateConfigValueSafe(const char *str);

#endif /* __GENUTIL_VALIDATE_H__ */
