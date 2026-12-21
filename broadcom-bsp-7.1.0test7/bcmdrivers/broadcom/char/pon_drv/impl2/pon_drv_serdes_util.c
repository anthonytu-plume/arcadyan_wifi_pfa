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

#include <linux/kernel.h>
#include <linux/delay.h>
#include <linux/kmod.h>
#include <linux/slab.h>
#include "pon_drv.h"
#include "pon_drv_serdes_util.h"
#include "board.h" /* for kerSysScratchPadGet */
#include <linux/serdes_vi_comm.h>
#include "wan_drv.h"

#define WAN_TOP_SERDES_STATUS                   0x00094
#define SGB_SERDES_TEST_EN                      0x100f0
#define SGB_SERDES_TEST_CAP_RAM_CTL             0x101b0
#define SGB_SERDES_TEST_CAP_RAM_CTL             0x101b0
#define SGB_SERDES_TEST_CAP_RAM_LAST_WRITE_LOC  0x101c4
#define FRACN_STORE_THRESHOLD                   5


#define PRINTK(format, ...) printk("%s: " format "\n", __FUNCTION__, ##__VA_ARGS__)
#define DBG_PRINTK(...) do { if (SERDES_DEBUG) PRINTK(__VA_ARGS__); } while (0)

static char *tx_fir_psp_keys[] = { "TxFir0", "TxFir1", "TxFir2", "TxFir3", "TxFir4",
#if defined(CONFIG_BCM968850)
    "TxFir5",
#endif
};
static struct work_struct * g_fracn_work = NULL;

int get_pll_fracn_from_flash(struct fracn_values *pval)
{
    char buf[64] = {};

    if ((kerSysFsFileGet(DATA_FRACN, buf, sizeof(buf)) < 0) || (sscanf(buf, " %x %x %x %x %x %x", &pval->rx_pll_fb_div, &pval->tx_pll_fb_div,
        &pval->rx_pll_ndiv_frac_pll, &pval->rx_pll_ndiv_frac_pll_upper, &pval->tx_pll_ndiv_frac_pll, &pval->tx_pll_ndiv_frac_pll_upper) != 6))
    {
        __logInfo("Failed to read fracn from %s.\n", DATA_FRACN);
        return -1;
    }
    __logInfo("%s: values from flash rx_pll_fb_div==0x%x, tx_pll_fb_div==0x%x, rx_pll_ndiv_frac_pll==0x%x, "
        "rx_pll_ndiv_frac_pll_upper==0x%x, tx_pll_ndiv_frac_pll==0x%x, tx_pll_ndiv_frac_pll_upper==0x%x\n",
        __FUNCTION__, pval->rx_pll_fb_div, pval->tx_pll_fb_div, pval->rx_pll_ndiv_frac_pll,
        pval->rx_pll_ndiv_frac_pll_upper, pval->tx_pll_ndiv_frac_pll, pval->tx_pll_ndiv_frac_pll_upper);
    return 0;
}

static void _store_fracn_to_flash(const struct fracn_values *pnew)
{
    struct fracn_values old;
    char buf[64];
    int len = 0;

    if (!get_pll_fracn_from_flash(&old) && (abs(pnew->rx_pll_ndiv_frac_pll - old.rx_pll_ndiv_frac_pll) <= FRACN_STORE_THRESHOLD))
    {
        __logInfo("[!] FracN values in FLASH (0x%x) close enough to new values (0x%x). No need to store new values.\n",
            old.rx_pll_ndiv_frac_pll, pnew->rx_pll_ndiv_frac_pll);
    }
    else
    {
        if (((len = sprintf(buf, "%x %x %x %x %x %x\n", pnew->rx_pll_fb_div, pnew->tx_pll_fb_div, pnew->rx_pll_ndiv_frac_pll,
                pnew->rx_pll_ndiv_frac_pll_upper, pnew->tx_pll_ndiv_frac_pll, pnew->tx_pll_ndiv_frac_pll_upper)) < 0)
                || (kerSysFsFileSet(DATA_FRACN, buf, len) < 0))
        {
            __logError("Failed to write fracn to %s, len=%d.\n", DATA_FRACN, len);
        }
        else
        {
            __logInfo("%s: values saved to flash, rx_pll_fb_div==0x%x, tx_pll_fb_div==0x%x, rx_pll_ndiv_frac_pll==0x%x, "
                "rx_pll_ndiv_frac_pll_upper==0x%x, tx_pll_ndiv_frac_pll==0x%x, tx_pll_ndiv_frac_pll_upper==0x%x\n",
                __FUNCTION__, pnew->rx_pll_fb_div, pnew->tx_pll_fb_div, pnew->rx_pll_ndiv_frac_pll,
                pnew->rx_pll_ndiv_frac_pll_upper, pnew->tx_pll_ndiv_frac_pll, pnew->tx_pll_ndiv_frac_pll_upper);
        }
    }
}

