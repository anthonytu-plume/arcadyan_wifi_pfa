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

#include "bas_defines.h"
#include "bas_json.h"
#include "xdsl_data.h"
#include "xdsl_bobj.h"
#include "bmon_uri.h"
#include "basic_path.h"
#include "basd_xdsl_json_datafill_meta.h"
#include "basd_xdsl_json_datafill_identification.h"
#include "basd_xdsl_json_datafill_lines.h"
#include "basd_xdsl_json_datafill_bondinggroup.h"

#include <sys/stat.h>

#ifdef SUPPORT_DSL_BONDING
#define MAX_DSL_LINE    2
#else
#define MAX_DSL_LINE    1
#endif

#if 0


const char* helpStr() {
	static char str[] = "xdsl data model query. \n\
xdsl/identification \n\
xdsl/lines \n\
xdsl/lines/lineFramingParam \n\
xdsl/lines/inventory \n\
xdsl/lines/lineCounters \n\
xdsl/lines/atmIndicators \n\
xdsl/lines/atmCounters \n\
xdsl/lines/failIndicators \n\
xdsl/lines/testParameters . \n\
To specify lineNumber, append query ?lineNumberStart=n&lineNumberStop=n \n\
";
	return str;
}


#endif

static void detelePathObj(void* p) {
    BPFree((basic_path_t*)p);
}

static basic_path_t* getPathObj(datafill_meta_t* m)
{
    basic_path_t *retval = NULL;
    scratchpad_t* s;
    if ( (NULL==m) || (NULL==m->pcommon->scratchpads) )
        return retval;
    s = m->pcommon->scratchpads;
    s = s+SPIDX_PATHOBJ;
    if (NULL==s->data) {
        s->data = BPCreate(1024); // for now just same size always
        s->delete = detelePathObj;
    }
    retval = (basic_path_t*)s->data;
    return retval;
}

int xdsl_createQueryDescriptor(void** pQueryDescr)
{
    int rc = 0;
    if (pQueryDescr) {
        *pQueryDescr = NULL;
        do {
            datafill_meta_t* top_meta = DFMCreate( TOPMETA_DFIDX_MAX );
            if (NULL==top_meta) {
                PRINT_BAS_ERROR("Failed to create top meta", -1);
                rc = -1;
                break;
            }
            top_meta->pcommon = &top_meta->common; // DFMCreate does not set this field on purpose, so have to do it here
            
            *pQueryDescr = top_meta;
            
            if(NULL==(top_meta->common.scratchpads = (scratchpad_t*)calloc(SPIDX_MAX, sizeof(scratchpad_t)))) {
                PRINT_BAS_ERROR("Failed to create scratchpad", -1);
                rc = -1;
                break;
            }

            // setting uri field here for convenience
            if ( NULL==(top_meta->common.uri=getPathObj(top_meta)) ) {
                PRINT_BAS_ERROR("Failed to create basic path object", -1);
                rc = -1;
                break;
            }
        } while(0);
    }
    return rc;
}

void xdsl_setQueryDescriptorBASRoot(void* queryDescr, void* pBASRoot) {
    datafill_meta_t* top_meta;
    scratchpad_t* s;
    
    if (!queryDescr || !pBASRoot) {
        PRINT_BAS_ERROR("Failed to save root handle to query descr", -1);
        return;
    }

    top_meta = (datafill_meta_t*) queryDescr;
    s = top_meta->common.scratchpads;

    if (!s) {
        PRINT_BAS_ERROR("missing scratchpad objects", -1);
        return;
    }

    s = s+SPIDX_BASROOTOBJ;

    s->data = pBASRoot;
    s->no_cleanup = true;
}

void xdsl_deleteQueryDescriptor(void* queryDescr)
{
    if (queryDescr) {
        datafill_meta_t* top_meta = (datafill_meta_t*) queryDescr;
        scratchpad_t* s = top_meta->common.scratchpads;
        if (s) {
            int i;
            for (i=0;i<SPIDX_MAX;i++) {
                scratchpad_t * curr = &s[i];
                if ((!curr->no_cleanup) && curr->data) {
                    if (curr->delete)
                        curr->delete(curr->data);
                    else
                        free(curr->data);
                }
            }
            //memset(s, 0, SPIDX_MAX*sizeof(scratchpad_t));
            free(top_meta->common.scratchpads);
            top_meta->common.scratchpads = NULL;
        }

        // top_meta->common.filter - not managed by this obj
        // top_meta->common.acl - not managed by this obj
        // top_meta->common.uri - points to the memory in the scratchpad, so it gets cleared with scratchpad

        // top_meta->parent - should be NULL
        // top_meta->jname - not managed by this obj
        // top_meta->cobj - not managed by this obj
        // top_meta->field_names - not managed by this obj
        // top_meta->dfstate - part of this obj, free'd with top_meta

        free(top_meta);
    }
}

