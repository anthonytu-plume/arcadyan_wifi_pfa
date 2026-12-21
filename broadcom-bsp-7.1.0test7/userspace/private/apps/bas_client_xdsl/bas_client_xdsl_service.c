/*****************************************************************************
 *
 *  Copyright (c) 2022  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard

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
*********************************************************************/

#include "xdsldrv.h"
#undef bool

#include "bas_client_xdsl_service.h"
#include "bas_client_xdsl_notif.h"
#include "bas_base64.h"

#include <stdbool.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <sys/stat.h>
#include "bas_debug_log.h" // needed for BAS_LOG_MSG
#define USE_PRINTF 0
#if USE_PRINTF
#undef BAS_LOG_MSG
#undef BAS_LOG_ERROR
#define BAS_LOG_MSG(x) printf x
#define BAS_LOG_ERROR BAS_LOG_MSG
#endif

#ifdef SUPPORT_DSL_BONDING
#define MAX_DSL_LINE    2
#else
#define MAX_DSL_LINE    1
#endif

#define DELAYED_FW_APPLY_SEC              10
#define DELAYED_FW_SHOWTIME_CHECK_SEC     10
#define DELAYED_FW_SHOWTIME_CHECK_RETRIES 12

#define TARGET_FILENAME PHY_BIN_FROM_TMP

#define MSG_FIELD_NAME_TYPE              "type"
#define MSG_FIELD_NAME_TRANS_ID          "id"
#define MSG_FIELD_NAME_FILESIZE          "fs"
#define MSG_FIELD_NAME_CHUNKS_COUNT_MAX  "chkCntMax"
#define MSG_FIELD_NAME_CHUNK_ID          "chkId"
#define MSG_FIELD_NAME_CHUNK_LENGTH      "chkLen"
#define MSG_FIELD_NAME_CHUNK             "chk"
#define MSG_FIELD_NAME_REPLY_CODE        "code"
#define MSG_FIELD_NAME_CRC               "crc"
#define MSG_FIELD_NAME_DELAYSEC          "delayed"
#define MSG_FIELD_NAME_KEEP              "keep"
#define MSG_FIELD_NAME_DRYRUN            "dry"

#define CHUNK_BYTES_BUFFER_LEN (1<<16)
#define CHUNK_B64_LEN (((CHUNK_BYTES_BUFFER_LEN/3)+3)<<2)

#define LOG_PREFIX "bas.xdsl.service -- "

#define ERR_NO_FIELD_ID 1
#define ERR_NO_FIELD_FS 2
#define ERR_NO_FIELD_CHKCNTMAX 3
#define ERR_NO_FIELD_CHKID 4
#define ERR_NO_FIELD_CHKLEN 5
#define ERR_NO_FIELD_CHK 6
#define ERR_CHKLEN_AND_CHK_MISMATCH 7
#define ERR_NOT_INITIAL_CHUNK 8
#define ERR_CHKID_MISMATCH 9
#define ERR_BUFFER_ALLOC 10
#define ERR_CHUNK_TOO_BIG 11
#define ERR_CHUNK_DECODE 12
#define ERR_FILE_OPEN 13
#define ERR_FILE_WRITE 14
#define ERR_DESCRIPTOR 15
#define ERR_FILE_STAT 16
#define ERR_FILE_SIZE 17
#define ERR_ZERO_ID 18
#define ERR_FAILED_FW_UPDATE 19
#define ERR_INVALID_ID 20
#define ERR_ALLOC_FAIL 21
#define ERR_DELAYED_APPLY_IN_PROGRESS 22
#define ERR_MISSING_DATA 23
#define ERR_MISSING_CHUNKS 24
#define ERR_MISSING_FILENAME 25
#define ERR_INVALID_CRC 26
#define ERR_FW_APPLY_INVALID_STATE_1 27
#define ERR_FW_APPLY_INVALID_STATE_2 28
#define ERR_FW_APPLY_DONE 29
#define ERR_FAILED_READING_LINE_STATE 30

typedef struct
{
    //
    // transaction message fields
    //
    
    int id;
    int fs; // target file byte size
    
    // fields for "fw_send"
    int chkCntMax; // number of chunks in per current file transaction
    int chkId; // this field is used to keep track of the number of received and accepted messages
    int chkLen; // length of a Base64 chunk
    char* chk;
    
    // fields for "fw_apply"
    int crc; // at the moment not used

// runtime fields
    int fd; // output file descriptor
    int chkReceivedCount;
    int convertedBytesCount;
    
    bool isFwApplied; // if fw_apply was success
    int fwDelayedApplyErrCode; // set by delayed apply function

    // these have to be at the end of the struct for clear_fw_msg func
    uint8_t* curbuf;
    uint8_t* rotbuf[2];
} fw_msg_t;
static volatile fw_msg_t fwMsg = {0};

static
void __attribute__((unused)) clear_fw_msg(volatile fw_msg_t* m, bool all)
{
    //printf("memset on block size %d\n", (void*)&m->curbuf-(void*)m);
    if (all)
        memset((void*)m, 0, sizeof(fw_msg_t));
    else
        memset((void*)m, 0, (void*)&m->curbuf-(void*)m); // clearing all fields except buf pointers
    m->fd = -1;
}

