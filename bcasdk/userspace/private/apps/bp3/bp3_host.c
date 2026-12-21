/*
  <:copyright-BRCM:2019:proprietary:standard
  
     Copyright (c) 2019 Broadcom 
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
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <ctype.h>
#include <stdbool.h>
#include <sys/select.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>
#include <signal.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <pthread.h>
#include <byteswap.h>
#if !defined(BP3_TELCO_SUPPORT)
#include "bchp_common.h"
#include "bchp_sun_top_ctrl.h"
#include "nexus_platform.h"
#include "nexus_tee.h"
#include "nexus_tee_bp3_globalsram.h"
#endif // #if !defined(BP3_TELCO_SUPPORT)

#include "civetweb.h"

#if defined(BP3_TELCO_SUPPORT)
#include "bp3.h"
#include "bp3hal.h"
#else // #if defined(BP3_TELCO_SUPPORT)
#include "bp3_halapi.h"
#include "bp3_features.h"
#include "bp3_session.h"
#endif // #if !defined(BP3_TELCO_SUPPORT)
#if NEXUS_HAS_AUDIO
#include "nexus_audio_dsp_private.h"
#endif

#ifdef __GNUC__
#define UNUSED_PARAM __attribute__ ((unused))
#else /* not a GCC */
#define UNUSED_PARAM
#endif /* GCC */

uint32_t chipProdID = 0;
uint32_t securityCode = 0;
#ifdef BP3_TA_FEATURE_READ_SUPPORT
int otpSelect = BP3_OTPKeyTypeA;
#else
int otpSelect = 0;
#endif
uint32_t otpIdHi = 0;
uint32_t otpIdLo = 0;
extern char ip_addr[INET_ADDRSTRLEN];

uint8_t *logbuf = NULL;
uint32_t logsize = 0;
uint8_t *binbuf = NULL;
uint32_t binsize = 0;
uint32_t *_status = NULL; /* status by IP owner */
uint32_t statusSize = 0;
int errorCode = 0;
pthread_t ssdpThread = 0;

// TODO: Partners should define this port
int port = 8080;
int quit = 0;
int ssl = 0;

/* SIGINT handler: set quit to 1 for graceful termination */
static void
handle_sigint(int signum UNUSED_PARAM) {
    printf("Interrupt received, quitting.");
  quit = 1;
}

void run_ssdp(int port, const char *pFriendlyName, const char * pModelName, const char *pUuid);
void get_local_address(void);
int request_handler(struct mg_connection *, void *);
#if !defined(BP3_TELCO_SUPPORT)
int read_features(uint32_t *features);
#endif // #if !defined(BP3_TELCO_SUPPORT)

static void mg_write_header(struct mg_connection *conn, const char* mime) {
  mg_printf(conn, "HTTP/1.1 200 OK\r\n"
  "Content-Type: %s\r\n"
  "Connection: keep-alive\r\n"
  "\r\n", mime);
}

static pthread_mutex_t bp3_lock = PTHREAD_MUTEX_INITIALIZER;

#define SEND_BUF(buf, size, name, acquire_lock) \
{ \
    int rc = 500; \
    if (acquire_lock) pthread_mutex_lock(&bp3_lock); \
    if (buf) { \
        mg_write_header(conn, "application/octet-stream"); \
        mg_write(conn, buf, size); \
        free(buf); \
        buf = NULL; \
        size = 0; \
        rc = 200; \
    } else { \
        mg_send_http_error(conn, 500, "There is no %s", name); \
        rc = 500; \
    } \
    if (acquire_lock) pthread_mutex_unlock(&bp3_lock); \
    return rc; \
}

#if defined(BP3_TELCO_SUPPORT)

static int web_get_product_type_handler(struct mg_connection *conn, void *cbdata UNUSED_PARAM)
{
  char platform_name[256];
  char protocol_name[255];
  char bp3_ta_version[255];

  int rc = BP3_SEC_HAL_GetProductType(platform_name, sizeof(platform_name),
                                      protocol_name, sizeof(protocol_name),
                                      bp3_ta_version, sizeof(bp3_ta_version));
  if (rc) {
      mg_send_http_error(conn, 500, "%s", "Unable to read product type from bp3 ta");
      return 500;
  }

  printf("Platform: %s (%s, BP3 TA Version: %s)\n", 
         platform_name, protocol_name, bp3_ta_version);

  mg_write_header(conn, "text/plain");
  mg_printf(conn, 
            "{Plat: \"%s\", BP3Protocol: \"%s\", BP3TAVersion: \"%s\"}", 
            platform_name, protocol_name, bp3_ta_version);

  return 200;
}

