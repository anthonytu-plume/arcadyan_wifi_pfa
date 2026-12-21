/***********************************************************************
 *
 * Copyright (c) 2024  Broadcom Corporation
 * All Rights Reserved
 *
 * <:label-BRCM:2024:DUAL/GPL:standard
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

#ifndef _SCORE_API_H_
#define _SCORE_API_H_

#include <inttypes.h>
#include <bcm_score.h>

typedef void score_report_t;

typedef struct score_handle         *score_handle_t;
typedef struct score_profile_handle *score_profile_handle_t;
#define INVALID_PROFILE ((score_profile_handle_t) 0)

struct score_data_iterator;
typedef struct score_data_iterator score_data_iterator_t;

typedef struct score_callback_ctxt {
   void *cb_ctxt;                         /* callback context supplied during score_init */
   score_handle_t score_h;                /* handle to score */
} score_callback_ctxt_t;

typedef int (*score_monitor_start_notif)    (score_mon_start_data_t *start_data, score_callback_ctxt_t *ctxt);
typedef int (*score_monitor_stop_notif)     (score_mon_stop_data_t  *stop_data,  score_callback_ctxt_t *ctxt);

typedef struct score_notifiers
{
    score_monitor_start_notif start;      /* notifier to be called when score starts to monitor a new stream */
    score_monitor_stop_notif stop;        /* notifier to be called when score stops monitoring a stream */
} score_notifiers_t;

typedef struct score_data_callback_ctxt {
   void *cb_ctxt;                         /* callback context supplied during score_profile_add */
   score_profile_handle_t profile_h;      /* profile handle */
   uint16_t stream_id;                    /* stream_id, in case of multi-ring */
} score_data_callback_ctxt_t;

typedef int (*score_data_callback_t)(score_data_iterator_t *data, uint16_t num_data, uint16_t data_size, score_data_callback_ctxt_t *ctxt);

/* score_profile_info : struct used in score_profile_add */
typedef struct score_profile_info
{
    score_dcp_cfg_data_t cfg;             /* IN/OUT : profile creation details */
    score_data_callback_t data_callback;  /* IN     : function to be called whenever there is a new report for the profile */
    void *cb_ctxt;                        /* IN     : callback context to be supplied with data_callback */
    uint16_t n_bound;                     /* IN     : maximum number of reports supplied to callback. */
} score_profile_info_t;

typedef struct score_qstat_info
{
    score_dcp_cfg_data_t cfg;             /* IN/OUT : profile creation details */
} score_qstat_info_t;

typedef struct score_info
{
    score_cfg_data_t cfg;         /* IN/OUT : score creation config */
    score_notifiers_t *notif;     /* IN     : set of callback functions */
    void *cb_ctxt;                /* IN     : will be supplied as argument to notif callback */
} score_info_t;

/* SCORE INIT AND SCORE PROFILE CONFIGURATION FUNCTIONS */

/* score_init
 *    sets up score
 *    @cfg     : IN/OUT  : configuration and result. see score_cfg_data_t definition for more info
 *    @score_h : OUT     : retrieve a handle to score
 *    returns 0 if no error
 */
int score_init(score_info_t *cfg, score_handle_t *score_h);
int score_uninit(score_handle_t score_h);

// TODO :
//int score_alloc_dcp_id();
// callback not supported/needed in case of qstat

/* score_profile_add
 *    configure a new score profile
 *    @score_h       : IN     : handle retrieved with score_init
 *    @cfg           : IN/OUT : configuration and result.
 *    @profile_h     : OUT    : handler for created profile
 *    returns 0 if no error
 */
int score_profile_add(score_handle_t score_h, score_profile_info_t *cfg, score_profile_handle_t *profile_h);
/* for completeness. All profiles will be removed upon score_uninit */
int score_profile_delete(score_profile_handle_t profile_h);

score_dcp_cfg_data_t *score_profile_get_cfg(score_profile_handle_t profile_h);

score_profile_handle_t score_get_first_profile(score_handle_t score_h);
score_profile_handle_t score_get_next_profile(score_profile_handle_t score_h);

int score_profile_get_dcp_id(score_profile_handle_t profile_h);
/* currently needed for qstat, which may transition to calblack, and in that case, following function can be removed. */
score_profile_handle_t score_get_profile_for_dcp_id(score_handle_t score_h, int dcp_id);

/* SCORE EXECUTION FUNCTIONS */

/* score_get_next;
 *    advance the read pointer it->data in the iterator struct
 *    @it : IN/OUT : iterator
 */ 
static inline void score_get_next(score_data_iterator_t *it);

/* score_event_loop:
 *    blocking call which waits for score events (control/data/reports) and calls
 *    associated callback handlers which were setup during configuration
 *    @score_h :   IN : application score handler
 *    @timeoutms : IN : 0 converts the function into a polling call.
 *                      -1 blocks indefinitely, or until score_break_event_loop is called
 *                      > 0 : function will always return after timeoutms
 */
int score_event_loop(score_handle_t score_h, int32_t timeoutms);

/* score_break_event_loop:
 *    retrieve report header from report 
 */
void score_break_event_loop(score_handle_t score_h);

/* score_monitor_start:
 *    directly requests monitoring of stream
 *    @score_mon_start_data : start parameters. 
 *                            NOTE : dcp_id field is ignored and provided internally.
 *    @profile_h : profile handle
 */