static
void service_fw_send(BAS_ObjectHandle req_msg, BAS_ObjectHandle resp_msg)
{
    fw_msg_t  tmpMsg;

    int err =0;

    bool force_new = false;
    bool file_xfer_done __attribute__((unused)) = false; // used for when we are done with the file

    if (!err && !BAS_Object_GetInt32(req_msg, MSG_FIELD_NAME_TRANS_ID, &tmpMsg.id))
        err = ERR_NO_FIELD_ID;
    if (!err && (tmpMsg.id==0)) // just in case
        err = ERR_ZERO_ID;
    if (!err && !BAS_Object_GetInt32(req_msg, MSG_FIELD_NAME_FILESIZE, &tmpMsg.fs))
        err = ERR_NO_FIELD_FS;
    if (!err && !BAS_Object_GetInt32(req_msg, MSG_FIELD_NAME_CHUNKS_COUNT_MAX, &tmpMsg.chkCntMax))
        err = ERR_NO_FIELD_CHKCNTMAX;
    if (!err && !BAS_Object_GetInt32(req_msg, MSG_FIELD_NAME_CHUNK_ID, &tmpMsg.chkId))
        err = ERR_NO_FIELD_CHKID;
    if (!err && !BAS_Object_GetInt32(req_msg, MSG_FIELD_NAME_CHUNK_LENGTH, &tmpMsg.chkLen))
        err = ERR_NO_FIELD_CHKLEN;
    if (!err && (NULL==(tmpMsg.chk=BAS_Object_GetString(req_msg, MSG_FIELD_NAME_CHUNK))))
        err = ERR_NO_FIELD_CHK;
    if (!err && (tmpMsg.chkLen!=strlen(tmpMsg.chk)))
        err = ERR_CHKLEN_AND_CHK_MISMATCH;

    if (!err && fwMsg.id && (tmpMsg.id!=fwMsg.id)) // "id" passed from BAS-P is never 0, so can use this fact for the check
    {
        BAS_LOG_MSG((LOG_PREFIX "id mismatch: new id:0x%x old id:0x%x...try forcing new\n", tmpMsg.id, fwMsg.id));
        // at this point we can assume that this is a new file and force
        // just have to make sure the chkId=0
        if (tmpMsg.chkId!=0) // not initial chunk, so this is bad
        {
            err = ERR_NOT_INITIAL_CHUNK;
        }
        else
        {
            force_new = true;
        }
    }

    // check if chkId is valid, i.e. corresponds to chkReceivedCount
    if (!force_new)
    if ( !err && (tmpMsg.chkId != fwMsg.chkReceivedCount) )
    {
        BAS_LOG_ERROR((LOG_PREFIX "unexpected chkId:%u with chkReceivedCount:%u\n", tmpMsg.chkId, fwMsg.chkReceivedCount));
        err = ERR_CHKID_MISMATCH;
    }

    /////////////////////////////
    // converting chk to bytes
    //
    //

    // check if we have buffer
    if (!err)
    {
        if (fwMsg.curbuf==NULL)
        {
            BAS_LOG_MSG((LOG_PREFIX "allocating buffer for decoded chunks\n"));
            if (NULL==(fwMsg.curbuf=malloc(CHUNK_BYTES_BUFFER_LEN * 2)))
            {
                BAS_LOG_ERROR((LOG_PREFIX "failed to malloc fwMsg.buf\n"));
                err = ERR_BUFFER_ALLOC;
            }
            else
            {
                fwMsg.rotbuf[0] = fwMsg.curbuf;
                fwMsg.rotbuf[1] = fwMsg.curbuf+CHUNK_BYTES_BUFFER_LEN;
            }
        }

        tmpMsg.curbuf = fwMsg.curbuf;
        tmpMsg.rotbuf[0] = fwMsg.rotbuf[0];
        tmpMsg.rotbuf[1] = fwMsg.rotbuf[1];
        
        if (tmpMsg.curbuf && (CHUNK_B64_LEN<tmpMsg.chkLen) )
        {
            BAS_LOG_ERROR((LOG_PREFIX "base64 chunk length is greater than %d\n", CHUNK_B64_LEN));
            err = ERR_CHUNK_TOO_BIG;
        }
    }

    // converting
    if (!err)
    {
        tmpMsg.curbuf
            = (tmpMsg.curbuf==tmpMsg.rotbuf[0])
            ? tmpMsg.rotbuf[1]
            : tmpMsg.rotbuf[0];
        
        tmpMsg.convertedBytesCount = bbase64_decode(tmpMsg.chk, tmpMsg.chkLen, tmpMsg.curbuf, CHUNK_BYTES_BUFFER_LEN);
        if (tmpMsg.convertedBytesCount<=0)
        {
            BAS_LOG_ERROR((LOG_PREFIX "failed to decode chunk (chkId:%u)\n", tmpMsg.chkId));
            err = ERR_CHUNK_DECODE;
        }
    }


    ////////////////////
    //
    //  storing to file
    //
    //  TODO: at this point can have a mutex lock
    //        to guard/sync file writes and fwMsg update
    //
    //    MUTEX LOCK START
    //
    if (!err)
    {
        if (force_new)
        {
            if (fwMsg.fd>=0)
                close(fwMsg.fd);
            fwMsg.fd = -1;
        }
        
        if ((fwMsg.fd<0) && (0>(fwMsg.fd=open(TARGET_FILENAME, O_WRONLY|O_CREAT|O_TRUNC))))
        {
            BAS_LOG_ERROR((LOG_PREFIX "failed to open file to write\n"));
            err = ERR_FILE_OPEN;
        }
        else
        {
            tmpMsg.fd = fwMsg.fd;
        }
    }

    if (!err && (0>=write(tmpMsg.fd, (void*)tmpMsg.curbuf, tmpMsg.convertedBytesCount)))
    {
        BAS_LOG_ERROR((LOG_PREFIX "failed to write to file\n"));
        err = ERR_FILE_WRITE;
    }
    
    //   cleanup/sync fwMsg object
    if (!err)
    {
        tmpMsg.chkReceivedCount = tmpMsg.chkId+1;
        //BAS_LOG_MSG((LOG_PREFIX "tmpMsg count/max: %u/%u\n", tmpMsg.chkReceivedCount, tmpMsg.chkCntMax));
        if (tmpMsg.chkReceivedCount>=tmpMsg.chkCntMax)
        {
            // we are done getting the file
            file_xfer_done = true;
            
            if (tmpMsg.fd<0)
            {
                BAS_LOG_ERROR((LOG_PREFIX "invalid file descriptor\n"));
                err = ERR_DESCRIPTOR;
            }
            else
            {
                struct stat st;
                
                close(tmpMsg.fd);
                tmpMsg.fd = -1;

                if ( 0 > stat(TARGET_FILENAME, &st) ) // stat returns -1 on error
                {
                    BAS_LOG_ERROR((LOG_PREFIX "stat failed on '%s'\n", TARGET_FILENAME));
                    err = ERR_FILE_STAT;
                }
                else if ( tmpMsg.fs != (int)st.st_size )
                {
                    BAS_LOG_ERROR((LOG_PREFIX "file size mismatch (exp)%u != (fin)%u\n", tmpMsg.fs, (int)st.st_size));
                    tmpMsg.fs = (int)st.st_size; // will return error with actual fs
                    err = ERR_FILE_SIZE;
                }
            }
        }
        
        fwMsg = tmpMsg;
        BAS_LOG_MSG((LOG_PREFIX "fwMsg count/max: %u/%u\n", fwMsg.chkReceivedCount, fwMsg.chkCntMax));
    }
    
    //
    //     MUTEX LOCK FINISH
    //
    ///////////////////////////////////


    //////////////////////
    //
    //  report back
    //
    BAS_Object_AddInt32(resp_msg, MSG_FIELD_NAME_REPLY_CODE, err);
    BAS_Object_AddString(resp_msg, MSG_FIELD_NAME_TYPE, "fw_send");
    BAS_Object_AddInt32(resp_msg, MSG_FIELD_NAME_TRANS_ID, tmpMsg.id);
    BAS_Object_AddInt32(resp_msg, MSG_FIELD_NAME_CHUNK_ID, tmpMsg.chkId);
    BAS_Object_AddInt32(resp_msg, MSG_FIELD_NAME_CHUNK_LENGTH, tmpMsg.chkLen);

#if 0
    BAS_Object_AddUint32(resp_msg, "blah", 2948606189U);
    {
        unsigned int blah=0;
        BAS_Object_GetUint32(resp_msg, "blah", &blah);
        printf("blah: %u\n", blah);
        printf("blah: %u %u\n", (blah>>16)&0xFFFF , blah&0xFFFF);
    }
#endif
    
    if (err)
    {
        if (err == ERR_FILE_SIZE)
            BAS_Object_AddUint32(resp_msg, MSG_FIELD_NAME_FILESIZE, tmpMsg.fs);
    }
    
}

