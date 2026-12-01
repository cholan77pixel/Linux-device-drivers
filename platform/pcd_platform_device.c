#include<linux/module.h>
#include <linux/platform_device.h>

#include"platform.h"

#undef pr_fmt
#define pr_fmt(fmt) "%s : " fmt, __func__


void pcdev_release ( struct device * dev)
{
	pr_info("device release succesfully\n");
}


// Initialize platform private data forr devices 

struct pcdev_platform_data pcdev_data[] = {
	[0] = { .size=512 , .perm = RDWR , .serial_number = "PCDEV1ABC1111" } ,
	[1] = { .size=1024 , .perm = RDWR , .serial_number = "PCDEV2XYZ2222" } ,
	[2] = { .size=128 , .perm = RDONLY , .serial_number = "PCDEV1ABC3333" } ,
	[3] = { .size=32 , .perm = WRONLY ,.serial_number = "PCDEV2XYZ4444" } 
};


// create platform devices [ platform_device is a structure ]

struct platform_device platform_pcdev_1 = {
	.name = "pcdev-A1x",
	.id = 0,
	.dev = {
		.platform_data = &pcdev_data[0] , 
		.release = pcdev_release
	}
};


struct platform_device platform_pcdev_2 = {
	.name = "pcdev-B1x",
	.id = 1,
	.dev = {
		.platform_data = &pcdev_data[1],
		.release = pcdev_release
	}
};


struct platform_device platform_pcdev_3 = {
        .name = "pcdev-C1x",
        .id = 2,
        .dev = {
                .platform_data = &pcdev_data[2],
                .release = pcdev_release
        }
};

struct platform_device platform_pcdev_4 = {
        .name = "p-device",
        .id = 3,
        .dev = {
                .platform_data = &pcdev_data[3],
                .release = pcdev_release
        }
};


// array of platform devices 
struct platform_device *plat_devices[] =
{
        &platform_pcdev_1,
	&platform_pcdev_2,
	&platform_pcdev_3,
	&platform_pcdev_4
};


// init and exit function [ to register the platform device ]


static int __init pcdev_platform_init (void)
{
	//platform_device_register(&platform_pcdev_1);
	//platform_device_register(&platform_pcdev_2);
	
	platform_add_devices(plat_devices, ARRAY_SIZE(plat_devices));

	pr_info("device setup module loaded\n");


	return 0;
}

static void __exit pcdev_platform_exit (void)
{

	platform_device_unregister(&platform_pcdev_1);
	platform_device_unregister(&platform_pcdev_2);
	platform_device_unregister(&platform_pcdev_3);
	platform_device_unregister(&platform_pcdev_4);

	pr_info("device setup module un-loaded\n");


}

module_init(pcdev_platform_init);
module_exit(pcdev_platform_exit);

MODULE_DESCRIPTION("psuedo-platform-character-driver");
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Cholan");
