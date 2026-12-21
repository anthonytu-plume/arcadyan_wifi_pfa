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

#include <assert.h>
#include <stdbool.h>
#include "bmon_uri.h"
#include "bas_defines.h"
#include "xdsl.h"
#include "bas_priv.h"
#include "xdsl_bobj.h"
#include "xdsl_data.h"

#undef bool

void xdsl_telemetry_handler(BAS_MessageHandle req, BAS_MessageHandle resp) {
  BAS_ObjectHandle data = BAS_Message_GetData(req);  
  const char *filter;
  const cJSON *item = NULL;
  int appendToken = 0;
  BAS_ObjectHandle root = BAS_TelemetryObject_Create(req);
  cJSON* input = BAS_Object_GetInternal(data);

  int rc __attribute__((unused)) = 0;
  identification_t *identification;
  int numberOfBondingGroups;

  range_list_t defaultLineRange = {1, {0, 0}, NULL};
  range_list_t *lineRanges = &defaultLineRange;

  void* queryDescr = NULL;

    // convert custom parameters to one uri for legacy parameter support
    // include and exclude are already addded to filter by bas-d agent
    char action[MAX_JSON];
    char temp[MAX_JSON];

    action[0]
        = temp[0] = 0;
    
    if (strlen(req->filter) == 0) {
    } else {
        if (strchr(req->filter, '?')) {
            appendToken = 1;
        }
        strncpy(action, req->filter, MAX_JSON - 1);
        action[MAX_JSON - 1] = 0;
    }

    // convert input parameters to one uri for legacy parameter support
    cJSON_ArrayForEach(item, input) {
        if ((strcmp(item->string, "include") == 0) || (strcmp(item->string, "exclude") == 0)) {
            continue;
        }
        if (strcmp(item->string, "name") == 0)
            continue;

        if (cJSON_IsString(item) && (item->valuestring != NULL)) {
            if (!appendToken) {
                snprintf(action + strlen(action), MAX_JSON - strlen(action), "%s", "?");
                appendToken = 1;
            } else {
                snprintf(action + strlen(action), MAX_JSON - strlen(action), "%s", "&");
            }
            snprintf(temp, MAX_JSON, "%s=%s", item->string, item->valuestring);
            snprintf(action + strlen(action), MAX_JSON - strlen(action), "%s", temp);
        } else {
            if (!appendToken) {
                snprintf(action + strlen(action), MAX_JSON - strlen(action), "%s", "?");
                appendToken = 1;
            } else {
                snprintf(action + strlen(action), MAX_JSON - strlen(action), "%s", "&");
            }
            snprintf(temp, MAX_JSON, "%s=%d", item->string, item->valueint);
            snprintf(action + strlen(action), MAX_JSON - strlen(action), "%s", temp);
        }
    }
  filter = action;
  
  /* handle query */
  if (strchr(filter, '?')) {
	  if(!(lineRanges = getRangesFromQuery(filter)) ) {
		  lineRanges = &defaultLineRange;
	  }
  }

  if ((rc=xdsl_createQueryDescriptor(&queryDescr))) {
      PRINT_BAS_ERROR("Failed to create query descr", rc);
      goto out;
  }

#if defined(SETQUERYDESCRIPTORBASROOT)
  xdsl_setQueryDescriptorBASRoot(queryDescr, root);
#endif
  
  identification = xdsl_getIdentification(queryDescr);
  CHECK_PTR_ERROR_GOTO("Unable to retrieve identification", identification, rc,
                       -1, out);
  BAS_Object_AddIdentification(root, "identification", identification);

  numberOfBondingGroups = identification->numberOfBondingGroups;
  // Updating defaultLineRange to reflect firstLine value:
  // * CO can have line index start from whatever, so need to take that into account for default range
  // * defaultLineRange is being used as a range when no line filtering is specified (e.g. lineSel)
  // * defaultLineRange is used to determine upper limit for line indices
  defaultLineRange.r.start = identification->firstLine;
  defaultLineRange.r.stop = identification->firstLine + identification->numberOfLines - 1;
  xdsl_freeIdentification(identification);
  identification = NULL; // <-- to catch if accidentally used past this point

  {
    int i = 0;
    lines_t *lines = NULL;
    BAS_ArrayHandle object_lines;
	range_list_t *current_range = lineRanges;
	
    object_lines = BAS_Object_AddArray(root, "lines");
    CHECK_PTR_GOTO(object_lines, skip_lines);

	while (current_range) {
		if ( current_range->r.stop > defaultLineRange.r.stop )
			current_range->r.stop = defaultLineRange.r.stop;
		if ( current_range->r.start<=current_range->r.stop ) {
			for (i = current_range->r.start; i <= current_range->r.stop; i++) {
				BAS_ObjectHandle objectItem = BAS_Array_AddObject(object_lines);
				CHECK_PTR_GOTO(objectItem, skip_lines);
				lines = xdsl_getLines(i, filter, queryDescr);
				CHECK_PTR_GOTO(lines, skip_lines);
                BAS_Object_AddLines(objectItem, NULL, lines);
				xdsl_freeLines(lines);
			}
		}
		current_range = current_range->next;
	}
  }
skip_lines:
  
#ifdef XDSL_PLUGIN_PHY_LOGS_SUPPORT
  {
      int i;
      fsdir_t *logsList = NULL;
      logs_t *logs = NULL;
      BAS_ArrayHandle object_logs;

      object_logs = BAS_Object_AddArray(root, "logs");
      CHECK_PTR_GOTO(object_logs, skip_logs);

      logsList = xdsl_getDirFilenames(NULL, filter);
      CHECK_PTR_GOTO(logsList, skip_logs);

      for (i=0; i<logsList->fileCount;i++) {
          BAS_ObjectHandle objectItem;
          if (NULL==(logs = xdsl_getLogs(logsList->dirname, logsList->filenames[i], filter, queryDescr)))
              continue; // current log file might not exist, so going to the next one
          objectItem = BAS_Array_AddObject(object_logs);
          CHECK_PTR_GOTO(objectItem, skip_logs);
          BAS_Object_AddLogs(objectItem, NULL, logs);
          xdsl_freeLogs(logs);
          logs = NULL;
      }
skip_logs:
      xdsl_freeDirFilenames(logsList);
      xdsl_freeLogs(logs);
  }
#endif // end of XDSL_PLUGIN_PHY_LOGS_SUPPORT

#ifdef  XDSL_PLUGIN_MISC_CONFIG_SUPPORT
  {
      misc_t * misc = NULL;
      BAS_ObjectHandle object_misc;

      misc = xdsl_getMisc(filter, queryDescr);
      CHECK_PTR_GOTO(misc, skip_misc);
      object_misc = BAS_Object_AddObject(root, "misc");
      CHECK_PTR_GOTO(object_misc, skip_misc);
      BAS_Object_AddMisc(object_misc, NULL, misc);
      
skip_misc:
      xdsl_freeMisc(misc);
  }
#endif // end of XDSL_PLUGIN_MISC_CONFIG_SUPPORT
  
  if (numberOfBondingGroups > 0) {
    int i = 0;
    bondingGroup_t *bondingGroup = NULL;
    BAS_ArrayHandle object_bondingGroup = BAS_Object_AddArray(root, "bondingGroup");
    CHECK_PTR_GOTO(object_bondingGroup, skip_bondingGroup);

    for (i = 0; i < numberOfBondingGroups; i++) {
      BAS_ObjectHandle objectItem = BAS_Array_AddObject(object_bondingGroup);
      CHECK_PTR_GOTO(objectItem, skip_bondingGroup);
      bondingGroup = xdsl_getBondingGroup(i, queryDescr);
      CHECK_PTR_GOTO(bondingGroup, skip_bondingGroup);
      BAS_Object_AddBondingGroup(objectItem, NULL, bondingGroup);
      xdsl_freeBondingGroup(bondingGroup);
    }
  }
skip_bondingGroup:

out:

  while(lineRanges) {
	  range_list_t *tmp = lineRanges->next;
	  if(!lineRanges->isOnStack)
		  free(lineRanges);
	  lineRanges = tmp;
  }

  BAS_Message_SetData(resp, root);

  xdsl_deleteQueryDescriptor(queryDescr);
}


