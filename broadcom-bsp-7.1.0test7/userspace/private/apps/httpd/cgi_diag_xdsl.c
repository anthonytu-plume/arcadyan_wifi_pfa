/***********************************************************************
 *
 *  Copyright (c) 2014 Broadcom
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

#ifdef SUPPORT_DSL

// driver's headers should be at the top
// so we can undef bool
#include "adslctlapi.h"
#ifdef bool
#undef bool
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include "cgi_cmd.h"
#include "cgi_main.h"

#include <stdbool.h>

//////////////////////////////////////
//    BEGIN  SOME  BAS STRUCTS
//    (i.e. for the JSON datamodel)
//
#define OPTIONAL(type, name) struct {bool valid; type data;} name

typedef struct range_t {
    uint32_t start;
    uint32_t stop;
    OPTIONAL(uint32_t, increment);
} range_t;

typedef struct vectorBinMetadata_t {
    double offset;
    double scale;
    uint32_t size;
    bool isComplex;
} vectorBinMetadata_t;

typedef struct tonedata_t {
	range_t range;
	vectorBinMetadata_t metadata;
	void *dataB64;
} tonedata_t;

typedef tonedata_t echoIR_t;
typedef tonedata_t echoCmIR_t;
typedef struct lpSeltResults_t {
    bool impairment;
    bool openShort;
    bool shuntFault;
    double distFt;
    OPTIONAL(uint32_t, tclDB);
    OPTIONAL(echoIR_t, echoIR);
    OPTIONAL(echoCmIR_t, echoCmIR);
} lpSeltResults_t;
//
//    END  SOME  BAS STRUCTS
//////////////////////////////////////


// This structure is for driver access API
typedef struct lpSeltRes_t {
	unsigned short len;

	unsigned char  impairmentFlag;
	unsigned char  openShort;
	unsigned char  shuntFault;
	unsigned char  TCLdB;
	unsigned short distanceFeet;
	unsigned short reserved;
	unsigned short reserved1;
} lpSeltRes_t;

enum {
    TONEDATABUF_IDX_ECHO_IR=0
    ,TONEDATABUF_IDX_ECHO_CM_IR // warning: assert( 1==(TONEDATABUF_IDX_ECHO_CM_IR - TONEDATABUF_IDX_ECHO_IR) )
	,TONEDATABUF_IDX_MAX
};

typedef struct tonedatabuf_t {
	unsigned int oid; // xdsldrv oid for tone data
	unsigned int dataByteSizeMax;
	unsigned int dataByteSize;
	unsigned int sampleTypeSize;
	char *dataBytes;
} tonedatabuf_t;

#define SELT_BUFF_BYTESIZE (128*sizeof(short))
static const tonedatabuf_t ToneDataBuffers[TONEDATABUF_IDX_MAX]
={
    {kOidAdslPrivLpSeltEchoIR, SELT_BUFF_BYTESIZE, 0, 2, NULL}
    ,{kOidAdslPrivLpSeltEchoCmIR, SELT_BUFF_BYTESIZE, 0, 2, NULL}
};

// SELT request descriptor
// this is a placeholder for data/pointers
// associated with the current request
// expected to be cleaned/destroyed properly on request completion
typedef struct selt_req_descr_t {
    unsigned int lineIdx;
    lpSeltResults_t seltModel;
    tonedatabuf_t toneDataBuf[2]; // note: selt uses two (for echoir and echocmir)
                                  // warning: assert( 1==(TONEDATABUF_IDX_ECHO_CM_IR - TONEDATABUF_IDX_ECHO_IR) )
    char* bptr; // common pointer for single alloc and free
} selt_req_descr_t;

static
int initSeltDescr(selt_req_descr_t* d) {
    int bs =0;

    char* p;
    
    if (!d)
        return -1;

    // zeroing out everything
    memset(d, 0, sizeof(selt_req_descr_t));

    // init toneDataBuf one by one
    memcpy(&d->toneDataBuf[TONEDATABUF_IDX_ECHO_IR], &ToneDataBuffers[TONEDATABUF_IDX_ECHO_IR], sizeof(tonedatabuf_t));
    memcpy(&d->toneDataBuf[TONEDATABUF_IDX_ECHO_CM_IR], &ToneDataBuffers[TONEDATABUF_IDX_ECHO_CM_IR], sizeof(tonedatabuf_t));

    bs = ToneDataBuffers[TONEDATABUF_IDX_ECHO_IR].dataByteSizeMax
        +ToneDataBuffers[TONEDATABUF_IDX_ECHO_CM_IR].dataByteSizeMax;

    if (!(d->bptr=(char*)malloc(bs)))
        return -2;

    p = d->bptr;
    d->toneDataBuf[TONEDATABUF_IDX_ECHO_IR].dataBytes = p;
    p += d->toneDataBuf[TONEDATABUF_IDX_ECHO_IR].dataByteSizeMax;
    d->toneDataBuf[TONEDATABUF_IDX_ECHO_CM_IR].dataBytes = p;

    return 0;
}

// clearSeltDescr just frees up memory allocated for buffers by initSeltDescr
static
void clearSeltDescr(selt_req_descr_t* d) {
    if (d && d->bptr)
        free(d->bptr);
}

static
int xdsldrv_GetSeltValues(selt_req_descr_t* d)
{
    char  oidStr[] = { kOidAdslPrivate, kOidAdslPrivLpSeltResults };
    long dataLen = 0;    
    lpSeltRes_t lpSeltRes;
    
    if (NULL==d) {
        return -1;
    }

    dataLen = sizeof(lpSeltRes_t);
    if (BCMRET_SUCCESS != xdslCtl_GetObjectValue(d->lineIdx, oidStr, 2, (char *)(&lpSeltRes), &dataLen)) {
        fprintf( stderr, "%s: devCtl_adslGetObjectValue error -  lpSeltRes\n", __FUNCTION__ );
        return -2;
    }
    if (0 == lpSeltRes.len) {
        fprintf( stderr, "%s: devCtl_adslGetObjectValue error -  lpSeltRes no data\n", __FUNCTION__ );
        return -3;
    }

    {
        lpSeltResults_t* m = &d->seltModel;
        m->impairment = lpSeltRes.impairmentFlag;
        m->openShort  = lpSeltRes.openShort;
        m->shuntFault = lpSeltRes.shuntFault;
#if !defined(CONFIG_BCM963146)
        lpSeltRes.distanceFeet = (lpSeltRes.distanceFeet >> 8) + ((lpSeltRes.distanceFeet & 0xFF) << 8);
#endif
        m->distFt     = lpSeltRes.distanceFeet;

        if ( (lpSeltRes.len >= (sizeof(lpSeltRes) - sizeof(lpSeltRes.len))) && (255 != lpSeltRes.TCLdB) ) {
            m->tclDB.data  = lpSeltRes.TCLdB;
            m->tclDB.valid = true;
        }
        else
            m->tclDB.valid = false;
    }
    
    return 0;
}

static
BcmRet xdsldrv_GetSeltToneData (selt_req_descr_t* d, unsigned int toneBufIdx)
{
	BcmRet ret;
	char oidStr[] = {kOidAdslPrivate, 0};

    unsigned int lineIdx = 0;
    tonedata_t* pToneData = NULL;
    
	tonedatabuf_t* tb = NULL;

    if (NULL==d) {
        return BCMRET_INTERNAL_ERROR;
    }
    
    if ((toneBufIdx!=TONEDATABUF_IDX_ECHO_IR)
        && (toneBufIdx!=TONEDATABUF_IDX_ECHO_CM_IR)) {
        return BCMRET_INTERNAL_ERROR;
    }

    lineIdx = d->lineIdx;

    if (toneBufIdx==TONEDATABUF_IDX_ECHO_IR) {
        pToneData = &d->seltModel.echoIR.data;
    }
    else if (toneBufIdx==TONEDATABUF_IDX_ECHO_CM_IR) {
        pToneData = &d->seltModel.echoCmIR.data;
    }

    tb = &d->toneDataBuf[toneBufIdx-TONEDATABUF_IDX_ECHO_IR];
    
	if ( (NULL==tb) || (NULL==tb->dataBytes)) {
		return BCMRET_INTERNAL_ERROR;
	}

	oidStr[1] = tb->oid;

	pToneData->range.start =0;
	pToneData->range.stop =0;

    pToneData->range.increment.valid = true;
    pToneData->range.increment.data = 1;
	
	pToneData->dataB64 = tb->dataBytes;

	tb->dataByteSize = tb->dataByteSizeMax; // reminder: specifying buf size we pass to xdslCtl_GetObjectValue
	
	ret = xdslCtl_GetObjectValue(lineIdx, oidStr, sizeof(oidStr), &tb->dataBytes[0], (long*)&tb->dataByteSize);
	if ((ret != BCMRET_SUCCESS)) {
		fprintf(stderr, "%s: devCtl_adslGetObjectValue error\n", __FUNCTION__);
		tb->dataByteSize = 0;
	}
    
	pToneData->metadata.isComplex = false;

    {
        unsigned int datalen = tb->dataByteSize / tb->sampleTypeSize;
		pToneData->range.start =0;
		if (pToneData->metadata.isComplex)
			datalen >>= 1;
		pToneData->range.stop = (datalen>0)?(datalen-1):0;
    }
    
    pToneData->metadata.scale = 1;	
	pToneData->metadata.size = __builtin_ctz(tb->sampleTypeSize)+1;
    
	return ret;
}

static
void genSeltJsonDataToneRange(FILE *fs, range_t* r)
{
    fputs("\"range\":{", fs);

    fprintf(fs,
            "\"start\":%d"
            ",\"stop\":%d"
            , r->start
            , r->stop);

    if (r->increment.valid)
        fprintf(fs, ",\"increment\":%d", r->increment.data);
    
    fputs("}", fs);
}

static
void genSeltJsonDataToneMetadata(FILE *fs, vectorBinMetadata_t* m)
{
    fputs("\"metadata\":{", fs);

    fprintf(fs,
            "\"offset\":%f"
            ",\"scale\":%f"
            ",\"size\":%d"
            ,m->offset
            ,m->scale
            ,m->size);

    fputs(",\"isComplex\":", fs);
    fputs(m->isComplex?"true":"false", fs);
    
    fputs("}", fs);
}

static
size_t _computeB64SrcLen(int32_t start, int32_t stop, uint32_t increment,
                                int32_t size, bool isComplex) {
  size_t srcLen = 0;
  size_t nbSamples = stop - start + 1;
  if (increment > 1) {
    nbSamples = (nbSamples + increment - 1) / increment;
  }

  switch(size){
    case 0:
      srcLen = nbSamples >> 3;
      break;
    case 1:
      srcLen = nbSamples;
      break;
    default:
      srcLen = nbSamples << (size - 1);
  }

  if (isComplex) {
    srcLen = srcLen << 1;
  }

  return srcLen;
}

/*************************************************
   bbase64_encode borrowed from bas2's bbase64.c
 */