static int web_get_provisioning_blob_handler(struct mg_connection *conn, void *cbdata UNUSED_PARAM)
{
  uint8_t *session = NULL;
  uint32_t sessionSize = 0;
  uint32_t status_pb = 0;
  
  int rc = BP3_SEC_HAL_GetProvisioningBlob(&session, &sessionSize, &status_pb);
  if (rc || status_pb) {
      free(session);
      mg_send_http_error(conn, 500, "%s", "Unable to read provisioning blob from bp3 ta");
      return 500;
  }

  SEND_BUF(session, sessionSize, "blob", false)
}

static bool validate_content_length(struct mg_connection *conn, long long max_length)
{
  const struct mg_request_info *req = mg_get_request_info(conn);

  if (req->content_length <= 0 || req->content_length > max_length) {
    mg_send_http_error(conn, 400, "Invalid content length %lld", req->content_length);
    return false;
  }

  return true;
}

static int web_post_bp3_handler(struct mg_connection *conn, void *cbdata UNUSED_PARAM)
{
  if (!validate_content_length(conn, CCF_SIZE)) {
    errorCode = -1;
    return 400;
  }

  int rc = 500;

  const struct mg_request_info *req = mg_get_request_info(conn);

  uint32_t ccfsize = req->content_length;
  uint8_t *ccfbuf = (uint8_t*) malloc(sizeof(uint8_t) * ccfsize);
  if (ccfbuf == NULL) {
    mg_send_http_error(conn, 500, "Unable to allocate %d bytes of memory", ccfsize);
    errorCode = -1;
    return 500;
  }

  for (uint32_t i = mg_read(conn, ccfbuf, ccfsize), l = i; i > 0 && l < ccfsize; l += i > 0 ? i : 0)
    i = mg_read(conn, ccfbuf + l, ccfsize - l);

  pthread_mutex_lock(&bp3_lock);
  if (_status) {
    free(_status);
    _status = NULL;
  }
  errorCode = BP3_SEC_HAL_ProvisionBp3(ccfbuf, ccfsize, &logbuf, &logsize, &_status, &statusSize, &binbuf, &binsize);
  free(ccfbuf);


  if (errorCode == 0) {
    if (*_status != BP3_TA_PROVISIONED_BUT_NOT_COMMITED_ERROR_CODE) {
      printf("Provision failed (error %d)\n", *_status);
      mg_send_http_error(conn, 500, "Provision failed with error %d", *_status);
      rc = 500;
      goto out;
    } else {
      printf("Provisioning license is done but not commited\n");
      mg_write_header(conn, "text/plain");
      rc = 200;
      goto out;
    }
  } else {
    printf("Provision RPC failed (error %d)\n", errorCode);
    mg_send_http_error(conn, 500, "Provision RPC failed with error %d", errorCode);
    rc = 500;
    goto out;
  }

out:
    pthread_mutex_unlock(&bp3_lock);
    return rc;
}

static int web_get_status_handler(struct mg_connection *conn, void *cbdata UNUSED_PARAM)
{
    uint32_t *status_copy = NULL;
    uint32_t count = 0;
    int err;

    pthread_mutex_lock(&bp3_lock);
    err = errorCode;
    if (_status && statusSize > 0)
    {
        status_copy = (uint32_t *)malloc(statusSize * sizeof(uint32_t));
        if (!status_copy)
        {
            pthread_mutex_unlock(&bp3_lock);
            mg_send_http_error(conn, 500, "Out of memory");
            return 500;
        }
        memcpy(status_copy, _status, statusSize * sizeof(uint32_t));
        count = statusSize;
    }
    pthread_mutex_unlock(&bp3_lock);

    mg_write_header(conn, "text/plain");
    for (size_t i = 0; i < count; i++)
        mg_printf(conn, "%d,", status_copy[i]);
    mg_printf(conn, "%d", err);

    free(status_copy);
    return 200;
}

