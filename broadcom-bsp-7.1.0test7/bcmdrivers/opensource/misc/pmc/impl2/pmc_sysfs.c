/*
<:copyright-BRCM:2022:DUAL/GPL:standard

   Copyright (c) 2022 Broadcom
   All Rights Reserved

Unless you and Broadcom execute a separate written software license
agreement governing use of this software, this software is licensed
to you under the terms of the GNU General Public License version 2
(the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
with the following added to such license:

   As a special exception, the copyright holders of this software give
   you permission to link this software with independent modules, and
   to copy and distribute the resulting executable under terms of your
   choice, provided that you also meet, for each linked independent
   module, the terms and conditions of the license of that module.
   An independent module is a module which is not derived from this
   software.  The special exception does not apply to any modifications
   of the software.

Not withstanding the above, under no circumstances may you combine
this software in any way with any other Broadcom software provided
under a license other than the GPL, without Broadcom's express prior
written consent.

:>
*/
/****************************************************************************
 *
 * Author: Dima Mamut <dima.mamut@broadcom.com>
*****************************************************************************/

#include <linux/gfp.h>
#include <linux/kobject.h>
#include <linux/slab.h>
#include <linux/sysfs.h>
#include <linux/version.h>
#include "pmc_drv.h"
#include "pmc_rpc.h"
#include "avs_svc.h"
#include "bcm_ubus4.h"
#include <linux/delay.h>
#include <linux/irqflags.h>
#include <asm/io.h>
#include <linux/dma-mapping.h>
#include "bcm_memc.h"
#include "pmc_core_api.h"
#include "clk_rst.h"
#include "ba_rpc_svc.h"

#ifdef CONFIG_PM
extern struct kobject *power_kobj; 
#else
struct kobject *power_kobj = NULL;
#endif

#define SKS_CERT_PROV_NAME "sks_cert_provision"
#define SVN_CERT_VAL_NAME  "svn_cert_validate"
#define STAGING_BUF_SIZE   (64 * 1024)

static uint8_t *staging_buffer;
static uint32_t staging_len;
static int cert_count;
static DEFINE_MUTEX(sks_cert_mutex);

int sec_process_staging_buffer(uint8_t *staging_buffer, uint32_t *staging_len, int *cert_count);
int sec_svn_process_staging_buffer(uint8_t *staging_buffer, uint32_t *staging_len, int *cert_count);

struct bpcm_attribute {
        struct attribute attr;
        ssize_t (*show)(struct kobject *kobj, struct kobj_attribute *attr,
                        char *buf);
        ssize_t (*store)(struct kobject *kobj, struct kobj_attribute *attr,
                         const char *buf, size_t count);
        int param;
};

struct sec_attribute {
    struct attribute attr;
    ssize_t (*get)(struct kobject *kobj, struct kobj_attribute *attr,
                    char *buf);
    ssize_t (*set)(struct kobject *kobj, struct kobj_attribute *attr,
                     const char *buf, size_t count);
    int param;
};

static uint8_t avs_svc_msg_get_retcode(rpc_msg *msg)
{
    return (uint8_t)msg->data[2];
}

static ssize_t convert_result(char *buf, int sel, int value)
{
	static const char *name[] = {
        [kDIE_TEMP] = "DieTemp",
        [kCORE_VIN] = "VIN Core",
        [kCPU_VIN]  = "VIN CPU",
        [kCPU_FREQ] = "CPU Freq",
        [k_VIN_1p8] = "1p8V",
        [k_VIN_3p3] = "3p3V",
        [k_VIN_1p2] = "1p2V",
        [k_VIN_1p88]= "1p88V",
        [k_VIN_VDDM]= "VDDM",
        [k_VIN_ANALOG] = "0p75A"
	};
	static const char *suffix[] = {
        [kDIE_TEMP] = "�C",
        [kCORE_VIN] = "V",
        [kCPU_VIN]  = "V",
        [kCPU_FREQ] = "GHz",
        [kCPU_FREQ_MHz] = "MHz",
        [k_VIN_1p8] = "V",
        [k_VIN_3p3] = "V",
        [k_VIN_1p2] = "V",
        [k_VIN_1p88] = "V",
        [k_VIN_VDDM] = "V",
        [k_VIN_ANALOG] = "V",
    };

	int i, f, len = 0;

	while (*buf) {
		len++;
		buf++;
	}

	if (sel < kDIE_TEMP || sel >= k_SENSE_MAX)
		return len;

    i = value/1000;
    f = (value > 0 ? value : -value) % 1000;

    if ((i == 0) && (sel == kCPU_FREQ))
    {
        return len + sprintf(buf, "%s: %03d %s\n", name[sel], f, suffix[sel+1]);
    }
    return len + sprintf(buf, "%s: %d.%03d %s\n", name[sel], i, f, suffix[sel]);
}