identification_t *xdsl_getIdentification(void* queryDescr)
{
	datafill_meta_t* top_meta;
	identification_t *pidentification = NULL;

	int rc __attribute__((unused))= 0;
	CHECK_PTR_ERROR_GOTO("query descriptor handle is NULL",
							 queryDescr, rc, -1, xdsl_getIdentification_out);

	top_meta = (datafill_meta_t*) queryDescr;
	// initializing some relevant fields in top_meta
	top_meta->common.filter = NO_FILTER;
	top_meta->common.acl = NO_ACL;
	top_meta->jname = "";
	top_meta->field_names = top_jnames;

	BPClear(top_meta->common.uri); // resetting uri

	pidentification = (identification_t*)calloc(1, sizeof(identification_t));
	CHECK_PTR_ERROR_GOTO("Unable to create C object for identification",
							 pidentification, rc, -1, xdsl_getIdentification_out);
	pidentification->fwVersion.drv.valid = true; // Note: fwVersion::drv is marked OPTIONAL, so we have to enable it for datafill and JSON to process it

	if(datafill_identification(pidentification, top_meta, TOPMETA_DFIDX_identification)) {
		xdsl_freeIdentification(pidentification);
		pidentification = NULL;
	}


xdsl_getIdentification_out:

	return pidentification;
}

void xdsl_freeIdentification(identification_t *identification)
{
	if (identification)
		free(identification);
}

lines_t *xdsl_getLines(int lineNumber, const char* filter, void* queryDescr)
{
	datafill_meta_t* top_meta;
	lines_t *plines = NULL;

	int rc __attribute__((unused)) = 0;

	CHECK_PTR_ERROR_GOTO("query descriptor handle is NULL",
                         queryDescr, rc, -1, xdsl_getLines_out);

	adslMibInfo* pAdslMib = DFMGetAdslMib(queryDescr);
	CHECK_PTR_ERROR_GOTO("Unable to get adslMib from scratchpad",
						 pAdslMib, rc, -1, xdsl_getLines_out);

	top_meta = (datafill_meta_t*) queryDescr;
	// initializing some relevant field in top_meta
	top_meta->common.filter = filter;
	top_meta->common.acl = NO_ACL;
	top_meta->jname = "";
	top_meta->field_names = top_jnames;

	BPClear(top_meta->common.uri); // resetting uri

	// refreshing adslMib object at the top, since it is used almost all the time anyway
	// each line has to read this object separatly
	{
		long len = sizeof(adslMibInfo);
		BcmRet ret = xdslCtl_GetObjectValue(lineNumber, NULL, 0, (char *)pAdslMib, &len)
            ? -1:0; // CHECK_ERROR_GOTO checks for negative value!!!        
		CHECK_ERROR_GOTO("Unable to fetch adslMibInfo"
						 , ret
						 , xdsl_getLines_out);
	}
	
	plines = (lines_t*)calloc(1, sizeof(lines_t));
	CHECK_PTR_ERROR_GOTO("Unable to create C object for lines",
							 plines, rc, -1, xdsl_getLines_out);

	// enabling some optional fields
	plines->number.valid = true;
	plines->lineState.valid = true;
	plines->framing.valid = true;
	plines->inventory.valid = true;
	plines->lineCounters.valid = true;
	plines->atmIndicators.valid = true;
	plines->atmCounters.valid = true;
	plines->failIndicators.valid = true;
	plines->intervalCounters.valid = true;
	plines->testParameters.valid = true;
	plines->afe.valid = true;
	plines->diagnostics.valid = true;
	if(datafill_lines(plines, top_meta, TOPMETA_DFIDX_lines, lineNumber) ) {
		xdsl_freeLines(plines);
		plines = NULL;
	}

xdsl_getLines_out:

	return plines;
}