static int web_get_log_handler(struct mg_connection *conn, void *cbdata UNUSED_PARAM)
{
    SEND_BUF(logbuf, logsize, "log", true);
}

static int web_get_bp3_handler(struct mg_connection *conn, void *cbdata UNUSED_PARAM)
{
    SEND_BUF(binbuf, binsize, "bp3.bin", true);
}

static int web_post_commit_handler(struct mg_connection *conn, void *cbdata UNUSED_PARAM)
{
  if (!validate_content_length(conn, COMMIT_FILE_SIZE_BYTES)) {
    errorCode = -1;
    return 400;
  }

  uint32_t status;
  const struct mg_request_info *req = mg_get_request_info(conn);
  uint32_t len = req->content_length;
  uint8_t *buf = malloc(len);

  printf("Commiting license (file size %d)\n", len);
  if (buf == NULL) {
    mg_send_http_error(conn, 500, "Unable to allocate %d bytes of memory", len);
    return 500;
  }
  for (uint32_t i = mg_read(conn, buf, len), l = i; i > 0 && l < len; l += i > 0 ? i : 0)
    i = mg_read(conn, buf + l, len - l);
  int rc = BP3_SEC_HAL_CommitBp3Provision(buf, len, &status);
  free(buf);
  if (rc == 0) {
    mg_write_header(conn, "text/plain");
    return 200;
  }
  else {
    mg_send_http_error(conn, 500, "Commit failed with error %d", rc);
    return 500;
  }
}

#else // #if defined(BP3_TELCO_SUPPORT)

static int web_chip_info_handler(struct mg_connection *conn, void *cbdata UNUSED_PARAM)
{
  mg_write_header(conn, "text/plain");
  mg_printf(conn, "0x%X,0x%X,0x%X%08X", chipProdID, securityCode, otpIdHi, otpIdLo);
  return 200;
}

static int web_otp_id_handler(struct mg_connection *conn, void *cbdata UNUSED_PARAM)
{
  mg_write_header(conn, "text/plain");
  mg_printf(conn, "%d,0x%X%08X", otpSelect, otpIdHi, otpIdLo);
  return 200;
}

static int web_post_bp3_handler(struct mg_connection *conn, void *cbdata UNUSED_PARAM)
{
  if (!validate_content_length(conn, CCF_SIZE)) {
    errorCode = -1;
    return 400;
  }

  int rc = 500;

  const struct mg_request_info *req = mg_get_request_info(conn);

  uint32_t ccfsize = req->content_length;
  uint8_t *ccfbuf = malloc(ccfsize);
  if (ccfbuf == NULL) {
    mg_send_http_error(conn, 500, "Unable to allocate %d bytes of memory", ccfsize);
    errorCode = -1;
    return 500;
  }

  for (uint32_t i = mg_read(conn, ccfbuf, ccfsize), l = i; i > 0 && l < ccfsize; l += i > 0 ? i : 0)
    i = mg_read(conn, ccfbuf + l, ccfsize - l);

  pthread_mutex_lock(&bp3_lock);
  if (_status) {
    free(_status);
    _status = NULL;
  }
  errorCode = BP3_SEC_HAL_ProvisionBp3(ccfbuf, ccfsize, &logbuf, &logsize, &_status, &statusSize, &binbuf, &binsize);
  free(ccfbuf);

  if (errorCode == 0) {
    mg_write_header(conn, "text/plain");
    rc = 200;
    goto out;
  }
  else {
    mg_send_http_error(conn, 500, "Provision failed with error %d", errorCode);
    rc = 500;
    goto out;
  }

out:
  pthread_mutex_unlock(&bp3_lock);
  return rc;
}