static
int
bbase64_encode(const uint8_t *src, size_t src_len, char *dest, size_t dst_len)
{
    static const char b_base64_set[65]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    
	size_t src_off;
	size_t dst_off;
	unsigned acc;

	for(src_off=dst_off=0;(src_off+3)<=src_len && (dst_off+4)<=dst_len; src_off+=3,dst_off+=4) {
		acc =  (((unsigned)src[src_off+0])<<16) | (((unsigned)src[src_off+1])<<8) | src[src_off+2];
		dest[dst_off+0] = b_base64_set[(acc>>(24-6))&0x3F];
		dest[dst_off+1] = b_base64_set[(acc>>(24-12))&0x3F];
		dest[dst_off+2] = b_base64_set[(acc>>(24-18))&0x3F];
		dest[dst_off+3] = b_base64_set[acc&0x3F];
	}
	switch(src_len - src_off) {
	default:
		return -1;
	case 0: 
		return  (int)dst_off;
	case 1:
		if ((dst_off+4)>dst_len) {
			return -1;
		}
		acc =  (((unsigned)src[src_off+0])<<16);
		dest[dst_off+0] = b_base64_set[(acc>>(24-6))&0x3F];
		dest[dst_off+1] = b_base64_set[(acc>>(24-12))&0x3F];
		dest[dst_off+2] = '=';
		dest[dst_off+3] = '=';
		dst_off+=4;
		break;
	case 2:
		if ((dst_off+4)>dst_len) {
			return -1;
		}
		acc =  (((unsigned)src[src_off+0])<<16) | (((unsigned)src[src_off+1])<<8);
		dest[dst_off+0] = b_base64_set[(acc>>(24-6))&0x3F];
		dest[dst_off+1] = b_base64_set[(acc>>(24-12))&0x3F];
		dest[dst_off+2] = b_base64_set[(acc>>(24-18))&0x3F];
		dest[dst_off+3] = '=';
		dst_off+=4;
		break;
	}
	return  (int)dst_off;
}

