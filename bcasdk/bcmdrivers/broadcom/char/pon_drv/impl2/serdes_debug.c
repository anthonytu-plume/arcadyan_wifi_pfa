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

#include <linux/proc_fs.h>
#include <linux/delay.h>
#include <asm/uaccess.h>

#include <linux/version.h>
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4,19,0))
#include <linux/uaccess.h>
#endif

#include "wan_drv.h"
#include "pon_drv.h"
#include "trxbus.h"
#include <linux/serdes_vi_comm.h>

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
#ifdef LOAD_MERLIN_UCODE
#include "phy_drv.h"
#endif
#endif

#define PROC_CMD_MAX_LEN 64
#define HELP_STR_MAX_LEN 512

extern void serdes_eye_graph_display(void);

static ssize_t proc_get_serdes_help(struct file *, char *, size_t, loff_t *);
static ssize_t proc_set_serdes_help(struct file *, const char *, size_t, loff_t *);
static ssize_t proc_set_serdes_reinit(struct file *, const char *, size_t, loff_t *);
static ssize_t proc_get_serdes_prbs(struct file *, char *, size_t, loff_t *);
static ssize_t proc_set_serdes_prbs(struct file *, const char *, size_t, loff_t *);
static ssize_t proc_get_serdes_vi_prbs(struct file *, char *, size_t, loff_t *);
static ssize_t proc_set_serdes_vi_prbs(struct file *, const char *, size_t, loff_t *);
static ssize_t proc_set_serdes_display(struct file *, const char *, size_t, loff_t *);
static ssize_t proc_get_serdes_tx_amp(struct file *, char *, size_t, loff_t *);
static ssize_t proc_set_serdes_tx_amp(struct file *, const char *, size_t, loff_t *);
static ssize_t proc_get_serdes_tx_fir(struct file *, char *, size_t, loff_t *);
static ssize_t proc_set_serdes_tx_fir(struct file *, const char *, size_t, loff_t *);
static ssize_t proc_set_serdes_rmt_lpbk(struct file *, const char *, size_t, loff_t *);
static ssize_t proc_set_serdes_eye(struct file *, const char *, size_t, loff_t *);
static ssize_t proc_set_serdes_job(struct file *, const char *, size_t, loff_t *);
static ssize_t proc_get_serdes_job(struct file *, char *, size_t, loff_t *);

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
#ifdef LOAD_MERLIN_UCODE
static ssize_t proc_get_serdes_mdio(struct file *, char *, size_t, loff_t *);
static ssize_t proc_set_serdes_mdio(struct file *, const char *, size_t, loff_t *);
#endif
#endif

static int g_fir_type= 0;
static struct proc_dir_entry *g_proc_serdes_root = NULL;
static char help_buf[HELP_STR_MAX_LEN];

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
#ifdef LOAD_MERLIN_UCODE
/* Global storage for last MDIO operation result */
static char g_mdio_last_result[256] = "";
static int g_mdio_result_valid = 0;
static DEFINE_MUTEX(g_mdio_result_lock);
#endif
#endif

#define HELP_PRINTK(off, fmt, arg...)  off < HELP_STR_MAX_LEN ? snprintf(&help_buf[off], (HELP_STR_MAX_LEN - off), fmt, ##arg)\
                                                              : snprintf(help_buf, HELP_STR_MAX_LEN, "ERR! invalid off=%d\n", off)

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(5,6,0))
static struct proc_ops serdes_help_proc =
{
    .proc_read  = proc_get_serdes_help,
    .proc_write = proc_set_serdes_help,
};

static struct proc_ops serdes_reinit_proc =
{
    .proc_write = proc_set_serdes_reinit,
};

static struct proc_ops serdes_prbs_proc =
{
    .proc_read  = proc_get_serdes_prbs,
    .proc_write = proc_set_serdes_prbs,
};

static struct proc_ops serdes_vi_prbs_proc =
{
    .proc_read  = proc_get_serdes_vi_prbs,
    .proc_write = proc_set_serdes_vi_prbs,
};

static struct proc_ops serdes_display_proc =
{
    .proc_write = proc_set_serdes_display,
};

static struct proc_ops serdes_tx_amp_proc =
{
    .proc_read  = proc_get_serdes_tx_amp,
    .proc_write = proc_set_serdes_tx_amp,
};

static struct proc_ops serdes_tx_fir_proc =
{
    .proc_read  = proc_get_serdes_tx_fir,
    .proc_write = proc_set_serdes_tx_fir,
};

static struct proc_ops serdes_rmt_lpbk_proc =
{
    .proc_write = proc_set_serdes_rmt_lpbk,
};

static struct proc_ops serdes_eye_proc =
{
    .proc_write = proc_set_serdes_eye,
};