void xdsl_freeLines(lines_t *lines)
{    
	if(lines) {

        // diagnostics data allocs some memory, have to free it
        if (lines->diagnostics.valid) {
            diagnostics_t* d = &lines->diagnostics.data;
            if (d->rfiBands.valid && d->rfiBands.data.bands) {
                free(d->rfiBands.data.bands);
                d->rfiBands.data.bands = 0;
            }
            if (d->rfiPeaks.valid && d->rfiPeaks.data.peaks) {
                free(d->rfiPeaks.data.peaks);
                d->rfiPeaks.data.peaks = 0;
            }
        }
        
		free(lines);
	}
}

bondingGroup_t *xdsl_getBondingGroup(int id, void* queryDescr)
{
    datafill_meta_t* top_meta;
    bondingGroup_t *pbgroup = NULL;
    
    do {
        if (NULL==queryDescr) {
            PRINT_BAS_ERROR("query descriptor handle is NULL", -1);
            break;
        }

        top_meta = (datafill_meta_t*) queryDescr;
        // initializing some relevant fields in top_meta
        top_meta->common.filter = NO_FILTER;
        top_meta->common.acl = NO_ACL;
        top_meta->jname = "";
        top_meta->field_names = top_jnames;

        BPClear(top_meta->common.uri); // resetting uri
        
        if (!(pbgroup = (bondingGroup_t*)calloc(1, sizeof(bondingGroup_t)))) {
            PRINT_BAS_ERROR("unable to create C object for bondingGroup", -1);
            break;
        }
        
        if(datafill_bondingGroup(pbgroup, top_meta, TOPMETA_DFIDX_bondingGroup, id) ) {
            xdsl_freeBondingGroup(pbgroup);
            pbgroup = NULL;
            break;
        }
    } while(0);
    
	return pbgroup;
}

void xdsl_freeBondingGroup(bondingGroup_t *bondingGroup)
{
    if (bondingGroup)
        free(bondingGroup);
}

#ifdef XDSL_PLUGIN_PHY_LOGS_SUPPORT

/**
 This function serves the list of log files found at
 the specific directory (ie "/tmp")
 On CPE we have a specific list of expected log filenames
 NOTE: not really checking if files exist or not
 because it'll be checked anyway when those files will be processed (e.g. by xdsl_getLogs)
 */
#define LOG_DIRNAME_DEFAULT "/tmp"
static const char* filenames[] = {
    "line0droplog"
    ,"line0traininglog0"
    ,"line0traininglog1"
    ,"line1droplog"
    ,"line1traininglog0"
    ,"line1traininglog1"
};
static fsdir_t logFiles = {
    LOG_DIRNAME_DEFAULT
    ,6
    , filenames
};

/**
   check if filter has comma-separated list of log filenames , e.g. "logSel=logfilename,logfilename2"
 */
#define FILTER_LOGSEL_MISSING 1234
static
fsdir_t* getDirFilenamesFromFilter(const char* dirname, const char* filter, int *rc)
{
    fsdir_t* ret = NULL;
    // this function memallocs everything for fsdir_t object returned
    static char qtagLogSel[16] = "logSel";
    char valStr[256];

    if (!filter) {
        if (rc) *rc = FILTER_LOGSEL_MISSING; // only care if filter is missing or logSel is missing
        return ret;
    }
    
    if (!(bmon_uri_find_tag(filter, qtagLogSel))) {
        if (rc) *rc = FILTER_LOGSEL_MISSING; // only care if filter is missing or logSel is missing
        return ret;
    }

    if (!(bmon_uri_find_tagvalue(filter, qtagLogSel, &valStr[0], sizeof(valStr)) )) {
        fprintf(stderr, "%s: error: failed to parse tag value for logSel values\n", __FUNCTION__);
        return ret;
    }

    enum {MAX_LOG_FILENAMES=16};    
    char* ssPtrs[MAX_LOG_FILENAMES] = {0}; // not expecting more than 16 filenames to be listed
    int ssCntr = 0; // substrings(comma-separated) counter

    ret = (fsdir_t*)calloc(1, sizeof(fsdir_t));
    ret->filenames = (const char**)calloc(MAX_LOG_FILENAMES, sizeof(const char*));
    
    char* commaPtr = valStr;
    ssPtrs[0] = valStr;
    while((NULL!=(commaPtr=strchr(commaPtr, ','))) && (ssCntr<(MAX_LOG_FILENAMES-1))) {
        *commaPtr = '\0'; // replacing ',' with 0 to terminate current substring
        ssCntr++;
        ssPtrs[ssCntr] = commaPtr+1;
    }

    int i;
    for (i=0;i<=ssCntr;i++) {
        int len = strlen(ssPtrs[i]);
        if (len) {
            // paranoia mode
            if ( (NULL!=strchr(ssPtrs[i], '/')) || (NULL!=strchr(ssPtrs[i], '\\')) )
                continue;
            char* ptr = (char*) malloc (len+1);
            memcpy(ptr, ssPtrs[i], len+1);
#if 0
            printf("%s:%d: logname=%s\n", __FUNCTION__,__LINE__,ptr);
#endif
            ret->filenames[ret->fileCount] = ptr;
            ret->fileCount++;
        }
    }

    if (dirname)
    {
        int len = strlen(dirname);
        if (len) {
            char* ptr = (char*) malloc (len+1);
            memcpy(ptr, dirname, len+1);
            ret->dirname = ptr;
        }
    }
    
    if (ret->fileCount == 0) {
        xdsl_freeDirFilenames(ret);
        ret = NULL;
    }
    
    return ret;
}

