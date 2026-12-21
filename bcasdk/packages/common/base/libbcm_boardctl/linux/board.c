/***********************************************************************
 *
 * <:copyright-BRCM:2006:DUAL/GPL:standard
 * 
 *    Copyright (c) 2006 Broadcom 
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

#include <fcntl.h>  /* for open */
#include <sys/stat.h>
#include <sys/file.h>
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <linux/if_ether.h>  /* for ETH_ALEN (MAC_ADDR_LEN) */
#include <errno.h>
#include "bcm_retcodes.h"
#include "number_defs.h"
#include "board.h" /* for FLASH_ADDR_INFO */
#include "../bcm_boardctl.h"
#include "../bcm_boarddriverctl.h"
#include "bcm_ulog.h"
#include "bcm_fsutils.h"
#include "sysutil_fs.h"
#include "bcm_flashutil.h"


/* All the devctl functions are probably OS dependent, so they would go here */

BcmRet devCtl_getBaseMacAddress(UINT8 *macAddrNum)
{
   return(devCtl_boardDriverIoctl(BOARD_IOCTL_GET_BASE_MAC_ADDRESS,
                            0,
                            (char *) macAddrNum,
                            ETH_ALEN,
                            0,
                            NULL));
}


BcmRet devCtl_getMacAddress(UINT8 *macAddrNum, UINT32 ulId)
{
   return(devCtl_boardDriverIoctl(BOARD_IOCTL_GET_MAC_ADDRESS,
                            0,
                            (char *) macAddrNum,
                            ETH_ALEN,
                            ulId,
                            NULL));
}

BcmRet devCtl_getMacAddresses(UINT8 *macAddrNum, UINT32 ulId, UINT32 num_addresses)
{
   return(devCtl_boardDriverIoctl(BOARD_IOCTL_ALLOC_MAC_ADDRESSES,
                            0,
                            (char *) macAddrNum,
                            ETH_ALEN,
                            ulId,
                            &num_addresses));
}

BcmRet devCtl_releaseMacAddresses(UINT8 *macAddrNum, UINT32 num_addresses)
{
   return(devCtl_boardDriverIoctl(BOARD_IOCTL_RELEASE_MAC_ADDRESS,
                            0,
                            (char *) macAddrNum,
                            ETH_ALEN,
                            0,
                            &num_addresses));
}

BcmRet devCtl_releaseMacAddress(UINT8 *macAddrNum)
{
   return(devCtl_boardDriverIoctl(BOARD_IOCTL_RELEASE_MAC_ADDRESS,
                            0,
                            (char *) macAddrNum,
                            ETH_ALEN,
                            0,
                            NULL));
}


UINT32 devCtl_getNumEnetMacs(void)
{
   UINT32 num;
   BcmRet ret;
   
   ret = devCtl_boardDriverIoctl(BOARD_IOCTL_GET_NUM_ENET_MACS,
                           0, NULL,
                           0, 0, &num);
   return (ret == BCMRET_SUCCESS ? num : 0);
}


UINT32 devCtl_getNumEnetPorts(void)
{
   UINT32 num;
   BcmRet ret;
   
   ret = devCtl_boardDriverIoctl(BOARD_IOCTL_GET_NUM_ENET_PORTS,
                           0, NULL,
                           0, 0, &num);
   return (ret == BCMRET_SUCCESS ? num : 0);
}

UINT32 devCtl_getNumMacAddresses(void)
{
   UINT32 num;
   BcmRet ret;
   
   ret = devCtl_boardDriverIoctl(BOARD_IOCTL_GET_NUM_MAC_ADDRESSES,
                           0, NULL,
                           0, 0, &num);
   return (ret == BCMRET_SUCCESS ? num : 0);
}

/** Open and lock the scratchpad file. Can be blocked if other process
 *  has the lock already. Allocate buffer and read scratchpad data
 * @return file descriptor of the scratchpad file
 *         negaive number means fail
 */