static int web_post_commit_handler(struct mg_connection *conn, void *cbdata UNUSED_PARAM)
{
  if (!validate_content_length(conn, COMMIT_FILE_SIZE_BYTES)) {
    errorCode = -1;
    return 400;
  }

  const struct mg_request_info *req = mg_get_request_info(conn);
  uint32_t len = req->content_length;
  uint8_t *buf = (uint8_t*) malloc(sizeof(uint8_t) * len);

  printf("Commit file size %d\n", len);
  if (buf == NULL) {
    mg_send_http_error(conn, 500, "Unable to allocate %d bytes of memory", len);
    return 500;
  }
  for (uint32_t i = mg_read(conn, buf, len), l = i; i > 0 && l < len; l += i > 0 ? i : 0)
    i = mg_read(conn, buf + l, len - l);
  int rc = BP3_SEC_HAL_CommitBp3Provision(buf, len);
  free(buf);
  if (rc == 0) {
    mg_write_header(conn, "text/plain");
    return 200;
  }
  else {
    mg_send_http_error(conn, 500, "Commit failed with error %d", rc);
    return 500;
  }
}

static int web_get_log_handler(struct mg_connection *conn, void *cbdata UNUSED_PARAM)
{
    SEND_BUF(logbuf, logsize, "log", true)
}

static int web_get_token_handler(struct mg_connection *conn, void *cbdata UNUSED_PARAM)
{
  uint8_t *session = NULL;
  uint32_t size;

  if (BP3_SEC_HAL_GetSessionToken(&session, &size)) {
    mg_send_http_error(conn, 500, "%s", "Unable to start bp3 session");
    return 500;
  }
  mg_write_header(conn, "application/octet-stream");
  mg_write(conn, session, size);
  return 200;
}

static int web_get_bp3_handler(struct mg_connection *conn, void *cbdata UNUSED_PARAM)
{
    SEND_BUF(binbuf, binsize, "bp3.bin", true)
}

static int web_get_status_handler(struct mg_connection *conn, void *cbdata UNUSED_PARAM)
{
    uint32_t *status_copy = NULL;
    uint32_t count = 0;
    int err;

    pthread_mutex_lock(&bp3_lock);
    err = errorCode;
    if (_status && statusSize > 0)
    {
        status_copy = (uint32_t *)malloc(statusSize * sizeof(uint32_t));
        if (!status_copy)
        {
            pthread_mutex_unlock(&bp3_lock);
            mg_send_http_error(conn, 500, "Out of memory");
            return 500;
        }
        memcpy(status_copy, _status, statusSize * sizeof(uint32_t));
        count = statusSize;
    }
    pthread_mutex_unlock(&bp3_lock);

    mg_write_header(conn, "text/plain");
    for (size_t i = 0; i < count; i++)
        mg_printf(conn, "%d,", status_copy[i]);
    mg_printf(conn, "%d", err);

    free(status_copy);
    return 200;
}

static int web_get_state_handler(struct mg_connection *conn, void *cbdata UNUSED_PARAM)
{
#if defined BP3_TA_FEATURE_READ_SUPPORT
  uint32_t prodId = 0;
  uint32_t secCode = 0;
  uint8_t  featureList[24]; // ptr to audio, video0, video1, host, sage - starting with byte 0, 0 enabled
  uint32_t featureListSize = 24;
  uint32_t bondOption = 0xFFFFFFFF;
  bool     provisioned = false;

  int rc = BP3_SEC_HAL_GetChipInfo(
    (uint8_t *)featureList,
    featureListSize,
    &prodId,
    &secCode,
    &bondOption,
    &provisioned);
  if (rc) {
    featureListSize = 20; // old TA supports only 20 bytes
    rc = BP3_SEC_HAL_GetChipInfo(
        (uint8_t *)featureList,
        featureListSize,
        &prodId,
        &secCode,
        &bondOption,
        &provisioned);
    if (rc) {
      mg_send_http_error(conn, 500, "%s", "Unable to read chip information from bp3 ta");
      return 500;
    }
  }
  mg_write_header(conn, "text/plain");
  mg_printf(conn, "%s", provisioned==true ? "Pass" : "Fail");
  return 200;
#else
  mg_send_http_error(conn, 500, "%s", "Not supported in bp3 ta");
  return 500;
#endif
}

static int web_get_features_handler(struct mg_connection *conn, void *cbdata UNUSED_PARAM)
{
#if !defined(BP3_ON_LEGACY_SUPPORT)
  uint32_t v[BP3_GlobalSram_IPLicensing_Info_size];
  read_features(v);

  mg_write_header(conn, "text/plain");
  mg_printf(conn, "0x%x,", 0); // OEM server expects features starting from BSAGElib_GlobalSram_eIPLicensing
  for (size_t i = 0; i < BP3_GlobalSram_IPLicensing_Info_size; i++)
    mg_printf(conn, "0x%x,", v[i]);
#endif // #if !defined(BP3_ON_LEGACY_SUPPORT)
  return 200;
}