static struct proc_ops serdes_job_proc =
{
    .proc_read  = proc_get_serdes_job,
    .proc_write = proc_set_serdes_job,
};

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
#ifdef LOAD_MERLIN_UCODE
static struct proc_ops serdes_mdio_proc =
{
    .proc_read  = proc_get_serdes_mdio,
    .proc_write = proc_set_serdes_mdio,
};
#endif
#endif
#else
static struct file_operations serdes_help_proc =
{
    .read  = proc_get_serdes_help,
    .write = proc_set_serdes_help,
};

static struct file_operations serdes_reinit_proc =
{
    .write = proc_set_serdes_reinit,
};

static struct file_operations serdes_prbs_proc =
{
    .read  = proc_get_serdes_prbs,
    .write = proc_set_serdes_prbs,
};

static struct file_operations serdes_vi_prbs_proc =
{
    .read  = proc_get_serdes_vi_prbs,
    .write = proc_set_serdes_vi_prbs,
};

static struct file_operations serdes_display_proc =
{
    .write = proc_set_serdes_display,
};

static struct file_operations serdes_tx_amp_proc =
{
    .read  = proc_get_serdes_tx_amp,
    .write = proc_set_serdes_tx_amp,
};

static struct file_operations serdes_tx_fir_proc =
{
    .read  = proc_get_serdes_tx_fir,
    .write = proc_set_serdes_tx_fir,
};

static struct file_operations serdes_rmt_lpbk_proc =
{
    .write = proc_set_serdes_rmt_lpbk,
};

static struct file_operations serdes_eye_proc =
{
    .write = proc_set_serdes_eye,
};

static struct file_operations serdes_job_proc =
{
    .read  = proc_get_serdes_job,
    .write = proc_set_serdes_job,
};

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
#ifdef LOAD_MERLIN_UCODE
static struct file_operations serdes_mdio_proc =
{
    .read  = proc_get_serdes_mdio,
    .write = proc_set_serdes_mdio,
};
#endif
#endif
#endif /* < 5.6.0 */

static ssize_t proc_get_serdes_help(struct file *file, char *buff, size_t len, loff_t *offset)
{
    int ret = 0;
    int copied = strlen(help_buf);

    if (0 == *offset)
    {
        if ((copied >= len) || copy_to_user(buff, help_buf, copied))
            return - EFAULT;
        *offset += copied;
        ret = *offset;
    }
    return ret;
}

static ssize_t proc_set_serdes_help(struct file *file, const char *buff, size_t len, loff_t *offset)
{
    __logError("Unsupported!");
    return len;
}

static void reinit_help(void)
{
    int off = 0;
    off += HELP_PRINTK(off, "    - wan_type: %d:GPON, %d:EPON_1G, %d:EPON_2G, %d:AE, %d:AE_2_5G, %d:AE_2_5G_R, %d:AE_5G, %d:AE_10G, %d:EPON_10G_SYM, %d:EPON_10G_ASYM,\n"
                            "                %d:XGPON_10G_2_5G, %d:NGPON_10G_10G/XGS\n",
                            SERDES_WAN_TYPE_GPON, SERDES_WAN_TYPE_EPON_1G, SERDES_WAN_TYPE_EPON_2G,
                            SERDES_WAN_TYPE_AE, SERDES_WAN_TYPE_AE_2_5G, SERDES_WAN_TYPE_AE_2_5G_R, SERDES_WAN_TYPE_AE_5G, SERDES_WAN_TYPE_AE_10G, SERDES_WAN_TYPE_EPON_10G_SYM,
                            SERDES_WAN_TYPE_EPON_10G_ASYM, SERDES_WAN_TYPE_XGPON_10G_2_5G, SERDES_WAN_TYPE_NGPON_10G_10G);
}

static ssize_t proc_set_serdes_reinit(struct file *file, const char *buff, size_t len, loff_t *offset)
{
    char input[PROC_CMD_MAX_LEN] = {};
    int wan_type;

    if (len > PROC_CMD_MAX_LEN)
        len = PROC_CMD_MAX_LEN;

    if (copy_from_user(input, buff, len) != 0)
        return -EFAULT;

    if (strncasecmp(input, "help", 4) == 0)
    {
        reinit_help();
        return len;
    }

    if (sscanf(input, "%d", &wan_type) != 1)
    {
        __logError("Error format!");
        reinit_help();
        return -EFAULT;
    }

    __logDebug("wan_type=%d\n", wan_type);
    wan_serdes_deconfig();
    wan_serdes_config(wan_type);

    return len;
}

static ssize_t proc_get_serdes_vi_prbs(struct file *file, char *buff, size_t len, loff_t *offset)
{
    struct serdes_vi_msg msg = {0};
    struct serdes_vi_msg resp;

    snprintf(msg.job_name, sizeof(msg.job_name), "onu_vi_prbs_status.job");
    
    if (serdes_vi_call_sync(&msg, &resp))
    {
        __logError("Failed to invoke PRBS status job");
    }
    return 0;
}

static ssize_t proc_get_serdes_prbs(struct file *file, char *buff, size_t len, loff_t *offset)
{
    return proc_get_serdes_vi_prbs(file, buff, len, offset);
}