int getScratchPadFile(const char *fname, char** ppBuf, UINT32 *bufLen)
{
    struct stat statbuf;
    int rc, fd = -1;
    int newfile = 0;
    mode_t mode = (S_IRUSR | S_IWUSR);

    if ((rc = stat(fname, &statbuf)) < 0)
    {
       // File does not exist, create it.
       newfile = 1;
    }
    else
    {
       if (statbuf.st_size != SP_MAX_LEN)
       {
          // file exists, but is wrong size (don't known when this actually
          // happens).  Delete it and start a new one.
          bcmuLog_error("scratchpad file is wrong size, delete it!");
          /* coverity[toctou] */
          rc = unlink(fname);
          if (rc < 0)
          {
             bcmuLog_error("delete of %s failed, errno=%d", fname, errno);
             return -1;
          }
          newfile = 1;
       }
       else if ((statbuf.st_mode & 07777) != mode)
       {
          // file exists, is the right size, but wrong file mode (see inode 7).
          // fix it.
          bcmuLog_error("scratchpad file has wrong permissions, change it!");
          /* coverity[toctou] */
          rc = chmod(fname, mode);
          if (rc < 0)
          {
             bcmuLog_error("chmod of %s failed, errno=%d", fname, errno);
             // wrong perms is not fatal, so just continue.
          }
       }
    }

    if (newfile)
    {
        printf("Creating new scratchpad file.\n");
        /* coverity[toctou] */
        fd = open(fname, (O_RDWR|O_CREAT), mode);
    }
    else
    {
        // open existing file.
        /* coverity[toctou] */
        fd = open(fname, O_RDWR);
    }
    if (fd == -1)
    {
         bcmuLog_error("failed to open %s error %d", fname, errno);
         return -1;
    }

    /* acquire the file lock for exclusive access , may block if other process has the lock */
    rc = flock(fd, LOCK_EX);
    if (rc != 0)
    {
        bcmuLog_error("failed to lock file %s fd %d rc %d error %d", fname, fd, rc, errno);
        close(fd);
        return -2;
    }

    // *bufLen is always SP_MAX_LEN
    *bufLen = SP_MAX_LEN;
    *ppBuf = malloc( *bufLen);
    if (*ppBuf == NULL)
    {    
        bcmuLog_error("Failed to allocate %d bytes buf", *bufLen);
        flock(fd, LOCK_UN);
        close(fd);
        return -3;
    }

    memset(*ppBuf, 0x0, *bufLen);
    if (!newfile)
    {
        rc = read(fd, *ppBuf, *bufLen);
        if (rc!= *bufLen)
        {
            bcmuLog_error("read file expect %d bytes but reurn %d bytes", *bufLen, rc);
            flock(fd, LOCK_UN);
            close(fd);
            free(*ppBuf);
            return -4;
        }
    }
    else
    {
        // This is a new file, so write all 0's into it and also return all
        // 0's as the data.
        rc = write(fd, *ppBuf, *bufLen);
        if (rc != *bufLen)
        {
            bcmuLog_error("bad write on new file, got %d expected %d", rc, *bufLen);
            flock(fd, LOCK_UN);
            close(fd);
            free(*ppBuf);
            return -5;
        }
    }

    return fd;
}

/** Free data buffer and unlock and close the scratchpad file. 
 * @return zero success
 *         negaive number fail
 */

int putScratchPadFile(int fd, char* pBuf, UINT32 bufLen, int update)
{
    int rc;
    int sts = 0;

    if (update) 
    {
        lseek(fd, 0, SEEK_SET);
        rc = write(fd, pBuf, bufLen);
        if (rc != bufLen)
        {
            bcmuLog_error("bad write, got %d expected %d", rc, bufLen);
            sts = -1;
        }
    }

    /* release the file lock first */
    rc = flock(fd, LOCK_UN);
    if (rc != 0)
    {
        bcmuLog_error("failed to unlock fd %d rc %d error %d", fd, rc, errno);
        sts = -2;
    }

    free(pBuf);
    close(fd);

    return sts;
}