int score_monitor_start(score_mon_start_data_t *score_mon_start_data, score_profile_handle_t profile_h);
/* score_monitor_start:
 *    stop monitoring of stream
 *    @score_mon_stop_data : stop parameters. 
 *                           NOTE : dcp_id field is ignored and provided internally.
 *    @profile_h : profile handle
 */
int score_monitor_stop(score_mon_stop_data_t *score_dcp_stop, score_profile_handle_t profile_h);

/* QSTAT FUNCTIONS */

/* score_qstat_profile_add:
 *    configure qstat, which is a special kind of profile
 *    @score_h       : IN     : handle retrieved with score_init
 *    @cfg           : IN/OUT : configuration and result.
 *    @profile_h     : OUT    : handler for created profile
 *    returns 0 if no error
 */
int score_qstat_profile_add(score_handle_t score_h, score_qstat_info_t *cfg, score_profile_handle_t *profile_h);
int score_qstat_config_report(score_qstat_cfg_report_t *qstat_cfg_rpt);
int score_qstat_delete_report(uint8_t cfg_id);

/* score_qstat_get_result:
 *    @score_qstat_result : pointer to result info
 *                          NOTE : dcp_id field is ignored and provided internally.
 *    @profile_h          : profile handle
 *    returns 0 if no error
 */
int score_qstat_get_result(score_qstat_result_t *score_qstat_result, score_profile_handle_t profile_h);

/* score_wmt_get_stream_map:
 *    @wmt_map      : pointer to mapping info struct (stream_key to mac-tid)
 *    @stream_key   : given stream_key
 *    returns 0 if no error
 */
int score_wmt_get_stream_map(score_wmt_map_t *wmt_map, score_stream_key_t stream_key);

/* score_wmt_get_bin_cfg:
 *    @wmt_bin_cfg      : pointer to bin count, threshold limits
 *    @stat_type        : given wmt stat_type
 *    returns 0 if no error
 */
int score_wmt_get_bin_cfg(wmt_param_bin_cfg_t *wmt_bin_cfg);

/* score_wmt_set_bin_cfg: returns bin_cfg for all wmt_stat types
 *    @bin_count        : how many bins for histogram
 *    @limits[]         : limit for each bin (bin_coung-1 number of limits)
 *    returns 0 if no error
 */
int score_wmt_set_bin_cfg(int stat_type, uint8_t bin_count, uint32_t limits[]);

/* score_wmt_get_mactid_result:
 *    @wmt_mactid_result: pointer to buffer to be filled with stats
 *    @mac              : given mac
 *    @tid              : given tid
 *    returns 0 if no error
 */
int score_wmt_get_mactid_result(wmt_param_mon_ops_t *wmt_mactid_result, uint8_t mac[], uint8_t tid);

/* score_wmt_get_streamkey_result:
 *    @wmt_result   : pointer to buffer to be filled with stats
 *    @stream_key   : given stream_key
 *    @reset_on_read: given clear stat after read if true
 *    returns 0 if no error
 */
int score_wmt_get_streamkey_result(score_wmt_result_t *wmt_result, score_stream_key_t stream_key, int reset_on_read);

/* SCORE REPORT FUNCTIONS */

/* score_report_parse :
 *    unpack compacted report into a parsed_report which has all the possible fields presented in 1 struct 
 *    @profile_h     : IN : handle to profile that triggered the creation of the report
 *    @report        : IN : the compacted report that needs to be unpacked
 *    @parsed_report : OUT : the resulting unpacked report
 * For faster direct acces into the reports, it is recommended to use the inline score_report_get_* functions
   which skip the parsing/copying step and provide immediate access to the data.
   The parse function is kept here for convenience and debug purpose.
 */
int score_report_parse(score_profile_handle_t profile_h, const score_report_t *report, score_report_parsed_t *parsed_report);

/* score_report_get_* :
 *    retrieve direct pointer to data in the report structure.
 *    @report :  IN : Pointer to the report
 *    @collect : IN : Specifier for collected data, which was supplied during 
 *                    profile creation.
 *                    To be fast, collect must be constant and fully defined at compile time. The 
 *                    returned pointer to the data will be computed at compile time as well 
 *                    and is the fastest way to access the configurable data members.
 */
static inline score_report_header_t *score_report_get_header( score_report_t *report);

static inline uint8_t *score_report_get_data_1_region(score_report_t *report,
                                               const score_dcp_data_collection_t collect);
static inline uint8_t *score_report_get_data_2_region(score_report_t *report,
                                               const score_dcp_data_collection_t collect);
static inline uint8_t *score_report_get_data_3_region(score_report_t *report,
                                               const score_dcp_data_collection_t collect);

static inline uint16_t score_report_get_length( score_report_t *report);

static inline  
score_report_tcp_fields_t* score_report_get_tcp_fields(score_report_t *report,
                                                                       const score_dcp_data_collection_t collect);


static inline uint8_t score_report_get_tos( score_report_t *report, const score_dcp_data_collection_t collect);

static inline uint8_t score_report_get_ttl( score_report_t *report, const score_dcp_data_collection_t collect);

#include "score_inline_api.h"

#endif /* _SCORE_API_H_ */