static void store_fracn_to_flash_work(struct work_struct *work)
{
    struct work_fracn_values *curr = container_of(work, struct work_fracn_values, my_work);

    _store_fracn_to_flash(&curr->val);
    kfree(curr);
}

static __attribute__((unused)) void store_fracn_to_flash(const struct fracn_values *pnew)
{
    struct work_fracn_values *curr = kmalloc(sizeof(*curr), GFP_ATOMIC);

    if (!curr)
    {
        __logError("%s: kmalloc failed\n", __FUNCTION__);
    }
    else
    {
        INIT_WORK(&curr->my_work, store_fracn_to_flash_work);
        curr->val = *pnew;
        schedule_work(&curr->my_work);
    }
}

static void configure_fracn_pll(const struct fracn_values *pnew)
{
    struct serdes_vi_msg msg = {0};
    struct serdes_vi_msg resp;
    
    __logInfo("%s: rx_pll_fb_div==0x%x, tx_pll_fb_div==0x%x, rx_pll_ndiv_frac_pll==0x%x, "
        "rx_pll_ndiv_frac_pll_upper==0x%x, tx_pll_ndiv_frac_pll==0x%x, tx_pll_ndiv_frac_pll_upper==0x%x\n",
        __FUNCTION__, pnew->rx_pll_fb_div, pnew->tx_pll_fb_div, pnew->rx_pll_ndiv_frac_pll,
        pnew->rx_pll_ndiv_frac_pll_upper, pnew->tx_pll_ndiv_frac_pll, pnew->tx_pll_ndiv_frac_pll_upper);
    
    snprintf(msg.job_name, sizeof(msg.job_name), "onu_pll_fracn_cfg.job");
    msg.args[0] = pnew->rx_pll_fb_div;
    msg.args[1] = pnew->tx_pll_fb_div;
    msg.args[2] = pnew->rx_pll_ndiv_frac_pll;
    msg.args[3] = pnew->rx_pll_ndiv_frac_pll_upper;
    msg.args[4] = pnew->tx_pll_ndiv_frac_pll;
    msg.args[5] = pnew->tx_pll_ndiv_frac_pll_upper;
    
    serdes_vi_call_sync(&msg, &resp);
}

#define RX_PPM_WIN_SIZE         10000
#define REFCLK                  (50LL * 1000 * 1000 * 4)
#define PPM_TARGET_OFFSET       -60
#define ROUND(PROD_DIV_EXPR)    ({ int64_t t = 10 * PROD_DIV_EXPR, n = t < 0, a = n ? -t : t; a = (a + 5) / 10; n ? -a : a; })
#define SIGNAL_PPM_RANGE        100
#define SYNC_PPM_RANGE          2

int wantop_bus_get(void);
int trx_get_los(int bus, unsigned long *los_p);

static inline int32_t sign_extend(const int32_t v, const int32_t nbits)
{
    return (v << (32-nbits)) >> (32-nbits);
}

static inline uint64_t rshift_round(uint64_t n, int s)
{
    if (s == 0) return n;
    n >>= s - 1;
    return (n >> 1) + (n & 1);
}

static inline int ppm_in_expected_range(const int32_t curr_ppm)
{
    const int val = abs(curr_ppm) <= SIGNAL_PPM_RANGE;

    DBG_PRINTK("(%d)-->%s", curr_ppm, val ? "TRUE" : "FALSE");
    return val;
}

