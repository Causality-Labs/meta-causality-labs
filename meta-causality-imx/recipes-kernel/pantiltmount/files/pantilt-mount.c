// SPDX-License-Identifier: GPL-2.0-only
#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/poll.h>
#include <linux/device.h>

#define PANTILT_MOUNT "pantilt_mount"
static dev_t pantilt_devt; // Major, Minor number struct
static struct cdev pantilt_cdev; // character device structure.
static struct class *pantilt_class;

static int pantilt_open(struct inode *inode, struct file *filp)
{
	pr_info(PANTILT_MOUNT ": open\n");
	return 0;
}

static int pantilt_release(struct inode *inode, struct file *filp)
{
	pr_info(PANTILT_MOUNT ": release\n");
	return 0;
}

static long pantilt_unlocked_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	pr_info(PANTILT_MOUNT ": unlocked_ioctl cmd=0x%x\n", cmd);
	return -ENOTTY;
}

static long pantilt_compat_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	pr_info(PANTILT_MOUNT ": compat_ioctl cmd=0x%x\n", cmd);
	return -ENOTTY;
}

static ssize_t pantilt_read(struct file *filp, char __user *buf, size_t count, loff_t *ppos)
{
	pr_info(PANTILT_MOUNT ": read count=%zu\n", count);
	return 0; /* end of file */
}

static __poll_t pantilt_poll(struct file *filp, struct poll_table_struct *wait)
{
	pr_info(PANTILT_MOUNT ": poll\n");
	return 0; /* nothing ready */
}

static ssize_t pantilt_write(struct file *filp, const char __user *buf, size_t count, loff_t *ppos)
{
	pr_info(PANTILT_MOUNT ": write count=%zu\n", count);
	return count; /* pretend we consumed everything */
}


static const struct file_operations pantilt_fops = {
	.owner = THIS_MODULE,
	.open = pantilt_open,
	.release = pantilt_release,
	.unlocked_ioctl = pantilt_unlocked_ioctl,
	.compat_ioctl = pantilt_compat_ioctl,
	.read = pantilt_read,
	.poll = pantilt_poll,
	.write = pantilt_write,
};

static int __init pantilt_init(void)
{
	int ret;
	struct device *dev;

	/*
	 * Ask the kernel for a free device number (major + minor).
	 * The major number identifies this driver; the minor number
	 * identifies the device. We ask for 1 device, starting at minor 0.
	 */
	ret = alloc_chrdev_region(&pantilt_devt, 0, 1, PANTILT_MOUNT);
	if (ret < 0) {
		pr_err(PANTILT_MOUNT ": alloc_chrdev_region failed: %d\n", ret);
		return ret;
	}

	/*
	 * Fill in the cdev with our table of functions (open, read,
	 * write, ...). Nothing is visible to the system yet.
	 */
	cdev_init(&pantilt_cdev, &pantilt_fops);

	/*
	 * Link the cdev to our device number. From here on, opening a
	 * file with this number calls our functions.
	 */
	ret = cdev_add(&pantilt_cdev, pantilt_devt, 1);
	if (ret) {
		pr_err(PANTILT_MOUNT ": cdev_add failed: %d\n", ret);
		goto err_region;
	}

	/*
	 * Create a device class (a category for our device).
	 * It shows up as /sys/class/pantilt_mount/.
	 */
	pantilt_class = class_create(PANTILT_MOUNT);
	if (IS_ERR(pantilt_class)) {
		ret = PTR_ERR(pantilt_class);
		pr_err(PANTILT_MOUNT ": class_create failed: %d\n", ret);
		goto err_cdev;
	}

	/*
	 * Register our device in that class. This tells udev/mdev about
	 * it, and they create /dev/pantilt_mount for us automatically.
	 */
	dev = device_create(pantilt_class, NULL, pantilt_devt, NULL, PANTILT_MOUNT);
	if (IS_ERR(dev)) {
		ret = PTR_ERR(dev);
		pr_err(PANTILT_MOUNT ": device_create failed: %d\n", ret);
		goto err_class;
	}

	pr_info(PANTILT_MOUNT ": hello world\n");
	pr_info(PANTILT_MOUNT ": major=%u minor=%u\n", MAJOR(pantilt_devt), MINOR(pantilt_devt));

	return 0;

err_class:
	class_destroy(pantilt_class);
err_cdev:
	cdev_del(&pantilt_cdev);
err_region:
	unregister_chrdev_region(pantilt_devt, 1);
	return ret;
}

static void __exit pantilt_exit(void)
{
	device_destroy(pantilt_class, pantilt_devt);
	class_destroy(pantilt_class);
	cdev_del(&pantilt_cdev);
	unregister_chrdev_region(pantilt_devt, 1);
	pr_info(PANTILT_MOUNT ": goodbye world\n");
}

module_init(pantilt_init);
module_exit(pantilt_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Ime Asamudo");
MODULE_DESCRIPTION("Pan-tilt mount driver");