static void prbs_help(uint32_t is_ngpon2)
{
    int off = 0;
    off += HELP_PRINTK(off, "    Params: enable enable_host_tracking mode wan_type%s\n", is_ngpon2 ? " rx_channel tx_channel" : "");
    off += HELP_PRINTK(off, "    - enable: <0|1>\n"
                            "    - enable_host_tracking: ...OBSOLETE/DEPRECATED... <0|1>\n"
#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
                            "    - mode: 0:PRBS_7, 1:PRBS_9, 2:PRBS_15, 3:PRBS_23, 4:PRBS_31, 5:Fixed 1010 Pattern\n"
#else
                            "    - mode: 0:PRBS_7, 1:PRBS_9, 2:PRBS_15, 3:PRBS_23, 4:PRBS_31, 5:Fixed 1010 Pattern\n"
#endif
                            "    - wan_type: ...OBSOLETE/DEPRECATED... %d:GPON, %d:EPON_1G, %d:EPON_2G, %d:AE, %d:AE_2_5G, %d:AE_2_5G_R, %d:AE_5G,\n"
                            "                %d:AE_10G, %d:EPON_10G_SYM, %d:EPON_10G_ASYM, %d:XGPON_10G_2_5G, %d:NGPON_10G_10G/XGS\n",
                            SERDES_WAN_TYPE_GPON, SERDES_WAN_TYPE_EPON_1G, SERDES_WAN_TYPE_EPON_2G,
                            SERDES_WAN_TYPE_AE, SERDES_WAN_TYPE_AE_2_5G, SERDES_WAN_TYPE_AE_2_5G_R, SERDES_WAN_TYPE_AE_5G, SERDES_WAN_TYPE_AE_10G, SERDES_WAN_TYPE_EPON_10G_SYM,
                            SERDES_WAN_TYPE_EPON_10G_ASYM, SERDES_WAN_TYPE_XGPON_10G_2_5G, SERDES_WAN_TYPE_NGPON_10G_10G);
    if (is_ngpon2)
        off += HELP_PRINTK(off, "    - rx_channel: <1..4>\n    - tx_channel: <1..4>\n");
}

static ssize_t proc_set_serdes_prbs(struct file *file, const char *buff, size_t len, loff_t *offset)
{
    char input[PROC_CMD_MAX_LEN] = {};
    uint32_t mode, rx = 0, tx = 0, is_ngpon2 = 0;
    uint32_t enable_host_tracking;
    uint32_t enable;
#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
    const uint32_t prbs_type[] = {0, 1, 3, 4, 5, 7};  /* 0 = prbs7 | 1 = prbs9 | 2 = prbs15 | 3 = prbs23 | 4 = prbs31 | 5 = Fixed 1010 Pattern */
#else
    const uint32_t prbs_type[] = {0, 1, 2, 3, 4, 5};  /* 0 = prbs7 | 1 = prbs9 | 2 = prbs15 | 3 = prbs23 | 4 = prbs31 | 5 = Fixed 1010 Pattern */
 #endif
    if (len > PROC_CMD_MAX_LEN)
        len = PROC_CMD_MAX_LEN;

    if (copy_from_user(input, buff, len) != 0)
        return -EFAULT;

    if (strncasecmp(input, "help NGPON2", 11) == 0)
    {
        is_ngpon2 = 1;
        prbs_help(is_ngpon2);
        return len;
    }
    else if (strncasecmp(input, "help", 4) == 0)
    {
        is_ngpon2 = 0;
        prbs_help(is_ngpon2);
        return len;        
    }

    if (sscanf(input, "%d %d %d %d %d %d", &enable, &enable_host_tracking, &mode, &is_ngpon2, &rx, &tx) != (is_ngpon2 ? 6 : 4))
    {
        __logError("Error format!");
        prbs_help(is_ngpon2);
        return -EFAULT;
    }

    if ((enable_host_tracking > 1) || (enable > 1) || (mode > 5)) /* not verifying wan_type */
    {
        __logError("Error format!");
        prbs_help(is_ngpon2);
        return -EFAULT;
    }

    __logDebug("enable=%d, enable_host_tracking=%d, mode=%d, wan_type=%d %d %d\n", enable, enable_host_tracking, mode, is_ngpon2, rx, tx);

    mark_prbs_generator_enabled(enable); /* to eliminate on_sync_loss.job interference */
    if (!enable)
        trxbus_prbs_set(wantop_bus_get(), 0);

    /* Call PRBS generator */
    {
        struct serdes_vi_msg msg = {0};
        struct serdes_vi_msg resp;
        snprintf(msg.job_name, sizeof(msg.job_name), "onu_vi_prbs_generator.job");
        msg.args[0] = get_serdes_vi_pon_type();
        msg.args[1] = get_serdes_vi_pon_mode();
        msg.args[2] = prbs_type[mode];
        msg.args[3] = enable;
        if (serdes_vi_call_sync(&msg, &resp))
        {
            __logError("Failed to invoke PRBS generator");
        }
    }

    /* Call PRBS checker */
    {
        struct serdes_vi_msg msg = {0};
        struct serdes_vi_msg resp;
        snprintf(msg.job_name, sizeof(msg.job_name), "onu_vi_prbs_checker.job");
        msg.args[0] = get_serdes_vi_pon_type();
        msg.args[1] = get_serdes_vi_pon_mode();
        msg.args[2] = prbs_type[mode];
        msg.args[3] = enable;
        if (serdes_vi_call_sync(&msg, &resp))
        {
            __logError("Failed to invoke PRBS checker");
        }
    }

    if (enable)
        trxbus_prbs_set(wantop_bus_get(), 1);

    return len;
}