static char tags[2][16] = { {"lineNumberStart"},{"lineNumberStop"} };
static
int updateLineIndices(const char* filter, int *pStart, int *pStop)
{
	
#define VALSTRLEN 8
	char valStr[][VALSTRLEN] = {{0},{0}};

	if ( !(bmon_uri_find_tag(filter, tags[0]) && bmon_uri_find_tag(filter, tags[1])) )
		return 1;

	if(!(bmon_uri_find_tagvalue(filter, tags[0], &valStr[0][0], VALSTRLEN) && bmon_uri_find_tagvalue(filter, tags[1], &valStr[1][0], VALSTRLEN))) {
		fprintf(stderr, "%s: error: failed to parse tag value for lineNumber indices\n", __FUNCTION__);
		return 2;
	}

	if (!(1==sscanf(valStr[0], "%d", pStart)))
		return 3;
	if (!(1==sscanf(valStr[1], "%d", pStop)))
		return 4;
	return 0;
}


#define	MAX_LN_RANGES	32

typedef struct {
	int nRanges;
	range_t ranges[MAX_LN_RANGES];
} LnSel;

int MergeWithPrevRange(LnSel *lnSel, int n)
{
	if ((0 == n) || (lnSel->ranges[n].start > (lnSel->ranges[n-1].stop+1)))
		return 1;
	
	if (lnSel->ranges[n].start < lnSel->ranges[n-1].start)
		lnSel->ranges[n-1].start = lnSel->ranges[n].start;
	
	if (lnSel->ranges[n].stop > lnSel->ranges[n-1].stop)
		lnSel->ranges[n-1].stop = lnSel->ranges[n].stop;
	return 0;
}