typedef struct delayed_fw_apply_t delayed_fw_apply_t;
struct delayed_fw_apply_t {
    fw_msg_t fwMsg;
    
    // some runtime fields
    bool dryrun;
    bool isAlloced; // for cleaning purposes
    bool isAllocedFn; // for cleaning purposes
    const char* fn;
};

static
void release_delayed_fw_apply(void* ptr)
{
    delayed_fw_apply_t *o = (delayed_fw_apply_t*)ptr;
    if (o) {
        bool doFree = o->isAlloced;
        if (o->isAllocedFn) {
            free((void*)o->fn);
        }
        memset(o, 0, sizeof(delayed_fw_apply_t));
        if (doFree) {
            free(o);
        }
    }
}

typedef struct delayed_fw_showtime_check_t delayed_fw_showtime_check_t;
struct delayed_fw_showtime_check_t {
    int checkRetries;
    unsigned char oldAdslTrainingState[MAX_DSL_LINE];
    
    // some runtime fields
    bool isAlloced; // for cleaning purposes
};

static
void release_delayed_fw_showtime_check(void* ptr)
{
    delayed_fw_showtime_check_t* o = (delayed_fw_showtime_check_t*)ptr;
    if (o) {
        bool doFree = o->isAlloced;
        memset(o, 0, sizeof(delayed_fw_showtime_check_t));
        if (doFree) {
            free(o);
        }
    }
}
// CRC alg. taken from HdlcFramer
static
unsigned int crc32Table[256] = {
      0x00000000, 0x77073096, 0xee0e612c, 0x990951ba,
      0x076dc419, 0x706af48f, 0xe963a535, 0x9e6495a3,
      0x0edb8832, 0x79dcb8a4, 0xe0d5e91e, 0x97d2d988,
      0x09b64c2b, 0x7eb17cbd, 0xe7b82d07, 0x90bf1d91,
      0x1db71064, 0x6ab020f2, 0xf3b97148, 0x84be41de,
      0x1adad47d, 0x6ddde4eb, 0xf4d4b551, 0x83d385c7,
      0x136c9856, 0x646ba8c0, 0xfd62f97a, 0x8a65c9ec,
      0x14015c4f, 0x63066cd9, 0xfa0f3d63, 0x8d080df5,
      0x3b6e20c8, 0x4c69105e, 0xd56041e4, 0xa2677172,
      0x3c03e4d1, 0x4b04d447, 0xd20d85fd, 0xa50ab56b,
      0x35b5a8fa, 0x42b2986c, 0xdbbbc9d6, 0xacbcf940,
      0x32d86ce3, 0x45df5c75, 0xdcd60dcf, 0xabd13d59,
      0x26d930ac, 0x51de003a, 0xc8d75180, 0xbfd06116,
      0x21b4f4b5, 0x56b3c423, 0xcfba9599, 0xb8bda50f,
      0x2802b89e, 0x5f058808, 0xc60cd9b2, 0xb10be924,
      0x2f6f7c87, 0x58684c11, 0xc1611dab, 0xb6662d3d,
      0x76dc4190, 0x01db7106, 0x98d220bc, 0xefd5102a,
      0x71b18589, 0x06b6b51f, 0x9fbfe4a5, 0xe8b8d433,
      0x7807c9a2, 0x0f00f934, 0x9609a88e, 0xe10e9818,
      0x7f6a0dbb, 0x086d3d2d, 0x91646c97, 0xe6635c01,
      0x6b6b51f4, 0x1c6c6162, 0x856530d8, 0xf262004e,
      0x6c0695ed, 0x1b01a57b, 0x8208f4c1, 0xf50fc457,
      0x65b0d9c6, 0x12b7e950, 0x8bbeb8ea, 0xfcb9887c,
      0x62dd1ddf, 0x15da2d49, 0x8cd37cf3, 0xfbd44c65,
      0x4db26158, 0x3ab551ce, 0xa3bc0074, 0xd4bb30e2,
      0x4adfa541, 0x3dd895d7, 0xa4d1c46d, 0xd3d6f4fb,
      0x4369e96a, 0x346ed9fc, 0xad678846, 0xda60b8d0,
      0x44042d73, 0x33031de5, 0xaa0a4c5f, 0xdd0d7cc9,
      0x5005713c, 0x270241aa, 0xbe0b1010, 0xc90c2086,
      0x5768b525, 0x206f85b3, 0xb966d409, 0xce61e49f,
      0x5edef90e, 0x29d9c998, 0xb0d09822, 0xc7d7a8b4,
      0x59b33d17, 0x2eb40d81, 0xb7bd5c3b, 0xc0ba6cad,
      0xedb88320, 0x9abfb3b6, 0x03b6e20c, 0x74b1d29a,
      0xead54739, 0x9dd277af, 0x04db2615, 0x73dc1683,
      0xe3630b12, 0x94643b84, 0x0d6d6a3e, 0x7a6a5aa8,
      0xe40ecf0b, 0x9309ff9d, 0x0a00ae27, 0x7d079eb1,
      0xf00f9344, 0x8708a3d2, 0x1e01f268, 0x6906c2fe,
      0xf762575d, 0x806567cb, 0x196c3671, 0x6e6b06e7,
      0xfed41b76, 0x89d32be0, 0x10da7a5a, 0x67dd4acc,
      0xf9b9df6f, 0x8ebeeff9, 0x17b7be43, 0x60b08ed5,
      0xd6d6a3e8, 0xa1d1937e, 0x38d8c2c4, 0x4fdff252,
      0xd1bb67f1, 0xa6bc5767, 0x3fb506dd, 0x48b2364b,
      0xd80d2bda, 0xaf0a1b4c, 0x36034af6, 0x41047a60,
      0xdf60efc3, 0xa867df55, 0x316e8eef, 0x4669be79,
      0xcb61b38c, 0xbc66831a, 0x256fd2a0, 0x5268e236,
      0xcc0c7795, 0xbb0b4703, 0x220216b9, 0x5505262f,
      0xc5ba3bbe, 0xb2bd0b28, 0x2bb45a92, 0x5cb36a04,
      0xc2d7ffa7, 0xb5d0cf31, 0x2cd99e8b, 0x5bdeae1d,
      0x9b64c2b0, 0xec63f226, 0x756aa39c, 0x026d930a,
      0x9c0906a9, 0xeb0e363f, 0x72076785, 0x05005713,
      0x95bf4a82, 0xe2b87a14, 0x7bb12bae, 0x0cb61b38,
      0x92d28e9b, 0xe5d5be0d, 0x7cdcefb7, 0x0bdbdf21,
      0x86d3d2d4, 0xf1d4e242, 0x68ddb3f8, 0x1fda836e,
      0x81be16cd, 0xf6b9265b, 0x6fb077e1, 0x18b74777,
      0x88085ae6, 0xff0f6a70, 0x66063bca, 0x11010b5c,
      0x8f659eff, 0xf862ae69, 0x616bffd3, 0x166ccf45,
      0xa00ae278, 0xd70dd2ee, 0x4e048354, 0x3903b3c2,
      0xa7672661, 0xd06016f7, 0x4969474d, 0x3e6e77db,
      0xaed16a4a, 0xd9d65adc, 0x40df0b66, 0x37d83bf0,
      0xa9bcae53, 0xdebb9ec5, 0x47b2cf7f, 0x30b5ffe9,
      0xbdbdf21c, 0xcabac28a, 0x53b39330, 0x24b4a3a6,
      0xbad03605, 0xcdd70693, 0x54de5729, 0x23d967bf,
      0xb3667a2e, 0xc4614ab8, 0x5d681b02, 0x2a6f2b94,
      0xb40bbe37, 0xc30c8ea1, 0x5a05df1b, 0x2d02ef8d
};