SINT32 devCtl_flashReadFile(const char *fname, char *buf,  UINT32 bufLen)
{
   BcmRet ret=BCMRET_SUCCESS;
   struct stat statbuf;
   int fd, rc;

   rc = stat(fname, &statbuf);
   if (rc != 0)
   {
       bcmuLog_debug("file %s not exist, stat rc=%d", fname, rc);
       return BCMRET_INTERNAL_ERROR;
   }
   if (bufLen > statbuf.st_size) 
     bufLen = statbuf.st_size;
   /* coverity[toctou] */
   fd = open(fname, O_RDONLY);
   if (fd < 0)
   {
      bcmuLog_error("could not open file %s, errno=%d", fname, errno);
      return BCMRET_INTERNAL_ERROR;
   }

   rc = flock(fd, LOCK_EX);
   if( rc != 0 )
   {
       bcmuLog_error("failed to lock file %s fd %d rc %d error %d", fname, fd, rc, errno);
       close(fd);
       return BCMRET_INTERNAL_ERROR;
   }

   rc = read(fd, buf, bufLen);
   if (rc != bufLen)
   {
      bcmuLog_error("read error, got %d, expected %d", rc, bufLen);
      ret = BCMRET_INTERNAL_ERROR;
   }

   flock(fd, LOCK_UN);
   close(fd);

   return ret;
}

SINT32 devCtl_flashWriteFile(const char *fname, char *buf,  UINT32 bufLen)
{
   BcmRet ret=BCMRET_SUCCESS;
   int fd, rc;

   // Delete the existing file with possible bad mode bits.
   // The file might not be there, so don't treat rc < 0 as an error.
   rc = unlink(fname);
   bcmuLog_debug("unlink of %s returned rc=%d", fname, rc);

   if ((fd = open(fname, (O_RDWR|O_CREAT), (S_IRUSR|S_IWUSR))) < 0)
   {
      bcmuLog_error("could not open %s for write", fname);
      return BCMRET_INTERNAL_ERROR;
   }

   rc = flock(fd, LOCK_EX);
   if( rc != 0 )
   {
       bcmuLog_error("failed to lock file %s fd %d rc %d error %d", fname, fd, rc, errno);
       close(fd);
       return BCMRET_INTERNAL_ERROR;
   }

   rc = write(fd, buf, bufLen);
   if (rc < (SINT32) bufLen)
   {
      bcmuLog_error("write to %s failed, rc=%d", fname, rc);
      ret = BCMRET_INTERNAL_ERROR;
   }

   flock(fd, LOCK_UN);
   close(fd);

   return ret;
}


SINT32 devCtl_scratchPadList(const char *fileName, char *tokBuf, int bufLen)
{
    SINT32 sts;
    UINT32 spDataLen = 0;
    char *pBuf = NULL;
    PSP_TOKEN pToken = NULL;
    char *startPtr = NULL;
    int usedLen;
    int tokenNameLen=0;
    int copiedLen=0;
    int needLen=0;
    int fd;
     
    fd = getScratchPadFile(fileName, &pBuf, &spDataLen);
    if( fd < 0 )
    {
        if (pBuf) free(pBuf);
        return 0;
    }

    if(memcmp(((PSP_HEADER)pBuf)->SPMagicNum, MAGIC_NUMBER, MAGIC_NUM_LEN) != 0) 
    {
        bcmuLog_notice("Scratchpad not found");
        if (putScratchPadFile(fd, pBuf, spDataLen, 0) < 0)
        {
            bcmuLog_error("putScratchPadFile() failed");
        }

        // Return 0 for now.  Scratchpad will be initialized on first set.
        return 0;
    }

    // Walk through all the tokens
    usedLen = sizeof(SP_HEADER);
    startPtr = pBuf + sizeof(SP_HEADER);
    pToken = (PSP_TOKEN) startPtr;

    while( isalnum(pToken->tokenName[0]) && isascii(pToken->tokenName[0]) && pToken->tokenLen > 0 &&
           ((usedLen + pToken->tokenLen) <= spDataLen))
    {
        tokenNameLen = strnlen(pToken->tokenName, sizeof(pToken->tokenName)-1);
        pToken->tokenName[sizeof(pToken->tokenName)-1] = '\0';
        needLen += tokenNameLen + 1;
        if (needLen <= bufLen)
        {
            strncpy(&tokBuf[copiedLen], pToken->tokenName, tokenNameLen);
            copiedLen += tokenNameLen + 1;
        }

        usedLen += ((pToken->tokenLen + 0x03) & ~0x03);
        startPtr += sizeof(SP_TOKEN) + ((pToken->tokenLen + 0x03) & ~0x03);
        pToken = (PSP_TOKEN) startPtr;
    }

    if ( needLen > bufLen )
    {
        // User may purposely pass in a 0 length buffer just to get
        // the size, so don't log this as an error.
        sts = needLen * (-1);
    }
    else
    {
        sts = copiedLen;
    }

    if (putScratchPadFile(fd, pBuf, spDataLen, 0) < 0)
    {
        bcmuLog_error("putScratchPadFile() failed");
    }

    return sts;
}