static void vi_prbs_help(void)
{
    int off = 0;
    off += HELP_PRINTK(off, "    Params: `PRBS function` `PRBS Type` `Enable`\n");
    off += HELP_PRINTK(off, "    - PRBS function: <1 = Generator | 2 = Checker | 3 = Both generator & checker>\n"
                            "    - PRBS Type: <0 = prbs7 | 1 = prbs9 | 2 = prbs15 | 3 = prbs23 | 4 = prbs31 | 5 = Fixed 1010 Pattern>\n"
                            "    - Enable: <0 = Disable | 1 = Enable>\n");
}

static ssize_t proc_set_serdes_vi_prbs(struct file *file, const char *buff, size_t len, loff_t *offset)
{
    char input[PROC_CMD_MAX_LEN] = {};
    uint32_t prbs_func, prbs_type, prbs_enable;

    if (len > PROC_CMD_MAX_LEN)
        len = PROC_CMD_MAX_LEN;

    if (copy_from_user(input, buff, len) != 0)
        return -EFAULT;

    if (strncasecmp(input, "help", 4) == 0)
    {
        vi_prbs_help();
        return len;
    }

    if ((sscanf(input, "%d %d %d", &prbs_func, &prbs_type, &prbs_enable) != 3)
        || (prbs_func < 1) || (prbs_func > 3) || (prbs_type > 5) || (prbs_enable > 1))
    {
        __logError("Error format!");
        vi_prbs_help();
        return -EFAULT;
    }

    if (prbs_enable) mark_prbs_generator_enabled(prbs_enable); /* to eliminate on_sync_loss.job interference */

    if (prbs_func & 1) /* prbs generator */
    {
        struct serdes_vi_msg msg = {0};
        struct serdes_vi_msg resp;
        
        if (!prbs_enable) trxbus_prbs_set(wantop_bus_get(), 0);

        snprintf(msg.job_name, sizeof(msg.job_name), "onu_vi_prbs_generator.job");
        msg.args[0] = get_serdes_vi_pon_type();
        msg.args[1] = get_serdes_vi_pon_mode();
        msg.args[2] = prbs_type;
        msg.args[3] = prbs_enable;
        if (serdes_vi_call_sync(&msg, &resp))
        {
            __logError("Failed to invoke PRBS generator");
        }

        if (prbs_enable) trxbus_prbs_set(wantop_bus_get(), 1);
    }

    if (prbs_func & 2) /* prbs checker */
    {
        struct serdes_vi_msg msg = {0};
        struct serdes_vi_msg resp;
        
        snprintf(msg.job_name, sizeof(msg.job_name), "onu_vi_prbs_checker.job");
        msg.args[0] = get_serdes_vi_pon_type();
        msg.args[1] = get_serdes_vi_pon_mode();
        msg.args[2] = prbs_type;
        msg.args[3] = prbs_enable;
        if (serdes_vi_call_sync(&msg, &resp))
        {
            __logError("Failed to invoke PRBS checker");
        }
    }

    if (!prbs_enable) mark_prbs_generator_enabled(prbs_enable); /* to allow on_sync_loss.job */
    
    return len;
}

static void display_help(void)
{
    int off = 0;
    off += HELP_PRINTK(off, "    Params: <diag diag_level> | <ln_st_legd>\n");
    off += HELP_PRINTK(off, "    - diag: display diag data\n"
                            "    - diag_level: <0 - 19>\n"
                            "    - ln_st_legd: display lane state legend\n");
}

static ssize_t proc_set_serdes_display(struct file *file, const char *buff, size_t len, loff_t *offset)
{
    char input[PROC_CMD_MAX_LEN] = {0}, *ptr;

    if (len > PROC_CMD_MAX_LEN)
        len = PROC_CMD_MAX_LEN;

    if (copy_from_user(input, buff, len) != 0)
        return -EFAULT;

    if (strncasecmp(input, "help", 4) == 0)
    {
        display_help();
        return len;
    }

    if (strncasecmp(input, "diag", 4) == 0)
    {
        uint32_t  diag_level;
        ptr = &input[4];
        if (sscanf(ptr, "%d", &diag_level) != 1)
        {
            __logError("Error format!");
            display_help();
            return -EFAULT;
        }
        __logDebug("diag_level=%d\n", diag_level);
    }
    else if (strncasecmp(input, "ln_st_legd", 10) == 0)
    {
        /* TBD */
    }
    else
    {
        __logError("Unknow cmds: %s\n", input);
        display_help();
        return -EFAULT;
    }

    return len;
}

