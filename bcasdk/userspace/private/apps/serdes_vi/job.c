/*
  <:copyright-BRCM:2021:proprietary:standard
  
     Copyright (c) 2021 Broadcom 
     All Rights Reserved
  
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
*/

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdint.h> /* for uint32_t */
#include <sys/stat.h>
#include <fcntl.h>
#include "configVM.h"
#include "symTable.h"


#define MAX_VI_SCRIPT_PATH_LEN 128
#define MAX_PRN_SAVE_STR_LEN (96 + MAXLABELSIZE)
#define VI_FOLDER_PATH "/etc/vi_scripts"
#define VI_TOKEN "VI:"
#define IN_TOKEN "IN:\""
#define OUT_TOKEN "OUT:\""
#define HALT_TOKEN "HALT:"
#define PRN_TOKEN "PRN:\""
#define SAVE_TOKEN "SAVE:\""
#define CNST_IN_TYPE ":CNST:"
#define DTB_IN_TYPE ":DTB:"
#define DT8_IN_TYPE ":DT8:"
#define DT16_IN_TYPE ":DT16:"
#define DT32_IN_TYPE ":DT32:"
#define DTSTR_IN_TYPE ":DTSTR:"
#define RBNHD_IN_TYPE ":RBNHD:\""
#define USR_IN_TYPE ":USR:"

#define IF_INPUT_TYPE(x) if (!strncmp(x, line, strlen(x)))

static uint32_t get_user_arg(uint32_t indx);
static void job_init(uint32_t *results, uint32_t buffer_cells_limit);
static void process_job_line(const char *line);
static void process_vi_line(const char *line);
static void process_in_line(const char *line);
static uint32_t resolve_input(const char *line, char **next_token);
static void process_out_line(const char *line);
static void process_halt_line(const char *line);
static void process_possible_prn_and_save(uint32_t value, const char *remaining_chars);
static void resolve_double_quoted(const char *line, char *arg_name, int *arg_name_len, int max_len);
static void invoke_vi_script(void);

static char next_vi_script[MAX_VI_SCRIPT_PATH_LEN] = "";
static machineState configVM; /* local for VI script */
static machineState globalVM; /* global for job - relevant only for the global symbol table */
static symbolEntry symbolTable[STAB_SIZE]; /* local for VI script */
static symbolEntry globalTable[STAB_SIZE]; /* global for job */
static int is_vi_script_ready_to_run = 0;
static int last_vi_script_halt_value = 0;
static int do_fatal_error_job_termination = 0;
static uint32_t *results_ptr;
static uint32_t results_cnt, results_cnt_limit;
static const uint32_t *job_args = NULL;
static int job_nargs = 0;

void run_job(const char *job_path, const uint32_t *args, int nargs, uint32_t *results, uint32_t buffer_cells_limit, uint32_t *total_results_cnt, int debug_enabled)
{
    FILE *fp;
    char *line = NULL;
    size_t len = 0;
    ssize_t read;
    Value argcount = Value_init_default;

    (void)debug_enabled; /* Unused parameter for now */
    job_init(results, buffer_cells_limit);
    
    /* Store args for get_user_arg() to access */
    job_args = args;
    job_nargs = nargs;
    
    argcount.value = nargs;
    stabSet("__ARGC", &globalVM, &argcount);
  
    if (nargs) {
        Value argument = Value_init_default;
        char varname[8];
    
        for (int j = 0; j < nargs; j++) {
            argument.value = get_user_arg(j);
            snprintf(varname, 8, "__ARG%d", j % 100);
            stabSet(varname, &globalVM, &argument);
        }
    }

    fp = fopen(job_path, "r");
    if (fp == NULL)
    {
        fprintf(stderr, "\n\n\nCan't open `%s`\n\n\n", job_path);
        exit(EXIT_FAILURE);
    }

    while ((read = getline(&line, &len, fp)) != -1)
    {
        line[read - 1] = 0; /* remove the `new line` at the end */
        process_job_line(line);
        if (do_fatal_error_job_termination)
        {
            fprintf(stderr, "\n\n\n%s.%d Fatal error in `%s`: `%s` has returned %d\n\n\n",
                __FUNCTION__, __LINE__, job_path, next_vi_script, last_vi_script_halt_value);
            goto exit_job;
        }
    }
    process_job_line(0); /* Indicate the end of job */
    if (do_fatal_error_job_termination)
        fprintf(stderr, "\n\n\n%s.%d Fatal error in `%s`: `%s` has returned %d\n\n\n",
            __FUNCTION__, __LINE__, job_path, next_vi_script, last_vi_script_halt_value);

exit_job:
    fclose(fp);
    free(line);
    *total_results_cnt = results_cnt;
}

