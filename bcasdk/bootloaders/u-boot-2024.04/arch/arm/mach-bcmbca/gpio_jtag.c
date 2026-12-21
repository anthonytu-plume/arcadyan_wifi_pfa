// SPDX-License-Identifier: GPL-2.0+
/*
 * <:copyright-BRCM:2026:DUAL/GPL:standard
 *
 *    Copyright (c) 2026 Broadcom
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
 */
/*
 * This driver reads the bitbang jtag driver to set bias on BT chip
 */

#include <dm.h>
#include <time.h>
#include <log.h>
#include <asm/gpio.h>
#include <linux/err.h>
#include <dm/device_compat.h>
#include <linux/delay.h>
#include <clk_rst.h>

int debug;
int set_debug(void)
{
	debug = 1;
	printf("set debug\n");
	return debug;
}

enum {
	PIN_TCK,
	PIN_TMS,
	PIN_TDI,
	PIN_TDO,
	PIN_TRST,
	PIN_JTAG_CE,
	MAX_GPIOS
};

char *names[] = {
	"tck",
	"tms",
	"tdi",
	"tdo",
	"trst",
	"jtag",

};

#define GPIO_IN GPIOD_IS_IN
#define GPIO_OUT GPIOD_IS_OUT

struct jtag_gpio_priv {
	struct gpio_desc gd[MAX_GPIOS];
};

static struct jtag_gpio_priv *jpriv;
static int init_complete;

int bcmbca_gpio_jtag_drv_reg(void)
{
	int ret;
	struct udevice *dev;

	ret = uclass_get_device_by_driver(UCLASS_MISC, DM_DRIVER_GET(jtag_gpio), &dev);

	printf("%s: %d %p\n", __func__, ret, dev);

	return ret;
}

static int jtag_gpio_request(struct udevice *dev, const char *name,
			     struct gpio_desc *desc, int flags)
{
	int ret = gpio_request_by_name(dev, name, 0, desc, flags);

	if (ret)
		dev_err(dev, "failed to request %s: %d\n", name, ret);
	return ret;
}

static int jtag_gpio_probe(struct udevice *dev)
{
	struct jtag_gpio_priv *priv = dev_get_priv(dev);
	int ret;

	// Outputs: driven low/high by the JTAG bit-banger.
	ret = jtag_gpio_request(dev, "tck-gpios", &priv->gd[PIN_TCK], GPIOD_IS_OUT);
	if (ret)
		return ret;

	ret = jtag_gpio_request(dev, "tms-gpios", &priv->gd[PIN_TMS],
				GPIOD_IS_OUT | GPIOD_IS_OUT_ACTIVE);
	if (ret)
		goto err_free_tck;

	ret = jtag_gpio_request(dev, "tdi-gpios", &priv->gd[PIN_TDI], GPIOD_IS_OUT);
	if (ret)
		goto err_free_tms;

	// Input: samples the target's shift-register output.
	ret = jtag_gpio_request(dev, "tdo-gpios", &priv->gd[PIN_TDO], GPIOD_IS_IN);
	if (ret)
		goto err_free_tdi;

	/* Starts tri-stated (external pull-up); driver flips it to an
	 * output only when explicitly asserting a PIN_TRST reset.
	 */
	ret = jtag_gpio_request(dev, "trst-gpios", &priv->gd[PIN_TRST], GPIOD_IS_IN);
	if (ret)
		goto err_free_tdo;

	ret = jtag_gpio_request(dev, "ejtagce-gpios", &priv->gd[PIN_JTAG_CE], GPIOD_IS_OUT);
	if (ret)
		goto err_free_trst;

	dev_info(dev, "JTAG GPIOs probed: tck=%d tms=%d tdi=%d tdo=%d trst=%d\n",
		 priv->gd[PIN_TCK].offset, priv->gd[PIN_TMS].offset, priv->gd[PIN_TDI].offset,
		 priv->gd[PIN_TDO].offset, priv->gd[PIN_TRST].offset);

	pll_enable_bt_xtal_out();
	pll_set_xtal_vout_ctrl(22);
	init_complete = 1;
	jpriv = priv;

	return 0;

err_free_trst:
	dm_gpio_free(dev, &priv->gd[PIN_TRST]);
err_free_tdo:
	dm_gpio_free(dev, &priv->gd[PIN_TDO]);
err_free_tdi:
	dm_gpio_free(dev, &priv->gd[PIN_TDI]);
err_free_tms:
	dm_gpio_free(dev, &priv->gd[PIN_TMS]);
err_free_tck:
	dm_gpio_free(dev, &priv->gd[PIN_TCK]);
	return ret;
}