static ssize_t proc_get_serdes_tx_amp(struct file *file, char *buff, size_t len, loff_t *offset)
{
    int ret = 0;

    /* new implementation via vi_scripts */
    return ret;
}

static ssize_t proc_set_serdes_tx_amp(struct file *file, const char *buff, size_t len, loff_t *offset)
{
    /* new implementation via vi_scripts */
    return len;
}

static ssize_t proc_get_serdes_tx_fir(struct file *file, char *buff, size_t len, loff_t *offset)
{
    int ret = 0;
    char kbuf[16];
    int copied;

    if (0 == *offset)
    {
        __logDebug("requested tx-fir type %d\n", g_fir_type);
        copied = sprintf(kbuf, "%d", get_tx_fir_by_type(g_fir_type));
        if ((copied >= len) || copy_to_user(buff, kbuf, copied))
            return - EFAULT;
        *offset += copied;
        ret = *offset;
    }
    return ret;
}

#if defined(CONFIG_BCM968850)
#define TX_FIR_TYPE_MAX 5
#else
#define TX_FIR_TYPE_MAX 4
#endif

static void tx_fir_help(void)
{
    int off = 0;
    off += HELP_PRINTK(off, "    Params: `TX-FIR type` [`value`]\n");
#if defined(CONFIG_BCM968850)
    off += HELP_PRINTK(off, "    - TX-FIR type (for both set and get): - 0:TAP0 1:TAP1 2:TAP2 3:TAP3 4:TAP4 5:TAP5\n");
#else
    off += HELP_PRINTK(off, "    - TX-FIR type (for both set and get): - 0:pre 1:main 2:post1 3:post2 4:post3\n");
#endif
    off += HELP_PRINTK(off, "    - [value]: optional parameter - value to set in decimal\n");
}

static ssize_t proc_set_serdes_tx_fir(struct file *file, const char *buff, size_t len, loff_t *offset)
{
    char input[PROC_CMD_MAX_LEN] = {};
    int16_t val;
    int ret = 0;

    if (len > PROC_CMD_MAX_LEN)
        len = PROC_CMD_MAX_LEN;

    if (copy_from_user(input, buff, len) != 0)
        return -EFAULT;

    if (strncasecmp(input, "help", 4) == 0)
    {
        tx_fir_help();
        return len;
    }

    ret = sscanf(input, "%d %hd", &g_fir_type, &val); /* ret can be 2 at most */

    if ((ret < 1) || (g_fir_type < 0) || (g_fir_type > TX_FIR_TYPE_MAX))
    {
        __logError("Error format!");
        tx_fir_help();
        return -EFAULT;
    }

    if (ret == 2)
    {
        if (set_tx_fir_by_type(g_fir_type, val))
            return -EFAULT;
    }
    return len;
}

static void rmt_lpbk_help(void)
{
    HELP_PRINTK(0, "    Params: enable<0:disable 1:enable>\n");
}

static ssize_t proc_set_serdes_rmt_lpbk(struct file *file, const char *buff, size_t len, loff_t *offset)
{
    char input[PROC_CMD_MAX_LEN] = {};
    uint32_t val;
    int ret = 0;

    if (len > PROC_CMD_MAX_LEN)
        len = PROC_CMD_MAX_LEN;

    if (copy_from_user(input, buff, len) != 0)
        return -EFAULT;

    if (strncasecmp(input, "help", 4) == 0)
    {
        rmt_lpbk_help();
        return len;
    }

    ret = sscanf(input, "%d", &val);

    if (ret >= 1)
    {
        if ((wan_serdes_type_get() == SERDES_WAN_TYPE_AE) || (wan_serdes_type_get() == SERDES_WAN_TYPE_AE_2_5G) ||
            (wan_serdes_type_get() == SERDES_WAN_TYPE_AE_10G) || (wan_serdes_type_get() == SERDES_WAN_TYPE_AE_5G) ||
            (wan_serdes_type_get() == SERDES_WAN_TYPE_AE_2_5G_R))
            ; /* TBD */
        else
            __logError("Unsupported wan serdes type!\n");
    }
    else
    {
        __logError("Error format!");
        rmt_lpbk_help();
        return -EFAULT;
    }

    return len;
};

static ssize_t proc_set_serdes_eye(struct file *file, const char *buff, size_t len, loff_t *offset)
{
    char input[PROC_CMD_MAX_LEN] = {};

    if (len > PROC_CMD_MAX_LEN)
        len = PROC_CMD_MAX_LEN;

    if (copy_from_user(input, buff, len) != 0)
        return -EFAULT;

    if (strncasecmp(input, "help", 4) == 0)
    {
        HELP_PRINTK(0, "    No Params\n");
        return len;
    }

    if ((wan_serdes_type_get() == SERDES_WAN_TYPE_EPON_10G_SYM) || (wan_serdes_type_get() == SERDES_WAN_TYPE_NGPON_10G_10G))
    {
        serdes_eye_graph_display();
    }
    else
    {
        __logError("eye graph supported only in symmetric 10G SERDES mode");
    }
    return len;
}