static
void genSeltJsonDataToneData(FILE *fs, selt_req_descr_t* d, unsigned int toneBufIdx)
{
    lpSeltResults_t* m = &d->seltModel;
    tonedata_t* value = NULL;
    const char* strPrefix = NULL;
    const char* strPostfix = NULL;
    
    if(BCMRET_SUCCESS==xdsldrv_GetSeltToneData(d, toneBufIdx)) {
        if (toneBufIdx == TONEDATABUF_IDX_ECHO_IR) {
            value = &m->echoIR.data;
            strPrefix = ",\"echoIR\":{";
            strPostfix = "}";
        }
        else if (toneBufIdx == TONEDATABUF_IDX_ECHO_CM_IR) {
            value = &m->echoCmIR.data;
            strPrefix = ",\"echoCmIR\":{";
            strPostfix = "}";
        }
    }

    if (value) {
        fputs(strPrefix, fs);
        genSeltJsonDataToneRange(fs, &value->range);
        fputs(",", fs);
        genSeltJsonDataToneMetadata(fs, &value->metadata);

        fputs(",\"dataB64\":", fs);

        {
            size_t srcLen = _computeB64SrcLen(value->range.start, value->range.stop,value->range.increment.valid ? value->range.increment.data:1, value->metadata.size, value->metadata.isComplex);
            size_t dstLen = (((srcLen + 2) / 3) << 2) + 1;
            char * dest = malloc(sizeof(char) * dstLen);
            int offset;
            
            if (dest) {
                offset = bbase64_encode((uint8_t *)(value->dataB64), srcLen, dest, dstLen);
                dest[offset] = '\0';

                fputs( "\"", fs);
                fputs( dest, fs ); //BAS_Object_AddString(child, "dataB64", dest);
                fputs( "\"", fs);
                
                free(dest);
            }
        }
        
        fputs(strPostfix, fs);
    }
}

