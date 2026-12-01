#include<linux/module.h>
#include<linux/fs.h>
#include<linux/cdev.h>
#include<linux/device.h>
#include<linux/kdev_t.h>
#include<linux/uaccess.h>

#undef pr_fmt
#define pr_fmt(fmt) "%s:  " fmt,__func__

#define NO_OF_DEVICES 4
#define MEM_SIZE_MAX_PCDEV1 1024
#define MEM_SIZE_MAX_PCDEV2 512
#define MEM_SIZE_MAX_PCDEV3 1024
#define MEM_SIZE_MAX_PCDEV4 512

char device_buffer_pcdev1 [MEM_SIZE_MAX_PCDEV1];
char device_buffer_pcdev2 [MEM_SIZE_MAX_PCDEV2];
char device_buffer_pcdev3 [MEM_SIZE_MAX_PCDEV3];
char device_buffer_pcdev4 [MEM_SIZE_MAX_PCDEV4];


struct pcdev_private_data
{
	char *buffer;
	unsigned size;
	const char *serial_number;
	int perm;

	struct cdev cdev;
};


struct pcdrv_private_data
{
	int total_devices;
	dev_t device_number;
	struct class *pcd_class;
	struct device *pcd_device; 
	struct pcdev_private_data pcdev_data[NO_OF_DEVICES];
};

#define RDONLY 0x01
#define WRONLY 0x10
#define RDWR 0x11

struct pcdrv_private_data pcdrv_data =
{
	.total_devices = NO_OF_DEVICES,

	.pcdev_data = {
		[0]= {
			.buffer = device_buffer_pcdev1,
			.size = MEM_SIZE_MAX_PCDEV1,
			.serial_number = "PCDEV1XYZ123",
			.perm= RDONLY //RDONLY

		},
		[1]= {
			.buffer = device_buffer_pcdev2,
			.size = MEM_SIZE_MAX_PCDEV2,
			.serial_number = "PCDEV2XYZ123",
			.perm= WRONLY //WRONLY

		},
		[2]= {
			.buffer = device_buffer_pcdev3,
			.size = MEM_SIZE_MAX_PCDEV3,
			.serial_number = "PCDEV3XYZ123",
			.perm= RDWR //RDWR

		},
		[3]= {
			.buffer = device_buffer_pcdev4,
			.size = MEM_SIZE_MAX_PCDEV4,
			.serial_number = "PCDEV4XYZ123",
			.perm= RDWR //WRONLY

		}
	}
};



struct file_operations pcd_fops;

