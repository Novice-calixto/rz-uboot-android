// SPDX-License-Identifier: GPL-2.0+
/*
 * (C) Copyright 2002
 * Sysgo Real-Time Solutions, GmbH <www.elinos.com>
 * Marius Groeger <mgroeger@sysgo.de>
 *
 * (C) Copyright 2002
 * Sysgo Real-Time Solutions, GmbH <www.elinos.com>
 * Alex Zuepke <azu@sysgo.de>
 *
 * (C) Copyright 2002
 * Gary Jennejohn, DENX Software Engineering, <garyj@denx.de>
 *
 * (C) Copyright 2004
 * DAVE Srl
 * http://www.dave-tech.it
 * http://www.wawnet.biz
 * mailto:info@wawnet.biz
 *
 * (C) Copyright 2004 Texas Insturments
 */

#include <common.h>
#include <command.h>
#include <cpu_func.h>
#include <irq_func.h>
#include <linux/delay.h>
#include <linux/io.h>

#define CPG_BASE_ADDRESS 0x11010000 // H’1101_0000
#define CPG_WDTRST_SEL 0xb14
#define WDT_CH0_BASE 0x12800800
#define WDT_DEFAULT_TIMEOUT 2U
#define F2CYCLE_NSEC(f) (1000000000/f)
#define WDT_CYCLE_MSEC(f, wdttime) ((1024 * 1024 * ((u64)wdttime + 1)) \
                                / ((u64)(f) / 1000000))
#define xinclk 24000000
#define clk_rate 100000000
#define WDTSET 0x04
#define WDTTIM 0x08
#define WDTCNT 0x00
#define WDTINT 0x0C
#define MAX_VAL 0xffff

__weak void reset_misc(void)
{
}

void wdt_delay(void)
{
	u32 delay =  F2CYCLE_NSEC(xinclk)*6 + F2CYCLE_NSEC(clk_rate)*9;
	ndelay(delay);
}

void wa_wdt_reset(void)
{
	// select CPG_WDTRST_SEL to use wdt reset
	writel(0x00770077, CPG_BASE_ADDRESS + CPG_WDTRST_SEL);
	mdelay(50);
	// clear wdt interrupt
	writel(BIT(0), WDT_CH0_BASE + WDTINT);
	wdt_delay();
	/* Initialize timeout value */
	/* We don't care timeout value becase we want to WDT expire ASAP*/
	u32 time_out = (WDT_DEFAULT_TIMEOUT/2) * (1000)/WDT_CYCLE_MSEC(xinclk,0);
	/* Setting period time register only 12 bit set in WDTSET[31:20] */
	time_out <<= 20;
	/* Delay timer before setting watchdog counter*/
	wdt_delay();
	time_out &= 0xFFF00000;
	writel(time_out, WDT_CH0_BASE + WDTSET);
	// Set max value to WDT Lapsed Time Register
	// to cause WDT expire ASAP
	wdt_delay();
	writel(MAX_VAL, WDT_CH0_BASE + WDTTIM);
	wdt_delay();
	// enable wdt timer
	writel(BIT(0), WDT_CH0_BASE + WDTCNT);
}
int do_reset(struct cmd_tbl *cmdtp, int flag, int argc, char *const argv[])
{
	puts ("resetting ...\n");

	mdelay(50);				/* wait 50 ms */

	disable_interrupts();

#if defined(WA_WDT_RESET)
	wa_wdt_reset();
#else
	reset_misc();
#endif
	reset_cpu();

	/*NOTREACHED*/
	return 0;
}