SINT32 devCtl_scratchPadGet(const char *fileName, char *tokenId, char *tokBuf, int bufLen)
{
    UINT32 spDataLen = 0;
    PSP_TOKEN pToken = NULL;
    char *pBuf = NULL;
    char *startPtr = NULL;
    int usedLen;
    BcmRet sts = 0;
    int fd;

    if (NULL == tokenId)
    {
        return 0;
    }

    fd = getScratchPadFile(fileName, &pBuf, &spDataLen);
    if( fd < 0 )
    {
        if (pBuf) free(pBuf);
        return 0;
    }

    if(memcmp(((PSP_HEADER)pBuf)->SPMagicNum, MAGIC_NUMBER, MAGIC_NUM_LEN) != 0) 
    {
        bcmuLog_notice("Scratchpad not found.");
        if (putScratchPadFile(fd, pBuf, spDataLen, 0) < 0)
        {
            bcmuLog_error("putScratchPadFile() failed");
        }

        // Return 0 for now.  Scratchpad will be initialized on first set.
        return 0;
    }

    // search for the token
    usedLen = sizeof(SP_HEADER);
    startPtr = pBuf + sizeof(SP_HEADER);
    pToken = (PSP_TOKEN) startPtr;
    while( isalnum(pToken->tokenName[0]) && isascii(pToken->tokenName[0]) && pToken->tokenLen > 0 &&
        pToken->tokenLen < spDataLen && usedLen < spDataLen)
    {

        if (strncmp(pToken->tokenName, tokenId, TOKEN_NAME_LEN) == 0)
        {
            if ( pToken->tokenLen > bufLen )
            {
               // User may purposely pass in a 0 length buffer just to get
               // the size, so don't log this as an error.
               // printk("The length %d of token %s is greater than buffer len %d.\n", pToken->tokenLen, pToken->tokenName, bufLen);
                sts = pToken->tokenLen * (-1);
            }
            else
            {
                memcpy(tokBuf, startPtr + sizeof(SP_TOKEN), pToken->tokenLen);
                sts = pToken->tokenLen;
            }
            break;
        }

        usedLen += ((pToken->tokenLen + 0x03) & ~0x03);
        startPtr += sizeof(SP_TOKEN) + ((pToken->tokenLen + 0x03) & ~0x03);
        pToken = (PSP_TOKEN) startPtr;
    }

    if (putScratchPadFile(fd, pBuf, spDataLen, 0) < 0)
    {
        bcmuLog_error("putScratchPadFile() failed");
    }

    return sts;
}


