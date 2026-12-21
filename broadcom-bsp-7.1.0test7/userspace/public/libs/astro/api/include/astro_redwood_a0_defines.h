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
/**
 * @file astro_redwood_a0_defines.h
 * @author Ben Bradshaw
 * @brief Optionally compiled macros to handle error messages
 */

#pragma once

#define ASTRO_POLL_DELAY_MSECS   50 /**< Polling delay used  */

#ifdef ERROR_PRINT
    /**
     * @brief If ERROR_PRINT defined then print file/line of error
     * and call perror(msg)
     * @param msg Message to prefix system generated error message
     */
    #define PERROR(msg)                             \
        do { \
            fprintf(stderr, "[%s:%d] ", __FILE__, __LINE__); \
            perror(msg); \
        } while(0)
    /**
     * @brief If ERROR_PRINT defined then print file/line of error
     * and supplied message
     * @param msg Message to print
     */
    #define ERROR(msg)                           \
        do { \
            fprintf(stderr, "[%s:%d] Error: %s\n", __FILE__, __LINE__, msg);  \
        } while(0)
    /**
     * @brief If ERROR_PRINT defined and if err is non-zero then print file/line of error
     * and supplied message
     * @param err Error value to test
     * @param msg Message to print
     */
    #define IF_ERROR(err,msg)                    \
        do { \
        if(err!=0) { fprintf(stderr, "[%s:%d] Error: %s\n", __FILE__, __LINE__, msg); }  \
        } while(0)
#else
    #define PERROR(msg) do { } while(0)
    #define ERROR(msg) do { } while(0)
    #define IF_ERROR(err,msg) do { } while(0)
#endif
