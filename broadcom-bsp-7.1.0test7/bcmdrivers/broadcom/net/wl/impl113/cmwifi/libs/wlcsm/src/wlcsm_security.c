/*****************************************************************************
 *
 * Copyright (c) 2016 Broadcom Limited
 *
 * This program is the proprietary software of Broadcom Limited and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License")
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY WAY,
 * AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF THE
 * SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1.     This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use all
 * reasonable efforts to protect the confidentiality thereof, and to use this
 * information only in connection with your use of Broadcom integrated circuit
 * products.
 *
 * 2.     TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS
 * OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 * RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND ALL
 * IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT, FITNESS FOR
 * A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR COMPLETENESS, QUIET
 * ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE TO DESCRIPTION. YOU ASSUME
 * THE ENTIRE RISK ARISING OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3.     TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM
 * OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 * INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY WAY
 * RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN IF BROADCOM
 * HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii) ANY AMOUNT IN
 * EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF OR U.S. ,
 * WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY NOTWITHSTANDING ANY
 * FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *****************************************************************************
 *  Filename:       wlcsm_security.c
 *  Creation Date:  10/07/2016
 *
 *****************************************************************************
 *  Description:
 *
 *****************************************************************************/

/************************ Include Files **************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#ifndef BUILD_RDKWIFI
#include <sys/ioctl.h>
#include <fcntl.h>
#include <linux/bcm_media_gw/bcmsec.h>
#endif /* BUILD_RDKWIFI */

#include "wlcsm_security.h"
#include "wlcsm_aes256.h"

// DEFINES
#ifndef BUILD_RDKWIFI
#define FS_UNIQUE_KEY   "/dev/bcmsec"
static struct bcmsec_key UniqueKey;
static char KeyRead = 0;
#endif /* BUILD_RDKWIFI */
#define UNIQUE_KEY_SIZE 32 /* #define BCMSEC_KEY_S_DTUK 32  DTUK: Device Tree Unique Key Size */

// Uncomment DEBUG_SEC define to enable some basic debug printing
//#define DEBUG_SEC

#ifdef DEBUG_SEC
#define DEBUG_PRINT_BUF(msg, buf, len) print_buf(msg, buf, len)
void print_buf( char *msg, char *buf, unsigned int len )
{
    unsigned int ix;

    printf( "\n%s - len=0x%x", msg, len );
    for( ix=0; ix<len; ix++ )
    {
        if( !(ix%16) )
        {
            printf( "\n0x%3.3x: ", ix );
        }

        printf( "%2.2x ", buf[ix] );
    }
    printf( "\n" );
}
#else
#define DEBUG_PRINT_BUF(msg, buf, len)
#endif

/**
 * @brief SecurityBoardUniqueKeyGet
 *
 * Returns the board's unique key used for symmetrical encryption.
 *
 * @param pUniqueKeyBuf (IN/OUT) Pointer to a previously allocated buffer
 *                           to hold the unique key
 * @param KeyBufLen (IN) Length of the buffer 'pUniqueKeyBuf'.
 *
 * @return 0 success -1 error.
 *
 */
static int SecurityBoardUniqueKeyGet( char* pUniqueKeyBuf, unsigned int KeyBufLen )
{
/* Add BUILD_RDKWIFI flag to limit the unique key feature for CM WiFi builds only */
#ifndef BUILD_RDKWIFI
	int fd = -1;

    if( KeyBufLen >= UNIQUE_KEY_SIZE)
    {
        if (KeyRead)
        {
            memcpy( pUniqueKeyBuf, UniqueKey.data, KeyBufLen );
            return 0;
        }

        // Zero out the output buffer
        memset( pUniqueKeyBuf, 0, KeyBufLen );

        // Open fs
        fd = open(FS_UNIQUE_KEY, O_RDONLY);

        if (fd >= 0)
        {
            UniqueKey.id = BCMSEC_KEY_I_DTUK;
            UniqueKey.size = BCMSEC_KEY_S_DTUK;
            if(ioctl(fd, BCMSEC_IOCTL_GET_KEY, &UniqueKey) == 0)
            {
                memcpy(pUniqueKeyBuf, UniqueKey.data, KeyBufLen);
                close(fd);
                KeyRead = 1;
                return 0;
            }
            else
            {
                printf("%s failed, no unique key", __FUNCTION__ );
            }

            close(fd);
        }
        else
        {
			/* In OpenBFC 26.2, /device/bcmsec is not generated
			 * if the key is missing or equels to 0.
			 * Return zero key if /device/bcmsec is not present */
			return 0;
        }
    }
    else
    {
        printf("%s failed, output buffer too small", __FUNCTION__ );
    }

    return -1;
#else
	printf("%s not supported", __FUNCTION__);
	return -1;
#endif /* BUILD_RDKWIFI */
}

