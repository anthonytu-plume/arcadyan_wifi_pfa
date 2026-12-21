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
 * Power RPC Service Driver
 *
 * Author: Dima Mamut <dima.mamut@broadcom.com>
*****************************************************************************/


#include <asm/cacheflush.h>
#include <linux/module.h>
#include <linux/types.h>
#include <linux/dma-mapping.h>
#include <linux/platform_device.h>
#include <itc_rpc.h>
#include <ba_rpc_svc.h>
#include <pmc_rpc.h>

//#define DEBUG
static uint8_t ba_svc_msg_get_retcode(rpc_msg *msg)
{
    struct ba_msg *ba_msg = (struct ba_msg *)msg;
    return ba_msg->rc;
}

int bcm_rpc_ba_xport_set_state( uint8_t port_id, uint8_t enable)
{
    int ret = 0;
    struct ba_msg ba_msg;
    rpc_msg *msg = (rpc_msg *)&ba_msg;

    rpc_msg_init(msg, RPC_SERVICE_BA, BA_SVC_XPORT_SET_PWR, RPC_SERVICE_VER_BA_XPORT_SET_PWR, 0, 0, 0);

    ba_msg.cpu_id = port_id;
    ba_msg.rs_id = enable;

    ret = pmc_svc_request(msg, ba_svc_msg_get_retcode);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request\n",__FUNCTION__, __LINE__);
        return -1;
    }

#ifdef DEBUG
    printk("%s:%d : DEBUG: port_id[%d] enable[0x%x] \n",__FUNCTION__, __LINE__, port_id, enable);
#endif

    return ret;
}

int bcm_rpc_ba_notify_runner_load_sram_done(void)
{
    int ret = 0;
    struct ba_msg ba_msg;
    rpc_msg *msg = (rpc_msg *)&ba_msg;

#ifdef DEBUG
    printk("%s:%d:DEBUG:\n",__FUNCTION__, __LINE__);
#endif

    rpc_msg_init(msg, RPC_SERVICE_BA, BA_SVC_RNR_SRAM_DONE, RPC_SERVICE_VER_BA_RNR_SRAM_DONE, 0, 0, 0);

    ret = pmc_svc_request(msg, ba_svc_msg_get_retcode);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request\n",__FUNCTION__, __LINE__);
        return -1;
    }

    return ret;
}
EXPORT_SYMBOL(bcm_rpc_ba_notify_runner_load_sram_done);

int bcm_rpc_ba_setup_wake_trigger(wake_type_t wake_type, int param)
{
    int ret = 0;
    struct ba_msg ba_msg;
    rpc_msg *msg = (rpc_msg *)&ba_msg;

#ifdef DEBUG
    printk("%s:%d:DEBUG:\n",__FUNCTION__, __LINE__);
#endif

    rpc_msg_init(msg, RPC_SERVICE_BA, BA_SVC_SETUP_TRIGGER, RPC_SERVICE_VER_BA_SETUP_TRIGGER, 0, wake_type, param);

    ret = pmc_svc_request(msg, ba_svc_msg_get_retcode);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request\n",__FUNCTION__, __LINE__);
        return -1;
    }

    return ret;
}
EXPORT_SYMBOL(bcm_rpc_ba_setup_wake_trigger);

int bcm_rpc_ba_setup_pwr_pin(uint32_t pin_number, uint32_t polarity, uint8_t is_wakeup_pin)
{
    int ret = 0;
    struct ba_msg ba_msg;
    rpc_msg *msg = (rpc_msg *)&ba_msg;

#ifdef DEBUG
    printk("%s:%d:DEBUG:\n",__FUNCTION__, __LINE__);
#endif

    rpc_msg_init(msg, RPC_SERVICE_BA, BA_SVC_SETUP_PWR_PIN, RPC_SERVICE_VER_BA_SETUP_PWR_PIN, pin_number, polarity, 0);

    if (is_wakeup_pin == 1)
        msg->data[2] = 0xBADC0FEE;
    else if (is_wakeup_pin == 2)
        msg->data[2] = 0x0D15EA5E;


    ret = pmc_svc_request(msg, ba_svc_msg_get_retcode);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request\n",__FUNCTION__, __LINE__);
        return -1;
    }

    return ret;
}
EXPORT_SYMBOL(bcm_rpc_ba_setup_pwr_pin);