static ssize_t get_sensor(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
    struct bpcm_attribute *prm = (struct bpcm_attribute *) kattr;
    int ret = 0;
    uint32_t val;
    uint32_t sensor;
    uint32_t mask = 0xffff;

    switch (prm->param)
    {
    case kDIE_TEMP:
        sensor = 0;
        mask = 0xffffffff;
        break;
    case kCORE_VIN:
        sensor = 2;
        break;
    case kCPU_VIN:
        sensor = 1;
        break;
    case k_VIN_1p8:
        sensor = 3;
        break;
    case k_VIN_3p3:
        sensor = 4;
        break;
    case k_VIN_1p2:
        sensor = 5;
        break;
    case k_VIN_VDDM: /* For 68375 */
        sensor = 4;
        break;
    case k_VIN_ANALOG: /* For 68375 */
        sensor = 5;
        break;
    default:
        sensor = prm->param;
    }

    ret = bcm68xx_get_sensor(sensor, &val, NULL);
    if (ret)
        return sprintf(buf, "ERROR: avs_svc: failure (%d)\n", ret);

    return convert_result(buf, prm->param, (val & mask));
}

static ssize_t get_vin(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
    uint32_t val;
    uint32_t mask = 0xffff;
    int ret = 0;

    ret = bcm68xx_get_sensor(1, &val, NULL);
    if (ret)
        return sprintf(buf, "ERROR: avs_svc: failure (%d)\n", ret);

    convert_result(buf, kCPU_VIN, (val & mask));

    ret = bcm68xx_get_sensor(2, &val, NULL);
    if (ret)
        return sprintf(buf, "ERROR: avs_svc: failure (%d)\n", ret);

    return convert_result(buf, kCORE_VIN, (val & mask));
}

static ssize_t get_rescal(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
    int rcal = 0;
    int rc;
    rc = GetRCalSetting_1UM_VERT(&rcal);
    if (rc)
        return sprintf(buf, "ERROR: Get rescal failure (%d)\n", rc);

    return sprintf(buf, "Rcal result 0x%x\n", rcal);
}

static ssize_t avs_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
    struct bpcm_attribute *prm = (struct bpcm_attribute *) kattr;
    rpc_msg msg;
    int ret = 0;

    rpc_msg_init(&msg, RPC_SERVICE_AVS, AVS_SVC_GET_DATA ,RPC_SERVICE_VER_AVS_GET_DATA, 0, 0, 0);
    msg.data[0] = prm->param;

    ret = pmc_svc_request(&msg, avs_svc_msg_get_retcode);
    if (ret)
        return sprintf(buf, "ERROR: avs_svc: failure (%d)\n", ret);

    return convert_result(buf, prm->param, msg.data[1]);
}

static ssize_t avs_info(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
    struct bpcm_attribute *prm = (struct bpcm_attribute *) kattr;
    int i;
    ssize_t len = 0;
    int val, h, f;
    int ret = 0;

    for (i = 1; i <= prm->param; i++)
    {
        rpc_msg msg;
        rpc_msg_init(&msg, RPC_SERVICE_AVS, AVS_SVC_GET_DATA ,RPC_SERVICE_VER_AVS_GET_DATA, kCPU_FREQ, 0, 0);
        msg.data[0] += i;

        ret = pmc_svc_request(&msg, avs_svc_msg_get_retcode);
        if (ret)
        {
            return sprintf(buf, "ERROR: avs_svc: failure (%d)\n", ret);
        }

        val = msg.data[1];

        h = val/1000;
        f = (val > 0 ? val : -val) % 1000;

        len += sprintf(&buf[len], "%d.%03d ", h, f);
    }
    len += sprintf(&buf[len], "\n");

    return len;
}