static ssize_t proc_set_serdes_job(struct file *file, const char *buff, size_t len, loff_t *offset)
{
    char input[PROC_CMD_MAX_LEN] = {};
    size_t l;

    if (len > PROC_CMD_MAX_LEN)
        len = PROC_CMD_MAX_LEN;

    if (copy_from_user(input, buff, len) != 0)
        return -EFAULT;

    l = strnlen(input, len);
    if (l > 1)
        input[l - 1] = 0; /* remove the `\n` at the end */

    if (strncasecmp(input, "help\0", 5) == 0)
    {
        HELP_PRINTK(0, "    Params: filename.job [optional 32-bit decimal arguments separated by space delimiter]\n");
        return len;
    }

    /* Execute generic serdes job using legacy wrapper */
    if (netlink_invoke_serdes_job(input) != 0)
    {
        __logError("Failed to execute serdes job: '%s'", input);
    }

    return len;
}

static ssize_t proc_get_serdes_job(struct file *file, char *buff, size_t len, loff_t *offset)
{
    __logError("Unsupported!");
    return 0;
}

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
#ifdef LOAD_MERLIN_UCODE
/* MDIO Device and Register Address ranges */
#define MDIO_RANGE1_START  0x801B4400
#define MDIO_RANGE1_END    0x801B4FFF
#define MDIO_RANGE1_REG_BASE  0x9100

#define MDIO_RANGE2_START  0x801C0C00
#define MDIO_RANGE2_END    0x801C17FF
#define MDIO_RANGE2_REG_BASE  0xC300

#define MDIO_RANGE3_START  0x801C4000
#define MDIO_RANGE3_END    0x801CFFFF
#define MDIO_RANGE3_REG_BASE  0xD000

/*
 * Get MDIO Device Address from encoded address
 * Rules:
 * - Range 0x801B4400-0x801B4FFF: Device = 3
 * - Range 0x801C0C00-0x801C17FF: Device = 3
 * - Range 0x801C4000-0x801CFFFF: Device = 1
 */
static inline uint16_t mdio_get_dev(uint32_t encoded)
{
    if ((encoded >= MDIO_RANGE1_START) && (encoded <= MDIO_RANGE1_END))
    {
        return 3;
    }
    else if ((encoded >= MDIO_RANGE2_START) && (encoded <= MDIO_RANGE2_END))
    {
        return 3;
    }
    else if ((encoded >= MDIO_RANGE3_START) && (encoded <= MDIO_RANGE3_END))
    {
        return 1;
    }
    
    /* Default fallback - should not reach here with valid addresses */
    __logError("Invalid MDIO address range: 0x%08x", encoded);
    return 0;
}

/*
 * Get MDIO Register Address from encoded address
 * Rules:
 * - Range 0x801B4400-0x801B4FFF: Register addresses start at 0x9100
 * - Range 0x801C0C00-0x801C17FF: Register addresses start at 0xC300
 * - Range 0x801C4000-0x801CFFFF: Register addresses start at 0xD000
 */
static inline uint16_t mdio_get_reg(uint32_t encoded)
{
    if ((encoded >= MDIO_RANGE1_START) && (encoded <= MDIO_RANGE1_END))
    {
        /* Range 1: Register base 0x9100 */
        return (uint16_t)(((encoded - MDIO_RANGE1_START) / 4) + MDIO_RANGE1_REG_BASE);
    }
    else if ((encoded >= MDIO_RANGE2_START) && (encoded <= MDIO_RANGE2_END))
    {
        /* Range 2: Register base 0xC300 */
        return (uint16_t)(((encoded - MDIO_RANGE2_START) / 4) + MDIO_RANGE2_REG_BASE);
    }
    else if ((encoded >= MDIO_RANGE3_START) && (encoded <= MDIO_RANGE3_END))
    {
        /* Range 3: Register base 0xD000 */
        return (uint16_t)(((encoded - MDIO_RANGE3_START) / 4) + MDIO_RANGE3_REG_BASE);
    }
    
    /* Default fallback - should not reach here with valid addresses */
    __logError("Invalid MDIO address range: 0x%08x", encoded);
    return 0;
}

