// SPDX-License-Identifier: GPL-2.0-only
#include <linux/init.h>
#include <linux/module.h>

static int __init pantilt_init(void)
{
	pr_info("pantilt-mount: hello world\n");
	return 0;
}

static void __exit pantilt_exit(void)
{
	pr_info("pantilt-mount: goodbye world\n");
}

module_init(pantilt_init);
module_exit(pantilt_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Pan-tilt mount hello world driver");
