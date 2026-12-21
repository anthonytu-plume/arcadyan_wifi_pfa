/***********************************************************************
 <:copyright-BRCM:2020:proprietary:voice

    Copyright (c) 2020 Broadcom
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
 ************************************************************************/

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <bcm_zbus_intf.h>
#include <libubus.h>
#include <libubox/md5.h>
#include <libubox/uloop.h>
#include <libubox/blobmsg_json.h>
#include <uci.h>

#include "bdk.h"
#include "bdk_dbus.h"
#include "bcm_ulog.h"
#include "cms.h"
#include "cms_mem.h"
#include "cms_util.h"
#include "cms_log.h"
#include "cms_strconv.h"
#include "cms_obj.h"
#include "ucimdm_mapping.h"
#include "uci_intf.h"
#include "bcm_generic_hal_utils.h"

/* global define */
#define MATCH_PARAM_MAX_SIZE     16
#define BUS_NOTIFICATION_TIMEOUT 2000
#define MDM_SYNC_TIMEOUT         500

/* md5 checking */
char   configMd5Sum[16] = {0};

/* main uci_mdm mapping table */
struct voice_info *g_metadata = NULL;

/* ubus related */
extern struct ubus_context *bus_context;
static struct uloop_timeout timeout;
static struct ubus_object openwrt_voice_agent_object;

/* openwrt object id */
static uint32_t voice_md_obj_id;
static uint32_t procd_obj_id;
static struct ubus_subscriber procd_subscriber;
extern struct uci_context *uci_ctx; /* uci_ctx is defined in zbus implementation */

/* policy to parse sync request */
static const struct blobmsg_policy voice_method_sync_policy[1] = {
    [0] = { .name = "from", .type = BLOBMSG_TYPE_STRING },
};

/* policy to parse init request */
static const struct blobmsg_policy voice_method_init_policy[1] = {
    [0] = { .name = "from", .type = BLOBMSG_TYPE_STRING },
};

//policy for parse loglevel request
static const struct blobmsg_policy voice_method_loglevel_policy[1] = {
    [0]    = { .name = "level", .type = BLOBMSG_TYPE_INT32 },
};

/* policy to parse procd event */
enum {
    NOTIFY_EVENT_CONFIG,
    __NOTIFY_EVENT_MAX
};

static const struct blobmsg_policy notify_event_policy[__NOTIFY_EVENT_MAX] = {
    [NOTIFY_EVENT_CONFIG] = { .name = "config", .type = BLOBMSG_TYPE_STRING },
};

/* policy to parse mdm change notification this could be changed in
 * the future if mdm change notification API changes.
 */
enum {
    BUS_NOTIFY_EVENT_TYPE,
    BUS_NOTIFY_EVENT_EID,
    BUS_NOTIFY_EVENT_STRDATA,
    __BUS_NOTIFY_EVENT_MAX
};

//policy for notifyEvent which invoke by BDK sys_dir
static const struct blobmsg_policy voice_md_notify_policy[__BUS_NOTIFY_EVENT_MAX] = {
    [BUS_NOTIFY_EVENT_TYPE]    = { .name = "eventType", .type = BLOBMSG_TYPE_INT32 },
    [BUS_NOTIFY_EVENT_EID]     = { .name = "eid", .type = BLOBMSG_TYPE_INT32 },
    [BUS_NOTIFY_EVENT_STRDATA] = { .name = "strData", .type = BLOBMSG_TYPE_STRING },
};

/* function define, used for next method array */
static int voice_md_notify_handler(struct ubus_context *ubus_ctx,
        struct ubus_object *obj, struct ubus_request_data *req,
        const char *method, struct blob_attr *msg);

static int voice_agent_sync_handler(struct ubus_context *ubus_ctx,
        struct ubus_object *obj, struct ubus_request_data *req,
        const char *method, struct blob_attr *msg);

static int voice_agent_init_handler(struct ubus_context *ubus_ctx,
        struct ubus_object *obj, struct ubus_request_data *req,
        const char *method, struct blob_attr *msg);

static int voice_agent_loglevel_handler(struct ubus_context *ubus_ctx,
        struct ubus_object *obj, struct ubus_request_data *req,
        const char *method, struct blob_attr *msg);

static void unsubscribe_to_procd(struct ubus_context *ubus_ctx);

/* ubus method interface that voice_agent provides, for voice_md to
 * notify mdm change, this interface might change in future design
 */
static const struct ubus_method openwrt_voice_agent_methods[] = {
    UBUS_METHOD("notifyEvent", voice_md_notify_handler, voice_md_notify_policy),
    UBUS_METHOD("init", voice_agent_init_handler, voice_method_init_policy),
    UBUS_METHOD("sync", voice_agent_sync_handler, voice_method_sync_policy),
    UBUS_METHOD("loglevel", voice_agent_loglevel_handler, voice_method_loglevel_policy),
};

static struct ubus_object_type openwrt_voice_agent_object_type =
UBUS_OBJECT_TYPE("openwrt_voice_agent", openwrt_voice_agent_methods);

/* voice agent ubus object */
static struct ubus_object openwrt_voice_agent_object = {
    .name = WRT_VOIPAGT_BUS_NAME,
    .type = &openwrt_voice_agent_object_type,
    .methods = openwrt_voice_agent_methods,
    .n_methods = ARRAY_SIZE(openwrt_voice_agent_methods),
};

/* uci configuration helper functions and structure instance */
extern const char *cur_section_ref;
extern void print_option(struct uci_option *o);
extern void uci_reset_typelist(void);

/* TR104v2 parameter path convertion function prototypes */
static BcmRet convert_fullpath_to_generic_fullpath(char *fullpath, char *out);
static BcmRet convert_fullpath_to_obj_fullpath(const char *fullpath, char *out);
static int get_metadata_altNotify(char **fullpathArray[]);

static void voiceUciChanged(char *pkg_name);

/* function:
 *      free the memory in GenericParamInfo structure
 *
 * input: array: GenericParamInfo array
 *        num:   array item counter
 */
