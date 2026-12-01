#include<linux/module.h>
#include<linux/fs.h>
#include<linux/cdev.h>
#include<linux/device.h>
#include<linux/kdev_t.h>
#include<linux/uaccess.h>
#include <linux/platform_device.h>
#include<linux/slab.h>

#include "platform.h"

#undef pr_fmt
#define pr_fmt(fmt) "%s:  " fmt,__func__

struct config_device {
	int config_item1;
	int config_item2;
};

enum pcdev_names
{
	PCDEVA1X,
	PCDEVB1X,
	PCDEVC1X,
	PCDEVD1X
};


struct config_device pcdev_config []=
{
	[PCDEVA1X] = {.config_item1 = 20 , .config_item2 = 45},
	[PCDEVB1X] = {.config_item1 = 30 , .config_item2 = 46},
	[PCDEVC1X] = {.config_item1 = 40 , .config_item2 = 47},
	[PCDEVD1X] = {.config_item1 = 50 , .config_item2 = 48},
};



struct file_operations pcd_fops;

/* device private data structure */
struct pcdev_private_data
{
	struct pcdev_platform_data pdata;
        char *buffer;
        dev_t dev_num;
        struct cdev cdev;
};


/* driver private data structure */
struct pcdrv_private_data
{
        int total_devices;
        dev_t device_num_base;
        struct class *pcd_class;
        struct device *pcd_device;
};

struct pcdrv_private_data pcdrv_data;

loff_t pcd_llseek ( struct file *filp, loff_t offset, int whence )
{
 return 0;

}

ssize_t pcd_read(struct file *filp, char __user *buff, size_t count, loff_t *f_pos)
{
 return 0;
}

ssize_t pcd_write(struct file *filp, const char __user *buff, size_t count, loff_t *f_pos)
{
	return -ENOMEM;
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


//gets called when the device is removed from the system
int pcd_platform_driver_remove( struct platform_device *pdev)
{

	
        struct pcdev_private_data *pdata = dev_get_drvdata(&pdev->dev);

	/*remove the device */
	device_destroy(pcdrv_data.pcd_class,pdata->dev_num);

	/* remove the cdev */
	cdev_del(&pdata->cdev);

	pcdrv_data.total_devices--;

	pr_info("A device is removed\n");
        return 0;

}



// gets called when matching code matches the appropriate driver with same name 
int pcd_platform_driver_probe( struct platform_device *pdev)
{

	int ret;
        struct pcdev_private_data *dev_data ;

	struct pcdev_platform_data *pdata;

	pr_info("Device detected\n");

	/* get the platform data */
	pdata = (struct pcdev_platform_data *)dev_get_platdata(&pdev->dev);
	if(!pdata)
	{
		pr_info("Extraction of platform data failed \n");
		return -EINVAL;
	}

	/* Dynamically allocate the memory for device private data */
	dev_data = devm_kzalloc(&pdev->dev,sizeof(*dev_data), GFP_KERNEL);
	if(!dev_data)
	{
		pr_info("Dynamic memory allocation failed \n");
		return -ENOMEM;
	}

	// save the device private data pointer to platform device structure 
	pdev->dev.driver_data = dev_data; //(or) dev_set_drvdata(&pdev->dev, dev_data);

	dev_data->pdata.size = pdata->size;
	dev_data->pdata.perm = pdata->perm;
	dev_data->pdata.serial_number = pdata->serial_number;
	
	pr_info ("Device size : %zu\n", dev_data->pdata.size);
	pr_info ("Device permission : %d\n", dev_data->pdata.perm);
	pr_info ("Device serial number : %s\n", dev_data->pdata.serial_number);

	pr_info ("Config1 item value = %d\n", pcdev_config[pdev->id_entry->driver_data].config_item1);
	pr_info ("Config2 item value = %d\n", pcdev_config[pdev->id_entry->driver_data].config_item2);

        /* Dynamically create the memory for device buffer using the size of extracted platform data */
	dev_data->buffer = devm_kzalloc(&pdev->dev,dev_data->pdata.size, GFP_KERNEL);
        if(!dev_data->buffer)
        {
                pr_info("Dynamic memory allocation failed for device buffer\n");
                return -ENOMEM;
        }

        /* get the device number */
        dev_data->dev_num = pcdrv_data.device_num_base + pdev->id;

	/*cdev init and cdev add ( cdev structure adress, file operations variable*/
	cdev_init(&dev_data->cdev,&pcd_fops);

	ret = cdev_add(&dev_data->cdev, dev_data->dev_num,1);
	if(ret<0)
	{
		pr_info("cdev registration failed \n");
		return ret;
	}


	/* device file creation */
	pcdrv_data.pcd_device = device_create(pcdrv_data.pcd_class,NULL,dev_data->dev_num,NULL,"pcdev-%d",pdev->id);
	if(IS_ERR(pcdrv_data.pcd_device))
	{
		pr_info("device file creation failed \n");
		ret= PTR_ERR(pcdrv_data.pcd_device);
	        cdev_del(&dev_data->cdev);
                return ret;
	}

	pcdrv_data.total_devices++;

	pr_info("Probe succesfull\n");
	return 0;
}

struct platform_device_id pcdev_ids[] =
{
	[0]={.name = "pcdev-A1x", .driver_data = PCDEVA1X },
	[1]={.name = "pcdev-B1x", .driver_data = PCDEVB1X },
	[2]={.name = "pcdev-C1x" ,.driver_data = PCDEVC1X },
	{ }
};


struct platform_driver pcd_platform_driver = {

	.probe = pcd_platform_driver_probe,
	.remove = pcd_platform_driver_remove,
	.id_table= pcdev_ids,
	.driver = {
		.name = "p-device"
	}

};

#define MAX_DEVICES 10

static int __init pcd_platform_driver_init (void)
{

	int ret ;

        /* dynamically allocate a memory for device numbers for MAX_DEVICES */
	ret = alloc_chrdev_region(&pcdrv_data.device_num_base,0,MAX_DEVICES,"pcdevs");
	if(ret<0)
	{
		pr_err("Allocation of device number failed \n");
		return ret;
	}

 	/* create class under /sys/class */
	pcdrv_data.pcd_class = class_create("pcd_class");
	if(IS_ERR(pcdrv_data.pcd_class))
	{
		pr_err("Class creation failed \n");
		ret = PTR_ERR(pcdrv_data.pcd_class);
		unregister_chrdev_region(pcdrv_data.device_num_base,MAX_DEVICES);
		return ret;
	}


        /* register a platform driver */
        platform_driver_register(&pcd_platform_driver);
	pr_info("pcd platform driver loaded\n");

	return 0;


}

static void __exit pcd_platform_driver_cleanup(void)
{

        /* unregister the platform driver */
        platform_driver_unregister(&pcd_platform_driver);


	/* destroy the class */
	class_destroy(pcdrv_data.pcd_class);

	/* unregister the device number */
	unregister_chrdev_region(pcdrv_data.device_num_base,MAX_DEVICES);

	pr_info("pcd platform driver un-loaded\n");


}

module_init(pcd_platform_driver_init);
module_exit(pcd_platform_driver_cleanup);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Cholan");
MODULE_DESCRIPTION("Psuedo character platform device driver for n devices");