int bcm_rpc_ba_deep_sleep(void)
{
    int ret = 0;
    struct ba_msg ba_msg;
    rpc_msg *msg = (rpc_msg *)&ba_msg;

#ifdef DEBUG
    printk("%s:%d:DEBUG:\n",__FUNCTION__, __LINE__);
#endif

    rpc_msg_init(msg, RPC_SERVICE_BA, BA_SVC_DEEP_SLEEP, RPC_SERVICE_VER_BA_DEEP_SLEEP, 0, 0, 0);

    ret = pmc_svc_request(msg, ba_svc_msg_get_retcode);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request\n",__FUNCTION__, __LINE__);
        return -1;
    }

    return ret;
}
EXPORT_SYMBOL(bcm_rpc_ba_deep_sleep);

int bcm_rpc_ba_get_smcbl_ver(smcbl_ver_t  *smcbl_ver)
{
    int ret = 0;
    struct ba_msg ba_msg;
    rpc_msg *msg = (rpc_msg *)&ba_msg;
    int is_old_smc_frmt = 0;

#ifdef DEBUG
    printk("%s:%d:DEBUG:\n",__FUNCTION__, __LINE__);
#endif

    rpc_msg_init(msg, RPC_SERVICE_BA, BA_SVC_GET_SMCBL_VER,
                 RPC_SERVICE_VER_BA_GET_SMCBL_VER, 0, 0, 0);

    ret = pmc_svc_request(msg, NULL);
    if (ret) {
        printk("%s:%d : ERROR: pmc_svc_request\n", __func__, __LINE__);
        return -1;
    }

    smcbl_ver->old_ver_format   = ((msg->data[0] >> 16) & 0xffff);
    smcbl_ver->ponbl_major_ver  = ((msg->data[0]) & 0xffff);

    if (smcbl_ver->old_ver_format != 0x0)
        is_old_smc_frmt = 1;

    smcbl_ver->ponbl_minor_ver = ((msg->data[1] >> 16) & 0xffff);
    smcbl_ver->ponbl_patch_ver = ((msg->data[1]) & 0xffff);
    smcbl_ver->pon_cast_ver  = ((msg->data[2] >> 16) & 0xffff);

    if (!is_old_smc_frmt)
        smcbl_ver->pon_cast_patch_ver  = ((msg->data[2]) & 0xffff);

    memset(msg, 0, sizeof(struct ba_msg));
    rpc_msg_init(msg, RPC_SERVICE_BA, BA_SVC_GET_SMCBL_VER_HASH,
                 RPC_SERVICE_VER_BA_GET_SMCBL_VER_HASH, 0, 0, 0);

    ret = pmc_svc_request(msg, NULL);
    if (ret) {
        printk("%s:%d: ERROR: pmc_svc_request\n", __func__, __LINE__);
        return -1;
    }

    memcpy(&smcbl_ver->smcbl_ver_hash[0], &msg->data[0], HASH_SHORT_SIZE);

#ifdef DEBUG
    if (is_old_smc_frmt)
        printk("SMC_BL v.%d.%d.%d.%d.%d hash(%s)\n", 
                smcbl_ver->old_ver_format,
                smcbl_ver->ponbl_major_ver,
                smcbl_ver->ponbl_minor_ver,
                smcbl_ver->ponbl_patch_ver,
                smcbl_ver->pon_cast_ver,
                smcbl_ver->smcbl_ver_hash);
    else
        printk("SMC_BL v.%d.%d.%d.%d.%d hash(%s)\n",
                smcbl_ver->ponbl_major_ver,
                smcbl_ver->ponbl_minor_ver,
                smcbl_ver->ponbl_patch_ver,
                smcbl_ver->pon_cast_ver,
                smcbl_ver->pon_cast_patch_ver,
                smcbl_ver->smcbl_ver_hash);
#endif

    return ret;
}