#endif // #if defined(BP3_TELCO_SUPPORT)

// copied from libuuid
typedef unsigned char uuid_t[16];
struct uuid {
  uint32_t  time_low;
  uint16_t  time_mid;
  uint16_t  time_hi_and_version;
  uint16_t  clock_seq;
  uint8_t node[6];
};

void uuid_unpack(const uuid_t in, struct uuid *uu)
{
  const uint8_t *ptr = in;
  uint32_t    tmp;

  tmp = *ptr++;
  tmp = (tmp << 8) | *ptr++;
  tmp = (tmp << 8) | *ptr++;
  tmp = (tmp << 8) | *ptr++;
  uu->time_low = tmp;

  tmp = *ptr++;
  tmp = (tmp << 8) | *ptr++;
  uu->time_mid = tmp;

  tmp = *ptr++;
  tmp = (tmp << 8) | *ptr++;
  uu->time_hi_and_version = tmp;

  tmp = *ptr++;
  tmp = (tmp << 8) | *ptr++;
  uu->clock_seq = tmp;

  memcpy(uu->node, ptr, 6);
}
static void uuid_unparse_x(const uuid_t uu, char *out, size_t out_size, const char *fmt)
{
  struct uuid uuid;

  uuid_unpack(uu, &uuid);
  snprintf(out, out_size, fmt,
    uuid.time_low, uuid.time_mid, uuid.time_hi_and_version,
    uuid.clock_seq >> 8, uuid.clock_seq & 0xFF,
    uuid.node[0], uuid.node[1], uuid.node[2],
    uuid.node[3], uuid.node[4], uuid.node[5]);
}
static const char *fmt_lower =
    "%08x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x";
void uuid_unparse(const uuid_t uu, char *out, size_t out_size)
{
  uuid_unparse_x(uu, out, out_size, fmt_lower);
}
// end of libuuid

static struct mg_context *start_webserver()
{
    char port_str[11];
    snprintf(port_str, sizeof(port_str), "%d%s", port, ssl ? "s" : "");

    const char *options[] = {
        "listening_ports",
        port_str,
        (ssl ? "ssl_certificate" : 0),
        "server.pem",
        0};

    struct mg_context *ctx = mg_start(NULL, NULL, options);

#if defined(BP3_TELCO_SUPPORT)
    mg_set_request_handler(ctx, "/ProductType", web_get_product_type_handler, 0);
    mg_set_request_handler(ctx, "/ProvisioningBlob", web_get_provisioning_blob_handler, 0);
    mg_set_request_handler(ctx, "/File", web_post_bp3_handler, 0);
    mg_set_request_handler(ctx, "/Status", web_get_status_handler, 0);
    mg_set_request_handler(ctx, "/Log", web_get_log_handler, 0);
    mg_set_request_handler(ctx, "/Bin", web_get_bp3_handler, 0);
    mg_set_request_handler(ctx, "/Commit", web_post_commit_handler, 0);
#else // #if defined(BP3_TELCO_SUPPORT)
    mg_set_request_handler(ctx, "/dd.xml", request_handler, 0);
    mg_set_request_handler(ctx, "/Chip", web_chip_info_handler, 0);
    mg_set_request_handler(ctx, "/Id", web_otp_id_handler, 0);
    mg_set_request_handler(ctx, "/Token", web_get_token_handler, 0);
    mg_set_request_handler(ctx, "/File", web_post_bp3_handler, 0);
    mg_set_request_handler(ctx, "/Log", web_get_log_handler, 0);
    mg_set_request_handler(ctx, "/Bin", web_get_bp3_handler, 0);
    mg_set_request_handler(ctx, "/Status", web_get_status_handler, 0);
    mg_set_request_handler(ctx, "/Features", web_get_features_handler, 0);
    mg_set_request_handler(ctx, "/State", web_get_state_handler, 0);
    mg_set_request_handler(ctx, "/Commit", web_post_commit_handler, 0);
#endif // #if defined(BP3_TELCO_SUPPORT)