static inline int ppm_in_target_range(const int32_t curr_ppm)
{
    const int val = abs(curr_ppm - PPM_TARGET_OFFSET) <= SYNC_PPM_RANGE;

    DBG_PRINTK("(%d)-->%s", curr_ppm, val ? "TRUE" : "FALSE");
    return val;
}

static int32_t jtf_cap2final_ppm(int64_t jtf_cap)
{
    const int neg = (jtf_cap < 0);
    const uint64_t abs_jtf_cap = neg ? -jtf_cap : jtf_cap;
    const uint16_t rx_wordwidth = 16,
        pon_type = get_serdes_vi_pon_type(),
        tx_wordwidth = (pon_type == ONU_ITUT_INIT) ? 16 : 40,
        denom = (pon_type == ONU_ITUT_INIT) ? rx_wordwidth : tx_wordwidth;
    const int32_t abs_res = ROUND(abs_jtf_cap * 1000000 / 256 / 128 / RX_PPM_WIN_SIZE / denom);

    if (SERDES_DEBUG)
    {
        int64_t ppmi, ppmf;

        ppmi =        abs_jtf_cap * 1000000 / 256 / 128 / RX_PPM_WIN_SIZE / denom;
        ppmf = 1000 * abs_jtf_cap * 1000000 / 256 / 128 / RX_PPM_WIN_SIZE / denom - 1000 * ppmi;
        DBG_PRINTK("sum PI steps=%lld, ppm=%s%lld.%03lld, rounded ppm=%s%d", 
            jtf_cap, neg ? "-" : "", ppmi, ppmf, neg ? "-" : "", abs_res);
    }
    return neg ? -abs_res : abs_res;
}

static void measure_current_rx_ppm(int32_t *curr_ppm)
{
    int32_t ram_init_done = 0, ram_sel, ram_ptr;
    int64_t jtf_cap;
    struct serdes_vi_msg msg = {0};
    struct serdes_vi_msg resp;
    struct __attribute__((packed, aligned(4))) {
        int32_t data_low;
        int32_t data_high;
    } job_res;

    /* Configure JTF capture window size */
    snprintf(msg.job_name, sizeof(msg.job_name), "onu_jtf_cap_cfg.job");
    msg.args[0] = RX_PPM_WIN_SIZE;
    serdes_vi_call_sync(&msg, &resp);
    
    /* Trigger JTF capture */
    memset(&msg, 0, sizeof(msg));
    snprintf(msg.job_name, sizeof(msg.job_name), "onu_jtf_cap_trig.job");
    serdes_vi_call_sync(&msg, &resp);
    ram_init_done = resp.ret_vals[0];
    
    if (ram_init_done != 1)
        printk("%s: unexpected error in onu_jtf_cap_trig.job, ram_init_done=%d\n", __FUNCTION__, ram_init_done);
    msleep(100); /* inspired from BBS */

    for (jtf_cap = 0, ram_sel = 0; ram_sel < 2; ram_sel++)
    {
        for (ram_ptr = 0; ram_ptr < 64; ram_ptr++)
        {
            memset(&msg, 0, sizeof(msg));
            snprintf(msg.job_name, sizeof(msg.job_name), "onu_jtf_cap_read.job");
            msg.args[0] = ram_sel;
            msg.args[1] = ram_ptr;
            serdes_vi_call_sync(&msg, &resp);
            job_res.data_low = resp.ret_vals[0];
            job_res.data_high = resp.ret_vals[1];
            
            jtf_cap += sign_extend(job_res.data_low & 0x000FFFFF, 20);
            jtf_cap += sign_extend( ((job_res.data_high & 0x000000FF) << 12) | ((job_res.data_low & 0xFFF00000) >> 20), 20);
            msleep(10); /* inspired from BBS */
        }
    }

    *curr_ppm = jtf_cap2final_ppm(jtf_cap);
    DBG_PRINTK("curr ppm offset=%d", *curr_ppm);
}

