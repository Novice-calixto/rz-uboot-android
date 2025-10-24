/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * CALIXTO SYSTEMS PVT LTD
 */

#ifndef __RZG2L_VERSA_H
#define __RZG2L_VERSA_H

#include <asm/arch/rmobile.h>

#define CONFIG_REMAKE_ELF

#ifdef CONFIG_SPL
#define CONFIG_SPL_TARGET	"spl/u-boot-spl.scif"
#endif

/* boot option */

#define CONFIG_CMDLINE_TAG
#define CONFIG_SETUP_MEMORY_TAGS
#define CONFIG_INITRD_TAG

/* Generic Interrupt Controller Definitions */
/* RZ/G2L use GIC-v3 */
#define CONFIG_GICV3
#define GICD_BASE	0x11900000
#define GICR_BASE	0x11960000

/* console */
#define CONFIG_SYS_CBSIZE		2048
#define CONFIG_SYS_BARGSIZE		CONFIG_SYS_CBSIZE
#define CONFIG_SYS_MAXARGS		64
#define CONFIG_SYS_BAUDRATE_TABLE	{ 115200, 38400 }

/* PHY needs a longer autoneg timeout */
#define PHY_ANEG_TIMEOUT		20000

/* MEMORY */
#define CONFIG_SYS_INIT_SP_ADDR		CONFIG_SYS_TEXT_BASE

/* SDHI clock freq */
#define CONFIG_SH_SDHI_FREQ		133000000

/* Reduce reserved area */
#ifdef REDUCE_RESERVED_MEM
#define DRAM_RSV_SIZE			0x00200000
#else
#define DRAM_RSV_SIZE			0x08000000
#endif
#define CONFIG_SYS_SDRAM_BASE		(0x40000000 + DRAM_RSV_SIZE)
#define CONFIG_SYS_SDRAM_SIZE		(0x80000000u - DRAM_RSV_SIZE) //total 2GB
#define CONFIG_SYS_LOAD_ADDR		0x58000000
#define CONFIG_LOADADDR			CONFIG_SYS_LOAD_ADDR // Default load address for tfpt,bootp...
#define CONFIG_VERY_BIG_RAM
#define CONFIG_MAX_MEM_MAPPED		(0x80000000u - DRAM_RSV_SIZE)

#define CONFIG_SYS_MONITOR_BASE		0x00000000
#define CONFIG_SYS_MONITOR_LEN		(1 * 1024 * 1024)
#define CONFIG_SYS_MALLOC_LEN		(192 * 1024 * 1024)
#define CONFIG_SYS_BOOTM_LEN		(64 << 20)

/* The HF/QSPI layout permits up to 1 MiB large bootloader blob */
#define CONFIG_BOARD_SIZE_LIMIT		1048576
 
/* ENV setting */

#define CONFIG_EXTRA_ENV_SETTINGS \
        "fdt_high=0xffffffffffffffff\0" \
	"initrd_high=0xffffffffffffffff\0" \
	"serialno=0000\0" \
	"product=rzg2l_versa\0" \
	"recovery=setenv bootmode recovery; run bootcmd;\0"

#ifdef CONFIG_DYNAMIC_BOOT_DEVICE
#define NUM_BOOT_DEVICE 2
/* Structure of this macro for automate select boot_device
 *   <boot_device id>, <boot_device in linux sysfs>,
 */
#define MAP_BOOT_DEVICE \
	"0", "soc/11c00000.sd", \
	"1", "soc/11c10000.sd",
#endif

/* For board */
/* Ethernet RAVB */
#define CONFIG_BITBANGMII_MULTI
#define WA_WDT_RESET

#ifndef __ASSEMBLY__
void rzg2_preset_env(void);
void init_noreset_vars(void);
void restore_noreset_vars(void);
unsigned get_bootloader_size(void);
#endif

#endif /* __RZG2L_VERSA_H */