loff_t pcd_llseek ( struct file *filp, loff_t offset, int whence )
{
	loff_t temp;
	pr_info ( "llseek requested \n");
	pr_info( " Current value of file position : %lld ", filp->f_pos);

	struct pcdev_private_data *pcdev_data = filp->private_data;

        int max_size = pcdev_data->size;

	switch(whence)
	{
		case SEEK_SET:
			if((offset > max_size) || (offset < 0))
				return -EINVAL;
			filp->f_pos = offset;
			break;
		case SEEK_CUR:
			temp=filp->f_pos+offset;
			if((temp>max_size) ||(temp<0))
				return -EINVAL;
			filp->f_pos = temp;
			break;
		case SEEK_END:
			temp=max_size+offset;
			if((temp>max_size) ||(temp<0))
				return -EINVAL;
			filp->f_pos = max_size+offset;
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
         
        struct pcdev_private_data *pcdev_data = filp->private_data;

	int max_size = pcdev_data->size;

	/* Adjust the 'count' */
	if((*f_pos + count) > max_size)
		count = max_size - *f_pos;

	/*copy to user */
	if(copy_to_user(buff,pcdev_data->buffer+(*f_pos),count)){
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

	struct pcdev_private_data *pcdev_data = filp->private_data;

        int max_size = pcdev_data->size;


	/* Adjust the 'count' */
	if((*f_pos + count) > max_size)
		count = max_size - *f_pos;

	if(!count){
		pr_err("No space left on the device \n");
		return -ENOMEM;
	}

	/*copy from user */
	if(copy_from_user(pcdev_data->buffer+(*f_pos),buff,count)){
		return -EFAULT;
	}

	/*update the current file postion */
	*f_pos += count;

	pr_info("Number of bytes successfully written = %zu\n",count);
	pr_info("Updated file position = %lld\n",*f_pos);

	/*Return number of bytes which have been successfully written */
	return count;
}


int check_permissions ( int perm, int acc_mode)
{
	
	if(perm ==RDWR)
		return 0; 
	//ensures read only access
	if((perm==RDONLY) && (( acc_mode & FMODE_READ) && !(acc_mode & FMODE_WRITE )))
	return 0;

	//ensures write only access
	if((perm==WRONLY) && (( acc_mode & FMODE_WRITE) && !(acc_mode & FMODE_READ )))
	return 0;

	return -EPERM;
}

int pcd_open(struct inode *inode , struct file *filp)
{
	pr_info("Open succesfully \n");

	struct pcdev_private_data *pcdev_data;
       
	int ret,minor_n;

	minor_n = MINOR(inode->i_rdev);
	pr_info("The Minor numbers is %d\n",minor_n);

	/* container_of( pointer refers to the member , struct type , name of the member ) - Also getting device private data structure */
	pcdev_data = container_of(inode->i_cdev, struct pcdev_private_data, cdev);

	/* to supply device private data structue to other methods */
	filp->private_data = pcdev_data;

	/*check permission*/
        ret= check_permissions(pcdev_data->perm, filp->f_mode);
		
	(!ret)?pr_info("Open was succesfully\n"):pr_info("Open was failed\n");

	return ret;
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
	int i;

	/*create the device number*/
	ret = alloc_chrdev_region(&pcdrv_data.device_number,0,NO_OF_DEVICES,"pcd_devices");
	if( ret < 0)
	{
		pr_err("Device number allocation failed \n");
		goto out;
	}
	/* create class under /sys/class/ */

	pcdrv_data.pcd_class = class_create("class_pcd");
	if(IS_ERR(pcdrv_data.pcd_class))
	{
		pr_err("Class creation failed \n");
		ret = PTR_ERR(pcdrv_data.pcd_class);
		goto unreg_chrdev;
	}

	/*printing MAJOR number and MINOR number */
	for(i=0 ; i<NO_OF_DEVICES ; i++)
	{
		pr_info("Device number <major>:<minor> = %d:%d", MAJOR(pcdrv_data.device_number+i), MINOR(pcdrv_data.device_number+i));

		/* Initialize the cdev structure - to represent our character device*/
		cdev_init(&pcdrv_data.pcdev_data[i].cdev,&pcd_fops);

		/* Register our character device to the kernel ( VFS sub system) */
		ret = cdev_add(&pcdrv_data.pcdev_data[i].cdev, pcdrv_data.device_number+i, 1);
		if(ret<0)
		{
			pr_err("cdev registration failed \n");
			goto cdev_del;
		}

		/* populate the device number and device information to sysfs */
		pcdrv_data.pcd_device = device_create ( pcdrv_data.pcd_class, NULL, pcdrv_data.device_number+i, NULL, "pcdev-%d", i+1);

		if(IS_ERR(pcdrv_data.pcd_device))
		{
			pr_err("device creation failed \n");
			ret = PTR_ERR(pcdrv_data.pcd_device);
			goto class_del;
		}
	}

	pr_info("Module initialization is succesfull\n"); 

	return 0;


cdev_del:

class_del:
	for(; i>=0; i--){

		device_destroy(pcdrv_data.pcd_class,pcdrv_data.device_number+i);
		cdev_del(&pcdrv_data.pcdev_data[i].cdev);
	}
	class_destroy(pcdrv_data.pcd_class);

unreg_chrdev:
	unregister_chrdev_region(pcdrv_data.device_number,NO_OF_DEVICES);
out:
	pr_err("Module insertion failed \n");
	return ret;
}

static void __exit pcd_cleanup(void)
{
	int i;
	for(i=0; i<NO_OF_DEVICES; i++){
		device_destroy(pcdrv_data.pcd_class,pcdrv_data.device_number+i);
		cdev_del(&pcdrv_data.pcdev_data[i].cdev);
	}
	class_destroy(pcdrv_data.pcd_class);
	unregister_chrdev_region(pcdrv_data.device_number,NO_OF_DEVICES);

	pr_info("Module unloaded\n");
}


module_init(pcd_init);
module_exit(pcd_cleanup);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Cholan");
MODULE_DESCRIPTION("Psuedo character device driver for n devices");