/**
   very basic check for lineSel filter, since in cpe we hav max 2 lines
 */
#define FILTER_LINESEL_MISSING 1234
static
fsdir_t* getDirFilenamesFromFilterLineSel(const char* dirname, const char* filter, int *rc)
{
    fsdir_t* ret = NULL;

    range_list_t defaultLineRange = {1, {0, 0}, NULL};
    range_list_t *lineRanges = &defaultLineRange;
    
    if (!filter) {
        if (rc) *rc = FILTER_LINESEL_MISSING; // only care if filter is missing or lineSel is missing
        return ret;
    }

    defaultLineRange.r.start = 0;
    defaultLineRange.r.stop = MAX_DSL_LINE-1;

    /* handle query */
    if((!strchr(filter, '?')) || (!(lineRanges = getRangesFromQuery(filter))) ) {
        if (rc) *rc = FILTER_LINESEL_MISSING; // only care if filter is missing or lineSel is missing
        return ret;
    }

    enum {MAX_LOG_FILENAMES=16};

    ret = (fsdir_t*)calloc(1, sizeof(fsdir_t));
    ret->filenames = (const char**)calloc(MAX_LOG_FILENAMES, sizeof(const char*));
    
    {
        int i;
        range_list_t *current_range = lineRanges;
        while (current_range && (ret->fileCount<MAX_LOG_FILENAMES)) {
            if ( current_range->r.stop > defaultLineRange.r.stop )
                current_range->r.stop = defaultLineRange.r.stop;
            if ( current_range->r.start<=current_range->r.stop ) {
                for (i = current_range->r.start; i <= current_range->r.stop; i++) {
                    int j;
                    int jFirst=-1, jLast=-1;
                    if (i==0) {
                        jFirst = 0; jLast = 2;
                    }
                    else if (i==1) {
                        jFirst = 3; jLast = 5;
                    }
                    
                    if (jFirst >= 0)
                    for (j=jFirst;j<=jLast;j++) {
                        const char* fn = filenames[j];
                        int len = strlen(fn);
                        char* ptr = (char*)malloc(len+1);
                        memcpy(ptr, fn, len+1);
                        ret->filenames[ret->fileCount] = ptr;
                        ret->fileCount++;
                    }
                }
            }
            current_range = current_range->next;
        }

        if (dirname)
        {
            int len = strlen(dirname);
            if (len) {
                char* ptr = (char*) malloc (len+1);
                memcpy(ptr, dirname, len+1);
                ret->dirname = ptr;
            }
        }
    }

    if (ret->fileCount == 0) {
        xdsl_freeDirFilenames(ret);
        ret = NULL;
        if (rc) *rc = FILTER_LINESEL_MISSING;
        return ret;
    }
    
    return ret;
}