static void job_init(uint32_t *results, uint32_t buffer_cells_limit)
{
    results_ptr = results;
    results_cnt_limit = buffer_cells_limit;
    results_cnt = 0;
    do_fatal_error_job_termination = 0;
    last_vi_script_halt_value = 0;
    bzero(&globalVM, sizeof(machineState));
    bzero(globalTable, sizeof(symbolEntry) * STAB_SIZE);
    globalVM.stab_size = sizeof(symbolEntry) * STAB_SIZE;
    globalVM.stab = globalTable;    
}

static void process_job_line(const char *line)
{
    /*
    When a VI script returns a non-zero HALT value, EXIT - it's a fatal error!
    A NULL line indicates the end of job.
    Line begins with:
    VI:%s.vi ==> Prepare for a new VI. If there is no OUT line, invoke the previous VI script. Finally, clean the previous VI data.
    IN:{local Robinhood hash table key name}:{type}:{data} ==> Prepare inputs for the current VI script.
    OUT:{local Robinhood hash table key name}:     ==> If it is the first OUT line, invoke the current VI script. Process the OUT line.
    HALT: If there are no OUT lines, invoke the current VI script. Process the HALT value.
    */

    if (!line)
    {
        invoke_vi_script(); /* The VI is executed only if is_vi_script_ready_to_run is true */
        if (last_vi_script_halt_value)
            do_fatal_error_job_termination = 1;
        return;
    }

    process_vi_line(line);
    process_in_line(line);
    process_out_line(line);
    process_halt_line(line);
}

static void process_vi_line(const char *line)
{
    int len;

    if (strncmp(VI_TOKEN, line, strlen(VI_TOKEN)))
        return; /* not a VI line */

    invoke_vi_script(); /* The previous VI is executed only if is_vi_script_ready_to_run is true */

    /* An exit request or a fatal error is indicated by a non-zero halt value and terminates/exits the job */
    if (last_vi_script_halt_value)
    {
        do_fatal_error_job_termination = 1;
        return;
    }

    len = strnlen(line + strlen(VI_TOKEN), MAX_VI_SCRIPT_PATH_LEN);
    if (MAX_VI_SCRIPT_PATH_LEN <= len + strlen(VI_FOLDER_PATH) + 1)
    {
        fprintf(stderr, "Too long VI script path in the job - above %d\n", MAX_VI_SCRIPT_PATH_LEN);
        exit(EXIT_FAILURE);
    }
    sprintf(next_vi_script, "%s/%s", VI_FOLDER_PATH, line + strlen(VI_TOKEN));
    
    /* must bzero and set configVM before we prepare inputs in the job IN lines!!! */
    bzero(&configVM, sizeof(machineState));
    bzero(symbolTable, sizeof(symbolEntry) * STAB_SIZE);
    configVM.stab_size = sizeof(symbolEntry) * STAB_SIZE;
    configVM.stab = symbolTable;

    is_vi_script_ready_to_run = 1; /* now we have a new VI script waiting for execution */
}

static void process_in_line(const char *line)
{
    int arg_name_len;
    char arg_name[MAXLABELSIZE];
    Value argument = Value_init_default;
    char *next_ptr;

    if (strncmp(IN_TOKEN, line, strlen(IN_TOKEN)))
        return; /* not a IN line */

    resolve_double_quoted(line + strlen(IN_TOKEN), arg_name, &arg_name_len, MAXLABELSIZE);
    argument.value = resolve_input(line + strlen(IN_TOKEN) + arg_name_len + 1, &next_ptr);
    stabSet(arg_name, &configVM, &argument);
}