static int __bcm_rpc_ba_get_smcos_ver(smcos_ver_t  *smcos_ver, int inactive)
{
   int ret = 0;
    struct ba_msg ba_msg;
    rpc_msg *msg = (rpc_msg *)&ba_msg;
    int is_old_smc_frmt = 0;

    rpc_msg_init(msg, RPC_SERVICE_BA, BA_SVC_GET_SMCOS_VER,
                 RPC_SERVICE_VER_BA_GET_SMCOS_VER, inactive, 0, 0);

    ret = pmc_svc_request(msg, NULL);
    if (ret) {
        printk("%s:%d : ERROR: pmc_svc_request\n", __FUNCTION__, __LINE__);
        return -1;
    }

    smcos_ver->old_ver_format    = ((msg->data[0] >> 16) & 0xffff);
    smcos_ver->pon_smc_os_maj_ver  = ((msg->data[0]) & 0xffff);

    /* pon_sdk_const_ver always 0 in the new version format */
    if (smcos_ver->old_ver_format != 0x0)
        is_old_smc_frmt = 1;

    smcos_ver->pon_smc_os_min_ver = ((msg->data[1] >> 16) & 0xffff);
    smcos_ver->pon_smc_os_patch_ver = ((msg->data[1]) & 0xffff);
    smcos_ver->pon_cast_ver  = ((msg->data[2] >> 16) & 0xffff);
    smcos_ver->pon_patch_ver = ((msg->data[2]) & 0xffff);

    memset(msg, 0, sizeof(struct ba_msg));
    rpc_msg_init(msg, RPC_SERVICE_BA, BA_SVC_GET_SMCOS_VER_HASH,
                 RPC_SERVICE_VER_BA_GET_SMCOS_VER_HASH, inactive, 0, 0);

    ret = pmc_svc_request(msg, NULL);
    if (ret) {
        printk("%s:%d : ERROR: pmc_svc_request\n", __FUNCTION__, __LINE__);
        return -1;
    }

    memcpy(&smcos_ver->smcos_ver_hash[0], &msg->data[0], HASH_SHORT_SIZE);

#ifdef DEBUG
    if (is_old_smc_frmt)
        printk("SMC_OS v.%d.%d.%d.%d.%d.%d hash(%s)\n",
                smcos_ver->old_ver_format,
                smcos_ver->pon_smc_os_maj_ver,
                smcos_ver->pon_smc_os_min_ver,
                smcos_ver->pon_smc_os_patch_ver,
                smcos_ver->pon_cast_ver,
                smcos_ver->pon_patch_ver,
                smcos_ver->smcos_ver_hash);
    else
        printk("SMC_OS v.%d.%d.%d.%d.%d hash(%s)\n",
                smcos_ver->pon_smc_os_maj_ver,
                smcos_ver->pon_smc_os_min_ver,
                smcos_ver->pon_smc_os_patch_ver,
                smcos_ver->pon_cast_ver,
                smcos_ver->pon_patch_ver,
                smcos_ver->smcos_ver_hash);
#endif

    return ret;
}

int bcm_rpc_ba_get_smcos_ver(smcos_ver_t *smcos_ver)
{
	return __bcm_rpc_ba_get_smcos_ver(smcos_ver,  0);
}

int bcm_rpc_ba_get_smcos_inactive_ver(smcos_ver_t *smcos_ver)
{
	return __bcm_rpc_ba_get_smcos_ver(smcos_ver,  1);
}

int bcm_rpc_ba_report_boot_success(uint32_t flags)
{
    int ret = 0;
    struct ba_msg ba_msg;
    rpc_msg *msg = (rpc_msg *)&ba_msg;

#ifdef DEBUG
    printk("[%s:%d]\n",__FUNCTION__, __LINE__);
#endif
    flags |= BA_SVC_LINUX;
    rpc_msg_init(msg, RPC_SERVICE_BA, BA_SVC_RPRT_BOOT_SUCCESS, RPC_SERVICE_VER_BA_RPRT_BOOT_SUCCESS, flags, 0, 0);

    ret = pmc_svc_request(msg, NULL);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request\n",__FUNCTION__, __LINE__);
        return -1;
    }

    return ret;
}