static void calc_new_fracn_values(struct fracn_values *pcurr, int32_t curr_ppm, struct fracn_values *pnew)
{
    const uint64_t int0 = pcurr->rx_pll_fb_div,
        fracn0 = (pcurr->rx_pll_ndiv_frac_pll_upper << 16) + pcurr->rx_pll_ndiv_frac_pll,
        f0 = int0 * REFCLK + rshift_round(fracn0 * REFCLK, 18),
        k = ( (int0 << 18) + fracn0 ) / 1000000,
        fracn1 = fracn0 + k * (PPM_TARGET_OFFSET - curr_ppm);

    DBG_PRINTK("%s int0=%lld, fracn0=%lld, f0a=%lld, f0b=%lld, f0=%lld, k=%lld, fracn1=%lld",
        __FUNCTION__, int0, fracn0, int0 * REFCLK, rshift_round(fracn0 * REFCLK, 18), f0, k, fracn1);

    pnew->tx_pll_ndiv_frac_pll       = pnew->rx_pll_ndiv_frac_pll       = fracn1 & 0xFFFF;
    pnew->tx_pll_ndiv_frac_pll_upper = pnew->rx_pll_ndiv_frac_pll_upper = fracn1 >> 16;
    pnew->rx_pll_fb_div = pcurr->rx_pll_fb_div;
    pnew->tx_pll_fb_div = pcurr->tx_pll_fb_div;
}

static int32_t calc_intrinsic_ppm(struct fracn_values * const pcurr, int32_t curr_ppm)
{
    const int16_t pon_type = get_serdes_vi_pon_type();
    const int64_t ratio_0x218 = (pon_type == ONU_ITUT_INIT) ? (1 << 18) * 49.7664 : (1 << 18) * 51.5625,
                  ratiox218 = (pcurr->rx_pll_fb_div << 18) + (pcurr->rx_pll_ndiv_frac_pll_upper << 16) + pcurr->rx_pll_ndiv_frac_pll,
                  ppm = ROUND(1000000 * (ratiox218 - ratio_0x218) / ratiox218);
    return -PPM_TARGET_OFFSET - ppm;
}

/* default values for ITUT, IEEE */
static const struct fracn_values default_fracn_values[2] = {
{ .rx_pll_fb_div = 0x31, .tx_pll_fb_div = 0x31, .rx_pll_ndiv_frac_pll = 0x0DBC, .rx_pll_ndiv_frac_pll_upper = 0x3, .tx_pll_ndiv_frac_pll = 0x0DBC, .tx_pll_ndiv_frac_pll_upper = 0x3, },
{ .rx_pll_fb_div = 0x33, .tx_pll_fb_div = 0x33, .rx_pll_ndiv_frac_pll = 0x3CD4, .rx_pll_ndiv_frac_pll_upper = 0x2, .tx_pll_ndiv_frac_pll = 0x3CD4, .tx_pll_ndiv_frac_pll_upper = 0x2, },
};
static struct fracn_values fracn_values_from_flash, fracn_values_to_set;


int nco_sw_hold_val_get(void)
{
    return calc_intrinsic_ppm(&fracn_values_to_set, 0);
}

void pll_ppm_init(void)
{
    int32_t curr_ppm;
    struct fracn_values new;
    unsigned long los;

    if (get_pll_fracn_from_flash(&fracn_values_from_flash))
    {
        fracn_values_from_flash = (struct fracn_values){ 0 }; // invalid values
        fracn_values_to_set = default_fracn_values[get_serdes_vi_pon_type()];
    }
    else
    {
        fracn_values_to_set = fracn_values_from_flash;
    }
    configure_fracn_pll(&fracn_values_to_set);

    if (!trx_get_los(wantop_bus_get(), &los) && los) /* no signal, nothing to measure, use defaults */
        goto set_defaults;

    onu_cdr_relock__sgb_gbox_rx_fifo_ptr_wr_rd(1);
    measure_current_rx_ppm(&curr_ppm);

    if (!ppm_in_expected_range(curr_ppm)) /* no signal, nothing to measure, use defaults */
        goto set_defaults;

    if (ppm_in_target_range(curr_ppm)) /* values from flash are good */
        return;

    calc_new_fracn_values(&fracn_values_to_set, curr_ppm, &new);
    fracn_values_to_set = new;
    configure_fracn_pll(&fracn_values_to_set);
    measure_current_rx_ppm(&curr_ppm);

    if (ppm_in_target_range(curr_ppm)) /* correction succeeded */
        return;

    __logError("%s: PPM correction failed\n", __FUNCTION__);

set_defaults:
    fracn_values_to_set = default_fracn_values[get_serdes_vi_pon_type()];
    configure_fracn_pll(&fracn_values_to_set);
    __logInfo("%s: using default fracn values\n", __FUNCTION__);
}