SINT32 devCtl_scratchPadSet(const char *fileName, char *tokenId, char *tokBuf, int bufLen)
{
    UINT32 spDataLen = 0;
    PSP_TOKEN pToken = NULL;
    char *pBuf = NULL;
    SP_HEADER SPHead;
    SP_TOKEN SPToken;
    char *curPtr;
    SINT32 sts = -1;
    int tokenNameLen = 0;
    int fd;

    if( !tokenId || !isalnum(tokenId[0]) || !isascii(tokenId[0]) )
    {
        bcmuLog_error("Invalid scratch pad key name. Must start with an ascii letter or number.\n");
        return sts;
    }

    tokenNameLen = strlen(tokenId);
    if( tokenNameLen >= TOKEN_NAME_LEN )
    {
        bcmuLog_error("Token name length %d large than maximum length %d\n", tokenNameLen, TOKEN_NAME_LEN-1);
        return sts;
    }

    fd = getScratchPadFile(fileName, &pBuf, &spDataLen);
    if( fd < 0 )
        /* coverity[leaked_storage] */ 
        return 0;

    if( bufLen >= (int) (spDataLen - sizeof(SP_HEADER) - sizeof(SP_TOKEN)) )
    {
        bcmuLog_error("Scratch pad overflow by %zu bytes.  Information not saved.\n",
            bufLen  - spDataLen - sizeof(SP_HEADER) -
            sizeof(SP_TOKEN));
        if (putScratchPadFile(fd, pBuf, spDataLen, 0) < 0)
        {
            bcmuLog_error("putScratchPadFile() failed");
        }
        return sts;
    }


    // form header info.
    memset((char *)&SPHead, 0, sizeof(SP_HEADER));
    memcpy(SPHead.SPMagicNum, MAGIC_NUMBER, MAGIC_NUM_LEN);
    SPHead.SPVersion = SP_VERSION;

    // form token info.
    memset((char*)&SPToken, 0, sizeof(SP_TOKEN));
    strncpy(SPToken.tokenName, tokenId, tokenNameLen);
    SPToken.tokenLen = bufLen;

    if(memcmp(((PSP_HEADER)pBuf)->SPMagicNum, MAGIC_NUMBER, MAGIC_NUM_LEN) != 0)
    {
        // new sp, so just flash the token
        bcmuLog_notice("No scratch pad found.  Initialize scratch pad...\n");
        memset(pBuf, 0x0, spDataLen);
        memcpy(pBuf, (char *)&SPHead, sizeof(SP_HEADER));
        curPtr = pBuf + sizeof(SP_HEADER);
        memcpy(curPtr, (char *)&SPToken, sizeof(SP_TOKEN));
        curPtr += sizeof(SP_TOKEN);
        if( tokBuf )
            memcpy(curPtr, tokBuf, bufLen);
    }
    else  
    {
        int putAtEnd = 1;
        int curLen;
        int usedLen;
        int skipLen;

        /* Calculate the used length. */
        usedLen = sizeof(SP_HEADER);
        curPtr = pBuf + sizeof(SP_HEADER);
        pToken = (PSP_TOKEN) curPtr;
        skipLen = (pToken->tokenLen + 0x03) & ~0x03;
        while( isalnum(pToken->tokenName[0]) && isascii(pToken->tokenName[0]) &&
            strnlen(pToken->tokenName, sizeof(pToken->tokenName)-1) < TOKEN_NAME_LEN &&
            pToken->tokenLen > 0 &&
            pToken->tokenLen < spDataLen &&
            usedLen < spDataLen )
        {
            usedLen += sizeof(SP_TOKEN) + skipLen;
            curPtr += sizeof(SP_TOKEN) + skipLen;
            pToken = (PSP_TOKEN) curPtr;
            skipLen = (pToken->tokenLen + 0x03) & ~0x03;
        }

        if( usedLen + SPToken.tokenLen + sizeof(SP_TOKEN) >
            spDataLen )
        {
            bcmuLog_error("Scratch pad overflow by %d bytes.  Information not saved.\n",
                (usedLen + SPToken.tokenLen + (int)sizeof(SP_TOKEN)) -
                spDataLen);
            if (putScratchPadFile(fd, pBuf, spDataLen, 0) < 0)
            {
                bcmuLog_error("putScratchPadFile() failed");
            }
            return sts;
        }

        curPtr = pBuf + sizeof(SP_HEADER);
        curLen = sizeof(SP_HEADER);
        while( curLen < usedLen )
        {
            pToken = (PSP_TOKEN) curPtr;
            skipLen = (pToken->tokenLen + 0x03) & ~0x03;
            if (strncmp(pToken->tokenName, tokenId, TOKEN_NAME_LEN) == 0)
            {
                // The token id already exists.
                if( tokBuf && pToken->tokenLen == bufLen )
                {
                    // The length of the new data and the existing data is the
                    // same.  Overwrite the existing data.
                    memcpy((curPtr+sizeof(SP_TOKEN)), tokBuf, bufLen);
                    putAtEnd = 0;
                }
                else
                {
                    // The length of the new data and the existing data is
                    // different.  Shift the rest of the scratch pad to this
                    // token's location and put this token's data at the end.
                    char *nextPtr = curPtr + sizeof(SP_TOKEN) + skipLen;
                    int copyLen = usedLen - (curLen+sizeof(SP_TOKEN) + skipLen);
                    memcpy( curPtr, nextPtr, copyLen );
                    memset( curPtr + copyLen, 0x00, 
                        spDataLen - (curLen + copyLen) );
                    usedLen -= sizeof(SP_TOKEN) + skipLen;
                }
                break;
            }

            // get next token
            curPtr += sizeof(SP_TOKEN) + skipLen;
            curLen += sizeof(SP_TOKEN) + skipLen;
        } // end while

        if( putAtEnd )
        {
            if( tokBuf )
            {
                // length check was done when Calculate the used length. Won't overrun here.
                /* coverity[overrun-local] */
                memcpy( pBuf + usedLen, &SPToken, sizeof(SP_TOKEN) );
                memcpy( pBuf + usedLen + sizeof(SP_TOKEN), tokBuf, bufLen );
            }
            memcpy( pBuf, &SPHead, sizeof(SP_HEADER) );
        }

    }

    sts = putScratchPadFile(fd, pBuf, spDataLen, 1);

    return sts;
}