int bcm_rpc_ba_get_boot_fail_cnt(void)
{
    int ret = 0;
    struct ba_msg ba_msg;
    rpc_msg *msg = (rpc_msg *)&ba_msg;

    rpc_msg_init(msg, RPC_SERVICE_BA, BA_SVC_GET_BOOT_FAIL_CNT, RPC_SERVICE_VER_BA_SVC_GET_BOOT_FAIL_CNT, 0, 0, 0);
    ret = pmc_svc_request(msg, NULL);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request\n",__FUNCTION__, __LINE__);
        return -1;
    }

    return msg->data[0];
}

int bcm_rpc_ba_get_sec_state(void)
{
    int ret = 0;
    struct ba_msg ba_msg;
    rpc_msg *msg = (rpc_msg *)&ba_msg;

    rpc_msg_init(msg, RPC_SERVICE_BA, BA_SVC_GET_SEC_STATE, RPC_SERVICE_VER_BA_SVC_GET_SEC_STATE, 0, 0, 0);
    ret = pmc_svc_request(msg, NULL);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request\n",__FUNCTION__, __LINE__);
        return -1;
    }

    return msg->data[0];
}EXPORT_SYMBOL(bcm_rpc_ba_get_sec_state);

int bcm_rpc_ba_svn_commit(void)
{
    int ret = 0;
    struct ba_msg ba_msg;
    rpc_msg *msg = (rpc_msg *)&ba_msg;

    rpc_msg_init(msg, RPC_SERVICE_BA, BA_SVC_SEC_SVN_COMMIT, RPC_SERVICE_VER_BA_SVC_SEC_SVN_COMMIT, 1, 0, 0);
    ret = pmc_svc_request(msg, NULL);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request\n",__FUNCTION__, __LINE__);
        return -1;
    }

    return msg->data[0];
}EXPORT_SYMBOL(bcm_rpc_ba_svn_commit);

int bcm_rpc_ba_get_svn_state(char *buf, size_t buf_size)
{
    int ret = 0;
    rpc_msg msg;
    char *data = NULL;
    dma_addr_t data_phys;

    if (!buf || buf_size < SVN_STATE_BUF_SIZE)
        return -EINVAL;

    data = rpc_dma_alloc(SVN_STATE_BUF_SIZE, &data_phys, GFP_KERNEL);
    if (!data_phys)
    {
        printk("%s:%d : ERROR rpc_dma_alloc\n", __FUNCTION__, __LINE__);
        return -ENOMEM;
    }

    memset(data, 0, SVN_STATE_BUF_SIZE);

    rpc_msg_init(&msg, RPC_SERVICE_BA, BA_SVC_GET_SVN_STATE, RPC_SERVICE_VER_BA_SVC_GET_SVN_STATE, 0, 0, 0);

    msg.data[0] = (uint8_t)((data_phys >> 32) & 0xff);
    msg.data[1] = (uint32_t)(data_phys & 0xffffffff);
    msg.data[2] = SVN_STATE_BUF_SIZE;

    ret = pmc_svc_request(&msg, NULL);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request\n", __FUNCTION__, __LINE__);
        goto err;
    }

    data[SVN_STATE_BUF_SIZE - 1] = '\0';
    strscpy(buf, data, buf_size);

    ret = (int)msg.data[0];

err:
    if (data)
        rpc_dma_free(SVN_STATE_BUF_SIZE, data, data_phys);

    return ret;
}EXPORT_SYMBOL(bcm_rpc_ba_get_svn_state);

int bcm_rpc_sec_handle_ksm_certificate(const uint8_t *certificate, uint32_t certificate_size)
{
    int ret = 0;
    rpc_msg msg;
    struct sks_stats *data = 0;
    dma_addr_t data_phys;

    data = rpc_dma_alloc(certificate_size, &data_phys, GFP_KERNEL);
    if (!data_phys)
    {
        printk("%s:%d : ERROR rpc_dma_alloc\n", __FUNCTION__, __LINE__);
        ret = -ENOMEM;
        goto err;
    }

    memcpy(data, certificate, certificate_size);

    rpc_msg_init(&msg, RPC_SERVICE_BA, BA_SVC_SEC_HANDLE_CERTIFICATE, RPC_SERVICE_VER_BA_SVC_SEC_HANDLE_CERTIFICATE, 0, 0, 0);

    msg.data[0] = (uint8_t)((data_phys >> 32) & 0xff);
    msg.data[1] = (uint32_t)(data_phys & 0xffffffff);
    msg.data[2] = certificate_size;

    ret = pmc_svc_request(&msg, NULL);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request\n", __FUNCTION__, __LINE__);
        goto err;
    }