static
int genSeltJsonDataForLine(FILE *fs, selt_req_descr_t*d, bool needcomma)
{ 
    if (!xdsldrv_GetSeltValues(d)) {
        fputs(needcomma?",":"", fs);
        
        fprintf(fs, "{\"number\":%d,", d->lineIdx);
        fputs("\"testParameters\":{\"dir\":{\"ds\":{", fs);
        {
            fputs("\"lpSeltResults\":{", fs);
            {
                lpSeltResults_t* m = &d->seltModel;
                fputs("\"impairment\":", fs);
                fputs(m->impairment?"true":"false", fs);
                
                fputs(",\"openShort\":", fs);
                fputs(m->openShort?"true":"false", fs);
                
                fputs(",\"shuntFault\":", fs);
                fputs(m->shuntFault?"true":"false", fs);
                
                fprintf(fs, ",\"distFt\":%f", m->distFt);
                
                if(m->tclDB.valid)
                    fprintf(fs, ",\"tclDB\":%d", m->tclDB.data);
                
                genSeltJsonDataToneData(fs, d, TONEDATABUF_IDX_ECHO_IR);
                genSeltJsonDataToneData(fs, d, TONEDATABUF_IDX_ECHO_CM_IR);
            }
            fprintf(fs, "}");
        }
        fprintf(fs, "}}}");
        fprintf(fs, "}");
        return 0;
    }
    return -1;
}

static
void genSeltJsonData(FILE *fs)
{
#ifdef SUPPORT_DSL_BONDING
#define LINE_COUNT 2
#else
#define LINE_COUNT 1
#endif
    int lineIdx;
    selt_req_descr_t d;
    
    fprintf(fs, "{\"data\":{\"lines\":[");

    bool doComma = false; // set it once after the first successfull data print
    for (lineIdx =0 ;lineIdx<LINE_COUNT;lineIdx++) {
        initSeltDescr(&d);
        d.lineIdx = lineIdx;
        
        if (!genSeltJsonDataForLine(fs, &d, doComma))
            doComma = true;
        else
            doComma = false;
        
        clearSeltDescr(&d);
    }
    
    fprintf(fs, "]}}");
}

