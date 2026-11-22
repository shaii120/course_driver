#include <linux/module.h>
#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/cdev.h>
#include <linux/fs.h>
#include <linux/device.h>

MODULE_LICENSE("GPL");

typedef struct
{
    struct cdev cdev;
    struct class *class;
    struct device *device;
    dev_t dev_num;
    
    int open_counter;
} my_data;


static my_data data = {0};
static const int minor_min = 0;
static const int minor_range = 1;

static int my_open(struct inode *ino, struct file *filp)
{
    my_data* dataptr = container_of (ino->i_cdev, my_data, cdev);
    filp->private_data = dataptr;
    dataptr->open_counter++;
    printk(KERN_INFO "Hello module open counter: %d\n", dataptr->open_counter);
    return 0;
}

static int my_release(struct inode *ino, struct file *filp)
{
    my_data* dataptr = container_of (ino->i_cdev, my_data, cdev);
    filp->private_data = dataptr;
    dataptr->open_counter--;
    printk(KERN_INFO "Hello module open counter: %d\n", dataptr->open_counter);
    return 0;
}

static const struct file_operations fops = {
    .owner = THIS_MODULE,
    .open = my_open,
    .release = my_release
};


static int __init hello_init (void)
{
    int err_code;
    printk(KERN_INFO "Hello module initiallzing...\n");

    err_code = alloc_chrdev_region(&data.dev_num, minor_min, minor_range, "hw-module-test");
    if(err_code < 0)
        return err_code;

    cdev_init(&data.cdev, &fops);
    err_code = cdev_add(&data.cdev, data.dev_num, 1);
    if(err_code < 0)
        goto unregiter_cdev;

    data.class = class_create("hw_module_class");
    if (IS_ERR(data.class))
    {
        err_code = PTR_ERR(data.class);
        goto delete_cdev;
    }
    
    data.device = device_create(data.class, NULL, data.dev_num, NULL, "hw-module-test");
    if (IS_ERR(data.device))
    {
        err_code = PTR_ERR(data.device);
        goto destroy_class;
    }
    
    printk(KERN_INFO "Hello module allocated Major - %d, Minor - %d\n", MAJOR(data.dev_num), MINOR(data.dev_num));
    return 0;

destroy_class:
    class_destroy(data.class);
delete_cdev:
    cdev_del(&data.cdev);
unregiter_cdev:
    unregister_chrdev_region(data.dev_num, 1);
    return err_code;    
}

static void __exit hello_exit (void)
{
    device_destroy(data.class, data.dev_num);
    class_destroy(data.class);
    cdev_del(&data.cdev);
    unregister_chrdev_region(data.dev_num, 1);
    printk(KERN_INFO "Hello module ending...\n");
}

module_init(hello_init);
module_exit(hello_exit);