/****************************************************************************
 *
 * <:copyright-BRCM:2015:DUAL/GPL:voice
 * 
 *    Copyright (c) 2015 Broadcom 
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
 ****************************************************************************/
#ifndef _BCM_DSPHAL_H
#define _BCM_DSPHAL_H

#include <linux/ioctl.h>

/****************************************************************************
* Typedefs and Constants
****************************************************************************/
#define DSPHAL_DEV_NAME                "dsphal"

/* ioctl CMD emulation encoding. */
#define DSPHAL_DEV_TYPE                350
#define DSPHAL_CMD_INIT                _IOW (DSPHAL_DEV_TYPE,  0, unsigned int)
#define DSPHAL_CMD_ENABLE              _IOWR(DSPHAL_DEV_TYPE,  1, struct dsphal_cmdenable)
#define DSPHAL_CMD_SETLOGLEVEL         _IOW (DSPHAL_DEV_TYPE,  2, unsigned int)
#define DSPHAL_CMD_GETNUMEPT           _IO  (DSPHAL_DEV_TYPE,  3)
#define DSPHAL_CMD_GETCHANCFG          _IOWR(DSPHAL_DEV_TYPE,  4, struct dsphal_chancfg)
#define DSPHAL_CMD_SETCLEARCHAN        _IOW (DSPHAL_DEV_TYPE,  5, struct dsphal_cmdenable)
#define DSPHAL_CMD_SETDSPRATE          _IOW (DSPHAL_DEV_TYPE,  6, unsigned int)
#define DSPHAL_CMD_WAITTICK            _IO  (DSPHAL_DEV_TYPE,  7)
#define DSPHAL_CMD_SETTICKENABLE       _IOW (DSPHAL_DEV_TYPE,  8, unsigned int)
#define DSPHAL_CMD_SETDECTSTACKSTATUS  _IOW (DSPHAL_DEV_TYPE,  9, unsigned int)
#define DSPHAL_CMD_SETVOICEIDLE        _IOW (DSPHAL_DEV_TYPE, 10, unsigned int)
#define DSPHAL_CMD_GETDSPDEBUGINFO     _IOWR(DSPHAL_DEV_TYPE, 11, struct dsphal_debuginfo)
#define DSPHAL_CMD_GETVDCPARAMS        _IOWR(DSPHAL_DEV_TYPE, 12, struct VOICE_CARD_PARMS)

/* Channel type */
enum dh_type
{
   DSPHAL_TYPE_NONE,
   DSPHAL_TYPE_FXS,
   DSPHAL_TYPE_FXO,
   DSPHAL_TYPE_DECT,
   DSPHAL_TYPE_ALSA
};

/* Channel sampling rate */
enum dh_sample_rate
{
   DSPHAL_RATE_8KHZ,
   DSPHAL_RATE_16KHZ,
};

/* Channel audio interface type */
enum dh_intf
{
   DSPHAL_INTF_PCM,
   DSPHAL_INTF_APM,
   DSPHAL_INTF_DECT,
   DSPHAL_INTF_ALSA,

   DSPHAL_INTF_MAX
};

struct dsphal_cmdenable
{
   unsigned int    id;
   unsigned int    enable;
} __attribute__((aligned(4),packed));

struct dsphal_chancfg
{
   unsigned int         id;
   int                  type;
   int                  interface;
   int                  rate;
   unsigned int         enabled;
} __attribute__((aligned(4),packed));

struct dsphal_debuginfo
{
   unsigned int dsp_hal_dsp_underruns;
   unsigned int dsp_hal_dsp_underruns_peak;
   unsigned int dsp_hal_pcm_underflow;
   unsigned int dsp_hal_pcm_overflow;
   unsigned int dsp_hal_buf_underruns;
   unsigned int dsp_hal_buf_overruns;
} __attribute__((aligned(4),packed));

#endif /* _BCM_DSPHAL_H */