fsdir_t* xdsl_getDirFilenames(const char* dirname, const char* filter)
{
    fsdir_t* ret = NULL;

    if (!dirname)
        dirname = LOG_DIRNAME_DEFAULT;
    
    logFiles.dirname = dirname;

    int rc;
    if ( NULL==(ret=getDirFilenamesFromFilter(dirname, filter, &rc)) ) {
        if (rc == FILTER_LOGSEL_MISSING) {
            if ( NULL==(ret=getDirFilenamesFromFilterLineSel(dirname, filter, &rc)) ) {
                if (rc == FILTER_LOGSEL_MISSING)
                    ret = &logFiles; // allow 'default' only if logSel and/or lineSel are missing
            }
        }
    }
    return ret;
}

void xdsl_freeDirFilenames(fsdir_t* fs)
{
    // if not NULL, and NOT logFiles which is the 'default' static object not expected to be free'd
    if (fs && (fs!=&logFiles)) {
        if (fs->dirname)
            free((void*)fs->dirname); // casting to void* also discards 'const' qualifier
        if (fs->filenames) {
            int i;
            for (i=0;i<fs->fileCount;i++)
                if (fs->filenames[i])
                    free((void*)fs->filenames[i]); // casting to void* also discards 'const' qualifier
            free(fs->filenames);
        }
        memset(fs, 0, sizeof(fsdir_t));
    }
}

logs_t * xdsl_getLogs(const char* logDirname, const char* logFilename, const char *filter, void* queryDescr)
{
    datafill_meta_t* top_meta;
    datafill_meta_t* logs_meta = NULL;
    logs_t *plogs = NULL;
    
    char fullfilename[256];

    bool errFound = false;
    
    do {
        if (NULL==queryDescr) {
            PRINT_BAS_ERROR("query descriptor handle is NULL", -1);
            break;
        }

        top_meta = (datafill_meta_t*) queryDescr;
        // initializing some relevant fields in top_meta
        top_meta->common.filter = filter;
        top_meta->common.acl = NO_ACL;
        top_meta->jname = "";
        top_meta->field_names = top_jnames;
        BPClear(top_meta->common.uri);
        
        fullfilename[0] = 0;
        snprintf(fullfilename, sizeof(fullfilename), "%s/%s", logDirname, logFilename);
        fullfilename[sizeof(fullfilename)-1] = 0;

        /* If we cannot stat the file no point doing anything else */
        struct stat st;
        if ( 0 > stat(fullfilename, &st) ) { // stat returns -1 on error
            // this is not an actual error, file might be missing which is a possibility
            break;
        }

        /* create logs meta */
        logs_meta = DFMCreate(LOGS_DFIDX_MAX);
        if ((errFound=(NULL==logs_meta))) {
            fprintf(stderr, "%s:%d: ERROR: Failed to create logs meta obj\n", __FUNCTION__,__LINE__);
            break;
        }

        // Passing NULL for cobj parameter, because it wasn't allocated yet
        // (this is just a special case because I want allocate both logs_t and data buffer together)
        if ( (errFound=!DFMInitChild(logs_meta, NULL, logs_dfnames, top_meta, TOPMETA_DFIDX_logs, true)) ) {
            fprintf(stderr, "%s:%d: ERROR: Failed to init meta child\n", __FUNCTION__,__LINE__);
            break;
        }

        // Checking filter whether logs is requested
        if (!DFMCheckFilter(logs_meta, logs_meta->pcommon->uri->path, true)) {
            // this is not an actual error, filter or acl might not actually allow the access, so no need to process further
            break;
        }

        BPAdd(logs_meta->pcommon->uri, logs_meta->field_names[LOGS_DFIDX_dataB64]); // temporarily changing uri to check if file content is requested
        // checking if file content is requested BEFORE we allocate memory for current logs_t+content_buffer
        bool isContentRequested = DFMCheckFilter(logs_meta, logs_meta->pcommon->uri->path, true);
        BPTruncate(logs_meta->pcommon->uri, logs_meta->uri_length);// restore uri
        int32_t contentSize = isContentRequested ? st.st_size : 0;
        logs_meta->cobj
            = plogs = (logs_t*)malloc(sizeof(logs_t) + contentSize);
        if ((errFound=(NULL==plogs))) {
            fprintf(stderr, "%s:%d: ERROR: Failed to create C object for logs\n", __FUNCTION__,__LINE__);
            break;
        }

        plogs->dataB64.valid = isContentRequested;
        FILE * fp = fopen(fullfilename, "r");
        if ((errFound=(NULL==fp))) {
            fprintf(stderr, "%s:%d: ERROR: Failed to open log file for reading\n", __FUNCTION__,__LINE__);
            break;
        }

        char *contentPtr
            = plogs->dataB64.data = (char*)(plogs+1);
        contentPtr[0] = 0;
        if (!plogs->dataB64.valid) {
            // if we are not expected to return file content we still want to report its size
            plogs->size = st.st_size;
        }
        else {
            // reminder: since we are returning file content thru json
            // need to report the size we manage to read
            plogs->size = 0;    
            while( (!feof(fp)) && ( plogs->size < st.st_size ) ) {
                *contentPtr++ = fgetc(fp);
                plogs->size++;
            }
        }
        
        fclose(fp);
        
        // REMINDER : cast-ing out 'const', so have to be careful not to modify the content
        plogs->name = (char*)logFilename;
        plogs->time = (double)(st.st_mtim.tv_sec) + st.st_mtim.tv_nsec*1e-9;

    } while(0);
    
    if (errFound) {
        if (plogs) {
            free(plogs);
            plogs = NULL;
        }
    }

    DFMFreeChild(logs_meta);

    return plogs;
}