/**
 * @brief SecurityDecryptBuffer
 *
 * AES256 Decrypts an input buffer into a newly malloced output buffer that
 * has padding removed.  Caller responsible for freeing the output buffer!
 *
 * @param pEncryptedInputBuf (IN) Pointer to buffer that holds the buffer
 *                           to decrypt.
 * @param InputBufLen (IN) Length of the buffer 'pEncryptedInputBuf'.
 * @param ppDecryptedOutputBuf (OUT) Pointer Pointer to a newly malloced
 *                           buffer that holds the decrypter buffer.
 *                           Caller is responsible for freeing this memory!
 * @param pOutputBufLen (OUT) Pointer to Length of the buffer
 *                      'ppDecryptedOutputBuf'.
 *
 * @return 0 success -1 error.
 *
 */
int SecurityDecryptBuffer( char* pEncryptedInputBuf, unsigned int InputBufLen, char** ppDecryptedOutputBuf, unsigned int* pOutputBufLen )
{
    aes256_context ctx;
    char UniqueKeyBuf[UNIQUE_KEY_SIZE];
    unsigned int ix, padLen;
    char* pTemp;

    *pOutputBufLen = 0;

    if( pEncryptedInputBuf )
    {
        // Our input buffer needs to be a multiple of the AES256_BLOCK_SIZE
        if( !(InputBufLen % AES256_BLOCK_SIZE) )
        {
            // Grab this board's unique key
            if( SecurityBoardUniqueKeyGet( UniqueKeyBuf, sizeof(UniqueKeyBuf) ) == 0 )
            {
                *ppDecryptedOutputBuf = malloc( InputBufLen );

                // Check malloc
                if( *ppDecryptedOutputBuf )
                {
                    // Copy input buffer over
                    memcpy( *ppDecryptedOutputBuf, pEncryptedInputBuf, InputBufLen );

                    // Init AES key
                    aes256_init( &ctx, (unsigned char *)UniqueKeyBuf );

                    // Walk the AES blocks and encrypt
                    for( ix=0; ix<InputBufLen; ix+=AES256_BLOCK_SIZE )
                    {
                        aes256_decrypt_ecb( &ctx, (unsigned char *)(*ppDecryptedOutputBuf+ix) );
                    }

                    // Clean up
                    aes256_done( &ctx );

                    //DEBUG_PRINT_BUF( "Decrypted msg w/ pad", *ppDecryptedOutputBuf, InputBufLen );

                    // Grab padLen from the very end of the decrypted buffer
                    padLen = (*ppDecryptedOutputBuf)[InputBufLen-1];

                    if( padLen && (padLen <= AES256_BLOCK_SIZE))
                    {
                        // Lets walk the pad to make sure it's all the same.  Sanity check of pad area
                        pTemp = *ppDecryptedOutputBuf + (InputBufLen-padLen);

                        for( ix=0; ix<padLen; ix++ )
                        {
                            if( pTemp[ix] != padLen )
                            {
                                printf("%s failed, illegal pad 0x%x detected in AES buffer", __FUNCTION__, padLen );
                                free( *ppDecryptedOutputBuf );
                                *ppDecryptedOutputBuf = 0;
                                break;
                            }
                        }

                        // Got a validated pad
                        if( ix == padLen )
                        {
                            // Return final output size
                            *pOutputBufLen = InputBufLen - padLen;

                            DEBUG_PRINT_BUF( "Decrypted msg", *ppDecryptedOutputBuf, *pOutputBufLen );

                            return 0;
                        }
                    }
                    else
                    {
                        printf("%s failed, illegal pad 0x%x detected in AES buffer", __FUNCTION__, padLen );
                        free( *ppDecryptedOutputBuf );
                        *ppDecryptedOutputBuf = 0;
                    }
                }
                else
                {
                    printf("%s failed, output buffer malloc fail (require %d bytes)", __FUNCTION__, InputBufLen );
                }
            }
        }
        else
        {
            printf("%s failed, input buffer not multiple of %d", __FUNCTION__, AES256_BLOCK_SIZE );
        }
    }
    else
    {
        printf("%s failed, illegal input buf", __FUNCTION__ );
    }

    return -1;
}

