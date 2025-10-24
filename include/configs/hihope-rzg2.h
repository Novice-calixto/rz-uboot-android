/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * include/configs/hihope-rzg2.h
 *     This file is HOPERUN HiHope RZ/G2 board configuration.
 *
 * Copyright (C) 2020 Renesas Electronics Corporation
 */

#ifndef __HIHOPE_RZG2_H
#define __HIHOPE_RZG2_H

#include "rcar-gen3-common.h"

/* Ethernet RAVB */
#define CONFIG_BITBANGMII_MULTI

/* Generic Timer Definitions (use in assembler source) */
#define COUNTER_FREQUENCY	0xFE502A	/* 16.66MHz from CPclk */

/* Reserved mem for Kernel/dtb ECC area */
#define CONFIG_PRAM		(32 * 1024)

#define CONFIG_EXTRA_ENV_SETTINGS \
	"usb_pgood_delay=2000\0" \
	"fdt_high=0xffffffffffffffff\0" \
	"initrd_high=0xffffffffffffffff\0" \
	"serialno=0000\0" \
	"recovery=setenv bootmode recovery; run bootcmd;\0" \
	"use_sample_rate_441k=0\0" \
	"use_usb_wifi=0\0"

#ifdef CONFIG_DYNAMIC_BOOT_DEVICE
#define NUM_BOOT_DEVICE	2
/* Structure of this macro for automate select boot_device
 *   <boot_device id>, <boot_device in linux sysfs>,
 */
#define MAP_BOOT_DEVICE \
	"0", "soc/ee100000.mmc", \
	"1", "soc/ee160000.sd",
#endif

#endif /* __HIHOPE_RZG2_H */