#define CRC32_INIT			0xFFFFFFFF
#define CRC32_FINAL(crc)	((crc) ^ 0xFFFFFFFF)
#define	CRC32_UPDATE(crc,b)	(((crc) >> 8) ^ crc32Table[((crc) ^ (b)) & 0xFF])

static
bool do_crc_on_file(const char*fn, unsigned int expected_crc)
{
    BAS_LOG_MSG((LOG_PREFIX "%s: expected_crc 0x%08x\n", __FUNCTION__, expected_crc));
    if (!fn) {
        BAS_LOG_ERROR((LOG_PREFIX "%s: no filename provided\n", __FUNCTION__));
        return false;
    }
    
    int fd = open(fn, O_RDONLY);
    if (fd<0) {
        BAS_LOG_ERROR((LOG_PREFIX "%s: failed opening the file '%s'\n", __FUNCTION__, fn));
        return false;
    }

    ssize_t n = 0;
    char buf[256];

    unsigned int crc = CRC32_INIT;
    while (0<(n=read(fd, buf, sizeof(buf))))
    {
        for (ssize_t i =0; i<n;i++)
        {
            crc = CRC32_UPDATE(crc, buf[i]);
        }
    }
  
    close(fd);

    if (n<0) {
        BAS_LOG_ERROR((LOG_PREFIX "%s: failed reading the file '%s'\n", __FUNCTION__, fn));
        return false;
    }

    crc = CRC32_FINAL(crc);
    BAS_LOG_MSG((LOG_PREFIX "%s: computed crc 0x%08x\n", __FUNCTION__, crc));
    if (crc != expected_crc) {
        BAS_LOG_ERROR((LOG_PREFIX "%s: crc failed for '%s'\n", __FUNCTION__, fn));
        return false;
    }
  
    return true;
}