static uint32_t resolve_input(const char *line, char **next_token)
{
    uint32_t value = 123456789;
    Value argument = Value_init_default;

    *next_token = 0;
    
    IF_INPUT_TYPE(CNST_IN_TYPE)
    {
        value = (uint32_t)strtol(line + strlen(CNST_IN_TYPE), next_token, 10);
        process_possible_prn_and_save(value, *next_token);
        return value;
    }

    IF_INPUT_TYPE(DTB_IN_TYPE)
    {
        return value;
    }

    IF_INPUT_TYPE(DT8_IN_TYPE)
    {
        return value;
    }

    IF_INPUT_TYPE(DT16_IN_TYPE)
    {
        return value;
    }

    IF_INPUT_TYPE(DT32_IN_TYPE)
    {
        return value;
    }

    IF_INPUT_TYPE(DTSTR_IN_TYPE)
    {
        return value;
    }

    IF_INPUT_TYPE(RBNHD_IN_TYPE)
    {
        int glb_key_name_len;
        char glb_key_name[MAXLABELSIZE];

        resolve_double_quoted(line + strlen(RBNHD_IN_TYPE), glb_key_name, &glb_key_name_len, MAXLABELSIZE);
        if (!stabDefined(glb_key_name, &globalVM))
        {
            fprintf(stderr, "Missing input global key `%s`\n", glb_key_name);
            exit(EXIT_FAILURE);
        }
        stabGet(glb_key_name, &globalVM, &argument);
        value = argument.value;
        process_possible_prn_and_save(value, line + strlen(RBNHD_IN_TYPE) + glb_key_name_len + 1);
        return value;
    }

    IF_INPUT_TYPE(USR_IN_TYPE)
    {
        char varname[8];

        value = (uint32_t)strtol(line + strlen(USR_IN_TYPE), next_token, 10);
        snprintf(varname, 8, "__ARG%d", value);
        stabGet(varname, &globalVM, &argument);
        value = argument.value;
        process_possible_prn_and_save(value, *next_token);
        return value;
    }

    fprintf(stderr, "Unsupported input argument type `%s`\n", line);
    exit(EXIT_FAILURE);
}

static void process_out_line(const char *line)
{
    int arg_name_len;
    char arg_name[MAXLABELSIZE];
    Value argument = Value_init_default;
    uint32_t value;

    if (strncmp(OUT_TOKEN, line, strlen(OUT_TOKEN)))
        return; /* not a OUT line */
    
    invoke_vi_script(); /* The previous VI is executed only if is_vi_script_ready_to_run is true */

    resolve_double_quoted(line + strlen(OUT_TOKEN), arg_name, &arg_name_len, MAXLABELSIZE);

    if (!stabDefined(arg_name, &configVM))
    {
        fprintf(stderr, "Missing output argument `%s`\n", arg_name);
        exit(EXIT_FAILURE);
    }
    stabGet(arg_name, &configVM, &argument);
    value = argument.value;
    if (results_cnt < results_cnt_limit) 
    {
        results_ptr[results_cnt++] = value; /* TBD - some JOB requesters don't want results, create another faster API with no results */
    } 
    else 
    {
        fprintf(stderr, "Maximum JOB results exceeds the provided limit %d\n", results_cnt_limit);
        exit(EXIT_FAILURE);
    }
    process_possible_prn_and_save(value, line + strlen(OUT_TOKEN) + arg_name_len + 1);
}

static void process_halt_line(const char *line)
{
    if (strncmp(HALT_TOKEN, line, strlen(HALT_TOKEN)))
        return; /* not a OUT line */
    
    invoke_vi_script(); /* The previous VI is executed only if is_vi_script_ready_to_run is true */

    process_possible_prn_and_save(last_vi_script_halt_value, line + strlen(HALT_TOKEN) - 1); /* -1 is to get the `:` delimiter */
}