err:
    if (data)
        rpc_dma_free(certificate_size, data, data_phys);

    if (!ret)
        ret = msg.data[0];

    return ret;
}EXPORT_SYMBOL(bcm_rpc_sec_handle_ksm_certificate);

int bcm_rpc_sec_svn_validate_certificate(const uint8_t *certificate, uint32_t certificate_size)
{
    int ret = 0;
    rpc_msg msg;
    void *data = NULL;
    dma_addr_t data_phys;

    data = rpc_dma_alloc(certificate_size, &data_phys, GFP_KERNEL);
    if (!data_phys)
    {
        printk("%s:%d : ERROR rpc_dma_alloc\n", __FUNCTION__, __LINE__);
        ret = -ENOMEM;
        goto err;
    }

    memcpy(data, certificate, certificate_size);

    rpc_msg_init(&msg, RPC_SERVICE_BA, BA_SVC_SEC_SVN_VALIDATE_CERTIFICATE,
                 RPC_SERVICE_VER_BA_SVC_SEC_SVN_VALIDATE_CERTIFICATE, 0, 0, 0);

    msg.data[0] = (uint8_t)((data_phys >> 32) & 0xff);
    msg.data[1] = (uint32_t)(data_phys & 0xffffffff);
    msg.data[2] = certificate_size;

    ret = pmc_svc_request(&msg, NULL);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request\n", __FUNCTION__, __LINE__);
        goto err;
    }

err:
    if (data)
        rpc_dma_free(certificate_size, data, data_phys);

    if (!ret)
        ret = msg.data[0];

    return ret;
}EXPORT_SYMBOL(bcm_rpc_sec_svn_validate_certificate);

int bcm_rpc_sec_get_sks_stats(struct sks_stats *stats)
{
    int ret = 0;
    rpc_msg msg;
    struct sks_stats *data = 0;
    dma_addr_t data_phys;

    data = rpc_dma_alloc(sizeof(*data), &data_phys, GFP_KERNEL);
    if (!data_phys)
    {
        printk("%s:%d : ERROR rpc_dma_alloc\n", __FUNCTION__, __LINE__);
        ret = -ENOMEM;
        goto err;
    }

    rpc_msg_init(&msg, RPC_SERVICE_BA, BA_SVC_SEC_GET_SKS_STATS, RPC_SERVICE_VER_BA_SVC_SEC_GET_SKS_STATS, 0, 0, 0);

    msg.data[0] = (uint8_t)((data_phys >> 32) & 0xff);
    msg.data[1] = (uint32_t)(data_phys & 0xffffffff);
    msg.data[2] = sizeof(*data);

    ret = pmc_svc_request(&msg, NULL);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request\n", __FUNCTION__, __LINE__);
        goto err;
    }

    memcpy(stats, data, sizeof(*data));

err:
    if (data)
        rpc_dma_free(sizeof(*data), data, data_phys);

    if (!ret)
        ret = msg.data[0];

    return ret;
}EXPORT_SYMBOL(bcm_rpc_sec_get_sks_stats);

struct sec_aes_crypt_descriptor {
    uint32_t key_name_hint;
    uint32_t crypto_options;
    uint64_t data_src_addr;
    uint64_t data_dst_addr;
    uint32_t data_size;
} __attribute__ ((packed));

enum sec_aes_crypto_options {
    SEC_AES_CRYPT_DECRYPT = (1 << 0),
    SEC_AES_CRYPT_ENCRYPT = (1 << 1),
};