static int jtag_gpio_remove(struct udevice *dev)
{
	struct jtag_gpio_priv *priv = dev_get_priv(dev);

	for (int i = 0; i < MAX_GPIOS; i++)
		dm_gpio_free(dev, &priv->gd[i]);

	return 0;
}

static const struct udevice_id jtag_gpio_ids[] = {
	{ .compatible = "brcm,jtag-gpio-map" },
	{ }
};

U_BOOT_DRIVER(jtag_gpio) = {
	.name		= "jtag_gpio",
	.id		= UCLASS_MISC,
	.of_match	= jtag_gpio_ids,
	.probe		= jtag_gpio_probe,
	.remove		= jtag_gpio_remove,
	.priv_auto	= sizeof(struct jtag_gpio_priv),
};

static int init(int gpio_num)
{
	if (debug)
		printf("%s: %d\n", __func__, gpio_num);
	return 0;
}

static int set_dir(int gpio_num, int direction)
{
	if (debug)
		printf("%s: %s %d\n", __func__, names[gpio_num], direction);
	return dm_gpio_set_dir_flags(&jpriv->gd[gpio_num], direction);
}

static int put(int gpio_num, int value)
{
	if (debug)
		printf("%s: %s %d\n", __func__, names[gpio_num], value);
	dm_gpio_set_value(&jpriv->gd[gpio_num], value);
	return 0;
}

static int get(int gpio_num)
{
	if (debug)
		printf("%s: %s %d\n", __func__,
		       names[gpio_num], dm_gpio_get_value(&jpriv->gd[gpio_num]));
	return dm_gpio_get_value(&jpriv->gd[gpio_num]);
}

static int unexport(int gpio_num)
{
	if (debug)
		printf("%s: %s\n", __func__, names[gpio_num]);
	dm_gpio_set_dir_flags(&jpriv->gd[gpio_num], GPIO_IN);
	return 0;
}

typedef u64  absolute_time_t;

static u64 get_absolute_time(void)
{
	if (debug)
		printf("%s:  %ld\n", __func__, timer_get_us());
	return timer_get_us();
}

static u64  absolute_time_diff_us(u64 start, u64 end)
{
	if (debug)
		printf("%s %lld %lld %lld\n", __func__, start, end, (end - start));
	return (end - start) / 1000000;
}

#define DEFAULT_DELAY 1000
static int delay = DEFAULT_DELAY;
int set_delay(int del)
{
	if (del == 0)
		del = DEFAULT_DELAY;
	delay = del;
	printf("set delay %d\n", delay);
	return delay;
}

#define sleep_ms(del) udelay((del) * 1000)
#define sleep_us(del) udelay(del)

/* ============================================================
 * JTAG TAP STATES
 * ============================================================
 */
enum {
	STATE_TLR = 0,
	STATE_RTI,
	STATE_SELECT_DR,
	STATE_CAPTURE_DR,
	STATE_SHIFT_DR,
	STATE_EXIT1_DR,
	STATE_PAUSE_DR,
	STATE_EXIT2_DR,
	STATE_UPDATE_DR,
	STATE_SELECT_IR,
	STATE_CAPTURE_IR,
	STATE_SHIFT_IR,
	STATE_EXIT1_IR,
	STATE_PAUSE_IR,
	STATE_EXIT2_IR,
	STATE_UPDATE_IR,
};

static char * const STATE_NAMES[] = {
	"TLR", "RTI", "SELECT_DR", "CAPTURE_DR", "SHIFT_DR", "EXIT1_DR",
	"PAUSE_DR", "EXIT2_DR", "UPDATE_DR", "SELECT_IR", "CAPTURE_IR",
	"SHIFT_IR", "EXIT1_IR", "PAUSE_IR", "EXIT2_IR", "UPDATE_IR",
};

#define MAX_CAPTURE_BITS	1024
#define MAX_SCAN_WORDS		32	/* MAX_CAPTURE_BITS / 32 */

typedef struct {
	uint tck_pin, tms_pin, tdi_pin, tdo_pin, trst_pin, jtag_ce_pin;
	int irpre, irpost, drpre, drpost;
	bool debug;
	int current_state;
} JTAGController;