static ssize_t proc_set_serdes_mdio(struct file *file, const char *buff, 
                                     size_t len, loff_t *offset)
{
    char input[PROC_CMD_MAX_LEN] = {};
    uint32_t encoded_addr;
    uint16_t dev, reg, val;
    int ret, num_args;
    
    if (len > PROC_CMD_MAX_LEN)
        len = PROC_CMD_MAX_LEN;
    
    if (copy_from_user(input, buff, len) != 0)
        return -EFAULT;
    
    if (strncasecmp(input, "help", 4) == 0)
    {
        int off = 0;
        off += HELP_PRINTK(off, "    MDIO Clause 45 register access\n");
        off += HELP_PRINTK(off, "    Read Usage:\n");
        off += HELP_PRINTK(off, "      echo <encoded_addr> > /proc/serdes_wan/mdio\n");
        off += HELP_PRINTK(off, "      (Result prints immediately to console)\n");
        off += HELP_PRINTK(off, "    Write Usage:\n");
        off += HELP_PRINTK(off, "      echo <encoded_addr> <value> > /proc/serdes_wan/mdio\n");
        off += HELP_PRINTK(off, "      (Confirmation prints immediately to console)\n");
        off += HELP_PRINTK(off, "    Parameters:\n");
        off += HELP_PRINTK(off, "      encoded_addr: 32-bit value containing dev and reg\n");
        off += HELP_PRINTK(off, "      value:        16-bit register value (hex or decimal)\n");
        off += HELP_PRINTK(off, "    View output with: dmesg | tail\n");
        return len;
    }
    
    num_args = sscanf(input, "%i %hi", &encoded_addr, &val);
    
    if (num_args == 1)
    {
        /* Read command: Perform MDIO read and print result immediately */
        phy_dev_t *phy_dev;
        uint16_t read_val;
        
        /* Get phy_dev through exported function */
        phy_dev = get_pon_phy_dev();
        if (!phy_dev)
        {
            __logError("MDIO_READ_ERROR: phy_dev not initialized");
            return -EFAULT;
        }
        
        /* Decode the address using helper functions */
        dev = mdio_get_dev(encoded_addr);
        reg = mdio_get_reg(encoded_addr);

        if (dev == 0 || reg == 0)
        {
            __logError("Invalid MDIO address: 0x%08x", encoded_addr);
            return -EFAULT;
        }
        
        __logDebug("Reading MDIO: encoded=0x%08x, dev=%d, reg=0x%04x", 
                   encoded_addr, dev, reg);
        
        /* Perform the MDIO read using phy_dev_c45_read() */
        ret = phy_dev_c45_read(phy_dev, dev, reg, &read_val);
        if (ret != 0)
        {
            /* Store error result for userspace retrieval */
            mutex_lock(&g_mdio_result_lock);
            snprintf(g_mdio_last_result, sizeof(g_mdio_last_result),
                     "MDIO_READ_ERROR dev=%d reg=0x%04x ret=%d\n", 
                     dev, reg, ret);
            g_mdio_result_valid = 1;
            mutex_unlock(&g_mdio_result_lock);
            
            __logError("MDIO_READ_ERROR dev=%d reg=0x%04x ret=%d", 
                       dev, reg, ret);
            return -EFAULT;
        }
        
        /* Store result for userspace retrieval and print to console */
        /* Format: MDIO_READ_OK dev=<n> reg=0x<hex> val=0x<hex> */
        mutex_lock(&g_mdio_result_lock);
        snprintf(g_mdio_last_result, sizeof(g_mdio_last_result),
                 "MDIO_READ_OK dev=%d reg=0x%04x val=0x%04x\n", 
                 dev, reg, read_val);
        g_mdio_result_valid = 1;
        mutex_unlock(&g_mdio_result_lock);
        
        __logDebug("MDIO_READ_OK dev=%d reg=0x%04x val=0x%04x", 
                  dev, reg, read_val);
        
        return len;
    }
    else if (num_args == 2)
    {
        /* Write command: Perform MDIO write immediately */
        phy_dev_t *phy_dev;
        
        /* Get phy_dev through exported function */
        phy_dev = get_pon_phy_dev();
        if (!phy_dev)
        {
            __logError("MDIO_WRITE_ERROR: phy_dev not initialized");
            return -EFAULT;
        }
        
        /* Decode the address using helper functions */
        dev = mdio_get_dev(encoded_addr);
        reg = mdio_get_reg(encoded_addr);
        
        __logDebug("Writing MDIO: encoded=0x%08x, dev=%d, reg=0x%04x, val=0x%04x", 
                   encoded_addr, dev, reg, val);
        
        /* Perform the MDIO write using phy_dev_c45_write() */
        ret = phy_dev_c45_write(phy_dev, dev, reg, val);
        if (ret != 0)
        {
            /* Store write error for userspace retrieval */
            mutex_lock(&g_mdio_result_lock);
            snprintf(g_mdio_last_result, sizeof(g_mdio_last_result),
                     "MDIO_WRITE_ERROR dev=%d reg=0x%04x val=0x%04x ret=%d\n", 
                     dev, reg, val, ret);
            g_mdio_result_valid = 1;
            mutex_unlock(&g_mdio_result_lock);
            
            __logError("MDIO_WRITE_ERROR dev=%d reg=0x%04x val=0x%04x ret=%d", 
                       dev, reg, val, ret);
            return -EFAULT;
        }
        
        /* Store write confirmation for userspace retrieval and print to console */
        /* Format: MDIO_WRITE_OK dev=<n> reg=0x<hex> val=0x<hex> */
        mutex_lock(&g_mdio_result_lock);
        snprintf(g_mdio_last_result, sizeof(g_mdio_last_result),
                 "MDIO_WRITE_OK dev=%d reg=0x%04x val=0x%04x\n", 
                 dev, reg, val);
        g_mdio_result_valid = 1;
        mutex_unlock(&g_mdio_result_lock);
        
        __logDebug("MDIO_WRITE_OK dev=%d reg=0x%04x val=0x%04x", 
                  dev, reg, val);
        return len;
    }
    else
    {
        __logError("Error: Invalid format. Expected: <encoded_addr> [<value>]");
        return -EFAULT;
    }
}