static char* avs_mode2str(uint32_t mode)
{
    switch (mode) 
    {
    case AVS_MODE:
        return "AVS";
    case DFS_MODE:
        return "DFS";
    case DVS_MODE:
        return "DVS";
    case DVFS_MODE:
        return "DVFS";
    default:
        return "Unknown";
    }
}

static ssize_t dvfs_mode_get(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
    int ret = 0;
    size_t len = 0;
    uint32_t mode, pmap, cur_state;

    ret = bcm68xx_get_pmap(&mode, &pmap, &cur_state, NULL, NULL);
    if (ret)
    {
        len = sprintf(buf, "ERROR: get_pmap failed (%d)\n", ret);
    }
    else
    {
        len = sprintf(buf, "Running mode %s PMAP %d State %d\n",
            avs_mode2str(mode), pmap, cur_state); 
    }
    
    return len;
}

static ssize_t dvfs_mode_set(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
    int ret = 0;
    ssize_t res = count;
    uint32_t mode;
    char s_mode[16];

    sscanf(buf, "%5s", s_mode);

    if (strcmp(s_mode, "avs") == 0)
        mode = AVS_MODE;
    else if (strcmp(s_mode, "dfs") == 0)
        mode = DFS_MODE;
    else if (strcmp(s_mode, "dvfs") == 0)
        mode = DVFS_MODE;
    else 
    {
        printk("The %s mode is not supported. (avs|dfs|dvfs)\n", s_mode);
        res = -EINVAL;
        goto exit;
    }

    ret = bcm68xx_set_pmap(mode, 0, NULL);
    if (ret)
    {
        printk("ERROR: set_pmap: failed (%d)\n", ret);
        res = ret;
    }

exit:
    return res;
}

static ssize_t dvfs_pstate_get(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
    int ret = 0;
    size_t len = 0;
    uint32_t cur, total;

    ret = bcm68xx_get_pstate(0, &cur, &total, NULL);
    if (ret)
    {
        len = sprintf(buf, "ERROR: get_pstate: failed (%d)\n", ret);
    }
    else
    {
        len = sprintf(buf, "Current P_STATE: %d (0 ... %d)\n", cur, total - 1 ); 
    }
    
    return len;
}

static ssize_t dvfs_pstate_set(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
    unsigned value;
    int ret = 0;
    char s_value[16];
    ssize_t res = count;

    sscanf(buf, "%s", s_value);
    if (kstrtouint(s_value, 0, &value)) {
        printk("%s: not a number\n", buf);
        res = -EINVAL;
        goto exit;
    }

    ret = bcm68xx_set_pstate(value, 0, NULL);
    if (ret)
    {
        printk("ERROR: set_pstate: failed (%d)\n", ret);
        res = ret;
    }

exit:
    return res;
}

#define CORE_AVS_FULL 0
#define CORE_AVS_BASE 1
#define CORE_AVS_IDLE 2
static ssize_t dvfs_core_pstate_set(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
    unsigned value;
    int ret = 0;
    char s_value[16];
    ssize_t res = count;

    sscanf(buf, "%s", s_value);
    if (strcmp(s_value, "full") == 0)
        value = CORE_AVS_FULL;
    else if (strcmp(s_value, "base") == 0)
        value = CORE_AVS_BASE;
    else if (strcmp(s_value, "idle") == 0)
        value = CORE_AVS_IDLE;
    else 
    {
        printk("The %s mode is not supported. (full|base|idle)\n", s_value);
        res = -EINVAL;
        goto exit;
    }

    ret = bcm68xx_set_pstate(value, 3, NULL);
    if (ret)
    {
        printk("ERROR: set_pstate: failed (%d)\n", ret);
        res = ret;
    }

exit:
    return res;
}