int MergeRange(LnSel *lnSel, int n)
{
	while (0 == MergeWithPrevRange(lnSel, n))
		n--;
	lnSel->nRanges = n + 1;
	return lnSel->nRanges;
}

char * ParseNum(char *str, int *pNum)
{
	char  *s = str;
	int   n = 0;
	
	while ((*s >= '0') && (*s <= '9'))
		n = n*10 + (*s++ - '0');
	*pNum = n;
	return s;
}

char * ParseRange(char *str, LnSel *lnSel)
{
	char  *s;
	
	s = ParseNum(str, (int *)&lnSel->ranges[lnSel->nRanges].start);
	if (s == str)
		return s;
	
	if ('-' == *s) {
		str = s + 1;
		s = ParseNum(str, (int *)&lnSel->ranges[lnSel->nRanges].stop);
		if ((s == str) || (lnSel->ranges[lnSel->nRanges].stop < lnSel->ranges[lnSel->nRanges].start))
			return s;
	}
	else
		lnSel->ranges[lnSel->nRanges].stop = lnSel->ranges[lnSel->nRanges].start;
	//lnSel->nRanges++;
	MergeRange(lnSel, lnSel->nRanges);
	return s;
}

char * ParseRanges(char *str, LnSel *lnSel)
{
	char   *s = str;
	
	lnSel->nRanges = 0;
	do { 
	  s = ParseRange(s, lnSel);
	  if ((',' != *s) || (MAX_LN_RANGES == lnSel->nRanges))
		break;
	  s++;
	} while (1);
	return s;
}

range_list_t* getRangesFromQuery(const char* filter)
{
	range_list_t *retrange =NULL, *currange=NULL;
	unsigned int filterlen;
	char* filtertmp, *posStart, *posStop;
	if (!filter)
		return NULL;
	
	filterlen = strlen(filter);
	
	if (!( filtertmp=(char*)malloc(filterlen+1) ))
		return NULL;

	memcpy(filtertmp, filter, filterlen+1);

	while ( ( posStart=strstr(filtertmp, tags[0]) ) && (posStop=strstr(filtertmp, tags[1])) ) {
		int start, stop;
		
		if (updateLineIndices(filtertmp, &start, &stop))
			return retrange;
		
		posStart[0] = posStop[0] = 'x'; // breaking the tags, so we can scan for the next one

		if (!retrange) {
			if (!(retrange = (range_list_t*)calloc(1, sizeof(range_list_t))))
				return retrange;
		}
		if (currange) {
			if (!(currange->next = (range_list_t*)calloc(1, sizeof(range_list_t))))
				return retrange;
			currange = currange->next;
		}
		else
			currange = retrange;
		
		currange->r.start = start;
		currange->r.stop = stop;

		//printf("Found line range [%d %d]\n", start, stop);
	}

	// temporary hack in case when lineNumberStart and lineNumberStop were not found
    // we also check for lineSel if it was provided instead
	// Later "lineSel" will probably replace lineNumberStart/Stop completely
	if (!retrange) {
		static char qtagLineSel[16] = "lineSel";
		char valStr[256];
		LnSel   lnSel;
		int		i;

		if ( !(bmon_uri_find_tag(filter, qtagLineSel)) )
			return retrange;
		if (! (bmon_uri_find_tagvalue(filter, qtagLineSel, &valStr[0], sizeof(valStr)) ) ) {
			fprintf(stderr, "%s: error: failed to parse tag value for lineNumber indices\n", __FUNCTION__);
			return retrange;
		}
	
		ParseRanges(valStr, &lnSel);
		for (i = 0; i < lnSel.nRanges; i++) {
			range_list_t *tmp = (range_list_t*)calloc(1, sizeof(range_list_t));
			if (!tmp)
				break;

			if (!retrange) // initial case
				retrange = tmp;
			else
				currange->next = tmp;
			
			currange = tmp;
			currange->r.start = lnSel.ranges[i].start;
			currange->r.stop = lnSel.ranges[i].stop;			
		}
	}
	
	return retrange;
}