static void pll_ppm_adj_FracN_10G_work(struct work_struct *work)
{
    int32_t curr_ppm;
    struct fracn_values new;
    struct work_fracn_values *curr = container_of(work, struct work_fracn_values, my_work);

    measure_current_rx_ppm(&curr_ppm);
    if (!ppm_in_target_range(curr_ppm))
    {
        calc_new_fracn_values(&fracn_values_to_set, curr_ppm, &new);
    }
    else
    {
        new = fracn_values_to_set;
    }
    _store_fracn_to_flash(&new);
    kfree(curr);
    g_fracn_work = NULL;
}

void pll_ppm_adj_FracN_10G(uint8_t mode, int32_t ppm_target, bool pll_adj_en)
{
    static uint64_t sync_stamp = 0;

    if ((jiffies - sync_stamp) > msecs_to_jiffies(3000))
    {
        struct work_fracn_values *dummy =  kmalloc(sizeof(*dummy), GFP_ATOMIC);

        if (!dummy)
        {
            __logError("%s: kmalloc failed\n", __FUNCTION__);
        }
        else if (g_fracn_work)
        {
            __logError("%s: double invoke! previous work is running\n");
        }
        else
        {
            INIT_WORK(&dummy->my_work, pll_ppm_adj_FracN_10G_work);
            g_fracn_work = &dummy->my_work;
            schedule_work(&dummy->my_work);
        }
    }
    sync_stamp = jiffies;
}
EXPORT_SYMBOL(pll_ppm_adj_FracN_10G);

void pll_ppm_uninit(void)
{
    int time = 0;

    while (time < PLL_PPM_UNINIT_TIMEOUT_MS)
    {
        if (!g_fracn_work)
            break;

        msleep(PLL_PPM_UNINIT_POLL_INTERVAL_MS);
        time += PLL_PPM_UNINIT_POLL_INTERVAL_MS;
    }

    if (g_fracn_work)
    {
        __logError("%s: cancel g_fracn_work timeout!\n");
    }
}

static void get_tx_fir_from_scratchpad(int16_t tx_fir[])
{
    char buf[64] = {};
    int i;

    for (i = 0; i < TX_FIR_ARR_LEN; i++)
    {
        int len;

        if ((len = kerSysScratchPadGet(tx_fir_psp_keys[i], buf, sizeof(buf))) > 0)
        {
            buf[(len < (int)sizeof(buf)) ? len : (int)sizeof(buf) - 1] = 0;
            sscanf(buf, " %hd", &tx_fir[i]);
        }
    }
    if (SERDES_DEBUG)
    {
        __logInfo("%s: tx_fir_cm1=%d, tx_fir_c0=%d, tx_fir_cp1=%d, tx_fir_cp2=%d, tx_fir_cp3=%d\n", __FUNCTION__,
            tx_fir[0], tx_fir[1], tx_fir[2], tx_fir[3], tx_fir[4]);
    }
}

void get_tx_fir(const int16_t in_dts_tx_fir_a[], int16_t out_tx_fir[])
{
    int i;

#if defined(CONFIG_BCM968850)
    /* No default taps on 68850: UNDEF means "keep the value already in hardware" */
    for (i = 0; i < TX_FIR_ARR_LEN; i++)
        out_tx_fir[i] = UNDEF_TX_FIR;
#else
    out_tx_fir[0] = TX_FIR_CM1_DEFAULT;
    out_tx_fir[1] = TX_FIR_C0_DEFAULT;
    out_tx_fir[2] = TX_FIR_CP1_DEFAULT;
    out_tx_fir[3] = TX_FIR_CP2_DEFAULT;
    out_tx_fir[4] = TX_FIR_CP3_DEFAULT;
#endif
    for (i = 0; i < TX_FIR_ARR_LEN; i++)
        if (in_dts_tx_fir_a[i] != UNDEF_TX_FIR)
            out_tx_fir[i] = in_dts_tx_fir_a[i];

    get_tx_fir_from_scratchpad(out_tx_fir);
}