static ssize_t dvfs_pstates_get(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
    int ret = 0;
    size_t len = 0;
    uint32_t cur, total;
    int i;

    ret = bcm68xx_get_pstate(0, &cur, &total, NULL);
    if (ret)
    {
        len = sprintf(buf, "ERROR: get_pstate: failed (%d)\n", ret);
        goto exit;
    }
    for (i = 0; i < total; i++)
    {
        uint32_t freq;

        freq = 0;
        ret = bcm68xx_get_cpu_freq(i, &freq, NULL);
        if (ret)
        {
            len = sprintf(buf, "ERROR: get_cpu_freq for %d state: failed (%d)\n", i, ret);
            goto exit;
        }

        len += sprintf(buf + len, " %c %d: %d MHz\n", i == cur ? '*' : ' ', i, freq); 
    }
    
exit:
    return len;
}

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
static ssize_t dvfs_ubus_freq_get(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
    int ret = 0;
    size_t len = 0;
    uint32_t freq;

    ret = get_ubus_freq( &freq);
    if (ret)
    {
        len = sprintf(buf, "ERROR: get_ubus_freq: failed (%d)\n", ret);
        goto exit;
    }

    len += sprintf(buf + len, " Ubus running @ %d MHz clock\n", freq); 
exit:
    return len;
}

static ssize_t dvfs_rdp_freq_get(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
    int ret = 0;
    size_t len = 0;
    uint32_t freq;

    ret = get_rdp_freq( &freq);
    if (ret)
    {
        len = sprintf(buf, "ERROR: get_rdp_freq: failed (%d)\n", ret);
        goto exit;
    }

    len += sprintf(buf + len, " RDP running @ %d MHz clock\n", freq); 
exit:
    return len;
}
#endif

static ssize_t dvfs_core_pstates_get(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
    int ret = 0;
    size_t len = 0;
    uint32_t cur;

    ret = bcm68xx_get_pstate(3, &cur, NULL, NULL);
    if (ret)
    {
        len = sprintf(buf, "ERROR: get_pstate: failed (%d)\n", ret);
        goto exit;
    }

    len = sprintf(buf, "Core AVS %s is set\n", cur == CORE_AVS_BASE ? "Base": cur == CORE_AVS_IDLE ? "Idle":"Full");
    
exit:
    return len;
}

static ssize_t sec_state_get(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
    int ret = -1;
    size_t len = 0;

    ret = bcm_rpc_ba_get_sec_state();
    if ((1 != ret) && (4 != ret))
    {
        len = sprintf(buf, "ERROR: sec_state_get: failed (%d)\n", ret);
        goto exit;
    }

    len = sprintf(buf, "Security State: %s\n", ((4 == ret) ? "sec" : "unsec"));

exit:
    return len;
}

static ssize_t svn_commit_get(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
    int ret = -1;
    size_t len = 0;
    char svn_buf[SVN_STATE_BUF_SIZE];

    ret = bcm_rpc_ba_get_svn_state(svn_buf, sizeof(svn_buf));
    if (ret < 0)
    {
        len = printk(buf, "ERROR: svn_commit_get: failed (%d)\n", ret);
        goto exit;
    }

    len = sprintf(buf, "Gen4 Secure Version Numbers %s", svn_buf);

exit:
    return len;
}

static ssize_t svn_commit_set(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
    ssize_t ret = -1;
    unsigned value;
    char s_value[8];

    sscanf(buf, "%7s", s_value);
    if (kstrtouint(s_value, 0, &value)) {
        printk("ERROR: svn_commit_set: %s: not a number\n", buf);
        ret = -EINVAL;
        goto exit;
    }

    if (1 != value) {
        printk("ERROR: svn_commit_set: value should be 1\n");
        ret = -EINVAL;
        goto exit;
    }

    ret = bcm_rpc_ba_svn_commit();
    if (ret)
    {
        printk("ERROR: svn_commit_set: failed (%d)\n", (int)ret);
        ret = -EIO;
        goto exit;
    }

    ret = count;

exit:
    return ret;
}