static ssize_t proc_get_serdes_mdio(struct file *file, char *buff, 
                                     size_t len, loff_t *offset)
{
    int copied;
    char kbuf[256];
    
    if (0 == *offset)
    {
        mutex_lock(&g_mdio_result_lock);
        
        if (g_mdio_result_valid)
        {
            /* Return stored MDIO operation result */
            copied = snprintf(kbuf, sizeof(kbuf), "%s", g_mdio_last_result);
        }
        else
        {
            /* No operation performed yet */
            copied = snprintf(kbuf, sizeof(kbuf), 
                             "No MDIO operation performed yet.\n"
                             "Usage:\n"
                             "  Read:  echo 0x<addr> > /proc/serdes_wan/mdio\n"
                             "  Write: echo 0x<addr> 0x<val> > /proc/serdes_wan/mdio\n"
                             "Then:  cat /proc/serdes_wan/mdio\n");
        }
        
        mutex_unlock(&g_mdio_result_lock);
        
        if ((copied >= len) || copy_to_user(buff, kbuf, copied))
            return -EFAULT;
        *offset += copied;
        return *offset;
    }
    
    return 0;
}
#endif
#endif

int serdes_proc_init(void)
{
    struct proc_dir_entry *p1;
    struct proc_dir_entry *p2;

    p1 = proc_mkdir("serdes_wan", NULL);
    if (!p1)
    {
        __logError("failed to create /proc/serdes_wan !");
        return -1;
    }
    g_proc_serdes_root = p1;

    p2 = proc_create("help", S_IWUSR | S_IRUSR, p1, &serdes_help_proc);
    if (!p2)
    {
        __logError("failed to create /proc/serdes_wan/help !");
        return -1;
    }

    p2 = proc_create("reinit", S_IWUSR | S_IRUSR, p1, &serdes_reinit_proc);
    if (!p2)
    {
        __logError("failed to create /proc/serdes_wan/reinit !");
        return -1;
    }

    p2 = proc_create("prbs", S_IWUSR | S_IRUSR, p1, &serdes_prbs_proc);
    if (!p2)
    {
        __logError("failed to create /proc/serdes_wan/prbs !");
        return -1;
    }

    p2 = proc_create("vi_prbs", S_IWUSR | S_IRUSR, p1, &serdes_vi_prbs_proc);
    if (!p2)
    {
        __logError("failed to create /proc/serdes_wan/vi_prbs !");
        return -1;
    }

    p2 = proc_create("display", S_IWUSR | S_IRUSR, p1, &serdes_display_proc);
    if (!p2)
    {
        __logError("failed to create /proc/serdes_wan/display !");
        return -1;
    }

    p2 = proc_create("tx_amp", S_IWUSR | S_IRUSR, p1, &serdes_tx_amp_proc);
    if (!p2)
    {
        __logError("failed to create /proc/serdes_wan/tx_amp !");
        return -1;
    }

    p2 = proc_create("tx_fir", S_IWUSR | S_IRUSR, p1, &serdes_tx_fir_proc);
    if (!p2)
    {
        __logError("failed to create /proc/serdes_wan/tx_fir !");
        return -1;
    }

    p2 = proc_create("rmt_lpbk", S_IWUSR | S_IRUSR, p1, &serdes_rmt_lpbk_proc);
    if (!p2)
    {
        __logError("failed to create /proc/serdes_wan/rmt_lpbk !");
        return -1;
    }

    p2 = proc_create("eye_graph", S_IWUSR | S_IRUSR, p1, &serdes_eye_proc);
    if (!p2)
    {
        __logError("failed to create /proc/serdes_wan/eye_graph !");
        return -1;
    }

    p2 = proc_create("job", S_IWUSR | S_IRUSR, p1, &serdes_job_proc);
    if (!p2)
    {
        __logError("failed to create /proc/serdes_wan/job !");
        return -1;
    }

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
#ifdef LOAD_MERLIN_UCODE
    p2 = proc_create("mdio", S_IWUSR | S_IRUSR, p1, &serdes_mdio_proc);
    if (!p2)
    {
        __logError("failed to create /proc/serdes_wan/mdio !");
        return -1;
    }
#endif
#endif

    return 0;
}

void serdes_proc_uninit(void)
{
   if (g_proc_serdes_root)
   {
      proc_remove(g_proc_serdes_root);
      g_proc_serdes_root = NULL;
   }
}