static
BcmRet getAdslTrainingState(unsigned char states[], int numOfLines)
{
    int lineId;
    adslMibInfo adslMib;

    BcmRet retval = BCMRET_INTERNAL_ERROR;
    
    for (lineId=0;lineId<numOfLines;lineId++)
    {
        long len = sizeof(adslMibInfo);
        if (BCMRET_SUCCESS != (retval=xdslCtl_GetObjectValue(lineId, NULL, 0, (char*)&adslMib, &len)))
        {
            BAS_LOG_ERROR((LOG_PREFIX "%s: failed reading MIB...continue\n", __FUNCTION__));
            return retval;
        }
        states[lineId] = adslMib.adslTrainingState;
    }

    return retval;
}

void delayed_fw_showtime_check(xdsl_delayed_func_t* o)
{
    delayed_fw_showtime_check_t data_blank = {0};
    delayed_fw_showtime_check_t* data = &data_blank;

    bool isConnected = false;
    bool restoreFw = false;

    unsigned char states[MAX_DSL_LINE] = {0};
    
    if (o->data)
        data = (delayed_fw_showtime_check_t*)o->data;

    BAS_LOG_MSG((LOG_PREFIX "%s called retries left: %d\n", __FUNCTION__, data->checkRetries));

    if (BCMRET_SUCCESS==getAdslTrainingState(states, MAX_DSL_LINE))
    {
        int lineId;
        
        // Here we want to compare current lines state vs old (before fw update)
        // Per line, if the line was previously Connected and now it is Disconnected
        // we considered it unacceptable state and will wait more or revert to the previous fw
        for (lineId=0;lineId<MAX_DSL_LINE;lineId++)
        {
            if (states[lineId]==kAdslTrainingConnected)
            {
                isConnected = true;
            }
            else
            {
                if (data->oldAdslTrainingState[lineId]==kAdslTrainingConnected)
                {
                    isConnected = false;
                    break;
                }
            }
        }
    }

    if (isConnected)
    {
        BAS_LOG_MSG((LOG_PREFIX "%s: in showtime\n", __FUNCTION__));
        data->checkRetries = 0;
    }
    else
    {
        if (data->checkRetries>0) {
            data->checkRetries--;
            o->delaySec = DELAYED_FW_SHOWTIME_CHECK_SEC;
        }
        else {
            data->checkRetries = 0;
            restoreFw = true;
        }
    }
    
    if (restoreFw)
    {
        char usetmp=0;
        long len=sizeof(usetmp);
        char oidStr[] = {kOidAdslPrivateSysCtl, kOidAdslPrivateSysLoadPhyFromTmp};
        BAS_LOG_MSG(("phy update (recovering) (1/2)\n"));
        if (BCMRET_SUCCESS == xdslCtl_SetObjectValue(0, oidStr, sizeof(oidStr), (char*)&usetmp, &len))
        {
            BAS_LOG_MSG((LOG_PREFIX "phy update (recovering) (2/2)\n"));
            xdslCtl_CallBackDrv(0);
            BAS_LOG_MSG((LOG_PREFIX "phy update done (recovering)\n"));
        }
        else
        {
            BAS_LOG_ERROR((LOG_PREFIX "phy update failed (recovering)\n"));
        }
    }
}

