#include <linux/module.h>
#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/cdev.h>
#include <linux/fs.h>

MODULE_LICENSE("GPL");

static dev_t dev_num;
static struct cdev my_cdev;
static const struct file_operations fops = {
    .owner = THIS_MODULE,
};


static int __init hello_init (void)
{
    int num;
    printk(KERN_INFO "Hello module initiallzing...\n");
    num = alloc_chrdev_region(&dev_num, 0, 1, "hw-module-test");
    if(num < 0)
        return num;
    cdev_init(&my_cdev, &fops);
    num = cdev_add(&my_cdev, dev_num, 1);
    if(num < 0)
        goto unregiter_cdev;
    printk(KERN_INFO "Hello module allocated Major - %d, Minor - %d\n", MAJOR(dev_num), MINOR(dev_num));
    return 0;

unregiter_cdev:
    unregister_chrdev_region(dev_num, 1);
    return 1;    
}

static void __exit hello_exit (void)
{
    cdev_del(&my_cdev);
    unregister_chrdev_region(dev_num, 1);
    printk(KERN_INFO "Hello module ending...\n");
}

module_init(hello_init);
module_exit(hello_exit);