#define USE_DUMMY_DATA
#undef USE_DUMMY_DATA
#ifdef USE_DUMMY_DATA
static const char *lpselt_dummy_res __attribute__((unused)) = R""""(
{"name":"xdsl","timestamp":1665171233.889,"data":{"lines":[{"number":0,"testParameters":{"dir":{"ds":{"lpSeltResults":{"impairment":true,"openShort":false,"shuntFault":true,"distFt":31,"tclDB":45,"echoIR":{"range":{"start":0,"stop":127,"increment":1},"metadata":{"offset":0,"scale":1,"size":2,"isComplex":false},"dataB64":"7/8PAPr/CQD3/woA9f8KAO3/FwDZ/yYAp/9lAFb/igArCbf7i//6BaYDmAPzAYgBfQApAIf/Rv/c/rv+ev5l/j3+Ov4s/i7+Lv47/kb+VP5l/nj+jf6h/rb+z/7n/vv+E/8s/0D/V/9t/4H/kf+m/7f/yf/Z/+f/9P8CAA4AGgApADAAOgBFAEwAVABZAGAAZgBrAG0AcgB1AHgAeQB9AH8AgACCAIMAggCEAIMAhACCAIAAgAB/AH0AewB5AHgAdgB1AHMAcgBwAG8AbABoAGgAYwBgAF8AWwBYAFUAUgBQAFAATQBKAEgARwBEAEEAPwA9ADoANwA0ADQAMAAuAA=="},"echoCmIR":{"range":{"start":0,"stop":127,"increment":1},"metadata":{"offset":0,"scale":1,"size":2,"isComplex":false},"dataB64":"/f8BAAUAAwAFAAcABQADAAMAAQD+//n/AQD7/wAA+P8CAPf/7v8dAOb/DgD3//z/BAD2/wMA/v8CAAQAAQAGAAMAAwACAP3/AAD8//j/+//7//v//v8BAAUABgAGAAYABQADAAIA//////v/+f/9//z//f8CAAYACQAKAAgABQADAP///v/+//r/9//1//X/9P/8/wEAAgAEAAMABQAEAAUABgAFAAIA///8//z/+v/7/////v////v/9v/3//r//f/8//3//f/+/wAABAAFAAgACQAGAAIAAAD9//z//P/4//P/8//3//j///8BAAQACAAFAAcABQADAAEAAAD+/w=="}}}}}},{"number":1,"testParameters":{"dir":{"ds":{"lpSeltResults":{"impairment":true,"openShort":false,"shuntFault":true,"distFt":22,"echoIR":{"range":{"start":0,"stop":127,"increment":1},"metadata":{"offset":0,"scale":1,"size":2,"isComplex":false},"dataB64":"6f8VAPD/EwDk/xwA2v8qAMb/SgCX/4EAI/8nAQT+vwJrB8n7SQYuBD4DJgJPAY4A/P9//yf/zv6X/mb+R/4r/hv+Gf4W/h3+Jf45/kf+Wf5x/oj+nf64/s/+5/7//hb/Lf9H/1r/cf+F/5r/rP+//9H/4f/w/wAADAAZACQALgA5AEIASgBUAFkAXwBlAGsAcAB2AHgAfQB/AH8AggCEAIQAhgCFAIYAhQCGAIQAhQCFAIEAgACBAH4AfAB5AHgAdgByAHEAbwBrAGoAZwBmAGMAYQBeAFwAWABXAFQAUQBNAEwASABGAEMAQQA/AD4AOgA5ADYANgAyAC8ALQAsAA=="}}}}}}]}}
)"""";
#endif

void cgiXdslJsonData(char *query __attribute__((unused)), FILE *fs)
{
#if 0
    if (query!=NULL)
        printf("%s: query=%s\n", __FUNCTION__, query);
    else
        printf("%s: query is NULL\n", __FUNCTION__);
#endif

#ifdef USE_DUMMY_DATA
    fprintf(fs, "%s", lpselt_dummy_res);
#else
    genSeltJsonData(fs);
#endif

    fflush(fs);
}

void cgiGetDiagLpSelt(int argc __attribute((unused))
                      , char **argv __attribute((unused))
                      , char *varValue)
{
    char* p = varValue;

    p += sprintf(p, "<div>executing %s</div>", __FUNCTION__);
    if (2<argc) {
        p += sprintf(p , "<div>passed argv[2] = %s</div>", argv[2]);
        
        if (!strncmp( argv[2], "lpseltres", strlen("lpseltres"))) {
            int i;            
            selt_req_descr_t d;
            
            for (i=0;i<2;i++) {
                int rc;
                initSeltDescr(&d);
                d.lineIdx = i;
                if ( (rc=xdsldrv_GetSeltValues(&d)) ) {
                    p += sprintf(p, "<div>failed to get lpselt for line %d: rc=%d)</div>\n", i, rc);
                }
                else {
                    lpSeltResults_t* m = &d.seltModel;
                    p += sprintf(p, "<div>line %d: impairmentFlag = %d</div>\n", i, m->impairment);
                    p += sprintf(p, "<div>line %d: TCLdB = %d</div>\n", i, m->tclDB.data);
                }
                clearSeltDescr(&d);
            }
            
        }
    }
}

#endif  /*  SUPPORT_DSL */