static void freeGenericParamInfo(BcmGenericParamInfo **array, UINT32 num)
{
   BcmGenericParamInfo *a;
   UINT32 i;

   if (array == NULL || num <= 0)
      return;

   a = *array;
   if (a == NULL)
      return;

   /* FREE_BUF_AND_NULL_PTR macro can deal with NULL pointer */
   for (i=0; i < num; i++)
   {
      CMSMEM_FREE_BUF_AND_NULL_PTR(a[i].fullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(a[i].type);
      CMSMEM_FREE_BUF_AND_NULL_PTR(a[i].value);
      CMSMEM_FREE_BUF_AND_NULL_PTR(a[i].profile);
   }

   // Free the array buffer and set to NULL.
   CMSMEM_FREE_BUF_AND_NULL_PTR(*array);
   return;
}

/*
 * function:
 *      duplicate single GenericParamInfo structure, memory allocate
 *      here need to be freed by calling freeGenericParamInfo()
 */
static BcmGenericParamInfo *dupGenericParamInfo(BcmGenericParamInfo *in)
{
    BcmGenericParamInfo *out;

    if (in == NULL)
        return NULL;

    out = cmsMem_alloc(sizeof(BcmGenericParamInfo), ALLOC_ZEROIZE);
    if (out == NULL)
    {
        bcmuLog_error("memory allocation failed");
        return NULL;
    }

    out->fullpath = cmsMem_strdup(in->fullpath);
    out->type     = cmsMem_strdup(in->type);
    out->value    = cmsMem_strdup(in->value);
    out->profile  = cmsMem_strdup(in->profile);

    return out;
}

/*
 * function:
 *      go through uci_mdm_mapping_table to convert uci name&value
 *      pair into mdm name, value and type string
 *
 * input: in: uci option name string
 *        vin: uci option value string
 *        pout: mdm fullpath string ( output )
 *        vout: mdm value string   ( output )
 *        type: mdm parameter type ( output )
 *        num:  total mdm parameters matched (in/output)
 *
 * return: BCMRET_SUCCESS
 *         BCMRET_INTERNAL_ERROR
 *
 */
static BcmRet
traverse_uci_mdm_table(struct uci_mdm_mapping_table *table, int size,
        char *in, char *vin, char **pout, char **vout, char **type, int *num)
{
    BcmRet ret;
    char tmp[1024];
    int  k, buf_size;

    if( table == NULL || in == NULL || vin == NULL || pout == NULL ||
            vout == NULL || type == NULL || size <= 0 || num == NULL)
    {
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* initialized */
    buf_size = *num;
    *num = 0;
    k=0;

    /* lookup uci_mdm_table to find the corresponding mdm path */
    for( int i = 0; i < size; i++)
    {
        if(!cmsUtl_strcasecmp( table[i].uci_path, in ))
        {
            /* TODO: we should check the paramInfo value first, if the
             * value changed, we fill in the paraminfo, otherwise we
             * left it empty...
             *
             * by only filling mdm parameter list for the changed
             * uci options, not whole uci_mdm table, this will reduce
             * ubus message size and voice_md will process faster.
             */
            pout[k] = table[i].mdm_path_value->fullpath;
            type[k] = table[i].mdm_path_value->type;

            memset( tmp, 0, sizeof(tmp));
            ret = convert_fullpath_to_generic_fullpath(pout[k], tmp);
            if( ret != BCMRET_SUCCESS )
            {
                bcmuLog_error("can't convert %s to obj path", pout[k]);
                pout[k] = NULL;
                type[k] = NULL;
                return ret;
            }

            /* now lookup the convertion table to find value
             * convertion function
             */
            for (int j = 0 ; j < uci_mdmparam_mapping_table_size ; j++)
            {
                /* lookup table to find mdm parameter fullpath */
                if( !cmsUtl_strcasecmp((PV(j)).obj_path_fmt, tmp ))
                {
                    /* found convertion function */
                    if( (UV(j)).uciCnvt_fn )
                    {
                        memset( tmp, 0, sizeof( tmp ));
                        (UV(j)).uciCnvt_fn( 0, vin, tmp );
                        REPLACE_STRING_IF_NOT_EQUAL( table[i].mdm_path_value->value, tmp );
                    }
                    else /* no convertion function */
                    {
                        /* copy uci value directly into mdm value */
                        REPLACE_STRING_IF_NOT_EQUAL( table[i].mdm_path_value->value, vin );
                    }

                }
            }

            vout[k] = table[i].mdm_path_value->value;
            k++;
        }

        /* there might be more than one match in table, continue
         * searching
         */
        if( k < buf_size )
        {
            continue;
        }
        else /* reach the limit */
        {
            break;
        }
    }

    if( k > 0 )
    {
        *num = k;
        return BCMRET_SUCCESS;
    }

    return BCMRET_INTERNAL_ERROR;
}

/* subscribe sys_dir service key/value update notificaiton
 *
 * input: int sub: 1 subscribe to the notification
 *                 0 unsubscribe to the notification
 */

void subAltNotification(int sub)
{
    const char key[] = "voice";
    const char notification[] = "MDM_ALT_NOTIFICATION";
    const char comp[] = BDK_APP_WRTVOIPAGT;

    char msgBuf[sizeof(CmsMsgHeader)+sizeof(PubSubKeyValueMsgBody)]={0};
    CmsMsgHeader *msgHdr = (CmsMsgHeader *) msgBuf;
    PubSubKeyValueMsgBody *keyBody = (PubSubKeyValueMsgBody *) (msgHdr+1);
    BcmRet ret;
    CmsMsgHeader *msgResp=NULL;

    bcmuLog_debug("Entered ==>");

    msgHdr->src = 0;
    msgHdr->dst = EID_SYS_DIRECTORY;
    msgHdr->type = (sub?CMS_MSG_SUBSCRIBE_EVENT:CMS_MSG_UNSUBSCRIBE_EVENT);
    msgHdr->wordData = PUBSUB_EVENT_KEY_VALUE;
    msgHdr->flags_request = 1;
    msgHdr->dataLength = sizeof(PubSubKeyValueMsgBody);

    snprintf(keyBody->key, sizeof(keyBody->key), "%s:%s", notification, key);

    ret = zbus_out_subscribeEvent(comp, msgHdr, &msgResp);
    if (ret == BCMRET_SUCCESS)
    {
        bcmuLog_debug("zbus_out_subscribeEvent successful.");
        CMSMEM_FREE_BUF_AND_NULL_PTR(msgResp);
    }
    else
    {
        bcmuLog_error("subscribeEvent failed, ret=%d", ret);
    }

    return;
}

/*
 * function:
 *      set MDM parameter altNotify attributes
 *
 */
int setVoiceNotifyAttributes(void)
{
   int ret = 0;
   BcmGenericParamAttr *paramInfoSetArray = NULL;
   BcmGenericParamAttr *paramInfoGetArray = NULL;
   char **fullpathArray = NULL;
   uint32_t numSetParamAttr = 0, numGetParamAttr = 0;
   ZbusAddr destAddr = { .busName = "com.broadcom.voice_md" };

   bcmuLog_debug("Entered ==>>");

   /* get parameter list which need alt_notification */
   numSetParamAttr = get_metadata_altNotify(&fullpathArray);

   if( numSetParamAttr > 0  && fullpathArray != NULL)
   {
      int i, j;

      /* get exist parameter attributes, the parameter path is stored
       * in fullpathArray
       */
      ret = zbus_out_getParameterAttributes(&destAddr, (const char**)fullpathArray, numSetParamAttr,
              TRUE, OGF_NO_VALUE_UPDATE|OGF_LOCAL_MDM_ONLY, &paramInfoGetArray, &numGetParamAttr);

      /* free fullpathArray memory */
      cmsMem_free(fullpathArray);

      if(BCMRET_SUCCESS == ret && numGetParamAttr > 0 )
      {
          /* the number of getAttr should be equal or less than setAttr number */
          paramInfoSetArray = cmsMem_alloc(numGetParamAttr * sizeof(BcmGenericParamAttr), ALLOC_ZEROIZE);

          /* construct setParamAttrArray based on getParamAttrArray */
          for (i = 0, j = 0 ; i < numGetParamAttr; i++)
          {
              if( !paramInfoGetArray[i].altNotif && /* altNotif is not set */
                   paramInfoGetArray[i].fullpath ) /* fullpath is valid */
              {
                  /* make copy of fullpath */
                  paramInfoSetArray[j].fullpath = cmsMem_strdup(paramInfoGetArray[i].fullpath);
                  paramInfoSetArray[j].setAccess = 0;  /* not update Access attribute */
                  paramInfoSetArray[j].access = paramInfoGetArray[i].access;
                  paramInfoSetArray[j].setNotif = 0;   /* not update TR69 notify attribute */
                  paramInfoSetArray[j].notif = paramInfoGetArray[i].notif;
                  paramInfoSetArray[j].setAltNotif =1; /* update AltNotify attribute */
                  paramInfoSetArray[j].altNotif = 1;   /* new value of AltNotify */
                  paramInfoSetArray[j].clearAltNotifValue =  1; /* clear AltNotifyValue */
                  j++;
              }
          }

          /* don't need getParamAttrArray any more, free memory */
          cmsUtl_freeParamAttrArray(&paramInfoGetArray, numGetParamAttr);

          if( j  >  0 )
          {
              /* only send request when altNotify not set */
              ret = zbus_out_setParameterAttributes(&destAddr, paramInfoSetArray, j, OSF_NORMAL_SET);
              if(BCMRET_SUCCESS != ret)
              {
                  bcmuLog_error("zbus_out_setParameterAttributes failed.");
              }
              else
              {
                  bcmuLog_debug("zbus_out_setParameterAttributes successful.");
              }
          }
          else
          {
              bcmuLog_notice("all parameter altNotify have been set already");
          }

          cmsUtl_freeParamAttrArray(&paramInfoSetArray, numSetParamAttr);
      }
   }

   return ret;
}

/*
 * function:
 *      handler to handle init request from FSE/APIOSD,
 *
 */
static int voice_agent_init_handler(struct ubus_context *ubus_ctx,
        struct ubus_object *obj, struct ubus_request_data *req,
        const char *method, struct blob_attr *msg)
{
    int ret = 0;
    char *from;
    struct blob_buf blobBuffer = {};
    /*Input parameter policy:
     *  [0] = { .name = "from", .type = BLOBMSG_TYPE_STRING },
     */
    struct blob_attr *tb[1] = {0};

    bcmuLog_notice("Received '%s' request\n", method);

    if (!msg) {
        bcmuLog_error("Received NULL message buffer\n");
        return -1;
    }

    ret = blobmsg_parse(voice_method_init_policy, 1, tb, blobmsg_data(msg), blobmsg_data_len(msg));
    if (ret || !tb[0])
    {
        bcmuLog_error("invalid argument\n");
        return -1;
    }

    from = blobmsg_get_string(tb[0]);

    bcmuLog_debug("from: %s", from);

    if(!cmsUtl_strcasecmp(from, "apiosd"))
    {
        /* remove event subscription from sysdir service */
        subAltNotification(0);
        /* mdm sync requests delay */
        unsubscribe_to_procd(ubus_ctx);
        ret = CMSRET_SUCCESS;
    }

    blob_buf_init(&blobBuffer, 0);
    blobmsg_add_u32(&blobBuffer, "result", ret);

    ubus_send_reply(ubus_ctx, req, blobBuffer.head);

    blob_buf_free(&blobBuffer);

    bcmuLog_debug("Exit");
    return 0;
}

/*
 * function:
 *      handler to handle sync request from FSE/APIOSD,
 *
 */
static int voice_agent_sync_handler(struct ubus_context *ubus_ctx, struct ubus_object *obj,
        struct ubus_request_data *req,
        const char *method, struct blob_attr *msg)
{
    int ret = 0;
    char *from;
    struct blob_buf blobBuffer = {};
    /*Input parameter policy:
     *  [0] = { .name = "from", .type = BLOBMSG_TYPE_STRING },
     */
    struct blob_attr *tb[1] = {0};

    bcmuLog_notice("Received '%s' request\n", method);

    if (!msg) {
        bcmuLog_error("Received NULL message buffer\n");
        return -1;
    }

    ret = blobmsg_parse(voice_method_sync_policy, 1, tb, blobmsg_data(msg), blobmsg_data_len(msg));
    if (ret || !tb[0])
    {
        bcmuLog_error("invalid argument\n");
        return -1;
    }

    from = blobmsg_get_string(tb[0]);

    bcmuLog_debug("from: %s", from);

    if(!cmsUtl_strcasecmp(from, "uci"))
    {
        voiceUciChanged("voice");
        ret = CMSRET_SUCCESS;
    }
    else if(!cmsUtl_strcasecmp(from, "mdm"))
    {
        /* mdm sync requests delay */
        uloop_timeout_set(&timeout, MDM_SYNC_TIMEOUT);
        ret = CMSRET_SUCCESS;
    }
    else
    {
        ret = CMSRET_INVALID_ARGUMENTS;
    }

    blob_buf_init(&blobBuffer, 0);
    blobmsg_add_u32(&blobBuffer, "result", ret);

    ubus_send_reply(ubus_ctx, req, blobBuffer.head);

    blob_buf_free(&blobBuffer);

    bcmuLog_debug("Exit");
    return 0;
}

/*
 * function:
 *      handler to handle loglevel setting request
 *
 */
static int voice_agent_loglevel_handler(struct ubus_context *ubus_ctx, struct ubus_object *obj,
        struct ubus_request_data *req,
        const char *method, struct blob_attr *msg)
{
    int         ret = 0;
    uint32_t    level;
    struct blob_buf blobBuffer = {};
    /*Input parameter policy:
     *  [0] = { .name = "level", .type = BLOBMSG_TYPE_INT32 },
     */
    struct blob_attr *tb[1] = {0};

    bcmuLog_notice("Received '%s' request\n", method);

    if (!msg) {
        bcmuLog_error("Received NULL message buffer\n");
        return -1;
    }

    ret = blobmsg_parse(voice_method_loglevel_policy, 1, tb, blobmsg_data(msg), blobmsg_data_len(msg));
    if (ret || !tb[0])
    {
        ret=CMSRET_INVALID_ARGUMENTS;
        goto exit;
    }

    level = blobmsg_get_u32(tb[0]);

    switch(level)
    {
        case BCMULOG_LEVEL_ERR:
        case BCMULOG_LEVEL_NOTICE:
        case BCMULOG_LEVEL_DEBUG:
        {
            bcmuLog_setLevel(level);
            bcmuLog_debug("set loglevel: %d", level);
            ret = CMSRET_SUCCESS;
            break;
        }
        default:
        {
            bcmuLog_error("valid loglevel: error-3, notice-5, debug-7\n");
            ret=CMSRET_INVALID_ARGUMENTS;
        }
    }

exit:

    blob_buf_init(&blobBuffer, 0);
    blobmsg_add_u32(&blobBuffer, "result", ret);
    ubus_send_reply(ubus_ctx, req, blobBuffer.head);

    blob_buf_free(&blobBuffer);

    return 0;
}

/*
 * function:
 *      handler to handle mdm change event,
 */
static int voice_md_notify_handler(struct ubus_context *ubus_ctx, struct ubus_object *obj,
        struct ubus_request_data *req,
        const char *method, struct blob_attr *msg)
{
    int ret = 0;
    uint32_t eventType;
    uint32_t eid;
    char *eventPayload;
    /*Input parameter policy:
     *  [BUS_NOTIFY_EVENT_TYPE]    = { .name = "eventType", .type = BLOBMSG_TYPE_INT32 },
     *  [BUS_NOTIFY_EVENT_EID]     = { .name = "eid", .type = BLOBMSG_TYPE_INT32 },
     *  [BUS_NOTIFY_EVENT_STRDATA] = { .name = "strData", .type = BLOBMSG_TYPE_STRING },
     */
    struct blob_attr *tb[__BUS_NOTIFY_EVENT_MAX] = {0};

    bcmuLog_notice("Received notification '%s'\n", method);

    if (!msg) {
        bcmuLog_error("Received NULL message buffer\n");
        return -1;
    }

    ret = blobmsg_parse(voice_md_notify_policy, __BUS_NOTIFY_EVENT_MAX, tb, blobmsg_data(msg), blobmsg_data_len(msg));
    if (ret != 0)
    {
        bcmuLog_error("blobmsg_parse failed with return code %d\n", ret);
        return -1;
    }

    /* Check: Verify ALL required attributes exist before accessing them */
    if (!tb[BUS_NOTIFY_EVENT_TYPE] || !tb[BUS_NOTIFY_EVENT_EID] || !tb[BUS_NOTIFY_EVENT_STRDATA]) {
        bcmuLog_error("Missing required attributes in ubus message\n");
        return -1;
    }

    /* extraction */
    eventType    = blobmsg_get_u32(tb[BUS_NOTIFY_EVENT_TYPE]);
    eid          = blobmsg_get_u32(tb[BUS_NOTIFY_EVENT_EID]);
    eventPayload = blobmsg_get_string(tb[BUS_NOTIFY_EVENT_STRDATA]);

    bcmuLog_debug("type: %u. eid: %u. payload: %s", eventType, eid, eventPayload);

    if(eventType == PUBSUB_EVENT_KEY_VALUE)
    {
        /* KEY_VALUE event we are interested in */
        if(!cmsUtl_strncmp (eventPayload, PUBSUB_KEY_MDM_ALT_NOTIFICATION_PREFIX,
                    strlen(PUBSUB_KEY_MDM_ALT_NOTIFICATION_PREFIX)))
        {
            uloop_timeout_set(&timeout, BUS_NOTIFICATION_TIMEOUT);
        }
    }

    bcmuLog_debug("Exit");
    return 0;
}

/* function:
 *      get parameters fullpath which requires altnotify attributes
 *
 *      return: number of parameter
 *              0/-1  error
 */
static int get_metadata_altNotify(char **fullpathArray[])
{
    int i, j = 0;
    char **pathArray = NULL;

    bcmuLog_debug("Entered ==>>");

    if( g_metadata == NULL )
    {
        bcmuLog_error("metadata structure is empty!");
        return -1;
    }

    if( g_metadata->numParams > 0 )
    {
        /* allocate memory for pointer array */
        pathArray = (char **)cmsMem_alloc((sizeof(char *)*g_metadata->numParams), ALLOC_ZEROIZE);
        if( pathArray == NULL)
        {
            bcmuLog_error("memory allocation failed!");
            return -1;
        }

        for( i = 0; i < g_metadata->numParams; i++ )
        {
            /* altNotifyFlag */
            if( g_metadata->uci_mdm_table[i].altNotifyFlag  &&
                g_metadata->uci_mdm_table[i].mdm_path_value->fullpath != NULL)
            {
                pathArray[j] = g_metadata->uci_mdm_table[i].mdm_path_value->fullpath;
                j++;
            }
        }

        if( j > 0 )
        {
            *fullpathArray = pathArray;
        }
        else
        {
            *fullpathArray = NULL;
            cmsMem_free( pathArray );
        }
    }

    return j;
}

/* function:
 *      debug function to dump the g_metadata structure content
 */
static int metadata_dump(void)
{
    int i;
    if( g_metadata == NULL)
        return -1;

    bcmuLog_debug("======metadata======");
    bcmuLog_debug("numVoiceService = %d", g_metadata->numVoiceService );
    bcmuLog_debug("numVoipProfile  = %d", g_metadata->numVoipProfile );
    bcmuLog_debug("numCodecProfile = %d", g_metadata->numCodecProfile );
    bcmuLog_debug("numSipNetwork   = %d", g_metadata->numSipNetwork);
    bcmuLog_debug("numSipClient    = %d", g_metadata->numSipClient);
    bcmuLog_debug("numParams       = %d", g_metadata->numParams);
    bcmuLog_debug("numCodec        = %d", g_metadata->numCodec);
    bcmuLog_debug("table size      = %d", g_metadata->uci_mdm_table_size);

    if( g_metadata->numParams > 0 )
    {
        for( i = 0 ; i < g_metadata->numParams; i++ )
        {
            bcmuLog_debug("=====[%d]=====", i);
            bcmuLog_debug("uci path: %s",
                    g_metadata->uci_mdm_table[i].uci_path);
            bcmuLog_debug("   value: %s",
                    g_metadata->uci_mdm_table[i].uci_value);
            if(g_metadata->uci_mdm_table[i].mdm_path_value != NULL)
            {
                bcmuLog_debug("mdm path: %s",
                        g_metadata->uci_mdm_table[i].mdm_path_value->fullpath);
                bcmuLog_debug("   value: %s",
                        g_metadata->uci_mdm_table[i].mdm_path_value->value);
            }

            /* altNotifyFlag */
            bcmuLog_debug("altNoitfy: %d",
                    g_metadata->uci_mdm_table[i].altNotifyFlag);
        }
    }

    if( g_metadata->numCodec > 0 )
    {
        for( i = 0 ; i < g_metadata->numCodec; i++ )
        {
            bcmuLog_debug("=====[%d]=====", i);
            bcmuLog_debug("uci codec name: %s",
                    g_metadata->codec_table[i].uci_codec_name);
            bcmuLog_debug("mdm codec path: %s",
                    g_metadata->codec_table[i].mdm_codec_fullpath);
            bcmuLog_debug("mdm codec prof path: %s",
                    g_metadata->codec_table[i].mdm_codecprofile_fullpath);
        }
    }

    return 0;
}

/*
 * function: metadata_free()
 *
 * clean up the metadata structure, free memory allocated
 *
 * return: -1 failed
 *          0 success
 */
static int metadata_free(void)
{
    int ret = 0;

    if( g_metadata == NULL)
        return ret;

    bcmuLog_debug("free metadata");
    /* cleanup VoiceService full path */
    if( g_metadata->voiceServiceFullpath != NULL)
    {
        CMSMEM_FREE_BUF_AND_NULL_PTR(g_metadata->voiceServiceFullpath);
    }

    /* cleanup all remote objects count */
    g_metadata->numVoiceService = 0;
    g_metadata->numVoipProfile = 0;
    g_metadata->numCodecProfile = 0;
    g_metadata->numSipNetwork = 0;
    g_metadata->numSipClient = 0;

    /* cleanup uci mdm mapping table */
    if( g_metadata->uci_mdm_table != NULL)
    {
        for( int i = 0; i < g_metadata->numParams; i++ )
        {
            CMSMEM_FREE_BUF_AND_NULL_PTR( g_metadata->uci_mdm_table[i].uci_path );
            CMSMEM_FREE_BUF_AND_NULL_PTR( g_metadata->uci_mdm_table[i].uci_value );
            freeGenericParamInfo( &(g_metadata->uci_mdm_table[i].mdm_path_value), 1 );
        }

        CMSMEM_FREE_BUF_AND_NULL_PTR( g_metadata->uci_mdm_table );
        g_metadata->uci_mdm_table_size = 0;
    }
    g_metadata->numParams = 0;

    /* cleanup codec mapping table */
    if( g_metadata->numCodec > 0 )
    {
        for( int i = 0; i < g_metadata->numCodec; i++ )
        {
            CMSMEM_FREE_BUF_AND_NULL_PTR( g_metadata->codec_table[i].uci_codec_name );
            CMSMEM_FREE_BUF_AND_NULL_PTR( g_metadata->codec_table[i].mdm_codecprofile_fullpath );
            CMSMEM_FREE_BUF_AND_NULL_PTR( g_metadata->codec_table[i].mdm_codec_fullpath );
        }

        CMSMEM_FREE_BUF_AND_NULL_PTR( g_metadata->codec_table );
        g_metadata->numCodec = 0;
    }

    /* free metadata memory */
    CMSMEM_FREE_BUF_AND_NULL_PTR(g_metadata);

    return ret;
}

/*
 * function convert_fullpath_to_obj_fullpath()
 *
 * input: fullpath: TR104v2 parameter fullpath
 *         out:     TR104v2 object fullpath ( no dot at end )
 *
 * return: BCMRET_SUCCESS
 *
 * used to convert parameter fullpath to object fullpath (without dot)
 * for example:
 *  parameter fullpath: "Device.Services.VoiceService.1.Capabilities.Codec.7.Codec"
 *  codec obj fullpath: "Device.Services.VoiceService.1.Capabilities.Codec.7"
 *
 *  beware these is no dot at the end.
 *
 */
static BcmRet convert_fullpath_to_obj_fullpath(const char *fullpath, char *out)
{
    UINT32 fullpathLen;

    if( fullpath == NULL || out == NULL )
        return BCMRET_INTERNAL_ERROR;

    fullpathLen = cmsUtl_strlen(fullpath);
    if (fullpathLen == 0)
    {
        bcmuLog_error("NULL or zero length fullpath");
        return BCMRET_INTERNAL_ERROR;
    }

    cmsUtl_strcpy( out, fullpath );

    /*
     * worst case is in the full path, instance numbers have only a single digit,
     * i.e. .1. while the generic path needs a .{i}. for each instance number, so
     * genericPathLen is (MAX_MDM_INSTANCE_DEPTH * 2) bytes longer than fullpathLen
     * plus 1 for the NULL.
     */
    if (fullpath[fullpathLen - 1] != '.')
    {
        UBOOL8 allDigits=TRUE;

        /*
         * This fullpath can be either a parameter, e.g.
         * LanDevice.1.LanEthernetInterfaceConfig.Enabled
         * or a fullpath to an object instance generated by
         * cmsMdm_pathDescriptorToFullPathNoEndDot(), e.g.
         * LanDevice.1.LanEthernetInterfaceConfig.156
         */
        fullpathLen--;
        while ((fullpathLen != 0) && (fullpath[fullpathLen] != '.'))
        {
            if (!isdigit(fullpath[fullpathLen]))
            {
                allDigits = FALSE;
            }
            fullpathLen--;
        }

        if (fullpathLen == 0)
        {
            bcmuLog_error("invalid fullpath %s", fullpath);
            return BCMRET_INTERNAL_ERROR;
        }

        if (allDigits)
        {
            /* the last component of the fullpath was all digits, so it must be
             * an instance number.
             */
            return BCMRET_SUCCESS;
        }
        else /* last part is parameter name */
        {
            out[fullpathLen] = 0;
        }
    }
    else /* if the last character is '.'  */
    {
        out[fullpathLen-1] = 0;
    }

    return BCMRET_SUCCESS;
}

/*
 * function convert_fullpath_to_generic_fullpath()
 *
 *      used to convert any fullpath to generic TR104 fullpath (with
 *      or without dot)
 *
 *      for example:
 *
 *  parameter fullpath: "Device.Services.VoiceService.1.Capabilities.Codec.7.Codec"
 *  generic fullpath: "Device.Services.VoiceService.{i}.Capabilities.Codec.{i}.Codec"
 *
 *  object fullpath: "Device.Services.VoiceService.1.Capabilities.Codec.7"
 *  generic fullpath: "Device.Services.VoiceService.{i}.Capabilities.Codec.{i}."
 *
 * input: fullpath: TR104v2 fullpath (parameter or object)
 *        out:      TR104v2 generic fullpath
 *
 * return: BCMRET_SUCCESS
 *
 */
static BcmRet convert_fullpath_to_generic_fullpath(char *fullpath, char *out)
{
    char *genericStr;
    const char *paramName = NULL;
    UINT32 fullpathLen, genericPathLen, i=0, j=0;

    if( fullpath == NULL || out == NULL)
    {
        bcmuLog_error("NULL pointer");
        return BCMRET_INVALID_ARGUMENTS;
    }

    fullpathLen = cmsUtl_strlen(fullpath);
    if (fullpathLen == 0)
    {
        bcmuLog_error("zero length fullpath");
        return BCMRET_INVALID_ARGUMENTS;
    }

    /*
     * worst case is in the full path, instance numbers have only a single digit,
     * i.e. .1. while the generic path needs a .{i}. for each instance number, so
     * genericPathLen is (MAX_MDM_INSTANCE_DEPTH * 2) bytes longer than fullpathLen
     * plus 1 for the NULL.
     */
    genericPathLen = fullpathLen + (MAX_MDM_INSTANCE_DEPTH * 2) + 1;

    if ((genericStr = cmsMem_alloc(genericPathLen, ALLOC_ZEROIZE)) == NULL)
    {
        bcmuLog_error("alloc of %d bytes failed", genericPathLen);
        return BCMRET_INTERNAL_ERROR;
    }

    if (fullpath[fullpathLen - 1] != '.')
    {
        UBOOL8 allDigits=TRUE;
        UINT32 origFullpathLen = fullpathLen;

        /*
         * This fullpath can be either a parameter, e.g.
         * LanDevice.1.LanEthernetInterfaceConfig.Enabled
         * or a fullpath to an object instance generated by
         * cmsMdm_pathDescriptorToFullPathNoEndDot(), e.g.
         * LanDevice.1.LanEthernetInterfaceConfig.156
         */
        fullpathLen--;
        while ((fullpathLen != 0) && (fullpath[fullpathLen] != '.'))
        {
            if (!isdigit(fullpath[fullpathLen]))
            {
                allDigits = FALSE;
            }
            fullpathLen--;
        }

        if (fullpathLen == 0)
        {
            bcmuLog_error("invalid fullpath %s", fullpath);
            cmsMem_free(genericStr);
            return BCMRET_INVALID_ARGUMENTS;
        }

        if (allDigits)
        {
            /* the last component of the fullpath was all digits, so it must be
             * an instance number.  Pass the whole thing down to the next block
             * of code for conversion.
             */
            fullpathLen = origFullpathLen;
        }
        else
        {
            paramName = &(fullpath[fullpathLen+1]);
            fullpathLen++;  /* leave the . at the end */
        }
    }

    /* now do the object name to oid/iidStack translation. */
    while (i < fullpathLen)
    {
        if (!isdigit(fullpath[i]) || (isdigit(fullpath[i]) && fullpath[i-1] != '.'))
        {
            genericStr[j++] = fullpath[i++];
        }
        else
        {
            char digitsBuf[11]={0}; /* UINT32 number has max 10 digits plus null */
            UINT32 k=0;

            while ((i < fullpathLen) && (isdigit(fullpath[i])))
            {
                if (k >= 10)
                {
                    bcmuLog_error("instance number (%s) too long!", digitsBuf);
                    cmsMem_free(genericStr);
                    return CMSRET_INVALID_ARGUMENTS;
                }
                digitsBuf[k++] = fullpath[i++];
            }

            genericStr[j++] = '{';
            genericStr[j++] = 'i';
            genericStr[j++] = '}';

            if ((i < fullpathLen) && fullpath[i] == '.')
            {
                genericStr[j++] = fullpath[i++]; /* for the . */
            }
            else if (i >= fullpathLen)
            {
                /* ended in an instance number with no dot, add it anyways */
                genericStr[j++] = '.';
            }
            else
            {
                bcmuLog_error("bad pathname %s genericStr=%s", fullpath, genericStr);
                cmsMem_free(genericStr);
                return BCMRET_INVALID_ARGUMENTS;
            }
        }
    }

    /* make sure out string is big enough to hold genericStr content */
    strcpy( out, genericStr );

    /* put paramName back */
    strcat( out, paramName );

    cmsMem_free(genericStr);

    return BCMRET_SUCCESS;
}

/*
 * function uci_to_paramInfo()
 *
 * used to convert uci options into mdm paramInfo list
 * paramInfo structure is the data that used to send
 * zbus_out_setParameterValues() for remote mdm object access
 *
 * for example:
 *
 *  uci option:   voice.@service[0].sip_registrar='10.123.20.56'
 *  paramInfo:  path = 'Device.Services.VoiceService.1.SIP.Network.3.RegistrarServer'
 *              value = '10.123.20.56'
 *              type = 'string'
 *
 * return:
 *     paramInfo: array pointer to hold convert results.
 *     numParams: total number of parameters in the paramInfo array
 *     BCMRET_SUCCESS
 *
 */

static BcmRet uci_to_paramInfo( struct uci_package *p, BcmGenericParamInfo **paramInfo, int *numParams )
{
    BcmRet ret = BCMRET_SUCCESS;
    struct uci_element *e;
    struct uci_element *e1;
    char   uciName[256];
    char   uciValue[256];
    char  *mdmName[MATCH_PARAM_MAX_SIZE];
    char  *mdmValue[MATCH_PARAM_MAX_SIZE];
    char  *mdmType[MATCH_PARAM_MAX_SIZE];
    int    i;

    *numParams = 0;
    *paramInfo = NULL;

    /* get total number of uci options */
    uci_foreach_element( &p->sections, e) {
        struct uci_section *s = uci_to_section(e);
        uci_foreach_element( &s->options, e1 ) {
            (*numParams)++;
        }
    }

    if( *numParams > 0 )
    {
        BcmGenericParamInfo *infoArray =
            cmsMem_alloc((*numParams)*sizeof(BcmGenericParamInfo), ALLOC_ZEROIZE);

        if( infoArray == NULL)
        {
            bcmuLog_error("memory alloc failed");
            *numParams = 0;
            return BCMRET_INTERNAL_ERROR;
        }

        /* go through uci package tree, convert each option to mdm
         * paraminfo name-value pair
         */
        i = 0;

        uci_reset_section_list();
        uci_foreach_element( &p->sections, e)
        {
            struct uci_section *s = uci_to_section(e);

            cur_section_ref = uci_section_to_string(s);
            uci_foreach_element( &s->options, e1 )
            {
                memset(uciName, 0, sizeof(uciName));
                memset(uciValue, 0, sizeof(uciValue));

                /* convert uci opton structure to name and value
                 * string, for example:
                 *    name: 'voice.@service[0].proxy'
                 *    value: '192.168.1.33'
                 *
                 *  for list option like codec, the convertion
                 *  result will combine multiple options into one
                 *  option value:
                 *      list codec g711a
                 *      list codec g711u
                 *      list codec g729
                 *
                 *      name: 'voice.@service[0].codec'
                 *      value: 'g711a,g711u,g729'
                 */
                uci_option_to_name_value(uci_to_option(e1), uciName, uciValue);

                if( strlen(uciName) > 0)
                {
                    /* k is used to count how many MDM parameters this
                     * uci option will map to
                     */
                    int  k = MATCH_PARAM_MAX_SIZE;

                    /* lookup uci_mdm_mapping_table to convert uci
                     * item to mdm path-value pair
                    */
                    ret = traverse_uci_mdm_table( g_metadata->uci_mdm_table,
                            g_metadata->numParams, uciName, uciValue,
                            mdmName, mdmValue, mdmType, &k );
                    if( ret != BCMRET_SUCCESS)
                    {
                        bcmuLog_error("can't convert uci (%s=%s) to mdm param",
                                uciName, uciValue );
                    }
                    else
                    {
                        /* single UCI option can map to multiple MDM
                         * parameters, like vad or ptime can map to
                         * multiple codec vad and ptime
                         */
                        if( i + k >= *numParams )
                        {
                            void *tmp = NULL;

                            /* 20 more slots for one=>multiple
                             * matching option
                             */
                            tmp = cmsMem_realloc(infoArray, ((*numParams)+20)*sizeof(BcmGenericParamInfo));
                            if( tmp == NULL )
                            {
                                bcmuLog_error("memory alloc failed");
                                freeGenericParamInfo(&infoArray, i);
                                *numParams = 0;
                                return BCMRET_INTERNAL_ERROR;
                            }
                            else
                            {
                                bcmuLog_debug("reallocate memory==>>");
                                infoArray = tmp;
                                *numParams += 20; /* this will be overwriten at the end */
                            }
                        }

                        for(int j=0; j < k ; j++ )
                        {
                            infoArray[i].fullpath = cmsMem_strdup( mdmName[j] );
                            infoArray[i].value    = cmsMem_strdup( mdmValue[j] );
                            infoArray[i].type     = cmsMem_strdup( mdmType[j] );
                            i++;
                        }
                    }
                }
            }
        }
        uci_reset_section_list();

        *paramInfo = infoArray;
        /*  i could be more or less than numParams calculated */
        *numParams = i;

        bcmuLog_debug("total number of MDM parameters %d", *numParams);
    }
    else
    {
        bcmuLog_error("empty uci configuration");
        return BCMRET_INVALID_ARGUMENTS;
    }

    return BCMRET_SUCCESS;
}

/*
 * function: fill_codec_table()
 *
 * codec table format:
 *    uci_codec_name: 'g711a'
 *    mdm_codec_fullpath: 'Device.Services.VoiceService.1.Capabilities.Codec.7'
 *    mdm_codecprofile_fullpath: 'Device.Services.VoiceService.1.CodecProfile.3'
 *
 * return:
 *    0: parameter consumed successfully
 *   -1: internal error
 *    1: parameter not processed
 *
 */
static int fill_codec_table( int idx, BcmGenericParamInfo *paramInfo )
{
    /* "Device.Services.VoiceService.1234567890.Capabilities.Codec.1234567890"
     * "Device.Services.VoiceService.1234567890.CodecProfile.1234567890.Codec"
     * "Device.Services.VoiceService.{i}.Capabilities.Codec.{i}."
     *  here is example of longest fullpath for codec, so 160 bytes
     *  buffer is enough to hold codec and codecprofile fullpath,
     *  generic fullpath is much shorter.
     */
    char tmp[160];
    struct uci_mdm_codec_mapping_table *table = g_metadata->codec_table;
    bool found = false;
    int  i;
    BcmRet ret;

    if( paramInfo == NULL || table == NULL ||
        g_metadata->numCodec <= 0 || idx > g_metadata->numCodec )
    {
        return -1;
    }

    if( strlen(paramInfo->fullpath) >= sizeof(tmp) )
    {
        bcmuLog_error("the codec path (%s) is longer then the buffer");
        return -1;
    }

    /* codec generic fullpath */
    memset(tmp, 0, sizeof(tmp));
    ret = convert_fullpath_to_generic_fullpath(paramInfo->fullpath, tmp);

    /* lookup table to find mapping table idx */
    for (i = 0 ; i < uci_mdmparam_mapping_table_size ; i++)
    {
        if( !cmsUtl_strcasecmp((PV(i)).obj_path_fmt, tmp ))
        {
            found = true;
            break;
        }
    }

    /* fill codec table */
    if(found && !cmsUtl_strcasecmp(tmp, TR104_CAP_CODEC_NAME_PARM))
    {
        /* fill uci codec name: g711a, g711u, amr etc */
        if((PV(i)).objCnvt_fn)
        {
            /* convert MDM format 'G.711Alaw' ==> uci format 'g711a' */
            memset( tmp, 0, sizeof(tmp));
            (PV(i)).objCnvt_fn(idx, (const char *)paramInfo->value, tmp );
            table[idx].uci_codec_name = cmsMem_strdup(tmp);
        }
        else
        {
            /* directly copy */
            table[idx].uci_codec_name = cmsMem_strdup(paramInfo->value);
        }

        /* fill codec path */
        /* convert parameter name "Device.Services.VoiceService.1.Capabilities.Codec.7.Codec"
         * into codec obj path(no dot) "Device.Services.VoiceService.1.Capabilities.Codec.7"
         */
        memset( tmp, 0, sizeof(tmp));
        ret = convert_fullpath_to_obj_fullpath(paramInfo->fullpath, tmp);
        if( ret == BCMRET_SUCCESS )
        {
            table[idx].mdm_codec_fullpath = cmsMem_strdup( tmp );
        }
        return 0;
    }
    else if(found && !cmsUtl_strcasecmp(tmp, TR104_CODECPROF_CODEC_PARM))
    {
        /* convert value of parameter "Device.Services.VoiceService.1.CodecProfile.3.Codec"
         * into codec obj path(no dot) "Device.Services.VoiceService.1.Capabilities.Codec.7"
         */
        memset( tmp, 0, sizeof(tmp));
        convert_fullpath_to_obj_fullpath(paramInfo->value, tmp);

        /* find the correlated position in codec table */
        for(int j= 0; j < g_metadata->numCodec; j++)
        {
            if(!cmsUtl_strcasecmp(table[j].mdm_codec_fullpath, tmp))
            {
                /* convert name of parameter
                 * "Device.Services.VoiceService.1.CodecProfile.3.Codec"
                 * into codecprofile obj path ( no dot )
                 * "Device.Services.VoiceService.1.CodecProfile.3"
                 */
                memset( tmp, 0, sizeof(tmp));
                ret = convert_fullpath_to_obj_fullpath(paramInfo->fullpath, tmp);
                if( ret == BCMRET_SUCCESS )
                {
                    table[j].mdm_codecprofile_fullpath = cmsMem_strdup( tmp );
                }
                break;
            }
        }

        return 0;
    }

    /* parameter is not processed */
    return 1;
}

/*
 * function:
 *      fill voice_info structure basic parameters from paramInfo read
 *      from remote objects
 *
 * basic parameters are:
 *      numVoiceService (hardcode as 1)
 *      numSipNetwork
 *      numSipClient
 *      numCodecProfile
 *      numVoipProfile
 *      numCodec
 *      numParams (total voice paremeters )
 *
 * return:
 *    0: parameter consumed successfully
 *   -1: internal error
 *    1: parameter not processed
 *
 */
static int fill_basic_parameters( int idx, BcmGenericParamInfo *paramInfo)
{
    /*
     * "Device.Services.VoiceService.1234567890.SIP.Network.1234567890.X_BROADCOM_COM_SecondaryOutboundProxyAddress"
     *
     * "Device.Services.VoiceService.{i}.SIP.Network.{i}.X_BROADCOM_COM_SecondaryOutboundProxyAddress"
     *
     *  here is example of longest fullpath for network parameter and
     *  its corresponding generic fullpath, so 160 bytes buffer is
     *  enough to hold network fullpath and generic fullpath
     */
    char tmp[160];
    BcmRet ret;

    if( paramInfo == NULL)
    {
        bcmuLog_error("paramInfo is NULL");
        return -1;
    }

    memset(tmp, 0, sizeof(tmp));
    ret = convert_fullpath_to_generic_fullpath(paramInfo->fullpath, tmp);
    if( ret != BCMRET_SUCCESS )
    {
        bcmuLog_error("can't convert %s to obj path", paramInfo->fullpath);
        return -1;
    }

    /* network idx */
    if(!cmsUtl_strcasecmp(tmp, TR104_NUM_SIP_NETWORK_PARM))
    {
        g_metadata->numSipNetwork = atoi(paramInfo->value);
        return 0;
    }
    else if(!cmsUtl_strcasecmp(tmp, TR104_NUM_SIP_CLIENT_PARM))
    {
        g_metadata->numSipClient = atoi(paramInfo->value);
        return 0;
    }
    else if(!cmsUtl_strcasecmp(tmp, TR104_NUM_CODEC_PROFILE_PARM))
    {
        g_metadata->numCodecProfile = atoi(paramInfo->value);
        return 0;
    }
    else if(!cmsUtl_strcasecmp(tmp, TR104_NUM_VOIP_PROFILE_PARM))
    {
        g_metadata->numVoipProfile = atoi(paramInfo->value);
        return 0;
    }
    else if(!cmsUtl_strcasecmp(tmp, TR104_NUM_CODEC_PARM))
    {
        g_metadata->numCodec = atoi(paramInfo->value);
        if( g_metadata->numCodec > 0 )
        {
            g_metadata->codec_table = cmsMem_alloc(g_metadata->numCodec *
                        sizeof(struct uci_mdm_codec_mapping_table),
                        ALLOC_ZEROIZE);
            if( g_metadata->codec_table == NULL)
            {
                bcmuLog_error("alloc memory error");
                return -1;
            }
        }

        return 0;
    }
    else
    {
        return 1;
    }

    /* we should not reach to this point */
    return -1;
}

#ifdef MAX_BUFFER_SIZE
#error MAX_BUFFER_SIZE defined
#else
#define MAX_BUFFER_SIZE 2048
#endif

/* function:fill_voice_parameters()
 *
 *      fill the voice parameters used in uci configuration file
 *
 * input: idx: index of current mdm object
 *
 * return:
 *    0: parameter consumed successfully
 *   -1: internal error
 *    1: parameter not processed
 */
static int fill_voice_parameters( int idx, BcmGenericParamInfo *paramInfo)
{
    char *buf; /* need to hold codeclist which is much longer */
    BcmRet ret;
    bool found = false;
    int  i, j, size;
    void *tmp = NULL;

    buf = (char *)cmsMem_alloc(MAX_BUFFER_SIZE, ALLOC_ZEROIZE);
    if( buf == NULL)
    {
        bcmuLog_error("can't alloc memory ");
        return -1;
    }

    ret = convert_fullpath_to_generic_fullpath(paramInfo->fullpath, buf);
    if( ret != BCMRET_SUCCESS )
    {
        bcmuLog_error("can't convert %s to obj path", paramInfo->fullpath);
        cmsMem_free( buf );
        return -1;
    }

    for ( i = 0 ; i < uci_mdmparam_mapping_table_size ; i++)
    {
        /* lookup table to find mdm parameter fullpath */
        if( !cmsUtl_strcasecmp((PV(i)).obj_path_fmt, buf ))
        {
            found = true;
            break;
        }
    }

    if( !found )
    {
        /* not found in the uci_mdm_mapping_table, we are not interest
         * on it anymore
         */
        cmsMem_free( buf );
        return -1;
    }

    /*
     * first alloc memory for uci<=>mdm  mapping table
     */
    if( g_metadata->uci_mdm_table == NULL )
    {
        size = 40; /* pre-allocate 40 slots for parameters */

        tmp = cmsMem_alloc(size*sizeof(struct uci_mdm_mapping_table), ALLOC_ZEROIZE);
        if(tmp == NULL)
        {
            bcmuLog_error("memory allocate failure!!!" );
            cmsMem_free( buf );
            return BCMRET_INTERNAL_ERROR;
        }

        g_metadata->uci_mdm_table = (struct uci_mdm_mapping_table *)tmp;
        g_metadata->numParams = 0;
        g_metadata->uci_mdm_table_size = size;
    }
    else if( g_metadata->numParams >= g_metadata->uci_mdm_table_size )
    {
        /* current parameters count is already at the limit */
        size = g_metadata->uci_mdm_table_size + 20; /* add another 20 slots */

        tmp = cmsMem_realloc(g_metadata->uci_mdm_table, size*sizeof(struct uci_mdm_mapping_table));
        if(tmp == NULL)
        {
            bcmuLog_error("memory allocate failure!!!" );
            cmsMem_free( buf );
            return -1;
        }
        else
        {
            bcmuLog_debug("re-adjust uci_mdm_table size (%d)", size);
            g_metadata->uci_mdm_table = (struct uci_mdm_mapping_table *)tmp;
            g_metadata->uci_mdm_table_size = size;
        }
    }

    j = g_metadata->numParams;
    /* convert mdm parameter name to uci parameter name with idx */
    /* only process mdm parameter when uci_path_fmt string is valid */
    if((UV(i)).uci_path_fmt != NULL )
    {
        /* save paramInfo which contains mdm parameter name and value
         */
        tmp = (void *)dupGenericParamInfo(paramInfo);
        if( tmp == NULL )
        {
            bcmuLog_error(" can't alloc memory for paraminfo" );
            cmsMem_free( buf );
            return -1;
        }

        g_metadata->uci_mdm_table[j].mdm_path_value =
            (BcmGenericParamInfo*)tmp;

        /* copy attributeflag */
        g_metadata->uci_mdm_table[j].altNotifyFlag = (PV(i)).altNotifyFlag;

        /* save uci option path */
        memset( buf, 0, MAX_BUFFER_SIZE);
        if( (PV(i)).objFmtKey && idx > 0)
        {
            /* multiple mdm ==> one uci mapping, only take the first
             * instance
             */
            snprintf(buf, MAX_BUFFER_SIZE, (UV(i)).uci_path_fmt, 0);
        }
        else
        {
            /* one mdm ==> one uci mapping , use idx */
            snprintf(buf, MAX_BUFFER_SIZE, (UV(i)).uci_path_fmt, idx);
        }
        g_metadata->uci_mdm_table[j].uci_path = cmsMem_strdup( buf );

        /* save uci option value */
        if( (PV(i)).objCnvt_fn)
        {
            /* convert mdm value to uci value by mdm convertion function */
            memset( buf, 0, MAX_BUFFER_SIZE);
            (PV(i)).objCnvt_fn(idx, (const char *)
                    ((BcmGenericParamInfo*)tmp)->value, buf );

            g_metadata->uci_mdm_table[j].uci_value = cmsMem_strdup( buf );
        }
        else
        {
            /* no convertion, directly copy */
            g_metadata->uci_mdm_table[j].uci_value =
                cmsMem_strdup( ((BcmGenericParamInfo*)tmp)->value );
        }

        /* increase total parameter count */
        g_metadata->numParams++;

        cmsMem_free( buf );
        return 0;
    }

    /* the parameter is not processed here, pass alone */
    cmsMem_free( buf );
    return 1;
}

/* function:fill_metadata()
 *
 *      fill the voice_info structure with parameters read from
 *      remote mdm object
 *
 * input: paramInfo: list of parameter name and value
 *
 * return:
 *    0: parameter consumed successfully
 *   -1: internal error
 *    1: parameter not processed
 */
static int fill_metadata(int idx, BcmGenericParamInfo *paramInfo )
{
    int ret = 0;

    ret = fill_basic_parameters( idx, paramInfo );
    if( ret <= 0 ) /* success or failed, we should return */
    {
        return ret;
    }

    /*
     * fill other voice parameters
     */
    ret = fill_voice_parameters( idx, paramInfo );
    if( ret <= 0 )
    {
        return ret;
    }

    /* try codec table processing */
    ret = fill_codec_table( idx, paramInfo );
    if( ret <= 0 )
    {
        return ret;
    }

    /* parameter reach to here is not the parameter we are interested
     * in uci config, ignore them
     */
    return 0;
}

/* function:get_remote_mdm_objects()
 *
 *   calling zbus_out_getNextObject API to retrieve remote mdm object
 *   parameters
 *
 * return BCMRET_SUCCESS
 *
 */
static BcmRet get_remote_mdm_objects(ZbusAddr *destAddr, int numRemoteObj,
        const char *start, const char *limitsubtree)
{
    BcmRet     ret;
    char      *currentFullpath = NULL;
    char      *nextFullpath = NULL;
    UINT32     numParamInfos = 0;
    BcmGenericParamInfo *paramInfoArray = NULL;

    if( destAddr == NULL || start == NULL || strlen(start) <= 0 )
    {
        return BCMRET_INVALID_ARGUMENTS;
    }

    if( numRemoteObj <= 0 )
    {
        return BCMRET_SUCCESS;
    }

    /* start fullpath will be modified, so make a copy */
    currentFullpath = cmsMem_strdup(start);
    if( currentFullpath == NULL )
    {
        return BCMRET_INTERNAL_ERROR;
    }

    for( int i = 0 ; i < numRemoteObj; i++ )
    {
        ret = zbus_out_getNextObject(destAddr, currentFullpath,
                limitsubtree, OGF_NO_VALUE_UPDATE|OGF_LOCAL_MDM_ONLY,
                &nextFullpath, &paramInfoArray, &numParamInfos);
        if( ret == BCMRET_SUCCESS )
        {
            if( numParamInfos > 0 )
            {
                for( int j = 0 ; j < numParamInfos; j++ )
                {
                    /* i is logic number of object sequence start
                     * from 0, we use it as uci section index.
                     *
                     * for example:
                     * assume we have 4 sip account in mdm as:
                     * SIP.Client.3, SIP.Client.5, SIP.Client.6,
                     * SIP.CLient.8
                     *
                     * "Device.Services.VoiceService.1.SIP.Client.3."  ==> voice.@account[0]
                     * "Device.Services.VoiceService.1.SIP.Client.5."  ==> voice.@account[1]
                     * "Device.Services.VoiceService.1.SIP.Client.6."  ==> voice.@account[2]
                     * "Device.Services.VoiceService.1.SIP.Client.8."  ==> voice.@account[3]
                     *
                     */
                    ret = fill_metadata(i, &paramInfoArray[j] );
                }

                /* free parameter list */
                freeGenericParamInfo(&paramInfoArray, numParamInfos);
            }

            if( nextFullpath != NULL )
            {
                /* there are more objects */
                cmsMem_free(currentFullpath);
                currentFullpath = nextFullpath;
                nextFullpath = NULL;
            }
            else
            {
                break; /* no more object exist */
            }
        }
        else
        {
            bcmuLog_error("retrieved object %s failed", currentFullpath);
            break;
        }
    }

    cmsMem_free(currentFullpath);

    return BCMRET_SUCCESS;
}

/*
 * function: metadata_init()
 *
 * init metadata table.
 *
 * metadata table is internal database table based on txt strings. it
 * contains two major parts: uci name<==>value pair, and mdm name<==>
 * value pair.
 *
 * we use txt string match to mapping uci configuration item to/from
 * mdm parameter.
 *
 * the mapping and convertion rule is defined in
 * uci_mdmparam_mapping_table[]
 *
 * return: BCMRET_SUCCESS
 *
 */
static int metadata_init(struct ubus_context *ubus_ctx)
{
    BcmRet ret = 0;
    ZbusAddr destAddr = { .busName = "com.broadcom.voice_md" };

    (void) ubus_ctx;

    /* create voice_info structure */
    if( g_metadata )
    {
        metadata_free();
    }

    g_metadata = cmsMem_alloc(sizeof(struct voice_info), ALLOC_ZEROIZE);
    if (g_metadata == NULL)
    {
        return BCMRET_INTERNAL_ERROR;
    }

    /* get device.services.voiceservice.{i}. */
    g_metadata->numVoiceService = 1; /* only support single voiceservice instance */
    ret = get_remote_mdm_objects(&destAddr, 1, TR104_VOICE_SERVICE_PATH, NULL );
    if(ret != BCMRET_SUCCESS )
    {
        metadata_free();
        return ret;
    }

    /* get device.services.voiceservice.{i}.Capabilities */
    ret = get_remote_mdm_objects(&destAddr, 1, TR104_CAPABILITIES_PATH,
            g_metadata->voiceServiceFullpath );
    if(ret != BCMRET_SUCCESS )
    {
        metadata_free();
        return ret;
    }

    /* get device.services.voiceservice.{i}.SIP */
    ret = get_remote_mdm_objects(&destAddr, 1, TR104_SIP_SERVICE_PATH,
            g_metadata->voiceServiceFullpath );
    if(ret != BCMRET_SUCCESS )
    {
        metadata_free();
        return ret;
    }

    /* get Device.Services.VoiceService.{i}.Capabilities.Codec.{i}. */
    ret = get_remote_mdm_objects(&destAddr, g_metadata->numCodec,
            TR104_CODEC_PATH, g_metadata->voiceServiceFullpath );
    if(ret != BCMRET_SUCCESS )
    {
        metadata_free();
        return ret;
    }

    /* get Device.Services.VoiceService.{i}.CodecProfile.{i}. */
    ret = get_remote_mdm_objects(&destAddr, g_metadata->numCodecProfile,
            TR104_CODEC_PROFILE_PATH, g_metadata->voiceServiceFullpath );
    if(ret != BCMRET_SUCCESS )
    {
        metadata_free();
        return ret;
    }

    /* get device.services.voiceservice.{i}.POTS. */
    ret = get_remote_mdm_objects(&destAddr, 1, TR104_POTS_PATH,
            g_metadata->voiceServiceFullpath );
    if(ret != BCMRET_SUCCESS )
    {
        metadata_free();
        return ret;
    }

    /* get device.services.voiceservice.{i}.callcontrol. */
    ret = get_remote_mdm_objects(&destAddr, 1, TR104_CALLCONTROL_PATH,
            g_metadata->voiceServiceFullpath );
    if(ret != BCMRET_SUCCESS )
    {
        metadata_free();
        return ret;
    }

    /* get device.services.voiceservice.{i}.sip.network.{i}. */
    ret = get_remote_mdm_objects(&destAddr, g_metadata->numSipNetwork,
            TR104_SIP_NETWORK_PATH, g_metadata->voiceServiceFullpath );
    if(ret != BCMRET_SUCCESS )
    {
        metadata_free();
        return ret;
    }

    /* get device.services.voiceservice.{i}.SIP.Client.{i}. */
    ret = get_remote_mdm_objects(&destAddr, g_metadata->numSipClient,
            TR104_SIP_CLIENT_PATH, g_metadata->voiceServiceFullpath );
    if(ret != BCMRET_SUCCESS )
    {
        metadata_free();
        return ret;
    }

    /* get Device.Services.VoiceService.{i}.VoIPProfile.{i}. */
    ret = get_remote_mdm_objects(&destAddr, g_metadata->numVoipProfile,
            TR104_VOIP_PROFILE_PATH, g_metadata->voiceServiceFullpath );
    if(ret != BCMRET_SUCCESS )
    {
        metadata_free();
        return ret;
    }

    if(bcmuLog_getLevel() == BCMULOG_LEVEL_DEBUG)
    {
        metadata_dump();
    }

    return ret;
}

/*
 * function: getAllUciVoiceCfg()
 *
 * read uci configuration file, convert it into paramInfo structure
 * list,  to be sent to voice_md
 *
 * input: pkg_name: configuration file name
 *
 * return: BCMRET_SUCCESS
 *
 */
static int getAllUciVoiceCfg(char *pkg_name)
{
    int ret = 0;
    struct uci_package *pkg = NULL;
    BcmGenericParamInfo *infoArray = NULL;
    int numParams;
    ZbusAddr destAddr = { .busName = "com.broadcom.voice_md" };

    bcmuLog_debug("Entered ===>\n");

    /* read uci configuration file */
    ret = uci_cfg_init(&pkg, pkg_name);
    if (ret < 0)
    {
        bcmuLog_error("Failed to init uci.\n");
        return -1;
    }

    /* convert uci configuration into paramInfo array */
    ret = uci_to_paramInfo( pkg, &infoArray, &numParams );
    if( ret != BCMRET_SUCCESS )
    {
        bcmuLog_error("can't get uci config to mdm parameter list");
    }
    else
    {
        /* send zbus_out_setXXX */
        ret = zbus_out_setParameterValues(&destAddr, infoArray, numParams, ZBUS_FLAG_SAVE_ON_SUCCESS);
        if( ret != CMSRET_SUCCESS )
        {
            bcmuLog_error("setParameterValues on remote mdm failed");
        }

        freeGenericParamInfo( &infoArray, numParams );
    }

    uci_cfg_deinit(pkg);
    pkg = NULL;

    return ret;
}

/*
 * function: voiceUciChanged()
 *
 *      handler of config.change event, first we calculate the
 *      md5 value of configuraiton file to make sure it has changed.
 *
 * return: BCMRET_SUCCESS
 *
 */
static void voiceUciChanged(char *pkg_name)
{
    bcmuLog_debug("Entered ===>\n");

    if (strlen(configMd5Sum) > 0)
    {
        char md5Sum_new[16] = {0};

        md5sum(VOICE_CONFIG_PATH, (void*)md5Sum_new);
        if (memcmp((void*)md5Sum_new, (void*)configMd5Sum, 16) == 0)
        {
            bcmuLog_debug("voice config doesn't get changed, return.\n");
            return;
        }
        else
        {
            memcpy((void*)configMd5Sum, (void*)md5Sum_new, 16);
            bcmuLog_debug("update md5Sum\n");
        }
    }
    else
    {
        md5sum(VOICE_CONFIG_PATH, (void*)configMd5Sum);
        bcmuLog_debug("create new md5Sum\n");
    }

    getAllUciVoiceCfg(pkg_name);
}

/* procd event handler, we are only interest on config.change event at
 * the moment, there are other events we might need to handle
 */
static int procd_notify_handler(struct ubus_context *ubus_ctx, struct ubus_object *obj,
        struct ubus_request_data *req,
        const char *method, struct blob_attr *msg)
{
    bcmuLog_notice("Received notification from [procd]: '%s'\n", method);

    (void)ubus_ctx;
    (void)obj;
    (void)req;

    if (!strcmp(method, "config.change"))
    {
        struct blob_attr *tb[__NOTIFY_EVENT_MAX] = {0};
        char *config_name = NULL;
        int ret = 0;

        if (!msg) {
            bcmuLog_error("Received NULL message buffer\n");
            return -1;
        }

        ret = blobmsg_parse(notify_event_policy, __NOTIFY_EVENT_MAX, tb, blobmsg_data(msg), blobmsg_data_len(msg));
        if (ret || !tb[NOTIFY_EVENT_CONFIG])
        {
            bcmuLog_error("invalid argument\n");
            return -1;
        }

        config_name = blobmsg_get_string(tb[NOTIFY_EVENT_CONFIG]);
        bcmuLog_notice("[%s] config has been changed!!\n", config_name);

        if (!strcmp(config_name, "voice"))
        {
            // show all configurations in this package (for debugging)
            //show_pkg_config(config_name);
            voiceUciChanged(config_name);
        }
    }

    return 0;
}

/* stub function */
static void procd_notify_remove_handler(struct ubus_context *ubus_ctx,
        struct ubus_subscriber *obj, uint32_t id)
{
    bcmuLog_notice("remove procd event handler...\n");
}

/*
 * subscribe procd event
 */
static int subscribe_to_procd(struct ubus_context *ubus_ctx)
{
    int ret;

    // find id of an object
    ret = ubus_lookup_id(ubus_ctx, "service", &procd_obj_id);
    if (ret)
    {
        bcmuLog_error("Failed to look up \"service\" object: %s\n", ubus_strerror(ret));
        goto exit;
    }

    // fill callback functions
    procd_subscriber.cb = procd_notify_handler;
    procd_subscriber.remove_cb = procd_notify_remove_handler;

    // register a subscriber
    ret = ubus_register_subscriber(ubus_ctx, &procd_subscriber);
    if (ret)
    {
        bcmuLog_error("Failed to add watch handler: %s\n", ubus_strerror(ret));
        goto exit;
    }

    // subscribe to the object
    ret = ubus_subscribe(ubus_ctx, &procd_subscriber, procd_obj_id);
    if (ret)
    {
        bcmuLog_error("Failed to subscribe to procd: %s\n", ubus_strerror(ret));
        ubus_unregister_subscriber(ubus_ctx, &procd_subscriber);
        goto exit;
    }

    bcmuLog_debug("procd_obj_id = 0x%x\n", procd_obj_id);
    bcmuLog_debug("ubus_subscribe(), ret = %d\n", ret);

exit:
    return ret;
}

/*
 * unsubscribe procd event
 */
static void unsubscribe_to_procd(struct ubus_context *ubus_ctx)
{
    int ret;

    bcmuLog_debug("Entered ===>\n");

    // find id of an object
    ret = ubus_lookup_id(ubus_ctx, "service", &procd_obj_id);
    if (ret)
    {
        bcmuLog_error("Failed to look up \"service\" object: %s\n", ubus_strerror(ret));
        return;
    }

    // unsubscribe to the object
    ret = ubus_unsubscribe(ubus_ctx, &procd_subscriber, procd_obj_id);
    if (ret)
    {
        bcmuLog_error("Failed to unsubscribe procd event handler: %s\n", ubus_strerror(ret));
        return;
    }

    // unregister a subscriber
    ret = ubus_unregister_subscriber(ubus_ctx, &procd_subscriber);
    if (ret)
    {
        bcmuLog_error("Failed to remove event handler: %s\n", ubus_strerror(ret));
        return;
    }

    bcmuLog_debug("unsubscribe_to_procd() done\n");

    return;
}

/* main function loop for voice agent
 */
static int openwrt_agent_main(struct ubus_context *ubus_ctx)
{
    int ret = 0;

    ret = ubus_add_object(ubus_ctx, &openwrt_voice_agent_object);
    if (ret)
    {
        bcmuLog_error("Failed to add object: %s\n", ubus_strerror(ret));
        return ret;
    }

    /* subscribe config.change event from procd service */
    ret = subscribe_to_procd(ubus_ctx);
    if (ret != UBUS_STATUS_OK)
    {
        bcmuLog_error("Failed to subscribe: %s\n", ubus_strerror(ret));
        return ret;
    }

    /* subscribe altNotification from sys_dir service */
    subAltNotification(1);

    uloop_run();

    return ret;
}


/* timer function, the voice agent might start before voice_md is ready,
 * we need to periodically check the voice_md status, when it starts
 * up, we should retrieve mdm parameters from it by calling
 * metadata_init().
 *
 * this function also used to simulate the mdm changes event.
 */
static void agent_timeout_cb(struct uloop_timeout *t)
{
    int ret = ubus_lookup_id(bus_context, "com.broadcom.voice_md", &voice_md_obj_id);
    if (ret != UBUS_STATUS_OK)
    {
        uloop_timeout_set(t, 10000);
    }
    else
    {
        /* init metadata table */
        if( BCMRET_SUCCESS != metadata_init(bus_context))
        {
            uloop_timeout_set(t, 5000);
        }
        else
        {
            struct uci_package *pkg = NULL;

            /* get brand new mdm configuration, clear the existing uci
             * configuration
             */
            uci_cfg_clear();

            ret = uci_cfg_init(&pkg, "voice");
            if(ret >= 0 )
            {
                /* import new voice mdm cfg */
                uci_cfg_import( pkg );
                /* save the uci cfg */
                uci_cfg_commit( &pkg );
                /* done */
                uci_cfg_deinit( pkg );
            }

            /* enable altNotification from MDM */
            setVoiceNotifyAttributes();
        }
    }
}

int main(int argc, char **argv)
{
    /* set log level and destination */
    bcmuLog_setDestMask(BCMULOG_DESTMASK_SYSLOG);
    bcmuLog_setNameFromProc();
    bcmuLog_setLevel(BCMULOG_LEVEL_ERR);
    bcmuLog_notice("openwrt_voice_agent start ---->>");

    uloop_init();

    bus_context = ubus_connect(NULL);
    if (!bus_context)
    {
        fprintf(stderr, "Failed to connect to ubus\n");
        return -1;
    }

    ubus_add_uloop(bus_context);
    timeout.cb = agent_timeout_cb;
    uloop_timeout_set(&timeout, 1000);

    openwrt_agent_main(bus_context);

    ubus_free(bus_context);
    uloop_done();
    metadata_free();
    return 0;
}
