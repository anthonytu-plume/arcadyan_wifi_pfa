/****************************************************************************
 *
 * <:copyright-BRCM:2014:proprietary:voice
 * 
 *    Copyright (c) 2014 Broadcom 
 *    All Rights Reserved
 * 
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 * 
 *  Except as expressly set forth in the Authorized License,
 * 
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 * 
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 * 
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 ***************************************************************************/
#ifndef _SLICSLAC_PRIVATE_H
#define _SLICSLAC_PRIVATE_H

#include <linux/kernel.h>
#include <linux/delay.h>

#include <bcm_voice_dt_bindings.h>
#include <vd_voice.h>
#include <bcm_country.h>
#include <bcmspivoice.h>

#include <bcm_slicslac.h>
#include <slicslac_log.h>

#if !defined(SLACVENDOR_CFG_ZARLINK) && !defined(SLACVENDOR_CFG_SILABS)
#error "No any SLAC vendor has been selected! Select at least one."
#endif

#if SLACVENDOR_CFG_SILABS
#include <slicslac_silabs.h>
#endif
#if SLACVENDOR_CFG_ZARLINK
#include <slicslac_zarlink.h>
#endif

#define RST_ACTIVE_DELAY     10 /* time (ms) to wait while driving the reset pin */
#define RST_POST_DELAY       0  /* time (ms) to wait after driving reset */
#define DEBUG_STR_LEN        64
#define SS_DEBUG_PRINT       printk
/****************************************************************************
* Defines
****************************************************************************/
#if defined(CONFIG_BCM6362)
  #define MSPI_BUS_ID         LEG_SPI_BUS_NUM
#else
  #define MSPI_BUS_ID         HS_SPI_BUS_NUM
#endif
#define MSPI_CLK_FREQUENCY    6250000

#define STR_MAP(id)           { id, #id }
#define ss_map_name(req_id, map)                 \
   ({                                            \
      char* _ret = "(invalid)";                  \
      unsigned int _i;                           \
      for(_i = 0; _i < ARRAY_SIZE(map); _i++) {  \
         if(map[_i].id == req_id) {              \
            _ret = map[_i].name;                 \
            break;                               \
         }                                       \
      }                                          \
      _ret;                                      \
   })

#define ss_map_index(req_id, map, field)         \
   ({                                            \
      int _i;                                    \
      for(_i = 0; _i < ARRAY_SIZE(map); _i++) {  \
         if(map[_i].field == req_id)             \
            break;                               \
      }                                          \
      _i = (_i >= ARRAY_SIZE(map)) ? -1 : _i;    \
      _i;                                        \
   })



/****************************************************************************
* Types
****************************************************************************/
enum slic_type
{
   SLIC_TYPE_INVALID = 0,
   SLIC_TYPE_FXS,
   SLIC_TYPE_DAA
};
enum debug_entry
{
   SLIC_DEBUG_ENTRY_RAM = 0,
   SLIC_DEBUG_ENTRY_REG,
   SLIC_DEBUG_ENTRY_RING,
   SLIC_DEBUG_ENTRY_MAX
   
};
/* This is the static configuration for a SLIC */
struct ssdev_cfg
{
   int                         type;
   const char                 *name;
   unsigned int                numFxs;
   unsigned int                numDaa;
   const struct ss_slicfuns   *funs;
};

/* This is the runtime configuration for a SLIC */
struct slic_device
{
   unsigned int initialized;
   const struct ssdev_cfg *cfg;
   unsigned int locale;
   int          vendorId;
   union
   {
#if SLACVENDOR_CFG_ZARLINK
      struct slic_device_drv     zar; /* Zarlink device driver */
#endif
#if SLACVENDOR_CFG_SILABS
      struct si_slic_device_drv  si;  /* Silabs device driver */
#endif
   } dev;
};

/* This is the endpoint control structure which maps to a slic device, channel, and type */
struct slic_endpoint
{
   unsigned int          device;   /* Device id which maps into the slic_device table */
   unsigned int          channel;  /* The channel of the driver device */
   enum slic_type        type;     /* The type of endpoint this represents */
   unsigned int          fastslic; /* Whether or not fastslic mode is enabled */
   struct proc_dir_entry *debugEntry[SLIC_DEBUG_ENTRY_MAX]; /* store debug proc entry*/
};

struct ss_slicfuns
{
   int  (*init) (unsigned int device_id, VRG_COUNTRY country,
                 VOICE_CARD_PARMS *voice_params);
   int  (*deinit) (unsigned int device_id);
   /* Common functions */
   int  (*mode_control) (unsigned int ept_id, unsigned int mode);
   int  (*led_control) (unsigned int ept_id, unsigned int value);
   int  (*phase_reversal_control) (unsigned int ept_id, unsigned int value);
   int  (*is_offhook) (unsigned int ept_id);
   int  (*get_dlp) (unsigned int ept_id);
   int  (*get_elp) (unsigned int ept_id);
   int  (*process_events) (unsigned int ept_id);
   int  (*set_slic_enable) (unsigned int ept_id, unsigned int value);
   int  (*line_test) (unsigned int ept_id, unsigned int test_id, void *data);

   /* Daa-specific functions */
   int  (*is_ring_active) (unsigned int ept_id);
   enum ss_daa_loop (*get_loop_current) (unsigned int ept_id);

   /* APM-specific functions */
   int  (*set_ring_parms) (unsigned int ept_id, int frequency, int waveshape,
                           int voltage, int offset, int offset_cal);
   int  (*get_ring_parms) (unsigned int ept_id, int *frequency, int *waveshape,
                           int *voltage, int *offset, int *offset_cal);
   int  (*set_boosted_loop_current) (unsigned int ept_id, unsigned int value);
   int  (*set_power_source) (unsigned int ept_id,
                             enum ss_slic_power_source value);
   int  (*get_over_current_status) (unsigned int ept_id);
   int  (*get_slic_parms) (unsigned int ept_id, int *phase_reversal,
                           int *loop_current,
                           enum ss_slic_power_source *power_source,
                           enum ss_slic_mode *slic_mode);

   /* Debug */
   void (*dump_ram)   (unsigned int ept_id);
   void (*dump_reg)   (unsigned int ept_id);
   void (*readwrite_ram)  (unsigned int ept_id, char *str);
   void (*readwrite_reg)  (unsigned int ept_id, char *str);
   void (*line_ring)  (unsigned int ept_id, char *str);
   void (*set_test_load) (unsigned int ept_id, unsigned int value);

   /* power control */
   int (*shutdown_device) (int);
};

struct name_map
{
   long   id;
   char  *name;
};

struct val_map
{
   long   id;
   long   value;
};

/****************************************************************************
* Global variables
****************************************************************************/
extern struct slic_device devices[VD_MAX_VOICE_DEVICES];
extern struct slic_endpoint endpoints[VD_MAX_VOICE_CHAN];
extern unsigned int num_devs;
extern unsigned int num_epts;
extern unsigned int device_ids[VD_MAX];

/****************************************************************************
* Global function declaration
****************************************************************************/
/* Return a message to the host application */
void ss_send_evt(enum ssevtid msgid, unsigned int size, void* data);

/* helper functions */
VOICE_CARD_PARMS* ss_get_board_parms(void);

/* debug functions */
void ss_debug_init(void);
void ss_debug_deinit(void);
void ss_debug_init_devices(void);
void ss_debug_deinit_devices(void);

int slicslac_shutdown_devices(void);

/* timer task functions */
int ss_timertask_start(void);
void ss_timertask_stop(void);

#endif /* _SLICSLAC_PRIVATE_H */
