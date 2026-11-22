#include <linux/module.h>
#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/cdev.h>
#include <linux/fs.h>
#include <linux/device.h>

MODULE_LICENSE("GPL");

static dev_t dev_num;
static struct cdev my_cdev;
static const struct file_operations fops = {
    .owner = THIS_MODULE,
};
static struct class *my_class;
static struct device *my_device;


static int __init hello_init (void)
{
    int err_code;
    printk(KERN_INFO "Hello module initiallzing...\n");

    err_code = alloc_chrdev_region(&dev_num, 0, 1, "hw-module-test");
    if(err_code < 0)
        return err_code;

    cdev_init(&my_cdev, &fops);
    err_code = cdev_add(&my_cdev, dev_num, 1);
    if(err_code < 0)
        goto unregiter_cdev;

    my_class = class_create("hw_module_class");
    if (IS_ERR(my_class))
    {
        err_code = PTR_ERR(my_class);
        goto delete_cdev;
    }
    
    my_device = device_create(my_class, NULL, dev_num, NULL, "hw-module-test");
    if (IS_ERR(my_device))
    {
        err_code = PTR_ERR(my_device);
        goto destroy_class;
    }
    
    printk(KERN_INFO "Hello module allocated Major - %d, Minor - %d\n", MAJOR(dev_num), MINOR(dev_num));
    return 0;

destroy_class:
    class_destroy(my_class);
delete_cdev:
    cdev_del(&my_cdev);
unregiter_cdev:
    unregister_chrdev_region(dev_num, 1);
    return err_code;    
}

static void __exit hello_exit (void)
{
    device_destroy(my_class, dev_num);
    class_destroy(my_class);
    cdev_del(&my_cdev);
    unregister_chrdev_region(dev_num, 1);
    printk(KERN_INFO "Hello module ending...\n");
}

module_init(hello_init);
module_exit(hello_exit);