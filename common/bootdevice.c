#include <bootdevice.h>

int get_bootdevice()
{
	int idx = CONFIG_FASTBOOT_FLASH_MMC_DEV;
#ifdef CONFIG_DYNAMIC_BOOT_DEVICE
	char *boot_device = env_get("boot_device");

	if (boot_device)
		idx = simple_strtoul(boot_device, NULL, 16);
#endif
	/* Currently only support MMC/SD id 0 and 1 */
	return (idx < 0) || (idx > 1) ? CONFIG_FASTBOOT_FLASH_MMC_DEV : idx;
}