#define JTAG_LOG(j, fmt, ...) \
	do { if ((j)->debug) printf("[JTAG DIAG] " fmt "\n", ##__VA_ARGS__); } while (0)

/* ---- TRST direction control ---- */
static void jtag_set_trst_drive_high(JTAGController *j)
{
	/* Configure TRST as output and drive 0. */
	set_dir(j->trst_pin, GPIO_OUT);
	put(j->trst_pin, 1);
}

static void jtag_set_trst_drive_low(JTAGController *j)
{
	/* Configure TRST as output and drive 0. */
	set_dir(j->trst_pin, GPIO_OUT);
	put(j->trst_pin, 0);
}

/* ---- wait for target board ---- */
static bool jtag_wait_for_target_ready(JTAGController *j, int timeout_s)
{
	JTAG_LOG(j, "Waiting for target board ready (TRST -> Logic 1)...");

	absolute_time_t start = get_absolute_time();

	return true;

	while (absolute_time_diff_us(start, get_absolute_time()) < (u64)timeout_s * 1000000) {
		jtag_set_trst_drive_high(j);
		if (get(j->trst_pin) == 1) {
			JTAG_LOG(j, "Target board ready detected!");
			return true;
		}
		sleep_ms(50);
	}

	JTAG_LOG(j, "Warning: Timeout waiting for target ready signal.");
	return false;
}

/* ---- low-level bit clocking ---- */
static int jtag_clock_bit(JTAGController *j, int tms_val, int tdi_val)
{
	put(j->tms_pin, tms_val & 1);
	put(j->tdi_pin, tdi_val & 1);
	put(j->tck_pin, 0);
	//sleep_us(1);
	sleep_us(delay);
	int tdo_val = get(j->tdo_pin);

	put(j->tck_pin, 1);
	//sleep_us(1);
	sleep_us(delay);
	return tdo_val;
}

static void jtag_transition_tms(JTAGController *j, const int *tms_sequence, int len)
{
	for (int i = 0; i < len; i++)
		jtag_clock_bit(j, tms_sequence[i], 0);
}

/* ---- resets ---- */

static void jtag_reset_via_tms(JTAGController *j)
{
	JTAG_LOG(j, "Executing TMS Reset...");
	for (int i = 0; i < 5; i++)
		jtag_clock_bit(j, 1, 0);
	jtag_clock_bit(j, 0, 0);
	j->current_state = STATE_RTI;
	JTAG_LOG(j, "TAP State: %s", STATE_NAMES[j->current_state]);
}

static void jtag_reset_via_trst(JTAGController *j)
{
	JTAG_LOG(j, "Executing TRST Reset...");
	jtag_set_trst_drive_low(j);
	put(j->tms_pin, 0);
	for (int i = 0; i < 5; i++) {
		put(j->tck_pin, 0);
		//sleep_us(1);
		sleep_us(delay);
		put(j->tck_pin, 1);
		//sleep_us(1);
		sleep_us(delay);
	}
	jtag_set_trst_drive_high(j);
	jtag_clock_bit(j, 0, 0);
	j->current_state = STATE_RTI;
	JTAG_LOG(j, "TAP State: %s", STATE_NAMES[j->current_state]);
}

/* ---- capture formatting ---- */

static void jtag_bits_to_hex_words(const int *bits, int nbits, char *out, size_t outsize)
{
	size_t pos = 0;

	out[0] = '\0';

	for (int i = 0; i < nbits; i += 32) {
		int chunk_len = (nbits - i < 32) ? (nbits - i) : 32;
		u32 val = 0;

		for (int b = 0; b < chunk_len; b++)
			val |= ((u32)(bits[i + b] & 1)) << b;

		int written = snprintf(out + pos, outsize - pos, "%s0x%08x",
								(pos > 0) ? " " : "", val);
		if (written < 0 || (size_t)written >= outsize - pos)
			break;
		pos += (size_t)written;
	}
}

/* ---- scan (the core IR/DR shift operation) ---- */

static void jtag_execute_scan(JTAGController *j,
			      int irlen, const u32 *ir_words, int ir_words_len,
			      int drlen, const u32 *dr_words, int dr_words_len)
{
	int total_irlen = j->irpre + irlen + j->irpost;
	int total_drlen = j->drpre + drlen + j->drpost;

	static int captured_ir_bits[MAX_CAPTURE_BITS];
	static int captured_dr_bits[MAX_CAPTURE_BITS];
	int ir_count = 0, dr_count = 0;

	/* --- 1. IR SHIFT PHASE --- */
	if (irlen > 0) {
		int seq[] = { 1, 1, 0, 0 };

		jtag_transition_tms(j, seq, 4);
		j->current_state = STATE_SHIFT_IR;
		JTAG_LOG(j, "TAP State: %s", STATE_NAMES[j->current_state]);

		for (int i = 0; i < total_irlen; i++) {
			int val, capture;

			if (i < j->irpre) {
				val = 1; capture = 0;
			} else if (i < j->irpre + irlen) {
				int data_bit_pos = i - j->irpre;
				int w_idx = data_bit_pos / 32;
				int b_idx = data_bit_pos % 32;

				val = (w_idx < ir_words_len) ?
				      (int)((ir_words[w_idx] >> b_idx) & 1) : 0;
				capture = 1;
			} else {
				val = 1; capture = 0;
			}

			int is_last = (i == total_irlen - 1);
			int tdo = jtag_clock_bit(j, is_last ? 1 : 0, val);

			if (capture && ir_count < MAX_CAPTURE_BITS)
				captured_ir_bits[ir_count++] = tdo;
		}

		int seq2[] = { 1, 0 };

		jtag_transition_tms(j, seq2, 2);
		j->current_state = STATE_RTI;
		JTAG_LOG(j, "TAP State: %s", STATE_NAMES[j->current_state]);
	}

	/* --- 2. DR SHIFT PHASE --- */
	if (drlen > 0) {
		int seq[] = { 1, 0, 0 };

		jtag_transition_tms(j, seq, 3);
		j->current_state = STATE_SHIFT_DR;
		JTAG_LOG(j, "TAP State: %s", STATE_NAMES[j->current_state]);

		for (int i = 0; i < total_drlen; i++) {
			int val, capture;

			if (i < j->drpre) {
				val = 0; capture = 0;
			} else if (i < j->drpre + drlen) {
				int data_bit_pos = i - j->drpre;
				int w_idx = data_bit_pos / 32;
				int b_idx = data_bit_pos % 32;

				val = (w_idx < dr_words_len) ?
				      (int)((dr_words[w_idx] >> b_idx) & 1) : 0;
				capture = 1;
			} else {
				val = 0; capture = 0;
			}

			int is_last = (i == total_drlen - 1);
			int tdo = jtag_clock_bit(j, is_last ? 1 : 0, val);

			if (capture && dr_count < MAX_CAPTURE_BITS)
				captured_dr_bits[dr_count++] = tdo;
		}

		int seq2[] = { 1, 0 };

		jtag_transition_tms(j, seq2, 2);
		j->current_state = STATE_RTI;
		JTAG_LOG(j, "TAP State: %s", STATE_NAMES[j->current_state]);
	}

	/* --- Report captured data --- */
	char hexbuf[512];

	if (irlen > 0) {
		jtag_bits_to_hex_words(captured_ir_bits, ir_count, hexbuf, sizeof(hexbuf));
		printf("IRCAP: %s\n", hexbuf);
	}
	if (drlen > 0) {
		jtag_bits_to_hex_words(captured_dr_bits, dr_count, hexbuf, sizeof(hexbuf));
		printf("DRCAP: %s\n", hexbuf);
	}
}

/* ============================================================
 * MAIN BOOT SEQUENCE & REPL INTERFACE
 * ============================================================
 */

static void jtag_init_gpio(JTAGController *j)
{
	init(j->tck_pin);
	set_dir(j->tck_pin, GPIO_OUT);
	put(j->tck_pin, 0);
	init(j->tms_pin);
	set_dir(j->tms_pin, GPIO_OUT);
	put(j->tms_pin, 1);
	init(j->tdi_pin);
	set_dir(j->tdi_pin, GPIO_OUT);
	put(j->tdi_pin, 0);
	init(j->tdo_pin);
	set_dir(j->tdo_pin, GPIO_IN);

	init(j->trst_pin);
	jtag_set_trst_drive_high(j);

	init(j->jtag_ce_pin);
	set_dir(j->jtag_ce_pin, GPIO_OUT);
	put(j->jtag_ce_pin, 1);
}

int apply_bt_jtag_workaround(int stop_after_rst)
{
	if (!init_complete)
		return -1;

	JTAGController jtag = {
		.tck_pin = PIN_TCK, .tms_pin = PIN_TMS, .tdi_pin = PIN_TDI,
		.tdo_pin = PIN_TDO, .trst_pin = PIN_TRST, .jtag_ce_pin = PIN_JTAG_CE,
		.irpre = 0, .irpost = 0, .drpre = 0, .drpost = 0,
		.debug = true, .current_state = STATE_TLR,
	};

	jtag_init_gpio(&jtag);

	/* 1. Wait for target ready (blinks LED slowly) */
	if (!jtag_wait_for_target_ready(&jtag, 600))
		return 0;

	/* 2. Run the automated sequence */
	printf("--- Starting Automated JTAG Sequence ---\n");

	jtag_reset_via_trst(&jtag);
	jtag_reset_via_tms(&jtag);

	if (stop_after_rst)
		return 0;

	jtag.irpre = 16; jtag.irpost = 0; jtag.drpre = 1; jtag.drpost = 0;
	sleep_ms(50);
	printf("Configured: irpre=16, irpost=0, drpre=1, drpost=0\n");

	printf("Executing Scan 1...\n");
	{
		u32 ir_words[] = { 0x9befff3a, 0x3f };
		u32 dr_words[] = { 0x0, 0x0, 0x04000000, 0x0 };

		jtag_execute_scan(&jtag, 38, ir_words, 2, 128, dr_words, 4);
	}

	sleep_ms(50);
	printf("Executing Scan 2...\n");
	{
		u32 ir_words[] = { 0xfffffffe, 0x3f };
		u32 dr_words[] = { 0x0 };

		jtag_execute_scan(&jtag, 38, ir_words, 2, 32, dr_words, 1);
	}

	printf("Sleeping\n");
	sleep_ms(50);

	printf("BT Chip ID...\n");
	{
		u32 ir_words[] = { 0xffe7f23a, 0x3f };
		u32 dr_words[] = { 0x00661512 };
		u32 dr_words_1[] = { 0x00 };

		jtag_execute_scan(&jtag, 38, ir_words, 2, 32, dr_words, 1);
		//jtag_execute_scan(&jtag, 38, ir_words, 2, 32, dr_words, 1);
		jtag_execute_scan(&jtag, 0, ir_words, 0, 32, dr_words_1, 1);
	}

	sleep_ms(50);
	printf("JTAG read 7000 ...\n");
	{
		u32 ir_words[] = { 0xffe7f23a, 0x3f };
		u32 dr_words[] = { 0x00840118 };

		jtag_execute_scan(&jtag, 38, ir_words, 2, 32, dr_words, 1);
	}
	sleep_ms(50);
	{
		u32 ir_words[] = { 0xffe7f23a, 0x3f };
		u32 dr_words[] = { 0x007000 };

		jtag_execute_scan(&jtag, 0, ir_words, 2, 32, dr_words, 1);
	}

	sleep_ms(50);
	printf("JTAG write 7000 ...\n");
	{
		u32 ir_words[] = { 0xffe7f23a, 0x3f };
		u32 dr_words[] = { 0x00840119 };

		jtag_execute_scan(&jtag, 38, ir_words, 2, 32, dr_words, 1);
	}
	sleep_ms(50);
	{
		u32 ir_words[] = { 0xffe7f23a, 0x3f };
		u32 dr_words[] = { 0x007000 };

		jtag_execute_scan(&jtag, 38, ir_words, 2, 32, dr_words, 1);
	}
	sleep_ms(50);
	printf("JTAG read 7000 ...\n");
	{
		u32 ir_words[] = { 0xffe7f23a, 0x3f };
		u32 dr_words[] = { 0x00840118 };

		jtag_execute_scan(&jtag, 38, ir_words, 2, 32, dr_words, 1);
	}
	sleep_ms(50);
	{
		u32 ir_words[] = { 0xffe7f23a, 0x3f };
		u32 dr_words[] = { 0x007000 };

		jtag_execute_scan(&jtag, 0, ir_words, 2, 32, dr_words, 1);
	}

	printf("--- Automated Sequence Complete ---\n");

	// set all the GPIOs to tristate
	for (int i = 0; i < MAX_GPIOS; i++)
		unexport(i);
	return 0;
}