#define KS_KEY_NAME_HINT_BYTES 4
static int bcm_sec_smc_key_id_str_2_num(const char *str, uint32_t *num)
{
    if (KS_KEY_NAME_HINT_BYTES != strlen(str))
        return -1;

    ((uint8_t *)num)[0] = str[3];
    ((uint8_t *)num)[1] = str[2];
    ((uint8_t *)num)[2] = str[1];
    ((uint8_t *)num)[3] = str[0];

    return 0;
}

static int bcm_rpc_ba_crypt(const uint8_t *src, uint8_t *dst, uint32_t length, const uint8_t *key, enum sec_aes_crypto_options ops)
{
    int ret = 0;
    rpc_msg msg;
    struct sec_aes_crypt_descriptor *desc = NULL;
    size_t desc_len = sizeof(struct sec_aes_crypt_descriptor);
    uint8_t *data = NULL;
    dma_addr_t desc_phys, data_phys;

    data = rpc_dma_alloc(length, &data_phys, GFP_DMA32);
    if (!data)
    {
        printk("%s:%d : ERROR rpc_dma_alloc\n", __FUNCTION__, __LINE__);
        ret = -ENOMEM;
        goto err;
    }

    memcpy(data, src, length);

    desc = rpc_dma_alloc(desc_len, &desc_phys, GFP_DMA32);
    if (!desc_phys)
    {
        printk("%s:%d : ERROR rpc_dma_alloc\n", __FUNCTION__, __LINE__);
        ret = -ENOMEM;
        goto err;
    }

    if (bcm_sec_smc_key_id_str_2_num((const char *)key, &desc->key_name_hint))
    {
        printk("%s:%d : ERROR bcm_sec_smc_key_id_str_2_num\n", __FUNCTION__, __LINE__);
        ret = -1;
        goto err;
    }

    desc->crypto_options = ops;
    desc->data_src_addr = (uint64_t)data_phys;
    desc->data_dst_addr = (uint64_t)data_phys;
    desc->data_size = length;

    rpc_msg_init(&msg, RPC_SERVICE_BA, BA_SVC_SEC_AES_CRYPT, RPC_SERVICE_VER_BA_SVC_SEC_GET_SKS_STATS, 0, desc_phys,
        desc_len);

    ret = pmc_svc_request(&msg, NULL);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request\n", __FUNCTION__, __LINE__);
        goto err;
    }

    memcpy(dst, data, length);

err:
    if (desc)
        rpc_dma_free(desc_len, desc, desc_phys);

    if (data)
        rpc_dma_free(length, data, data_phys);

    if (!ret)
        ret = msg.data[0];

#ifdef DEBUG
    printk("%s:%d : DEBUG Done, status %d\n", __FUNCTION__, __LINE__, ret);
#endif
    return ret;
}

int bcm_rpc_ba_encrypt(const uint8_t *src, uint8_t *dst, uint32_t length, const uint8_t *key)
{
    return bcm_rpc_ba_crypt(src, dst, length, key, SEC_AES_CRYPT_ENCRYPT);
}
EXPORT_SYMBOL(bcm_rpc_ba_encrypt);

int bcm_rpc_ba_decrypt(const uint8_t *src, uint8_t *dst, uint32_t length, const uint8_t *key)
{
    return bcm_rpc_ba_crypt(src, dst, length, key, SEC_AES_CRYPT_DECRYPT);
}
EXPORT_SYMBOL(bcm_rpc_ba_decrypt);

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
int bcm_rpc_ba_get_dma_tokens(TokenIndex index)
{
    int ret = 0;
    struct ba_msg ba_msg;
    rpc_msg *msg = (rpc_msg *)&ba_msg;

    rpc_msg_init(msg, RPC_SERVICE_BA, BA_SVC_GET_DMA_TOKENS, RPC_SERVICE_VER_BA_SVC_GET_DMA_TOKENS, index, 0, 0);
    ret = pmc_svc_request(msg, ba_svc_msg_get_retcode);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request\n",__FUNCTION__, __LINE__);
        return -1;
    }

    return msg->data[0];
}
EXPORT_SYMBOL(bcm_rpc_ba_get_dma_tokens);
#endif