void xdsl_freeLogs(logs_t* logs)
{
    if (logs)
        free(logs);
}
#endif // end of #ifdef XDSL_PLUGIN_PHY_LOGS_SUPPORT

#ifdef XDSL_PLUGIN_MISC_CONFIG_SUPPORT

extern char* xdsl_get_config_urlmlservice();
extern char* xdsl_get_config_urlrestmlservice();
extern int xdsl_get_config_dbqueuesize();

misc_t * xdsl_getMisc(const char *filter, void* queryDescr)
{
    datafill_meta_t* top_meta;
    datafill_meta_t* misc_meta = NULL;
    misc_t *pmisc = NULL;

    bool errFound = false;
    
    do {
        if (NULL==queryDescr) {
            PRINT_BAS_ERROR("query descriptor handle is NULL", -1);
            errFound = true;
            break;
        }

        top_meta = (datafill_meta_t*) queryDescr;
        // initializing some relevant fields in top_meta
        top_meta->common.filter = filter;
        top_meta->common.acl = NO_ACL;
        top_meta->jname = "";
        top_meta->field_names = top_jnames;
        BPClear(top_meta->common.uri);

        /* create misc meta */
        misc_meta = DFMCreate(MISC_DFIDX_MAX);
        if ((errFound=(NULL==misc_meta))) {
            fprintf(stderr, "%s:%d: ERROR: Failed to create misc meta obj\n", __FUNCTION__,__LINE__);
            errFound = true;
            break;
        }

        if (!(pmisc = (misc_t*)calloc(1, sizeof(misc_t)))) {
            fprintf(stderr, "%s:%d: ERROR: Unable to create C object for misc", __FUNCTION__,__LINE__);
            errFound = true;
            break;
        }

        if(!DFMInitChild(misc_meta, pmisc, misc_dfnames, top_meta, TOPMETA_DFIDX_misc, true)) {
            errFound = true;
            break;
        }

        // Checking filter whether misc is requested
        if (!DFMCheckFilter(misc_meta, misc_meta->pcommon->uri->path, true)) {
            // this is not an actual error, filter or acl might not actually allow the access, so no need to process further
            errFound = true;
            break;
        }

        // Note: since misc has only a couple of fields related to ML service, not enforcing filter for it at the moment
        pmisc->urlMLService.valid = true;
        pmisc->urlMLService.data = xdsl_get_config_urlmlservice();
        pmisc->urlRestMLService.valid = true;
        pmisc->urlRestMLService.data = xdsl_get_config_urlrestmlservice();
        pmisc->dbQueueSizeMLService.valid = true;
        pmisc->dbQueueSizeMLService.data = xdsl_get_config_dbqueuesize();
    } while(0);

    if (errFound) {
        if (pmisc) {
            free(pmisc);
            pmisc = NULL;
        }
    }
    
    DFMFreeChild(misc_meta);

    return pmisc;
}

void xdsl_freeMisc(misc_t* misc)
{
    if (misc)
        free(misc);
}
#endif // end of #ifdef XDSL_PLUGIN_MISC_CONFIG_SUPPORT