void delayed_fw_apply(xdsl_delayed_func_t* o)
{
    int err =0;
    delayed_fw_apply_t data_blank = {0};
    delayed_fw_apply_t * data = &data_blank;
    
    unsigned char states[MAX_DSL_LINE] = {0};
    
    BAS_LOG_MSG((LOG_PREFIX "%s called\n", __FUNCTION__));

    if (!err && (!o||!o->data))
        err = ERR_MISSING_DATA;
    if (!err)
        data = (delayed_fw_apply_t*)o->data;
    if (!err && !data->fn)
        err = ERR_MISSING_FILENAME;
    
    //////////////////////////////////
    // perform various checks again
    //
    // TODO: need mutex for fwMsg accesses
    
    if (!err && (fwMsg.id!=data->fwMsg.id))
        err = ERR_INVALID_ID;
    
    if (!err && (fwMsg.chkCntMax!=fwMsg.chkReceivedCount))
        err = ERR_MISSING_CHUNKS;

    // checking file size
    if (!err)
    {
        struct stat st;
        if ( 0 > stat(data->fn, &st) ) // stat returns -1 on error
        {
            BAS_LOG_ERROR((LOG_PREFIX "stat failed on '%s'\n", data->fn));
            err = ERR_FILE_STAT;
        }
        else if ( data->fwMsg.fs != (int)st.st_size )
        {
            BAS_LOG_ERROR((LOG_PREFIX "file size mismatch (exp)%u != (fin)%u\n", data->fwMsg.fs, (int)st.st_size));
            data->fwMsg.fs = (int)st.st_size; // will return error with actual fs
            err = ERR_FILE_SIZE;
        }
    }

    // check crc
    // if "crc" is 0, no check is done
    if (!err && data->fwMsg.crc && !do_crc_on_file(data->fn, (unsigned int)data->fwMsg.crc))
    {
        err = ERR_INVALID_CRC;
    }

#if 0
    if (!err)
        BAS_LOG_MSG((LOG_PREFIX "requesting phy update (dry-run)\n"));
#else
    // apply to PHY
    if (!err)
    {
        if (data->dryrun) {
            BAS_LOG_MSG((LOG_PREFIX "requesting phy update (dry-run)\n"));
        }
        else {
            char usetmp=BAS_LOAD_PHY_FROM_TMP_EN; // =(BAS_LOAD_PHY_FROM_TMP_EN|BAS_LOAD_PHY_FROM_TMP_EN_KEEP); // <-- with "persistency"
            long len=sizeof(usetmp);
            char oidStr[] = {kOidAdslPrivateSysCtl, kOidAdslPrivateSysLoadPhyFromTmp};

            if (BCMRET_SUCCESS!=getAdslTrainingState(states, MAX_DSL_LINE))
            {
                BAS_LOG_ERROR((LOG_PREFIX "failed reading training state\n"));
                err = ERR_FAILED_READING_LINE_STATE;
            }
            else
            {
                BAS_LOG_MSG((LOG_PREFIX "phy update (1/2)\n"));
                if (BCMRET_SUCCESS == xdslCtl_SetObjectValue(0, oidStr, sizeof(oidStr), (char*)&usetmp, &len))
                {
                    BAS_LOG_MSG((LOG_PREFIX "phy update (2/2)\n"));
                    xdslCtl_CallBackDrv(0);
                    BAS_LOG_MSG((LOG_PREFIX "phy update done\n"));
                }
                else
                {
                    BAS_LOG_ERROR((LOG_PREFIX "phy update failed\n"));
                    err = ERR_FAILED_FW_UPDATE;
                }
            }
        }
    }
#endif
    
    //
    // do final cleanup
    //
    // TODO: need mutex
    if (!err) {
        fwMsg.isFwApplied = true;
        fwMsg.fwDelayedApplyErrCode = 0;

        xdsl_delayed_func_t o = {
            .cb = delayed_fw_showtime_check
            ,.cbFreeData = release_delayed_fw_showtime_check
            ,.delaySec = DELAYED_FW_SHOWTIME_CHECK_SEC
            ,.data = malloc(sizeof(delayed_fw_showtime_check_t))
        };
        if (o.data) {
            delayed_fw_showtime_check_t* ptr = (delayed_fw_showtime_check_t*)o.data;
            ptr->isAlloced = true;
            ptr->checkRetries = DELAYED_FW_SHOWTIME_CHECK_RETRIES;
            memcpy(ptr->oldAdslTrainingState, states, sizeof(ptr->oldAdslTrainingState));
        }
        xdsl_register_delayed_func(DELAYED_SERV_FW_CHECK, &o);
    }
    else {
        fwMsg.fwDelayedApplyErrCode = err;
    }
}