static ssize_t sks_stats_get(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
    int ret = -1;
    size_t len = 0;
    struct sks_stats stats;

    ret = bcm_rpc_sec_get_sks_stats(&stats);
    if (ret)
    {
        len = sprintf(buf, "ERROR: sks_stats_get: failed (%d)\n", ret);
        goto exit;
    }

    len = sprintf(buf, "Gen4 Secure Key Store version:%d, entries:%d, epoch:%d\n", stats.version, stats.entries, stats.epoch);

exit:
    return len;
}

#if (LINUX_VERSION_CODE < KERNEL_VERSION(6,15,0))
static ssize_t sks_cert_provision_write(struct file *filp, struct kobject *kobj, struct bin_attribute *attr, char *buf, loff_t off, size_t count)
#else
static ssize_t sks_cert_provision_write(struct file *filp, struct kobject *kobj, const struct bin_attribute *attr, char *buf, loff_t off, size_t count)
#endif
{
    int ret = -1;

    mutex_lock(&sks_cert_mutex);

    if (off == 0)
    {
        staging_len = 0;
        cert_count = 0;
    }

    if (staging_len + count > STAGING_BUF_SIZE)
    {
        ret = -ENOSPC;
        goto out;
    }

    memcpy(staging_buffer + staging_len, buf, count);
    staging_len += count;

    {
        int prev_count = cert_count;
        int processed;

        processed = sec_process_staging_buffer(staging_buffer, &staging_len, &cert_count);
        if (processed < 0)
        {
            pr_err("%s: batch processing failed (%d)\n", SKS_CERT_PROV_NAME, processed);
            ret = -EIO;
            goto out;
        }

        if (cert_count > prev_count && processed < (cert_count - prev_count))
        {
            pr_err("%s: %d of %d certificates failed provisioning\n",
                   SKS_CERT_PROV_NAME, (cert_count - prev_count) - processed,
                   cert_count - prev_count);
            ret = -EIO;
            goto out;
        }
    }

    ret = count;

out:
    mutex_unlock(&sks_cert_mutex);

    return ret;
}

#if (LINUX_VERSION_CODE < KERNEL_VERSION(6,15,0))
static ssize_t svn_cert_validate_write(struct file *filp, struct kobject *kobj, struct bin_attribute *attr, char *buf, loff_t off, size_t count)
#else
static ssize_t svn_cert_validate_write(struct file *filp, struct kobject *kobj, const struct bin_attribute *attr, char *buf, loff_t off, size_t count)
#endif
{
    int ret = -1;

    mutex_lock(&sks_cert_mutex);

    if (off == 0)
    {
        staging_len = 0;
        cert_count = 0;
    }

    if (staging_len + count > STAGING_BUF_SIZE)
    {
        ret = -ENOSPC;
        goto out;
    }

    memcpy(staging_buffer + staging_len, buf, count);
    staging_len += count;

    {
        int prev_count = cert_count;
        int processed;

        processed = sec_svn_process_staging_buffer(staging_buffer, &staging_len, &cert_count);
        if (processed < 0)
        {
            pr_err("%s: batch processing failed (%d)\n", SVN_CERT_VAL_NAME, processed);
            ret = -EIO;
            goto out;
        }

        if (cert_count > prev_count && processed < (cert_count - prev_count))
        {
            pr_err("%s: %d of %d certificates failed validation\n",
                   SVN_CERT_VAL_NAME, (cert_count - prev_count) - processed,
                   cert_count - prev_count);
            ret = -EIO;
            goto out;
        }
    }

    ret = count;

out:
    mutex_unlock(&sks_cert_mutex);

    return ret;
}

static const struct bpcm_attribute root_attrs[] = {
        { { "DieTemp",     0444, }, get_sensor,      NULL, kDIE_TEMP },
        { { "VIN",         0444, }, get_vin,         NULL, 0 },
        { { "VIN_core",    0444, }, get_sensor,      NULL, kCORE_VIN },
        { { "VIN_cpu",     0444, }, get_sensor,      NULL, kCPU_VIN },
        { { "CPU_freq",    0444, }, avs_show,        NULL, kCPU_FREQ },
        { { "V_1p8",       0444, }, get_sensor,      NULL, k_VIN_1p8 },
#if !defined(CONFIG_BCM968375) && !defined(CONFIG_BCM968565) && !defined(CONFIG_BCM968565B0)
        { { "V_3p3",       0444, }, get_sensor,      NULL, k_VIN_3p3 },
        { { "V_1p2",       0444, }, get_sensor,      NULL, k_VIN_1p2 },
#else
        { { "VDDM",        0444, }, get_sensor,      NULL, k_VIN_VDDM },
        { { "V_0p75A",     0444, }, get_sensor,      NULL, k_VIN_ANALOG },
#endif
        { { "info",        0444, }, avs_info,        NULL, 4 },
        { { "Rescal",      0444, }, get_rescal,      NULL, 0 },
};

