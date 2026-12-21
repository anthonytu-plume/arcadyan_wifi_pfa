/*
 * WPS HAL
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: wps_hal.c 773620 2019-03-26 18:31:43Z $
 */

#include <typedefs.h>
#include <stdio.h>

#include <osl.h>

#ifdef __linux__
#include <sys/time.h>
#include <signal.h>
#endif	/* __linux__ */

#include <wps_led.h>
#include <wps_gpio.h>

#ifdef _TUDEBUGTRACE
#define WPS_LED_ERROR(fmt, arg...) printf(fmt, ##arg)
#define WPS_LED_INFO(fmt, arg...) printf(fmt, ##arg)
#else
#define WPS_LED_ERROR(fmt, arg...)
#define WPS_LED_INFO(fmt, arg...)
#endif

#if defined(__linux__)

static void
wps_hal_led_timer_init()
{
	struct itimerval tv;
	struct sigaction sact;

	sigemptyset(&sact.sa_mask);
	sact.sa_flags = 0;
	sact.sa_handler = wps_gpio_led_blink_timer;
	sigaction(SIGALRM, &sact, NULL);

	tv.it_interval.tv_sec = 0;
	tv.it_interval.tv_usec = WPS_LED_BLINK_TIME_UNIT * 1000;
	tv.it_value.tv_sec = 0;
	tv.it_value.tv_usec = WPS_LED_BLINK_TIME_UNIT * 1000;

	setitimer(ITIMER_REAL, &tv, NULL);
}

static void
wps_hal_led_timer_cleanup()
{
	struct itimerval tv;

	tv.it_interval.tv_sec = 0;
	tv.it_interval.tv_usec = 0;
	tv.it_value.tv_sec = 0;
	tv.it_value.tv_usec = 0;

	setitimer(ITIMER_REAL, &tv, NULL);
}
#endif	/* __linux__ */

/*
 * LED HAL public functions
 */
int
wps_hal_led_init()
{
	int ret;

	/* initial led control through GPIO */
	ret = wps_gpio_led_init();

	/* initial osl gpio led blinking timer */
	wps_hal_led_timer_init();

	return ret;
}

void
wps_hal_led_deinit()
{
	wps_gpio_led_cleanup();
	wps_hal_led_timer_cleanup();
}

void
wps_hal_led_blink(wps_blinktype_t blinktype)
{
	wps_gpio_led_blink(blinktype);
}

/*
 * Push button HAL public functions
 */
wps_btnpress_t
wps_hal_btn_pressed()
{
	return wps_gpio_btn_pressed();
}

int
wps_hal_btn_init()
{
	return wps_gpio_btn_init();
}

void
wps_hal_btn_cleanup()
{
	wps_gpio_btn_cleanup();
}