static
void service_fw_apply(BAS_ObjectHandle req_msg, BAS_ObjectHandle resp_msg)
{
    delayed_fw_apply_t *data = NULL;

    // since data is alloc'd, have to save id in temp var for reuse
    int msgId = 0;
    
    int err =0;
    
    // allocating memory for delayed fw apply
    if (!err && (NULL==(data=malloc(sizeof(delayed_fw_apply_t)))))
        err = ERR_ALLOC_FAIL;
    if (!err)
    {
        data->isAlloced = true;
        data->isAllocedFn = false; // currently using global filename string(i.e.TARGET_FILENAME), so do not free it
        data->fn = TARGET_FILENAME;
    }

    //////////////////////////
    // reading req msg fields


    // checking "id" field
    if (!err && !BAS_Object_GetInt32(req_msg, MSG_FIELD_NAME_TRANS_ID, &msgId))
        err = ERR_NO_FIELD_ID;
    if (data)
        data->fwMsg.id = msgId;
    if (!err && (data->fwMsg.id==0)) // just in case to avoid some corner case
        err = ERR_ZERO_ID;
    if (!err && (data->fwMsg.id!=fwMsg.id))
        err = ERR_INVALID_ID;
    if (!err) {
        // clearing "isFwApplied" on the shared object
        // as soon as possible and only if "id" check is ok
        //
        // TODO: need to use mutex
        if (fwMsg.fwDelayedApplyErrCode==ERR_DELAYED_APPLY_IN_PROGRESS) {
            err = ERR_DELAYED_APPLY_IN_PROGRESS;
        }
        else {
            fwMsg.isFwApplied = false;
            fwMsg.fwDelayedApplyErrCode = 0;
        }
    }
    
    
    if (!err && !BAS_Object_GetInt32(req_msg, MSG_FIELD_NAME_FILESIZE, &data->fwMsg.fs))
        err = ERR_NO_FIELD_FS;
    // checking file size
    if (!err)
    {
        struct stat st;
        if ( 0 > stat(TARGET_FILENAME, &st) ) // stat returns -1 on error
        {
            BAS_LOG_ERROR((LOG_PREFIX "stat failed on '%s'\n", TARGET_FILENAME));
            err = ERR_FILE_STAT;
        }
        else if ( data->fwMsg.fs != (int)st.st_size )
        {
            BAS_LOG_ERROR((LOG_PREFIX "file size mismatch (exp)%u != (fin)%u\n", data->fwMsg.fs, (int)st.st_size));
            data->fwMsg.fs = (int)st.st_size; // will return error with actual fs
            err = ERR_FILE_SIZE;
        }
    }

    if (!err && !BAS_Object_GetInt32(req_msg, MSG_FIELD_NAME_CRC, &data->fwMsg.crc))
    {
        data->fwMsg.crc = 0;
        // no error, since crc check is optional at the moment
    }

    if (!err && !BAS_Object_GetBool(req_msg, MSG_FIELD_NAME_DRYRUN, &data->dryrun))
    {
        data->dryrun = false;
        // no error, since this field is optional
    }
    
    if (!err)
    {
        // by this point everything should be already prepared
        // so we can schedule fw update (e.g. delayed_fw_apply)
        fwMsg.fwDelayedApplyErrCode=ERR_DELAYED_APPLY_IN_PROGRESS;
        xdsl_delayed_func_t o = {
            .cb = delayed_fw_apply
            ,.cbFreeData = release_delayed_fw_apply
            ,.delaySec = DELAYED_FW_APPLY_SEC
            ,.data = data
        };
        xdsl_register_delayed_func(DELAYED_SERV_FW_APPLY, &o);
    }


    // constructing reply and some cleanup
    BAS_Object_AddInt32(resp_msg, MSG_FIELD_NAME_REPLY_CODE, err);
    BAS_Object_AddInt32(resp_msg, MSG_FIELD_NAME_TRANS_ID, msgId);
    BAS_Object_AddString(resp_msg, MSG_FIELD_NAME_TYPE, "fw_apply");

    if (!err) {
        BAS_Object_AddInt32(resp_msg, MSG_FIELD_NAME_DELAYSEC, DELAYED_FW_APPLY_SEC);    
    }
    
    if (err)
    {
        if (data) {
            if (err == ERR_FILE_SIZE)
                BAS_Object_AddUint32(resp_msg, MSG_FIELD_NAME_FILESIZE, data->fwMsg.fs);
        }
    }
}

