// SPDX-License-Identifier: GPL-2.0-only
#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/poll.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/kfifo.h>

#define PANTILT_MOUNT "pantilt-mount"
#define PANTILT_BUF_SIZE 256

struct pantilt_dev {
	struct cdev cdev; 
	DECLARE_KFIFO(fifo, char, PANTILT_BUF_SIZE);
};

static dev_t pantilt_devt;
static struct class *pantilt_class;
static struct pantilt_dev pantilt; 


static int pantilt_open(struct inode *inode, struct file *filp)
{
	struct pantilt_dev *dev = container_of(inode->i_cdev, struct pantilt_dev, cdev);

	filp->private_data = dev;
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
	struct pantilt_dev *dev = filp->private_data;
	unsigned int bytes_read = 0;

	if (kfifo_to_user(&dev->fifo, buf, count, &bytes_read))
		return -EFAULT;

	pr_info(PANTILT_MOUNT ": read %zu bytes\n", bytes_read);

	return bytes_read;
}

static __poll_t pantilt_poll(struct file *filp, struct poll_table_struct *wait)
{
	pr_info(PANTILT_MOUNT ": poll\n");
	return 0;
}

static ssize_t pantilt_write(struct file *filp, const char __user *buf, size_t count, loff_t *ppos)
{
	struct pantilt_dev *dev = filp->private_data;
	unsigned int bytes_written;

	if (kfifo_from_user(&dev->fifo, buf, count, &bytes_written))
		return -EFAULT;

	if (bytes_written == 0)
		return -ENOSPC;          /* fifo is full */

	pr_info(PANTILT_MOUNT ": wrote %u bytes\n", bytes_written);
	return bytes_written;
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

	ret = alloc_chrdev_region(&pantilt_devt, 0, 1, PANTILT_MOUNT);
	if (ret < 0) {
		pr_err(PANTILT_MOUNT ": alloc_chrdev_region failed: %d\n", ret);
		return ret;
	}

	INIT_KFIFO(pantilt.fifo);

	cdev_init(&pantilt.cdev, &pantilt_fops);

	ret = cdev_add(&pantilt.cdev, pantilt_devt, 1);
	if (ret) {
		pr_err(PANTILT_MOUNT ": cdev_add failed: %d\n", ret);
		goto err_region;
	}

	pantilt_class = class_create(PANTILT_MOUNT);
	if (IS_ERR(pantilt_class)) {
		ret = PTR_ERR(pantilt_class);
		pr_err(PANTILT_MOUNT ": class_create failed: %d\n", ret);
		goto err_cdev;
	}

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
	cdev_del(&pantilt.cdev);
err_region:
	unregister_chrdev_region(pantilt_devt, 1);
	return ret;
}

static void __exit pantilt_exit(void)
{
	device_destroy(pantilt_class, pantilt_devt);
	class_destroy(pantilt_class);
	cdev_del(&pantilt.cdev);
	unregister_chrdev_region(pantilt_devt, 1);
	pr_info(PANTILT_MOUNT ": goodbye world\n");
}

module_init(pantilt_init);
module_exit(pantilt_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Ime Asamudo");
MODULE_DESCRIPTION("Pan-tilt mount driver");