    return ctx;
}

static void *ssdpProc(void *args UNUSED_PARAM) {
  char buf[21], model[21];
  buf[snprintf(buf, sizeof(buf), "BP3 %X", chipProdID)] = '\0';
  model[snprintf(model, sizeof(buf), "BP3 %X", securityCode)] = '\0';
  uuid_t uu;
  uint32_t x;
  x = bswap_32(securityCode >> 12);
  memcpy(uu, &x, 4);
  x = bswap_32(chipProdID & 0xFFFFFF00); // assume 8 revision bits
  memcpy(uu + 4, &x, 4);
  x = bswap_32(otpIdHi);
  memcpy(uu + 8, &x, 4);
  x = bswap_32(otpIdLo);
  memcpy(uu + 12, &x, 4);
  char usn[37];
  memset(usn, 0, sizeof(usn));
  uuid_unparse(uu, usn, sizeof(usn));
  memcpy(usn, "bp30", 4); // last digit is version number
  struct mg_context *ctx = start_webserver();
  run_ssdp(port, buf, model, usn);
  mg_stop(ctx);
  mg_exit_library();
  printf("\nWeb server exited\n");
  return NULL;
}

static int run( int argc, char **argv  )
{
  int result;
  char addr_str[NI_MAXHOST] = "::";
  int opt;

  while ((opt = getopt(argc, argv, "A:P:S")) != -1) {
    switch (opt) {
    case 'A':
      snprintf(addr_str, sizeof(addr_str), "%s", optarg);
      addr_str[NI_MAXHOST - 1] = '\0';
      break;
    case 'P':
      port = atoi(optarg);
      if (port == 443) ssl = 1;
      break;
    case 'S':
      ssl = 1;
      break;
    }
  }

  if (strcmp(addr_str, "::") == 0)
    get_local_address();
  else
    snprintf(ip_addr, sizeof(ip_addr), "%.15s", addr_str);

  result = pthread_create(&ssdpThread, NULL, ssdpProc, &quit);
  if (result != 0) {
    printf("Can't create thread :[%s]", strerror(result));
    return result;
  }
  return 0;
}

int start_bp3_host( int argc, char **argv ) {
#if defined BP3_TA_FEATURE_READ_SUPPORT
  uint8_t  featureList[24]; // ptr to audio, video0, video1, host, sage
  uint32_t featureListSize = 24;
  uint32_t bondOption;
  bool     provisioned;

  int rc = BP3_SEC_HAL_GetChipInfo(
      (uint8_t *)featureList,
      featureListSize,
      &chipProdID,
      &securityCode,
      &bondOption,
      &provisioned);
  if (rc) {
    featureListSize = 20; // old TA supports only 20 bytes
    rc = BP3_SEC_HAL_GetChipInfo(
        (uint8_t *)featureList,
        featureListSize,
        &chipProdID,
        &securityCode,
        &bondOption,
        &provisioned);
    if (rc) {
      perror("Unable to read chip information in bp3_get_chip_info");
      return rc;
    }
  }
#else
#error *** To read chip id and security code, BP3_TA_FEATURE_READ_SUPPORT must be defined. ***
#endif
  securityCode &= 0x03FFC000;

#ifdef BP3_TA_FEATURE_READ_SUPPORT
  rc = BP3_SEC_HAL_GetOtpId(&otpIdHi, &otpIdLo);
  if (rc) {
    perror("bp3_get_otp_id");
    return rc;
  }
#else
  NEXUS_Platform_ReadRegister(BCHP_BSP_GLB_CONTROL_v_PubOtpUniqueID_hi, &otpIdHi);
  NEXUS_Platform_ReadRegister(BCHP_BSP_GLB_CONTROL_v_PubOtpUniqueID_lo, &otpIdLo);
#endif

  return run(argc, argv);
}

int bp3_host( int argc, char **argv )
{
  signal(SIGINT, handle_sigint);
  int rc = start_bp3_host(argc, argv);
  if (ssdpThread)
    pthread_join(ssdpThread, NULL);
  return rc;
}

void stop_bp3_host() {
  quit = 1;
  if (ssdpThread)
    pthread_join(ssdpThread, NULL);
}