static
void service_fw_apply_post(BAS_ObjectHandle req_msg, BAS_ObjectHandle resp_msg)
{
    int err =0;

    int msgId=0;

    bool keep = false;

    BAS_LOG_MSG((LOG_PREFIX "%s called\n", __FUNCTION__));

    
    //
    // TODO: fwMsg access should have a mutex lock
    //

    if (!err && !BAS_Object_GetInt32(req_msg, MSG_FIELD_NAME_TRANS_ID, &msgId))
        err = ERR_NO_FIELD_ID;
    if (!err && !msgId) // id should not be zero anytime
        err = ERR_ZERO_ID;
    if (!err && (msgId!=fwMsg.id))
        err = ERR_INVALID_ID;
    if (!err && !BAS_Object_GetBool(req_msg, MSG_FIELD_NAME_KEEP, &keep)) {
        // this is an optional field, so just clear it if not provided
        keep = false;
    }

    if (!err) {

        // At this point, assuming the following
        // GOOD (APPLIED): fwMsg.isFwApplied==true AND fwMsg.fwDelayedApplyErrCode==0
        // GOOD (NOT-APPLIED in progress): fwMsg.isFwApplied==false AND fwMsg.fwDelayedApplyErrCode==ERR_DELAYED_APPLY_IN_PROGRESS
        // GOOD (NOT-APPLIED and has some error set): fwMsg.isFwApplied==false AND fwMsg.fwDelayedApplyErrCode!=0 AND fwMsg.fwDelayedApplyErrCode!=ERR_DELAYED_APPLY_IN_PROGRESS
        // BAD : fwMsg.isFwApplied==true AND fwMsg.fwDelayedApplyErrCode != 0
        // BAD : fwMsg.isFwApplied==false AND fwMsg.fwDelayedApplyErrCode == 0
        
        int fwApplied = fwMsg.isFwApplied;
        int fwApplyCode = fwMsg.fwDelayedApplyErrCode;
        if (fwApplied) {
            if (fwApplyCode)
                err = ERR_FW_APPLY_INVALID_STATE_1;
            else
                err = ERR_FW_APPLY_DONE;
        }
        else {
            if (!fwApplyCode)
                err = ERR_FW_APPLY_INVALID_STATE_2;
            else
                err = fwApplyCode;
        }
    }

    if ((err == ERR_FW_APPLY_DONE) && !keep) {
        BAS_LOG_MSG((LOG_PREFIX "clearing fwMsg\n"));
        clear_fw_msg(&fwMsg, false);
    }

    BAS_Object_AddInt32(resp_msg, MSG_FIELD_NAME_REPLY_CODE, err);
    BAS_Object_AddInt32(resp_msg, MSG_FIELD_NAME_TRANS_ID, msgId);
    BAS_Object_AddString(resp_msg, MSG_FIELD_NAME_TYPE, "fw_apply_post");
}

static
void service_gen_event_ml_trigger(BAS_ObjectHandle req_msg, BAS_ObjectHandle resp_msg)
{
    BAS_LOG_MSG((LOG_PREFIX "%s called\n", __FUNCTION__));
    xdsl_set_event_ml_trigger(true);
    BAS_Object_AddInt32(resp_msg, MSG_FIELD_NAME_REPLY_CODE, 0);
}

static
void xdsl_service_handler_phy(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    BAS_LOG_MSG((LOG_PREFIX "%s called\n", __FUNCTION__));
    
    BAS_ObjectHandle req_msg = BAS_Message_GetData(req);
    char* req_msg_type = NULL;
    
    // MetadataHandle is the actual data that goes up to portal
    BAS_ObjectHandle resp_msg = BAS_Object_Create();
    //BAS_Object_AddString(resp_msg, "Greeting", "Hello from xdsl service!");

    req_msg_type = BAS_Object_GetString(req_msg, MSG_FIELD_NAME_TYPE);
    if (req_msg_type)
    {
        BAS_LOG_MSG((LOG_PREFIX "%s %s\n", MSG_FIELD_NAME_TYPE, req_msg_type));

        if (!strcmp(req_msg_type, "fw_send"))
        {
            service_fw_send(req_msg, resp_msg);
        }
        else if (!strcmp(req_msg_type, "fw_apply"))
        {
            service_fw_apply(req_msg, resp_msg);
        }
        else if (!strcmp(req_msg_type, "fw_apply_post"))
        {
            service_fw_apply_post(req_msg, resp_msg);
        }
        else if (!strcmp(req_msg_type, "gen_event_ml_trigger"))
        {
            service_gen_event_ml_trigger(req_msg, resp_msg);
        }
        else
        {
            BAS_LOG_ERROR((LOG_PREFIX "%s %s not supported\n", MSG_FIELD_NAME_TYPE, req_msg_type));
            BAS_Object_AddString(resp_msg, "error", "invalid parameter");
        }
    }
    else
    {
        BAS_LOG_ERROR((LOG_PREFIX "Field %s is missing\n", MSG_FIELD_NAME_TYPE));
        BAS_Object_AddString(resp_msg, "error", "missing field");
    }
    
    // passes ownership to caller so no need to close
    BAS_Message_SetData(resp, resp_msg);
}


BAS_ServiceHandle xdsl_create_service()
{
    fwMsg.fd = -1;
    
    BAS_ServiceHandle hService = BAS_Service_Create("xdsl");
    BAS_Service_AddMethod(hService, "phy", xdsl_service_handler_phy, NULL);
    return hService;
}