/**
 * @brief SecurityEncryptBuffer
 *
 * AES256 Encrypts an input buffer into a newly malloced output buffer that
 * has been padded and is a multiple of AES256_BLOCK_SIZE.  Caller
 * responsible for freeing the output buffer!
 *
 * @param pDecryptedInputBuf (IN) Pointer to buffer that holds the buffer to
 *                           encrypt.
 * @param InputBufLen (IN) Length of the buffer 'pDecryptedInputBuf'.
 * @param ppEncryptedOutputBuf (OUT) Pointer Pointer to a newly malloced buffer
 *                           that holds the encrypted buffer.  Caller is
 *                           responsible for freeing this memory!
 * @param pOutputBufLen (OUT) Pointer to Length of the buffer
 *                      'ppEncryptedOutputBuf'.
 *
 * @return 0 success -1 error.
 *
 */
int SecurityEncryptBuffer( char* pDecryptedInputBuf, unsigned int InputBufLen, char** ppEncryptedOutputBuf, unsigned int* pOutputBufLen )
{
    aes256_context ctx;
    char UniqueKeyBuf[UNIQUE_KEY_SIZE];
    unsigned int RequiredBufSize, ix;
    char pad;

    *pOutputBufLen = 0;

    if( pDecryptedInputBuf )
    {
        // Grab this board's unique key
        if( SecurityBoardUniqueKeyGet( UniqueKeyBuf, sizeof(UniqueKeyBuf) ) == 0 )
        {
            // Calculate a size rounded up to next AES256_BLOCK_SIZE to make room for PKCS5 pad
            RequiredBufSize = (InputBufLen + AES256_BLOCK_SIZE) & ~(AES256_BLOCK_SIZE - 1);

            *ppEncryptedOutputBuf = malloc( RequiredBufSize );

            // Check malloc
            if( *ppEncryptedOutputBuf )
            {
                // Copy input buffer over
                memcpy( *ppEncryptedOutputBuf, pDecryptedInputBuf, InputBufLen );

                DEBUG_PRINT_BUF( "Original msg", *ppEncryptedOutputBuf, InputBufLen );

                //  Pad with PKCS5 padding if needed
                pad = RequiredBufSize - InputBufLen;
                memset( (*ppEncryptedOutputBuf + InputBufLen), pad, pad );

                //DEBUG_PRINT_BUF( "Original msg w/ pad", *ppEncryptedOutputBuf, RequiredBufSize );

                // Init AES key
                aes256_init( &ctx, (unsigned char *)UniqueKeyBuf );

                // Walk the AES blocks and encrypt
                for( ix=0; ix<RequiredBufSize; ix+=AES256_BLOCK_SIZE )
                {
                    aes256_encrypt_ecb( &ctx, (unsigned char *)(*ppEncryptedOutputBuf+ix) );
                }

                // Clean up
                aes256_done( &ctx );

                // Return final output size
                *pOutputBufLen = RequiredBufSize;

                DEBUG_PRINT_BUF( "Encrypted msg", *ppEncryptedOutputBuf, *pOutputBufLen );

                return 0;
            }
            else
            {
                printf("%s failed, output buffer malloc fail (require %d bytes)", __FUNCTION__, RequiredBufSize );
            }
        }
    }
    else
    {
        printf("%s failed, illegal input buf", __FUNCTION__ );
    }

    return -1;
}
