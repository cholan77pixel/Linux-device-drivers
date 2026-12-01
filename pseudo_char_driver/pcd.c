#include<linux/module.h>
#include<linux/fs.h>
#include<linux/cdev.h>
#include<linux/device.h>
#include<linux/kdev_t.h>
#include<linux/uaccess.h>

#undef pr_fmt
#define pr_fmt(fmt) "%s:  " fmt,__func__

#define DEV_MEM_SIZE 512

char device_buffer [DEV_MEM_SIZE];

dev_t device_number;

struct cdev pcd_cdev;
struct file_operations pcd_fops;
struct class *pcd_class;
struct device *pcd_device; 

loff_t pcd_llseek ( struct file *filp, loff_t offset, int whence )
{
	
	loff_t temp;
	pr_info ( "llseek requested \n");
	pr_info( " Current value of file position : %lld ", filp->f_pos);

	switch(whence)
	{
		case SEEK_SET:
			if((offset > DEV_MEM_SIZE) || (offset < 0))
				return -EINVAL;
			filp->f_pos = offset;
			break;
		case SEEK_CUR:
			temp=filp->f_pos+offset;
			if((temp>DEV_MEM_SIZE) ||(temp<0))
				return -EINVAL;
			filp->f_pos = temp;
			break;
		case SEEK_END:
			temp=DEV_MEM_SIZE+offset;
			if((temp>DEV_MEM_SIZE) ||(temp<0))
			filp->f_pos = DEV_MEM_SIZE+offset;
			break;
		default:
			return -EINVAL;
	}

	pr_info( "Updated value of file position : %lld ", filp->f_pos);
	return filp->f_pos;
}

ssize_t pcd_read(struct file *filp, char __user *buff, size_t count, loff_t *f_pos)
{
	pr_info("Read requested for %zu bytes \n",count);
	pr_info("Current file position = %lld\n",*f_pos);

	
	/* Adjust the 'count' */
	if((*f_pos + count) > DEV_MEM_SIZE)
		count = DEV_MEM_SIZE - *f_pos;

	/*copy to user */
	if(copy_to_user(buff,&device_buffer[*f_pos],count)){
		return -EFAULT;
	}

	/*update the current file postion */
	*f_pos += count;

	pr_info("Number of bytes successfully read = %zu\n",count);
	pr_info("Updated file position = %lld\n",*f_pos);

	/*Return number of bytes which have been successfully read */
	return count;
}

ssize_t pcd_write(struct file *filp, const char __user *buff, size_t count, loff_t *f_pos)
{
	pr_info("Write requested for %zu bytes\n",count);
	pr_info("Current file position = %lld\n",*f_pos);

	
	/* Adjust the 'count' */
	if((*f_pos + count) > DEV_MEM_SIZE)
		count = DEV_MEM_SIZE - *f_pos;

	if(!count){
		pr_err("No space left on the device \n");
		return -ENOMEM;
	}

	/*copy from user */
	if(copy_from_user(&device_buffer[*f_pos],buff,count)){
		return -EFAULT;
	}

	/*update the current file postion */
	*f_pos += count;

	pr_info("Number of bytes successfully written = %zu\n",count);
	pr_info("Updated file position = %lld\n",*f_pos);

	/*Return number of bytes which have been successfully written */
	return count;
}

int pcd_open(struct inode *inode , struct file *filp)
{
	pr_info("Open succesfully \n");
	return 0;
}

int pcd_release ( struct inode *inode, struct file *filp)
{
	pr_info("Release succesfully \n");
	return 0;
}

struct file_operations pcd_fops = {
	.open=pcd_open,
	.llseek = pcd_llseek,
	.read=pcd_read,
	.write=pcd_write,
	.release = pcd_release
};

static int __init pcd_init (void)
{
	int ret;

	/*create the device number*/
	ret = alloc_chrdev_region(&device_number,0,1,"pcd_devices");
	if( ret < 0)
	{
		pr_err("Device number allocation failed \n");
		goto out;
	}

	/*printing MAJOR number and MINOR number */
	pr_info("Device number <major>:<minor> = %d:%d", MAJOR(device_number), MINOR(device_number));
	pr_info("Step 1: Device number allocated\n");

	/* Initialize the cdev structure - to represent our character device*/
	cdev_init(&pcd_cdev,&pcd_fops);
	pr_info("Step 2: cdev initialized\n");

        /* Register our character device to the kernel ( VFS sub system) */
	pcd_cdev.owner = THIS_MODULE;
	ret = cdev_add(&pcd_cdev, device_number, 1);
	if(ret<0)
	{
		pr_err("cdev registration failed \n");
		goto unregister_chrdev_region;
	}
	pr_info("Step 3: cdev added\n");

	/* create class under /sys/class/ */
	pcd_class = class_create("class_pcd");
	if(IS_ERR(pcd_class))
	{
		pr_err("Class creation failed \n");
		ret = PTR_ERR(pcd_class);
		goto cdev_deletion;
	}
	pr_info("Step 4: Class created\n");

	/* populate the device number and device information to sysfs */
        pcd_device = device_create ( pcd_class, NULL, device_number, NULL, "pcd");
	if(IS_ERR(pcd_device))
        {
                pr_err("device creation failed \n");
                ret = PTR_ERR(pcd_device);
                goto class_deletion;
        }
	pr_info("Step 5: Device created\n");

	pr_info("Module initialization is succesfull");

	return 0;

class_deletion:
	class_destroy(pcd_class);
cdev_deletion:
        cdev_del(&pcd_cdev);
unregister_chrdev_region:
	unregister_chrdev_region(device_number,1);
out:
	pr_err("Module insertion failed \n");
	return ret;

}

static void __exit pcd_cleanup(void)
{
        device_destroy( pcd_class, device_number);
	class_destroy(pcd_class); 
	cdev_del(&pcd_cdev);
	unregister_chrdev_region(device_number,1); 
	pr_info("Module unloaded");
}


module_init(pcd_init);
module_exit(pcd_cleanup);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Cholan");
MODULE_DESCRIPTION("Psuedo character device driver");