SINT32 devCtl_scratchPadClearAll(const char *fileName)
{ 
    UINT32 spDataLen = 0;
    SINT32 sts = -1;
    char *pBuf = NULL;
    int fd;
 
    fd = getScratchPadFile(fileName, &pBuf, &spDataLen);
    if( fd < 0 ) 
    {
        if (pBuf) free(pBuf);
        return 0;
    }

    memset(pBuf, 0x00, spDataLen);

    sts = putScratchPadFile(fd, pBuf, spDataLen, 1);

    return sts;
}

#if defined(EPON_SDK_BUILD)
UINT32 devCtl_getNumVoipPorts(unsigned int *voip_ports)
{
   BcmRet ret;
   
   ret = devCtl_boardDriverIoctl(BOARD_IOCTL_GET_NUM_VOIP_PORTS,
                           0, NULL,
                           0, 0, voip_ports);
   return ret;
}

#endif  /* EPON_SDK_BUILD */

UINT64 devCtl_getSdramSize(void)
{
   UINT32 size;
   BcmRet ret;
   /* SDRAM size in MB from board driver */
   ret = devCtl_boardDriverIoctl(BOARD_IOCTL_GET_SDRAM_SIZE,
                           0, NULL,
                           0, 0, &size);
   return (ret == BCMRET_SUCCESS ? ((UINT64)size) << 20: 0);
}

BcmRet devCtl_getChipId(UINT32 *chipId)
{
    return( devCtl_boardDriverIoctl(BOARD_IOCTL_GET_CHIP_ID, 0, NULL, 0, 0, chipId) );
}


