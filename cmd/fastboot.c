// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright 2008 - 2009 Windriver, <www.windriver.com>
 * Author: Tom Rix <Tom.Rix@windriver.com>
 *
 * (C) Copyright 2014 Linaro, Ltd.
 * Rob Herring <robh@kernel.org>
 */
#include <common.h>
#include <command.h>
#include <console.h>
#include <g_dnl.h>
#include <fastboot.h>
#include <net.h>
#include <usb.h>
#include <watchdog.h>
#include <linux/stringify.h>
#include <search.h>

static int do_fastboot_udp(int argc, char *const argv[],
			   uintptr_t buf_addr, size_t buf_size)
{
#if CONFIG_IS_ENABLED(UDP_FUNCTION_FASTBOOT)
	int err = net_loop(FASTBOOT);

	if (err < 0) {
		printf("fastboot udp error: %d\n", err);
		return CMD_RET_FAILURE;
	}

	return CMD_RET_SUCCESS;
#else
	pr_err("Fastboot UDP not enabled\n");
	return CMD_RET_FAILURE;
#endif
}

static int __maybe_unused do_fastboot_usb(int argc, char *const argv[],
			   uintptr_t buf_addr, size_t buf_size)
{
#if CONFIG_IS_ENABLED(USB_FUNCTION_FASTBOOT)
	int controller_index = 0;
	int ret;
/*
 * Renesas USB controller no needs to call @board_usb_init function,
 * that's why we don't need to pass the @usb_controller argument.
 */
#ifndef CONFIG_USB_RENESAS_USBHS
	char *usb_controller;
	char *endp;

	if (argc < 2)
		return CMD_RET_USAGE;

	usb_controller = argv[1];
	controller_index = simple_strtoul(usb_controller, &endp, 0);
	if (*endp != '\0') {
		pr_err("Error: Wrong USB controller index format\n");
		return CMD_RET_FAILURE;
	}

	ret = usb_gadget_initialize(controller_index);
	if (ret) {
		pr_err("USB init failed: %d\n", ret);
		return CMD_RET_FAILURE;
	}
#endif

	g_dnl_clear_detach();
	ret = g_dnl_register("usb_dnl_fastboot");
	if (ret)
		return ret;


	if (!g_dnl_board_usb_cable_connected()) {
		puts("\rUSB cable not detected.\n" \
		     "Command exit.\n");
		ret = CMD_RET_FAILURE;
		goto exit;
	}

	while (1) {
		if (g_dnl_detach())
			break;
		if (ctrlc())
			break;
		WATCHDOG_RESET();
		usb_gadget_handle_interrupts(controller_index);
	}

	ret = CMD_RET_SUCCESS;

exit:
	g_dnl_unregister();
	g_dnl_clear_detach();
	usb_gadget_release(controller_index);

	return ret;
#else
	pr_err("Fastboot USB not enabled\n");
	return CMD_RET_FAILURE;
#endif
}

/**
 * on_fastboot_mode() - Check and update the actual value of fastboot_mode
 * when the env var changes
 *
 * @name:   changed environment variable
 * @value:  new value of the environment variable
 * @op:     operation (create, overwrite, or delete)
 * @flags:  attributes of environment variable change,
 *      see flags H_* in include/search.h
 *
 * This will check for a valid fastboot_mode and only apply it if valid.
 *
 * Return:  0 on success, 1 on error
 */
static int on_fastboot_mode(const char *name, const char *value, enum env_op op,
	int flags)
{
	switch (op) {
	case env_op_create:
		if ((flags & H_INTERACTIVE) != 0) {
			printf("## WARNING - Do not allow manually"
				" creating %s\n", name);
			return 1;
		} else {
			return 0;
		}
	case env_op_overwrite:
		if ((flags & H_PROGRAMMATIC) != 0) {
			return 0;
		} else {
			printf("## WARNING - Do not allow manually"
				" editing %s\n", name);
			return 1;
		}
	case env_op_delete:
		printf("## WARNING - Do not allow manually deleting %s\n", name);
		return 1;
	default:
		return 0;
	}

	return 0;
}
U_BOOT_ENV_CALLBACK(fastboot_mode, on_fastboot_mode);

int do_fastboot(struct cmd_tbl *cmdtp, int flag, int argc,
		       char *const argv[])
{
	uintptr_t buf_addr = (uintptr_t)NULL;
	size_t buf_size = 0;

/* Use fastboot USB method by default for Renesas products */
#ifndef CONFIG_USB_RENESAS_USBHS
	if (argc < 2)
		return CMD_RET_USAGE;
#endif

	while (argc > 1 && **(argv + 1) == '-') {
		char *arg = *++argv;

		--argc;
		while (*++arg) {
			switch (*arg) {
			case 'l':
				if (--argc <= 0)
					return CMD_RET_USAGE;
				buf_addr = hextoul(*++argv, NULL);
				goto NXTARG;

			case 's':
				if (--argc <= 0)
					return CMD_RET_USAGE;
				buf_size = hextoul(*++argv, NULL);
				goto NXTARG;

			default:
				return CMD_RET_USAGE;
			}
		}
NXTARG:
		;
	}

/*
 * Renesas USB controller no needs to call @board_usb_init function,
 * that's why we don't need to pass the @usb_controller argument.
 */
#ifndef CONFIG_USB_RENESAS_USBHS
	/* Handle case when USB controller param is just '-' */
	if (argc == 1) {
		pr_err("Error: Incorrect USB controller index\n");
		return CMD_RET_USAGE;
	}
#endif

	fastboot_init((void *)buf_addr, buf_size);

	if (argv[1] != NULL) {
		if (!strcmp(argv[1], "udp")) {
			env_set("fastboot_mode", "udp");
			env_save();
			return do_fastboot_udp(argc, argv, buf_addr, buf_size);
		}

		if (!strcmp(argv[1], "usb")) {
			env_set("fastboot_mode", "usb");
			env_save();
			argv++;
			argc--;
		}
	}

	/* Handle case when using fastboot command with NO input argument */
	if (env_get("fastboot_mode") == NULL) {
		env_set("fastboot_mode", "usb");
		env_save();
	}

	if (!strcmp(env_get("fastboot_mode"), "udp"))
		return do_fastboot_udp(argc, argv, buf_addr, buf_size);
	else
		return do_fastboot_usb(argc, argv, buf_addr, buf_size);
}

#ifdef CONFIG_SYS_LONGHELP
static char fastboot_help_text[] =
/* Use fastboot USB method by default for Renesas products */
#ifndef CONFIG_USB_RENESAS_USBHS
	"[-l addr] [-s size] usb <controller> | udp\n"
#else
	"[-l addr] [-s size] [usb] | udp\n"
#endif
	"\taddr - address of buffer used during data transfers ("
	__stringify(CONFIG_FASTBOOT_BUF_ADDR) ")\n"
	"\tsize - size of buffer used during data transfers ("
	__stringify(CONFIG_FASTBOOT_BUF_SIZE) ")"
	;
#endif

U_BOOT_CMD(
	fastboot, CONFIG_SYS_MAXARGS, 1, do_fastboot,
	"run as a fastboot usb or udp device", fastboot_help_text
);
