// SPDX-License-Identifier: GPL-2.0+
/*
 * (C) Copyright 2000
 * Wolfgang Denk, DENX Software Engineering, wd@denx.de.
 */

/* #define	DEBUG	*/

#include <common.h>
#include <autoboot.h>
#include <bootstage.h>
#include <cli.h>
#include <command.h>
#include <console.h>
#include <env.h>
#include <init.h>
#include <net.h>
#include <version.h>
#include <fastboot.h>
#include <efi_loader.h>

#if defined(CONFIG_CMD_FASTBOOT)
extern int do_fastboot(struct cmd_tbl *cmdtp, int flag, int argc, char *const argv[]);
#endif

static void run_preboot_environment_command(void)
{
	char *p;

	p = env_get("preboot");
	if (p != NULL) {
		int prev = 0;

		if (IS_ENABLED(CONFIG_AUTOBOOT_KEYED))
			prev = disable_ctrlc(1); /* disable Ctrl-C checking */

		run_command_list(p, -1, 0);

		if (IS_ENABLED(CONFIG_AUTOBOOT_KEYED))
			disable_ctrlc(prev);	/* restore Ctrl-C checking */
	}
}

/* Read command from BCB */
#if defined(CONFIG_ANDROID_BOOT_IMAGE) && defined(CONFIG_CMD_FASTBOOT)
static void load_android_bootloader_params(void)
{
	struct bootloader_message bcb;
	char * bootmode = "android";
	const char *reason;

	if(get_bootloader_message(&bcb)) {
		printf("Failed to read Android bootloader record.\n");
		return;
	}

	if (strstr(bcb.command, "bootloader") != NULL) {
		bootmode = "fastboot";

		if ((bcb.status[0] != 0) && (bcb.status[0] != 255)) {
			printf("Boot status: %.*s\n", (int)sizeof(bcb.status), bcb.status);
			if (strncmp("OKAY", bcb.status, strlen("OKAY")))
				printf("ERROR! Last operation has failed!\n");
		}

		/* Clear only recovery part of bootloader message */
		memset(&bcb.command, 0, sizeof(bcb.command));
		memset(&bcb.status, 0, sizeof(bcb.status));
		memset(&bcb.recovery, 0, sizeof(bcb.recovery));

		if(set_bootloader_message(&bcb)) {
			printf("Error writing bcb!\n");
		}
	} else {
		/*
		* We need to check if this is normal boot or recovery
		* The bcb may contain reason, subreason and details
		* separated by comma delimiter. We need to check only
		* "reason" field.
		*/
		reason = strchr(bcb.command, ',');
		if (reason != NULL) {
			reason = strtok(bcb.command, ",");
		} else {
			reason = bcb.command;
		}

		if (strstr(reason, "recovery") != NULL) {
			bootmode = "recovery";
		}
	}

	printf("Setting bootmode '%s'\n", bootmode);
	env_set("bootmode", bootmode);
}
#endif

static void set_product_device_name(void)
{
	switch (rmobile_get_cpu_type()) {
		case RMOBILE_CPU_TYPE_R8A7795:
			env_set("product", "hihope_rzg2h");
			break;
		case RMOBILE_CPU_TYPE_R8A7796:
			env_set("product", "hihope_rzg2m");
			break;
		case RMOBILE_CPU_TYPE_R8A77965:
			env_set("product", "hihope_rzg2n");
			break;
		default:
			break;
	}
}

/* We come here after U-Boot is initialised and ready to process commands */
void main_loop(void)
{
	const char *s;
	char *const fastboot_usb[] = {"usb", "27"};
	char *const fastboot_udp[] = {"udp", "27"};

	bootstage_mark_name(BOOTSTAGE_ID_MAIN_LOOP, "main_loop");

	if (IS_ENABLED(CONFIG_VERSION_VARIABLE))
		env_set("ver", version_string);  /* set version variable */

	cli_init();
	/* Set proper platform in environment */
	rzg2_preset_env();

#if defined(CONFIG_ANDROID_BOOT_IMAGE) && defined(CONFIG_CMD_FASTBOOT)
	load_android_bootloader_params();

	if ((s = env_get("bootmode")) != NULL && !strcmp(s, "fastboot")) {
		if (!strcmp(env_get("fastboot_mode"), "udp"))
			do_fastboot(NULL, 0, 2, fastboot_udp);
		else
			do_fastboot(NULL, 0, 2, fastboot_usb);
	}
#endif

	set_product_device_name();

	if (IS_ENABLED(CONFIG_USE_PREBOOT))
		run_preboot_environment_command();

	if (IS_ENABLED(CONFIG_UPDATE_TFTP))
		update_tftp(0UL, NULL, NULL);

	if (IS_ENABLED(CONFIG_EFI_CAPSULE_ON_DISK_EARLY))
		efi_launch_capsules();

	s = bootdelay_process();
	if (cli_process_fdt(&s))
		cli_secure_boot_cmd(s);

	autoboot_command(s);

	cli_loop();
	panic("No CLI available");
}
