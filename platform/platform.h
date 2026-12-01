#include<linux/mod_devicetable.h>

struct pcdev_platform_data {
	size_t size;
	int perm;
	const char *serial_number;
};


#define RDWR 0x11
#define RDONLY 0x01
#define WRONLY 0x10

loff_t pcd_llseek(struct file *filp, loff_t offset, int whence);

ssize_t pcd_read(struct file *filp, char __user *buff,
                 size_t count, loff_t *f_pos);

ssize_t pcd_write(struct file *filp, const char __user *buff,
                  size_t count, loff_t *f_pos);

int check_permissions(int perm, int acc_mode);

int pcd_open(struct inode *inode, struct file *filp);

int pcd_release(struct inode *inode, struct file *filp);

int pcd_platform_driver_remove(struct platform_device *pdev);

int pcd_platform_driver_probe(struct platform_device *pdev);

void pcdev_release ( struct device * dev);