BcmRet devCtl_boardDriverIoctl(UINT32 boardIoctl,
                         BOARD_IOCTL_ACTION action,
                         char *string,
                         SINT32 strLen,
                         SINT32 offset,
                         void *data)
{
    BOARD_IOCTL_PARMS ioctlParms;
    SINT32 boardFd = 0;
    SINT32 rc = 0;
    BcmRet ret=BCMRET_SUCCESS;

    boardFd = open(BOARD_DEVICE_NAME, O_RDWR);

    if ( boardFd != -1 )
    {
        ioctlParms.string = string;
        ioctlParms.strLen = strLen;
        ioctlParms.offset = offset;
        ioctlParms.action = action;
        ioctlParms.buf    = data;
        ioctlParms.result = -1;

        /* Make sure our strlen is correct for SCRATCHPAD READ/WRITES */
        if (((boardIoctl == BOARD_IOCTL_FLASH_READ)  && (ioctlParms.action == SCRATCH_PAD)) ||
            ((boardIoctl == BOARD_IOCTL_FLASH_WRITE) && (ioctlParms.action == SCRATCH_PAD)) )
        {
            if( ioctlParms.string && strlen(ioctlParms.string) && (ioctlParms.strLen == 0) )
                ioctlParms.strLen = strlen(ioctlParms.string);
        }

        rc = ioctl(boardFd, boardIoctl, &ioctlParms);
        close(boardFd);

        /*
         * When reading the scratch pad, the return value indicates the count.
         * Check for that condition first.
         */
        if (((boardIoctl == BOARD_IOCTL_FLASH_READ) && (action == SCRATCH_PAD)) ||
            ((boardIoctl == BOARD_IOCTL_FLASH_LIST) && (action == SCRATCH_PAD)) ||
            (boardIoctl == BOARD_IOCTL_BOOT_IMAGE_OPERATION) ||
            (boardIoctl == BOARD_IOCTL_GET_SEQUENCE_NUMBER))
        {
           /*
            * The kernel will either return the number of bytes read,
            * or if the user provided buffer was not big enough, a
            * negative number indicating the number of bytes needed.
            */
           ret = (BcmRet)ioctlParms.result;
        }
        else
        { 
           if (rc < 0)
           {
              bcmuLog_debug("boardIoctl=0x%x action=%d rc=%d errno=%d", boardIoctl, action, rc, errno);
              ret = BCMRET_INVALID_ARGUMENTS;
           }
        
           /* ioctl specific return data */
           if (ret == BCMRET_SUCCESS)
           {
              if ((boardIoctl == BOARD_IOCTL_GET_CHIP_ID) ||
                  (boardIoctl == BOARD_IOCTL_GET_CHIP_REV) ||
                  (boardIoctl == BOARD_IOCTL_GET_NUM_ENET_MACS) ||
                  (boardIoctl == BOARD_IOCTL_GET_NUM_VOIP_PORTS) ||
                  (boardIoctl == BOARD_IOCTL_GET_NUM_ENET_PORTS) ||
                  (boardIoctl == BOARD_IOCTL_GET_NUM_MAC_ADDRESSES) ||                  
                  (boardIoctl == BOARD_IOCTL_GET_SDRAM_SIZE) ||
                  (boardIoctl == BOARD_IOCTL_GET_BTRM_BOOT) ||
                  (boardIoctl == BOARD_IOCTL_GET_BOOT_SECURE) ||
                  (boardIoctl == BOARD_IOCTL_FLASH_READ && action == FLASH_SIZE) ||
                  (boardIoctl == BOARD_IOCTL_GET_FLASH_TYPE) ||
                  (boardIoctl == BOARD_IOCTL_GETSET_BOOT_INACTIVE_IMAGE))
              {
                 if (data != NULL)
                 {
                    *((UINT32 *)data) = (UINT32) ioctlParms.result;
                 }
              }
           }
        }
    }
    else
    {
       bcmuLog_error("Unable to open device %s", BOARD_DEVICE_NAME);
       ret = BCMRET_INTERNAL_ERROR;
    }

    return ret;
}