static const struct bpcm_attribute dvfs_attrs[] = {
        { { "mode",     0644, }, dvfs_mode_get,      dvfs_mode_set, 0 },
        { { "P_State",     0644, }, dvfs_pstate_get,      dvfs_pstate_set, 0 },
        { { "state_table", 0444, }, dvfs_pstates_get,      NULL, 0 },
        { { "Core_AVS",     0644, }, dvfs_core_pstates_get,      dvfs_core_pstate_set, 0 },

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
        { { "ubus_freq", 0444, }, dvfs_ubus_freq_get,      NULL, 0 },
        { { "rdp_freq", 0444, }, dvfs_rdp_freq_get,      NULL, 0 },
#endif
};

static const struct sec_attribute sec_attrs[] = {
    { { "sec_state",     0444, }, sec_state_get, NULL, 0 },
    { { "svn_commit",     0644, }, svn_commit_get, svn_commit_set, 0 },
    { { "sks_stats",     0444, }, sks_stats_get, NULL, 0 },
};

static struct bin_attribute sks_cert_provision_attr = {
    .attr = {
        .name = "sks_cert_provision",
        .mode = 0200,
    },
    .size = 0,
    .write = sks_cert_provision_write,
};

static struct bin_attribute svn_cert_validate_attr = {
    .attr = {
        .name = "svn_cert_validate",
        .mode = 0200,
    },
    .size = 0,
    .write = svn_cert_validate_write,
};

static ssize_t en_set_thre_ddr_autosr(struct kobject *kobj, struct kobj_attribute *kattr, const char *buf, size_t count)
{
    uint32_t ddr_thre = 0;
    char s_value[16];
    ssize_t res = count;
    int ret = 0;

    sscanf(buf, "%s", s_value);

    if (!strcmp("-1", s_value))
    {
        ret = disable_ddr_auto_self_refresh();
        if (ret)
            return ret;

        return count;
    }

    if (kstrtouint(s_value, 0, &ddr_thre)) 
    {
        printk("%s: not a number\n", buf);
        return -EEXIST;
    }

    ret = enable_ddr_auto_self_refresh(ddr_thre);
    if (ret)
    {
        printk("ERROR: %s: failed (%d)\n", __FUNCTION__,ret);
        res = ret;
    }

    return res;
}

static ssize_t dis_ddr_autosr(struct kobject *kobj, struct kobj_attribute *kattr, const char *buf, size_t count)
{
    int ret = 0;
    ssize_t res = count;

    ret = disable_ddr_auto_self_refresh();
    if (ret)
    {
        printk("ERROR: %s: failed (%d)\n", __FUNCTION__,ret);
        res = ret;
    }

    return res;
}

static ssize_t en_set_thre_ddr_autosr_dscr(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
    int thre = ddr_auto_self_refresh_thres_get();

    if (thre == -1)
        return -1;

    return sprintf(buf, "%d\n", thre);
}

static ssize_t dis_ddr_autosr_dscr(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
    return sprintf(buf, "Disable DDR AUTO self Refresh\n");
}


static struct bpcm_attribute ddr_attrs[] = {
        { { "en_set_thresh_ddr_autosr",    0644, }, en_set_thre_ddr_autosr_dscr, en_set_thre_ddr_autosr, 1},
        { { "dis_ddr_ddr_autosr",   0644, }, dis_ddr_autosr_dscr, dis_ddr_autosr, 0 },
};