static void process_possible_prn_and_save(uint32_t value, const char *remaining_chars)
{
    const char *line = remaining_chars;
    int prn_save_len;
    char prn_save_str[MAX_PRN_SAVE_STR_LEN];
    Value argument = Value_init_default;

    argument.value = value;

    while (*line)
    {
        line++; /* skip ':' or ';' or any symbole delimiter */
        IF_INPUT_TYPE(PRN_TOKEN)
        {
            line += strlen(PRN_TOKEN);
            resolve_double_quoted(line, prn_save_str, &prn_save_len, MAX_PRN_SAVE_STR_LEN); /* TBD - MAX_PRN_SAVE_STR_LEN is too big, need to decrease the line beginning */
            {
                const char *fp = prn_save_str;
                int nconv = 0;
                while (*fp)
                {
                    if (*fp++ == '%')
                    {
                        if (*fp == '%') { fp++; continue; }
                        if (nconv++ || (*fp != 'd' && *fp != 'u' && *fp != 'x' && *fp != 'X' && *fp != 'o'))
                        {
                            fprintf(stderr, "Unsafe PRN format string `%s`\n", prn_save_str);
                            exit(EXIT_FAILURE);
                        }
                        fp++;
                    }
                }
            }
            printf(prn_save_str, value);
            printf("\n");
            fflush(stdout);  /* Force immediate output to file for PRN statements */
            line += prn_save_len + 1;
            continue;
        }

        IF_INPUT_TYPE(SAVE_TOKEN)
        {
            line += strlen(SAVE_TOKEN);
            resolve_double_quoted(line, prn_save_str, &prn_save_len, MAXLABELSIZE);
            stabSet(prn_save_str, &globalVM, &argument);
            line += prn_save_len + 1;
        }
    }
}

static void resolve_double_quoted(const char *line, char *arg_name, int *arg_name_len, int max_len)
{
    const char *p = line;
    
    *arg_name_len = 0;
    while(*p)
    {
        if (*p++ == '"')
            break;
        (*arg_name_len)++;
        if (*arg_name_len >= max_len)
        {
            fprintf(stderr, "Too long argument name in the job - above %d\n", max_len);
            exit(EXIT_FAILURE);
        }
    }
    strncpy(arg_name, line, *arg_name_len);
    arg_name[*arg_name_len] = 0;
}

static void invoke_vi_script(void)
{
    struct stat statbuf;
    int bufsize;
    uint32_t nread;
    uint8_t *inbuf;
    int infd;

    if (!is_vi_script_ready_to_run)
        return; /* The VI script is not ready */
    is_vi_script_ready_to_run = 0; /* till next VI script */

    if (stat(next_vi_script, &statbuf)) {
        fprintf(stderr, "Can't stat '%s'\n", next_vi_script);
        perror("");
        exit(EXIT_FAILURE);
    }
    bufsize = statbuf.st_size;

    if (access(next_vi_script, R_OK)) {
        fprintf(stderr, "No read access to '%s'\n", next_vi_script);
        perror("");
        exit(EXIT_FAILURE);
    }

    inbuf = (uint8_t *) malloc(bufsize);
    infd = open(next_vi_script, O_RDONLY);
    if (infd <= 0) {
        fprintf(stderr, "File open on '%s' failed\n", next_vi_script);
        perror("");
        exit(EXIT_FAILURE);
    }

    for (nread = 0; nread < bufsize;) {
        ssize_t nbytes = read(infd, inbuf + nread, 512);
        nread += nbytes;
        if (nbytes == 0)
            break;
        if (nbytes < 0) {
            perror("file read failed.");
            exit(EXIT_FAILURE);
        }
    }

    configVM.bol = inbuf;
    configVM.bytesRemaining = nread;
    configVM.longOpTimeout = DEFAULT_LONGOPTIMEOUT;	/* one second */
    configVM.noTransactions=true;
    close(infd);
    last_vi_script_halt_value = configVMexecuteBuf(inbuf, nread, &configVM, 0, 0, -1);
    free(inbuf);
}

static uint32_t get_user_arg(uint32_t indx)
{
    /*
    Returns the argument at the given index from the job_args array.
    Arguments are passed as uint32_t from kernel directly, no conversion needed.
    */
    if (indx >= job_nargs)
    {
        fprintf(stderr, "Job was invoked with %d user arguments. Can't access index %d\n",
            job_nargs, indx);
        exit(EXIT_FAILURE);
    }

    return job_args[indx];
}

