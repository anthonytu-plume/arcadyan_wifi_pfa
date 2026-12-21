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

#define    SERDES_DEBUG        0

// standards : G = ITU.T or E = IEEE
#define    STD_E    0x1
#define    STD_G    0x2
#define    STD_G__SubRate    0x3

// PLL modes
#define    PADREF   0x1
#define    LCREF    0x2

#define    ONE_PLL  0x1
#define    TWO_PLLS 0x2

/***************************************************************************
// Serdes registers in full chip address map
 ***************************************************************************/
#define    DEVID_0      0x0000
#define    DEVID_1      0x0800
#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
#define TX_FIR_CM1_DEFAULT (0)
#define TX_FIR_C0_DEFAULT (60)
#define TX_FIR_CP1_DEFAULT (0)
#define TX_FIR_CP2_DEFAULT (0)
#define TX_FIR_CP3_DEFAULT (0)
#else
#define TX_FIR_CM1_DEFAULT (8)
#define TX_FIR_C0_DEFAULT (0)
#define TX_FIR_CP1_DEFAULT (40)
#define TX_FIR_CP2_DEFAULT (12)
#define TX_FIR_CP3_DEFAULT (5)
#endif

extern void *virt_address;

#define READ_32(a, r)                   ( *(volatile uint32_t *) & (r)               = *(volatile uint32_t *)   (virt_address + a) )
#define WRITE_32(a, r)                  ( *(volatile uint32_t *) (virt_address + a)  = *(volatile uint32_t *) & (r) )

#define NBITSSET(n)                     (uint32_t)( (uint64_t)~0U >> (8 * sizeof(0U) - n) )
#define CLR_BITS(r, pos, nbits)         ({ BCM_ASSERT( ((int)pos >= 0) && (pos <= 32) && ((int)nbits >= 0) && (pos + nbits <= 32) );        \
                                        r &= ~(NBITSSET(nbits) << pos); })

#define OR_BITS(r, pos, nbits, v)       ({ BCM_ASSERT( ((int)pos >= 0) && (pos <= 32) && ((int)nbits >= 0) && (pos + nbits <= 32) );        \
                                        r |=   v << pos;  })

#define CLR_BIT(r, pos)                 CLR_BITS(r, pos, 1)
#define OR_BIT(r, pos, v)               OR_BITS(r, pos, 1, v)


typedef struct pon_params_s
{
    uint8_t mode;
    uint8_t std;
    uint8_t refclk;
    uint8_t pll_use;
    uint8_t clk90_offset;
    uint8_t p1_offset;
    uint16_t rx_tx_rate_ratio;
} pon_params_t;

#define DATA_FRACN "/data/pll_ppm_adj"
#define PLL_PPM_UNINIT_POLL_INTERVAL_MS 1000
#define PLL_PPM_UNINIT_TIMEOUT_MS       5000
#define UNDEF_TX_FIR 0xFFF
void get_tx_fir(const int16_t in_dts_tx_fir_a[], int16_t out_tx_fir[]);

struct fracn_values {
    uint32_t rx_pll_fb_div;
    uint32_t tx_pll_fb_div;
    uint32_t rx_pll_ndiv_frac_pll;
    uint32_t rx_pll_ndiv_frac_pll_upper;
    uint32_t tx_pll_ndiv_frac_pll;
    uint32_t tx_pll_ndiv_frac_pll_upper;
};

struct work_fracn_values {
    struct work_struct my_work;
    struct fracn_values val;
};

int get_pll_fracn_from_flash(struct fracn_values *pval);
void wait_cdr_locked(void);
void pll_ppm_init(void);
void pll_ppm_uninit(void);
void onu_cdr_relock__sgb_gbox_rx_fifo_ptr_wr_rd(int sleep_flag);
int nco_sw_hold_val_get(void);

#ifdef FAST_RESYNC_HANDLING
void onu_cdr_relock(int port, int __ARG0);
uint32_t onu_sgb_gbox_rx_fifo_ptr_wr_rd(int port, int __ARG0, int __ARG1, int __ARG2, int __ARG3);
uint32_t onu_sgb_gbox_tx_fifo_ptr_wr_rd(int port,  int __ARG0, int __ARG1, int __ARG2, int __ARG3);
#endif

#ifdef FAST_LBEINVERT_HANDLING
void onu_rx_tx_pol_inv(int port, int __ARG0, int __ARG1, int __ARG2);
#endif