static int __init pmc_power_sysfs_init(void)
{
    struct kobject *bpcmkobj, *memc_kobj, *ddr_kobj;
    struct kobject *dvfskobj;
    struct bpcm_attribute *pmcattr;
    unsigned d;
    int error;

    /* create power object ourselves? */
    if (!power_kobj) {
        power_kobj = kobject_create_and_add("power", NULL);
        if (!power_kobj)
            return -ENOENT;
    }

    /* create bpcm subdirectory */
    bpcmkobj = kobject_create_and_add("bpcm", power_kobj);
    if (bpcmkobj == 0)
        return -ENOMEM;

    dvfskobj = kobject_create_and_add("dvfs", power_kobj);
    if (dvfskobj == 0)
        return -ENOMEM;


    /* create root nodes */
    d = ARRAY_SIZE(root_attrs);
    pmcattr = kmalloc(d * sizeof *pmcattr, GFP_KERNEL);
    if (pmcattr == 0)
        return -ENOMEM;
    while (d--) {
        pmcattr[d] = root_attrs[d];
        sysfs_attr_init(&pmcattr[d].attr);
        error = sysfs_create_file(bpcmkobj, (struct attribute *)&pmcattr[d]);
    }

    d = ARRAY_SIZE(dvfs_attrs);
    pmcattr = kmalloc(d * sizeof *pmcattr, GFP_KERNEL);
    if (pmcattr == 0)
        return -ENOMEM;
    while (d--) {
        pmcattr[d] = dvfs_attrs[d];
        sysfs_attr_init(&pmcattr[d].attr);
        error = sysfs_create_file(dvfskobj, (struct attribute *)&pmcattr[d]);
    }

    /* create memc object ourselves? */
    if (!memc_kobj) {
        memc_kobj = kobject_create_and_add("memc", NULL);
        if (!memc_kobj)
            return -ENOENT;
    }

    /* create ddr auto self refresh subdirectory */
    ddr_kobj = kobject_create_and_add("ddr", memc_kobj);
    if (!ddr_kobj) {
            pr_err("failed to create subdirectory ddr under pwr\n");
            return -ENOMEM;
    }
    d = ARRAY_SIZE(ddr_attrs);
    while (d--) {
            struct attribute *pattr = &ddr_attrs[d].attr;
            sysfs_attr_init(pattr);
            error = sysfs_create_file(ddr_kobj, pattr);
            if (error) {
                    pr_err("failed to create avs attr %s, error=%d\n",
                                            pattr->name, error);
                    return error;
            }
    }

    return 0;
}

static int __init pmc_sec_sysfs_init(void)
{
    struct kobject *seckobj = NULL;
    struct sec_attribute *secattr;
    unsigned d;
    int error;

    staging_buffer = kzalloc(STAGING_BUF_SIZE, GFP_KERNEL);
    if (!staging_buffer) {
        pr_err("failed to allocate staging buffer (%d bytes)\n", STAGING_BUF_SIZE);
        return -ENOMEM;
    }

    if (!seckobj) {
        seckobj = kobject_create_and_add("sec", NULL);
        if (!seckobj)
            return -ENOENT;
    }

    error = sysfs_create_bin_file(seckobj, &sks_cert_provision_attr);
    if (error) {
        pr_err("failed to create %s (%d)\n", SKS_CERT_PROV_NAME, error);
        return error;
    }

    error = sysfs_create_bin_file(seckobj, &svn_cert_validate_attr);
    if (error) {
        pr_err("failed to create %s (%d)\n", SVN_CERT_VAL_NAME, error);
        return error;
    }

    d = ARRAY_SIZE(sec_attrs);
    secattr = kmalloc(d * sizeof *secattr, GFP_KERNEL);
    if (!secattr)
        return -ENOENT;
    while (d--) {
        secattr[d] = sec_attrs[d];
        sysfs_attr_init(&secattr[d].attr);
        error = sysfs_create_file(seckobj, (struct attribute *)&secattr[d]);
    }

    return 0;
}

static int __init pmc_sysfs_init(void)
{
    int rc;

    rc = pmc_power_sysfs_init();
    if (rc)
        return rc;

    rc = pmc_sec_sysfs_init();
    if (rc)
        return rc;

    return 0;
}

late_initcall(pmc_sysfs_init);
