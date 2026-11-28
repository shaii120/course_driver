#include "hello_ioctl.h"
#include <linux/module.h>
#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/cdev.h>
#include <linux/fs.h>
#include <linux/device.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/uaccess.h>


MODULE_LICENSE("GPL");

typedef struct
{
    struct cdev cdev;
    struct class *class;
    struct device *device;
    dev_t dev_num;

    int buffer_head;
    int buffer_tail;
    int buffer_used;
    char buff[4096];
    
    int open_counter;
} my_data;


static my_data data = {0};
static const int minor_min = 0;
static const int minor_range = 1;
static const struct of_device_id my_of_match[] = {{ .compatible = "Shai Node, compatible string" },{},};
MODULE_DEVICE_TABLE(of, my_of_match);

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

static int trivial_probe (struct platform_device *pdev)
{
    struct device *dev = &pdev->dev;
    u32 custom_num = 0;
    int ret;

    ret = of_property_read_u32(dev->of_node, "some_size_var", &custom_num);
    if (ret == 0)
    {
        dev_info(dev, "Read from DT -> some_size_var = %u\n", custom_num);
    }
    else
    {
        dev_warn(dev, "Failed to read some_size_var\n");
    }

    return 0;
}

static void trivial_remove (struct platform_device *pdev)
{
    
}

static ssize_t my_read(struct file *filp, char __user *buff, size_t count, loff_t *offp)
{
    my_data* dataptr = filp->private_data;
    int copied = 0, amount_to_copy;
    
    if(count > dataptr->buffer_used)
        return -ENOMEM;

    while(copied < count)
    {
        if(dataptr->buffer_tail < dataptr->buffer_head)
            amount_to_copy = count;
        else
            amount_to_copy = min(count, sizeof(dataptr->buff) - dataptr->buffer_tail);
        if(copy_to_user(buff+copied, &dataptr->buff[dataptr->buffer_tail + copied], amount_to_copy) > 0)
            return -EFAULT;
        copied += amount_to_copy;
        dataptr->buffer_used -= amount_to_copy;
    }
    dataptr->buffer_tail += count;
    return count;
}

static ssize_t my_write(struct file *filp, const char __user *buff, size_t count, loff_t *offp)
{
    my_data* dataptr = filp->private_data;
    int copied = 0, amount_to_copy;
    
    if(count > sizeof(dataptr->buff) - dataptr->buffer_used)
        return -ENOMEM;

    while(copied < count)
    {
        if(dataptr->buffer_tail < dataptr->buffer_head)
            amount_to_copy = min(count, sizeof(dataptr->buff) - dataptr->buffer_head);
        else
            amount_to_copy = count;
        if(copy_from_user(&dataptr->buff[dataptr->buffer_head + copied], buff+copied, amount_to_copy) > 0)
            return -EFAULT;
        copied += amount_to_copy;
        dataptr->buffer_used += amount_to_copy;
    }
    dataptr->buffer_head += count;
    return count;
}

static long my_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
    my_data *dataptr = filp->private_data;

    if (_IOC_TYPE(cmd) != HW_IOC_MAGIC)
        return -ENOTTY;

    switch (cmd)
    {
        case HW_IOC_GET_OPEN_COUNT:
            if (copy_to_user((int __user *)arg, &dataptr->open_counter, sizeof(int)))
                return -EFAULT;
            printk(KERN_INFO "Hello-module: ioctl returned open_counter = %d\n", dataptr->open_counter);
            break;

        case HW_IOC_RESET_OPEN_COUNT:
            dataptr->open_counter = 0;
            printk(KERN_INFO "Hello-module: ioctl reset open_counter to 0\n");
            break;

        default:
            return -ENOTTY;
    }

    return 0;
}


static const struct file_operations fops = {
    .owner = THIS_MODULE,
    .open = my_open,
    .release = my_release,
    .write = my_write,
    .read = my_read,
    .unlocked_ioctl = my_ioctl,
};

static struct platform_driver dt_driver = {
    .probe = trivial_probe,
    .remove = trivial_remove,
    .driver = {
        .name = "trivial",
        .of_match_table = of_match_ptr(my_of_match),
    },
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
// module_platform_driver(dt_driver);